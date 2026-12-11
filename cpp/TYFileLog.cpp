//
//  TYFileLog.m
//  Tukuyomi
//
//  Created by toveta on Sat Nov 10 2001.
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

#include "TYFileLog.h"

#include <algorithm>
#include <cstdlib>
#include <string>

#include "TY_NSDataAddtion.h"
#include "foundation/Encoding.h"
#include "foundation/StringUtil.h"

namespace {
// NScrflog.dat の XOR マスク値（原実装のマジックナンバー）
constexpr unsigned char kLogMaskCode = 132;
}  // namespace

// 移植元：-(id)initWithContentsOfFile:(NSString*)path
TYFileLog::TYFileLog(const std::string& path) {
    // MEMO:ここでログを書き出すディレクトリの書き込み権限チェックを入れる。
    const Data data = Data::withContentsOfFile(path);
    if (data.isNone()) {
        return;
    }

    const uint8_t* bytes = data.bytes();
    const size_t length = data.length();
    size_t pos = 0;

    // 1 行目：件数
    const size_t countStart = pos;
    while (pos < length && bytes[pos] != 0x0a) {
        ++pos;
    }
    int fileNum = 0;
    if (pos > countStart) {
        const std::string countText(reinterpret_cast<const char*>(bytes + countStart), pos - countStart);
        fileNum = static_cast<int>(std::strtol(countText.c_str(), nullptr, 10));
    }
    if (pos < length) {
        ++pos;  // '\n' を読み飛ばす
    }

    for (int i = 0; i < fileNum; ++i) {
        if (pos >= length || bytes[pos] != '"') {
            break;
        }
        ++pos;

        Data bufData;
        while (pos < length && bytes[pos] != '"') {
            bufData.appendByte(bytes[pos]);
            ++pos;
        }
        if (pos < length) {
            ++pos;  // 閉じ引用符
        }

        // XOR マスクをかけられているので戻す
        XORMaskToAllBytes(bufData, kLogMaskCode);

        const std::string filename = sjisToUtf8(bufData.asString());
        logSet.addObject(Value(uppercase(filename)));
    }
}

// 移植元：-(BOOL)writeToFile:(NSString*)path
bool TYFileLog::writeToFile(const std::string& path) {
    Data writeData;

    const int count = static_cast<int>(logSet.count());
    const std::string numbuf = std::to_string(count) + "\n";
    writeData.appendBytes(numbuf.data(), numbuf.size());

    // 原実装は NSMutableSet の列挙順（不定）で書いていた。
    // 移植後は再現性のためファイル名順に書く（読み込み側に順序依存はない）。
    std::vector<std::string> names;
    names.reserve(logSet.count());
    for (const Value& value : logSet) {
        names.push_back(value.stringValue());
    }
    std::sort(names.begin(), names.end());

    for (const std::string& name : names) {
        writeData.appendBytes("\"", 1);
        Data data = sjisData(name);
        XORMaskToAllBytes(data, kLogMaskCode);
        writeData.appendData(data);
        writeData.appendBytes("\"", 1);
    }

    return writeData.writeToFile(path, true);
}

// 移植元：-(void)addTYFileLog:(TYFileLog*)margeLog
void TYFileLog::addTYFileLog(TYFileLog* margeLog) {
    if (!margeLog) return;
    logSet.unionSet(margeLog->logSet);
}

// 移植元：-(void)addLog:(NSString*)filename
void TYFileLog::addLog(const std::string& filename) {
    logSet.addObject(Value(uppercase(filename)));
}

// 移植元：-(BOOL)isRead:(NSString*)filename
bool TYFileLog::isRead(const std::string& filename) const {
    return logSet.containsObject(Value(uppercase(filename)));
}
