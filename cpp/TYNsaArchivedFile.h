//
//  TYNsaArchivedFile.h
//  Tukuyomi
//
//  Created by toveta on Sat Oct 13 2001.
//  Copyright (c) 2001 toveta All rights reserved.
//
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

#pragma once //TY_TYNSAARCHIVEDFILE_H
#include "TYSarArchivedFile.h"

class TYNsaArchivedFile : public TYSarArchivedFile {
protected:
    unsigned int compressType_ = 0;    // 圧縮されたファイルの圧縮形式？
    unsigned int expandedLength_ = 0;  // 圧縮されたファイルの展開後サイズ？
public:
    static Ptr<TYNsaArchivedFile> archivedFileoffset(unsigned int offset, unsigned int length, unsigned int type, unsigned int exLength);
    TYNsaArchivedFile(unsigned int offset, unsigned int length, unsigned int type, unsigned int exLength);

    unsigned int compressType() const { return compressType_; }
    unsigned int expandedLength() const { return expandedLength_; }



    TYNsaArchivedFile() = default;
    std::string className() const override { return "TYNsaArchivedFile"; }
};

