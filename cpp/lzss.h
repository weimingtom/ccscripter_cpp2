// =============================================================================
//  ty/lzss.h
//  移植元：source/lzss.h
//
//  lzss.h
//  Tukuyomi
//
//  Created by toveta on Mon Jun 17 2002.
//  Copyright (c) 2002 toveta All rights reserved.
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
#ifndef TY_LZSS_H
#define TY_LZSS_H

#include <cstddef>

#include "Foundation.h"

namespace ty {

// 原 extern NSData* TYDataWithLzssDecodeFromFile(NSFileHandle *fh,
//                                               size_t encode_size,
//                                               size_t orignal_size);
//
// LZSS 圧縮されたデータを fh の現在位置から encodeSize バイト読み出して展開する。
// 展開後のサイズは originalSize（原引数名の綴り間違い "orignal_size" は修正した）。
// 失敗時は空の Data を返す（原 nil 相当）。
Data TYDataWithLzssDecodeFromFile(FileHandle& fh, size_t encodeSize, size_t originalSize);

}  // namespace ty

#endif  // TY_LZSS_H
