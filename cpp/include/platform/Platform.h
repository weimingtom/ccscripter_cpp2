// =============================================================================
//  ty/platform/Platform.h
//  実行環境（Mac / Windows / Linux / 無頭）ごとの差異をまとめたサービス束。
//
//  既定は無頭（headless）実装。実 GUI バックエンドを載せる場合は
//  platform::services() の各関数を差し替える。
// =============================================================================
#ifndef TY_PLATFORM_PLATFORM_H
#define TY_PLATFORM_PLATFORM_H

#include <functional>
#include <string>

#include "foundation/Data.h"
#include "foundation/Image.h"
#include "foundation/Types.h"

namespace ty {

class AlertPanel;
class FilePanel;

namespace platform {

struct Services {
    // 画面サイズ（ウィンドウ配置の計算用）
    std::function<Size()> screenSize;
    // 警告音（原 NSBeep）
    std::function<void()> beep;
    // カーソル制御（原 NSCursor）
    std::function<void(bool)> setCursorHidden;
    // プロセス終了要求（原 [NSApp terminate:]）
    std::function<void()> terminate;
    // 外部プロセス／URL 起動（任意）
    std::function<void(const std::string&)> openUrl;
    // クリップボード（任意）
    std::function<void(const std::string&)> setClipboard;
};

// 現在のサービス束（未設定なら無頭実装）
Services& services();

// 無頭（headless）サービスを導入する。Application の初期化時に自動で呼ばれる。
void installHeadlessServices();

// アプリ情報
std::string applicationName();
std::string applicationVersion();
std::string platformName();          // "headless" / "macosx" / "windows" ...
bool isHeadless();

// AppKit 相当のバージョン判定（原 NSAppKitVersionNumber10_2）
double appKitVersionNumber();
bool isAppKitVersionAtLeast(double version);

// バンドル（原 NSBundle mainBundle）相当の資源探索
std::string mainBundlePath();
std::string pathForResource(const std::string& name, const std::string& extension);

// Nib ロード（原 +loadNibNamed:owner:）。無頭では false を返し、
// 呼び出し側はコードで UI モデルを構築する。
bool loadNibNamed(const std::string& name, Object* owner);

}  // namespace platform
}  // namespace ty

#endif  // TY_PLATFORM_PLATFORM_H
