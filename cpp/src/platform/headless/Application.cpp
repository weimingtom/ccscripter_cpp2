// =============================================================================
//  src/platform/headless/Application.cpp
//  無頭バックエンドの Application（原 NSApplication / NSApp 相当）。
//
//  本来の Cocoa では NSApplicationMain() がイベントループを回し、
//  ウインドウを画面へ合成する。無頭では
//    1) Scheduler（原 NSTimer / performSelector:afterDelay:）を 1 ステップ進める
//    2) 可視ウインドウを自分の裏画面（Image）へ描き直す
//  を繰り返すだけのループになる。
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//  1. Redistributions of source code must retain the above copyright notice.
//  2. Redistributions in binary form must reproduce the above copyright notice.
//  THIS SOFTWARE IS PROVIDED ``AS IS'' WITHOUT ANY WARRANTY.
// =============================================================================
#include "platform/Application.h"

#include <utility>

#include "foundation/Scheduler.h"
#include "platform/Dialog.h"
#include "platform/Platform.h"

namespace ty {

namespace {

// 原 VSCREEN の既定画面サイズ（バックエンドが応答しない場合の保険）。
constexpr double kFallbackScreenWidth = 640.0;
constexpr double kFallbackScreenHeight = 480.0;

// 1 ステップの既定の時間刻み（約 60fps）。
constexpr double kDefaultFrameStep = 0.016;

}  // namespace

Application::Application() = default;

Application& Application::shared() {
    // 原 NSApp。関数ローカル static なので生成順序に依存しない。
    static Application instance;
    return instance;
}

int Application::run(int argc, char** argv) {
    // 無頭ではコマンドライン引数は使わない（原 NSApplicationMain の引数に相当）。
    (void)argc;
    (void)argv;

    // バックエンドが未設定なら無頭サービスを導入する。
    // 「未設定」を直接判定する手段が無いため、screenSize の有無で代用する
    // （Services の既定実装は screenSize を必ず埋めるので二重導入にはならない）。
    if (!platform::services().screenSize) {
        platform::installHeadlessServices();
    }

    exitCode_ = 0;
    running_ = true;

    // 原 [NSApp run]。スケジュールされた処理が尽きたら無頭実行は終了する
    // （テストやバッチ実行が永久に戻らないのを防ぐため）。
    int iterations = 0;
    while (running_) {
        stepEventLoop(kDefaultFrameStep);
        ++iterations;

        if (!running_) {
            break;  // stop() / terminate() が呼ばれた
        }
        if (iterations > 0 && !hasScheduledWork()) {
            // 最低 1 回は回したうえで、待ちが無ければ抜ける。
            break;
        }
    }

    running_ = false;
    return exitCode_;
}

void Application::terminate() {
    // 原 [NSApp terminate:]：終了コード 0 でループを抜ける。
    running_ = false;
    exitCode_ = 0;
}

bool Application::isRunning() const { return running_; }

void Application::stop() { running_ = false; }

void Application::setMainMenu(Ptr<Menu> menu) { mainMenu_ = std::move(menu); }

void Application::setMainWindow(Ptr<Window> window) {
    // 原 [NSApp setMainWindow:] はキーウインドウにもなる。
    mainWindow_ = window;
    keyWindow_ = window;
    if (window) {
        addWindow(window);
    }
}

void Application::addWindow(Ptr<Window> window) {
    if (!window) {
        return;
    }
    for (const Ptr<Window>& existing : windows_) {
        if (existing.get() == window.get()) {
            return;  // 既に登録済み（原 -addWindow: も重複登録しない）
        }
    }
    windows_.push_back(std::move(window));
}

void Application::removeWindow(Ptr<Window> window) {
    for (auto it = windows_.begin(); it != windows_.end(); ++it) {
        if (it->get() == window.get()) {
            windows_.erase(it);
            break;
        }
    }
    // main / key ウインドウが外れたら参照を落とす（原 -removeWindow 相当）。
    if (mainWindow_.get() == window.get()) {
        mainWindow_.reset();
    }
    if (keyWindow_.get() == window.get()) {
        keyWindow_.reset();
    }
}

Size Application::mainScreenSize() const {
    // 原 [[NSScreen mainScreen] frame].size
    if (platform::services().screenSize) {
        return platform::services().screenSize();
    }
    return Size{kFallbackScreenWidth, kFallbackScreenHeight};
}

std::string Application::appKitVersionString() const {
    // 原 NSStringFromRect 等と同じく、デバッグ用の読み替え文字列。
    return "AppKit 824 (headless)";
}

bool Application::isHeadless() const { return true; }

bool Application::stepEventLoop(double deltaSeconds) {
    // 1) 原 NSRunLoop：期限の来たタイマー／遅延実行を処理する。
    RunLoop::main().step(deltaSeconds);

    // 2) 可視ウインドウを裏画面へ描き直す（原 -[NSWindow displayIfNeeded]）。
    //    描画中に Application のウインドウ一覧が変わっても安全なように、
    //    添字アクセスでたどり、リストが縮んだら打ち切る。
    for (size_t i = 0; i < windows_.size(); ++i) {
        const Ptr<Window>& window = windows_[i];
        if (window && window->isVisible()) {
            window->display();
        }
    }

    return running_;
}

// -----------------------------------------------------------------------------
//  原 NSBeep()
// -----------------------------------------------------------------------------
void beep() {
    if (platform::services().beep) {
        platform::services().beep();
    }
}

// -----------------------------------------------------------------------------
//  原 -[NSApplication runModalForWindow:]
//  無頭バックエンドにはモーダルループが無いため、ウインドウを表示して
//  1 フレーム描画したのち閉じ、「OK」で終わったものとして扱う。
//  ダイアログの応答を固定したい場合は Dialog.h の
//  setAutoResponse / setAutoAlertResponse を使う。
// -----------------------------------------------------------------------------
int Application::runModalForWindow(Ptr<Window> window) {
    if (!window) {
        return NSCancelButton;
    }
    addWindow(window);
    window->makeKeyAndOrderFront();
    setKeyWindow(window);
    stepEventLoop(0.0);
    window->orderOut();
    return NSOKButton;
}

}  // namespace ty
