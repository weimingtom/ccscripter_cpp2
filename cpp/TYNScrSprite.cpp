//
//  TYNScrSprite.m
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

#include "TYNScrSprite.h"

#include <string>

#include "TYStageManager.h"  // VSCREEN_HEIGHT / TYVirtualScreenRect

// 原 extern NSString* const TYSpriteAnimationNotification
const std::string TYSpriteAnimationNotification = "TYSpriteAnimationNotification";

// -----------------------------------------------------------------------------
// 原 -(id)initWithID:path:point:alpha:visible:
// -----------------------------------------------------------------------------
TYNScrSprite::TYNScrSprite(int idNo, const std::string& aPath, Point point, const Value& alphaNum,
                           bool aBool) {
    spriteID_ = idNo;
    imagePath = aPath;

    visible_ = aBool;
    loadImageFromPath();

    const Size imageSize = sourceImage_ ? sourceImage_->size() : zeroSize();

    drawPoint.x = point.x;
    drawPoint.y = VSCREEN_HEIGHT - imageSize.height - point.y;

    // 原 if(alphaNum) alpha = [ alphaNum intValue ]
    if (!alphaNum.isNone()) alpha = alphaNum.intValue();
}

// -----------------------------------------------------------------------------
// 原 -(void)moveX:Y:alpha:
// -----------------------------------------------------------------------------
void TYNScrSprite::moveX(const Value& x, const Value& y, const Value& alphaNum) {
    drawPoint.x += x.intValue();
    drawPoint.y -= y.intValue();  // MacではY座標軸が反転している。
    alpha += alphaNum.intValue();

    if (alpha < 0) {
        alpha = 0;
    } else if (alpha > SPRITE_ALPHA_MAX) {
        alpha = SPRITE_ALPHA_MAX;
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)absoluteMoveX:Y:alpha:
// -----------------------------------------------------------------------------
void TYNScrSprite::absoluteMoveX(const Value& x, const Value& y, const Value& alphaNum) {
    const Ptr<Image> image = sourceImage();

    drawPoint.x = x.intValue();
    drawPoint.y = VSCREEN_HEIGHT - (image ? image->size().height : 0.0) - y.intValue();

    if (!alphaNum.isNone()) {
        alpha = alphaNum.intValue();
        if (alpha < 0) {
            alpha = 0;
        } else if (alpha > SPRITE_ALPHA_MAX) {
            alpha = SPRITE_ALPHA_MAX;
        }
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)setVisible:(BOOL)aBool
//   アニメーション画像なら表示状態に合わせて再生／停止する。
// -----------------------------------------------------------------------------
void TYNScrSprite::setVisible(bool aBool) {
    if (visible_ == aBool) {
        return;
    }

    visible_ = aBool;
    if (sourceImage_ && sourceImage_->isAnimate()) {
        if (visible_ && !sourceImage_->isPlaying()) {
            sourceImage_->play();
            sourceImage_->setDelegate(this);
        } else if (!visible_ && sourceImage_->isPlaying()) {
            sourceImage_->stop();
        }
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)draw（override）
// -----------------------------------------------------------------------------
void TYNScrSprite::draw() {
    if (visible_) TYSprite::draw();
}

// -----------------------------------------------------------------------------
// 原 -(void)loadImageFromPath（override）
//   MEMO:立ち絵のアニメ対応を実装した場合はこのコードはスーパークラスに移る。
// -----------------------------------------------------------------------------
void TYNScrSprite::loadImageFromPath() {
    TYSprite::loadImageFromPath();

    if (sourceImage_ && sourceImage_->isAnimate() && visible_) {
        sourceImage_->play();
        sourceImage_->setDelegate(this);
    }
}

// -----------------------------------------------------------------------------
// implementation of NSCoding
// -----------------------------------------------------------------------------
void TYNScrSprite::encodeWithCoder(Coder& coder) const {
    TYSprite::encodeWithCoder(coder);

    coder.encodeInt(spriteID_);
    coder.encodeBool(visible_);
}

bool TYNScrSprite::decodeWithCoder(Coder& coder) {
    TYSprite::decodeWithCoder(coder);

    spriteID_ = coder.decodeInt();
    visible_ = coder.decodeBool();

    return true;
}

// -----------------------------------------------------------------------------
// 原 -(NSString*)description
// -----------------------------------------------------------------------------
std::string TYNScrSprite::description() const {
    return "ID=" + std::to_string(spriteID_) + ",point=" + stringFromPoint(drawPoint) +
           ",alpha=" + std::to_string(alpha);
}

// -----------------------------------------------------------------------------
// 原 -(void)didChangeCell:(id)sender（TYAnimationCellImage の delegate）
// -----------------------------------------------------------------------------
void TYNScrSprite::didChangeCell(Object* sender) {
    (void)sender;

    NotificationCenter::defaultCenter().postNotificationName(TYSpriteAnimationNotification, this);
}
