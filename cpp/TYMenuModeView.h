// =============================================================================
//  ty/TYMenuModeView.h
//  移植元：source/TYMenuModeView.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  右クリックメニュー／セーブロードメニュー／Yes-No メニューの基底ビュー。
//  原実装は NSTrackingRect でボタンのホバーを検出していた。無頭 View には
//  トラッキングレクトリがないため、updatesTrackingRect()/removeAllTrackingRect()
//  はボタン矩形の表（btnDict）を更新するだけの処理になり、ホバー判定は
//  mouseMoved() から行う（詳細は .cpp を参照）。
// =============================================================================
#ifndef TY_TYMENUMODEVIEW_H
#define TY_TYMENUMODEVIEW_H

#include "Foundation.h"

namespace ty {

class TYMainController;
class TYControllButton;

class TYMenuModeView : public View {
public:
    TYMenuModeView();
    explicit TYMenuModeView(Rect aFrame);

    std::string className() const override { return "TYMenuModeView"; }

    // 原 -setController:buttonArray:actionArray:bgColor:
    // controller は TYMainController（ty_systemcall: / exitSystemModeResumeStatus: を呼ぶ）。
    void setController(TYMainController* aObj, const Array& bArray, const Array& aArray, Color aColor);

    void updatesTrackingRect();
    void removeAllTrackingRect();
    void setButtonArray(const Array& aArray);
    void setActionArray(const Array& aArray);
    void execButton(Object* sender);

    void endMode();

    // 原 -cancel_action: / -select_action / -up_action / -down_action
    // （TYController と同じ形だが、move_mouse / other_action は実装しないため
    //   TYController は継承しない）
    void cancel_action(Object* sender);
    void select_action();
    void up_action();
    void down_action();

    // ---- 原 .m で実装されている View のオーバーライド（元ヘッダには未宣言） ----
    void drawRect(Rect rect) override;
    bool acceptsFirstResponder() const override;
    void mouseDown(Event* theEvent) override;
    void mouseMoved(Event* theEvent) override;
    void rightMouseDown(Event* theEvent) override;
    void keyDown(Event* theEvent) override;
    void scrollWheel(Event* theEvent) override;
    // 原 -mouseEntered: / -mouseExited:（無頭 View にトラッキングレクトリが無いため
    // 基底クラスの仮想関数ではない。.cpp は mouseMoved から呼ぶ）
    void mouseEntered(Event* theEvent);
    void mouseExited(Event* theEvent);

protected:
    // 原 id controller;（非所有）
    TYMainController* controller = nullptr;
    Color menuWindowColor;
    // 原 NSMutableDictionary *btnDict;（キーは追跡番号の文字列、値は Object*）
    Dictionary btnDict;
    // 原 NSMutableArray *btnArray; / *actArray;
    // 要素は TYControllButton*（Value::fromObject で格納。所有は View の subviews）
    Array btnArray;
    Array actArray;
    // 原 id selectedButton;（非所有。所有は subviews）
    TYControllButton* selectedButton = nullptr;
};

}  // namespace ty

#endif  // TY_TYMENUMODEVIEW_H
