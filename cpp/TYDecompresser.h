// =============================================================================
//  ty/TYDecompresser.h
//  移植元：source/TYDecompresser.h
//
//  TYDecompresser.h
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
#ifndef TY_TYDECOMPRESSER_H
#define TY_TYDECOMPRESSER_H

#include "Foundation.h"

namespace ty {

// -----------------------------------------------------------------------------
// 原 @interface TYDecompresser : NSObject
//
// 「圧縮データ解凍器」の抽象基底。原実装は各サブクラスが +sharedObject を
// 上書きして単一インスタンスを返す（TYNBZDecompresser など）。
// C++ では Ptr<TYDecompresser> を返す静的メソッドにする。
// サブクラスは戻り値型を自分の型に変えて同名メソッドを定義してよい（名前の隠蔽）。
// -----------------------------------------------------------------------------
class TYDecompresser : public Object {
public:
    std::string className() const override { return "TYDecompresser"; }

    // 原 +(id)sharedObject;  // must override from subclass
    static Ptr<TYDecompresser> sharedObject();
};

// -----------------------------------------------------------------------------
// 原 @protocol TYDataDecoder
//      -(NSData*)decodeDataWithFileHandle:(NSFileHandle*)handle length:(int)encode_size;
//  解凍結果を Data で返すデコーダのインターフェース。
//  handle は呼び出し側が seek 済みの位置から encodeSize バイトを読む。
// -----------------------------------------------------------------------------
class TYDataDecoder {
public:
    virtual ~TYDataDecoder() = default;

    virtual Data decodeDataWithFileHandle(FileHandle& handle, int encodeSize) = 0;
};

// -----------------------------------------------------------------------------
// 原 @protocol TYBitmapDecoder
//      -(NSBitmapImageRep*)decodeBitmapWithFileHandle:(NSFileHandle*)handle
//                                              length:(int)encode_size;
//  解凍結果をビットマップで返すデコーダのインターフェース。
// -----------------------------------------------------------------------------
class TYBitmapDecoder {
public:
    virtual ~TYBitmapDecoder() = default;

    virtual Ptr<Bitmap> decodeBitmapWithFileHandle(FileHandle& handle, int encodeSize) = 0;
};

}  // namespace ty

#endif  // TY_TYDECOMPRESSER_H
