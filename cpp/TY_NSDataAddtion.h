// =============================================================================
//  ty/TY_NSDataAddtion.h
//  移植元：source/TY_NSDataAddtion.h
//
//  TY_NSDataAddtion.h
//  Tukuyomi
//
//  Created by toveta on Wed Oct 24 2001.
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
#ifndef TY_TY_NSDATAADDTION_H
#define TY_TY_NSDATAADDTION_H

#include "Foundation.h"

namespace ty {

// =============================================================================
//  原ファイルは NSData / NSMutableData のカテゴリだった。C++ ではカテゴリを
//  作らず、Data を第一引数に取る自由関数にする。
// =============================================================================

// 原 @interface NSData(TYBitAccess)  -(int)getBitAtIndex:(unsigned int)aIndex
// バイト列をビット列とみなし、aIndex ビット目（MSB 先）を 0/1 で返す。
int getBitAtIndex(const Data& data, unsigned int aIndex);

// 原 @interface NSMutableData(TYBitAccess)
//                -(void)setBit:(int)aBit atIndex:(unsigned int)aIndex
// aIndex ビット目（MSB 先）に aBit（0/1）を書き込む。
// data は値ハンドルだがバッファは共有されるので、呼び出し側の Data に反映される。
void setBit(Data& data, int aBit, unsigned int aIndex);

// 原 @interface NSMutableData(TY_NSDataAddtion)
//                -(void)XORMaskToAllBytes:(unsigned char)code
//
// 全てのバイトにXORマスクをかける
// （NScripter のファイルログ NScrflog.dat は 132 で XOR されている）
void XORMaskToAllBytes(Data& data, unsigned char code);

}  // namespace ty

#endif  // TY_TY_NSDATAADDTION_H
