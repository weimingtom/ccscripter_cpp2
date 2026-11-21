// =============================================================================
//  ty/TYScrollEffectGenerater.h
//  移植元：source/TYScrollEffectGenerater.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYSCROLLEFFECTGENERATER_H
#define TY_TYSCROLLEFFECTGENERATER_H

#include "Foundation.h"
#include "TYEffectGenerater.h"
#include "TYEffecter.h"

namespace ty {

// スクロールイン（4 方向）。
class TYScrollEffectGenerater : public TYEffectGenerater {
public:
    // 原 -initWithBeforeImage:afterImage:effect:（override）
    TYScrollEffectGenerater(Ptr<Image> beforeImage, Ptr<Image> afterImage,
                            TYEffectDefinitionValue* effect);
    ~TYScrollEffectGenerater() override = default;

    std::string className() const override { return "TYScrollEffectGenerater"; }

    void drawEffect() override;

protected:
    Ptr<Image> unionImage;
    bool horizontal = false;
    bool reverse = false;
    Date startDate;
    double phaseInterval = 0.0;
    int phaseMAX = 0;
    int time = 0;
};

}  // namespace ty

#endif  // TY_TYSCROLLEFFECTGENERATER_H
