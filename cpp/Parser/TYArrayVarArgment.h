// =============================================================================
//  ty/TYArrayVarArgment.h
//  移植元：source/Parser/TYArrayVarArgment.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYARRAYVARARGMENT_H
#define TY_TYARRAYVARARGMENT_H

#include "TYIntVarArgment.h"

namespace ty {

// 配列変数の要素を指す引数（?123[1][2] 形式）。
class TYArrayVarArgment : public TYIntVarArgment {
public:
    TYArrayVarArgment(Value varID, Array arrayIndex);

    // 原 +argmentWithVarID:arrayIndex:
    static ArgmentPtr argmentWithVarID(Value varID, Array arrayIndex);

    std::string className() const override { return "TYArrayVarArgment"; }

    TYVarType varType() const override;

    const Array& arrayIndex() const { return arrayIndex_; }

protected:
    Array arrayIndex_;
};

}  // namespace ty

#endif  // TY_TYARRAYVARARGMENT_H
