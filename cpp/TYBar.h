// =============================================================================
//  ty/TYBar.h
//  移植元：source/TYBar.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYBAR_H
#define TY_TYBAR_H

#include <string>

#include "Foundation.h"

namespace ty {

// bar 命令で表示する矩形バー。
class TYBar : public Object {
public:
    // 原 -initWithRect:color:
    TYBar(Rect aRect, const Color& aColor);
    ~TYBar() override = default;

    std::string className() const override { return "TYBar"; }

    void draw();

    // implementation of NSCoding
    void encodeWithCoder(Coder& coder) const;
    bool decodeWithCoder(Coder& coder);

protected:
    Rect barRect;
    Color barColor;  // 原 NSColor *barColor
};

}  // namespace ty

#endif  // TY_TYBAR_H
