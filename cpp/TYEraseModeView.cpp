// =============================================================================
//  src/TYEraseModeView.cpp
//  移植元：source/TYEraseModeView.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  テキストウインドウ消去モード。メインビューの上に重ねる透明なビューで、
//  クリック／キー入力のいずれでも endMode を呼んで元の画面に戻る。
//  原実装の -drawRect: は空（＝自分では何も描かないオーバーレイ）。
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//  1. Redistributions of source code must retain the above copyright notice.
//  2. Redistributions in binary form must reproduce the above copyright notice.
//  THIS SOFTWARE IS PROVIDED ``AS IS'' WITHOUT ANY WARRANTY.
// =============================================================================
#include "TYEraseModeView.h"

#include "TYMainController.h"

namespace ty {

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

}  // namespace ty
