// =============================================================================
//  ty/TYOggVorbisDecoder.h
//  移植元：source/TYOggVorbisDecoder.h
//
//  TYOggVorbisDecoder.h
//  Tukuyomi
//
//  Created by toveta on Fri Oct 03 2003.
//  Copyright (c) 2003 toveta All rights reserved.
// =============================================================================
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
#ifndef TY_TYOGGVORBISDECODER_H
#define TY_TYOGGVORBISDECODER_H

#include "TYWaveDecorder.h"

namespace ty {

// Ogg Vorbis デコーダ。
class TYOggVorbisDecoder : public Object, public TYWaveDecorder {
public:
    TYOggVorbisDecoder() = default;

    std::string className() const override { return "TYOggVorbisDecoder"; }

    // 原 -(id)initWithData:(NSData*)sourceData
    bool initWithData(const Data& sourceData) override;
    // 原 -(BOOL)getSamples:frames:channels:rate:
    bool getSamples(short** samplesPtr, int* frames, int* channels, int* rate) override;

protected:
    Data ovData;               // 原 NSData *ovData;
    const char* ovPtr = nullptr;  // 原 const char *ovPtr;（ovData 内を指す読み出しカーソル）
    Data sampleData;           // 原 NSMutableData *sampleData;（デコード結果の蓄積先）
};

}  // namespace ty

#endif  // TY_TYOGGVORBISDECODER_H
