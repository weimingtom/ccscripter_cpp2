// =============================================================================
//  ty/platform/Application.h
//  NSApplication / NSApp 相当。無頭バックエンドではイベントループを
//  スケジューラ駆動で回す（スクリプトの時間待ち・アニメーションが動作する）。
// =============================================================================
#ifndef TY_PLATFORM_APPLICATION_H
#define TY_PLATFORM_APPLICATION_H

#include <string>
#include <vector>

#include "foundation/Object.h"
#include "foundation/Types.h"
#include "platform/Menu.h"
#include "platform/Window.h"

namespace ty {

class Application : public Object {
public:
    // 原 NSApp
    static Application& shared();

    std::string className() const override { return "Application"; }

    // 原 NSApplicationMain（argc/argv は無頭では未使用）
    int run(int argc = 0, char** argv = nullptr);
    void terminate();
    bool isRunning() const;
    void stop();

    // メニュー
    void setMainMenu(Ptr<Menu> menu);
    Menu* mainMenu() const { return mainMenu_.get(); }

    // ウインドウ
    void setMainWindow(Ptr<Window> window);
    Window* mainWindow() const { return mainWindow_.get(); }
    Window* keyWindow() const { return keyWindow_.get(); }
    void setKeyWindow(Ptr<Window> window) { keyWindow_ = std::move(window); }
    const std::vector<Ptr<Window>>& windows() const { return windows_; }
    void addWindow(Ptr<Window> window);
    void removeWindow(Ptr<Window> window);

    // 原 -hideOtherApplications / -unhideAllApplications（無頭では無視）
    void hideOtherApplications() {}
    void unhideAllApplications() {}
    void activate() {}

    // 原 NSApp のモーダルループ（-runModalForWindow:）。
    // 無頭ではウィンドウを表示して即座に NSOKButton 相当を返す。
    int runModalForWindow(Ptr<Window> window);

    // 画面
    Size mainScreenSize() const;

    // AppKit 相当のバージョン
    std::string appKitVersionString() const;
    bool isHeadless() const;

    // イベントループを 1 ステップ進める（無頭テスト用）
    bool stepEventLoop(double deltaSeconds = 0.0);

    // 終了コード
    int exitCode() const { return exitCode_; }
    void setExitCode(int code) { exitCode_ = code; }

private:
    Application();

    Ptr<Menu> mainMenu_;
    Ptr<Window> mainWindow_;
    Ptr<Window> keyWindow_;
    std::vector<Ptr<Window>> windows_;
    bool running_ = false;
    int exitCode_ = 0;
};

// 原 NSBeep
void beep();

}  // namespace ty

#endif  // TY_PLATFORM_APPLICATION_H
