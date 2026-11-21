// =============================================================================
//  ty/TYLookbackLayer.h
//  移植元：source/TYLookbackLayer.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYLOOKBACKLAYER_H
#define TY_TYLOOKBACKLAYER_H

#include "Foundation.h"
#include "TYNovelLayer.h"

namespace ty {

// 回想（lookback）1 ページ分のレイヤー。
class TYLookbackLayer : public TYNovelLayer {
public:
    // 原 -initWithStrings:voices:
    TYLookbackLayer(const Array& aArray, const Array& vArray);
    ~TYLookbackLayer() override = default;

    std::string className() const override { return "TYLookbackLayer"; }

    void setAttribute(const Dictionary& aDict);

protected:
    bool attributed = false;
};

}  // namespace ty

#endif  // TY_TYLOOKBACKLAYER_H
