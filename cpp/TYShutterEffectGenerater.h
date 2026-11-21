// =============================================================================
//  ty/TYShutterEffectGenerater.h
//  移植元：source/TYShutterEffectGenerater.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYSHUTTEREFFECTGENERATER_H
#define TY_TYSHUTTEREFFECTGENERATER_H

#include "Foundation.h"
#include "TYEffectGenerater.h"
#include "TYEffecter.h"

namespace ty {

// シャッター（4 方向）。
class TYShutterEffectGenerater : public TYEffectGenerater {
public:
    // 原 -initWithBeforeImage:afterImage:effect:（override）
    TYShutterEffectGenerater(Ptr<Image> beforeImage, Ptr<Image> afterImage,
                             TYEffectDefinitionValue* effect);
    ~TYShutterEffectGenerater() override = default;

    std::string className() const override { return "TYShutterEffectGenerater"; }

    void drawEffect() override;

protected:
    bool horizontal = false;
    bool reverse = false;
    Date startDate;
    double phaseInterval = 0.0;
    int time = 0;
    int numberOfColumn = 0;
    int beforePhase = 0;
};

}  // namespace ty

#endif  // TY_TYSHUTTEREFFECTGENERATER_H
