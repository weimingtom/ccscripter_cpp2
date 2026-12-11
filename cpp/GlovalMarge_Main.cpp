//
//  GlovalMarge_Main.m
//  Tukuyomi
//
//  Created by toveta 2001.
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

#include <cstdio>
#include <memory>
#include <string>

#include <foudation/Foundation.h>
#include "TYScripterValues.h"

/*
    usage.. GlovalMarge baseFile supportFile margeFile
    GlovalMargeはグローバル変数を記録したファイルをマージします。
    baseFileに記録された変数で0（または空文字列）のものがあれば、supportFileの内容で上書きします。
    当然ながら、このツールによるデータの統合は機械的な作業であり、
    スクリプトの内容によっては期待した動作をしない場合もあることをご了承下さい。
*/
int main (int argc, const char * argv[])
{




    if (argc < 4) {
        std::fprintf(stderr, "usage.. GlovalMarge baseFile supportFile margeFile\n");
        return -1;
    }

    const std::string path1 = argv[1];
    const std::string path2 = argv[2];
    const std::string path3 = argv[3];

    auto val1 = std::make_shared<ty::TYScripterValues>();
    auto val2 = std::make_shared<ty::TYScripterValues>();
    if (!val1->loadGlobalValues(path1)) {std::fprintf(stderr, "GlovalMarge: cannot read base file %s\n", path1.c_str()); return 1;}
    if (!val2->loadGlobalValues(path2)) {std::fprintf(stderr, "GlovalMarge: cannot read support file %s\n", path2.c_str()); return 1;}

    val1->margeGlobalValues(val2.get());

    if (!val1->saveGlobalValues(path3)) { std::fprintf(stderr, "GlovalMarge: failed to write %s\n", path3.c_str()); return 1; }


    return 0;
}
