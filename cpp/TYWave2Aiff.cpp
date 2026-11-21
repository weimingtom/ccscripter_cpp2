// =============================================================================
//  ty/TYWave2Aiff.cpp
//  移植元：source/TYWave2Aiff.m
//
//  TYWave2Aiff.m
//  Tukuyomi
//
//  Created by toveta on Sun Aug 25 2002.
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
//  * このユニットは完全に可搬な「WAVE → AIFF 変換 + 音量スケーリング」処理で、
//    元の算術（サンプル範囲・16bit PCM 処理・11.025kHz の 2 倍補間）をそのまま保つ。
//
//  * 元コードは *(unsigned short*)ptr のような非アラインメントな読み書きを直接
//    行っていた。移植後は明示的なバイト操作ヘルパに置き換える（同じ値になる）。
//
//  * 元コードのサンプル書き込みは「ホストオーダー」だった（`*(short*)cnvptr = ...`）。
//    原著者はビッグエンディアンの PowerPC Mac を対象にしていたため、それは AIFF の
//    ビッグエンディアンと一致していた。移植後はプラットフォーム非依存にするため、
//    AIFF の規定どおり **明示的にビッグエンディアン** で書く（8bit 経路が使っていた
//    NSSwapHostShortToBig と同じ結果）。
//
//  * 元コードは Ogg / 非 PCM を外部バンドル（OggDecoder.bundle / WaveExtra.bundle）に
//    デコードさせていた。移植後はプラグイン機構が無いため、組み込みの
//    TYOggVorbisDecoder / TYLIBSNDFileDecorder に同じプロトコル（TYWaveDecorder）で
//    問い合わせる。どちらもバックエンド未接続の現状では false を返すので、元実装で
//    「プラグインが見つからない」場合と同じく sourceData をそのまま返す。
// -----------------------------------------------------------------------------
#include "TYWave2Aiff.h"

#include <cstdint>
#include <cstring>
#include <string>

#include "TYLIBSNDFileDecorder.h"
#include "TYOggVorbisDecoder.h"
#include "foundation/Log.h"

namespace ty {

namespace {

// 原 #define AIFF_HEADER_SIZE 54
constexpr int AIFF_HEADER_SIZE = 54;

// AIFF(80bit extended float) のサンプリングレート表現。原コードのバイト列をそのまま持つ。
const uint8_t SAMPLE_RATE_22050[10] = {0x40, 0x0d, 0xac, 0x44, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
const uint8_t SAMPLE_RATE_44100[10] = {0x40, 0x0e, 0xac, 0x44, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

// 原 #define WAVE_FORMAT_PCM 1
constexpr unsigned short WAVE_FORMAT_PCM = 1;

// =============================================================================
//  バイト列アクセス
//  原コードの *(unsigned short*)ptr / NSSwapLittleShortToHost(...) 等に相当する。
// =============================================================================

// WAVE(リトルエンディアン) の 16bit 読み出し
uint16_t readLittleShort(const uint8_t* ptr) {
    return static_cast<uint16_t>(ptr[0] | (ptr[1] << 8));
}

// WAVE(リトルエンディアン) の 32bit 読み出し
uint32_t readLittleInt(const uint8_t* ptr) {
    return static_cast<uint32_t>(ptr[0]) | (static_cast<uint32_t>(ptr[1]) << 8) |
           (static_cast<uint32_t>(ptr[2]) << 16) | (static_cast<uint32_t>(ptr[3]) << 24);
}

// ホストオーダーの 16bit 読み出し（デコーダが返す short バッファ用）
int16_t readHostShort(const uint8_t* ptr) {
    int16_t value = 0;
    std::memcpy(&value, ptr, sizeof(value));
    return value;
}

// AIFF(ビッグエンディアン) の読み書き。原コードが書いた値をそのまま読み戻すために使う。
int16_t readBigShort(const uint8_t* ptr) {
    return static_cast<int16_t>(static_cast<uint16_t>((ptr[0] << 8) | ptr[1]));
}

void writeBigShort(uint8_t* ptr, int value) {
    const uint16_t v = static_cast<uint16_t>(value);
    ptr[0] = static_cast<uint8_t>((v >> 8) & 0xff);
    ptr[1] = static_cast<uint8_t>(v & 0xff);
}

uint32_t readBigInt(const uint8_t* ptr) {
    return (static_cast<uint32_t>(ptr[0]) << 24) | (static_cast<uint32_t>(ptr[1]) << 16) |
           (static_cast<uint32_t>(ptr[2]) << 8) | static_cast<uint32_t>(ptr[3]);
}

void writeBigInt(uint8_t* ptr, uint32_t value) {
    ptr[0] = static_cast<uint8_t>((value >> 24) & 0xff);
    ptr[1] = static_cast<uint8_t>((value >> 16) & 0xff);
    ptr[2] = static_cast<uint8_t>((value >> 8) & 0xff);
    ptr[3] = static_cast<uint8_t>(value & 0xff);
}

// =============================================================================
//  デコーダ（元実装ではバンドルプラグイン）のロード
// =============================================================================

// 原 static BOOL loadExtra(void)
//   WaveExtra.bundle（TYEnviroment の TYWaveExtraNameEnviroment で指定される
//   追加デコーダ）をロードしていた。移植後はバンドルが無いので、組み込みの
//   TYLIBSNDFileDecorder を使う。初回だけログを出す（原実装の
//   initialized/loaded キャッシュに相当）。
bool loadExtra() {
    static bool initialized = false;
    if (!initialized) {
        initialized = true;
        ty::log("loading WaveExtra (built-in TYLIBSNDFileDecorder)", LogLevel::Debug);
    }
    return true;
}

// 原 OggDecoder.bundle のロード（static BOOL loadOggDecoder / Class oggDecoderClass）。
//  移植後は組み込みの TYOggVorbisDecoder を使うため、初回ログのみ行う。
void loadOggDecoder() {
    static bool initialized = false;
    if (initialized) {
        return;
    }
    initialized = true;
    ty::log("loading OggDecoder (built-in TYOggVorbisDecoder)", LogLevel::Debug);
}

}  // namespace

// =============================================================================
//  Data TYWave2Aiff(const Data& sourceData, int volume)
//
//  WAV データの音量を変更し、AIFF 形式へ変換したデータを返す
//  （リニア PCM 8bit / 16bit のみ対応）。
//  注意：サンプルあたり 8bit は 16bit に、サンプリングレート 11.025Khz は
//        22.05Khz に変換する。
//  失敗時は空の Data（原 nil）を返す。
// =============================================================================
Data TYWave2Aiff(const Data& sourceData, int volume) {
    const size_t sourceLength = sourceData.length();
    const uint8_t* base = sourceData.bytes();

    // 原 if(!sourceData) return nil;
    if (base == nullptr || sourceLength < 4) {
        ty::log("TYWave2Aiff: source data is empty", LogLevel::Warning);
        return Data();
    }

    const uint8_t* ptr = base;              // 読み出しカーソル
    const uint8_t* dataEnd = base + sourceLength;  // 読み出し可能な終端
    int bytesOfData = 2;
    int dataSize = 0;
    int s = 0;
    int channel = 0;
    int block_align = 0;
    int rate = 0;
    bool extendData = false;  // 11.025Khz → 22.05Khz の 2 倍補間を行うか
    int format = 0;
    int frame = 0;
    int swapData = 0;  // 1 = WAVE(リトルエンディアン) 由来、0 = デコーダの short 列

    // 原コードは範囲検査をしなかった（壊れた入力で落ちていた）。移植後は
    // 読み出し前に残りバイト数を確認し、足りなければログを出して中断する。
    // dataEnd はデコーダ経路で「デコード結果バッファの終端」に差し替わる。
    const auto enough = [&ptr, &dataEnd](size_t count) {
        if (ptr > dataEnd) {
            return false;
        }
        return static_cast<size_t>(dataEnd - ptr) >= count;
    };

    // RIFF ヘッダもしくは Ogg ヘッダチェック
    if (std::memcmp(ptr, "OggS", 4) == 0) {
        // 原: OggDecoder.bundle をロードしてデコードさせる。
        loadOggDecoder();

        TYOggVorbisDecoder decoder;
        if (!decoder.initWithData(sourceData)) {
            // 原: oggDecoderClass == Nil → sourceData をそのまま返す
            return sourceData;
        }

        short* samples = nullptr;
        if (!decoder.getSamples(&samples, &frame, &channel, &rate)) {
            return sourceData;
        }
        if (samples == nullptr) {
            return sourceData;
        }

        ptr = reinterpret_cast<const uint8_t*>(samples);
        if (rate == 11025) {
            extendData = true;
        }
        dataSize = frame * 2 * channel * (extendData ? 2 : 1);
        bytesOfData = 2;
        // デコード結果はホストオーダーの short 列なので swapData は 0 のまま。
        dataEnd = ptr + (dataSize / (extendData ? 2 : 1));
    } else {
        if (std::memcmp(ptr, "RIFF", 4) == 0) {
            // 原 NSCAssert((strncmp(ptr,"RIFF",4)==0),@"ileagal RIFF header");
            ptr += 8;

            // WAVE ヘッダチェック
            if (!enough(4) || std::memcmp(ptr, "WAVE", 4) != 0) {
                ty::log("TYWave2Aiff: this data is not WAVE FILE", LogLevel::Warning);
                return Data();
            }
            ptr += 4;

            // fmt チャンク
            ptr += 8;

            // フォーマット ID のチェック
            if (!enough(2)) {
                ty::log("TYWave2Aiff: wave header is too short", LogLevel::Warning);
                return sourceData;
            }
            format = readLittleShort(ptr);
            ptr += 2;
        } else {
            // 原 NSCAssert((0),@"illegal file header(RIFF or ogg)"); return nil;
            ty::log("TYWave2Aiff: illegal file header(RIFF or ogg)", LogLevel::Warning);
            return Data();
        }

        switch (format) {
            case WAVE_FORMAT_PCM: {
                // チャンネル数の取得
                if (!enough(2)) {
                    ty::log("TYWave2Aiff: wave header is too short (channels)", LogLevel::Warning);
                    return sourceData;
                }
                channel = readLittleShort(ptr);
                ptr += 2;

                // サンプルレートの取得
                if (!enough(8)) {
                    ty::log("TYWave2Aiff: wave header is too short (rate)", LogLevel::Warning);
                    return sourceData;
                }
                rate = static_cast<int>(readLittleInt(ptr));
                if ((rate != 22050) && (rate != 44100) && (rate != 11025)) {
                    ty::log("not supported sampling rate(supported only 22.05Khz or 44.1Khz or 11.025Khz)",
                            LogLevel::Warning);
                    return sourceData;
                }
                if (rate == 11025) {
                    extendData = true;
                }
                // rate(4) + 1 秒あたりのバイト数(4) をまとめて飛ばす
                ptr += 8;

                // block align(1frame あたりのバイト数) の取得
                if (!enough(2)) {
                    ty::log("TYWave2Aiff: wave header is too short (block align)", LogLevel::Warning);
                    return sourceData;
                }
                block_align = readLittleShort(ptr);
                ptr += 2;

                // bit サイズ取得
                if (!enough(2)) {
                    ty::log("TYWave2Aiff: wave header is too short (bits)", LogLevel::Warning);
                    return sourceData;
                }
                bytesOfData = readLittleShort(ptr) / 8;
                if (bytesOfData == 1) {
                    block_align *= 2;
                }
                ptr += 2;

                // data ヘッダチェック(ヘッダ拡張部サイズや fact チャンクがあれば飛ばす)
                if (!enough(4)) {
                    ty::log("TYWave2Aiff: wave header is too short (chunk id)", LogLevel::Warning);
                    return sourceData;
                }
                if (std::memcmp(ptr, "data", 4) == 0) {
                    ptr += 4;
                } else if (std::memcmp(ptr, "fact", 4) == 0) {
                    if (!enough(16)) {
                        ty::log("TYWave2Aiff: wave header is too short (fact chunk)",
                                LogLevel::Warning);
                        return sourceData;
                    }
                    ptr += 16;
                } else {
                    // リニア PCM のヘッダ拡張部はヘッダ拡張部サイズにかかわらず 0?
                    ptr += 2;
                    //ptr+=NSSwapLittleShortToHost(*(unsigned short *)ptr) +2;
                    if (!enough(4)) {
                        ty::log("TYWave2Aiff: can't find data chunk", LogLevel::Warning);
                        return sourceData;
                    }
                    if (std::memcmp(ptr, "data", 4) == 0) {
                        ptr += 4;
                    } else if (std::memcmp(ptr, "fact", 4) == 0) {
                        if (!enough(16)) {
                            ty::log("TYWave2Aiff: wave header is too short (fact chunk)",
                                    LogLevel::Warning);
                            return sourceData;
                        }
                        ptr += 16;
                    } else {
                        ty::log("this wave data have extra header size, and can't find data or fact chunk.",
                                LogLevel::Warning);
                        return sourceData;
                    }
                }

                // data サイズ取得、変換。8bit および 11.025Khz ならそれぞれ 2 倍
                if (!enough(4)) {
                    ty::log("TYWave2Aiff: wave header is too short (data size)", LogLevel::Warning);
                    return sourceData;
                }
                dataSize = static_cast<int>(readLittleInt(ptr));
                dataSize *= (extendData ? 2 : 1) * ((bytesOfData == 1) ? 2 : 1);
                ptr += 4;

                if (block_align <= 0 || dataSize < 0) {
                    ty::log("TYWave2Aiff: illegal block align", LogLevel::Warning);
                    return sourceData;
                }
                frame = dataSize / block_align;
                swapData = 1;
                break;
            }
            default: {
                // 原: loadExtra() でプラグインをロードしてデコードさせる。
                //     移植後は組み込みの TYLIBSNDFileDecorder（ADPCM 等はバックエンドが必要）。
                if (!loadExtra()) {
                    return sourceData;
                }

                TYLIBSNDFileDecorder decoder;
                if (!decoder.initWithData(sourceData)) {
                    return sourceData;
                }

                short* samples = nullptr;
                if (!decoder.getSamples(&samples, &frame, &channel, &rate)) {
                    return sourceData;
                }
                if (samples == nullptr) {
                    return sourceData;
                }

                ptr = reinterpret_cast<const uint8_t*>(samples);
                if (rate == 11025) {
                    extendData = true;
                }
                dataSize = frame * 2 * channel * (extendData ? 2 : 1);
                bytesOfData = 2;
                dataEnd = ptr + (dataSize / (extendData ? 2 : 1));
                break;
            }
        }
    }

    // 元データの残りが変換に足りるか（原コードは無検査）
    if (dataSize < 0) {
        ty::log("TYWave2Aiff: illegal data size wave data", LogLevel::Warning);
        return sourceData;
    }
    {
        const int sourceFactor = (bytesOfData == 1) ? (extendData ? 4 : 2) : (extendData ? 2 : 1);
        const size_t sourceNeeded = static_cast<size_t>(dataSize) / static_cast<size_t>(sourceFactor);
        if (!enough(sourceNeeded)) {
            ty::log("TYWave2Aiff: wave data is shorter than the size written in the header",
                    LogLevel::Warning);
            return sourceData;
        }
    }

    // AIFF データのヘッダ作成
    Data convData(static_cast<size_t>(dataSize) + static_cast<size_t>(AIFF_HEADER_SIZE));
    uint8_t* cnvBase = convData.mutableBytes();
    if (cnvBase == nullptr) {
        ty::log("TYWave2Aiff: can't allocate output buffer", LogLevel::Warning);
        return Data();
    }
    uint8_t* cnvptr = cnvBase;

    std::memcpy(cnvptr, "FORM", 4);
    cnvptr += 4;
    writeBigInt(cnvptr, static_cast<uint32_t>(dataSize + AIFF_HEADER_SIZE - 8));
    cnvptr += 4;
    std::memcpy(cnvptr, "AIFF", 4);
    cnvptr += 4;
    std::memcpy(cnvptr, "COMM", 4);
    cnvptr += 4;
    writeBigInt(cnvptr, 18);
    cnvptr += 4;
    writeBigShort(cnvptr, channel);
    cnvptr += 2;
    writeBigInt(cnvptr, static_cast<uint32_t>(frame));
    cnvptr += 4;
    writeBigShort(cnvptr, 16);  // bits of sample
    cnvptr += 2;
    std::memcpy(cnvptr, (rate == 44100) ? SAMPLE_RATE_44100 : SAMPLE_RATE_22050, 10);
    cnvptr += 10;
    std::memcpy(cnvptr, "SSND", 4);
    cnvptr += 4;
    writeBigInt(cnvptr, static_cast<uint32_t>(dataSize + 8));
    cnvptr += 4;
    std::memset(cnvptr, '\0', 4);
    cnvptr += 4;
    std::memset(cnvptr, '\0', 4);
    cnvptr += 4;

    // データ部に格納(ついでにヴォリュームの変換処理)
    if (!extendData) {
        // 22.05Khz or 44.1Khz
        if (bytesOfData == 1) {
            for (s = 0; s < dataSize; s += 2, ptr++, cnvptr += 2) {
                writeBigShort(cnvptr, (*ptr - 128) * volume);
            }
        } else {
            if (dataSize % 2) {
                ty::log("TYWave2Aiff: ileagal data size wave data", LogLevel::Warning);
                return sourceData;
            }

            if (swapData) {
                for (s = 0; s < dataSize; s += 2, ptr += 2, cnvptr += 2) {
                    writeBigShort(cnvptr, static_cast<int16_t>(readLittleShort(ptr)) * volume / 256);
                }
            } else {
                for (s = 0; s < dataSize; s += 2, ptr += 2, cnvptr += 2) {
                    writeBigShort(cnvptr, readHostShort(ptr) * volume / 256);
                }
            }
        }
    } else {
        // 11.025Khz
        if (bytesOfData == 1) {
            // 8bit
            if (channel == 1) {
                // mono
                if (dataSize == 0) {
                    ty::log("TYWave2Aiff: ileagal data size wave data", LogLevel::Warning);
                    return sourceData;
                }
                writeBigShort(cnvptr, (*ptr - 128) * volume);
                ptr++;
                cnvptr += 4;
                for (s = 4; s < dataSize; s += 4, ptr++, cnvptr += 4) {
                    writeBigShort(cnvptr, (*ptr - 128) * volume);
                    // 原: *(((short*)cnvptr)-1) = 現在値 - (現在値 - 2 つ前) / 2
                    const int current = readBigShort(cnvptr);
                    const int previous = readBigShort(cnvptr - 4);
                    writeBigShort(cnvptr - 2, current - (current - previous) / 2);
                }
            } else {
                // stereo
                if (dataSize % 2) {
                    ty::log("TYWave2Aiff: ileagal data size wave data", LogLevel::Warning);
                    return sourceData;
                }

                writeBigShort(cnvptr, (*ptr - 128) * volume);
                writeBigShort(cnvptr + 2, (*(ptr + 1) - 128) * volume);
                ptr += 2;
                cnvptr += 8;
                for (s = 8; s < dataSize; s += 8, ptr += 2, cnvptr += 8) {
                    // L
                    writeBigShort(cnvptr, (*ptr - 128) * volume);
                    {
                        const int current = readBigShort(cnvptr);
                        const int previous = readBigShort(cnvptr - 8);
                        writeBigShort(cnvptr - 4, current - (current - previous) / 2);
                    }
                    // R
                    writeBigShort(cnvptr + 2, (*(ptr + 1) - 128) * volume);
                    {
                        const int current = readBigShort(cnvptr + 2);
                        const int previous = readBigShort(cnvptr - 6);
                        writeBigShort(cnvptr - 2, current - (current - previous) / 2);
                    }
                }
            }
        } else {
            // 16bit
            if (channel == 1) {
                // mono
                if (dataSize % 2) {
                    ty::log("TYWave2Aiff: ileagal data size wave data", LogLevel::Warning);
                    return sourceData;
                }

                {
                    const int current = static_cast<int16_t>(readLittleShort(ptr));
                    writeBigShort(cnvptr, current * volume / 256);
                }
                ptr += 2;
                cnvptr += 4;
                if (swapData) {
                    for (s = 4; s < dataSize; s += 4, ptr += 2, cnvptr += 4) {
                        const int current =
                            static_cast<int16_t>(readLittleShort(ptr)) * volume / 256;
                        writeBigShort(cnvptr, current);
                        const int previous = readBigShort(cnvptr - 4);
                        writeBigShort(cnvptr - 2, current - (current - previous) / 2);
                    }
                } else {
                    // 原実装はここでソースではなく出力先を読んでいた（結果はほぼ無音）。
                    // プラグインデコーダ経路の 11.025kHz でのみ通る分岐なので、
                    // 移植後も原コードの算術をそのまま再現する。
                    for (s = 4; s < dataSize; s += 4, ptr += 2, cnvptr += 4) {
                        const int current = readBigShort(cnvptr) * volume / 256;
                        writeBigShort(cnvptr, current);
                        const int previous = readBigShort(cnvptr - 4);
                        writeBigShort(cnvptr - 2, current - (current - previous) / 2);
                    }
                }
            } else {
                // stereo
                if (dataSize % 4) {
                    ty::log("TYWave2Aiff: ileagal data size wave data", LogLevel::Warning);
                    return sourceData;
                }

                {
                    const int left = static_cast<int16_t>(readLittleShort(ptr)) * volume / 256;
                    writeBigShort(cnvptr, left);
                    const int right =
                        static_cast<int16_t>(readLittleShort(ptr + 2)) * volume / 256;
                    writeBigShort(cnvptr + 2, right);
                }
                ptr += 4;
                cnvptr += 8;
                if (swapData) {
                    for (s = 8; s < dataSize; s += 8, ptr += 4, cnvptr += 8) {
                        // L
                        const int left = static_cast<int16_t>(readLittleShort(ptr)) * volume / 256;
                        writeBigShort(cnvptr, left);
                        {
                            const int previous = readBigShort(cnvptr - 8);
                            writeBigShort(cnvptr - 4, left - (left - previous) / 2);
                        }
                        // R
                        const int right =
                            static_cast<int16_t>(readLittleShort(ptr + 2)) * volume / 256;
                        writeBigShort(cnvptr + 2, right);
                        {
                            const int previous = readBigShort(cnvptr - 6);
                            writeBigShort(cnvptr - 2, right - (right - previous) / 2);
                        }
                    }
                } else {
                    // 原実装はここでも出力先をソースとして読んでいた（上と同じ理由で再現）。
                    for (s = 8; s < dataSize; s += 8, ptr += 4, cnvptr += 8) {
                        // L
                        const int left = readBigShort(cnvptr) * volume / 256;
                        writeBigShort(cnvptr, left);
                        {
                            const int previous = readBigShort(cnvptr - 8);
                            writeBigShort(cnvptr - 4, left - (left - previous) / 2);
                        }
                        // R
                        const int right = readBigShort(cnvptr + 2) * volume / 256;
                        writeBigShort(cnvptr + 2, right);
                        {
                            const int previous = readBigShort(cnvptr - 6);
                            writeBigShort(cnvptr - 2, right - (right - previous) / 2);
                        }
                    }
                }
            }
        }
    }

    return convData;
}

// =============================================================================
//  void TYWave2AiffCleanUp(void)  // call it on quit Application
//
//  原実装は空だった（変換時の作業バッファは NSAutoreleasePool 任せで、
//  プロセス終了時に OS が回収していた）。移植後は作業バッファを Data の
//  所有権として呼び出し側へ返し、ファイル内に残るのはロード済みフラグ
//  （bool）だけなので、ここで解放すべき資源は無い。呼び出し互換のために残す。
// =============================================================================
void TYWave2AiffCleanUp() {}

// =============================================================================
//  Data TYVerifyAiff(const Data& data)
//
//  AIFF データの妥当性を確認し、必要なら補正したデータを返す。
//  原実装は NSCAssert で検証し、データはそのまま返していた（補正はしない）。
//  移植後はイベント／UI からも呼ばれ得るため例外を投げず、違反をログに残す。
// =============================================================================
Data TYVerifyAiff(const Data& data) {
    const size_t length = data.length();
    const uint8_t* aiffPtr = data.bytes();

    // 原 NSCAssert(([data length] > 46), @"not enought data size");
    // ただし後続の検査は offset 50 まで読むので、ヘッダ全体（54 バイト）を要求する。
    if (aiffPtr == nullptr || length < static_cast<size_t>(AIFF_HEADER_SIZE)) {
        ty::log("TYVerifyAiff: not enought data size", LogLevel::Warning);
        return data;
    }

    if (std::memcmp(aiffPtr, "FORM", 4) != 0) {
        ty::log("TYVerifyAiff: not exists FORM Header", LogLevel::Warning);
        return data;
    }
    if (readBigInt(aiffPtr + 4) != length - 8) {
        ty::log("TYVerifyAiff: no match file size", LogLevel::Warning);
    }
    if (std::memcmp(aiffPtr + 8, "AIFF", 4) != 0) {
        ty::log("TYVerifyAiff: not exists AIFF Header", LogLevel::Warning);
        return data;
    }
    if (std::memcmp(aiffPtr + 12, "COMM", 4) != 0) {
        ty::log("TYVerifyAiff: not exists COMM Header", LogLevel::Warning);
        return data;
    }
    if (readBigInt(aiffPtr + 16) != 18) {
        ty::log("TYVerifyAiff: no match comm size", LogLevel::Warning);
    }

    const int channels = readBigShort(aiffPtr + 20);
    if ((channels != 1) && (channels != 2)) {
        ty::log("TYVerifyAiff: NSSound support only mono or streo", LogLevel::Warning);
    }
    if (readBigShort(aiffPtr + 26) != 16) {
        ty::log("TYVerifyAiff: NSSound support only 16-bits", LogLevel::Warning);
    }

    if (!((std::memcmp(aiffPtr + 28, SAMPLE_RATE_44100, 10) == 0) ||
          (std::memcmp(aiffPtr + 28, SAMPLE_RATE_22050, 10) == 0))) {
        ty::log("TYVerifyAiff: not sampleRate 44100 or 22500", LogLevel::Warning);
    }

    if (std::memcmp(aiffPtr + 38, "SSND", 4) != 0) {
        ty::log("TYVerifyAiff: not exists SSND Header", LogLevel::Warning);
        return data;
    }

    const uint32_t chunkSize = readBigInt(aiffPtr + 42);
    const int frames = static_cast<int>(readBigInt(aiffPtr + 22));
    if (static_cast<int>(chunkSize) - 8 != channels * frames * 2) {
        ty::logf("TYVerifyAiff: no match chunk size [%u] [%d] [%d]", chunkSize, channels, frames);
    }
    if (readBigInt(aiffPtr + 46) != 0) {
        ty::log("TYVerifyAiff: illegal offset size", LogLevel::Warning);
    }
    if (readBigInt(aiffPtr + 50) != 0) {
        ty::log("TYVerifyAiff: illegal block size", LogLevel::Warning);
    }
    if (static_cast<size_t>(chunkSize) + 46 != length) {
        ty::log("TYVerifyAiff: no mutch file size to chunkSize", LogLevel::Warning);
    }

    // 原実装は補正を行わない（検証のみ）。
    return data;
}

}  // namespace ty
