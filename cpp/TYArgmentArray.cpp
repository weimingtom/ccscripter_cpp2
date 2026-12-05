//
//  TYArgmentArray.m
//  Tukuyomi
//
//  Created by toveta on Wed Oct 30 2002.
//  Copyright (c) 2002 toveta All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR 
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. 
 * IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE FOR ANY 
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND 
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT 
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF 
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "TYArgmentArray.h"

#include <cctype>
#include <cstring>
#include <string>

#include "TYAliasArgment.h"
#include "TYConstStringArgment.h"
#include "TYDigitArgment.h"

namespace ty {

namespace {

// -----------------------------------------------------------------------------
// 原ファイル冒頭のマクロ（gnscripter からコピペ(ぉ)）
//   #define myisdigit(c)   ((c) >= '0' && (c) <= '9')
//   #define myishexdigit(c) ...
//   #define myisalpha(c)   ((c) >= 'a' && (c) <= 'z' || ... || (c) == '_')
//   #define myisalnum(c)   (myisdigit(c) || myisalpha(c))
// 引数は char なので符号拡張を避けるため unsigned char に直してから判定する。
// -----------------------------------------------------------------------------
bool myIsDigit(char c) { return c >= '0' && c <= '9'; }

bool myIsAlpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool myIsAlnum(char c) { return myIsDigit(c) || myIsAlpha(c); }

// 原 typedef enum { TYNoArgContext=-1, ... } TYArgContext
enum TYArgContext {
    TYNoArgContext = -1,
    TYUndefinedArgContext,
    TYOperandArgContext,
    TYStringArgContext,
    TYIntergerArgContext,
    TYSeparaterArgContext,
    TYChainArgContext,
};

int getItem(const char** ptr, std::string& buffer);
int getVarArg(const char** ptr, std::string& buffer);
void spaceSkip(const char** ptr);

// 空白判定（原 isspace(**ptr)。符号拡張を避けるため unsigned char 経由）
bool isSpaceChar(char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; }
bool isDigitChar(char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; }
bool isAlphaChar(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0; }

// -----------------------------------------------------------------------------
// 原 static int get_item(char** ptr, char* buffer)
//   buffer は NUL 終端の C 文字列だったが、移植後は std::string へ追記する。
// -----------------------------------------------------------------------------
int getItem(const char** ptr, std::string& buffer) {
    int context = TYUndefinedArgContext;

    if (**ptr == '%') {
        context = TYIntergerArgContext;
        getVarArg(ptr, buffer);
        return context;
    } else if (**ptr == '$') {
        context = TYStringArgContext;
        getVarArg(ptr, buffer);
        return context;
    } else if (**ptr == '"') {
        context = TYStringArgContext;
        buffer += **ptr; (*ptr)++;
        while (**ptr && **ptr != '"') {
            buffer += **ptr;
            (*ptr)++;
        }
        // 閉じ引用符（行末に達している場合は NUL。原文はそのままコピーしていた）
        if (**ptr) {
            buffer += **ptr;
            (*ptr)++;
        }
        return context;
    } else if (**ptr == '(') {
        // MEMO (string) string string 構文に対応
        std::string strbuffer;
        context = TYStringArgContext;

        buffer += **ptr;
        (*ptr)++;
        while (**ptr && isSpaceChar(**ptr)) {
            buffer += **ptr;
            (*ptr)++;
        }
        getItem(ptr, strbuffer);
        buffer += strbuffer;
        while (**ptr && isSpaceChar(**ptr)) {
            buffer += **ptr;
            (*ptr)++;
        }
        if (**ptr) {
            buffer += **ptr;
            (*ptr)++;
        }
        // second
        while (**ptr && isSpaceChar(**ptr)) {
            buffer += **ptr;
            (*ptr)++;
        }
        strbuffer.clear();
        getItem(ptr, strbuffer);
        strbuffer += ' ';  // Obj-C のパーサで楽するために必ずスペースを追加
        buffer += strbuffer;
        // third
        while (**ptr && isSpaceChar(**ptr)) {
            buffer += **ptr;
            (*ptr)++;
        }
        strbuffer.clear();
        getItem(ptr, strbuffer);
        buffer += strbuffer;

        return context;
    } else if (isDigitChar(**ptr) || (**ptr == '-')) {
        context = TYIntergerArgContext;
        buffer += **ptr;
        (*ptr)++;
        while (**ptr && isDigitChar(**ptr)) {
            buffer += **ptr;
            (*ptr)++;
        }
        return context;
    } else if (isAlphaChar(**ptr)) {
        context = TYUndefinedArgContext;
        while (**ptr && myIsAlnum(**ptr)) {
            buffer += **ptr;
            (*ptr)++;
        }
        return context;
    } else if (**ptr && std::strchr("!<>=", **ptr) != nullptr) {
        context = TYOperandArgContext;
        while (**ptr && std::strchr("!<>=", **ptr) != nullptr) {
            buffer += **ptr;
            (*ptr)++;
        }
        return context;
    } else if (**ptr == ',') {
        context = TYSeparaterArgContext;
        buffer += **ptr;
        (*ptr)++;
        return context;
    } else if (**ptr == '&') {
        context = TYChainArgContext;
        while (**ptr && **ptr == '&') {
            buffer += **ptr;
            (*ptr)++;
        }
        return context;
    } else if (**ptr == '*' || **ptr == '#') {
        context = TYStringArgContext;
        buffer += **ptr;
        (*ptr)++;
        while (**ptr && myIsAlnum(**ptr)) {
            buffer += **ptr;
            (*ptr)++;
        }
        return context;
    }
        
    return TYNoArgContext;
}

// -----------------------------------------------------------------------------
// 原 static int get_vararg(char** ptr, char* buffer)
//   記号（'%' '$' 等）はそのままコピーし、名前部分（英数字列）を切り出す。
// -----------------------------------------------------------------------------
int getVarArg(const char** ptr, std::string& buffer) {
    while (**ptr) {
        if (isAlphaChar(**ptr)) {
            while (**ptr && myIsAlnum(**ptr)) {
                buffer += **ptr;
                (*ptr)++;
            }
            return 0;
        } else if (isDigitChar(**ptr)) {
            while (**ptr && isDigitChar(**ptr)) {
                buffer += **ptr;
                (*ptr)++;
            }
            return 0;
        } else {
            buffer += **ptr;
            (*ptr)++;
        }
    }

    return -1;
}

// -----------------------------------------------------------------------------
// 原 static void space_skip(char** ptr)
// -----------------------------------------------------------------------------
void spaceSkip(const char** ptr) {
    while (**ptr && isSpaceChar(**ptr)) (*ptr)++;
}

// -----------------------------------------------------------------------------
// 字句（コンテキスト＋生テキスト）から引数オブジェクトを作る。
//
// 原 -splitArgNormal:Array: は NSString（生テキスト）をそのまま配列に積み、
// 参照時に -getIdNoOfArgment: / -getArrayIdOfArgment: で解釈していた。
// 移植後は TYArgment 階層（ty/TYArgment.h）が用意されているので、
// コンテキストに応じて適切な引数オブジェクトに変換して格納する。
//   * 数値定数      → TYDigitArgment
//   * 文字列定数    → TYConstStringArgment（引用符は外す）
//   * 変数・識別子  → TYAliasArgment（名前を保持し、解決はエンジンに委ねる）
//   * 演算子・区切  → TYConstStringArgment（生テキスト）
// -----------------------------------------------------------------------------
Value argumentValueOfContext(int context, const std::string& token) {
    if (token.empty()) return Value(std::string());

    switch (context) {
        case TYIntergerArgContext:
            if (token[0] == '%') {
                // 数値変数。名前 → 変数番号の対応はエンジンが持つので名前で運ぶ。
                return Value::fromOwnedObject(TYAliasArgment::argmentWithString(token.substr(1)));
            }
            return Value::fromOwnedObject(TYDigitArgment::argmentWithInt(ty::intValue(token)));
        case TYStringArgContext:
            if (token[0] == '$') {
                // 文字列変数
                return Value::fromOwnedObject(TYAliasArgment::argmentWithString(token.substr(1)));
            }
            if (token[0] == '"') {
                std::string text = token;
                if (text.size() >= 2 && text.front() == '"' && text.back() == '"') {
                    text = text.substr(1, text.size() - 2);
                } else if (!text.empty() && text.front() == '"') {
                    text.erase(text.begin());
                }
                return Value::fromOwnedObject(TYConstStringArgment::argmentWithString(text));
            }
            return Value::fromOwnedObject(TYConstStringArgment::argmentWithString(token));
        case TYUndefinedArgContext:
            // 素の識別子（エイリアス名・ラベル名など）
            return Value::fromOwnedObject(TYAliasArgment::argmentWithString(token));
        case TYOperandArgContext:
        case TYSeparaterArgContext:
        case TYChainArgContext:
        case TYNoArgContext:
        default:
            return Value::fromOwnedObject(TYConstStringArgment::argmentWithString(token));
    }
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 +[TYArgmentArray arrayWithCString:command:]
// -----------------------------------------------------------------------------
Ptr<TYArgmentArray> TYArgmentArray::arrayWithCString(const char* aCStr, const char* cmdCStr) {
    return make<TYArgmentArray>(aCStr, cmdCStr);
}

// -----------------------------------------------------------------------------
// 原 -initWithCString:command:
// -----------------------------------------------------------------------------
TYArgmentArray::TYArgmentArray(const char* aCStr, const char* cmdCStr) {
    // sourceData = [ [ NSData alloc ] initWithBytes:aCStr length:strlen(aCStr) ]
    if (aCStr != nullptr) {
        sourceData_ = Data(aCStr, std::strlen(aCStr));
    }

    // parsedArgments = [ [ NSMutableArray alloc ] initWithObjects:[cmd], nil ]
    // 0 番目はコマンド名そのもの。
    parsedArgments_.addObject(Value(std::string(cmdCStr != nullptr ? cmdCStr : "")));
}

// -----------------------------------------------------------------------------
// 原 -parse
// -----------------------------------------------------------------------------
void TYArgmentArray::parse() {
    isParsed_ = true;

    // 原 -parse の switch（Normal / Condition / Loop のいずれも break のみ）
    switch (parseMode_) {
        case TYParseModeNormal:
        case TYParseModeCondition:
        case TYParseModeLoop:
            break;
    }

    // 元の C 文字列（sourceData）を走査する。std::string の寿命が必要なので
    // ローカルに保持してからポインタを取る。
    const std::string source = sourceData_.asString();
    const char* ptr = source.c_str();
    std::string token;

    // 原 -splitArgNormal:Array: のループと同じ制御フロー。
    //   引数 → 区切り(,) → 引数 … と読み進め、区切りでなくなったら終了。
    spaceSkip(&ptr);
    int context = getItem(&ptr, token);

    while (context != TYNoArgContext) {
        parsedArgments_.addObject(argumentValueOfContext(context, token));

        token.clear();
        spaceSkip(&ptr);
        context = getItem(&ptr, token);
        if (context == TYSeparaterArgContext) {
            token.clear();
            spaceSkip(&ptr);
            context = getItem(&ptr, token);
        } else {
            break;
        }
    }
}

}  // namespace ty
