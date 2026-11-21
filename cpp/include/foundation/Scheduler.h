// =============================================================================
//  ty/foundation/Scheduler.h
//  NSTimer / -performSelector:withObject:afterDelay: / NSRunLoop / NSThread 相当。
//
//  原コードは「一定時間後に自分自身のメソッドを呼ぶ」パターンを多用する。
//  移植後は performLater(this, delay, [this]{ method(); }) と書き、
//  キャンセルは cancelPerformRequests(this) で行う。
// =============================================================================
#ifndef TY_FOUNDATION_SCHEDULER_H
#define TY_FOUNDATION_SCHEDULER_H

#include <cstdint>
#include <functional>
#include <string>

#include "foundation/Object.h"

namespace ty {

using TimerToken = std::uint64_t;

// 指定秒後に実行する。owner はキャンセル単位。戻り値は個別キャンセル用トークン。
TimerToken performLater(Object* owner, double delaySeconds, std::function<void()> action);
// 原 +cancelPreviousPerformRequestsWithTarget:
void cancelPerformRequests(Object* owner);
void cancelPerformRequest(Object* owner, TimerToken token);

// 繰り返しタイマ（原 +scheduledTimerWithTimeInterval:target:selector:...）
TimerToken scheduledTimer(double intervalSeconds, bool repeats, std::function<void()> action,
                          Object* owner = nullptr);
void invalidateTimer(TimerToken token);

// 実行待ちの有無
bool hasScheduledWork();
double timeUntilNextScheduledWork();  // 秒。無ければ -1

// 期限の来た処理を実行する（1 回分）。戻り値は実行した件数。
int runScheduledWorkOnce();

// 原 NSRunLoop：アプリケーションのイベントループから呼ばれる。
class RunLoop {
public:
    static RunLoop& main();

    // 期限の来た処理を実行し続ける。stop() で抜ける。
    void run();
    void runUntil(double maxSeconds);
    void stop();
    bool isRunning() const { return running_; }

    // 1 ステップ実行（テスト用）。deltaSeconds だけ時間を進める。
    int step(double deltaSeconds = 0.0);

private:
    bool running_ = false;
};

// 原 +detachNewThreadSelector:toTarget:withObject:（移植後はバックグラウンド実行）
void detachThread(std::function<void()> work);
void waitForDetachedThreads();

// テスト用：時間を進めずにタイマーを発火させる
void flushDueTimers();

}  // namespace ty

#endif  // TY_FOUNDATION_SCHEDULER_H
