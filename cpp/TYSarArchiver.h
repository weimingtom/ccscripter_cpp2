// =============================================================================
//  ty/TYSarArchiver.h
//  移植元：source/TYSarArchiver.h
//
//  TYSarArchiver.h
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
#ifndef TY_TYSARARCHIVER_H
#define TY_TYSARARCHIVER_H

#include <map>
#include <string>

#include "TYArchiver.h"
#include "TYSarArchivedFile.h"

namespace ty {

// SARアーカイブファイル管理オブジェクトです。個別の登録されるオブジェクトはTYSarArchivedFile参照。
//
// 移植メモ：
//  - 原 +archiverWithContentsOfFile: は基底の TYArchiver::archiverWithContentsOfFile()
//    に一本化したため、このクラスでは再宣言しない（同名・同シグネチャ）。
//  - 原 filesDict（NSDictionary: 小文字化したアーカイブ内パス -> TYSarArchivedFile）は、
//    値の所有権を明示するため std::map<std::string, Ptr<TYSarArchivedFile>> にした。
//    Dictionary/Value は Object* しか保持できず Ptr を格納できないため。
class TYSarArchiver : public TYArchiver {
public:
    // 原 -(id)initWithContentsOfFile:(NSString*)path
    explicit TYSarArchiver(const std::string& path);

    std::string className() const override { return "TYSarArchiver"; }

    // 原 -(NSFileHandle*)fileHandleWithPath:(NSString*)aPath length:(int*)length
    FileHandle fileHandleWithPath(const std::string& aPath, int* length) override;
    // 原 -(NSData*)unArchivedFile:(NSString*)address
    Data unArchivedFile(const std::string& address) override;

    // 原 -(NSData*)readDataOffset:(unsigned)offset length:(unsigned)length // private
    Data readDataOffset(unsigned int offset, unsigned int length);

protected:
    // 原 -init（SAR の索引を読まない既定初期化）。
    // TYNsaArchiver が SAR 形式の初期化を経ずに派生するために用意した。
    TYSarArchiver() = default;

    std::string arcPath;
    std::map<std::string, Ptr<TYSarArchivedFile>> filesDict;
    unsigned int baseOffset = 0;
};

}  // namespace ty

#endif  // TY_TYSARARCHIVER_H
