// =============================================================================
//  ty/foundation/Scanner.cpp
//  移植元：source/TYScriptEngine.m / TYStageManager.m / TYResourceServer.m /
//         TYMiscUtil.m で使われていた NSScanner 相当。
//
//  scanLocation は「文字（コードポイント）インデックス」で持ち、内部でバイト位置に
//  変換して走査する。範囲外の指定は [0, 文字数] に丸める（例外は投げない）。
//
//  注意：NSScanner の charactersToBeSkipped（既定の自動空白読み飛ばし）は実装しない。
//  原コードは `[scanner scanCharactersFromSet:whitespaceAndNewlineCharacterSet ...]` を
//  明示的に呼んで空白を読み飛ばしており、その呼び出しが意味を持つようにするため。
//  数値スキャン（scanInt / scanFloat / scanDouble）だけは先頭の空白を読み飛ばす。
// =============================================================================
#include "foundation/Scanner.h"

#include <climits>
#include <cstdlib>
#include <string>
#include <vector>

#include "foundation/StringUtil.h"  // charCount / charAtIndex / byteOffsetOfChar / codepoints

namespace ty {
namespace {

// スキャン時に読み飛ばす空白（CharacterSet::whitespaceAndNewlineCharacterSet と同じ）
bool isScannerWhitespace(char32_t cp) {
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

bool isDecimalDigit(char c) { return c >= '0' && c <= '9'; }

bool isHexDigit(char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

int hexDigitValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return c - 'A' + 10;
}

int clampedCharLocation(const std::string& s, int location) {
    if (location < 0) return 0;
    const int total = charCount(s);
    return location > total ? total : location;
}

}  // namespace

void Scanner::setScanLocation(int location) { scanLocation_ = clampedCharLocation(string_, location); }

bool Scanner::isAtEnd() const { return scanLocation_ >= charCount(string_); }

// 原 -scanInt: 。符号・10 進・0x 16 進を受け付ける。
bool Scanner::scanInt(int* result) {
    const int total = charCount(string_);
    int location = clampedCharLocation(string_, scanLocation_);
    while (location < total && isScannerWhitespace(charAtIndex(string_, location))) ++location;

    const size_t begin = byteOffsetOfChar(string_, location);
    const size_t size = string_.size();
    size_t pos = begin;

    bool negative = false;
    if (pos < size && (string_[pos] == '+' || string_[pos] == '-')) {
        negative = (string_[pos] == '-');
        ++pos;
    }

    bool any = false;
    long long value = 0;
    const size_t digitsBegin = pos;

    // 0x / 0X の 16 進表記
    if (pos + 1 < size && string_[pos] == '0' && (string_[pos + 1] == 'x' || string_[pos + 1] == 'X')) {
        size_t probe = pos + 2;
        long long hexValue = 0;
        bool hexAny = false;
        while (probe < size && isHexDigit(string_[probe])) {
            hexAny = true;
            if (hexValue < (1LL << 40)) hexValue = hexValue * 16 + hexDigitValue(string_[probe]);
            ++probe;
        }
        if (hexAny) {
            value = hexValue;
            any = true;
            pos = probe;
        }
    }

    if (!any) {
        // 10 進表記（"0x" の後が 16 進でなければ "0" だけを読む）
        size_t probe = digitsBegin;
        while (probe < size && isDecimalDigit(string_[probe])) {
            any = true;
            if (value < (1LL << 40)) value = value * 10 + (string_[probe] - '0');
            ++probe;
        }
        if (any) pos = probe;
    }

    if (!any) return false;  // 数値が無いときは位置を動かさない

    if (negative) value = -value;
    int scanned = 0;
    if (value > static_cast<long long>(INT_MAX)) {
        scanned = INT_MAX;
    } else if (value < static_cast<long long>(INT_MIN)) {
        scanned = INT_MIN;
    } else {
        scanned = static_cast<int>(value);
    }
    if (result) *result = scanned;
    scanLocation_ = location + charCount(string_.substr(begin, pos - begin));
    return true;
}

// 原 -scanFloat: / -scanDouble: 。符号・数字・'.'・指数部を受け付ける。
bool Scanner::scanDouble(double* result) {
    const int total = charCount(string_);
    int location = clampedCharLocation(string_, scanLocation_);
    while (location < total && isScannerWhitespace(charAtIndex(string_, location))) ++location;

    const size_t begin = byteOffsetOfChar(string_, location);
    const size_t size = string_.size();
    size_t pos = begin;

    if (pos < size && (string_[pos] == '+' || string_[pos] == '-')) ++pos;

    size_t digits = 0;
    while (pos < size && isDecimalDigit(string_[pos])) {
        ++pos;
        ++digits;
    }
    if (pos < size && string_[pos] == '.') {
        size_t probe = pos + 1;
        size_t fraction = 0;
        while (probe < size && isDecimalDigit(string_[probe])) {
            ++probe;
            ++fraction;
        }
        // 小数点の後に数字が続くときだけ消費する（"1." は "1" として読む）
        if (digits > 0 || fraction > 0) {
            pos = probe;
            digits += fraction;
        }
    }
    if (digits == 0) return false;  // 数値が無いときは位置を動かさない

    size_t end = pos;
    if (pos < size && (string_[pos] == 'e' || string_[pos] == 'E')) {
        size_t probe = pos + 1;
        if (probe < size && (string_[probe] == '+' || string_[probe] == '-')) ++probe;
        const size_t exponentBegin = probe;
        while (probe < size && isDecimalDigit(string_[probe])) ++probe;
        if (probe > exponentBegin) end = probe;  // 指数部に数字が無ければ 'e' は消費しない
    }

    const std::string prefix = string_.substr(begin, end - begin);
    const double scanned = std::strtod(prefix.c_str(), nullptr);
    if (result) *result = scanned;
    scanLocation_ = location + charCount(prefix);
    return true;
}

bool Scanner::scanFloat(float* result) {
    double scanned = 0.0;
    if (!scanDouble(&scanned)) return false;
    if (result) *result = static_cast<float>(scanned);
    return true;
}

// 原 -scanString:intoString:
bool Scanner::scanString(const std::string& target, std::string* result) {
    if (target.empty()) return false;  // 空文字列は常に一致してしまうため失敗扱い
    const size_t pos = byteOffsetOfChar(string_, clampedCharLocation(string_, scanLocation_));
    if (pos >= string_.size() || string_.compare(pos, target.size(), target) != 0) return false;
    if (result) *result = target;
    scanLocation_ = clampedCharLocation(string_, scanLocation_ + charCount(target));
    return true;
}

// 原 -scanUpToString:intoString:
bool Scanner::scanUpToString(const std::string& stop, std::string* result) {
    const int location = clampedCharLocation(string_, scanLocation_);
    const size_t pos = byteOffsetOfChar(string_, location);
    if (pos >= string_.size()) return false;  // 既に末尾

    size_t end = string_.size();
    if (stop.empty()) {
        // 停止文字列が空のときは残り全部を読む
    } else {
        const size_t found = string_.find(stop, pos);
        if (found == pos) return false;  // 停止文字列がすぐそこ → 0 文字なので失敗
        if (found != std::string::npos) end = found;
    }

    const std::string scanned = string_.substr(pos, end - pos);
    if (result) *result = scanned;
    scanLocation_ = location + charCount(scanned);
    return true;
}

// 原 -scanCharactersFromSet:intoString:
bool Scanner::scanCharactersFromSet(const CharacterSet& set, std::string* result) {
    const int location = clampedCharLocation(string_, scanLocation_);
    if (location >= charCount(string_)) return false;

    const size_t begin = byteOffsetOfChar(string_, location);
    const std::vector<char32_t> rest = codepoints(string_.substr(begin));

    int count = 0;
    while (count < static_cast<int>(rest.size()) && set.hasMember(rest[static_cast<size_t>(count)])) {
        ++count;
    }
    if (count == 0) return false;  // 1 文字も読めなければ位置を動かさない

    const size_t end = byteOffsetOfChar(string_, location + count);
    if (result) *result = string_.substr(begin, end - begin);
    scanLocation_ = location + count;
    return true;
}

// 原 -scanUpToCharactersFromSet:intoString:
bool Scanner::scanUpToCharactersFromSet(const CharacterSet& set, std::string* result) {
    const int location = clampedCharLocation(string_, scanLocation_);
    if (location >= charCount(string_)) return false;

    const size_t begin = byteOffsetOfChar(string_, location);
    const std::vector<char32_t> rest = codepoints(string_.substr(begin));

    int count = 0;
    while (count < static_cast<int>(rest.size()) && !set.hasMember(rest[static_cast<size_t>(count)])) {
        ++count;
    }
    if (count == 0) return false;  // 停止文字が先頭 → 0 文字なので失敗

    const size_t end = byteOffsetOfChar(string_, location + count);
    if (result) *result = string_.substr(begin, end - begin);
    scanLocation_ = location + count;
    return true;
}

std::string Scanner::remainingString() const {
    return charsFromIndex(string_, clampedCharLocation(string_, scanLocation_));
}

}  // namespace ty
