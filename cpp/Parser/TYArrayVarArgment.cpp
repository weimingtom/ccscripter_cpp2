// =============================================================================
//  ty/TYArrayVarArgment.cpp
//  移植元：source/Parser/TYArrayVarArgment.m
// =============================================================================
#include "TYArrayVarArgment.h"

namespace ty {

namespace {

// 原実装と同じく、変数番号を先頭に置いた添字配列を作る。
// 原: varID = [ [ NSMutableArray arrayWithCapacity:... ] retain ];
//     [ varID addObject:[ aObj intNumber ] ]; 以降に添字を追加。
Value buildArrayVarID(const Value& varID, const Array& arrayIndex) {
    Array combined;
    combined.addObject(Value(varID.intValue()));
    for (const Value& index : arrayIndex) {
        combined.addObject(Value(index.intValue()));
    }
    return Value(combined);
}

}  // namespace

// 原 -initWithVarID:arrayIndex:
TYArrayVarArgment::TYArrayVarArgment(Value varID, Array arrayIndex)
    : TYIntVarArgment(buildArrayVarID(varID, arrayIndex)), arrayIndex_(std::move(arrayIndex)) {}

// 原 +argmentWithVarID:arrayIndex:
ArgmentPtr TYArrayVarArgment::argmentWithVarID(Value varID, Array arrayIndex) {
    return std::make_shared<TYArrayVarArgment>(std::move(varID), std::move(arrayIndex));
}

TYVarType TYArrayVarArgment::varType() const { return TYArrayVarType; }

}  // namespace ty
