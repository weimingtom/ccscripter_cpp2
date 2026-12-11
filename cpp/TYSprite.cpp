//
//  TYSprite.m
//  Tukuyomi
//
//  Created by toveta on Fri Oct 19 2001.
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

#include "TYSprite.h"

#include <string>

#include "TYCellImage.h"
#include "TYResourceServer.h"

namespace {

// 原実装は -forwardInvocation: で全メッセージを（TYCellImage なら）currentImage へ
// 転送していた。移植後は描画の入口で動的型判定を行う。
void compositeSpriteImage(Image* image, Point point, CompositingOperation op) {
    if (!image) return;
    if (auto* cellImage = dynamic_cast<TYCellImage*>(image)) {
        cellImage->compositeToPoint(point, op);
        return;
    }
    image->compositeToPoint(point, op);
}

void dissolveSpriteImage(Image* image, Point point, double fraction) {
    if (!image) return;
    if (auto* cellImage = dynamic_cast<TYCellImage*>(image)) {
        cellImage->dissolveToPoint(point, fraction);
        return;
    }
    image->dissolveToPoint(point, fraction);
}

}  // namespace

// 原 @implementation に -init が無いため、メンバは既定初期化のみ
// （alpha = 0 / drawPoint = 原点。原 ObjC の ivar ゼロ初期化と同じ）。
TYSprite::TYSprite() = default;

// -----------------------------------------------------------------------------
// 原 -(void)draw
// -----------------------------------------------------------------------------
void TYSprite::draw() {
    if (alpha <= 0) {
        return;
    } else if (alpha < SPRITE_ALPHA_MAX) {
        // 原 compositeToPoint:operation:NSCompositeSourceOver fraction:alpha/255
        dissolveSpriteImage(sourceImage().get(), drawPoint,
                            static_cast<double>(alpha) / SPRITE_ALPHA_MAX);
    } else {
        compositeSpriteImage(sourceImage().get(), drawPoint, CompositingOperation::SourceOver);
    }
}

// -----------------------------------------------------------------------------
// 原 -(NSRect)rect
// -----------------------------------------------------------------------------
Rect TYSprite::rect() {
    const Ptr<Image> image = sourceImage();
    const Size size = image ? image->size() : zeroSize();

    TY_ASSERT(image, "failed to get Rectangle from Sprite,sprite has no Image");

    return makeRect(drawPoint.x, drawPoint.y, size.width, size.height);
}

// -----------------------------------------------------------------------------
// 原 -(void)loadImageFromPath
// -----------------------------------------------------------------------------
void TYSprite::loadImageFromPath() {
    sourceImage_ = TYResourceServer::sharedServer()->getImage(imagePath, true, true);
}

// -----------------------------------------------------------------------------
// 原 -(NSImage*)sourceImage（遅延読み込み）
// -----------------------------------------------------------------------------
Ptr<Image> TYSprite::sourceImage() {
    if (!sourceImage_) loadImageFromPath();
    return sourceImage_;
}

// -----------------------------------------------------------------------------
// 原 -(void)setCell:(int)cellNo
//   原実装は変化球で image の -changeCell: を呼ぶだけ。NSImage 側のカテゴリ実装は
//   ログを出すだけなので、移植後はセルイメージ以外は何もしない。
// -----------------------------------------------------------------------------
void TYSprite::setCell(int cellNo) {
    if (auto* cellImage = dynamic_cast<TYCellImage*>(sourceImage_.get())) {
        cellImage->changeCell(cellNo);
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)convertAlphaOfFix
// -----------------------------------------------------------------------------
void TYSprite::convertAlphaOfFix() { alpha = alpha * SPRITE_ALPHA_MAX / 100; }

// -----------------------------------------------------------------------------
// implementation of NSCoding
// -----------------------------------------------------------------------------
void TYSprite::encodeWithCoder(Coder& coder) const {
    coder.encodeObject(Value(imagePath));
    coder.encodePoint(drawPoint);
    coder.encodeInt(alpha);
}

bool TYSprite::decodeWithCoder(Coder& coder) {
    imagePath = coder.decodeObject().stringValue();
    drawPoint = coder.decodePoint();
    alpha = coder.decodeInt();

    return true;
}
