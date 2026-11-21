// =============================================================================
//  ty/TYIntVarArgment.h
//  移植元：source/Parser/TYIntVarArgment.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYINTVARARGMENT_H
#define TY_TYINTVARARGMENT_H

#include "TYArgment.h"

namespace ty {

// 数値変数のクラス。varID は数値変数番号（Value の整数）。
class TYIntVarArgment : public TYArgment {
public:
    explicit TYIntVarArgment(Value varID);

    // 原 +argmentWithVarID:
    static ArgmentPtr argmentWithVarID(Value varID);

    std::string className() const override { return "TYIntVarArgment"; }

    Value varID() const override;
    TYVarType varType() const override;
    TYArgType argType() const override;
    Value intNumber() const override;

protected:
    Value varID_;
};

}  // namespace ty

#endif  // TY_TYINTVARARGMENT_H
