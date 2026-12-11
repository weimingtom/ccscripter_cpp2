//
//  TYScriptStream.m
//  Tukuyomi
//
//  Created by toveta on Wed Oct 17 2001.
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

#include "TYScriptStream.h"

#include <cstdint>
#include <cstring>
#include <string>

// -----------------------------------------------------------------------------
// 原 -initWithData:
//  原実装は「lex にかけて初期化する」予定だった。移植後はここで
//  デコード + 行分割 + 行ポインタ登録まで済ませる。
// -----------------------------------------------------------------------------
TYScriptStream::TYScriptStream(Data data) : data_(std::move(data)) {
    ensureBuffer();
}

// 原 +sharedStream（アプリ中で 1 つのストリーム）
Ptr<TYScriptStream> TYScriptStream::sharedStream() {
    static Ptr<TYScriptStream> shared = make<TYScriptStream>(Data());
    return shared;
}

// 原 -initWithData:
Ptr<TYScriptStream> TYScriptStream::streamWithData(Data aData) {
    return make<TYScriptStream>(std::move(aData));
}

// -----------------------------------------------------------------------------
// 内部バッファ構築（デコード + 行分割）
//   既に構築済みなら何もしない。
// -----------------------------------------------------------------------------
void TYScriptStream::ensureBuffer() {
    if (!buffer_.empty() || linePtrArray_.count() > 0) return;
    if (data_.length() == 0) return;

    // スクリプト全体を 1 度だけ UTF-8 にデコードする
    // （BOM 判定・Shift_JIS 判定は decodeText の Auto に任せる）
    const std::string text = decodeText(data_);
    const size_t length = text.size();

    size_t index = 0;
    for (;;) {
        // 行末（CR / LF）を探す
        size_t end = index;
        while (end < length && text[end] != '\r' && text[end] != '\n') end++;

        // 1 行を内部バッファへ「行 + '\0'」として追加し、行頭オフセットを記録する
        const int offset = static_cast<int>(buffer_.size());
        buffer_.append(text, index, end - index);
        buffer_.push_back('\0');
        linePtrArray_.addObject(Value(offset));

        if (end >= length) break;  // 最終行（改行で終わっていない）

        // 改行コードを読み飛ばす（CRLF / CR / LF）
        size_t next = end;
        if (text[next] == '\r' && next + 1 < length && text[next + 1] == '\n') {
            next += 2;
        } else {
            next += 1;
        }

        if (next >= length) {
            // 末尾が改行で終わっている場合、その後の空行も 1 行として数える
            // （原 -componentsSeparatedByString: と同じ挙動）。
            const int tailOffset = static_cast<int>(buffer_.size());
            buffer_.push_back('\0');
            linePtrArray_.addObject(Value(tailOffset));
            break;
        }
        index = next;
    }
}

// -----------------------------------------------------------------------------
// 行頭オフセットを取得（範囲外は -1）
// -----------------------------------------------------------------------------
namespace {

int offsetOfLine(const Array& linePtrArray, int aIndex) {
    if (aIndex < 0 || aIndex >= static_cast<int>(linePtrArray.count())) return -1;
    return linePtrArray.objectAtIndex(static_cast<size_t>(aIndex)).intValue();
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 -addNewLine:
//   「次の行の開始位置」を指すポインタを受け取り、そのオフセットを記録する。
//   移植後のポインタは buffer_（内部バッファ）を指しているものとする。
//   範囲外のポインタは無視する（原実装は無条件に記録していた）。
// -----------------------------------------------------------------------------
void TYScriptStream::addNewLine(const char* aChar) {
    if (aChar == nullptr) return;
    if (buffer_.empty()) return;

    const char* base = buffer_.data();
    const uintptr_t baseAddress = reinterpret_cast<uintptr_t>(base);
    const uintptr_t charAddress = reinterpret_cast<uintptr_t>(aChar);
    if (charAddress < baseAddress || charAddress > baseAddress + buffer_.size()) return;

    size_t offset = static_cast<size_t>(charAddress - baseAddress);
    // 改行文字そのものを指している場合は、その直後を次行の開始位置とする
    while (offset < buffer_.size() && (buffer_[offset] == '\r' || buffer_[offset] == '\n')) {
        offset++;
    }

    linePtrArray_.addObject(Value(static_cast<int>(offset)));
}

// -----------------------------------------------------------------------------
// 原 -addLabel:
//   ラベル辞書へ「現在行」を記録する。
//   原エンジンは "*" + 小文字化したラベル名をキーにしていたが、正規化は
//   呼び出し側（スクリプトエンジン / TYScriptData）の責任とし、ここでは
//   渡された文字列をそのままキーにする。
// -----------------------------------------------------------------------------
void TYScriptStream::addLabel(const std::string& label) {
    labelDict_.setObjectForKey(Value(line_), label);
}

// -----------------------------------------------------------------------------
// 原 -objectAtIndex:
//   行の生バイト列を Data として返す。範囲外は nil（空 Value）。
// -----------------------------------------------------------------------------
Value TYScriptStream::objectAtIndex(int aIndex) {
    ensureBuffer();

    const int offset = offsetOfLine(linePtrArray_, aIndex);
    if (offset < 0) return Value();

    const char* line = buffer_.data() + static_cast<size_t>(offset);
    return Value(Data(line, std::strlen(line)));
}

// -----------------------------------------------------------------------------
// 行を UTF-8 文字列として返す（原 -objectAtIndex: の文字列版）。
// -----------------------------------------------------------------------------
std::string TYScriptStream::stringAtIndex(int aIndex) {
    ensureBuffer();

    const int offset = offsetOfLine(linePtrArray_, aIndex);
    if (offset < 0) return std::string();

    return std::string(buffer_.data() + static_cast<size_t>(offset));
}

// -----------------------------------------------------------------------------
// 原 -cStringAtIndex:（内部バッファへのポインタ）
//   範囲外は空文字列へのポインタを返す（原実装は nil を返し得た）。
// -----------------------------------------------------------------------------
const char* TYScriptStream::cStringAtIndex(int aIndex) {
    ensureBuffer();

    const int offset = offsetOfLine(linePtrArray_, aIndex);
    if (offset < 0) return "";

    return buffer_.data() + static_cast<size_t>(offset);
}
