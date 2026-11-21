// =============================================================================
//  ty/TYStringVarArgment.h
//  移植元：source/Parser/TYStringVarArgment.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYSTRINGVARARGMENT_H
#define TY_TYSTRINGVARARGMENT_H

#include "TYArgment.h"

namespace ty {

// 文字列変数のクラス。varID は文字列変数番号。
class TYStringVarArgment : public TYArgment {
public:
    explicit TYStringVarArgment(Value varID);

    // 原 +argmentWithVarID:
    static ArgmentPtr argmentWithVarID(Value varID);

    std::string className() const override { return "TYStringVarArgment"; }

    Value varID() const override;
    TYVarType varType() const override;
    TYArgType argType() const override;
    std::string stringObj() const override;

protected:
    Value varID_;
};

}  // namespace ty

#endif  // TY_TYSTRINGVARARGMENT_H
