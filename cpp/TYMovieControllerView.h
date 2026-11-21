// =============================================================================
//  ty/TYMovieControllerView.h
//  移植元：source/TYMovieControllerView.h （原ファイル内の名前は TYMovieController.h）
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYMOVIECONTROLLERVIEW_H
#define TY_TYMOVIECONTROLLERVIEW_H

#include "Foundation.h"

namespace ty {

class TYMainController;

// ムービー再生中の入力受け皿（クリック／キーで endPlayMovie を呼ぶ）。
class TYMovieControllerView : public View {
public:
    TYMovieControllerView();
    explicit TYMovieControllerView(Rect frame);

    std::string className() const override { return "TYMovieControllerView"; }

    void setController(TYMainController* aObj);

    // ---- 原 .m で実装されている View のオーバーライド（元ヘッダには未宣言） ----
    void drawRect(Rect aRect) override;
    bool acceptsFirstResponder() const override;
    void mouseDown(Event* theEvent) override;
    void keyDown(Event* theEvent) override;

protected:
    // 原 id controller;（非所有）
    TYMainController* controller = nullptr;
};

}  // namespace ty

#endif  // TY_TYMOVIECONTROLLERVIEW_H
