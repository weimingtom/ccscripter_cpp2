// =============================================================================
//  ty/spb.cpp
//  移植元：source/spb.m
//
//  spb.m
//  Tukuyomi
//
//  Created by toveta on Mon Jun 17 2002.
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
#include "spb.h"

#include <cstddef>
#include <cstdint>
#include <vector>

#include "foundation/Bitmap.h"
#include "foundation/Log.h"

namespace ty {

namespace {

#define BPP 3

// 展開後データサイズの上限（原実装には無い安全弁）
constexpr size_t kMaxSpbDataSize = 512u * 1024u * 1024u;

// -----------------------------------------------------------------------------
// 原コードのビット読み出しマクロ
//
//   #define BIT_GETN(d,n)                       \
//   if (remain_bit < n) {                       \
//       if (src >= data + encode_size) break;   \
//       bits = (bits << 8) | *src++;            \
//       remain_bit += 8;                        \
//   }                                           \
//   remain_bit -= n;                            \
//   d = (bits >> remain_bit) & ((1 << n) - 1);
//
//   #define BIT_GET8(d)                         \
//   if (remain_bit < 8) {                       \
//       if (src >= data + encode_size) break;   \
//       bits = (bits << 8) | *src++;            \
//   }                                           \
//   d = (bits >> remain_bit);
//
// ビット順は **MSB ファースト**（bits に新しいバイトを下位へ継ぎ足し、
// remain_bit 個の未消費ビットのうち上位から取り出す）。
//
// BIT_GET8 が remain_bit を変化させないのは原実装の通り：8 ビット読み出して
// 8 ビット消費するので、未消費ビット数は変わらない。
// マクロ内の break は「呼び出し箇所を含む最も内側のループ」を抜ける、という
// 原実装の制御フローを再現するため、EOF を戻り値で返す形にした。
// -----------------------------------------------------------------------------
class SpbBitReader {
public:
    SpbBitReader(const unsigned char* data, size_t encode_size, size_t available)
        : src_(data), end_(data + (encode_size < available ? encode_size : available)) {}

    // 原 BIT_GETN(d,n)
    bool getN(int n, int& d) {
        if (remain_bit < n) {
            if (src_ >= end_) return false;  // 原 break
            bits = (bits << 8) | *src_++;
            remain_bit += 8;
        }
        remain_bit -= n;
        d = static_cast<int>((bits >> remain_bit) & ((1u << n) - 1u));
        return true;
    }

    // 原 BIT_GET8(d)
    bool get8(unsigned char& d) {
        if (remain_bit < 8) {
            if (src_ >= end_) return false;  // 原 break
            bits = (bits << 8) | *src_++;
        }
        d = static_cast<unsigned char>(bits >> remain_bit);
        return true;
    }

private:
    const unsigned char* src_;
    const unsigned char* end_;
    unsigned int bits = 0;
    int remain_bit = 0;
};

}  // namespace

// 原 NSBitmapImageRep* TYGetSpbWithData(NSData* d,size_t encode_size,size_t decode_size)
//
// 移植メモ：
//  - 原実装のデータ配置をそのまま使う。SPB は
//      +0 : width  (16bit ビッグエンディアン)
//      +2 : height (16bit ビッグエンディアン)
//      +4-: プレーン圧縮データ（B, G, R の順に 3 プレーン）
//    で、各プレーンは「先頭 1 バイト生 + 以降 4 バイト単位の差分符号」。
//    各プレーンは width*height バイトで、行の並びは
//    1 行目が左→右、2 行目が右→左…（市松状）になっている（原実装のまま）。
//  - 原実装は NSBitmapImageRep（3 サンプル、アルファ無し）を作って
//    data_bmp をそのまま memcpy していた。移植後の Bitmap は RGBA8 かつ
//    内部行 0 が最下行（左下原点）なので、BGR→RGBA 変換と上下反転を行う。
//  - decode_size は原実装でも未使用（width*height*BPP で決まる）。
Ptr<Bitmap> TYGetSpbWithData(const Data& d, size_t encode_size, size_t decode_size) {
    (void)decode_size;  // 原実装でも未使用

    const unsigned char* data = d.bytes();
    if (!data || d.length() < 4) {
        logf("spb: data too short (%zu bytes)", d.length());
        return nullptr;
    }

    const int width = (data[0] << 8) + data[1];   // NSSwapBigShortToHost(get_mem_be16(&data[0]))
    const int height = (data[2] << 8) + data[3];  // NSSwapBigShortToHost(get_mem_be16(&data[2]))

    TY_ASSERT((width > 0), "width is ileagal");    // 原 NSCAssert(width > 0)
    TY_ASSERT((height > 0), "height is ileagal");  // 原 NSCAssert(height > 0)

    const size_t data_size = static_cast<size_t>(width) * static_cast<size_t>(height) * BPP;
    if (data_size > kMaxSpbDataSize) {
        logf("spb: image too large (%dx%d)", width, height);
        return nullptr;
    }

    // 原 data_bmp = [[NSMutableData dataWithLength:width*height*BPP] mutableBytes]
    std::vector<unsigned char> data_bmp(data_size, 0);
    // 原 tmp_data は tmp_data_size + 4 バイト。nbit==0 の分岐が 4 バイトまとめて
    // 書き込むため、原実装も 4 バイト多めに確保している（それをそのまま残す）。
    const size_t tmp_data_size = static_cast<size_t>(width) * static_cast<size_t>(height);
    std::vector<unsigned char> tmp_data(tmp_data_size + 4, 0);

    SpbBitReader reader(data + 4, encode_size >= 4 ? encode_size - 4 : 0, d.length() - 4);

    unsigned char* dest = tmp_data.data();
    int nbit, mask, t;
    int i, j;
    unsigned char ch = 0;

    // 原 for (rgb = 2; rgb >= 0; rgb--, dest = tmp_data)
    for (int rgb = 2; rgb >= 0; rgb--, dest = tmp_data.data()) {
        // 原 BIT_GET8(ch); BIT_SET();  （ここでの break は rgb ループを抜ける）
        if (!reader.get8(ch)) break;
        *dest++ = ch;

        while (dest < tmp_data.data() + tmp_data_size) {
            // 原 BIT_GETN(nbit, 3)  （ここでの break は while を抜ける）
            if (!reader.getN(3, nbit)) break;
            if (nbit == 0) {
                // 直前の値が 4 バイト連続（原実装は 4 回 BIT_SET するだけ）
                *dest++ = ch;
                *dest++ = ch;
                *dest++ = ch;
                *dest++ = ch;
                continue;
            }

            if (nbit == 7) {
                if (!reader.getN(1, mask)) break;  // ここでの break は while を抜ける
                mask++;
            } else {
                mask = nbit + 2;
            }

            for (i = 0; i < 4; i++) {
                if (mask == 8) {
                    if (!reader.get8(ch)) break;  // 原 break は for を抜ける
                } else {
                    if (!reader.getN(mask, t)) break;  // 原 break は for を抜ける
                    if (t & 1) {
                        ch += static_cast<unsigned char>((t >> 1) + 1);
                    } else {
                        ch -= static_cast<unsigned char>(t >> 1);
                    }
                }
                *dest++ = ch;
            }
            // 原実装では for を break した場合も while の条件判定に戻る
        }

        // プレーンを data_bmp へ（1 行目左→右、2 行目右→左…の市松配置）
        {
            const unsigned char* p = tmp_data.data();
            unsigned char* q = data_bmp.data() + rgb;
            for (j = 0; j < height / 2; j++) {
                for (i = 0; i < width; i++) {
                    *q = *p++;
                    q += 3;
                }
                q += static_cast<std::ptrdiff_t>(width) * 3;
                for (i = 0; i < width; i++) {
                    q -= 3;
                    *q = *p++;
                }
                q += static_cast<std::ptrdiff_t>(width) * 3;
            }
            if (height & 1) {
                for (i = 0; i < width; i++) {
                    *q = *p++;
                    q += 3;
                }
            }
        }
    }

    // オブジェクトの作成とデータ転送
    Ptr<Bitmap> bitmap = Bitmap::create(width, height, false);
    if (!bitmap) return nullptr;
    unsigned char* bmp = bitmap->bitmapData();
    for (int y = 0; y < height; ++y) {
        // data_bmp は上端が行 0（Cocoa の NSBitmapImageRep と同じ）。
        // Bitmap の内部行 0 は最下行なので上下を入れ替える。
        const unsigned char* row =
            data_bmp.data() + static_cast<size_t>(height - 1 - y) * static_cast<size_t>(width) * 3u;
        unsigned char* out = bmp + static_cast<size_t>(y) * static_cast<size_t>(width) * 4u;
        for (int x = 0; x < width; ++x) {
            out[x * 4 + 0] = row[x * 3 + 0];
            out[x * 4 + 1] = row[x * 3 + 1];
            out[x * 4 + 2] = row[x * 3 + 2];
            out[x * 4 + 3] = 255;  // 原実装は hasAlpha:NO
        }
    }
    return bitmap;
}

#undef BPP

}  // namespace ty
