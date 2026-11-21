// =============================================================================
//  ty/TYSarArchiver.cpp
//  移植元：source/TYSarArchiver.m
//
//  TYSarArchiver.m
//  Tukuyomi
//
//  Created by toveta on Thu Jun 14 2001.
//  Copyright (c) 2001 toveta. All rights reserved.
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
#include "TYSarArchiver.h"

#include <string>

#include "foundation/Encoding.h"
#include "foundation/FileHandle.h"
#include "foundation/Log.h"
#include "foundation/StringUtil.h"

namespace ty {

/* えーと本来のCocoaプログラミング的にはこうした構造体を用意してNSValueオブジェクトを
   作るほうが正しい気がするのですが。動いているコードはいじるなの原則に従って手を付けない
   事にしてコメントアウト。
   （移植後は TYSarArchivedFile が同じ役割を担うため、そのままコメントとして残す）
struct tySarArchivedFileInfo {
    unsigned fileOffset;
    unsigned fileLength;
};

typedef struct tySarArchivedFileInfo TYSarArchivedFileInfo;

static __inline__ TYSarArchivedFileInfo TYMakeSarArchivedFileInfo(unsigned offset,unsigned length)
{
    TYSarArchivedFileInfo info;
    info.fileOffset = offset;
    info.fileLength = length;
    return info;
}
*/

namespace {

// 索引の 1 バイト読み出し。原実装は read(fd,readbufptr,1) の戻り値を見ていなかった。
// 移植後は EOF を検出して索引読み込みを打ち切る（原実装では無限ループになり得た）。
bool readIndexByte(FileHandle& handle, unsigned char& out) {
    const Data data = handle.readDataOfLength(1);
    if (data.length() < 1) return false;
    out = data.byteAt(0);
    return true;
}

// ビッグエンディアンの 4 バイト読み出し
// 原 (readbufptr[0] << 24) + (readbufptr[1] << 16) + (readbufptr[2] << 8) + readbufptr[3]
bool readIndexBE32(FileHandle& handle, unsigned int& out) {
    const Data data = handle.readDataOfLength(4);
    if (data.length() < 4) return false;
    const unsigned char* p = data.bytes();
    out = (static_cast<unsigned int>(p[0]) << 24) + (static_cast<unsigned int>(p[1]) << 16) +
          (static_cast<unsigned int>(p[2]) << 8) + static_cast<unsigned int>(p[3]);
    return true;
}

// 索引のファイル名（NUL 終端、'\\' は '/' に変換）を読む。
// 原実装は char address[256] に書き込んでいたため 256 バイトを超える名前で
// バッファオーバーランしていた。移植後は 255 バイトで打ち切る。
bool readIndexName(FileHandle& handle, std::string& address) {
    unsigned char c = 0;
    for (;;) {
        if (!readIndexByte(handle, c)) return false;  // EOF：原実装は無限ループ
        if (c == 0) break;
        // バックスラッシュはうざいのでスラッシュに変えます。
        if (c == '\\') c = '/';
        if (address.size() < 255) address.push_back(static_cast<char>(c));
    }
    return true;
}

}  // namespace

// 原 -(id)initWithContentsOfFile:(NSString*)path
//
// 移植メモ：原実装は失敗時に nil を返した。C++ のコンストラクタは失敗を返せない
// ため、開けなかった場合は「空の索引」を持つオブジェクトになる
// （呼び出し側の TYArchiver::archiverWithContentsOfFile が事前に存在を確認して
// 空の Ptr を返す）。
TYSarArchiver::TYSarArchiver(const std::string& path) {
    FileHandle sarhandle;
    unsigned char readbufptr[4] = {0, 0, 0, 0};
    unsigned filenum;
    int i;

    // ファイルを読み込みモードでオープン
    sarhandle = FileHandle::fileHandleForReadingAtPath(path);
    if (!sarhandle.isOpen()) {
        return;  // 原 return nil
    }

    // ファイル数の読み出し
    {
        const Data readDatabuf = sarhandle.readDataOfLength(2);
        if (readDatabuf.length() < 2) {
            logf("TYSarArchiver: broken header (filenum).[%s]", path.c_str());
            return;
        }
        readbufptr[0] = readDatabuf.byteAt(0);
        readbufptr[1] = readDatabuf.byteAt(1);
        filenum = (readbufptr[0] << 8) + readbufptr[1];
    }

    // データ部の始点オフセットの読み出し
    if (!readIndexBE32(sarhandle, baseOffset)) {
        logf("TYSarArchiver: broken header (base offset).[%s]", path.c_str());
        baseOffset = 0;
        return;
    }

    // ファイルのインデックスを作成
    for (i = 0; i < static_cast<int>(filenum); i++) {
        std::string address;
        unsigned int fileOffset = 0;
        unsigned int fileLength = 0;

        if (!readIndexName(sarhandle, address)) {
            logf("TYSarArchiver: truncated index (%d/%u).[%s]", i, filenum, path.c_str());
            break;
        }

        // 基点からのオフセットを読み出し
        if (!readIndexBE32(sarhandle, fileOffset)) break;
        // ファイルのバイト長を読み出し
        if (!readIndexBE32(sarhandle, fileLength)) break;

        // アドレスから文字列を作成する（原 [NSString stringWithCString:address]。
        // シフト JIS のファイル名も扱えるように SJIS -> UTF-8 変換を通す）
        const std::string key = stringWithCSJISString(address.c_str());

        // アーカイブ内ファイルオブジェクトを作成し、辞書に登録する
        filesDict[key] = TYSarArchivedFile::archivedFileoffset(fileOffset, fileLength);
    }

    // パスを登録
    arcPath = path;
}

// アーカイブのファイルハンドルを取得し、指定データの開始位置にシークして返す。
// 原 -(NSFileHandle*)fileHandleWithPath:(NSString*)aPath length:(int*)length
FileHandle TYSarArchiver::fileHandleWithPath(const std::string& aPath, int* length) {
    FileHandle handle;
    unsigned int fileOffset = 0;
    unsigned int fileLength = 0;

    if (length) *length = 0;

    // 原実装はここでは小文字化しない（unArchivedFile: と非対称。原実装のまま）
    const auto it = filesDict.find(aPath);
    if (it == filesDict.end()) {
        return FileHandle();  // 原 return nil
    }
    handle = FileHandle::fileHandleForReadingAtPath(arcPath);
    if (!handle.isOpen()) {
        return FileHandle();  // 原 return nil
    }
    it->second->getFileDataOffset(&fileOffset, &fileLength);
    if (length) *length = static_cast<int>(fileLength);

    handle.seekToFileOffset(static_cast<long long>(fileOffset) + baseOffset);

    return handle;
}

// アーカイブ内からファイルを取得してきます。
// 原 -(NSData*)unArchivedFile:(NSString*)address;
Data TYSarArchiver::unArchivedFile(const std::string& address) {
    unsigned int fileOffset = 0;
    unsigned int fileLength = 0;

    // 原実装は検索キーだけ小文字化する（索引側は作成時のままで比較される）。
    // これは原実装の挙動をそのまま残したもの（索引が小文字で作られている前提）。
    const auto it = filesDict.find(lowercase(address));
    if (it == filesDict.end()) {
        // NSLog(@"failed search for Archive!!\narichive[%@]\npath[%@]\n",arcPath,address);
        return Data();  // 原 return nil
    }
    it->second->getFileDataOffset(&fileOffset, &fileLength);

    return readDataOffset(fileOffset, fileLength);
}

// 原 -(NSData*)readDataOffset:(unsigned)offset length:(unsigned)length
Data TYSarArchiver::readDataOffset(unsigned int offset, unsigned int length) {
    FileHandle handle;
    Data readData;

    handle = FileHandle::fileHandleForReadingAtPath(arcPath);

    if (!handle.isOpen()) {
        return Data();  // 原 return nil
    }

    handle.seekToFileOffset(static_cast<long long>(offset) + baseOffset);
    readData = handle.readDataOfLength(length);
    handle.closeFile();

    return readData;
}

}  // namespace ty
