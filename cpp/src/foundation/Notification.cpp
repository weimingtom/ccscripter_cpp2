// =============================================================================
//  ty/foundation/Notification.cpp
//  原ファイル：NSNotificationCenter / NSDistributedNotificationCenter 相当。
//
//  移植に伴う設計上の決定（重要）:
//
//  1. distributedCenter() は defaultCenter() とは別インスタンスだが、
//     プロセスを跨がない。原 Mac 版の分散通知（別プロセス／別アプリ間）は
//     C++ 移植ではサポートせず、プロセス内通知へ退化させる
//     （docs/PORTING_GUIDE.md §11-6 に記載済みの既知の差異）。
//
//  2. 通知の配送は「投稿時点のスナップショット」に対して行う。
//     postNotificationName / postNotification はロックの下で該当エントリの
//     ハンドラを複製し、ロックを解放してから呼ぶ。したがって
//       - ハンドラの中で addObserver / removeObserver を呼んでも安全（再入可能）
//       - 同じ投稿の途中で削除された購読者も、投稿時点で登録されていれば
//         その回は呼ばれる（Cocoa の NSNotificationCenter と同じ挙動）
//       - 同じ投稿の途中で追加された購読者は、その回は呼ばれない
//     この「投稿時の登録内容で 1 回分を配送する」規則を明示的な仕様とする。
//
//  3. エントリの name が空文字列のときは全通知名に一致する（Cocoa と同じ）。
//
//  4. 送信元フィルタ: addObserver(observer, name, sender, handler) で
//     sender が非 nullptr のときだけ「object == sender」を要求する。
//     sender に nullptr を渡した場合は Cocoa の object:nil と同じく
//     「全送信元」を意味する（3 引数版と等価）。原コードの
//     -addObserver:selector:name:object:nil を機械的に移植したときに
//     挙動が変わらないようにするための選択。
// =============================================================================
#include "foundation/Notification.h"

#include <cstddef>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace ty {
namespace {

// 2 つのセンター（default / distributed）で共有するロック。
// ハンドラはロックの外で呼ぶため再入は不要だが、addObserver を
// ハンドラから呼ぶ経路を安全にするため recursive_mutex を使う。
std::recursive_mutex& centerMutex() {
    static std::recursive_mutex instance;
    return instance;
}

// エントリが通知 (name, object) に一致するか。
bool entryMatches(const std::string& entryName, bool hasSender, const Object* sender,
                  const std::string& name, const Object* object) {
    // 空の name は全通知名に一致する（Cocoa セマンティクス）
    if (!entryName.empty() && entryName != name) {
        return false;
    }
    if (hasSender && sender != object) {
        return false;
    }
    return true;
}

}  // namespace

NotificationCenter& NotificationCenter::defaultCenter() {
    static NotificationCenter instance;
    return instance;
}

NotificationCenter& NotificationCenter::distributedCenter() {
    // 原 NSDistributedNotificationCenter 相当だが、プロセス内通知に退化している。
    static NotificationCenter instance;
    return instance;
}

void NotificationCenter::addObserver(Object* observer, const std::string& name, Handler handler) {
    addObserver(observer, name, nullptr, std::move(handler));
}

void NotificationCenter::addObserver(Object* observer, const std::string& name, Object* sender,
                                    Handler handler) {
    Entry entry;
    entry.observer = observer;
    entry.name = name;
    // sender が nullptr のときは Cocoa の object:nil（全送信元）と同じ扱い。
    entry.sender = sender;
    entry.hasSender = (sender != nullptr);
    entry.handler = std::move(handler);

    std::lock_guard<std::recursive_mutex> lock(centerMutex());
    // 同一購読者の重複登録は許す（Cocoa と同じ。二重に呼ばれる）
    entries_.push_back(std::move(entry));
}

void NotificationCenter::postNotificationName(const std::string& name, Object* object,
                                              Value userInfo) {
    // スタック上に通知オブジェクトを作る。ハンドラへ渡すポインタは
    // コールバック中のみ有効（Cocoa の autorelease された通知と同じ寿命）。
    Notification notification(name, object, std::move(userInfo));
    postNotification(&notification);
}

void NotificationCenter::postNotification(Notification* notification) {
    if (!notification) {
        return;
    }
    const std::string& name = notification->name();
    Object* object = notification->object();

    // 投稿時点のスナップショットを複製する（ロックの外で呼ぶため）。
    std::vector<Handler> handlers;
    {
        std::lock_guard<std::recursive_mutex> lock(centerMutex());
        handlers.reserve(entries_.size());
        for (const Entry& entry : entries_) {
            if (entryMatches(entry.name, entry.hasSender, entry.sender, name, object) &&
                entry.handler) {
                handlers.push_back(entry.handler);
            }
        }
    }

    // ここではまだ登録されている（投稿時点で登録されていた）ハンドラだけを、
    // 登録順に呼ぶ。呼び出し中に追加/削除されてもスナップショットは変化しない。
    for (Handler& handler : handlers) {
        if (!handler) {
            continue;
        }
        try {
            handler(notification);
        } catch (...) {
            // 通知ハンドラの例外は他の購読者へ波及させない
        }
    }
}

void NotificationCenter::removeObserver(Object* observer) {
    std::lock_guard<std::recursive_mutex> lock(centerMutex());
    for (auto it = entries_.begin(); it != entries_.end();) {
        if (it->observer == observer) {
            it = entries_.erase(it);
        } else {
            ++it;
        }
    }
}

void NotificationCenter::removeObserver(Object* observer, const std::string& name) {
    std::lock_guard<std::recursive_mutex> lock(centerMutex());
    for (auto it = entries_.begin(); it != entries_.end();) {
        if (it->observer == observer && it->name == name) {
            it = entries_.erase(it);
        } else {
            ++it;
        }
    }
}

void NotificationCenter::removeAllObservers() {
    std::lock_guard<std::recursive_mutex> lock(centerMutex());
    entries_.clear();
}

size_t NotificationCenter::observerCount() const {
    std::lock_guard<std::recursive_mutex> lock(centerMutex());
    return entries_.size();
}

}  // namespace ty
