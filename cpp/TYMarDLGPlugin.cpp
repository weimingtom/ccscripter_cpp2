// =============================================================================
//  ty/TYMarDLGPlugin.cpp
//  移植元：source/TYMarDLGPlugin.m
//
//  TYMarDLGPlugin.m
//  Tukuyomi
//
//  Created by toveta on Sun Aug 03 2003.
//  Copyright (c) 2003 toveta All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE FOR ANY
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
//  * 原実装は .bundle として動的ロードされ、-loadNibFile:externalNameTable:
//    withZone: で Sis3qDialog.nib を開いていた。移植後は静的プラグイン
//    （TYPlugin）なので、ダイアログの中身（4 つの入力欄と OK/Cancel）を
//    この .cpp でコード構築する（showWindow() が loadNibFile: の置き換え）。
//  * 引数 aStr は "姓/名/よみ/ニックネーム" の '/' 区切り。原実装は
//    FirstName → SecondName → KanaName → NickName の順に設定していたので
//    その順序を守る（3 要素しか無いスクリプトでも落ちないよう空文字で補う）。
//  * 原 -[NSApp runModalForWindow:] は Application::shared().runModalForWindow()。
//    無頭バックエンドは「すぐ NSOKButton で閉じる」ため、既定値のまま
//    returnCode=1 / "姓/名/よみ/ニックネーム" が返る。
//  * ダイアログのウインドウはヘッダにメンバが無い（nib の IBOutlet は
//    NSTextField 4 つだけ）ため、プラグインインスタンスごとにこのファイル内の
//    表で所有する。デストラクタで必ず破棄するのでリークしない。
// -----------------------------------------------------------------------------
#include "TYMarDLGPlugin.h"

#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "foundation/Log.h"
#include "foundation/StringUtil.h"
#include "platform/Application.h"
#include "platform/Controls.h"
#include "platform/Dialog.h"
#include "platform/View.h"
#include "platform/Window.h"

namespace ty {

namespace {

// Sis3qDialog.nib の代わりにコードで組むダイアログの寸法
constexpr double kDialogWidth = 420.0;
constexpr double kDialogHeight = 200.0;

// ダイアログのウインドウ所有者表（上記「移植メモ」参照）
using DialogWindowMap = std::map<const TYMarDLGPlugin*, Ptr<Window>>;

DialogWindowMap& dialogWindows() {
    static DialogWindowMap windows;
    return windows;
}

Ptr<Window> dialogWindow(const TYMarDLGPlugin* plugin) {
    const DialogWindowMap::const_iterator it = dialogWindows().find(plugin);
    return it == dialogWindows().end() ? Ptr<Window>() : it->second;
}

void setDialogWindow(const TYMarDLGPlugin* plugin, Ptr<Window> window) {
    if (window) {
        dialogWindows()[plugin] = std::move(window);
    } else {
        dialogWindows().erase(plugin);
    }
}

// ラベル代わりの編集不可テキストフィールド
Ptr<TextField> makeLabel(const std::string& text, Rect frame) {
    Ptr<TextField> field = make<TextField>(frame);
    field->setStringValue(text);
    field->setEditable(false);
    field->setSelectable(false);
    return field;
}

// 入力欄
Ptr<TextField> makeField(Rect frame) {
    Ptr<TextField> field = make<TextField>(frame);
    field->setEditable(true);
    field->setSelectable(true);
    return field;
}

// 入力欄の値を取り出す（未生成でも落ちないようにする）
std::string fieldValue(const Ptr<TextField>& field) {
    return field ? field->stringValue() : std::string();
}

// 入力欄の値を設定する（要素が足りない引数は空文字）
void setFieldValue(const Ptr<TextField>& field, const std::vector<std::string>& values, size_t index) {
    if (!field) {
        return;
    }
    field->setStringValue(index < values.size() ? values[index] : std::string());
}

}  // namespace

// 原 -init（nib は execPlugin の初回で読み込んでいた）
TYMarDLGPlugin::TYMarDLGPlugin() = default;

// 原 -dealloc
TYMarDLGPlugin::~TYMarDLGPlugin() {
    closeWindow();
    setDialogWindow(this, nullptr);
    FirstName.reset();
    KanaName.reset();
    NickName.reset();
    SecondName.reset();
}

// 原 -(void)execPlugin:(id<TYCCScripterProxy>)ccsProxy argment:(NSString*)aStr
void TYMarDLGPlugin::execPlugin(TYCCScripterProxy* ccsProxy, const std::string& aStr) {
    const std::vector<std::string> arguments = componentsSeparatedByString(aStr, "/");

    if (!loaded) {
        // 原: loaded = [[NSBundle bundleForClass:[self class]]
        //          loadNibFile:@"Sis3qDialog" externalNameTable:... withZone:NULL];
        loaded = showWindow();
    }

    // 原: 引数を 4 つの入力欄へ順に設定する。
    setFieldValue(FirstName, arguments, 0);
    setFieldValue(SecondName, arguments, 1);
    setFieldValue(KanaName, arguments, 2);
    setFieldValue(NickName, arguments, 3);

    Ptr<Window> window = dialogWindow(this);
    int result = NSCancelButton;
    if (window) {
        // 原: result = [NSApp runModalForWindow:[FirstName window]];
        result = Application::shared().runModalForWindow(window);
        // 原: [[FirstName window] orderOut:self];
        window->orderOut();
    } else {
        log("TYMarDLGPlugin: dialog is not built", LogLevel::Warning);
    }

    switch (result) {
        case NSOKButton: {
            const std::vector<std::string> values = {fieldValue(FirstName), fieldValue(SecondName),
                                                     fieldValue(KanaName), fieldValue(NickName)};
            if (ccsProxy) {
                // 原: [[NSArray arrayWithObjects:...] componentsJoinedByString:@"/"]
                ccsProxy->setRetunCode(1, componentsJoinedByString(values, "/"));
            }
            break;
        }
        default:
            if (ccsProxy) {
                ccsProxy->setRetunCode(0, aStr);
            }
            break;
    }
}

// 原 - (IBAction)dialogOK:(id)sender
void TYMarDLGPlugin::dialogOK(Object* sender) {
    (void)sender;  // 原: [NSApp stopModalWithCode:NSOKButton];
    stopModalWithCode(NSOKButton);
}

// 原 - (IBAction)dialogCancel:(id)sender
void TYMarDLGPlugin::dialogCancel(Object* sender) {
    (void)sender;  // 原: [NSApp stopModalWithCode:NSCancelButton];
    stopModalWithCode(NSCancelButton);
}

// 原 -[NSBundle loadNibFile:externalNameTable:withZone:]
//   nib の代わりにウインドウとコントロールをコードで構築し、表示する。
bool TYMarDLGPlugin::showWindow() {
    if (!dialogWindow(this)) {
        Ptr<Window> window =
            make<Window>(makeRect(0.0, 0.0, kDialogWidth, kDialogHeight),
                         static_cast<unsigned int>(TitledWindowMask | ClosableWindowMask));
        window->setTitle("お姉ちゃんの3乗");
        window->center();
        setDialogWindow(this, window);

        Ptr<View> content = window->contentView();
        if (!content) {
            log("TYMarDLGPlugin: can't create dialog content view", LogLevel::Warning);
            setDialogWindow(this, nullptr);
            return false;
        }

        // 行の並びは nib と同じ（姓 / 名 / よみ / ニックネーム）。
        content->addSubview(makeLabel("姓", makeRect(16.0, 152.0, 96.0, 20.0)));
        FirstName = makeField(makeRect(120.0, 152.0, 280.0, 22.0));
        content->addSubview(FirstName);

        content->addSubview(makeLabel("名", makeRect(16.0, 122.0, 96.0, 20.0)));
        SecondName = makeField(makeRect(120.0, 122.0, 280.0, 22.0));
        content->addSubview(SecondName);

        content->addSubview(makeLabel("よみ", makeRect(16.0, 92.0, 96.0, 20.0)));
        KanaName = makeField(makeRect(120.0, 92.0, 280.0, 22.0));
        content->addSubview(KanaName);

        content->addSubview(makeLabel("ニックネーム", makeRect(16.0, 62.0, 96.0, 20.0)));
        NickName = makeField(makeRect(120.0, 62.0, 280.0, 22.0));
        content->addSubview(NickName);

        // 原 -dialogOK: / -dialogCancel: をつなぐボタン。
        Ptr<Button> okButton = make<Button>(makeRect(204.0, 16.0, 96.0, 28.0));
        okButton->setTitle("OK");
        okButton->setTarget([this] { dialogOK(nullptr); });
        content->addSubview(okButton);

        Ptr<Button> cancelButton = make<Button>(makeRect(308.0, 16.0, 96.0, 28.0));
        cancelButton->setTitle("Cancel");
        cancelButton->setTarget([this] { dialogCancel(nullptr); });
        content->addSubview(cancelButton);
    }

    if (Ptr<Window> window = dialogWindow(this)) {
        window->orderFront();
        return true;
    }
    return false;
}

// 原 -[NSWindow orderOut:]
void TYMarDLGPlugin::closeWindow() {
    if (Ptr<Window> window = dialogWindow(this)) {
        window->orderOut();
    }
}

}  // namespace ty
