// =============================================================================
//  ty/TYNsaArchivedFile.cpp
//  移植元：source/TYNsaArchivedFile.m
//
//  TYNsaArchivedFile.m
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
#include "TYNsaArchivedFile.h"

namespace ty {

// 原 +(id)archivedFileoffset:(unsigned)offset length:(unsigned)length type:(unsigned)type exLength:(unsigned)exLength
Ptr<TYNsaArchivedFile> TYNsaArchivedFile::archivedFileoffset(unsigned int offset,
                                                             unsigned int length,
                                                             unsigned int type,
                                                             unsigned int exLength) {
    // 原 [[[self class] alloc] initFileoffset:offset length:length type:type exLength:exLength]
    return make<TYNsaArchivedFile>(offset, length, type, exLength);
}

// 原 -(id)initFileoffset:(unsigned)offset length:(unsigned)length type:(unsigned)type exLength:(unsigned)exLength
TYNsaArchivedFile::TYNsaArchivedFile(unsigned int offset, unsigned int length, unsigned int type,
                                     unsigned int exLength)
    : TYSarArchivedFile(offset, length) {
    // 原 compressType = type; expandedLength = exLength;
    compressType_ = type;
    expandedLength_ = exLength;
}

}  // namespace ty
