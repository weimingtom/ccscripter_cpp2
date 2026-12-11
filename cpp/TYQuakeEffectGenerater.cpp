//
//  TYQuakeEffectGenerater.m
//  Tukuyomi
//
//  Created by toveta on Tue Dec 11 2001.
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

#include "TYQuakeEffectGenerater.h"

#include <chrono>

#include "TYStageManager.h"

namespace {

// 原 #define SHAKE_SIZE 12
constexpr int SHAKE_SIZE = 12;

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

}  // namespace

// -----------------------------------------------------------------------------
// 原 -(id)initWithImage:quakeType:times:time:（override）
// -----------------------------------------------------------------------------
TYQuakeEffectGenerater::TYQuakeEffectGenerater(Ptr<Image> aImage, int type, int times, int second) {
    afterImage = aImage;

    quakeType = type;
    if (quakeType == TYQuakeTypeHorizontal) {
        horizontal = true;
    }
    quakeTimes = times;
    quakeSecond = second;

    // 原実装は times が 0 だと 0 除算で落ちる。移植後は 1 に丸める。
    if (quakeTimes <= 0) {
        quakeTimes = 1;
    }
    timeOfShake = quakeSecond / quakeTimes;
    timeOfQuarter = timeOfShake >> 2;

    const int holeX = SHAKE_SIZE * quakeTimes * (horizontal ? 1 : 0);
    const int holeY = SHAKE_SIZE * quakeTimes * (horizontal ? 0 : 1);

    // 原 unionImage = [ [ NSImage alloc ] initWithSize:NSMakeSize(
    //        VSCREEN_WIDTH +SHAKE_SIZE *times *horizontal *2,
    //        VSCREEN_HEIGHT +SHAKE_SIZE *times *(!(horizontal)) *2 ) ];
    unionImage = make<Image>(VSCREEN_WIDTH + holeX * 2, VSCREEN_HEIGHT + holeY * 2);
    nowImage = make<Image>(TYVirtualScreenSize());

    unionImage->lockFocus();
    {
        // 原：黒で塗ってから afterImage を余白ぶんずらして置く。
        //   塗りつぶし矩形は方向に関係なく times*2 を使う（原実装のまま）。
        setCurrentColor(Color::blackColor());
        fillRect(makeRect(0, 0, VSCREEN_WIDTH + SHAKE_SIZE * quakeTimes * 2,
                          VSCREEN_HEIGHT + SHAKE_SIZE * quakeTimes * 2));
        if (aImage) {
            aImage->compositeToPoint(makePoint(holeX, holeY), CompositingOperation::Copy);
        }
    }
    unionImage->unlockFocus();

    // 原：最初のフレームを delay 0 で予約
    performLater(this, 0.0, [this] { drawEffect(); });

    startDate = startClock();
}

// -----------------------------------------------------------------------------
// 原 -(void)drawEffect（override）
// -----------------------------------------------------------------------------
void TYQuakeEffectGenerater::drawEffect() {
    // 原 restTime = quakeSecond +[ startDate timeIntervalSinceNow ] *1000;
    const int restTime = quakeSecond - elapsedMilliseconds(startDate);

    // 1 振動を 4 分割した時間が 0 のときは振動を計算できない
    // （原実装では 0 除算）。移植後は即終了として扱う。
    if (timeOfQuarter <= 0) {
        changeEffectionImage(afterImage.get());
        quakeFinished();
        return;
    }

    const int shakeLevel = restTime / timeOfShake + 1;

    if (restTime <= 0) {
        changeEffectionImage(afterImage.get());
        quakeFinished();
        return;
    }

    int x = 0;
    int y = 0;
    int* mp = nullptr;
    if (horizontal) {
        mp = &x;
        y = 0;
    } else {
        mp = &y;
        x = 0;
    }
    *mp = SHAKE_SIZE * quakeTimes;

    const int phaseOfQuarter = restTime % timeOfQuarter;
    const int shakeQuarter = (restTime / timeOfQuarter) % 4;
    // １回分の揺れ時間をさらに 4 分割して、どの時点か求める。
    switch (shakeQuarter) {
        case 1:
            *mp += SHAKE_SIZE * shakeLevel * phaseOfQuarter / timeOfQuarter;
            break;
        case 2:
            *mp += SHAKE_SIZE * shakeLevel * (timeOfQuarter - phaseOfQuarter) / timeOfQuarter;
            break;
        case 3:
            *mp -= SHAKE_SIZE * shakeLevel * phaseOfQuarter / timeOfQuarter;
            break;
        case 0:
            *mp -= SHAKE_SIZE * shakeLevel * (timeOfQuarter - phaseOfQuarter) / timeOfQuarter;
            break;
        default:
            break;
    }

    nowImage->lockFocus();
    if (unionImage) {
        unionImage->compositeToPointFromRect(zeroPoint(),
                                             makeRect(x, y, VSCREEN_WIDTH, VSCREEN_HEIGHT),
                                             CompositingOperation::Copy);
    }
    nowImage->unlockFocus();

    changeEffectionImage(nowImage.get());

    performLater(this, 0.0, [this] { drawEffect(); });
}

// -----------------------------------------------------------------------------
// 原 @implementation TYEffectGenerater (TYQuakeExtension) -(void)quakeFinished
//   delegate の quakeFinished を送る（quake 専用の終了通知）。
// -----------------------------------------------------------------------------
void TYEffectGenerater::quakeFinished() {
    if (delegate) {
        delegate->quakeFinished();
    }
}

