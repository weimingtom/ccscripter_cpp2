//
//  TYKeyBind.m
//  Tukuyomi
//
//  Created by toveta on Thu Feb 20 2003.
//  Copyright (c) 2003 toveta All rights reserved.
//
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

#include "TYKeyBind.h"

#include <map>
#include <string>

#include "foundation/Encoding.h"
#include "foundation/FileManager.h"
#include "foundation/Plist.h"
#include "foundation/StringUtil.h"
#include "platform/Platform.h"
#include "TYMiscUtil.h"

namespace {

// キーコード → アクション（原 keyBindDict 相当）
std::map<int, TYKeyAction>& keyBindMap() {
    static std::map<int, TYKeyAction> map;
    return map;
}

bool& loadedFlag() {
    static bool loaded = false;
    return loaded;
}

// 原実装 init()：アプリ内 keybind.plist を読み、無ければバンドル資源を使う。
void loadDefaultIfNeeded() {
    if (loadedFlag()) return;
    loadedFlag() = true;

    // 1) NScr のルートディレクトリ（ゲーム側の設定）
    const std::string rootPath =
        stringByAppendingPathComponent(getNScrRootDirectory(), KEYBIND_FILENAME);
    if (TYKeyBind::load(rootPath)) {
        return;
    }

    // 2) バンドル資源
    const std::string bundlePath = platform::pathForResource("keybind", "plist");
    if (!bundlePath.empty() && TYKeyBind::load(bundlePath)) {
        return;
    }

    // 3) 原 keybind.plist と同じ既定値
    keyBindMap()[125] = TYKeyAction::DownAction;
    keyBindMap()[126] = TYKeyAction::UpAction;
    keyBindMap()[36] = TYKeyAction::SelectAction;
    keyBindMap()[49] = TYKeyAction::SelectAction;
    keyBindMap()[51] = TYKeyAction::CancelAction;
    keyBindMap()[53] = TYKeyAction::CancelAction;
    keyBindMap()[76] = TYKeyAction::SelectAction;
}

}  // namespace

// キーコードからアクションを引く（未登録なら None）
TYKeyAction TYKeyBind::actionForKeyCode(int keyCode) {
    loadDefaultIfNeeded();
    const auto it = keyBindMap().find(keyCode);
    return it == keyBindMap().end() ? TYKeyAction::None : it->second;
}

// plist（キーコード文字列 → アクション名）を読み込む
bool TYKeyBind::load(const std::string& path) {
    const Value plist = parsePlistFile(path);
    if (!plist.isDict()) {
        return false;
    }

    const Dictionary dict = plist.dictValue();
    if (dict.count() == 0) {
        return false;
    }

    std::map<int, TYKeyAction> loaded;
    for (const auto& entry : dict) {
        const int keyCode = intValue(entry.first);
        const TYKeyAction action = actionFromName(entry.second.stringValue());
        if (action != TYKeyAction::None) {
            loaded[keyCode] = action;
        }
    }

    if (loaded.empty()) {
        return false;
    }
    keyBindMap() = loaded;
    loadedFlag() = true;
    return true;
}

bool TYKeyBind::loadDefault() {
    loadedFlag() = false;
    keyBindMap().clear();
    loadDefaultIfNeeded();
    return !keyBindMap().empty();
}

void TYKeyBind::reset() {
    loadedFlag() = false;
    keyBindMap().clear();
}

bool TYKeyBind::isLoaded() {
    return loadedFlag();
}

// plist の文字列（"select_action" 等）と列挙の相互変換
TYKeyAction TYKeyBind::actionFromName(const std::string& name) {
    // 原 plist には "cancel_action:" のようにセレクタ表記（末尾 ':'）が混在する
    std::string normalized = name;
    while (!normalized.empty() && normalized.back() == ':') {
        normalized.pop_back();
    }
    normalized = lowercase(normalized);

    if (normalized == "select_action") return TYKeyAction::SelectAction;
    if (normalized == "cancel_action") return TYKeyAction::CancelAction;
    if (normalized == "up_action") return TYKeyAction::UpAction;
    if (normalized == "down_action") return TYKeyAction::DownAction;
    return TYKeyAction::None;
}

std::string TYKeyBind::nameForAction(TYKeyAction action) {
    switch (action) {
        case TYKeyAction::SelectAction:
            return "select_action";
        case TYKeyAction::CancelAction:
            return "cancel_action";
        case TYKeyAction::UpAction:
            return "up_action";
        case TYKeyAction::DownAction:
            return "down_action";
        case TYKeyAction::None:
        default:
            return std::string();
    }
}
