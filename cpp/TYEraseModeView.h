// =============================================================================
//  ty/TYEraseModeView.h
//  移植元：source/TYEraseModeView.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYERASEMODEVIEW_H
#define TY_TYERASEMODEVIEW_H

#include "Foundation.h"

namespace ty {

class TYMainController;

// テキストウインドウ消去モード（クリック／キー入力で終了するだけのビュー）。
class TYEraseModeView : public View {
public:
    TYEraseModeView();
    // 原 -initWithFrame:controller:
    explicit TYEraseModeView(Rect frame, TYMainController* aObj = nullptr);

    std::string className() const override { return "TYEraseModeView"; }

    void endMode();

    // ---- 原 .m で実装されている View のオーバーライド（元ヘッダには未宣言） ----
    void drawRect(Rect rect) override;
    bool acceptsFirstResponder() const override;
    void mouseDown(Event* theEvent) override;
    void keyDown(Event* theEvent) override;
    void rightMouseDown(Event* theEvent) override;
    void scrollWheel(Event* theEvent) override;

protected:
    // 原 id controller;（非所有）
    TYMainController* controller = nullptr;
};

}  // namespace ty

#endif  // TY_TYERASEMODEVIEW_H
