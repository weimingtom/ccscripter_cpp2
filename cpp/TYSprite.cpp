// =============================================================================
//  ty/TYSprite.cpp
//  移植元：source/TYSprite.m
//
//  立ち絵とスプライトを作るための抽象クラス。
//  画像は TYResourceServer から透過・アニメーション指定で取得する。
// =============================================================================
#include "TYSprite.h"

#include <string>

#include "TYCellImage.h"
#include "TYResourceServer.h"

namespace ty {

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

}  // namespace ty
