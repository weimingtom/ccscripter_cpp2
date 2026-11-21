// =============================================================================
//  ty/TYNew_QuakeEffectGenerater.h
//  移植元：source/TYNew_QuakeEffectGenerater.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYNEW_QUAKEEFFECTGENERATER_H
#define TY_TYNEW_QUAKEEFFECTGENERATER_H

#include "Foundation.h"
#include "TYEffectGenerater.h"

namespace ty {

// 振幅の係数（原 #define QUEAKE_POWER 8）
inline constexpr int QUEAKE_POWER = 8;

// quake命令のエフェクト
class TYNew_QuakeEffectGenerater : public TYEffectGenerater {
public:
    // 原 -initWithImage:amplitude:time:
    TYNew_QuakeEffectGenerater(Ptr<Image> aImage, int aInt, int t);
    ~TYNew_QuakeEffectGenerater() override = default;

    std::string className() const override { return "TYNew_QuakeEffectGenerater"; }

    // 原 .h には宣言が無いが .m で override しているため宣言する
    void drawEffect() override;

protected:
    Ptr<Image> unionImage;
    int amplitude = 0;
    int time = 0;
    Date startDate;
};

}  // namespace ty

#endif  // TY_TYNEW_QUAKEEFFECTGENERATER_H
