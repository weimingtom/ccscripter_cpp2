//
//  TYFchkStringArgment.m
//  Tukuyomi
//
//  Created by toveta on Mon Apr 14 2003.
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

#include "TYFchkStringArgment.h"
#include "TYScriptEngine.h"

TYFchkStringArgment::TYFchkStringArgment(ArgmentPtr fileName, ArgmentPtr trueValue,
                                         ArgmentPtr falseValue)
    : fileName_(std::move(fileName)), trueValue_(std::move(trueValue)), falseValue_(std::move(falseValue)) {}

// 原 +argmentWithFileName:trueValue:falseValue:
ArgmentPtr TYFchkStringArgment::argmentWithFileName(ArgmentPtr fileArg, ArgmentPtr trueArg,
                                                   ArgmentPtr falseArg) {
    return std::make_shared<TYFchkStringArgment>(std::move(fileArg), std::move(trueArg),
                                                 std::move(falseArg));
}

TYArgType TYFchkStringArgment::argType() const { return TYFchkArgType; }

// 原 -(NSString*)stringObj は fchk の結果で真偽どちらかの文字列を返す
std::string TYFchkStringArgment::stringObj() const {
    TYScriptEngine* engine = TYScriptEngine::sharedEngine();
    const std::string file = fileName_ ? fileName_->stringObj() : std::string();
    const bool exists = engine ? engine->judgefchk(file) : false;
    if (exists) {
        return trueValue_ ? trueValue_->stringObj() : std::string();
    }
    return falseValue_ ? falseValue_->stringObj() : std::string();
}

