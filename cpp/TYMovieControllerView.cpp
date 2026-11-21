// =============================================================================
//  src/TYMovieControllerView.cpp
//  移植元：source/TYMovieControllerView.m （原ファイル内の名前は TYMovieController.m）
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  ムービー再生中の入力受け皿。原実装は NSMovieView の上に重ねた透明な
//  NSView で、クリック／キー入力のどちらでも -endPlayMovie を呼ぶだけで、
//  自身は何も描画しない（コントローラバーは QuickTime 側が描いていた）。
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//  1. Redistributions of source code must retain the above copyright notice.
//  2. Redistributions in binary form must reproduce the above copyright notice.
//  THIS SOFTWARE IS PROVIDED ``AS IS'' WITHOUT ANY WARRANTY.
// =============================================================================
#include "TYMovieControllerView.h"

#include "TYMainController.h"

namespace ty {

// 原 -initWithFrame:（元ヘッダに宣言が無かったため移植ヘッダで公開している）
TYMovieControllerView::TYMovieControllerView() = default;

TYMovieControllerView::TYMovieControllerView(Rect frame) : View(frame) {}

// 原 -(void)setController:(id)aObj
void TYMovieControllerView::setController(TYMainController* aObj) {
    controller = aObj;
}

// 原 -(BOOL)acceptsFirstResponder
bool TYMovieControllerView::acceptsFirstResponder() const {
    return true;
}

// 原 -(void)mouseDown:(NSEvent*)theEvent
void TYMovieControllerView::mouseDown(Event* theEvent) {
    (void)theEvent;
    // nil メッセージ相当（controller が先に破棄されていても落とさない）
    if (controller != nullptr) {
        controller->endPlayMovie();
    }
}

// 原 -(void)keyDown:(NSEvent*)theEvent
void TYMovieControllerView::keyDown(Event* theEvent) {
    (void)theEvent;
    if (controller != nullptr) {
        controller->endPlayMovie();
    }
}

// 原 -(void)drawRect:(NSRect)aRect
//
// 移植メモ：
//   原実装の -drawRect: は空。ムービー映像とコントローラバーは NSMovieView
//   （QuickTime）が描画しており、このビューは入力を受けるためだけに存在する。
//   移植後は MoviePlayer バックエンドが映像を描くので、ここも同じく何も描かない
//   （CLICK を受ける透明なオーバーレイという役割をそのまま保つ）。
void TYMovieControllerView::drawRect(Rect aRect) {
    (void)aRect;
}

}  // namespace ty
