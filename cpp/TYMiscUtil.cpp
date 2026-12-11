//
//  TYMiscUtil.m
//  Tukuyomi
//
//  Created by toveta on Wed Sep 26 2001.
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

#include "TYMiscUtil.h"

#include <algorithm>
#include <cstdlib>
#include <random>
#include <string>

#include "foundation/CharacterSet.h"
#include "foundation/FileManager.h"
#include "foundation/Scanner.h"
#include "foundation/StringUtil.h"

namespace {

// NScr のルートディレクトリ（原 static NSString* StrNScrRootDir）
std::string& nscrRootDirectoryStorage() {
    static std::string directory;
    return directory;
}

std::mt19937& randomEngine() {
    static std::mt19937 engine{std::random_device{}()};
    return engine;
}

}  // namespace

// 移植元：BOOL scanIntAndLengthFromString(NSString* aSource,int* value,int* length)
//   文字列の先頭から連続する数字を取り出し、値と「数字部分の文字数」を返す。
bool scanIntAndLengthFromString(const std::string& source, int* value, int* length) {
    Scanner scanner(source);
    std::string scanned;
    const bool result = scanner.scanCharactersFromSet(CharacterSet::decimalDigitCharacterSet(), &scanned);

    if (result) {
        if (value) *value = intValue(scanned);
        if (length) *length = charCount(scanned);
    }
    return result;
}

// 移植元：NSString* getAppDirectory(void)
//   原実装は [NSBundle mainBundle].bundlePath の親ディレクトリ。
//   移植後は実行ファイルのあるディレクトリ（file::applicationDirectory）。
std::string getAppDirectory() { return file::applicationDirectory(); }

// 移植元：void setNScrRootDirectory(NSString*) / NSString* getNScrRootDirectory(void)
void setNScrRootDirectory(const std::string& directory) { nscrRootDirectoryStorage() = directory; }

std::string getNScrRootDirectory() {
    const std::string& root = nscrRootDirectoryStorage();
    return root.empty() ? getAppDirectory() : root;
}

// 移植元：NSString* winPathToUnix(NSString* str)
//   パスの区切り "\" を "/" に変換する。
std::string winPathToUnix(const std::string& path) {
    std::string converted = path;
    std::replace(converted.begin(), converted.end(), '\\', '/');
    return converted;
}

// 移植元：int TYRandom(int min,int max)
//   min 以上 max 以下の乱数。
int TYRandom(int min, int max) {
    if (max <= min) return min;
    const int range = max - min + 1;
    // 原実装: (int)((max-min+1) * (double)random() / ((double)RAND_MAX + 1.0)) + min
    std::uniform_int_distribution<int> distribution(0, range - 1);
    return distribution(randomEngine()) + min;
}

// 移植元：NSString* TYWideCharDecimalString(int aInt)
std::string TYWideCharDecimalString(int aInt) {
    return TYWideCharDecimalStringWithString(std::to_string(aInt));
}

// 移植元：NSString* TYWideCharDecimalStringWithString(NSString *decStr)
//   原実装は NSLocalizedString で 1 文字ずつ置き換えていた（日本語環境では全角数字）。
//   移植後は全角数字への変換表を直接持つ（ロケール非依存）。
std::string TYWideCharDecimalStringWithString(const std::string& decStr) {
    std::string result;
    result.reserve(decStr.size() * 3);
    for (char32_t c : codepoints(decStr)) {
        if (c >= U'0' && c <= U'9') {
            result += utf8FromCodepoint(static_cast<char32_t>(U'０' + (c - U'0')));
        } else {
            result += utf8FromCodepoint(c);
        }
    }
    return result;
}

// 移植元：+[NSCharacterSet(TYScriptUtility) varNameCharacterSet]
//   英数字 + アンダーライン。スクリプトの変数名に使える文字集合。
CharacterSet varNameCharacterSet() {
    CharacterSet set = CharacterSet::alphanumericCharacterSet();
    set.addCharactersInString("_");
    return set;
}

// 移植元：-[NSArray(TYSubArray) subarrayFromIndex:]
//   aInt 番目以降の部分配列（原 -subarrayWithRange: 相当）。
Array subarrayFromIndex(const Array& array, unsigned int aInt) {
    const int count = static_cast<int>(array.count());
    TY_ASSERT(count > static_cast<int>(aInt), "Array Index over flow");

    Range range;
    range.location = static_cast<int>(aInt);
    range.length = count - static_cast<int>(aInt);
    return array.subarrayWithRange(range);
}

// 移植元：-[NSDictionary(TYDictionarySort) objectsSortedByKeyUsingSelector:]
//   キーで昇順ソートした値の配列を返す（辞書は常にキー順なので値の順で返す）。
Array objectsSortedByKeyUsingSelector(const Dictionary& dictionary) {
    return dictionary.allValues();
}
