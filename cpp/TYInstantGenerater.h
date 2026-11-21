// =============================================================================
//  ty/TYInstantGenerater.h
//  移植元：source/TYInstantGenerater.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYINSTANTGENERATER_H
#define TY_TYINSTANTGENERATER_H

#include "Foundation.h"
#include "TYEffectGenerater.h"

namespace ty {

// 一瞬で切り替えるエフェクト（TYEffectInstant）。
class TYInstantGenerater : public TYEffectGenerater {
public:
    // 原 -initWithBeforeImage:afterImage:effect:（override）
    TYInstantGenerater(Ptr<Image> beforeImage, Ptr<Image> afterImage,
                       TYEffectDefinitionValue* effect);
    ~TYInstantGenerater() override = default;

    std::string className() const override { return "TYInstantGenerater"; }

    // private method
    void drawEffect() override;  // override
};

}  // namespace ty

#endif  // TY_TYINSTANTGENERATER_H
