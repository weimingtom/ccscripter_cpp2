//
//  TYMosaicEffectGenerater.m
//  Tukuyomi
//
//  Created by toveta on Wed Nov 06 2002.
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

#include "TYMosaicEffectGenerater.h"

#include <algorithm>

#include "TYImageUtil.h"
#include "TYStageManager.h"

namespace {

// 原 #define PHASE_NUM 6
constexpr int PHASE_NUM = 6;

// 原 static const int blockSizeTable[2][PHASE_NUM]
const int blockSizeTable[2][PHASE_NUM] = {{160, 80, 40, 20, 10, 5}, {200, 100, 50, 25, 10, 5}};

}  // namespace

// -----------------------------------------------------------------------------
// 原 -(id)initWithBeforeImage:afterImage:effect:（override）
// -----------------------------------------------------------------------------
TYMosaicEffectGenerater::TYMosaicEffectGenerater(Ptr<Image> aBeforeImage, Ptr<Image> aAfterImage,
                                                 TYEffectDefinitionValue* effect) {
    TYEffectDefinition effdef;
    if (effect) {
        effect->getValue(&effdef);
    }

    phaseInterval = effdef.time / 1000.0 / PHASE_NUM;

    // 原：最初のフレームを delay 0 で予約
    performLater(this, 0.0, [this] { drawEffect(); });

    // 原 inToward = ( effdef.type == TYEffectMosaicIn ) ? YES : NO;
    inToward = (effdef.type == TYEffectMosaicIn);

    if (inToward) {
        // モザイクインは afterImage をモザイク処理の元にする
        if (aAfterImage && aAfterImage->bitmap() && aAfterImage->bitmap()->isValid()) {
            sourceBitmap = aAfterImage->bitmap();
        }
        if (aAfterImage) {
            const Ptr<Bitmap> bitmap = aAfterImage->bitmap();
            afterImage = (bitmap && bitmap->isValid()) ? make<Image>(bitmap->copy()) : aAfterImage;
        }
    } else {
        // モザイクアウトは beforeImage をモザイク処理の元にする
        if (aBeforeImage && aBeforeImage->bitmap() && aBeforeImage->bitmap()->isValid()) {
            sourceBitmap = aBeforeImage->bitmap();
        }
    }
    if (!sourceBitmap || !sourceBitmap->isValid()) {
        sourceBitmap = blankBitmap(VSCREEN_WIDTH, VSCREEN_HEIGHT);
    }

    nowImage = make<Image>(TYVirtualScreenSize());
    nowBitmapptr = nowImage->bitmap() ? nowImage->bitmap()->bitmapData() : nullptr;

    phase = 0;
}

// -----------------------------------------------------------------------------
// 原 -(void)drawEffect（override）
// -----------------------------------------------------------------------------
void TYMosaicEffectGenerater::drawEffect() {
    int blockSize;

    if (!nowBitmapptr || !sourceBitmap || !sourceBitmap->isValid() || !nowImage->bitmap()) {
        // 原実装では起こらない（バッファは init で必ず確保される）
        effectFinished();
        return;
    }

    if (phase >= PHASE_NUM) {
        // エフェクト終了
        if (inToward) {
            // 原：effectFinished を予約したあと afterImage を渡して終わる
            changeEffectionImage(afterImage.get());
            effectFinished();
            return;
        }
        // 移植メモ：原実装は phase = PHASE_NUM -1 に戻して描画を続けるため、
        // デリゲートが生成器を解放するまで effectFinished を呼び続ける構造に
        // なっていた（モザイクアウトが終わらない）。移植後は最終フレーム
        // （ブロック最大）を表示した時点で 1 度だけ終了を通知する。
        effectFinished();
        return;
    }

    // 次のフレームを予約
    performLater(this, phaseInterval, [this] { drawEffect(); });

    const int srcWide = sourceBitmap->pixelsWide();
    const int srcHigh = sourceBitmap->pixelsHigh();
    const int nowWide = nowImage->bitmap()->pixelsWide();
    const int nowHigh = nowImage->bitmap()->pixelsHigh();
    const int wide = std::min(VSCREEN_WIDTH, std::min(srcWide, nowWide));
    const int high = std::min(VSCREEN_HEIGHT, std::min(srcHigh, nowHigh));

    // 原 blockSizeTable[((VSCREEN_HEIGHT==600) ? 1 : 0)][...]
    const int tableIndex = (VSCREEN_HEIGHT == 600) ? 1 : 0;
    if (inToward) {
        blockSize = blockSizeTable[tableIndex][phase];
    } else {
        blockSize = blockSizeTable[tableIndex][PHASE_NUM - phase - 1];
    }
    if (blockSize <= 0) {
        blockSize = 1;
    }

    const unsigned char* src = sourceBitmap->bitmapData();
    unsigned char* now = const_cast<unsigned char*>(nowBitmapptr);
    const int spps = sourceBitmap->samplesPerPixel();
    const int sppn = nowImage->bitmap()->samplesPerPixel();

    for (int h = 0; h < high; h += blockSize) {
        for (int w = 0; w < wide; w += blockSize) {
            const int blockWide = std::min(blockSize, wide - w);
            const int blockHigh = std::min(blockSize, high - h);

            // ブロックの平均値を求める
            unsigned long total[3] = {0, 0, 0};
            for (int ph = 0; ph < blockHigh; ph++) {
                int idx = ((h + ph) * srcWide + w) * spps;
                for (int pw = 0; pw < blockWide; pw++, idx += spps) {
                    total[0] += src[idx];
                    total[1] += src[idx + 1];
                    total[2] += src[idx + 2];
                }
            }
            const int area = blockWide * blockHigh;
            total[0] /= area;
            total[1] /= area;
            total[2] /= area;

            // ブロック内の各ピクセルに値を設定
            for (int ph = 0; ph < blockHigh; ph++) {
                int idx = ((h + ph) * nowWide + w) * sppn;
                for (int pw = 0; pw < blockWide; pw++, idx += sppn) {
                    now[idx] = static_cast<unsigned char>(total[0]);
                    now[idx + 1] = static_cast<unsigned char>(total[1]);
                    now[idx + 2] = static_cast<unsigned char>(total[2]);
                    now[idx + 3] = 0xFF;  // 原 NSDrawBitmap は 24bit なので不透明
                }
            }
        }
    }

    // 移植メモ：原実装は changeEffectionImage: の後に phase++ していたが、
    // デリゲートが同期的にこの生成器を解放する可能性があるため、
    // 記録の更新を先に行う（見た目は変わらない）。
    phase++;

    changeEffectionImage(nowImage.get());
}
