// =============================================================================
//  ty/TYLoopValue.cpp
//  移植元：source/TYLoopValue.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  原実装は TYLoopStruct を NSValue に包み、-forwardInvocation: で
//  NSValue へ転送していた（実質「構造体の入れ物」）。移植後は構造体を
//  そのままメンバに持ち、Coder で 5 つの値として保存する。
//    point.line / point.column / varNo / limit / step
// =============================================================================
#include "TYLoopValue.h"

#include <utility>

namespace ty {

TYLoopValue::TYLoopValue(const TYLoopStruct& loop) : loop_(loop) {
    // 原 -initWithStruct: は loop.varNo を retain していた（移植後は Value のコピー）
}

// 原 +[TYLoopValue loopValueWithStruct:]
Ptr<TYLoopValue> TYLoopValue::loopValueWithStruct(const TYLoopStruct& loop) {
    return make<TYLoopValue>(loop);
}

// -----------------------------------------------------------------------------
// NSCoding（移植後は Coder）
//  原実装は NSValue でラップした構造体 1 個をアーカイブしていた。
//  移植後は DictionaryCoder / NSArchiver 相当の位置ベース API で
//  「line, column, varNo, limit, step」の 5 要素を順に格納する。
// -----------------------------------------------------------------------------
void TYLoopValue::encodeWithCoder(Coder& coder) const {
    coder.encodeObject(Value(static_cast<long long>(loop_.point.line)));
    coder.encodeObject(Value(static_cast<long long>(loop_.point.column)));
    coder.encodeObject(loop_.varNo);
    coder.encodeInt(loop_.limit);
    coder.encodeInt(loop_.step);
}

bool TYLoopValue::decodeWithCoder(Coder& coder) {
    loop_.point.line = static_cast<unsigned int>(coder.decodeObject().longLongValue());
    loop_.point.column = static_cast<unsigned int>(coder.decodeObject().longLongValue());
    loop_.varNo = coder.decodeObject();
    loop_.limit = coder.decodeInt();
    loop_.step = coder.decodeInt();

    return true;
}

}  // namespace ty
