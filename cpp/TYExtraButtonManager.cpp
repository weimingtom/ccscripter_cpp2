// =============================================================================
//  ty/TYExtraButtonManager.cpp
//  移植元：source/TYExtraButtonManager.m
//
//  ボタン／スプライトボタン／カスタム選択肢を扱うモード制御クラス。
//  btnArray には TYButton（画像ボタン）、TYSpriteButton（スプライトボタン）、
//  TYCselButton（カスタム選択肢）が混在する。
//  原実装は respondsToSelector: / isMemberOfClass: で動的に判定していたため、
//  移植後は dynamic_cast で判定する（cpp/include/ty/TYRespondRectManager.h 参照）。
// =============================================================================
#include "TYExtraButtonManager.h"

#include <string>

#include "TYCellImage.h"
#include "TYNScrSprite.h"
#include "TYStageManager.h"

namespace ty {

namespace {

// 原 [ temp respondsToSelector:@selector(drawWithSelect:) ]
void drawButtonWithSelect(Object* button, bool selected) {
    if (auto* imageButton = dynamic_cast<TYButton*>(button)) {
        imageButton->drawWithSelect(selected);
        return;
    }
    if (auto* cselButton = dynamic_cast<TYCselButton*>(button)) {
        cselButton->drawWithSelect(selected);
    }
}

// 原 [ exitBtn spriteNo ]（TYSpriteButton のみ）
int spriteNoOf(Object* button) {
    if (auto* spriteButton = dynamic_cast<TYSpriteButton*>(button)) return spriteButton->spriteNo();
    return 0;
}

// 原 [ enterBtn appendString ]（TYSpriteButton のみ）
std::string appendStringOf(Object* button) {
    if (auto* spriteButton = dynamic_cast<TYSpriteButton*>(button)) {
        return spriteButton->appendString();
    }
    return std::string();
}

// 原 [ btnArray objectAtIndex:index - 1 ]（範囲外・0 は nil）
Ptr<Object> buttonAtIndex(const std::vector<Ptr<Object>>& buttons, int index) {
    if (index <= 0 || static_cast<size_t>(index) > buttons.size()) return nullptr;
    return buttons[static_cast<size_t>(index - 1)];
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 -(id)initWithStageManager:sourceImage:
// -----------------------------------------------------------------------------
TYExtraButtonManager::TYExtraButtonManager(TYStageManager* manager, Ptr<Image> sImage)
    : TYRespondRectManager(manager), sourceImage_(std::move(sImage)) {}

// -----------------------------------------------------------------------------
// 原 -(void)addButton:x:y:width:height:selx:sely:
// -----------------------------------------------------------------------------
void TYExtraButtonManager::addButton(const Value& no, const Value& x, const Value& y,
                                     const Value& width, const Value& height, const Value& selx,
                                     const Value& sely) {
    isOverlayButton = true;

    const int w = width.intValue();
    const int h = height.intValue();
    const int sx = selx.intValue();
    const int sy = sely.intValue();
    const Rect rect = makeRect(x.intValue(), VSCREEN_HEIGHT - y.intValue() - h, w, h);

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
    addSelection(make<TYButton>(no, selImage, rect), rect);
}

// -----------------------------------------------------------------------------
// 原 -(void)addSpriteButton:spriteNo:appendAction:
// -----------------------------------------------------------------------------
void TYExtraButtonManager::addSpriteButton(const Value& no, const Value& sNo,
                                           const std::string& aString) {
    isSpriteButton = true;

    // スプライトのrectを取得
    Rect rect = stageManager ? stageManager->rectOfSprite(sNo.intValue()) : zeroRect();

    if (equalRects(rect, zeroRect())) return;

    // ボタン定義の追加
    addSelection(make<TYSpriteButton>(no, sNo, aString), rect);
}

// -----------------------------------------------------------------------------
// 原 -(void)addCselButton:selectionNo:image:point:
// -----------------------------------------------------------------------------
void TYExtraButtonManager::addCselButton(const Value& no, const Value& sNo, Ptr<TYCellImage> image,
                                         Point aPoint) {
    isCustomSel = true;

    // ポイントの座標をMacに合わせて変換。
    Rect rect;
    rect.size = image ? image->size() : zeroSize();
    aPoint.y = VSCREEN_HEIGHT - aPoint.y - rect.size.height;
    rect.origin = aPoint;

    addSelection(make<TYCselButton>(no, sNo.intValue(), std::move(image), aPoint), rect);
}

// -----------------------------------------------------------------------------
// 原 -(void)setNoSelectAction:
// -----------------------------------------------------------------------------
void TYExtraButtonManager::setNoSelectAction(const std::string& aStr) { noSelectAction = aStr; }

// -----------------------------------------------------------------------------
// 原 -(void)initialButtonImage
// -----------------------------------------------------------------------------
void TYExtraButtonManager::initialButtonImage() {
    // 画像ボタンがあり、バッファが初期化されていなければ、全てのボタンを描く
    if ((isCustomSel || isOverlayButton) && beforeSelection == TYButtonUnInitialize) {
        if (!drawBuffer) drawBuffer = Image::imageWithSize(TYVirtualScreenSize());
        drawBuffer->lockFocus();
        for (const Ptr<Object>& button : btnArray) {
            drawButtonWithSelect(button.get(), false);
        }
        drawBuffer->unlockFocus();
    }

    if (stageManager) stageManager->updateStage();

    beforeSelection = TYButtonNoSelected;
}

// -----------------------------------------------------------------------------
// 原 -(BOOL)changeSelection:(int)index
// -----------------------------------------------------------------------------
bool TYExtraButtonManager::changeSelection(int index) {
    if (beforeSelection == index) {
        return false;
    }

    const Ptr<Object> exitBtn = buttonAtIndex(btnArray, beforeSelection);
    const Ptr<Object> enterBtn = buttonAtIndex(btnArray, index);

    // オーバーレイボタン(非スプライトボタン)フラグ
    const bool exitIsOverlay = dynamic_cast<TYSpriteButton*>(exitBtn.get()) == nullptr;
    const bool enterIsOverlay = dynamic_cast<TYSpriteButton*>(enterBtn.get()) == nullptr;

    if (isCustomSel && (exitIsOverlay || enterIsOverlay)) {
        // 選択肢が含まれる場合は全ての選択肢とボタンを描き直し。
        if (!drawBuffer) drawBuffer = Image::imageWithSize(TYVirtualScreenSize());

        drawBuffer->lockFocus();
        setCurrentColor(Color::clearColor());
        fillRect(TYVirtualScreenRect());
        {
            for (const Ptr<Object>& button : btnArray) {
                drawButtonWithSelect(button.get(), button.get() == enterBtn.get());
            }
        }
        drawBuffer->unlockFocus();

    } else if (exitIsOverlay || enterIsOverlay) {
        if (!drawBuffer) drawBuffer = Image::imageWithSize(TYVirtualScreenSize());

        drawBuffer->lockFocus();
        {
            // 前回選択状態だったボタンを非選択状態で描く
            if (exitBtn && exitIsOverlay) {
                drawButtonWithSelect(exitBtn.get(), false);
            }

            // 今回選択されたボタンを選択状態で描く
            if (enterBtn && enterIsOverlay) {
                drawButtonWithSelect(enterBtn.get(), true);
            }
        }
        drawBuffer->unlockFocus();
    }

    if (exitIsOverlay && enterIsOverlay) {
        if (stageManager) stageManager->updateStageOnlyButton();
    } else {
        if (exitBtn && !exitIsOverlay) {
            if (stageManager) {
                stageManager->setSprite(spriteNoOf(exitBtn.get()), 0);
                if (!enterBtn) {
                    // 原 if(noSelectAction) は「nil でない」判定。移植後は
                    // 空文字列を「未設定」として扱う。
                    if (!noSelectAction.empty()) {
                        Argments argments{Value(std::string("spstr")), Value(noSelectAction)};
                        stageManager->ty_spstr(argments);
                    }
                }
            }
        }

        if (enterBtn && !enterIsOverlay) {
            if (stageManager) {
                stageManager->setSprite(spriteNoOf(enterBtn.get()), 1);
                const std::string str = appendStringOf(enterBtn.get());
                if (!str.empty()) {
                    Argments argments{Value(std::string("spstr")), Value(str)};
                    stageManager->ty_spstr(argments);
                }
            }
        }

        if (stageManager) stageManager->updateStage();
    }

    beforeSelection = index;

    return true;
}

// -----------------------------------------------------------------------------
// 原 -(int)selectedButtonID（overwrite）
// -----------------------------------------------------------------------------
int TYExtraButtonManager::selectedButtonID() {
    const Ptr<Object> button = buttonAtIndex(btnArray, beforeSelection);
    if (!button) return 0;

    if (auto* imageButton = dynamic_cast<TYButton*>(button.get())) {
        return imageButton->idNo().intValue();
    }
    if (auto* spriteButton = dynamic_cast<TYSpriteButton*>(button.get())) {
        return spriteButton->idNo().intValue();
    }
    if (auto* cselButton = dynamic_cast<TYCselButton*>(button.get())) {
        return cselButton->idNo().intValue();
    }
    return 0;
}

// -----------------------------------------------------------------------------
// 原 -(void)clear
// -----------------------------------------------------------------------------
void TYExtraButtonManager::clear() {
    TYRespondRectManager::clear();

    noSelectAction.clear();
    isOverlayButton = false;
    isSpriteButton = false;
    isCustomSel = false;
}

// =============================================================================
//  TYSpriteButton
// =============================================================================
// 原 -(id)initWithID:spriteNo:appendAction:
TYSpriteButton::TYSpriteButton(const Value& no, const Value& sNo, const std::string& string)
    : idno(no), spriteNo_(sNo), appendAction(string) {}

// =============================================================================
//  TYCselButton
// =============================================================================
// 原 -(id)initWithID:selctionNo:image:point:
TYCselButton::TYCselButton(const Value& no, int sNo, Ptr<TYCellImage> image, Point aPoint)
    : idno(no), selNo(sNo), strImage(std::move(image)), drawPoint(aPoint) {}

// -----------------------------------------------------------------------------
// 原 -(void)drawWithSelect:(BOOL)aBool
// -----------------------------------------------------------------------------
void TYCselButton::drawWithSelect(bool aBool) {
    if (!strImage) return;

    strImage->changeCell(aBool ? 1 : 0);
    strImage->compositeToPoint(drawPoint, CompositingOperation::SourceOver);
}

}  // namespace ty
