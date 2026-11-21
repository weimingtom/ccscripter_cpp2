// =============================================================================
//  ty/TYCartainEffectGenerater.cpp
//  移植元：source/TYCartainEffectGenerater.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  カーテン（4 方向）。画面を PIXEL_OF_COLUMN 幅の柱に分割し、位相ぶん
//  斜めに（柱ごとに 1 画素ずつずらして）afterImage を 1 画素線で置き換える。
//      *mp = (reverse) ? pointMAX -PIXEL_OF_COLUMN *i -loc -1
//                      : PIXEL_OF_COLUMN *i +loc;
//  ピクセル単位の直接操作ではなく、1 画素幅の矩形を compositeToPoint:fromRect:
//  で転送する原実装をそのまま移植する。
// =============================================================================
#include "TYCartainEffectGenerater.h"

#include <chrono>

#include "TYStageManager.h"

namespace ty {
namespace {

// 原 #define PIXEL_OF_COLUMN 24
constexpr int PIXEL_OF_COLUMN = 24;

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

// 原 -[NSImage copyWithZone:] 相当。
Ptr<Image> copyImage(const Ptr<Image>& source) {
    if (!source) return nullptr;
    const Ptr<Bitmap> bitmap = source->bitmap();
    if (!bitmap || !bitmap->isValid()) return make<Image>(source->size());
    return make<Image>(bitmap->copy());
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 -(id)initWithBeforeImage:afterImage:effect:（.h に宣言が無いが .m で実装）
// -----------------------------------------------------------------------------
TYCartainEffectGenerater::TYCartainEffectGenerater(Ptr<Image> aBeforeImage,
                                                   Ptr<Image> aAfterImage,
                                                   TYEffectDefinitionValue* effect) {
    TYEffectDefinition effdef;
    if (effect) {
        effect->getValue(&effdef);
    }

    // 原 switch(effdef.type)。RightCartain は break が無く LeftCartain へ落ちる。
    switch (effdef.type) {
        case TYEffectTopCartain:
            reverse = true;
            break;
        case TYEffectRightCartain:
            reverse = true;
            [[fallthrough]];
        case TYEffectLeftCartain:
            horizontal = true;
            break;
        default:
            break;
    }

    if (horizontal) {
        numberOfColumn = VSCREEN_WIDTH / PIXEL_OF_COLUMN;
        phaseMAX = PIXEL_OF_COLUMN + numberOfColumn - 1;
        pointMAX = VSCREEN_WIDTH;
        remainder = VSCREEN_WIDTH % PIXEL_OF_COLUMN;
    } else {
        numberOfColumn = VSCREEN_HEIGHT / PIXEL_OF_COLUMN;
        phaseMAX = PIXEL_OF_COLUMN + numberOfColumn - 1;
        pointMAX = VSCREEN_HEIGHT;
    }
    if (phaseMAX <= 0) phaseMAX = 1;  // 0 除算よけ（原実装では起こらない）

    phaseInterval = effdef.time / 1000.0 / phaseMAX;
    time = effdef.time;

    // 原：最初のフレームを delay 0 で予約
    performLater(this, 0.0, [this] { drawEffect(); });

    // 原 afterImage = [ atImage copyWithZone:[ atImage zone ] ];
    if (aAfterImage) {
        const Ptr<Bitmap> bitmap = aAfterImage->bitmap();
        afterImage = (bitmap && bitmap->isValid()) ? make<Image>(bitmap->copy()) : aAfterImage;
    }
    beforeImage = aBeforeImage;

    // 原 nowImage = [ befImage copyWithZone:[ befImage zone ] ];
    nowImage = copyImage(aBeforeImage);
    if (!nowImage) {
        nowImage = make<Image>(TYVirtualScreenSize());
    }

    startDate = startClock();
}

// -----------------------------------------------------------------------------
// 原 -(void)drawEffect（override）
// -----------------------------------------------------------------------------
void TYCartainEffectGenerater::drawEffect() {
    // 経過時間をフェイズ単位で取得
    int phase = phaseMAX;
    if (time > 0) {
        phase = static_cast<int>(secondsSince(startDate) * 1000.0 / time * phaseMAX);
    }

    if (phase >= phaseMAX) {
        changeEffectionImage(afterImage.get());
        effectFinished();
        return;
    }

    performLater(this, phaseInterval, [this] { drawEffect(); });

    const int movePhase = phase - beforePhase;
    // まあ、ありえないとは思うが。
    if (movePhase == 0) {
        return;
    }

    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    int* mp = nullptr;

    if (horizontal) {
        w = 1;
        h = VSCREEN_HEIGHT;
        y = 0;
        mp = &x;
    } else {
        w = VSCREEN_WIDTH;
        h = 1;
        x = 0;
        mp = &y;
    }

    nowImage->lockFocus();
    int loc = 0;
    for (int currentPhase = beforePhase + 1; currentPhase <= phase; currentPhase++) {
        int i = 0;
        for (i = 0, loc = currentPhase - 1; i < numberOfColumn; i++, loc--) {
            if ((loc >= 0) && (loc < PIXEL_OF_COLUMN)) {
                *mp = reverse ? pointMAX - PIXEL_OF_COLUMN * i - loc - 1
                              : PIXEL_OF_COLUMN * i + loc;
                if (afterImage) {
                    afterImage->compositeToPointFromRect(makePoint(x, y), makeRect(x, y, w, h),
                                                         CompositingOperation::Copy);
                }
            }
        }
        // 余りがあればその処理
        if (remainder) {
            if ((loc >= 0) && (loc < remainder)) {
                *mp = reverse ? pointMAX - PIXEL_OF_COLUMN * i - loc - 1
                              : PIXEL_OF_COLUMN * i + loc;
                if (afterImage) {
                    afterImage->compositeToPointFromRect(makePoint(x, y), makeRect(x, y, w, h),
                                                         CompositingOperation::Copy);
                }
            }
        }
    }
    nowImage->unlockFocus();

    // 移植メモ：原実装は changeEffectionImage: の後に更新していたが、
    // デリゲートが同期的にこの生成器を解放する可能性があるため先に更新する。
    beforePhase = phase;

    changeEffectionImage(nowImage.get());
}

}  // namespace ty
