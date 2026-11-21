// =============================================================================
//  ty/TYQuakeEffectGenerater.h
//  移植元：source/TYQuakeEffectGenerater.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYQUAKEEFFECTGENERATER_H
#define TY_TYQUAKEEFFECTGENERATER_H

#include "Foundation.h"
#include "TYEffectGenerater.h"

namespace ty {

enum TYQuakeType {
    TYQuakeTypeHorizontal,
    TYQuakeTypeVertical,
};

// quake 効果（旧実装）。
class TYQuakeEffectGenerater : public TYEffectGenerater {
public:
    // 原 -initWithImage:quakeType:times:time:
    TYQuakeEffectGenerater(Ptr<Image> image, int type, int times, int second);
    ~TYQuakeEffectGenerater() override = default;

    std::string className() const override { return "TYQuakeEffectGenerater"; }

    // 原 .h には宣言が無いが .m で override しているため宣言する
    void drawEffect() override;

protected:
    Ptr<Image> unionImage;
    int quakeType = TYQuakeTypeHorizontal;  // 原 TYQuakeType
    int quakeTimes = 0;
    int quakeSecond = 0;
    bool horizontal = false;
    Date startDate;
    int timeOfShake = 0;  // 振動一回（上下にゆれて戻る）あたりにかける時間
    int timeOfQuarter = 0;
};

// 原 @interface TYEffectGenerater (TYQuakeExtension) -(void)quakeFinished;
//   C++ にはカテゴリが無いため、TYEffectGenerater 本体に
//   void quakeFinished(); として宣言済み（ty/TYEffectGenerater.h 参照）。

}  // namespace ty

#endif  // TY_TYQUAKEEFFECTGENERATER_H
