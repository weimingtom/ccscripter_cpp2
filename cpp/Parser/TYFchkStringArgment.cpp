// =============================================================================
//  ty/TYFchkStringArgment.cpp
//  移植元：source/Parser/TYFchkStringArgment.m
// =============================================================================
#include "TYFchkStringArgment.h"

#include "TYScriptEngine.h"

namespace ty {

TYFchkStringArgment::TYFchkStringArgment(ArgmentPtr fileName, ArgmentPtr trueValue,
                                         ArgmentPtr falseValue)
    : fileName_(std::move(fileName)), trueValue_(std::move(trueValue)), falseValue_(std::move(falseValue)) {}

// 原 +argmentWithFileName:trueValue:falseValue:
ArgmentPtr TYFchkStringArgment::argmentWithFileName(ArgmentPtr fileArg, ArgmentPtr trueArg,
                                                   ArgmentPtr falseArg) {
    return std::make_shared<TYFchkStringArgment>(std::move(fileArg), std::move(trueArg),
                                                 std::move(falseArg));
}

TYArgType TYFchkStringArgment::argType() const { return TYFchkArgType; }

// 原 -(NSString*)stringObj は fchk の結果で真偽どちらかの文字列を返す
std::string TYFchkStringArgment::stringObj() const {
    TYScriptEngine* engine = TYScriptEngine::sharedEngine();
    const std::string file = fileName_ ? fileName_->stringObj() : std::string();
    const bool exists = engine ? engine->judgefchk(file) : false;
    if (exists) {
        return trueValue_ ? trueValue_->stringObj() : std::string();
    }
    return falseValue_ ? falseValue_->stringObj() : std::string();
}

}  // namespace ty
