//
//  TYEffectPatternMap.m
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

#include "TYEffectPatternMap.h"

#include <cstddef>


// -----------------------------------------------------------------------------
// 原 -(id)initWithBitmap:(NSBitmapImageRep*)bitmap
// -----------------------------------------------------------------------------
TYEffectPatternMap::TYEffectPatternMap(Ptr<Bitmap> bitmap) {
    if (!bitmap || !bitmap->isValid()) {
        // 原実装は nil メッセージで 0 サイズのままになる
        return;
    }

    pixelsWide_ = static_cast<unsigned int>(bitmap->pixelsWide());
    pixelsHigh_ = static_cast<unsigned int>(bitmap->pixelsHigh());
    const size_t pixelSize = static_cast<size_t>(pixelsWide_) * static_cast<size_t>(pixelsHigh_);
    mapData = Data(pixelSize);

    const Bitmap* source = bitmap.get();
    // 24/32bit 以外なら描き直してから取り出す（原実装と同じ手順）
    Ptr<Bitmap> converted;
    if (bitmap->bitsPerPixel() != 24 && bitmap->bitsPerPixel() != 32) {
        converted = Bitmap::create(bitmap->pixelsWide(), bitmap->pixelsHigh(), bitmap->hasAlpha());
        converted->blit(*bitmap, zeroPoint(), Rect{Point{0.0, 0.0}, bitmap->size()},
                        CompositingOperation::Copy);
        source = converted.get();
    }

    unsigned char* dp = mapData.mutableBytes();
    const unsigned char* bp = source->bitmapData();
    if (!dp || !bp) return;

    // 原 d = [ bitmap bitsPerPixel ]; d >>= 3;（＝1 画素あたりのバイト数）
    int d = source->bitsPerPixel();
    d >>= 3;
    if (d <= 0) return;

    for (size_t i = 0; i < pixelSize; i++) {
        *dp = *bp;
        dp++;
        bp += d;
    }
}

// -----------------------------------------------------------------------------
// 原 -(const unsigned char*)patternMapData
// -----------------------------------------------------------------------------
const unsigned char* TYEffectPatternMap::patternMapData() const { return mapData.bytes(); }
