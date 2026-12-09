//
//  TYQuakeEffectGenerater.h
//  Tukuyomi
//
//  Created by toveta on Tue Dec 11 2001.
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

#pragma once //TY_TYQUAKEEFFECTGENERATER_H

#include <foundation/Foundation.h>
#include "TYEffectGenerater.h"


enum TYQuakeType {
    TYQuakeTypeHorizontal,
    TYQuakeTypeVertical
};

class TYQuakeEffectGenerater : public TYEffectGenerater {
protected:
    Ptr<Image> unionImage;
    int quakeType = TYQuakeTypeHorizontal;
    int quakeTimes = 0;
    int quakeSecond = 0;
    bool horizontal = false;
    Date startDate;
    int timeOfShake = 0;  // 振動一回（上下にゆれて戻る）あたりにかける時間
    int timeOfQuarter = 0;
public:
    TYQuakeEffectGenerater(Ptr<Image> image, int type, int times, int second);






    void drawEffect() override;
    ~TYQuakeEffectGenerater() override = default;
    std::string className() const override { return "TYQuakeEffectGenerater"; }
};

