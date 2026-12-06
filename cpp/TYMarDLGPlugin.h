//
//  TYMarDLGPlugin.h
//  Tukuyomi
//
//  Created by toveta on Sun Aug 03 2003.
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

#pragma once //TY_TYMARDLGPLUGIN_H

#include <string>
#include <cocoa/Cocoa.h>
#include "TYExecutablePlugin.h"

class TYMarDLGPlugin : public Object, public TYPlugin {
protected:
    Ptr<TextField> FirstName;
    Ptr<TextField> KanaName;
    Ptr<TextField> NickName;
    Ptr<TextField> SecondName;
    
    bool loaded = false;
public:
    void dialogOK(Object* sender);
    void dialogCancel(Object* sender);



    bool showWindow();
    void closeWindow();
    TYMarDLGPlugin();
    ~TYMarDLGPlugin() override;
    std::string className() const override { return "TYMarDLGPlugin"; }
    void execPlugin(TYCCScripterProxy* ccsProxy, const std::string& aStr) override;
    std::string pluginName() const override { return "MarDLG"; }
};
