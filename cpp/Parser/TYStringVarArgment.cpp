// =============================================================================
//  ty/TYStringVarArgment.cpp
//  移植元：source/Parser/TYStringVarArgment.m
// =============================================================================
#include "TYStringVarArgment.h"

#include "TYScriptEngine.h"

namespace ty {

TYStringVarArgment::TYStringVarArgment(Value varID) : varID_(std::move(varID)) {}

// 原 +argmentWithVarID:
ArgmentPtr TYStringVarArgment::argmentWithVarID(Value varID) {
    return std::make_shared<TYStringVarArgment>(std::move(varID));
}

// 原実装は [ varID intNumber ] を返していた
Value TYStringVarArgment::varID() const { return Value(varID_.intValue()); }

TYVarType TYStringVarArgment::varType() const { return TYStringVarType; }

TYArgType TYStringVarArgment::argType() const { return TYStringVarArgType; }

// 原 -(NSString*)stringObj はエンジンに文字列変数の値を問い合わせる
std::string TYStringVarArgment::stringObj() const {
    TYScriptEngine* engine = TYScriptEngine::sharedEngine();
    if (!engine) return std::string();
    return engine->stringValueWithVarID(varID()).stringValue();
}

}  // namespace ty
