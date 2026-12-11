//
//  TYStandingChar.m
//  Tukuyomi
//
//  Created by toveta on Tue Jan 08 2002.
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

#include "TYStandingChar.h"

#include <string>

#include "TYStageManager.h"  // VSCREEN_WIDTH / LD_LOCATE_*

// 原 static int underOffset;
namespace {

int& underlineOffset() {
    static int underOffset = 0;
    return underOffset;
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 +(void)setUnderline:(int)aInt
// -----------------------------------------------------------------------------
void TYStandingChar::setUnderline(int aInt) { underlineOffset() = aInt; }

// -----------------------------------------------------------------------------
// 原 +(int)underline
// -----------------------------------------------------------------------------
int TYStandingChar::underline() { return underlineOffset(); }

// -----------------------------------------------------------------------------
// 原 -(id)initWithPosition:path:
//   位置文字列が LD_LOCATE_LEFT/CENTER/RIGHT 以外なら nil を返すため、
//   移植後は static ファクトリ createWithPosition() で失敗を表現する。
// -----------------------------------------------------------------------------
TYStandingChar::TYStandingChar(const std::string& str, const std::string& aPath) {
    position = str;

    imagePath = aPath;

    loadImageFromPath();

    const Size imageSize = sourceImage_ ? sourceImage_->size() : zeroSize();

    drawPoint.y = 0.0;
    if (str == LD_LOCATE_LEFT) {
        drawPoint.x = VSCREEN_WIDTH / 4 - imageSize.width / 2;
    } else if (str == LD_LOCATE_CENTER) {
        drawPoint.x = VSCREEN_WIDTH / 2 - imageSize.width / 2;
    } else if (str == LD_LOCATE_RIGHT) {
        drawPoint.x = VSCREEN_WIDTH * 3 / 4 - imageSize.width / 2;
    }

    alpha = SPRITE_ALPHA_MAX;
}

Ptr<TYStandingChar> TYStandingChar::createWithPosition(const std::string& str,
                                                       const std::string& aPath) {
    // 原 -initWithPosition:path: の「それ以外は nil を返す」判定。
    if (str != LD_LOCATE_LEFT && str != LD_LOCATE_CENTER && str != LD_LOCATE_RIGHT) {
        return nullptr;
    }
    // コンストラクタが protected のため make<T>() (= std::make_shared) は使えない。
    return Ptr<TYStandingChar>(new TYStandingChar(str, aPath));
}

// -----------------------------------------------------------------------------
// 原 -(void)draw
// -----------------------------------------------------------------------------
void TYStandingChar::draw() {
    drawPoint.y += underlineOffset();
    TYSprite::draw();
    drawPoint.y -= underlineOffset();
}

// -----------------------------------------------------------------------------
// NSCoding
// -----------------------------------------------------------------------------
void TYStandingChar::encodeWithCoder(Coder& coder) const {
    TYSprite::encodeWithCoder(coder);
    coder.encodeObject(Value(position));
}

bool TYStandingChar::decodeWithCoder(Coder& coder) {
    TYSprite::decodeWithCoder(coder);
    position = coder.decodeObject().stringValue();

    return true;
}
