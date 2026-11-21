// =============================================================================
//  ty/TYAudioPathController.cpp
//  移植元：source/TYAudioPathController.m
//
//  TYAudioPathController.m
//  Tukuyomi
//
//  Created by toveta on Sat Jan 19 2002.
//  Copyright (c) 2001 toveta All rights reserved.
// =============================================================================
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
// -----------------------------------------------------------------------------
//  移植メモ
//
//  * nib（AudioPath.nib）は使わず、ダイアログの中身をコードで組む。
//    アウトレット（window / directory / filename / errorField）は
//    ヘッダのメンバにそのまま保持し、ボタンは内容ビューのサブビューとして作る。
//    （ボタン用のメンバはヘッダに無いため、ビュー木が所有する）
//  * -orderFront: / -orderOut: は showWindow() / closeWindow() に置き換えた。
//  * パスの検証は原実装のまま:
//      - ファイル名が空でないこと
//      - ファイル名に '*'（ワイルドカード）が含まれること
//    BGM 検索パスは「/path/bgm*.mp3」のようなテンプレートなので実在検査はしない。
//  * 環境設定への保存は、原実装では delegate（TYMainController::changeAudioPath:）が
//    行っていた。移植後はこのパネル単体でも同じキー・同じ値で保存する
//    （delegate があれば従来どおり委譲もする。値が同一なので二重保存は無害）。
// -----------------------------------------------------------------------------
#include "TYAudioPathController.h"

#include <string>

#include "TYEnviroment.h"
#include "TYMainController.h"
#include "foundation/Log.h"
#include "foundation/Scanner.h"
#include "foundation/StringUtil.h"
#include "platform/Application.h"
#include "platform/Controls.h"
#include "platform/Dialog.h"
#include "platform/Window.h"

namespace ty {

namespace {

// nib の代わりにコードで組むダイアログの寸法
constexpr double kDialogWidth = 480.0;
constexpr double kDialogHeight = 150.0;

// ラベル代わりの編集不可テキストフィールド
Ptr<TextField> makeLabel(const std::string& text, Rect frame) {
    Ptr<TextField> field = make<TextField>(frame);
    field->setStringValue(text);
    field->setEditable(false);
    field->setSelectable(false);
    return field;
}

}  // namespace

// 原 -init（nib をロードしていた）。移植後はコードで UI モデルを構築する。
TYAudioPathController::TYAudioPathController() {
    window = make<Window>(makeRect(0.0, 0.0, kDialogWidth, kDialogHeight),
                          static_cast<unsigned int>(TitledWindowMask | ClosableWindowMask));
    window->setTitle("Audio Path");
    window->center();

    Ptr<View> content = window->contentView();
    if (!content) {
        ty::log("TYAudioPathController: can't create dialog content view", LogLevel::Warning);
        return;
    }

    // ディレクトリ
    content->addSubview(makeLabel("Directory", makeRect(16.0, 96.0, 72.0, 20.0)));
    directory = make<TextField>(makeRect(96.0, 94.0, 360.0, 22.0));
    directory->setEditable(true);
    content->addSubview(directory);

    // ファイル名（'*' を含むテンプレート）
    content->addSubview(makeLabel("File name", makeRect(16.0, 66.0, 72.0, 20.0)));
    filename = make<TextField>(makeRect(96.0, 64.0, 360.0, 22.0));
    filename->setEditable(true);
    content->addSubview(filename);

    // ディレクトリ選択（原 -selectDirectory:）
    Ptr<Button> selectButton = make<Button>(makeRect(16.0, 34.0, 110.0, 24.0));
    selectButton->setTitle("Select Folder...");
    selectButton->setTarget([this] { selectDirectory(nullptr); });
    content->addSubview(selectButton);

    // エラー表示欄（原 IBOutlet errorField）
    errorField = makeLabel("", makeRect(136.0, 36.0, 320.0, 20.0));
    content->addSubview(errorField);

    // 既定値へ戻す（原 -restoreDefault:）
    Ptr<Button> defaultButton = make<Button>(makeRect(16.0, 8.0, 110.0, 24.0));
    defaultButton->setTitle("Restore Default");
    defaultButton->setTarget([this] { restoreDefault(nullptr); });
    content->addSubview(defaultButton);

    // キャンセル（原 -dialogCancel:）
    Ptr<Button> cancelButton = make<Button>(makeRect(250.0, 8.0, 100.0, 24.0));
    cancelButton->setTitle("Cancel");
    cancelButton->setTarget([this] { dialogCancel(nullptr); });
    content->addSubview(cancelButton);

    // OK（原 -dialogOk:）
    Ptr<Button> okButton = make<Button>(makeRect(362.0, 8.0, 96.0, 24.0));
    okButton->setTitle("OK");
    okButton->setTarget([this] { dialogOk(nullptr); });
    content->addSubview(okButton);
}

// 原 -dealloc
TYAudioPathController::~TYAudioPathController() {
    // window / directory / filename / errorField は Ptr が所有しているので
    // ここで自動的に破棄される（原実装の release に相当）。
    // ボタンの action は this を掴んでいるが、ビュー木ごと破棄されるため
    // 破棄後に呼ばれることはない。
    if (window) {
        window->orderOut();
    }
    window.reset();
    directory.reset();
    filename.reset();
    errorField.reset();
    delegate = nullptr;
    defaultPath.clear();
    initPath.clear();
}

// 原 -(IBAction)dialogOk:(id)sender
void TYAudioPathController::dialogOk(Object* sender) {
    (void)sender;

    if (!directory || !filename || !errorField) {
        ty::log("TYAudioPathController: dialog is not built", LogLevel::Warning);
        return;
    }

    // 原: fn = [filename stringValue];
    const std::string fn = filename->stringValue();

    // 原: if([fn length]==0) { NSBeep(); [errorField setStringValue:
    //         NSLocalizedString(@"Please be sure to input a file name.", ...)]; return; }
    if (charCount(fn) == 0) {
        beep();
        errorField->setStringValue("Please be sure to input a file name.");
        return;
    }

    // 原:
    //   scanner = [NSScanner scannerWithString:fn];
    //   [scanner scanUpToString:@"*" intoString:NULL];
    //   if([scanner isAtEnd]) { NSBeep(); ... }
    Scanner scanner(fn);
    scanner.scanUpToString("*", nullptr);
    if (scanner.isAtEnd()) {
        beep();
        errorField->setStringValue("An asterisk is required for a file name.");
        return;
    }

    // 原: path = [[directory stringValue] stringByAppendingPathComponent:fn];
    const std::string path = stringByAppendingPathComponent(directory->stringValue(), fn);

    changeAudioPath(path);

    // 原: [window orderOut:self];
    closeWindow();
}

// 原 -(IBAction)dialogCancel:(id)sender
void TYAudioPathController::dialogCancel(Object* sender) {
    (void)sender;

    // 原: [window orderOut:self];
    closeWindow();
}

// 原 -(IBAction)restoreDefault:(id)sender
void TYAudioPathController::restoreDefault(Object* sender) {
    (void)sender;

    if (!directory || !filename) {
        return;
    }

    // 原:
    //   dir = [defaultPath stringByDeletingLastPathComponent];
    //   file = [defaultPath lastPathComponent];
    const std::string dir = deletingLastPathComponent(defaultPath);
    const std::string file = lastPathComponent(defaultPath);

    directory->setStringValue(dir);
    filename->setStringValue(file);
}

// 原 -(IBAction)selectDirectory:(id)sender
void TYAudioPathController::selectDirectory(Object* sender) {
    (void)sender;

    if (!directory) {
        return;
    }

    // 原:
    //   NSOpenPanel *op = [NSOpenPanel openPanel];
    //   [op setCanChooseDirectories:YES]; [op setCanChooseFiles:NO];
    //   stat = [op runModalForDirectory:[directory stringValue] file:nil types:nil];
    //   if(stat==NSOKButton) [directory setStringValue:[op filename]];
    FilePanel panel;
    panel.setTitle("Select Audio Directory");
    panel.setCanChooseDirectories(true);
    panel.setCanChooseFiles(false);
    panel.setDirectory(directory->stringValue());

    if (panel.runModal() == NSOKButton) {
        const std::string selected = panel.filename();
        if (!selected.empty()) {
            directory->setStringValue(selected);
        }
    }
}

// 原 -(void)openWithPath:(NSString*)aPath defaultPath:(NSString*)defPath
void TYAudioPathController::openWithPath(const std::string& aPath, const std::string& defPath) {
    defaultPath = defPath;
    initPath = aPath;

    if (directory) {
        directory->setStringValue(deletingLastPathComponent(initPath));
    }
    if (filename) {
        filename->setStringValue(lastPathComponent(initPath));
    }
    if (errorField) {
        errorField->setStringValue(std::string());
    }

    // 原: [window orderFront:self];
    if (window) {
        window->orderFront();
    }
}

// 原 -(void)setDelegate:(id)aObject
void TYAudioPathController::setDelegate(TYMainController* aObject) { delegate = aObject; }

// 原 -(void)changeAudioPath:(NSString*)aPath（delegate implementation）
void TYAudioPathController::changeAudioPath(const std::string& aPath) {
    // 原実装では delegate が TYEnviroment へ保存していた（TYAudioFilePathEnviroment）。
    // 移植後はパネル単体でも同じキーへ保存する。
    TYEnviroment::setObject(Value(aPath), Value(TYAudioFilePathEnviroment));

    if (delegate) {
        delegate->changeAudioPath(aPath);
    }
}

// 原 -orderFront:self の置き換え
bool TYAudioPathController::showWindow() {
    if (!window) {
        return false;
    }
    window->makeKeyAndOrderFront();
    return true;
}

// 原 -orderOut:self の置き換え
void TYAudioPathController::closeWindow() {
    if (window) {
        window->orderOut();
    }
}

}  // namespace ty
