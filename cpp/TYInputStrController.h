//
//  TYInputStrController.h
//  Tukuyomi
//
//  Created by toveta on Thu Jan 24 2002.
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


#pragma once //TY_TYINPUTSTRCONTROLLER_H

#include <cocoa/Cocoa.h>


class TYInputStrController : public Object {
protected:
    Ptr<Window> window;
    Ptr<TextField> caption;
    Ptr<TextField> input;
    Ptr<Button> okButton;

    std::string beforeString;
    int length = 0;
    bool notAscii = false; // 全角のみ受け付けるフラグ
public:
    void dialogOk(Object* sender);

    static Ptr<TYInputStrController> dialog();
    int runModalCaption(const std::string& aStr, int aInt, bool aBool);
    int runModalCaption(const std::string& aStr, const std::string& defStr, int aInt, bool aBool);
    std::string string() const;

// notification methods of NSTextField
    void textDidChange(Notification* aNotification);




    void dialogCancel(Object* sender);
    bool showWindow();
    void closeWindow();
    TYInputStrController();
    ~TYInputStrController() override;
    std::string className() const override { return "TYInputStrController"; }
};
