// =============================================================================
//  ty/TYVisualNovelView.h
//  移植元：source/TYVisualNovelView.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYVISUALNOVELVIEW_H
#define TY_TYVISUALNOVELVIEW_H

#include "Foundation.h"
#include "TYMainController.h"  // 原 #import "TYMainController.h"（TYController）

namespace ty {

class TYVisualNovelView : public View {
public:
    TYVisualNovelView();
    explicit TYVisualNovelView(Rect frame);

    std::string className() const override { return "TYVisualNovelView"; }

    // 原 -(void)setTarget:（NSObject<TYController>* → TYController*、非所有）
    void setTarget(TYController* aTarget);

    // Override NSView
    void drawRect(Rect rect) override;
    bool isOpaque() const override;
    // - (BOOL)isFlipped は原コードでもコメントアウトされているため宣言しない。

    // emulation NSImageView 注意：このViewはimageを参照で保持する。
    Ptr<Image> image() const;
    void setImage(Ptr<Image> image);

    // Direct Drawing(and force Display)
    void directDrawImage(Ptr<Image> image, Rect inRect, Rect fromRect) override;

    // set scaling(not use affinTransform)
    void setScaling(float s);
    bool isScaling() const;
    float scale() const;
    void setNeedsDisplayScalingRect(Rect sRect);

    // ---- 原 .m で実装されているイベントハンドラ（元ヘッダには未宣言） ----
    void mouseDown(Event* theEvent) override;
    void rightMouseDown(Event* theEvent) override;
    void keyDown(Event* theEvent) override;
    void mouseMoved(Event* theEvent) override;
    void scrollWheel(Event* theEvent) override;
    bool acceptsFirstResponder() const override;

protected:
    // 原 NSObject<TYController> *target;（非所有）
    TYController* target = nullptr;
    Ptr<Image> sourceImage;
    // 原 id directDrawImage;（同名メソッドがあるため改名）
    Ptr<Image> directDrawImage_;
    Rect directInRect;
    Rect directFromRect;
    bool directDraw = false;

    // 原 float scale;（同名メソッド -scale があるため改名）
    float scale_ = 1.0f;
    bool isScale = false;
};

}  // namespace ty

#endif  // TY_TYVISUALNOVELVIEW_H
