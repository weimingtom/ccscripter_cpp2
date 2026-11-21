// =============================================================================
//  ty/TYYesNoMenuView.h
//  移植元：source/TYYesNoMenuView.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYYESNOMENUVIEW_H
#define TY_TYYESNOMENUVIEW_H

#include "TYMenuModeView.h"

namespace ty {

// 「はい／いいえ」の 2 択メニュー。
class TYYesNoMenuView : public TYMenuModeView {
public:
    TYYesNoMenuView();
    // 原 -initWithFrame:controller:attributes:titleAndAction:layout:
    // aArray は { タイトル, yesAction, noAction } の 3 要素。
    TYYesNoMenuView(Rect aFrame, TYMainController* aObj, const Dictionary& aDict, const Array& aArray,
                    const Dictionary& layoutDic);

    std::string className() const override { return "TYYesNoMenuView"; }
};

}  // namespace ty

#endif  // TY_TYYESNOMENUVIEW_H
