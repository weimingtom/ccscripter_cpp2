// =============================================================================
//  ty/TYAutoModeController.cpp
//  移植元：source/TYAutoModeController.m
//
//  オートモード（自動送り）の待ち時間／待ち種別を設定するダイアログ。
//  原実装は nib（Automode.nib）で UI を作っていたが、移植後はコードで構築する。
// =============================================================================
#include "TYAutoModeController.h"

#include "Foundation.h"

namespace ty {

// 原 +(id)dialog（毎回新しいインスタンスを返す）
Ptr<TYAutoModeController> TYAutoModeController::dialog() {
    auto controller = make<TYAutoModeController>();
    controller->showWindow();
    return controller;
}

// 原 -init（nib ロード部分をコードでの UI 構築に置き換え）
TYAutoModeController::TYAutoModeController() {
    // Automode.nib 相当のレイアウトをコードで構築する
    TextSpeed = make<TextField>(Rect{Point{90.0, 180.0}, Size{60.0, 24.0}});
    WaitNum = make<TextField>(Rect{Point{90.0, 140.0}, Size{60.0, 24.0}});

    WaitType = make<TableView>(Rect{Point{20.0, 80.0}, Size{200.0, 48.0}});
    // 原実装は NSMatrix の 2 行（0:文字数待ち / 1:表示終了待ち）を単一選択していた
    WaitType->setDataSource(
        []() { return 2; },
        [](int column) {
            (void)column;
            return std::vector<std::string>{"文字数で待つ", "表示終了で待つ"};
        });
    WaitType->selectRow(0);
}

// 原 -runModalTextSpeed:waitValue:waitType:
int TYAutoModeController::runModalTextSpeed(int speed, int wait, TYAutoModeWaitType type) {
    if (TextSpeed) TextSpeed->setIntValue(speed);
    if (WaitNum) WaitNum->setIntValue(wait);
    if (WaitType) WaitType->selectRow(static_cast<int>(type));

    // 原: [ [ TextSpeed window ] orderFront:self ];
    showWindow();

    // 原: [[NSApplication sharedApplication] runModalForWindow:[TextSpeed window]]
    return Application::shared().runModalForWindow(window_);
}

// 原 -dealloc（nib のオブジェクト解放は Ptr に任せる）
TYAutoModeController::~TYAutoModeController() = default;

// 原 -textSpeed / -waitType / -waitNum
int TYAutoModeController::textSpeed() const { return TextSpeed ? TextSpeed->intValue() : 0; }

int TYAutoModeController::waitType() const {
    // 原: ([[WaitType selectedCell] tag] == 0) ? 文字数待ち : 表示終了待ち
    if (!WaitType) return TYNumOfCharsAutomodeWait;
    const int row = WaitType->selectedRow();
    return (row <= 0) ? TYNumOfCharsAutomodeWait : TYEndFromDispAutomodeWait;
}

int TYAutoModeController::waitNum() const { return WaitNum ? WaitNum->intValue() : 0; }

// 原 -dialogOk:
void TYAutoModeController::dialogOk(Object* sender) {
    closeWindow();
    stopModalWithCode(NSOKButton);
}

// 原 -dialogCancel:
void TYAutoModeController::dialogCancel(Object* sender) {
    closeWindow();
    stopModalWithCode(NSCancelButton);
}

// 原 -orderFront:self 相当。Automode ダイアログのウインドウを表示する。
bool TYAutoModeController::showWindow() {
    if (!window_) {
        window_ = make<Window>(Rect{Point{0.0, 0.0}, Size{240.0, 220.0}}, TitledWindowMask,
                               BackingStore::Buffered, false);
        window_->setTitle("オートモード");

        auto content = make<View>(Rect{Point{0.0, 0.0}, Size{240.0, 220.0}});
        if (TextSpeed) content->addSubview(TextSpeed);
        if (WaitNum) content->addSubview(WaitNum);
        if (WaitType) content->addSubview(WaitType);
        window_->setContentView(content);
    }
    window_->makeKeyAndOrderFront();
    Application::shared().addWindow(window_);
    return true;
}

// 原 -orderOut:self 相当
void TYAutoModeController::closeWindow() {
    if (window_) {
        window_->orderOut();
    }
}

}  // namespace ty
