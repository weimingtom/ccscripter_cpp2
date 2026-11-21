// =============================================================================
//  ty/platform/headless/Dialog.cpp
//  NSOpenPanel / NSSavePanel / NSRunAlertPanel 系の無頭実装。
//
//  元実装ではファイル選択・警告パネルを AppKit のモーダルループで表示していた
//  （source/TYMainController.m:
//       NSOpenPanel *op = [ NSOpenPanel openPanel ];
//       NSRunAlertPanel(title, msg, @"OK", nil, nil);
//   など）。無頭バックエンドにはユーザー操作が無いため、応答は
//  「自動応答（setAutoResponse / setAutoAlertResponse）」で固定する。
//  さらに自動テスト用に、環境変数 TY_FILEPANEL_AUTO_PATH が設定されていれば
//  FilePanel::runModal() を OK 応答として扱う（後述）。
//
//  Original: Copyright (c) 2001-2003 toveta. All rights reserved.
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the BSD-style license conditions of
//  the original CCScripter / Tukuyomi distribution are met.
// =============================================================================
#include "platform/Dialog.h"

#include <cstdlib>
#include <string>

#include "foundation/Log.h"

namespace ty {

namespace {

// 無頭バックエンドにはモーダルループが無いので、アラートの応答と
// 「最後に設定されたモーダルコード」をファイル内 static に保持する。
// グローバル変数を外部へ漏らさないよう、無名名前空間に閉じ込める。

// 原 NSRunAlertPanel の戻り値（既定は NSAlertDefaultReturn）。
int& autoAlertResponseStorage() {
    static int response = NSAlertDefaultReturn;
    return response;
}

// 原 -stopModalWithCode: で設定される最後のモーダルコード。
int& lastModalCodeStorage() {
    static int code = NSOKButton;
    return code;
}

// 自動テスト用の環境変数名。
// TY_FILEPANEL_AUTO_PATH が空でない文字列なら、FilePanel::runModal() は
// そのパスを選択したものとして NSOKButton を返す。
// （setAutoResponse(true, path) とは異なり、プロセスを再起動せずに
//   テストランナーから応答を差し替えられるようにするためのもの）
constexpr const char kFilePanelAutoPathEnv[] = "TY_FILEPANEL_AUTO_PATH";

// アラートの内容をログに書く（無頭では表示できないため、これが唯一の観測手段）。
// ボタン構成はデバッグレベルで併記する。
void logAlert(const char* kind, const std::string& title, const std::string& message,
              LogLevel level, const std::string& defaultButton,
              const std::string& alternateButton, const std::string& otherButton) {
    ty::log(std::string(kind) + ": " + title + " - " + message, level);

    if (!defaultButton.empty() || !alternateButton.empty() || !otherButton.empty()) {
        ty::log(std::string(kind) + " buttons: [" + defaultButton + "][" + alternateButton +
                    "][" + otherButton + "]",
                LogLevel::Debug);
    }
}

}  // namespace

// -----------------------------------------------------------------------------
// FilePanel（原 NSOpenPanel / NSSavePanel）
// -----------------------------------------------------------------------------

// 原 -runModal。
//  * 自動応答が設定されている場合：その内容を返す（パスが空ならキャンセル）。
//  * 自動応答が無く、環境変数 TY_FILEPANEL_AUTO_PATH が設定されている場合：
//    そのパスを選択した OK 応答を返す（自動テスト用）。
//  * どちらも無い場合：無頭ではユーザーが操作できないのでキャンセル扱い。
int FilePanel::runModal() {
    filenames_.clear();

    // パネルのタイトルはデバッグレベルで記録する（無頭では画面が無いため）。
    ty::log("FilePanel: " + title_, LogLevel::Debug);

    if (autoResponseSet_) {
        if (!autoResponseOk_ || autoResponsePath_.empty()) {
            lastModalCodeStorage() = NSCancelButton;
            return NSCancelButton;
        }
        filenames_.push_back(autoResponsePath_);
        lastModalCodeStorage() = NSOKButton;
        return NSOKButton;
    }

    // 環境変数による自動応答（自動テスト用）
    if (const char* envPath = std::getenv(kFilePanelAutoPathEnv)) {
        if (envPath[0] != '\0') {
            filenames_.push_back(envPath);
            lastModalCodeStorage() = NSOKButton;
            return NSOKButton;
        }
    }

    // 無頭バックエンド：ユーザー操作が無い → キャンセル
    lastModalCodeStorage() = NSCancelButton;
    return NSCancelButton;
}

// 原 -filename。選択された最初のファイル（未選択なら空文字列）。
std::string FilePanel::filename() const {
    if (filenames_.empty()) {
        return std::string();
    }
    return filenames_.front();
}

// テスト／無頭用：応答を固定する。
// ok が false の場合、パスが指定されていてもキャンセルとして扱う。
void FilePanel::setAutoResponse(bool ok, const std::string& path) {
    autoResponseSet_ = true;
    autoResponseOk_ = ok;
    autoResponsePath_ = path;
}

// -----------------------------------------------------------------------------
// NSRunAlertPanel 系
// -----------------------------------------------------------------------------

// 原 NSRunAlertPanel
int runAlertPanel(const std::string& title, const std::string& message,
                  const std::string& defaultButton, const std::string& alternateButton,
                  const std::string& otherButton) {
    logAlert("runAlertPanel", title, message, LogLevel::Info, defaultButton, alternateButton,
             otherButton);
    return autoAlertResponseStorage();
}

// 原 NSRunInformationalAlertPanel
int runInformationalAlertPanel(const std::string& title, const std::string& message,
                               const std::string& defaultButton, const std::string& alternateButton,
                               const std::string& otherButton) {
    logAlert("runInformationalAlertPanel", title, message, LogLevel::Info, defaultButton,
             alternateButton, otherButton);
    return autoAlertResponseStorage();
}

// 原 NSRunCriticalAlertPanel
// 重大な警告なので Warning レベルで記録する。
int runCriticalAlertPanel(const std::string& title, const std::string& message,
                          const std::string& defaultButton, const std::string& alternateButton,
                          const std::string& otherButton) {
    logAlert("runCriticalAlertPanel", title, message, LogLevel::Warning, defaultButton,
             alternateButton, otherButton);
    return autoAlertResponseStorage();
}

// テスト／無頭用：アラートの応答を固定する。
void setAutoAlertResponse(int response) {
    autoAlertResponseStorage() = response;
}

// 応答の固定を解除する（既定の NSAlertDefaultReturn に戻す）。
void clearAutoAlertResponses() {
    autoAlertResponseStorage() = NSAlertDefaultReturn;
}

// 原 -stopModalWithCode:（NSApp のモーダル関連）。
// 無頭ではモーダルループが無いため何も起きないが、コードだけは保持する。
void stopModalWithCode(int code) {
    lastModalCodeStorage() = code;
    ty::log("stopModalWithCode: " + std::to_string(code), LogLevel::Debug);
}

// 原 -abortModal。無頭ではキャンセルコードを記録するだけ。
void abortModal() {
    lastModalCodeStorage() = NSCancelButton;
    ty::log("abortModal (headless: no modal loop)", LogLevel::Debug);
}

}  // namespace ty
