//
//  TYFullScreenWindow.m
//  Tukuyomi
//
//  Created by toveta on Fri Feb 15 2002.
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

#include "TYFullScreenWindow.h"

#include <foundation/Foundation.h>

// 原 -initWithContentRect:styleMask:backing:defer:
//   styleMask は無視し、ボーダーレス・defer:NO で初期化する。
TYFullScreenWindow::TYFullScreenWindow()
    : Window(zeroRect(), BorderlessWindowMask, BackingStore::Buffered, false) {}

TYFullScreenWindow::TYFullScreenWindow(Rect contentRect, unsigned int styleMask,
                                       BackingStore bufferingType, bool flag)
    : Window(contentRect, BorderlessWindowMask, bufferingType, false) {
    // 原実装は引数の styleMask / flag を使わない（意図的に無視）。
    (void)styleMask;
    (void)flag;
}

// 原 -canBecomeMainWindow / -canBecomeKeyWindow
bool TYFullScreenWindow::canBecomeMainWindow() const { return true; }

bool TYFullScreenWindow::canBecomeKeyWindow() const { return true; }

// 原 -flagsChanged:
//   Command キーが押されていれば通常レベルへ、離されていれば前面レベルへ。
//   その後、次レスポンダにもイベントを渡す。
void TYFullScreenWindow::flagsChanged(Event* theEvent) {
    if (!theEvent) return;

    if (theEvent->modifierFlags() & CommandKeyMask) {
        setLevelToNormal();
    } else {
        setLevelToFront();
    }

    // 原: [ [ self nextResponder ] flagsChanged:theEvent ];
    if (View* responder = contentView() ? contentView()->nextResponder() : nullptr) {
        responder->flagsChanged(theEvent);
    }
}

// 原 -setLevelToFront / -setLevelToNormal
void TYFullScreenWindow::setLevelToFront() { setLevel(WindowLevel::ScreenSaver); }

void TYFullScreenWindow::setLevelToNormal() { setLevel(WindowLevel::Normal); }
