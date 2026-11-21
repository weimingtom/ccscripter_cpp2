// =============================================================================
//  ty/TYAliasArgment.h
//  移植元：source/Parser/TYAliasArgment.h
//  原実装は NSString のカテゴリ（+argmentWithCString:）だった。
//  エイリアス型引数は文脈によって数値にも文字列にもなる。
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYALIASARGMENT_H
#define TY_TYALIASARGMENT_H

#include "TYArgment.h"

namespace ty {

// エイリアス型引数のクラス。"そのまま" 使われる文字列もこれに含む。
class TYAliasArgment : public TYArgment {
public:
    explicit TYAliasArgment(std::string string);

    // 原 +[NSString(TYAliasArgment) argmentWithCString:]
    static ArgmentPtr argmentWithCString(const char* cString);
    static ArgmentPtr argmentWithString(const std::string& string);

    std::string className() const override { return "TYAliasArgment"; }

    Value varID() const override;
    TYVarType varType() const override;
    TYArgType argType() const override;
    Value intNumber() const override;
    std::string stringObj() const override;
    std::string rawString() const override;

    const std::string& string() const { return string_; }

private:
    std::string string_;
};

}  // namespace ty

#endif  // TY_TYALIASARGMENT_H
