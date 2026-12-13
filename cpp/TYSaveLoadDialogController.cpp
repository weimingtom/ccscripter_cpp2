//
//  TYSaveLoadDialogController.m
//  Tukuyomi
//
//  Created by toveta on Sun Jan 06 2002.
//  Copyright (c) 2001 toveta All rights reserved.
//
/*
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY toveta ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL toveta OR CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
    * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "TYSaveLoadDialogController.h"

#include <foundation/Foundation.h>


// 原 Localizable.strings（Japanese）の SaveDateFormat
constexpr char kLocalizedSaveDateFormat[] = "%Y/%m/%d %H:%M";

// 原 -init
TYSaveLoadDialogController::TYSaveLoadDialogController() {
    dataDict = Dictionary();
    dataNum = 9;

    // SaveLoadDialog.nib 相当のレイアウトをコードで構築する
    window_ = make<Window>(Rect{Point{0.0, 0.0}, Size{260.0, 320.0}}, TitledWindowMask,
                           BackingStore::Buffered, false);

    tableView = make<TableView>(Rect{Point{10.0, 60.0}, Size{240.0, 240.0}});
    tableView->setDataSource(
        [this]() { return numberOfRowsInTableView(tableView.get()); },
        [this](int column) {
            std::vector<std::string> columnValues;
            columnValues.reserve(static_cast<size_t>(dataNum));
            const std::string identifier = (column == 0) ? "No" : "Date";
            for (int row = 0; row < dataNum; ++row) {
                columnValues.push_back(tableViewObjectValueForTableColumn(tableView.get(), identifier, row));
            }
            return columnValues;
        });
    tableView->setSelectHandler([this](int row) {
        selectedRow_ = row;
        tableViewSelectionDidChange(nullptr);
    });
    tableView->setDoubleAction([this] { doubleClick(this); });

    okButton = make<Button>(Rect{Point{130.0, 20.0}, Size{56.0, 24.0}});
    okButton->setTitle("OK");
    okButton->setEnabled(!loadMode);
    Ptr<Button> okRef = okButton;
    okButton->setTarget([this, okRef] { dialogOk(okRef.get()); });

    auto cancelButton = make<Button>(Rect{Point{194.0, 20.0}, Size{56.0, 24.0}});
    cancelButton->setTitle("キャンセル");
    Ptr<Button> cancelRef = cancelButton;
    cancelButton->setTarget([this, cancelRef] { dialogCancel(cancelRef.get()); });

    auto content = make<View>(Rect{Point{0.0, 0.0}, Size{260.0, 320.0}});
    content->addSubview(tableView);
    content->addSubview(okButton);
    content->addSubview(cancelButton);
    window_->setContentView(content);
}

TYSaveLoadDialogController::~TYSaveLoadDialogController() = default;

// 原 -dialogOk:
void TYSaveLoadDialogController::dialogOk(Object* sender) {
    (void)sender;
    selectedRow_ = tableView ? tableView->selectedRow() : 0;
    stopModalWithCode(DIALOG_OK);
}

// 原 -dialogCancel:
void TYSaveLoadDialogController::dialogCancel(Object* sender) {
    (void)sender;
    stopModalWithCode(DIALOG_CANCEL);
}

// 原 -doubleClick:
void TYSaveLoadDialogController::doubleClick(Object* sender) {
    (void)sender;
    if (okButton && okButton->isEnabled()) {
        dialogOk(this);
    }
}

// 原 -awakeFromNib（TableView の target/action を配線する）
void TYSaveLoadDialogController::awakeFromNib() {
    if (!tableView) return;
    tableView->setDoubleAction([this] { doubleClick(this); });
    tableView->setSelectHandler([this](int row) {
        selectedRow_ = row;
        tableViewSelectionDidChange(nullptr);
    });
}

// 原 -window
Window* TYSaveLoadDialogController::window() const { return window_.get(); }

// 原 -setTitle:
void TYSaveLoadDialogController::setTitle(const std::string& title) {
    if (window_) window_->setTitle(title);
}

// 原 -setNumber:
void TYSaveLoadDialogController::setNumber(int number) { dataNum = number; }

// 原 -setDate:number:
void TYSaveLoadDialogController::setDate(Date aDate, int number) {
    // 原実装は NSCalendarDate を辞書に保持し、表示時に書式化していた。
    // 移植後は同じ書式の文字列にして保持する（辞書は Value のみ保持できるため）。
    dataDict.setObjectForKey(Value(aDate.descriptionWithCalendarFormat(kLocalizedSaveDateFormat)),
                             std::to_string(number));
}

// 原 -setLoaded: / -isLoaded
void TYSaveLoadDialogController::setLoaded(bool aBool) { loaded = aBool; }

bool TYSaveLoadDialogController::isLoaded() const { return loaded; }

// 原 -number
int TYSaveLoadDialogController::number() const { return dataNum; }

// 原 -setLoadMode:
void TYSaveLoadDialogController::setLoadMode(bool aBool) { loadMode = aBool; }

// 原 -selectedRow
int TYSaveLoadDialogController::selectedRow() const { return selectedRow_; }

// 原 -numberOfRowsInTableView:
int TYSaveLoadDialogController::numberOfRowsInTableView(TableView* aTableView) {
    (void)aTableView;
    return dataNum;
}

// 原 -tableView:objectValueForTableColumn:row:
std::string TYSaveLoadDialogController::tableViewObjectValueForTableColumn(TableView* aTableView,
                                                                          const std::string& identifier,
                                                                          int row) {
    (void)aTableView;

    if (identifier == "No") {
        return std::to_string(row + 1);
    }
    if (identifier == "Date") {
        const Value data = dataDict.objectForKey(std::to_string(row + 1));
        if (data.isNone()) {
            return "No Data";
        }
        return data.stringValue();
    }
    return std::string();
}

// 原 -tableViewSelectionDidChange:
void TYSaveLoadDialogController::tableViewSelectionDidChange(Notification* aNotification) {
    (void)aNotification;

    if (!loadMode) {
        if (okButton) okButton->setEnabled(true);
        return;
    }

    // ロードモードでは、データが存在する行だけ OK を有効にする
    const int row = tableView ? tableView->selectedRow() : selectedRow_;
    const Value data = dataDict.objectForKey(std::to_string(row + 1));
    if (okButton) okButton->setEnabled(!data.isNone());
}

// 原 -orderFront:self 相当
bool TYSaveLoadDialogController::showWindow() {
    if (!window_) return false;
    window_->makeKeyAndOrderFront();
    Application::shared().addWindow(window_);
    return true;
}

// 原 -orderOut:self 相当
void TYSaveLoadDialogController::closeWindow() {
    if (window_) {
        window_->orderOut();
    }
}

