// =============================================================================
//  cpp/tests/foundation_io_test.cpp
//  ファイル入出力まわりのテスト（Data I/O / ty::file / FileHandle / Date /
//  Plist / Coder）。
//
//  一時ディレクトリは ty::file::uniqueTemporaryPath() で作り、
//  テスト終了時に ty::file::removeDirectory() でベストエフォート削除する。
// =============================================================================
#include <cstddef>
#include <cstdlib>
#include <string>
#include <vector>

#include "Foundation.h"

#include "test_support.h"

namespace {

// 一時ディレクトリのベースを決める。
//   1) まず ty::file::temporaryDirectory()（%TEMP% / TMPDIR）が使えるか実際に作って確かめる。
//   2) 書き込めない環境（サンドボックス等）では cpp/build/tests-temp へ退避し、
//      TMP / TMPDIR をそのパスへ差し替えてから ty::file::uniqueTemporaryPath() を使う。
std::string resolveTemporaryBase() {
    const std::string candidate = ty::file::temporaryDirectory();
    if (!candidate.empty()) {
        const std::string probe = ty::file::uniqueTemporaryPath("tytests_probe_", "");
        if (ty::file::createDirectory(probe, true) && ty::file::isDirectory(probe)) {
            ty::file::removeDirectory(probe);
            return candidate;
        }
    }
    const std::string fallback = ty::file::absolutePath("cpp/build/tests-temp");
    ty::file::createDirectory(fallback, true);
#ifdef _WIN32
    _putenv_s("TMP", fallback.c_str());  // GetTempPathW は TMP を最優先で見る
#else
    ::setenv("TMPDIR", fallback.c_str(), 1);
#endif
    return fallback;
}

// テストごとに 1 つ作る使い捨てディレクトリ（RAII）。
class TemporaryDirectory {
public:
    TemporaryDirectory() {
        base_ = ty::file::uniqueTemporaryPath("tytests_", "");
        ty::file::createDirectory(base_, true);
    }
    ~TemporaryDirectory() { ty::file::removeDirectory(base_); }

    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

    const std::string& base() const { return base_; }
    std::string path(const std::string& name) const {
        return ty::stringByAppendingPathComponent(base_, name);
    }
    bool isReady() const { return ty::file::isDirectory(base_); }

private:
    std::string base_;
};

// プロセス内で 1 度だけベースを確定する。
void prepareTemporaryRoot() {
    static const std::string base = resolveTemporaryBase();
    (void)base;
}

// -----------------------------------------------------------------------------
// Data のファイル入出力（nil と空データの区別が要点）
// -----------------------------------------------------------------------------
void testDataFileIO() {
    TemporaryDirectory temporary;
    TS_CHECK(temporary.isReady());

    // 存在しないファイルは「未設定の Data」（原 nil 相当）
    const ty::Data missing = ty::Data::withContentsOfFile(temporary.path("missing.bin"));
    TS_CHECK(missing.isNone());
    TS_CHECK_EQ(missing.length(), static_cast<size_t>(0));

    // 途中に NUL を含むバイト列でもそのまま往復する
    const std::string raw("hello\0world", 11);
    const ty::Data payload = ty::Data::withBytes(raw.data(), raw.size());
    const std::string path = temporary.path("data.bin");
    TS_CHECK(payload.writeToFile(path, true));
    const ty::Data loaded = ty::Data::withContentsOfFile(path);
    TS_CHECK(!loaded.isNone());
    TS_CHECK_EQ(loaded.length(), static_cast<size_t>(11));
    TS_CHECK(loaded.isEqual(payload));

    // 空ファイルは「読めたが長さ 0」であり、未設定とは区別される
    const std::string emptyPath = temporary.path("empty.bin");
    TS_CHECK(ty::Data(0).writeToFile(emptyPath, true));
    const ty::Data emptyFile = ty::Data::withContentsOfFile(emptyPath);
    TS_CHECK(!emptyFile.isNone());
    TS_CHECK_EQ(emptyFile.length(), static_cast<size_t>(0));

    // atomically = false でも内容は同じ
    const std::string plainPath = temporary.path("plain.bin");
    TS_CHECK(payload.writeToFile(plainPath, false));
    TS_CHECK(ty::Data::withContentsOfFile(plainPath).isEqual(payload));

    // 書き込みは親ディレクトリを自動作成する
    const std::string nestedPath = temporary.path("a/b/c.bin");
    TS_CHECK(payload.writeToFile(nestedPath, true));
    TS_CHECK(ty::file::exists(nestedPath));
}

// -----------------------------------------------------------------------------
// ty::file（NSFileManager 相当）
// -----------------------------------------------------------------------------
void testFileManager() {
    TemporaryDirectory temporary;
    TS_CHECK(temporary.isReady());

    const std::string base = temporary.base();
    TS_CHECK(ty::file::exists(base));
    TS_CHECK(ty::file::isDirectory(base));
    TS_CHECK(!ty::file::exists(temporary.path("nope")));
    TS_CHECK(!ty::file::isDirectory(temporary.path("nope")));
    TS_CHECK(ty::file::isReadable(base));

    // createDirectory は中間ディレクトリも作る（既存でも成功）
    const std::string nested = temporary.path("x/y/z");
    TS_CHECK(ty::file::createDirectory(nested, true));
    TS_CHECK(ty::file::isDirectory(nested));
    TS_CHECK(ty::file::createDirectory(nested, true));

    // writeData / readData / fileSize
    const std::string fileA = temporary.path("a.txt");
    TS_CHECK(ty::file::writeData(ty::Data::withBytes("A", 1), fileA, true));
    TS_CHECK_EQ(ty::file::fileSize(fileA), static_cast<long long>(1));
    TS_CHECK_EQ(ty::file::readData(fileA).asString(), std::string("A"));
    TS_CHECK_EQ(ty::file::fileSize(temporary.path("nope")), static_cast<long long>(0));
    TS_CHECK(ty::file::readData(temporary.path("nope")).isNone());

    // writeString / readString（バイト列をそのまま扱う）
    const std::string textPath = temporary.path("text.txt");
    TS_CHECK(ty::file::writeString("あいう", textPath));
    TS_CHECK_EQ(ty::file::readString(textPath), std::string("あいう"));

    // fileExistsAtPath:isDirectory:
    bool isDirectory = true;
    TS_CHECK(ty::file::fileExistsAtPath(nested, &isDirectory));
    TS_CHECK(isDirectory);
    TS_CHECK(ty::file::fileExistsAtPath(fileA, &isDirectory));
    TS_CHECK(!isDirectory);
    TS_CHECK(!ty::file::fileExistsAtPath(temporary.path("nope"), &isDirectory));

    // directoryContents は「名前のみ」をソートして返す
    TS_CHECK(ty::file::writeData(ty::Data::withBytes("b", 1), temporary.path("b.txt"), false));
    TS_CHECK(ty::file::writeData(ty::Data::withBytes("c", 1), temporary.path("c.txt"), false));
    const std::vector<std::string> names = ty::file::directoryContents(base);
    TS_CHECK_EQ(names.size(), static_cast<size_t>(5));  // a.txt / b.txt / c.txt / text.txt / x
    if (names.size() == 5) {
        TS_CHECK_EQ(names[0], std::string("a.txt"));
        TS_CHECK_EQ(names[1], std::string("b.txt"));
        TS_CHECK_EQ(names[4], std::string("x"));
    }
    TS_CHECK_EQ(ty::file::directoryContents(temporary.path("nope")).size(), static_cast<size_t>(0));

    // filesWithExtension（拡張子は大文字小文字を無視、recursive でサブディレクトリも）
    const std::string imageDir = temporary.path("images");
    TS_CHECK(ty::file::createDirectory(imageDir, true));
    TS_CHECK(ty::file::writeData(ty::Data::withBytes("1", 1), temporary.path("images/one.bmp"), false));
    TS_CHECK(ty::file::writeData(ty::Data::withBytes("2", 1), temporary.path("images/two.BMP"), false));
    TS_CHECK(ty::file::writeData(ty::Data::withBytes("3", 1), temporary.path("images/three.png"), false));
    TS_CHECK(ty::file::writeData(ty::Data::withBytes("4", 1),
                                 temporary.path("images/sub/four.bmp"), false));
    const std::vector<std::string> flat = ty::file::filesWithExtension(imageDir, "bmp", false);
    TS_CHECK_EQ(flat.size(), static_cast<size_t>(2));
    const std::vector<std::string> deep = ty::file::filesWithExtension(imageDir, ".bmp", true);
    TS_CHECK_EQ(deep.size(), static_cast<size_t>(3));
    // 並び順はフルパスの辞書順なので、添字ではなく「含まれるか」で確かめる
    bool foundNested = false;
    for (const std::string& path : deep) {
        if (ty::hasSuffix(path, "sub/four.bmp")) foundNested = true;
    }
    TS_CHECK(foundNested);

    // copyFile / moveFile / removeFile
    const std::string copyPath = temporary.path("copy.txt");
    TS_CHECK(ty::file::copyFile(fileA, copyPath));
    TS_CHECK(ty::file::exists(copyPath));
    TS_CHECK_EQ(ty::file::readData(copyPath).asString(), std::string("A"));
    // ディレクトリのコピーは対象外（false）
    TS_CHECK(!ty::file::copyFile(nested, temporary.path("copyDir")));

    const std::string movedPath = temporary.path("moved.txt");
    TS_CHECK(ty::file::moveFile(copyPath, movedPath));
    TS_CHECK(!ty::file::exists(copyPath));
    TS_CHECK(ty::file::exists(movedPath));

    TS_CHECK(ty::file::removeFile(movedPath));
    TS_CHECK(!ty::file::exists(movedPath));
    TS_CHECK(!ty::file::removeFile(temporary.path("nope")));

    // 再帰削除
    TS_CHECK(ty::file::removeDirectory(nested));
    TS_CHECK(!ty::file::exists(nested));

    // 絶対パス解決
    TS_CHECK_EQ(ty::file::absolutePath("C:/a/b"), std::string("C:/a/b"));
    const std::string relative = ty::file::absolutePath("rel/x");
    TS_CHECK(ty::hasSuffix(relative, "/rel/x") || ty::hasSuffix(relative, "rel/x"));
    TS_CHECK_EQ(ty::file::absolutePath(""), std::string());

    // fullPath:base:
    TS_CHECK_EQ(ty::file::fullPath("x", "base"), std::string("base/x"));
    TS_CHECK_EQ(ty::file::fullPath("/abs", "base"), std::string("/abs"));
    TS_CHECK_EQ(ty::file::fullPath("x", ""), std::string("x"));
    TS_CHECK_EQ(ty::file::fullPath("", "base"), std::string());

    // 一時パスは実ファイルを作らない
    const std::string uniqueOne = ty::file::uniqueTemporaryPath("tytest_", "txt");
    const std::string uniqueTwo = ty::file::uniqueTemporaryPath("tytest_", "txt");
    TS_CHECK(ty::hasSuffix(uniqueOne, ".txt"));
    TS_CHECK(ty::containsString(uniqueOne, "tytest_"));
    TS_CHECK(!ty::file::exists(uniqueOne));
    TS_CHECK(uniqueOne != uniqueTwo);

    // 基本ディレクトリ
    TS_CHECK(!ty::file::temporaryDirectory().empty());
    TS_CHECK(!ty::file::currentDirectoryPath().empty());
}

// -----------------------------------------------------------------------------
// FileHandle（NSFileHandle 相当）
// -----------------------------------------------------------------------------
void testFileHandle() {
    TemporaryDirectory temporary;
    const std::string path = temporary.path("handle.bin");
    TS_CHECK(ty::file::writeData(ty::Data::withBytes("0123456789", 10), path, false));

    ty::FileHandle reader = ty::FileHandle::fileHandleForReadingAtPath(path);
    TS_CHECK(reader.isOpen());
    TS_CHECK_EQ(reader.offsetInFile(), static_cast<long long>(0));
    TS_CHECK_EQ(reader.readDataOfLength(3).asString(), std::string("012"));
    TS_CHECK_EQ(reader.offsetInFile(), static_cast<long long>(3));
    TS_CHECK_EQ(reader.readDataToEndOfFile().asString(), std::string("3456789"));
    TS_CHECK_EQ(reader.offsetInFile(), static_cast<long long>(10));

    // seek
    TS_CHECK_EQ(reader.seekToFileOffset(5), static_cast<long long>(5));
    TS_CHECK_EQ(reader.readDataOfLength(2).asString(), std::string("56"));
    TS_CHECK_EQ(reader.seekToEndOfFile(), static_cast<long long>(10));

    // 拡張（原カテゴリ）: シークして指定長だけ読む
    TS_CHECK_EQ(reader.readDataOffset(2, 3).asString(), std::string("234"));

    // 要求長が残量を超える場合は残りだけを返す
    reader.seekToFileOffset(8);
    TS_CHECK_EQ(reader.readDataOfLength(100).asString(), std::string("89"));

    // closeFile は二重呼び出しでも安全
    reader.closeFile();
    TS_CHECK(!reader.isOpen());
    reader.closeFile();
    TS_CHECK(!reader.isOpen());
    TS_CHECK_EQ(reader.offsetInFile(), static_cast<long long>(0));
    TS_CHECK_EQ(reader.readDataToEndOfFile().length(), static_cast<size_t>(0));

    // 書き込み（-writeData: はフラッシュしないので synchronizeFile を明示）
    const std::string outputPath = temporary.path("out.bin");
    ty::FileHandle writer = ty::FileHandle::fileHandleForWritingAtPath(outputPath);
    TS_CHECK(writer.isOpen());
    writer.writeData(ty::Data::withBytes("hi", 2));
    TS_CHECK(writer.synchronizeFile());
    writer.closeFile();
    TS_CHECK_EQ(ty::file::readData(outputPath).asString(), std::string("hi"));

    // 開けないパスは「空ハンドル」（原 nil 相当）
    TS_CHECK(!ty::FileHandle::fileHandleForReadingAtPath(temporary.path("nope.bin")).isOpen());
    TS_CHECK(!ty::FileHandle::fileHandleForUpdatingAtPath(temporary.path("nope.bin")).isOpen());
}

// -----------------------------------------------------------------------------
// Date（NSDate 相当）と仮想クロック
// -----------------------------------------------------------------------------
void testDate() {
    const ty::Date start = ty::Date::now();
    const ty::Date later = ty::Date::dateWithTimeIntervalSinceNow(60.0);
    TS_CHECK_NEAR(later.timeIntervalSinceDate(start), 60.0, 1.0);
    TS_CHECK(later > start);
    TS_CHECK(!start.isEqualToDate(later));
    TS_CHECK(start.isEqualToDate(start));

    // description は "%Y-%m-%d %H:%M:%S"（固定長 19）
    const std::string text = ty::Date::now().description();
    TS_CHECK_EQ(text.size(), static_cast<size_t>(19));
    TS_CHECK_EQ(text[4], '-');
    TS_CHECK_EQ(text[7], '-');
    TS_CHECK_EQ(text[10], ' ');
    TS_CHECK_EQ(text[13], ':');
    TS_CHECK_EQ(ty::Date::now().descriptionWithCalendarFormat("%Y").size(), static_cast<size_t>(4));

    // epoch からの生成
    const ty::Date epoch = ty::Date::dateWithTimeIntervalSince1970(0.0);
    TS_CHECK_NEAR(epoch.timeIntervalSince1970(), 0.0, 0.01);

    // 番兵（distantPast / distantFuture）でも落ちない
    TS_CHECK(ty::Date::distantPast() < ty::Date::now());
    TS_CHECK(ty::Date::distantFuture() > ty::Date::now());
    TS_CHECK(!ty::Date::distantPast().description().empty());
    TS_CHECK(!ty::Date::distantFuture().description().empty());

    // 単調増加クロックは advanceVirtualClock で進み、resetVirtualClock で戻る
    ty::resetVirtualClock();
    const double base = ty::monotonicNow();
    ty::advanceVirtualClock(10.0);
    TS_CHECK_NEAR(ty::monotonicNow() - base, 10.0, 0.5);
    ty::resetVirtualClock();
    TS_CHECK_NEAR(ty::monotonicNow() - base, 0.0, 0.5);
}

// -----------------------------------------------------------------------------
// Plist（XML プロパティリスト）
// -----------------------------------------------------------------------------
void writeNestedFixture(ty::Dictionary& root) {
    ty::Dictionary inner;
    inner.setObjectForKey(ty::Value("テスト"), "text");
    inner.setObjectForKey(ty::Value(true), "flag");

    ty::Array numbers;
    numbers.addObject(ty::Value(1));
    numbers.addObject(ty::Value(2.5));
    numbers.addObject(ty::Value("三"));

    root.setObjectForKey(ty::Value(inner), "dict");
    root.setObjectForKey(ty::Value(numbers), "array");
    root.setObjectForKey(ty::Value(ty::makePoint(1.5, -2.0)), "point");
    root.setObjectForKey(ty::Value(ty::makeSize(10.0, 20.0)), "size");
    root.setObjectForKey(ty::Value(ty::makeRect(1.0, 2.0, 3.0, 4.0)), "rect");
    root.setObjectForKey(ty::Value(false), "bool");
    root.setObjectForKey(ty::Value(static_cast<long long>(-9)), "int");
    root.setObjectForKey(ty::Value(1.25), "double");
    root.setObjectForKey(ty::Value(ty::Data::withBytes("bytes", 5)), "data");
}

void testPlist() {
    TemporaryDirectory temporary;

    ty::Dictionary root;
    writeNestedFixture(root);

    // Value -> plist 文字列 -> Value の往復
    const std::string text = ty::plistToString(ty::Value(root));
    TS_CHECK(ty::looksLikePlist(text));
    const ty::Value parsed = ty::parsePlist(text);
    TS_CHECK(parsed.isDict());
    const ty::Dictionary back = parsed.dictValue();
    TS_CHECK_EQ(back.count(), root.count());

    TS_CHECK(back.objectForKey("bool").isBool());
    TS_CHECK(!back.objectForKey("bool").boolValue());
    TS_CHECK(back.objectForKey("int").isInt());
    TS_CHECK_EQ(back.objectForKey("int").longLongValue(), static_cast<long long>(-9));
    TS_CHECK(back.objectForKey("double").isFloat());
    TS_CHECK_NEAR(back.objectForKey("double").doubleValue(), 1.25, 1e-12);
    TS_CHECK_EQ(back.objectForKey("data").dataValue().asString(), std::string("bytes"));
    TS_CHECK_EQ(back.objectForKey("point").pointValue().x, 1.5);
    TS_CHECK_EQ(back.objectForKey("point").pointValue().y, -2.0);
    TS_CHECK_EQ(back.objectForKey("size").sizeValue().height, 20.0);
    TS_CHECK_EQ(back.objectForKey("rect").rectValue().size.width, 3.0);
    const ty::Array backArray = back.objectForKey("array").arrayValue();
    TS_CHECK_EQ(backArray.count(), static_cast<size_t>(3));
    if (backArray.count() == 3) {
        TS_CHECK_EQ(backArray.objectAtIndex(2).stringValue(), std::string("三"));
    }
    TS_CHECK_EQ(back.objectForKey("dict").dictValue().objectForKey("text").stringValue(),
                std::string("テスト"));
    TS_CHECK(back.objectForKey("dict").dictValue().objectForKey("flag").boolValue());
    TS_CHECK(back.isEqual(root));

    // 壊れた入力は空 Value（例外は投げない）
    TS_CHECK(ty::parsePlist("").isNone());
    TS_CHECK(ty::parsePlist("<plist><dict>").isNone());
    TS_CHECK(ty::parsePlist("not xml").isNone());
    TS_CHECK(ty::parsePlist("<plist><unknown/></plist>").isNone());

    // looksLikePlist は <plist / <!DOCTYPE plist を見る
    TS_CHECK(!ty::looksLikePlist(""));
    TS_CHECK(!ty::looksLikePlist("<dict></dict>"));
    TS_CHECK(ty::looksLikePlist("<?xml version=\"1.0\"?><plist version=\"1.0\"></plist>"));

    // UTF-8 BOM 付きでもパースできる
    const std::string withBom = std::string("\xEF\xBB\xBF") + text;
    TS_CHECK(ty::parsePlist(withBom).isDict());

    // ファイル入出力
    const std::string path = temporary.path("nested.plist");
    TS_CHECK(ty::writePlistFile(ty::Value(root), path));
    const ty::Value fromFile = ty::parsePlistFile(path);
    TS_CHECK(fromFile.isDict());
    TS_CHECK(fromFile.dictValue().isEqual(root));
    TS_CHECK(ty::parsePlistFile(temporary.path("nope.plist")).isNone());

    // Dictionary 専用ヘルパ
    TS_CHECK(ty::dictionaryWithContentsOfFile(path).isEqual(root));
    TS_CHECK(ty::dictionaryWithContentsOfFile(temporary.path("nope.plist")).empty());
}

// -----------------------------------------------------------------------------
// Coder / DictionaryCoder（NSArchiver / NSKeyedArchiver 相当）
// -----------------------------------------------------------------------------
void testCoder() {
    TemporaryDirectory temporary;

    // 位置ベース（原 NSArchiver 相当）：書いた順に読む
    ty::DictionaryCoder coder;
    coder.encodeInt(42);
    coder.encodeBool(true);
    coder.encodeFloat(1.25);
    coder.encodePoint(ty::makePoint(3.0, 4.0));
    coder.encodeSize(ty::makeSize(5.0, 6.0));
    coder.encodeRect(ty::makeRect(1.0, 2.0, 3.0, 4.0));
    coder.encodeObject(ty::Value("text"));

    TS_CHECK_EQ(coder.decodeInt(), 42);
    TS_CHECK_EQ(coder.decodeBool(), true);
    TS_CHECK_NEAR(coder.decodeFloat(), 1.25, 1e-12);
    const ty::Point decodedPoint = coder.decodePoint();
    TS_CHECK_EQ(decodedPoint.x, 3.0);
    TS_CHECK_EQ(decodedPoint.y, 4.0);
    TS_CHECK_EQ(coder.decodeSize().height, 6.0);
    TS_CHECK_EQ(coder.decodeRect().size.width, 3.0);
    TS_CHECK_EQ(coder.decodeObject().stringValue(), std::string("text"));

    // 型違いの読み出しは既定値（ポイント以外を pointValue で読むとゼロ）
    ty::DictionaryCoder mismatched;
    mismatched.encodeObject(ty::Value("text"));
    TS_CHECK_EQ(mismatched.decodePoint().x, 0.0);

    // nil 相当（None）は保存しないが、添字は進める（原 NSArchiver の位置合わせ）
    ty::DictionaryCoder withNone;
    withNone.encodeObject(ty::Value());
    withNone.encodeObject(ty::Value(5));
    TS_CHECK_EQ(withNone.dictionary().count(), static_cast<size_t>(1));
    TS_CHECK(withNone.decodeObject().isNone());
    TS_CHECK_EQ(withNone.decodeObject().intValue(), 5);

    // キー付き API（NSKeyedArchiver 相当）
    ty::DictionaryCoder keyed;
    keyed.encodeStringForKey("value", "key");
    keyed.encodeIntForKey(7, "n");
    keyed.encodeBoolForKey(true, "flag");
    keyed.encodePointForKey(ty::makePoint(1.0, 2.0), "p");
    keyed.encodeRectForKey(ty::makeRect(3.0, 4.0, 5.0, 6.0), "r");
    keyed.encodeDataForKey(ty::Data::withBytes("d", 1), "data");
    TS_CHECK(keyed.containsValueForKey("key"));
    TS_CHECK(!keyed.containsValueForKey("missing"));
    TS_CHECK_EQ(keyed.decodeStringForKey("key"), std::string("value"));
    TS_CHECK_EQ(keyed.decodeIntForKey("n"), 7);
    TS_CHECK(keyed.decodeBoolForKey("flag"));
    TS_CHECK_EQ(keyed.decodePointForKey("p").y, 2.0);
    TS_CHECK_EQ(keyed.decodeRectForKey("r").size.height, 6.0);
    TS_CHECK_EQ(keyed.decodeDataForKey("data").asString(), std::string("d"));

    // ファイル保存／読み込み（移植後フォーマット＝XML plist）
    const std::string path = temporary.path("coder.plist");
    TS_CHECK(ty::writeCoderToFile(keyed, path));
    ty::DictionaryCoder loaded = ty::readCoderFromFile(path);
    TS_CHECK(loaded.containsValueForKey("key"));
    TS_CHECK_EQ(loaded.decodeStringForKey("key"), std::string("value"));
    TS_CHECK_EQ(loaded.decodeIntForKey("n"), 7);
    TS_CHECK(loaded.dictionary().isEqual(keyed.dictionary()));

    // 位置ベースのコーダもファイル経由で往復する
    ty::DictionaryCoder positional;
    positional.encodeInt(11);
    positional.encodeObject(ty::Value("a"));
    const std::string positionalPath = temporary.path("positional.plist");
    TS_CHECK(ty::writeCoderToFile(positional, positionalPath));
    ty::DictionaryCoder reread = ty::readCoderFromFile(positionalPath);
    TS_CHECK_EQ(reread.decodeInt(), 11);
    TS_CHECK_EQ(reread.decodeObject().stringValue(), std::string("a"));

    // 読めないファイルは空のコーダ（例外は投げない）
    TS_CHECK(ty::readCoderFromFile(temporary.path("nope.plist")).dictionary().empty());

    // versionForClassName は原実装同様に常に 0
    TS_CHECK_EQ(keyed.versionForClassName("TYFoo"), 0);
}

}  // namespace

int main() {
    ts::setFile("foundation_io_test.cpp");
    prepareTemporaryRoot();

    TS_RUN(testDataFileIO);
    TS_RUN(testFileManager);
    TS_RUN(testFileHandle);
    TS_RUN(testDate);
    TS_RUN(testPlist);
    TS_RUN(testCoder);

    return ts::finish();
}
