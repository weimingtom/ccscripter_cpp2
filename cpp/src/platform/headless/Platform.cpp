// =============================================================================
//  src/platform/headless/Platform.cpp
//  無頭（headless）バックエンドのプラットフォームサービス実装。
//
//  原実装では AppKit（NSApplication / NSScreen / NSBeep / NSCursor / NSBundle）
//  が担当していた環境依存処理を、テスト可能な関数の束へ置き換える。
//  参照：source/TYVisualNovelView.m（画面サイズ・カーソル）
//        source/TYFullScreenWindow.m（ウインドウレベル）
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//  1. Redistributions of source code must retain the above copyright notice.
//  2. Redistributions in binary form must reproduce the above copyright notice.
//  THIS SOFTWARE IS PROVIDED ``AS IS'' WITHOUT ANY WARRANTY.
// =============================================================================
#include "platform/Platform.h"

#include <atomic>
#include <string>

#include "foundation/FileManager.h"
#include "foundation/Log.h"
#include "platform/Application.h"

namespace ty {

namespace {

// カーソル非表示状態（プロセス全体で 1 個）。
// 原 NSCursor はグローバル状態を持つので同じ粒度に合わせる。
std::atomic<bool> gCursorHidden{false};

}  // namespace

namespace platform {

namespace {

// 原 VSCREEN の既定値（NScripter の標準画面サイズ）。
constexpr double kDefaultScreenWidth = 640.0;
constexpr double kDefaultScreenHeight = 480.0;

// 原 NSAppKitVersionNumber10_2 相当。10.2.8 の実値 824 を固定で返す。
constexpr double kAppKitVersionNumber = 824.0;

// カーソル非表示状態（プロセス全体で 1 個）。
// 原 NSCursor はグローバル状態を持つので同じ粒度に合わせる。
// （宣言は ty 直下の無名名前空間。Cursor と platform の双方から見えるようにする）

// 無頭サービスの既定実装を Services へ流し込む。
// 既定値と installHeadlessServices() の内容を一致させることで、
// services() を先に触った場合でも未設定の std::function を呼ばない。
void fillHeadlessServices(Services& services) {
    // 原 [[NSScreen mainScreen] frame].size（VSCREEN 既定 640x480）
    services.screenSize = []() { return Size{kDefaultScreenWidth, kDefaultScreenHeight}; };
    // 原 NSBeep()：無頭では音を出さない（ログも出さない）
    services.beep = []() {};
    // 原 [NSCursor hide] / [NSCursor unhide]：描画先が無いので何もしない
    services.setCursorHidden = [](bool /*hidden*/) {};
    // 原 [NSApp terminate:]：Application 側のフラグを落として run() を終わらせる
    services.terminate = []() { Application::shared().terminate(); };
    // 原 [[NSWorkspace sharedWorkspace] openURL:]：外部プロセスは起動しない
    services.openUrl = [](const std::string& /*url*/) {};
    // 原 -[NSPasteboard setString:forType:]：貼り付け先が無いので何もしない
    services.setClipboard = [](const std::string& /*text*/) {};
}

// 唯一のサービス束。関数ローカル static で初期化順序の問題を避ける。
Services& globalServices() {
    static Services instance = []() {
        Services services;
        fillHeadlessServices(services);
        return services;
    }();
    return instance;
}

}  // namespace

Services& services() { return globalServices(); }

void installHeadlessServices() {
    // 既に実 GUI バックエンドが入っていても、無頭実装で上書きする。
    // （無頭バックエンドは「上書きされたら無頭」という前提で動く）
    fillHeadlessServices(services());
}

std::string applicationName() { return "CCScripter"; }

std::string applicationVersion() { return "2.5.0"; }

std::string platformName() { return "headless"; }

bool isHeadless() { return true; }

double appKitVersionNumber() { return kAppKitVersionNumber; }

bool isAppKitVersionAtLeast(double version) {
    // 固定値との比較のみ。浮動小数の誤差を考慮して許容差を入れる。
    return appKitVersionNumber() + 1e-9 >= version;
}

std::string mainBundlePath() {
    // 原 [[NSBundle mainBundle] bundlePath]：実行ファイルのあるディレクトリ
    return file::applicationDirectory();
}

std::string pathForResource(const std::string& name, const std::string& extension) {
    // 原 -[NSBundle pathForResource:ofType:]
    return file::pathForResource(name, extension);
}

bool loadNibNamed(const std::string& name, Object* owner) {
    // 無頭では nib を読まない。呼び出し側はコードで UI モデルを構築する。
    // 大量に呼ばれても 1 回だけ記録する（ログの氾濫を防ぐ）。
    (void)owner;
    static bool logged = false;
    if (!logged) {
        logged = true;
        log("headless: loadNibNamed(\"" + name + "\") は未対応。UI はコードで構築する。",
            LogLevel::Debug);
    }
    return false;
}

}  // namespace platform

// -----------------------------------------------------------------------------
//  原 NSCursor
// -----------------------------------------------------------------------------
void Cursor::setHidden(bool hidden) {
    gCursorHidden.store(hidden);
    // バックエンドが実カーソルを持つ場合のみ転送する（無頭では no-op）。
    if (platform::services().setCursorHidden) {
        platform::services().setCursorHidden(hidden);
    }
}

void Cursor::setHiddenUntilMouseMoves(bool hidden) {
    // 無頭ではマウス移動イベントが無いため、即時非表示と同じ扱いにする。
    setHidden(hidden);
}

bool Cursor::isHidden() { return gCursorHidden.load(); }

}  // namespace ty
