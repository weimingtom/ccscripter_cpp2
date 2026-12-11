//
//  TYLookbackLayer.m
//  Tukuyomi
//
//  Created by toveta on Thu Mar 06 2003.
//  Copyright (c) 2003 toveta All rights reserved.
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

#include "TYLookbackLayer.h"

#include <string>
#include <vector>

// 原 -(id)initWithStrings:(NSArray*)aArray voices:(NSArray*)vArray
TYLookbackLayer::TYLookbackLayer(const Array& aArray, const Array& vArray) : TYNovelLayer() {
    // 原：textArray = [aArray retain];（NSString の配列）
    //     移植後は AttributedString の配列なので、属性なしの文字列として積む。
    //     属性は setAttribute: で後から与えられる（原実装と同じ順序）。
    for (const Value& value : aArray) {
        if (value.isString()) {
            textArray.push_back(make<AttributedString>(value.stringRef()));
        } else {
            textArray.push_back(make<AttributedString>(value.stringValue()));
        }
    }

    // 原：voiceArray = [vArray retain];
    voiceArray_ = vArray;

    // 原：tempString = [ [ NSMutableAttributedString alloc ] initWithString:@"" ];
    tempString = make<AttributedString>(std::string());

    // 原：needRefresh = YES;
    needRefresh = true;
}

// 原 -(void)setAttribute:(NSDictionary*)aDict
//
//   textArray の各文字列を、与えられた属性辞書つきの NSAttributedString に置き換える。
//   2 回目以降は何もしない（原実装の attributed フラグ）。
void TYLookbackLayer::setAttribute(const Dictionary& aDict) {
    if (attributed) {
        return;
    }

    const TextAttributes attributes = TextAttributes::fromDictionary(aDict);

    std::vector<Ptr<AttributedString>> newArray;
    newArray.reserve(textArray.size());
    for (const Ptr<AttributedString>& temp : textArray) {
        const std::string text = temp ? temp->string() : std::string();
        // 原：[ [ [ NSAttributedString alloc ] initWithString:temp attributes:aDict ] autorelease ]
        newArray.push_back(make<AttributedString>(text, attributes));
    }

    textArray = newArray;
    attributed = true;

    // 属性が変わるとビットマップの内容も変わるので、次回の recache で描き直す。
    // （原実装でも needRefresh は初期化直後の YES のまま）
    needRefresh = true;
}
