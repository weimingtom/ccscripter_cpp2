// =============================================================================
//  ty/TYIntVarArgment.cpp
//  移植元：source/Parser/TYIntVarArgment.m
// =============================================================================
#include "TYIntVarArgment.h"

#include "TYScriptEngine.h"

namespace ty {

TYIntVarArgment::TYIntVarArgment(Value varID) : varID_(std::move(varID)) {}

// 原 +argmentWithVarID:
ArgmentPtr TYIntVarArgment::argmentWithVarID(Value varID) {
    return std::make_shared<TYIntVarArgment>(std::move(varID));
}

Value TYIntVarArgment::varID() const { return varID_; }

TYVarType TYIntVarArgment::varType() const { return TYIntVarType; }

TYArgType TYIntVarArgment::argType() const { return TYIntVarArgType; }

// 原 -(NSNumber*)intNumber はエンジンに変数値を問い合わせる
Value TYIntVarArgment::intNumber() const {
    TYScriptEngine* engine = TYScriptEngine::sharedEngine();
    if (!engine) return Value(0);
    return engine->intNumberWithVarID(varID_);
}

}  // namespace ty
