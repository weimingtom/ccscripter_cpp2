// =============================================================================
//  ty/TYFileLog.cpp
//  移植元：source/TYFileLog.m
//
//  既読ログ（NScrflog.dat）の読み書き。ファイル形式は原実装のまま：
//    1 行目: 件数（ASCII 数字 + '\n'）
//    以降  : "ファイル名" を 1 件ずつ。ファイル名は SJIS バイト列に 132 の
//            XOR マスクをかけたもの。
// =============================================================================
#include "TYFileLog.h"

#include <algorithm>
#include <cstdlib>
#include <string>

#include "TY_NSDataAddtion.h"
#include "foundation/Encoding.h"
#include "foundation/StringUtil.h"

namespace ty {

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

}  // namespace ty
