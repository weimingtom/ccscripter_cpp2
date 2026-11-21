// =============================================================================
//  src/platform/headless/View.cpp
//  無頭バックエンドの View（原 NSView 相当）。
//
//  原実装（source/TYVisualNovelView.m など）は AppKit のビュー階層に載り、
//  -drawRect: / -display / -lockFocus で画面へ直接描いていた。
//  移植後は「1 ビュー = 1 枚の Image（backingImage）」とし、
//  親ビューが子ビューの Image を frame の位置へ合成することで階層描画を再現する。
//
//  座標系（Cocoa 準拠）:
//    - frame の原点は「親ビュー（superview）の座標系」で表す。
//    - bounds の原点は常に (0,0)。したがって bounds 空間 == 自分自身のローカル座標。
//    - fromView に nullptr を渡した場合は「ウインドウ座標」（Cocoa の -convertPoint:fromView:nil
//      と同じ意味）として扱う。ウインドウ座標の原点は内容ビューの原点。
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//  1. Redistributions of source code must retain the above copyright notice.
//  2. Redistributions in binary form must reproduce the above copyright notice.
//  THIS SOFTWARE IS PROVIDED ``AS IS'' WITHOUT ANY WARRANTY.
// =============================================================================
#include "platform/View.h"

#include <atomic>
#include <cmath>

#include "foundation/Image.h"

namespace ty {

namespace {

// lockFocus / unlockFocus の対応関係を守るための深さカウンタ。
// 対応しない unlockFocus で描画先スタックを壊さないための保険。
std::atomic<int> gFocusDepth{0};

// ビューの原点をウインドウ座標で求める（根（内容ビュー）まで frame 原点を足し込む）。
Point originInWindow(const View* view) {
    Point origin{0.0, 0.0};
    for (const View* current = view; current != nullptr; current = current->superview()) {
        const Rect frame = current->frame();
        origin.x += frame.origin.x;
        origin.y += frame.origin.y;
    }
    return origin;
}

// Image の大きさは 1 ピクセル以上にする（0 サイズの Image を作らない）。
int imageDimension(double length) {
    const int value = static_cast<int>(std::floor(length));
    return value < 1 ? 1 : value;
}

// frame サイズに合った裏画面を新しく作る。
Ptr<Image> createBackingImage(const Rect& frame) {
    return Image::imageWithSize(
        Size{static_cast<double>(imageDimension(frame.size.width)),
             static_cast<double>(imageDimension(frame.size.height))});
}

}  // namespace

View::View() = default;

View::View(Rect frame) : frame_(frame) {}

// -----------------------------------------------------------------------------
//  ジオメトリ
// -----------------------------------------------------------------------------
void View::setFrame(Rect frame) {
    frame_ = frame;

    // 裏画面が既にある場合は新しい大きさへ作り直す
    // （内容は失われるが、無頭バックエンドでは次回描画で復旧する）。
    if (backingImage_) {
        const Size size = frame_.size;
        if (backingImage_->width() != imageDimension(size.width) ||
            backingImage_->height() != imageDimension(size.height)) {
            backingImage_ = createBackingImage(frame_);
        } else {
            backingImage_->setSize(size);
        }
    }

    // ウインドウへの所属はサブビューにも伝播させる
    // （原 -[NSView viewDidMoveToWindow] 相当の後始末を再帰的に行う）。
    setWindow(window_);

    setNeedsDisplay(true);
}

void View::setFrameSize(Size size) {
    Rect frame = frame_;
    frame.size = size;
    setFrame(frame);
}

// -----------------------------------------------------------------------------
//  階層
// -----------------------------------------------------------------------------
void View::addSubview(Ptr<View> subview) {
    if (!subview || subview.get() == this) {
        return;
    }
    for (const Ptr<View>& existing : subviews_) {
        if (existing.get() == subview.get()) {
            return;  // 既に子（原 -addSubview: も重複追加しない）
        }
    }
    // 他の親に付いていれば先に外す（原 -addSubview: と同じ振る舞い）。
    if (subview->superview_ != nullptr) {
        subview->removeFromSuperview();
    }

    subview->superview_ = this;
    subview->setWindow(window_);
    subviews_.push_back(std::move(subview));
    setNeedsDisplay(true);
}

void View::removeFromSuperview() {
    View* parent = superview_;
    if (parent == nullptr) {
        return;
    }
    // 親のリストから自分を外す（見つからなくても状態は必ず初期化する）。
    for (auto it = parent->subviews_.begin(); it != parent->subviews_.end(); ++it) {
        if (it->get() == this) {
            parent->subviews_.erase(it);
            break;
        }
    }
    superview_ = nullptr;
    setWindow(nullptr);
    parent->setNeedsDisplay(true);
}

View* View::hitTest(Point point) {
    // 非表示ビューは自分も子孫も当たらない（原 -hitTest: と同じ）。
    if (hidden_) {
        return nullptr;
    }
    if (!pointInRect(point, bounds())) {
        return nullptr;
    }

    // 最前面（最後に追加された）サブビューから順に調べる。
    for (auto it = subviews_.rbegin(); it != subviews_.rend(); ++it) {
        const Ptr<View>& subview = *it;
        if (!subview || subview->isHidden()) {
            continue;
        }
        // 点をサブビューのローカル座標へ移す。
        const Rect childFrame = subview->frame();
        const Point local{point.x - childFrame.origin.x, point.y - childFrame.origin.y};
        if (View* hit = subview->hitTest(local)) {
            return hit;  // 最深のヒットを返す
        }
    }
    return this;
}

void View::setWindow(Window* window) {
    window_ = window;
    // サブビューへ再帰的に伝播する。
    for (const Ptr<View>& subview : subviews_) {
        if (subview) {
            subview->setWindow(window);
        }
    }
}

// -----------------------------------------------------------------------------
//  描画
// -----------------------------------------------------------------------------
Ptr<Image> View::backingImage() const {
    // 遅延生成。const メソッドだが裏画面はキャッシュなので書き換える。
    if (!backingImage_) {
        View* self = const_cast<View*>(this);
        self->backingImage_ = createBackingImage(frame_);
    }
    return backingImage_;
}

void View::setBackingImage(Ptr<Image> image) {
    backingImage_ = std::move(image);
    needsDisplay_ = true;
}

void View::drawRect(Rect rect) {
    // 既定実装：不透明ビューなら現在の描画色で塗るだけ。
    // 実際の描画はサブクラス（TYVisualNovelView 等）が上書きする。
    if (!isOpaque()) {
        return;
    }
    if (isEmptyRect(rect)) {
        return;
    }
    graphics::fillRect(rect, graphics::currentColor());
}

void View::display() {
    Ptr<Image> target = backingImage();
    if (!target) {
        return;
    }
    drawIntoImage(target);
}

void View::displayIfNeeded() {
    if (!needsDisplay_) {
        return;
    }
    // 自分の裏画面へ即座に描く（原 -[NSView displayIfNeeded]）。
    lockFocus();
    try {
        drawRect(bounds());
    } catch (...) {
        // 描画中の例外は外へ出さない（原 NSView も例外を投げない）。
    }
    unlockFocus();
    needsDisplay_ = false;

    // 子ビューにも伝播する。
    for (const Ptr<View>& subview : subviews_) {
        if (subview && subview->needsDisplay()) {
            subview->displayIfNeeded();
        }
    }
}

void View::setNeedsDisplay(bool needs) {
    needsDisplay_ = needs;
    // 親にも「描き直しが必要」を伝える（原 -setNeedsDisplay: と同じ）。
    if (superview_ != nullptr) {
        superview_->setNeedsDisplay(true);
    }
}

void View::setNeedsDisplayInRect(Rect rect) {
    // 無頭バックエンドは部分更新を持たないため、
    // 「無効矩形あり = ビュー全体を描き直す」に縮退させる。
    if (isEmptyRect(rect)) {
        return;
    }
    setNeedsDisplay(true);
}

void View::drawIntoImage(Ptr<Image> target) {
    if (!target) {
        return;
    }

    // 描画先を target に切り替える（原 -[NSView lockFocus] 相当）。
    // 例外が出ても必ず pop するため、push/pop はこの関数内で対にする。
    graphics::pushTarget(target.get());
    try {
        // 1) 自分自身を描く。
        drawRect(bounds());
        needsDisplay_ = false;

        // 2) 子ビューを描く。必要なら先に子の裏画面を更新し、
        //    その Image を frame の原点へ合成する。
        for (const Ptr<View>& subview : subviews_) {
            if (!subview || subview->isHidden()) {
                continue;
            }
            if (subview->needsDisplay()) {
                subview->drawIntoImage(subview->backingImage());
            }
            Ptr<Image> childImage = subview->backingImage();
            if (!childImage) {
                continue;
            }
            const Rect childFrame = subview->frame();
            const Rect from{Point{0.0, 0.0},
                            Size{static_cast<double>(childImage->width()),
                                 static_cast<double>(childImage->height())}};
            // frame の原点分だけずらして合成する（bounds 原点は常に 0,0）。
            childImage->compositeToPointFromRect(Point{childFrame.origin.x, childFrame.origin.y},
                                                 from, CompositingOperation::SourceOver);
        }
    } catch (...) {
        // 描画中の例外は外へ出さない。
    }
    graphics::popTarget();
}

// -----------------------------------------------------------------------------
//  フォーカス（描画先スタック）
// -----------------------------------------------------------------------------
void View::lockFocus() {
    Ptr<Image> target = backingImage();
    graphics::pushTarget(target.get());
    gFocusDepth.fetch_add(1);
}

void View::unlockFocus() {
    // 対応する lockFocus が無い場合は何もしない（スタック破壊の防止）。
    if (gFocusDepth.load() <= 0) {
        return;
    }
    graphics::popTarget();
    gFocusDepth.fetch_sub(1);
}

// -----------------------------------------------------------------------------
//  座標変換
// -----------------------------------------------------------------------------
Point View::convertPoint(Point point, View* fromView) const {
    Point inWindow = point;
    if (fromView != nullptr) {
        // fromView のローカル座標 → ウインドウ座標
        const Point fromOrigin = originInWindow(fromView);
        inWindow.x += fromOrigin.x;
        inWindow.y += fromOrigin.y;
    }
    // ウインドウ座標 → 自分のローカル座標（bounds 空間）
    const Point selfOrigin = originInWindow(this);
    return Point{inWindow.x - selfOrigin.x, inWindow.y - selfOrigin.y};
}

Rect View::convertRect(Rect rect, View* fromView) const {
    const Point origin = convertPoint(rect.origin, fromView);
    return Rect{origin, rect.size};
}

Point View::convertPointToWindow(Point point) const {
    const Point selfOrigin = originInWindow(this);
    return Point{point.x + selfOrigin.x, point.y + selfOrigin.y};
}

Point View::convertPointFromWindow(Point point) const {
    const Point selfOrigin = originInWindow(this);
    return Point{point.x - selfOrigin.x, point.y - selfOrigin.y};
}

// -----------------------------------------------------------------------------
//  イベント（既定は nextResponder への転送）
//  原 NSView は未処理イベントをレスポンダチェーンへ流す。
// -----------------------------------------------------------------------------
void View::mouseDown(Event* event) {
    if (nextResponder_ != nullptr) {
        try {
            nextResponder_->mouseDown(event);
        } catch (...) {
        }
    }
}

void View::mouseUp(Event* event) {
    if (nextResponder_ != nullptr) {
        try {
            nextResponder_->mouseUp(event);
        } catch (...) {
        }
    }
}

void View::mouseMoved(Event* event) {
    if (nextResponder_ != nullptr) {
        try {
            nextResponder_->mouseMoved(event);
        } catch (...) {
        }
    }
}

void View::mouseDragged(Event* event) {
    if (nextResponder_ != nullptr) {
        try {
            nextResponder_->mouseDragged(event);
        } catch (...) {
        }
    }
}

void View::rightMouseDown(Event* event) {
    if (nextResponder_ != nullptr) {
        try {
            nextResponder_->rightMouseDown(event);
        } catch (...) {
        }
    }
}

void View::rightMouseUp(Event* event) {
    if (nextResponder_ != nullptr) {
        try {
            nextResponder_->rightMouseUp(event);
        } catch (...) {
        }
    }
}

void View::keyDown(Event* event) {
    if (nextResponder_ != nullptr) {
        try {
            nextResponder_->keyDown(event);
        } catch (...) {
        }
    }
}

void View::keyUp(Event* event) {
    if (nextResponder_ != nullptr) {
        try {
            nextResponder_->keyUp(event);
        } catch (...) {
        }
    }
}

void View::scrollWheel(Event* event) {
    if (nextResponder_ != nullptr) {
        try {
            nextResponder_->scrollWheel(event);
        } catch (...) {
        }
    }
}

void View::flagsChanged(Event* event) {
    if (nextResponder_ != nullptr) {
        try {
            nextResponder_->flagsChanged(event);
        } catch (...) {
        }
    }
}

// -----------------------------------------------------------------------------
//  直接描画（原 -directDrawImage:inRect:fromRect:）
// -----------------------------------------------------------------------------
void View::directDrawImage(Ptr<Image> image, Rect inRect, Rect fromRect) {
    if (!image) {
        return;
    }
    // 現在の描画先（lockFocus 済みの Image）へ Copy 合成する。
    image->drawInRect(inRect, fromRect, CompositingOperation::Copy, 1.0);
    // 描画した領域を無効化して、次回の display で確実に反映させる。
    setNeedsDisplayInRect(inRect);
}

}  // namespace ty
