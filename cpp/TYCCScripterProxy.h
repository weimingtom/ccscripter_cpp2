// =============================================================================
//  ty/TYCCScripterProxy.h
//  移植元：source/TYCCScripterProxy.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYCCSCRIPTERPROXY_H
#define TY_TYCCSCRIPTERPROXY_H

#include <string>

#include "Foundation.h"

namespace ty {

class Window;

/**
 *  Executableなバンドルとのメッセージをやり取りするためのプロキシ
 *  （原 @protocol TYCCScripterProxy）
 *
 *  原実装では NSConnection（プロセス間）越しにこのプロトコルのメッセージを送っていた。
 *  移植後は静的プラグイン機構（ty/TYExecutablePlugin.h のコメント参照）により
 *  プロセス内で同じメッセージをやり取りする。
 */
class TYCCScripterProxy {
public:
    virtual ~TYCCScripterProxy() = default;

    virtual Window* mainWindow() = 0;
    // 原 -setRetunCode:string:（原スペルミスをそのまま保持）
    virtual void setRetunCode(int aInt, const std::string& aStr) = 0;
    virtual int returnCode() const = 0;
    virtual std::string returnString() const = 0;
};

}  // namespace ty

#endif  // TY_TYCCSCRIPTERPROXY_H
