//
//  TYEraseModeView.m
//  Tukuyomi
//
//  Created by toveta on Tue Feb 04 2003.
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
 
#include "TYEraseModeView.h"

#include "TYMainController.h"

namespace {

// 原 -[ [ self retain ] autorelease ] 相当。
// 無頭 View は親の subviews が唯一の所有者なので、ビュー木から所有 Ptr を
// 取り出して、removeFromSuperview の間だけ寿命を保証する
// （removeFromSuperview は自分の Ptr を捨てるため、参照が最後の 1 本だと
//   その場で this が破棄されてしまう）。
Ptr<View> owningPointerFor(View* view) {
    if (view == nullptr) {
        return Ptr<View>();
    }
    // 1) 親の subviews に居れば、それが所有 Ptr。
    if (View* parent = view->superview()) {
        for (const Ptr<View>& subview : parent->subviews()) {
            if (subview.get() == view) {
                return subview;
            }
        }
    }
    // 2) ルート（内容ビュー）は Window が所有している。
    if (Window* window = view->window()) {
        Ptr<View> content = window->contentView();
        if (content.get() == view) {
            return content;
        }
    }
    return Ptr<View>();
}

}  // namespace

// 原 - (id)initWithFrame:(NSRect)frame controller:(id)aObj
TYEraseModeView::TYEraseModeView() = default;

TYEraseModeView::TYEraseModeView(Rect frame, TYMainController* aObj) : View(frame), controller(aObj) {}

// 原 - (void)drawRect:(NSRect)rect
//
// 移植メモ：原実装は空。このビューは「入力を横取りしてモードを抜ける」ためだけに
// 存在し、下のメインビュー（テキストウインドウを消した状態）がそのまま見える。
void TYEraseModeView::drawRect(Rect rect) {
    (void)rect;
}

// 原 -(BOOL)acceptsFirstResponder
bool TYEraseModeView::acceptsFirstResponder() const {
    return true;
}

// 原 - (void)mouseDown:(NSEvent*)theEvent
void TYEraseModeView::mouseDown(Event* theEvent) {
    (void)theEvent;
    endMode();
}

// 原 - (void)keyDown:(NSEvent*)theEvent
void TYEraseModeView::keyDown(Event* theEvent) {
    (void)theEvent;
    endMode();
}

// 原 - (void)rightMouseDown:(NSEvent*)theEvent
void TYEraseModeView::rightMouseDown(Event* theEvent) {
    (void)theEvent;
    endMode();
}

// 原 - (void)scrollWheel:(NSEvent *)theEvent
void TYEraseModeView::scrollWheel(Event* theEvent) {
    // 原実装は空（スクロールではモードを抜けない）。
    (void)theEvent;
}

// 原 -(void)endMode
void TYEraseModeView::endMode() {
    // 原：removeFromSuperview で自分が破棄され得るため、先に寿命を確保する。
    Ptr<View> keepAlive = owningPointerFor(this);

    // 原の [ self window ] / [ self superview ] はこのあとの
    // removeFromSuperview で無効になるため、先に取り出しておく。
    Window* targetWindow = window();
    Ptr<View> parentView = owningPointerFor(superview());

    // 原：[ [ self window ] makeFirstResponder:[ self superview ] ];
    if (targetWindow != nullptr) {
        targetWindow->makeFirstResponder(parentView);
    }

    // 原：[ controller exitSystemModeResumeStatus:YES ];
    if (controller != nullptr) {
        controller->exitSystemModeResumeStatus(true);
    }

    // 原：[ [ self retain ] autorelease ]; [ self removeFromSuperview ];
    //     keepAlive が関数を抜けるまで自分を生かしておく。
    removeFromSuperview();
}
