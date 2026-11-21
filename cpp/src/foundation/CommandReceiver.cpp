// =============================================================================
//  ty/foundation/CommandReceiver.cpp
//  原ファイル：source/TYScriptEngine.m の eval: 周辺（コマンド分岐）の置き換え。
//
//  原実装は
//    cmdSEL = NSSelectorFromString([[NSString stringWithFormat:@"ty_%@:", cmd]
//                                      lowercaseString]);
//    if ([self respondsToSelector:cmdSEL]) { [self performSelector:cmdSEL withObject:args]; }
//    else if ([stageManager respondsToSelector:cmdSEL]) { ... }
//    else if ([controller respondsToSelector:cmdSEL]) { ... }
//  という「文字列セレクタの動的検索」だった。C++ では文字列→メンバ関数の表で
//  同じことを行う。命令名は原実装と同じく大小文字を区別しないので、
//  登録・照会の両方で小文字へ正規化して保持する。
//
//  分派の優先順（自身 → stageManager → controller）は呼び出し側
//  （TYScriptEngine::eval）が保つ。本クラスは 1 つの受信者分の表だけを持つ。
// =============================================================================
#include "foundation/CommandReceiver.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace ty {
namespace {

// コマンド名の正規化。原 NScript は命令名の大小文字を区別しないため、
// ロケール非依存で ASCII のみ小文字化する（UTF-8 のバイト列はそのまま）。
std::string normalizeCommandName(const std::string& name) {
    std::string result = name;
    for (char& ch : result) {
        const unsigned char uc = static_cast<unsigned char>(ch);
        if (uc >= 'A' && uc <= 'Z') {
            ch = static_cast<char>(uc - 'A' + 'a');
        }
    }
    return result;
}

}  // namespace

void CommandReceiver::registerCommand(const std::string& name, CommandFunction function) {
    // 同じ名前を二度登録した場合は後勝ち（原実装のメソッド上書きに相当）
    commands_[normalizeCommandName(name)] = std::move(function);
}

bool CommandReceiver::respondsToCommand(const std::string& name) const {
    const auto it = commands_.find(normalizeCommandName(name));
    return it != commands_.end() && static_cast<bool>(it->second);
}

bool CommandReceiver::performCommand(const std::string& name, Array& argments) {
    const auto it = commands_.find(normalizeCommandName(name));
    if (it == commands_.end() || !it->second) {
        // 未定義命令。原実装は "Undefined script" を記録して NO を返していた。
        return false;
    }
    // 例外はそのまま呼び出し側（スクリプトエンジン）へ伝播させる。
    // スクリプト由来のエラーは ty::Exception として上位で処理される。
    it->second(argments);
    return true;
}

std::vector<std::string> CommandReceiver::commandNames() const {
    std::vector<std::string> names;
    names.reserve(commands_.size());
    for (const auto& kv : commands_) {
        if (kv.second) {
            names.push_back(kv.first);
        }
    }
    // 表は順序を持たないため、決定的な結果になるよう辞書順に並べる。
    std::sort(names.begin(), names.end());
    return names;
}

}  // namespace ty
