// =============================================================================
//  ty/foundation/ImageCodec.cpp
//  画像デコード／エンコード。NScripter 資産の主形式である BMP を内蔵し、
//  PNG/JPEG 等は registerDecoder() で追加できる。
//
//  移植元：source/TYResourceServer.m（NSImage initWithData: で読み込む箇所）
//          source/TYImageUtil.m（NSBitmapImageRep initWithData: TIFFRepresentation）
// =============================================================================
#include "foundation/ImageCodec.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "foundation/Log.h"
#include "foundation/StringUtil.h"

namespace ty {

namespace {

// 登録された追加デコーダ
std::mutex& decoderMutex() {
    static std::mutex mutex;
    return mutex;
}

std::map<int, std::function<Ptr<Bitmap>(const Data&)>>& decoderRegistry() {
    static std::map<int, std::function<Ptr<Bitmap>(const Data&)>> registry;
    return registry;
}

int& nextDecoderId() {
    static int id = 0;
    return id;
}

inline uint16_t readU16LE(const uint8_t* p) {
    return static_cast<uint16_t>(p[0] | (p[1] << 8));
}
inline uint32_t readU32LE(const uint8_t* p) {
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}
inline int32_t readS32LE(const uint8_t* p) { return static_cast<int32_t>(readU32LE(p)); }

void writeU16LE(std::vector<uint8_t>& out, uint16_t value) {
    out.push_back(static_cast<uint8_t>(value & 0xFF));
    out.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
}
void writeU32LE(std::vector<uint8_t>& out, uint32_t value) {
    writeU16LE(out, static_cast<uint16_t>(value & 0xFFFF));
    writeU16LE(out, static_cast<uint16_t>((value >> 16) & 0xFFFF));
}

// マスクから 1 チャンネル分の値を取り出す
inline uint8_t extractMask(uint32_t pixel, uint32_t mask) {
    if (mask == 0) return 0xFF;
    int shift = 0;
    uint32_t m = mask;
    while (m && !(m & 1u)) {
        m >>= 1u;
        ++shift;
    }
    uint32_t maxValue = m;
    const uint32_t value = (pixel & mask) >> shift;
    if (maxValue == 0) return 0;
    return static_cast<uint8_t>((value * 255u) / maxValue);
}

}  // namespace

std::string ImageCodec::sniffFormat(const Data& data) {
    if (data.length() < 2) return "unknown";
    const uint8_t* p = data.bytes();
    if (data.length() >= 2 && p[0] == 'B' && p[1] == 'M') return "BMP";
    if (data.length() >= 8 && p[0] == 0x89 && p[1] == 'P' && p[2] == 'N' && p[3] == 'G') return "PNG";
    if (data.length() >= 3 && p[0] == 0xFF && p[1] == 0xD8 && p[2] == 0xFF) return "JPG";
    if (data.length() >= 6 && p[0] == 'G' && p[1] == 'I' && p[2] == 'F') return "GIF";
    if (data.length() >= 4 &&
        ((p[0] == 'I' && p[1] == 'I' && p[2] == 0x2A && p[3] == 0x00) ||
         (p[0] == 'M' && p[1] == 'M' && p[2] == 0x00 && p[3] == 0x2A))) {
        return "TIFF";
    }
    return "unknown";
}

Ptr<Bitmap> ImageCodec::decode(const Data& data) {
    if (data.length() == 0) return nullptr;
    const std::string format = sniffFormat(data);
    if (format == "BMP") {
        return decodeBMP(data);
    }
    // 追加デコーダ（PNG/JPEG 等）
    std::lock_guard<std::mutex> lock(decoderMutex());
    for (const auto& entry : decoderRegistry()) {
        if (auto bitmap = entry.second(data)) {
            return bitmap;
        }
    }
    logf("ImageCodec: unsupported image format \"%s\" (%zu bytes)", format.c_str(),
         static_cast<size_t>(data.length()));
    return nullptr;
}

Ptr<Bitmap> ImageCodec::decodeFile(const std::string& path) {
    const Data data = Data::withContentsOfFile(path);
    if (data.length() == 0) {
        logf("ImageCodec: cannot read image file \"%s\"", path.c_str());
        return nullptr;
    }
    return decode(data);
}

Ptr<Bitmap> ImageCodec::decodeBMP(const Data& data) {
    const uint8_t* p = data.bytes();
    const size_t length = data.length();
    if (length < 26 || p[0] != 'B' || p[1] != 'M') return nullptr;

    const uint32_t pixelOffset = readU32LE(p + 10);
    const uint32_t headerSize = readU32LE(p + 14);
    if (length < 14u + headerSize) return nullptr;

    const int32_t rawWidth = readS32LE(p + 18);
    const int32_t rawHeight = readS32LE(p + 22);
    const uint16_t planes = readU16LE(p + 26);
    const uint16_t bitCount = readU16LE(p + 28);
    const uint32_t compression = readU32LE(p + 30);
    uint32_t colorsUsed = 0;
    if (headerSize >= 40) {
        colorsUsed = readU32LE(p + 46);
    }
    if (planes != 1) return nullptr;
    if (rawWidth <= 0 || rawHeight == 0) return nullptr;

    const bool topDown = rawHeight < 0;
    const int width = static_cast<int>(rawWidth);
    const int height = static_cast<int>(rawHeight < 0 ? -rawHeight : rawHeight);
    if (width > 32768 || height > 32768) return nullptr;
    if (bitCount != 1 && bitCount != 4 && bitCount != 8 && bitCount != 16 && bitCount != 24 &&
        bitCount != 32) {
        return nullptr;
    }
    if (compression != 0 && compression != 3 && compression != 6) return nullptr;

    uint32_t redMask = 0;
    uint32_t greenMask = 0;
    uint32_t blueMask = 0;
    uint32_t alphaMask = 0;
    if (compression == 3 || compression == 6) {
        if (headerSize >= 52) {
            redMask = readU32LE(p + 54);
            greenMask = readU32LE(p + 58);
            blueMask = readU32LE(p + 62);
            if (headerSize >= 56) {
                alphaMask = readU32LE(p + 66);
            }
        } else {
            // BITMAPINFOHEADER 直後の 3 マスク
            const size_t maskOffset = 14u + headerSize;
            if (length < maskOffset + 12u) return nullptr;
            redMask = readU32LE(p + maskOffset);
            greenMask = readU32LE(p + maskOffset + 4);
            blueMask = readU32LE(p + maskOffset + 8);
        }
    }
    if ((compression == 0 || compression == 3) && bitCount == 16 && redMask == 0) {
        redMask = 0x7C00;
        greenMask = 0x03E0;
        blueMask = 0x001F;
    }
    if (bitCount == 32 && redMask == 0 && (compression == 3 || compression == 6)) {
        redMask = 0x00FF0000;
        greenMask = 0x0000FF00;
        blueMask = 0x000000FF;
    }

    // パレット
    std::vector<uint8_t> paletteRGB;
    if (bitCount <= 8) {
        uint32_t entryCount = colorsUsed;
        if (entryCount == 0) entryCount = 1u << bitCount;
        const size_t paletteOffset = 14u + headerSize;
        if (paletteOffset + static_cast<size_t>(entryCount) * 4u > length) return nullptr;
        paletteRGB.resize(static_cast<size_t>(entryCount) * 3u);
        for (uint32_t i = 0; i < entryCount; ++i) {
            const uint8_t* entry = p + paletteOffset + i * 4u;
            paletteRGB[i * 3u] = entry[2];
            paletteRGB[i * 3u + 1] = entry[1];
            paletteRGB[i * 3u + 2] = entry[0];
        }
    }

    const size_t rowStride = ((static_cast<size_t>(width) * bitCount + 31u) / 32u) * 4u;
    const size_t requiredPixels = rowStride * static_cast<size_t>(height);
    if (pixelOffset + requiredPixels > length) return nullptr;

    auto bitmap = Bitmap::create(width, height, bitCount == 32 || bitCount == 16);
    unsigned char* dest = bitmap->bitmapData();

    // 32bpp BI_RGB でアルファが全て 0 の場合は不透明として扱う
    bool alphaAllZero = true;
    if (bitCount == 32 && alphaMask == 0) {
        for (int y = 0; y < height && alphaAllZero; ++y) {
            const uint8_t* row = p + pixelOffset + static_cast<size_t>(y) * rowStride;
            for (int x = 0; x < width; ++x) {
                if (row[x * 4 + 3] != 0) {
                    alphaAllZero = false;
                    break;
                }
            }
        }
    }

    for (int y = 0; y < height; ++y) {
        // Bitmap の内部行 0 が最下行（左下原点）なので、
        // ボトムアップ BMP はそのまま、トップダウン BMP は上下反転して読む。
        const int sourceY = topDown ? (height - 1 - y) : y;
        const uint8_t* row = p + pixelOffset + static_cast<size_t>(sourceY) * rowStride;
        unsigned char* out = dest + static_cast<size_t>(y) * static_cast<size_t>(width) * 4u;
        for (int x = 0; x < width; ++x) {
            uint8_t r = 0;
            uint8_t g = 0;
            uint8_t b = 0;
            uint8_t a = 255;
            switch (bitCount) {
                case 1: {
                    const int byteIndex = x / 8;
                    const int bitIndex = 7 - (x % 8);
                    const int index = (row[byteIndex] >> bitIndex) & 1;
                    r = paletteRGB[static_cast<size_t>(index) * 3u];
                    g = paletteRGB[static_cast<size_t>(index) * 3u + 1];
                    b = paletteRGB[static_cast<size_t>(index) * 3u + 2];
                    break;
                }
                case 4: {
                    const int byteIndex = x / 2;
                    const int index = (x % 2 == 0) ? (row[byteIndex] >> 4) & 0x0F : row[byteIndex] & 0x0F;
                    r = paletteRGB[static_cast<size_t>(index) * 3u];
                    g = paletteRGB[static_cast<size_t>(index) * 3u + 1];
                    b = paletteRGB[static_cast<size_t>(index) * 3u + 2];
                    break;
                }
                case 8: {
                    const int index = row[x];
                    r = paletteRGB[static_cast<size_t>(index) * 3u];
                    g = paletteRGB[static_cast<size_t>(index) * 3u + 1];
                    b = paletteRGB[static_cast<size_t>(index) * 3u + 2];
                    break;
                }
                case 16: {
                    const uint16_t pixel = readU16LE(row + x * 2);
                    if (redMask != 0) {
                        r = extractMask(pixel, redMask);
                        g = extractMask(pixel, greenMask);
                        b = extractMask(pixel, blueMask);
                        if (alphaMask != 0) a = extractMask(pixel, alphaMask);
                    } else {
                        r = static_cast<uint8_t>(((pixel >> 10) & 0x1F) * 255 / 31);
                        g = static_cast<uint8_t>(((pixel >> 5) & 0x1F) * 255 / 31);
                        b = static_cast<uint8_t>((pixel & 0x1F) * 255 / 31);
                    }
                    break;
                }
                case 24: {
                    b = row[x * 3];
                    g = row[x * 3 + 1];
                    r = row[x * 3 + 2];
                    break;
                }
                case 32: {
                    const uint32_t pixel = readU32LE(row + x * 4);
                    if (redMask != 0) {
                        r = extractMask(pixel, redMask);
                        g = extractMask(pixel, greenMask);
                        b = extractMask(pixel, blueMask);
                        if (alphaMask != 0) a = extractMask(pixel, alphaMask);
                    } else {
                        b = row[x * 4];
                        g = row[x * 4 + 1];
                        r = row[x * 4 + 2];
                        a = alphaAllZero ? 255 : row[x * 4 + 3];
                    }
                    break;
                }
                default:
                    break;
            }
            out[x * 4] = r;
            out[x * 4 + 1] = g;
            out[x * 4 + 2] = b;
            out[x * 4 + 3] = a;
        }
    }
    return bitmap;
}

Data ImageCodec::encodeBMP(const Bitmap& bitmap, bool withAlpha) {
    if (!bitmap.isValid()) return Data();

    const int width = bitmap.width();
    const int height = bitmap.height();
    const bool alpha = withAlpha && bitmap.hasAlpha();
    const int bitCount = alpha ? 32 : 24;
    const size_t rowStride = ((static_cast<size_t>(width) * static_cast<size_t>(bitCount) + 31u) / 32u) * 4u;
    const size_t pixelBytes = rowStride * static_cast<size_t>(height);
    const size_t headerSize = alpha ? 108u : 40u;
    const size_t fileSize = 14u + headerSize + pixelBytes;

    std::vector<uint8_t> out;
    out.reserve(fileSize);
    out.push_back('B');
    out.push_back('M');
    writeU32LE(out, static_cast<uint32_t>(fileSize));
    writeU16LE(out, 0);
    writeU16LE(out, 0);
    writeU32LE(out, static_cast<uint32_t>(14u + headerSize));

    // BITMAPINFOHEADER / BITMAPV4HEADER
    writeU32LE(out, static_cast<uint32_t>(headerSize));
    writeU32LE(out, static_cast<uint32_t>(width));
    writeU32LE(out, static_cast<uint32_t>(height));
    writeU16LE(out, 1);
    writeU16LE(out, static_cast<uint16_t>(bitCount));
    writeU32LE(out, alpha ? 3u : 0u);  // BI_BITFIELDS / BI_RGB
    writeU32LE(out, static_cast<uint32_t>(pixelBytes));
    writeU32LE(out, 2835);  // 72dpi
    writeU32LE(out, 2835);
    writeU32LE(out, 0);
    writeU32LE(out, 0);
    if (alpha) {
        writeU32LE(out, 0x00FF0000u);
        writeU32LE(out, 0x0000FF00u);
        writeU32LE(out, 0x000000FFu);
        writeU32LE(out, 0xFF000000u);
        writeU32LE(out, 0x73524742u);  // LCS_sRGB
        for (int i = 0; i < 9; ++i) writeU32LE(out, 0);   // CIEXYZTRIPLE
        writeU32LE(out, 0);                              // gamma red
        writeU32LE(out, 0);                              // gamma green
        writeU32LE(out, 0);                              // gamma blue
    }

    const unsigned char* pixels = bitmap.bitmapData();
    // Bitmap の内部行 0 が最下行。BMP はボトムアップなのでそのままの順で書き出す。
    for (int y = 0; y < height; ++y) {
        const unsigned char* row = pixels + static_cast<size_t>(y) * static_cast<size_t>(width) * 4u;
        const size_t rowStart = out.size();
        for (int x = 0; x < width; ++x) {
            const uint8_t r = row[x * 4];
            const uint8_t g = row[x * 4 + 1];
            const uint8_t b = row[x * 4 + 2];
            const uint8_t a = row[x * 4 + 3];
            out.push_back(b);
            out.push_back(g);
            out.push_back(r);
            if (alpha) out.push_back(a);
        }
        // 4 バイト境界までパディング
        while (out.size() - rowStart < rowStride) out.push_back(0);
    }
    return Data(out.data(), out.size());
}

int ImageCodec::registerDecoder(std::function<Ptr<Bitmap>(const Data&)> decoder) {
    if (!decoder) return 0;
    std::lock_guard<std::mutex> lock(decoderMutex());
    const int id = ++nextDecoderId();
    decoderRegistry()[id] = std::move(decoder);
    return id;
}

void ImageCodec::unregisterDecoder(int id) {
    std::lock_guard<std::mutex> lock(decoderMutex());
    decoderRegistry().erase(id);
}

bool ImageCodec::canDecodePath(const std::string& path) {
    std::string extension = pathExtension(path);
    extension = lowercase(extension);
    if (extension == "bmp" || extension == "dib") return true;
    std::lock_guard<std::mutex> lock(decoderMutex());
    return !decoderRegistry().empty();
}

}  // namespace ty
