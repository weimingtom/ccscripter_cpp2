//
//  TYPatternCrossFadeGenerater.h
//  Tukuyomi
//
//  Created by toveta on Mon Nov 04 2002.
//  Copyright (c) 2002 toveta All rights reserved.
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
#pragma once //TY_TYPATTERNCROSSFADEGENERATER_H

#include <cocoa/Cocoa.h>
#include "TYEffectGenerater.h"

class TYEffectPatternMap;
class TYPatternCrossFadeGenerater : public TYEffectGenerater {
protected:
    Ptr<Bitmap> beforeBitmap;
    Ptr<Bitmap> afterBitmap;
    const unsigned char* nowBitmapptr = nullptr;
    Date startDate;
    double phaseInterval = 0.0;
    int time = 0;
    Ptr<TYEffectPatternMap> patternMap;
    const unsigned char* patternptr = nullptr;
    int patternWide = 0;
    int patternHigh = 0;
public:
    TYPatternCrossFadeGenerater(Ptr<Image> beforeImage, Ptr<Image> afterImage, TYEffectDefinitionValue* effect);

// private method
    void drawEffect() override;





    ~TYPatternCrossFadeGenerater() override = default;
    std::string className() const override { return "TYPatternCrossFadeGenerater"; }
    bool isValid() const { return patternptr != nullptr; }
};
