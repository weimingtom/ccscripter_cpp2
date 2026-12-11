//
//  TYWaitCursor.m
//  Tukuyomi
//
//  Created by toveta on Sat Mar 09 2002.
//  Copyright (c) 2001 toveta All rights reserved.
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

#include "TYWaitCursor.h"

#include <string>

#include "TYCellImage.h"
#include "TYResourceServer.h"
#include "TYStageManager.h"

namespace {

// 原実装は -forwardInvocation: でセルイメージへ描画を転送していた。
// 移植後は描画の入口で動的型判定を行う。
void compositeCursorImage(Image* image, Point point, CompositingOperation op) {
    if (!image) return;
    if (auto* cellImage = dynamic_cast<TYCellImage*>(image)) {
        cellImage->compositeToPoint(point, op);
        return;
    }
    image->compositeToPoint(point, op);
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 -(id)initWithResource:offset:absolute:
//   パスが空なら nil を返すため、static ファクトリにして失敗時は空の Ptr を返す。
// -----------------------------------------------------------------------------
TYWaitCursor::TYWaitCursor(const std::string& aPath, Point point, bool aBool) {
    resourcePath = aPath;
    offset = point;
    isAbsolute = aBool;
}

Ptr<TYWaitCursor> TYWaitCursor::createWithResource(const std::string& aPath, Point point, bool aBool) {
    // 原 if(![ aPath length ]) { ... return nil; }
    if (aPath.empty()) return nullptr;

    // コンストラクタが protected のため make<T>() (= std::make_shared) は使えない。
    return Ptr<TYWaitCursor>(new TYWaitCursor(aPath, point, aBool));
}

// -----------------------------------------------------------------------------
// 原 -(void)loadImage（遅延読み込み。一度だけ実行する）
// -----------------------------------------------------------------------------
void TYWaitCursor::loadImage() {
    if (isLoad) return;
    isLoad = true;

    cursorImage = TYResourceServer::sharedServer()->getImage(resourcePath, true, true);
    if (!cursorImage) return;

    if (cursorImage->isAnimate()) {
        cursorImage->setDelegate(this);
    }

    cursorSize = cursorImage->size();

    bufferImage = Image::imageWithSize(cursorSize);
}

// -----------------------------------------------------------------------------
// 原 -(id)compositeLayer（delegate への転送）
// -----------------------------------------------------------------------------
Ptr<Image> TYWaitCursor::compositeLayer() {
    auto* manager = static_cast<TYStageManager*>(delegate);
    if (!manager) return nullptr;
    return manager->compositeLayer();
}

// -----------------------------------------------------------------------------
// 原 -(void)drawToView:point:
// -----------------------------------------------------------------------------
void TYWaitCursor::drawToView(View* aView, Point point) {
    targetView = aView;

    loadImage();
    if (!cursorImage) return;

    if (isAbsolute) {
        targetPoint = makePoint(offset.x, VSCREEN_HEIGHT - offset.y - cursorImage->size().height);
    } else {
        targetPoint = point;
        targetPoint.x += offset.x;
        targetPoint.y += -offset.y;
        targetPoint.y += -cursorImage->size().height;
    }

    if (cursorImage->isAnimate() && !cursorImage->isPlaying()) {
        cursorImage->play();
    }

    drawImage(true);
}

// -----------------------------------------------------------------------------
// 原 -(void)didChangeCell:(id)sender（TYAnimationCellImage の delegate）
// -----------------------------------------------------------------------------
void TYWaitCursor::didChangeCell(Object* sender) {
    (void)sender;
    drawImage(true);
}

// -----------------------------------------------------------------------------
// 原 -(void)drawImage:(BOOL)aBool
// -----------------------------------------------------------------------------
void TYWaitCursor::drawImage(bool aBool) {
    if (!bufferImage) return;

    // 原 NSMakeRect(targetPoint.x, (isAbsolute) ? VSCREEN_HEIGHT -offset.y -cursorSize.height
    //                                          : targetPoint.y, ...)
    const Rect inRect =
        makeRect(targetPoint.x,
                 (isAbsolute) ? VSCREEN_HEIGHT - offset.y - cursorSize.height : targetPoint.y,
                 cursorSize.width, cursorSize.height);

    // オフスクリーンを取得
    const Ptr<Image> offscreen = compositeLayer();

    // バッファにコピー
    bufferImage->lockFocus();
    eraseRect(makeRect(0.0, 0.0, inRect.size.width, inRect.size.height));
    if (offscreen) {
        offscreen->compositeToPointFromRect(zeroPoint(), inRect, CompositingOperation::Copy);
    }

    if (aBool) {
        compositeCursorImage(cursorImage.get(), zeroPoint(), CompositingOperation::SourceOver);
    }
    bufferImage->unlockFocus();

    // ウインドウに描画
    if (targetView) {
        targetView->directDrawImage(bufferImage, inRect,
                                    makeRect(0.0, 0.0, cursorSize.width, cursorSize.height));
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)clear
// -----------------------------------------------------------------------------
void TYWaitCursor::clear() {
    if (!cursorImage) return;

    stop();

    // 原 [ targetView setImage:[ delegate compositeLayer ] ]
    //   View に -setImage: が無いため、裏画面へ合成して再描画要求を出す。
    if (targetView) {
        const Ptr<Image> layer = compositeLayer();
        if (layer) {
            Ptr<Image> target = targetView->backingImage();
            if (!target) {
                target = Image::imageWithSize(targetView->bounds().size);
                targetView->setBackingImage(target);
            }
            if (target) {
                target->lockFocus();
                layer->compositeToPoint(zeroPoint(), CompositingOperation::Copy);
                target->unlockFocus();
            }
        }
        targetView->setNeedsDisplay(true);
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)stop
// -----------------------------------------------------------------------------
void TYWaitCursor::stop() {
    if (cursorImage && cursorImage->isAnimate() && cursorImage->isPlaying()) {
        cursorImage->stop();
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)resume
// -----------------------------------------------------------------------------
void TYWaitCursor::resume() {
    if (cursorImage && cursorImage->isAnimate()) cursorImage->resume();
}

// -----------------------------------------------------------------------------
// 原 -(NSString*)description
// -----------------------------------------------------------------------------
std::string TYWaitCursor::description() const {
    return ty::str("path=", resourcePath, " point=", offset, " absolute=", isAbsolute ? 1 : 0);
}

// -----------------------------------------------------------------------------
// NSCoding
// -----------------------------------------------------------------------------
void TYWaitCursor::encodeWithCoder(Coder& coder) const {
    coder.encodeObject(Value(resourcePath));
    coder.encodePoint(offset);
    coder.encodeBool(isAbsolute);
}

bool TYWaitCursor::decodeWithCoder(Coder& coder) {
    resourcePath = coder.decodeObject().stringValue();
    offset = coder.decodePoint();
    isAbsolute = coder.decodeBool();

    return true;
}

