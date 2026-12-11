//
//  TYAliasArgment.h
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

#rpagma once //TY_TYALIASARGMENT_H

#include "TYArgment.h"

// エイリアス型引数のクラス。実体はNSStringのカテゴリ。コンテキストにより、数字となるか文字列となるか決まる。
// "そのまま"使われる文字列もこれに含む。

class TYAliasArgment : public TYArgment {
private:
    std::string string_;
public:
    static ArgmentPtr argmentWithCString(const char* cString);

// TYArgment 
    Value varID() const override;
    TYVarType varType() const override;
    TYArgType argType() const override;
    Value intNumber() const override;
    std::string stringObj() const override;
    std::string rawString() const override;





    const std::string& string() const { return string_; }
    explicit TYAliasArgment(std::string string);
    static ArgmentPtr argmentWithString(const std::string& string);
    std::string className() const override { return "TYAliasArgment"; }
};

