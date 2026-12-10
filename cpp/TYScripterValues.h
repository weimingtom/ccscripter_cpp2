//
//  TYScripterValues.h
//  Tukuyomi
//
//  Created by toveta on Mon Jun 11 2001.
//  Copyright (c) 2001 toveta. All rights reserved.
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

#pragma once //TY_TYSCRIPTERVALUES_H

#include <foundation/Foundation.h>
#include "TYSaveDataCoding.h"

inline constexpr int NUM_OF_VALUES = 10000;

// ユーザー定義変数を格納するオブジェクトです。
class TYScripterValues : public Object, public TYSaveDataCoding {
private:
    int values_[NUM_OF_VALUES] = {0,};
    std::vector<std::string> strValues_;
    Dictionary arrayValues_;
    Dictionary limitDict_;
public:

    static Ptr<TYScripterValues> ScripterValues();

    static void setMinGlobalNo(int aInt);

    Ptr<TYScripterValues> initScripterValues();
    Value getStringValue(Value idno);
    Value getIntValue(Value idno);
    void setStringValue(Value idno, const std::string& setString);
    void setIntValue(Value idno, Value setNumber);
    void setArrayLine(Value idno, Array aArray);
    void setIntLimitID(Value idno, Value aLow, Value aHigh);

    void defineArrayValue(Array aArray);

    bool loadGlobalValues(const std::string& path);
    bool saveGlobalValues(const std::string& path);
    void margeGlobalValues(TYScripterValues* margeValues);
    void resetGame();









    static int minGlobalNo();
    Value encodeWithSaveData() const override;
    void decodeWithSaveData(Object* object) override;
    TYScripterValues();
    ~TYScripterValues() override = default;
    std::string className() const override { return "TYScripterValues"; }
};

