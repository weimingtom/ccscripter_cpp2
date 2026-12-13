//
//  TYPreferencePanelController.m
//  Tukuyomi
//
//  Created by toveta on Sat Jul 20 2002.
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

#include "TYPreferencePanelController.h"

#include <foundation/Foundation.h>
#include "TYEnviroment.h"

namespace {

// 原 static id sharedObject;（唯一のインスタンスを使い回す）
Ptr<TYPreferencePanelController>& sharedObject() {
    static Ptr<TYPreferencePanelController> instance;
    return instance;
}

}  // namespace

// 原 +(int)showDialog
int TYPreferencePanelController::showDialog() {
    if (!sharedObject()) {
        sharedObject() = make<TYPreferencePanelController>();
    }

    auto& controller = *sharedObject();
    controller.loadEnviroment();
    controller.showWindow();
    return Application::shared().runModalForWindow(controller.panel_);
}

// 原 -init（nib ロードをコードでの UI 構築に置き換え）
TYPreferencePanelController::TYPreferencePanelController() {
    panel_ = make<Window>(Rect{Point{0.0, 0.0}, Size{320.0, 260.0}}, TitledWindowMask,
                          BackingStore::Buffered, false);
    panel_->setTitle("環境設定");

    auto content = make<View>(Rect{Point{0.0, 0.0}, Size{320.0, 260.0}});

    scaleInFullScreen = make<Button>(Rect{Point{20.0, 220.0}, Size{280.0, 20.0}});
    scaleInFullScreen->setTitle("フルスクリーン時に画面を拡大する");
    scaleInFullScreen->setAction([this] { changeFullScreen(scaleInFullScreen.get()); });

    enableBold = make<Button>(Rect{Point{20.0, 196.0}, Size{280.0, 20.0}});
    enableBold->setTitle("太字フォントを使う");

    enableAutoReplay = make<Button>(Rect{Point{20.0, 172.0}, Size{280.0, 20.0}});
    enableAutoReplay->setTitle("しおりでボイスを自動再生する");

    enableMovie = make<Button>(Rect{Point{20.0, 148.0}, Size{280.0, 20.0}});
    enableMovie->setTitle("ムービーを再生する");

    hideOtherFullScreen = make<Button>(Rect{Point{20.0, 124.0}, Size{280.0, 20.0}});
    hideOtherFullScreen->setTitle("フルスクリーン時に他アプリを隠す");

    bufferPage = make<TextField>(Rect{Point{200.0, 88.0}, Size{60.0, 24.0}});
    bufferStepper = make<Stepper>(Rect{Point{264.0, 88.0}, Size{20.0, 24.0}});

    auto okButton = make<Button>(Rect{Point{156.0, 20.0}, Size{64.0, 24.0}});
    okButton->setTitle("OK");
    Ptr<Button> okButtonRef = okButton;
    okButton->setTarget([this, okButtonRef] { dialogOK(okButtonRef.get()); });

    auto cancelButton = make<Button>(Rect{Point{232.0, 20.0}, Size{64.0, 24.0}});
    cancelButton->setTitle("キャンセル");
    Ptr<Button> cancelButtonRef = cancelButton;
    cancelButton->setTarget([this, cancelButtonRef] { dialogCancel(cancelButtonRef.get()); });

    content->addSubview(scaleInFullScreen);
    content->addSubview(enableBold);
    content->addSubview(enableAutoReplay);
    content->addSubview(enableMovie);
    content->addSubview(hideOtherFullScreen);
    content->addSubview(bufferPage);
    content->addSubview(bufferStepper);
    content->addSubview(okButton);
    content->addSubview(cancelButton);

    panel_->setContentView(content);
}

TYPreferencePanelController::~TYPreferencePanelController() = default;

// 原 -loadEnviroment
void TYPreferencePanelController::loadEnviroment() {
    const auto onOff = [](bool value) { return value ? 1 : 0; };

    if (scaleInFullScreen) {
        scaleInFullScreen->setState(
            onOff(TYEnviroment::boolForKey(Value(TYDisplayResizeAtFullScreenEnviroment))));
    }
    if (enableBold) {
        enableBold->setState(onOff(TYEnviroment::boolForKey(Value(TYEnableBoldFontEnviroment))));
    }
    if (enableAutoReplay) {
        enableAutoReplay->setState(
            onOff(TYEnviroment::boolForKey(Value(TYLookbackVoiceReplayEnviroment))));
    }
    if (bufferPage) {
        bufferPage->setIntValue(
            TYEnviroment::objectForKey(Value(TYLookbackBufferPageEnviroment)).intValue());
    }
    if (bufferStepper) {
        bufferStepper->setIntValue(
            TYEnviroment::objectForKey(Value(TYLookbackBufferPageEnviroment)).intValue());
    }
    if (enableMovie) {
        enableMovie->setState(onOff(TYEnviroment::boolForKey(Value(TYEnablePlayMovieEnviroment))));
    }
    if (hideOtherFullScreen) {
        hideOtherFullScreen->setState(
            onOff(TYEnviroment::boolForKey(Value(TYHideOtherFullScreenEnviroment))));
        // 原: [ hideOtherFullScreen setEnabled:[ scaleInFullScreen state ] ]
        hideOtherFullScreen->setEnabled(scaleInFullScreen && scaleInFullScreen->state() != 0);
    }
}

// 原 -panel
Window* TYPreferencePanelController::panel() const { return panel_.get(); }

// 原 -dialogOK:
void TYPreferencePanelController::dialogOK(Object* sender) {
    (void)sender;
    closeWindow();

    TYEnviroment::setObject(
        Value(scaleInFullScreen && scaleInFullScreen->state() != 0),
        Value(TYDisplayResizeAtFullScreenEnviroment));
    TYEnviroment::setObject(Value(enableBold && enableBold->state() != 0),
                           Value(TYEnableBoldFontEnviroment));
    TYEnviroment::setObject(Value((enableAutoReplay && enableAutoReplay->state() != 0) ? 1 : 0),
                           Value(TYLookbackVoiceReplayEnviroment));
    TYEnviroment::setObject(Value(bufferPage ? bufferPage->intValue() : 0),
                           Value(TYLookbackBufferPageEnviroment));
    TYEnviroment::setObject(Value(enableMovie && enableMovie->state() != 0),
                           Value(TYEnablePlayMovieEnviroment));
    TYEnviroment::setObject(Value(hideOtherFullScreen && hideOtherFullScreen->state() != 0),
                           Value(TYHideOtherFullScreenEnviroment));

    stopModalWithCode(NSOKButton);
}

// 原 -dialogCancel:
void TYPreferencePanelController::dialogCancel(Object* sender) {
    (void)sender;
    closeWindow();
    stopModalWithCode(NSCancelButton);
}

// 原 -changeFullScreen:
void TYPreferencePanelController::changeFullScreen(Object* sender) {
    if (hideOtherFullScreen) {
        hideOtherFullScreen->setEnabled(sender ? sender->isCommandReceiver() : false);
        // 原実装は sender（NSButton）の state をそのまま使う
        if (sender) {
            if (auto* button = dynamic_cast<Button*>(sender)) {
                hideOtherFullScreen->setEnabled(button->state() != 0);
            }
        }
    }
}

// 原 -orderFront:self 相当
bool TYPreferencePanelController::showWindow() {
    if (!panel_) return false;
    panel_->makeKeyAndOrderFront();
    Application::shared().addWindow(panel_);
    return true;
}

// 原 -orderOut:self 相当
void TYPreferencePanelController::closeWindow() {
    if (panel_) {
        panel_->orderOut();
    }
}

