//
//  TYSaveLoadDialogController.h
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

#pragma once //TY_TYSAVELOADDIALOGCONTROLLER_H

#include <cocoa/Cocoa.h>

// TableViewのデータソース、ダイアログのController、セーブデータの管理オブジェクト、の３つの役割を持つ。
class TYSaveLoadDialogController : public Object {
protected:
    Ptr<Window> window_;
    Ptr<TableView> tableView;
    Ptr<Button> okButton;
    
    Dictionary dataDict;
    int dataNum = 9;
    int selectedRow_ = 0;
    bool loaded = false;
    bool loadMode = false;
public:
    void dialogOk(Object* sender);
    void dialogCancel(Object* sender);
    void doubleClick(Object* sender);

    Window* window() const;
    void setTitle(const std::string& title);
    void setNumber(int number);
    int number() const;
    void setDate(Date aDate, int number);
    void setLoaded(bool aBool);
    bool isLoaded() const;
    void setLoadMode(bool aBool);
    int selectedRow() const;















    void awakeFromNib();
    int numberOfRowsInTableView(TableView* aTableView);
    std::string tableViewObjectValueForTableColumn(TableView* aTableView, const std::string& identifier, int row);
    void tableViewSelectionDidChange(Notification* aNotification);
    bool showWindow();
    void closeWindow();
    TYSaveLoadDialogController();
    ~TYSaveLoadDialogController() override;
    std::string className() const override { return "TYSaveLoadDialogController"; }
};

inline constexpr int DIALOG_OK = 128;
inline constexpr int DIALOG_CANCEL = 129;
