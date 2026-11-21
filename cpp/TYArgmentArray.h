// =============================================================================
//  ty/TYArgmentArray.h
//  移植元：source/TYArgmentArray.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYARGMENTARRAY_H
#define TY_TYARGMENTARRAY_H

#include <string>

#include "Foundation.h"
#include "TYArgment.h"

namespace ty {

enum TYParseMode {
    TYParseModeNormal = 0,
    TYParseModeCondition,
    TYParseModeLoop,
};

// スクリプト 1 行を解析し、引数リストを生成するクラス。
class TYArgmentArray : public Object {
public:
    TYArgmentArray(const char* aCStr, const char* cmdCStr);

    // 原 +arrayWithCString:command:
    static Ptr<TYArgmentArray> arrayWithCString(const char* aCStr, const char* cmdCStr);

    std::string className() const override { return "TYArgmentArray"; }

    // パースモードは外から指定する
    void setParseMode(TYParseMode mode) { parseMode_ = mode; }

    // private: 実際の解析
    void parse();

    // 解析結果（移植後の追加 API。原コードでは内部配列を直接参照していた）
    const Argments& argments() const { return parsedArgments_; }
    Argments& mutableArgments() { return parsedArgments_; }
    bool isParsed() const { return isParsed_; }

private:
    Argments parsedArgments_;
    bool isParsed_ = false;
    TYParseMode parseMode_ = TYParseModeNormal;
    Data sourceData_;
};

}  // namespace ty

#endif  // TY_TYARGMENTARRAY_H
