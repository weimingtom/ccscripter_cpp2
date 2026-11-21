// =============================================================================
//  ty/TY-NSStringAddition.h
//  移植元：source/TY-NSStringAddition.h
//
//  TY-NSStringAddition.h
//  Tukuyomi
//
//  Created by toveta on Tue Sep 25 2001.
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
#ifndef TY_TY_NSSTRINGADDITION_H
#define TY_TY_NSSTRINGADDITION_H

// =============================================================================
//  移植メモ（このヘッダはコメントのみ。宣言は持たない）
//
//  原ファイルは NSString のカテゴリ TY_NSStringAddition だった。
//
//      // Mac OS X日本語環境のデフォルトエンコーディングを使用していると
//      // 機種依存文字で死ぬので。主にそのへんをなんとかする拡張
//      @interface NSString (TY_NSStringAddition)
//      +(NSString*)stringWithCSJISString:(const char*)cString;
//      +(NSString*)stringWithCSJISString:(const char*)cString length:(unsigned int)aInt;
//      -(const char*)cSJISString;
//      -(NSMutableData*)getCSJISData;
//      -(NSData*)sjisData;
//      -(unsigned)cSJISStringLength;
//      -(void)getCSJISString:(char *)buffer;
//      -(NSString*)substringSJISRange:(NSRange)range;
//      @end
//
//      extern NSString* getBackSlashString();
//
//  C++ ではカテゴリを作らず、std::string を引数に取る自由関数として
//  ty/foundation/Encoding.h に移植済みである。対応は次の通り。
//
//      原 +stringWithCSJISString:                 -> ty::stringWithCSJISString(const char*)
//      原 +stringWithCSJISString:length:          -> ty::stringWithCSJISString(const char*, unsigned int)
//      原 -cSJISString                            -> ty::cSJISString(const std::string&)
//      原 -getCSJISData                           -> ty::getCSJISData(const std::string&)  // Data
//      原 -sjisData                               -> ty::sjisData(const std::string&)      // Data
//      原 -cSJISStringLength                      -> ty::cSJISStringLength(const std::string&)
//      原 -getCSJISString:                        -> ty::getCSJISString(const std::string&, char*)
//      原 -substringSJISRange:                    -> ty::substringSJISRange(const std::string&, Range)
//      原 getBackSlashString()                    -> ty::getBackSlashString()
//
//  これらはいずれも ty/foundation/Encoding.h で宣言済みなので、このヘッダでは
//  再宣言しない（二重宣言を避ける）。利用側は ty/Foundation.h か
//  ty/foundation/Encoding.h をインクルードすること。
//
//  移植上の注意：
//   - 内部表現は常に UTF-8。SJIS 変換はファイル入出力の境界でのみ行う。
//   - 原 -substringSJISRange: は SJIS バイト範囲で切り出していたが、移植後は
//     文字単位の範囲に読み替えて動作する（Encoding.h のコメント参照）。
// =============================================================================

#endif  // TY_TY_NSSTRINGADDITION_H
