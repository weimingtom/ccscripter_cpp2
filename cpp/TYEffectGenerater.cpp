//
//  TYEffectGenerater.m
//  Tukuyomi
//
//  Created by toveta on Sun Nov 11 2001.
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

#include "TYEffectGenerater.h"

#include "TYCartainEffectGenerater.h"
#include "TYCrossFadeGenerater.h"
#include "TYInstantGenerater.h"
#include "TYMosaicEffectGenerater.h"
#include "TYPatternCrossFadeGenerater.h"
#include "TYPatternFadeGenerater.h"
#include "TYQuakeEffectGenerater.h"
#include "TYScrollEffectGenerater.h"
#include "TYShutterEffectGenerater.h"

TYEffectGenerater::TYEffectGenerater() = default;

TYEffectGenerater::~TYEffectGenerater() {
    // 原 -dealloc には無かったが、破棄後にタイマが発火すると解放済みの this を
    // 触ってしまう。移植後は必ず自分の予約を取り消す。
    cancelPerformRequests(this);
}

// -----------------------------------------------------------------------------
// 原 -(id)initWithBeforeImage:(NSImage*)befImage afterImage:(NSImage*)atImage
//                       effect:(TYEffectDefinitionValue*)effect
//
//   クラスクラスタのディスパッチ部分。def.type に応じたサブクラスの
//   インスタンスを返す。パターン系（マスクフェード／マスククロスフェード）は
//   パターン画像が読めないとき isValid() が false になるので、
//   原実装と同じく TYCrossFadeGenerater へフォールバックする。
// -----------------------------------------------------------------------------
Ptr<TYEffectGenerater> TYEffectGenerater::createWithBeforeImage(
    Ptr<Image> beforeImage, Ptr<Image> afterImage, TYEffectDefinitionValue* effect) {
    TYEffectDefinition def;

    // 原 [ effect getValue:&def ]。effect が nil のとき原実装は未初期化の def を
    // 使ってしまうため、移植後は既定値（TYEffectCached）で受ける。
    if (effect) {
        effect->getValue(&def);
    }

    if (def.type == TYEffectCached) {
        // 変更しない（キャッシングのみ）。原実装は self をそのまま返し、
        // -drawEffect（＝effectFinished を送るだけ）を delay 0 で予約していた。
        Ptr<TYEffectGenerater> generater = make<TYEffectGenerater>();
        generater->beforeImage = beforeImage;
        generater->afterImage = afterImage;
        generater->nowImage = afterImage;
        TYEffectGenerater* rawGenerater = generater.get();
        performLater(rawGenerater, 0.0, [rawGenerater] { rawGenerater->drawEffect(); });
        return generater;
    }

    switch (def.type) {
        case TYEffectInstant:
            return make<TYInstantGenerater>(beforeImage, afterImage, effect);

        case TYEffectLeftShutter:
        case TYEffectRightShutter:
        case TYEffectTopShutter:
        case TYEffectBottomShutter:
            return make<TYShutterEffectGenerater>(beforeImage, afterImage, effect);

        case TYEffectLeftCartain:
        case TYEffectRightCartain:
        case TYEffectTopCartain:
        case TYEffectBottomCartain:
            return make<TYCartainEffectGenerater>(beforeImage, afterImage, effect);

        case TYEffectRightScroll:
        case TYEffectLeftScroll:
        case TYEffectBottomScroll:
        case TYEffectTopScroll:
            return make<TYScrollEffectGenerater>(beforeImage, afterImage, effect);

        case TYEffectMosaicOut:
        case TYEffectMosaicIn:
            return make<TYMosaicEffectGenerater>(beforeImage, afterImage, effect);

        case TYEffectFadeWithMask: {
            Ptr<TYPatternFadeGenerater> generater =
                make<TYPatternFadeGenerater>(beforeImage, afterImage, effect);
            if (generater->isValid()) {
                return generater;
            }
            // 原：パターンマップが読めない（init が nil を返す）→ クロスフェード
            return make<TYCrossFadeGenerater>(beforeImage, afterImage, effect);
        }

        case TYEffectCrossFadeWithMask: {
            Ptr<TYPatternCrossFadeGenerater> generater =
                make<TYPatternCrossFadeGenerater>(beforeImage, afterImage, effect);
            if (generater->isValid()) {
                return generater;
            }
            // 原：パターンマップが読めない（init が nil を返す）→ クロスフェード
            return make<TYCrossFadeGenerater>(beforeImage, afterImage, effect);
        }

        case TYEffectCached:
            // 上の早期 return で処理済み（switch の網羅性のためだけに置く）
            return make<TYCrossFadeGenerater>(beforeImage, afterImage, effect);

        default:
            // TYEffectCrossFadeWithPixel と、定義されていない番号
            return make<TYCrossFadeGenerater>(beforeImage, afterImage, effect);
    }
}

// -----------------------------------------------------------------------------
// 原 -(id)initWithImage:(NSImage*)image quakeType:(int)type
//                times:(int)times time:(int)second
//
//   quake 専用のファクトリ。原実装も TYQuakeEffectGenerater を返すだけ。
// -----------------------------------------------------------------------------
Ptr<TYEffectGenerater> TYEffectGenerater::createWithImage(Ptr<Image> image, int type, int times,
                                                          int second) {
    return make<TYQuakeEffectGenerater>(image, type, times, second);
}

// -----------------------------------------------------------------------------
// 原 -(void)setDelegate:(id)aDelegate はヘッダのインライン定義。
// -----------------------------------------------------------------------------

// 原 -(void)changeEffectionImage:(NSImage*)drawImage
//   delegate が応答するかを調べていた（respondsToSelector:）。移植後は
//   TYEffectDelegate が純粋仮想関数を持つので null 判定だけでよい。
void TYEffectGenerater::changeEffectionImage(Image* drawImage) {
    if (delegate) {
        delegate->changeEffectionImage(drawImage);
    }
}

// 原 -(void)effectFinished
void TYEffectGenerater::effectFinished() {
    if (delegate) {
        delegate->effectFinished();
    }
}

// 原 -(void)drawEffect（サブクラスで上書きされない場合の既定動作）
//   何も描かずに終了を通知する。
void TYEffectGenerater::drawEffect() { effectFinished(); }
