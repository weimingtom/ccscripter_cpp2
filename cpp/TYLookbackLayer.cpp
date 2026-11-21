// =============================================================================
//  src/TYLookbackLayer.cpp
//  移植元：source/TYLookbackLayer.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  回想（lookback）1 ページ分のレイヤー。TYNovelLayer を継承し、
//  「文字列の配列」から作られる点だけが本編レイヤーと異なる。
//
//  移植メモ：
//    原実装は -recache で共用の NSImage（lookBackBuffer）を作り直し、
//    -forwardInvocation: でその NSImage へ描画メッセージを転送していた。
//    移植後は TYNovelLayer（＝Image 派生）の自分のビットマップが
//    そのバッファの役割を果たすため、専用の recache は持たない
//    （原 TYLookbackView でも recache 呼び出しはコメントアウトされていた）。
//    ページの描画は TYLookbackView::drawRect が drawImage() を呼び、
//    基底の drawImage が「回想レイヤー」を判別して nowRow/nowColumn を
//    更新しない経路を通る（TYNovelLayer.cpp 参照）。
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//  1. Redistributions of source code must retain the above copyright notice.
//  2. Redistributions in binary form must reproduce the above copyright notice.
//  THIS SOFTWARE IS PROVIDED ``AS IS'' WITHOUT ANY WARRANTY.
// =============================================================================
#include "TYLookbackLayer.h"

#include <string>
#include <vector>

namespace ty {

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

}  // namespace ty
