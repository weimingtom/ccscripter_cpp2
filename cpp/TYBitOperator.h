// =============================================================================
//  ty/TYBitOperator.h
//  移植元：source/TYBitOperator.h
//
//  TYBitOperator.h
//  Tukuyomi
//
//  Created by toveta on Mon Jun 17 2002.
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
#ifndef TY_TYBITOPERATOR_H
#define TY_TYBITOPERATOR_H

#include "Foundation.h"

namespace ty {

// bit単位でストリームからデータを取り出す
// NONAKA Kimihiro氏のソースをObjective-Cに移植したものです。
//
// 原 -initWithFileHandle:size: はコンストラクタに、NSFileHandle* は FileHandle& に
// なっている（FileHandle は値ハンドルで、コピーしても同じ FILE* を共有する）。
class TYBitOperator : public Object {
public:
    // 原 -(id)initWithFileHandle:(NSFileHandle*)f size:(unsigned int)s
    // 先頭 1 バイトを読み出して初期化する。size は読み出し可能なバイト数の上限。
    TYBitOperator(FileHandle& f, unsigned int s);

    std::string className() const override { return "TYBitOperator"; }

    // 原 -(int)get : 1 ビット読み出す
    int get();
    // 原 -(unsigned int)getWithLength:(int)n : n ビット読み出す（1 <= n <= 32）
    unsigned int getWithLength(int n);

protected:
    FileHandle fh;
    size_t size = 0;
    unsigned int mask = 0x100;
    unsigned char tmp = 0;
};

// -----------------------------------------------------------------------------
//  C 構造体版（高速化用）。原コードは malloc/free で生成していたが、FileHandle は
//  非トリビアル型なので移植後は new / delete（TYReleaseCoreBitOperater が delete）に
//  なる。ポインタ typedef と関数名・引数は原コードのまま。
//  原メンバの int fd は、移植後 FileHandle（FILE* の共有ハンドル）で置き換えた。
//  FileHandle のコピーは同じストリーム位置を指すので、読み出し位置の意味は同じ。
// -----------------------------------------------------------------------------
struct tyCoreBitOperater {
    FileHandle fh;  // 原 int fd
    // size_t size;
    unsigned int mask = 0x100;
    unsigned char tmp = 0;
};
typedef struct tyCoreBitOperater* TYCoreBitOperater;

// 原 TYCreateCoreBitOperater(NSFileHandle*, unsigned int)
// 生成に失敗した場合は nullptr（原 NULL）を返す。
// 第 2 引数 size は原コードでは構造体から外され使われていないが、API 互換のため残す。
TYCoreBitOperater TYCreateCoreBitOperater(FileHandle& f, unsigned int s);
int TYGetCoreBitOperater(TYCoreBitOperater self);
unsigned int TYGetBitsCoreBitOperater(TYCoreBitOperater self, int n);
void TYReleaseCoreBitOperater(TYCoreBitOperater self);

}  // namespace ty

#endif  // TY_TYBITOPERATOR_H
