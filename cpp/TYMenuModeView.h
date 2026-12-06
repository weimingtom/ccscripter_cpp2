//
//  TYMenuModeView.h
//  Tukuyomi
//
//  Created by toveta on Thu Feb 06 2003.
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

#pragma once //TY_TYMENUMODEVIEW_H

#include "cocoa/Cocoa.h"

class TYMainController;
class TYControllButton;

class TYMenuModeView : public View {
protected:
    TYMainController* controller = nullptr;
    Color menuWindowColor;
    Dictionary btnDict;
    Array btnArray;
    Array actArray;
    TYControllButton* selectedButton = nullptr;
public:
    explicit TYMenuModeView(Rect aFrame);
    void setController(TYMainController* aObj, 
	                   const Array& bArray, 
					   const Array& aArray, 
					   Color aColor);

    void updatesTrackingRect();
    void removeAllTrackingRect();
    void setButtonArray(const Array& aArray);
    void setActionArray(const Array& aArray);
    void execButton(Object* sender);

    void endMode();

    void cancel_action(Object* sender);
    void select_action();
    void up_action();
    void down_action();







    void drawRect(Rect rect) override;
    bool acceptsFirstResponder() const override;
    void mouseDown(Event* theEvent) override;
    void mouseMoved(Event* theEvent) override;
    void rightMouseDown(Event* theEvent) override;
    void keyDown(Event* theEvent) override;
    void scrollWheel(Event* theEvent) override;
    void mouseEntered(Event* theEvent);
    void mouseExited(Event* theEvent);
    TYMenuModeView();
    std::string className() const override { return "TYMenuModeView"; }
};
