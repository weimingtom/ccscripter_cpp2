// =============================================================================
//  ty/TYNew_QuakeEffectGenerater.cpp
//  移植元：source/TYNew_QuakeEffectGenerater.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  quake 命令のエフェクト（新実装）。afterImage を振幅ぶん
//  （amplitude * QUEAKE_POWER）広い unionImage の中央に置き、フレームごとに
//      切り出し位置 = random() % (amplitude * QUEAKE_POWER * 3)
//  で振動させる。乱数は原実装と同じくシードを与えない（std::rand の既定系列）。
//  unionImage のサイズは振幅の 2 倍ぶんの余白しか無いため、切り出し位置が
//  右端に寄ると一部が範囲外になる。原実装も同じで、範囲外は単に描かれない。
// =============================================================================
#include "TYNew_QuakeEffectGenerater.h"

#include <chrono>
#include <cstdlib>

#include "TYStageManager.h"

namespace ty {
namespace {

// 開始時刻の記録（原 startDate = [ [ NSDate date ] retain ]）。
//   移植メモ：スケジューラと同じ単調増加クロックを Date に詰めて使う。
Date startClock() {
    const double seconds = monotonicNow();
    return Date(Date::TimePoint(std::chrono::duration_cast<Date::Clock::duration>(
        std::chrono::duration<double>(seconds))));
}

// 原 -[NSDate timeIntervalSinceNow]（負値）の符号を反転した経過ミリ秒。
int elapsedMilliseconds(const Date& start) {
    const double startSeconds = std::chrono::duration_cast<std::chrono::duration<double>>(
                                    start.timePoint().time_since_epoch())
                                    .count();
    return static_cast<int>((monotonicNow() - startSeconds) * 1000.0);
}

// 原 random() % range。range が 0 のときの 0 除算を避ける。
int randomOffset(int range) {
    if (range <= 0) return 0;
    return std::rand() % range;
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 -(id)initWithImage:amplitude:time:（override）
// -----------------------------------------------------------------------------
TYNew_QuakeEffectGenerater::TYNew_QuakeEffectGenerater(Ptr<Image> aImage, int aInt, int t) {
    afterImage = aImage;
    nowImage = make<Image>(TYVirtualScreenSize());

    // 原 unionImage = [ [ NSImage alloc ] initWithSize:NSMakeSize(
    //        VSCREEN_WIDTH +aInt *QUEAKE_POWER *2, VSCREEN_HEIGHT +aInt *QUEAKE_POWER *2) ];
    unionImage = make<Image>(VSCREEN_WIDTH + aInt * QUEAKE_POWER * 2,
                             VSCREEN_HEIGHT + aInt * QUEAKE_POWER * 2);

    unionImage->lockFocus();
    if (aImage) {
        aImage->compositeToPoint(makePoint(aInt * QUEAKE_POWER, aInt * QUEAKE_POWER),
                                 CompositingOperation::Copy);
    }
    unionImage->unlockFocus();

    time = t;
    amplitude = aInt;

    // 原：最初のフレームを delay 0 で予約
    performLater(this, 0.0, [this] { drawEffect(); });

    startDate = startClock();
}

// -----------------------------------------------------------------------------
// 原 -(void)drawEffect（override）
// -----------------------------------------------------------------------------
void TYNew_QuakeEffectGenerater::drawEffect() {
    // 原 if(time +[ startDate timeIntervalSinceNow ] *1000 < 0)
    if (time - elapsedMilliseconds(startDate) < 0) {
        changeEffectionImage(afterImage.get());
        quakeFinished();
        return;
    }

    const int range = amplitude * QUEAKE_POWER * 3;

    nowImage->lockFocus();
    if (unionImage) {
        unionImage->compositeToPointFromRect(
            zeroPoint(),
            makeRect(randomOffset(range), randomOffset(range), VSCREEN_WIDTH, VSCREEN_HEIGHT),
            CompositingOperation::Copy);
    }
    nowImage->unlockFocus();

    changeEffectionImage(nowImage.get());

    performLater(this, 0.0, [this] { drawEffect(); });
}

}  // namespace ty
