// =============================================================================
//  ty/platform/View.h
//  NSView 相当。描画先は内部の Image（プラットフォーム非依存）。
//  サブクラス（TYVisualNovelView 等）は drawRect/イベントハンドラを上書きする。
// =============================================================================
#ifndef TY_PLATFORM_VIEW_H
#define TY_PLATFORM_VIEW_H

#include <memory>
#include <string>
#include <vector>

#include "foundation/Image.h"
#include "foundation/Object.h"
#include "foundation/Types.h"
#include "platform/Event.h"

namespace ty {

class Window;
class Menu;

class View : public Object {
public:
    enum class Autoresizing : unsigned int {
        None = 0,
        MinXMargin = 1,
        Width = 2,
        MaxXMargin = 4,
        MinYMargin = 8,
        Height = 16,
        MaxYMargin = 32,
    };

    View();
    explicit View(Rect frame);

    std::string className() const override { return "View"; }

    // ジオメトリ
    Rect frame() const { return frame_; }
    void setFrame(Rect frame);
    Rect bounds() const { return Rect{Point{0.0, 0.0}, frame_.size}; }
    Size frameSize() const { return frame_.size; }
    void setFrameSize(Size size);

    // 階層
    void addSubview(Ptr<View> subview);
    void removeFromSuperview();
    View* superview() const { return superview_; }
    const std::vector<Ptr<View>>& subviews() const { return subviews_; }
    View* hitTest(Point point);

    // ウインドウ
    Window* window() const { return window_; }
    void setWindow(Window* window);

    // 描画（描画先は backingImage）
    Ptr<Image> backingImage() const;
    void setBackingImage(Ptr<Image> image);
    virtual void drawRect(Rect rect);
    void display();
    void displayIfNeeded();
    void setNeedsDisplay(bool needs);
    void setNeedsDisplayInRect(Rect rect);
    bool needsDisplay() const { return needsDisplay_; }
    void drawIntoImage(Ptr<Image> target);

    // フォーカス（描画先スタック）
    void lockFocus();
    void unlockFocus();

    // 座標変換
    Point convertPoint(Point point, View* fromView) const;
    Rect convertRect(Rect rect, View* fromView) const;
    Point convertPointToWindow(Point point) const;
    Point convertPointFromWindow(Point point) const;

    // レスポンダ
    View* nextResponder() const { return nextResponder_; }
    void setNextResponder(View* responder) { nextResponder_ = responder; }
    virtual bool acceptsFirstResponder() const { return false; }
    virtual bool isOpaque() const { return false; }
    virtual bool isFlipped() const { return false; }

    // マウス／キーボード（プラットフォームから呼ばれる）
    virtual void mouseDown(Event* event);
    virtual void mouseUp(Event* event);
    virtual void mouseMoved(Event* event);
    virtual void mouseDragged(Event* event);
    virtual void rightMouseDown(Event* event);
    virtual void rightMouseUp(Event* event);
    virtual void keyDown(Event* event);
    virtual void keyUp(Event* event);
    virtual void scrollWheel(Event* event);
    virtual void flagsChanged(Event* event);

    // 直接描画（原 -directDrawImage:inRect:fromRect:）
    virtual void directDrawImage(Ptr<Image> image, Rect inRect, Rect fromRect);

    void setHidden(bool hidden) { hidden_ = hidden; }
    bool isHidden() const { return hidden_; }

    // 原 -setMenu:（ビューのコンテキストメニュー。無頭では保持のみ）
    void setMenu(Menu* menu) { menu_ = menu; }
    Menu* menu() const { return menu_; }

protected:
    Rect frame_;
    std::vector<Ptr<View>> subviews_;
    View* superview_ = nullptr;
    Window* window_ = nullptr;
    View* nextResponder_ = nullptr;
    Ptr<Image> backingImage_;
    bool needsDisplay_ = true;
    bool hidden_ = false;
    Menu* menu_ = nullptr;
};

}  // namespace ty

#endif  // TY_PLATFORM_VIEW_H
