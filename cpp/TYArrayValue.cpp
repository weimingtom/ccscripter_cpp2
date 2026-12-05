//
//  TYArrayValue.m
//  Tukuyomi
//
//  Created by toveta on Mon Jan 06 2003.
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

#include "TYArrayValue.h"

#include <cstddef>
#include <cstring>

namespace ty {

namespace {

// limits から確保すべき要素数を求める（原 -initWithID:limits: の size 計算）
int elementCountOfLimits(const Array& limits) {
    int size = 1;

    for (const Value& limit : limits) {
        size *= limit.intValue();
        // 極端な値でオーバーフローしないよう打ち切る（原実装には無い保護）
        if (size < 0) return 0;
    }

    if (size < 0) return 0;
    return size;
}

}  // namespace

TYArrayValue::TYArrayValue(int idNo, Array limits) : idNo_(idNo), limitArray_(std::move(limits)) {
    // データ格納領域確保（原 -initWithID:limits:）
    ensureData();
}

// 原 +[TYArrayValue arrayValueWithID:limits:]
Ptr<TYArrayValue> TYArrayValue::arrayValueWithID(int idNo, Array limits) {
    return make<TYArrayValue>(idNo, std::move(limits));
}

// -----------------------------------------------------------------------------
// 領域確保（原 -initWithID:limits: の data 確保と -initWithCoder: の dataPtr 復元）
// -----------------------------------------------------------------------------
void TYArrayValue::ensureData() {
    const int count = elementCountOfLimits(limitArray_);
    const size_t need = count > 0 ? static_cast<size_t>(count) * sizeof(int) : 0;

    if (data_.length() != need) {
        if (need == 0) {
            // 要素 0 個（次元に 0 が含まれる場合）。原実装では長さ 0 の NSMutableData。
            data_ = Data();
        } else {
            // 長さが違う場合は作り直す（既存バイト列は先頭から保持される）
            data_.setLength(need);
        }
    }

    // 原 dataPtr = [ data mutableBytes ]
    dataPtr_ = reinterpret_cast<int*>(data_.mutableBytes());
    // 原 lastLimit = [ [ limitArray lastObject ] intValue ]
    lastLimit_ = limitArray_.count() > 0 ? limitArray_.lastObject().intValue() : 0;
}

// -----------------------------------------------------------------------------
// 多次元アドレス → 線形インデックス（原 static int get_address(offset, enuI, enuA)）
//   不正なアドレス（次元数の不一致・範囲外）は -1 を返す。
// -----------------------------------------------------------------------------
int TYArrayValue::indexOfAddress(const Array& address) const {
    const int dimensions = static_cast<int>(limitArray_.count());

    // 原 NSAssert(([ limitArray count ]==[ aArray count ]), "Bad Address of Array Value")
    if (static_cast<int>(address.count()) != dimensions) return -1;

    int index = 0;
    int stride = 1;  // 内側次元の要素数の積（原 get_address の offset に相当）

    for (int i = dimensions - 1; i >= 0; --i) {
        const int value = address.objectAtIndex(static_cast<size_t>(i)).intValue();
        const int limit = limitArray_.objectAtIndex(static_cast<size_t>(i)).intValue();

        // 原 NSCAssert(([ tmp1 intValue ] > [ tmp2 intValue ]), "Bad Address of Array Value")
        if (value < 0 || value >= limit) return -1;

        index += value * stride;
        stride *= limit;
    }

    return index;
}

// -----------------------------------------------------------------------------
// 単体セット（原 -setNum:address:）
// -----------------------------------------------------------------------------
void TYArrayValue::setNum(Value num, Array address) {
    const int addressIndex = indexOfAddress(address);

    // 範囲外・アドレス不一致は「書き込みを無視」（原 NSCAssert の移植）
    if (addressIndex < 0) return;
    if (dataPtr_ == nullptr) return;

    *(dataPtr_ + addressIndex) = num.intValue();
}

// -----------------------------------------------------------------------------
// 行に対して連続でセット（原 -setNumbers:address:）
//   address は最後の次元を除いたアドレス（＝行の先頭を指す）。
// -----------------------------------------------------------------------------
void TYArrayValue::setNumbers(Array numbers, Array address) {
    // 原 NSAssert(([ limitArray count ]==([ aArray count ]+1)), ...)
    if (static_cast<int>(address.count()) + 1 != static_cast<int>(limitArray_.count())) return;

    // 原 NSAssert((lastLimit == [ numbers count ]), ...)
    if (static_cast<int>(numbers.count()) != lastLimit_) return;

    // 行の先頭インデックスは「最下位次元のアドレスを 0 とした」線形インデックス。
    // 原実装は get_address([enuI nextObject] の値, …) として同じ値を求めている。
    Array headAddress = address;
    headAddress.addObject(Value(0));

    const int head = indexOfAddress(headAddress);
    if (head < 0) return;
    if (dataPtr_ == nullptr) return;

    int* ptr = dataPtr_ + head;

    for (const Value& number : numbers) {
        *ptr = number.intValue();
        ptr++;
    }
}

// -----------------------------------------------------------------------------
// 値の取得（原 -getNumOfAddress:）
// -----------------------------------------------------------------------------
Value TYArrayValue::getNumOfAddress(Array address) {
    const int addressIndex = indexOfAddress(address);

    // 範囲外・アドレス不一致は 0（原 NSCAssert の移植。クラッシュさせない）
    if (addressIndex < 0) return Value(0);
    if (dataPtr_ == nullptr) return Value(0);

    return Value(*(dataPtr_ + addressIndex));
}

// -----------------------------------------------------------------------------
// NSCoding（移植後は Coder）。原実装は idNo → limitArray → data の順に格納。
//   data は「要素数 * sizeof(int)」の生バイト列で、長さは limits から再計算できる。
// -----------------------------------------------------------------------------
void TYArrayValue::encodeWithCoder(Coder& coder) const {
    // [aCoder encodeValueOfObjCType:@encode(int) at:&idNo]
    coder.encodeInt(idNo_);
    // [aCoder encodeObject:limitArray]
    coder.encodeObject(Value(limitArray_));
    // [aCoder encodeObject:data]
    coder.encodeObject(Value(data_));
}

bool TYArrayValue::decodeWithCoder(Coder& coder) {
    // [aDecoder decodeValueOfObjCType:@encode(int) at:&idNo]
    idNo_ = coder.decodeInt();
    // limitArray = [ [ aDecoder decodeObject ] retain ]
    limitArray_ = coder.decodeObject().arrayValue();
    // data = [ [ aDecoder decodeObject ] retain ]
    data_ = coder.decodeObject().dataValue();

    // 原 dataPtr = [ data mutableBytes ]; lastLimit = [ [ limitArray lastObject ] intValue ]
    ensureData();

    return limitArray_.count() > 0;
}

}  // namespace ty
