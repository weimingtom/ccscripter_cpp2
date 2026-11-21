// =============================================================================
//  ty/foundation/Notification.h
//  NSNotification / NSNotificationCenter 相当。
//  文字列セレクタを使わないため、ハンドラは std::function で受け取る。
// =============================================================================
#ifndef TY_FOUNDATION_NOTIFICATION_H
#define TY_FOUNDATION_NOTIFICATION_H

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "foundation/Containers.h"
#include "foundation/Object.h"

namespace ty {

class Notification : public Object {
public:
    Notification() = default;
    Notification(std::string name, Object* object = nullptr, Value userInfo = Value())
        : name_(std::move(name)), object_(object), userInfo_(std::move(userInfo)) {}

    std::string className() const override { return "Notification"; }
    const std::string& name() const { return name_; }
    Object* object() const { return object_; }
    const Value& userInfo() const { return userInfo_; }

private:
    std::string name_;
    Object* object_ = nullptr;
    Value userInfo_;
};

class NotificationCenter {
public:
    using Handler = std::function<void(Notification*)>;

    static NotificationCenter& defaultCenter();
    // 原 NSDistributedNotificationCenter（移植後はプロセス内通知に退化）
    static NotificationCenter& distributedCenter();

    // 原 -addObserver:selector:name:object:
    void addObserver(Object* observer, const std::string& name, Handler handler);
    void addObserver(Object* observer, const std::string& name, Object* sender, Handler handler);

    // 原 -postNotificationName:object: / -postNotificationName:object:userInfo:
    void postNotificationName(const std::string& name, Object* object = nullptr,
                              Value userInfo = Value());
    void postNotification(Notification* notification);

    // 原 -removeObserver: / -removeObserver:name:
    void removeObserver(Object* observer);
    void removeObserver(Object* observer, const std::string& name);

    // 登録の全解除（テスト用）
    void removeAllObservers();
    size_t observerCount() const;

private:
    struct Entry {
        Object* observer = nullptr;
        std::string name;
        Object* sender = nullptr;
        bool hasSender = false;
        Handler handler;
    };
    std::vector<Entry> entries_;
};

}  // namespace ty

#endif  // TY_FOUNDATION_NOTIFICATION_H
