//
//  TYAliasArgment.m
//  Tukuyomi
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

#include "TYAliasArgment.h"

#include "TYScriptEngine.h"
#include "foundation/Encoding.h"
#include "foundation/StringUtil.h"

// 原 +[NSString(TYAliasArgment) argmentWithCString:] は
// Shift_JIS の C 文字列を小文字化して返していた。
ArgmentPtr TYAliasArgment::argmentWithCString(const char* cString) {
    const std::string text = cString ? stringWithCSJISString(cString) : std::string();
    return std::make_shared<TYAliasArgment>(lowercase(text));
}

ArgmentPtr TYAliasArgment::argmentWithString(const std::string& string) {
    return std::make_shared<TYAliasArgment>(string);
}

TYAliasArgment::TYAliasArgment(std::string string) : string_(std::move(string)) {}

// 原実装は TYArgment のインスタンスへ委譲していた＝例外になる。
Value TYAliasArgment::varID() const {
    raise(TYNSCRInvalidContextException, "not var");
}

TYVarType TYAliasArgment::varType() const {
    raise(TYNSCRInvalidContextException, "not var");
}

TYArgType TYAliasArgment::argType() const { return TYAliasArgType; }

// 原 -(NSNumber*)intNumber はエイリアスを数値として解決する
Value TYAliasArgment::intNumber() const {
    TYScriptEngine* engine = TYScriptEngine::sharedEngine();
    if (!engine) return Value(0);
    return engine->intNumberWithAlias(string_);
}

// 原 -(NSString*)stringObj は文字列エイリアスとして解決する。
// 解決できなければ自分自身（元の文字列）を返す。
std::string TYAliasArgment::stringObj() const {
    TYScriptEngine* engine = TYScriptEngine::sharedEngine();
    if (engine) {
        const Value result = engine->stringValueWithAlias(string_);
        if (!result.isNone()) {
            return result.stringValue();
        }
    }
    return string_;
}

std::string TYAliasArgment::rawString() const { return string_; }
