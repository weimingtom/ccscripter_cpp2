// =============================================================================
//  ty/TYExtVolumeController.cpp
//  移植元：source/TYExtVolumeController.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  原実装（source/TYExtVolumeController.m）は TYBGMVolumeController を継承し、
//  nib（ExtVolume.nib）の SESlider / VoiceSlider と 3 系統の既定音量を持つ。
//  mode_ext（NScripter の拡張モード）で BGM・ボイス・効果音の音量を個別に設定する。
// =============================================================================
//  移植メモ
//
//  * nib は使わず、3 系統（BGM / Voice / SE）のスライダーを持つダイアログを
//    コードで組む。基底クラスが 1 系統分のダイアログを作るので、ここでは
//      「基底の内容ビューを捨てて 3 系統用に組み直す」
//    という形で ExtVolume.nib 相当を再現する（BGMSlider はそのまま再利用する）。
//  * 基底のウインドウは TYBGMVolumeController.cpp が所有している。ここでは
//    BGMSlider->window() で同じウインドウを参照して組み替える
//    （ヘッダに window メンバが無いため）。
//  * 環境設定の保存は、原実装では delegate（TYMainController::closeBGMVolumeDialog:）が
//    mode_ext のとき TYVoiceVolumeEnviroment / TYSEVolumeEnviroment を書いていた。
//    移植後は確定（OK）時にこのパネルからも同じキー・同じ値で保存する。
// -----------------------------------------------------------------------------
#include "TYExtVolumeController.h"

#include <string>

#include "TYEnviroment.h"
#include "foundation/Log.h"
#include "platform/Controls.h"
#include "platform/Window.h"

namespace ty {

namespace {

// nib（ExtVolume.nib）の代わりにコードで組むダイアログの寸法
constexpr double kExtDialogWidth = 420.0;
constexpr double kExtDialogHeight = 230.0;

// ラベル代わりの編集不可テキストフィールド
Ptr<TextField> makeLabel(const std::string& text, Rect frame) {
    Ptr<TextField> field = make<TextField>(frame);
    field->setStringValue(text);
    field->setEditable(false);
    field->setSelectable(false);
    return field;
}

// 0.0〜1.0 に丸める
double clampVolume(float volume) {
    if (volume < 0.0f) {
        return 0.0;
    }
    if (volume > 1.0f) {
        return 1.0;
    }
    return static_cast<double>(volume);
}

// 環境設定から音量を読む（原 TYMainController::openBGMVolumeDialog: 相当）
float volumeFromEnviroment(const std::string& key, float defaultValue) {
    const Value value = TYEnviroment::objectForKey(Value(key));
    if (value.isNone()) {
        return defaultValue;
    }
    return value.floatValue();
}

}  // namespace

// 原 -init（nib をロード）。移植後は環境設定から BGM / ボイス / SE の音量を読む。
TYExtVolumeController::TYExtVolumeController()
    : TYExtVolumeController(1.0f, volumeFromEnviroment(TYBGMVolumeEnviroment, 1.0f), 1.0f,
                            volumeFromEnviroment(TYVoiceVolumeEnviroment, 1.0f), 1.0f,
                            volumeFromEnviroment(TYSEVolumeEnviroment, 1.0f)) {}

// 原 -(id)initWithDefaultBGMVolume:bgmVolume:defaultVoiceVolume:voiceVolume:
//                defaultSEVolume:seVolume:
TYExtVolumeController::TYExtVolumeController(float defBGMVol, float bgmVol, float defVoiceVol,
                                             float voiceVol, float defSEVol, float seVol)
    : TYBGMVolumeController(bgmVol) {
    defaultBGMVolume = defBGMVol;
    defaultVoiceVolume = defVoiceVol;
    defaultSEVolume = defSEVol;

    // 原 [NSBundle loadNibNamed:@"ExtVolume" owner:self];
    //  → 3 系統のスライダーを持つダイアログへ組み替える。
    Window* dialog = BGMSlider ? BGMSlider->window() : nullptr;
    if (dialog == nullptr) {
        ty::log("TYExtVolumeController: dialog is not built", LogLevel::Warning);
        return;
    }

    dialog->setTitle("Volume");
    dialog->setContentSize(makeSize(kExtDialogWidth, kExtDialogHeight));

    // 基底が組んだ 1 系統用のビュー木を捨てる前に、再利用する BGMSlider を
    // 親から外しておく（親の破棄より後に removeFromSuperview すると危険なため）。
    BGMSlider->removeFromSuperview();

    // 内容ビューを作り直す（旧ビュー木はここで破棄される）
    dialog->setContentView(
        make<View>(makeRect(0.0, 0.0, kExtDialogWidth, kExtDialogHeight)));
    Ptr<View> content = dialog->contentView();
    if (!content) {
        ty::log("TYExtVolumeController: can't create dialog content view", LogLevel::Warning);
        return;
    }

    // BGM（基底のスライダーを再利用し、位置だけ 3 段の最上段へ移す）
    content->addSubview(makeLabel("BGM Volume", makeRect(16.0, 186.0, 80.0, 20.0)));
    BGMSlider->setFrame(makeRect(100.0, 184.0, 300.0, 22.0));
    content->addSubview(BGMSlider);

    // Voice（原 IBOutlet VoiceSlider。原実装では変更時に何も通知しない）
    content->addSubview(makeLabel("Voice Volume", makeRect(16.0, 152.0, 80.0, 20.0)));
    VoiceSlider = make<Slider>(makeRect(100.0, 150.0, 300.0, 22.0));
    VoiceSlider->setMinValue(0.0);
    VoiceSlider->setMaxValue(1.0);
    VoiceSlider->setFloatValue(clampVolume(voiceVol));
    // 原実装は確定時に delegate がまとめて保存していた。移植後はパネル単体で
    // 完結できるよう、スライダー変更時にも同じキーへ保存する。
    VoiceSlider->setTarget([this] {
        TYEnviroment::setObject(Value(voiceVolume()), Value(TYVoiceVolumeEnviroment));
    });
    content->addSubview(VoiceSlider);

    // SE（原 IBOutlet SESlider）
    content->addSubview(makeLabel("SE Volume", makeRect(16.0, 118.0, 80.0, 20.0)));
    SESlider = make<Slider>(makeRect(100.0, 116.0, 300.0, 22.0));
    SESlider->setMinValue(0.0);
    SESlider->setMaxValue(1.0);
    SESlider->setFloatValue(clampVolume(seVol));
    SESlider->setTarget(
        [this] { TYEnviroment::setObject(Value(seVolume()), Value(TYSEVolumeEnviroment)); });
    content->addSubview(SESlider);

    // 原 -setDefault:
    Ptr<Button> defaultButton = make<Button>(makeRect(16.0, 8.0, 110.0, 24.0));
    defaultButton->setTitle("Set Default");
    defaultButton->setTarget([this] { setDefault(nullptr); });
    content->addSubview(defaultButton);

    // OK（原 TYMainController::closeBGMVolumeDialog: の mode_ext 側の保存も行う）
    Ptr<Button> okButton = make<Button>(makeRect(300.0, 8.0, 96.0, 24.0));
    okButton->setTitle("OK");
    okButton->setTarget([this] {
        TYEnviroment::setObject(Value(voiceVolume()), Value(TYVoiceVolumeEnviroment));
        TYEnviroment::setObject(Value(seVolume()), Value(TYSEVolumeEnviroment));
        dialogOK(nullptr);  // 基底が BGM 音量を保存してウインドウを閉じる
    });
    content->addSubview(okButton);
}

// 原 -dealloc（基底の dealloc がウインドウと BGMSlider を片付ける）
TYExtVolumeController::~TYExtVolumeController() {
    VoiceSlider.reset();
    SESlider.reset();
}

// 原 - (IBAction)setDefault:(id)sender
void TYExtVolumeController::setDefault(Object* sender) {
    (void)sender;

    // 原:
    //   [BGMSlider setFloatValue:defaultBGMVolume];
    //   [VoiceSlider setFloatValue:defaultVoiceVolume];
    //   [SESlider setFloatValue:defaultSEVolume];
    if (BGMSlider) {
        BGMSlider->setFloatValue(clampVolume(defaultBGMVolume));
    }
    if (VoiceSlider) {
        VoiceSlider->setFloatValue(clampVolume(defaultVoiceVolume));
    }
    if (SESlider) {
        SESlider->setFloatValue(clampVolume(defaultSEVolume));
    }
}

// 原 -(float)voiceVolume
float TYExtVolumeController::voiceVolume() const {
    // 原: return [VoiceSlider floatValue];
    return VoiceSlider ? static_cast<float>(VoiceSlider->floatValue()) : defaultVoiceVolume;
}

// 原 -(float)seVolume
float TYExtVolumeController::seVolume() const {
    // 原: return [SESlider floatValue];
    return SESlider ? static_cast<float>(SESlider->floatValue()) : defaultSEVolume;
}

}  // namespace ty
