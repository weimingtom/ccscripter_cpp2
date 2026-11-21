// =============================================================================
//  ty/TYWaveBooster.cpp
//  移植元：source/TYWaveBooster.m
//
//  TYWaveBooster.m
//  Tukuyomi
//
//  Created by toveta on Wed Jul 03 2002.
//  Copyright (c) 2002 toveta All rights reserved.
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

// -----------------------------------------------------------------------------
//  移植メモ
//
//  * WAV データ（リニア PCM 8bit / 16bit）の音量だけを変更する。AIFF 変換はしない。
//  * 元コードはバイトスワップしてから *(short*)ptr でホストオーダーとして読み、
//    減算後にまたバイトスワップして書き戻していた。これはビッグエンディアンの
//    PowerPC Mac で「リトルエンディアンの WAV サンプル」を正しく読むための処理で、
//    算術そのものは「実サンプル値 * volume / 256」（8bit は (値-128)*volume >> 7）。
//    移植後はリトルエンディアンの明示的な読み書きで同じ値を得る。
//  * 元コードは範囲検査をしない（壊れた入力で落ちる）。移植後は読み出し前に
//    残りバイト数を確認し、足りなければログを出して元データを返す。
// -----------------------------------------------------------------------------
#include "TYWaveBooster.h"

#include <cstdint>
#include <cstring>
#include <string>

#include "foundation/Log.h"

namespace ty {

namespace {

// 原 #define WAVE_FORMAT_PCM 1（.m 内ではリテラル 1 と比較していた）
constexpr unsigned short WAVE_FORMAT_PCM = 1;

// WAVE(リトルエンディアン) の 16bit 読み書き
uint16_t readLittleShort(const uint8_t* ptr) {
    return static_cast<uint16_t>(ptr[0] | (ptr[1] << 8));
}

void writeLittleShort(uint8_t* ptr, int value) {
    const uint16_t v = static_cast<uint16_t>(value);
    ptr[0] = static_cast<uint8_t>(v & 0xff);
    ptr[1] = static_cast<uint8_t>((v >> 8) & 0xff);
}

uint32_t readLittleInt(const uint8_t* ptr) {
    return static_cast<uint32_t>(ptr[0]) | (static_cast<uint32_t>(ptr[1]) << 8) |
           (static_cast<uint32_t>(ptr[2]) << 16) | (static_cast<uint32_t>(ptr[3]) << 24);
}

}  // namespace

// =============================================================================
//  Data TYWaveBoost(const Data& sourceData, int volume)
//
//  WAV データの音量を変更したデータを返す（リニア PCM 8bit / 16bit のみ対応）。
//  失敗時は空の Data（原 nil）、非対応形式では元データをそのまま返す（原実装と同じ）。
// =============================================================================
Data TYWaveBoost(const Data& sourceData, int volume) {
    const size_t length = sourceData.length();
    const uint8_t* base = sourceData.bytes();

    // 原 if(!sourceData) return nil;
    if (base == nullptr || length < 12) {
        ty::log("TYWaveBoost: source data is empty or too short", LogLevel::Warning);
        return Data();
    }

    // 原 copyData = [[sourceData mutableCopy] autorelease];
    //  Data のコピーは共有（エイリアス）なので、原 -mutableCopy と同じ
    //  「独立した書き換え可能な複製」を明示的に作る。
    Data copyData(base, length);
    uint8_t* const copyBase = copyData.mutableBytes();
    if (copyBase == nullptr) {
        ty::log("TYWaveBoost: can't allocate copy buffer", LogLevel::Warning);
        return Data();
    }

    uint8_t* ptr = copyBase;
    const auto enough = [&ptr, copyBase, length](size_t count) {
        if (static_cast<size_t>(ptr - copyBase) > length) {
            return false;
        }
        return length - static_cast<size_t>(ptr - copyBase) >= count;
    };

    int bytesOfData = 0;
    int dataSize = 0;
    int s = 0;

    // RIFF ヘッダチェック
    if (std::memcmp(ptr, "RIFF", 4) != 0) {
        ty::log("TYWaveBoost: ileagal RIFF header", LogLevel::Warning);
        return sourceData;
    }
    ptr += 8;

    // WAVE ヘッダチェック
    if (!enough(4) || std::memcmp(ptr, "WAVE", 4) != 0) {
        ty::log("TYWaveBoost: this data is not WAVE FILE", LogLevel::Warning);
        return sourceData;
    }
    ptr += 4;

    // fmt チャンク
    ptr += 8;

    // フォーマット ID のチェック
    if (!enough(2)) {
        ty::log("TYWaveBoost: wave header is too short (format)", LogLevel::Warning);
        return sourceData;
    }
    if (readLittleShort(ptr) != WAVE_FORMAT_PCM) {
        ty::log("not supported type WAVE File(supported only lenier PCM)", LogLevel::Warning);
        return sourceData;
    }
    // format(2) + channels(2) + rate(4) + byte/sec(4) + block align(2)
    if (!enough(14)) {
        ty::log("TYWaveBoost: wave header is too short (fmt chunk)", LogLevel::Warning);
        return sourceData;
    }
    ptr += 14;

    // bit サイズ取得
    if (!enough(2)) {
        ty::log("TYWaveBoost: wave header is too short (bits)", LogLevel::Warning);
        return sourceData;
    }
    bytesOfData = readLittleShort(ptr) / 8;
    ptr += 2;

    // data ヘッダチェック(ヘッダ拡張部サイズや fact チャンクがあれば飛ばす)
    if (!enough(4)) {
        ty::log("TYWaveBoost: wave header is too short (chunk id)", LogLevel::Warning);
        return sourceData;
    }
    if (std::memcmp(ptr, "data", 4) == 0) {
        ptr += 4;
    } else if (std::memcmp(ptr, "fact", 4) == 0) {
        if (!enough(16)) {
            ty::log("TYWaveBoost: wave header is too short (fact chunk)", LogLevel::Warning);
            return sourceData;
        }
        ptr += 16;
    } else {
        // 原: ptr += NSSwapLittleShortToHost(*(unsigned short*)ptr) + 2;
        const size_t skip = static_cast<size_t>(readLittleShort(ptr)) + 2;
        if (!enough(skip)) {
            ty::log("TYWaveBoost: wave header is too short (extra header)", LogLevel::Warning);
            return sourceData;
        }
        ptr += skip;
        if (!enough(4)) {
            ty::log("TYWaveBoost: can't find data chunk", LogLevel::Warning);
            return sourceData;
        }
        if (std::memcmp(ptr, "data", 4) == 0) {
            ptr += 4;
        } else if (std::memcmp(ptr, "fact", 4) == 0) {
            if (!enough(16)) {
                ty::log("TYWaveBoost: wave header is too short (fact chunk)", LogLevel::Warning);
                return sourceData;
            }
            ptr += 16;
        } else {
            ty::log("TYWaveBoost: can't find data or fact chunk", LogLevel::Warning);
            return sourceData;
        }
    }

    // data サイズ取得
    if (!enough(4)) {
        ty::log("TYWaveBoost: wave header is too short (data size)", LogLevel::Warning);
        return sourceData;
    }
    dataSize = static_cast<int>(readLittleInt(ptr));
    ptr += 4;

    if (dataSize < 0 || !enough(static_cast<size_t>(dataSize))) {
        ty::log("TYWaveBoost: wave data is shorter than the size written in the header",
                LogLevel::Warning);
        return sourceData;
    }

    if (bytesOfData == 1) {
        for (s = 0; s < dataSize; s++, ptr++) {
            // 原: *ptr = (((*ptr - 128) * volume) >> 7) + 128;
            *ptr = static_cast<uint8_t>((((*ptr - 128) * volume) >> 7) + 128);
        }
    } else {
        for (s = 0; s < dataSize; s += 2, ptr += 2) {
            // 原コードのバイトスワップ + ホストオーダー読み書きに相当。
            // 振幅の減算処理: sample * volume / 256
            const int sample = static_cast<int16_t>(readLittleShort(ptr));
            writeLittleShort(ptr, sample * volume / 256);
        }
    }

    return copyData;
}

}  // namespace ty
