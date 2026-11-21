// =============================================================================
//  ty/TYEffectPatternMap.h
//  移植元：source/TYEffectPatternMap.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYEFFECTPATTERNMAP_H
#define TY_TYEFFECTPATTERNMAP_H

#include "Foundation.h"

namespace ty {

// マスクパターン（エフェクト用）。ビットマップの各画素の R 成分だけを 1 枚に詰める。
class TYEffectPatternMap : public Object {
public:
    // 原 -initWithBitmap:
    explicit TYEffectPatternMap(Ptr<Bitmap> bitmap);
    ~TYEffectPatternMap() override = default;

    std::string className() const override { return "TYEffectPatternMap"; }

    const unsigned char* patternMapData() const;
    unsigned int pixelsWide() const { return pixelsWide_; }
    unsigned int pixelsHigh() const { return pixelsHigh_; }

protected:
    Data mapData;  // 原 NSMutableData*
    // 原 unsigned int pixelsWide,pixelsHigh;（同名 getter があるため末尾 _）
    unsigned int pixelsWide_ = 0;
    unsigned int pixelsHigh_ = 0;
};

}  // namespace ty

#endif  // TY_TYEFFECTPATTERNMAP_H
