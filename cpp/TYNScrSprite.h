//
//  TYNScrSprite.h
//  Tukuyomi
//
//  Created by toveta on Fri Oct 19 2001.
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

#pragma once //TY_TYNSCRSPRITE_H

#include <string>
#include <cocoa/Cocoa.h>
#include "TYSprite.h"

// NScriptで定義するところのスプライト
class TYNScrSprite : public TYSprite {
protected:
    int spriteID_ = 0;
    bool visible_ = false;

    bool registDelegate = false;
public:
//+(id)dummySprite:(int)idNo; // Array検索用のダミーを作成
    TYNScrSprite(int idNo, const std::string& aPath, Point point, const Value& alphaNum, bool aBool);
//-(id)initWithID:(int)idNo image:(NSImage*)aImage point:(NSPoint)point alpha:(NSNumber*)alphaNum visible:(BOOL)aBool;


    void moveX(const Value& x, const Value& y, const Value& alphaNum);
    void absoluteMoveX(const Value& x, const Value& y, const Value& alphaNum);
    void setVisible(bool aBool);
    bool visible() const { return visible_; }

    int spriteID() const { return spriteID_; }

    void draw() override;










    void loadImageFromPath() override;
    void didChangeCell(Object* sender);
    std::string description() const override;
    void encodeWithCoder(Coder& coder) const override;
    bool decodeWithCoder(Coder& coder) override;
    ~TYNScrSprite() override = default;
    std::string className() const override { return "TYNScrSprite"; }
};

extern const std::string TYSpriteAnimationNotification;

