// =============================================================================
//  ty/TYFullScreenWindow.h
//  移植元：source/TYFullScreenWindow.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYFULLSCREENWINDOW_H
#define TY_TYFULLSCREENWINDOW_H

#include "Foundation.h"
#include "TYFullScreenContentView.h"

namespace ty {

// フルスクリーン表示用のウインドウ。
// 原 -initWithContentRect:styleMask:backing:defer: は styleMask を無視して
// NSBorderlessWindowMask / defer:NO で super を初期化していた。同じ挙動を
// コンストラクタで再現する（styleMask 引数は受け取るが実装では使わない）。
class TYFullScreenWindow : public Window {
public:
    TYFullScreenWindow();
    explicit TYFullScreenWindow(Rect contentRect, unsigned int styleMask = BorderlessWindowMask,
                                BackingStore bufferingType = BackingStore::Buffered,
                                bool flag = false);

    std::string className() const override { return "TYFullScreenWindow"; }

    // Override NSWindow（基底 Window で virtual）
    bool canBecomeMainWindow() const override;
    bool canBecomeKeyWindow() const override;
    // 原 -flagsChanged:（.m のみで実装）
    void flagsChanged(Event* theEvent);

    void setLevelToFront();
    void setLevelToNormal();

protected:
    bool cmdModiferFLG = false;  // 原スペルミスをそのまま保持
};

}  // namespace ty

#endif  // TY_TYFULLSCREENWINDOW_H
