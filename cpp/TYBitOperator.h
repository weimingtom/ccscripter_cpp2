//
//  TYBitOperator.h
//  Tukuyomi
//
//  Created by toveta on Mon Jun 17 2002.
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

#pragma once //TY_TYBITOPERATOR_H

#include <foundation/Foundation.h>

// bit単位でストリームからデータを取り出す
// NONAKA Kimihiro氏のソースをObjective-Cに移植したものです。

class TYBitOperator : public Object {
protected:
    FileHandle fh;
    size_t size = 0;
    unsigned int mask = 0x100;
    unsigned char tmp = 0;
public:
    TYBitOperator(FileHandle& f, unsigned int s);
    std::string className() const override { return "TYBitOperator"; }
    int get();
    unsigned int getWithLength(int n);
};


struct tyCoreBitOperater {
    FileHandle fh;
    //size_t size;
    unsigned int mask = 0x100;
    unsigned char tmp = 0;
};
typedef struct tyCoreBitOperater *TYCoreBitOperater;
TYCoreBitOperater TYCreateCoreBitOperater(FileHandle& f, unsigned int s);
int TYGetCoreBitOperater(TYCoreBitOperater self);
unsigned int TYGetBitsCoreBitOperater(TYCoreBitOperater self, int n);
void TYReleaseCoreBitOperater(TYCoreBitOperater self);
