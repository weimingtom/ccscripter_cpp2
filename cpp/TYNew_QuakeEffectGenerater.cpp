//
//  TYNew_QuakeEffectGenerater.m
//  Tukuyomi
//
//  Created by toveta on Sun Jun 23 2002.
//  Copyright (c) 2002 toveta All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR 
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. 
 * IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE FOR ANY 
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND 
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT 
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF 
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "TYNew_QuakeEffectGenerater.h"

#include <chrono>
#include <cstdlib>

#include "TYStageManager.h"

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
