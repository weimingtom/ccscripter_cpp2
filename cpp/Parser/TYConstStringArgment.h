// =============================================================================
//  ty/TYConstStringArgment.h
//  移植元：source/Parser/TYConstStringArgment.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYCONSTSTRINGARGMENT_H
#define TY_TYCONSTSTRINGARGMENT_H

#include "TYArgment.h"

namespace ty {

// 文字列即値のクラス。
class TYConstStringArgment : public TYArgment {
public:
    explicit TYConstStringArgment(std::string string);

    // 原 +argmentWithString:
    static ArgmentPtr argmentWithString(const std::string& string);

    std::string className() const override { return "TYConstStringArgment"; }

    TYArgType argType() const override;
    std::string stringObj() const override;

private:
    std::string string_;
};

}  // namespace ty

#endif  // TY_TYCONSTSTRINGARGMENT_H
