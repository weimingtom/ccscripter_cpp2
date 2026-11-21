// =============================================================================
//  ty/TYCCSProxy.cpp
//  移植元：source/TYCCSProxy.m
//
//  TYCCSProxy.m
//  Tukuyomi
//
//  Created by toveta on Sun Aug 03 2003.
//  Copyright (c) 2003 toveta All rights reserved.
// =============================================================================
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
// -----------------------------------------------------------------------------
//  移植メモ
//
//  * 原 +proxy は唯一のインスタンスを返す（所有はアプリ側）。移植後も同じで、
//    プロセス終了まで生かすため関数内 static ポインタで保持する。
//  * 原 -mainWindow は [[TYMainController controller] mainWindow] を返していた。
//    移植後は TYMainController（他担当）に依存しないよう、
//    Application::shared().mainWindow() を返す（ヘッダのコメントどおり）。
//  * 原 -setRetunCode:string: は値を保持したあと
//    [[TYScriptEngine sharedEngine] performSelector:@selector(runScript)
//                                        withObject:nil afterDelay:0]
//    でスクリプトの実行を再開させていた。移植後は performLater(this, 0.0, ...)。
//    エンジン未生成（プラグイン単体テストなど）でも落ちないよう null を許す。
//  * 原スペルミス（setRetunCode）はヘッダどおりそのまま残す。
// -----------------------------------------------------------------------------
#include "TYCCSProxy.h"

#include <string>

#include "TYScriptEngine.h"
#include "foundation/Scheduler.h"
#include "platform/Application.h"
#include "platform/Window.h"

namespace ty {

// 原 +(id)proxy
TYCCSProxy* TYCCSProxy::proxy() {
    static TYCCSProxy* proxy = nullptr;

    if (!proxy) {
        proxy = new TYCCSProxy();
    }

    return proxy;
}

// 原 -(NSWindow*)mainWindow
Window* TYCCSProxy::mainWindow() {
    return Application::shared().mainWindow();
}

// 原 -(void)setRetunCode:(int)aInt string:(NSString*)aStr
void TYCCSProxy::setRetunCode(int aInt, const std::string& aStr) {
    returnCode_ = aInt;
    returnString_ = aStr;

    // 原: [[TYScriptEngine sharedEngine] performSelector:@selector(runScript)
    //                                         withObject:nil afterDelay:0];
    if (TYScriptEngine* engine = TYScriptEngine::sharedEngine()) {
        performLater(engine, 0.0, [engine] { engine->runScript(); });
    }
}

// 原 -(int)returnCode
int TYCCSProxy::returnCode() const { return returnCode_; }

// 原 -(NSString*)returnString
std::string TYCCSProxy::returnString() const { return returnString_; }

}  // namespace ty
