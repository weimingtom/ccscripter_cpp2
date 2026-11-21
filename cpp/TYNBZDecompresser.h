// =============================================================================
//  ty/TYNBZDecompresser.h
//  移植元：source/TYNBZDecompresser.h
//
//  TYNBZDecompresser.h
//  Tukuyomi
//
//  Created by toveta on Sun Feb 10 2002.
//  Copyright (c) 2001 toveta All rights reserved.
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
#ifndef TY_TYNBZDECOMPRESSER_H
#define TY_TYNBZDECOMPRESSER_H

#include "TYDecompresser.h"

namespace ty {

// NBZ（画像・音声の圧縮形式）解凍器。
// 原 @interface TYNBZDecompresser : TYDecompresser <TYDataDecoder,TYBitmapDecoder>
// 移植後は TYDecompresser と 2 つのデコーダインターフェースを多重継承する。
class TYNBZDecompresser : public TYDecompresser, public TYDataDecoder, public TYBitmapDecoder {
public:
    std::string className() const override { return "TYNBZDecompresser"; }

    // 原 +(id)sharedObject;（戻り値型を自分の型に変えて名前を隠蔽している）
    static Ptr<TYNBZDecompresser> sharedObject();

    // 原 -(NSData*)decodeDataWithFileHandle:length:
    Data decodeDataWithFileHandle(FileHandle& handle, int encodeSize) override;
    // 原 -(NSBitmapImageRep*)decodeBitmapWithFileHandle:length:
    Ptr<Bitmap> decodeBitmapWithFileHandle(FileHandle& handle, int encodeSize) override;
};

}  // namespace ty

#endif  // TY_TYNBZDECOMPRESSER_H
