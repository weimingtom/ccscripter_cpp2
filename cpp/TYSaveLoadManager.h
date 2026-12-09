//
//  TYSaveLoadManager.h
//  Tukuyomi
//
//  Created by toveta on Sun Mar 02 2003.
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

#pragma once //TY_TYSAVELOADMANAGER_H

#include "foundation/Foundation.h>


class TYSaveLoadManager : public Object {
protected:
    Array bookmarkArray;
    Array existsArray_;
    Array names_;
    int dataNum = 0;
    bool loaded = false;
public:
    void setNames(const Array& aArray);
    Array names() const;
    void setNumber(int number);
    int number() const;
    void resetDateWithNumber(int number);
    void dataLoad();  // カレントディレクトリを走査してファイルをロードする
    Array dateStrings(bool isLoad);
    Array existsArray() const;















    TYSaveLoadManager();
    ~TYSaveLoadManager() override;
    std::string className() const override { return "TYSaveLoadManager"; }
};

// 原 NSString* const
extern const std::string TYDataSaveNotification;
extern const std::string TYSaveNumberKey;
extern const std::string TYSaveDateStringKey;

