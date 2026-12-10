//
//  TYVisualNovelView.h
//  Tukuyomi
//
//  Created by toveta on Tue Sep 25 2001.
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

#pragma once //TY_TYVISUALNOVELVIEW_H

#include <cocoa/Cococa.h>

#include "TYMainController.h"

class TYVisualNovelView : public View {
protected:
    TYController* target = nullptr;
    Ptr<Image> sourceImage;
    Ptr<Image> directDrawImage_;
    Rect directInRect;
    Rect directFromRect;
    bool directDraw = false;

    float scale_ = 1.0f;
    bool isScale = false;
public:

//-(void)setMouseDownSelector:(SEL)aSelector;
    void setTarget(TYController* aTarget);

//-(void)mouseDownSelector:(SEL)

// Override NSView
    void drawRect(Rect rect) override;
    bool isOpaque() const override;
//- (BOOL)isFlipped;

// emulation NSImageView 注意：このViewはimageを参照で保持する。
    Ptr<Image> image() const;
    void setImage(Ptr<Image> image);

// Direct Drawing(and force Display)
    void directDrawImage(Ptr<Image> image, Rect inRect, Rect fromRect) override;

// set scaling(not use affinTransform)
    void setScaling(float s);
    bool isScaling() const;
    float scale() const;
    void setNeedsDisplayScalingRect(Rect sRect);











    void mouseDown(Event* theEvent) override;
    void rightMouseDown(Event* theEvent) override;
    void keyDown(Event* theEvent) override;
    void mouseMoved(Event* theEvent) override;
    void scrollWheel(Event* theEvent) override;
    bool acceptsFirstResponder() const override;
    TYVisualNovelView();
    explicit TYVisualNovelView(Rect frame);
    std::string className() const override { return "TYVisualNovelView"; }
};
