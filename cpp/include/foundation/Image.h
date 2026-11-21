// =============================================================================
//  ty/foundation/Image.h
//  NSImage 相当。内部に 1 枚の Bitmap を持ち、"現在の描画先"（lockFocus）へ
//  自身を合成する Cocoa の描画セマンティクスを再現する。
// =============================================================================
#ifndef TY_FOUNDATION_IMAGE_H
#define TY_FOUNDATION_IMAGE_H

#include <string>

#include "foundation/Bitmap.h"
#include "foundation/Color.h"
#include "foundation/Data.h"
#include "foundation/Object.h"
#include "foundation/Types.h"

namespace ty {

class Image : public Object {
public:
    Image();
    explicit Image(Size size);
    Image(int width, int height);
    explicit Image(Ptr<Bitmap> bitmap);

    static Ptr<Image> imageWithSize(Size size);
    static Ptr<Image> imageWithSize(int width, int height);
    static Ptr<Image> imageWithData(const Data& data);
    static Ptr<Image> imageWithContentsOfFile(const std::string& path);
    static Ptr<Image> imageWithBitmap(Ptr<Bitmap> bitmap);

    std::string className() const override { return "Image"; }

    int width() const;
    int height() const;
    Size size() const { return size_; }
    void setSize(Size size) { size_ = size; }
    bool isValid() const { return bitmap_ && bitmap_->isValid(); }

    Ptr<Bitmap> bitmap() const { return bitmap_; }
    void addRepresentation(Ptr<Bitmap> bitmap);
    Ptr<Bitmap> bestRepresentationForDevice() const { return bitmap_; }
    int representationsCount() const { return bitmap_ ? 1 : 0; }

    // 描画先スタック（原 -lockFocus / -unlockFocus）
    void lockFocus();
    void unlockFocus();
    bool isFocused() const;

    // 自身を現在の描画先へ合成する（Cocoa と同じセマンティクス）
    void compositeToPoint(Point point, CompositingOperation op = CompositingOperation::SourceOver);
    void compositeToPointFromRect(Point point, Rect fromRect,
                                  CompositingOperation op = CompositingOperation::SourceOver);
    void drawInRect(Rect inRect, Rect fromRect, CompositingOperation op, double fraction = 1.0);
    void dissolveToPoint(Point point, double fraction);

    Data tiffRepresentation() const;

    bool isFlipped() const { return flipped_; }
    void setFlipped(bool flipped) { flipped_ = flipped; }

    // アニメーション画像（TYAnimationCellImage）用のフック。
    // 派生クラスが上書きする。通常画像では false / no-op。
    virtual bool isAnimate() const { return false; }
    virtual bool isPlaying() const { return false; }
    virtual void setDelegate(Object* delegate) { (void)delegate; }
    virtual void play() {}
    virtual void stop() {}
    virtual void resume() {}
    virtual void animate() {}

    // 画像を単色で塗りつぶす（テスト・背景用）
    void fillWithColor(const Color& color);

protected:
    Ptr<Bitmap> bitmap_;
    Size size_{0.0, 0.0};
    bool flipped_ = false;
};

// -----------------------------------------------------------------------------
// グローバル描画状態（Cocoa のフォーカス／描画色に相当）
// -----------------------------------------------------------------------------
namespace graphics {

// 描画先スタック
void pushTarget(Image* image);
void popTarget();
Image* currentTarget();

// 現在の描画色（原 [color set]）
void setCurrentColor(const Color& color);
Color currentColor();

// 矩形の塗りつぶし（原 NSRectFill / NSEraseRect）
void fillRect(Rect rect);
void fillRect(Rect rect, const Color& color);
void eraseRect(Rect rect);

// 線の描画（原 NSBezierPath stroke 相当の簡易版）
void strokeRect(Rect rect, const Color& color, double lineWidth = 1.0);
void drawLine(Point from, Point to, const Color& color, double lineWidth = 1.0);

// 状態の退避／復元（入れ子の lockFocus で使用）
struct State {
    Image* target = nullptr;
    Color color;
};
State saveState();
void restoreState(const State& state);

}  // namespace graphics

// 原 NSRectFill 等の自由関数（移植コードの見通しを優先）
inline void fillRect(Rect rect) { graphics::fillRect(rect); }
inline void eraseRect(Rect rect) { graphics::eraseRect(rect); }
inline void setCurrentColor(const Color& color) { graphics::setCurrentColor(color); }

}  // namespace ty

#endif  // TY_FOUNDATION_IMAGE_H
