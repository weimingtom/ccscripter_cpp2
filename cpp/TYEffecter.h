//
//  TYEffecter.h
//  Tukuyomi
//
//  Created by toveta on Mon Jun 18 2001.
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

#pragma once //TY_TYEFFECTER_H

#include <string>
#include <cocoa/Cocoa.h>

class TYEffectRegister; //originally after TYEffectNoInstant
// エフェクト情報の管理、エフェクト画像の生成管理、更新タイマイベントの実行を行うクラスです。もう使ってないけど。
class TYEffecter : public Object {
protected:
    Dictionary ty_effectDict;  // ユーザー定義エフェクト番号格納辞書
    Date startDate;            // エフェクト開始時刻
    double beforeParsentage = 0.0;
    Ptr<TYEffectRegister> nowEffect;
    Ptr<Image> beforeImage_;
    Ptr<Image> afterImage;
    Ptr<Image> nowImage;
public:
    static TYEffecter* effecter();
    TYEffecter();
    void setEffectNo(int effectNo, int effectType, int time, const std::string& path);
//-(NSImage *)playEffectNo:(int)effectNo fromImage:(NSImage*)fromImage toImage:(NSImage*)toImage;
    void setBeforeImage(Ptr<Image> aImage);
    Ptr<Image> beforeImage() const { return beforeImage_; }
//-(TYEffectRegister*)getEffect:(int)effectNo;

// エフェクト効果開始準備
    bool startEffect(Ptr<Image> newImage, int effectNo);
// エフェクトのかかったイメージを取得
    bool getEffectionImage(Ptr<Image>* drawImage);


    ~TYEffecter() override;
    std::string className() const override { return "TYEffecter"; }
};

enum TYEffectType {
    TYEffectCached = 0,          // 変更しない。キャッシングのみ
    TYEffectInstant,             // 一瞬で表示
    TYEffectLeftShutter,         // 2  左シャッター
    TYEffectRightShutter,        // 3  右シャッター
    TYEffectTopShutter,          // 4  上シャッター
    TYEffectBottomShutter,       // 5  下シャッター
    TYEffectLeftCartain,         // 6  左カーテン
    TYEffectRightCartain,        // 7  右カーテン
    TYEffectTopCartain,          // 8  上カーテン
    TYEffectBottomCartain,       // 9  下カーテン
    TYEffectCrossFadeWithPixel,  // 10 ピクセル単位のクロスフェード
    TYEffectLeftScroll,          // 11 左からスクロール
    TYEffectRightScroll,         // 12 右からスクロール
    TYEffectTopScroll,           // 13 上からスクロール
    TYEffectBottomScroll,        // 14 下からスクロール
    TYEffectFadeWithMask,        // 15 マスクパターンによるフェード。
    TYEffectMosaicOut,           // 16 モザイクアウト
    TYEffectMosaicIn,            // 17 モザイクイン
    TYEffectCrossFadeWithMask,   // 18 マスクパターンによるクロスフェード
};

// エフェクトの方向
enum TYEffectDirection {
    TYTopDirection = 1,
    TYBottomDirection = 2,
    TYLeftDirection = 4,
    TYRightDirection = 8
};

// 特殊なエフェクト番号
enum {
    TYEffectNoWindow = -2,
    TYEffectNoLocal = -1,
    TYEffectNoChached = 0,
    TYEffectNoInstant = 1
};

// 辞書に登録されるエフェクトオブジェクト
class TYEffectRegister : public Object {
protected:
    int ty_effectType = 0;
    int ty_time = 0;
    std::string ty_path;
public:
    static Ptr<TYEffectRegister> effectRegisterType(int type, int time, const std::string& path);
    TYEffectRegister(int type, int time, const std::string& path);
    int getType() const { return ty_effectType; }
    int getTime() const { return ty_time; }
    std::string getPath() const { return ty_path; }


    ~TYEffectRegister() override = default;
    std::string className() const override { return "TYEffectRegister"; }
};

struct TYEffectDefinition {
    TYEffectType type = TYEffectCached;
    int time = 0;
    std::string path;
};

inline TYEffectDefinition TYMakeEffectDefinition(TYEffectType aType, int aTime, const std::string& aPath) {
    TYEffectDefinition effdef;
    effdef.type = aType;
    effdef.time = aTime;
    effdef.path = aPath;
    return effdef;
}

// NSValueはクラスクラスタなのでオブジェクトを含む構造体を管理するにはラッパを作るしかないわけで。
class TYEffectDefinitionValue : public Object {
protected:
    TYEffectDefinition value;
public:
    static Ptr<TYEffectDefinitionValue> valueWithEffectDefinition(const TYEffectDefinition& aDefinition);
    explicit TYEffectDefinitionValue(const TYEffectDefinition& aDefinition);
    void getValue(TYEffectDefinition* buffer) const;
	
	
	
    const TYEffectDefinition& definition() const { return value; }
    ~TYEffectDefinitionValue() override = default;
    std::string className() const override { return "TYEffectDefinitionValue"; }
};
