// =============================================================================
//  ty/TYBGMVolumeController.cpp
//  移植元：source/TYBGMVolumeController.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  原実装（source/TYBGMVolumeController.m）は nib（BGMVolume.nib）をロードし、
//  IBOutlet NSSlider *BGMSlider と delegate（TYMainController）だけを持つ
//  小さなパネルコントローラだった。
// =============================================================================
//  移植メモ
//
//  * nib は使わず、ダイアログの中身（ウインドウ・スライダー・ボタン）をコードで組む。
//    アウトレット（BGMSlider）はヘッダのメンバにそのまま保持し、
//    ボタンは内容ビューのサブビューとして作る（ビュー木が所有する）。
//  * ヘッダには window メンバが無い（nib の IBOutlet は BGMSlider と delegate だけ）。
//    そのためダイアログのウインドウは、コントローラごとにこのファイル内の表で所有する。
//    デストラクタで必ず破棄するのでリークしない。
//    派生（TYExtVolumeController）は BGMSlider->window() で同じウインドウに触れる。
//  * -orderFront: / -orderOut: は showWindow() / closeWindow() に置き換えた。
//  * 環境設定（TYBGMVolumeEnviroment）の保存は、原実装では delegate
//    （TYMainController::closeBGMVolumeDialog:）が行っていた。移植後はパネル単体でも
//    同じキー・同じ値で保存する（delegate があれば従来どおり委譲もする）。
//  * 読み込み側（環境設定 → スライダー初期値）は、原実装では TYMainController が
//    値を読んで -initWithBGMVolume: に渡していた。移植ヘッダには既定コンストラクタが
//    あるため、そちらは環境設定から読む。
// -----------------------------------------------------------------------------
#include "TYBGMVolumeController.h"

#include <map>
#include <string>
#include <utility>

#include "TYEnviroment.h"
#include "TYMainController.h"
#include "foundation/Log.h"
#include "platform/Application.h"
#include "platform/Controls.h"
#include "platform/Dialog.h"
#include "platform/Window.h"

namespace ty {

namespace {

// nib（BGMVolume.nib）の代わりにコードで組むダイアログの寸法
constexpr double kDialogWidth = 420.0;
constexpr double kDialogHeight = 130.0;

// ダイアログのウインドウ所有者表（上記「移植メモ」参照）
using DialogWindowMap = std::map<const TYBGMVolumeController*, Ptr<Window>>;

DialogWindowMap& dialogWindows() {
    static DialogWindowMap windows;
    return windows;
}

Ptr<Window> dialogWindow(const TYBGMVolumeController* controller) {
    const DialogWindowMap::const_iterator it = dialogWindows().find(controller);
    return it == dialogWindows().end() ? Ptr<Window>() : it->second;
}

void setDialogWindow(const TYBGMVolumeController* controller, Ptr<Window> window) {
    if (window) {
        dialogWindows()[controller] = std::move(window);
    } else {
        dialogWindows().erase(controller);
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

// 0.0〜1.0 に丸める（環境設定に壊れた値が入っていても UI を壊さない）
double clampVolume(float volume) {
    if (volume < 0.0f) {
        return 0.0;
    }
    if (volume > 1.0f) {
        return 1.0;
    }
    return static_cast<double>(volume);
}

// 環境設定から音量を読む（原 TYMainController::openBGMVolumeDialog: 相当の読み出し）。
// キーが無い場合は既定値。
float volumeFromEnviroment(const std::string& key, float defaultValue) {
    const Value value = TYEnviroment::objectForKey(Value(key));
    if (value.isNone()) {
        return defaultValue;
    }
    return value.floatValue();
}

}  // namespace

// 原 -init（nib をロードし、音量は呼び出し側が渡していた）。
//  移植後は環境設定から読む（TYMainController が行っていた読み出しを内包する）。
TYBGMVolumeController::TYBGMVolumeController()
    : TYBGMVolumeController(volumeFromEnviroment(TYBGMVolumeEnviroment, 1.0f)) {}

// 原 -(id)initWithBGMVolume:(float)volume
TYBGMVolumeController::TYBGMVolumeController(float volume) {
    // 原 [NSBundle loadNibNamed:@"BGMVolume" owner:self];（nib の代わりにコードで構築）
    Ptr<Window> newWindow =
        make<Window>(makeRect(0.0, 0.0, kDialogWidth, kDialogHeight),
                     static_cast<unsigned int>(TitledWindowMask | ClosableWindowMask));
    newWindow->setTitle("BGM Volume");
    newWindow->center();
    setDialogWindow(this, newWindow);

    Ptr<View> content = newWindow->contentView();
    if (!content) {
        ty::log("TYBGMVolumeController: can't create dialog content view", LogLevel::Warning);
        return;
    }

    content->addSubview(makeLabel("BGM Volume", makeRect(16.0, 86.0, 80.0, 20.0)));

    BGMSlider = make<Slider>(makeRect(100.0, 84.0, 300.0, 22.0));
    BGMSlider->setMinValue(0.0);
    BGMSlider->setMaxValue(1.0);
    // 原 [BGMSlider setFloatValue:volume];
    BGMSlider->setFloatValue(clampVolume(volume));
    // スライダーの連続アクション（原 -changeBGMVolume:）を配線する
    BGMSlider->setTarget([this] { changeBGMVolume(BGMSlider.get()); });
    content->addSubview(BGMSlider);

    // 原 -dialogOK:（sender のウインドウを閉じてモーダルを終える）
    Ptr<Button> okButton = make<Button>(makeRect(300.0, 8.0, 96.0, 24.0));
    okButton->setTitle("OK");
    okButton->setTarget([this] { dialogOK(nullptr); });
    content->addSubview(okButton);
}

// 原 -dealloc
TYBGMVolumeController::~TYBGMVolumeController() {
    Ptr<Window> oldWindow = dialogWindow(this);
    if (oldWindow) {
        oldWindow->orderOut();
        setDialogWindow(this, nullptr);
    }
    BGMSlider.reset();
    delegate = nullptr;
}

// 原 - (IBAction)changeBGMVolume:(id)sender
void TYBGMVolumeController::changeBGMVolume(Object* sender) {
    // 原: [delegate changeBGMVolume:sender];
    //   delegate（TYMainController）は [sender floatValue] で BGMVolume を更新する。
    if (delegate) {
        delegate->changeBGMVolume(sender);
    }

    // 原 TYMainController::closeBGMVolumeDialog: が保存していたキーへ、
    // パネル単体でも同じ値を書く。
    if (BGMSlider) {
        TYEnviroment::setObject(Value(BGMSlider->floatValue()), Value(TYBGMVolumeEnviroment));
    }
}

// 原 - (IBAction)dialogOK:(id)sender
void TYBGMVolumeController::dialogOK(Object* sender) {
    // 原:
    //   [[sender window] orderOut:self];
    //   [[NSApplication sharedApplication] stopModalWithCode:NSOKButton];
    Window* targetWindow = nullptr;
    if (sender != nullptr) {
        if (View* view = dynamic_cast<View*>(sender)) {
            targetWindow = view->window();
        }
    }
    if (targetWindow == nullptr) {
        targetWindow = dialogWindow(this).get();
    }
    if (targetWindow != nullptr) {
        targetWindow->orderOut();
    }

    // 原 TYMainController::closeBGMVolumeDialog: 相当（確定時の音量保存）
    if (BGMSlider) {
        TYEnviroment::setObject(Value(BGMSlider->floatValue()), Value(TYBGMVolumeEnviroment));
    }

    stopModalWithCode(NSOKButton);
}

// 原 -(void)setDelegate:(id)aObj
void TYBGMVolumeController::setDelegate(TYMainController* aObj) { delegate = aObj; }

// 原 -(void)showDialog
void TYBGMVolumeController::showDialog() {
    Ptr<Window> dialog = dialogWindow(this);
    if (!dialog) {
        ty::log("TYBGMVolumeController: dialog is not built", LogLevel::Warning);
        return;
    }

    // 原: [[NSApplication sharedApplication] runModalForWindow:[BGMSlider window]];
    dialog->orderFront();
    Application::shared().runModalForWindow(dialog);
}

// 原 -(void)setBGMVolume:(float)volume
void TYBGMVolumeController::setBGMVolume(float volume) {
    if (BGMSlider) {
        BGMSlider->setFloatValue(clampVolume(volume));
    }
}

// 原 -orderFront:self の置き換え
bool TYBGMVolumeController::showWindow() {
    Ptr<Window> dialog = dialogWindow(this);
    if (!dialog) {
        return false;
    }
    dialog->makeKeyAndOrderFront();
    return true;
}

// 原 -orderOut:self の置き換え
void TYBGMVolumeController::closeWindow() {
    Ptr<Window> dialog = dialogWindow(this);
    if (dialog) {
        dialog->orderOut();
    }
}

}  // namespace ty
