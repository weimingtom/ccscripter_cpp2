// =============================================================================
//  ty/foundation/Color.h
//  NSColor 相当（RGB/alpha は 0.0-1.0 の実数、内部計算用に 0-255 も提供）。
//  値型として扱う（原コードの NSColor* は Color 値へ写像する）。
// =============================================================================
#ifndef TY_FOUNDATION_COLOR_H
#define TY_FOUNDATION_COLOR_H

#include <string>

#include "foundation/Types.h"

namespace ty {

class Color {
public:
    Color() = default;
    Color(double red, double green, double blue, double alpha = 1.0)
        : red(red), green(green), blue(blue), alpha(alpha) {}

    double red = 0.0;
    double green = 0.0;
    double blue = 0.0;
    double alpha = 1.0;

    // NSColor の標準色
    static Color blackColor() { return Color(0, 0, 0, 1); }
    static Color whiteColor() { return Color(1, 1, 1, 1); }
    static Color redColor() { return Color(1, 0, 0, 1); }
    static Color greenColor() { return Color(0, 1, 0, 1); }
    static Color blueColor() { return Color(0, 0, 1, 1); }
    static Color yellowColor() { return Color(1, 1, 0, 1); }
    static Color grayColor() { return Color(0.5, 0.5, 0.5, 1); }
    static Color lightGrayColor() { return Color(2.0 / 3.0, 2.0 / 3.0, 2.0 / 3.0, 1); }
    static Color darkGrayColor() { return Color(1.0 / 3.0, 1.0 / 3.0, 1.0 / 3.0, 1); }
    static Color clearColor() { return Color(0, 0, 0, 0); }

    static Color colorWithCalibratedRedGreenBlueAlpha(double r, double g, double b, double a) {
        return Color(r, g, b, a);
    }
    static Color colorWithDeviceRedGreenBlueAlpha(double r, double g, double b, double a) {
        return Color(r, g, b, a);
    }
    static Color colorWithCalibratedWhite(double white, double a) { return Color(white, white, white, a); }
    static Color colorWithDeviceWhite(double white, double a) { return Color(white, white, white, a); }
    static Color colorWithWhiteAlpha(double white, double a) { return Color(white, white, white, a); }

    // '#rrggbb' / '#rrggbbaa' 形式から生成（不正なら黒）
    static Color colorWithHTMLFormat(const std::string& format);
    std::string HTMLFormat() const;

    // 0-255 への量子化
    int red255() const;
    int green255() const;
    int blue255() const;
    int alpha255() const;

    // 原 -set / -setFill / -setStroke（後続の塗りつぶし色を設定）
    void set() const;
    void setFill() const;
    void setStroke() const;

    bool isClear() const { return alpha255() == 0; }
    bool isEqual(const Color& other) const;
    bool operator==(const Color& other) const { return isEqual(other); }
    bool operator!=(const Color& other) const { return !isEqual(other); }

    std::string description() const;
};

}  // namespace ty

#endif  // TY_FOUNDATION_COLOR_H
