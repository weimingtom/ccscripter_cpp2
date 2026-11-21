// =============================================================================
//  ty/TYScriptData.cpp
//  移植元：source/TYScriptData.h（原 .m は @implementation だけの空ファイル）
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  原 TYScriptData.h の @interface にはインスタンス変数が無く、実装も
//  空だった。実際のスクリプト読み込み（nscript.dat の XOR 解除・SJIS デコード・
//  行分割・ラベル辞書作成）は TYScriptEngine.m の
//  -initWithContentsOfFile: に直接書かれていた。本ファイルはその処理を
//  TYScriptData.h の宣言（initWithDirectory: / initWithTextFiles: /
//  initWithEncodingFile: / lineOfLabel / lineOfInstantLabelWithNowLine:reverse: /
//  stringAtIndex: / dataAtIndex:）に合わせて切り出したもの。
//
//  ヘッダにメンバ変数が無いため、スクリプトデータは「プロセス内で 1 つ」の
//  共有状態（ファイルスコープの static）として保持する。これは原エンジンが
//  ScriptArray / labelDict を共有エンジンのインスタンス変数として 1 つだけ
//  持っていた構成に対応する。
//
//  読み込み優先順位（initWithDirectory:）:
//    1. ディレクトリ内の encoding.plist（ファイルとエンコーディングの指定）
//    2. nscript.dat（各バイトを 132 で XOR した暗号化スクリプト）
//    3. 0.txt, 1.txt, 2.txt … （暗号化されていないテキスト。連番を連結）
//    4. ディレクトリ内の *.txt（名前順に連結）
//  path がファイル1個を指す場合は、拡張子 .plist ならエンコーディングファイル、
//  ファイル名が nscript.dat なら暗号化スクリプト、それ以外はテキストファイル
//  として読み込む。
//
//  encoding.plist（エンコーディングファイル）の形式:
//    <dict>
//      <key>encoding</key><string>Shift_JIS</string>   <!-- 既定エンコーディング -->
//      <key>files</key>
//      <array>
//        <string>0.txt</string>
//        <dict><key>path</key><string>1.txt</string>
//              <key>encoding</key><string>UTF-8</string></dict>
//      </array>
//    </dict>
//  ルートが配列だけ、あるいは path/file 付きの辞書 1 個でも受け付ける。
// =============================================================================
#include "TYScriptData.h"

#include <algorithm>
#include <string>
#include <vector>

#include "TYScriptStream.h"
#include "foundation/Encoding.h"
#include "foundation/FileManager.h"
#include "foundation/Plist.h"
#include "foundation/StringUtil.h"

namespace ty {

namespace {

// -----------------------------------------------------------------------------
// 共有状態（原エンジンの ScriptArray / labelDict に相当）
// -----------------------------------------------------------------------------
Ptr<TYScriptStream> sStream;   // 行データ（1 行 = 内部バッファ内の NUL 終端文字列）
Dictionary sLabelDict;         // "*" + 小文字ラベル名 → 行番号
std::string sSourceDirectory;  // 読み込み元ディレクトリ
bool sLoaded = false;

// 暗号化された nscript.dat の XOR キー（原 TYScriptEngine.m と同じ 132）
constexpr uint8_t kNScripterXorKey = 132;

// テキストファイル同士の連結に挟む改行（原エンジンと同じ CRLF）
constexpr char kJoinNewLine[] = "\r\n";

// エンコーディング名 → TextEncoding
TextEncoding encodingFromName(const std::string& name) {
    const std::string lowered = lowercase(trimmed(name));

    if (lowered.empty() || lowered == "auto") return TextEncoding::Auto;
    if (lowered == "utf-8" || lowered == "utf8") return TextEncoding::UTF8;
    if (lowered == "utf-16" || lowered == "utf16" || lowered == "utf-16le" || lowered == "utf16le") {
        return TextEncoding::UTF16LE;
    }
    if (lowered == "utf-16be" || lowered == "utf16be") return TextEncoding::UTF16BE;
    if (lowered == "shift_jis" || lowered == "shift-jis" || lowered == "sjis" || lowered == "cp932" ||
        lowered == "japanese" || lowered == "windows-31j") {
        return TextEncoding::ShiftJIS;
    }
    return TextEncoding::Auto;
}

// -----------------------------------------------------------------------------
// 文字判定（原 NSCharacterSet whitespaceAndNewlineCharacterSet / varNameCharacterSet）
// -----------------------------------------------------------------------------
// 行頭の空白を読み飛ばし、バイト位置を返す。全角空白 (U+3000 = E3 80 80) も空白扱い。
size_t skipWhitespace(const std::string& line, size_t position) {
    while (position < line.size()) {
        const unsigned char byte = static_cast<unsigned char>(line[position]);
        if (byte == ' ' || byte == '\t' || byte == '\r' || byte == '\n' || byte == '\v' ||
            byte == '\f') {
            position++;
            continue;
        }
        // 全角空白
        if (byte == 0xE3 && position + 2 < line.size() &&
            static_cast<unsigned char>(line[position + 1]) == 0x80 &&
            static_cast<unsigned char>(line[position + 2]) == 0x80) {
            position += 3;
            continue;
        }
        break;
    }
    return position;
}

// 原 varNameCharacterSet（alphanumeric + '_'）相当。
// 移植後は UTF-8 なので、マルチバイト文字（0x80 以上）も変数名の一部とみなす。
bool isVarNameByte(unsigned char byte) {
    return (byte >= '0' && byte <= '9') || (byte >= 'a' && byte <= 'z') ||
           (byte >= 'A' && byte <= 'Z') || byte == '_' || byte >= 0x80;
}

// -----------------------------------------------------------------------------
// ラベル辞書作成（原 -initWithContentsOfFile: のラベル辞書作成ループ）
//   行頭の空白を飛ばし、'*' で始まる行の「変数名文字列」を小文字化して
//   "*name" をキーに行番号を記録する。
// -----------------------------------------------------------------------------
void buildLabelDict() {
    sLabelDict = Dictionary();
    if (!sStream) return;

    const int lineCount = sStream->lineCount();
    for (int line = 0; line < lineCount; line++) {
        const std::string text = sStream->stringAtIndex(line);
        size_t position = skipWhitespace(text, 0);
        if (position >= text.size() || text[position] != '*') continue;

        position++;  // '*' を飛ばす
        std::string name;
        while (position < text.size() &&
               isVarNameByte(static_cast<unsigned char>(text[position]))) {
            name += text[position];
            position++;
        }
        if (name.empty()) continue;

        sLabelDict.setObjectForKey(Value(line), "*" + lowercase(name));
    }
}

// -----------------------------------------------------------------------------
// 指定プレフィックス（"*" または "~"）で始まる行を走査する。
//   原 -labeljump:fromLine:reverse: と同じ判定:
//     行頭の空白を飛ばして prefix で始まり、その直後が行末か空白であること。
//   requireDelimiter が false の場合は「prefix で始まる」だけで一致とする
//   （'*' の直後にはラベル名が続くため、区切りを要求してはいけない）。
//   見つからなければ -1。
// -----------------------------------------------------------------------------
int findLabelLine(const std::string& prefix, int nowLine, bool reverse, bool requireDelimiter) {
    if (!sStream) return -1;

    const int lineCount = sStream->lineCount();

    if (!reverse) {
        if (nowLine < 0) nowLine = 0;
        for (int line = nowLine; line < lineCount; line++) {
            const std::string text = sStream->stringAtIndex(line);
            size_t position = skipWhitespace(text, 0);
            if (position + prefix.size() > text.size()) continue;
            if (text.compare(position, prefix.size(), prefix) != 0) continue;

            if (!requireDelimiter) return line;

            position += prefix.size();
            if (position >= text.size()) return line;                    // 行末
            if (skipWhitespace(text, position) > position) return line;  // 直後が空白
        }
        return -1;
    }

    if (nowLine >= lineCount) nowLine = lineCount - 1;
    for (int line = nowLine; line >= 0; line--) {
        const std::string text = sStream->stringAtIndex(line);
        size_t position = skipWhitespace(text, 0);
        if (position + prefix.size() > text.size()) continue;
        if (text.compare(position, prefix.size(), prefix) != 0) continue;

        if (!requireDelimiter) return line;

        position += prefix.size();
        if (position >= text.size()) return line;
        if (skipWhitespace(text, position) > position) return line;
    }
    return -1;
}

// -----------------------------------------------------------------------------
// nscript.dat（XOR 132 で暗号化されている）を読み込む
// -----------------------------------------------------------------------------
bool loadNScripterData(const std::string& path) {
    Data data = Data::withContentsOfFile(path);
    if (data.length() == 0) return false;

    // 各バイトを 132 による XOR で変換（原 TYScriptEngine.m と同じ処理）
    uint8_t* bytes = data.mutableBytes();
    const size_t length = data.length();
    for (size_t i = 0; i < length; i++) {
        bytes[i] = static_cast<uint8_t>(bytes[i] ^ kNScripterXorKey);
    }

    // Shift_JIS のバイト列を TYScriptStream が decodeText で UTF-8 にする
    sStream = TYScriptStream::streamWithData(data);
    return true;
}

// -----------------------------------------------------------------------------
// テキストファイルを 1 本読み、UTF-8 テキストとして out へ連結する
// -----------------------------------------------------------------------------
bool appendTextFile(const std::string& path, TextEncoding encoding, std::string& out) {
    if (!file::exists(path)) return false;

    const Data data = Data::withContentsOfFile(path);
    if (data.length() == 0) {
        // 空ファイルも「読めた」ものとして扱う（原実装と同じ）
        out.append(kJoinNewLine);
        return true;
    }

    out += decodeText(data, encoding);
    out.append(kJoinNewLine);
    return true;
}

// エンコーディングファイルの 1 エントリ（ファイルパス + エンコーディング）
struct EncodingEntry {
    std::string path;
    TextEncoding encoding = TextEncoding::Auto;
};

// エントリ（文字列 or 辞書）を解釈する
bool parseEncodingEntry(const Value& entry, TextEncoding defaultEncoding, const std::string& base,
                        EncodingEntry& result) {
    if (entry.isString()) {
        result.path = entry.stringValue();
        result.encoding = defaultEncoding;
    } else if (entry.isDict()) {
        const Dictionary dict = entry.dictValue();
        const Value path = dict.objectForKey("path");
        const Value file = dict.objectForKey("file");
        if (path.isString()) {
            result.path = path.stringValue();
        } else if (file.isString()) {
            result.path = file.stringValue();
        } else {
            return false;
        }
        const Value encoding = dict.objectForKey("encoding");
        result.encoding = encoding.isString() ? encodingFromName(encoding.stringValue())
                                              : defaultEncoding;
    } else {
        return false;
    }

    if (result.path.empty()) return false;

    // 相対パスはエンコーディングファイルのディレクトリ基準で解決する
    if (!isAbsolutePath(result.path)) {
        result.path = stringByAppendingPathComponent(base, result.path);
    }
    return true;
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 -initWithDirectory:（public initializer）
//  失敗しても「空のスクリプトデータ」として成立させる（原実装は nil を返したが、
//  移植後のコンストラクタは失敗を返せないため。成否は stringAtIndex: で判定できる）。
// -----------------------------------------------------------------------------
TYScriptData::TYScriptData(const std::string& path) { initFromDirectory(path); }

// -----------------------------------------------------------------------------
// 原 -initWithTextFiles:（テキストファイル群を連結して読み込む）
// -----------------------------------------------------------------------------
Ptr<TYScriptData> TYScriptData::scriptDataWithTextFiles(const Array& pathArray) {
    auto data = make<TYScriptData>();
    if (!data->initFromTextFiles(pathArray)) return nullptr;
    return data;
}

// -----------------------------------------------------------------------------
// 原 -initWithEncodingFile:（ファイルとエンコーディングを記述した plist）
// -----------------------------------------------------------------------------
Ptr<TYScriptData> TYScriptData::scriptDataWithEncodingFile(const std::string& path) {
    auto data = make<TYScriptData>();
    if (!data->initFromEncodingFile(path)) return nullptr;
    return data;
}

// -----------------------------------------------------------------------------
// 原 -initWithDirectory:
//   ディレクトリ（またはスクリプトファイル 1 個）からスクリプトを読み込む。
// -----------------------------------------------------------------------------
bool TYScriptData::initFromDirectory(const std::string& path) {
    sStream.reset();
    sLabelDict = Dictionary();
    sSourceDirectory = path;
    sLoaded = false;

    if (path.empty()) return false;

    // --- ファイル 1 個を指している場合 ---------------------------------------
    if (file::exists(path) && !file::isDirectory(path)) {
        // ファイル 1 個の場合は、そのファイルの親ディレクトリを基準にする
        sSourceDirectory = deletingLastPathComponent(path);

        if (equalsIgnoreCase(pathExtension(path), "plist")) {
            return initFromEncodingFile(path);
        }
        if (equalsIgnoreCase(lastPathComponent(path), "nscript.dat")) {
            if (!loadNScripterData(path)) return false;
            buildLabelDict();
            sLoaded = true;
            return true;
        }
        Array files;
        files.addObject(Value(path));
        return initFromTextFiles(files);
    }

    if (!file::isDirectory(path)) return false;

    // --- 1. encoding.plist（明示的なファイル・エンコーディング指定）-----------
    const std::string encodingFile = stringByAppendingPathComponent(path, "encoding.plist");
    if (file::exists(encodingFile)) {
        if (initFromEncodingFile(encodingFile)) return true;
    }

    // --- 2. nscript.dat（暗号化スクリプト）-----------------------------------
    const std::string nscripterData = stringByAppendingPathComponent(path, "nscript.dat");
    if (file::exists(nscripterData)) {
        if (!loadNScripterData(nscripterData)) return false;
        buildLabelDict();
        sLoaded = true;
        return true;
    }

    // --- 3. 0.txt, 1.txt, … の連番ファイル -----------------------------------
    Array numberedFiles;
    for (int index = 0;; index++) {
        const std::string candidate =
            stringByAppendingPathComponent(path, std::to_string(index) + ".txt");
        if (!file::exists(candidate)) break;
        numberedFiles.addObject(Value(candidate));
    }
    if (numberedFiles.count() > 0) {
        return initFromTextFiles(numberedFiles);
    }

    // --- 4. ディレクトリ内の *.txt（名前順）-----------------------------------
    const std::vector<std::string> textFiles = file::filesWithExtension(path, "txt");
    if (textFiles.empty()) return false;

    Array files;
    for (const std::string& filePath : textFiles) files.addObject(Value(filePath));
    return initFromTextFiles(files);
}

// -----------------------------------------------------------------------------
// 原 -initWithTextFiles:
//   各ファイルを UTF-8 にデコードして CRLF で連結し、1 本のストリームにする。
//   （原実装はバイト列のまま連結してから SJIS としてデコードしていた。
//     移植後はファイルごとにエンコーディングを自動判定できるよう、
//     デコードしてから連結する。結果は原実装と同じ行分割になる）
// -----------------------------------------------------------------------------
bool TYScriptData::initFromTextFiles(const Array& pathArray) {
    if (pathArray.count() == 0) return false;

    std::string merged;
    bool anyLoaded = false;

    for (const Value& value : pathArray) {
        const std::string path = value.stringValue();
        if (path.empty()) continue;
        if (appendTextFile(path, TextEncoding::Auto, merged)) anyLoaded = true;
    }

    if (!anyLoaded) return false;

    sStream = TYScriptStream::streamWithData(Data(merged.data(), merged.size()));
    buildLabelDict();
    sLoaded = true;
    return true;
}

// -----------------------------------------------------------------------------
// 原 -initWithEncodingFile:
//   ファイルパスとエンコーディングを列挙したプロパティリストを読み、
//   その指定に従ってテキストファイル群を連結する。
// -----------------------------------------------------------------------------
bool TYScriptData::initFromEncodingFile(const std::string& path) {
    const Value root = parsePlistFile(path);
    if (root.isNone()) return false;

    TextEncoding defaultEncoding = TextEncoding::Auto;
    Array entries;

    if (root.isDict()) {
        const Dictionary dict = root.dictValue();

        const Value encoding = dict.objectForKey("encoding");
        if (encoding.isString()) defaultEncoding = encodingFromName(encoding.stringValue());

        const Value files = dict.objectForKey("files");
        if (files.isArray()) {
            entries = files.arrayValue();
        } else {
            // path/file 付きの辞書 1 個だけでも受け付ける
            entries.addObject(root);
        }
    } else if (root.isArray()) {
        entries = root.arrayValue();
    } else if (root.isString()) {
        entries.addObject(root);
    } else {
        return false;
    }

    const std::string parent = deletingLastPathComponent(path);
    const std::string base = parent.empty() ? sSourceDirectory : parent;

    std::string merged;
    bool anyLoaded = false;

    for (const Value& entry : entries) {
        EncodingEntry parsed;
        if (!parseEncodingEntry(entry, defaultEncoding, base, parsed)) continue;
        if (appendTextFile(parsed.path, parsed.encoding, merged)) anyLoaded = true;
    }

    if (!anyLoaded) return false;

    sStream = TYScriptStream::streamWithData(Data(merged.data(), merged.size()));
    buildLabelDict();
    sLoaded = true;
    return true;
}

// -----------------------------------------------------------------------------
// 原 -lineOfLabel
//
//  原ヘッダの宣言は引数を取らないが、原 .m が空で実装が現存しないため、
//  ここでは「スクリプト先頭から最初のラベル定義行（'*' で始まる行）」を返す。
//  ラベル名を指定した検索は lineOfInstantLabelWithNowLine:reverse: と
//  ラベル辞書（labelDict 相当）で行う。
//  見つからなければ -1（原エンジンはラベル未発見時に例外を投げていたが、
//  移植後は呼び出し側が判定できるよう -1 を返す）。
// -----------------------------------------------------------------------------
int TYScriptData::lineOfLabel() { return findLabelLine("*", 0, false, false); }

// -----------------------------------------------------------------------------
// 原 -lineOfInstantLabelWithNowLine:reverse:
//   インスタントラベル "~" を nowLine から前後に探す。
//   （原エンジンの -labeljump:fromLine:reverse: を "~" について行うのと同じ）
//   見つからなければ -1。
// -----------------------------------------------------------------------------
int TYScriptData::lineOfInstantLabelWithNowLine(int nowLine, bool reverse) {
    if (!sLoaded && !sStream) return -1;
    return findLabelLine("~", nowLine, reverse, true);
}

// -----------------------------------------------------------------------------
// 原 -stringAtIndex:
//   行を UTF-8 文字列として返す。範囲外は nil（空 Value）。
// -----------------------------------------------------------------------------
Value TYScriptData::stringAtIndex(int aInt) {
    if (!sStream) return Value();
    if (aInt < 0 || aInt >= sStream->lineCount()) return Value();

    return Value(sStream->stringAtIndex(aInt));
}

// -----------------------------------------------------------------------------
// 原 -dataAtIndex:
//   行の生バイト列を Data として返す（移植後はデコード済みの UTF-8 バイト列）。
//   範囲外は nil（空 Value）。
// -----------------------------------------------------------------------------
Value TYScriptData::dataAtIndex(int aInt) {
    if (!sStream) return Value();
    if (aInt < 0 || aInt >= sStream->lineCount()) return Value();

    return sStream->objectAtIndex(aInt);
}

}  // namespace ty
