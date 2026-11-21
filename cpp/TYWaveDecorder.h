// =============================================================================
//  ty/TYWaveDecorder.h
//  移植元：source/TYWaveDecorder.h
//
//  TYWaveDecorder.h
//  Tukuyomi
//
//  Created by toveta on Sat Sep 28 2002.
//  Copyright (c) 2002 toveta All rights reserved.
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
#ifndef TY_TYWAVEDECORDER_H
#define TY_TYWAVEDECORDER_H

#include "Foundation.h"

namespace ty {

// 原 @protocol TYWaveDecorder
//
//  波形デコーダ（WAV / AIFF / Ogg Vorbis / libsndfile）の共通インターフェース。
//  TYLIBSNDFileDecorder / TYOggVorbisDecoder が実装する。
class TYWaveDecorder {
public:
    virtual ~TYWaveDecorder() = default;

    // 原 -(id)initWithData:(NSData*)sourceData
    // プロトコルの初期化メソッドなので、移植後は通常のメソッドとして残す。
    // 成功で true（原は失敗時 nil を返していた）。
    virtual bool initWithData(const Data& sourceData) = 0;

    // 原 -(BOOL)getSamples:(short**)samples_ptr
    //                  frames:(int*)frames
    //                channels:(int*)channels
    //                    rate:(int*)rate
    // デコード結果の先頭を samplesPtr に、フレーム数・チャンネル数・サンプリング
    // レートを各 out 引数に書き出す。バッファはデコーダが所有する（呼び出し側は
    // 解放しない）。成功で true。
    virtual bool getSamples(short** samplesPtr, int* frames, int* channels, int* rate) = 0;
};

}  // namespace ty

#endif  // TY_TYWAVEDECORDER_H
