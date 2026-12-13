//
//  TYVisualNovelView.m
//  Tukuyomi
//
//  Created by toveta on Tue Sep 25 2001.
//  Copyright (c) 2001 toveta. All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY toveta ``AS IS'' AND ANY EXPRESS OR 
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. 
 * IN NO EVENT SHALL toveta OR CONTRIBUTORS BE LIABLE FOR ANY 
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND 
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT 
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF 
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "TYVisualNovelView.h"

#include <cmath>

#include <foundation/Foundation.h>
#include "TYEnviroment.h"
#include "TYKeyBind.h"


namespace {

// 原マクロ POINT_DIV / RECT_DIV / RECT_MUL
Point pointDiv(Point point, float scale) {
    point.x /= scale;
    point.y /= scale;
    return point;
}

Rect rectDiv(Rect rect, float scale) {
    rect.origin.x /= scale;
    rect.origin.y /= scale;
    rect.size.width /= scale;
    rect.size.height /= scale;
    return rect;
}

Rect rectMul(Rect rect, float scale) {
    rect.origin.x *= scale;
    rect.origin.y *= scale;
    rect.size.width *= scale;
    rect.size.height *= scale;
    return rect;
}

}  // namespace

TYVisualNovelView::TYVisualNovelView() = default;

TYVisualNovelView::TYVisualNovelView(Rect frame) : View(frame) {}

// 原 -(void)setTarget:
void TYVisualNovelView::setTarget(TYController* aTarget) { target = aTarget; }

// 原 -drawRect:
void TYVisualNovelView::drawRect(Rect rect) {
    if (directDraw) {
        if (equalRects(rect, directInRect) && directDrawImage_) {
            directDrawImage_->drawInRect(directInRect, directFromRect, CompositingOperation::Copy, 1.0);
            directDraw = false;
            directDrawImage_.reset();
            return;
        }
    }

    if (isScale) {
        if (sourceImage) {
            const Rect fRect = rectDiv(rect, scale_);
            sourceImage->drawInRect(rect, fRect, CompositingOperation::Copy, 1.0);
        } else {
            graphics::fillRect(rect, Color::blackColor());
        }
    } else {
        if (sourceImage) {
            sourceImage->compositeToPointFromRect(rect.origin, rect, CompositingOperation::Copy);
        } else {
            graphics::fillRect(rect, Color::blackColor());
        }
    }

    if (directDraw) {
        if (directDrawImage_) {
            directDrawImage_->drawInRect(directInRect, directFromRect, CompositingOperation::Copy, 1.0);
        }
        directDraw = false;
        directDrawImage_.reset();
    }
}

// 原 -isOpaque
bool TYVisualNovelView::isOpaque() const { return true; }

// 原 -image / -setImage:
Ptr<Image> TYVisualNovelView::image() const { return sourceImage; }

void TYVisualNovelView::setImage(Ptr<Image> image) { sourceImage = std::move(image); }

// 原 -directDrawImage:inRect:fromRect:
//   画面の一部だけを直接描き換える（スクロールやカーソル描画の高速化用）。
void TYVisualNovelView::directDrawImage(Ptr<Image> image, Rect inRect, Rect fromRect) {
    directDraw = true;
    directDrawImage_ = std::move(image);
    if (isScale) {
        inRect = rectMul(inRect, scale_);
    }
    directInRect = inRect;
    directFromRect = fromRect;
    setNeedsDisplayInRect(directInRect);
}

// 原 -setScaling: / -isScaling / -scale
void TYVisualNovelView::setScaling(float s) {
    isScale = (s != 1.0f);
    scale_ = s;
}

bool TYVisualNovelView::isScaling() const { return isScale; }

float TYVisualNovelView::scale() const { return scale_; }

// 原 -setNeedsDisplayScalingRect:
void TYVisualNovelView::setNeedsDisplayScalingRect(Rect sRect) {
    if (isScale) {
        sRect = rectMul(sRect, scale_);
    }
    setNeedsDisplayInRect(sRect);
}

// 原 -mouseDown:
void TYVisualNovelView::mouseDown(Event* theEvent) {
    if (!target) return;
    if (theEvent && (theEvent->modifierFlags() & ControlKeyMask)) {
        target->cancel_action(this);
    } else {
        target->select_action();
    }
}

// 原 -rightMouseDown:
void TYVisualNovelView::rightMouseDown(Event* theEvent) {
    if (!target) return;
    target->cancel_action(this);
}

// 原 -keyDown:
//   原実装は TYSelectorForKeycode() で SEL を引いて performSelector: していた。
//   移植後は TYKeyAction を switch で分派する。
void TYVisualNovelView::keyDown(Event* theEvent) {
    Cursor::setHiddenUntilMouseMoves(true);
    if (!target || !theEvent) return;

    switch (TYKeyBind::actionForKeyCode(theEvent->keyCode())) {
        case TYKeyAction::SelectAction:
            target->select_action();
            break;
        case TYKeyAction::CancelAction:
            target->cancel_action(this);
            break;
        case TYKeyAction::UpAction:
            target->up_action();
            break;
        case TYKeyAction::DownAction:
            target->down_action();
            break;
        case TYKeyAction::None:
        default:
            break;
    }
}

// 原 -mouseMoved:
void TYVisualNovelView::mouseMoved(Event* theEvent) {
    if (!target || !theEvent) return;
    Point point = convertPoint(theEvent->locationInWindow(), nullptr);
    if (isScale) {
        point = pointDiv(point, scale_);
    }
    target->move_mouse(point);
}

// 原 -scrollWheel:
void TYVisualNovelView::scrollWheel(Event* theEvent) {
    if (!target || !theEvent) return;
    if (theEvent->deltaY() > 0.0) {
        target->up_action();
    } else {
        target->down_action();
    }
}

// 原 -acceptsFirstResponder
bool TYVisualNovelView::acceptsFirstResponder() const { return true; }
