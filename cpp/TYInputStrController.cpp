// =============================================================================
//  ty/TYInputStrController.cpp
//  移植元：source/TYInputStrController.m
//
//  文字入力ダイアログ（InputStrDialog.nib 相当）。移植後は UI をコードで構築する。
//  入力の最大文字数チェックと全角チェックは原実装のまま。
// =============================================================================
#include "TYInputStrController.h"

#include "Foundation.h"

namespace ty {

// 原 +(id)dialog
Ptr<TYInputStrController> TYInputStrController::dialog() {
    return make<TYInputStrController>();
}

// 原 -init（nib ロードをコードでの UI 構築に置き換え）
TYInputStrController::TYInputStrController() {
    window = make<Window>(Rect{Point{0.0, 0.0}, Size{360.0, 140.0}}, TitledWindowMask,
                          BackingStore::Buffered, false);
    window->setTitle("入力");

    caption = make<TextField>(Rect{Point{20.0, 95.0}, Size{320.0, 24.0}});
    caption->setEditable(false);
    caption->setSelectable(false);

    input = make<TextField>(Rect{Point{20.0, 60.0}, Size{320.0, 24.0}});
    input->setEditable(true);

    okButton = make<Button>(Rect{Point{200.0, 20.0}, Size{64.0, 24.0}});
    okButton->setTitle("OK");
    okButton->setEnabled(false);
    okButton->setTarget([this] { dialogOk(okButton.get()); });

    auto cancelButton = make<Button>(Rect{Point{276.0, 20.0}, Size{64.0, 24.0}});
    cancelButton->setTitle("キャンセル");
    Ptr<Button> cancelButtonRef = cancelButton;
    cancelButton->setTarget([this, cancelButtonRef] { dialogCancel(cancelButtonRef.get()); });

    auto content = make<View>(Rect{Point{0.0, 0.0}, Size{360.0, 140.0}});
    content->addSubview(caption);
    content->addSubview(input);
    content->addSubview(okButton);
    content->addSubview(cancelButton);
    window->setContentView(content);

    // 原実装は NSNotificationCenter で input の textDidChange: を監視していた。
    // 移植後の TextField は状態モデルなので、入力変更は textDidChange() を直接呼ぶ。
}

// 原 -runModalCaption:length:notAscii:
int TYInputStrController::runModalCaption(const std::string& aStr, int aInt, bool aBool) {
    return runModalCaption(aStr, std::string(), aInt, aBool);
}

// 原 -runModalCaption:defaultStr:length:notAscii:
int TYInputStrController::runModalCaption(const std::string& aStr, const std::string& defStr,
                                          int aInt, bool aBool) {
    if (caption) caption->setStringValue(aStr);
    if (input) input->setStringValue(defStr);
    length = aInt;
    notAscii = aBool;
    beforeString = defStr;

    showWindow();
    return Application::shared().runModalForWindow(window);
}

// 原 -string
std::string TYInputStrController::string() const {
    return input ? input->stringValue() : std::string();
}

// 原 -textDidChange:
void TYInputStrController::textDidChange(Notification* aNotification) {
    (void)aNotification;
    if (!input) return;

    const std::string newStr = input->stringValue();

    // 最大文字数チェック（原実装は SJIS バイト長で判定）
    if (cSJISStringLength(newStr) > length) {
        beep();
        input->setStringValue(beforeString);
        return;
    }

    // 全角チェック（原実装: [newStr length]*2 != [newStr cStringLength]）
    if (notAscii) {
        if (charCount(newStr) * 2 != static_cast<int>(newStr.size())) {
            beep();
            input->setStringValue(beforeString);
            return;
        }
    }

    beforeString = newStr;

    // 入力チェック
    if (okButton) {
        okButton->setEnabled(!newStr.empty());
    }
}

// 原 -dialogOk:
void TYInputStrController::dialogOk(Object* sender) {
    (void)sender;
    closeWindow();
    stopModalWithCode(NSOKButton);
}

// 原 -dialogCancel:
void TYInputStrController::dialogCancel(Object* sender) {
    (void)sender;
    closeWindow();
    stopModalWithCode(NSCancelButton);
}

// 原 -dealloc（nib のオブジェクト解放は Ptr に任せる）
TYInputStrController::~TYInputStrController() = default;

// 原 -orderFront:self 相当
bool TYInputStrController::showWindow() {
    if (!window) return false;
    window->makeKeyAndOrderFront();
    Application::shared().addWindow(window);
    return true;
}

// 原 -orderOut:self 相当
void TYInputStrController::closeWindow() {
    if (window) {
        window->orderOut();
    }
}

}  // namespace ty
