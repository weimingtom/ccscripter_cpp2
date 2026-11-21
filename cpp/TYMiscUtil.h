// =============================================================================
//  ty/TYMiscUtil.h
//  移植元：source/TYMiscUtil.h
//
//  TYMiscUtil.h
//  Tukuyomi
//
//  Created by toveta on Wed Sep 26 2001.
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
#ifndef TY_TYMISCUTIL_H
#define TY_TYMISCUTIL_H

#include "Foundation.h"

namespace ty {

// 原 extern BOOL scanIntAndLengthFromString(NSString*,int*,int*)
// 文字列の先頭から連続する数字を取り出し、値と「数字部分の文字数」を返す。
bool scanIntAndLengthFromString(const std::string& source, int* value, int* length);

// 原 extern NSString *getAppDirectory(void)
// 実行ファイルのあるディレクトリ（原 [NSBundle mainBundle] の親）。
std::string getAppDirectory();

// 原 extern NSString* winPathToUnix(NSString*)
// パスの区切り "\" を "/" に変換する。
std::string winPathToUnix(const std::string& path);

// 原 extern void setNScrRootDirectory(NSString*) / extern NSString* getNScrRootDirectory(void)
// NScr のルートディレクトリ（未設定時は getAppDirectory()）。
void setNScrRootDirectory(const std::string& directory);
std::string getNScrRootDirectory();

// 原 extern int TYRandom(int,int)  min 以上 max 以下の乱数。
int TYRandom(int min, int max);

// 原 extern NSString* TYWideCharDecimalString(int)
// 原 extern NSString* TYWideCharDecimalStringWithString(NSString*)
// 数字列を環境依存の全角数字（原 NSLocalizedString）に置き換える。
// 移植後は全角数字への変換表を .cpp 側で持ち、同じ結果になるようにする。
std::string TYWideCharDecimalString(int aInt);
std::string TYWideCharDecimalStringWithString(const std::string& decStr);

// -----------------------------------------------------------------------------
//  原ファイルのカテゴリ（C++ ではカテゴリを作らず自由関数にする）
// -----------------------------------------------------------------------------

// 原 @interface NSCharacterSet (TYScriptUtility)  +(id)varNameCharacterSet
// 英数字 + アンダーライン。スクリプトの変数名に使える文字集合。
CharacterSet varNameCharacterSet();

// 原 @interface NSArray (TYSubArray)  -(id)subarrayFromIndex:(unsigned int)aInt
// aInt 番目以降の部分配列（原 -subarrayWithRange: 相当）。
Array subarrayFromIndex(const Array& array, unsigned int aInt);

// 原 @interface NSDictionary (TYDictionarySort)
//     -(id)objectsSortedByKeyUsingSelector:(SEL)comparator
// キーで昇順ソートした値の配列を返す。SEL は移植しないため、比較は
// キー文字列の昇順（原 @selector(compare:) と同じ）に固定する。
Array objectsSortedByKeyUsingSelector(const Dictionary& dictionary);

}  // namespace ty

#endif  // TY_TYMISCUTIL_H
