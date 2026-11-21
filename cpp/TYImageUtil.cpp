// =============================================================================
//  ty/TYImageUtil.cpp
//  移植元：source/TYImageUtil.m
//
//  原実装は自由関数と NSImage / NSBitmapImageRep / NSImageRep のカテゴリで
//  構成されていた。移植後はすべて ty 名前空間の自由関数で、対象オブジェクトを
//  第一引数に取る（カテゴリは使わない）。
// =============================================================================
#include "TYImageUtil.h"

#include <cstdlib>
#include <cstring>
#include <string>

#include "Foundation.h"
#include "TYResourceServer.h"

namespace ty {

// 移植元：void getRGBWithHTMLFormat(NSString* formatstr,int* r,int* g,int* b)
//   '#rrggbb' 形式から RGB を取り出す。
//   注意：長さが 7 でない場合は何も書き込まずに戻る（原実装と同じ）。
void getRGBWithHTMLFormat(const std::string& formatstr, int* r, int* g, int* b) {
    if (!r || !g || !b) return;
    if (charCount(formatstr) != 7) {
        return;
    }

    char formptr[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    const std::string narrow = formatstr;
    std::memcpy(formptr, narrow.c_str(), std::min<size_t>(7, narrow.size()));

    *b = static_cast<int>(std::strtol(&formptr[5], nullptr, 16));
    formptr[5] = '\0';
    *g = static_cast<int>(std::strtol(&formptr[3], nullptr, 16));
    formptr[3] = '\0';
    *r = static_cast<int>(std::strtol(&formptr[1], nullptr, 16));
}

// 移植元：NSColor* getColorWithHTMLFormat(NSString* formatstr)
//   原実装は getRGBWithHTMLFormat(formatstr,&r,&b,&g) と呼んで g と b を
//   入れ替えて受け取っている。見た目を原版に合わせるため同じ順序で呼ぶ。
Color getColorWithHTMLFormat(const std::string& formatstr) {
    int r = 0;
    int g = 0;
    int b = 0;

    getRGBWithHTMLFormat(formatstr, &r, &b, &g);

    return Color(r / 255.0, g / 255.0, b / 255.0, 1.0);
}

// 移植元：NSColor* getTextWindowColorWithHTMLFormat(NSString* formatstr)
Color getTextWindowColorWithHTMLFormat(const std::string& formatstr) {
    int r = 0;
    int g = 0;
    int b = 0;
    int maxp = 0;
    int minp = 0;

    getRGBWithHTMLFormat(formatstr, &r, &b, &g);

    if (r > g) {
        maxp = (r > b) ? r : b;
        minp = (g < b) ? g : b;
    } else {
        maxp = (g > b) ? g : b;
        minp = (r < b) ? r : b;
    }

    return Color((r - minp) / 255.0, (g - minp) / 255.0, (b - minp) / 255.0, (255 - maxp) / 255.0);
}

// 移植元：NSImage* ConvertImagePackedAlpha(NSImage* srcImage)
//   左半分が画像、右半分がマスク（黒＝不透明）のパックドアルファ画像を展開する。
Ptr<Image> ConvertImagePackedAlpha(Image* srcImage) {
    if (!srcImage || !srcImage->bitmap()) return nullptr;

    Ptr<Bitmap> bitmap = srcImage->bitmap()->copy();
    bitmap->applyPackedAlpha();

    auto image = Image::imageWithBitmap(bitmap);
    image->setSize(bitmap->size());
    return image;
}

// 移植元：NSImage* ConvertImageTransrateLeftTop(NSImage* srcImage)
//   左上画素の色を透明色として扱う。
Ptr<Image> ConvertImageTransrateLeftTop(Image* srcImage) {
    if (!srcImage || !srcImage->bitmap()) return nullptr;

    Ptr<Bitmap> bitmap = srcImage->bitmap()->copy();
    bitmap->applyTransparentLeftTop();

    auto image = Image::imageWithBitmap(bitmap);
    image->setSize(bitmap->size());
    return image;
}

// 移植元：NSImage* ConvertImageWithMaskImage(NSImage* srcImage,NSImage* maskImage)
//   MEMO: 原実装はマスク側も srcImage の TIFFRepresentation から作ってしまう
//         バグがあった（maskImage を無視していた）。移植後は意図どおり
//         maskImage を使う（差異として docs/STATUS.md に記載）。
Ptr<Image> ConvertImageWithMaskImage(Image* srcImage, Image* maskImage) {
    if (!srcImage || !srcImage->bitmap() || !maskImage || !maskImage->bitmap()) return nullptr;

    Ptr<Bitmap> bitmap = srcImage->bitmap()->copy();
    bitmap->applyMaskImage(*maskImage->bitmap());

    auto image = Image::imageWithBitmap(bitmap);
    image->setSize(bitmap->size());
    return image;
}

// 移植元：NSBitmapImageRep* blankBitmap(int width,int height)
//   原実装は 24bit（alpha なし）のビットマップを作る。
//   移植後の Bitmap は RGBA8 固定なので、alpha を不透明にしたビットマップを返す。
Ptr<Bitmap> blankBitmap(int width, int height) {
    if (width <= 0 || height <= 0) return Bitmap::create(1, 1, false);
    Ptr<Bitmap> bitmap = Bitmap::create(width, height, false);
    bitmap->fillRect(Rect{Point{0.0, 0.0}, Size{static_cast<double>(width), static_cast<double>(height)}},
                     Color(0, 0, 0, 1), CompositingOperation::Copy);
    return bitmap;
}

// 移植元：NSString* TYTransmodeSymbolFromString(NSString* key)
std::string TYTransmodeSymbolFromString(const std::string& key) {
    // 原実装の対応表そのまま（"mask" は含まれない）
    static const Dictionary dict{
        {"leftup", Value(TYTRANSMODE_LEFTTOP)},
        {"rightup", Value(TYTRANSMODE_RIGHTTOP)},
        {"copy", Value(TYTRANSMODE_COPY)},
        {"alpha", Value(TYTRANSMODE_ALPHA)},
    };

    const Value symbol = dict.objectForKey(lowercase(key));
    return symbol.isNone() ? std::string() : symbol.stringValue();
}

// 移植元：-[NSImage(TYBitmapConvertExtension) convertMonocroWithSample:priority:]
void convertMonocroWithSample(Image& image, const unsigned char* sample, TYNegaPriority priority) {
    // 原実装：priority か sample が指定されているときだけビットマップを用意する
    if (!priority && !sample) {
        return;
    }
    if (!image.bitmap()) {
        return;
    }

    Ptr<Bitmap> bitmap = image.bitmap()->copy();

    if (priority == TYNegaLowPriority) {
        bitmap->negate();
    }
    if (sample) {
        bitmap->monocro(sample);
    }
    if (priority == TYNegaHighPriority) {
        bitmap->negate();
    }

    // 原実装は加工したビットマップを自画像へ描き戻していた。
    // 移植後は同じ結果になるよう表現を差し替える。
    image.addRepresentation(bitmap);
}

// 移植元：-[NSImageRep(TYImageRepUtil) resizeToPixelsSize]
void resizeToPixelsSize(Bitmap& bitmap) {
    bitmap.setSize(Size{static_cast<double>(bitmap.pixelsWide()), static_cast<double>(bitmap.pixelsHigh())});
}

}  // namespace ty
