// =============================================================================
//  ty/TYCartainEffectGenerater.h
//  移植元：source/TYCartainEffectGenerater.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYCARTAINEFFECTGENERATER_H
#define TY_TYCARTAINEFFECTGENERATER_H

#include "Foundation.h"
#include "TYEffectGenerater.h"
#include "TYEffecter.h"

namespace ty {

// カーテン（4 方向）。
class TYCartainEffectGenerater : public TYEffectGenerater {
public:
    // 原 -initWithBeforeImage:afterImage:effect:
    //   （.h に宣言が無いが .m で init/drawEffect を実装しているため宣言する）
    TYCartainEffectGenerater(Ptr<Image> beforeImage, Ptr<Image> afterImage,
                             TYEffectDefinitionValue* effect);
    ~TYCartainEffectGenerater() override = default;

    std::string className() const override { return "TYCartainEffectGenerater"; }

    void drawEffect() override;

protected:
    bool horizontal = false;
    bool reverse = false;
    Date startDate;
    double phaseInterval = 0.0;
    int time = 0;
    int numberOfColumn = 0;
    int beforePhase = 0;
    int phaseMAX = 0;
    int pointMAX = 0;
    int remainder = 0;
};

}  // namespace ty

#endif  // TY_TYCARTAINEFFECTGENERATER_H
