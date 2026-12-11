//
//  TYLoopValue.m
//  Tukuyomi
//
//  Created by toveta on Thu Jan 09 2003.
//  Copyright (c) 2003 toveta. All rights reserved.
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

#include "TYLoopValue.h"

#include <utility>

TYLoopValue::TYLoopValue(const TYLoopStruct& loop) : loop_(loop) {
    // 原 -initWithStruct: は loop.varNo を retain していた（移植後は Value のコピー）
}

// 原 +[TYLoopValue loopValueWithStruct:]
Ptr<TYLoopValue> TYLoopValue::loopValueWithStruct(const TYLoopStruct& loop) {
    return make<TYLoopValue>(loop);
}

// -----------------------------------------------------------------------------
// NSCoding（移植後は Coder）
//  原実装は NSValue でラップした構造体 1 個をアーカイブしていた。
//  移植後は DictionaryCoder / NSArchiver 相当の位置ベース API で
//  「line, column, varNo, limit, step」の 5 要素を順に格納する。
// -----------------------------------------------------------------------------
void TYLoopValue::encodeWithCoder(Coder& coder) const {
    coder.encodeObject(Value(static_cast<long long>(loop_.point.line)));
    coder.encodeObject(Value(static_cast<long long>(loop_.point.column)));
    coder.encodeObject(loop_.varNo);
    coder.encodeInt(loop_.limit);
    coder.encodeInt(loop_.step);
}

bool TYLoopValue::decodeWithCoder(Coder& coder) {
    loop_.point.line = static_cast<unsigned int>(coder.decodeObject().longLongValue());
    loop_.point.column = static_cast<unsigned int>(coder.decodeObject().longLongValue());
    loop_.varNo = coder.decodeObject();
    loop_.limit = coder.decodeInt();
    loop_.step = coder.decodeInt();

    return true;
}
