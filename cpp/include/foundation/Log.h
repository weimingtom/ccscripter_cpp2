// =============================================================================
//  ty/foundation/Log.h
//  NSLog / NSLog2 相当のログ出力。無頭（headless）実行でも観測できるよう
//  標準エラー出力と任意のログシンクに書き出す。
// =============================================================================
#ifndef TY_FOUNDATION_LOG_H
#define TY_FOUNDATION_LOG_H

#include <functional>
#include <string>

namespace ty {

// ログレベル（原コードには無いが、移植後の切り分け用に用意）
enum class LogLevel { Debug, Info, Warning, Error };

// メッセージを出力する。既定では stderr に "[ccscripter] ..." の形で書く。
void log(const std::string& message, LogLevel level = LogLevel::Info);
void logf(const char* format, ...);

// ログ出力先の差し替え（テスト・ホストアプリ用）。空にすると既定動作へ戻る。
void setLogSink(std::function<void(LogLevel, const std::string&)> sink);

// 出力の有効/無効（既定は有効）
void setLogEnabled(bool enabled);
bool isLogEnabled();

// 出力する最小レベル（既定は Info。Debug は --verbose 時などに下げる）
void setMinimumLogLevel(LogLevel level);
LogLevel minimumLogLevel();

}  // namespace ty

#endif  // TY_FOUNDATION_LOG_H
