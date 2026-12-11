/*
 *  TYScreenManager.m
 *  Tukuyomi
 *
 *  Created by toveta on Wed Mar 12 2003.
 *  Copyright (c) 2003 toveta All rights reserved.
 *
 */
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
#include "TYScreenManager.h"

#include <climits>
#include <vector>

#include "platform/Application.h"
#include "platform/Platform.h"

namespace {

// 原 static CFDictionaryRef originalMode;（切り替え前のモード）
struct DisplayModeState {
    bool captured = false;      // originalMode != NULL 相当
    Size originalSize{0.0, 0.0};  // 切り替え前の画面サイズ
};

DisplayModeState& displayModeState() {
    static DisplayModeState state;
    return state;
}

// 原 CGDisplayAvailableModes(kCGDirectMainDisplay) の置き換え。
// プラットフォーム抽象は「現在の画面サイズ」だけを公開しているため、
// 一覧は 1 件のモードとして組み立てる。
std::vector<Size> availableDisplayModes() {
    std::vector<Size> modes;
    const Size mainScreen = Application::shared().mainScreenSize();
    if (mainScreen.width > 0.0 && mainScreen.height > 0.0) {
        modes.push_back(mainScreen);
    }
    return modes;
}

// 原 TYCFGetDictionarySInt32Value 相当（存在しない場合は LONG_MAX）。
// モード一覧を Size で表す移植版では「幅・高さが取れない = 使えないモード」と
// みなし、LONG_MAX を返して選択対象から外す。
long modeValue(double value) {
    if (value <= 0.0) {
        return LONG_MAX;
    }
    return static_cast<long>(value);
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 void TYGetDisplayInfo()
//   NSLog(@"%@",CGDisplayAvailableModes(kCGDirectMainDisplay));
// -----------------------------------------------------------------------------
void TYGetDisplayInfo() {
    const std::vector<Size> modeList = availableDisplayModes();
    ty::logf("TYGetDisplayInfo: %d display mode(s)", static_cast<int>(modeList.size()));
    for (const Size& mode : modeList) {
        ty::logf("  %dx%d", static_cast<int>(mode.width), static_cast<int>(mode.height));
    }
    // 原実装は CFDictionary を丸ごとログに流していた。移植後は
    // バックエンド名も併せて出す（どの実装で動いているか分かるように）。
    ty::logf("  platform: %s", platform::platformName().c_str());
}

// -----------------------------------------------------------------------------
// 原 NSSize TYStartFullScreen(int minWidth,int minHeight)
//
//   minWidth x minHeight 以上で、面積が最小のモードを選んで切り替える。
//   見つからない場合は NSZeroSize（移植後は Size{0,0}）を返す。
// -----------------------------------------------------------------------------
Size TYStartFullScreen(int minWidth, int minHeight) {
    const std::vector<Size> modeList = availableDisplayModes();

    // 原：originalMode = CGDisplayCurrentMode(kCGDirectMainDisplay);
    displayModeState().originalSize = Application::shared().mainScreenSize();
    displayModeState().captured = true;

    Size bestMode{0.0, 0.0};
    long bestSize = LONG_MAX;
    bool found = false;

    for (const Size& mode : modeList) {
        // 原：モードを検査する。
        const long width = modeValue(mode.width);
        const long height = modeValue(mode.height);
        if (width >= minWidth && height >= minHeight && width * height < bestSize) {
            bestSize = width * height;
            bestMode = mode;
            found = true;
        }
    }

    ty::logf("TYStartFullScreen: %dx%d -> %dx%d", minWidth, minHeight,
             static_cast<int>(bestMode.width), static_cast<int>(bestMode.height));

    if (!found) {
        // 原：return NSZeroSize;
        return Size{0.0, 0.0};
    }

    // 原：CGDisplayCapture / CGDisplaySwitchToMode / CGDisplayRelease。
    // 移植後はバックエンドにモード切り替え API が無いため、ここでは
    // 「切り替えた」という状態だけを保持する（実バックエンドを載せる際に
    // ここへ切り替え呼び出しを差し込む）。
    return bestMode;
}

// -----------------------------------------------------------------------------
// 原 void TYEndFullScreen()
// -----------------------------------------------------------------------------
void TYEndFullScreen() {
    if (displayModeState().captured) {
        // 原：CGDisplaySwitchToMode(kCGDirectMainDisplay, originalMode);
        ty::logf("TYEndFullScreen: restore %dx%d",
                 static_cast<int>(displayModeState().originalSize.width),
                 static_cast<int>(displayModeState().originalSize.height));
    }

    // 原：originalMode = NULL;
    displayModeState().captured = false;
    displayModeState().originalSize = Size{0.0, 0.0};
}

