// =============================================================================
//  ty/TYWaitCursor.cpp
//  移植元：source/TYWaitCursor.m
//
//  クリック待ちカーソル／改頁待ちカーソル。
//  カーソル画像は TYResourceServer から透過・アニメーション指定で取得し、
//  アニメーション画像なら delegate（= TYStageManager）の compositeLayer 上に
//  合成したものを targetView へ直接描画する。
//
//  移植メモ：
//    ・id delegate は実体が TYStageManager。ヘッダでは Object* のため、
//      .cpp 側で static_cast<TYStageManager*> する（cpp/include/ty/TYWaitCursor.h 参照）。
//    ・原 -clear の [ targetView setImage: ] は View に該当 API が無いため、
//      ビューの裏画面（backingImage）へ合成する形に置き換える。
// =============================================================================
#include "TYWaitCursor.h"

#include <string>

#include "TYCellImage.h"
#include "TYResourceServer.h"
#include "TYStageManager.h"

namespace ty {

namespace {

// 原実装は -forwardInvocation: でセルイメージへ描画を転送していた。
// 移植後は描画の入口で動的型判定を行う。
void compositeCursorImage(Image* image, Point point, CompositingOperation op) {
    if (!image) return;
    if (auto* cellImage = dynamic_cast<TYCellImage*>(image)) {
        cellImage->compositeToPoint(point, op);
        return;
    }
    image->compositeToPoint(point, op);
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 -(id)initWithResource:offset:absolute:
//   パスが空なら nil を返すため、static ファクトリにして失敗時は空の Ptr を返す。
// -----------------------------------------------------------------------------
TYWaitCursor::TYWaitCursor(const std::string& aPath, Point point, bool aBool) {
    resourcePath = aPath;
    offset = point;
    isAbsolute = aBool;
}

Ptr<TYWaitCursor> TYWaitCursor::createWithResource(const std::string& aPath, Point point, bool aBool) {
    // 原 if(![ aPath length ]) { ... return nil; }
    if (aPath.empty()) return nullptr;

    // コンストラクタが protected のため make<T>() (= std::make_shared) は使えない。
    return Ptr<TYWaitCursor>(new TYWaitCursor(aPath, point, aBool));
}

// -----------------------------------------------------------------------------
// 原 -(void)loadImage（遅延読み込み。一度だけ実行する）
// -----------------------------------------------------------------------------
void TYWaitCursor::loadImage() {
    if (isLoad) return;
    isLoad = true;

    cursorImage = TYResourceServer::sharedServer()->getImage(resourcePath, true, true);
    if (!cursorImage) return;

    if (cursorImage->isAnimate()) {
        cursorImage->setDelegate(this);
    }

    cursorSize = cursorImage->size();

    bufferImage = Image::imageWithSize(cursorSize);
}

// -----------------------------------------------------------------------------
// 原 -(id)compositeLayer（delegate への転送）
// -----------------------------------------------------------------------------
Ptr<Image> TYWaitCursor::compositeLayer() {
    auto* manager = static_cast<TYStageManager*>(delegate);
    if (!manager) return nullptr;
    return manager->compositeLayer();
}

// -----------------------------------------------------------------------------
// 原 -(void)drawToView:point:
// -----------------------------------------------------------------------------
void TYWaitCursor::drawToView(View* aView, Point point) {
    targetView = aView;

    loadImage();
    if (!cursorImage) return;

    if (isAbsolute) {
        targetPoint = makePoint(offset.x, VSCREEN_HEIGHT - offset.y - cursorImage->size().height);
    } else {
        targetPoint = point;
        targetPoint.x += offset.x;
        targetPoint.y += -offset.y;
        targetPoint.y += -cursorImage->size().height;
    }

    if (cursorImage->isAnimate() && !cursorImage->isPlaying()) {
        cursorImage->play();
    }

    drawImage(true);
}

// -----------------------------------------------------------------------------
// 原 -(void)didChangeCell:(id)sender（TYAnimationCellImage の delegate）
// -----------------------------------------------------------------------------
void TYWaitCursor::didChangeCell(Object* sender) {
    (void)sender;
    drawImage(true);
}

// -----------------------------------------------------------------------------
// 原 -(void)drawImage:(BOOL)aBool
// -----------------------------------------------------------------------------
void TYWaitCursor::drawImage(bool aBool) {
    if (!bufferImage) return;

    // 原 NSMakeRect(targetPoint.x, (isAbsolute) ? VSCREEN_HEIGHT -offset.y -cursorSize.height
    //                                          : targetPoint.y, ...)
    const Rect inRect =
        makeRect(targetPoint.x,
                 (isAbsolute) ? VSCREEN_HEIGHT - offset.y - cursorSize.height : targetPoint.y,
                 cursorSize.width, cursorSize.height);

    // オフスクリーンを取得
    const Ptr<Image> offscreen = compositeLayer();

    // バッファにコピー
    bufferImage->lockFocus();
    eraseRect(makeRect(0.0, 0.0, inRect.size.width, inRect.size.height));
    if (offscreen) {
        offscreen->compositeToPointFromRect(zeroPoint(), inRect, CompositingOperation::Copy);
    }

    if (aBool) {
        compositeCursorImage(cursorImage.get(), zeroPoint(), CompositingOperation::SourceOver);
    }
    bufferImage->unlockFocus();

    // ウインドウに描画
    if (targetView) {
        targetView->directDrawImage(bufferImage, inRect,
                                    makeRect(0.0, 0.0, cursorSize.width, cursorSize.height));
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)clear
// -----------------------------------------------------------------------------
void TYWaitCursor::clear() {
    if (!cursorImage) return;

    stop();

    // 原 [ targetView setImage:[ delegate compositeLayer ] ]
    //   View に -setImage: が無いため、裏画面へ合成して再描画要求を出す。
    if (targetView) {
        const Ptr<Image> layer = compositeLayer();
        if (layer) {
            Ptr<Image> target = targetView->backingImage();
            if (!target) {
                target = Image::imageWithSize(targetView->bounds().size);
                targetView->setBackingImage(target);
            }
            if (target) {
                target->lockFocus();
                layer->compositeToPoint(zeroPoint(), CompositingOperation::Copy);
                target->unlockFocus();
            }
        }
        targetView->setNeedsDisplay(true);
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)stop
// -----------------------------------------------------------------------------
void TYWaitCursor::stop() {
    if (cursorImage && cursorImage->isAnimate() && cursorImage->isPlaying()) {
        cursorImage->stop();
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)resume
// -----------------------------------------------------------------------------
void TYWaitCursor::resume() {
    if (cursorImage && cursorImage->isAnimate()) cursorImage->resume();
}

// -----------------------------------------------------------------------------
// 原 -(NSString*)description
// -----------------------------------------------------------------------------
std::string TYWaitCursor::description() const {
    return ty::str("path=", resourcePath, " point=", offset, " absolute=", isAbsolute ? 1 : 0);
}

// -----------------------------------------------------------------------------
// NSCoding
// -----------------------------------------------------------------------------
void TYWaitCursor::encodeWithCoder(Coder& coder) const {
    coder.encodeObject(Value(resourcePath));
    coder.encodePoint(offset);
    coder.encodeBool(isAbsolute);
}

bool TYWaitCursor::decodeWithCoder(Coder& coder) {
    resourcePath = coder.decodeObject().stringValue();
    offset = coder.decodePoint();
    isAbsolute = coder.decodeBool();

    return true;
}

}  // namespace ty
