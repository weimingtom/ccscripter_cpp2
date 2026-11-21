// =============================================================================
//  ty/TYFchkStringArgment.h
//  移植元：source/Parser/TYFchkStringArgment.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYFCHKSTRINGARGMENT_H
#define TY_TYFCHKSTRINGARGMENT_H

#include "TYArgment.h"

namespace ty {

// fchk 用の文字列引数（ファイル有無で真偽の文字列を切り替える）。
// 例：(fchk "a.txt") "true" "false"
class TYFchkStringArgment : public TYArgment {
public:
    TYFchkStringArgment(ArgmentPtr fileName, ArgmentPtr trueValue, ArgmentPtr falseValue);

    // 原 +argmentWithFileName:trueValue:falseValue:
    static ArgmentPtr argmentWithFileName(ArgmentPtr fileArg, ArgmentPtr trueArg,
                                         ArgmentPtr falseArg);

    std::string className() const override { return "TYFchkStringArgment"; }

    TYArgType argType() const override;
    std::string stringObj() const override;

    ArgmentPtr fileName() const { return fileName_; }
    ArgmentPtr trueValue() const { return trueValue_; }
    ArgmentPtr falseValue() const { return falseValue_; }

private:
    ArgmentPtr fileName_;
    ArgmentPtr trueValue_;
    ArgmentPtr falseValue_;
};

}  // namespace ty

#endif  // TY_TYFCHKSTRINGARGMENT_H
