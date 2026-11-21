// =============================================================================
//  ty/TYArchiver.cpp
//  移植元：source/TYArchiver.m
//
//  TYArchiver.m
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
#include "TYArchiver.h"

#include "TYNsaArchiver.h"
#include "TYSarArchiver.h"
#include "foundation/FileHandle.h"
#include "foundation/Log.h"
#include "foundation/StringUtil.h"

namespace ty {

// 原 +(id)archiverWithContentsOfFile:(NSString*)path
//
// 原実装は
//     [[[self class] alloc] initWithContentsOfFile:path]
// を呼び、基底クラスの -initWithContentsOfFile: が拡張子を見て
// TYSarArchiver / TYNsaArchiver のインスタンスを返す「クラスクラスタ」だった。
// C++ には「初期化メソッドが別クラスのインスタンスを返す」機構が無いため、
// 振り分けをこのファクトリで行う（ヘッダの移植メモの通り）。
Ptr<TYArchiver> TYArchiver::archiverWithContentsOfFile(const std::string& path) {
    /* ファイルの拡張子を取得 */
    const std::string excstr = pathExtension(path);  // 原 [path pathExtension]
    const std::string ext = lowercase(excstr);       // 原 NSCaseInsensitiveSearch 相当

    // 原実装はサブクラスの -initWithContentsOfFile: が nil を返し得た
    // （ファイルが開けない場合）。C++ のコンストラクタは失敗を返せないので、
    // ここで開けるかどうかを確認して同じ「nil（空の Ptr）」を返す。
    if (ext == "sar" || ext == "nsa") {
        FileHandle probe = FileHandle::fileHandleForReadingAtPath(path);
        if (!probe.isOpen()) {
            logf("TYArchiver: cannot open archive file.[%s]", path.c_str());
            return nullptr;
        }
    }

    if (ext == "sar") {
        // sar形式
        return make<TYSarArchiver>(path);
    }
    if (ext == "nsa") {
        // nsa形式
        return make<TYNsaArchiver>(path);
    }

    logf("Tukuyomi is not supporting this type of archive.[%s]", path.c_str());
    return nullptr;
}

// 原 -(id)initWithContentsOfFile:(NSString*)path（基底クラス版）
//
// 基底の初期化ではパスを保持しない（原実装も self を捨てるだけだった）。
TYArchiver::TYArchiver(const std::string& path) { (void)path; }

// 原 -(NSFileHandle*)fileHandleWithPath:(NSString*)aPath length:(int*)length;
FileHandle TYArchiver::fileHandleWithPath(const std::string& aPath, int* length) {
    (void)aPath;
    if (length) *length = 0;
    return FileHandle();  // 原 nil（閉じたハンドル）
}

// 原 -(NSData*)unArchivedFile:(NSString*)address
Data TYArchiver::unArchivedFile(const std::string& address) {
    (void)address;
    return Data();  // 原 nil（空の Data）
}

}  // namespace ty
