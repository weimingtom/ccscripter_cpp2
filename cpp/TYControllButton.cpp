//
//  TYControllButton.m
//  Tukuyomi
//
//  Created by toveta on Fri Feb 07 2003.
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
 
#include "TYControllButton.h"
#include "TYCellImage.h"

// -----------------------------------------------------------------------------
// 原 -(id)initWithFrame:cellImage:
//   原実装は [[NSActionCell alloc] initImageCell:] でセルを作っていたが、
//   移植後の Control にセルは無いため cellImage を直接保持する。
// -----------------------------------------------------------------------------
TYControllButton::TYControllButton(Rect aFrame, Ptr<TYCellImage> aImage)
    : Control(aFrame), cellImage_(std::move(aImage)) {}

// -----------------------------------------------------------------------------
// 原 -(void)changeCell:(int)aIndex
// -----------------------------------------------------------------------------
void TYControllButton::changeCell(int aIndex) {
    if (cellImage_) cellImage_->changeCell(aIndex);
    setNeedsDisplay(true);
}

// -----------------------------------------------------------------------------
// 原 -(void)mouseDown:(NSEvent*)theEvent
// -----------------------------------------------------------------------------
void TYControllButton::mouseDown(Event* event) {
    if (target()) {
        // 原 [ [ self target ] performSelector:[ self action ] withObject:self ]
        Control::performClick();
    } else if (nextResponder()) {
        nextResponder()->mouseDown(event);
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)rightMouseDown:(NSEvent*)theEvent
// -----------------------------------------------------------------------------
void TYControllButton::rightMouseDown(Event* event) {
    if (nextResponder()) nextResponder()->rightMouseDown(event);
}
