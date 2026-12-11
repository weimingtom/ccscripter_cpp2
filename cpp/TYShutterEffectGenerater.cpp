//
//  TYShutterEffectGenerater.m
//  Tukuyomi
//
//  Created by toveta on Sat Dec 01 2001.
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

#include "TYShutterEffectGenerater.h"

#include <chrono>

#include "TYStageManager.h"

namespace {

// 原 #define PIXEL_OF_COLUMN 16
constexpr int PIXEL_OF_COLUMN = 16;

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
// 原 -(id)initWithBeforeImage:afterImage:effect:（override）
// -----------------------------------------------------------------------------
TYShutterEffectGenerater::TYShutterEffectGenerater(Ptr<Image> aBeforeImage, Ptr<Image> aAfterImage,
                                                   TYEffectDefinitionValue* effect) {
    TYEffectDefinition effdef;
    if (effect) {
        effect->getValue(&effdef);
    }

    // 原 switch(effdef.type)。RightShutter は break が無く LeftShutter へ落ちる。
    switch (effdef.type) {
        case TYEffectTopShutter:
            reverse = true;
            break;
        case TYEffectRightShutter:
            reverse = true;
            [[fallthrough]];
        case TYEffectLeftShutter:
            horizontal = true;
            break;
        default:
            break;
    }

    phaseInterval = effdef.time / 1000.0 / PIXEL_OF_COLUMN;
    time = effdef.time;
    numberOfColumn = (horizontal ? VSCREEN_WIDTH : VSCREEN_HEIGHT) / PIXEL_OF_COLUMN;

    // 原：最初のフレームを delay 0 で予約
    performLater(this, 0.0, [this] { drawEffect(); });

    // 原 afterImage = [ atImage copyWithZone:[ atImage zone ] ];
    if (aAfterImage) {
        const Ptr<Bitmap> bitmap = aAfterImage->bitmap();
        afterImage = (bitmap && bitmap->isValid()) ? make<Image>(bitmap->copy()) : aAfterImage;
    }
    beforeImage = aBeforeImage;

    // 原 nowImage = [ befImage copyWithZone:[ befImage zone ] ];
    //   nowImage は beforeImage のコピーで、柱を置き換えながら育つ。
    nowImage = copyImage(aBeforeImage);
    if (!nowImage) {
        nowImage = make<Image>(TYVirtualScreenSize());
    }

    startDate = startClock();
}

// -----------------------------------------------------------------------------
// 原 -(void)drawEffect（override）
// -----------------------------------------------------------------------------
void TYShutterEffectGenerater::drawEffect() {
    // 経過時間をピクセル単位で取得
    int phase = PIXEL_OF_COLUMN;
    if (time > 0) {
        phase = static_cast<int>(secondsSince(startDate) * 1000.0 / time * PIXEL_OF_COLUMN);
    }

    if (phase >= PIXEL_OF_COLUMN) {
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
    int mx = 0;
    int my = 0;

    if (horizontal) {
        w = movePhase;
        h = VSCREEN_HEIGHT;
        y = 0;
        my = 0;
        x = reverse ? VSCREEN_WIDTH - beforePhase - w : beforePhase;
        mx = reverse ? -PIXEL_OF_COLUMN : PIXEL_OF_COLUMN;
    } else {
        w = VSCREEN_WIDTH;
        h = movePhase;
        x = 0;
        mx = 0;
        y = reverse ? VSCREEN_HEIGHT - beforePhase - h : beforePhase;
        my = reverse ? -PIXEL_OF_COLUMN : PIXEL_OF_COLUMN;
    }

    nowImage->lockFocus();
    for (int i = 0; i < numberOfColumn; i++, x += mx, y += my) {
        if (afterImage) {
            afterImage->compositeToPointFromRect(makePoint(x, y), makeRect(x, y, w, h),
                                                 CompositingOperation::Copy);
        }
    }
    nowImage->unlockFocus();

    // 移植メモ：原実装は changeEffectionImage: の後に更新していたが、
    // デリゲートが同期的にこの生成器を解放する可能性があるため先に更新する。
    beforePhase = phase;

    changeEffectionImage(nowImage.get());
}
