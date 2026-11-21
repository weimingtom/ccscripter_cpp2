// =============================================================================
//  ty/TYSelectionManager.cpp
//  移植元：source/TYSelectionManager.m
//
//  通常の選択肢モード（btnArray の要素は TYCellImage）。
//  各選択肢は「非選択セル／選択セル」の 2 枚構成なので、
//  changeSelection: はセル番号を切り替えて描き直す。
// =============================================================================
#include "TYSelectionManager.h"

#include "TYCellImage.h"
#include "TYStageManager.h"

namespace ty {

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

}  // namespace ty
