//
//  TYScriptData.h
//  Tukuyomi
//
//  Created by toveta on Tue Apr 02 2002.
//  Copyright (c) 2001 toveta All rights reserved.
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

#pragma once //TY_TYSCRIPTDATA_H

#include <foundation/Foundation.h>
class TYScriptData : public Object {

public:
explicit TYScriptData(const std::string& path); // public initializer
private:
// private initializer
    bool initFromTextFiles(const Array& pathArray);
    bool initFromEncodingFile(const std::string& path);
public:
    int lineOfLabel();
    int lineOfInstantLabelWithNowLine(int nowLine, bool reverse);

    Value stringAtIndex(int aInt);
    Value dataAtIndex(int aInt);




	bool initFromDirectory(const std::string& path);
    static Ptr<TYScriptData> scriptDataWithTextFiles(const Array& pathArray);
    static Ptr<TYScriptData> scriptDataWithEncodingFile(const std::string& path);
    TYScriptData() = default;
    ~TYScriptData() override = default;
    std::string className() const override { return "TYScriptData"; }
};
