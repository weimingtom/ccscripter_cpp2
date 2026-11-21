// =============================================================================
//  ty/TYVerticalScrollGenerater.h
//  移植元：source/TYVerticalScrollGenerater.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYVERTICALSCROLLGENERATER_H
#define TY_TYVERTICALSCROLLGENERATER_H

#include "Foundation.h"
#include "TYEffectGenerater.h"

namespace ty {

// 垂直スクロール（上方向／下方向）。
class TYVerticalScrollGenerater : public TYEffectGenerater {
public:
    // 原 -initWithBeforeImage:afterImage:effect:reverse:（override）
    //   "Up To Scrool" is NO ,"Down To" is YES
    TYVerticalScrollGenerater(Ptr<Image> beforeImage, Ptr<Image> afterImage,
                              TYEffectDefinitionValue* effect, bool aBool);
    ~TYVerticalScrollGenerater() override = default;

    std::string className() const override { return "TYVerticalScrollGenerater"; }

    // private method
    void drawEffect() override;

protected:
    Ptr<Image> unionImage;
    bool reverse = false;
    Date startDate;
    double phaseInterval = 0.0;
    int time = 0;
};

}  // namespace ty

#endif  // TY_TYVERTICALSCROLLGENERATER_H
