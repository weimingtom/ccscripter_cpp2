//
//  TYButtonManager.m
//  Tukuyomi
//
//  Created by toveta on Thu Oct 11 2001.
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

#include "TYButtonManager.h"

#include <string>

#include "TYStageManager.h"

namespace {

// rectMap（1 バイト/ピクセル）へ矩形を書き込む。
// 値は btnArray の 1 ベースインデックス。
void writeRectMap(Data& rectMap, Rect rect, int index) {
    unsigned char* map = rectMap.mutableBytes();
    if (!map) return;

    rect = intersectRect(rect, TYVirtualScreenRect());

    const int x0 = static_cast<int>(rect.origin.x);
    const int y0 = static_cast<int>(rect.origin.y);
    const int width = static_cast<int>(rect.size.width);
    const int height = static_cast<int>(rect.size.height);

    for (int i = 0; i < height; ++i) {
        const int y = y0 + i;
        if (y < 0 || y >= VSCREEN_HEIGHT) continue;
        unsigned char* ptr = map + static_cast<size_t>(x0) +
                             static_cast<size_t>(y) * static_cast<size_t>(VSCREEN_WIDTH);
        for (int j = 0; j < width; ++j, ++ptr) {
            const int x = x0 + j;
            if (x < 0 || x >= VSCREEN_WIDTH) continue;
            *ptr = static_cast<unsigned char>(index);
        }
    }
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 -(id)initWithImage:(NSImage*)srcImage
// -----------------------------------------------------------------------------
TYButtonManager::TYButtonManager(Ptr<Image> srcImage) : sourceImage_(std::move(srcImage)) {
    // インスタンスの確保
    drawBuffer = Image::imageWithSize(TYVirtualScreenSize());

    beforeSelection = TYButtonUnInitialize;

    rectMap_ = Data(static_cast<size_t>(VSCREEN_WIDTH) * static_cast<size_t>(VSCREEN_HEIGHT));
}

// -----------------------------------------------------------------------------
// 原 -(void)addButton:x:y:width:height:selx:sely:
// -----------------------------------------------------------------------------
void TYButtonManager::addButton(const Value& no, const Value& x, const Value& y, const Value& width,
                                const Value& height, const Value& selx, const Value& sely) {
    const int w = width.intValue();
    const int h = height.intValue();
    const int sx = selx.intValue();
    const int sy = sely.intValue();
    const Rect rect = makeRect(x.intValue(), VSCREEN_HEIGHT - y.intValue() - h, w, h);

    // 未選択状態のイメージを作成（原実装は中身を描き込まない＝透明な矩形）
    const Ptr<Image> unselImage = Image::imageWithSize(w, h);

    // 選択状態のイメージを作成
    const Ptr<Image> selImage = Image::imageWithSize(w, h);
    const Size srcSize = sourceImage_ ? sourceImage_->size() : zeroSize();
    selImage->lockFocus();
    if (sourceImage_) {
        sourceImage_->compositeToPointFromRect(
            zeroPoint(), makeRect(sx, srcSize.height - h - sy, w, h), CompositingOperation::SourceOver);
    }
    selImage->unlockFocus();

    // ボタン定義の追加
    btnArray.push_back(make<TYButton>(no, unselImage, selImage, rect));

    // マウス反応用のビットマップ定義
    writeRectMap(rectMap_, rect, static_cast<int>(btnArray.size()));
}

// -----------------------------------------------------------------------------
// 原 -(void)initialButtonImage
// -----------------------------------------------------------------------------
void TYButtonManager::initialButtonImage() {
    // 初期化されていなければ、全てのボタンを描く
    if (beforeSelection == TYButtonUnInitialize) {
        // 原実装は drawBuffer へ lockFocus せずに描画していた（現在の描画先へ
        // 描いてしまう）。移植後は意図どおり drawBuffer を描画先にする。
        if (!drawBuffer) drawBuffer = Image::imageWithSize(TYVirtualScreenSize());
        drawBuffer->lockFocus();
        for (const Ptr<TYButton>& button : btnArray) {
            button->drawWithSelect(false);
        }
        drawBuffer->unlockFocus();

        beforeSelection = TYButtonNoSelected;
        return;
    }
}

// -----------------------------------------------------------------------------
// 原 -(int)selectedButtonID
// -----------------------------------------------------------------------------
int TYButtonManager::selectedButtonID() {
    if (beforeSelection > 0 && static_cast<size_t>(beforeSelection) <= btnArray.size()) {
        return btnArray[static_cast<size_t>(beforeSelection - 1)]->idNo().intValue();
    }
    return 0;
}

// -----------------------------------------------------------------------------
// 原 -(int)incToIndex（上キーを押した結果のインデックス）
// -----------------------------------------------------------------------------
int TYButtonManager::incToIndex() {
    const int count = static_cast<int>(btnArray.size());

    if (!count) {
        return 0;
    }

    const int nowSelection = beforeSelection + 1;
    if (nowSelection > count) {
        return 1;
    } else {
        return nowSelection;
    }
}

// -----------------------------------------------------------------------------
// 原 -(int)decToIndex（下キーを押した結果のインデックス）
// -----------------------------------------------------------------------------
int TYButtonManager::decToIndex() {
    const int count = static_cast<int>(btnArray.size());

    if (!count) {
        return 0;
    }

    const int nowSelection = beforeSelection - 1;
    if (nowSelection <= 0) {
        return count;
    } else {
        return nowSelection;
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)drawWithSelection:(int)status
// -----------------------------------------------------------------------------
void TYButtonManager::drawWithSelection(int status) {
    if (!drawBuffer) drawBuffer = Image::imageWithSize(TYVirtualScreenSize());

    drawBuffer->lockFocus();
    {
        // 前回選択状態だったボタンを非選択状態で描く
        if (beforeSelection > 0 && static_cast<size_t>(beforeSelection) <= btnArray.size()) {
            btnArray[static_cast<size_t>(beforeSelection - 1)]->drawWithSelect(false);
        }

        // 今回選択されたボタンを選択状態で描く
        if (status > 0 && static_cast<size_t>(status) <= btnArray.size()) {
            btnArray[static_cast<size_t>(status - 1)]->drawWithSelect(true);
        }
    }
    drawBuffer->unlockFocus();

    drawBuffer->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
    beforeSelection = status;
}

// -----------------------------------------------------------------------------
// 原 -(NSString*)description
// -----------------------------------------------------------------------------
std::string TYButtonManager::description() const {
    std::string result = "(";
    bool first = true;
    for (const Ptr<TYButton>& button : btnArray) {
        if (!first) result += ", ";
        result += button->description();
        first = false;
    }
    result += ")";
    return result;
}

// =============================================================================
//  TYButton
// =============================================================================
// 原 -(id)initWithID:image:selectedImage:rect:（TYButtonManager.h 側）
TYButton::TYButton(const Value& no, Ptr<Image> unselImage, Ptr<Image> selImage, Rect aRect)
    : idno(no), unselectedImage(std::move(unselImage)), selectedImage(std::move(selImage)),
      drawRect(aRect) {}

// 原 -(id)initWithID:selectedImage:rect:（TYExtraButtonManager.h 側）
//   未選択イメージを持たない（＝非選択時は矩形をクリアするだけの）ボタン。
TYButton::TYButton(const Value& no, Ptr<Image> selImage, Rect aRect)
    : idno(no), selectedImage(std::move(selImage)), drawRect(aRect) {}

// -----------------------------------------------------------------------------
// 原 -(void)drawWithSelect:(BOOL)aBool
//   原実装は 2 種類あった（TYButtonManager.m 版は未選択画像も描く、
//   TYExtraButtonManager.m 版は選択時のみ描く）。移植後は 1 クラスに統合されて
//   いるため、未選択画像があれば描き、無ければクリアのみという合成動作にする。
// -----------------------------------------------------------------------------
void TYButton::drawWithSelect(bool aBool) {
    // 自身のRectをクリアしてから描画
    //   原 NSRectFillUsingOperation(drawRect, NSCompositeClear) 相当
    eraseRect(drawRect);

    const Ptr<Image> drawImage = (aBool) ? selectedImage : unselectedImage;
    if (drawImage) drawImage->compositeToPoint(drawRect.origin, CompositingOperation::SourceOver);
}

// -----------------------------------------------------------------------------
// 原 -(NSString*)description
// -----------------------------------------------------------------------------
std::string TYButton::description() const {
    return ty::str("ID=", idno, ",Rect=", drawRect,
                   ",unselImage=", unselectedImage ? "yes" : "nil",
                   ",selectedImage=", selectedImage ? "yes" : "nil");
}

