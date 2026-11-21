// =============================================================================
//  ty/TYFullScreenWindow.cpp
//  移植元：source/TYFullScreenWindow.m
//
//  フルスクリーン表示用のウインドウ。原実装は styleMask を無視して
//  NSBorderlessWindowMask / defer:NO で初期化し、Command キーの押下で
//  ウインドウレベルを切り替えていた。
// =============================================================================
#include "TYFullScreenWindow.h"

#include "Foundation.h"

namespace ty {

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

}  // namespace ty
