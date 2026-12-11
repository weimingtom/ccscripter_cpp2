//
//  TYScrollEffectGenerater.m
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

#include "TYScrollEffectGenerater.h"

#include <algorithm>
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

