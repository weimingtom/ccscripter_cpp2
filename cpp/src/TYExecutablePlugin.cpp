// =============================================================================
//  ty/TYExecutablePlugin.cpp
//  移植元：source/TYExecutablePlugin.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  原実装は「プロトコル宣言のみ」で、実体は .bundle（別プロセス）側にあった。
//  移植後は動的ロードを行わない静的プラグイン方式のため、ここに
//  「プラグイン名 → ファクトリ」のレジストリ（TYPluginRegistry）を実装する。
//  プロトコル（TYExecutablePlugin / TYPlugin）自体はヘッダの宣言どおりで、
//  実装を持たない（純粋仮想）。
// =============================================================================
/*
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
// -----------------------------------------------------------------------------
//  移植メモ
//
//  * 原 TYResourceServer -executeBundle: は NSBundle をロードして
//    -[bundle principalClass] を alloc/init していた。移植後は
//    TYResourceServer::executeBundle() がこのレジストリからファクトリを引き、
//    プロセス内で execPlugin(proxy, argment) を呼ぶ。
//  * ファクトリは呼ばれるたびに新しいインスタンスを作る（原実装の
//    「バンドルごとに 1 インスタンスをキャッシュ」は TYResourceServer 側の
//    executableBundles が担う）。
//  * 登録名の大文字小文字は区別する（TYResourceServer 側が寛容に照合する）。
// -----------------------------------------------------------------------------
#include "TYExecutablePlugin.h"

#include <algorithm>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ty {

// 原: 静的プラグイン機構の唯一のレジストリ（プロセス内で 1 個）。
TYPluginRegistry& TYPluginRegistry::shared() {
    static TYPluginRegistry instance;
    return instance;
}

// 原: なし（移植後の追加 API）。同名の登録は上書きする。
void TYPluginRegistry::registerPlugin(const std::string& name, TYPluginFactory factory) {
    if (name.empty()) {
        return;
    }
    if (!factory) {
        factories_.erase(name);
        return;
    }
    factories_[name] = std::move(factory);
}

// 原: なし（移植後の追加 API）。
void TYPluginRegistry::unregisterPlugin(const std::string& name) {
    factories_.erase(name);
}

// 原: なし（移植後の追加 API）。
bool TYPluginRegistry::hasPlugin(const std::string& name) const {
    return factories_.find(name) != factories_.end();
}

// 原: なし（移植後の追加 API）。
// 見つからない場合は空ポインタ（原 nil）。ファクトリが空を返した場合も空。
Ptr<TYPlugin> TYPluginRegistry::pluginWithName(const std::string& name) const {
    const auto it = factories_.find(name);
    if (it == factories_.end() || !it->second) {
        return Ptr<TYPlugin>();
    }
    return it->second();
}

// 原: なし（移植後の追加 API）。名前順に並べて返す（表示・照合の再現性のため）。
std::vector<std::string> TYPluginRegistry::pluginNames() const {
    std::vector<std::string> names;
    names.reserve(factories_.size());
    for (const auto& entry : factories_) {
        names.push_back(entry.first);
    }
    std::sort(names.begin(), names.end());
    return names;
}

// 原: なし（移植後の追加 API）。
void TYPluginRegistry::removeAllPlugins() { factories_.clear(); }

}  // namespace ty
