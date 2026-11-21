// =============================================================================
//  ty/TYBar.cpp
//  移植元：source/TYBar.m
//
//  bar 命令で表示する矩形バー。
//  バーの「割合」は ty_bar 命令側で幅に畳み込まれる（原 TYStageManager.m の
//  width *= max / now）ため、本クラスは与えられた矩形を単色で塗るだけ。
// =============================================================================
#include "TYBar.h"

namespace ty {

// -----------------------------------------------------------------------------
// 原 -(id)initWithRect:color:
// -----------------------------------------------------------------------------
TYBar::TYBar(Rect aRect, const Color& aColor) : barRect(aRect), barColor(aColor) {}

// -----------------------------------------------------------------------------
// 原 -(void)draw
//   原 [ barColor set ]; NSRectFill(barRect);
//   描画先は graphics の「現在の描画先」（lockFocus 済みの Image）。
// -----------------------------------------------------------------------------
void TYBar::draw() {
    setCurrentColor(barColor);
    fillRect(barRect);
}

// -----------------------------------------------------------------------------
// NSCoding
// -----------------------------------------------------------------------------
void TYBar::encodeWithCoder(Coder& coder) const {
    coder.encodeRect(barRect);
    // 原は NSColor をそのまま encode していた。移植後は HTML 形式の文字列で保存する。
    coder.encodeObject(Value(barColor.HTMLFormat()));
}

bool TYBar::decodeWithCoder(Coder& coder) {
    barRect = coder.decodeRect();
    barColor = Color::colorWithHTMLFormat(coder.decodeObject().stringValue());

    return true;
}

}  // namespace ty
