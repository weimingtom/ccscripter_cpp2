// =============================================================================
//  ty/TYCrossFadeGenerater.h
//  移植元：source/TYCrossFadeGenerater.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYCROSSFADEGENERATER_H
#define TY_TYCROSSFADEGENERATER_H

#include "Foundation.h"
#include "TYEffectGenerater.h"

namespace ty {

// ピクセル単位のクロスフェード（TYEffectCrossFadeWithPixel / 既定のエフェクト）。
class TYCrossFadeGenerater : public TYEffectGenerater {
public:
    // 原 -initWithBeforeImage:afterImage:effect:（override）
    TYCrossFadeGenerater(Ptr<Image> beforeImage, Ptr<Image> afterImage,
                         TYEffectDefinitionValue* effect);
    ~TYCrossFadeGenerater() override = default;

    std::string className() const override { return "TYCrossFadeGenerater"; }

    // private method
    void drawEffect() override;

protected:
    Ptr<Bitmap> beforeBitmap;  // 原 NSBitmapImageRep*
    Ptr<Bitmap> afterBitmap;   // 原 NSBitmapImageRep*
    const unsigned char* nowBitmapptr = nullptr;
    Date startDate;
    double phaseInterval = 0.0;  // 原 NSTimeInterval
    int time = 0;
};

}  // namespace ty

#endif  // TY_TYCROSSFADEGENERATER_H
