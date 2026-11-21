// =============================================================================
//  ty/TYMosaicEffectGenerater.h
//  移植元：source/TYMosaicEffectGenerater.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYMOSAICEFFECTGENERATER_H
#define TY_TYMOSAICEFFECTGENERATER_H

#include "Foundation.h"
#include "TYEffectGenerater.h"
#include "TYEffecter.h"

namespace ty {

// モザイクアウト／モザイクイン（TYEffectMosaicOut / TYEffectMosaicIn）。
class TYMosaicEffectGenerater : public TYEffectGenerater {
public:
    // 原 -initWithBeforeImage:afterImage:effect:（override）
    TYMosaicEffectGenerater(Ptr<Image> beforeImage, Ptr<Image> afterImage,
                            TYEffectDefinitionValue* effect);
    ~TYMosaicEffectGenerater() override = default;

    std::string className() const override { return "TYMosaicEffectGenerater"; }

    // private method
    void drawEffect() override;

protected:
    bool inToward = false;
    const unsigned char* nowBitmapptr = nullptr;
    Ptr<Bitmap> sourceBitmap;  // 原 NSBitmapImageRep*
    double phaseInterval = 0.0;
    int phase = 0;
};

}  // namespace ty

#endif  // TY_TYMOSAICEFFECTGENERATER_H
