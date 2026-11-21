// =============================================================================
//  ty/TYLookbackView.h
//  移植元：source/TYLookbackView.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYLOOKBACKVIEW_H
#define TY_TYLOOKBACKVIEW_H

#include <vector>

#include "Foundation.h"

namespace ty {

class TYLookbackLayer;
class TYControllButton;
class TYCellImage;
class TYMainController;

// 回想（lookback）画面。原 NSView 派生。
class TYLookbackView : public View {
public:
    // 原 -initWithFrame:controller:attributes:layout:buffer:ubutton:dbutton:
    TYLookbackView(Rect aFrame, TYMainController* aObj, const Dictionary& aDict,
                   const Dictionary& layoutDic,
                   const std::vector<Ptr<TYLookbackLayer>>& aArray, Ptr<TYCellImage> uImage,
                   Ptr<TYCellImage> dImage);
    ~TYLookbackView() override = default;

    std::string className() const override { return "TYLookbackView"; }

    void setPageIndex(int aInt);

    void updatesTrackingRect();
    // 原 .m 内の private メソッド（endMode から呼ばれる）
    void removeAllTrackingRect();

    void endMode();

    void up_action();
    void down_action();
    void cancel_action(Object* sender);

    void execButton(Object* sender);

    // delegate methods（原コードでは endMode / 描画を manager へ委譲する）
    void drawTextWindow();
    void drawAttStr(const AttributedString& str, int col, int row);

    // View の override
    void drawRect(Rect rect) override;
    bool isOpaque() const override { return true; }
    bool acceptsFirstResponder() const override { return true; }
    void mouseDown(Event* event) override;
    void mouseMoved(Event* event) override;
    void rightMouseDown(Event* event) override;
    void keyDown(Event* event) override;
    void scrollWheel(Event* event) override;

    // 原 -mouseEntered: / -mouseExited:（トラッキング矩形のイベント）。
    //   View には対応する仮想関数が無いため、移植後は独自メソッドとして残し
    //   mouseMoved() から呼び出す。
    void mouseEntered(Event* event);
    void mouseExited(Event* event);

protected:
    std::vector<Ptr<TYLookbackLayer>> lookbackArray;  // 原 NSArray *lookbackArray
    int index = 0;
    Dictionary attDict;  // 原 NSDictionary *attDict
    TYMainController* controller = nullptr;  // 原 id controller
    Ptr<Image> drawBuffer;
    Ptr<TYControllButton> button[2] = {nullptr, nullptr};
    int rectTag[2] = {0, 0};  // 原 NSTrackingRectTag rectTag[2]
    Rect btnRect[2];
};

}  // namespace ty

#endif  // TY_TYLOOKBACKVIEW_H
