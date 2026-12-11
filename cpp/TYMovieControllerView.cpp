//
//  TYMovieController.m
//  Tukuyomi
//
//  Created by toveta on Sun Jun 22 2003.
//  Copyright (c) 2003 toveta All rights reserved.
//
/*
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR 
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. 
 * IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE FOR ANY 
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND 
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT 
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF 
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "TYMovieControllerView.h"

#include "TYMainController.h"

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
