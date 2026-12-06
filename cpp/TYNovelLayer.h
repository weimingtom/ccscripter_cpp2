//
//  TYNovelLayer.h
//  Tukuyomi
//
//  Created by toveta on Mon Dec 31 2001.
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

#pragma once //TY_TYNOVELLAYER_H

#include <string>
#include <vector>
#include <cocoa/Cocoa.h>

class TYLookbackLayer;

class TYNovelLayer : public Image {
protected:
    Object* delegate = nullptr;
//FIXME:	 // このイメージにメッセージが転送される。
    std::vector<Ptr<AttributedString>> textArray;
    Ptr<AttributedString> tempString;
    bool needRefresh = false;
    bool isDrawTextWindow = false;
    int nowColumn = 0, nowRow = 0;
    Array voiceArray_; // encoding from version 2
public:
    // Making and Settings
    TYNovelLayer();
    void setManager(Object* manager);

    void pushAttributedString(Ptr<AttributedString> str);
    void pushNewLine();
    Ptr<TYLookbackLayer> lookbackObject();
    Array stringArray() const;
    Array voiceArray() const { return voiceArray_; }

    std::string getText() const;

    void drawImage();









    void recache();
    void encodeWithCoder(Coder& coder) const;
    bool decodeWithCoder(Coder& coder);
    ~TYNovelLayer() override = default;
    std::string className() const override { return "TYNovelLayer"; }
};

extern const std::string TYPathVoiceLookbackData;
extern const std::string TYPointVoiceLookbackData;

