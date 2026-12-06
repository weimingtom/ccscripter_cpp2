//
//  TYExtraButtonManager.h
//  Tukuyomi
//
//  Created by toveta on Tue Jun 18 2002.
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

#pragma once //TY_TYEXTRABUTTONMANAGER_H

#include <string>
#include <cocoa/Cocoa.h>
#include "TYButtonManager.h"
#include "TYRespondRectManager.h"

class TYCellImage;


class TYExtraButtonManager : public TYRespondRectManager {
protected:
    Ptr<Image> sourceImage_;
    std::string noSelectAction;
    bool isOverlayButton = false;  // 画像ボタン含有フラグ
    bool isSpriteButton = false;   // スプライトボタン含有フラグ
    bool isCustomSel = false;      // カスタム選択肢モードフラグ
public:
    TYExtraButtonManager(TYStageManager* manager, Ptr<Image> sImage);
    void addButton(const Value& no, const Value& x, const Value& y, const Value& width, const Value& height, const Value& selx, const Value& sely);
    void addSpriteButton(const Value& no, const Value& sNo, const std::string& aString);
    void addCselButton(const Value& no, const Value& sNo, Ptr<TYCellImage> image, Point aPoint);
    void setNoSelectAction(const std::string& aStr);

    void initialButtonImage() override;  // override
    bool changeSelection(int index) override;  // override

    Ptr<Image> sourceImage() const { return sourceImage_; }








    ~TYExtraButtonManager() override = default;
    std::string className() const override { return "TYExtraButtonManager"; }
    int selectedButtonID() override;
    void clear() override;

};

class TYSpriteButton : public Object {
protected:
    Value idno;
    Value spriteNo_;
    std::string appendAction;
public:
    TYSpriteButton(const Value& no, const Value& sNo, const std::string& string);
    Value idNo() const { return idno; }
    int spriteNo() const { return spriteNo_.intValue(); }
    std::string appendString() const { return appendAction; }




    ~TYSpriteButton() override = default;
    std::string className() const override { return "TYSpriteButton"; }
};

class TYCselButton : public Object {
protected:
    Value idno;
    int selNo = 0;
    Ptr<TYCellImage> strImage;
    Point drawPoint;
public:
    TYCselButton(const Value& no, int sNo, Ptr<TYCellImage> image, Point aPoint);
    void drawWithSelect(bool aBool);
    Value idNo() const { return idno; }
    int cselNo() const { return selNo; }



    ~TYCselButton() override = default;
    std::string className() const override { return "TYCselButton"; }
};
