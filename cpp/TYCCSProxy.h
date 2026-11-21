// =============================================================================
//  ty/TYCCSProxy.h
//  移植元：source/TYCCSProxy.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYCCSPROXY_H
#define TY_TYCCSPROXY_H

#include <string>

#include "Foundation.h"
#include "TYCCScripterProxy.h"
#include "TYExecutablePlugin.h"

namespace ty {

/**
 *  エンジン側の TYCCScripterProxy 実装。
 *  原実装はプラグイン（別プロセス）から NSConnection 越しに呼ばれるプロキシで、
 *  ty_getret がここの returnCode / returnString を読む。
 *  移植後はプラグインをプロセス内で呼ぶため、同じオブジェクトをそのまま渡す。
 */
class TYCCSProxy : public Object, public TYCCScripterProxy {
public:
    TYCCSProxy() = default;
    ~TYCCSProxy() override = default;

    std::string className() const override { return "TYCCSProxy"; }

    // 原 +(id<TYCCScripterProxy>)proxy（唯一のインスタンス。所有はアプリ側）
    static TYCCSProxy* proxy();

    Window* mainWindow() override;
    void setRetunCode(int aInt, const std::string& aStr) override;
    int returnCode() const override;
    std::string returnString() const override;

protected:
    // 原 int returnCode; / NSString *returnString;（同名メソッドがあるため改名）
    int returnCode_ = 0;
    std::string returnString_;
};

}  // namespace ty

#endif  // TY_TYCCSPROXY_H
