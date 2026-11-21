// =============================================================================
//  ty/foundation/Types.h
//  Cocoa の基本値型（NSRange / NSPoint / NSSize / NSRect / NSComparisonResult）
//  の移植。フィールド名は Cocoa と同一に保ち、移植時の対応が取れるようにする。
// =============================================================================
#ifndef TY_FOUNDATION_TYPES_H
#define TY_FOUNDATION_TYPES_H

#include <cmath>
#include <cstdint>
#include <string>

namespace ty {

// -----------------------------------------------------------------------------
// NSComparisonResult 相当
// -----------------------------------------------------------------------------
enum class ComparisonResult : int {
    Ascending = -1,  // NSOrderedAscending
    Same = 0,        // NSOrderedSame
    Descending = 1,  // NSOrderedDescending
};

// 旧来の定数名（NSOrderedAscending 等）を移植コードで使えるようにする
inline constexpr ComparisonResult OrderedAscending = ComparisonResult::Ascending;
inline constexpr ComparisonResult OrderedSame = ComparisonResult::Same;
inline constexpr ComparisonResult OrderedDescending = ComparisonResult::Descending;

// -----------------------------------------------------------------------------
// NSRange 相当
// -----------------------------------------------------------------------------
struct Range {
    int location = 0;
    int length = 0;

    bool isEmpty() const { return length <= 0; }
    int maxRange() const { return location + length; }
};

inline Range makeRange(int location, int length) { return Range{location, length}; }
inline Range zeroRange() { return Range{0, 0}; }
inline bool equalRanges(const Range& a, const Range& b) {
    return a.location == b.location && a.length == b.length;
}
inline bool locationInRange(int loc, const Range& r) {
    return loc >= r.location && loc < r.location + r.length;
}
inline Range intersectionRange(const Range& a, const Range& b) {
    const int start = a.location > b.location ? a.location : b.location;
    const int endA = a.location + a.length;
    const int endB = b.location + b.length;
    const int end = endA < endB ? endA : endB;
    return end > start ? Range{start, end - start} : Range{0, 0};
}
inline Range unionRange(const Range& a, const Range& b) {
    const int start = a.location < b.location ? a.location : b.location;
    const int endA = a.location + a.length;
    const int endB = b.location + b.length;
    const int end = endA > endB ? endA : endB;
    return Range{start, end - start};
}

// -----------------------------------------------------------------------------
// NSPoint / NSSize / NSRect 相当
// -----------------------------------------------------------------------------
struct Point {
    double x = 0.0;
    double y = 0.0;
};

struct Size {
    double width = 0.0;
    double height = 0.0;
};

struct Rect {
    Point origin;
    Size size;
};

inline Point makePoint(double x, double y) { return Point{x, y}; }
inline Size makeSize(double w, double h) { return Size{w, h}; }
inline Rect makeRect(double x, double y, double w, double h) {
    return Rect{Point{x, y}, Size{w, h}};
}
inline Rect makeRect(const Point& p, const Size& s) { return Rect{p, s}; }

inline Point zeroPoint() { return Point{0.0, 0.0}; }
inline Size zeroSize() { return Size{0.0, 0.0}; }
inline Rect zeroRect() { return Rect{Point{0.0, 0.0}, Size{0.0, 0.0}}; }

inline double rectMinX(const Rect& r) { return r.origin.x; }
inline double rectMinY(const Rect& r) { return r.origin.y; }
inline double rectMaxX(const Rect& r) { return r.origin.x + r.size.width; }
inline double rectMaxY(const Rect& r) { return r.origin.y + r.size.height; }
inline double rectMidX(const Rect& r) { return r.origin.x + r.size.width / 2.0; }
inline double rectMidY(const Rect& r) { return r.origin.y + r.size.height / 2.0; }
inline double rectWidth(const Rect& r) { return r.size.width; }
inline double rectHeight(const Rect& r) { return r.size.height; }

inline bool isZeroSize(const Size& s) { return s.width == 0.0 && s.height == 0.0; }
inline bool isZeroPoint(const Point& p) { return p.x == 0.0 && p.y == 0.0; }

inline bool isEmptyRect(const Rect& r) {
    return r.size.width <= 0.0 || r.size.height <= 0.0;
}
inline bool isNullRect(const Rect& r) { return r.size.width == 0.0 && r.size.height == 0.0; }

inline bool equalPoints(const Point& a, const Point& b) { return a.x == b.x && a.y == b.y; }
inline bool equalSizes(const Size& a, const Size& b) {
    return a.width == b.width && a.height == b.height;
}
inline bool equalRects(const Rect& a, const Rect& b) {
    return equalPoints(a.origin, b.origin) && equalSizes(a.size, b.size);
}

inline bool pointInRect(const Point& p, const Rect& r) {
    return p.x >= rectMinX(r) && p.x < rectMaxX(r) && p.y >= rectMinY(r) && p.y < rectMaxY(r);
}

inline Rect insetRect(const Rect& r, double dx, double dy) {
    return Rect{Point{r.origin.x + dx, r.origin.y + dy},
                Size{r.size.width - dx * 2.0, r.size.height - dy * 2.0}};
}
inline Rect offsetRect(const Rect& r, double dx, double dy) {
    return Rect{Point{r.origin.x + dx, r.origin.y + dy}, r.size};
}
inline Rect intersectRect(const Rect& a, const Rect& b) {
    const double x0 = rectMinX(a) > rectMinX(b) ? rectMinX(a) : rectMinX(b);
    const double y0 = rectMinY(a) > rectMinY(b) ? rectMinY(a) : rectMinY(b);
    const double x1 = rectMaxX(a) < rectMaxX(b) ? rectMaxX(a) : rectMaxX(b);
    const double y1 = rectMaxY(a) < rectMaxY(b) ? rectMaxY(a) : rectMaxY(b);
    if (x1 <= x0 || y1 <= y0) {
        return zeroRect();
    }
    return Rect{Point{x0, y0}, Size{x1 - x0, y1 - y0}};
}
inline Rect unionRect(const Rect& a, const Rect& b) {
    if (isEmptyRect(a)) return b;
    if (isEmptyRect(b)) return a;
    const double x0 = rectMinX(a) < rectMinX(b) ? rectMinX(a) : rectMinX(b);
    const double y0 = rectMinY(a) < rectMinY(b) ? rectMinY(a) : rectMinY(b);
    const double x1 = rectMaxX(a) > rectMaxX(b) ? rectMaxX(a) : rectMaxX(b);
    const double y1 = rectMaxY(a) > rectMaxY(b) ? rectMaxY(a) : rectMaxY(b);
    return Rect{Point{x0, y0}, Size{x1 - x0, y1 - y0}};
}
inline bool intersectsRect(const Rect& a, const Rect& b) {
    return !isEmptyRect(intersectRect(a, b));
}
inline bool containsRect(const Rect& outer, const Rect& inner) {
    return rectMinX(inner) >= rectMinX(outer) && rectMaxX(inner) <= rectMaxX(outer) &&
           rectMinY(inner) >= rectMinY(outer) && rectMaxY(inner) <= rectMaxY(outer);
}

// -----------------------------------------------------------------------------
// NSStringFromRect / NSStringFromPoint 相当（ログ・デバッグ用）
// -----------------------------------------------------------------------------
std::string stringFromPoint(const Point& p);
std::string stringFromSize(const Size& s);
std::string stringFromRect(const Rect& r);

// 整数化した矩形（画像処理で頻出）
struct IntRect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
};
inline IntRect intRect(const Rect& r) {
    return IntRect{static_cast<int>(std::floor(r.origin.x)),
                   static_cast<int>(std::floor(r.origin.y)),
                   static_cast<int>(std::floor(r.size.width)),
                   static_cast<int>(std::floor(r.size.height))};
}

}  // namespace ty

#endif  // TY_FOUNDATION_TYPES_H
