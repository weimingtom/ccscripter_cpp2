// =============================================================================
//  ty/TYLIBSNDFileDecorder.cpp
//  移植元：source/TYLIBSNDFileDecorder.m
//
//  TYLIBSNDFileDecorder.m
//  Tukuyomi
//
//  Created by toveta on Sat Sep 28 2002.
//  Copyright (c) 2002 toveta All rights reserved.
//
//  （原ファイルには BSD ライセンスブロックは無い。ここでも追加しない）
// =============================================================================
//  移植メモ
//
//  元実装は「NSData を一時ファイル（tempPath）へ書き出し、libsndfile の
//  sf_open() / sf_readf_short() / sf_close() で short 列に展開する」だけの薄い
//  ラッパだった。libsndfile は移植先に存在しないため、同じ 2 段階（
//  initWithData で一時ファイル作成 + 形式判定、getSamples で読み出し）を保ったまま、
//  標準ライブラリだけでデコードできる形式を自前で処理する。
//
//  対応形式（この実装でデコードできるもの）:
//    * WAVE  リニア PCM 8bit(unsigned) / 16bit(little endian)
//    * AIFF  リニア PCM 8bit(signed)  / 16bit(big endian)
//    * AU    リニア PCM 8bit(signed)  / 16bit(big endian)
//
//  非対応（initWithData が false を返し、呼び出し側が次のデコーダへフォールバック）:
//    * ADPCM / µ-law / A-law / float / 24bit 以上
//    * MP3 / FLAC / その他 libsndfile 固有形式
//  → これらは libsndfile 等の音声バックエンドが必要。差し替え点は
//     decodeWave() の先頭にある「バックエンド挿入点」コメントを参照。
// =============================================================================
#include "TYLIBSNDFileDecorder.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "foundation/FileManager.h"
#include "foundation/Log.h"
#include "foundation/StringUtil.h"

namespace ty {

namespace {

// 一時ファイル名。原実装はバンドルの resourcePath 配下の固定名 ".TEMP" だった。
// 移植後も同じ固定名を使う（原実装と同じく、同時に 2 つのデコーダを生かすと
// 取り合いになる。デコードは TYWave2Aiff 内で 1 件ずつ完結するため実害は無い）。
constexpr char TEMP_FILE_NAME[] = ".TEMP";

// 1 サンプルあたりの許容上限（壊れたヘッダによる過大な確保を防ぐ）。
// 64M サンプル ≒ 128MB。原実装はヘッダを信じて無条件に malloc していた。
constexpr long long MAX_SAMPLE_COUNT = 64LL * 1024 * 1024;

// ヘッダから読み取った形式情報
struct WaveFormatInfo {
    int frames = 0;
    int channels = 0;
    int rate = 0;
};

// --- バイト列アクセス --------------------------------------------------------
uint16_t readLittleShort(const uint8_t* ptr) {
    return static_cast<uint16_t>(ptr[0] | (ptr[1] << 8));
}

uint32_t readLittleInt(const uint8_t* ptr) {
    return static_cast<uint32_t>(ptr[0]) | (static_cast<uint32_t>(ptr[1]) << 8) |
           (static_cast<uint32_t>(ptr[2]) << 16) | (static_cast<uint32_t>(ptr[3]) << 24);
}

uint16_t readBigShort(const uint8_t* ptr) {
    return static_cast<uint16_t>((ptr[0] << 8) | ptr[1]);
}

uint32_t readBigInt(const uint8_t* ptr) {
    return (static_cast<uint32_t>(ptr[0]) << 24) | (static_cast<uint32_t>(ptr[1]) << 16) |
           (static_cast<uint32_t>(ptr[2]) << 8) | static_cast<uint32_t>(ptr[3]);
}

// AIFF の COMM チャンクが持つ 80bit extended float を整数のサンプリングレートへ。
// 音声ファイルで使われる範囲（整数値）だけを扱えばよいので、
// 符号 + 15bit 指数 + 64bit 仮数という定義どおりに復元する。
int readExtendedRate(const uint8_t* ptr) {
    const int sign = (ptr[0] & 0x80) ? -1 : 1;
    const int exponent = ((ptr[0] & 0x7f) << 8) | ptr[1];
    uint64_t mantissa = 0;
    for (int i = 0; i < 8; ++i) {
        mantissa = (mantissa << 8) | ptr[2 + i];
    }
    if (mantissa == 0 || exponent == 0) {
        return 0;
    }
    // value = sign * mantissa * 2^(exponent - 16383 - 63)
    const int shift = exponent - 16383 - 63;
    const double value = std::ldexp(static_cast<double>(mantissa), shift) * sign;
    if (!(value >= 1.0) || value > 1000000.0) {
        return 0;
    }
    return static_cast<int>(value + 0.5);
}

// 1 フレームあたりのバイト数
int bytesPerFrame(int channels, int bits) { return channels * (bits / 8); }

// デコード結果のバッファを確保できるサイズか
bool checkSampleCount(long long count, std::string* error) {
    if (count <= 0) {
        *error = "decoded data is empty";
        return false;
    }
    if (count > MAX_SAMPLE_COUNT) {
        *error = "decoded data is too large (over " + std::to_string(MAX_SAMPLE_COUNT) + " samples)";
        return false;
    }
    return true;
}

// =============================================================================
//  WAVE (RIFF)
// =============================================================================
bool decodeRiffWave(const Data& data, WaveFormatInfo* info, std::vector<short>* samples,
                    std::string* error) {
    const uint8_t* ptr = data.bytes();
    const size_t length = data.length();

    size_t pos = 12;
    int formatTag = 0;
    int channels = 0;
    int blocksize = 0;
    int bits = 0;
    long long rate = 0;
    size_t dataOffset = 0;
    size_t dataBytes = 0;
    bool haveFormat = false;
    bool haveData = false;

    while (pos + 8 <= length) {
        const uint8_t* chunk = ptr + pos;
        const uint32_t chunkSize = readLittleInt(chunk + 4);
        const size_t body = pos + 8;

        if (std::memcmp(chunk, "fmt ", 4) == 0) {
            if (chunkSize < 16 || body + 16 > length) {
                *error = "wave fmt chunk is broken";
                return false;
            }
            formatTag = readLittleShort(ptr + body);
            channels = readLittleShort(ptr + body + 2);
            rate = readLittleInt(ptr + body + 4);
            blocksize = readLittleShort(ptr + body + 12);
            bits = readLittleShort(ptr + body + 14);
            haveFormat = true;
        } else if (std::memcmp(chunk, "data", 4) == 0) {
            dataOffset = body;
            dataBytes = chunkSize;
            if (dataOffset > length) {
                dataOffset = length;
            }
            if (dataBytes > length - dataOffset) {
                dataBytes = length - dataOffset;
            }
            haveData = true;
        }

        // チャンクは 2 バイト境界に揃えられる
        pos = body + chunkSize + (chunkSize & 1u);
    }

    if (!haveFormat) {
        *error = "wave fmt chunk is not found";
        return false;
    }
    if (!haveData) {
        *error = "wave data chunk is not found";
        return false;
    }
    if (formatTag != 1) {
        // 原実装は libsndfile が ADPCM / float 等もデコードしていた。
        // 移植後はリニア PCM のみ。バックエンドを挿す場合はここで振り分ける。
        *error = "wave format " + std::to_string(formatTag) +
                 " is not supported (only linear PCM 8/16bit)";
        return false;
    }
    if (bits != 8 && bits != 16) {
        *error = "wave " + std::to_string(bits) +
                 " bits per sample is not supported (only 8/16bit)";
        return false;
    }
    if (channels < 1 || channels > 32) {
        *error = "wave channel count " + std::to_string(channels) + " is not supported";
        return false;
    }
    if (rate <= 0 || rate > 1000000) {
        *error = "wave sampling rate " + std::to_string(rate) + " is not supported";
        return false;
    }
    if (blocksize <= 0) {
        *error = "wave block align is broken";
        return false;
    }

    const int frameBytes = bytesPerFrame(channels, bits);
    const long long frames = static_cast<long long>(dataBytes) / frameBytes;
    const long long count = frames * channels;
    if (!checkSampleCount(count, error)) {
        return false;
    }

    info->frames = static_cast<int>(frames);
    info->channels = channels;
    info->rate = static_cast<int>(rate);

    if (samples != nullptr) {
        samples->resize(static_cast<size_t>(count));
        const uint8_t* src = ptr + dataOffset;
        // WAVE は符号無し 8bit / 符号付き 16bit リトルエンディアン。
        // libsndfile の sf_readf_short と同じスケーリングで short へ変換する。
        if (bits == 8) {
            for (long long i = 0; i < count; ++i) {
                (*samples)[static_cast<size_t>(i)] = static_cast<short>((src[i] - 128) * 256);
            }
        } else {
            for (long long i = 0; i < count; ++i) {
                (*samples)[static_cast<size_t>(i)] =
                    static_cast<short>(static_cast<int16_t>(readLittleShort(src + i * 2)));
            }
        }
    }
    return true;
}

// =============================================================================
//  AIFF (FORM)
// =============================================================================
bool decodeAiff(const Data& data, WaveFormatInfo* info, std::vector<short>* samples,
                std::string* error) {
    const uint8_t* ptr = data.bytes();
    const size_t length = data.length();

    size_t pos = 12;
    int channels = 0;
    long long declaredFrames = 0;
    int bits = 0;
    long long rate = 0;
    size_t dataOffset = 0;
    size_t dataBytes = 0;
    bool haveComm = false;
    bool haveSsnd = false;

    while (pos + 8 <= length) {
        const uint8_t* chunk = ptr + pos;
        const uint32_t chunkSize = readBigInt(chunk + 4);
        const size_t body = pos + 8;

        if (std::memcmp(chunk, "COMM", 4) == 0) {
            if (chunkSize < 18 || body + 18 > length) {
                *error = "aiff COMM chunk is broken";
                return false;
            }
            channels = readBigShort(ptr + body);
            declaredFrames = readBigInt(ptr + body + 2);
            bits = readBigShort(ptr + body + 6);
            rate = readExtendedRate(ptr + body + 8);
            haveComm = true;
        } else if (std::memcmp(chunk, "SSND", 4) == 0) {
            if (chunkSize < 8 || body + 8 > length) {
                *error = "aiff SSND chunk is broken";
                return false;
            }
            const uint32_t offset = readBigInt(ptr + body);
            const size_t start = body + 8 + offset;
            if (start > length) {
                *error = "aiff SSND offset is broken";
                return false;
            }
            dataOffset = start;
            // チャンクサイズから offset(4)+blockSize(4)+offset フィールドを引く
            const size_t skip = 8 + static_cast<size_t>(offset);
            dataBytes = (chunkSize > skip) ? static_cast<size_t>(chunkSize) - skip : 0;
            if (dataBytes > length - dataOffset) {
                dataBytes = length - dataOffset;
            }
            haveSsnd = true;
        }

        pos = body + chunkSize + (chunkSize & 1u);
    }

    if (!haveComm) {
        *error = "aiff COMM chunk is not found";
        return false;
    }
    if (!haveSsnd) {
        *error = "aiff SSND chunk is not found";
        return false;
    }
    if (bits != 8 && bits != 16) {
        *error = "aiff " + std::to_string(bits) + " bits per sample is not supported (only 8/16bit)";
        return false;
    }
    if (channels < 1 || channels > 32) {
        *error = "aiff channel count " + std::to_string(channels) + " is not supported";
        return false;
    }
    if (rate <= 0 || rate > 1000000) {
        *error = "aiff sampling rate is not supported";
        return false;
    }

    // COMM の frames と実データ長の小さい方を採る（壊れたヘッダ対策）
    const int frameBytes = bytesPerFrame(channels, bits);
    long long frames = static_cast<long long>(dataBytes) / frameBytes;
    if (declaredFrames > 0 && declaredFrames < frames) {
        frames = declaredFrames;
    }
    const long long count = frames * channels;
    if (!checkSampleCount(count, error)) {
        return false;
    }

    info->frames = static_cast<int>(frames);
    info->channels = channels;
    info->rate = static_cast<int>(rate);

    if (samples != nullptr) {
        samples->resize(static_cast<size_t>(count));
        const uint8_t* src = ptr + dataOffset;
        // AIFF は符号付き 8bit / 16bit ビッグエンディアン。
        if (bits == 8) {
            for (long long i = 0; i < count; ++i) {
                (*samples)[static_cast<size_t>(i)] =
                    static_cast<short>(static_cast<int8_t>(src[i]) * 256);
            }
        } else {
            for (long long i = 0; i < count; ++i) {
                (*samples)[static_cast<size_t>(i)] =
                    static_cast<short>(static_cast<int16_t>(readBigShort(src + i * 2)));
            }
        }
    }
    return true;
}

// =============================================================================
//  AU (.snd)
// =============================================================================
bool decodeAu(const Data& data, WaveFormatInfo* info, std::vector<short>* samples,
              std::string* error) {
    const uint8_t* ptr = data.bytes();
    const size_t length = data.length();

    if (length < 24) {
        *error = "au header is too short";
        return false;
    }

    const long long offset = readBigInt(ptr + 4);
    const long long declaredSize = readBigInt(ptr + 8);
    const long long encoding = readBigInt(ptr + 12);
    const long long rate = readBigInt(ptr + 16);
    const long long channels = readBigInt(ptr + 20);

    if (offset < 24 || static_cast<size_t>(offset) > length) {
        *error = "au data offset is broken";
        return false;
    }
    if (channels < 1 || channels > 32) {
        *error = "au channel count " + std::to_string(channels) + " is not supported";
        return false;
    }
    if (rate <= 0 || rate > 1000000) {
        *error = "au sampling rate " + std::to_string(rate) + " is not supported";
        return false;
    }

    // AU の符号化: 2 = 8bit リニア / 3 = 16bit リニア
    // （1 = µ-law, 4 = 24bit, 5 = 32bit, 6 = float, 7 = double は非対応）
    int bits = 0;
    if (encoding == 2) {
        bits = 8;
    } else if (encoding == 3) {
        bits = 16;
    } else {
        *error = "au encoding " + std::to_string(encoding) +
                 " is not supported (only 8/16bit linear)";
        return false;
    }

    size_t dataOffset = static_cast<size_t>(offset);
    size_t dataBytes = length - dataOffset;
    // dataSize が 0 や 0xffffffff の場合はファイル末尾までとみなす
    if (declaredSize > 0 && static_cast<size_t>(declaredSize) < dataBytes) {
        dataBytes = static_cast<size_t>(declaredSize);
    }

    const int frameBytes = bytesPerFrame(static_cast<int>(channels), bits);
    const long long frames = static_cast<long long>(dataBytes) / frameBytes;
    const long long count = frames * channels;
    if (!checkSampleCount(count, error)) {
        return false;
    }

    info->frames = static_cast<int>(frames);
    info->channels = static_cast<int>(channels);
    info->rate = static_cast<int>(rate);

    if (samples != nullptr) {
        samples->resize(static_cast<size_t>(count));
        const uint8_t* src = ptr + dataOffset;
        // AU は符号付き 8bit / 16bit ビッグエンディアン。
        if (bits == 8) {
            for (long long i = 0; i < count; ++i) {
                (*samples)[static_cast<size_t>(i)] =
                    static_cast<short>(static_cast<int8_t>(src[i]) * 256);
            }
        } else {
            for (long long i = 0; i < count; ++i) {
                (*samples)[static_cast<size_t>(i)] =
                    static_cast<short>(static_cast<int16_t>(readBigShort(src + i * 2)));
            }
        }
    }
    return true;
}

// =============================================================================
//  形式判定 + デコード
//
//  samples が nullptr のときはヘッダ解析だけを行う（initWithData 用）。
// =============================================================================
bool decodeWave(const Data& data, WaveFormatInfo* info, std::vector<short>* samples,
                std::string* error) {
    if (data.bytes() == nullptr || data.length() < 12) {
        *error = "source data is empty or too short";
        return false;
    }

    const uint8_t* ptr = data.bytes();
    const std::string magic(reinterpret_cast<const char*>(ptr), 4);

    if (magic == "RIFF") {
        if (std::memcmp(ptr + 8, "WAVE", 4) != 0) {
            *error = "RIFF data is not WAVE";
            return false;
        }
        return decodeRiffWave(data, info, samples, error);
    }
    if (magic == "FORM") {
        if (std::memcmp(ptr + 8, "AIFF", 4) != 0 && std::memcmp(ptr + 8, "AIFC", 4) != 0) {
            *error = "FORM data is not AIFF";
            return false;
        }
        if (std::memcmp(ptr + 8, "AIFC", 4) == 0) {
            // AIFC（圧縮 AIFF）は非対応。リニアの AIFF のみ扱う。
            *error = "compressed AIFF (AIFC) is not supported (only linear PCM AIFF)";
            return false;
        }
        return decodeAiff(data, info, samples, error);
    }
    if (magic == ".snd") {
        // リトルエンディアンの AU（"dns."）は規格外なので扱わない。
        return decodeAu(data, info, samples, error);
    }

    // ---- バックエンド挿入点 -------------------------------------------------
    //  ここに到達する形式（ADPCM を含む WAVE, µ-law, MP3, FLAC, CAF 等）は
    //  libsndfile 等のデコーダが必要。実バックエンドを積む場合は、この直前に
    //  バックエンドのデコード関数を呼び出し、成功したら info と samples を
    //  埋めて true を返すようにする。失敗時は error に理由を入れて false。
    // -------------------------------------------------------------------------
    *error = "unsupported audio format (needs an audio decoding backend)";
    return false;
}

// 原実装が使っていた一時ファイルの置き場所。
// 原: [[[NSBundle bundleForClass:[self class]] resourcePath] stringByAppendingPathComponent:@".TEMP"]
// 移植後: アプリケーションの資源ディレクトリ。書き込めない場合は OS の一時ディレクトリ。
std::string makeTempPath() {
    std::string directory = file::resourceDirectory();
    if (directory.empty() || !file::isWritable(directory)) {
        directory = file::temporaryDirectory();
    }
    if (directory.empty()) {
        directory = file::currentDirectoryPath();
    }
    return stringByAppendingPathComponent(directory, TEMP_FILE_NAME);
}

}  // namespace

// =============================================================================
//  TYLIBSNDFileDecorder
// =============================================================================

// 原 -dealloc。一時ファイルを削除し、展開済みのサンプル列を解放する。
TYLIBSNDFileDecorder::~TYLIBSNDFileDecorder() {
    if (!tempPath.empty()) {
        if (!file::removeFile(tempPath)) {
            ty::log("TYLIBSNDFileDecorder: can't remove temp file = " + tempPath, LogLevel::Debug);
        }
        tempPath.clear();
    }
    delete[] samples;
    samples = nullptr;
}

// 原 -(id)initWithData:(NSData*)sourceData
//  一時ファイルへ書き出し、デコード可能な形式かどうかを判定する。
//  非対応形式なら false（原は nil を返していた）を返し、呼び出し側は
//  次のデコーダへフォールバックする。
bool TYLIBSNDFileDecorder::initWithData(const Data& sourceData) {
    // 原: [sourceData writeToFile:tempPath atomically:NO];
    if (sourceData.length() == 0) {
        ty::log("TYLIBSNDFileDecorder: source data is empty", LogLevel::Warning);
        return false;
    }

    tempPath = makeTempPath();
    if (!sourceData.writeToFile(tempPath, false)) {
        ty::log("TYLIBSNDFileDecorder: can't write temp file = " + tempPath, LogLevel::Warning);
        tempPath.clear();
        return false;
    }

    // 形式判定（ヘッダ解析のみ。ここで false なら libsndfile でも開けなかった形式）。
    WaveFormatInfo info;
    std::string error;
    if (!decodeWave(sourceData, &info, nullptr, &error)) {
        ty::log("TYLIBSNDFileDecorder: " + error, LogLevel::Warning);
        // デコードできないので一時ファイルは残さない
        file::removeFile(tempPath);
        tempPath.clear();
        return false;
    }

    return true;
}

// 原 -(BOOL)getSamples:frames:channels:rate:
//  一時ファイルを読み直して short 列へ展開する。バッファはこのオブジェクトが所有する。
bool TYLIBSNDFileDecorder::getSamples(short** samplesPtr, int* frames, int* channels, int* rate) {
    if (tempPath.empty()) {
        ty::log("TYLIBSNDFileDecorder: initWithData is not called or failed", LogLevel::Warning);
        return false;
    }

    const Data sourceData = Data::withContentsOfFile(tempPath);
    if (sourceData.length() == 0) {
        ty::log("TYLIBSNDFileDecorder: can't read temp file = " + tempPath, LogLevel::Warning);
        return false;
    }

    WaveFormatInfo info;
    std::vector<short> decoded;
    std::string error;
    if (!decodeWave(sourceData, &info, &decoded, &error)) {
        ty::log("TYLIBSNDFileDecorder: " + error, LogLevel::Warning);
        return false;
    }
    if (decoded.empty()) {
        ty::log("TYLIBSNDFileDecorder: decoded data is empty", LogLevel::Warning);
        return false;
    }

    // 直前の呼び出しで確保したバッファがあれば解放する（原実装は上書きしてリークした）。
    delete[] samples;
    samples = nullptr;

    try {
        samples = new short[decoded.size()];
    } catch (const std::bad_alloc&) {
        ty::log("TYLIBSNDFileDecorder: can't allocate sample buffer", LogLevel::Error);
        return false;
    }
    std::memcpy(samples, decoded.data(), decoded.size() * sizeof(short));

    if (samplesPtr != nullptr) {
        *samplesPtr = samples;
    }
    if (frames != nullptr) {
        *frames = info.frames;
    }
    if (channels != nullptr) {
        *channels = info.channels;
    }
    if (rate != nullptr) {
        *rate = info.rate;
    }

    return true;
}

}  // namespace ty
