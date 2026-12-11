//
//  TYStringImage.m
//  Tukuyomi
//
//  Created by toveta on Wed May 08 2002.
//  Copyright (c) 2001 toveta All rights reserved.
//
/*
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR 
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. 
 * IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE FOR ANY 
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND 
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT 
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF 
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "TYStringImage.h"

#include <string>
#include <vector>

#include "TYStageManager.h"  // 原 #import "TYStageManager.h"（SHADOW_TICKNESS）

namespace {

// 原 +initialize の static NSLayoutManager *layoutManager;
//   テキストコンテナはサイズ 0（原 initWithContainerSize:NSZeroSize）で良い。
//   NSTextStorage 側の登録は LayoutManager::replaceTextStorage() で都度行う。
LayoutManager& sharedLayoutManager() {
    static Ptr<LayoutManager> manager;
    if (!manager) {
        manager = make<LayoutManager>();
        manager->addTextContainer(make<TextContainer>(zeroSize()));
    }
    return *manager;
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 +(NSArray*)imagesWithString:attributes:colors:fontHeight:fontWidth:interval:shadow:
// -----------------------------------------------------------------------------
std::vector<Ptr<Image>> TYStringImage::imagesWithString(const std::string& aStr,
                                                       const Dictionary& attributes,
                                                       const std::vector<Color>& colorsArray,
                                                       int fontHeight, int fontWidth, int interval,
                                                       bool shadow) {
    std::vector<Ptr<Image>> array;
    LayoutManager& layoutManager = sharedLayoutManager();

    // 原 if(!aStr || ![aStr length]) の分岐。空文字列なら 1x1 のイメージを返す。
    const int len = charCount(aStr);
    if (len <= 0) {
        array.push_back(Image::imageWithSize(Size{1.0, 1.0}));
        return array;
    }

    // 原 attDict = [attributes mutableCopy] 相当。属性辞書からフォントを取り出し、
    // フォントサイズを fontWidth/fontHeight の大きい方に合わせる。
    TextAttributes attDict = TextAttributes::fromDictionary(attributes);
    Font font = Font::fontWithName(attDict.font.fontName(),
                                   (fontWidth > fontHeight) ? static_cast<double>(fontWidth)
                                                            : static_cast<double>(fontHeight));
    attDict.font = font;

    // 原 storage = [[NSTextStorage alloc] initWithString:aStr attributes:attDict]
    Ptr<TextStorage> storage = make<TextStorage>(aStr, attDict);

    // --- サイズ計算 ---------------------------------------------------------
    layoutManager.replaceTextStorage(storage);

    char32_t glyph = layoutManager.glyphAtIndex(0);
    Rect bRect = font.boundingRectForGlyph(glyph);
    Point offset = bRect.origin;

    // 原 offset.y = [ font descender ]（Cocoa の descender は負値）
    offset.y = -font.descent();
    const double height = font.ascent();

    glyph = layoutManager.glyphAtIndex(len - 1);
    bRect = font.boundingRectForGlyph(glyph);
    Size imageSize{(fontWidth + interval) * static_cast<double>(len - 1) + bRect.size.width +
                       bRect.origin.x + ((offset.x < 0.0) ? -1.0 * offset.x : 0.0),
                   height + ((offset.y < 0.0) ? -1.0 * offset.y : 0.0)};

    // サイズ 0 以下（空白文字だけだった場合など）対策
    if (imageSize.width <= 0.0) imageSize.width = 1.0;
    if (imageSize.height <= 0.0) imageSize.height = 1.0;

    // イメージ作成（描画位置は反転した offset を使う）
    offset.x *= -1.0;
    offset.y *= -1.0;

    const size_t cnt = colorsArray.size();

    for (size_t i = 0; i < cnt; ++i) {
        // 原 [ storage addAttribute:NSForegroundColorAttributeName value:... range:全体 ]
        TextAttributes charAttributes = attDict;
        charAttributes.foregroundColor = colorsArray[i];

        // 影は原実装と同じく一時属性（前景色 = 黒）で描く。
        TextAttributes shadowAttributes = charAttributes;
        shadowAttributes.foregroundColor = Color::blackColor();

        Ptr<Image> newImage = Image::imageWithSize(imageSize);
        newImage->lockFocus();

        for (int j = 0; j < len; ++j) {
            // 原 subStorage = 1 文字分の attributedSubstringFromRange:
            Ptr<TextStorage> subStorage =
                make<TextStorage>(charsInRange(aStr, makeRange(j, 1)), charAttributes);
            layoutManager.replaceTextStorage(subStorage);
            Range actRange = layoutManager.glyphRangeForCharacterRange(makeRange(0, 1));

            if (shadow) {
                // 原 addTemporaryAttributes:tempAttDict forCharacterRange:firstCharRange
                //   → 黒で (+SHADOW_TICKNESS, -SHADOW_TICKNESS) だけずらして描く。
                Ptr<TextStorage> shadowStorage =
                    make<TextStorage>(charsInRange(aStr, makeRange(j, 1)), shadowAttributes);
                layoutManager.replaceTextStorage(shadowStorage);
                layoutManager.drawGlyphsForGlyphRange(
                    actRange,
                    makePoint(offset.x + (fontWidth + interval) * static_cast<double>(j) +
                                  static_cast<double>(SHADOW_TICKNESS),
                              offset.y - static_cast<double>(SHADOW_TICKNESS)));
                layoutManager.replaceTextStorage(subStorage);
            }

            layoutManager.drawGlyphsForGlyphRange(
                actRange,
                makePoint(offset.x + (fontWidth + interval) * static_cast<double>(j), offset.y));
        }

        newImage->unlockFocus();

        // 原 newImage = [[self class] alloc] initWithImage:newImage size:imageSize offset:offset]
        array.push_back(make<TYStringImage>(newImage, imageSize, offset));
    }

    return array;
}

// -----------------------------------------------------------------------------
// 原 -(id)initWithImage:size:offset:
// -----------------------------------------------------------------------------
TYStringImage::TYStringImage(Ptr<Image> aImage, Size aSize, Point point) : image(std::move(aImage)) {
    // 原は NSObject のラッパーだったが、移植後は Image 派生のため実体を共有する。
    if (image) addRepresentation(image->bitmap());

    setSize(aSize);  // 原 size = aSize

    origin_ = point;
    origin_.x *= -1.0;
    origin_.y *= -1.0;
}

// -----------------------------------------------------------------------------
// 原 -(void)setOriginByValue:(NSValue*)pointValue
// -----------------------------------------------------------------------------
void TYStringImage::setOriginByValue(const Value& pointValue) {
    // 原 [ pointValue getValue:&origin ]
    origin_ = pointValue.pointValue();
}

// -----------------------------------------------------------------------------
// 描画（origin を加算して内部イメージへ転送する）
// -----------------------------------------------------------------------------
void TYStringImage::compositeToPoint(Point point, CompositingOperation op) {
    point.x += origin_.x;
    point.y += origin_.y;

    if (image) image->compositeToPoint(point, op);
}

void TYStringImage::compositeToPointFromRect(Point point, Rect fromRect, CompositingOperation op) {
    point.x += origin_.x;
    point.y += origin_.y;

    if (image) image->compositeToPointFromRect(point, fromRect, op);
}

void TYStringImage::dissolveToPoint(Point point, double fraction) {
    point.x += origin_.x;
    point.y += origin_.y;

    if (image) image->dissolveToPoint(point, fraction);
}

// 原実装では未実装（コメントアウトされていた -drawInRect:...）。
// ヘッダで宣言されているため、compositeToPointFromRect: と同じ規則で実装する。
void TYStringImage::drawInRect(Rect inRect, Rect fromRect, CompositingOperation op,
                               double fraction) {
    inRect.origin.x += origin_.x;
    inRect.origin.y += origin_.y;

    if (image) image->drawInRect(inRect, fromRect, op, fraction);
}
