//
//  TYRespondRectManager.m
//  Tukuyomi
//
//  Created by toveta on Tue Nov 06 2001.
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

#include "TYRespondRectManager.h"

#include <cstring>

#include "TYStageManager.h"

// -----------------------------------------------------------------------------
// 原 -(id)initWithStageManager:(TYStageManager*)manager
//   原実装は stageManager を retain していたが、TYStageManager が本クラスを
//   Ptr で保持するため、移植後は非所有ポインタのままにする（循環参照の回避）。
// -----------------------------------------------------------------------------
TYRespondRectManager::TYRespondRectManager(TYStageManager* manager) : stageManager(manager) {
    // インスタンスの確保
    drawBuffer = Image::imageWithSize(TYVirtualScreenSize());

    beforeSelection = -1;

    rectMap_ = Data(static_cast<size_t>(VSCREEN_WIDTH) * static_cast<size_t>(VSCREEN_HEIGHT));
}

// -----------------------------------------------------------------------------
// 原 -(void)addSelection:(id)aButton rect:(NSRect)rect
// -----------------------------------------------------------------------------
void TYRespondRectManager::addSelection(Ptr<Object> aButton, Rect rect) {
    // cellImageを配列に突っ込む。
    btnArray.push_back(std::move(aButton));

    // rectMapに登録
    unsigned char* map = rectMap_.mutableBytes();
    if (!map) return;

    const int index = static_cast<int>(btnArray.size());

    // rect が画面サイズを超えないように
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

// -----------------------------------------------------------------------------
// 原 -(void)initialButtonImage
// -----------------------------------------------------------------------------
void TYRespondRectManager::initialButtonImage() { return; }

// -----------------------------------------------------------------------------
// 原 -(int)selectedButtonID
// -----------------------------------------------------------------------------
int TYRespondRectManager::selectedButtonID() {
    return beforeSelection;  // デフォルトではindex=idNo;
}

// -----------------------------------------------------------------------------
// 原 -(int)selectedIndex
// -----------------------------------------------------------------------------
int TYRespondRectManager::selectedIndex() {
    return beforeSelection;  // 常にindexを返す。
}

// -----------------------------------------------------------------------------
// 原 -(int)incToIndex
// -----------------------------------------------------------------------------
int TYRespondRectManager::incToIndex() {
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
// 原 -(int)decToIndex
// -----------------------------------------------------------------------------
int TYRespondRectManager::decToIndex() {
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
// 原 -(BOOL)changeSelection:(int)index
// -----------------------------------------------------------------------------
bool TYRespondRectManager::changeSelection(int index) {
    if (beforeSelection == index) return false;

    beforeSelection = index;

    return true;
}

// -----------------------------------------------------------------------------
// 原 -(void)draw
// -----------------------------------------------------------------------------
void TYRespondRectManager::draw() {
    if (drawBuffer) drawBuffer->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
}

// -----------------------------------------------------------------------------
// 原 -(void)clear
// -----------------------------------------------------------------------------
void TYRespondRectManager::clear() {
    // インスタンスの再確保またはクリアー
    drawBuffer = Image::imageWithSize(TYVirtualScreenSize());

    btnArray.clear();

    beforeSelection = -1;

    if (unsigned char* map = rectMap_.mutableBytes()) {
        std::memset(map, 0, static_cast<size_t>(VSCREEN_WIDTH) * static_cast<size_t>(VSCREEN_HEIGHT));
    }
}
