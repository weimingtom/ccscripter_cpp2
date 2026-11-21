// =============================================================================
//  ty/platform/headless/Menu.cpp
//  NSMenu / NSMenuItem 相当のメニューモデル（無頭バックエンド）。
//  元実装では nib（MainMenu.nib）と
//      source/TYMainController.m -setEnableAutomode:
//          mItem = [[NSMenuItem alloc] initWithTitle:... action:NULL keyEquivalent:@"A"];
//          [ mItem setEnabled:YES ];
//          [ mItem setAction:@selector(openAutoMode:) ];
//          menu = [ NScrMenu submenu ];
//          [ menu insertItem:mItem atIndex:i ];
//  でメニューを組み立てていた。ここではそのモデルだけを移植し、
//  外観の描画はプラットフォームバックエンドの責務とする。
//
//  Original: Copyright (c) 2001-2003 toveta. All rights reserved.
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the BSD-style license conditions of
//  the original CCScripter / Tukuyomi distribution are met.
// =============================================================================
#include "platform/Menu.h"

#include <cstddef>
#include <utility>

namespace ty {

// -----------------------------------------------------------------------------
// MenuItem（原 NSMenuItem）
// -----------------------------------------------------------------------------
MenuItem::MenuItem(std::string title) : title_(std::move(title)) {}

MenuItem::MenuItem(std::string title, std::function<void()> action)
    : title_(std::move(title)), action_(std::move(action)) {}

// 原 -setSubmenu:。
// タイトルを持たないサブメニューには、項目側のタイトルをそのまま与える
// （nib ではサブメニューのタイトルを明示していたが、コード構築では冗長なため）。
void MenuItem::setSubmenu(Ptr<Menu> submenu) {
    submenu_ = std::move(submenu);
    if (submenu_ && submenu_->title().empty()) {
        submenu_->setTitle(title_);
    }
}

// -----------------------------------------------------------------------------
// Menu（原 NSMenu）
// -----------------------------------------------------------------------------
Menu::Menu(std::string title) : title_(std::move(title)) {}

// 原 -addItem:。nil を渡された場合は空の項目を追加する（nullptr は保持しない）。
void Menu::addItem(Ptr<MenuItem> item) {
    if (!item) {
        item = make<MenuItem>();
    }
    items_.push_back(std::move(item));
}

// メニュー項目を生成して追加し、生成した項目を返す
// （原 [[NSMenuItem alloc] initWithTitle:action:keyEquivalent:] + -addItem:）。
Ptr<MenuItem> Menu::addItem(const std::string& title, std::function<void()> action) {
    Ptr<MenuItem> item = make<MenuItem>(title, std::move(action));
    items_.push_back(item);
    return item;
}

// 原 -insertItem:atIndex:。範囲外のインデックスは末尾に丸める。
// 元実装は範囲外で例外を投げるが、無頭モデルでは呼び出し側の
// インデックス計算を信用しつつ安全側に倒す。
void Menu::insertItem(Ptr<MenuItem> item, size_t index) {
    if (!item) {
        item = make<MenuItem>();
    }
    if (index > items_.size()) {
        index = items_.size();
    }
    items_.insert(items_.begin() + static_cast<std::ptrdiff_t>(index), std::move(item));
}

// 原 -removeItemAtIndex:。不正なインデックスは無視する。
void Menu::removeItemAtIndex(size_t index) {
    if (index >= items_.size()) {
        return;
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(index));
}

// 原 -removeAllItems。
void Menu::removeAllItems() {
    items_.clear();
}

// 原 -itemAtIndex:。範囲外は nil（nullptr）。
Ptr<MenuItem> Menu::itemAtIndex(size_t index) const {
    if (index >= items_.size()) {
        return nullptr;
    }
    return items_[index];
}

// 原 -itemWithTag:。サブメニューを持つ項目はその中も再帰的に探す
// （TYMainController が SkipMenu 等をタグで引く使い方を想定）。
Ptr<MenuItem> Menu::itemWithTag(int tag) const {
    for (const Ptr<MenuItem>& item : items_) {
        if (!item) {
            continue;
        }
        if (item->tag() == tag) {
            return item;
        }
        Menu* submenu = item->submenu();
        if (submenu) {
            Ptr<MenuItem> found = submenu->itemWithTag(tag);
            if (found) {
                return found;
            }
        }
    }
    return nullptr;
}

// 原 -itemWithTitle:。タイトルの完全一致のみ（部分一致・前方一致はしない）。
// 元の NSMenu と同じく、直下の項目だけを対象にする（サブメニューは探索しない）。
Ptr<MenuItem> Menu::itemWithTitle(const std::string& title) const {
    for (const Ptr<MenuItem>& item : items_) {
        if (item && item->title() == title) {
            return item;
        }
    }
    return nullptr;
}

}  // namespace ty
