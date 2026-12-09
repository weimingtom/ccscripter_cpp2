//
//  TYSarArchiver.h
//  Tukuyomi
//
//  Created by toveta on Thu Jun 14 2001.
//  Copyright (c) 2001 toveta. All rights reserved.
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

#pragma once //TY_TYSARARCHIVER_H

#include <map>
#include <string>
#include <foundation/Foundation.h> //originally no
#include "TYSarArchivedFile.h"
#include "TYArchiver.h" //originally before TYSarArchivedFile.h

// SARアーカイブファイル管理オブジェクトです。個別の登録されるオブジェクトはTYSarArchivedFile参照。
class TYSarArchiver : public TYArchiver {
protected:
    std::string arcPath;
    std::map<std::string, Ptr<TYSarArchivedFile>> filesDict;
    unsigned int baseOffset = 0;
public:
    explicit TYSarArchiver(const std::string& path);


    FileHandle fileHandleWithPath(const std::string& aPath, int* length) override;
    Data unArchivedFile(const std::string& address) override;
    Data readDataOffset(unsigned int offset, unsigned int length); // private




public:
    std::string className() const override { return "TYSarArchiver"; }
protected:
    TYSarArchiver() = default;
};
