//
//  TYScriptStream.h
//  Tukuyomi
//
//  Created by toveta on Wed Oct 17 2001.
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
 * THIS SOFTWARE IS PROVIDED BY toveta ``AS IS'' AND ANY EXPRESS OR 
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. 
 * IN NO EVENT SHALL toveta OR CONTRIBUTORS BE LIABLE FOR ANY 
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND 
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT 
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF 
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once //TY_TYSCRIPTSTREAM_H

#include <string>
#include <foundation/Foundation.h>

// スクリプトファイルからデータを取り出すクラス
class TYScriptStream : public Object {
private:
    Data data_;
    Array linePtrArray_;
    Dictionary labelDict_;
    
    int line_ = 0;
    std::string buffer_;
public:
    static Ptr<TYScriptStream> sharedStream();
    static Ptr<TYScriptStream> streamWithData(Data aData);

    void addNewLine(const char* aChar);
    void addLabel(const std::string& label);

    Value objectAtIndex(int aIndex);
    const char* cStringAtIndex(int aIndex);

    const Dictionary& labelDict() const { return labelDict_; }







    Dictionary& mutableLabelDict() { return labelDict_; }
    int lineCount() const { return linePtrArray_.count(); }
    int line() const { return line_; }
    void setLine(int line) { line_ = line; }
    std::string stringAtIndex(int aIndex);
    explicit TYScriptStream(Data data);
    std::string className() const override { return "TYScriptStream"; }
    void ensureBuffer();
};
