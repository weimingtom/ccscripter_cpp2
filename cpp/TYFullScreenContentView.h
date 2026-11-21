// =============================================================================
//  ty/TYFullScreenContentView.h
//  移植元：source/TYFullScreenContentView.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYFULLSCREENCONTENTVIEW_H
#define TY_TYFULLSCREENCONTENTVIEW_H

#include "Foundation.h"

namespace ty {

// フルスクリーン用ウインドウの内容ビュー（背景を黒で塗るだけ）。
class TYFullScreenContentView : public View {
public:
    TYFullScreenContentView();
    explicit TYFullScreenContentView(Rect frame);

    std::string className() const override { return "TYFullScreenContentView"; }

    void drawRect(Rect rect) override;
};

}  // namespace ty

#endif  // TY_TYFULLSCREENCONTENTVIEW_H
