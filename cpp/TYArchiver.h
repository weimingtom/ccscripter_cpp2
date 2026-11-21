// =============================================================================
//  ty/TYArchiver.h
//  移植元：source/TYArchiver.h
//
//  TYArchiver.h
//  Tukuyomi
//
//  Created by toveta on Wed Aug 22 2001.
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
#ifndef TY_TYARCHIVER_H
#define TY_TYARCHIVER_H

#include "Foundation.h"

namespace ty {

/* SAR,NSAのクラスクラスタ　*/
/* 要はこのクラスの初期化メソッドが適切なサブクラスのインスタンスを返してくれるわけさ　*/
//
// 移植メモ：
//  - 原 +archiverWithContentsOfFile: はクラスクラスタのファクトリなので
//    static Ptr<TYArchiver> archiverWithContentsOfFile(const std::string& path) にした。
//    拡張子（.sar / .nsa、大文字小文字無視）を見て TYSarArchiver / TYNsaArchiver を
//    生成する。未対応の拡張子なら空の Ptr（原 nil）を返す。
//    生成の実体は TYArchiver.cpp が TYSarArchiver.h / TYNsaArchiver.h を
//    インクルードして行う（このヘッダはそれらに依存しない）。
//  - 原 -(id)initWithContentsOfFile: は「失敗して nil を返し得る」初期化メソッドで、
//    さらにクラスクラスタの振り分けを行うため、protected なコンストラクタにした。
//    利用側は必ず archiverWithContentsOfFile() を使うこと。
class TYArchiver : public Object {
public:
    std::string className() const override { return "TYArchiver"; }

    // 原 +(id)archiverWithContentsOfFile:(NSString*)path
    static Ptr<TYArchiver> archiverWithContentsOfFile(const std::string& path);

    // 原 -(NSFileHandle*)fileHandleWithPath:(NSString*)aPath length:(int*)length
    // アーカイブ内の aPath を指すハンドルを、データ開始位置まで seek して返す。
    // 見つからない場合は「閉じたハンドル」（isOpen() == false、原 nil）を返す。
    virtual FileHandle fileHandleWithPath(const std::string& aPath, int* length);

    // 原 -(NSData*)unArchivedFile:(NSString*)address
    // アーカイブ内のファイル内容を返す。失敗は空の Data（原 nil）。
    virtual Data unArchivedFile(const std::string& address);

protected:
    TYArchiver() = default;

    // 原 -(id)initWithContentsOfFile:(NSString*)path
    // 基底クラスでは何もせず、未対応形式の判定はファクトリが行う
    // （原実装も基底の初期化ではパスを保持しない）。
    explicit TYArchiver(const std::string& path);
};

}  // namespace ty

#endif  // TY_TYARCHIVER_H
