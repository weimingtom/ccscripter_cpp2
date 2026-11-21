// =============================================================================
//  ty/TYFileLog.h
//  移植元：source/TYFileLog.h
//
//  TYFileLog.h
//  Tukuyomi
//
//  Created by toveta on Sat Nov 10 2001.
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
#ifndef TY_TYFILELOG_H
#define TY_TYFILELOG_H

#include "Foundation.h"

namespace ty {

// 「一度読んだファイル」を記録するログ（NScrflog.dat）。
// ファイル形式は原実装のまま：1 行目が件数、以降 "ファイル名" を 1 件ずつ。
// ファイル名は SJIS バイト列に 132 の XOR マスクをかけて保存されている。
//
// 移植メモ：
//  - 原 -(id)initWithContentsOfFile: はコンストラクタにした
//    （読み込み失敗時は空のログとして扱う）。
//  - 原 NSMutableSet *logSet は Set（文字列の集合）にした。原実装同様、
//    登録・検索のキーは大文字化したファイル名。
class TYFileLog : public Object {
public:
    // 原 -(id)initWithContentsOfFile:(NSString*)path
    explicit TYFileLog(const std::string& path);

    std::string className() const override { return "TYFileLog"; }

    // 原 -(BOOL)writeToFile:(NSString*)path
    bool writeToFile(const std::string& path);

    // 原 -(void)addTYFileLog:(TYFileLog*)margeLog
    void addTYFileLog(TYFileLog* margeLog);

    // 原 -(void)addLog:(NSString*)filename
    // 内部で大文字化して登録する（原実装と同じ）。
    void addLog(const std::string& filename);

    // 原 -(BOOL)isRead:(NSString*)filename
    bool isRead(const std::string& filename) const;

protected:
    // 原 NSMutableSet *logSet;
    Set logSet;
};

}  // namespace ty

#endif  // TY_TYFILELOG_H
