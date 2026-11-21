// =============================================================================
//  ty/platform/Menu.h
//  NSMenu / NSMenuItem 相当。nib を使わずコードでメニューモデルを構築する。
// =============================================================================
#ifndef TY_PLATFORM_MENU_H
#define TY_PLATFORM_MENU_H

#include <functional>
#include <string>
#include <vector>

#include "foundation/Object.h"

namespace ty {

class Menu;

class MenuItem : public Object {
public:
    MenuItem() = default;
    explicit MenuItem(std::string title);
    MenuItem(std::string title, std::function<void()> action);

    std::string className() const override { return "MenuItem"; }

    const std::string& title() const { return title_; }
    void setTitle(const std::string& title) { title_ = title; }

    // 原 -setTarget: / -setAction:（移植後はコールバック）
    void setAction(std::function<void()> action) { action_ = std::move(action); }
    bool hasAction() const { return static_cast<bool>(action_); }
    void performAction() {
        if (action_ && enabled_) action_();
    }

    bool isEnabled() const { return enabled_; }
    void setEnabled(bool enabled) { enabled_ = enabled; }

    // 原 -state / -setState:（チェックマーク）
    int state() const { return state_; }
    void setState(int state) { state_ = state; }

    // 原 -tag / -setTag:
    int tag() const { return tag_; }
    void setTag(int tag) { tag_ = tag; }

    // 原 -setKeyEquivalent:
    const std::string& keyEquivalent() const { return keyEquivalent_; }
    void setKeyEquivalent(const std::string& key) { keyEquivalent_ = key; }

    Menu* submenu() const { return submenu_.get(); }
    void setSubmenu(Ptr<Menu> submenu);

private:
    std::string title_;
    std::function<void()> action_;
    bool enabled_ = true;
    int state_ = 0;
    int tag_ = 0;
    std::string keyEquivalent_;
    Ptr<Menu> submenu_;
};

class Menu : public Object {
public:
    Menu() = default;
    explicit Menu(std::string title);

    std::string className() const override { return "Menu"; }

    const std::string& title() const { return title_; }
    void setTitle(const std::string& title) { title_ = title; }

    void addItem(Ptr<MenuItem> item);
    Ptr<MenuItem> addItem(const std::string& title, std::function<void()> action = nullptr);
    void insertItem(Ptr<MenuItem> item, size_t index);
    void removeItemAtIndex(size_t index);
    void removeAllItems();

    size_t numberOfItems() const { return items_.size(); }
    Ptr<MenuItem> itemAtIndex(size_t index) const;
    Ptr<MenuItem> itemWithTag(int tag) const;
    Ptr<MenuItem> itemWithTitle(const std::string& title) const;
    const std::vector<Ptr<MenuItem>>& items() const { return items_; }

    // 原 -update（状態更新。無頭では何もしない）
    void update() {}

private:
    std::string title_;
    std::vector<Ptr<MenuItem>> items_;
};

}  // namespace ty

#endif  // TY_PLATFORM_MENU_H
