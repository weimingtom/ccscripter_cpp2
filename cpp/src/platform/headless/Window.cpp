// =============================================================================
//  src/platform/headless/Window.cpp
//  無頭バックエンドの Window（原 NSWindow 相当）。
//
//  原実装（source/TYFullScreenWindow.m）は NSWindow を継承し、
//  内容ビュー（TYVisualNovelView）を AppKit が画面へ合成していた。
//  移植後は内容ビューが 1 枚の Image に描き、それを「ウインドウの裏画面」として
//  保持する（screenshot() で BMP として取り出せる）。
//
//  注意：無頭バックエンドでは内容ビューの Image をそのままウインドウの裏画面として
//  使う（Window 側に専用の Image メンバを増やさないため）。内容ビューの frame は
//  常に (0,0,内容サイズ) なので、両者は一致する。
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//  1. Redistributions of source code must retain the above copyright notice.
//  2. Redistributions in binary form must reproduce the above copyright notice.
//  THIS SOFTWARE IS PROVIDED ``AS IS'' WITHOUT ANY WARRANTY.
// =============================================================================
#include "platform/Window.h"

#include <utility>

#include "foundation/ImageCodec.h"
#include "platform/Platform.h"

namespace ty {

namespace {

// 既定の内容サイズ（原 VSCREEN の既定値に合わせる）。
constexpr double kDefaultContentWidth = 640.0;
constexpr double kDefaultContentHeight = 480.0;

// raw ポインタに対応する所有 Ptr をビュー木から探す。
// （hitTest は raw ポインタを返すので、二重所有にならないよう親の Ptr を返す）
Ptr<View> findViewPtr(const Ptr<View>& root, View* target) {
    if (!root || target == nullptr) {
        return Ptr<View>();
    }
    if (root.get() == target) {
        return root;
    }
    for (const Ptr<View>& subview : root->subviews()) {
        if (Ptr<View> found = findViewPtr(subview, target)) {
            return found;
        }
    }
    return Ptr<View>();
}

// ビュー木に含まれるか（ファーストレスポンダの後始末に使う）。
bool containsView(const Ptr<View>& root, const View* target) {
    if (!root || target == nullptr) {
        return false;
    }
    if (root.get() == target) {
        return true;
    }
    for (const Ptr<View>& subview : root->subviews()) {
        if (containsView(subview, target)) {
            return true;
        }
    }
    return false;
}

}  // namespace

Window::Window() : Window(Rect{Point{0.0, 0.0}, Size{kDefaultContentWidth, kDefaultContentHeight}}) {}

Window::Window(Rect contentRect, unsigned int styleMask, BackingStore backing, bool defer) {
    frame_ = contentRect;
    styleMask_ = styleMask;
    backing_ = backing;
    // defer は「表示時に生成する」指示だが、無頭では裏画面を遅延生成するので無視する。
    (void)defer;

    // 内容ビューを既定で 1 枚用意する（原 NSWindow の自動生成相当）。
    setContentView(make<View>(Rect{Point{0.0, 0.0}, contentRect.size}));
}

// -----------------------------------------------------------------------------
//  内容ビュー
// -----------------------------------------------------------------------------
void Window::setContentView(Ptr<View> view) {
    if (!view) {
        // nil が渡されたら内容サイズ全面の空ビューを作る。
        view = make<View>(Rect{Point{0.0, 0.0}, frame_.size});
    }
    if (contentView_.get() == view.get()) {
        view->setWindow(this);
        return;
    }
    if (contentView_) {
        // 旧内容ビューを切り離す（サブビューのウインドウ参照もここで外れる）。
        contentView_->removeFromSuperview();
        contentView_->setWindow(nullptr);
    }

    contentView_ = view;
    // 内容ビューは常にウインドウ内容の全面を覆う。
    view->setFrame(Rect{Point{0.0, 0.0}, frame_.size});
    view->setWindow(this);

    // ファーストレスポンダが新しいビュー木に居ない場合は解除する。
    if (firstResponder_ && !containsView(contentView_, firstResponder_.get())) {
        firstResponder_.reset();
    }
}

void Window::setFrame(Rect frame, bool display) {
    frame_ = frame;
    if (contentView_) {
        // 内容ビューは内容サイズに追従する（原 -setContentSize: 相当）。
        contentView_->setFrame(Rect{Point{0.0, 0.0}, frame.size});
    }
    if (display && visible_) {
        // 引数名と描画メソッド名が衝突するため this-> を明示する。
        this->display();
    }
}

void Window::setContentSize(Size size) {
    Rect frame = frame_;
    frame.size = size;
    setFrame(frame);
}

// -----------------------------------------------------------------------------
//  表示
//
//  ブックキーピング（Application へのキー／メインウインドウ登録）はここでは行わない。
//  Window は shared_from_this() を持たない（Object が enable_shared_from_this を
//  継承していない）ため、自分自身の Ptr<Window> を安全に作れないからである。
//  登録は呼び出し側（Application::shared().setMainWindow() / addWindow()）の責任とする。
// -----------------------------------------------------------------------------
void Window::makeKeyAndOrderFront() {
    // 原 -makeKeyAndOrderFront: は main/key ウインドウにもなるが、
    // 無頭では可視化のみ行う（上記コメント参照）。
    orderFront();
}

void Window::orderFront() {
    visible_ = true;
    if (contentView_) {
        contentView_->setNeedsDisplay(true);
    }
}

void Window::orderOut() { visible_ = false; }

void Window::close() {
    // 原 -close はウインドウを閉じる（無頭では非表示にするだけ）。
    visible_ = false;
}

void Window::display() {
    if (!contentView_) {
        return;
    }
    Ptr<Image> target = backingImage();
    if (!target) {
        return;
    }
    try {
        // 内容ビュー（とそのサブビュー）を裏画面へ合成する。
        contentView_->drawIntoImage(target);
    } catch (...) {
        // 描画中の例外は外へ出さない。
    }
}

void Window::flush() {
    // 原 -[NSWindow flushWindow]：画面サーバへの転送。
    // 無頭バックエンドは常に Image が最新なので何もしない。
}

void Window::makeFirstResponder(Ptr<View> view) {
    // nullptr を渡すとレスポンダ解除（原 -makeFirstResponder:nil と同じ）。
    firstResponder_ = std::move(view);
}

// -----------------------------------------------------------------------------
//  裏画面
// -----------------------------------------------------------------------------
Ptr<Image> Window::backingImage() const {
    if (!contentView_) {
        return Ptr<Image>();
    }
    return contentView_->backingImage();
}

Data Window::screenshot() const {
    Ptr<Image> image = backingImage();
    if (!image) {
        return Data();
    }
    Ptr<Bitmap> bitmap = image->bitmap();
    if (!bitmap) {
        return Data();
    }
    return ImageCodec::encodeBMP(*bitmap);
}

// -----------------------------------------------------------------------------
//  イベント配送
// -----------------------------------------------------------------------------
Ptr<View> Window::hitTestContent(Point point) {
    if (!contentView_) {
        return Ptr<View>();
    }
    // ウインドウ座標 → 内容ビューのローカル座標（bounds 空間）へ変換する。
    const Point local = contentView_->convertPointFromWindow(point);
    View* hit = contentView_->hitTest(local);
    if (hit == nullptr) {
        return Ptr<View>();
    }
    // raw ポインタを所有 Ptr へ戻す（二重所有を避けるため木をたどる）。
    return findViewPtr(contentView_, hit);
}

void Window::sendMouseDown(Point locationInWindow, unsigned int modifiers) {
    try {
        Ptr<View> target = hitTestContent(locationInWindow);
        if (!target) {
            target = contentView_;
        }
        if (!target) {
            return;
        }
        // クリックしたビューがファーストレスポンダになれるなら奪う
        // （原 -[NSWindow sendEvent:] と同じ振る舞い）。
        if (target->acceptsFirstResponder()) {
            makeFirstResponder(target);
        }
        Event event(Event::Type::LeftMouseDown);
        event.setLocationInWindow(locationInWindow);
        event.setModifierFlags(modifiers);
        target->mouseDown(&event);
    } catch (...) {
        // イベント処理から例外を外へ出さない。
    }
}

void Window::sendMouseUp(Point locationInWindow, unsigned int modifiers) {
    try {
        Ptr<View> target = hitTestContent(locationInWindow);
        if (!target) {
            target = contentView_;
        }
        if (!target) {
            return;
        }
        Event event(Event::Type::LeftMouseUp);
        event.setLocationInWindow(locationInWindow);
        event.setModifierFlags(modifiers);
        target->mouseUp(&event);
    } catch (...) {
    }
}

void Window::sendMouseMoved(Point locationInWindow, unsigned int modifiers) {
    try {
        Ptr<View> target = hitTestContent(locationInWindow);
        if (!target) {
            target = contentView_;
        }
        if (!target) {
            return;
        }
        Event event(Event::Type::MouseMoved);
        event.setLocationInWindow(locationInWindow);
        event.setModifierFlags(modifiers);
        target->mouseMoved(&event);
    } catch (...) {
    }
}

void Window::sendRightMouseDown(Point locationInWindow, unsigned int modifiers) {
    try {
        Ptr<View> target = hitTestContent(locationInWindow);
        if (!target) {
            target = contentView_;
        }
        if (!target) {
            return;
        }
        Event event(Event::Type::RightMouseDown);
        event.setLocationInWindow(locationInWindow);
        event.setModifierFlags(modifiers);
        target->rightMouseDown(&event);
    } catch (...) {
    }
}

void Window::sendKeyDown(int keyCode, unsigned int modifiers) {
    try {
        // キーイベントはファーストレスポンダへ送る（無ければ内容ビュー）。
        Ptr<View> target = firstResponder_ ? firstResponder_ : contentView_;
        if (!target) {
            return;
        }
        Event event(Event::Type::KeyDown);
        event.setKeyCode(keyCode);
        event.setModifierFlags(modifiers);
        target->keyDown(&event);
    } catch (...) {
    }
}

void Window::sendScrollWheel(double deltaY, unsigned int modifiers) {
    try {
        // スクロール位置は不明なので、クリックと同じくレスポンダ優先で送る。
        Ptr<View> target = firstResponder_ ? firstResponder_ : contentView_;
        if (!target) {
            return;
        }
        Event event(Event::Type::ScrollWheel);
        event.setDeltaY(deltaY);
        event.setModifierFlags(modifiers);
        target->scrollWheel(&event);
    } catch (...) {
    }
}

void Window::sendFlagsChanged(unsigned int modifiers) {
    try {
        // 修飾キーの変化はファーストレスポンダ（原 TYFullScreenWindow は
        // 自身の -flagsChanged: でウインドウレベルを切り替えた）へ送る。
        Ptr<View> target = firstResponder_ ? firstResponder_ : contentView_;
        if (!target) {
            return;
        }
        Event event(Event::Type::FlagsChanged);
        event.setModifierFlags(modifiers);
        target->flagsChanged(&event);
    } catch (...) {
    }
}

// 原 -[NSWindow center]：画面中央に配置する。
void Window::center() {
    const Size screen = platform::services().screenSize ? platform::services().screenSize()
                                                        : Size{kDefaultContentWidth, kDefaultContentHeight};
    double x = (screen.width - frame_.size.width) / 2.0;
    double y = (screen.height - frame_.size.height) / 2.0;
    if (x < 0.0) x = 0.0;
    if (y < 0.0) y = 0.0;
    setFrame(Rect{Point{x, y}, frame_.size});
}

// 原 -[NSWindow screen] の内容矩形相当（無頭では画面全体）。
Rect Window::screenRect() const {
    const Size screen = platform::services().screenSize ? platform::services().screenSize()
                                                        : Size{kDefaultContentWidth, kDefaultContentHeight};
    return Rect{Point{0.0, 0.0}, screen};
}

}  // namespace ty
