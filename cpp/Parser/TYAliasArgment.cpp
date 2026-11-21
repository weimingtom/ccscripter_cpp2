// =============================================================================
//  ty/TYAliasArgment.cpp
//  移植元：source/Parser/TYAliasArgment.m（NSString カテゴリ）
// =============================================================================
#include "TYAliasArgment.h"

#include "TYScriptEngine.h"
#include "foundation/Encoding.h"
#include "foundation/StringUtil.h"

namespace ty {

// 原 +[NSString(TYAliasArgment) argmentWithCString:] は
// Shift_JIS の C 文字列を小文字化して返していた。
ArgmentPtr TYAliasArgment::argmentWithCString(const char* cString) {
    const std::string text = cString ? stringWithCSJISString(cString) : std::string();
    return std::make_shared<TYAliasArgment>(lowercase(text));
}

ArgmentPtr TYAliasArgment::argmentWithString(const std::string& string) {
    return std::make_shared<TYAliasArgment>(string);
}

TYAliasArgment::TYAliasArgment(std::string string) : string_(std::move(string)) {}

// 原実装は TYArgment のインスタンスへ委譲していた＝例外になる。
Value TYAliasArgment::varID() const {
    raise(TYNSCRInvalidContextException, "not var");
}

TYVarType TYAliasArgment::varType() const {
    raise(TYNSCRInvalidContextException, "not var");
}

TYArgType TYAliasArgment::argType() const { return TYAliasArgType; }

// 原 -(NSNumber*)intNumber はエイリアスを数値として解決する
Value TYAliasArgment::intNumber() const {
    TYScriptEngine* engine = TYScriptEngine::sharedEngine();
    if (!engine) return Value(0);
    return engine->intNumberWithAlias(string_);
}

// 原 -(NSString*)stringObj は文字列エイリアスとして解決する。
// 解決できなければ自分自身（元の文字列）を返す。
std::string TYAliasArgment::stringObj() const {
    TYScriptEngine* engine = TYScriptEngine::sharedEngine();
    if (engine) {
        const Value result = engine->stringValueWithAlias(string_);
        if (!result.isNone()) {
            return result.stringValue();
        }
    }
    return string_;
}

std::string TYAliasArgment::rawString() const { return string_; }

}  // namespace ty
