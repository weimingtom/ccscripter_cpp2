// =============================================================================
//  cpp/tests/foundation_text_test.cpp
//  文字列ユーティリティ（StringUtil / Encoding / CharacterSet / Scanner）のテスト。
//
//  移植ガイド §4.1 の最重要点：
//    std::string は UTF-8 バイト列なので、[str length] / characterAtIndex: /
//    substringWithRange: に相当する操作は「文字（コードポイント）単位」で
//    行わなければならない。ここでは ASCII / CJK / 絵文字を混ぜて検証する。
// =============================================================================
#include <cstdlib>
#include <string>
#include <vector>

#include "Foundation.h"

#include "test_support.h"

namespace {

// 環境変数の設定／復元（fake HOME 用）。
bool setEnvironmentVariable(const char* name, const char* value) {
#ifdef _WIN32
    return _putenv_s(name, value) == 0;
#else
    return ::setenv(name, value, 1) == 0;
#endif
}

// ASCII / CJK / 絵文字（U+1F600）を混ぜた文字列。
//   'A' = 1 バイト、'あ' = 3 バイト、U+1F600 = 4 バイト、'い' = 3 バイト
const char* const kMixed = "Aあ😀い";

// -----------------------------------------------------------------------------
// 文字（コードポイント）単位の操作
// -----------------------------------------------------------------------------
void testCharacterIndexing() {
    const std::string mixed = kMixed;

    // [str length] はバイト数ではなく文字数
    TS_CHECK_EQ(ty::charCount(mixed), 4);
    TS_CHECK_EQ(static_cast<int>(mixed.size()), 11);
    TS_CHECK_EQ(ty::charCount(""), 0);
    TS_CHECK_EQ(ty::charCount("abc"), 3);

    // [str characterAtIndex:] はコードポイントを返す。範囲外は 0。
    TS_CHECK_EQ(static_cast<int>(ty::charAtIndex(mixed, 0)), static_cast<int>('A'));
    TS_CHECK_EQ(static_cast<int>(ty::charAtIndex(mixed, 1)), 0x3042);  // あ
    TS_CHECK_EQ(static_cast<int>(ty::charAtIndex(mixed, 2)), 0x1F600);  // 😀
    TS_CHECK_EQ(static_cast<int>(ty::charAtIndex(mixed, 3)), 0x3044);   // い
    TS_CHECK_EQ(static_cast<int>(ty::charAtIndex(mixed, 4)), 0);
    TS_CHECK_EQ(static_cast<int>(ty::charAtIndex(mixed, -1)), 0);

    // byteOffsetOfChar は文字インデックス→バイト位置
    TS_CHECK_EQ(ty::byteOffsetOfChar(mixed, 0), static_cast<size_t>(0));
    TS_CHECK_EQ(ty::byteOffsetOfChar(mixed, 1), static_cast<size_t>(1));
    TS_CHECK_EQ(ty::byteOffsetOfChar(mixed, 2), static_cast<size_t>(4));
    TS_CHECK_EQ(ty::byteOffsetOfChar(mixed, 3), static_cast<size_t>(8));
    // 範囲外は末尾
    TS_CHECK_EQ(ty::byteOffsetOfChar(mixed, 4), static_cast<size_t>(11));
    TS_CHECK_EQ(ty::byteOffsetOfChar(mixed, 99), static_cast<size_t>(11));

    // [str substringWithRange:] は文字単位の範囲
    TS_CHECK_EQ(ty::charsInRange(mixed, ty::makeRange(1, 2)), std::string("あ😀"));
    TS_CHECK_EQ(ty::charsInRange(mixed, ty::makeRange(0, 1)), std::string("A"));
    TS_CHECK_EQ(ty::charsInRange(mixed, ty::makeRange(3, 99)), std::string("い"));
    TS_CHECK_EQ(ty::charsInRange(mixed, ty::makeRange(9, 2)), std::string());
    TS_CHECK_EQ(ty::charsInRange(mixed, ty::makeRange(0, 0)), std::string());

    // substringFromIndex: / substringToIndex:
    TS_CHECK_EQ(ty::charsFromIndex(mixed, 1), std::string("あ😀い"));
    TS_CHECK_EQ(ty::charsFromIndex(mixed, 0), mixed);
    TS_CHECK_EQ(ty::charsFromIndex(mixed, 4), std::string());
    TS_CHECK_EQ(ty::charsToIndex(mixed, 2), std::string("Aあ"));
    TS_CHECK_EQ(ty::charsToIndex(mixed, 0), std::string());

    // removeFirstChars / removeLastChars
    TS_CHECK_EQ(ty::removeFirstChars(mixed, 1), std::string("あ😀い"));
    TS_CHECK_EQ(ty::removeLastChars(mixed, 1), std::string("Aあ😀"));

    // コードポイント列との相互変換
    const std::vector<char32_t> points = ty::codepoints(mixed);
    TS_CHECK_EQ(points.size(), static_cast<size_t>(4));
    TS_CHECK_EQ(ty::utf8FromCodepoint(0x1F600), std::string("😀"));

    // 単一文字判定（全角・半角・絵文字いずれも 1 文字）
    TS_CHECK(ty::isSingleChar("あ"));
    TS_CHECK(ty::isSingleChar("😀"));
    TS_CHECK(!ty::isSingleChar("ab"));
}

// -----------------------------------------------------------------------------
// パス操作
// -----------------------------------------------------------------------------
void testPathUtilities() {
    // stringByAppendingPathComponent は区切りの重複を作らない
    TS_CHECK_EQ(ty::stringByAppendingPathComponent("a/b", "c"), std::string("a/b/c"));
    // 成分側の先頭の区切り文字は無視される（Cocoa の -stringByAppendingPathComponent: と同じ）
    TS_CHECK_EQ(ty::stringByAppendingPathComponent("a/b", "/c"), std::string("a/b/c"));
    TS_CHECK_EQ(ty::stringByAppendingPathComponent("", "c"), std::string("c"));
    TS_CHECK_EQ(ty::stringByAppendingPathComponent("/", "c"), std::string("/c"));

    // lastPathComponent は末尾要素（末尾の区切りは無視する）
    TS_CHECK_EQ(ty::lastPathComponent("a/b/c.txt"), std::string("c.txt"));
    TS_CHECK_EQ(ty::lastPathComponent("a/b/"), std::string("b"));
    TS_CHECK_EQ(ty::lastPathComponent("/"), std::string("/"));
    TS_CHECK_EQ(ty::deletingLastPathComponent("a/b/c"), std::string("a/b"));

    // pathExtension / deletingPathExtension
    TS_CHECK_EQ(ty::pathExtension("a/b.txt"), std::string("txt"));
    TS_CHECK_EQ(ty::pathExtension("a/b"), std::string());
    TS_CHECK_EQ(ty::pathExtension("a/.hidden"), std::string());
    TS_CHECK_EQ(ty::deletingPathExtension("a/b.txt"), std::string("a/b"));
    TS_CHECK_EQ(ty::deletingPathExtension("a/b.tar.gz"), std::string("a/b.tar"));
    TS_CHECK_EQ(ty::stringByAppendingPathExtension("a/b", "txt"), std::string("a/b.txt"));
    TS_CHECK_EQ(ty::stringByAppendingPathExtension("a/b", ".txt"), std::string("a/b.txt"));

    // normalizedPath は '\\' を '/' に統一し、重複区切りを畳む
    TS_CHECK_EQ(ty::normalizedPath("a\\b\\\\c"), std::string("a/b/c"));
    TS_CHECK_EQ(ty::normalizedPath("/a//b/"), std::string("/a/b"));
    TS_CHECK_EQ(ty::normalizedPath("C:\\tmp\\x"), std::string("C:/tmp/x"));
    TS_CHECK_EQ(ty::pathSeparator(), '/');

    // standardizingPath は "." と ".." を解決する
    TS_CHECK_EQ(ty::standardizingPath("a/./b/../c"), std::string("a/c"));
    TS_CHECK_EQ(ty::standardizingPath("/../a"), std::string("/a"));
    TS_CHECK_EQ(ty::standardizingPath("a/../../b"), std::string("../b"));

    // pathComponents / isAbsolutePath
    const std::vector<std::string> parts = ty::pathComponents("/a/b");
    TS_CHECK_EQ(parts.size(), static_cast<size_t>(3));
    if (parts.size() == 3) {
        TS_CHECK_EQ(parts[0], std::string("/"));
        TS_CHECK_EQ(parts[2], std::string("b"));
    }
    TS_CHECK(ty::isAbsolutePath("/a"));
    TS_CHECK(!ty::isAbsolutePath("a"));

    // expandingTildeInPath はホームディレクトリを前置する（fake HOME で検証）
    const char* savedHome = std::getenv("HOME");
    const std::string savedHomeValue = savedHome != nullptr ? std::string(savedHome) : std::string();
    TS_CHECK(setEnvironmentVariable("HOME", "/home/tester"));
    TS_CHECK_EQ(ty::expandingTildeInPath("~/work/a.txt"), std::string("/home/tester/work/a.txt"));
    TS_CHECK_EQ(ty::expandingTildeInPath("~"), std::string("/home/tester"));
    // "~user" 形式は未対応（そのまま返す）
    TS_CHECK_EQ(ty::expandingTildeInPath("~tester/a"), std::string("~tester/a"));
    // '~' で始まらないパスは変化しない
    TS_CHECK_EQ(ty::expandingTildeInPath("a/b"), std::string("a/b"));
    TS_CHECK(setEnvironmentVariable("HOME", savedHomeValue.c_str()));

    // Windows 区切りのホームでも '/' に正規化される
    TS_CHECK(setEnvironmentVariable("HOME", "C:\\home\\tester"));
    TS_CHECK_EQ(ty::expandingTildeInPath("~/a"), std::string("C:/home/tester/a"));
    TS_CHECK(setEnvironmentVariable("HOME", savedHomeValue.c_str()));
}

// -----------------------------------------------------------------------------
// 分割・結合・検索・大文字小文字・整形
// -----------------------------------------------------------------------------
void testStringUtilities() {
    const std::vector<std::string> parts = ty::componentsSeparatedByString("a,b,c", ",");
    TS_CHECK_EQ(parts.size(), static_cast<size_t>(3));
    if (parts.size() == 3) {
        TS_CHECK_EQ(parts[0], std::string("a"));
        TS_CHECK_EQ(parts[2], std::string("c"));
    }

    // 区切りが無ければ 1 要素、連続する区切りは空要素になる（NSString と同じ）
    TS_CHECK_EQ(ty::componentsSeparatedByString("abc", ",").size(), static_cast<size_t>(1));
    const std::vector<std::string> empties = ty::componentsSeparatedByString("a,,b", ",");
    TS_CHECK_EQ(empties.size(), static_cast<size_t>(3));
    if (empties.size() == 3) {
        TS_CHECK_EQ(empties[1], std::string());
    }
    // 空の区切りでは分割しない
    TS_CHECK_EQ(ty::componentsSeparatedByString("abc", "").size(), static_cast<size_t>(1));

    TS_CHECK_EQ(ty::componentsJoinedByString({"a", "b", "c"}, "-"), std::string("a-b-c"));
    TS_CHECK_EQ(ty::componentsJoinedByString({}, "-"), std::string());

    // componentsSeparatedByCharactersInString は文字集合で分割する
    const std::vector<std::string> splitted = ty::componentsSeparatedByCharactersInString("a,b;c", ",;");
    TS_CHECK_EQ(splitted.size(), static_cast<size_t>(3));

    // hasPrefix / hasSuffix / containsString
    TS_CHECK(ty::hasPrefix("abcdef", "abc"));
    TS_CHECK(!ty::hasPrefix("abcdef", "bcd"));
    TS_CHECK(ty::hasSuffix("abcdef", "def"));
    TS_CHECK(!ty::hasSuffix("abcdef", "abc"));
    TS_CHECK(ty::containsString("abcdef", "cd"));
    TS_CHECK(!ty::containsString("abcdef", "xy"));

    // indexOfString は「文字インデックス」を返す（バイト位置ではない）
    TS_CHECK_EQ(ty::indexOfString("あいうabc", "a"), 3);
    TS_CHECK_EQ(ty::indexOfString("あいうabc", "abc"), 3);
    TS_CHECK_EQ(ty::indexOfString("😀x", "x"), 1);
    TS_CHECK_EQ(ty::indexOfString("abc", "z"), -1);
    TS_CHECK_EQ(ty::indexOfString("abc", ""), 0);

    // trimmed は前後の空白・改行・全角空白を落とす
    TS_CHECK_EQ(ty::trimmed("  \t\n abc \r\n "), std::string("abc"));
    TS_CHECK_EQ(ty::trimmed("　あ　"), std::string("あ"));
    TS_CHECK_EQ(ty::trimmed("   "), std::string());
    TS_CHECK_EQ(ty::trimmedLeft("  ab  "), std::string("ab  "));
    TS_CHECK_EQ(ty::trimmedRight("  ab  "), std::string("  ab"));

    // lowercase / uppercase は ASCII のみ変換する（原 lowercaseString 相当）
    TS_CHECK_EQ(ty::lowercase("AbC"), std::string("abc"));
    TS_CHECK_EQ(ty::uppercase("AbC"), std::string("ABC"));
    TS_CHECK_EQ(ty::lowercase("ＡＢＣ"), std::string("ＡＢＣ"));

    // compareToString は NSString -compare: 相当
    TS_CHECK(ty::compareToString("a", "b") == ty::ComparisonResult::Ascending);
    TS_CHECK(ty::compareToString("b", "a") == ty::ComparisonResult::Descending);
    TS_CHECK(ty::compareToString("a", "a") == ty::ComparisonResult::Same);

    // format / str
    TS_CHECK_EQ(ty::format("%d/%s", 3, "x"), std::string("3/x"));
    TS_CHECK_EQ(ty::format("%05.2f", 3.14159), std::string("03.14"));
    TS_CHECK_EQ(ty::str("a", 1, 2.5), std::string("a12.5"));
    TS_CHECK_EQ(ty::str(true), std::string("1"));
    // Value は description()（数値なら stringValue と同じ表記）で連結される
    TS_CHECK_EQ(ty::str(ty::Value(3)), std::string("3"));
    TS_CHECK_EQ(ty::str(ty::Value("x")), std::string("x"));
    TS_CHECK_EQ(ty::str(ty::makePoint(1.0, 2.0)), std::string("{1, 2}"));

    // 大文字小文字を無視した比較
    TS_CHECK(ty::equalsIgnoreCase("File.TXT", "file.txt"));
    TS_CHECK(ty::endsWithIgnoreCase("a.BMP", ".bmp"));
    TS_CHECK(!ty::endsWithIgnoreCase("a.bmp", ".png"));
}

// -----------------------------------------------------------------------------
// Shift_JIS <-> UTF-8
// -----------------------------------------------------------------------------
void testSjisConversion() {
    const std::string japanese = "日本語テスト①";  // ① は CP932 の NEC 特殊文字

    // 往復で元に戻る（内部表現は常に UTF-8）
    const std::string sjis = ty::utf8ToSjis(japanese);
    TS_CHECK(!sjis.empty());
    TS_CHECK_EQ(ty::sjisToUtf8(sjis), japanese);
    // 「日本語テスト①」= 全角 7 文字 -> 14 バイト
    TS_CHECK_EQ(sjis.size(), static_cast<size_t>(14));
    TS_CHECK_EQ(ty::sjisLength(sjis), ty::charCount(japanese));
    TS_CHECK_EQ(ty::sjisLength(sjis), 7);
    TS_CHECK(ty::canEncodeToSjis(japanese));

    // 半角カナは CP932 の 1 バイトコード
    const std::string halfWidth = "ｱｲｳｴｵ";
    const std::string halfWidthSjis = ty::utf8ToSjis(halfWidth);
    TS_CHECK_EQ(halfWidthSjis.size(), static_cast<size_t>(5));
    TS_CHECK_EQ(ty::sjisToUtf8(halfWidthSjis), halfWidth);
    TS_CHECK_EQ(static_cast<int>(static_cast<unsigned char>(halfWidthSjis[0])), 0xB1);

    // ASCII はそのまま
    TS_CHECK_EQ(ty::utf8ToSjis("abc"), std::string("abc"));
    TS_CHECK_EQ(ty::sjisToUtf8("abc"), std::string("abc"));

    // CP932 に無い文字は '?' に置換される
    TS_CHECK_EQ(ty::utf8ToSjis("😀"), std::string("?"));
    TS_CHECK(!ty::canEncodeToSjis("😀"));

    // 不正な SJIS バイトは U+FFFD に置換される
    TS_CHECK_EQ(ty::sjisToUtf8("\x82"), std::string("\xEF\xBF\xBD"));

    // 先行バイト判定
    TS_CHECK(ty::isSjisLeadByte(0x82));
    TS_CHECK(ty::isSjisLeadByte(0xE0));
    TS_CHECK(!ty::isSjisLeadByte(0x41));
}

void testCSjisAddition() {
    // 原 TY-NSStringAddition
    const std::string japanese = "日本語";
    const std::string sjis = ty::utf8ToSjis(japanese);

    TS_CHECK_EQ(ty::stringWithCSJISString(sjis.c_str()), japanese);
    TS_CHECK_EQ(ty::stringWithCSJISString(sjis.data(), static_cast<unsigned int>(sjis.size())),
                japanese);
    TS_CHECK_EQ(ty::cSJISString(japanese), sjis);
    TS_CHECK_EQ(ty::cSJISStringLength(japanese), static_cast<unsigned int>(sjis.size()));

    // getCSJISData は終端 NUL を含む
    const ty::Data terminated = ty::getCSJISData(japanese);
    TS_CHECK_EQ(terminated.length(), sjis.size() + 1);
    TS_CHECK_EQ(static_cast<int>(terminated.byteAt(sjis.size())), 0);
    TS_CHECK_EQ(static_cast<int>(terminated.byteAt(0)), 0x93);  // 「日」の先行バイト

    // sjisData は終端なし
    TS_CHECK_EQ(ty::sjisData(japanese).length(), sjis.size());

    // getCSJISString は呼び出し側バッファへ書く
    std::vector<char> buffer(sjis.size() + 1, 'Z');
    ty::getCSJISString(japanese, buffer.data());
    TS_CHECK_EQ(std::string(buffer.data(), sjis.size()), sjis);
    TS_CHECK_EQ(static_cast<int>(buffer[sjis.size()]), 0);

    // substringSJISRange は移植後「文字単位」で切り出す
    TS_CHECK_EQ(ty::substringSJISRange("あいうえお", ty::makeRange(1, 3)), std::string("いうえ"));
    TS_CHECK_EQ(ty::substringSJISRange("あいうえお", ty::makeRange(3, 99)), std::string("えお"));
    TS_CHECK_EQ(ty::substringSJISRange("あいうえお", ty::makeRange(9, 2)), std::string());

    TS_CHECK_EQ(ty::getBackSlashString(), std::string("\\"));
}

// -----------------------------------------------------------------------------
// decodeText（BOM 判定）
// -----------------------------------------------------------------------------
void testDecodeText() {
    // 生バイト列（NUL を含む）を作るためのヘルパ。std::string の const char* 構築は
    // NUL で切れてしまうため、必ず長さ付きで組み立てる。
    const auto makeData = [](const char* bytes, size_t length) {
        return ty::Data(bytes, length);
    };
    const auto makeString = [](const char* bytes, size_t length) {
        return std::string(bytes, length);
    };

    // UTF-8 BOM は取り除かれる（Auto / UTF8 のどちらでも）
    const std::string utf8Bom = std::string("\xEF\xBB\xBF") + "abc";
    TS_CHECK_EQ(ty::decodeText(makeData(utf8Bom.data(), utf8Bom.size())), std::string("abc"));
    TS_CHECK_EQ(ty::decodeText(makeData(utf8Bom.data(), utf8Bom.size()), ty::TextEncoding::UTF8),
                std::string("abc"));

    // BOM 無しの UTF-8 はそのまま
    const std::string utf8Text = "あいう";
    TS_CHECK_EQ(ty::decodeText(makeData(utf8Text.data(), utf8Text.size())), utf8Text);

    // UTF-16LE / UTF-16BE の BOM
    const char utf16le[] = {'\xFF', '\xFE', 'A', '\x00'};
    TS_CHECK_EQ(ty::decodeText(makeData(utf16le, sizeof(utf16le))), std::string("A"));
    const char utf16be[] = {'\xFE', '\xFF', '\x00', 'A'};
    TS_CHECK_EQ(ty::decodeText(makeData(utf16be, sizeof(utf16be))), std::string("A"));

    // BOM 無しで UTF-8 として妥当でないバイト列は Shift_JIS とみなす
    const std::string sjisA = "\x82\xA0";  // 「あ」
    TS_CHECK_EQ(ty::decodeText(makeData(sjisA.data(), sjisA.size())), std::string("あ"));
    TS_CHECK_EQ(ty::decodeText(makeData(sjisA.data(), sjisA.size()), ty::TextEncoding::ShiftJIS),
                std::string("あ"));

    // 空データ
    TS_CHECK_EQ(ty::decodeText(ty::Data()), std::string());
    TS_CHECK_EQ(ty::decodeText(ty::Data(0)), std::string());

    // encodeText は BOM を付けない
    TS_CHECK_EQ(ty::encodeText("あ", ty::TextEncoding::ShiftJIS).asString(), sjisA);
    TS_CHECK_EQ(ty::encodeText("A", ty::TextEncoding::UTF16LE).asString(),
                makeString("A\x00", 2));
    TS_CHECK_EQ(ty::encodeText("A", ty::TextEncoding::UTF16BE).asString(),
                makeString("\x00" "A", 2));
    TS_CHECK_EQ(ty::encodeText("abc", ty::TextEncoding::UTF8).asString(), std::string("abc"));
}

// -----------------------------------------------------------------------------
// CharacterSet（NSCharacterSet 相当）
// -----------------------------------------------------------------------------
void testCharacterSet() {
    const ty::CharacterSet whitespaceAndNewline = ty::CharacterSet::whitespaceAndNewlineCharacterSet();
    TS_CHECK(whitespaceAndNewline.hasMember(U' '));
    TS_CHECK(whitespaceAndNewline.hasMember(U'\n'));
    TS_CHECK(whitespaceAndNewline.hasMember(U'\t'));
    TS_CHECK(whitespaceAndNewline.hasMember(0x3000));  // 全角空白
    TS_CHECK(!whitespaceAndNewline.hasMember(U'a'));

    const ty::CharacterSet whitespace = ty::CharacterSet::whitespaceCharacterSet();
    TS_CHECK(whitespace.hasMember(U' '));
    TS_CHECK(!whitespace.hasMember(U'\n'));  // 改行は含まない

    const ty::CharacterSet newline = ty::CharacterSet::newlineCharacterSet();
    TS_CHECK(newline.hasMember(U'\n'));
    TS_CHECK(newline.hasMember(0x2028));  // LINE SEPARATOR
    TS_CHECK(!newline.hasMember(U' '));

    const ty::CharacterSet alphanumeric = ty::CharacterSet::alphanumericCharacterSet();
    TS_CHECK(alphanumeric.hasMember(U'5'));
    TS_CHECK(alphanumeric.hasMember(U'z'));
    TS_CHECK(alphanumeric.hasMember(0xFF10));  // 全角 '0'
    TS_CHECK(!alphanumeric.hasMember(U'!'));

    const ty::CharacterSet digits = ty::CharacterSet::decimalDigitCharacterSet();
    TS_CHECK(digits.hasMember(U'0'));
    TS_CHECK(digits.hasMember(0xFF15));  // 全角 '5'
    TS_CHECK(!digits.hasMember(U'a'));

    const ty::CharacterSet punctuation = ty::CharacterSet::punctuationCharacterSet();
    TS_CHECK(punctuation.hasMember(U','));
    TS_CHECK(punctuation.hasMember(0x3002));  // 。

    const ty::CharacterSet control = ty::CharacterSet::controlCharacterSet();
    TS_CHECK(control.hasMember(0x01));
    TS_CHECK(control.hasMember(0x7F));
    TS_CHECK(!control.hasMember(U'a'));

    TS_CHECK(ty::CharacterSet::illegalCharacterSet().isEmpty());

    const ty::CharacterSet fullWidthSpace = ty::CharacterSet::fullWidthSpaceCharacterSet();
    TS_CHECK(fullWidthSpace.hasMember(0x3000));
    TS_CHECK(!fullWidthSpace.hasMember(U' '));

    // withCharactersInString / add / remove / union / intersection / invert
    ty::CharacterSet custom = ty::CharacterSet::withCharactersInString("abc");
    TS_CHECK_EQ(custom.count(), static_cast<size_t>(3));
    TS_CHECK(custom.hasMember(U'a'));
    TS_CHECK(custom.hasMember("b"));
    TS_CHECK(!custom.hasMember(U'd'));

    custom.addCharactersInString("d");
    TS_CHECK(custom.hasMember(U'd'));
    custom.removeCharactersInString("a");
    TS_CHECK(!custom.hasMember(U'a'));

    ty::CharacterSet range;
    range.addCharactersInRange(U'0', U'9');
    TS_CHECK_EQ(range.count(), static_cast<size_t>(10));

    ty::CharacterSet united = custom;
    united.formUnion(ty::CharacterSet::withCharactersInString("xy"));
    TS_CHECK(united.hasMember(U'x'));

    ty::CharacterSet intersected = united;
    intersected.formIntersection(ty::CharacterSet::withCharactersInString("bxy"));
    TS_CHECK_EQ(intersected.count(), static_cast<size_t>(3));

    ty::CharacterSet inverted = ty::CharacterSet::withCharactersInString("a");
    inverted.invert();
    TS_CHECK(inverted.hasMember(U'b'));
    TS_CHECK(!inverted.hasMember(U'a'));
}

// -----------------------------------------------------------------------------
// Scanner（NSScanner 相当）
// -----------------------------------------------------------------------------
void testScanner() {
    // scanInt: 先頭の空白は読み飛ばし、数値の直後で止まる
    {
        ty::Scanner scanner("123abc");
        int value = 0;
        TS_CHECK(scanner.scanInt(&value));
        TS_CHECK_EQ(value, 123);
        TS_CHECK_EQ(scanner.scanLocation(), 3);
        TS_CHECK_EQ(scanner.remainingString(), std::string("abc"));
    }
    {
        ty::Scanner scanner("   -42");
        int value = 0;
        TS_CHECK(scanner.scanInt(&value));
        TS_CHECK_EQ(value, -42);
        TS_CHECK_EQ(scanner.scanLocation(), 6);
    }
    {
        ty::Scanner scanner("0x1F");
        int value = 0;
        TS_CHECK(scanner.scanInt(&value));
        TS_CHECK_EQ(value, 31);
        TS_CHECK_EQ(scanner.scanLocation(), 4);
    }
    {
        // 数値が無いときは位置を動かさない
        ty::Scanner scanner("abc");
        int value = 123;
        TS_CHECK(!scanner.scanInt(&value));
        TS_CHECK_EQ(scanner.scanLocation(), 0);
        TS_CHECK_EQ(value, 123);
    }

    // scanDouble / scanFloat
    {
        ty::Scanner scanner("3.5xyz");
        double value = 0.0;
        TS_CHECK(scanner.scanDouble(&value));
        TS_CHECK_NEAR(value, 3.5, 1e-12);
        TS_CHECK_EQ(scanner.scanLocation(), 3);
    }
    {
        ty::Scanner scanner("1e3");
        double value = 0.0;
        TS_CHECK(scanner.scanDouble(&value));
        TS_CHECK_NEAR(value, 1000.0, 1e-9);
        TS_CHECK_EQ(scanner.scanLocation(), 3);
    }
    {
        ty::Scanner scanner("2.5");
        float value = 0.0f;
        TS_CHECK(scanner.scanFloat(&value));
        TS_CHECK_NEAR(static_cast<double>(value), 2.5, 1e-6);
    }

    // scanString
    {
        ty::Scanner scanner("abcdef");
        std::string result;
        TS_CHECK(scanner.scanString("abc", &result));
        TS_CHECK_EQ(result, std::string("abc"));
        TS_CHECK_EQ(scanner.scanLocation(), 3);
        TS_CHECK(!scanner.scanString("abc", &result));  // 位置が進んでいるので不一致
        TS_CHECK(scanner.scanString("def", &result));
        TS_CHECK(scanner.isAtEnd());
    }

    // scanUpToString
    {
        ty::Scanner scanner("abc,def");
        std::string result;
        TS_CHECK(scanner.scanUpToString(",", &result));
        TS_CHECK_EQ(result, std::string("abc"));
        TS_CHECK_EQ(scanner.scanLocation(), 3);
        TS_CHECK(scanner.scanString(",", nullptr));
        TS_CHECK_EQ(scanner.remainingString(), std::string("def"));
    }

    // scanCharactersFromSet / scanUpToCharactersFromSet
    {
        const ty::CharacterSet digits = ty::CharacterSet::decimalDigitCharacterSet();
        ty::Scanner scanner("123abc");
        std::string result;
        TS_CHECK(scanner.scanCharactersFromSet(digits, &result));
        TS_CHECK_EQ(result, std::string("123"));
        TS_CHECK_EQ(scanner.scanLocation(), 3);
        TS_CHECK(!scanner.scanCharactersFromSet(digits, &result));

        ty::Scanner upToScanner("abc1");
        TS_CHECK(upToScanner.scanUpToCharactersFromSet(digits, &result));
        TS_CHECK_EQ(result, std::string("abc"));
        TS_CHECK_EQ(upToScanner.scanLocation(), 3);
    }

    // 空白の自動読み飛ばしは行わない（NSScanner の既定 charactersToBeSkipped は無効）
    {
        ty::Scanner scanner(" a");
        TS_CHECK(!scanner.scanString("a", nullptr));
        std::string skipped;
        TS_CHECK(scanner.scanCharactersFromSet(ty::CharacterSet::whitespaceAndNewlineCharacterSet(),
                                               &skipped));
        TS_CHECK_EQ(skipped, std::string(" "));
        TS_CHECK(scanner.scanString("a", nullptr));
    }

    // setScanLocation は [0, 文字数] に丸める
    {
        ty::Scanner scanner("あいう");
        scanner.setScanLocation(-5);
        TS_CHECK_EQ(scanner.scanLocation(), 0);
        scanner.setScanLocation(999);
        TS_CHECK_EQ(scanner.scanLocation(), 3);
        TS_CHECK(scanner.isAtEnd());
        scanner.setScanLocation(1);
        TS_CHECK_EQ(scanner.remainingString(), std::string("いう"));
        TS_CHECK_EQ(scanner.string(), std::string("あいう"));
    }
}

}  // namespace

int main() {
    ts::setFile("foundation_text_test.cpp");

    TS_RUN(testCharacterIndexing);
    TS_RUN(testPathUtilities);
    TS_RUN(testStringUtilities);
    TS_RUN(testSjisConversion);
    TS_RUN(testCSjisAddition);
    TS_RUN(testDecodeText);
    TS_RUN(testCharacterSet);
    TS_RUN(testScanner);

    return ts::finish();
}
