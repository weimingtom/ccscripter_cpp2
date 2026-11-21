// =============================================================================
//  ty/TYArgment.cpp
//  移植元：source/Parser/TYArgment.m
// =============================================================================
#include "TYArgment.h"

#include "foundation/StringUtil.h"

namespace ty {

// 原 -(id)varID : 変数ではない引数に対して呼ばれた場合は例外
Value TYArgment::varID() const {
    raise(TYNSCRInvalidContextException, "not var");
}

// 原 -(TYVarType)varType
TYVarType TYArgment::varType() const {
    raise(TYNSCRInvalidContextException, "not var");
}

// 原 -(TYArgType)argType
TYArgType TYArgment::argType() const {
    raise(TYNotImpelementException, "not implement argType:");
}

// 原 -(NSNumber*)intNumber
Value TYArgment::intNumber() const {
    raise(TYNSCRInvalidContextException, "not int");
}

// 原 -(NSString*)stringObj
std::string TYArgment::stringObj() const {
    raise(TYNSCRInvalidContextException, "not string");
}

// 原 -(NSString*)rawString
std::string TYArgment::rawString() const {
    raise(TYNSCRInvalidContextException, "not rawString");
}

// 原 [ arg stringByLowercasing ] 相当（引数種別の判定用）
std::string TYArgment::lowercaseString() const {
    return lowercase(stringObj());
}

// 移植元：TYArgment.m の BOOL TYCompareArgment(id,id,TYOpType)
bool TYCompareArgment(const TYArgment& left, const TYArgment& right, TYOpType op) {
    ComparisonResult result = ComparisonResult::Same;

    // MEMO:引数の型チェックが必要
    // 左辺の文字列エイリアス、型の異なる比較がエラーとなる。
    switch (left.argType()) {
        case TYConstStringArgType:
        case TYStringVarArgType:
        case TYFchkArgType:
            result = compareToString(left.stringObj(), right.stringObj());
            break;
        case TYDigitArgType:
        case TYIntVarArgType:
        case TYAliasArgType:
        default:
            result = left.intNumber().compare(right.intNumber());
            break;
    }

    int flag = 0;
    if (result == ComparisonResult::Same) {
        flag = 2;
    } else if (result == ComparisonResult::Ascending) {
        flag = 1;
    } else if (result == ComparisonResult::Descending) {
        flag = 4;
    }

    return (flag & static_cast<int>(op)) ? true : false;
}

// 引数リストから TYArgment を取り出す
ArgmentPtr argmentAt(const Argments& argments, int index) {
    if (index < 0 || index >= static_cast<int>(argments.count())) return nullptr;
    const Value value = argments.objectAtIndex(static_cast<size_t>(index));
    return std::dynamic_pointer_cast<TYArgment>(value.objectPtrValue());
}

// 引数リストへ追加する
void addArgment(Argments& argments, ArgmentPtr argment) {
    argments.addObject(Value::fromOwnedObject(std::move(argment)));
}

}  // namespace ty
