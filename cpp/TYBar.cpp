//
//  TYBar.m
//  Tukuyomi
//
//  Created by toveta on Sun Apr 20 2003.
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

#include "TYBar.h"

// -----------------------------------------------------------------------------
// 原 -(id)initWithRect:color:
// -----------------------------------------------------------------------------
TYBar::TYBar(Rect aRect, const Color& aColor) : barRect(aRect), barColor(aColor) {}

// -----------------------------------------------------------------------------
// 原 -(void)draw
//   原 [ barColor set ]; NSRectFill(barRect);
//   描画先は graphics の「現在の描画先」（lockFocus 済みの Image）。
// -----------------------------------------------------------------------------
void TYBar::draw() {
    setCurrentColor(barColor);
    fillRect(barRect);
}

// -----------------------------------------------------------------------------
// NSCoding
// -----------------------------------------------------------------------------
void TYBar::encodeWithCoder(Coder& coder) const {
    coder.encodeRect(barRect);
    // 原は NSColor をそのまま encode していた。移植後は HTML 形式の文字列で保存する。
    coder.encodeObject(Value(barColor.HTMLFormat()));
}

bool TYBar::decodeWithCoder(Coder& coder) {
    barRect = coder.decodeRect();
    barColor = Color::colorWithHTMLFormat(coder.decodeObject().stringValue());

    return true;
}
