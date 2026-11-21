// =============================================================================
//  src/TYScreenManager.cpp
//  移植元：source/TYScreenManager.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  原実装は Carbon の CGDisplay API（CGDisplayAvailableModes /
//  CGDisplaySwitchToMode）で画面モードを切り替えていた。移植後は
//  platform 抽象（Application::mainScreenSize）に委譲し、
//   ・「minWidth x minHeight 以上で最小のモードを選ぶ」という選択規則
//   ・「切り替え前のモードを覚えておき、TYEndFullScreen で戻す」という状態管理
//  はそのまま保持する。
//
//  既知の差異（docs/STATUS.md に記載）：
//    移植後のプラットフォーム抽象は画面モードの列挙／切り替え API を持たないため、
//    候補モードの一覧は「メインスクリーンの現在サイズ 1 件」として扱い、
//    切り替えはログ出力のみ（実バックエンドが現れたら services() に
//    display 用のフックを足してここから呼ぶ）。
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//  1. Redistributions of source code must retain the above copyright notice.
//  2. Redistributions in binary form must reproduce the above copyright notice.
//  THIS SOFTWARE IS PROVIDED ``AS IS'' WITHOUT ANY WARRANTY.
// =============================================================================
#include "TYScreenManager.h"

#include <climits>
#include <vector>

#include "platform/Application.h"
#include "platform/Platform.h"

namespace ty {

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

}  // namespace ty
