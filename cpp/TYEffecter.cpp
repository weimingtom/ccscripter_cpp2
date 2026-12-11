//
//  TYEffecter.m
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

#include "TYEffecter.h"

#include <chrono>
#include <string>
#include <vector>

namespace {

// 開始時刻の記録（原 startDate = [ [ NSDate date ] retain ]）。
//   移植メモ：スケジューラと同じ単調増加クロックを Date に詰めて使う。
Date startClock() {
    const double seconds = monotonicNow();
    return Date(Date::TimePoint(std::chrono::duration_cast<Date::Clock::duration>(
        std::chrono::duration<double>(seconds))));
}

// 原 -[NSDate timeIntervalSinceNow]（負値）の符号を反転した経過秒。
double secondsSince(const Date& start) {
    const double startSeconds = std::chrono::duration_cast<std::chrono::duration<double>>(
                                    start.timePoint().time_since_epoch())
                                    .count();
    return monotonicNow() - startSeconds;
}

// 原 -[NSImage copy] / -copyWithZone: 相当。
Ptr<Image> copyImage(const Ptr<Image>& source) {
    if (!source) return nullptr;
    const Ptr<Bitmap> bitmap = source->bitmap();
    if (!bitmap || !bitmap->isValid()) return make<Image>(source->size());
    return make<Image>(bitmap->copy());
}

// エフェクト辞書のキー（原 [ NSNumber numberWithInt:effectNo ]）
std::string effectKey(int effectNo) { return std::to_string(effectNo); }

}  // namespace

// -----------------------------------------------------------------------------
// 原 +(id)effecter
// -----------------------------------------------------------------------------
TYEffecter* TYEffecter::effecter() {
    // 原は [[[self alloc] init] autorelease]。呼ぶたびに新しいインスタンスを返し、
    // 解放は（原の autorelease pool と同じく）プロセス終了時に任せる。
    static std::vector<Ptr<TYEffecter>> retained;
    Ptr<TYEffecter> instance = make<TYEffecter>();
    retained.push_back(instance);
    return instance.get();
}

// -----------------------------------------------------------------------------
// 原 -(id)init
// -----------------------------------------------------------------------------
TYEffecter::TYEffecter() {
    // 0番をキャッシュのみ、１番、-2番(windoweffect)を瞬間表示で予約しておく
    ty_effectDict.setObjectForKey(
        Value::fromOwnedObject(std::static_pointer_cast<Object>(
            TYEffectRegister::effectRegisterType(TYEffectInstant, 0, std::string()))),
        effectKey(-2));
    ty_effectDict.setObjectForKey(
        Value::fromOwnedObject(std::static_pointer_cast<Object>(
            TYEffectRegister::effectRegisterType(TYEffectCached, 0, std::string()))),
        effectKey(0));
    ty_effectDict.setObjectForKey(
        Value::fromOwnedObject(std::static_pointer_cast<Object>(
            TYEffectRegister::effectRegisterType(TYEffectInstant, 0, std::string()))),
        effectKey(1));
}

TYEffecter::~TYEffecter() = default;

// -----------------------------------------------------------------------------
// 原 -(void)setBeforeImage:(NSImage*)aImage
// -----------------------------------------------------------------------------
void TYEffecter::setBeforeImage(Ptr<Image> aImage) { beforeImage_ = copyImage(aImage); }

// -----------------------------------------------------------------------------
// 原 -(void)setEffectNo:type:time:path:
// -----------------------------------------------------------------------------
void TYEffecter::setEffectNo(int effectNo, int effectType, int time, const std::string& path) {
    // 引き数チェックはめんどくさいので省略（原コメント）
    Ptr<TYEffectRegister> reg = TYEffectRegister::effectRegisterType(effectType, time, path);
    if (!reg) {
        return;
    }
    ty_effectDict.setObjectForKey(
        Value::fromOwnedObject(std::static_pointer_cast<Object>(reg)), effectKey(effectNo));
}

// -----------------------------------------------------------------------------
// 原 -(BOOL)startEffect:(NSImage*)newImage effectNo:(int)effectNo
// -----------------------------------------------------------------------------
bool TYEffecter::startEffect(Ptr<Image> newImage, int effectNo) {
    const Value stored = ty_effectDict.objectForKey(effectKey(effectNo));
    Ptr<TYEffectRegister> reg = std::dynamic_pointer_cast<TYEffectRegister>(stored.objectPtrValue());

    // 原実装は登録が無いとき nil にメッセージを送り、-getType が 0
    // （＝TYEffectCached）になる。移植後も同じ扱いにする。
    const int type = reg ? reg->getType() : static_cast<int>(TYEffectCached);

    // オフスクリーン更新のみなら無視して終了
    if (type == TYEffectCached) {
        return true;
    }

    afterImage = copyImage(newImage);
    if (!afterImage) {
        afterImage = newImage;
    }

    switch (type) {
        case TYEffectInstant:
            beforeImage_ = afterImage;
            nowImage = beforeImage_;
            return true;
        default:
            // バッファ領域の確保
            nowImage = copyImage(beforeImage_);
            // 現在時刻を取得
            startDate = startClock();
            // 進行状況の初期化
            beforeParsentage = 0.0;
            nowEffect = reg;
            return false;
    }
}

// -----------------------------------------------------------------------------
// 原 -(BOOL)getEffectionImage:(NSImage**)drawImage
// -----------------------------------------------------------------------------
bool TYEffecter::getEffectionImage(Ptr<Image>* drawImage) {
    const int effectTime = nowEffect ? nowEffect->getTime() : 0;

    // 推移の割合を取得（原 -[NSDate timeIntervalSinceNow] * -1 / (time / 1000.0)）
    double parsentage = 1.0;
    if (effectTime > 0) {
        parsentage = secondsSince(startDate) / (effectTime / 1000.0);
    }

    if (parsentage >= 1) {
        if (drawImage) *drawImage = afterImage;
        // 原：beforeImage = afterImage（次のエフェクトの開始点にする）
        beforeImage_ = afterImage;
        return true;
    }

    if (nowImage) {
        nowImage->lockFocus();
        // エフェクト別の作成処理
        switch (nowEffect ? nowEffect->getType() : static_cast<int>(TYEffectCrossFadeWithPixel)) {
            case TYEffectCrossFadeWithPixel:
            default:
                if (afterImage) {
                    afterImage->dissolveToPoint(zeroPoint(), parsentage - beforeParsentage);
                }
                break;
        }
        nowImage->unlockFocus();
    }

    beforeParsentage = parsentage;
    if (drawImage) *drawImage = nowImage;

    return false;
}

// =============================================================================
//  以下、エフェクトデータオブジェクトの実装（原 TYEffectRegister）
// =============================================================================

// -----------------------------------------------------------------------------
// 原 -(id)initWithType:time:path:
// -----------------------------------------------------------------------------
TYEffectRegister::TYEffectRegister(int type, int time, const std::string& path) {
    ty_effectType = type;
    ty_time = time;
    ty_path = path;
}

// -----------------------------------------------------------------------------
// 原 +(id)effectRegisterType:time:path:
// -----------------------------------------------------------------------------
Ptr<TYEffectRegister> TYEffectRegister::effectRegisterType(int type, int time,
                                                           const std::string& path) {
    return make<TYEffectRegister>(type, time, path);
}

// =============================================================================
//  エフェクト定義の値オブジェクト（原 TYEffectDefinitionValue）
// =============================================================================

// -----------------------------------------------------------------------------
// 原 -(id)initWithEffectDefinition:
// -----------------------------------------------------------------------------
TYEffectDefinitionValue::TYEffectDefinitionValue(const TYEffectDefinition& aDefinition)
    : value(aDefinition) {}

// -----------------------------------------------------------------------------
// 原 +valueWithEffectDefinition:
// -----------------------------------------------------------------------------
Ptr<TYEffectDefinitionValue> TYEffectDefinitionValue::valueWithEffectDefinition(
    const TYEffectDefinition& aDefinition) {
    return make<TYEffectDefinitionValue>(aDefinition);
}

// -----------------------------------------------------------------------------
// 原 -getValue:
// -----------------------------------------------------------------------------
void TYEffectDefinitionValue::getValue(TYEffectDefinition* buffer) const {
    if (buffer) {
        *buffer = value;
    }
}
