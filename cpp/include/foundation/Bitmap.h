// =============================================================================
//  ty/foundation/Bitmap.h
//  NSBitmapImageRep 相当。RGBA8（非プリマルチプライ）のビットマップ。
//  ピクセル操作はすべて移植可能なコードで実装する。
//
//  ★座標系：原エンジン（Cocoa）に合わせて **左下原点**。
//    内部バッファの先頭行が画面最下行（y == height-1）に対応する。
//    BMP の走査順（ボトムアップ）とも一致する。
// =============================================================================
#ifndef TY_FOUNDATION_BITMAP_H
#define TY_FOUNDATION_BITMAP_H

#include <cstdint>
#include <memory>
#include <vector>

#include "foundation/Color.h"
#include "foundation/Data.h"
#include "foundation/Object.h"
#include "foundation/Types.h"

namespace ty {

// NSCompositingOperation 相当
enum class CompositingOperation {
    Copy,        // NSCompositeCopy
    SourceOver,  // NSCompositeSourceOver
    SourceOut,   // NSCompositeSourceOut
    Clear,       // NSCompositeClear
    PlusLighter, // NSCompositePlusLighter
};

class Bitmap : public Object {
public:
    using Pixels = std::vector<uint8_t>;  // RGBA8, 行優先

    Bitmap() = default;
    Bitmap(int width, int height, bool hasAlpha = true);

    static Ptr<Bitmap> create(int width, int height, bool hasAlpha = true);

    std::string className() const override { return "Bitmap"; }

    int pixelsWide() const { return width_; }
    int pixelsHigh() const { return height_; }
    int width() const { return width_; }
    int height() const { return height_; }

    int bitsPerPixel() const { return 32; }
    int bitsPerSample() const { return 8; }
    int samplesPerPixel() const { return 4; }
    bool hasAlpha() const { return hasAlpha_; }
    int bytesPerRow() const { return width_ * 4; }
    int bytesPerPlane() const { return width_ * height_ * 4; }

    Size size() const { return size_; }
    void setSize(Size size) { size_ = size; }
    bool isValid() const { return width_ > 0 && height_ > 0; }

    unsigned char* bitmapData() { return pixels_.empty() ? nullptr : pixels_.data(); }
    const unsigned char* bitmapData() const { return pixels_.empty() ? nullptr : pixels_.data(); }

    // ピクセルアクセス（範囲外は透明）
    Color colorAt(int x, int y) const;
    void setColorAt(const Color& color, int x, int y);
    void setPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a);

    // 矩形塗りつぶし（合成演算付き）
    void fillRect(Rect rect, const Color& color, CompositingOperation op = CompositingOperation::Copy);
    void clearRect(Rect rect);

    // 矩形コピー（新しいビットマップを返す）
    Ptr<Bitmap> copyRegion(Rect rect) const;

    // 転送（src を dest へ合成）
    void blit(const Bitmap& source, Point dest, const Rect& sourceRect, CompositingOperation op,
              double fraction = 1.0);
    void blit(const Bitmap& source, Point dest, CompositingOperation op, double fraction = 1.0);

    // 拡大縮小描画（原 drawInRect:fromRect: 相当）
    void drawScaled(const Bitmap& source, const Rect& destRect, const Rect& sourceRect,
                    CompositingOperation op, double fraction = 1.0);

    // 画像形式（移植後は BMP。デコードは ImageCodec 経由）
    Data tiffRepresentation() const;
    static Ptr<Bitmap> bitmapWithData(const Data& data);
    static Ptr<Bitmap> bitmapWithContentsOfFile(const std::string& path);

    // --- 原 TYImageUtil.m の NSBitmapImageRep カテゴリ相当 -------------------
    // 単色化。sample は 3 バイトの LUT（RGB それぞれの係数）。
    void monocro(const unsigned char* sample);
    // ネガ反転（alpha はそのまま）
    void negate();
    // 右半分をマスクとして使うパックドアルファ画像の展開
    void applyPackedAlpha();
    // マスク画像（黒＝不透明）からアルファを合成
    void applyMaskImage(const Bitmap& mask);
    // 左上画素の色を透明色として扱う
    void applyTransparentLeftTop();
    // 横方向に count 分割した新しいビットマップ列を返す
    void divideHorizontally(int count, std::vector<Ptr<Bitmap>>* out) const;

    Ptr<Bitmap> copy() const;

private:
    void ensurePixels();

    int width_ = 0;
    int height_ = 0;
    bool hasAlpha_ = true;
    Size size_{0.0, 0.0};
    Pixels pixels_;
};

}  // namespace ty

#endif  // TY_FOUNDATION_BITMAP_H
