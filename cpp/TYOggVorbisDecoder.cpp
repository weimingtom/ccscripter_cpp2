// =============================================================================
//  ty/TYOggVorbisDecoder.cpp
//  移植元：source/TYOggVorbisDecoder.m
//
//  TYOggVorbisDecoder.m
//  Tukuyomi
//
//  Created by toveta on Fri Oct 03 2003.
//  Copyright (c) 2003 toveta All rights reserved.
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
//  元実装は vorbisfile（ov_open_callbacks / ov_info / ov_pcm_total / ov_read）で
//  Ogg Vorbis を 16bit PCM へ展開していた。移植先には libvorbis が無いため、
//  **デコードは非対応（false / 空）** とし、明確なログを出す。
//
//  クラスのデータフローと寿命管理（ovData が入力データを保持し、ovPtr がその
//  読み出しカーソル、sampleData がデコード結果の蓄積先）は元実装のまま残してある。
//  実バックエンドを差し込む場所は getSamples() の「バックエンド挿入点」コメント。
//  そのバックエンドは、ここに移植済みの TYOVRead / TYOVSeek / TYOVClose / TYOVTell
//  をそのまま ov_callbacks として使える。
// -----------------------------------------------------------------------------
#include "TYOggVorbisDecoder.h"

#include <cstdio>
#include <cstring>
#include <string>

#include "foundation/Log.h"

namespace ty {

namespace {

// 原 typedef struct TYOVFileData
//   in-memory データを vorbisfile にファイルのように見せるための読み出し状態。
struct TYOVFileData {
    const char* stPtr = nullptr;  // データ先頭
    int cursor = 0;               // 読み出し位置
    int length = 0;               // データ長
};

// ogg vorbis callbacks ////////
//  原実装のシグネチャ（size_t / ogg_int64_t）を保つ。バックエンドを積むときに
//  ov_callbacks へそのまま渡せるよう、静的関数として残している。

// 原 size_t TYOVRead(void* ptr, size_t size, size_t nmemb, void* datasource)
[[maybe_unused]] size_t TYOVRead(void* ptr, size_t size, size_t nmemb, void* datasource) {
    TYOVFileData* fileData = static_cast<TYOVFileData*>(datasource);
    int readLen;

    if (fileData->cursor > fileData->length) {
        return 0;
    } else if (fileData->length - fileData->cursor < static_cast<int>(size * nmemb)) {
        readLen = fileData->length - fileData->cursor;
    } else {
        readLen = static_cast<int>(size * nmemb);
    }

    std::memcpy(ptr, fileData->stPtr + fileData->cursor, static_cast<size_t>(readLen));

    fileData->cursor += readLen;

    return static_cast<size_t>(readLen) / size;
}

// 原 int TYOVSeek(void* datasource, ogg_int64_t offset, int whence)
[[maybe_unused]] int TYOVSeek(void* datasource, long long offset, int whence) {
    // FIXME 32bit を越えるサイズは考慮してない（原実装のまま）
    const int offset_i = static_cast<int>(offset & 0x00000000FFFFFFFFLL);
    TYOVFileData* fileData = static_cast<TYOVFileData*>(datasource);

    switch (whence) {
        case SEEK_CUR:
            if (fileData->cursor + offset_i > fileData->length) {
                fileData->cursor = fileData->length;
            } else {
                fileData->cursor += offset_i;
            }
            break;
        case SEEK_END:
            if (offset_i > fileData->length) {
                fileData->cursor = 0;
            } else {
                fileData->cursor = fileData->length - offset_i;
            }
            break;
        case SEEK_SET:
            if (offset_i > fileData->length) {
                fileData->cursor = fileData->length;
            } else {
                fileData->cursor = offset_i;
            }
            break;
        default:
            return -1;
    }

    return 0;
}

// 原 int TYOVClose(void* datasource)
[[maybe_unused]] int TYOVClose(void* datasource) {
    TYOVFileData* fileData = static_cast<TYOVFileData*>(datasource);

    fileData->length = 0;

    return 0;
}

// 原 long TYOVTell(void* datasource)
[[maybe_unused]] long TYOVTell(void* datasource) {
    TYOVFileData* fileData = static_cast<TYOVFileData*>(datasource);

    return fileData->cursor;
}
////////////////////////////////

// Ogg ページヘッダの大きさ（"OggS" + version + type + granule + serial + seq + crc + segments）
constexpr size_t OGG_PAGE_HEADER_SIZE = 27;

}  // namespace

// =============================================================================
//  原 -(id)initWithData:(NSData*)sourceData
//
//  入力データを保持し、Ogg コンテナとして読めることだけを検証する。
//  （原実装の ov_open_callbacks が行っていた「開けるか」の判定に相当）
// =============================================================================
bool TYOggVorbisDecoder::initWithData(const Data& sourceData) {
    // 原: ovData = [sourceData retain]; ovPtr = [ovData bytes];
    ovData = sourceData;
    ovPtr = reinterpret_cast<const char*>(ovData.bytes());
    sampleData = Data();

    if (ovPtr == nullptr || ovData.length() < 4) {
        ty::log("TYOggVorbisDecoder: source data is empty", LogLevel::Warning);
        return false;
    }

    if (std::memcmp(ovPtr, "OggS", 4) != 0) {
        ty::log("TYOggVorbisDecoder: this data is not Ogg bitstream", LogLevel::Warning);
        return false;
    }

    // 原 ov_open_callbacks() 相当の最小検証。
    // ここで使うコールバック群は、下のバックエンド挿入点でそのまま再利用する。
    TYOVFileData fileData;
    fileData.stPtr = ovPtr;
    fileData.cursor = 0;
    // 原実装と同じく 32bit 長で扱う（FIXME コメント参照）
    fileData.length = static_cast<int>(ovData.length());

    char pageHeader[OGG_PAGE_HEADER_SIZE] = {0};
    if (TYOVRead(pageHeader, 1, sizeof(pageHeader), &fileData) != sizeof(pageHeader)) {
        ty::log("TYOggVorbisDecoder: can't open ogg vorbis file!", LogLevel::Warning);
        return false;
    }
    if (std::memcmp(pageHeader, "OggS", 4) != 0 || pageHeader[4] != 0) {
        // pageHeader[4] はストリーム構造のバージョン（現行は 0 のみ）
        ty::log("TYOggVorbisDecoder: unsupported ogg bitstream version", LogLevel::Warning);
        return false;
    }
    if (TYOVSeek(&fileData, 0, SEEK_SET) != 0 || TYOVTell(&fileData) != 0) {
        ty::log("TYOggVorbisDecoder: can't seek ogg bitstream", LogLevel::Warning);
        return false;
    }
    TYOVClose(&fileData);

    return true;
}

// =============================================================================
//  原 -(BOOL)getSamples:(short**)frames:channels:rate:
//
//  元実装の処理手順は次のとおりだった:
//    1. TYOVFileData を組み立て、ov_open_callbacks() で開く
//    2. ov_info() で channels / rate を取得
//    3. ov_pcm_total() で総フレーム数を取得
//    4. dataLength = frames * channels * 2 バイトを確保し、ov_read() で
//       4096 バイトずつ読み込む（OV_HOLE / OV_EBADLINK はエラー）
//    5. ov_clear() で後始末
//  このうち 2〜5 は Vorbis デコーダが無いと実行できない。
// =============================================================================
bool TYOggVorbisDecoder::getSamples(short** samplesPtr, int* frames, int* channels, int* rate) {
    // -------------------------------------------------------------------------
    //  バックエンド挿入点（Vorbis）
    //
    //  ここに libvorbisfile 相当のバックエンドを積む。実装するときは:
    //    * TYOVFileData を ovPtr / ovData.length() から組み立てる
    //    * 上の TYOVRead / TYOVSeek / TYOVClose / TYOVTell を ov_callbacks に渡す
    //    * 成功したら sampleData にインターリーブ PCM16（ホストオーダー）を
    //      frames * channels * 2 バイトだけ積み、*samplesPtr にその先頭を、
    //      *frames / *channels / *rate を埋めて true を返す
    //  失敗時は false を返す（呼び出し側は WAVE のまま再生を諦める）。
    // -------------------------------------------------------------------------
    ty::log("TYOggVorbisDecoder: Ogg Vorbis decoding is not available in this build "
            "(a vorbisfile backend is required). file is skipped.",
            LogLevel::Warning);

    // 呼び出し側が nil 前提で扱えるよう、出力は必ず初期化する。
    sampleData = Data();
    if (samplesPtr != nullptr) {
        *samplesPtr = nullptr;
    }
    if (frames != nullptr) {
        *frames = 0;
    }
    if (channels != nullptr) {
        *channels = 0;
    }
    if (rate != nullptr) {
        *rate = 0;
    }

    return false;
}

}  // namespace ty
