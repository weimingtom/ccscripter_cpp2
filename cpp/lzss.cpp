// =============================================================================
//  ty/lzss.cpp
//  移植元：source/lzss.m
//
//  lzss.h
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
#include "lzss.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "foundation/Log.h"

namespace ty {

namespace {

// 原コードのマクロ（値をそのまま保持。1 ビットも変えない）
#define EI 8
#define EJ 4
#define P 1               /* If match length <= P then output one character */
#define N (1 << EI)       /* buffer size */
#define F ((1 << EJ) + P) /* lookahead buffer size */

// 展開後サイズの上限（原実装には無い安全弁）。壊れた索引が巨大な展開後サイズを
// 主張した場合に std::bad_alloc で落ちないようにするためのもの。
constexpr size_t kMaxDecodedSize = 512u * 1024u * 1024u;

// 原コードはファイルスコープの static 変数を使い回していた。
// 移植後も同じ状態遷移を保つため、1 つの構造体にまとめて名前だけ残す
// （アルゴリズムは原実装と完全に同一）。
struct LzssDecodeState {
    int bit_mask = 0;
    unsigned char buffer[N * 2] = {0};
    long stream_size = 0;
    const unsigned char* fp = nullptr;
    int buf = 0;
};

LzssDecodeState g_state;

// 原 static void init(NSFileHandle *fh,size_t encode_size)
void init(const unsigned char* bytes, size_t encode_size) {
    g_state.stream_size = static_cast<long>(encode_size);
    g_state.fp = bytes;
    g_state.bit_mask = 0;
    g_state.buf = 0;
}

// 原 static int getbit(int n) /* get n bits */
//
// ビット順は **MSB ファースト**。1 バイト読み込むと bit_mask を 128 にし、
// 上位ビットから 1 ビットずつ取り出す。ストリームが尽きたら EOF(-1) を返す。
int getbit(int n) {
    int i, x;

    x = 0;
    for (i = 0; i < n; i++) {
        if (g_state.bit_mask == 0) {
            if (g_state.stream_size-- <= 0) return EOF;
            g_state.buf = *g_state.fp++;
            g_state.bit_mask = 128;
        }
        x <<= 1;
        if (g_state.buf & g_state.bit_mask) x |= 1;
        g_state.bit_mask >>= 1;
    }
    return x;
}

}  // namespace

/*
 * NSA アーカイブの変形 LZSS 展開ルーチン (is_compress == 2)
 *
 * 移植メモ：
 *  - 原実装は NSMutableData を originalSize で確保し、チェック無しに書き込んで
 *    いた（壊れたストリームではバッファオーバーラン）。移植後は
 *    「originalSize バイト書き終えたら止める」ことで同じ正常系の結果を保ちつつ
 *    境界を越えない。
 *  - ストリームが途中で尽きた場合は、それまでに展開できた内容を返す（原実装も
 *    同じ。残りは 0 のまま）。
 *  - 失敗（ハンドルが開けない等）は空の Data（原 nil 相当）。
 */
Data TYDataWithLzssDecodeFromFile(FileHandle& fh, size_t encodeSize, size_t originalSize) {
    // 原 init(fh,encode_size) と同じく、現在位置から encode_size バイト読む
    const Data source = fh.readDataOfLength(encodeSize);
    if (source.length() == 0 && encodeSize != 0) {
        return Data();  // 読み出し失敗
    }
    if (originalSize > kMaxDecodedSize) {
        logf("lzss: decode size too large (%zu bytes)", originalSize);
        return Data();
    }

    Data data(originalSize);  // 原 [NSMutableData dataWithLength:orignal_size]
    unsigned char* p = data.mutableBytes();
    int i, j, k, r, c;
    size_t written = 0;

    init(source.bytes(), source.length());

    for (i = 0; i < N - F; i++) g_state.buffer[i] = ' ';
    r = N - F;
    while ((c = getbit(1)) != EOF) {
        if (written >= originalSize) break;  // 追加：確保した長さを超えない
        if (c) {
            if ((c = getbit(8)) == EOF) break;
            if (written < originalSize) p[written++] = static_cast<unsigned char>(c);
            g_state.buffer[r++] = static_cast<unsigned char>(c);
            r &= (N - 1);
        } else {
            if ((i = getbit(EI)) == EOF) break;
            if ((j = getbit(EJ)) == EOF) break;
            for (k = 0; k <= j + 1; k++) {
                c = g_state.buffer[(i + k) & (N - 1)];
                if (written < originalSize) p[written++] = static_cast<unsigned char>(c);
                g_state.buffer[r++] = static_cast<unsigned char>(c);
                r &= (N - 1);
            }
        }
    }

    return data;
}

#undef EI
#undef EJ
#undef P
#undef N
#undef F

}  // namespace ty
