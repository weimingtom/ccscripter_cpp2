// =============================================================================
//  ty/TYSaveLoadMenuView.h
//  移植元：source/TYSaveLoadMenuView.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYSAVELOADMENUVIEW_H
#define TY_TYSAVELOADMENUVIEW_H

#include "TYMenuModeView.h"

namespace ty {

// セーブ／ロードのスロット一覧メニュー。
class TYSaveLoadMenuView : public TYMenuModeView {
public:
    TYSaveLoadMenuView();
    // 原 -initWithFrame:controller:layout:attributes:dateStrArray:existsArray:doLoad:
    // doLoad が true ならロード、false ならセーブ用の並びを作る。
    TYSaveLoadMenuView(Rect aFrame, TYMainController* aObj, const Dictionary& layoutDict,
                       const Dictionary& aDict, const Array& dArray, const Array& eArray, bool doLoad);

    std::string className() const override { return "TYSaveLoadMenuView"; }
};

}  // namespace ty

#endif  // TY_TYSAVELOADMENUVIEW_H
