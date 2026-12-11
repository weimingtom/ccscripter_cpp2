//
//  TYInstantGenerater.m
//  Tukuyomi
//
//  Created by toveta on Fri Nov 23 2001.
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

#include "TYInstantGenerater.h"

namespace {

// 原 -[NSImage copyWithZone:] 相当。
//   移植後の Image は Ptr で共有されるので、原実装の「コピー」と同じく
//   ビットマップを複製した独立イメージを作る。
Ptr<Image> copyImage(const Ptr<Image>& source) {
    if (!source) return nullptr;
    const Ptr<Bitmap> bitmap = source->bitmap();
    if (!bitmap || !bitmap->isValid()) return make<Image>(source->size());
    return make<Image>(bitmap->copy());
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 -(id)initWithBeforeImage:afterImage:effect:（override）
// -----------------------------------------------------------------------------
TYInstantGenerater::TYInstantGenerater(Ptr<Image> aBeforeImage, Ptr<Image> aAfterImage,
                                       TYEffectDefinitionValue* effect) {
    // 原実装は effect を使わない（時間もパターンも不要）。
    (void)effect;

    beforeImage = aBeforeImage;
    afterImage = aAfterImage;

    // 原 nowImage = [ atImage copyWithZone:[ atImage zone ] ];
    nowImage = copyImage(aAfterImage);

    // 原 [ self performSelector:@selector(drawEffect) withObject:nil afterDelay:0 ];
    performLater(this, 0.0, [this] { drawEffect(); });
}

// -----------------------------------------------------------------------------
// 原 -(void)drawEffect
// -----------------------------------------------------------------------------
void TYInstantGenerater::drawEffect() {
    changeEffectionImage(nowImage.get());
    // 原 [ self performSelector:@selector(effectFinished) withObject:nil afterDelay:0 ];
    //   effectFinished は次のタイマで送る（原実装と同じ順序）。
    performLater(this, 0.0, [this] { effectFinished(); });
}

