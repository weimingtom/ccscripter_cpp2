//
//  TYAutoModeController.h
//  Tukuyomi
//
//  Created by toveta on Mon May 27 2002.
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

#pragma once //TY_TYAUTOMODECONTROLLER_H

#include <cocoa/Cocoa.h>


enum TYAutoModeWaitType {
    TYNumOfCharsAutomodeWait,
    TYEndFromDispAutomodeWait,
};

class TYAutoModeController : public Object {
protected:
    Ptr<TextField> TextSpeed;
    Ptr<TextField> WaitNum;
    Ptr<TableView> WaitType;
public:
    void dialogOk(Object* sender);
    void dialogCancel(Object* sender);

    static Ptr<TYAutoModeController> dialog();
    int runModalTextSpeed(int speed, 
	                      int wait, 
						  TYAutoModeWaitType type);

    int textSpeed() const;
    int waitType() const;
    int waitNum() const;

    bool showWindow();
    void closeWindow();
    TYAutoModeController();
    ~TYAutoModeController() override;
    std::string className() const override { return "TYAutoModeController"; }
protected:
    Ptr<Window> window_;
};
