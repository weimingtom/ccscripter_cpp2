// =============================================================================
//  ty/TYEffectPatternMap.cpp
//  移植元：source/TYEffectPatternMap.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  マスクパターン（エフェクト用）。パターンはビットマップファイルで、
//  各画素の R 成分だけを 1 画素 1 バイトに詰め直した表にする。
//  原実装は NSBitmapImageRep をそのまま読み、24bit / 32bit 以外なら
//  NSImage 経由で 32bit に描き直してから取り出していた。移植後の Bitmap は
//  常に RGBA8（32bit）なので本来この分岐は通らないが、原実装と同じ手順を
//  防御的に残してある（Image への描き直し＝Bitmap::blit の Copy）。
//
//  パターン表の使い方は TYPatternFadeGenerater / TYPatternCrossFadeGenerater
//  を参照（patternptr[pixelsWide * ph + pw]）。
// =============================================================================
#include "TYEffectPatternMap.h"

#include <cstddef>

namespace ty {

// -----------------------------------------------------------------------------
// 原 -(id)initWithBitmap:(NSBitmapImageRep*)bitmap
// -----------------------------------------------------------------------------
TYEffectPatternMap::TYEffectPatternMap(Ptr<Bitmap> bitmap) {
    if (!bitmap || !bitmap->isValid()) {
        // 原実装は nil メッセージで 0 サイズのままになる
        return;
    }

    pixelsWide_ = static_cast<unsigned int>(bitmap->pixelsWide());
    pixelsHigh_ = static_cast<unsigned int>(bitmap->pixelsHigh());
    const size_t pixelSize = static_cast<size_t>(pixelsWide_) * static_cast<size_t>(pixelsHigh_);
    mapData = Data(pixelSize);

    const Bitmap* source = bitmap.get();
    // 24/32bit 以外なら描き直してから取り出す（原実装と同じ手順）
    Ptr<Bitmap> converted;
    if (bitmap->bitsPerPixel() != 24 && bitmap->bitsPerPixel() != 32) {
        converted = Bitmap::create(bitmap->pixelsWide(), bitmap->pixelsHigh(), bitmap->hasAlpha());
        converted->blit(*bitmap, zeroPoint(), Rect{Point{0.0, 0.0}, bitmap->size()},
                        CompositingOperation::Copy);
        source = converted.get();
    }

    unsigned char* dp = mapData.mutableBytes();
    const unsigned char* bp = source->bitmapData();
    if (!dp || !bp) return;

    // 原 d = [ bitmap bitsPerPixel ]; d >>= 3;（＝1 画素あたりのバイト数）
    int d = source->bitsPerPixel();
    d >>= 3;
    if (d <= 0) return;

    for (size_t i = 0; i < pixelSize; i++) {
        *dp = *bp;
        dp++;
        bp += d;
    }
}

// -----------------------------------------------------------------------------
// 原 -(const unsigned char*)patternMapData
// -----------------------------------------------------------------------------
const unsigned char* TYEffectPatternMap::patternMapData() const { return mapData.bytes(); }

}  // namespace ty
