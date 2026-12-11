//
//  TYArgment.m
//  YLLinkTest
//
//  Created by toveta on Sun Apr 06 2003.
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

#include "TYArgment.h"

#include "foundation/StringUtil.h"

// 原 -(id)varID : 変数ではない引数に対して呼ばれた場合は例外
Value TYArgment::varID() const {
    raise(TYNSCRInvalidContextException, "not var");
}

// 原 -(TYVarType)varType
TYVarType TYArgment::varType() const {
    raise(TYNSCRInvalidContextException, "not var");
}

// 原 -(TYArgType)argType
TYArgType TYArgment::argType() const {
    raise(TYNotImpelementException, "not implement argType:");
}

// 原 -(NSNumber*)intNumber
Value TYArgment::intNumber() const {
    raise(TYNSCRInvalidContextException, "not int");
}

// 原 -(NSString*)stringObj
std::string TYArgment::stringObj() const {
    raise(TYNSCRInvalidContextException, "not string");
}

// 原 -(NSString*)rawString
std::string TYArgment::rawString() const {
    raise(TYNSCRInvalidContextException, "not rawString");
}

// 原 [ arg stringByLowercasing ] 相当（引数種別の判定用）
std::string TYArgment::lowercaseString() const {
    return lowercase(stringObj());
}

// 移植元：TYArgment.m の BOOL TYCompareArgment(id,id,TYOpType)
bool TYCompareArgment(const TYArgment& left, const TYArgment& right, TYOpType op) {
    ComparisonResult result = ComparisonResult::Same;

    // MEMO:引数の型チェックが必要
    // 左辺の文字列エイリアス、型の異なる比較がエラーとなる。
    switch (left.argType()) {
        case TYConstStringArgType:
        case TYStringVarArgType:
        case TYFchkArgType:
            result = compareToString(left.stringObj(), right.stringObj());
            break;
        case TYDigitArgType:
        case TYIntVarArgType:
        case TYAliasArgType:
        default:
            result = left.intNumber().compare(right.intNumber());
            break;
    }

    int flag = 0;
    if (result == ComparisonResult::Same) {
        flag = 2;
    } else if (result == ComparisonResult::Ascending) {
        flag = 1;
    } else if (result == ComparisonResult::Descending) {
        flag = 4;
    }

    return (flag & static_cast<int>(op)) ? true : false;
}

// 引数リストから TYArgment を取り出す
ArgmentPtr argmentAt(const Argments& argments, int index) {
    if (index < 0 || index >= static_cast<int>(argments.count())) return nullptr;
    const Value value = argments.objectAtIndex(static_cast<size_t>(index));
    return std::dynamic_pointer_cast<TYArgment>(value.objectPtrValue());
}

// 引数リストへ追加する
void addArgment(Argments& argments, ArgmentPtr argment) {
    argments.addObject(Value::fromOwnedObject(std::move(argment)));
}
