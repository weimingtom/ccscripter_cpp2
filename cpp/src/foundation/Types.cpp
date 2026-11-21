// =============================================================================
//  ty/foundation/Types.cpp
//  NSStringFromPoint / NSStringFromSize / NSStringFromRect 相当。
// =============================================================================
#include "foundation/Types.h"

#include <cstdio>

namespace ty {

namespace {
std::string formatDouble(double value) {
    char buffer[64];
    // %g で余計な 0 を出さない（NSStringFromPoint に近い表現）
    std::snprintf(buffer, sizeof(buffer), "%g", value);
    return std::string(buffer);
}
}  // namespace

std::string stringFromPoint(const Point& p) {
    return "{" + formatDouble(p.x) + ", " + formatDouble(p.y) + "}";
}

std::string stringFromSize(const Size& s) {
    return "{" + formatDouble(s.width) + ", " + formatDouble(s.height) + "}";
}

std::string stringFromRect(const Rect& r) {
    return "{" + stringFromPoint(r.origin) + ", " + stringFromSize(r.size) + "}";
}

}  // namespace ty
