// =============================================================================
//  ty/TYDecompresser.cpp
//  移植元：source/TYDecompresser.m
//
//  TYDecompresser.m
//  Tukuyomi
//
//  Created by toveta on Sun Feb 10 2002.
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
#include "TYDecompresser.h"

namespace ty {

// 原実装：
//     static id sharedObject;
//     +(id)sharedObject
//     {
//         if(!sharedObject)
//             sharedObject = [[[self class] alloc] init];
//         return sharedObject;
//     }
//
// 原実装は [self class] を使ってサブクラスのインスタンスを作っていた（つまり
// サブクラス側で +sharedObject を上書きしなくてもサブクラスの単一インスタンスが
// 得られた）。C++ の静的メソッドは仮想ではないため、その挙動は再現できない。
// 移植後は各サブクラスが同名の静的メソッドを定義して名前を隠蔽する
// （TYNBZDecompresser::sharedObject() など）。基底のこれは
// 「基底クラスの単一インスタンス」を返す。
Ptr<TYDecompresser> TYDecompresser::sharedObject() {
    static Ptr<TYDecompresser> sharedObject;
    if (!sharedObject) {
        sharedObject = make<TYDecompresser>();
    }
    return sharedObject;
}

}  // namespace ty
