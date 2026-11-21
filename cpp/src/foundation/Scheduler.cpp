// =============================================================================
//  ty/foundation/Scheduler.cpp
//  原ファイル：NSTimer / -performSelector:withObject:afterDelay: /
//              NSRunLoop / +detachNewThreadSelector:toTarget:withObject: 相当。
//
//  原コード（例：source/TYAnimationCellImage.m の setNextTimer）は
//    [self performSelector:@selector(changingCell) withObject:nil afterDelay:...]
//  で「一定時間後に自分のメソッドを呼ぶ」処理を多用していた。移植後は
//    ty::performLater(this, delay, [this] { changingCell(); });
//    ty::cancelPerformRequests(this);            // dealloc 相当
//  と書く。タイマは 1 本のスケジューラに集約し、締切（絶対秒）で管理する。
//
//  時刻源は ty::monotonicNow()（ty/foundation/Date.cpp）。テスト用の
//  ty::advanceVirtualClock() はこの値を進めるので、待ち時間を実際に
//  消費せずにタイマを発火させられる。
//
//  実装方針:
//   * 実行するアクションは必ずキューから取り出して（std::function を move
//     して）から呼ぶ。アクションの中で他をキャンセル／新規登録しても安全。
//   * 自分自身をキャンセルしても壊れないよう、タイマは実行前に running を
//     立て、キャンセルは cancelled フラグと表からの削除の両方を行う。
//   * ループから例外は漏らさない（捕まえて ty::log で記録する）。
// =============================================================================
#include "foundation/Scheduler.h"

#include <atomic>
#include <chrono>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "foundation/Date.h"
#include "foundation/Log.h"

namespace ty {
namespace {

// 一度のバッチで実行する上限。アクションが「締切 0 のタイマ」を登録し続ける
// ような暴走時に無限ループしないための安全弁。
constexpr int kMaxBatchExecutions = 100000;

// RunLoop の待ち時間の上限。stop() を別スレッドから呼ばれた場合の応答性のため
// 20ms で頭打ちにする。
constexpr double kMaxIdleSleepSeconds = 0.02;

// 繰り返しタイマの最小間隔。0 以下だと締切が進まず同じバッチで
// 無限に再実行されてしまうため、下限を設ける。
constexpr double kMinRepeatInterval = 0.001;

// 1 本のタイマ。token で一意に識別する。
struct Timer {
    TimerToken token = 0;
    Object* owner = nullptr;
    double deadline = 0.0;      // 絶対秒（monotonicNow 基準）
    double interval = 0.0;      // 繰り返し間隔（非繰り返しでは未使用）
    bool repeats = false;
    bool cancelled = false;     // 実行中にキャンセルされたか
    bool running = false;       // 現在アクション実行中か（再入防止）
    std::function<void()> action;
};

// モジュール全体で 1 つのスケジューラ状態。
struct SchedulerState {
    std::mutex mutex;
    std::map<TimerToken, std::shared_ptr<Timer>> timers;  // トークン昇順
    TimerToken nextToken = 1;                            // 0 は無効値を表す
};

// 静的破棄順に依存しないよう、ヒープ上に 1 度だけ作る（意図的な単一リーク）。
SchedulerState& state() {
    static SchedulerState* instance = new SchedulerState();
    return *instance;
}

double now() {
    return ty::monotonicNow();
}

// 締切＝now + delay。delay <= 0 でも「次のループ実行で」発火する。
TimerToken scheduleTimer(Object* owner, double delaySeconds, double intervalSeconds, bool repeats,
                         std::function<void()> action) {
    auto timer = std::make_shared<Timer>();
    timer->owner = owner;
    timer->deadline = now() + (delaySeconds > 0.0 ? delaySeconds : 0.0);
    timer->interval = intervalSeconds;
    timer->repeats = repeats;
    timer->action = std::move(action);

    std::lock_guard<std::mutex> lock(state().mutex);
    timer->token = state().nextToken++;
    const TimerToken token = timer->token;
    state().timers[token] = std::move(timer);
    return token;
}

// 期限の来ているタイマを 1 つだけ実行する（内部実装。runScheduledWorkOnce と
// flushDueTimers の共通部分）。
int executeOneDueTimer() {
    std::shared_ptr<Timer> timer;
    std::function<void()> action;
    {
        std::lock_guard<std::mutex> lock(state().mutex);
        const double t = now();
        // 期限到来済みのうち最も早い締切のものを選ぶ。
        // 締切が同じならトークンが小さい方（＝先に登録された方）が勝つ。
        for (auto& kv : state().timers) {
            Timer& candidate = *kv.second;
            if (candidate.running || candidate.deadline > t) {
                continue;
            }
            if (!timer || candidate.deadline < timer->deadline) {
                timer = kv.second;
            }
        }
        if (!timer) {
            return 0;
        }
        // 実行中フラグを立て、アクションをキューから取り出す。
        // （呼び出し中に cancel されても表から消えるだけで安全）
        timer->running = true;
        action = std::move(timer->action);
    }

    try {
        if (action) {
            action();
        }
    } catch (const std::exception& e) {
        ty::log(std::string("Scheduler: タイマ処理で例外が発生しました: ") + e.what(),
                LogLevel::Error);
    } catch (...) {
        ty::log("Scheduler: タイマ処理で不明な例外が発生しました", LogLevel::Error);
    }

    {
        std::lock_guard<std::mutex> lock(state().mutex);
        timer->running = false;
        timer->action = std::move(action);  // 繰り返し用に戻す

        if (timer->cancelled) {
            // 実行中にキャンセルされた。表からは既に消えているので何もしない。
            return 1;
        }
        if (timer->repeats) {
            // 前回の締切に間隔を足す（now + interval にしない）。
            // これにより 1 回ごとの誤差が蓄積しない。
            timer->deadline += timer->interval;
        } else {
            state().timers.erase(timer->token);
        }
    }
    return 1;
}

// 期限到来分をすべて実行し、実行件数を返す（内部実装）。
int flushDueBatch() {
    int executed = 0;
    while (executeOneDueTimer() > 0) {
        ++executed;
        if (executed >= kMaxBatchExecutions) {
            ty::log("Scheduler: 1 回のバッチで実行できるタイマ数の上限に達しました"
                    "（締切 0 のタイマが連鎖している可能性があります）",
                    LogLevel::Warning);
            break;
        }
    }
    return executed;
}

// スレッド一覧（detachThread 用）。
struct DetachedThread {
    std::shared_ptr<std::atomic<bool>> finished;
    std::thread thread;
};

struct ThreadPool {
    std::mutex mutex;
    std::vector<DetachedThread> threads;
};

ThreadPool& threadPool() {
    static ThreadPool* instance = new ThreadPool();
    return *instance;
}

// 終了済みスレッドを join して回収する。threadPool().mutex を保持したまま呼ぶ。
void reapFinishedLocked(std::vector<DetachedThread>& threads) {
    for (auto it = threads.begin(); it != threads.end();) {
        if (it->finished && it->finished->load()) {
            if (it->thread.joinable()) {
                it->thread.join();
            }
            it = threads.erase(it);
        } else {
            ++it;
        }
    }
}

}  // namespace

// -----------------------------------------------------------------------------
// ワンショット／繰り返しタイマ
// -----------------------------------------------------------------------------
TimerToken performLater(Object* owner, double delaySeconds, std::function<void()> action) {
    // delay <= 0 でも同期的には実行しない（再帰を避けるため）。
    // 締切 = now になるので、次にループが回ったときに実行される。
    return scheduleTimer(owner, delaySeconds, 0.0, false, std::move(action));
}

TimerToken scheduledTimer(double intervalSeconds, bool repeats, std::function<void()> action,
                          Object* owner) {
    double interval = intervalSeconds;
    if (!(interval > 0.0)) {  // NaN / 0 / 負値
        interval = repeats ? kMinRepeatInterval : 0.0;
    }
    return scheduleTimer(owner, interval, interval, repeats, std::move(action));
}

void cancelPerformRequests(Object* owner) {
    std::lock_guard<std::mutex> lock(state().mutex);
    auto& timers = state().timers;
    for (auto it = timers.begin(); it != timers.end();) {
        if (it->second->owner == owner) {
            it->second->cancelled = true;
            it = timers.erase(it);
        } else {
            ++it;
        }
    }
}

void cancelPerformRequest(Object* owner, TimerToken token) {
    std::lock_guard<std::mutex> lock(state().mutex);
    auto& timers = state().timers;
    const auto it = timers.find(token);
    if (it != timers.end() && it->second->owner == owner) {
        it->second->cancelled = true;
        timers.erase(it);
    }
}

void invalidateTimer(TimerToken token) {
    std::lock_guard<std::mutex> lock(state().mutex);
    auto& timers = state().timers;
    const auto it = timers.find(token);
    if (it != timers.end()) {
        it->second->cancelled = true;
        timers.erase(it);
    }
}

// -----------------------------------------------------------------------------
// 問い合わせ
// -----------------------------------------------------------------------------
bool hasScheduledWork() {
    std::lock_guard<std::mutex> lock(state().mutex);
    return !state().timers.empty();
}

double timeUntilNextScheduledWork() {
    double earliest = 0.0;
    {
        std::lock_guard<std::mutex> lock(state().mutex);
        const auto& timers = state().timers;
        if (timers.empty()) {
            return -1.0;  // 予定なし
        }
        bool first = true;
        for (const auto& kv : timers) {
            const double deadline = kv.second->deadline;
            if (first || deadline < earliest) {
                earliest = deadline;
                first = false;
            }
        }
    }
    // 期限を過ぎている場合は負の値（＝すぐ実行すべき）になる。
    return earliest - now();
}

int runScheduledWorkOnce() {
    return executeOneDueTimer();
}

void flushDueTimers() {
    flushDueBatch();
}

// -----------------------------------------------------------------------------
// RunLoop
// -----------------------------------------------------------------------------
RunLoop& RunLoop::main() {
    // プロセス全体で 1 つのメインループ
    static RunLoop instance;
    return instance;
}

void RunLoop::run() {
    running_ = true;
    while (running_) {
        // 次に実行すべきタイマまでの時間だけ眠る。何も無いときと
        // 締切が遠いときは 20ms で頭打ちにして stop() への応答性を保つ。
        const double wait = timeUntilNextScheduledWork();
        double nap = (wait < 0.0) ? kMaxIdleSleepSeconds : wait;
        if (nap > kMaxIdleSleepSeconds) {
            nap = kMaxIdleSleepSeconds;
        }
        if (nap > 0.0) {
            std::this_thread::sleep_for(std::chrono::duration<double>(nap));
        }
        if (!running_) {
            break;
        }
        flushDueBatch();
    }
    running_ = false;
}

void RunLoop::runUntil(double maxSeconds) {
    running_ = true;
    const double limit = maxSeconds > 0.0 ? maxSeconds : 0.0;
    const double start = now();

    while (running_) {
        // 先に 1 バッチ実行する（maxSeconds == 0 でも 1 回分は動く）。
        flushDueBatch();

        if (!hasScheduledWork()) {
            break;  // 予定が尽きた
        }
        if (now() - start >= limit) {
            break;  // 制限時間に到達
        }

        const double wait = timeUntilNextScheduledWork();
        const double remaining = limit - (now() - start);
        if (remaining <= 0.0) {
            break;
        }
        double nap = (wait < 0.0) ? kMaxIdleSleepSeconds : wait;
        if (nap > kMaxIdleSleepSeconds) {
            nap = kMaxIdleSleepSeconds;
        }
        if (nap > remaining) {
            nap = remaining;
        }
        if (nap > 0.0) {
            std::this_thread::sleep_for(std::chrono::duration<double>(nap));
        }
    }
    running_ = false;
}

void RunLoop::stop() {
    running_ = false;
}

int RunLoop::step(double deltaSeconds) {
    // 仮想時計を進めてから、期限の来たものをまとめて実行する。
    if (deltaSeconds > 0.0) {
        ty::advanceVirtualClock(deltaSeconds);
    }
    return flushDueBatch();
}

// -----------------------------------------------------------------------------
// スレッド
// -----------------------------------------------------------------------------
void detachThread(std::function<void()> work) {
    auto finished = std::make_shared<std::atomic<bool>>(false);

    ThreadPool& pool = threadPool();
    std::lock_guard<std::mutex> lock(pool.mutex);
    // 既に終わっているスレッドを先に回収する（リストが無限に伸びないように）。
    reapFinishedLocked(pool.threads);

    try {
        std::thread thread([work = std::move(work), finished]() {
            try {
                if (work) {
                    work();
                }
            } catch (const std::exception& e) {
                ty::log(std::string("detachThread: スレッド処理で例外が発生しました: ") + e.what(),
                        LogLevel::Error);
            } catch (...) {
                ty::log("detachThread: スレッド処理で不明な例外が発生しました", LogLevel::Error);
            }
            finished->store(true);
        });
        pool.threads.push_back(DetachedThread{std::move(finished), std::move(thread)});
    } catch (const std::exception& e) {
        // スレッドを作れない環境でも呼び出し側を落とさない。
        finished->store(true);
        ty::log(std::string("detachThread: スレッドを作成できません: ") + e.what(),
                LogLevel::Error);
    }
}

void waitForDetachedThreads() {
    std::vector<DetachedThread> pending;
    {
        ThreadPool& pool = threadPool();
        std::lock_guard<std::mutex> lock(pool.mutex);
        pending.swap(pool.threads);
    }
    for (DetachedThread& entry : pending) {
        if (entry.thread.joinable()) {
            entry.thread.join();
        }
    }
}

}  // namespace ty
