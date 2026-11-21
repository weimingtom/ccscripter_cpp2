// =============================================================================
//  ty/foundation/Scanner.h
//  NSScanner 相当。引数解析・数値読み取りに使う。
//  文字インデックス（バイトではない）でスキャン位置を持つ。
// =============================================================================
#ifndef TY_FOUNDATION_SCANNER_H
#define TY_FOUNDATION_SCANNER_H

#include <string>

#include "foundation/CharacterSet.h"

namespace ty {

class Scanner {
public:
    explicit Scanner(const std::string& string) : string_(string) {}
    static Scanner scannerWithString(const std::string& s) { return Scanner(s); }

    const std::string& string() const { return string_; }

    // 原 -scanLocation / -setScanLocation:
    int scanLocation() const { return scanLocation_; }
    void setScanLocation(int location);
    bool isAtEnd() const;

    // 原 -scanInt: / -scanFloat: / -scanDouble:
    bool scanInt(int* result);
    bool scanFloat(float* result);
    bool scanDouble(double* result);

    // 原 -scanString:intoString:
    bool scanString(const std::string& target, std::string* result = nullptr);
    // 原 -scanUpToString:intoString:
    bool scanUpToString(const std::string& stop, std::string* result = nullptr);

    // 原 -scanCharactersFromSet:intoString: / -scanUpToCharactersFromSet:intoString:
    bool scanCharactersFromSet(const CharacterSet& set, std::string* result = nullptr);
    bool scanUpToCharactersFromSet(const CharacterSet& set, std::string* result = nullptr);

    // 残り全部
    std::string remainingString() const;

private:
    std::string string_;
    int scanLocation_ = 0;
};

}  // namespace ty

#endif  // TY_FOUNDATION_SCANNER_H
