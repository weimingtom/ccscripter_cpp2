//
//  TYLookbackView.h
//  Tukuyomi
//
//  Created by toveta on Thu Mar 06 2003.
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

#pragma once //TY_TYLOOKBACKVIEW_H

#include <vector>
#include <cocoa/Cocoa.h>

class TYLookbackLayer;
class TYControllButton;
class TYCellImage;
class TYMainController; //originally no

class TYLookbackView : public View {
protected:
    std::vector<Ptr<TYLookbackLayer>> lookbackArray;
    int index = 0;
    //NSColor *menuWindowColor;
    Dictionary attDict;
    TYMainController* controller = nullptr;
    Ptr<Image> drawBuffer;
    Ptr<TYControllButton> button[2] = {nullptr, nullptr};
    int rectTag[2] = {0, 0};
    Rect btnRect[2];
public:
    TYLookbackView(Rect aFrame, 
	               TYMainController* aObj, 
	               const Dictionary& aDict,
                   const Dictionary& layoutDic,
                   const std::vector<Ptr<TYLookbackLayer>>& aArray, 
				   Ptr<TYCellImage> uImage,
                   Ptr<TYCellImage> dImage);

    void setPageIndex(int aInt);

    void updatesTrackingRect();

    void endMode();


    void up_action();
    void down_action();
    void cancel_action(Object* sender);

    void execButton(Object* sender);


    void removeAllTrackingRect();
    void drawTextWindow();
    void drawAttStr(const AttributedString& str, int col, int row);
    void drawRect(Rect rect) override;
    bool isOpaque() const override { return true; }
    bool acceptsFirstResponder() const override { return true; }
    void mouseDown(Event* event) override;
    void mouseMoved(Event* event) override;
    void rightMouseDown(Event* event) override;
    void keyDown(Event* event) override;
    void scrollWheel(Event* event) override;
    void mouseEntered(Event* event);
    void mouseExited(Event* event);
    ~TYLookbackView() override = default;
    std::string className() const override { return "TYLookbackView"; }
};
