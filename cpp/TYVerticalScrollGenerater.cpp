// =============================================================================
//  ty/TYVerticalScrollGenerater.cpp
//  移植元：source/TYVerticalScrollGenerater.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  垂直スクロール（上方向／下方向）。before / after を縦に連結した
//  unionImage（VSCREEN_WIDTH x VSCREEN_HEIGHT*2）から 1 画面分を切り出す。
//      y = (phase *((reverse) ? -1 : 1)) + VSCREEN_HEIGHT *(reverse)
//  原 .h のコメント："Up To Scrool" is NO ,"Down To" is YES。
//  なお原実装ではこのクラスを生成する箇所が無く（TYEffectGenerater の
//  クラスクラスタにも含まれない）、移植後も同じ扱いにしてある。
// =============================================================================
#include "TYVerticalScrollGenerater.h"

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
// 原 -(id)initWithBeforeImage:afterImage:effect:reverse:（override）
// -----------------------------------------------------------------------------
TYVerticalScrollGenerater::TYVerticalScrollGenerater(Ptr<Image> aBeforeImage,
                                                     Ptr<Image> aAfterImage,
                                                     TYEffectDefinitionValue* effect, bool aBool) {
    TYEffectDefinition effdef;
    if (effect) {
        effect->getValue(&effdef);
    }

    reverse = aBool;

    phaseInterval = effdef.time / 1000.0 / (VSCREEN_HEIGHT > 0 ? VSCREEN_HEIGHT : 1);
    time = effdef.time;

    // 原：最初のフレームを delay 0 で予約
    performLater(this, 0.0, [this] { drawEffect(); });

    beforeImage = aBeforeImage;
    afterImage = aAfterImage;

    // 原 unionImage = [ [ NSImage alloc ] initWithSize:NSMakeSize(VSCREEN_WIDTH,VSCREEN_HEIGHT*2) ];
    unionImage = make<Image>(VSCREEN_WIDTH, VSCREEN_HEIGHT * 2);
    nowImage = make<Image>(TYVirtualScreenSize());

    unionImage->lockFocus();
    {
        const int beforeY = VSCREEN_HEIGHT * (reverse ? 1 : 0);
        if (aBeforeImage) {
            aBeforeImage->compositeToPoint(makePoint(0, beforeY), CompositingOperation::Copy);
        }
        const int afterY = VSCREEN_HEIGHT * (reverse ? 0 : 1);
        if (aAfterImage) {
            aAfterImage->compositeToPoint(makePoint(0, afterY), CompositingOperation::Copy);
        }
    }
    unionImage->unlockFocus();

    startDate = startClock();
}

// -----------------------------------------------------------------------------
// 原 -(void)drawEffect（override）
// -----------------------------------------------------------------------------
void TYVerticalScrollGenerater::drawEffect() {
    // 経過時間を VSCREEN_HEIGHT 分割単位で取得
    int phase = VSCREEN_HEIGHT;
    if (time > 0) {
        phase = static_cast<int>(secondsSince(startDate) * 1000.0 / time * VSCREEN_HEIGHT);
    }

    if (phase >= VSCREEN_HEIGHT) {
        // エフェクト終了
        nowImage->lockFocus();
        if (unionImage) {
            unionImage->compositeToPointFromRect(
                zeroPoint(),
                makeRect(0, VSCREEN_HEIGHT * (reverse ? -1 : 1) + VSCREEN_HEIGHT * (reverse ? 1 : 0),
                         VSCREEN_WIDTH, VSCREEN_HEIGHT),
                CompositingOperation::Copy);
        }
        nowImage->unlockFocus();
        changeEffectionImage(nowImage.get());
        effectFinished();
    } else {
        performLater(this, phaseInterval, [this] { drawEffect(); });

        nowImage->lockFocus();
        if (unionImage) {
            unionImage->compositeToPointFromRect(
                zeroPoint(),
                makeRect(0, phase * (reverse ? -1 : 1) + VSCREEN_HEIGHT * (reverse ? 1 : 0),
                         VSCREEN_WIDTH, VSCREEN_HEIGHT),
                CompositingOperation::Copy);
        }
        nowImage->unlockFocus();

        changeEffectionImage(nowImage.get());
    }
}

}  // namespace ty
