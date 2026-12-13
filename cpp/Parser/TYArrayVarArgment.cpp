//
//  TYArrayVarArgment.m
//  Tukuyomi
//
//  Created by toveta on Sun Apr 13 2003.
//  Copyright (c) 2003 toveta All rights reserved.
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

#include "TYArrayVarArgment.h"

namespace {

// 原実装と同じく、変数番号を先頭に置いた添字配列を作る。
// 原: varID = [ [ NSMutableArray arrayWithCapacity:... ] retain ];
//     [ varID addObject:[ aObj intNumber ] ]; 以降に添字を追加。
Value buildArrayVarID(const Value& varID, const Array& arrayIndex) {
    Array combined;
    combined.addObject(Value(varID.intValue()));
    for (const Value& index : arrayIndex) {
        combined.addObject(Value(index.intValue()));
    }
    return Value(combined);
}

}  // namespace

// 原 -initWithVarID:arrayIndex:
TYArrayVarArgment::TYArrayVarArgment(Value varID, Array arrayIndex)
    : TYIntVarArgment(buildArrayVarID(varID, arrayIndex)), arrayIndex_(std::move(arrayIndex)) {}

// 原 +argmentWithVarID:arrayIndex:
ArgmentPtr TYArrayVarArgment::argmentWithVarID(Value varID, Array arrayIndex) {
    return std::make_shared<TYArrayVarArgment>(std::move(varID), std::move(arrayIndex));
}

TYVarType TYArrayVarArgment::varType() const { return TYArrayVarType; }
