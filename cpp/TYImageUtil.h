//
//  TYImageUtil.h
//  Tukuyomi
//
//  Created by toveta on Mon Aug 27 2001.
//  Copyright (c) 2001 toveta. All rights reserved.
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

#pragma once //TY_TYIMAGEUTIL_H

#include <cocoa/Cocoa.h>

// Image 操作に役立つ関数郡

// '#rrggbb'形式の文字列からRGBをint型にして取り出す
void getRGBWithHTMLFormat(const std::string& formatstr, int* r, int* g, int* b);

// '#rrggbb'形式の文字列からColorを作成
Color getColorWithHTMLFormat(const std::string& formatstr);

// '#rrggbb'形式の文字列から、textWindowのColorを作成
Color getTextWindowColorWithHTMLFormat(const std::string& formatstr);

// タグで指定した透過形式に画像を加工して返す
Ptr<Image> ConvertImagePackedAlpha(Image* srcImage);
Ptr<Image> ConvertImageTransrateLeftTop(Image* srcImage);
Ptr<Image> ConvertImageWithMaskImage(Image* srcImage, Image* maskImage);


Ptr<Bitmap> blankBitmap(int width, int height);

std::string TYTransmodeSymbolFromString(const std::string& key);
inline const std::string TYTRANSMODE_LEFTTOP = "l";
inline const std::string TYTRANSMODE_RIGHTTOP = "r";
inline const std::string TYTRANSMODE_COPY = "c";
inline const std::string TYTRANSMODE_ALPHA = "a";
inline const std::string TYTRANSMODE_MASK = "m";

inline const std::string DEFAULT_TRANSMODE = "l";

enum TYNegaPriority {
    TYNoNegaPriority = 0,
    TYNegaLowPriority = 1,
    TYNegaHighPriority = 2
};

void convertMonocroWithSample(Image& image, const unsigned char* sample, TYNegaPriority priority);

void resizeToPixelsSize(Bitmap& bitmap);

