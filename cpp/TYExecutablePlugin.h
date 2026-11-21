// =============================================================================
//  ty/TYExecutablePlugin.h
//  移植元：source/TYExecutablePlugin.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
// =============================================================================
// プラグイン機構の移植方針（原 NSConnection / NSBundle / 分散通知の置き換え）
//
// 原実装：
//   * TYResourceServer -executeBundle: が .bundle を NSBundle でロードし、
//     別プロセスの実行ファイルと NSConnection でメッセージをやり取りしていた。
//   * エンジン側は TYCCSProxy（プロキシ）を渡して -execPlugin:argment: を送り、
//     戻り値は -setRetunCode:string: で受け取って ty_getret でスクリプト変数へ渡す。
//   * 通知は NSDistributedNotificationCenter（プロセス間）。
//
// 移植後（静的プラグイン方式）：
//   * 動的ロードは行わない。TYPlugin を実装したクラスを起動時に
//     TYPluginRegistry::shared().registerPlugin(name, factory) で登録する
//     （原 .bundle の名前 → ファクトリ）。
//   * TYResourceServer::executeBundle(name) がレジストリから名前で引いて
//     execPlugin(proxy, argment) を呼ぶ（プロセス内呼び出し）。
//   * 戻り値の受け渡しは TYCCScripterProxy のままで互換（ty_getret は無変更）。
//   * 通知は NotificationCenter::distributedCenter()（プロセス内）に退化。
//   * 実装クラスの例：TYMarDLGPlugin（ty/TYMarDLGPlugin.h）。
// =============================================================================
#ifndef TY_TYEXECUTABLEPLUGIN_H
#define TY_TYEXECUTABLEPLUGIN_H

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include "Foundation.h"
#include "TYCCScripterProxy.h"

namespace ty {

/**
 *  Executableなバンドルが実装すべきプロトコル
 *  （原 @protocol TYExecutablePlugin）
 */
class TYExecutablePlugin {
public:
    virtual ~TYExecutablePlugin() = default;

    // 原 -execPlugin:argment:（エンジンがプラグインへ送る唯一のメッセージ）
    virtual void execPlugin(TYCCScripterProxy* ccsProxy, const std::string& aStr) = 0;
};

/**
 *  移植後のプラグインインターフェース。
 *  原プロトコルに「登録名」を足しただけ（本体は execPlugin のまま）。
 */
class TYPlugin : public TYExecutablePlugin {
public:
    // 登録名（原 .bundle の名前。TYResourceServer::executeBundle の引数と一致させる）
    virtual std::string pluginName() const = 0;
};

// プラグイン生成関数（原 [[NSBundle alloc] load] + クラス取得の置き換え）
using TYPluginFactory = std::function<Ptr<TYPlugin>()>;

// プラグイン名 → ファクトリ の静的レジストリ。
// 動的ロードは行わず、ホスト（アプリ起動時）が明示的に登録する。
class TYPluginRegistry {
public:
    static TYPluginRegistry& shared();

    void registerPlugin(const std::string& name, TYPluginFactory factory);
    void unregisterPlugin(const std::string& name);
    bool hasPlugin(const std::string& name) const;
    // 見つからなければ空ポインタ（原 nil）
    Ptr<TYPlugin> pluginWithName(const std::string& name) const;
    std::vector<std::string> pluginNames() const;
    void removeAllPlugins();

private:
    TYPluginRegistry() = default;

    std::unordered_map<std::string, TYPluginFactory> factories_;
};

}  // namespace ty

#endif  // TY_TYEXECUTABLEPLUGIN_H
