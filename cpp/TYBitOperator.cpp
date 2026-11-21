// =============================================================================
//  ty/TYBitOperator.cpp
//  移植元：source/TYBitOperator.m
//
//  TYBitOperator.m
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
#include "TYBitOperator.h"

#include <cstdlib>
#include <new>

#include "foundation/Exception.h"
#include "foundation/Log.h"

namespace ty {

// bit単位でストリームからデータを取り出す
// NONAKA Kimihiro氏のソースをObjective-Cに移植したものです。
//
// -----------------------------------------------------------------------------
//  ビット順（原実装のまま）
//  ---------------------------------------------------------------------------
//  **MSB ファースト**。mask は 0x100 から始まり、get() のたびに右シフトして
//  0x80, 0x40, ... と下位へ進む。mask が 0 になったら次の 1 バイトを読み込んで
//  0x80 に戻す。つまり 1 バイトの上位ビットから順に取り出す。
//  （対照：spb.cpp は同じ MSB ファーストだがバイト単位のバッファ方式、
//    lzss.cpp / bzlib 系も MSB ファースト。LSB ファーストの実装は無い。）
//
//  移植メモ：原実装は [[fh readDataOfLength:1] bytes] の 1 バイト目を無条件に
//  参照していた（EOF では nil の bytes を参照してクラッシュ）。移植後は
//  読み出せなかった場合に 0 を返し、クラッシュしない。
// -----------------------------------------------------------------------------

namespace {

// 原 [fh readDataOfLength:1] の 1 バイト。読めなければ 0（原実装は未定義動作）。
unsigned char readOneByte(FileHandle& fh, bool* ok = nullptr) {
    const Data data = fh.readDataOfLength(1);
    if (data.length() < 1) {
        if (ok) *ok = false;
        return 0;
    }
    if (ok) *ok = true;
    return data.byteAt(0);
}

}  // namespace

// 原 -(id)initWithFileHandle:(NSFileHandle*)f size:(unsigned int)s
TYBitOperator::TYBitOperator(FileHandle& f, unsigned int s) {
    fh = f;   // 原 fh = [f retain]（値ハンドルなのでコピーで同じストリームを共有）
    size = s; // 原 size = s;

    mask = 0x100;  // 原 mask = 0x100
    bool ok = false;
    tmp = readOneByte(fh, &ok);
    if (!ok) {
        // 原実装はここで nil の bytes を参照して落ちる。移植後は 0 埋めで継続。
        logf("TYBitOperator: cannot read the first byte (size=%u)", s);
    }
}

// 原 -(int)get
int TYBitOperator::get() {
    mask >>= 1;
    if (mask == 0x00) {
        TY_ASSERT((size != 0), "Over Limit Size");  // 原 NSAssert
        size--;
        tmp = readOneByte(fh);
        mask = 0x80;
    }
    return (tmp & mask) ? 1 : 0;
}

// 原 -(unsigned int)getWithLength:(int)n
unsigned int TYBitOperator::getWithLength(int n) {
    unsigned int v;

    TY_ASSERT((n > 0 && n <= 32), "invalid bit length");  // 原 NSAssert

    for (v = 0; n > 0; n--) {
        v <<= 1;
        if (get()) v |= 1;
    }
    return v;
}

// -----------------------------------------------------------------------------
//  C 構造体版（高速化用）
//  原コードは malloc/free で生成していた。移植後のメンバ FileHandle は
//  shared_ptr を持つ非トリビアル型なので、malloc した領域に placement new で
//  構築し、解放時に明示的にデストラクタを呼ぶ（原コードの malloc/free を維持）。
// -----------------------------------------------------------------------------

// 原 TYCreateCoreBitOperater(NSFileHandle* f,unsigned int s)
TYCoreBitOperater TYCreateCoreBitOperater(FileHandle& f, unsigned int s) {
    TYCoreBitOperater mySelf;

    mySelf = static_cast<TYCoreBitOperater>(std::malloc(sizeof(struct tyCoreBitOperater)));
    if (mySelf == nullptr) return nullptr;
    new (mySelf) tyCoreBitOperater();  // FileHandle を構築

    mySelf->fh = f;  // 原 mySelf->fd = [f fileDescriptor]
    // mySelf->size = s;   ← 原コードでもコメントアウトされている
    mySelf->mask = 0x100;

    bool ok = false;
    mySelf->tmp = readOneByte(mySelf->fh, &ok);
    if (!ok) {  // 原 if(!result) { TYReleaseCoreBitOperater(mySelf); return NULL; }
        TYReleaseCoreBitOperater(mySelf);
        return nullptr;
    }
    (void)s;  // 原コードでも未使用（API 互換のため引数だけ残している）

    return mySelf;
}

// 原 __inline__ int TYGetCoreBitOperater(TYCoreBitOperater mySelf)
int TYGetCoreBitOperater(TYCoreBitOperater mySelf) {
    if (mySelf == nullptr) return 0;  // 原実装は NULL で落ちる
    mySelf->mask >>= 1;
    if (mySelf->mask == 0x00) {
        // NSCAssert((mySelf->size != 0),@"Over Limit Size");
        // mySelf->size--;
        mySelf->tmp = readOneByte(mySelf->fh);
        mySelf->mask = 0x80;
    }
    return (mySelf->tmp & mySelf->mask) ? 1 : 0;
}

// 原 __inline__ unsigned int TYGetBitsCoreBitOperater(TYCoreBitOperater mySelf,int n)
unsigned int TYGetBitsCoreBitOperater(TYCoreBitOperater mySelf, int n) {
    unsigned int v = 0;

    if (mySelf == nullptr) return 0;
    // NSCAssert((n > 0 && n <= 32),@"invalid bit length");

    for (v = 0; n > 0; n--) {
        v <<= 1;

        mySelf->mask >>= 1;
        if (mySelf->mask == 0x00) {
            mySelf->tmp = readOneByte(mySelf->fh);
            mySelf->mask = 0x80;
        }
        if (mySelf->tmp & mySelf->mask)
            // if (TYGetCoreBitOperater(mySelf))
            v |= 1;
    }
    return v;
}

// 原 void TYReleaseCoreBitOperater(TYCoreBitOperater mySelf)
void TYReleaseCoreBitOperater(TYCoreBitOperater mySelf) {
    if (mySelf == nullptr) return;
    mySelf->~tyCoreBitOperater();  // FileHandle（shared_ptr）を解放
    std::free(mySelf);
}

}  // namespace ty
