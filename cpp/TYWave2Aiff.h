// =============================================================================
//  ty/TYWave2Aiff.h
//  移植元：source/TYWave2Aiff.h
//
//  TYWave2Aiff.h
//  Tukuyomi
//
//  Created by toveta on Sun Aug 25 2002.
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
#ifndef TY_TYWAVE2AIFF_H
#define TY_TYWAVE2AIFF_H

#include "Foundation.h"

namespace ty {

// change volume of WAV Data and convert to AIFF format data( supported only lenier PCM (8bit or 16bit))
// note : convert bits per sample 8bit to 16bit,sample rate 11.025Khz to 22.05Khz
//
// 原 extern NSData* TYWave2Aiff(NSData*,int)
// 第 2 引数は音量（0-255）。失敗時は空の Data（原 nil）。
Data TYWave2Aiff(const Data& data, int volume);

// 原 extern void TYWave2AiffCleanUp(void); // call it on quit Application
// 変換時に確保した内部作業バッファを解放する。
void TYWave2AiffCleanUp();

// 原 extern NSData* TYVerifyAiff(NSData*)
// AIFF データの妥当性を確認し、必要なら補正したデータを返す。
Data TYVerifyAiff(const Data& data);

}  // namespace ty

#endif  // TY_TYWAVE2AIFF_H
