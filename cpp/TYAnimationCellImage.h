//
//  TYAnimationCellImage.h
//  Tukuyomi
//
//  Created by toveta on Wed Feb 27 2002.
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

#pragma once //TY_TYANIMATIONCELLIMAGE_H

#include <string>
#include <vector>

#include <cocoa/Cocoa.h>
#include "TYCellImage.h"


enum TYAnimationMode {
    TYAnimationLoopingPlayback = 0,
    TYAnimationNormalPlayback,
    TYAnimationLoopingBackAndForthPlayback,
    TYAnimationNoPlay,
};

// Animation-Infomateion Dictionary-Key
extern const std::string TYAnimationModeInfo;      // number of constant
extern const std::string TYAnimationIntervalInfo;  // number or numbers in Array

class TYAnimationCellImage : public TYCellImage {
protected:
    Object* delegate = nullptr;
    Value interval;
    TYAnimationMode mode = TYAnimationLoopingPlayback;
    bool isPlaying_ = false;
    bool intervalIsArray = false;
    bool back = false;
public:
    TYAnimationCellImage(const std::vector<Ptr<Image>>& aArray, const Dictionary& aDict);
    ~TYAnimationCellImage() override;

    std::string className() const override { return "TYAnimationCellImage"; }

    void setDelegate(Object* aObject) override;
//-(id)delegate;

    void changingCell();

// implementation for delegate
    void didChangeCell(Object* sender);

// animation operate
    void play() override;
    bool isPlaying() const override { return isPlaying_; }
    void stop() override;
    void resume() override;
	
	
    bool isAnimate() const override { return true; }
    void animate() override;

protected:
    // private
    void setNextTimer();

     
};
