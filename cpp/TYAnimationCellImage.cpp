//
//  TYAnimationCellImage.m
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

#include "TYAnimationCellImage.h"

#include "TYNScrSprite.h"
#include "TYWaitCursor.h"

namespace ty {

// 原 Animation-Infomateion Dictionary-Key
const std::string TYAnimationModeInfo = "TYAnimationModeInfo";      // number of constant
const std::string TYAnimationIntervalInfo = "TYAnimationIntervalInfo";  // number or numbers in Array

// -----------------------------------------------------------------------------
// 原 -(id)initWithImages:(NSArray*)aArray infoDict:(NSDictionary*)aDict
// -----------------------------------------------------------------------------
TYAnimationCellImage::TYAnimationCellImage(const std::vector<Ptr<Image>>& aArray,
                                           const Dictionary& aDict)
    : TYCellImage(aArray) {
    // アニメ指定判定
    mode = static_cast<TYAnimationMode>(aDict.objectForKey(TYAnimationModeInfo).intValue());

    // タイマ作成（原は NSNumber か NSArray。移植後は Value が双方を保持する）
    if (mode != TYAnimationNoPlay) {
        interval = aDict.objectForKey(TYAnimationIntervalInfo);
        // 原 [ interval respondsToSelector:@selector(intValue) ] の判定
        intervalIsArray = interval.isArray();
    }
}

// -----------------------------------------------------------------------------
// 原 -dealloc（タイマのキャンセル）
// -----------------------------------------------------------------------------
TYAnimationCellImage::~TYAnimationCellImage() {
    cancelPerformRequests(this);
}

// -----------------------------------------------------------------------------
// 原 -(void)setDelegate:(id)aObject
// -----------------------------------------------------------------------------
void TYAnimationCellImage::setDelegate(Object* aObject) { delegate = aObject; }

// -----------------------------------------------------------------------------
// 原 -(void)changingCell
// -----------------------------------------------------------------------------
void TYAnimationCellImage::changingCell() {
    if (!isPlaying_) 
	     return;

    switch (mode) {
        case TYAnimationLoopingPlayback:
            if (currentCell() + 1 >= cells()) {
                changeCell(0);
            } else {
                changeCell(currentCell() + 1);
            }
            setNextTimer();
            break;
        case TYAnimationNormalPlayback:

            if (currentCell() + 1 == cells()) {
                stop();
            } else {
                changeCell(currentCell() + 1);
                setNextTimer();
            }
            break;
        case TYAnimationLoopingBackAndForthPlayback:
            if (!back) {
                if (currentCell() + 1 == cells() - 1) {
                    back = true;
                }
                changeCell(currentCell() + 1);
            } else {
                if (currentCell() == 1) {
                    back = false;
                }
                changeCell(currentCell() - 1);
            }
            setNextTimer();
            break;
        case TYAnimationNoPlay:
        default:
            break;
    }

    didChangeCell(this);
}

// -----------------------------------------------------------------------------
// 原 -(void)didChangeCell:(id)sender（delegate への通知）
//   原実装は [ delegate respondsToSelector:@selector(didChangeCell:) ] で判定して
//   いた。移植後は didChangeCell(Object*) を持つ 2 クラスだけを動的型判定する。
// -----------------------------------------------------------------------------
void TYAnimationCellImage::didChangeCell(Object* sender) {
    (void)sender;  // 原実装は sender ではなく self を delegate へ渡していた

    if (!delegate) return;
    if (auto* sprite = dynamic_cast<TYNScrSprite*>(delegate)) {
        sprite->didChangeCell(this);
        return;
    }
    if (auto* cursor = dynamic_cast<TYWaitCursor*>(delegate)) {
        cursor->didChangeCell(this);
    }
}

// -----------------------------------------------------------------------------
// animation operate
// -----------------------------------------------------------------------------
void TYAnimationCellImage::play() {
    if (mode == TYAnimationNoPlay) return;

    back = false;
    changeCell(0);
    resume();
}

void TYAnimationCellImage::stop() {
    // タイマストップ（原実装は isPlaying を落とすだけ。保留中のタイマは
    // changingCell の先頭で無視される）
    isPlaying_ = false;
}

void TYAnimationCellImage::resume() {
    if (mode == TYAnimationNoPlay) return;
    isPlaying_ = true;

    setNextTimer();
}

// Image のアニメーションフック（原コードには無い）。
// 1 コマ進める操作として changingCell() に委譲する。
void TYAnimationCellImage::animate() { changingCell(); }

// -----------------------------------------------------------------------------
// 原 -(void)setNextTimer
// -----------------------------------------------------------------------------
void TYAnimationCellImage::setNextTimer() {
    int delay;

    // タイマ起動
    if (!intervalIsArray) {
        delay = interval.intValue();
    } else {
        const Array delays = interval.arrayValue();
        const int index = currentCell();
        // 原実装は範囲チェック無し。移植後は範囲外を 0 として扱う。
        delay = (index >= 0 && static_cast<size_t>(index) < delays.count())
                    ? delays.objectAtIndex(static_cast<size_t>(index)).intValue()
                    : 0;
    }

    performLater(this, static_cast<double>(delay) / 1000.0, [this] { changingCell(); });
}

}  // namespace ty
