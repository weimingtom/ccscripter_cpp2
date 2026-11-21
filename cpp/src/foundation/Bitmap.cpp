// =============================================================================
//  ty/foundation/Bitmap.cpp
//  NSBitmapImageRep 相当のピクセル操作。RGBA8（非プリマルチプライ）。
//
//  座標系：原エンジン（Cocoa）に合わせて **左下原点** とする。
//  内部バッファの先頭行が画面の最下行（y == height-1）に対応する。
//  これは BMP の保存順序（ボトムアップ）とも一致する。
//
//  移植元：
//    source/TYImageUtil.m（monocro:/nega/horizontalDivide:/ConvertImage*）
//    source/TYStageManager.m（画像合成呼び出し）
// =============================================================================
#include "foundation/Bitmap.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "foundation/ImageCodec.h"
#include "foundation/Log.h"

namespace ty {

namespace {

// 左下原点の y を内部行番号へ変換する
inline int rowIndex(int height, int y) { return height - 1 - y; }

// 合成演算の共通ルーチン（1 ピクセル）
inline void compositePixel(unsigned char* dst, int dr, int dg, int db, int da,
                           CompositingOperation op, double fraction) {
    const int sr = dr;
    const int sg = dg;
    const int sb = db;
    int sa = static_cast<int>(std::lround(da * fraction));
    sa = std::clamp(sa, 0, 255);

    switch (op) {
        case CompositingOperation::Copy: {
            if (sa >= 255) {
                dst[0] = static_cast<unsigned char>(dr);
                dst[1] = static_cast<unsigned char>(dg);
                dst[2] = static_cast<unsigned char>(db);
                dst[3] = static_cast<unsigned char>(da);
            } else if (sa > 0) {
                // Copy は alpha を保ったまま上書き（部分透明は over 的に扱う）
                const int inv = 255 - sa;
                dst[0] = static_cast<unsigned char>((dr * sa + dst[0] * inv) / 255);
                dst[1] = static_cast<unsigned char>((dg * sa + dst[1] * inv) / 255);
                dst[2] = static_cast<unsigned char>((db * sa + dst[2] * inv) / 255);
                dst[3] = static_cast<unsigned char>(sa + dst[3] * inv / 255);
            } else {
                dst[0] = 0;
                dst[1] = 0;
                dst[2] = 0;
                dst[3] = 0;
            }
            return;
        }
        case CompositingOperation::SourceOver: {
            if (sa <= 0) return;
            const int inv = 255 - sa;
            dst[0] = static_cast<unsigned char>((sr * sa + dst[0] * inv) / 255);
            dst[1] = static_cast<unsigned char>((sg * sa + dst[1] * inv) / 255);
            dst[2] = static_cast<unsigned char>((sb * sa + dst[2] * inv) / 255);
            dst[3] = static_cast<unsigned char>(std::min(255, sa + dst[3] * inv / 255));
            return;
        }
        case CompositingOperation::SourceOut: {
            // 転送先から送信元のアルファを差し引く
            const int inv = 255 - sa;
            dst[0] = static_cast<unsigned char>(dst[0] * inv / 255);
            dst[1] = static_cast<unsigned char>(dst[1] * inv / 255);
            dst[2] = static_cast<unsigned char>(dst[2] * inv / 255);
            dst[3] = static_cast<unsigned char>(dst[3] * inv / 255);
            return;
        }
        case CompositingOperation::Clear:
            dst[0] = 0;
            dst[1] = 0;
            dst[2] = 0;
            dst[3] = 0;
            return;
        case CompositingOperation::PlusLighter:
            dst[0] = static_cast<unsigned char>(std::min(255, dst[0] + sr * sa / 255));
            dst[1] = static_cast<unsigned char>(std::min(255, dst[1] + sg * sa / 255));
            dst[2] = static_cast<unsigned char>(std::min(255, dst[2] + sb * sa / 255));
            dst[3] = static_cast<unsigned char>(std::min(255, dst[3] + sa));
            return;
    }
}

}  // namespace

Bitmap::Bitmap(int width, int height, bool hasAlpha)
    : width_(std::max(0, width)), height_(std::max(0, height)), hasAlpha_(hasAlpha) {
    size_ = Size{static_cast<double>(width_), static_cast<double>(height_)};
    ensurePixels();
}

Ptr<Bitmap> Bitmap::create(int width, int height, bool hasAlpha) {
    return std::make_shared<Bitmap>(width, height, hasAlpha);
}

void Bitmap::ensurePixels() {
    const size_t needed = static_cast<size_t>(width_) * static_cast<size_t>(height_) * 4u;
    if (pixels_.size() != needed) {
        pixels_.assign(needed, 0);
    }
}

Color Bitmap::colorAt(int x, int y) const {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return Color::clearColor();
    const size_t index = (static_cast<size_t>(rowIndex(height_, y)) * static_cast<size_t>(width_) +
                          static_cast<size_t>(x)) * 4u;
    return Color(pixels_[index] / 255.0, pixels_[index + 1] / 255.0, pixels_[index + 2] / 255.0,
                 pixels_[index + 3] / 255.0);
}

void Bitmap::setColorAt(const Color& color, int x, int y) {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return;
    const size_t index = (static_cast<size_t>(rowIndex(height_, y)) * static_cast<size_t>(width_) +
                          static_cast<size_t>(x)) * 4u;
    pixels_[index] = static_cast<unsigned char>(color.red255());
    pixels_[index + 1] = static_cast<unsigned char>(color.green255());
    pixels_[index + 2] = static_cast<unsigned char>(color.blue255());
    pixels_[index + 3] = static_cast<unsigned char>(color.alpha255());
}

void Bitmap::setPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) return;
    const size_t index = (static_cast<size_t>(rowIndex(height_, y)) * static_cast<size_t>(width_) +
                          static_cast<size_t>(x)) * 4u;
    pixels_[index] = r;
    pixels_[index + 1] = g;
    pixels_[index + 2] = b;
    pixels_[index + 3] = a;
}

void Bitmap::fillRect(Rect rect, const Color& color, CompositingOperation op) {
    if (!isValid() || isEmptyRect(rect)) return;
    const IntRect r = intRect(rect);
    const int x0 = std::max(0, r.x);
    const int y0 = std::max(0, r.y);
    const int x1 = std::min(width_, r.x + r.width);
    const int y1 = std::min(height_, r.y + r.height);
    const int cr = color.red255();
    const int cg = color.green255();
    const int cb = color.blue255();
    const int ca = color.alpha255();
    for (int y = y0; y < y1; ++y) {
        unsigned char* row = pixels_.data() +
                             static_cast<size_t>(rowIndex(height_, y)) * static_cast<size_t>(width_) * 4u;
        for (int x = x0; x < x1; ++x) {
            compositePixel(row + static_cast<size_t>(x) * 4u, cr, cg, cb, ca, op, 1.0);
        }
    }
}

void Bitmap::clearRect(Rect rect) { fillRect(rect, Color::clearColor(), CompositingOperation::Clear); }

Ptr<Bitmap> Bitmap::copyRegion(Rect rect) const {
    const IntRect r = intRect(rect);
    const int x0 = std::max(0, r.x);
    const int y0 = std::max(0, r.y);
    const int w = std::min(width_ - x0, r.width);
    const int h = std::min(height_ - y0, r.height);
    auto result = Bitmap::create(std::max(0, w), std::max(0, h), hasAlpha_);
    for (int y = 0; y < h; ++y) {
        const unsigned char* src = pixels_.data() +
                                   (static_cast<size_t>(rowIndex(height_, y0 + y)) *
                                        static_cast<size_t>(width_) +
                                    static_cast<size_t>(x0)) * 4u;
        std::memcpy(result->pixels_.data() +
                        static_cast<size_t>(rowIndex(result->height_, y)) *
                            static_cast<size_t>(result->width_) * 4u,
                    src, static_cast<size_t>(w) * 4u);
    }
    return result;
}

void Bitmap::blit(const Bitmap& source, Point dest, const Rect& sourceRect, CompositingOperation op,
                  double fraction) {
    if (!isValid() || !source.isValid()) return;
    const IntRect sr = intRect(sourceRect);
    const int dx0 = static_cast<int>(std::lround(dest.x));
    const int dy0 = static_cast<int>(std::lround(dest.y));
    for (int y = 0; y < sr.height; ++y) {
        const int sy = sr.y + y;
        const int dy = dy0 + y;
        if (sy < 0 || sy >= source.height_ || dy < 0 || dy >= height_) continue;
        const unsigned char* srcRow =
            source.pixels_.data() +
            static_cast<size_t>(rowIndex(source.height_, sy)) * static_cast<size_t>(source.width_) * 4u;
        unsigned char* dstRow = pixels_.data() +
                                static_cast<size_t>(rowIndex(height_, dy)) * static_cast<size_t>(width_) * 4u;
        for (int x = 0; x < sr.width; ++x) {
            const int sx = sr.x + x;
            const int dx = dx0 + x;
            if (sx < 0 || sx >= source.width_ || dx < 0 || dx >= width_) continue;
            const unsigned char* s = srcRow + static_cast<size_t>(sx) * 4u;
            compositePixel(dstRow + static_cast<size_t>(dx) * 4u, s[0], s[1], s[2], s[3], op, fraction);
        }
    }
}

void Bitmap::blit(const Bitmap& source, Point dest, CompositingOperation op, double fraction) {
    blit(source, dest, Rect{Point{0.0, 0.0}, source.size()}, op, fraction);
}

// 拡大縮小はニアレストネイバー（移植後は高速・決定的な実装）。
// 原コードは drawInRect:fromRect:（Cocoa のバイリニア補間）を使っていたが、
// NScripter の拡大縮小は整数倍がほとんどなので実用上問題ない。
void Bitmap::drawScaled(const Bitmap& source, const Rect& destRect, const Rect& sourceRect,
                        CompositingOperation op, double fraction) {
    if (!isValid() || !source.isValid() || isEmptyRect(destRect) || isEmptyRect(sourceRect)) return;
    const IntRect dr = intRect(destRect);
    const IntRect sr = intRect(sourceRect);
    if (dr.width <= 0 || dr.height <= 0 || sr.width <= 0 || sr.height <= 0) return;

    for (int y = 0; y < dr.height; ++y) {
        const int dy = dr.y + y;
        if (dy < 0 || dy >= height_) continue;
        const int sy = sr.y + static_cast<int>((static_cast<long long>(y) * sr.height) / dr.height);
        if (sy < 0 || sy >= source.height_) continue;
        const unsigned char* srcRow =
            source.pixels_.data() +
            static_cast<size_t>(rowIndex(source.height_, sy)) * static_cast<size_t>(source.width_) * 4u;
        unsigned char* dstRow = pixels_.data() +
                                static_cast<size_t>(rowIndex(height_, dy)) * static_cast<size_t>(width_) * 4u;
        for (int x = 0; x < dr.width; ++x) {
            const int dx = dr.x + x;
            if (dx < 0 || dx >= width_) continue;
            const int sx = sr.x + static_cast<int>((static_cast<long long>(x) * sr.width) / dr.width);
            if (sx < 0 || sx >= source.width_) continue;
            const unsigned char* s = srcRow + static_cast<size_t>(sx) * 4u;
            compositePixel(dstRow + static_cast<size_t>(dx) * 4u, s[0], s[1], s[2], s[3], op, fraction);
        }
    }
}

Data Bitmap::tiffRepresentation() const { return ImageCodec::encodeBMP(*this); }

Ptr<Bitmap> Bitmap::bitmapWithData(const Data& data) { return ImageCodec::decode(data); }

Ptr<Bitmap> Bitmap::bitmapWithContentsOfFile(const std::string& path) {
    return ImageCodec::decodeFile(path);
}

// 移植元：TYImageUtil.m -[NSBitmapImageRep(TYBitmapConvertExtension) monocro:]
void Bitmap::monocro(const unsigned char* sample) {
    if (!sample || !isValid()) return;
    const size_t pixels = static_cast<size_t>(width_) * static_cast<size_t>(height_);
    for (size_t i = 0; i < pixels; ++i) {
        unsigned char* p = pixels_.data() + i * 4u;
        const int current = (p[0] + p[1] + p[2]) / 3;
        p[0] = static_cast<unsigned char>(sample[0] * current / 0xFF);
        p[1] = static_cast<unsigned char>(sample[1] * current / 0xFF);
        p[2] = static_cast<unsigned char>(sample[2] * current / 0xFF);
    }
}

// 移植元：TYImageUtil.m -[NSBitmapImageRep(TYBitmapConvertExtension) nega]
void Bitmap::negate() {
    const size_t pixels = static_cast<size_t>(width_) * static_cast<size_t>(height_);
    for (size_t i = 0; i < pixels; ++i) {
        unsigned char* p = pixels_.data() + i * 4u;
        p[0] = static_cast<unsigned char>(0xFF - p[0]);
        p[1] = static_cast<unsigned char>(0xFF - p[1]);
        p[2] = static_cast<unsigned char>(0xFF - p[2]);
    }
}

// 移植元：TYImageUtil.m ConvertImagePackedAlpha
//   左半分が画像、右半分がマスク（黒＝不透明）。
void Bitmap::applyPackedAlpha() {
    if (!isValid()) return;
    const int sourceWidth = width_;
    const int halfWidth = sourceWidth / 2;
    if (halfWidth <= 0) return;
    const int height = height_;
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < halfWidth; ++x) {
            const size_t sIndex = (static_cast<size_t>(y) * static_cast<size_t>(sourceWidth) +
                                   static_cast<size_t>(x)) * 4u;
            const size_t mIndex = (static_cast<size_t>(y) * static_cast<size_t>(sourceWidth) +
                                   static_cast<size_t>(halfWidth + x)) * 4u;
            const int alpha = 0xFF - (pixels_[mIndex] + pixels_[mIndex + 1] + pixels_[mIndex + 2]) / 3;
            pixels_[sIndex] = static_cast<unsigned char>(pixels_[sIndex] * alpha / 0xFF);
            pixels_[sIndex + 1] = static_cast<unsigned char>(pixels_[sIndex + 1] * alpha / 0xFF);
            pixels_[sIndex + 2] = static_cast<unsigned char>(pixels_[sIndex + 2] * alpha / 0xFF);
            pixels_[sIndex + 3] = static_cast<unsigned char>(alpha);
        }
    }
    // 右半分（マスク）を切り落とす
    auto trimmed = copyRegion(Rect{Point{0.0, 0.0}, Size{static_cast<double>(halfWidth),
                                                         static_cast<double>(height)}});
    width_ = trimmed->width_;
    height_ = trimmed->height_;
    size_ = trimmed->size_;
    pixels_ = std::move(trimmed->pixels_);
}

// 移植元：TYImageUtil.m ConvertImageWithMaskImage
void Bitmap::applyMaskImage(const Bitmap& mask) {
    if (!isValid() || !mask.isValid()) return;
    if (mask.width_ != width_ || mask.height_ != height_) {
        log("Not Equal size of maskImage to sourceImage!!", LogLevel::Warning);
        return;
    }
    const size_t pixels = static_cast<size_t>(width_) * static_cast<size_t>(height_);
    for (size_t i = 0; i < pixels; ++i) {
        unsigned char* p = pixels_.data() + i * 4u;
        const unsigned char* m = mask.pixels_.data() + i * 4u;
        const int alpha = 0xFF - (m[0] + m[1] + m[2]) / 3;
        p[0] = static_cast<unsigned char>(p[0] * alpha / 0xFF);
        p[1] = static_cast<unsigned char>(p[1] * alpha / 0xFF);
        p[2] = static_cast<unsigned char>(p[2] * alpha / 0xFF);
        p[3] = static_cast<unsigned char>(alpha);
    }
}

// 移植元：TYImageUtil.m ConvertImageTransrateLeftTop
void Bitmap::applyTransparentLeftTop() {
    if (!isValid() || pixels_.empty()) return;
    // 左上画素＝内部最終行の先頭
    const size_t topLeft = (static_cast<size_t>(rowIndex(height_, height_ - 1)) *
                            static_cast<size_t>(width_)) * 4u;
    const unsigned char trR = pixels_[topLeft];
    const unsigned char trG = pixels_[topLeft + 1];
    const unsigned char trB = pixels_[topLeft + 2];
    const size_t pixels = static_cast<size_t>(width_) * static_cast<size_t>(height_);
    for (size_t i = 0; i < pixels; ++i) {
        unsigned char* p = pixels_.data() + i * 4u;
        if (p[0] == trR && p[1] == trG && p[2] == trB) {
            p[0] = 0;
            p[1] = 0;
            p[2] = 0;
            p[3] = 0;
        } else {
            p[3] = 0xFF;
        }
    }
}

// 移植元：TYImageUtil.m -[NSBitmapImageRep(TYBitmapDivideExtension) horizontalDivide:]
void Bitmap::divideHorizontally(int count, std::vector<Ptr<Bitmap>>* out) const {
    if (!out) return;
    if (count <= 0) count = 1;
    int pieceWidth = width_ / count;
    if (pieceWidth == 0) pieceWidth = 1;
    for (int i = 0; i < count; ++i) {
        auto dest = Bitmap::create(pieceWidth, height_, false);
        for (int row = 0; row < height_; ++row) {
            const unsigned char* srcRow =
                pixels_.data() + static_cast<size_t>(row) * static_cast<size_t>(width_) * 4u;
            unsigned char* dstRow =
                dest->pixels_.data() + static_cast<size_t>(row) * static_cast<size_t>(pieceWidth) * 4u;
            for (int x = 0; x < pieceWidth; ++x) {
                const int sx = pieceWidth * i + x;
                if (sx >= width_) continue;
                const unsigned char* s = srcRow + static_cast<size_t>(sx) * 4u;
                unsigned char* d = dstRow + static_cast<size_t>(x) * 4u;
                d[0] = s[0];
                d[1] = s[1];
                d[2] = s[2];
                d[3] = s[3];
            }
        }
        out->push_back(dest);
    }
}

Ptr<Bitmap> Bitmap::copy() const {
    auto result = Bitmap::create(width_, height_, hasAlpha_);
    result->pixels_ = pixels_;
    result->size_ = size_;
    return result;
}

}  // namespace ty
