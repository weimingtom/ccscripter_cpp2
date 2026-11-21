// =============================================================================
//  ty/TYDigitArgment.cpp
//  移植元：source/Parser/TYDigitArgment.m（NSNumber カテゴリ）
// =============================================================================
#include "TYDigitArgment.h"

namespace ty {

TYDigitArgment::TYDigitArgment(int value) : value_(value) {}

// 原 +[NSNumber(TYDigitArgment) argmentWithInt:]
ArgmentPtr TYDigitArgment::argmentWithInt(int value) {
    return std::make_shared<TYDigitArgment>(value);
}

// 原実装は TYArgment のインスタンスへ委譲していた＝例外になる。
Value TYDigitArgment::varID() const {
    raise(TYNSCRInvalidContextException, "not var");
}

TYVarType TYDigitArgment::varType() const {
    raise(TYNSCRInvalidContextException, "not var");
}

TYArgType TYDigitArgment::argType() const { return TYDigitArgType; }

Value TYDigitArgment::intNumber() const { return Value(value_); }

std::string TYDigitArgment::stringObj() const {
    raise(TYNSCRInvalidContextException, "not string");
}

// 原 -(NSString*)rawString は [ self stringValue ]（数値の文字列化）
std::string TYDigitArgment::rawString() const { return std::to_string(value_); }

}  // namespace ty
