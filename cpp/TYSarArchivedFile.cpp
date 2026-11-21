// =============================================================================
//  ty/TYSarArchivedFile.cpp
//  移植元：source/TYSarArchivedFile.m
//
//  TYSarArchivedFile.m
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
#include "TYSarArchivedFile.h"

namespace ty {

// 原 +(id)archivedFileoffset:(unsigned)offset length:(unsigned)length
Ptr<TYSarArchivedFile> TYSarArchivedFile::archivedFileoffset(unsigned int offset,
                                                             unsigned int length) {
    // 原 [[[self class] alloc] initFileoffset:offset length:length]
    return make<TYSarArchivedFile>(offset, length);
}

// 原 -(id)initFileoffset:(unsigned)offset length:(unsigned)length
TYSarArchivedFile::TYSarArchivedFile(unsigned int offset, unsigned int length) {
    fileOffset = offset;
    fileLength = length;
}

// ファイルの登録情報を引き数に入れて返す。
// 原 -(void)getFileDataOffset:(unsigned *)offsetarg length:(unsigned *)lengtharg
void TYSarArchivedFile::getFileDataOffset(unsigned int* offsetarg, unsigned int* lengtharg) const {
    // 原実装は無条件にデリファレンスしていた。移植後は null を許す。
    if (offsetarg) *offsetarg = fileOffset;
    if (lengtharg) *lengtharg = fileLength;

    return;
}

}  // namespace ty
