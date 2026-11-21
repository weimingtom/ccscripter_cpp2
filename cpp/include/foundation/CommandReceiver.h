// =============================================================================
//  ty/foundation/CommandReceiver.h
//  原エンジンの「ty_xxx: セレクタを文字列で引いて performSelector:」する仕組みの
//  置き換え。C++ ではコマンド名→メンバ関数の表（コマンドテーブル）で実現する。
//
//  使い方：
//      class TYStageManager : public Object, public CommandReceiver {
//          TYStageManager() {
//              registerCommand("bg", [this](Array& a) { ty_bg(a); });
//          }
//      };
// =============================================================================
#ifndef TY_FOUNDATION_COMMANDRECEIVER_H
#define TY_FOUNDATION_COMMANDRECEIVER_H

#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

#include "foundation/Containers.h"
#include "foundation/Object.h"

namespace ty {

class CommandReceiver {
public:
    using CommandFunction = std::function<void(Array&)>;

    virtual ~CommandReceiver() = default;

    // 原 -respondsToSelector:（コマンド名は "ty_" を除いた小文字名）
    bool respondsToCommand(const std::string& name) const;
    // 原 -performSelector:withObject:
    bool performCommand(const std::string& name, Array& argments);

    std::vector<std::string> commandNames() const;

protected:
    void registerCommand(const std::string& name, CommandFunction function);

private:
    std::unordered_map<std::string, CommandFunction> commands_;
};

}  // namespace ty

#endif  // TY_FOUNDATION_COMMANDRECEIVER_H
