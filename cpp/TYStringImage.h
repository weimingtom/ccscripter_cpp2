//
//  TYStringImage.h
//  Tukuyomi
//
//  Created by toveta on Wed May 08 2002.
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

#pragma once //TY_TYSTRINGIMAGE_H

#include <string>
#include <vector>
#include <cocoa/Cocoa.h>

class TYStringImage : public Image {
protected:
    /*
    NSImage *chache;
    NSAttributeString* string;
    BOOL shadow;
     */
    Point origin_; 
    Ptr<Image> image; 
public:
    static std::vector<Ptr<Image>> imagesWithString(const std::string& aStr, 
	                                                const Dictionary& attributes, 
													const std::vector<Color>& colorsArray, 
													int fontHeight, 
													int fontWidth, 
													int interval, 
													bool shadow);

    TYStringImage(Ptr<Image> aImage, Size aSize, Point point);












    ~TYStringImage() override = default;
    std::string className() const override { return "TYStringImage"; }
    Point origin() const { return origin_; }
    void setOrigin(Point point) { origin_ = point; }
    void setOriginByValue(const Value& pointValue);
    void compositeToPoint(Point point, CompositingOperation op = CompositingOperation::SourceOver);
    void compositeToPointFromRect(Point point, Rect fromRect, CompositingOperation op = CompositingOperation::SourceOver);
    void dissolveToPoint(Point point, double fraction);
    void drawInRect(Rect inRect, Rect fromRect, CompositingOperation op, double fraction = 1.0);
};
