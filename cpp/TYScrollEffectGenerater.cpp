// =============================================================================
//  ty/TYScrollEffectGenerater.cpp
//  移植元：source/TYScrollEffectGenerater.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  スクロールイン（4 方向）。before / after を連結した unionImage を作り、
//  その中から 1 画面分の矩形を位相ぶんずらして切り出す。
//      x = (VSCREEN_WIDTH  *(reverse) + phase *((reverse) ? -1 : 1)) *(horizontal)
//      y = (VSCREEN_HEIGHT *(reverse) + phase *((reverse) ? -1 : 1)) *(!horizontal)
//  （原コメント：何故か座標が増加する方向に reverse=YES を指定していますが、
//    これはプログラムを間違えてそういう風に作ってしまったからです。(藁)
//    → 原実装のまま移植する）
// =============================================================================
#include "TYScrollEffectGenerater.h"

#include <algorithm>
#include <chrono>

#include "TYStageManager.h"

namespace ty {
namespace {

// 開始時刻の記録（原 startDate = [ [ NSDate alloc ] init ]）。
//   移植メモ：スケジューラと同じ単調増加クロックを Date に詰めて使う。
Date startClock() {
    const double seconds = monotonicNow();
    return Date(Date::TimePoint(std::chrono::duration_cast<Date::Clock::duration>(
        std::chrono::duration<double>(seconds))));
}

// 原 -[NSDate timeIntervalSinceNow] の符号を反転した経過秒。
double secondsSince(const Date& start) {
    const double startSeconds = std::chrono::duration_cast<std::chrono::duration<double>>(
                                    start.timePoint().time_since_epoch())
                                    .count();
    return monotonicNow() - startSeconds;
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 -(id)initWithBeforeImage:afterImage:effect:（override）
// -----------------------------------------------------------------------------
TYScrollEffectGenerater::TYScrollEffectGenerater(Ptr<Image> aBeforeImage, Ptr<Image> aAfterImage,
                                                 TYEffectDefinitionValue* effect) {
    TYEffectDefinition effdef;
    if (effect) {
        effect->getValue(&effdef);
    }

    // 原 switch(effdef.type)。LeftScroll は break が無く RightScroll へ落ちる。
    switch (effdef.type) {
        case TYEffectBottomScroll:
            reverse = true;
            break;
        case TYEffectLeftScroll:
            reverse = true;
            [[fallthrough]];
        case TYEffectRightScroll:
            horizontal = true;
            break;
        default:
            break;
    }

    phaseMAX = horizontal ? VSCREEN_WIDTH : VSCREEN_HEIGHT;
    if (phaseMAX <= 0) phaseMAX = 1;  // 0 除算よけ（原実装では起こらない）
    phaseInterval = effdef.time / 1000.0 / phaseMAX;
    time = effdef.time;

    // 原：最初のフレームを delay 0 で予約
    performLater(this, 0.0, [this] { drawEffect(); });

    beforeImage = aBeforeImage;
    afterImage = aAfterImage;

    // 原 unionImage = [ [ NSImage alloc ] initWithSize:NSMakeSize(
    //        VSCREEN_WIDTH *(horizontal+1),VSCREEN_HEIGHT *((!horizontal) +1) ) ];
    unionImage = make<Image>(VSCREEN_WIDTH * (horizontal ? 2 : 1),
                             VSCREEN_HEIGHT * (horizontal ? 1 : 2));
    nowImage = make<Image>(TYVirtualScreenSize());

    unionImage->lockFocus();
    {
        // befImage を reverse 側へ、atImage を反対側へ並べる
        const int beforeX = VSCREEN_WIDTH * (reverse ? 1 : 0) * (horizontal ? 1 : 0);
        const int beforeY = VSCREEN_HEIGHT * (reverse ? 1 : 0) * (horizontal ? 0 : 1);
        if (aBeforeImage) {
            aBeforeImage->compositeToPoint(makePoint(beforeX, beforeY), CompositingOperation::Copy);
        }
        const int afterX = VSCREEN_WIDTH * (reverse ? 0 : 1) * (horizontal ? 1 : 0);
        const int afterY = VSCREEN_HEIGHT * (reverse ? 0 : 1) * (horizontal ? 0 : 1);
        if (aAfterImage) {
            aAfterImage->compositeToPoint(makePoint(afterX, afterY), CompositingOperation::Copy);
        }
    }
    unionImage->unlockFocus();

    startDate = startClock();
}

// -----------------------------------------------------------------------------
// 原 -(void)drawEffect（override）
// -----------------------------------------------------------------------------
void TYScrollEffectGenerater::drawEffect() {
    // 経過時間をイメージの高さ幅のピクセル単位で取得
    int phase = phaseMAX;
    if (time > 0) {
        phase = static_cast<int>(secondsSince(startDate) * 1000.0 / time * phaseMAX);
    }

    if (phase >= phaseMAX) {
        // エフェクト終了：after の位置をそのまま切り出す
        const int x = VSCREEN_WIDTH * (reverse ? 0 : 1) * (horizontal ? 1 : 0);
        const int y = VSCREEN_HEIGHT * (reverse ? 0 : 1) * (horizontal ? 0 : 1);
        nowImage->lockFocus();
        if (unionImage) {
            unionImage->compositeToPointFromRect(zeroPoint(),
                                                 makeRect(x, y, VSCREEN_WIDTH, VSCREEN_HEIGHT),
                                                 CompositingOperation::Copy);
        }
        nowImage->unlockFocus();
        changeEffectionImage(nowImage.get());
        effectFinished();
    } else {
        performLater(this, phaseInterval, [this] { drawEffect(); });

        const int x = (VSCREEN_WIDTH * (reverse ? 1 : 0) + phase * (reverse ? -1 : 1)) *
                      (horizontal ? 1 : 0);
        const int y = (VSCREEN_HEIGHT * (reverse ? 1 : 0) + phase * (reverse ? -1 : 1)) *
                      (horizontal ? 0 : 1);
        nowImage->lockFocus();
        if (unionImage) {
            unionImage->compositeToPointFromRect(zeroPoint(),
                                                 makeRect(x, y, VSCREEN_WIDTH, VSCREEN_HEIGHT),
                                                 CompositingOperation::Copy);
        }
        nowImage->unlockFocus();

        changeEffectionImage(nowImage.get());
    }
}

}  // namespace ty
