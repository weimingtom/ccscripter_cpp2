// =============================================================================
//  ty/TYNsaArchiver.cpp
//  移植元：source/TYNsaArchiver.m
//
//  TYNsaArchiver.m
//  Tukuyomi
//
//  Created by toveta on Sat Oct 13 2001.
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
#include "TYNsaArchiver.h"

#include <string>

#include "TYNsaArchivedFile.h"
#include "foundation/Bitmap.h"
#include "foundation/Encoding.h"
#include "foundation/FileHandle.h"
#include "foundation/ImageCodec.h"
#include "foundation/Log.h"
#include "foundation/StringUtil.h"
#include "lzss.h"
#include "spb.h"
//#import "TYBGLZSSDecorder.h"

namespace ty {

static TYNsaFileMode NsaArchiverMode = TYNormalNsaFileMode;

namespace {

// 索引の 1 バイト読み出し（EOF を検出する。原実装は read() の戻り値を見ていない）
bool readIndexByte(FileHandle& handle, unsigned char& out) {
    const Data data = handle.readDataOfLength(1);
    if (data.length() < 1) return false;
    out = data.byteAt(0);
    return true;
}

// ビッグエンディアンの 4 バイト読み出し
bool readIndexBE32(FileHandle& handle, unsigned int& out) {
    const Data data = handle.readDataOfLength(4);
    if (data.length() < 4) return false;
    const unsigned char* p = data.bytes();
    out = (static_cast<unsigned int>(p[0]) << 24) + (static_cast<unsigned int>(p[1]) << 16) +
          (static_cast<unsigned int>(p[2]) << 8) + static_cast<unsigned int>(p[3]);
    return true;
}

// 索引のファイル名（NUL 終端、'\\' は '/' に変換）を読む。
// 原実装の char address[256] に合わせて 255 バイトで打ち切る。
bool readIndexName(FileHandle& handle, std::string& address) {
    unsigned char c = 0;
    for (;;) {
        if (!readIndexByte(handle, c)) return false;  // EOF
        if (c == 0) break;
        // バックスラッシュはうざいのでスラッシュに変えます。
        if (c == '\\') c = '/';
        if (address.size() < 255) address.push_back(static_cast<char>(c));
    }
    return true;
}

}  // namespace

// 原 +(void)setMode:(TYNsaFileMode)aMode
void TYNsaArchiver::setMode(TYNsaFileMode aMode) { NsaArchiverMode = aMode; }

// 原 -(id)initWithContentsOfFile:(NSString*)path // override
//
// 移植メモ：原実装は SAR の索引読み込みを上書きする。C++ では
// 「基底の既定コンストラクタを経由する専用コンストラクタ」として実装する。
TYNsaArchiver::TYNsaArchiver(const std::string& path) {
    FileHandle handle;
    unsigned char readbufptr[4] = {0, 0, 0, 0};
    unsigned filenum;
    int i;

    // ファイルを読み込みモードでオープン
    handle = FileHandle::fileHandleForReadingAtPath(path);
    if (!handle.isOpen()) {
        return;  // 原 return nil
    }

    // ファイル数の読み出し
    switch (NsaArchiverMode) {
        case TY2TypeNsaFileMode:
            handle.readDataOfLength(1);
            break;
        case TY3TypeNsaFileMode:
            handle.readDataOfLength(2);
            break;
        default:
            break;
    }
    {
        const Data readDatabuf = handle.readDataOfLength(2);
        if (readDatabuf.length() < 2) {
            logf("TYNsaArchiver: broken header (filenum).[%s]", path.c_str());
            return;
        }
        readbufptr[0] = readDatabuf.byteAt(0);
        readbufptr[1] = readDatabuf.byteAt(1);
        filenum = (readbufptr[0] << 8) + readbufptr[1];
    }

    // データ部の始点オフセットの読み出し
    if (!readIndexBE32(handle, baseOffset)) {
        logf("TYNsaArchiver: broken header (base offset).[%s]", path.c_str());
        baseOffset = 0;
        return;
    }
    switch (NsaArchiverMode) {
        case TY2TypeNsaFileMode:
            baseOffset++;
            break;
        case TY3TypeNsaFileMode:
            baseOffset += 2;
            break;
        default:
            break;
    }

    // ファイルのインデックスを作成
    for (i = 0; i < static_cast<int>(filenum); i++) {
        std::string address;
        unsigned int fileCompress = 0;
        unsigned int fileOffset = 0;
        unsigned int fileLength = 0;
        unsigned int fileExLength = 0;

        // アドレス（NUL 終端）を読み出す
        if (!readIndexName(handle, address)) {
            logf("TYNsaArchiver: truncated index (%d/%u).[%s]", i, filenum, path.c_str());
            break;
        }

        // 圧縮タイプの読み出し
        {
            unsigned char c = 0;
            if (!readIndexByte(handle, c)) break;
            fileCompress = c;
        }
        // 基点からのオフセットを読み出し
        if (!readIndexBE32(handle, fileOffset)) break;
        // ファイルのバイト長を読み出し
        if (!readIndexBE32(handle, fileLength)) break;
        // ファイルの展開後バイト長を読み出し
        if (!readIndexBE32(handle, fileExLength)) break;

        // アドレスから文字列を作成する
        // MEMO:ここで日本語の使われたアーカイブで死ぬ可能性がある。NSDataで持つべき。
        //       （移植後は SJIS -> UTF-8 変換を通して std::string に保持する）
        const std::string key = stringWithCSJISString(address.c_str());

        // アーカイブ内ファイルオブジェクトを作成し、辞書に登録する
        filesDict[key] = TYNsaArchivedFile::archivedFileoffset(fileOffset, fileLength,
                                                               fileCompress, fileExLength);
    }

    // パスを登録
    arcPath = path;
}

// アーカイブ内からファイルを取得してきます。
// 原 -(id)unArchivedFile:(NSString*)address; //override
Data TYNsaArchiver::unArchivedFile(const std::string& address) {
    unsigned int fileOffset = 0;
    unsigned int fileLength = 0;

    // 原実装は検索キーだけ小文字化する（索引側は作成時のまま）
    const auto it = filesDict.find(lowercase(address));
    if (it == filesDict.end()) {
        // NSLog(@"failed search for Archive!!\narichive[%@]\npath[%@]\n",arcPath,address);
        return Data();  // 原 return nil
    }
    it->second->getFileDataOffset(&fileOffset, &fileLength);

    // 原実装は TYSarArchivedFile* を TYNsaArchivedFile* として扱っていた。
    // 移植後は dynamic_cast で確認する（索引は必ず TYNsaArchivedFile）。
    const Ptr<TYNsaArchivedFile> tmp = std::dynamic_pointer_cast<TYNsaArchivedFile>(it->second);
    if (!tmp) {
        logf("TYNsaArchiver: index entry is not TYNsaArchivedFile.[%s]", address.c_str());
        return Data();
    }

    switch (tmp->compressType()) {
        case 0:
            // 圧縮されていないデータならそのまま返す
            return readDataOffset(fileOffset, fileLength);
        case 1: {
            // SPB 圧縮された BMP。原実装は NSBitmapImageRep をそのまま返していた
            // （呼び出し側の TYResourceServer が isKindOfClass で判定していた）。
            // 移植後の戻り値は Data なので、ビットマップを BMP にして返す
            // （呼び出し側は ImageCodec::decode で読める）。
            const Data encoded = readDataOffset(fileOffset, fileLength);
            const Ptr<Bitmap> bitmap = TYGetSpbWithData(encoded, fileLength, tmp->expandedLength());
            if (!bitmap) return Data();
            return ImageCodec::encodeBMP(*bitmap, bitmap->hasAlpha());
        }
        case 2: {
            // LZSS 形式
            FileHandle fh = FileHandle::fileHandleForReadingAtPath(arcPath);
            if (!fh.isOpen()) return Data();
            fh.seekToFileOffset(static_cast<long long>(fileOffset) + baseOffset);
            return TYDataWithLzssDecodeFromFile(fh, fileLength, tmp->expandedLength());
            // return [TYBGLZSSDecorder decodeWithFileHandle:fh encode_size:fileLength
            //                                       original_size:[tmp expandedLength]];
        }
        default:
            break;
    }

    /*
    if([ tmp compressType ] == 0){
        return [ self readDataOffset:fileOffset length:fileLength ]; // 圧縮されていないデータならそのまま返す
    }

    // compressType==2 lzss形式
    if([ tmp compressType ] == 2){

    }
     */

    return Data();  // 原 return nil
}

}  // namespace ty
