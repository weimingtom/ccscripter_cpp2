//
//  TYCellImage.m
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

#include "TYCellImage.h"

#include <string>

#include "TYStringImage.h"

// -----------------------------------------------------------------------------
// 原 -(id)initWithImages:(NSArray*)aArray
// -----------------------------------------------------------------------------
TYCellImage::TYCellImage(const std::vector<Ptr<Image>>& aArray) : imageArray(aArray) {
    if (!imageArray.empty()) {
        currentCell_ = 0;
        currentImage = imageArray.front();
        // 原実装は -forwardInvocation: で -size 等を currentImage に転送していた。
        // 移植後は Image 側の状態をここで同期させる。
        if (currentImage) setSize(currentImage->size());
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)changeCell:(int)index
// -----------------------------------------------------------------------------
void TYCellImage::changeCell(int index) {
    // 原実装は範囲チェック無し（範囲外は NSRangeException）。
    // 移植後は範囲外を無視する（スクリプトの誤指定で落とさないため）。
    if (index < 0 || static_cast<size_t>(index) >= imageArray.size()) return;

    currentCell_ = index;

    currentImage = imageArray[static_cast<size_t>(index)];
    // 原 -forwardInvocation: による -size 転送の代替（上記ヘッダの移植メモ）。
    if (currentImage) setSize(currentImage->size());
}

// -----------------------------------------------------------------------------
// 原 -(NSString*)description
// -----------------------------------------------------------------------------
std::string TYCellImage::description() const {
    return "TYCellImage current=" + std::to_string(currentCell_) + ",images=" +
           std::to_string(imageArray.size());
}

// -----------------------------------------------------------------------------
// 描画の転送（原 -forwardInvocation: 相当）
//   currentImage が TYStringImage の場合は、その origin 加算版を呼ぶ
//   （原実装では動的転送の結果として TYStringImage の実装が使われていた）。
// -----------------------------------------------------------------------------
void TYCellImage::compositeToPoint(Point point, CompositingOperation op) {
    if (!currentImage) return;
    if (auto* stringImage = dynamic_cast<TYStringImage*>(currentImage.get())) {
        stringImage->compositeToPoint(point, op);
        return;
    }
    currentImage->compositeToPoint(point, op);
}

void TYCellImage::compositeToPointFromRect(Point point, Rect fromRect, CompositingOperation op) {
    if (!currentImage) return;
    if (auto* stringImage = dynamic_cast<TYStringImage*>(currentImage.get())) {
        stringImage->compositeToPointFromRect(point, fromRect, op);
        return;
    }
    currentImage->compositeToPointFromRect(point, fromRect, op);
}

void TYCellImage::dissolveToPoint(Point point, double fraction) {
    if (!currentImage) return;
    if (auto* stringImage = dynamic_cast<TYStringImage*>(currentImage.get())) {
        stringImage->dissolveToPoint(point, fraction);
        return;
    }
    currentImage->dissolveToPoint(point, fraction);
}

void TYCellImage::drawInRect(Rect inRect, Rect fromRect, CompositingOperation op, double fraction) {
    if (!currentImage) return;
    if (auto* stringImage = dynamic_cast<TYStringImage*>(currentImage.get())) {
        stringImage->drawInRect(inRect, fromRect, op, fraction);
        return;
    }
    currentImage->drawInRect(inRect, fromRect, op, fraction);
}
