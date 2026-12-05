//
//  TYAudioPathController.h
//  Tukuyomi
//
//  Created by toveta on Sat Jan 19 2002.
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

#pragma once //TY_TYAUDIOPATHCONTROLLER_H

#include <string>
#include <cocoa/Cocoa.h>

class TYMainController;

class TYAudioPathController : public Object {
protected:
    Ptr<Window> window;
    Ptr<TextField> directory;
    Ptr<TextField> filename;
    TYMainController* delegate = nullptr;
    Ptr<TextField> errorField;

    std::string defaultPath;
    std::string initPath;
public:
    void dialogOk(Object* sender);
    void dialogCancel(Object* sender);
    void restoreDefault(Object* sender);
    void selectDirectory(Object* sender);

    void openWithPath(const std::string& aPath, const std::string& defPath);

// delegate implementation
    void setDelegate(TYMainController* aObject);
    void changeAudioPath(const std::string& aPath);

    bool showWindow();
    void closeWindow();
    TYAudioPathController();
    ~TYAudioPathController() override;
    std::string className() const override { return "TYAudioPathController"; }
};
