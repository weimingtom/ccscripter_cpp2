// =============================================================================
//  ty/TYNsaArchiver.h
//  移植元：source/TYNsaArchiver.h
//
//  TYNsaArchiver.h
//  Tukuyomi
//
//  Created by toveta on Sat Oct 13 2001.
//  Copyright (c) 2001 toveta All rights reserved.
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
#ifndef TY_TYNSAARCHIVER_H
#define TY_TYNSAARCHIVER_H

#include "TYNsaArchivedFile.h"
#include "TYSarArchiver.h"

namespace ty {

// 原 typedef enum { ... } TYNsaFileMode;（値はそのまま）
enum TYNsaFileMode {
    TYNormalNsaFileMode,
    TY2TypeNsaFileMode,
    TY3TypeNsaFileMode
};

// NSAアーカイブの管理クラス
//
// 移植メモ：
//  - 原 +(id)archiverWithContentsOfFile: はコメントアウトされており、基底の
//    TYArchiver::archiverWithContentsOfFile() が拡張子を見てこのクラスを生成する。
//  - 原 -(id)initWithContentsOfFile: は SAR の索引読み込みを上書きするため、
//    C++ ではこのクラス専用のコンストラクタとして宣言する
//    （基底の TYSarArchiver の既定コンストラクタを経由する）。
//  - 原 -(id)unArchivedFile: は SPB / LZSS 圧縮の展開を行うため override する。
class TYNsaArchiver : public TYSarArchiver {
public:
    // 原 -(id)initWithContentsOfFile:(NSString*)path // override
    explicit TYNsaArchiver(const std::string& path);

    std::string className() const override { return "TYNsaArchiver"; }

    // 原 +(void)setMode:(TYNsaFileMode)aMode
    // 静的メンバ（原実装はファイル内 static 変数 NsaArchiverMode を書き換える）。
    static void setMode(TYNsaFileMode aMode);

    // SPB圧縮されたBMPの展開をこのメソッドで行う必要がある。
    // 原 -(id)unArchivedFile:(NSString*)address //override
    Data unArchivedFile(const std::string& address) override;
};

}  // namespace ty

#endif  // TY_TYNSAARCHIVER_H
