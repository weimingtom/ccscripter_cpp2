// =============================================================================
//  ty/foundation/Color.cpp
//  移植元：source/TYImageUtil.m（getRGBWithHTMLFormat / getColorWithHTMLFormat）
//          source/TYStageManager.m（テキストウインドウ色の算出）
// =============================================================================
#include "foundation/Color.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "foundation/Image.h"
#include "foundation/StringUtil.h"

namespace ty {

namespace {

// HTML 形式の 16 進 2 桁を読み取る（'#rrggbb' 前提）
int hexByte(const std::string& text, int offset) {
    if (offset + 1 >= static_cast<int>(text.size()) + 1) return 0;
    if (offset + 2 > static_cast<int>(text.size())) return 0;
    const std::string part = text.substr(static_cast<size_t>(offset), 2);
    return static_cast<int>(std::strtol(part.c_str(), nullptr, 16));
}

unsigned char clamp255(int value) {
    if (value < 0) return 0;
    if (value > 255) return 255;
    return static_cast<unsigned char>(value);
}

}  // namespace

// 移植元：TYImageUtil.m getRGBWithHTMLFormat
//   '#rrggbb' 形式から RGB を取り出す。
// 注意：原実装は r/g の受け取り順が入れ替わるバグがあったが、
//       ここでは素直に r,g,b の順で返す（呼び出し側もその前提で移植する）。
Color Color::colorWithHTMLFormat(const std::string& format) {
    if (format.size() < 7 || format[0] != '#') {
        return Color::blackColor();
    }
    const int r = hexByte(format, 1);
    const int g = hexByte(format, 3);
    const int b = hexByte(format, 5);
    // '#rrggbbaa' 拡張（移植後の独自拡張）
    const int a = format.size() >= 9 ? hexByte(format, 7) : 255;
    return Color(r / 255.0, g / 255.0, b / 255.0, a / 255.0);
}

std::string Color::HTMLFormat() const {
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "#%02x%02x%02x", red255(), green255(), blue255());
    return std::string(buffer);
}

int Color::red255() const { return clamp255(static_cast<int>(std::lround(red * 255.0))); }
int Color::green255() const { return clamp255(static_cast<int>(std::lround(green * 255.0))); }
int Color::blue255() const { return clamp255(static_cast<int>(std::lround(blue * 255.0))); }
int Color::alpha255() const { return clamp255(static_cast<int>(std::lround(alpha * 255.0))); }

// 原 -[NSColor set]：以降の塗りつぶし色を設定する
void Color::set() const { setCurrentColor(*this); }
void Color::setFill() const { setCurrentColor(*this); }
void Color::setStroke() const { setCurrentColor(*this); }

bool Color::isEqual(const Color& other) const {
    return red255() == other.red255() && green255() == other.green255() &&
           blue255() == other.blue255() && alpha255() == other.alpha255();
}

std::string Color::description() const {
    return std::string("Color(") + HTMLFormat() + ", a=" + std::to_string(alpha255()) + ")";
}

}  // namespace ty
