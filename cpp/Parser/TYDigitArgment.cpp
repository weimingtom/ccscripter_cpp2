//
//  TYDigitArgment.m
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

#include "TYDigitArgment.h"

TYDigitArgment::TYDigitArgment(int value) : value_(value) {}

// 原 +[NSNumber(TYDigitArgment) argmentWithInt:]
ArgmentPtr TYDigitArgment::argmentWithInt(int value) {
    return std::make_shared<TYDigitArgment>(value);
}

// 原実装は TYArgment のインスタンスへ委譲していた＝例外になる。
Value TYDigitArgment::varID() const {
    raise(TYNSCRInvalidContextException, "not var");
}

TYVarType TYDigitArgment::varType() const {
    raise(TYNSCRInvalidContextException, "not var");
}

TYArgType TYDigitArgment::argType() const { return TYDigitArgType; }

Value TYDigitArgment::intNumber() const { return Value(value_); }

std::string TYDigitArgment::stringObj() const {
    raise(TYNSCRInvalidContextException, "not string");
}

// 原 -(NSString*)rawString は [ self stringValue ]（数値の文字列化）
std::string TYDigitArgment::rawString() const { return std::to_string(value_); }
