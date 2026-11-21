// =============================================================================
//  ty/TYSarArchivedFile.h
//  移植元：source/TYSarArchivedFile.h
//
//  TYSarArchivedFile.h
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
#ifndef TY_TYSARARCHIVEDFILE_H
#define TY_TYSARARCHIVEDFILE_H

#include "Foundation.h"

namespace ty {

// TYSarArchiverクラスに登録される個々のファイル情報です。
class TYSarArchivedFile : public Object {
public:
    TYSarArchivedFile() = default;
    // 原 -(id)initFileoffset:(unsigned)offset length:(unsigned)length
    TYSarArchivedFile(unsigned int offset, unsigned int length);

    std::string className() const override { return "TYSarArchivedFile"; }

    // 原 +(id)archivedFileoffset:(unsigned)offset length:(unsigned)length
    static Ptr<TYSarArchivedFile> archivedFileoffset(unsigned int offset, unsigned int length);

    // 原 -(void)getFileDataOffset:(unsigned *)offsetarg length:(unsigned *)lengtharg
    void getFileDataOffset(unsigned int* offsetarg, unsigned int* lengtharg) const;

protected:
    unsigned int fileOffset = 0;
    unsigned int fileLength = 0;
};

}  // namespace ty

#endif  // TY_TYSARARCHIVEDFILE_H
