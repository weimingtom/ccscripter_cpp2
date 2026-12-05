//
//  TY_NSDataAddtion.m
//  Tukuyomi
//
//  Created by toveta on Wed Oct 24 2001.
//  Copyright (c) 2001 toveta All rights reserved.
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

#include "TY_NSDataAddtion.h"

namespace ty {

// 移植元：-[NSData(TYBitAccess) getBitAtIndex:]
//   ビット列をバイト列とみなし、aIndex ビット目（各バイト内は LSB 先）を 0/1 で返す。
int getBitAtIndex(const Data& data, unsigned int aIndex) {
    const size_t byteIndex = static_cast<size_t>(aIndex >> 3);
    // 原実装は「length < byteIndex」で 0 を返していたため、
    // byteIndex == length のときに 1 バイト余分に読んでいた。移植後は範囲外を 0 にする。
    if (byteIndex >= data.length()) {
        return 0;
    }
    return (*(data.bytes() + byteIndex)) & (1 << (aIndex & 0x7));
}

// 移植元：-[NSMutableData(TYBitAccess) setBit:atIndex:]
void setBit(Data& data, int aBit, unsigned int aIndex) {
    const unsigned int needLength = (aIndex >> 3) + 1u;
    unsigned char* setptr = nullptr;

    if (data.length() < needLength) {
        data.setLength(needLength);
        if (!aBit) {
            return;
        }
        *(data.mutableBytes() + (aIndex >> 3)) |= static_cast<unsigned char>(1 << (aIndex & 0x7));
        return;
    }

    setptr = data.mutableBytes() + (aIndex >> 3);
    if (aBit) {
        *setptr = static_cast<unsigned char>(*setptr | (1 << (aIndex & 0x7)));
    } else {
        *setptr = static_cast<unsigned char>(*setptr & ~(1 << (aIndex & 0x7)));
    }
}

// 移植元：-[NSMutableData(TY_NSDataAddtion) XORMaskToAllBytes:]
void XORMaskToAllBytes(Data& data, unsigned char code) {
    unsigned char* byte = data.mutableBytes();
    if (!byte) return;
    const int len = static_cast<int>(data.length());
    for (int i = 0; i < len; ++i, ++byte) {
        *byte = static_cast<unsigned char>(*byte ^ code);
    }
}

}  // namespace ty
