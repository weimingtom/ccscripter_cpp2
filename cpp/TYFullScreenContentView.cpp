// =============================================================================
//  ty/TYFullScreenContentView.cpp
//  移植元：source/TYFullScreenContentView.m
//
//  フルスクリーン用ウインドウの内容ビュー（背景を黒で塗るだけ）。
// =============================================================================
#include "TYFullScreenContentView.h"

#include "Foundation.h"

namespace ty {

TYFullScreenContentView::TYFullScreenContentView() = default;

TYFullScreenContentView::TYFullScreenContentView(Rect frame) : View(frame) {}

// 原 -drawRect:
void TYFullScreenContentView::drawRect(Rect rect) { graphics::fillRect(rect, Color::blackColor()); }

}  // namespace ty
