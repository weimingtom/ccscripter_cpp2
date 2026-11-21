// =============================================================================
//  ty/foundation/Image.cpp
//  NSImage 相当。「現在の描画先」への合成という Cocoa のセマンティクスを、
//  graphics 名前空間の描画先スタックで再現する。
//
//  移植元：source/TYStageManager.m / source/TYWaitCursor.m / source/TYImageUtil.m
//          （lockFocus / unlockFocus / compositeToPoint: の多用箇所）
// =============================================================================
#include "foundation/Image.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "foundation/ImageCodec.h"

namespace ty {

// -----------------------------------------------------------------------------
// グローバル描画状態
// -----------------------------------------------------------------------------
namespace graphics {

namespace {

struct StateStack {
    std::vector<Image*> targets;
    Color color = Color::blackColor();
};

StateStack& state() {
    static thread_local StateStack instance;
    return instance;
}

}  // namespace

void pushTarget(Image* image) { state().targets.push_back(image); }

void popTarget() {
    if (!state().targets.empty()) {
        state().targets.pop_back();
    }
}

Image* currentTarget() {
    auto& targets = state().targets;
    if (targets.empty()) return nullptr;
    return targets.back();
}

void setCurrentColor(const Color& color) { state().color = color; }

Color currentColor() { return state().color; }

void fillRect(Rect rect) {
    fillRect(rect, state().color);
}

void fillRect(Rect rect, const Color& color) {
    Image* target = currentTarget();
    if (!target || !target->bitmap()) return;
    target->bitmap()->fillRect(rect, color, CompositingOperation::Copy);
}

void eraseRect(Rect rect) {
    Image* target = currentTarget();
    if (!target || !target->bitmap()) return;
    target->bitmap()->clearRect(rect);
}

void strokeRect(Rect rect, const Color& color, double lineWidth) {
    Image* target = currentTarget();
    if (!target || !target->bitmap()) return;
    const int t = std::max(1, static_cast<int>(std::lround(lineWidth)));
    target->bitmap()->fillRect(Rect{rect.origin, Size{rect.size.width, static_cast<double>(t)}}, color,
                               CompositingOperation::Copy);
    target->bitmap()->fillRect(
        Rect{Point{rect.origin.x, rect.origin.y + rect.size.height - t},
             Size{rect.size.width, static_cast<double>(t)}},
        color, CompositingOperation::Copy);
    target->bitmap()->fillRect(Rect{rect.origin, Size{static_cast<double>(t), rect.size.height}}, color,
                               CompositingOperation::Copy);
    target->bitmap()->fillRect(
        Rect{Point{rect.origin.x + rect.size.width - t, rect.origin.y},
             Size{static_cast<double>(t), rect.size.height}},
        color, CompositingOperation::Copy);
}

void drawLine(Point from, Point to, const Color& color, double lineWidth) {
    Image* target = currentTarget();
    if (!target || !target->bitmap()) return;
    Bitmap* bitmap = target->bitmap().get();
    const int t = std::max(1, static_cast<int>(std::lround(lineWidth)));
    int x0 = static_cast<int>(std::lround(from.x));
    int y0 = static_cast<int>(std::lround(from.y));
    const int x1 = static_cast<int>(std::lround(to.x));
    const int y1 = static_cast<int>(std::lround(to.y));
    const int dx = std::abs(x1 - x0);
    const int sx = x0 < x1 ? 1 : -1;
    const int dy = -std::abs(y1 - y0);
    const int sy = y0 < y1 ? 1 : -1;
    int error = dx + dy;
    for (;;) {
        for (int oy = 0; oy < t; ++oy) {
            for (int ox = 0; ox < t; ++ox) {
                bitmap->setColorAt(color, x0 + ox, y0 + oy);
            }
        }
        if (x0 == x1 && y0 == y1) break;
        const int e2 = 2 * error;
        if (e2 >= dy) {
            error += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            error += dx;
            y0 += sy;
        }
    }
}

State saveState() {
    State saved;
    saved.target = currentTarget();
    saved.color = currentColor();
    return saved;
}

void restoreState(const State& savedState) {
    auto& targets = state().targets;
    targets.clear();
    if (savedState.target) {
        targets.push_back(savedState.target);
    }
    state().color = savedState.color;
}

}  // namespace graphics

// -----------------------------------------------------------------------------
// Image
// -----------------------------------------------------------------------------
Image::Image() = default;

Image::Image(Size size) : size_(size) {
    if (size.width > 0 && size.height > 0) {
        bitmap_ = Bitmap::create(static_cast<int>(std::lround(size.width)),
                                 static_cast<int>(std::lround(size.height)), true);
    }
}

Image::Image(int width, int height) : Image(Size{static_cast<double>(width), static_cast<double>(height)}) {}

Image::Image(Ptr<Bitmap> bitmap) : bitmap_(std::move(bitmap)) {
    if (bitmap_ && bitmap_->isValid()) {
        size_ = bitmap_->size();
    }
}

Ptr<Image> Image::imageWithSize(Size size) { return std::make_shared<Image>(size); }
Ptr<Image> Image::imageWithSize(int width, int height) { return std::make_shared<Image>(width, height); }

Ptr<Image> Image::imageWithBitmap(Ptr<Bitmap> bitmap) { return std::make_shared<Image>(std::move(bitmap)); }

// 移植元：[[NSImage alloc] initWithData:]（TIFF/BMP/PNG 等を読む箇所）
Ptr<Image> Image::imageWithData(const Data& data) {
    auto bitmap = ImageCodec::decode(data);
    if (!bitmap) return nullptr;
    return std::make_shared<Image>(bitmap);
}

Ptr<Image> Image::imageWithContentsOfFile(const std::string& path) {
    auto bitmap = ImageCodec::decodeFile(path);
    if (!bitmap) return nullptr;
    return std::make_shared<Image>(bitmap);
}

int Image::width() const {
    if (bitmap_) return bitmap_->width();
    return static_cast<int>(std::lround(size_.width));
}

int Image::height() const {
    if (bitmap_) return bitmap_->height();
    return static_cast<int>(std::lround(size_.height));
}

void Image::addRepresentation(Ptr<Bitmap> bitmap) {
    bitmap_ = std::move(bitmap);
    if (bitmap_ && bitmap_->isValid()) {
        size_ = bitmap_->size();
    }
}

void Image::lockFocus() { graphics::pushTarget(this); }

void Image::unlockFocus() { graphics::popTarget(); }

bool Image::isFocused() const { return graphics::currentTarget() == this; }

void Image::compositeToPoint(Point point, CompositingOperation op) {
    if (!bitmap_ || !bitmap_->isValid()) return;
    Image* target = graphics::currentTarget();
    if (!target || !target->bitmap() || !target->bitmap()->isValid()) return;

    if (target == this) {
        // 自分自身への合成は、コピーを取ってから行う（転送中の破壊を防ぐ）
        const Ptr<Bitmap> copy = bitmap_->copy();
        target->bitmap()->blit(*copy, point, op);
        return;
    }
    target->bitmap()->blit(*bitmap_, point, op);
}

void Image::compositeToPointFromRect(Point point, Rect fromRect, CompositingOperation op) {
    if (!bitmap_ || !bitmap_->isValid()) return;
    Image* target = graphics::currentTarget();
    if (!target || !target->bitmap() || !target->bitmap()->isValid()) return;

    if (target == this) {
        const Ptr<Bitmap> copy = bitmap_->copy();
        target->bitmap()->blit(*copy, point, fromRect, op);
        return;
    }
    target->bitmap()->blit(*bitmap_, point, fromRect, op);
}

void Image::drawInRect(Rect inRect, Rect fromRect, CompositingOperation op, double fraction) {
    if (!bitmap_ || !bitmap_->isValid()) return;
    Image* target = graphics::currentTarget();
    if (!target || !target->bitmap() || !target->bitmap()->isValid()) return;

    if (target == this) {
        const Ptr<Bitmap> copy = bitmap_->copy();
        target->bitmap()->drawScaled(*copy, inRect, fromRect, op, fraction);
        return;
    }
    target->bitmap()->drawScaled(*bitmap_, inRect, fromRect, op, fraction);
}

void Image::dissolveToPoint(Point point, double fraction) {
    if (!bitmap_ || !bitmap_->isValid()) return;
    Image* target = graphics::currentTarget();
    if (!target || !target->bitmap() || !target->bitmap()->isValid()) return;
    if (target == this) {
        const Ptr<Bitmap> copy = bitmap_->copy();
        target->bitmap()->blit(*copy, point, CompositingOperation::SourceOver, fraction);
        return;
    }
    target->bitmap()->blit(*bitmap_, point, CompositingOperation::SourceOver, fraction);
}

// 原 -TIFFRepresentation（移植後は BMP バイト列を返す）
Data Image::tiffRepresentation() const {
    if (!bitmap_ || !bitmap_->isValid()) return Data();
    return bitmap_->tiffRepresentation();
}

void Image::fillWithColor(const Color& color) {
    if (!bitmap_) return;
    bitmap_->fillRect(Rect{Point{0.0, 0.0}, bitmap_->size()}, color, CompositingOperation::Copy);
}

}  // namespace ty
