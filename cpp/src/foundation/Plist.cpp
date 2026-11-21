// =============================================================================
//  ty/foundation/Plist.cpp
//  XML プロパティリストの読み書き（外部ライブラリ非依存の自前実装）。
//
//  原ファイル：
//    source/TYSaveDataCoding.m  … セーブデータは元来 NSArchiver（バイナリ）で
//                                  書き出されていた。移植後はプロパティリスト形式に
//                                  置き換える（docs/PORTING_GUIDE.md §6.8）。
//    source/TYArrayValue.m      … TYArrayValue の NSCoding（数値配列 + NSData）
//    source/TYLoopValue.m       … NSValue による構造体の梱包（Point/Rect 相当）
//
//  対応する XML plist の型:
//    <dict> <array> <string> <integer> <real> <true/> <false/> <data> <date>
//
//  移植メモ（原実装との差異・すべて意図的なもの）:
//    * <integer> → Value(long long)、<real> → Value(double)、
//      <true/>/<false/> → Value(bool)、<data> → Data、<string> → std::string。
//    * <date> は Value に日付型が無いため ISO8601 文字列
//      （"YYYY-MM-DDTHH:MM:SSZ"）の Value(String) として保持する。
//      書き出し時は <date> へそのまま戻すため、往復で文字列は保たれる。
//      （原コードのセーブデータは NSDate を使っていないので実害は無い）
//    * Point / Size / Rect / Set はプロパティリストに型が無いため、予約キー
//      "$ty.point" / "$ty.size" / "$ty.rect" / "$ty.set" **だけ**を持つ辞書として
//      書き出す移植独自の拡張形式を用いる（Coder::encodePoint 等が往復できる）。
//    * Value::None（nil 相当）と Value::Object / Value::ObjectPtr（オブジェクト参照）
//      は表現できない。
//        辞書の値 → そのエントリを書かない（推奨・既定）
//        配列の要素 → "<string></string>"（＝空文字列。要素の位置を保つため）
//      復元後は None → 辞書では欠落、配列では空文字列になる（BEGIN/END の目印に
//      使われている nil は無いため、原セーブデータでは問題にならない）。
//    * パースは決して例外を投げない。壊れた入力・空入力は空 Value（isNone()）を返す。
//      XML 宣言 / DOCTYPE / コメント / 処理命令 / 前後の空白 / UTF-8 BOM は読み飛ばす。
// =============================================================================
#include "foundation/Plist.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "foundation/FileManager.h"

namespace ty {
namespace {

// -----------------------------------------------------------------------------
// 小さな文字ユーティリティ
// -----------------------------------------------------------------------------
inline bool isXmlSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

inline bool isNameChar(char c) {
    const unsigned char u = static_cast<unsigned char>(c);
    return (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') || (u >= '0' && u <= '9') || c == '_' ||
           c == '-' || c == '.' || c == ':';
}

std::string trimmedAscii(const std::string& s) {
    size_t begin = 0;
    size_t end = s.size();
    while (begin < end && isXmlSpace(s[begin])) ++begin;
    while (end > begin && isXmlSpace(s[end - 1])) --end;
    return s.substr(begin, end - begin);
}

std::string asciiLower(const std::string& s) {
    std::string out = s;
    for (char& c : out) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return out;
}

// -----------------------------------------------------------------------------
// base64（<data> 用。RFC 4648 の標準アルファベット）
// -----------------------------------------------------------------------------
constexpr char kBase64Alphabet[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

int base64Value(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

std::string base64Encode(const std::string& input) {
    std::string out;
    out.reserve(((input.size() + 2) / 3) * 4);

    const auto at = [&input](size_t i) {
        return static_cast<unsigned int>(static_cast<unsigned char>(input[i]));
    };

    size_t i = 0;
    while (i + 3 <= input.size()) {
        const unsigned int n = (at(i) << 16) | (at(i + 1) << 8) | at(i + 2);
        out.push_back(kBase64Alphabet[(n >> 18) & 0x3Fu]);
        out.push_back(kBase64Alphabet[(n >> 12) & 0x3Fu]);
        out.push_back(kBase64Alphabet[(n >> 6) & 0x3Fu]);
        out.push_back(kBase64Alphabet[n & 0x3Fu]);
        i += 3;
    }

    const size_t rest = input.size() - i;
    if (rest == 1) {
        const unsigned int n = at(i) << 16;
        out.push_back(kBase64Alphabet[(n >> 18) & 0x3Fu]);
        out.push_back(kBase64Alphabet[(n >> 12) & 0x3Fu]);
        out.push_back('=');
        out.push_back('=');
    } else if (rest == 2) {
        const unsigned int n = (at(i) << 16) | (at(i + 1) << 8);
        out.push_back(kBase64Alphabet[(n >> 18) & 0x3Fu]);
        out.push_back(kBase64Alphabet[(n >> 12) & 0x3Fu]);
        out.push_back(kBase64Alphabet[(n >> 6) & 0x3Fu]);
        out.push_back('=');
    }
    return out;
}

// 失敗したら false（out は未定義）。空白・改行は無視する。
bool base64Decode(const std::string& input, std::string& out) {
    out.clear();
    out.reserve((input.size() / 4) * 3);

    unsigned int accumulator = 0;
    int bits = 0;
    for (const char ch : input) {
        if (ch == '=') break;  // パディング終端
        if (isXmlSpace(ch)) continue;
        const int value = base64Value(ch);
        if (value < 0) return false;
        accumulator = (accumulator << 6) | static_cast<unsigned int>(value);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(static_cast<char>((accumulator >> bits) & 0xFFu));
        }
    }
    return true;
}

// -----------------------------------------------------------------------------
// XML エンティティ
// -----------------------------------------------------------------------------
void appendUtf8(std::string& out, unsigned long cp) {
    if (cp > 0x10FFFFul || (cp >= 0xD800ul && cp <= 0xDFFFul)) cp = 0xFFFDul;  // 不正値は置換文字
    if (cp < 0x80ul) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800ul) {
        out.push_back(static_cast<char>(0xC0u | (cp >> 6)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else if (cp < 0x10000ul) {
        out.push_back(static_cast<char>(0xE0u | (cp >> 12)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    } else {
        out.push_back(static_cast<char>(0xF0u | (cp >> 18)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 12) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | ((cp >> 6) & 0x3Fu)));
        out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
    }
}

// &amp; &lt; &gt; &quot; &apos; と数値参照 &#NN; / &#xHH; を復元する。
// 解釈できない '&' はそのまま残す（壊れた入力でも本文を失わない）。
std::string decodeEntities(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());

    size_t i = 0;
    while (i < raw.size()) {
        const char c = raw[i];
        if (c != '&') {
            out.push_back(c);
            ++i;
            continue;
        }
        const size_t semi = raw.find(';', i + 1);
        if (semi == std::string::npos || semi - i > 12) {
            out.push_back(c);
            ++i;
            continue;
        }
        const std::string entity = raw.substr(i + 1, semi - i - 1);
        bool decoded = true;
        if (entity == "amp") {
            out.push_back('&');
        } else if (entity == "lt") {
            out.push_back('<');
        } else if (entity == "gt") {
            out.push_back('>');
        } else if (entity == "quot") {
            out.push_back('"');
        } else if (entity == "apos") {
            out.push_back('\'');
        } else if (entity.size() > 1 && entity[0] == '#') {
            const bool hex = entity[1] == 'x' || entity[1] == 'X';
            const char* digits = entity.c_str() + (hex ? 2 : 1);
            char* parseEnd = nullptr;
            const unsigned long cp = std::strtoul(digits, &parseEnd, hex ? 16 : 10);
            if (parseEnd == digits) {
                decoded = false;
            } else {
                appendUtf8(out, cp);
            }
        } else {
            decoded = false;
        }
        if (!decoded) {
            out.push_back(c);
            ++i;
            continue;
        }
        i = semi + 1;
    }
    return out;
}

std::string escapeXml(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (const char c : s) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&apos;"; break;
            default: out.push_back(c); break;
        }
    }
    return out;
}

// -----------------------------------------------------------------------------
// 実数表現（往復でビットが変わらない最短の桁数で書く）
// -----------------------------------------------------------------------------
std::string formatReal(double value) {
    if (std::isnan(value)) return "nan";
    if (std::isinf(value)) return value > 0.0 ? "+inf" : "-inf";

    char buffer[64];
    for (int precision = 15; precision <= 17; ++precision) {
        std::snprintf(buffer, sizeof(buffer), "%.*g", precision, value);
        if (std::strtod(buffer, nullptr) == value) return std::string(buffer);
    }
    std::snprintf(buffer, sizeof(buffer), "%.17g", value);
    return std::string(buffer);
}

// -----------------------------------------------------------------------------
// 移植独自の拡張形式（プロパティリストに無い型）
// -----------------------------------------------------------------------------
constexpr char kPointMarker[] = "$ty.point";
constexpr char kSizeMarker[] = "$ty.size";
constexpr char kRectMarker[] = "$ty.rect";
constexpr char kSetMarker[] = "$ty.set";

// 壊れた入力でスタックを食い潰さないための再帰の上限
constexpr int kMaxDepth = 128;

// -----------------------------------------------------------------------------
// PlistParser : 再帰下降パーサ（失敗すると ok() == false）
// -----------------------------------------------------------------------------
class PlistParser {
public:
    explicit PlistParser(const std::string& text) : text_(text) {
        // UTF-8 BOM を読み飛ばす
        if (text_.size() >= 3 && static_cast<unsigned char>(text_[0]) == 0xEF &&
            static_cast<unsigned char>(text_[1]) == 0xBB &&
            static_cast<unsigned char>(text_[2]) == 0xBF) {
            pos_ = 3;
        }
    }

    bool ok() const { return ok_; }

    // トップレベル。末尾の余分な空白は無視する（寛容）。
    Value parseDocument() {
        skipMisc();
        if (!ok_) return Value();
        const Value value = parseValue();
        if (!ok_) return Value();
        skipMisc();
        if (!ok_) return Value();
        return value;
    }

private:
    // --- 基本操作 -------------------------------------------------------------
    void fail() { ok_ = false; }

    bool atEnd() const { return pos_ >= text_.size(); }

    bool startsWith(const char* literal) const {
        const size_t length = std::strlen(literal);
        if (pos_ + length > text_.size()) return false;
        return std::memcmp(text_.data() + pos_, literal, length) == 0;
    }

    // 次が "<name" か（属性・自己終了・'>' のいずれかが続く）
    bool peekTag(const char* name) const {
        const size_t length = std::strlen(name);
        if (pos_ >= text_.size() || text_[pos_] != '<') return false;
        if (pos_ + 1 + length >= text_.size()) return false;
        if (text_.compare(pos_ + 1, length, name) != 0) return false;
        const char after = text_[pos_ + 1 + length];
        return after == '>' || after == '/' || isXmlSpace(after);
    }

    // 次が "</name ...>" か
    bool peekClosingTag(const char* name) const {
        const size_t length = std::strlen(name);
        if (pos_ + 2 + length >= text_.size()) return false;
        if (text_[pos_] != '<' || text_[pos_ + 1] != '/') return false;
        if (text_.compare(pos_ + 2, length, name) != 0) return false;
        const char after = text_[pos_ + 2 + length];
        return after == '>' || after == '/' || isXmlSpace(after);
    }

    bool skipUntil(const char* terminator) {
        const size_t index = text_.find(terminator, pos_);
        if (index == std::string::npos) {
            fail();
            return false;
        }
        pos_ = index + std::strlen(terminator);
        return true;
    }

    // <!DOCTYPE ...> / <![...]> を内部サブセットを考慮しつつ読み飛ばす
    bool skipDeclaration() {
        int bracket = 0;
        size_t i = pos_;
        while (i < text_.size()) {
            const char c = text_[i];
            if (c == '[') {
                ++bracket;
            } else if (c == ']') {
                if (bracket > 0) --bracket;
            } else if (c == '>' && bracket == 0) {
                pos_ = i + 1;
                return true;
            }
            ++i;
        }
        fail();
        return false;
    }

    // 空白・コメント・処理命令・DOCTYPE を読み飛ばす
    void skipMisc() {
        while (pos_ < text_.size()) {
            const char c = text_[pos_];
            if (isXmlSpace(c)) {
                ++pos_;
                continue;
            }
            if (startsWith("<!--")) {
                if (!skipUntil("-->")) return;
                continue;
            }
            if (startsWith("<?")) {
                if (!skipUntil("?>")) return;
                continue;
            }
            if (startsWith("<!")) {
                if (!skipDeclaration()) return;
                continue;
            }
            break;
        }
    }

    // "<name attr=...>" / "<name/>" を読む（属性は読み飛ばす）
    bool readOpenTag(std::string& name, bool& selfClosing) {
        name.clear();
        selfClosing = false;
        if (atEnd() || text_[pos_] != '<') {
            fail();
            return false;
        }
        size_t i = pos_ + 1;
        const size_t nameStart = i;
        while (i < text_.size() && isNameChar(text_[i])) ++i;
        if (i == nameStart) {
            fail();
            return false;
        }
        name.assign(text_, nameStart, i - nameStart);

        char quote = 0;
        bool lastSlash = false;
        while (i < text_.size()) {
            const char c = text_[i];
            if (quote) {
                if (c == quote) quote = 0;
                ++i;
                continue;
            }
            if (c == '"' || c == '\'') {
                quote = c;
                lastSlash = false;
                ++i;
                continue;
            }
            if (c == '>') {
                selfClosing = lastSlash;
                pos_ = i + 1;
                return true;
            }
            if (c == '/') {
                lastSlash = true;
            } else if (!isXmlSpace(c)) {
                lastSlash = false;
            }
            ++i;
        }
        fail();
        return false;
    }

    bool consumeEndTag(const char* name) {
        if (!startsWith("</")) {
            fail();
            return false;
        }
        size_t i = pos_ + 2;
        const size_t nameStart = i;
        while (i < text_.size() && isNameChar(text_[i])) ++i;
        if (text_.compare(nameStart, i - nameStart, name) != 0) {
            fail();
            return false;
        }
        while (i < text_.size() && isXmlSpace(text_[i])) ++i;
        if (i >= text_.size() || text_[i] != '>') {
            fail();
            return false;
        }
        pos_ = i + 1;
        return true;
    }

    // "<name>本文</name>" の本文（エンティティ復元済み）を返す。
    // 失敗時は空文字列を返し ok_ が false になる。
    std::string readTextElement(const char* name) {
        const std::string closeTag = std::string("</") + name;
        const size_t index = text_.find(closeTag, pos_);
        if (index == std::string::npos) {
            fail();
            return std::string();
        }
        const std::string raw = text_.substr(pos_, index - pos_);
        pos_ = index;
        if (!consumeEndTag(name)) return std::string();
        return decodeEntities(raw);
    }

    // --- 値 -------------------------------------------------------------------
    Value parseValue() {
        if (depth_ >= kMaxDepth) {
            fail();
            return Value();
        }
        ++depth_;
        Value value = parseElement();
        --depth_;
        return value;
    }

    Value parseElement() {
        skipMisc();
        if (!ok_ || atEnd() || text_[pos_] != '<') {
            fail();
            return Value();
        }

        std::string name;
        bool selfClosing = false;
        if (!readOpenTag(name, selfClosing)) return Value();

        if (name == "dict") return parseDict(selfClosing);
        if (name == "array") return parseArray(selfClosing);
        if (name == "string") return parseString(selfClosing);
        if (name == "integer") return parseInteger(selfClosing);
        if (name == "real") return parseReal(selfClosing);
        if (name == "true") return parseBoolean(true, selfClosing);
        if (name == "false") return parseBoolean(false, selfClosing);
        if (name == "data") return parseData(selfClosing);
        if (name == "date") return parseDate(selfClosing);
        if (name == "plist") {
            // 入れ子の <plist> は中身をそのまま返す
            if (selfClosing) return Value();
            Value inner = parseValue();
            if (!ok_) return Value();
            skipMisc();
            if (!ok_ || !consumeEndTag("plist")) return Value();
            return inner;
        }

        fail();
        return Value();
    }

    Value parseDict(bool selfClosing) {
        Dictionary dict;
        if (selfClosing) return Value(dict);

        for (;;) {
            skipMisc();
            if (!ok_) return Value();
            if (atEnd()) {
                fail();
                return Value();
            }
            if (peekClosingTag("dict")) {
                if (!consumeEndTag("dict")) return Value();
                break;
            }

            std::string key;
            if (!readKey(key)) return Value();

            const Value item = parseValue();
            if (!ok_) return Value();
            // Value::None は辞書に入れない（XML plist に null は無い）
            if (!item.isNone()) dict.setObjectForKey(item, key);
        }

        return finishDict(dict);
    }

    bool readKey(std::string& key) {
        key.clear();
        std::string name;
        bool selfClosing = false;
        if (!readOpenTag(name, selfClosing)) return false;
        if (name != "key") {
            fail();
            return false;
        }
        if (selfClosing) return true;  // <key/> は空キー
        key = readTextElement("key");
        return ok_;
    }

    Value parseArray(bool selfClosing) {
        Array array;
        if (selfClosing) return Value(array);

        for (;;) {
            skipMisc();
            if (!ok_) return Value();
            if (atEnd()) {
                fail();
                return Value();
            }
            if (peekClosingTag("array")) {
                if (!consumeEndTag("array")) return Value();
                break;
            }
            const Value item = parseValue();
            if (!ok_) return Value();
            array.addObject(item);
        }
        return Value(array);
    }

    Value parseString(bool selfClosing) {
        if (selfClosing) return Value(std::string());
        return Value(readTextElement("string"));
    }

    Value parseInteger(bool selfClosing) {
        if (selfClosing) return Value(static_cast<long long>(0));
        const std::string text = trimmedAscii(readTextElement("integer"));
        if (!ok_) return Value();
        // 10 進のみ（"010" を 8 進として解釈しないため base 0 は使わない）
        return Value(static_cast<long long>(std::strtoll(text.c_str(), nullptr, 10)));
    }

    Value parseReal(bool selfClosing) {
        if (selfClosing) return Value(0.0);
        const std::string text = trimmedAscii(readTextElement("real"));
        if (!ok_) return Value();
        return Value(std::strtod(text.c_str(), nullptr));
    }

    Value parseBoolean(bool value, bool selfClosing) {
        if (!selfClosing && !consumeEndTag(value ? "true" : "false")) return Value();
        return Value(value);
    }

    Value parseData(bool selfClosing) {
        if (selfClosing) return Value(Data());
        const std::string encoded = readTextElement("data");
        if (!ok_) return Value();
        std::string bytes;
        if (!base64Decode(encoded, bytes)) {
            fail();
            return Value();
        }
        return Value(Data(bytes.data(), bytes.size()));
    }

    Value parseDate(bool selfClosing) {
        if (selfClosing) return Value(std::string());
        // 移植メモ参照：日付は ISO8601 文字列の Value(String) として保持する
        return Value(trimmedAscii(readTextElement("date")));
    }

    // 移植独自形式（$ty.* マーカー辞書）を元の型へ戻す
    Value finishDict(const Dictionary& dict) {
        if (dict.containsKey(kPointMarker)) {
            const Array values = dict.objectForKey(kPointMarker).arrayValue();
            if (values.count() < 2) return Value(zeroPoint());
            return Value(makePoint(values.objectAtIndex(0).doubleValue(),
                                   values.objectAtIndex(1).doubleValue()));
        }
        if (dict.containsKey(kSizeMarker)) {
            const Array values = dict.objectForKey(kSizeMarker).arrayValue();
            if (values.count() < 2) return Value(zeroSize());
            return Value(makeSize(values.objectAtIndex(0).doubleValue(),
                                  values.objectAtIndex(1).doubleValue()));
        }
        if (dict.containsKey(kRectMarker)) {
            const Array values = dict.objectForKey(kRectMarker).arrayValue();
            if (values.count() < 4) return Value(zeroRect());
            return Value(makeRect(values.objectAtIndex(0).doubleValue(),
                                  values.objectAtIndex(1).doubleValue(),
                                  values.objectAtIndex(2).doubleValue(),
                                  values.objectAtIndex(3).doubleValue()));
        }
        if (dict.containsKey(kSetMarker)) {
            Set set;
            for (const Value& item : dict.objectForKey(kSetMarker).arrayValue()) {
                set.addObject(item);
            }
            return Value(set);
        }
        return Value(dict);
    }

    const std::string& text_;
    size_t pos_ = 0;
    int depth_ = 0;
    bool ok_ = true;
};

// -----------------------------------------------------------------------------
// 書き出し
// -----------------------------------------------------------------------------
void appendIndent(std::string& out, int depth) {
    if (depth > 0) out.append(static_cast<size_t>(depth) * 4, ' ');
}

void writeValueTo(std::string& out, const Value& value, int depth);

// プロパティリストで表現できる値か。
// None（nil 相当）と、オブジェクト参照（非所有 Object / 所有 ObjectPtr）は書けない。
bool isSerializableValue(const Value& value) {
    const Value::Type type = value.type();
    return type != Value::Type::None && type != Value::Type::Object && type != Value::Type::ObjectPtr;
}

void writeRealArray(std::string& out, const double* values, int count, int depth) {
    out += "<array>\n";
    for (int i = 0; i < count; ++i) {
        appendIndent(out, depth + 1);
        out += "<real>";
        out += formatReal(values[i]);
        out += "</real>\n";
    }
    appendIndent(out, depth);
    out += "</array>";
}

// $ty.point / $ty.size / $ty.rect 形式（マーカーキー 1 つだけの辞書）
void writeGeometry(std::string& out, const char* marker, const double* values, int count, int depth) {
    out += "<dict>\n";
    appendIndent(out, depth + 1);
    out += "<key>";
    out += marker;
    out += "</key>\n";
    appendIndent(out, depth + 1);
    writeRealArray(out, values, count, depth + 1);
    out += "\n";
    appendIndent(out, depth);
    out += "</dict>";
}

void writeDict(std::string& out, const Dictionary& dict, int depth) {
    out += "<dict>\n";
    for (const auto& entry : dict) {
        // nil 相当（None）とオブジェクト参照は辞書に書かない（推奨の既定動作）
        if (!isSerializableValue(entry.second)) continue;
        appendIndent(out, depth + 1);
        out += "<key>";
        out += escapeXml(entry.first);
        out += "</key>\n";
        appendIndent(out, depth + 1);
        writeValueTo(out, entry.second, depth + 1);
        out += "\n";
    }
    appendIndent(out, depth);
    out += "</dict>";
}

void writeArray(std::string& out, const Array& array, int depth) {
    out += "<array>\n";
    for (const Value& item : array) {
        appendIndent(out, depth + 1);
        // None / Object は空文字列にして要素の位置を保つ
        writeValueTo(out, item, depth + 1);
        out += "\n";
    }
    appendIndent(out, depth);
    out += "</array>";
}

void writeValueTo(std::string& out, const Value& value, int depth) {
    switch (value.type()) {
        case Value::Type::None:
        case Value::Type::Object:
        case Value::Type::ObjectPtr:
            // 表現できない値は空文字列（配列の位置合わせ・辞書では writeDict が除外）
            out += "<string></string>";
            return;
        case Value::Type::Bool:
            out += value.boolValue() ? "<true/>" : "<false/>";
            return;
        case Value::Type::Int:
            out += "<integer>";
            out += std::to_string(value.longLongValue());
            out += "</integer>";
            return;
        case Value::Type::Float:
            out += "<real>";
            out += formatReal(value.doubleValue());
            out += "</real>";
            return;
        case Value::Type::String:
            out += "<string>";
            out += escapeXml(value.stringRef());
            out += "</string>";
            return;
        case Value::Type::Data:
            out += "<data>";
            out += base64Encode(value.dataValue().asString());
            out += "</data>";
            return;
        case Value::Type::Point: {
            const Point p = value.pointValue();
            const double values[2] = {p.x, p.y};
            writeGeometry(out, kPointMarker, values, 2, depth);
            return;
        }
        case Value::Type::Size: {
            const Size s = value.sizeValue();
            const double values[2] = {s.width, s.height};
            writeGeometry(out, kSizeMarker, values, 2, depth);
            return;
        }
        case Value::Type::Rect: {
            const Rect r = value.rectValue();
            const double values[4] = {r.origin.x, r.origin.y, r.size.width, r.size.height};
            writeGeometry(out, kRectMarker, values, 4, depth);
            return;
        }
        case Value::Type::Array:
            writeArray(out, value.arrayValue(), depth);
            return;
        case Value::Type::Dict:
            writeDict(out, value.dictValue(), depth);
            return;
        case Value::Type::Set: {
            const Set set = value.setValue();
            out += "<dict>\n";
            appendIndent(out, depth + 1);
            out += "<key>";
            out += kSetMarker;
            out += "</key>\n";
            appendIndent(out, depth + 1);
            writeArray(out, set.allObjects(), depth + 1);
            out += "\n";
            appendIndent(out, depth);
            out += "</dict>";
            return;
        }
        default:
            // 将来 Value::Type が増えた場合の保険。表現方法が無い値は空文字列にする。
            out += "<string></string>";
            return;
    }
}

}  // namespace

// -----------------------------------------------------------------------------
// 公開 API
// -----------------------------------------------------------------------------
Value parsePlist(const std::string& text) {
    // 壊れた入力でも例外を外へ出さない
    try {
        PlistParser parser(text);
        return parser.parseDocument();
    } catch (...) {
        return Value();
    }
}

Value parsePlistFile(const std::string& path) {
    try {
        const Data data = file::readData(path);
        if (data.isNone() || data.length() == 0) return Value();
        return parsePlist(data.asString());
    } catch (...) {
        return Value();
    }
}

std::string plistToString(const Value& value) {
    std::string out;
    out.reserve(256);
    out += "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out += "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
           "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n";
    out += "<plist version=\"1.0\">\n";
    appendIndent(out, 1);
    writeValueTo(out, value, 1);
    out += "\n</plist>\n";
    return out;
}

bool writePlistFile(const Value& value, const std::string& path) {
    try {
        const std::string text = plistToString(value);
        const Data data(text.data(), text.size());
        return file::writeData(data, path, true);
    } catch (...) {
        return false;
    }
}

bool looksLikePlist(const std::string& text) {
    size_t index = 0;
    // UTF-8 BOM
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF) {
        index = 3;
    }
    while (index < text.size() && isXmlSpace(text[index])) ++index;
    if (index >= text.size() || text[index] != '<') return false;

    const std::string lower = asciiLower(text.substr(index));
    return lower.find("<plist") != std::string::npos ||
           lower.find("<!doctype plist") != std::string::npos;
}

Dictionary dictionaryWithContentsOfFile(const std::string& path) {
    const Value value = parsePlistFile(path);
    return value.isDict() ? value.dictValue() : Dictionary();
}

}  // namespace ty
