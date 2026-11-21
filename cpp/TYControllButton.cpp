// =============================================================================
//  ty/TYControllButton.cpp
//  移植元：source/TYControllButton.m
//
//  セルイメージを表示するコントロール（原 NSControl 派生）。
//  原実装は NSActionCell に cellImage を渡していた。移植後の Control は
//  セル（NSCell）を持たないため、cellImage をメンバとして保持し、
//  描画は所有者（ビュー）が cellImage() を引いて行う。
//  クリック時の動作（target/action への通知・nextResponder への転送）は原実装どおり。
// =============================================================================
#include "TYControllButton.h"

#include "TYCellImage.h"

namespace ty {

// -----------------------------------------------------------------------------
// 原 -(id)initWithFrame:cellImage:
//   原実装は [[NSActionCell alloc] initImageCell:] でセルを作っていたが、
//   移植後の Control にセルは無いため cellImage を直接保持する。
// -----------------------------------------------------------------------------
TYControllButton::TYControllButton(Rect aFrame, Ptr<TYCellImage> aImage)
    : Control(aFrame), cellImage_(std::move(aImage)) {}

// -----------------------------------------------------------------------------
// 原 -(void)changeCell:(int)aIndex
// -----------------------------------------------------------------------------
void TYControllButton::changeCell(int aIndex) {
    if (cellImage_) cellImage_->changeCell(aIndex);
    setNeedsDisplay(true);
}

// -----------------------------------------------------------------------------
// 原 -(void)mouseDown:(NSEvent*)theEvent
// -----------------------------------------------------------------------------
void TYControllButton::mouseDown(Event* event) {
    if (target()) {
        // 原 [ [ self target ] performSelector:[ self action ] withObject:self ]
        Control::performClick();
    } else if (nextResponder()) {
        nextResponder()->mouseDown(event);
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)rightMouseDown:(NSEvent*)theEvent
// -----------------------------------------------------------------------------
void TYControllButton::rightMouseDown(Event* event) {
    if (nextResponder()) nextResponder()->rightMouseDown(event);
}

}  // namespace ty
