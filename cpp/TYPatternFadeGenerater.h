// =============================================================================
//  ty/TYPatternFadeGenerater.h
//  移植元：source/TYPatternFadeGenerater.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYPATTERNFADEGENERATER_H
#define TY_TYPATTERNFADEGENERATER_H

#include "Foundation.h"
#include "TYEffectGenerater.h"

namespace ty {

class TYEffectPatternMap;

// マスクパターンによるフェード（TYEffectFadeWithMask）。
class TYPatternFadeGenerater : public TYEffectGenerater {
public:
    // 原 -initWithBeforeImage:afterImage:effect:（override）
    TYPatternFadeGenerater(Ptr<Image> beforeImage, Ptr<Image> afterImage,
                           TYEffectDefinitionValue* effect);
    ~TYPatternFadeGenerater() override = default;

    std::string className() const override { return "TYPatternFadeGenerater"; }

    // 原 init はパターンマップが読めないとき nil を返していた。
    // C++ のコンストラクタは失敗を通知できないため、この照会で代替する
    // （TYEffectGenerater::createWithBeforeImage が false のとき
    //   TYCrossFadeGenerater へフォールバックする）。
    bool isValid() const { return patternptr != nullptr; }

    // private method
    void drawEffect() override;

protected:
    Ptr<Bitmap> beforeBitmap;
    Ptr<Bitmap> afterBitmap;
    const unsigned char* nowBitmapptr = nullptr;
    Date startDate;
    double phaseInterval = 0.0;
    int time = 0;
    Ptr<TYEffectPatternMap> patternMap;  // 原コードは TYEffectPatternMap* をローカル保持
    const unsigned char* patternptr = nullptr;
    int patternWide = 0;
    int patternHigh = 0;
};

}  // namespace ty

#endif  // TY_TYPATTERNFADEGENERATER_H
