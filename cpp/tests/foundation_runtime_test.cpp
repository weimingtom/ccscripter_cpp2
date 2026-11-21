// =============================================================================
//  cpp/tests/foundation_runtime_test.cpp
//  実行時基盤のテスト（Log / Exception / NotificationCenter / Scheduler /
//  CommandReceiver / StringUtil のストリーム出力）。
//
//  決定性のため、時間は ty::advanceVirtualClock で進める（実 sleep はしない）。
// =============================================================================
#include <atomic>
#include <cstddef>
#include <functional>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "Foundation.h"

#include "test_support.h"

namespace {

// -----------------------------------------------------------------------------
// ログ（NSLog 相当）
// -----------------------------------------------------------------------------
void testLog() {
    std::vector<std::string> messages;
    std::vector<ty::LogLevel> levels;
    ty::setLogSink([&messages, &levels](ty::LogLevel level, const std::string& message) {
        levels.push_back(level);
        messages.push_back(message);
    });

    ty::log("hello");
    ty::log("warned", ty::LogLevel::Warning);
    ty::logf("x=%d y=%s", 5, "z");

    TS_CHECK_EQ(messages.size(), static_cast<size_t>(3));
    if (messages.size() == 3) {
        TS_CHECK_EQ(messages[0], std::string("hello"));
        TS_CHECK_EQ(messages[1], std::string("warned"));
        TS_CHECK_EQ(messages[2], std::string("x=5 y=z"));
        TS_CHECK(levels[0] == ty::LogLevel::Info);
        TS_CHECK(levels[1] == ty::LogLevel::Warning);
    }

    // 出力の有効／無効フラグ（既定は有効）
    TS_CHECK(ty::isLogEnabled());
    ty::setLogEnabled(false);
    TS_CHECK(!ty::isLogEnabled());
    ty::log("hidden");
    TS_CHECK_EQ(messages.size(), static_cast<size_t>(3));
    ty::setLogEnabled(true);
    TS_CHECK(ty::isLogEnabled());
    ty::log("visible");
    TS_CHECK_EQ(messages.size(), static_cast<size_t>(4));

    // シンクを解除すると既定（stderr）に戻る。ここでは落ちないことだけ確認する。
    ty::setLogSink(std::function<void(ty::LogLevel, const std::string&)>());
    ty::log("to default sink");
    TS_CHECK_EQ(messages.size(), static_cast<size_t>(4));
}

// -----------------------------------------------------------------------------
// 例外（NSException / NSAssert 相当）
// -----------------------------------------------------------------------------
void testException() {
    bool caught = false;
    try {
        ty::raise("MyError", "boom");
    } catch (const ty::Exception& error) {
        caught = true;
        TS_CHECK_EQ(error.name(), std::string("MyError"));
        TS_CHECK_EQ(error.reason(), std::string("boom"));
        TS_CHECK(ty::containsString(error.what(), "MyError"));
        TS_CHECK(ty::containsString(error.what(), "boom"));
    }
    TS_CHECK(caught);

    // std::runtime_error でもある（catch (const std::exception&) で捕まる）
    bool caughtAsStd = false;
    try {
        ty::raise("E", "r");
    } catch (const std::runtime_error&) {
        caughtAsStd = true;
    }
    TS_CHECK(caughtAsStd);

    // TY_ASSERT は TYAssertionException を投げる
    bool asserted = false;
    try {
        TY_ASSERT(1 == 2, "must fail");
    } catch (const ty::Exception& error) {
        asserted = true;
        TS_CHECK_EQ(error.name(), std::string("TYAssertionException"));
        TS_CHECK(ty::containsString(error.reason(), "must fail"));
    }
    TS_CHECK(asserted);

    // 条件が真なら何も起きない
    TY_ASSERT(1 == 1, "ok");
    TS_CHECK(true);

    // 例外名の定数は原実装と同じ綴り
    TS_CHECK_EQ(std::string(ty::TYNSRangeException), std::string("TYNSRangeException"));
    TS_CHECK_EQ(std::string(ty::TYNSInvalidArgumentException),
                std::string("TYNSInvalidArgumentException"));
    TS_CHECK_EQ(std::string(ty::TYNotImpelementException), std::string("TYNotImpelementException"));
    TS_CHECK_EQ(std::string(ty::TYNScriptSyntaxErrorException),
                std::string("TYNScriptSyntaxErrorException"));
}

// -----------------------------------------------------------------------------
// NotificationCenter（NSNotificationCenter 相当）
// -----------------------------------------------------------------------------
void testNotification() {
    ty::NotificationCenter& center = ty::NotificationCenter::defaultCenter();
    ty::NotificationCenter& distributed = ty::NotificationCenter::distributedCenter();
    center.removeAllObservers();
    distributed.removeAllObservers();

    ty::Object observerA;
    ty::Object observerB;
    ty::Object senderOne;
    ty::Object senderTwo;

    // 名前によるフィルタ
    int countA = 0;
    std::string lastName;
    center.addObserver(&observerA, "event", [&countA, &lastName](ty::Notification* notification) {
        ++countA;
        lastName = notification->name();
    });
    TS_CHECK_EQ(center.observerCount(), static_cast<size_t>(1));
    center.postNotificationName("event");
    TS_CHECK_EQ(countA, 1);
    TS_CHECK_EQ(lastName, std::string("event"));
    center.postNotificationName("other");
    TS_CHECK_EQ(countA, 1);

    // 空の名前は全通知名に一致する（Cocoa と同じ）
    int allNames = 0;
    center.addObserver(&observerB, "", [&allNames](ty::Notification*) { ++allNames; });
    center.postNotificationName("anything");
    TS_CHECK_EQ(allNames, 1);

    // 送信元（object）フィルタ
    int filtered = 0;
    center.addObserver(&observerB, "sync", &senderOne,
                       [&filtered](ty::Notification*) { ++filtered; });
    center.postNotificationName("sync", &senderTwo);
    TS_CHECK_EQ(filtered, 0);
    center.postNotificationName("sync", &senderOne);
    TS_CHECK_EQ(filtered, 1);

    // sender に nullptr を渡すのは「全送信元」（原 object:nil と同じ）
    int anySender = 0;
    center.addObserver(&observerB, "any", nullptr, [&anySender](ty::Notification*) { ++anySender; });
    center.postNotificationName("any", &senderOne);
    center.postNotificationName("any", nullptr);
    TS_CHECK_EQ(anySender, 2);

    // userInfo がハンドラへ渡る
    std::string receivedInfo;
    center.addObserver(&observerA, "info", [&receivedInfo](ty::Notification* notification) {
        receivedInfo = notification->userInfo().stringValue();
    });
    center.postNotificationName("info", nullptr, ty::Value("payload"));
    TS_CHECK_EQ(receivedInfo, std::string("payload"));

    // 同一購読者の重複登録は二重に呼ばれる（Cocoa と同じ）
    center.removeAllObservers();
    int duplicate = 0;
    center.addObserver(&observerA, "dup", [&duplicate](ty::Notification*) { ++duplicate; });
    center.addObserver(&observerA, "dup", [&duplicate](ty::Notification*) { ++duplicate; });
    center.postNotificationName("dup");
    TS_CHECK_EQ(duplicate, 2);

    // 再入：ハンドラ内で購読解除しても安全（投稿時点のスナップショットで配送）
    center.removeAllObservers();
    int reentrant = 0;
    int otherObserver = 0;
    center.addObserver(&observerA, "re", [&center, &observerA, &reentrant](ty::Notification*) {
        ++reentrant;
        center.removeObserver(&observerA, "re");
    });
    center.addObserver(&observerB, "re", [&otherObserver](ty::Notification*) { ++otherObserver; });
    center.postNotificationName("re");
    TS_CHECK_EQ(reentrant, 1);
    TS_CHECK_EQ(otherObserver, 1);  // 同じ投稿の購読者は呼ばれる
    center.postNotificationName("re");
    TS_CHECK_EQ(reentrant, 1);  // 解除後は呼ばれない
    TS_CHECK_EQ(otherObserver, 2);

    // 再入：ハンドラ内で購読追加しても、その投稿では呼ばれない
    center.removeAllObservers();
    int late = 0;
    center.addObserver(&observerA, "late", [&center, &observerB, &late](ty::Notification*) {
        center.addObserver(&observerB, "late", [&late](ty::Notification*) { ++late; });
    });
    center.postNotificationName("late");
    TS_CHECK_EQ(late, 0);
    center.postNotificationName("late");
    TS_CHECK_EQ(late, 1);

    // removeObserver の 2 形態
    center.removeAllObservers();
    int namedTwo = 0;
    int namedOne = 0;
    center.addObserver(&observerA, "one", [&namedOne](ty::Notification*) { ++namedOne; });
    center.addObserver(&observerA, "two", [&namedTwo](ty::Notification*) { ++namedTwo; });
    center.addObserver(&observerA, "one", [&namedTwo](ty::Notification*) { ++namedTwo; });
    TS_CHECK_EQ(center.observerCount(), static_cast<size_t>(3));
    center.removeObserver(&observerA, "one");
    TS_CHECK_EQ(center.observerCount(), static_cast<size_t>(1));
    center.postNotificationName("two");
    TS_CHECK_EQ(namedOne, 0);
    TS_CHECK_EQ(namedTwo, 1);
    center.removeObserver(&observerA);
    TS_CHECK_EQ(center.observerCount(), static_cast<size_t>(0));

    // distributedCenter は defaultCenter とは別インスタンス
    // （原 Mac 版のプロセス間分散通知はプロセス内通知へ退化：移植ガイド §11-6）
    TS_CHECK(&center != &distributed);
    int distributedCount = 0;
    distributed.addObserver(&observerA, "d", [&distributedCount](ty::Notification*) {
        ++distributedCount;
    });
    center.postNotificationName("d");
    TS_CHECK_EQ(distributedCount, 0);
    distributed.postNotificationName("d");
    TS_CHECK_EQ(distributedCount, 1);

    center.removeAllObservers();
    distributed.removeAllObservers();
}

// -----------------------------------------------------------------------------
// Scheduler（NSTimer / performSelector:afterDelay: / NSRunLoop 相当）
// -----------------------------------------------------------------------------
void testScheduler() {
    ty::resetVirtualClock();

    // performLater は仮想時計が進むまで発火しない
    {
        ty::Object owner;
        bool fired = false;
        ty::performLater(&owner, 1.0, [&fired] { fired = true; });
        TS_CHECK(ty::hasScheduledWork());
        TS_CHECK_EQ(ty::runScheduledWorkOnce(), 0);
        TS_CHECK(!fired);
        TS_CHECK(ty::timeUntilNextScheduledWork() > 0.5);
        ty::advanceVirtualClock(1.5);
        TS_CHECK_EQ(ty::runScheduledWorkOnce(), 1);
        TS_CHECK(fired);
        TS_CHECK(!ty::hasScheduledWork());
        TS_CHECK_EQ(ty::timeUntilNextScheduledWork(), -1.0);
    }

    // delay <= 0 でも同期的には実行しない（次のループで実行する）
    {
        ty::Object owner;
        int count = 0;
        ty::performLater(&owner, 0.0, [&count] { ++count; });
        TS_CHECK_EQ(count, 0);
        TS_CHECK_EQ(ty::runScheduledWorkOnce(), 1);
        TS_CHECK_EQ(count, 1);
        ty::cancelPerformRequests(&owner);
    }

    // 繰り返しタイマは interval ごとに N 回発火し、invalidateTimer で止まる
    {
        ty::Object owner;
        int count = 0;
        const ty::TimerToken token =
            ty::scheduledTimer(1.0, true, [&count] { ++count; }, &owner);
        for (int i = 0; i < 3; ++i) {
            ty::advanceVirtualClock(1.1);
            TS_CHECK_EQ(ty::runScheduledWorkOnce(), 1);
        }
        TS_CHECK_EQ(count, 3);
        ty::invalidateTimer(token);
        ty::advanceVirtualClock(5.0);
        TS_CHECK_EQ(ty::runScheduledWorkOnce(), 0);
        TS_CHECK_EQ(count, 3);
        TS_CHECK(!ty::hasScheduledWork());
    }

    // cancelPerformRequests は owner 単位でまとめて止める
    {
        ty::Object owner;
        int count = 0;
        ty::performLater(&owner, 1.0, [&count] { ++count; });
        ty::performLater(&owner, 1.0, [&count] { ++count; });
        TS_CHECK(ty::hasScheduledWork());
        ty::cancelPerformRequests(&owner);
        TS_CHECK(!ty::hasScheduledWork());
        ty::advanceVirtualClock(2.0);
        TS_CHECK_EQ(ty::runScheduledWorkOnce(), 0);
        TS_CHECK_EQ(count, 0);
    }

    // cancelPerformRequest はトークン指定で 1 本だけ止める
    {
        ty::Object owner;
        int first = 0;
        int second = 0;
        const ty::TimerToken firstToken = ty::performLater(&owner, 1.0, [&first] { ++first; });
        ty::performLater(&owner, 1.0, [&second] { ++second; });
        ty::cancelPerformRequest(&owner, firstToken);
        ty::advanceVirtualClock(1.5);
        ty::flushDueTimers();
        TS_CHECK_EQ(first, 0);
        TS_CHECK_EQ(second, 1);
        ty::cancelPerformRequests(&owner);
    }

    // タイマは締切順に実行される（締切が同じなら登録順）
    {
        ty::Object owner;
        std::vector<int> order;
        ty::performLater(&owner, 2.0, [&order] { order.push_back(2); });
        ty::performLater(&owner, 1.0, [&order] { order.push_back(1); });
        ty::advanceVirtualClock(2.5);
        ty::flushDueTimers();
        TS_CHECK_EQ(order.size(), static_cast<size_t>(2));
        if (order.size() == 2) {
            TS_CHECK_EQ(order[0], 1);
            TS_CHECK_EQ(order[1], 2);
        }
    }

    // RunLoop::step は時間を進めて期限分を実行する
    {
        ty::Object owner;
        int count = 0;
        ty::performLater(&owner, 0.5, [&count] { ++count; });
        TS_CHECK_EQ(ty::RunLoop::main().step(0.0), 0);
        TS_CHECK_EQ(count, 0);
        TS_CHECK_EQ(ty::RunLoop::main().step(1.0), 1);
        TS_CHECK_EQ(count, 1);
        TS_CHECK(!ty::RunLoop::main().isRunning());
    }

    // RunLoop::runUntil は予定が尽きたらすぐ戻る（実 sleep しない）
    {
        ty::Object owner;
        int count = 0;
        ty::performLater(&owner, 0.0, [&count] { ++count; });
        ty::RunLoop::main().runUntil(0.0);
        TS_CHECK_EQ(count, 1);
        TS_CHECK(!ty::hasScheduledWork());
    }

    // detachThread / waitForDetachedThreads
    {
        std::atomic<int> threadCount(0);
        ty::detachThread([&threadCount] { ++threadCount; });
        ty::waitForDetachedThreads();
        TS_CHECK_EQ(threadCount.load(), 1);
    }

    // 4 スレッドが同時に schedule / cancel しても壊れない（スレッド安全の煙試験）
    {
        std::atomic<int> fired(0);
        std::vector<std::thread> threads;
        threads.reserve(4);
        for (int index = 0; index < 4; ++index) {
            threads.emplace_back([&fired, index] {
                ty::Object localOwner;  // スレッドごとに別のキャンセル単位
                for (int step = 0; step < 25; ++step) {
                    ty::performLater(&localOwner, 0.0, [&fired] { ++fired; });
                    ty::scheduledTimer(0.001, false, [] {}, &localOwner);
                    // 存在しないトークンのキャンセルも安全
                    ty::cancelPerformRequest(&localOwner, 0);
                    (void)index;
                }
                ty::cancelPerformRequests(&localOwner);
            });
        }
        for (std::thread& thread : threads) {
            thread.join();
        }
        ty::advanceVirtualClock(1.0);
        ty::flushDueTimers();
        TS_CHECK_EQ(fired.load(), 0);  // 全てキャンセル済み
    }
}

// -----------------------------------------------------------------------------
// CommandReceiver（文字列セレクタ分派の置き換え）
// -----------------------------------------------------------------------------
class TestReceiver : public ty::CommandReceiver {
public:
    TestReceiver() {
        registerCommand("bg", [this](ty::Array& argments) {
            ++bgCount;
            lastArgument = argments.count() > 0 ? argments.objectAtIndex(0).stringValue()
                                                : std::string();
        });
        registerCommand("click", [this](ty::Array&) { ++clickCount; });
    }

    int bgCount = 0;
    int clickCount = 0;
    std::string lastArgument;
};

void testCommandReceiver() {
    TestReceiver receiver;

    TS_CHECK(receiver.respondsToCommand("bg"));
    // 命令名の大小文字は区別しない（原 "ty_%@" を lowercaseString していた）
    TS_CHECK(receiver.respondsToCommand("BG"));
    TS_CHECK(!receiver.respondsToCommand("unknown"));

    ty::Array arguments;
    arguments.addObject(ty::Value("file.bmp"));
    TS_CHECK(receiver.performCommand("bg", arguments));
    TS_CHECK_EQ(receiver.bgCount, 1);
    TS_CHECK_EQ(receiver.lastArgument, std::string("file.bmp"));

    TS_CHECK(receiver.performCommand("CLICK", arguments));
    TS_CHECK_EQ(receiver.clickCount, 1);

    // 未定義命令は false（例外は投げない）
    TS_CHECK(!receiver.performCommand("unknown", arguments));
    TS_CHECK_EQ(receiver.clickCount, 1);

    // commandNames は小文字に正規化され、決定的な順（辞書順）で返る
    const std::vector<std::string> names = receiver.commandNames();
    TS_CHECK_EQ(names.size(), static_cast<size_t>(2));
    if (names.size() == 2) {
        TS_CHECK_EQ(names[0], std::string("bg"));
        TS_CHECK_EQ(names[1], std::string("click"));
    }
}

// -----------------------------------------------------------------------------
// StringUtil のストリーム出力（ログ用）
// -----------------------------------------------------------------------------
void testStreamOperators() {
    std::ostringstream stream;

    // Value は description() で出力される（数値は stringValue と同じ表記）
    stream << ty::Value(3);
    TS_CHECK_EQ(stream.str(), std::string("3"));

    stream.str("");
    stream << ty::Value(1.5);
    TS_CHECK_EQ(stream.str(), std::string("1.5"));

    stream.str("");
    stream << ty::Value(true);
    TS_CHECK_EQ(stream.str(), std::string("1"));

    stream.str("");
    stream << ty::Value("abc");
    TS_CHECK_EQ(stream.str(), std::string("abc"));

    stream.str("");
    stream << ty::Value();
    TS_CHECK_EQ(stream.str(), std::string("<null>"));

    stream.str("");
    stream << ty::Value(ty::Data(3));
    TS_CHECK_EQ(stream.str(), std::string("<data 3 bytes>"));

    stream.str("");
    stream << ty::makePoint(1.5, 2.0);
    TS_CHECK_EQ(stream.str(), std::string("{1.5, 2}"));

    stream.str("");
    stream << ty::makeSize(4.0, 5.0);
    TS_CHECK_EQ(stream.str(), std::string("{4, 5}"));

    stream.str("");
    stream << ty::makeRect(0.0, 0.0, 4.0, 5.0);
    TS_CHECK_EQ(stream.str(), std::string("{{0, 0}, {4, 5}}"));

    // NSStringFromPoint/Size/Rect 相当
    TS_CHECK_EQ(ty::stringFromPoint(ty::makePoint(1.5, 2.0)), std::string("{1.5, 2}"));
    TS_CHECK_EQ(ty::stringFromSize(ty::makeSize(4.0, 5.0)), std::string("{4, 5}"));
    TS_CHECK_EQ(ty::stringFromRect(ty::makeRect(0.0, 0.0, 4.0, 5.0)),
                std::string("{{0, 0}, {4, 5}}"));
}

}  // namespace

int main() {
    ts::setFile("foundation_runtime_test.cpp");

    TS_RUN(testLog);
    TS_RUN(testException);
    TS_RUN(testNotification);
    TS_RUN(testScheduler);
    TS_RUN(testCommandReceiver);
    TS_RUN(testStreamOperators);

    return ts::finish();
}
