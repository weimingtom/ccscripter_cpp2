//
//  TYLoopValue.h
//  Tukuyomi
//
//  Created by toveta on Thu Jan 09 2003.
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

#pragma once //TY_TYLOOPVALUE_H

#include <foundation/Foundation.h>
#include "TYArgment.h" //Originally no
struct TYScriptPoint { // スクリプトにおける”座標”
    unsigned int line = 0;
    unsigned int column = 0;




    bool operator==(const TYScriptPoint& other) const {
        return line == other.line && column == other.column;
    }
};

struct TYLoopStruct {
    TYScriptPoint point;
    Value varNo;  // 配列型も許すためにはid型である必要がある
    int limit = 0;
    int step = 0;
};

inline TYLoopStruct TYMakeLoopStruct(TYScriptPoint point, Value varNo, int limit, int step) 
{
    TYLoopStruct loop;

    loop.point = point;
    loop.varNo = std::move(varNo);
    loop.limit = limit;
    loop.step = step;

    return loop;
}

// スクリプト中のループ情報オブジェクト。
class TYLoopValue : public Object {
private:
    TYLoopStruct loop_; // foward	
public:
    explicit TYLoopValue(const TYLoopStruct& loop);
	
	
	

    std::string className() const override { return "TYLoopValue"; }
    static Ptr<TYLoopValue> loopValueWithStruct(const TYLoopStruct& loop);
    const TYLoopStruct& loopStruct() const { return loop_; }
    TYLoopStruct& mutableLoopStruct() { return loop_; }
    void encodeWithCoder(Coder& coder) const;
    bool decodeWithCoder(Coder& coder);
};
