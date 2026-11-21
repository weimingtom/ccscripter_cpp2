// =============================================================================
//  ty/foundation/StringUtil.cpp
//  移植元：source/TY-NSStringAddition.m（カテゴリ NSString(TY_NSStringAddition) 相当）
//         および原コード各所で使われていた NSString のユーティリティ操作。
//
//  文字列はすべて UTF-8。文字単位の操作（[str length] / -characterAtIndex: /
//  -substringWithRange: 相当）はコードポイント単位で行う。
//  不正な UTF-8 バイト列は U+FFFD を 1 文字として扱う（例外は投げない）。
// =============================================================================
#include "foundation/StringUtil.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace ty {
namespace {

constexpr char32_t kReplacementChar = 0xFFFD;

// -----------------------------------------------------------------------------
// UTF-8 デコード
// -----------------------------------------------------------------------------

// offset 位置の 1 文字をデコードし *out に格納する。消費したバイト数（1〜4）を返す。
// 不正なバイト列・切り詰められたバイト列は U+FFFD とし、1 バイトだけ消費する。
size_t decodeUtf8(const std::string& s, size_t offset, char32_t* out) {
    if (offset >= s.size()) {
        *out = kReplacementChar;
        return 0;
    }
    const unsigned char b0 = static_cast<unsigned char>(s[offset]);
    if (b0 < 0x80) {
        *out = static_cast<char32_t>(b0);
        return 1;
    }

    size_t continuation = 0;
    char32_t cp = 0;
    if ((b0 & 0xE0) == 0xC0) {
        continuation = 1;
        cp = static_cast<char32_t>(b0 & 0x1F);
    } else if ((b0 & 0xF0) == 0xE0) {
        continuation = 2;
        cp = static_cast<char32_t>(b0 & 0x0F);
    } else if ((b0 & 0xF8) == 0xF0) {
        continuation = 3;
        cp = static_cast<char32_t>(b0 & 0x07);
    } else {
        // 単独の継続バイト（0x80-0xBF）や 0xF8 以上は不正
        *out = kReplacementChar;
        return 1;
    }

    if (offset + continuation >= s.size()) {
        *out = kReplacementChar;
        return 1;
    }
    for (size_t i = 1; i <= continuation; ++i) {
        const unsigned char b = static_cast<unsigned char>(s[offset + i]);
        if ((b & 0xC0) != 0x80) {
            *out = kReplacementChar;
            return 1;
        }
        cp = (cp << 6) | static_cast<char32_t>(b & 0x3F);
    }

    // overlong 表現・サロゲート・範囲外は不正
    static const char32_t kMinForLength[4] = {0x0, 0x80, 0x800, 0x10000};
    if (cp < kMinForLength[continuation] || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
        *out = kReplacementChar;
        return 1;
    }
    *out = cp;
    return continuation + 1;
}

// デコード済みの 1 文字（バイト位置つき）
struct CharUnit {
    char32_t cp;
    size_t offset;  // バイト位置
    size_t length;  // バイト長
};

std::vector<CharUnit> splitChars(const std::string& s) {
    std::vector<CharUnit> units;
    units.reserve(s.size());
    size_t pos = 0;
    while (pos < s.size()) {
        char32_t cp = kReplacementChar;
        const size_t len = decodeUtf8(s, pos, &cp);
        if (len == 0) break;
        units.push_back(CharUnit{cp, pos, len});
        pos += len;
    }
    return units;
}

int countCharsIn(const std::string& s, size_t from, size_t to) {
    if (to > s.size()) to = s.size();
    int count = 0;
    size_t pos = from;
    while (pos < to) {
        char32_t cp = kReplacementChar;
        const size_t len = decodeUtf8(s, pos, &cp);
        if (len == 0) break;
        pos += len;
        ++count;
    }
    return count;
}

// -----------------------------------------------------------------------------
// 空白判定（CharacterSet::whitespaceAndNewlineCharacterSet と同じ集合）
// -----------------------------------------------------------------------------
bool isSpaceOrNewline(char32_t cp) {
    switch (cp) {
        case 0x0009:  // TAB
        case 0x000A:  // LF
        case 0x000B:  // VT
        case 0x000C:  // FF
        case 0x000D:  // CR
        case 0x0020:  // SPACE
        case 0x00A0:  // NBSP
        case 0x3000:  // 全角空白
            return true;
        default:
            return false;
    }
}

// 先頭の空白・改行を読み飛ばしたバイト位置を返す
size_t skipWhitespaceBytes(const std::string& s, size_t from) {
    size_t pos = from;
    while (pos < s.size()) {
        char32_t cp = kReplacementChar;
        const size_t len = decodeUtf8(s, pos, &cp);
        if (len == 0 || !isSpaceOrNewline(cp)) break;
        pos += len;
    }
    return pos;
}

bool isDecimalDigit(char c) { return c >= '0' && c <= '9'; }

char lowerAsciiByte(char c) {
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

// -----------------------------------------------------------------------------
// パス操作の内部表現
// -----------------------------------------------------------------------------

bool isPathSeparator(char c) { return c == '/' || c == '\\'; }

bool isDriveSpec(const std::string& p) {
    return p.size() >= 2 && std::isalpha(static_cast<unsigned char>(p[0])) != 0 && p[1] == ':';
}

// ルート（"" / "/" / "C:/"）と、空要素を含まない構成要素に分解する
struct SplitPath {
    std::string root;
    std::vector<std::string> parts;
};

std::string joinPath(const std::string& root, const std::vector<std::string>& parts) {
    std::string out = root;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (!out.empty() && out.back() != '/') out.push_back('/');
        out += parts[i];
    }
    return out;
}

// normalizedPath() の結果（'/' 統一・重複区切り除去・ルート以外の末尾区切り除去）を前提に分解する
SplitPath splitNormalizedPath(const std::string& p) {
    SplitPath result;
    size_t pos = 0;
    if (isDriveSpec(p)) {
        result.root = p.substr(0, 2) + "/";
        pos = 2;
        if (pos < p.size() && p[pos] == '/') ++pos;
    } else if (pos < p.size() && p[pos] == '/') {
        result.root = "/";
        ++pos;
    }
    std::string current;
    for (; pos < p.size(); ++pos) {
        if (p[pos] == '/') {
            if (!current.empty()) {
                result.parts.push_back(current);
                current.clear();
            }
        } else {
            current.push_back(p[pos]);
        }
    }
    if (!current.empty()) result.parts.push_back(current);
    return result;
}

SplitPath splitPath(const std::string& path) { return splitNormalizedPath(normalizedPath(path)); }

// NSStringFromPoint/Size/Rect 相当の数値表記（%g）
std::string numberText(double v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%g", v);
    return std::string(buf);
}

}  // namespace

// -----------------------------------------------------------------------------
// 文字（コードポイント）単位の操作
// -----------------------------------------------------------------------------

std::vector<char32_t> codepoints(const std::string& s) {
    std::vector<char32_t> result;
    result.reserve(s.size());
    size_t pos = 0;
    while (pos < s.size()) {
        char32_t cp = kReplacementChar;
        const size_t len = decodeUtf8(s, pos, &cp);
        if (len == 0) break;
        result.push_back(cp);
        pos += len;
    }
    return result;
}

std::string utf8FromCodepoint(char32_t cp) {
    // サロゲート・範囲外は置換文字にする
    if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) cp = kReplacementChar;

    std::string out;
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
    return out;
}

int charCount(const std::string& s) { return countCharsIn(s, 0, s.size()); }

char32_t charAtIndex(const std::string& s, int index) {
    if (index < 0) return 0;
    int current = 0;
    size_t pos = 0;
    while (pos < s.size()) {
        char32_t cp = kReplacementChar;
        const size_t len = decodeUtf8(s, pos, &cp);
        if (len == 0) break;
        if (current == index) return cp;
        pos += len;
        ++current;
    }
    return 0;
}

size_t byteOffsetOfChar(const std::string& s, int charIndex) {
    if (charIndex <= 0) return 0;
    int current = 0;
    size_t pos = 0;
    while (pos < s.size()) {
        char32_t cp = kReplacementChar;
        const size_t len = decodeUtf8(s, pos, &cp);
        if (len == 0) break;
        if (current == charIndex) return pos;
        pos += len;
        ++current;
    }
    // 文字数を超えた指定は末尾
    return s.size();
}

std::string charsInRange(const std::string& s, Range range) {
    const int total = charCount(s);
    int location = range.location;
    if (location < 0) location = 0;
    if (location >= total) return std::string();
    int length = range.length;
    if (length < 0) length = 0;
    if (location + length > total) length = total - location;
    if (length <= 0) return std::string();

    const size_t begin = byteOffsetOfChar(s, location);
    const size_t end = byteOffsetOfChar(s, location + length);
    if (begin >= end) return std::string();
    return s.substr(begin, end - begin);
}

std::string charsFromIndex(const std::string& s, int index) {
    const int total = charCount(s);
    if (index <= 0) return s;
    if (index >= total) return std::string();
    return s.substr(byteOffsetOfChar(s, index));
}

std::string charsToIndex(const std::string& s, int index) {
    if (index <= 0) return std::string();
    const int total = charCount(s);
    if (index >= total) return s;
    return s.substr(0, byteOffsetOfChar(s, index));
}

std::string removeFirstChars(const std::string& s, int count) {
    if (count <= 0) return s;
    const int total = charCount(s);
    if (count >= total) return std::string();
    return s.substr(byteOffsetOfChar(s, count));
}

std::string removeLastChars(const std::string& s, int count) {
    if (count <= 0) return s;
    const int total = charCount(s);
    if (count >= total) return std::string();
    return s.substr(0, byteOffsetOfChar(s, total - count));
}

// -----------------------------------------------------------------------------
// NSString 由来のユーティリティ
// -----------------------------------------------------------------------------

std::string stringByAppendingString(const std::string& a, const std::string& b) { return a + b; }

std::string stringByReplacingOccurrencesOfString(const std::string& s, const std::string& target,
                                               const std::string& replacement) {
    std::string result = s;
    replaceAllInPlace(result, target, replacement);
    return result;
}

void replaceAllInPlace(std::string& s, const std::string& target, const std::string& replacement) {
    if (target.empty()) return;  // 空文字列を置換すると無限に伸びるため何もしない
    size_t pos = 0;
    while ((pos = s.find(target, pos)) != std::string::npos) {
        s.replace(pos, target.size(), replacement);
        pos += replacement.size();
    }
}

std::vector<std::string> componentsSeparatedByString(const std::string& s, const std::string& sep) {
    std::vector<std::string> result;
    if (sep.empty()) {
        // NSString は空の区切りでは分割しない（文字列そのものを 1 要素として返す）
        result.push_back(s);
        return result;
    }
    size_t pos = 0;
    for (;;) {
        const size_t found = s.find(sep, pos);
        if (found == std::string::npos) {
            result.push_back(s.substr(pos));
            break;
        }
        result.push_back(s.substr(pos, found - pos));
        pos = found + sep.size();
    }
    return result;
}

std::vector<std::string> componentsSeparatedByCharactersInString(const std::string& s,
                                                                const std::string& chars) {
    std::vector<std::string> result;
    if (chars.empty()) {
        result.push_back(s);
        return result;
    }
    std::set<char32_t> separators;
    for (char32_t cp : codepoints(chars)) separators.insert(cp);

    std::string current;
    size_t pos = 0;
    while (pos < s.size()) {
        char32_t cp = kReplacementChar;
        const size_t len = decodeUtf8(s, pos, &cp);
        if (len == 0) break;
        if (separators.find(cp) != separators.end()) {
            result.push_back(current);
            current.clear();
        } else {
            current.append(s, pos, len);
        }
        pos += len;
    }
    result.push_back(current);
    return result;
}

std::string componentsJoinedByString(const std::vector<std::string>& items, const std::string& sep) {
    std::string result;
    for (size_t i = 0; i < items.size(); ++i) {
        if (i > 0) result += sep;
        result += items[i];
    }
    return result;
}

bool isEqualToString(const std::string& a, const std::string& b) { return a == b; }

bool hasPrefix(const std::string& s, const std::string& prefix) {
    return prefix.size() <= s.size() && s.compare(0, prefix.size(), prefix) == 0;
}

bool hasSuffix(const std::string& s, const std::string& suffix) {
    return suffix.size() <= s.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

bool containsString(const std::string& s, const std::string& needle) {
    return s.find(needle) != std::string::npos;
}

// 文字インデックスを返す（NSString -rangeOfString: と同じ数え方）。
// 戻り値はバイト位置ではないので、substringFromIndex などと組み合わせて使える。
int indexOfString(const std::string& s, const std::string& needle) {
    if (needle.empty()) return 0;
    const size_t found = s.find(needle);
    if (found == std::string::npos) return -1;
    return countCharsIn(s, 0, found);
}

std::string lowercase(const std::string& s) {
    std::string result = s;
    for (char& c : result) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return result;
}

std::string uppercase(const std::string& s) {
    std::string result = s;
    for (char& c : result) {
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    }
    return result;
}

std::string trimmedLeft(const std::string& s) { return s.substr(skipWhitespaceBytes(s, 0)); }

std::string trimmedRight(const std::string& s) {
    const std::vector<CharUnit> units = splitChars(s);
    size_t keep = units.size();
    while (keep > 0 && isSpaceOrNewline(units[keep - 1].cp)) --keep;
    if (keep == units.size()) return s;
    if (keep == 0) return std::string();
    return s.substr(0, units[keep - 1].offset + units[keep - 1].length);
}

std::string trimmed(const std::string& s) {
    const size_t begin = skipWhitespaceBytes(s, 0);
    if (begin >= s.size()) return std::string();
    const std::string tail = s.substr(begin);
    return trimmedRight(tail);
}

ComparisonResult compareToString(const std::string& a, const std::string& b) {
    const int cmp = a.compare(b);
    if (cmp < 0) return ComparisonResult::Ascending;
    if (cmp > 0) return ComparisonResult::Descending;
    return ComparisonResult::Same;
}

int intValue(const std::string& s) {
    size_t pos = skipWhitespaceBytes(s, 0);
    bool negative = false;
    if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) {
        negative = (s[pos] == '-');
        ++pos;
    }
    bool any = false;
    long long value = 0;
    while (pos < s.size() && isDecimalDigit(s[pos])) {
        any = true;
        // 桁あふれしないよう、十分大きくなったら飽和させる（呼び出し側で clamp する）
        if (value < (1LL << 40)) value = value * 10 + (s[pos] - '0');
        ++pos;
    }
    if (!any) return 0;
    if (negative) value = -value;
    if (value > static_cast<long long>(INT_MAX)) return INT_MAX;
    if (value < static_cast<long long>(INT_MIN)) return INT_MIN;
    return static_cast<int>(value);
}

double doubleValue(const std::string& s) {
    const size_t begin = skipWhitespaceBytes(s, 0);
    size_t pos = begin;
    if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) ++pos;

    size_t digits = 0;
    while (pos < s.size() && isDecimalDigit(s[pos])) {
        ++pos;
        ++digits;
    }
    if (pos < s.size() && s[pos] == '.') {
        size_t probe = pos + 1;
        size_t fraction = 0;
        while (probe < s.size() && isDecimalDigit(s[probe])) {
            ++probe;
            ++fraction;
        }
        // 小数点の後に数字が続くときだけ消費する
        if (digits > 0 || fraction > 0) {
            pos = probe;
            digits += fraction;
        }
    }
    if (digits == 0) return 0.0;

    size_t end = pos;
    if (pos < s.size() && (s[pos] == 'e' || s[pos] == 'E')) {
        size_t probe = pos + 1;
        if (probe < s.size() && (s[probe] == '+' || s[probe] == '-')) ++probe;
        const size_t exponentStart = probe;
        while (probe < s.size() && isDecimalDigit(s[probe])) ++probe;
        if (probe > exponentStart) end = probe;  // 指数部に数字がなければ 'e' は消費しない
    }

    const std::string prefix = s.substr(begin, end - begin);
    return std::strtod(prefix.c_str(), nullptr);
}

bool boolValue(const std::string& s) {
    // NSString -boolValue: "true"/"yes"（大文字小文字無視）または非 0 の数値で真
    const size_t begin = skipWhitespaceBytes(s, 0);
    const std::string rest = s.substr(begin);
    if (rest.size() >= 4 && equalsIgnoreCase(rest.substr(0, 4), "true")) return true;
    if (rest.size() >= 3 && equalsIgnoreCase(rest.substr(0, 3), "yes")) return true;
    return intValue(s) != 0;
}

bool isSingleChar(const std::string& s) { return charCount(s) == 1; }

// -----------------------------------------------------------------------------
// パス操作（NSString のパス関連メソッド相当）
// -----------------------------------------------------------------------------

std::string normalizedPath(const std::string& path) {
    if (path.empty()) return std::string();

    std::string prefix;
    size_t pos = 0;
    if (isDriveSpec(path)) {
        prefix = path.substr(0, 2) + "/";
        pos = 2;
    } else if (isPathSeparator(path[0])) {
        prefix = "/";
        pos = 1;
    }

    std::string rest;
    rest.reserve(path.size());
    bool pendingSeparator = false;
    for (; pos < path.size(); ++pos) {
        const char c = path[pos];
        if (isPathSeparator(c)) {
            pendingSeparator = !rest.empty();
            continue;
        }
        if (pendingSeparator) {
            rest.push_back('/');
            pendingSeparator = false;
        }
        rest.push_back(c);
    }
    return prefix + rest;
}

std::vector<std::string> pathComponents(const std::string& path) {
    std::vector<std::string> result;
    const SplitPath split = splitPath(path);
    if (!split.root.empty()) result.push_back(split.root);
    result.insert(result.end(), split.parts.begin(), split.parts.end());
    return result;
}

std::string lastPathComponent(const std::string& path) {
    const SplitPath split = splitPath(path);
    if (!split.parts.empty()) return split.parts.back();
    // ルートそのものは "/" を返す（NSString と同じ扱い）
    return split.root;
}

std::string deletingLastPathComponent(const std::string& path) {
    if (path.empty()) return std::string();
    SplitPath split = splitPath(path);
    if (!split.parts.empty()) split.parts.pop_back();
    return joinPath(split.root, split.parts);
}

std::string stringByAppendingPathComponent(const std::string& path, const std::string& component) {
    SplitPath split = splitPath(path);
    // Cocoa の -stringByAppendingPathComponent: は成分側の先頭の区切り文字を無視して
    // 単純に連結する（"a/b" + "/c" → "a/b/c"）。ルートの有無は path 側だけで決まる。
    const SplitPath appended = splitPath(component);
    split.parts.insert(split.parts.end(), appended.parts.begin(), appended.parts.end());
    return joinPath(split.root, split.parts);
}

std::string stringByAppendingPathExtension(const std::string& path, const std::string& ext) {
    const std::string base = normalizedPath(path);
    if (base.empty() || ext.empty()) return base;

    std::string extension = ext;
    if (extension[0] == '.') extension.erase(0, 1);  // 先頭の '.' は重複させない
    if (extension.empty()) return base;
    if (base.back() == '/') return base + extension;  // ルート直下
    return base + "." + extension;
}

std::string pathExtension(const std::string& path) {
    const std::string component = lastPathComponent(path);
    if (component.empty()) return std::string();
    const size_t dot = component.rfind('.');
    // 拡張子なし、または先頭が '.'（隠しファイル名）の場合は空
    if (dot == std::string::npos || dot == 0) return std::string();
    return component.substr(dot + 1);
}

std::string deletingPathExtension(const std::string& path) {
    const std::string extension = pathExtension(path);
    std::string base = normalizedPath(path);
    if (extension.empty()) return base;
    const size_t cut = base.size() - extension.size() - 1;  // '.' の位置
    if (cut > base.size()) return base;
    return base.substr(0, cut);
}

std::string standardizingPath(const std::string& path) {
    const SplitPath split = splitPath(path);
    std::vector<std::string> parts;
    parts.reserve(split.parts.size());
    for (const std::string& part : split.parts) {
        if (part == ".") continue;
        if (part == "..") {
            if (!parts.empty() && parts.back() != "..") {
                parts.pop_back();  // 直前の要素を打ち消す
                continue;
            }
            // 絶対パスでは "/.." は "/" なので捨てる。相対パスでは解決できないので残す
            if (!split.root.empty()) continue;
            parts.push_back("..");
            continue;
        }
        parts.push_back(part);
    }
    return joinPath(split.root, parts);
}

std::string expandingTildeInPath(const std::string& path) {
    if (path.empty() || path[0] != '~') return path;
    // "~/..." と "~" のみ展開する。"~user" 形式は未対応（そのまま返す）
    if (path.size() > 1 && path[1] != '/' && path[1] != '\\') return path;

    const char* home = std::getenv("HOME");
    if (home == nullptr || *home == '\0') home = std::getenv("USERPROFILE");
    if (home == nullptr || *home == '\0') return path;

    const std::string base = normalizedPath(home);
    if (path.size() == 1) return base;
    const std::string rest = normalizedPath(path.substr(2));
    if (rest.empty()) return base;
    return base + "/" + rest;
}

bool isAbsolutePath(const std::string& path) { return !splitPath(path).root.empty(); }

char pathSeparator() { return '/'; }

// -----------------------------------------------------------------------------
// フォーマット
// -----------------------------------------------------------------------------

std::string formatV(const char* fmt, std::va_list args) {
    if (fmt == nullptr) return std::string();

    std::vector<char> buffer(256);
    std::va_list probe;
    va_copy(probe, args);
    const int needed = std::vsnprintf(buffer.data(), buffer.size(), fmt, probe);
    va_end(probe);
    if (needed < 0) return std::string();
    if (static_cast<size_t>(needed) < buffer.size()) {
        return std::string(buffer.data(), static_cast<size_t>(needed));
    }

    std::vector<char> grown(static_cast<size_t>(needed) + 1, '\0');
    std::va_list second;
    va_copy(second, args);
    std::vsnprintf(grown.data(), grown.size(), fmt, second);
    va_end(second);
    return std::string(grown.data(), static_cast<size_t>(needed));
}

std::string format(const char* fmt, ...) {
    std::va_list args;
    va_start(args, fmt);
    const std::string result = formatV(fmt, args);
    va_end(args);
    return result;
}

namespace detail {

void appendValue(std::ostream& os, const std::string& v) { os << v; }

void appendValue(std::ostream& os, const char* v) { os << (v != nullptr ? v : ""); }

void appendValue(std::ostream& os, char v) { os << v; }

// Value(bool)::stringValue() と同じく "1"/"0" にする
void appendValue(std::ostream& os, bool v) { os << (v ? '1' : '0'); }

void appendValue(std::ostream& os, const Value& v) { os << v; }

void appendValue(std::ostream& os, const Point& v) { os << v; }

void appendValue(std::ostream& os, const Size& v) { os << v; }

void appendValue(std::ostream& os, const Rect& v) { os << v; }

}  // namespace detail

// -----------------------------------------------------------------------------
// ストリーム出力（NSStringFromPoint / NSStringFromSize / NSStringFromRect 相当）
// -----------------------------------------------------------------------------

std::ostream& operator<<(std::ostream& os, const Value& v) {
    os << v.description();
    return os;
}

std::ostream& operator<<(std::ostream& os, const Point& v) {
    os << "{" << numberText(v.x) << ", " << numberText(v.y) << "}";
    return os;
}

std::ostream& operator<<(std::ostream& os, const Size& v) {
    os << "{" << numberText(v.width) << ", " << numberText(v.height) << "}";
    return os;
}

std::ostream& operator<<(std::ostream& os, const Rect& v) {
    os << "{{" << numberText(v.origin.x) << ", " << numberText(v.origin.y) << "}, {"
       << numberText(v.size.width) << ", " << numberText(v.size.height) << "}}";
    return os;
}

// -----------------------------------------------------------------------------
// 大文字小文字を無視した比較（ASCII のみ）
// -----------------------------------------------------------------------------

bool equalsIgnoreCase(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (lowerAsciiByte(a[i]) != lowerAsciiByte(b[i])) return false;
    }
    return true;
}

bool endsWithIgnoreCase(const std::string& s, const std::string& suffix) {
    if (suffix.size() > s.size()) return false;
    return equalsIgnoreCase(s.substr(s.size() - suffix.size()), suffix);
}

}  // namespace ty
