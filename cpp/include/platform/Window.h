// =============================================================================
//  ty/platform/Window.h
//  NSWindow 相当。無頭バックエンドでは内容を Image に描画して保持する。
// =============================================================================
#ifndef TY_PLATFORM_WINDOW_H
#define TY_PLATFORM_WINDOW_H

#include <string>
#include <vector>

#include "foundation/Image.h"
#include "foundation/Object.h"
#include "foundation/Types.h"
#include "platform/View.h"

namespace ty {

// NSWindowLevel 相当
enum class WindowLevel {
    Normal,       // NSNormalWindowLevel
    Floating,     // NSFloatingWindowLevel
    Modal,        // NSModalPanelWindowLevel
    ScreenSaver,  // NSScreenSaverWindowLevel
};

// NSBackingStoreType 相当
enum class BackingStore {
    Retained,
    Buffered,
};

// NSWindowStyleMask 相当（必要なもののみ）
enum WindowStyleMask : unsigned int {
    BorderlessWindowMask = 0,
    TitledWindowMask = 1,
    ClosableWindowMask = 2,
    MiniaturizableWindowMask = 4,
    ResizableWindowMask = 8,
};

class Window : public Object {
public:
    Window();
    Window(Rect contentRect, unsigned int styleMask = TitledWindowMask,
           BackingStore backing = BackingStore::Buffered, bool defer = false);

    std::string className() const override { return "Window"; }

    // 内容ビュー
    Ptr<View> contentView() const { return contentView_; }
    void setContentView(Ptr<View> view);

    Rect frame() const { return frame_; }
    void setFrame(Rect frame, bool display = true);
    Size contentSize() const { return frame_.size; }
    void setContentSize(Size size);

    // 表示
    void makeKeyAndOrderFront();
    void orderFront();
    void orderOut();
    void close();
    bool isVisible() const { return visible_; }
    void display();
    void flush();

    // 原 -setLevel: / -level
    void setLevel(WindowLevel level) { level_ = level; }
    WindowLevel level() const { return level_; }

    // 原 -center / -screen / -setAcceptsMouseMovedEvents:
    void center();
    Rect screenRect() const;
    void setAcceptsMouseMovedEvents(bool flag) { acceptsMouseMovedEvents_ = flag; }
    bool acceptsMouseMovedEvents() const { return acceptsMouseMovedEvents_; }

    void setTitle(const std::string& title) { title_ = title; }
    const std::string& title() const { return title_; }

    // ファーストレスポンダ
    void makeFirstResponder(Ptr<View> view);
    Ptr<View> firstResponder() const { return firstResponder_; }

    // 上書き可能（TYFullScreenWindow が true を返す）
    virtual bool canBecomeMainWindow() const { return true; }
    virtual bool canBecomeKeyWindow() const { return true; }

    // 内容イメージ（無頭バックエンドのスクリーンショット取得に使う）
    Ptr<Image> backingImage() const;
    Data screenshot() const;

    // イベント配送（プラットフォームから呼ばれる）
    void sendMouseDown(Point locationInWindow, unsigned int modifiers = 0);
    void sendMouseUp(Point locationInWindow, unsigned int modifiers = 0);
    void sendMouseMoved(Point locationInWindow, unsigned int modifiers = 0);
    void sendRightMouseDown(Point locationInWindow, unsigned int modifiers = 0);
    void sendKeyDown(int keyCode, unsigned int modifiers = 0);
    void sendScrollWheel(double deltaY, unsigned int modifiers = 0);
    void sendFlagsChanged(unsigned int modifiers);

private:
    Ptr<View> hitTestContent(Point point);

    Rect frame_;
    unsigned int styleMask_ = TitledWindowMask;
    BackingStore backing_ = BackingStore::Buffered;
    Ptr<View> contentView_;
    Ptr<View> firstResponder_;
    WindowLevel level_ = WindowLevel::Normal;
    std::string title_;
    bool visible_ = false;
    bool acceptsMouseMovedEvents_ = false;
};

}  // namespace ty

#endif  // TY_PLATFORM_WINDOW_H
