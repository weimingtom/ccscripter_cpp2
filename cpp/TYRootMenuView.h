// =============================================================================
//  ty/TYRootMenuView.h
//  移植元：source/TYRootMenuView.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYROOTMENUVIEW_H
#define TY_TYROOTMENUVIEW_H

#include "TYMenuModeView.h"

namespace ty {

// 右クリックメニュー（ty_rmenu で登録された項目を並べる）。
class TYRootMenuView : public TYMenuModeView {
public:
    TYRootMenuView();
    // 原 -initWithFrame:controller:attributes:menuItems:layout:
    // aArray は「表示文字列, アクション名」の並び（ty_rmenu の形式）。
    // layoutDic は TYMainController の rightMenuLayout（読み取りのみ）。
    TYRootMenuView(Rect aFrame, TYMainController* aObj, const Dictionary& aDict, const Array& aArray,
                   const Dictionary& layoutDic);

    std::string className() const override { return "TYRootMenuView"; }
};

}  // namespace ty

#endif  // TY_TYROOTMENUVIEW_H
