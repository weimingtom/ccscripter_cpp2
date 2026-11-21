// =============================================================================
//  ty/TYEffectGenerater.cpp
//  移植元：source/TYEffectGenerater.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  エフェクト効果をかけたイメージを作成するオブジェクトのクラスクラスター。
//  原実装は -initWithBeforeImage:afterImage:effect: の中で def.type を見て
//  alloc するサブクラスを決めていた（クラスクラスタ）。C++ のコンストラクタは
//  別の型のオブジェクトを返せないため、同じディスパッチを静的ファクトリ
//  createWithBeforeImage() / createWithImage() に移した。
//
//  タイマは原 -performSelector:withObject:afterDelay: を ty::performLater() で
//  置き換える。this を owner にして登録するので、デストラクタで
//  ty::cancelPerformRequests(this) を呼べば破棄後の発火を確実に止められる。
// =============================================================================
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

namespace ty {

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

}  // namespace ty
