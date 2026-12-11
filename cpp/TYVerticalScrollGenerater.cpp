//
//  TYVerticalScrollGenerater.m
//  Tukuyomi
//
//  Created by toveta on Fri Nov 30 2001.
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


#include "TYVerticalScrollGenerater.h"

#include <chrono>

#include "TYStageManager.h"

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
