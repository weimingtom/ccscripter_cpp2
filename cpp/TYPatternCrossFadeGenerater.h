// =============================================================================
//  ty/TYPatternCrossFadeGenerater.h
//  移植元：source/TYPatternCrossFadeGenerater.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYPATTERNCROSSFADEGENERATER_H
#define TY_TYPATTERNCROSSFADEGENERATER_H

#include "Foundation.h"
#include "TYEffectGenerater.h"

namespace ty {

class TYEffectPatternMap;

// マスクパターンによるクロスフェード（TYEffectCrossFadeWithMask）。
class TYPatternCrossFadeGenerater : public TYEffectGenerater {
public:
    // 原 -initWithBeforeImage:afterImage:effect:（override）
    TYPatternCrossFadeGenerater(Ptr<Image> beforeImage, Ptr<Image> afterImage,
                                TYEffectDefinitionValue* effect);
    ~TYPatternCrossFadeGenerater() override = default;

    std::string className() const override { return "TYPatternCrossFadeGenerater"; }

    // 原 init はパターンマップが読めないとき nil を返していた（isValid で代替）。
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
    Ptr<TYEffectPatternMap> patternMap;
    const unsigned char* patternptr = nullptr;
    int patternWide = 0;
    int patternHigh = 0;
};

}  // namespace ty

#endif  // TY_TYPATTERNCROSSFADEGENERATER_H
