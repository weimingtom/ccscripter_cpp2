//
//  TYButtonManager.h
//  Tukuyomi
//
//  Created by toveta on Thu Oct 11 2001.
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

#pragma once //TY_TYBUTTONMANAGER_H

#include <string>
#include <vector>
#include <cocoa/Cocoa.h>


class TYStageManager;
class TYButton; //TYButtonManager originally below TYButton
class TYButtonManager : public Object {
protected:
    TYStageManager* stageManager = nullptr;
    Ptr<Image> sourceImage_;
    std::vector<Ptr<TYButton>> btnArray;
    Ptr<Image> drawBuffer;
    int beforeSelection = 0;//FIXME:???, =TYButtonUnInitialize;
    Data rectMap_;
public:
    explicit TYButtonManager(Ptr<Image> srcImage);
    Ptr<Image> image() const { return sourceImage_; }
    void addButton(const Value& no, const Value& x, const Value& y, const Value& width, const Value& height, const Value& selx, const Value& sely);
//-(void)addButtonWithCellImage:(TYCellImage*)cellImage atPoint:(NSPoint)point;

//-(void)addButtonOfSprite:(TYNScrSprite*)sprite;
// -(void)clearButtons;
//-(NSArray*)effectiveRectangles;
    Data rectMap() const { return rectMap_; }
    int selectedButtonID();
    int incToIndex();  // 上キーを押した結果のインデックス
    int decToIndex();  // 下キーを押した結果のインデックス
    void initialButtonImage();
    void drawWithSelection(int status);

    std::string description() const override;




    ~TYButtonManager() override = default;
    std::string className() const override { return "TYButtonManager"; }	
};


enum {
 TYButtonUnInitialize=-1,
 TYButtonNoSelected=0,
};

class TYButton : public Object {
protected:
    Value idno;
    Ptr<Image> unselectedImage;
    Ptr<Image> selectedImage;
    Rect drawRect;
public:
    TYButton(const Value& no, Ptr<Image> unselImage, Ptr<Image> selImage, Rect aRect);
    void drawWithSelect(bool aBool);
    Rect boundingRect() const { return drawRect; }
    Value idNo() const { return idno; }
    std::string description() const override;
    bool isOverlay() const { return false; }


    TYButton(const Value& no, Ptr<Image> selImage, Rect aRect);
    ~TYButton() override = default;
    std::string className() const override { return "TYButton"; }
};
