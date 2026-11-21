// =============================================================================
//  ty/foundation/Log.cpp
//  原ファイル：source/StopNSLog.h / NSLog / NSLog2 / NSLog3 相当の置き換え。
//
//  原コードは NSLog（Objective-C の可変長ログ）を各所で使っていた。
//  移植後は ty::log / ty::logf に集約し、
//    [ccscripter] メッセージ
//  の形で標準エラー出力へ書く。Warning / Error はレベル名を前置する
//  （[ccscripter][warn] / [ccscripter][error]）。
//
//  ・スレッド安全（std::mutex で直列化）
//  ・既定経路は割り当てを行わない（stderr へ直接 fwrite する）
//  ・ホストアプリやテストは setLogSink で出力先を差し替えられる
// =============================================================================
#include "foundation/Log.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <utility>

namespace ty {
namespace {

// ログ出力全体を直列化するミューテックス。
// 既定経路ではこのロックを保持したまま stderr へ書くため、
// 複数スレッドの出力が混ざらない。
std::mutex& logMutex() {
    static std::mutex instance;
    return instance;
}

// 差し替え可能な出力先。空（既定）のときは stderr へ書く。
std::function<void(LogLevel, const std::string&)>& logSink() {
    static std::function<void(LogLevel, const std::string&)> sink;
    return sink;
}

// 出力の有効/無効。既定は有効。
bool& logEnabledFlag() {
    static bool enabled = true;
    return enabled;
}

// 出力する最小レベル。既定は Info（＝Debug は出さない）。
// スクリプト 1 行ごとのコマンド名など、移植元の NSLog2 相当の
// デバッグ出力でログが埋もれるのを防ぐ。
LogLevel& minimumLevel() {
    static LogLevel level = LogLevel::Info;
    return level;
}

// レベルの前置子。Info / Debug は素の "[ccscripter]"、
// Warning / Error はレベル名を付ける。
const char* levelPrefix(LogLevel level) {
    switch (level) {
        case LogLevel::Debug:
            return "[ccscripter]";
        case LogLevel::Info:
            return "[ccscripter]";
        case LogLevel::Warning:
            return "[ccscripter][warn]";
        case LogLevel::Error:
            return "[ccscripter][error]";
    }
    return "[ccscripter]";
}

// 既定の出力先（stderr）。呼び出し側が logMutex() を保持している前提。
// 割り当てを避けるため std::string の連結や std::fprintf の書式解析は行わない。
void writeToStderr(LogLevel level, const std::string& message) {
    const char* prefix = levelPrefix(level);
    std::fwrite(prefix, 1, std::strlen(prefix), stderr);
    std::fputc(' ', stderr);
    if (!message.empty()) {
        std::fwrite(message.data(), 1, message.size(), stderr);
    }
    std::fputc('\n', stderr);
    std::fflush(stderr);
}

}  // namespace

void log(const std::string& message, LogLevel level) {
    std::function<void(LogLevel, const std::string&)> sink;
    {
        std::lock_guard<std::mutex> lock(logMutex());
        if (!logEnabledFlag()) {
            return;
        }
        // 最小レベル未満は捨てる（既定では Debug を出さない）
        if (static_cast<int>(level) < static_cast<int>(minimumLevel())) {
            return;
        }
        if (!logSink()) {
            // 既定経路：ロックを保持したまま直接書く（割り当てなし）
            writeToStderr(level, message);
            return;
        }
        // シンク呼び出し中にロックを保持しない（シンクが log を呼んでも
        // デッドロックしない）ため、ここで複製して抜ける。
        sink = logSink();
    }
    try {
        sink(level, message);
    } catch (...) {
        // シンク内の例外はログ機構へ波及させない
    }
}

namespace {

// printf 書式で整形してから log() へ渡す内部ヘルパ（va_list 版）。
void logfV(const char* format, std::va_list args) {
    if (!format) {
        return;
    }

    // まずはスタックバッファで整形する（通常のログはここで収まる）。
    char stackBuffer[1024];
    std::va_list probe;
    va_copy(probe, args);
    const int needed = std::vsnprintf(stackBuffer, sizeof(stackBuffer), format, args);
    if (needed < 0) {
        va_end(probe);
        log(format, LogLevel::Info);
        return;
    }
    if (static_cast<std::size_t>(needed) < sizeof(stackBuffer)) {
        va_end(probe);
        log(std::string(stackBuffer, static_cast<std::size_t>(needed)), LogLevel::Info);
        return;
    }

    // 収まらなかった場合のみヒープへ（+1 は終端 NUL の分）。
    std::string heap(static_cast<std::size_t>(needed) + 1, '\0');
    std::vsnprintf(&heap[0], heap.size(), format, probe);
    va_end(probe);
    heap.resize(static_cast<std::size_t>(needed));
    log(heap, LogLevel::Info);
}

}  // namespace

void logf(const char* format, ...) {
    if (!format) {
        return;
    }
    std::va_list args;
    va_start(args, format);
    logfV(format, args);
    va_end(args);
}

void setLogSink(std::function<void(LogLevel, const std::string&)> sink) {
    std::lock_guard<std::mutex> lock(logMutex());
    logSink() = std::move(sink);
}

void setLogEnabled(bool enabled) {
    std::lock_guard<std::mutex> lock(logMutex());
    logEnabledFlag() = enabled;
}

bool isLogEnabled() {
    std::lock_guard<std::mutex> lock(logMutex());
    return logEnabledFlag();
}

void setMinimumLogLevel(LogLevel level) {
    std::lock_guard<std::mutex> lock(logMutex());
    minimumLevel() = level;
}

LogLevel minimumLogLevel() {
    std::lock_guard<std::mutex> lock(logMutex());
    return minimumLevel();
}

}  // namespace ty
