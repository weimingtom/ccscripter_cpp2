// =============================================================================
//  ty/TYEffectGenerater.h
//  移植元：source/TYEffectGenerater.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYEFFECTGENERATER_H
#define TY_TYEFFECTGENERATER_H

#include "Foundation.h"
#include "TYEffecter.h"

namespace ty {

// -----------------------------------------------------------------------------
// デリゲート（原コードは id + respondsToSelector: で 3 つのメッセージを送る）
//   TYEffectGenerater.m      -> changeEffectionImage: / effectFinished
//   TYQuakeEffectGenerater.m -> quakeFinished
// 移植後は、この 3 つを純粋仮想関数にしたインターフェースで受ける。
// 実装者は TYStageManager（原コードで唯一 setDelegate: を呼ぶクラス）。
// -----------------------------------------------------------------------------
class TYEffectDelegate {
public:
    virtual ~TYEffectDelegate() = default;

    // エフェクト途中のイメージを描画先へ渡す（原 -changeEffectionImage:）
    virtual void changeEffectionImage(Image* drawImage) = 0;
    // エフェクト終了（原 -effectFinished）
    virtual void effectFinished() = 0;
    // quake 系エフェクト終了（原 TYEffectGenerater(TYQuakeExtension) -quakeFinished が送る）
    virtual void quakeFinished() = 0;
};

// 実際にエフェクト効果をかけたイメージを作成するオブジェクトのクラスクラスター
class TYEffectGenerater : public Object {
public:
    TYEffectGenerater();
    ~TYEffectGenerater() override;

    std::string className() const override { return "TYEffectGenerater"; }

    // 原 -initWithBeforeImage:afterImage:effect:
    //   クラスクラスタのため、effect->type に応じたサブクラスのインスタンスを返す。
    //   引数のイメージは原コードの retain に合わせて所有を共有する（Ptr）。
    static Ptr<TYEffectGenerater> createWithBeforeImage(Ptr<Image> beforeImage,
                                                        Ptr<Image> afterImage,
                                                        TYEffectDefinitionValue* effect);
    // 原 -initWithImage:quakeType:times:time:（こちらも TYQuakeEffectGenerater を返す）
    static Ptr<TYEffectGenerater> createWithImage(Ptr<Image> image, int type, int times, int second);

    void setDelegate(TYEffectDelegate* aDelegate) { delegate = aDelegate; }

    // delegate Implementation（サブクラスは self に対してこれを呼ぶ）
    void changeEffectionImage(Image* drawImage);
    void effectFinished();

    // 原 TYEffectGenerater (TYQuakeExtension) カテゴリのメソッド。
    // C++ にはカテゴリが無いため本体側に宣言し、定義は TYQuakeEffectGenerater.cpp に置く。
    void quakeFinished();

    // private method（サブクラスが上書きする）
    virtual void drawEffect();

protected:
    TYEffectDelegate* delegate = nullptr;
    Ptr<Image> beforeImage;
    Ptr<Image> afterImage;
    Ptr<Image> nowImage;
};

}  // namespace ty

#endif  // TY_TYEFFECTGENERATER_H
