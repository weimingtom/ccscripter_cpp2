//
//  TYPatternCrossFadeGenerater.m
//  Tukuyomi
//
//  Created by toveta on Mon Nov 04 2002.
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

#include "TYPatternCrossFadeGenerater.h"

#include <algorithm>
#include <chrono>

#include "TYEffectPatternMap.h"
#include "TYImageUtil.h"
#include "TYResourceServer.h"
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
TYPatternCrossFadeGenerater::TYPatternCrossFadeGenerater(Ptr<Image> aBeforeImage,
                                                         Ptr<Image> aAfterImage,
                                                         TYEffectDefinitionValue* effect) {
    TYEffectDefinition effdef;
    if (effect) {
        effect->getValue(&effdef);
    }

    // 原 patternMap = [ [ TYResourceServer sharedServer ] getEffectPattern:effdef.path ];
    TYResourceServer* server = TYResourceServer::sharedServer();
    TYEffectPatternMap* loadedPattern = server ? server->getEffectPattern(effdef.path) : nullptr;
    if (!loadedPattern) {
        // 原 NSLog(@"can't load pattern Map"); → nil を返していた
        log("can't load pattern Map");
        return;  // isValid() == false（ファクトリがクロスフェードへ落とす）
    }

    // パターンマップは TYResourceServer の effectPatternDict が所有している。
    // 所有権を二重に持たないよう、ここでは no-op デリータの非所有 Ptr にする。
    patternMap = Ptr<TYEffectPatternMap>(loadedPattern, [](TYEffectPatternMap*) {});
    patternptr = patternMap->patternMapData();
    patternWide = static_cast<int>(patternMap->pixelsWide());
    patternHigh = static_cast<int>(patternMap->pixelsHigh());
    if (!patternptr || patternWide <= 0 || patternHigh <= 0) {
        patternptr = nullptr;
        return;
    }

    phaseInterval = effdef.time / 1000.0 / 256.0;
    time = effdef.time;

    // 原：最初のフレームを delay 0 で予約
    performLater(this, 0.0, [this] { drawEffect(); });

    if (aAfterImage) {
        const Ptr<Bitmap> bitmap = aAfterImage->bitmap();
        afterImage = (bitmap && bitmap->isValid()) ? make<Image>(bitmap->copy()) : aAfterImage;
    }

    if (aBeforeImage && aBeforeImage->bitmap() && aBeforeImage->bitmap()->isValid()) {
        beforeBitmap = aBeforeImage->bitmap();
    } else {
        beforeBitmap = blankBitmap(VSCREEN_WIDTH, VSCREEN_HEIGHT);
    }
    if (aAfterImage && aAfterImage->bitmap() && aAfterImage->bitmap()->isValid()) {
        afterBitmap = aAfterImage->bitmap();
    } else {
        afterBitmap = blankBitmap(VSCREEN_WIDTH, VSCREEN_HEIGHT);
    }

    nowImage = make<Image>(TYVirtualScreenSize());
    nowBitmapptr = nowImage->bitmap() ? nowImage->bitmap()->bitmapData() : nullptr;

    startDate = startClock();
}

// -----------------------------------------------------------------------------
// 原 -(void)drawEffect（override）
// -----------------------------------------------------------------------------
void TYPatternCrossFadeGenerater::drawEffect() {
    if (!nowBitmapptr || !beforeBitmap || !afterBitmap || !patternptr) {
        changeEffectionImage(afterImage.get());
        effectFinished();
        return;
    }

    // 経過時間を 256 分割単位で取得
    int phase = 256;
    if (time > 0) {
        phase = static_cast<int>(secondsSince(startDate) * 1000.0 / time * 256.0);
    }

    if (phase >= 256) {
        // エフェクト終了
        changeEffectionImage(afterImage.get());
        effectFinished();
        return;
    }

    // 次のフレームを予約（原 -performSelector:withObject:afterDelay:phaseInterval）
    performLater(this, phaseInterval, [this] { drawEffect(); });

    int pixel = VSCREEN_WIDTH * VSCREEN_HEIGHT;
    pixel = std::min(pixel, nowImage->bitmap()->pixelsWide() * nowImage->bitmap()->pixelsHigh());
    pixel = std::min(pixel, beforeBitmap->pixelsWide() * beforeBitmap->pixelsHigh());
    pixel = std::min(pixel, afterBitmap->pixelsWide() * afterBitmap->pixelsHigh());

    const int width = nowImage->bitmap()->pixelsWide();
    const unsigned char* dst = beforeBitmap->bitmapData();
    const unsigned char* src = afterBitmap->bitmapData();
    unsigned char* now = const_cast<unsigned char*>(nowBitmapptr);
    const int spps = afterBitmap->samplesPerPixel();
    const int sppd = beforeBitmap->samplesPerPixel();
    const int sppn = nowImage->bitmap()->samplesPerPixel();

    int ph = 0;
    for (int h = 0; h < pixel / width; h++) {
        int pw = 0;
        for (int w = 0; w < width; w++) {
            int ptval = -static_cast<int>(patternptr[patternWide * ph + pw]) + (phase << 1);
            if (ptval < 0) {
                ptval = 0;
            } else if (ptval > 0xFF) {
                ptval = 0xFF;
            }
            now[0] = static_cast<unsigned char>((src[0] * ptval + dst[0] * (0xFF - ptval)) >> 8);
            now[1] = static_cast<unsigned char>((src[1] * ptval + dst[1] * (0xFF - ptval)) >> 8);
            now[2] = static_cast<unsigned char>((src[2] * ptval + dst[2] * (0xFF - ptval)) >> 8);
            now[3] = 0xFF;  // 原 NSDrawBitmap は 24bit なので不透明になる

            pw++;
            if (pw >= patternWide) pw = 0;
            src += spps;
            dst += sppd;
            now += sppn;
        }
        ph++;
        if (ph >= patternHigh) ph = 0;
    }

    changeEffectionImage(nowImage.get());
}
