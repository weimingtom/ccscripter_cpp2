// =============================================================================
//  ty/TYNBZDecompresser.cpp
//  移植元：source/TYNBZDecompresser.m
//
//  TYNBZDecompresser.m
//  Tukuyomi
//
//  Created by toveta on Sun Feb 10 2002.
//  Original by NONAKA Kimihiro
//  Copyright (c) 2001 toveta All rights reserved.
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
#include "TYNBZDecompresser.h"

#include <cstddef>
#include <cstdint>
#include <vector>

#include "foundation/Bitmap.h"
#include "foundation/Data.h"
#include "foundation/FileHandle.h"
#include "foundation/ImageCodec.h"
#include "foundation/Log.h"

namespace ty {

/*
 * NBZ
 *
 * +00h : DWORD(BE32) orignal size
 * +04h-: bzip -1 orignal_file
 *
 * 移植メモ（重要）：
 *  原実装は +04h 以降を **bzip2（libbz2 の BZ2_bzRead）** で展開していた。
 *  この移植では「標準ライブラリのみ」の制約があるため、bzip2 の伸長部
 *  （BZ2_bzDecompress 相当）をこのファイル内に自前で実装している
 *  （下記 Bz2Decoder。BWT 逆変換・MTF・ハフマン・RLE1・CRC まで bzip2 1.0 互換）。
 *
 *  ヘッダの +00h について：原実装は
 *      decode_size = *(int*)[[handle readDataOfLength:4] bytes];
 *  と、バイトオーダー変換をせずにネイティブ int として読んでいた。PPC では
 *  ビッグエンディアン、x86 ではリトルエンディアンになる。NBZ は NScripter
 *  （Windows / リトルエンディアン）側のツールが作る形式なので、ここでは
 *  リトルエンディアンとして読む（原実装を x86 で動かした場合と同じ結果）。
 */

namespace {

// -----------------------------------------------------------------------------
//  bzip2 伸長器（bzip2 1.0.x の decompress.c と同じアルゴリズム）
//
//  ビット順は **MSB ファースト**（バイトの上位ビットから順に読む）。
// -----------------------------------------------------------------------------
constexpr int kBzMaxCodeLen = 23;    // BZ_MAX_CODE_LEN
constexpr int kBzMaxAlphaSize = 258; // BZ_MAX_ALPHA_SIZE
constexpr int kBzMaxGroups = 6;      // BZ_MAX_GROUPS
constexpr int kBzGroupSize = 50;     // 50 シンボルごとにハフマン表を切り替える
constexpr int kBzMaxSelectors = 2 + (900000 / kBzGroupSize);

constexpr uint64_t kBzBlockMagic = 0x314159265359ULL;  // ブロック開始マジック
constexpr uint64_t kBzEndMagic = 0x177245385090ULL;    // ストリーム終端マジック

// 宣言サイズの上限（原実装には無い安全弁）。壊れたヘッダが巨大なサイズを
// 主張した場合に std::bad_alloc で落ちないようにするためのもの。
constexpr uint32_t kMaxNbzDecodeSize = 512u * 1024u * 1024u;

// MSB ファーストのビット読み出し
class BitStream {
public:
    BitStream(const unsigned char* data, size_t length) : data_(data), length_(length) {}

    // 1 ビット。EOF では failed() が真になる。
    int bit() {
        if (bitPos_ == 0) {
            if (bytePos_ >= length_) {
                failed_ = true;
                return 0;
            }
            curByte_ = data_[bytePos_++];
            bitPos_ = 8;
        }
        --bitPos_;
        return (curByte_ >> bitPos_) & 1;
    }

    uint32_t bits(int n) {
        uint32_t v = 0;
        for (int i = 0; i < n; ++i) {
            v = (v << 1) | static_cast<uint32_t>(bit());
            if (failed_) return 0;
        }
        return v;
    }

    uint64_t bits64(int n) {
        uint64_t v = 0;
        for (int i = 0; i < n; ++i) {
            v = (v << 1) | static_cast<uint64_t>(bit());
            if (failed_) return 0;
        }
        return v;
    }

    bool failed() const { return failed_; }

private:
    const unsigned char* data_;
    size_t length_;
    size_t bytePos_ = 0;
    int bitPos_ = 0;
    unsigned char curByte_ = 0;
    bool failed_ = false;
};

// bzip2 の CRC-32（多項式 0x04C11DB7、MSB ファースト）
const uint32_t* crcTable() {
    static uint32_t table[256];
    static bool initialized = false;
    if (!initialized) {
        for (int i = 0; i < 256; ++i) {
            uint32_t c = static_cast<uint32_t>(i) << 24;
            for (int k = 0; k < 8; ++k) {
                c = (c & 0x80000000u) ? ((c << 1) ^ 0x04C11DB7u) : (c << 1);
            }
            table[i] = c;
        }
        initialized = true;
    }
    return table;
}

inline void updateCrc(uint32_t& crc, unsigned char ch) {
    crc = (crc << 8) ^ crcTable()[((crc >> 24) ^ ch) & 0xFF];
}

// bzip2 の hbCreateDecodeTables 相当
void createDecodeTables(int* limit, int* base, int* perm, const unsigned char* length, int minLen,
                        int maxLen, int alphaSize) {
    int pp, i, j, vec;

    pp = 0;
    for (i = minLen; i <= maxLen; i++) {
        for (j = 0; j < alphaSize; j++) {
            if (length[j] == i) {
                perm[pp] = j;
                pp++;
            }
        }
    }

    for (i = 0; i < kBzMaxCodeLen; i++) base[i] = 0;
    for (i = 0; i < alphaSize; i++) base[length[i] + 1]++;

    for (i = 1; i < kBzMaxCodeLen; i++) base[i] += base[i - 1];

    for (i = 0; i < kBzMaxCodeLen; i++) limit[i] = 0;
    vec = 0;
    for (i = minLen; i <= maxLen; i++) {
        vec += (base[i + 1] - base[i]);
        limit[i] = vec - 1;
        vec <<= 1;
    }
    for (i = minLen + 1; i <= maxLen; i++) {
        base[i] = ((limit[i - 1] + 1) << 1) - base[i];
    }
}

class Bz2Decoder {
public:
    Bz2Decoder(const unsigned char* data, size_t length) : bs_(data, length) {}

    // 展開する。失敗時は false（out の内容は不定）。
    bool decode(std::vector<unsigned char>& out) {
        // ストリームヘッダ "BZh" + ブロックサイズ
        if (bs_.bits(8) != 'B' || bs_.bits(8) != 'Z' || bs_.bits(8) != 'h') {
            return error("bad stream magic (not bzip2)");
        }
        const uint32_t level = bs_.bits(8);
        if (bs_.failed() || level < '1' || level > '9') {
            return error("bad block size");
        }
        blockSize100k_ = static_cast<int>(level - '0');
        nblockMAX_ = 100000 * blockSize100k_;

        uint32_t combinedCRC = 0;
        for (;;) {
            const uint64_t magic = bs_.bits64(48);
            if (bs_.failed()) return error("unexpected end of stream");
            if (magic == kBzBlockMagic) {
                const uint32_t blockCRC = bs_.bits(32);
                if (bs_.failed()) return error("unexpected end of stream");
                if (!decodeBlock(out, blockCRC)) return false;
                combinedCRC = ((combinedCRC << 1) | (combinedCRC >> 31)) ^ blockCRC;
            } else if (magic == kBzEndMagic) {
                const uint32_t storedCRC = bs_.bits(32);
                if (bs_.failed()) return error("unexpected end of stream");
                if (storedCRC != combinedCRC) return error("stream CRC mismatch");
                return true;
            } else {
                return error("bad block magic");
            }
        }
    }

private:
    bool error(const char* message) {
        logf("TYNBZDecompresser: bzip2 decode error: %s", message);
        return false;
    }

    bool decodeBlock(std::vector<unsigned char>& out, uint32_t blockCRC) {
        // 乱数化ブロック（bzip2 0.9.0 以前の -randomise）は未対応。
        // bzip2 0.9.5 以降は既定で無効、NBZ も乱数化ブロックを作らない。
        if (bs_.bit() != 0) return error("randomised block is not supported");
        if (bs_.failed()) return error("unexpected end of stream");

        const uint32_t origPtr = bs_.bits(24);
        if (bs_.failed()) return error("unexpected end of stream");
        if (origPtr >= static_cast<uint32_t>(nblockMAX_)) return error("bad origPtr");

        // inUse16 / inUse -> seqToUnseq
        bool inUse16[16] = {false};
        for (int i = 0; i < 16; ++i) {
            inUse16[i] = (bs_.bit() == 1);
        }
        if (bs_.failed()) return error("unexpected end of stream");

        unsigned char seqToUnseq[256];
        int nInUse = 0;
        for (int i = 0; i < 16; ++i) {
            if (!inUse16[i]) continue;
            for (int j = 0; j < 16; ++j) {
                if (bs_.bit() == 1) {
                    seqToUnseq[nInUse++] = static_cast<unsigned char>(i * 16 + j);
                }
            }
            if (bs_.failed()) return error("unexpected end of stream");
        }
        if (nInUse == 0) return error("no symbols in use");

        const int alphaSize = nInUse + 2;
        const int eob = nInUse + 1;  // EOB シンボル

        // ハフマン群とセレクタ
        const int nGroups = static_cast<int>(bs_.bits(3));
        if (bs_.failed()) return error("unexpected end of stream");
        if (nGroups < 2 || nGroups > kBzMaxGroups) return error("bad nGroups");
        const int nSelectors = static_cast<int>(bs_.bits(15));
        if (bs_.failed()) return error("unexpected end of stream");
        if (nSelectors < 1 || nSelectors > kBzMaxSelectors) return error("bad nSelectors");

        std::vector<unsigned char> selectorMtf(static_cast<size_t>(nSelectors));
        for (int i = 0; i < nSelectors; ++i) {
            int j = 0;
            while (bs_.bit() == 1) {
                ++j;
                if (bs_.failed()) return error("unexpected end of stream");
                if (j >= nGroups) return error("bad selector");
            }
            if (bs_.failed()) return error("unexpected end of stream");
            selectorMtf[static_cast<size_t>(i)] = static_cast<unsigned char>(j);
        }

        std::vector<unsigned char> selector(static_cast<size_t>(nSelectors));
        {
            unsigned char pos[kBzMaxGroups];
            for (int i = 0; i < nGroups; ++i) pos[i] = static_cast<unsigned char>(i);
            for (int i = 0; i < nSelectors; ++i) {
                int v = selectorMtf[static_cast<size_t>(i)];
                const unsigned char tmp = pos[v];
                while (v > 0) {
                    pos[v] = pos[v - 1];
                    --v;
                }
                pos[0] = tmp;
                selector[static_cast<size_t>(i)] = tmp;
            }
        }

        // 符号長表
        unsigned char len[kBzMaxGroups][kBzMaxAlphaSize];
        for (int t = 0; t < nGroups; ++t) {
            int curr = static_cast<int>(bs_.bits(5));
            if (bs_.failed()) return error("unexpected end of stream");
            for (int i = 0; i < alphaSize; ++i) {
                for (;;) {
                    if (curr < 1 || curr > 20) return error("bad code length");
                    if (bs_.bit() == 0) break;
                    if (bs_.failed()) return error("unexpected end of stream");
                    if (bs_.bit() == 0) {
                        ++curr;
                    } else {
                        --curr;
                    }
                    if (bs_.failed()) return error("unexpected end of stream");
                }
                len[t][i] = static_cast<unsigned char>(curr);
            }
        }

        int limit[kBzMaxGroups][kBzMaxCodeLen];
        int base[kBzMaxGroups][kBzMaxCodeLen];
        int perm[kBzMaxGroups][kBzMaxAlphaSize];
        int minLens[kBzMaxGroups];
        for (int t = 0; t < nGroups; ++t) {
            int minLen = 32;
            int maxLen = 0;
            for (int i = 0; i < alphaSize; ++i) {
                if (len[t][i] > maxLen) maxLen = len[t][i];
                if (len[t][i] < minLen) minLen = len[t][i];
            }
            if (maxLen > kBzMaxCodeLen - 1) return error("bad code length");
            createDecodeTables(limit[t], base[t], perm[t], len[t], minLen, maxLen, alphaSize);
            minLens[t] = minLen;
        }

        // MTF + ハフマンで BWT 列を作る
        int groupNo = -1;
        int groupPos = 0;
        int gSel = 0;
        int nextSym = 0;

        // GET_MTF_VAL 相当（ハフマン復号のみ。MTF は呼び出し側で行う）
        auto getHuffmanSymbol = [&]() -> bool {
            if (groupPos == 0) {
                ++groupNo;
                if (groupNo >= nSelectors) {
                    error("too many groups");
                    return false;
                }
                groupPos = kBzGroupSize;
                gSel = selector[static_cast<size_t>(groupNo)];
                if (gSel >= nGroups) {
                    error("bad selector value");
                    return false;
                }
            }
            --groupPos;

            int zn = minLens[gSel];
            if (zn < 1 || zn >= kBzMaxCodeLen) {
                error("bad minimum code length");
                return false;
            }
            uint32_t zvec = bs_.bits(zn);
            if (bs_.failed()) {
                error("unexpected end of stream");
                return false;
            }
            while (static_cast<int>(zvec) > limit[gSel][zn]) {
                ++zn;
                if (zn >= kBzMaxCodeLen) {
                    error("bad huffman code");
                    return false;
                }
                zvec = (zvec << 1) | static_cast<uint32_t>(bs_.bit());
                if (bs_.failed()) {
                    error("unexpected end of stream");
                    return false;
                }
            }
            const int index = static_cast<int>(zvec) - base[gSel][zn];
            if (index < 0 || index >= alphaSize) {
                error("bad huffman index");
                return false;
            }
            nextSym = perm[gSel][index];
            if (nextSym < 0 || nextSym >= alphaSize) {
                error("bad symbol");
                return false;
            }
            return true;
        };

        unsigned char yy[kBzMaxAlphaSize];
        for (int i = 0; i < nInUse; ++i) yy[i] = static_cast<unsigned char>(i);

        std::vector<uint32_t> tt(static_cast<size_t>(nblockMAX_));
        int nblock = 0;

        if (!getHuffmanSymbol()) return false;
        for (;;) {
            if (nextSym <= 1) {  // RUNA / RUNB
                long es = -1;
                long N = 1;
                do {
                    if (N >= 2L * 1024L * 1024L) return error("run too long");
                    if (nextSym == 0) {
                        es = es + N;  // RUNA
                    } else {
                        es = es + 2 * N;  // RUNB
                    }
                    N = N * 2;
                    if (!getHuffmanSymbol()) return false;
                } while (nextSym <= 1);
                ++es;
                const unsigned char uc = seqToUnseq[yy[0]];
                if (nblock + es > static_cast<long>(nblockMAX_)) return error("block overflow");
                for (long k = 0; k < es; ++k) {
                    tt[static_cast<size_t>(nblock++)] = uc;
                }
            }
            if (nextSym == eob) break;
            if (nextSym - 1 >= nInUse) return error("bad MTF index");
            {
                int j = nextSym - 1;
                const unsigned char tmp = yy[j];
                while (j > 0) {
                    yy[j] = yy[j - 1];
                    --j;
                }
                yy[0] = tmp;
                if (nblock >= nblockMAX_) return error("block overflow");
                tt[static_cast<size_t>(nblock++)] = seqToUnseq[tmp];
            }
            if (!getHuffmanSymbol()) return false;
        }

        if (nblock == 0) return error("empty block");
        if (origPtr >= static_cast<uint32_t>(nblock)) return error("bad origPtr");

        // --- BWT 逆変換 ---------------------------------------------------
        // cftab を作り、tt[i] = L[i] | (next << 8) の形にする（bzip2 と同じ）
        int cftab[257];
        cftab[0] = 0;
        for (int i = 0; i < 256; ++i) cftab[i + 1] = 0;
        for (int i = 0; i < nblock; ++i) {
            cftab[(tt[static_cast<size_t>(i)] & 0xFF) + 1]++;
        }
        for (int i = 1; i <= 256; ++i) cftab[i] += cftab[i - 1];
        for (int i = 0; i < nblock; ++i) {
            const unsigned int uc = tt[static_cast<size_t>(i)] & 0xFF;
            tt[static_cast<size_t>(cftab[uc])] |= (static_cast<uint32_t>(i) << 8);
            cftab[uc]++;
        }

        // --- RLE1 展開（ブロック CRC もここで計算する）--------------------
        uint32_t crc = 0xFFFFFFFFu;
        uint32_t tPos = tt[static_cast<size_t>(origPtr)] >> 8;
        unsigned char outCh = 0;
        int outLen = 0;

        for (int i = 0; i < nblock; ++i) {
            if (tPos >= static_cast<uint32_t>(nblock)) return error("bad BWT position");
            tPos = tt[static_cast<size_t>(tPos)];
            const unsigned char b = static_cast<unsigned char>(tPos & 0xFF);
            tPos >>= 8;

            if (outLen == 4) {
                // 直前の 4 バイトと同じ値の繰り返し回数
                for (int k = 0; k < static_cast<int>(b); ++k) {
                    out.push_back(outCh);
                    updateCrc(crc, outCh);
                }
                outLen = 0;
                outCh = 0;
            } else {
                if (outLen == 0 || b != outCh) {
                    outCh = b;
                    outLen = 1;
                } else {
                    ++outLen;
                }
                out.push_back(b);
                updateCrc(crc, b);
            }
        }

        if ((crc ^ 0xFFFFFFFFu) != blockCRC) return error("block CRC mismatch");
        return true;
    }

    BitStream bs_;
    int blockSize100k_ = 1;
    int nblockMAX_ = 100000;
};

}  // namespace

// 原 +(id)sharedObject;
Ptr<TYNBZDecompresser> TYNBZDecompresser::sharedObject() {
    static Ptr<TYNBZDecompresser> sharedObject;
    if (!sharedObject) {
        sharedObject = make<TYNBZDecompresser>();
    }
    return sharedObject;
}

/*
 * NBZ
 *
 * +00h : DWORD(BE32) orignal size
 * +04h-: bzip -1 orignal_file
 */
// 原 -(NSData*)decodeDataWithFileHandle:(NSFileHandle*)handle length:(int)encode_size
Data TYNBZDecompresser::decodeDataWithFileHandle(FileHandle& handle, int encodeSize) {
    if (!handle.isOpen()) {
        logf("TYNBZDecompresser: file handle is not open");
        return Data();  // 原 nil
    }

    // 原 decode_size = *(int*)[[handle readDataOfLength:4] bytes];
    const Data head = handle.readDataOfLength(4);
    if (head.length() < 4) {
        logf("TYNBZDecompresser: cannot read the original size");
        return Data();
    }
    const unsigned char* hp = head.bytes();
    const uint32_t decode_size = static_cast<uint32_t>(hp[0]) |
                                 (static_cast<uint32_t>(hp[1]) << 8) |
                                 (static_cast<uint32_t>(hp[2]) << 16) |
                                 (static_cast<uint32_t>(hp[3]) << 24);
    if (decode_size > kMaxNbzDecodeSize) {
        logf("TYNBZDecompresser: declared size too large (%u bytes)", decode_size);
        return Data();
    }

    // 原実装は fdopen した同じファイルディスクリプタから BZ2_bzRead で
    // ストリーム終端まで読んでいた。移植後は残り（encode_size - 4 バイト）を読む。
    Data payload;
    if (encodeSize > 4) {
        payload = handle.readDataOfLength(static_cast<size_t>(encodeSize) - 4u);
        if (payload.length() == 0) payload = handle.readDataToEndOfFile();
    } else {
        payload = handle.readDataToEndOfFile();
    }
    if (payload.length() == 0) {
        logf("TYNBZDecompresser: no compressed payload");
        return Data();
    }

    std::vector<unsigned char> decoded;
    Bz2Decoder decoder(payload.bytes(), payload.length());
    if (!decoder.decode(decoded)) {
        return Data();  // 原実装は NSAssert で停止していた
    }

    // 原実装は NSMutableData を decode_size で確保していた。展開結果が短い場合は
    // 残りが 0 のまま返る（同じ挙動）。
    if (decoded.size() > decode_size) {
        logf("TYNBZDecompresser: decoded data is larger than the declared size (%zu > %u)",
             decoded.size(), decode_size);
        return Data();
    }
    decoded.resize(decode_size, 0);

    return Data(decoded.data(), decoded.size());
}

// 原 -(NSBitmapImageRep*)decodeBitmapWithFileHandle:(NSFileHandle*)handle length:(int)encode_size
//
// 原実装は [[NSBitmapImageRep alloc] initWithData:...] だった。移植後は
// 展開したバイト列（BMP）を ImageCodec でデコードする。
Ptr<Bitmap> TYNBZDecompresser::decodeBitmapWithFileHandle(FileHandle& handle, int encodeSize) {
    const Data data = decodeDataWithFileHandle(handle, encodeSize);
    if (data.length() == 0) return nullptr;  // 原 nil
    return ImageCodec::decode(data);
}

}  // namespace ty
