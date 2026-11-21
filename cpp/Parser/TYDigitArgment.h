// =============================================================================
//  ty/TYDigitArgment.h
//  移植元：source/Parser/TYDigitArgment.h
//  原実装は NSNumber のカテゴリ（+argmentWithInt:）だったが、
//  移植後は TYArgment 派生のクラスとして実装する。
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYDIGITARGMENT_H
#define TY_TYDIGITARGMENT_H

#include "TYArgment.h"

namespace ty {

// 数値即値のクラス。
class TYDigitArgment : public TYArgment {
public:
    explicit TYDigitArgment(int value);

    // 原 +[NSNumber(TYDigitArgment) argmentWithInt:]
    static ArgmentPtr argmentWithInt(int value);

    std::string className() const override { return "TYDigitArgment"; }

    Value varID() const override;
    TYVarType varType() const override;
    TYArgType argType() const override;
    Value intNumber() const override;
    std::string stringObj() const override;
    std::string rawString() const override;

private:
    int value_ = 0;
};

}  // namespace ty

#endif  // TY_TYDIGITARGMENT_H
