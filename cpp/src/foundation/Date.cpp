// =============================================================================
//  ty/foundation/Date.cpp
//  NSDate / NSCalendarDate 相当（原ファイル：source/TYFileLog.m のタイムスタンプ、
//  source/TYMainController.m の待ち時間計測など NSDate 使用箇所）。
//
//  移植方針：
//    * Date は system_clock の time_point を値で持つ（原 NSDate の絶対時刻）。
//    * 単調増加クロック monotonicNow() は steady_clock を基準にし、テスト用の
//      仮想クロックオフセットを加算する（scheduler はこちらを使う）。
//    * 表示は strftime（原 -descriptionWithCalendarFormat: と同じ書式）。
//
//  Copyright (c) 2004-2006 toveta / CCScripter (BSD License) を引き継ぐ。
// =============================================================================
#include "foundation/Date.h"

#include <atomic>
#include <chrono>
#include <ctime>
#include <string>

namespace ty {
namespace {

// localtime に渡せる安全な範囲。distantPast()/distantFuture() は time_point の
// 最小／最大（±約 29 万年）なので、そのまま localtime に渡すと失敗する。
// 失敗したときだけこの範囲へ丸めて再試行する。
// （Windows の UCRT は 1970〜3000 年しか扱えないため下限は 0 = 1970-01-01、
//   上限は int64 ナノ秒の上限に合わせた 2262-04-11 とする）
constexpr double kFallbackMinimumSeconds = 0.0;         // 1970-01-01 00:00:00 UTC
constexpr double kFallbackMaximumSeconds = 9223372036.0;  // 2262-04-11 23:47:16 UTC

// time_point を epoch 秒（double）に変換する。整数のまま差を取ると
// distantPast()/distantFuture() で桁溢れするため、必ず double で扱う。
double secondsSinceEpoch(const Date::TimePoint& time) {
    return std::chrono::duration_cast<std::chrono::duration<double>>(
               time.time_since_epoch())
        .count();
}

// time_point が「遠い過去／遠い未来」の番兵かどうか
bool isSentinel(const Date::TimePoint& time) {
    return time == Date::TimePoint::min() || time == Date::TimePoint::max();
}

// 2 つの時刻の差（秒）。通常範囲では整数のまま差を取り、精度を落とさない。
double secondsBetween(const Date::TimePoint& later, const Date::TimePoint& earlier) {
    if (isSentinel(later) || isSentinel(earlier)) {
        return secondsSinceEpoch(later) - secondsSinceEpoch(earlier);
    }
    return std::chrono::duration_cast<std::chrono::duration<double>>(later - earlier)
        .count();
}

// 表示用に epoch 秒を安全な範囲へ丸める（NaN は過去側に倒す）。
double clampSecondsForLocalTime(double seconds) {
    if (!(seconds >= kFallbackMinimumSeconds)) return kFallbackMinimumSeconds;
    if (seconds > kFallbackMaximumSeconds) return kFallbackMaximumSeconds;
    return seconds;
}

// strftime（ローカル時刻）。失敗時は空文字列。
std::string formatLocalTime(std::time_t value, const char* format) {
    if (format == nullptr || *format == '\0') return std::string();

    std::tm brokenDown{};
#ifdef _WIN32
    if (localtime_s(&brokenDown, &value) != 0) return std::string();
#else
    if (::localtime_r(&value, &brokenDown) == nullptr) return std::string();
#endif

    // strftime は「結果が 0 バイト」と「バッファに収まらない」の両方で 0 を返す。
    // 実用上必要な長さ（書式 256 バイト相当）を確保しておく。
    char buffer[512];
    const size_t written = std::strftime(buffer, sizeof(buffer), format, &brokenDown);
    if (written == 0) return std::string();
    return std::string(buffer, written);
}

// epoch 秒を書式化する。まず実値で試し、localtime が扱えない極端な値
// （distantPast / distantFuture）のときだけ安全な範囲へ丸めて再試行する。
std::string formatUnixSeconds(double seconds, const char* format) {
    if (format == nullptr || *format == '\0') return std::string();

    const std::time_t value = static_cast<std::time_t>(seconds);
    const std::string text = formatLocalTime(value, format);
    if (!text.empty()) return text;

    const double clamped = clampSecondsForLocalTime(seconds);
    if (clamped == seconds) return std::string();  // 丸めても同じ → 本当に失敗
    return formatLocalTime(static_cast<std::time_t>(clamped), format);
}

// プロセス全体で共有する仮想クロックのオフセット（秒）。
// テストが時間を進められるようにするためのもの。scheduler もこれを見る。
std::atomic<double>& virtualClockOffset() {
    static std::atomic<double> offset{0.0};
    return offset;
}

}  // namespace

// -----------------------------------------------------------------------------
// 生成（原 +date / +dateWithTimeIntervalSinceNow: など）
// -----------------------------------------------------------------------------
Date Date::dateWithTimeIntervalSinceNow(double interval) {
    // 原 -initWithTimeIntervalSinceNow:
    const Clock::duration delta =
        std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(interval));
    return Date(Clock::now() + delta);
}

Date Date::dateWithTimeIntervalSince1970(double interval) {
    // 原 +dateWithTimeIntervalSince1970:
    const Clock::duration delta =
        std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(interval));
    return Date(TimePoint(delta));
}

// 原 -distantPast（「遠い過去」の番兵）
Date Date::distantPast() {
    return Date(TimePoint::min());
}

// 原 -distantFuture（「遠い未来」の番兵）
Date Date::distantFuture() {
    return Date(TimePoint::max());
}

// -----------------------------------------------------------------------------
// 時刻の差（原 -timeIntervalSinceNow / -timeIntervalSinceDate: /
//   -timeIntervalSince1970）
// -----------------------------------------------------------------------------
double Date::timeIntervalSinceNow() const {
    // 原 -timeIntervalSinceNow：未来なら正、過去なら負
    return secondsBetween(time_, Clock::now());
}

double Date::timeIntervalSinceDate(const Date& other) const {
    return secondsBetween(time_, other.time_);
}

double Date::timeIntervalSince1970() const {
    return secondsSinceEpoch(time_);
}

// 原 -isEqualToDate:（同時刻なら真）
bool Date::isEqualToDate(const Date& other) const {
    return time_ == other.time_;
}

// -----------------------------------------------------------------------------
// 表示（原 -descriptionWithCalendarFormat: / -description）
// -----------------------------------------------------------------------------
std::string Date::descriptionWithCalendarFormat(const std::string& format) const {
    return formatUnixSeconds(secondsSinceEpoch(time_), format.c_str());
}

std::string Date::description() const {
    // 原 -description は "1991-08-21 00:00:00 +0900" 形式（タイムゾーン付き）だったが、
    // 移植後はログの可読性を優先して "%Y-%m-%d %H:%M:%S" に統一する。
    return formatUnixSeconds(secondsSinceEpoch(time_), "%Y-%m-%d %H:%M:%S");
}

// -----------------------------------------------------------------------------
// 単調増加クロック（待ち時間・アニメーション用）
//  steady_clock の経過秒に、テスト用の仮想オフセットを加算する。
// -----------------------------------------------------------------------------
double monotonicNow() {
    const double base = std::chrono::duration_cast<std::chrono::duration<double>>(
                            std::chrono::steady_clock::now().time_since_epoch())
                            .count();
    return base + virtualClockOffset().load(std::memory_order_relaxed);
}

void advanceVirtualClock(double seconds) {
    // C++17 の std::atomic<double> には fetch_add が無いので CAS ループで加算する
    std::atomic<double>& offset = virtualClockOffset();
    double current = offset.load(std::memory_order_relaxed);
    while (!offset.compare_exchange_weak(current, current + seconds,
                                         std::memory_order_relaxed,
                                         std::memory_order_relaxed)) {
        // 失敗すると current は最新値に更新されているので、そのまま再試行する
    }
}

void resetVirtualClock() {
    virtualClockOffset().store(0.0, std::memory_order_relaxed);
}

}  // namespace ty
