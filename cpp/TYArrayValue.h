//
//  TYArrayValue.h
//  Tukuyomi
//
//  Created by toveta on Mon Jan 06 2003.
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

#pragma once //TY_TYARRAYVALUE_H

#include <foundation/Foundation.h>

// 配列変数クラス
class TYArrayValue : public Object {
private:
    int idNo_ = 0;
    Array limitArray_;
    Data data_;
    int* dataPtr_ = nullptr;
    int lastLimit_ = 0;
public:
    static Ptr<TYArrayValue> arrayValueWithID(int idNo, Array limits);

// 単体でセット
    void setNum(Value num, Array address);

// 行に対して連続でセット
    void setNumbers(Array numbers, Array address);

// 値を取得
    Value getNumOfAddress(Array address);

    int idNo() const { return idNo_; }
    const Array& limitArray() const { return limitArray_; }
    void encodeWithCoder(Coder& coder) const;
    bool decodeWithCoder(Coder& coder);
    TYArrayValue(int idNo, Array limits);
    std::string className() const override { return "TYArrayValue"; }
private:
    int indexOfAddress(const Array& address) const;
    void ensureData();
};
