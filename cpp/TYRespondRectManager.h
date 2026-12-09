//
//  TYRespondRectManager.h
//  Tukuyomi
//
//  Created by toveta on Tue Nov 06 2001.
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


#pragma once //TY_TYRESPONDRECTMANAGER_H

#include <vector>
#include <cocoa/Cocoa.h>

// 選択肢モード、メニューモード、ボタンモードなどの時に画面を制御する抽象クラス
// MEMO:ボタンもそのうちこちらのサブクラスに移行させるか？

class TYStageManager;

class TYRespondRectManager : public Object {
protected:
    TYStageManager* stageManager = nullptr;
    std::vector<Ptr<Object>> btnArray;
    Ptr<Image> drawBuffer;
    int beforeSelection = -1;
    Data rectMap_;
public:
    explicit TYRespondRectManager(TYStageManager* manager);

    void addSelection(Ptr<Object> aButton, Rect rect);

    virtual void initialButtonImage();  // モード開始処理

    virtual int selectedButtonID();
    virtual int selectedIndex();
    int incToIndex();  // インデックスをひとつ増やす
    int decToIndex();  // インデックスをひとつ減らす
    Data rectMap() const { return rectMap_; }
    virtual bool changeSelection(int index);  // 変更があったかどうかを返り値で通知。

    virtual void draw();

    virtual void clear();





    ~TYRespondRectManager() override = default;
    std::string className() const override { return "TYRespondRectManager"; }
};

