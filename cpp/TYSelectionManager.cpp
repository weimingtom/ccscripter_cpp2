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

#include "TYSelectionManager.h"

#include "TYCellImage.h"
#include "TYStageManager.h"

// -----------------------------------------------------------------------------
// 原 -(void)initialButtonImage
// -----------------------------------------------------------------------------
void TYSelectionManager::initialButtonImage() {
    // 全てのボタンを描く
    if (!drawBuffer) drawBuffer = Image::imageWithSize(TYVirtualScreenSize());

    drawBuffer->lockFocus();
    for (const Ptr<Object>& button : btnArray) {
        if (auto* cellImage = dynamic_cast<TYCellImage*>(button.get())) {
            cellImage->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
        }
    }
    drawBuffer->unlockFocus();

    if (stageManager) {
        const Ptr<Image> layer = stageManager->compositeLayer();
        if (layer) {
            layer->lockFocus();
            drawBuffer->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
            layer->unlockFocus();
        }
    }

    beforeSelection = 0;
    return;
}

// -----------------------------------------------------------------------------
// 原 -(BOOL)changeSelection:(int)index
// -----------------------------------------------------------------------------
bool TYSelectionManager::changeSelection(int index) {
    if (beforeSelection == index) return false;

    const int count = static_cast<int>(btnArray.size());

    if (!drawBuffer) drawBuffer = Image::imageWithSize(TYVirtualScreenSize());

    drawBuffer->lockFocus();
    // 原 NSRectFillUsingOperation(TYVirtualScreenRect(), NSCompositeClear)
    setCurrentColor(Color::clearColor());
    fillRect(TYVirtualScreenRect());
    for (int i = 0; i < count; ++i) {
        auto* temp = dynamic_cast<TYCellImage*>(btnArray[static_cast<size_t>(i)].get());
        if (!temp) continue;

        if (i == index - 1) {
            temp->changeCell(1);
        } else {
            temp->changeCell(0);
        }

        temp->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
    }
    drawBuffer->unlockFocus();

    if (stageManager) {
        const Ptr<Image> layer = stageManager->compositeLayer();
        if (layer) {
            layer->lockFocus();
            drawBuffer->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
            layer->unlockFocus();
        }
    }

    beforeSelection = index;

    return true;
}

