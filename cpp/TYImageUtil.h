// =============================================================================
//  ty/TYImageUtil.h
//  移植元：source/TYImageUtil.h
//
//  TYImageUtil.h
//  Tukuyomi
//
//  Created by toveta on Mon Aug 27 2001.
//  Copyright (c) 2001 toveta. All rights reserved.
// =============================================================================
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
 * THIS SOFTWARE IS PROVIDED BY toveta ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL toveta OR CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#ifndef TY_TYIMAGEUTIL_H
#define TY_TYIMAGEUTIL_H

#include "Foundation.h"

namespace ty {

// Image 操作に役立つ関数郡
//
// 移植メモ：
//  - 原ファイルは自由関数（extern）と NSImage / NSBitmapImageRep / NSImageRep の
//    カテゴリで構成されていた。C++ ではカテゴリを作らず、すべて名前空間 ty の
//    自由関数にする（第一引数が対象オブジェクト）。
//  - 画像を新規に生成して返す関数の戻り値は Ptr<Image> / Ptr<Bitmap>（所有）、
//    入力は非所有参照の Image* にした。

// '#rrggbb'形式の文字列からRGBをint型にして取り出す
void getRGBWithHTMLFormat(const std::string& formatstr, int* r, int* g, int* b);

// '#rrggbb'形式の文字列からColorを作成
// 注意：原実装は getRGBWithHTMLFormat の g と b を入れ替えて受け取っている
// （原コードのまま移植する。見た目の色が原版と一致することを優先）。
Color getColorWithHTMLFormat(const std::string& formatstr);

// '#rrggbb'形式の文字列から、textWindowのColorを作成
Color getTextWindowColorWithHTMLFormat(const std::string& formatstr);

// タグで指定した透過形式に画像を加工して返す
Ptr<Image> ConvertImagePackedAlpha(Image* srcImage);
Ptr<Image> ConvertImageTransrateLeftTop(Image* srcImage);
Ptr<Image> ConvertImageWithMaskImage(Image* srcImage, Image* maskImage);

// 24bit Bitmapを作って返す。
// 移植後の Bitmap は RGBA8 固定なので、alpha を不透明にしたビットマップを返す。
Ptr<Bitmap> blankBitmap(int width, int height);

// 透過モード名（"leftup" など）を 1 文字のシンボルに変換する。未知なら空文字列。
// 対応表は原実装のまま：leftup -> "l" / rightup -> "r" / copy -> "c" / alpha -> "a"。
// "mask" は表に無い（原実装も変換しない）。
std::string TYTransmodeSymbolFromString(const std::string& key);

// 原 #define TYTRANSMODE_*
inline const std::string TYTRANSMODE_LEFTTOP = "l";
inline const std::string TYTRANSMODE_RIGHTTOP = "r";
inline const std::string TYTRANSMODE_COPY = "c";
inline const std::string TYTRANSMODE_ALPHA = "a";
inline const std::string TYTRANSMODE_MASK = "m";

inline const std::string DEFAULT_TRANSMODE = "l";

// 原 typedef enum { ... } TYNegaPriority;（値はそのまま）
enum TYNegaPriority {
    TYNoNegaPriority = 0,
    TYNegaLowPriority = 1,
    TYNegaHighPriority = 2
};

// -----------------------------------------------------------------------------
//  原 @interface NSImage (TYBitmapConvertExtension)
//      -(void)convertMonocroWithSample:(const unsigned char *)sample
//                              priority:(TYNegaPriority)priority
//
//  sample は 3 バイトの LUT（RGB それぞれの係数、nullptr 可）。
//  priority が TYNegaLowPriority なら単色化の前に、TYNegaHighPriority なら
//  単色化の後にネガ反転する（原実装と同じ順序）。
// -----------------------------------------------------------------------------
void convertMonocroWithSample(Image& image, const unsigned char* sample, TYNegaPriority priority);

// -----------------------------------------------------------------------------
//  原 @interface NSBitmapImageRep (TYBitmapConvertExtension)
//      -(void)monocro:(const unsigned char *)sample;
//      -(void)nega;
//  は Bitmap のメンバとして移植済み（ty/foundation/Bitmap.h）：
//      Bitmap::monocro(const unsigned char* sample);
//      Bitmap::negate();          // 原 -nega
//  ここでは再宣言しない。
//
//  原 @interface NSBitmapImageRep (TYBitmapDivideExtension)
//      -(NSArray*)horizontalDivide:(int)count;
//  も Bitmap のメンバとして移植済み：
//      void Bitmap::divideHorizontally(int count, std::vector<Ptr<Bitmap>>* out) const;
//  ここでは再宣言しない。
//
//  原 @interface NSImageRep (TYImageRepUtil)
//      -(void)resizeToPixelsSize;
//  は Bitmap に未移植なので自由関数として用意する（setSize(pixelsWide, pixelsHigh) 相当）。
// -----------------------------------------------------------------------------
void resizeToPixelsSize(Bitmap& bitmap);

}  // namespace ty

#endif  // TY_TYIMAGEUTIL_H
