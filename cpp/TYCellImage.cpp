// =============================================================================
//  ty/TYCellImage.cpp
//  移植元：source/TYCellImage.m
//
//  Cell 構造を持つイメージ。複数の Image を保持し、現在指定されている番号の
//  Image にメッセージを転送することで機能を実現する。
//
//  原実装は NSObject で -forwardInvocation: により全メッセージを currentImage へ
//  転送していた。C++ には動的転送が無いため、
//    ・描画系は同名メソッドで currentImage へ明示的に転送する
//    ・その他の Image の状態（size）は changeCell() で currentImage に同期させる
//  という方針で移植する（cpp/include/ty/TYCellImage.h の移植メモ参照）。
//
//  原ファイル末尾の NSImage(TYCellImageExtension)（-changeCell: などを
//  NSImage 全体に生やすカテゴリ）は移植しない。移植後は TYCellImage だけが
//  changeCell() を持ち、呼び出し側は動的型判定を行う（TYSprite::setCell 等）。
// =============================================================================
#include "TYCellImage.h"

#include <string>

#include "TYStringImage.h"

namespace ty {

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

}  // namespace ty
