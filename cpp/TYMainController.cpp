// =============================================================================
//  ty/TYMainController.cpp
//  移植元：source/TYMainController.m
//  著作権表示は cpp/COPYRIGHT.txt（原 COPYRIGHT.txt / TYMainController.m の
//  BSD ライセンス条項）を参照。
//
//  TYMainController.m
//  Tukuyomi
//
//  Created by toveta on Tue Sep 25 2001.
//  Copyright (c) 2001 toveta. All rights reserved.
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions
//  are met:
//  1. Redistributions of source code must retain the above copyright
//     notice, this list of conditions and the following disclaimer.
//  2. Redistributions in binary form must reproduce the above copyright
//     notice, this list of conditions and the following disclaimer in the
//     documentation and/or other materials provided with the distribution.
//
//  THIS SOFTWARE IS PROVIDED BY toveta ``AS IS'' AND ANY EXPRESS OR
//  IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
//  OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
//  IN NO EVENT SHALL toveta OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
//  INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
//  (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
//  LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
//  ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
//  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
//  THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
// =============================================================================
// -----------------------------------------------------------------------------
//  移植メモ（原実装との差異はここに集約する）
//
//  * nib（MainMenu.nib）は移植しない。原実装は IBOutlet（MainMenu / MainView /
//    MainWindow / FullScrrenWindow / SpeedMenu / SkipMenu / NScrMenu /
//    ContextMenu）を nib から受け取っていたが、移植後はコンストラクタで
//    Window / View / Menu のモデルをコードで構築して同じアウトレットに入れる。
//    （移植ガイド §7「Nib 界面改为代码构建」）
//
//  * 原 -init は nib ロード後に呼ばれ、+controller はそのインスタンスを返して
//    いた。移植後は +controller が最初の呼び出しでインスタンスを生成し、
//    ファイル内の Ptr（アプリ所有相当）でプロセス終了まで保持する。
//
//  * ScriptEngine / StageManager は原実装では alloc 後に retain し続ける
//    （実質シングルトン）ため、ヘッダでは非所有ポインタになっている。
//    移植後はファイル内の Ptr（gScriptEngineOwner / gStageManagerOwner）が
//    所有し、メンバには生ポインタを入れる。
//
//  * セーブデータは原実装の NSArchiver（バイナリ書庫）ではなく
//    XML プロパティリスト（writePlistFile / parsePlistFile）で保存する。
//    TYSaveDataCoding の受け渡しは SaveDataDictionary を経由する。
//    日付は NSCalendarDate ではなく "%Y/%m/%d %H:%M" の文字列で保存し、
//    ty_savetime はそれを sscanf で分解する（原 .msav とは非互換。既知の差異）。
//
//  * BGMView（NSMovieView）は移植後 Ptr<MoviePlayer> bgmMovie が受け持つ。
//    QuickTime の直接操作（qtMovie / gMyTimer / MoviesTask）は不要なので
//    idleTimer: は何もしない（メンバはヘッダどおり残す）。
//
//  * playWaveSound: の「10.3 の NSSound が Thread Safe でないバグ対策」の
//    遅延 autorelease は、移植後は Ptr の再代入で即座に解放されるため不要。
//
//  * ty_getmousepos: は [NSEvent mouseLocation] の代わりに、move_mouse: で
//    受け取った最新のビュー座標を使う（プラットフォーム抽象にマウス位置の
//    問い合わせが無いため）。
//
//  * 右クリックメニューのレイアウト辞書は Value に Color を載せられないため、
//    色は HTML 形式の文字列（"#rrggbb"）で保持する。
// -----------------------------------------------------------------------------
#include "TYMainController.h"

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

#include "TYAudioPathController.h"
#include "TYAutoModeController.h"
#include "TYBGMVolumeController.h"
#include "TYCCSProxy.h"
#include "TYCellImage.h"
#include "TYConstStringArgment.h"
#include "TYDigitArgment.h"
#include "TYEnviroment.h"
#include "TYEraseModeView.h"
#include "TYExtVolumeController.h"
#include "TYFullScreenContentView.h"
#include "TYFullScreenWindow.h"
#include "TYImageUtil.h"
#include "TYLookbackView.h"
#include "TYMiscUtil.h"
#include "TYMovieControllerView.h"
#include "TYPreferencePanelController.h"
#include "TYResourceServer.h"
#include "TYRootMenuView.h"
#include "TYSaveLoadManager.h"
#include "TYSaveLoadMenuView.h"
#include "TYScreenManager.h"
#include "TYScriptEngine.h"
#include "TYSoundController.h"
#include "TYStageManager.h"
#include "TYVisualNovelView.h"
#include "TYWave2Aiff.h"
#include "TYYesNoMenuView.h"
#include "foundation/Plist.h"
#include "foundation/Scheduler.h"
#include "foundation/TextLayout.h"  // NSForegroundColorAttributeName
#include "platform/Application.h"
#include "platform/Dialog.h"
#include "platform/Movie.h"

namespace ty {

// =============================================================================
// 定数（原ファイル先頭の static / NSString* const）
// =============================================================================

// 原 static NSString* const INSTANT_WAVE_PATH_FORMAT=@"wav/%@.wav";
namespace {
constexpr char INSTANT_WAVE_PATH_FORMAT[] = "wav/%@.wav";

// 原 [NSString stringWithFormat:INSTANT_WAVE_PATH_FORMAT, arg] 相当。
std::string instantWavePath(const std::string& name) {
    std::string result = INSTANT_WAVE_PATH_FORMAT;
    const size_t found = result.find("%@");
    if (found != std::string::npos) result.replace(found, 2, name);
    return result;
}
}  // namespace

const std::string TYRMenuFontSize = "TYRMenuFontSize";
const std::string TYRMenuFontPitchSize = "TYRMenuFontPitchSize";
const std::string TYRMenuShadowed = "TYRMenuShadowed";
const std::string TYRMenuBold = "TYRMenuBold";
const std::string TYRMenuBGColor = "TYRMenuBGColor";
const std::string TYRMenuSelectColor = "TYRMenuSelectColor";
const std::string TYRMenuNoSelectColor = "TYRMenuNoSelectColor";
const std::string TYRMenuNoDataColor = "TYRMenuNoDataColor";

const std::string TYVoicePlayNotification = "TYVoicePlayNotification";

namespace {

// 原 NSOnState / NSOffState（NSMenuItem / NSControl のチェック状態）
constexpr int NSOnState = 1;
constexpr int NSOffState = 0;

// 原 static id controller;（nib のオーナーとして生成された唯一のインスタンス）
TYMainController* gController = nullptr;

// 原実装の「alloc して retain し続ける」に相当する所有者。
// （ヘッダの ScriptEngine / StageManager は非所有の生ポインタ）
//
// 破棄順の都合で「関数ローカル static」にしてある。名前空間スコープの static は
// プログラム開始時に初期化されるため終了時には最も遅く破棄され、
// NotificationCenter / Application（いずれも main 中に生成される）より後に
// 破棄されてしまう。関数ローカル static なら「初回利用時＝依存先の生成後」に
// 初期化されるので、逆順破棄により依存先より先に片付く。
Ptr<TYMainController>& controllerOwner() {
    static Ptr<TYMainController> owner;
    return owner;
}
Ptr<TYScriptEngine>& scriptEngineOwner() {
    static Ptr<TYScriptEngine> owner;
    return owner;
}
Ptr<TYStageManager>& stageManagerOwner() {
    static Ptr<TYStageManager> owner;
    return owner;
}

// 原 -ty_getmousepos: の [NSEvent mouseLocation] の代わり。
// move_mouse: が受け取った最新のビュー座標（MainView ローカル）を保持する。
Point gLastMouseLocation = zeroPoint();

// 原 -endPlayMovie の
//   [NSObject cancelPreviousPerformRequestsWithTarget:self
//                                             selector:@selector(endCheckMovie) object:nil]
// に相当する、ムービー終了チェックだけを個別に取り消すためのトークン。
TimerToken gMovieEndCheckToken = 0;

// 原 [self resetGame:[NSNull null]] の「NSNull を sender として渡す」を表す
// ためのダミーオブジェクト（ty_systemcall の "resetdlg" 用）。
// resetGame: は sender がメニュー項目（-tag を持つ）かどうかで分岐していた。
Object sNullSender;

// 原 Localizable.strings（Japanese.lproj）の該当エントリ
constexpr char kLocalizedChooseDirectory[] = "ゲームのディレクトリを選択";
constexpr char kLocalizedDoSomething[] = "何とかしてください";
constexpr char kLocalizedNoScript[] = "0.txtもnscript.datもありません。";
constexpr char kLocalizedAutoMode[] = "オートモード...";
constexpr char kLocalizedKidokuSkip[] = "既読スキップ";
constexpr char kLocalizedMayIReset[] = "タイトル画面に戻ります。よろしいですか？";
constexpr char kLocalizedResetGame[] = "リセット確認";
constexpr char kLocalizedMayISave[] = "%@をセーブします。よろしいですか？";
constexpr char kLocalizedMayILoad[] = "%@をロードします。よろしいですか？";
constexpr char kLocalizedScriptVersion[] = "バージョン情報";
constexpr char kLocalizedDebugInfo[] = "Debug Infomation";
constexpr char kLocalizedEnd[] = "終了";

// メニュー項目のタイトル（原 nib の MainMenu 相当）
constexpr char kMenuTitleNScr[] = "NScr";
constexpr char kMenuTitleSpeed[] = "Speed";
constexpr char kMenuTitleSave[] = "セーブ";
constexpr char kMenuTitleLoad[] = "ロード";
constexpr char kMenuTitleLookback[] = "回想";
constexpr char kMenuTitleEraseWindow[] = "テキスト消去";
constexpr char kMenuTitleReset[] = "リセット";
constexpr char kMenuTitlePreference[] = "環境設定";
constexpr char kMenuTitleAudioPath[] = "オーディオパス";
constexpr char kMenuTitleBGMVolume[] = "BGM音量";
constexpr char kMenuTitleVersion[] = "バージョン情報";

// 原 nib の SpeedMenu はテキストスピードの選択項目を持っていた。
// 既定の defaultSpeed（TYStageManager）は 3 段階で、既定の userTextSpeed は
// 2 番目（20）なので、その項目を選択状態にする。
constexpr int kTextSpeedCount = 3;
constexpr int kDefaultTextSpeedTag = 1;
constexpr char kTextSpeedTitles[kTextSpeedCount][16] = {"速い", "普通", "遅い"};

// -----------------------------------------------------------------------------
// ローカルヘルパ
// -----------------------------------------------------------------------------

// 引数オブジェクトを素のテキストとして取り出す。
// 原コードは「NSString でも TYArgment でも同じメッセージが通る」前提だった。
// 数値系の引数に stringObj を送ると例外になるため、必ず型で分岐する。
std::string argmentText(const ArgmentPtr& argment) {
    if (!argment) return std::string();
    switch (argment->argType()) {
        case TYConstStringArgType:
        case TYStringVarArgType:
        case TYFchkArgType:
        case TYAliasArgType:
            return argment->stringObj();
        case TYDigitArgType:
        case TYIntVarArgType:
        default:
            return argment->intNumber().stringValue();
    }
}

// -----------------------------------------------------------------------------
// コマンド引数の読み出しヘルパ。
//   原コードの
//       [ [ engine getValueOfArgment:[ argments objectAtIndex:i ] ] intValue ]
//       [ engine getStringOfArgment:[ argments objectAtIndex:i ] ]
//   をそのまま移植しつつ、引数不足では範囲外アクセスしないようにする
//   （原実装は例外で落ちていた）。
// -----------------------------------------------------------------------------
class Args {
public:
    Args(TYScriptEngine* engine, const Argments& argments, const char* commandName)
        : engine_(engine), argments_(argments), commandName_(commandName) {}

    size_t count() const { return argments_.count(); }

    bool has(int index) const {
        return index >= 0 && static_cast<size_t>(index) < argments_.count();
    }

    // 原 [engine getValueOfArgment:[argments objectAtIndex:index]]
    Value value(int index) const {
        if (!has(index)) {
            reportMissing(index);
            return Value(0);
        }
        if (const ArgmentPtr argment = argmentAt(argments_, index)) {
            if (engine_) return engine_->getValueOfArgment(argment);
            return argment->intNumber();
        }
        // 引数オブジェクトではなく素の Value が入っている場合
        // （メニューや TYMainController 自身が組み立てた argments）
        return argments_.objectAtIndex(static_cast<size_t>(index));
    }

    int intValue(int index) const { return value(index).intValue(); }

    // 原 [engine getStringOfArgment:[argments objectAtIndex:index]]
    std::string string(int index) const {
        if (!has(index)) {
            reportMissing(index);
            return std::string();
        }
        if (const ArgmentPtr argment = argmentAt(argments_, index)) {
            if (engine_) return engine_->getStringOfArgment(argment);
            return argmentText(argment);
        }
        return argments_.objectAtIndex(static_cast<size_t>(index)).stringValue();
    }

    // 原 [ [ argments objectAtIndex:index ] … ]（変数展開しない素の値）
    std::string raw(int index) const {
        if (!has(index)) {
            reportMissing(index);
            return std::string();
        }
        if (const ArgmentPtr argment = argmentAt(argments_, index)) {
            return argmentText(argment);
        }
        return argments_.objectAtIndex(static_cast<size_t>(index)).stringValue();
    }

private:
    // 原実装は objectAtIndex: の範囲外で例外になっていた。移植後はログを残す。
    void reportMissing(int index) const {
        ty::logf("ty_%s: argument %d is missing", commandName_, index);
    }

    TYScriptEngine* engine_ = nullptr;
    const Argments& argments_;
    const char* commandName_ = "";
};

// Dictionary の実体コピー。
// 移植後の Dictionary は「コピー＝エイリアス」（原 NSMutableDictionary の
// ポインタ代入と同じ）なので、属性辞書を書き換えたい場合は明示的に
// 別ボディを作る必要がある（原 -mutableCopy 相当）。
Dictionary copyDictionary(const Dictionary& source) {
    Dictionary result = Dictionary::dictionaryWithCapacity(source.count());
    for (const auto& kv : source) result.setObjectForKey(kv.second, kv.first);
    return result;
}

// 原 NSString stringWithFormat: の "%@" 1 個だけを置換する簡易版。
std::string formatWithOneObject(const std::string& formatString, const std::string& object) {
    const size_t found = formatString.find("%@");
    if (found == std::string::npos) return formatString;
    std::string result = formatString;
    result.replace(found, 2, object);
    return result;
}

// sender がメニュー項目か（原 -respondsToSelector:@selector(tag:) 相当）
MenuItem* menuItemOf(Object* sender) { return dynamic_cast<MenuItem*>(sender); }

// 原 IBOutlet は id だったため TYFullScreenWindow 固有の -setLevelToFront /
// -setLevelToNormal をそのまま呼べた。移植後のヘッダでは Ptr<Window> なので、
// 実体が TYFullScreenWindow のときだけ派生型へ変換して呼ぶ。
TYFullScreenWindow* fullScreenWindowOf(Window* window) {
    return dynamic_cast<TYFullScreenWindow*>(window);
}

}  // namespace

// =============================================================================
//  生成・ライフサイクル
// =============================================================================

// 原 +(id)controller
//   nib のオーナーとして生成された唯一のインスタンスを返していた。
//   移植後はコードで UI を構築するため、最初の呼び出しで生成する。
TYMainController* TYMainController::controller() {
    if (gController == nullptr) {
        // 原実装ではアプリ（NSApplicationMain）が nib 経由で所有していた。
        // 移植後は関数ローカル static の Ptr がプロセス終了まで所有する。
        Ptr<TYMainController> instance = make<TYMainController>();
        controllerOwner() = instance;
        gController = instance.get();
    }
    return gController;
}

// 原 - (id)init
TYMainController::TYMainController() {
    gController = this;

    // ---- 状態の初期化（原 -init と nib の初期値） ---------------------------
    usingDirectWaveCannelSet = Set();
    rightMenuItemArray = Array();
    rightMenuLayout = Dictionary::dictionaryWithCapacity(8);
    lookbackBtn = Array();
    BGMVolume = 1.0f;
    defBGMVol = 1.0f;
    defVoiceVol = 1.0f;
    defSEVol = 1.0f;
    voiceVol = 0;
    seVol = 0;
    autoclickTimer_ = 0;
    TYStatus = TYScriptRunningStatus;
    isFullScreenMode = false;
    isSystemMode = false;
    isModal = false;
    mode_ext = false;
    enable_automode = false;
    automode_time = 0;
    bgmForceSave = false;
    gMovieEndCheckToken = 0;

    // ---- MainMenu.nib 相当の UI モデルをコードで構築する --------------------
    // 原 IBOutlet MainWindow / MainView
    MainWindow = make<Window>(TYVirtualScreenRect(), TitledWindowMask);
    MainWindow->setTitle("CCScripter / Tukuyomi");
    MainView = make<TYVisualNovelView>(TYVirtualScreenRect());
    if (MainWindow->contentView()) {
        MainWindow->contentView()->addSubview(MainView);
    }
    MainWindow->setAcceptsMouseMovedEvents(true);
    MainWindow->makeFirstResponder(MainView);

    // 原 IBOutlet FullScrrenWindow（原スペルミスをそのまま保持）
    FullScrrenWindow = make<TYFullScreenWindow>(zeroRect());
    FullScrrenWindow->setContentView(make<TYFullScreenContentView>(zeroRect()));
    FullScrrenWindow->setAcceptsMouseMovedEvents(false);

    // 原 IBOutlet MainMenu / NScrMenu / SkipMenu / SpeedMenu
    MainMenu = make<Menu>("MainMenu");

    NScrMenu = make<MenuItem>(kMenuTitleNScr);
    Ptr<Menu> nscrSubmenu = make<Menu>(kMenuTitleNScr);

    Ptr<MenuItem> saveItem = nscrSubmenu->addItem(kMenuTitleSave);
    saveItem->setAction([this] { openSaveDialog(nullptr); });
    Ptr<MenuItem> loadItem = nscrSubmenu->addItem(kMenuTitleLoad);
    loadItem->setAction([this] { openLoadDialog(nullptr); });
    Ptr<MenuItem> lookbackItem = nscrSubmenu->addItem(kMenuTitleLookback);
    lookbackItem->setAction([this] { enterLookback(nullptr); });
    Ptr<MenuItem> eraseItem = nscrSubmenu->addItem(kMenuTitleEraseWindow);
    eraseItem->setAction([this] { eraseTextWindowMode(nullptr); });
    // 原 nib の「リセット」は sender がメニュー項目なので、
    // resetGame: は「遷移可能か確認 → ty_systemcall:reset」の経路を通る。
    Ptr<MenuItem> resetItem = nscrSubmenu->addItem(kMenuTitleReset);
    {
        MenuItem* resetRaw = resetItem.get();
        resetItem->setAction([this, resetRaw] { resetGame(resetRaw); });
    }
    Ptr<MenuItem> preferenceItem = nscrSubmenu->addItem(kMenuTitlePreference);
    preferenceItem->setAction([this] { preference(nullptr); });
    Ptr<MenuItem> audioPathItem = nscrSubmenu->addItem(kMenuTitleAudioPath);
    audioPathItem->setAction([this] { openAudioPathWindow(nullptr); });
    Ptr<MenuItem> bgmVolumeItem = nscrSubmenu->addItem(kMenuTitleBGMVolume);
    bgmVolumeItem->setAction([this] { openBGMVolumeDialog(nullptr); });
    Ptr<MenuItem> versionItem = nscrSubmenu->addItem(kMenuTitleVersion);
    versionItem->setAction([this] { versionDisp(nullptr); });

    // 原 IBOutlet SkipMenu（setEnableAutomode: がこの直前へ項目を挿し込む）
    SkipMenu = make<MenuItem>(kLocalizedKidokuSkip);
    SkipMenu->setAction([this] { skipToSelection(nullptr); });
    nscrSubmenu->addItem(SkipMenu);

    NScrMenu->setSubmenu(nscrSubmenu);
    MainMenu->addItem(NScrMenu);

    // SpeedMenu は「テキストスピード 1 段階につき 1 項目」。
    // 原 -changeTextSpeed: は sender の -tag を TYStageManager へ渡していた。
    SpeedMenu = make<Menu>(kMenuTitleSpeed);
    Ptr<MenuItem> speedMenuItem = make<MenuItem>(kMenuTitleSpeed);
    speedMenuItem->setSubmenu(SpeedMenu);
    MainMenu->addItem(speedMenuItem);
    for (int i = 0; i < kTextSpeedCount; ++i) {
        Ptr<MenuItem> item = make<MenuItem>(std::string(kTextSpeedTitles[i]));
        item->setTag(i);
        item->setState((i == kDefaultTextSpeedTag) ? NSOnState : NSOffState);
        MenuItem* raw = item.get();
        item->setAction([this, raw] { changeTextSpeed(raw); });
        SpeedMenu->addItem(item);
    }

    // 原 IBOutlet ContextMenu。
    // 原実装のコメントどおり「コンテキストメニューの設定、廃止」であり、
    // MainView のメニューには接続しない（disableContextMenu で nil にする）。
    ContextMenu = make<Menu>("ContextMenu");

    // メニューバー最後の「終了」
    Ptr<MenuItem> quitItem = MainMenu->addItem(kLocalizedEnd);
    quitItem->setAction([this] {
        if (applicationShouldTerminate(&Application::shared())) {
            Application::shared().terminate();
        }
    });

    // 原 MainWindow / MainMenu をアプリへ登録する
    Application::shared().setMainWindow(MainWindow);
    Application::shared().setMainMenu(MainMenu);
    Application::shared().addWindow(FullScrrenWindow);

    // イベント通知の登録（原 -applicationDidFinishLaunching: の addObserver:）
    NotificationCenter::defaultCenter().addObserver(
        this, "NSWindowDidBecomeKeyNotification",
        [this](Notification* notification) { didChangeKeyWindow(notification); });

    // コマンド表の登録（原 respondsToSelector: + performSelector: の置き換え）
    registerCommands();
}

// 原 -dealloc
TYMainController::~TYMainController() {
    NotificationCenter::defaultCenter().removeObserver(this);

    // 原 -dealloc 相当：予約済みの performSelector:afterDelay: を取り消す
    // （select_action / ムービー終了チェック / ty_wait 等）。
    cancelPerformRequests(this);
    if (gMovieEndCheckToken != 0) {
        cancelPerformRequest(this, gMovieEndCheckToken);
        gMovieEndCheckToken = 0;
    }

    if (MainView) {
        MainView->setTarget(nullptr);
    }

    if (gController == this) {
        gController = nullptr;
    }
    ScriptEngine = nullptr;
    StageManager = nullptr;
}

// =============================================================================
//  delegate 初期化処理
// =============================================================================

// 原 - (void)applicationDidFinishLaunching:(NSNotification *)aNote
void TYMainController::applicationDidFinishLaunching(Notification* aNote) {
    (void)aNote;

    // スクリプトファイルの読み込み、初期化
    // 原: ScriptEngine = [[TYScriptEngine alloc] initWithContentsOfFile:getNScrRootDirectory()];
    Ptr<TYScriptEngine> engine = TYScriptEngine::createWithContentsOfFile(getNScrRootDirectory());
    if (!engine) {
        if (!TYEnviroment::boolForKey(Value(TYDisableSelectScriptEnviroment))) {
            // 原実装の「ゲームのディレクトリを選択」パネル
            FilePanel op;
            op.setTitle(kLocalizedChooseDirectory);
            op.setCanChooseDirectories(true);
            op.setCanChooseFiles(false);
            op.setDirectory(
                TYEnviroment::objectForKey(Value(TYLastSelectedFolderPref)).stringValue());
            op.runModal();
            const std::string str = op.filename();
            if (!str.empty()) {
                setNScrRootDirectory(str);
                TYEnviroment::reload();
                TYEnviroment::setObject(Value(str), Value(TYLastSelectedFolderPref));
                // 原: [def synchronize]
                TYEnviroment::save();
                engine = TYScriptEngine::createWithContentsOfFile(getNScrRootDirectory());
            }
        }

        if (!engine) {
            alertAndTerminate(kLocalizedDoSomething, kLocalizedNoScript);
            return;
        }
    }

    // 原: [ScriptEngine retain]; // 永続させる
    scriptEngineOwner() = engine;
    ScriptEngine = engine.get();

    // MainWindowにContentViewを設定
    if (MainView) {
        MainView->setTarget(this);
        MainView->setFrame(TYVirtualScreenRect());
    }
    MainWindow->setContentSize(makeSize(static_cast<double>(VSCREEN_WIDTH),
                                        static_cast<double>(VSCREEN_HEIGHT)));
    MainWindow->setAcceptsMouseMovedEvents(true);
    if (MainView && MainView->superview() == nullptr && MainWindow->contentView()) {
        MainWindow->contentView()->addSubview(MainView);
    }
    MainWindow->makeFirstResponder(MainView);

    // ウインドウ位置の復元
    {
        const Value xNum = TYEnviroment::objectForKey(Value(TYWindowPointXEnviroment));
        const Value yNum = TYEnviroment::objectForKey(Value(TYWindowPointYEnviroment));
        if (!xNum.isNone() && !yNum.isNone()) {
            Rect windowFrame = MainWindow->frame();
            windowFrame.origin = makePoint(static_cast<double>(xNum.intValue()),
                                           static_cast<double>(yNum.intValue()));
            // 原: [MainWindow setFrame:windowFrame display:NO]
            MainWindow->setFrame(windowFrame, false);
        } else {
            MainWindow->center();
        }
    }
    MainWindow->makeKeyAndOrderFront();
    Application::shared().setMainWindow(MainWindow);

    // 原: [(NSWindow*)FullScrrenWindow setContentView:TYFullScreenContentView]
    //   → コンストラクタで構築済み（ここでは内容ビューの再設定だけ行う）。
    if (FullScrrenWindow && FullScrrenWindow->contentView() == nullptr) {
        FullScrrenWindow->setContentView(make<TYFullScreenContentView>(zeroRect()));
    }

    // セーブ／ロードの一覧管理
    saveLoadController = make<TYSaveLoadManager>();
    saveLoadController->setNumber(9);

    // オーディオ検索パスの取得
    // 原: [self setAudioPath:[TYEnviroment objectForKey:TYAudioFilePathEnviroment]]
    //   移植後は、環境設定が無い場合に main.cpp の --audio-path を潰さないよう
    //   設定があるときだけ上書きする。
    {
        const Value audioPathEnv = TYEnviroment::objectForKey(Value(TYAudioFilePathEnviroment));
        if (!audioPathEnv.isNone()) {
            setAudioPath(audioPathEnv.stringValue());
        }
    }

    // SVGAモードかチェック
    if (ScriptEngine && ScriptEngine->isModeSVGA()) {
        ty::logf("Boot With 800 x 600 mode");
        TYStageManager::setModeSVGA();
        MainWindow->setContentSize(TYVirtualScreenSize());
        if (MainView) {
            Rect frame = MainView->frame();
            frame.origin = zeroPoint();
            frame.size = TYVirtualScreenSize();
            MainView->setFrame(frame);
            MainView->setNeedsDisplay(true);
        }
    }

    // ステージマネージャの初期化
    stageManagerOwner() = make<TYStageManager>();
    StageManager = stageManagerOwner().get();

    // オブジェクト同士を関連づける
    if (ScriptEngine) ScriptEngine->setController(this, StageManager);
    if (StageManager) StageManager->setController(this, ScriptEngine);

    // ヴォリューム設定のロード
    defBGMVol = 1.0f;
    defVoiceVol = 1.0f;
    defSEVol = 1.0f;

    Value aObj = TYEnviroment::objectForKey(Value(TYBGMVolumeEnviroment));
    BGMVolume = aObj.isNone() ? 1.0f : aObj.floatValue();

    aObj = TYEnviroment::objectForKey(Value(TYVoiceVolumeEnviroment));
    if (!aObj.isNone()) {
        voiceVol = static_cast<int>(aObj.floatValue() * 100.0f) - 100;
    }
    aObj = TYEnviroment::objectForKey(Value(TYSEVolumeEnviroment));
    if (!aObj.isNone()) {
        seVol = static_cast<int>(aObj.floatValue() * 100.0f) - 100;
    }

    // 状態の初期化
    TYStatus = TYScriptRunningStatus;

    // 右クリックメニュー初期化
    // 原実装は NSColor を辞書へ直接入れていたが、移植後の Value は Color を
    // 保持できないため HTML 形式の文字列で持つ（レイアウトを読む側も同じ約束）。
    rightMenuLayout = Dictionary::dictionaryWithCapacity(8);
    rightMenuLayout.setObjectForKey(Value(Color::whiteColor().HTMLFormat()), TYRMenuSelectColor);
    rightMenuLayout.setObjectForKey(Value(Color::grayColor().HTMLFormat()), TYRMenuNoSelectColor);
    rightMenuLayout.setObjectForKey(Value(Color::grayColor().HTMLFormat()), TYRMenuNoDataColor);
    rightMenuLayout.setObjectForKey(Value(getTextWindowColorWithHTMLFormat("#999999").HTMLFormat()),
                                    TYRMenuBGColor);
    {
        // 原:
        //   [self ty_menusetwindow:[NSMutableArray arrayWithObjects:@"menusetwindow",
        //       @26,@26,@0,@2,@0,@1,@"#999999",nil]];
        Argments menuArgments{Value(std::string("menusetwindow")),
                              Value(26),
                              Value(26),
                              Value(0),
                              Value(2),
                              Value(0),
                              Value(1),
                              Value("#999999")};
        ty_menusetwindow(menuArgments);
    }

    // ウインドウモードの復元
    if (TYEnviroment::boolForKey(Value(TYFullScreenModeEnviroment))) {
        performLater(this, 0.0, [this] { fullScreenMode(nullptr); });
    }

    // スクリプト処理を開始。まだContextが作られていないので一度イベントループをまわす。
    if (ScriptEngine) {
        TYScriptEngine* rawEngine = ScriptEngine;
        performLater(rawEngine, 0.0, [rawEngine] { rawEngine->runScript(); });
    }
}

// 原 - (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)sender
//   戻り値は 1 = NSTerminateNow / 0 = NSTerminateCancel。
int TYMainController::applicationShouldTerminate(Application* sender) {
    (void)sender;

    if (ScriptEngine) ScriptEngine->saveExternalData();
    TYResourceServer::sharedServer()->saveLog(
        stringByAppendingPathComponent(getNScrRootDirectory(), FILELOG_FILENAME));
    {
        const Point windowPoint = MainWindow ? MainWindow->frame().origin : zeroPoint();
        TYEnviroment::setObject(Value(static_cast<int>(windowPoint.x)),
                                Value(TYWindowPointXEnviroment));
        TYEnviroment::setObject(Value(static_cast<int>(windowPoint.y)),
                                Value(TYWindowPointYEnviroment));
    }
    TYEnviroment::setObject(Value(isFullScreenMode), Value(TYFullScreenModeEnviroment));

    TYEnviroment::save();

    if (!tmpPath.empty()) file::removeFile(tmpPath);

    TYWave2AiffCleanUp();

    if (isFullScreenMode && TYEnviroment::boolForKey(Value(TYHideOtherFullScreenEnviroment))) {
        windowMode(nullptr);
        TYEnviroment::setObject(Value(true), Value(TYFullScreenModeEnviroment));
    }

    return 1;  // NSTerminateNow
}

// 原 +(void)alertAndTerminate:(NSString*)title msg:(NSString*)msg
void TYMainController::alertAndTerminate(const std::string& title, const std::string& msg) {
    runAlertPanel(title, msg, "OK");
    Application::shared().terminate();
}

// =============================================================================
// ユーティリティ
// =============================================================================

// 原 -(void)disableContextMenu
void TYMainController::disableContextMenu() {
    // Control+clickに反応するにはmenuがnilである必要がある
    if (MainView) MainView->setMenu(nullptr);
}

// 原 - (void)setAudioPath:(NSString*)aPath
void TYMainController::setAudioPath(const std::string& aPath) {
    if (aPath.empty()) {
        audioSearchPath.clear();
        return;
    }

    // パスの展開
    std::string path = expandingTildeInPath(aPath);

    if (!isAbsolutePath(path)) {
        path = stringByAppendingPathComponent(getNScrRootDirectory(), path);
    }

    audioSearchPath = path;
}

// 原 -(void)setStatus:(int)aStatus
void TYMainController::setStatus(int aStatus) {
    TYStatus = aStatus;
    if ((aStatus == TYClickWaitStatus) && (autoclickTimer_ != 0)) {
        performLater(this, autoclickTimer_ / 1000.0, [this] { select_action(); });
    } else if ((aStatus == TYButtonWaitStatus) || (aStatus == TYSelectStatus)) {
        // 原実装では [MainWindow setAcceptsMouseMovedEvents:YES] が
        // コメントアウトされていた（何もしない）。
    }
}

// 原 -(int)status
int TYMainController::status() const { return TYStatus; }

// =============================================================================
// セーブデータ
// =============================================================================

// 原 -(void)saveLocalData:(NSNumber*)number
void TYMainController::saveLocalData(int number) {
    Dictionary aDict = Dictionary::dictionaryWithCapacity(5);
    Dictionary objDict;

    // 原: NSCalendarDate *cDate=[NSCalendarDate calendarDate];
    //   移植後は NSCalendarDate を保存できないため、表示用の文字列で保存する
    //   （ty_savetime が月/日/時/分をこの書式から取り出す）。
    const Date cDate = Date::now();
    aDict.setObjectForKey(Value(cDate.descriptionWithCalendarFormat("%Y/%m/%d %H:%M")),
                          TYMakeDateSaveData);
    aDict.setObjectForKey(Value(number), TYNumberSaveData);
    aDict.setObjectForKey(Value(TYSaveDataVersion), TYVersionSaveData);

    // 復帰時の状態を決定する。
    if (status() == TYScriptRunningStatus) {
        aDict.setObjectForKey(Value(static_cast<int>(TYScriptingSaveData)), TYDataTypeSaveData);
    } else if ((status() == TYPrinting) && StageManager &&
               (StageManager->status() == TYTPClickWait)) {
        aDict.setObjectForKey(Value(static_cast<int>(TYPrintingWaitSaveData)), TYDataTypeSaveData);
    } else {
        aDict.setObjectForKey(Value(static_cast<int>(TYScriptingSaveData)), TYDataTypeSaveData);
    }

    objDict = encodeWithSaveData().dictValue();
    if (objDict.count() > 0) aDict.addEntriesFromDictionary(objDict);

    if (ScriptEngine) {
        objDict = ScriptEngine->encodeWithSaveData().dictValue();
        if (objDict.count() > 0) aDict.addEntriesFromDictionary(objDict);
    }

    if (StageManager) {
        objDict = StageManager->encodeWithSaveData().dictValue();
        if (objDict.count() > 0) aDict.addEntriesFromDictionary(objDict);
    }

    // 原: [NSArchiver archiveRootObject:aDict toFile:path];
    //   移植後は可搬な XML プロパティリストとして書き出す（既知の差異）。
    const std::string filename = format(SAVEDATA_NAME, number);
    const std::string path = stringByAppendingPathComponent(getNScrRootDirectory(), filename);
    writePlistFile(Value(aDict), path);

    // データ一覧も更新
    if (saveLoadController) saveLoadController->resetDateWithNumber(number);

    // グローバルデータのセーブも同時に行う。
    if (ScriptEngine) ScriptEngine->saveExternalData();
    TYResourceServer::sharedServer()->saveLog(
        stringByAppendingPathComponent(getNScrRootDirectory(), FILELOG_FILENAME));
}

// 原 -(BOOL)loadLocalData:(NSNumber*)number
bool TYMainController::loadLocalData(int number) {
    const std::string filename = format(SAVEDATA_NAME, number);
    const std::string path = stringByAppendingPathComponent(getNScrRootDirectory(), filename);

    // 原: aDict = [NSUnarchiver unarchiveObjectWithFile:path];
    const Value plist = parsePlistFile(path);
    if (plist.isNone()) return false;
    const Dictionary aDict = plist.dictValue();
    if (aDict.count() == 0) return false;

    // 原実装は NSDictionary をそのまま渡していた。移植後は
    // SaveDataDictionary（Object* で辞書を運ぶラッパー）を経由する。
    SaveDataDictionary carrier(aDict);
    decodeWithSaveData(&carrier);
    if (ScriptEngine) ScriptEngine->decodeWithSaveData(&carrier);
    if (StageManager) StageManager->decodeWithSaveData(&carrier);

    if (status() == TYScriptRunningStatus) {
        if (ScriptEngine) ScriptEngine->setBreakRun(true);
    }

    const int scriptStatus = aDict.objectForKey(TYDataTypeSaveData).intValue();
    if (scriptStatus == TYScriptingSaveData) {
        setStatus(TYScriptRunningStatus);
        if (ScriptEngine) {
            TYScriptEngine* rawEngine = ScriptEngine;
            performLater(rawEngine, 0.0, [rawEngine] { rawEngine->runScript(); });
        }
    } else {
        setStatus(TYPrinting);
        if (StageManager) StageManager->setStatus(TYTPClickWait);
    }

    return true;
}

// 原 -(id)encodeWithSaveData
Value TYMainController::encodeWithSaveData() const {
    Dictionary dict = Dictionary::dictionary();

    if (waveController) {
        const std::string wavePath = waveController->soundPathIfNeedPlayingAtLoad();
        if (!wavePath.empty()) dict.setObjectForKey(Value(wavePath), TYWavePathSaveData);
    }

    if (!bgmPath.empty()) {
        if (bgmMovie && bgmMovie->loopMode() == MovieLoopMode::LoopingPlayback) {
            dict.setObjectForKey(Value(bgmPath), TYBGMPathSaveData);
        } else if (bgmForceSave) {
            dict.setObjectForKey(Value(bgmPath), TYBGMPathSaveData);
            dict.setObjectForKey(Value(true), TYBGMNoLoopSaveData);
        }
    }

    dict.setObjectForKey(Value(autoclickTimer_), TYAutoClickTimerSaveData);

    return Value(dict);
}

// 原 -(void)decodeWithSaveData:(id)aObject
void TYMainController::decodeWithSaveData(Object* object) {
    const Dictionary aObject = SaveDataDictionary::dictionaryOf(object);

    if (bgmMovie && bgmMovie->isPlaying()) bgmMovie->stop();
    bgmPath.clear();

    Value temp = aObject.objectForKey(TYBGMPathSaveData);
    if (!temp.isNone() && !temp.stringValue().empty()) {
        const Value temp2 = aObject.objectForKey(TYBGMNoLoopSaveData);
        playSound(temp.stringValue(), temp2.isNone(), !temp2.isNone());
    }

    if (waveController) waveController.reset();
    temp = aObject.objectForKey(TYWavePathSaveData);
    if (!temp.isNone() && !temp.stringValue().empty()) {
        waveController = make<TYSoundController>(temp.stringValue(), true);
        waveController->play();
    }

    temp = aObject.objectForKey(TYAutoClickTimerSaveData);
    if (!temp.isNone()) {
        autoclickTimer_ = temp.intValue();
    } else {
        autoclickTimer_ = 0;
    }
}

// 原 -(int)autoclickTimer
int TYMainController::autoclickTimer() const { return autoclickTimer_; }

// =============================================================================
// MainView への描画転送
// =============================================================================

// 原 -(void)setImage:(NSImage*)aImage
void TYMainController::setImage(Ptr<Image> aImage) {
    if (!MainView) return;
    MainView->setImage(std::move(aImage));
    MainView->setNeedsDisplay(true);
}

// 原 -(void)setImage:(NSImage*)aImage inRect:(NSRect)inRect
void TYMainController::setImage(Ptr<Image> aImage, Rect inRect) {
    if (!MainView) return;
    MainView->setImage(std::move(aImage));
    if (isFullScreenMode) {
        MainView->setNeedsDisplayScalingRect(inRect);
    } else {
        MainView->setNeedsDisplayInRect(inRect);
    }
}

// 原 -(NSImage*)image
Ptr<Image> TYMainController::image() const { return MainView ? MainView->image() : nullptr; }

// 原 -(void)directDrawImage:inRect:fromRect:
void TYMainController::directDrawImage(Ptr<Image> sourceImage, Rect inRect, Rect fromRect) {
    if (MainView) MainView->directDrawImage(std::move(sourceImage), inRect, fromRect);
}

// 原 -(NSImage*)makeImageFromMainView
Ptr<Image> TYMainController::makeImageFromMainView() {
    if (!MainView) return nullptr;

    // 原:
    //   [MainView lockFocus];
    //   rep = [[NSBitmapImageRep alloc] initWithFocusedViewRect:[MainView frame]];
    //   [MainView unlockFocus];
    // 移植後は MainView の裏画面（描画済みの Image）を複製して
    // 仮想画面サイズを与える（同じ「表示中の内容のスナップショット」）。
    MainView->lockFocus();
    const Ptr<Image> rep = MainView->backingImage();
    MainView->unlockFocus();
    if (!rep) return nullptr;

    Ptr<Image> image = make<Image>(*rep);
    image->setSize(TYVirtualScreenSize());
    return image;
}

// 原 -(void)setNeedsDisplayMainView:(BOOL)needs
void TYMainController::setNeedsDisplayMainView(bool needs) {
    // 原実装は引数 needs を無視して常に setNeedsDisplay:YES を送っていた。
    (void)needs;
    if (MainView) MainView->setNeedsDisplay(true);
}

// 原 -(void)setAcceptsMouseMovedEvents:(BOOL)flag
void TYMainController::setAcceptsMouseMovedEvents(bool flag) {
    // 原実装は本体がコメントアウトされていた（[MainWindow ...] を呼ばない）。
    (void)flag;
}

// 原 -(NSWindow*)mainWindow
Window* TYMainController::mainWindow() const { return MainWindow.get(); }

// 原 -(void)lockFocusMainView
void TYMainController::lockFocusMainView() {
    if (MainView) MainView->lockFocus();
}

// 原 -(void)unlockFocusMainView
void TYMainController::unlockFocusMainView() {
    if (MainView) MainView->unlockFocus();
}

// =============================================================================
// 公開ハンドラ（原 -ty_xxx:）
// =============================================================================

// 原 -(void)ty_savenumber:(NSMutableArray *)argments
void TYMainController::ty_savenumber(Argments& argments) {
    Args args(ScriptEngine, argments, "savenumber");
    if (saveLoadController) saveLoadController->setNumber(args.intValue(1));
}

// 原 -(void)ty_savefileexist:(NSMutableArray *)argments
void TYMainController::ty_savefileexist(Argments& argments) {
    Args args(ScriptEngine, argments, "savefileexist");

    const std::string filename = format(SAVEDATA_NAME, args.intValue(2));
    const std::string path = stringByAppendingPathComponent(getNScrRootDirectory(), filename);

    const bool exist = file::exists(path);

    // 原: [ScriptEngine ty_mov:[NSMutableArray arrayWithObjects:@"mov",
    //          [argments objectAtIndex:1], [NSNumber numberWithInt:(exist)?1:0], nil]];
    if (!ScriptEngine || args.count() < 2) return;
    Argments evalArg{Value(std::string("mov")), argments.objectAtIndex(1),
                     Value(exist ? 1 : 0)};
    ScriptEngine->ty_mov(evalArg);
}

// 原 -(void)ty_savetime:(NSMutableArray *)argments
void TYMainController::ty_savetime(Argments& argments) {
    Args args(ScriptEngine, argments, "savetime");
    int dateValue[4] = {0, 0, 0, 0};

    const std::string filename = format(SAVEDATA_NAME, args.intValue(1));
    const std::string path = stringByAppendingPathComponent(getNScrRootDirectory(), filename);

    const Value plist = parsePlistFile(path);
    const Dictionary aDict = plist.isNone() ? Dictionary() : plist.dictValue();

    if (aDict.count() == 0) {
        // 原: evalArg = [NSMutableArray arrayWithObjects:@"", [argments objectAtIndex:2],
        //                                 [NSNumber numberWithInt:0], nil];
        if (!ScriptEngine || args.count() < 3) return;
        Argments evalArg{Value(std::string()), argments.objectAtIndex(2), Value(0)};
        ScriptEngine->ty_mov(evalArg);
        return;
    }

    // 原実装は NSCalendarDate から monthOfYear / dayOfMonth / hourOfDay /
    // minuteOfHour を取り出していた。移植後は保存した "%Y/%m/%d %H:%M" を分解する。
    const std::string dateText = aDict.objectForKey(TYMakeDateSaveData).stringValue();
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    if (std::sscanf(dateText.c_str(), "%d/%d/%d %d:%d", &year, &month, &day, &hour, &minute) < 5) {
        month = 0;
        day = 0;
        hour = 0;
        minute = 0;
    }
    dateValue[0] = month;
    dateValue[1] = day;
    dateValue[2] = hour;
    dateValue[3] = minute;

    for (int i = 0; i < 4; i++) {
        if (!ScriptEngine || !args.has(2 + i)) break;
        Argments evalArg{Value(std::string()), argments.objectAtIndex(static_cast<size_t>(2 + i)),
                         Value(dateValue[i])};
        ScriptEngine->ty_mov(evalArg);
    }
}

// 原 -(void)ty_filelog:(NSMutableArray *)argments
void TYMainController::ty_filelog(Argments& argments) {
    (void)argments;
    TYResourceServer::sharedServer()->filelog(
        stringByAppendingPathComponent(getNScrRootDirectory(), FILELOG_FILENAME));
}

// 原 -(void)ty_mp3:(NSMutableArray *)argments
void TYMainController::ty_mp3(Argments& argments) {
    Args args(ScriptEngine, argments, "mp3");
    playSound(args.string(1), false, false);
}

// 原 -(void)ty_mp3save:(NSMutableArray *)argments
void TYMainController::ty_mp3save(Argments& argments) {
    Args args(ScriptEngine, argments, "mp3save");
    playSound(args.string(1), false, true);
}

// 原 -(void)ty_mp3loop:(NSMutableArray *)argments
void TYMainController::ty_mp3loop(Argments& argments) {
    Args args(ScriptEngine, argments, "mp3loop");
    playSound(args.string(1), true, false);
}

// 原 -(void)ty_mp3stop:(NSMutableArray *)argments
void TYMainController::ty_mp3stop(Argments& argments) { ty_playstop(argments); }

// 原 -(void)ty_play:(NSMutableArray *)argments
void TYMainController::ty_play(Argments& argments) {
    Args args(ScriptEngine, argments, "play");
    playSound(args.string(1), true, false);
}

// 原 -(void)ty_playonce:(NSMutableArray *)argments
void TYMainController::ty_playonce(Argments& argments) {
    Args args(ScriptEngine, argments, "playonce");
    playSound(args.string(1), false, false);
}

// 原 -(void)ty_bgm:(NSMutableArray *)argments
void TYMainController::ty_bgm(Argments& argments) {
    Args args(ScriptEngine, argments, "bgm");
    playSound(args.string(1), true, false);
}

// 原 -(void)ty_bgmonce:(NSMutableArray *)argments
void TYMainController::ty_bgmonce(Argments& argments) {
    Args args(ScriptEngine, argments, "bgmonce");
    playSound(args.string(1), false, false);
}

// 原 -(void)playSound:(NSString*)argment loop:(BOOL)aBool forceSave:(BOOL)save
void TYMainController::playSound(const std::string& argment, bool aBool, bool save) {
    Ptr<MoviePlayer> movie;
    std::string path;

    if (argment.empty()) {
        // 原: [self ty_playstop:nil]（nil を渡していたので空の引数で呼ぶ）
        Argments noArgments;
        ty_playstop(noArgments);
        return;
    }

    bgmPath = argment;
    bgmForceSave = save;

    if (charAtIndex(argment, 0) == U'*') {
        // オーディオトラックの演奏
        const int trackNo = intValue(charsFromIndex(argment, 1));
        const std::vector<std::string> components =
            componentsSeparatedByString(audioSearchPath, "*");
        const std::string head = components.size() > 0 ? components[0] : std::string();
        const std::string tail = components.size() > 1 ? components[1] : std::string();
        path = str(head, format("%02d", trackNo), tail);
        // 原: [[NSMovie alloc] initWithURL:[NSURL fileURLWithPath:path] byReference:YES]
        movie = makeNullMoviePlayer();
        movie->open(path);
    } else {
        // 原 NSString *filePath;
        const std::string filePath = TYResourceServer::sharedServer()->getFilePath(bgmPath);
        if (!filePath.empty()) {
            movie = makeNullMoviePlayer();
            movie->open(filePath);
        } else {
            const std::string newTmpPath =
                stringByAppendingPathComponent(getNScrRootDirectory(),
                                               str(".", lastPathComponent(winPathToUnix(bgmPath))));
            if (!tmpPath.empty() && tmpPath == newTmpPath) {
                // 同じ一時ファイルを再利用する（原実装の最適化）
                if (bgmMovie) {
                    bgmMovie->gotoBeginning();
                    bgmMovie->play();
                }
                return;
            }
            if (!tmpPath.empty()) file::removeFile(tmpPath);
            tmpPath = newTmpPath;

            // メモリ上からNSMovieを作る方法がさっぱり分からないので、
            // ディスクに一度書き込むことにする。
            const Data data = TYResourceServer::sharedServer()->getData(winPathToUnix(bgmPath));
            if (data.length() > 0) {
                data.writeToFile(tmpPath, false);
                // MP3ファイルはbyReference:NOが無効なので削除しない
                movie = makeNullMoviePlayer();
                movie->open(tmpPath);
            } else {
                tmpPath.clear();
                movie = nullptr;
            }
        }
        path = bgmPath;
    }

    if (!movie) {
        qtMovie.reset();
        if (gMyTimer != 0) {
            invalidateTimer(gMyTimer);
            gMyTimer = 0;
        }
        if (bgmMovie) bgmMovie->stop();
        ty::logf("can't play audio file = %s", path.c_str());
        return;
    }

    bgmMovie = movie;
    bgmMovie->setLoopMode(aBool ? MovieLoopMode::LoopingPlayback : MovieLoopMode::NormalPlayback);
    bgmMovie->setVolume(BGMVolume);

    // 原実装は Mac OS X 10.2 以前で QuickTime を直接叩くため
    // qtMovie / gMyTimer（idleTimer: → MoviesTask）を用意していたが、
    // 移植後は MoviePlayer が内部で再生を進めるため不要。
    // （メンバ qtMovie / gMyTimer / idleTimer はヘッダどおり残す）

    bgmMovie->play();
    ty::logf("playing=%d", bgmMovie->isPlaying() ? 1 : 0);
}

// 原 -(void)ty_playstop:(NSMutableArray *)argments
void TYMainController::ty_playstop(Argments& argments) {
    (void)argments;

    if (bgmMovie && bgmMovie->isPlaying()) bgmMovie->stop();

    bgmPath.clear();
}

// 原 -(void)idleTimer:(id)sender
void TYMainController::idleTimer(Object* sender) {
    // 原: MoviesTask(qtMovie,0);
    // 移植後は QuickTime の直接操作が無いため何もしない（メンバだけ残す）。
    (void)sender;
}

// 原 -(void)ty_avi:(NSMutableArray *)argments
void TYMainController::ty_avi(Argments& argments) {
    Args args(ScriptEngine, argments, "avi");
    playMovie(args.string(1), args.intValue(2) != 0);
}

// 原 -(void)ty_mpegplay:(NSMutableArray *)argments
void TYMainController::ty_mpegplay(Argments& argments) {
    Args args(ScriptEngine, argments, "mpegplay");
    playMovie(args.string(1), args.intValue(2) != 0);
}

// 原 -(void)playMovie:(NSString*)aPath cancel:(BOOL)aBool
void TYMainController::playMovie(const std::string& aPath, bool aBool) {
    // 原実装も cancel 引数は使用していなかった。
    (void)aBool;

    if (!TYEnviroment::boolForKey(Value(TYEnablePlayMovieEnviroment))) return;

    const std::string filePath = TYResourceServer::sharedServer()->getFilePathMakeTemp(aPath);
    if (filePath.empty()) return;

    // 原は NSMovieView を MainView のサブビューとして貼っていた。
    // 移植後の MoviePlayer は View ではないため、映像面はバックエンドが描き、
    // 入力だけを TYMovieControllerView で受ける。
    movieView = makeNullMoviePlayer();
    movieView->open(filePath);
    movieView->setVolume(bgmMovie ? bgmMovie->volume() : BGMVolume);
    movieView->setLoopMode(MovieLoopMode::NormalPlayback);

    ctrlView = make<TYMovieControllerView>(TYVirtualScreenRect());
    ctrlView->setController(this);
    if (MainView) MainView->addSubview(ctrlView);
    if (MainWindow) MainWindow->makeFirstResponder(ctrlView);

    movieView->play();

    // 原: afterDelay:GetMovieDuration(movie)/GetMovieTimeScale(movie)
    const double duration = movieView->duration();
    gMovieEndCheckToken = performLater(this, duration > 0.0 ? duration : 0.1,
                                       [this] { endCheckMovie(); });

    if (ScriptEngine) ScriptEngine->setBreakRun(true);
}

// 原 -(void)endCheckMovie
void TYMainController::endCheckMovie() {
    if (movieView && movieView->isPlaying()) {
        gMovieEndCheckToken = performLater(this, 0.1, [this] { endCheckMovie(); });
    } else {
        endPlayMovie();
    }
}

// 原 -(void)endPlayMovie
void TYMainController::endPlayMovie() {
    if (!movieView) return;

    // 原: [NSObject cancelPreviousPerformRequestsWithTarget:self
    //          selector:@selector(endCheckMovie) object:nil];
    if (gMovieEndCheckToken != 0) {
        cancelPerformRequest(this, gMovieEndCheckToken);
        gMovieEndCheckToken = 0;
    }

    movieView->stop();
    if (ctrlView) ctrlView->removeFromSuperview();
    ctrlView.reset();
    movieView.reset();

    if (MainWindow) MainWindow->makeFirstResponder(MainView);
    if (isFullScreenMode && FullScrrenWindow && FullScrrenWindow->contentView()) {
        FullScrrenWindow->contentView()->setNeedsDisplay(true);
    }
    if (ScriptEngine) {
        TYScriptEngine* rawEngine = ScriptEngine;
        performLater(rawEngine, 0.0, [rawEngine] { rawEngine->runScript(); });
    }
}

// 原 -(void)ty_v:(NSMutableArray *)argments
void TYMainController::ty_v(Argments& argments) {
    Args args(ScriptEngine, argments, "v");
    playWaveSound(instantWavePath(args.raw(1)), false);
}

// 原 -(void)ty_wave:(NSMutableArray *)argments
void TYMainController::ty_wave(Argments& argments) {
    Args args(ScriptEngine, argments, "wave");
    playWaveSound(args.string(1), false);
}

// 原 -(void)ty_waveloop:(NSMutableArray *)argments
void TYMainController::ty_waveloop(Argments& argments) {
    Args args(ScriptEngine, argments, "waveloop");
    playWaveSound(args.string(1), true);
}

// 原 -(void)playWaveSound:(NSString*)argment loop:(BOOL)aBool
void TYMainController::playWaveSound(const std::string& argment, bool aBool) {
    if (waveController) {
        waveController->stop();
        // 原実装は「10.3のNSSoundがThread Safeでは無いバグがあるようなので、
        // 解放を遅らせている」として autorelease を 15 秒後に予約していた。
        // 移植後は TYSoundController の解放が Ptr の再代入で完結するため不要。
    }
    waveController = make<TYSoundController>(argment, aBool);

    if (enable_automode && !aBool) waveController->setPostingNotification(true);
    waveController->play();
}

// 原 -(void)ty_wavestop:(NSMutableArray *)argments
void TYMainController::ty_wavestop(Argments& argments) {
    (void)argments;
    if (waveController) waveController->stop();
}

// 原 -(void)ty_dv:(NSMutableArray *)argments
void TYMainController::ty_dv(Argments& argments) {
    Args args(ScriptEngine, argments, "dv");
    playWaveChannel(0, instantWavePath(args.raw(1)), false);
}

// 原 -(void)ty_dwave:(NSMutableArray *)argments
void TYMainController::ty_dwave(Argments& argments) {
    Args args(ScriptEngine, argments, "dwave");
    playWaveChannel(args.intValue(1), args.string(2), false);
}

// 原 -(void)ty_dwaveloop:(NSMutableArray *)argments
void TYMainController::ty_dwaveloop(Argments& argments) {
    Args args(ScriptEngine, argments, "dwaveloop");
    playWaveChannel(args.intValue(1), args.string(2), true);
}

// 原 -(void)playWaveChannel:(int)ch path:(NSString*)aPath loop:(BOOL)aBool
void TYMainController::playWaveChannel(int ch, const std::string& aPath, bool aBool) {
    int volume = 0;

    TY_ASSERT(((0 <= ch) && (ch < DIRECT_WAVE_MAX)), "Direct Sound Channel Error");

    switch (ch) {
        case 0:
        case DIRECT_WAVE_REPLAY:
            volume = (100 + voiceVol) * TYSOUND_VOLUME_MAX / 100;
            break;
        default:
            volume = (100 + seVol) * TYSOUND_VOLUME_MAX / 100;
            break;
    }

    if (directWaveController[ch]) {
        directWaveController[ch]->stop();
        // 原実装は 10.3 の NSSound バグ回避のため release を 15 秒後に予約していた。
        // 移植後は Ptr の再代入で解放されるため不要。
    }

    directWaveController[ch] = make<TYSoundController>(aPath, aBool, volume);
    if ((ch == 0) && !aBool) directWaveController[ch]->setPostingNotification(true);

    if (ch == 0) {
        // 原:
        //   [[NSNotificationCenter defaultCenter] postNotificationName:TYVoicePlayNotification
        //                                                       object:aPath];
        //   移植後の Notification::object() は Object* で文字列を運べないため、
        //   userInfo に載せる（TYNovelLayer 側の取り出し規約に合わせる）。
        NotificationCenter::defaultCenter().postNotificationName(TYVoicePlayNotification, nullptr,
                                                                Value(aPath));
    }

    usingDirectWaveCannelSet.addObject(Value(ch));

    directWaveController[ch]->play();
}

// 原 -(void)ty_dwavestop:(NSMutableArray *)argments
void TYMainController::ty_dwavestop(Argments& argments) {
    Args args(ScriptEngine, argments, "dwavestop");
    const int ch = args.intValue(1);
    TY_ASSERT(((0 <= ch) && (ch < DIRECT_WAVE_MAX)), "Direct Sound Channel Error");

    if (directWaveController[ch]) directWaveController[ch]->stop();
}

// 原 -(void)ty_stop:(NSMutableArray *)argments
void TYMainController::ty_stop(Argments& argments) {
    (void)argments;

    if (bgmMovie && bgmMovie->isPlaying()) bgmMovie->stop();

    bgmPath.clear();

    if (waveController) waveController->stop();

    for (const Value& channel : usingDirectWaveCannelSet) {
        const int ch = channel.intValue();
        if (ch >= 0 && ch < DIRECT_WAVE_MAX && directWaveController[ch]) {
            directWaveController[ch]->stop();
        }
    }
}

// ウインドウタイトル変更
// 原 -(void)ty_caption:(NSMutableArray *)argments
void TYMainController::ty_caption(Argments& argments) {
    Args args(ScriptEngine, argments, "caption");
    if (MainWindow) MainWindow->setTitle(args.string(1));
}

// バージョン情報変更
// 原 -(void)ty_versionstr:(NSMutableArray *)argments
void TYMainController::ty_versionstr(Argments& argments) {
    Args args(ScriptEngine, argments, "versionstr");
    scriptVersionStr = str(args.string(1), "\n", args.string(2));
}

// 原 -(void)ty_click:(NSMutableArray *)argments
void TYMainController::ty_click(Argments& argments) {
    (void)argments;
    if (ScriptEngine) ScriptEngine->setBreakRun(true);
    setStatus(TYClickWaitStatus);
}

// 原 -(void)ty_autoclick:(NSMutableArray *)argments
void TYMainController::ty_autoclick(Argments& argments) {
    Args args(ScriptEngine, argments, "autoclick");
    autoclickTimer_ = args.intValue(1);
    // 原: [StageManager setAutoclickTimer:autoclickTimer] はコメントアウトされていた
}

// 原 -(void)ty_wait:(NSMutableArray *)argments
void TYMainController::ty_wait(Argments& argments) {
    Args args(ScriptEngine, argments, "wait");
    if (ScriptEngine) ScriptEngine->setBreakRun(true);
    setStatus(TYTimeWaitStatus);
    if (ScriptEngine) {
        TYScriptEngine* rawEngine = ScriptEngine;
        performLater(rawEngine, args.intValue(1) / 1000.0,
                     [rawEngine] { rawEngine->runScript(); });
    }
}

// 原 -(void)ty_delay:(NSMutableArray *)argments
void TYMainController::ty_delay(Argments& argments) {
    Args args(ScriptEngine, argments, "delay");
    if (ScriptEngine) ScriptEngine->setBreakRun(true);
    setStatus(TYClickWaitStatus);
    // 原: [self performSelector:@selector(select_action) withObject:nil afterDelay:…]
    performLater(this, args.intValue(1) / 1000.0, [this] { select_action(); });
}

// 原 -(void)ty_spi:(NSMutableArray *)argments
void TYMainController::ty_spi(Argments& argments) {
    Args args(ScriptEngine, argments, "spi");

    const std::string arg = args.string(1);
    const std::vector<std::string> argArray = componentsSeparatedByString(arg, "|");

    TYResourceServer::sharedServer()->addSpi(argArray.size() > 0 ? argArray[0] : std::string(),
                                             argArray.size() > 1 ? argArray[1] : std::string());
}

// 原 -(void)ty_soundpressplgin:(NSMutableArray *)argments
void TYMainController::ty_soundpressplgin(Argments& argments) {
    Args args(ScriptEngine, argments, "soundpressplgin");

    const std::string arg = args.string(1);
    const std::vector<std::string> argArray = componentsSeparatedByString(arg, "|");

    TYResourceServer::sharedServer()->addSoundPressPlugin(
        argArray.size() > 0 ? argArray[0] : std::string(),
        argArray.size() > 1 ? argArray[1] : std::string());
}

// 原 -(void)ty_mode_ext:(NSMutableArray *)argments
void TYMainController::ty_mode_ext(Argments& argments) {
    (void)argments;
    mode_ext = true;
    setEnableAutomode(true);
}

// 原 -(void)setEnableAutomode:(BOOL)aBool
void TYMainController::setEnableAutomode(bool aBool) {
    enable_automode = aBool;

    // 原:
    //   mItem = [[NSMenuItem alloc] initWithTitle:NSLocalizedString(@"AutoMode...")
    //                                     action:NULL keyEquivalent:@"A"];
    //   [mItem setEnabled:YES]; [mItem setAction:@selector(openAutoMode:)];
    //   menu = [NScrMenu submenu]; SkipMenu の直前へ insertItem:atIndex:
    if (!NScrMenu) return;
    Menu* menu = NScrMenu->submenu();
    if (!menu) return;

    Ptr<MenuItem> mItem = make<MenuItem>(kLocalizedAutoMode);
    mItem->setKeyEquivalent("A");
    mItem->setEnabled(true);
    mItem->setAction([this] { openAutoMode(nullptr); });

    const size_t n = menu->numberOfItems();
    size_t i = 0;
    while (true) {
        Ptr<MenuItem> item = menu->itemAtIndex(i);
        if (item.get() == SkipMenu.get()) {
            menu->insertItem(mItem, i);
            break;
        }
        i++;
        if (i >= n) {
            menu->insertItem(mItem, i);
            break;
        }
    }
    /*
     原実装ではここで下記 2 行がコメントアウトされていた。
     [ScriptEngine setBreakRun:YES];
     [ScriptEngine performSelector:@selector(runScript) withObject:nil afterDelay:0];
     */
}

// 原 -(void)ty_automode_time:(NSMutableArray *)argments
void TYMainController::ty_automode_time(Argments& argments) {
    Args args(ScriptEngine, argments, "automode_time");

    if (!enable_automode) setEnableAutomode(true);

    if (TYEnviroment::objectForKey(Value(TYAutomodeWaitTimeEnviroment)).isNone()) {
        TYEnviroment::setObject(Value(args.intValue(1)), Value(TYAutomodeWaitTimeEnviroment));
    }
}

// 原 -(void)ty_defmp3vol:(NSMutableArray *)argments
void TYMainController::ty_defmp3vol(Argments& argments) {
    Args args(ScriptEngine, argments, "defmp3vol");
    defBGMVol = args.intValue(1) / 100.0;
}

// 原 -(void)ty_voicevol:(NSMutableArray*)argments
void TYMainController::ty_voicevol(Argments& argments) {
    // なんで100引くんだっけ? 自分でも分からん。
    Args args(ScriptEngine, argments, "voicevol");
    voiceVol = args.intValue(1) - 100;
}

// 原 -(void)ty_defvoicevol:(NSMutableArray *)argments
void TYMainController::ty_defvoicevol(Argments& argments) {
    Args args(ScriptEngine, argments, "defvoicevol");
    defVoiceVol = args.intValue(1) / 100.0;
}

// 原 -(void)ty_sevol:(NSMutableArray*)argments
void TYMainController::ty_sevol(Argments& argments) {
    Args args(ScriptEngine, argments, "sevol");
    seVol = args.intValue(1) - 100;
}

// 原 -(void)ty_defsevol:(NSMutableArray *)argments
void TYMainController::ty_defsevol(Argments& argments) {
    Args args(ScriptEngine, argments, "defsevol");
    defSEVol = args.intValue(1) / 100.0;
}

// 原 -(void)ty_mp3vol:(NSMutableArray *)argments
void TYMainController::ty_mp3vol(Argments& argments) {
    Args args(ScriptEngine, argments, "mp3vol");
    const int volume = args.intValue(1);

    BGMVolume = volume / 100.0;
    if (bgmMovie) bgmMovie->setVolume(volume / 100.0);
}

// 原 -(void)ty_kidokuskip:(NSMutableArray *)argments
void TYMainController::ty_kidokuskip(Argments& argments) {
    (void)argments;

    if (TYEnviroment::objectForKey(Value(TYKidokumodeEnviroment)).isNone()) {
        TYEnviroment::setObject(Value(true), Value(TYKidokumodeEnviroment));
    }
    if (SkipMenu) {
        SkipMenu->setTitle(kLocalizedKidokuSkip);
        SkipMenu->setAction([this] { skipWhileKidoku(nullptr); });
    }
    if (ScriptEngine) ScriptEngine->enableKidoku();
}

// 原 -(void)ty_kidokumode:(NSMutableArray *)argments
void TYMainController::ty_kidokumode(Argments& argments) {
    Args args(ScriptEngine, argments, "kidokumode");
    TYEnviroment::setObject(Value(args.intValue(1) != 0), Value(TYKidokumodeEnviroment));
}

// 原 -(void)ty_reset:(NSMutableArray *)argments
void TYMainController::ty_reset(Argments& argments) {
    (void)argments;
    resetGame(nullptr);
}

// 原 -(void)ty_menu_window:(NSMutableArray *)argments
void TYMainController::ty_menu_window(Argments& argments) {
    (void)argments;
    windowMode(nullptr);
}

// 原 -(void)ty_menu_full:(NSMutableArray *)argments
void TYMainController::ty_menu_full(Argments& argments) {
    (void)argments;
    fullScreenMode(nullptr);
}

// 原 -(void)ty_savename:(NSMutableArray *)argments
void TYMainController::ty_savename(Argments& argments) {
    Args args(ScriptEngine, argments, "savename");
    if (!saveLoadController) return;
    saveLoadController->setNames(Array{Value(args.string(1)), Value(args.string(2)),
                                       Value(args.string(3))});
}

// 原 -(void)ty_systemcall:(NSMutableArray *)argments
void TYMainController::ty_systemcall(Argments& argments) {
    Args args(ScriptEngine, argments, "systemcall");

    // 原: NSString *arg=[ [argments objectAtIndex:1] lowercaseString ];
    //   （メニューからは素の文字列、スクリプトからは TYArgment が入る）
    const std::string arg = lowercase(args.raw(1));

    if (arg == "load") {
        enterSaveLoadMenu(1);
    } else if (arg == "save") {
        enterSaveLoadMenu(0);
    } else if (arg == "skip") {
        const Value envObj = TYEnviroment::objectForKey(Value(TYKidokumodeEnviroment));
        if (!envObj.isNone() && envObj.boolValue()) {
            skipWhileKidoku(nullptr);
        } else {
            skipToSelection(nullptr);
        }
    } else if (arg == "windowerase") {
        eraseTextWindowMode(nullptr);
    } else if (arg == "lookback") {
        enterLookback(nullptr);
    } else if (arg == "rmenu") {
        openRightclickMenu(nullptr);
    } else if (arg == "reset") {
        enterYesNoModeTitle(kLocalizedMayIReset, "_reset", "");
    } else if (arg == "resetdlg") {
        // 原: [self resetGame:[NSNull null]]（sender は非 nil だが tag: に反応しない）
        resetGame(&sNullSender);
    } else if (arg == "_reset") {
        resetGame(nullptr);
    } else if (charCount(arg) >= 7) {
        const std::string cmd = charsInRange(arg, Range{0, 6});
        const std::string nostr = charsFromIndex(arg, 6);
        const Array names = saveLoadController ? saveLoadController->names() : Array();
        std::string bookmark;
        std::string title;

        if (cmd == "_qload") {
            const std::string name = names.count() > 2 ? names.objectAtIndex(2).stringValue()
                                                       : std::string();
            bookmark = name + TYWideCharDecimalStringWithString(nostr);
            title = formatWithOneObject(kLocalizedMayILoad, bookmark);
            enterYesNoModeTitle(title, "_eload" + nostr, "");
        } else if (cmd == "_qsave") {
            const std::string name = names.count() > 2 ? names.objectAtIndex(2).stringValue()
                                                       : std::string();
            bookmark = name + TYWideCharDecimalStringWithString(nostr);
            title = formatWithOneObject(kLocalizedMayISave, bookmark);
            enterYesNoModeTitle(title, "_esave" + nostr, "");
        } else if (cmd == "_eload") {
            if (ScriptEngine) cancelPerformRequests(ScriptEngine);
            loadLocalData(intValue(nostr));
        } else if (cmd == "_esave") {
            if (ScriptEngine) cancelPerformRequests(ScriptEngine);
            saveLocalData(intValue(nostr));
        }
    }
}

// 原 -(void)enterYesNoModeTitle:yesAction:noAction:
void TYMainController::enterYesNoModeTitle(const std::string& title, const std::string& yAction,
                                           const std::string& nAction) {
    const Dictionary attributes = StageManager ? StageManager->textAttDict() : Dictionary();
    const Array titleAndAction{Value(title), Value(yAction), Value(nAction)};

    Ptr<TYYesNoMenuView> aView =
        make<TYYesNoMenuView>(TYVirtualScreenRect(), this, attributes, titleAndAction,
                              rightMenuLayout);
    if (MainView) MainView->addSubview(aView);
    if (MainWindow) MainWindow->makeFirstResponder(aView);
    aView->updatesTrackingRect();
    enterSystemMode();
}

// 原 -(void)ty_rmenu:(NSMutableArray*)argments
void TYMainController::ty_rmenu(Argments& argments) {
    Args args(ScriptEngine, argments, "rmenu");

    // 原: rightMenuItemArray = [[NSMutableArray alloc] initWithCapacity:[argments count] -1];
    //     「表示文字列, アクション名」の並びを、先頭（コマンド名）を飛ばして詰める。
    Array items = Array::arrayWithCapacity(argments.count() > 0 ? argments.count() - 1 : 0);

    size_t index = 1;
    while (index < argments.count()) {
        items.addObject(Value(args.string(static_cast<int>(index))));
        index++;
        if (index >= argments.count()) break;
        // 原実装は argment オブジェクトをそのまま入れていた。
        // 移植後は ty_systemcall が文字列として解釈するためテキストで持つ。
        items.addObject(Value(args.raw(static_cast<int>(index))));
        index++;
    }

    rightMenuItemArray = items;
}

// 原 -(void)ty_menusetwindow:(NSMutableArray*)argments
void TYMainController::ty_menusetwindow(Argments& argments) {
    Args args(ScriptEngine, argments, "menusetwindow");

    const Size fontSize{static_cast<double>(args.intValue(1)), static_cast<double>(args.intValue(2))};
    const Size pitchSize{static_cast<double>(args.intValue(3)),
                         static_cast<double>(args.intValue(4))};
    const int bold = args.intValue(5);
    const int shadow = args.intValue(6);
    const Color color = getTextWindowColorWithHTMLFormat(args.string(7));

    rightMenuLayout.setObjectForKey(Value(fontSize), TYRMenuFontSize);
    rightMenuLayout.setObjectForKey(Value(pitchSize), TYRMenuFontPitchSize);
    rightMenuLayout.setObjectForKey(Value(shadow != 0), TYRMenuShadowed);
    rightMenuLayout.setObjectForKey(Value(bold != 0), TYRMenuBold);
    // 原は NSColor を直接入れていた。移植後は HTML 形式の文字列で持つ。
    rightMenuLayout.setObjectForKey(Value(color.HTMLFormat()), TYRMenuBGColor);
}

// 原 -(void)ty_menuselectcolor:(NSMutableArray*)argments
void TYMainController::ty_menuselectcolor(Argments& argments) {
    Args args(ScriptEngine, argments, "menuselectcolor");

    if (rightMenuLayout.count() == 0) {
        rightMenuLayout = Dictionary::dictionaryWithCapacity(8);
    }

    rightMenuLayout.setObjectForKey(Value(getColorWithHTMLFormat(args.string(1)).HTMLFormat()),
                                    TYRMenuSelectColor);
    rightMenuLayout.setObjectForKey(Value(getColorWithHTMLFormat(args.string(2)).HTMLFormat()),
                                    TYRMenuNoSelectColor);
    rightMenuLayout.setObjectForKey(Value(getColorWithHTMLFormat(args.string(3)).HTMLFormat()),
                                    TYRMenuNoDataColor);
}

// 原 -(void)ty_lookbackcolor:(NSMutableArray*)argments
void TYMainController::ty_lookbackcolor(Argments& argments) {
    Args args(ScriptEngine, argments, "lookbackcolor");
    lookbackColor = make<Color>(getColorWithHTMLFormat(args.raw(1)));
}

// 原 -(void)ty_lookbackbutton:(NSMutableArray*)argments
void TYMainController::ty_lookbackbutton(Argments& argments) {
    Args args(ScriptEngine, argments, "lookbackbutton");
    lookbackBtn = Array{Value(args.string(1)), Value(args.string(2)), Value(args.string(3)),
                        Value(args.string(4))};
}

// 原 -(void)ty_getmousepos:(NSMutableArray*)argments
void TYMainController::ty_getmousepos(Argments& argments) {
    // 原実装は [NSEvent mouseLocation]（スクリーン座標）から
    //   スクリーン - ウインドウ原点 - ビュー原点
    // でビュー座標を求めていた（10.2.5 の convertPoint:fromView: のバグ回避）。
    // 移植後のプラットフォーム抽象にはマウス位置の問い合わせが無いため、
    // move_mouse: が受け取った最新のビュー座標を使う（MainView ローカル）。
    Point btnClickPoint = gLastMouseLocation;

    if (btnClickPoint.x < 0) {
        btnClickPoint.x = 0;
    } else if (btnClickPoint.x > VSCREEN_WIDTH) {
        btnClickPoint.x = VSCREEN_WIDTH;
    }

    if (btnClickPoint.y < 0) {
        btnClickPoint.y = 0;
    } else if (btnClickPoint.y > VSCREEN_HEIGHT) {
        btnClickPoint.y = VSCREEN_HEIGHT;
    }
    btnClickPoint.y = VSCREEN_HEIGHT - btnClickPoint.y;

    Args args(ScriptEngine, argments, "getmousepos");
    if (!ScriptEngine) return;

    if (args.count() > 1) {
        Argments evalArg{Value(std::string("mov")), argments.objectAtIndex(1),
                         Value(static_cast<int>(btnClickPoint.x))};
        ScriptEngine->ty_mov(evalArg);
    }
    if (args.count() > 2) {
        Argments evalArg{Value(std::string("mov")), argments.objectAtIndex(2),
                         Value(static_cast<int>(btnClickPoint.y))};
        ScriptEngine->ty_mov(evalArg);
    }
}

// 原 -(void)ty_exec_dll:(NSMutableArray*)argments
void TYMainController::ty_exec_dll(Argments& argments) {
    Args args(ScriptEngine, argments, "exec_dll");
    TYResourceServer::sharedServer()->executeBundle(args.string(1));
    if (ScriptEngine) ScriptEngine->setBreakRun(true);
}

// 原 -(void)ty_getret:(NSMutableArray*)argments
void TYMainController::ty_getret(Argments& argments) {
    const ArgmentPtr arg = argmentAt(argments, 1);
    if (!arg || !ScriptEngine) return;

    if (arg->varType() & TYDigitVarTypeMask) {
        // 原: [NSNumber argmentWithInt:[[TYCCSProxy proxy] returnCode]]
        Argments evalArg{Value(std::string("mov")), argments.objectAtIndex(1)};
        addArgment(evalArg, TYDigitArgment::argmentWithInt(TYCCSProxy::proxy()->returnCode()));
        ScriptEngine->ty_mov(evalArg);
    } else if (arg->varType() == TYStringVarType) {
        // 原: [ [TYCCSProxy proxy] returnString ]
        Argments evalArg{Value(std::string("mov")), argments.objectAtIndex(1)};
        addArgment(evalArg,
                   TYConstStringArgment::argmentWithString(TYCCSProxy::proxy()->returnString()));
        ScriptEngine->ty_mov(evalArg);
    }
}

// 原 -(void)setTrap:(BOOL)aBool
void TYMainController::setTrap(bool aBool) { trapSelectAction = aBool; }

// 原 - (void)changeFont:(id)fontManager
void TYMainController::changeFont(Object* fontManager) {
    if (StageManager) StageManager->changeFont(fontManager);
}

// 原 - (IBAction)changeTextSpeed:(id)sender
void TYMainController::changeTextSpeed(Object* sender) {
    if (SpeedMenu) {
        for (const Ptr<MenuItem>& item : SpeedMenu->items()) {
            if (item) item->setState(NSOffState);
        }
    }

    MenuItem* item = menuItemOf(sender);
    if (!item) return;
    item->setState(NSOnState);

    if (StageManager) StageManager->changeTextSpeed(item->tag());
}

// 原 -(int)selectedSpeedTag
int TYMainController::selectedSpeedTag() const {
    if (SpeedMenu) {
        for (const Ptr<MenuItem>& item : SpeedMenu->items()) {
            if (item && item->state() == NSOnState) return item->tag();
        }
    }
    return -1;
}

// 原 - (IBAction)skipToSelection:(id)sender
void TYMainController::skipToSelection(Object* sender) {
    (void)sender;
    if (StageManager) StageManager->setSkipStatus(TYSelectionSkipMask);
}

// 原 - (IBAction)skipWhileKidoku:(id)sender
void TYMainController::skipWhileKidoku(Object* sender) {
    (void)sender;
    if (ScriptEngine) ScriptEngine->setWatchKidoku(true);
    if (StageManager) StageManager->setSkipStatus(TYKidokuSkipMask);
}

// 原 - (IBAction)versionDisp:(id)sender
void TYMainController::versionDisp(Object* sender) {
    (void)sender;
    runInformationalAlertPanel(kLocalizedScriptVersion, scriptVersionStr, "OK");
}

// 原 - (IBAction)openSaveDialog:(id)sender
void TYMainController::openSaveDialog(Object* sender) {
    (void)sender;
    if (isPossibleEnterSystemMode()) {
        enterSaveLoadMenu(0);
    } else {
        beep();
    }
}

// 原 - (IBAction)openLoadDialog:(id)sender
void TYMainController::openLoadDialog(Object* sender) {
    (void)sender;
    if (isPossibleEnterSystemMode()) {
        enterSaveLoadMenu(1);
    } else {
        beep();
    }
}

// 原 - (void)enterSaveLoadMenu:(int)loadmode
void TYMainController::enterSaveLoadMenu(int loadmode) {
    if (!saveLoadController) return;

    const Array dArray = saveLoadController->dateStrings(loadmode != 0);
    const Array eArray = saveLoadController->existsArray();
    const Dictionary attributes = StageManager ? StageManager->textAttDict() : Dictionary();

    Ptr<TYSaveLoadMenuView> aView = make<TYSaveLoadMenuView>(
        TYVirtualScreenRect(), this, rightMenuLayout, attributes, dArray, eArray, loadmode != 0);
    if (MainView) MainView->addSubview(aView);
    if (MainWindow) MainWindow->makeFirstResponder(aView);
    aView->updatesTrackingRect();
    enterSystemMode();
}

// 原 - (IBAction)openAudioPathWindow:(id)sender
void TYMainController::openAudioPathWindow(Object* sender) {
    (void)sender;

    if (!audioPathController) {
        audioPathController = make<TYAudioPathController>();
        audioPathController->setDelegate(this);
    }

    audioPathController->openWithPath(
        audioSearchPath,
        TYEnviroment::defaultObjectForKey(Value(TYAudioFilePathEnviroment)).stringValue());
}

// 原 - (IBAction)showDebugInfo:(id)sender
void TYMainController::showDebugInfo(Object* sender) {
    (void)sender;
    TYGetDisplayInfo();
    const int line = (ScriptEngine ? ScriptEngine->runLine() : 0) + 1;
    runInformationalAlertPanel(kLocalizedDebugInfo, str("Line:", line), "OK");
}

// 原 -(void)changeAudioPath:(NSString*)aPath
void TYMainController::changeAudioPath(const std::string& aPath) {
    audioSearchPath = aPath;
    TYEnviroment::setObject(Value(audioSearchPath), Value(TYAudioFilePathEnviroment));

    // 原: [audioPathController autorelease]; audioPathController = nil;
    //   このメソッドは audioPathController 自身の呼び出しから戻ってくるため、
    //   ここで即座に破棄すると実行中のフレームが壊れる。予約実行で解放を遅らせる。
    if (audioPathController) {
        Ptr<TYAudioPathController> keepAlive = audioPathController;
        audioPathController.reset();
        performLater(this, 0.0, [keepAlive] { /* ここで keepAlive が解放される */ });
    }

    // BGM演奏中なら即座に再演奏チェック
    if (!bgmPath.empty() && bgmMovie) {
        const bool loop = (bgmMovie->loopMode() == MovieLoopMode::LoopingPlayback);
        if (loop || bgmForceSave) {
            playSound(bgmPath, loop, bgmForceSave);
        }
    }
}

// 原 - (IBAction)windowMode:(id)sender
void TYMainController::windowMode(Object* sender) {
    (void)sender;

    if (!isFullScreenMode) return;

    // システムモード中の変更は都合が悪いので
    if (isSystemMode) {
        beep();
        return;
    }

    isFullScreenMode = false;

    TYEndFullScreen();

    if (MainView) MainView->removeFromSuperview();
    if (MainWindow && MainWindow->contentView() && MainView) {
        MainWindow->contentView()->addSubview(MainView);
    }
    if (MainView) {
        const Rect mainFrame = makeRect(0.0, 0.0, static_cast<double>(VSCREEN_WIDTH),
                                        static_cast<double>(VSCREEN_HEIGHT));
        MainView->setScaling(1.0f);
        MainView->setFrame(mainFrame);
    }

    if (MainWindow) {
        MainWindow->makeFirstResponder(MainView);
        MainWindow->setAcceptsMouseMovedEvents(true);
        MainWindow->makeKeyAndOrderFront();
        Application::shared().setMainWindow(MainWindow);
    }
    if (FullScrrenWindow) {
        FullScrrenWindow->setAcceptsMouseMovedEvents(false);
        FullScrrenWindow->orderOut();
    }

    if (TYEnviroment::boolForKey(Value(TYHideOtherFullScreenEnviroment))) {
        Application::shared().unhideAllApplications();
    }
}

// 原 - (IBAction)fullScreenMode:(id)sender
void TYMainController::fullScreenMode(Object* sender) {
    (void)sender;

    // 原実装は本体全体が #ifndef DEBUG で囲まれていた。移植後は DEBUG 定義に
    // 関係なく同じ動作をする（デバッグビルドでもフルスクリーンへ移行できる）。
    Size fullScreenSize{0.0, 0.0};

    if (isFullScreenMode) return;

    // システムモード中の変更は都合が悪いので
    if (isSystemMode) {
        beep();
        return;
    }

    if (TYEnviroment::boolForKey(Value(TYDisplayResizeAtFullScreenEnviroment))) {
        if (TYEnviroment::boolForKey(Value(TYHideOtherFullScreenEnviroment))) {
            Application::shared().hideOtherApplications();
        }
        fullScreenSize = TYStartFullScreen(VSCREEN_WIDTH, VSCREEN_HEIGHT);
    }

    Rect screenRect = FullScrrenWindow ? FullScrrenWindow->screenRect() : zeroRect();
    if (!isZeroSize(fullScreenSize)) {
        screenRect = makeRect(0.0, screenRect.size.height - fullScreenSize.height,
                              fullScreenSize.width, fullScreenSize.height);
    }

    Rect mainFrame = MainView ? MainView->frame() : TYVirtualScreenRect();
    if (MainView) MainView->removeFromSuperview();
    if (FullScrrenWindow && FullScrrenWindow->contentView() && MainView) {
        FullScrrenWindow->contentView()->addSubview(MainView);
    }
    {
        mainFrame.origin.x = (screenRect.size.width - mainFrame.size.width) / 2;
        mainFrame.origin.y = (screenRect.size.height - mainFrame.size.height) / 2;
    }
    if (MainView) MainView->setFrame(mainFrame);

    if (FullScrrenWindow) {
        FullScrrenWindow->setFrame(screenRect, true);
        FullScrrenWindow->makeFirstResponder(MainView);
        if (TYFullScreenWindow* fullWindow = fullScreenWindowOf(FullScrrenWindow.get())) {
            fullWindow->setLevelToFront();
        }
        FullScrrenWindow->makeKeyAndOrderFront();
        FullScrrenWindow->setAcceptsMouseMovedEvents(true);
        Application::shared().addWindow(FullScrrenWindow);
        Application::shared().setKeyWindow(FullScrrenWindow);
    }
    if (MainWindow) MainWindow->setAcceptsMouseMovedEvents(false);

    isFullScreenMode = true;
}

// 原 -(void)didChangeKeyWindow:(NSNotification*)notification
void TYMainController::didChangeKeyWindow(Notification* notification) {
    if (!isFullScreenMode || !FullScrrenWindow) return;

    TYFullScreenWindow* fullWindow = fullScreenWindowOf(FullScrrenWindow.get());
    if (!fullWindow) return;

    if (notification == nullptr || notification->object() != FullScrrenWindow.get()) {
        fullWindow->setLevelToNormal();
    } else {
        fullWindow->setLevelToFront();
    }
}

// 原 - (IBAction)openBGMVolumeDialog:(id)sender
void TYMainController::openBGMVolumeDialog(Object* sender) {
    (void)sender;

    if (!volumeController) {
        Value temp = TYEnviroment::objectForKey(Value(TYBGMVolumeEnviroment));
        const float bV = temp.isNone() ? defBGMVol : temp.floatValue();

        if (!mode_ext) {
            // 原: [[TYBGMVolumeController alloc] initWithBGMVolume:bV]
            volumeController = make<TYBGMVolumeController>(bV);
        } else {
            temp = TYEnviroment::objectForKey(Value(TYVoiceVolumeEnviroment));
            const float vV = temp.isNone() ? defVoiceVol : temp.floatValue();
            temp = TYEnviroment::objectForKey(Value(TYSEVolumeEnviroment));
            const float sV = temp.isNone() ? defSEVol : temp.floatValue();

            volumeController = make<TYExtVolumeController>(defBGMVol, bV, defVoiceVol, vV, defSEVol,
                                                           sV);
        }
    }
    volumeController->setDelegate(this);
    volumeController->showDialog();
    closeBGMVolumeDialog(volumeController.get());
}

// 原 - (IBAction)preference:(id)sender
void TYMainController::preference(Object* sender) {
    (void)sender;
    TYPreferencePanelController::showDialog();
}

// 原 - (void)changeBGMVolume:(id)sender
void TYMainController::changeBGMVolume(Object* sender) {
    // 原: float volume = [sender floatValue];（sender は BGM 音量スライダー）
    float volume = BGMVolume;
    if (Slider* slider = dynamic_cast<Slider*>(sender)) {
        volume = static_cast<float>(slider->floatValue());
    } else if (Control* control = dynamic_cast<Control*>(sender)) {
        volume = static_cast<float>(control->floatValue());
    }

    BGMVolume = volume;
    if (bgmMovie) bgmMovie->setVolume(volume);
}

// 原 - (void)closeBGMVolumeDialog:(id)sender
void TYMainController::closeBGMVolumeDialog(Object* sender) {
    (void)sender;

    TYEnviroment::setObject(Value(BGMVolume), Value(TYBGMVolumeEnviroment));
    if (mode_ext && volumeController) {
        // 原: [volumeController voiceVolume] / [volumeController seVolume]
        //   mode_ext では実体が TYExtVolumeController なので基底型から変換する。
        if (TYExtVolumeController* ext =
                dynamic_cast<TYExtVolumeController*>(volumeController.get())) {
            TYEnviroment::setObject(Value(ext->voiceVolume()), Value(TYVoiceVolumeEnviroment));
            voiceVol = static_cast<int>(ext->voiceVolume() * 100.0f) - 100;

            TYEnviroment::setObject(Value(ext->seVolume()), Value(TYSEVolumeEnviroment));
            seVol = static_cast<int>(ext->seVolume() * 100.0f) - 100;
        }
    }
}

// 原 - (IBAction)openAutoMode:(id)sender
void TYMainController::openAutoMode(Object* sender) {
    (void)sender;

    // 原: static TYAutoModeController *autoDialog;（初回だけ生成して使い回す）
    static Ptr<TYAutoModeController> autoDialog;
    if (!autoDialog) autoDialog = TYAutoModeController::dialog();

    if (TYEnviroment::objectForKey(Value(TYAutomodeWaitTimeEnviroment)).isNone()) {
        TYEnviroment::setObject(Value(0), Value(TYAutomodeWaitTimeEnviroment));
    }

    const int waitValue =
        TYEnviroment::objectForKey(Value(TYAutomodeWaitTimeEnviroment)).intValue();
    const int waitTypeValue =
        TYEnviroment::objectForKey(Value(TYAutomodeWaitTypeEnviroment)).intValue();
    const int speed = StageManager ? StageManager->userTextSpeed() : 0;

    if (autoDialog->runModalTextSpeed(speed, waitValue,
                                      static_cast<TYAutoModeWaitType>(waitTypeValue)) == NSOKButton) {
        TYEnviroment::setObject(Value(autoDialog->waitNum()), Value(TYAutomodeWaitTimeEnviroment));
        TYEnviroment::setObject(Value(autoDialog->waitType()), Value(TYAutomodeWaitTypeEnviroment));
        if (StageManager) {
            StageManager->setAutoMode(autoDialog->textSpeed(), autoDialog->waitType(),
                                      autoDialog->waitNum());
        }
    }
}

// 原 - (IBAction)eraseTextWindowMode:(id)sender
void TYMainController::eraseTextWindowMode(Object* sender) {
    if (sender != nullptr && !isPossibleEnterSystemMode()) {
        beep();
        return;
    }

    Ptr<TYEraseModeView> aView = make<TYEraseModeView>(TYVirtualScreenRect(), this);
    if (MainView) MainView->addSubview(aView);
    if (MainWindow) MainWindow->makeFirstResponder(aView);
    enterSystemMode();
}

// 原 - (IBAction)openRightclickMenu:(id)sender
void TYMainController::openRightclickMenu(Object* sender) {
    if (sender != nullptr && !isPossibleEnterSystemMode()) {
        beep();
        return;
    }

    if (!menuModeView) {
        const Dictionary attributes = StageManager ? StageManager->textAttDict() : Dictionary();
        menuModeView = make<TYRootMenuView>(TYVirtualScreenRect(), this, attributes,
                                            rightMenuItemArray, rightMenuLayout);
    }

    if (MainView) MainView->addSubview(menuModeView);
    if (MainWindow) MainWindow->makeFirstResponder(menuModeView);
    menuModeView->updatesTrackingRect();

    enterSystemMode();
}

// 原 - (IBAction)enterLookback:(id)sender
void TYMainController::enterLookback(Object* sender) {
    if (sender != nullptr && !isPossibleEnterSystemMode()) {
        beep();
        return;
    }
    if (!StageManager) return;

    const std::vector<Ptr<TYLookbackLayer>> queue = StageManager->lookbackQueue();
    if (queue.empty()) return;

    // ボタン画像生成
    Ptr<TYCellImage> img1;
    Ptr<TYCellImage> img2;
    {
        TYResourceServer* server = TYResourceServer::sharedServer();

        if (lookbackBtn.count() < 4) {
            lookbackBtn = Array{Value("uoncur.bmp"), Value("uoffcur.bmp"), Value("doncur.bmp"),
                                Value("doffcur.bmp")};
        }

        const Ptr<Image> uoncur =
            server->getImage(lookbackBtn.objectAtIndex(1).stringValue(), true);
        const Ptr<Image> uoffcur =
            server->getImage(lookbackBtn.objectAtIndex(0).stringValue(), true);

        const Ptr<Image> doncur =
            server->getImage(lookbackBtn.objectAtIndex(3).stringValue(), true);
        const Ptr<Image> doffcur =
            server->getImage(lookbackBtn.objectAtIndex(2).stringValue(), true);

        if (uoncur && uoffcur) {
            img1 = make<TYCellImage>(std::vector<Ptr<Image>>{uoncur, uoffcur});
        }
        if (doncur && doffcur) {
            img2 = make<TYCellImage>(std::vector<Ptr<Image>>{doncur, doffcur});
        }
    }

    // 原: aDict = [[[StageManager textAttDict] mutableCopy] autorelease];
    //   Dictionary のコピーは実体を共有するため、書き換え前に別ボディを作る。
    Dictionary aDict = copyDictionary(StageManager->textAttDict());
    if (lookbackColor) {
        aDict.setObjectForKey(Value(lookbackColor->HTMLFormat()), NSForegroundColorAttributeName);
    }

    Ptr<TYLookbackView> aView = make<TYLookbackView>(TYVirtualScreenRect(), this, aDict,
                                                     rightMenuLayout, queue, img1, img2);

    if (MainView) MainView->addSubview(aView);
    aView->updatesTrackingRect();
    if (MainWindow) MainWindow->makeFirstResponder(aView);

    enterSystemMode();
}

// 原 - (IBAction)resetGame:(id)sender
void TYMainController::resetGame(Object* sender) {
    if (sender != nullptr) {
        if (menuItemOf(sender) == nullptr) {
            // 原: ![sender respondsToSelector:@selector(tag:)] → 確認パネルを出す
            if (runAlertPanel(kLocalizedResetGame, kLocalizedMayIReset, "OK", std::string(),
                              "Cancel") == NSAlertOtherReturn) {
                return;
            }
        } else if (!isPossibleEnterSystemMode()) {
            // メニューから呼ばれた場合で、遷移できない時。
            beep();
            return;
        } else {
            Argments argments{Value(std::string("systemcall")), Value(std::string("reset"))};
            ty_systemcall(argments);
            return;
        }
    }

    if (status() == TYScriptRunningStatus && ScriptEngine) {
        ScriptEngine->setBreakRun(true);
    }

    setStatus(TYScriptRunningStatus);
    if (ScriptEngine) {
        TYScriptEngine* rawEngine = ScriptEngine;
        performLater(rawEngine, 0.0, [rawEngine] { rawEngine->runScript(); });
    }

    if (bgmMovie) bgmMovie->stop();
    bgmPath.clear();

    if (waveController) waveController.reset();

    autoclickTimer_ = 0;

    if (StageManager) StageManager->resetGame();
    if (ScriptEngine) ScriptEngine->resetGame();
}

// 原 - (IBAction)forceResume:(id)sender
void TYMainController::forceResume(Object* sender) {
    (void)sender;
    if (ScriptEngine) ScriptEngine->runScript();
}

// =============================================================================
// TYController
// =============================================================================

// 原 -(void)select_action
void TYMainController::select_action() {
    if (trapSelectAction && TYStatus != TYPrinting) {
        if (ScriptEngine) ScriptEngine->fireOfTrap();
    }

    switch (TYStatus) {
        case TYClickWaitStatus:
            // 原: [NSObject cancelPreviousPerformRequestsWithTarget:self
            //          selector:@selector(select_action) object:nil]
            cancelPerformRequests(this);
            if (ScriptEngine) ScriptEngine->runScript();
            break;
        case TYPrinting:
            if (StageManager) StageManager->select_action();
            break;
        case TYButtonWaitStatus:
            // 原実装では [MainWindow setAcceptsMouseMovedEvents:NO] が
            // コメントアウトされていた。
            if (StageManager) StageManager->select_action();
            break;
        case TYSelectStatus:
            if (StageManager) StageManager->select_action();
            break;
        default:
            break;
    }
}

// 原 -(IBAction)cancel_action:(id)sender
void TYMainController::cancel_action(Object* sender) {
    switch (TYStatus) {
        case TYButtonWaitStatus:
            if (StageManager) StageManager->cancel_action(sender);
            break;
        case TYSelectStatus:
            openRightclickMenu(nullptr);
            break;
        case TYScriptRunningStatus:
        case TYClickWaitStatus:
            break;
        default:
            if (StageManager) StageManager->cancel_action(sender);
            break;
    }
}

// 原 -(void)up_action
void TYMainController::up_action() {
    switch (TYStatus) {
        case TYButtonWaitStatus:
        case TYSelectStatus:
        case TYPrinting:
            if (StageManager) StageManager->up_action();
            break;
        default:
            break;
    }
}

// 原 -(void)down_action
void TYMainController::down_action() {
    switch (TYStatus) {
        case TYButtonWaitStatus:
        case TYSelectStatus:
            if (StageManager) StageManager->down_action();
            break;
        default:
            break;
    }
}

// 原 -(void)move_mouse:(NSPoint)point
void TYMainController::move_mouse(Point point) {
    // ty_getmousepos: が参照する最新のポインタ位置（MainView ローカル座標）。
    gLastMouseLocation = point;

    switch (TYStatus) {
        case TYButtonWaitStatus:
        case TYSelectStatus:
            if (StageManager) StageManager->move_mouse(point);
            break;
        default:
            break;
    }
}

// 原 -(void)other_action:(id)code
void TYMainController::other_action(Value code) {
    switch (TYStatus) {
        case TYButtonWaitStatus:
            if (StageManager) StageManager->other_action(code);
            break;
        default:
            break;
    }
}

// =============================================================================
// システムモード
// =============================================================================

// 原 -(void)enterSystemMode
void TYMainController::enterSystemMode() {
    isSystemMode = true;

    switch (TYStatus) {
        case TYPrinting:
            if (StageManager) StageManager->enterSystemMode();
            break;
        case TYScriptRunningStatus:
            if (ScriptEngine) {
                ScriptEngine->setBreakRun(true);
                // 原: [NSObject cancelPreviousPerformRequestsWithTarget:ScriptEngine
                //          selector:@selector(runScript) object:nil]
                cancelPerformRequests(ScriptEngine);
            }
            break;
        default:
            break;
    }
    // 原: [MainView setImage:[StageManager visualLayer]];
    if (MainView && StageManager) MainView->setImage(StageManager->visualLayer());
}

// 原 -(void)exitSystemModeResumeStatus:(BOOL)aBool
void TYMainController::exitSystemModeResumeStatus(bool aBool) {
    switch (TYStatus & (TYRmodeStatusMask - 1)) {
        case TYPrinting:
        case TYSelectStatus:
            if (StageManager) StageManager->exitSystemModeResumeStatus(aBool);
            break;
        case TYScriptRunningStatus:
            if (ScriptEngine) {
                TYScriptEngine* rawEngine = ScriptEngine;
                performLater(rawEngine, 0.1, [rawEngine] { rawEngine->runScript(); });
            }
            break;
        default:
            break;
    }

    isSystemMode = false;
}

// 原 -(BOOL)isPossibleEnterSystemMode
bool TYMainController::isPossibleEnterSystemMode() const {
    // ユーザからの要請によってシステムモードへ移行可能な状態か返す。
    if (isSystemMode) return false;

    switch (TYStatus) {
        case TYPrinting:
            return StageManager ? StageManager->isPossibleEnterSystemMode() : false;
        case TYSelectStatus:
            return true;
        default:
            return false;
    }
}

// =============================================================================
// コマンドテーブル（原 respondsToSelector: + performSelector: の置き換え）
//
// コマンド名 = 原 selector から "ty_" と末尾の ':' を除いたもの。
// 原 selector の綴りをそのまま残すため menu_window / menu_full のように
// アンダーラインを含む名前もある。
// =============================================================================
void TYMainController::registerCommands() {
    registerCommand("savenumber", [this](Argments& a) { ty_savenumber(a); });
    registerCommand("savefileexist", [this](Argments& a) { ty_savefileexist(a); });
    registerCommand("savetime", [this](Argments& a) { ty_savetime(a); });
    registerCommand("filelog", [this](Argments& a) { ty_filelog(a); });
    registerCommand("mp3", [this](Argments& a) { ty_mp3(a); });
    registerCommand("mp3save", [this](Argments& a) { ty_mp3save(a); });
    registerCommand("mp3loop", [this](Argments& a) { ty_mp3loop(a); });
    registerCommand("mp3stop", [this](Argments& a) { ty_mp3stop(a); });
    registerCommand("play", [this](Argments& a) { ty_play(a); });
    registerCommand("playonce", [this](Argments& a) { ty_playonce(a); });
    registerCommand("bgm", [this](Argments& a) { ty_bgm(a); });
    registerCommand("bgmonce", [this](Argments& a) { ty_bgmonce(a); });
    registerCommand("playstop", [this](Argments& a) { ty_playstop(a); });
    registerCommand("avi", [this](Argments& a) { ty_avi(a); });
    registerCommand("mpegplay", [this](Argments& a) { ty_mpegplay(a); });
    registerCommand("v", [this](Argments& a) { ty_v(a); });
    registerCommand("wave", [this](Argments& a) { ty_wave(a); });
    registerCommand("waveloop", [this](Argments& a) { ty_waveloop(a); });
    registerCommand("wavestop", [this](Argments& a) { ty_wavestop(a); });
    registerCommand("dv", [this](Argments& a) { ty_dv(a); });
    registerCommand("dwave", [this](Argments& a) { ty_dwave(a); });
    registerCommand("dwaveloop", [this](Argments& a) { ty_dwaveloop(a); });
    registerCommand("dwavestop", [this](Argments& a) { ty_dwavestop(a); });
    registerCommand("stop", [this](Argments& a) { ty_stop(a); });
    registerCommand("caption", [this](Argments& a) { ty_caption(a); });
    registerCommand("versionstr", [this](Argments& a) { ty_versionstr(a); });
    registerCommand("click", [this](Argments& a) { ty_click(a); });
    registerCommand("autoclick", [this](Argments& a) { ty_autoclick(a); });
    registerCommand("wait", [this](Argments& a) { ty_wait(a); });
    registerCommand("delay", [this](Argments& a) { ty_delay(a); });
    registerCommand("spi", [this](Argments& a) { ty_spi(a); });
    registerCommand("soundpressplgin", [this](Argments& a) { ty_soundpressplgin(a); });
    registerCommand("mode_ext", [this](Argments& a) { ty_mode_ext(a); });
    registerCommand("automode_time", [this](Argments& a) { ty_automode_time(a); });
    registerCommand("defmp3vol", [this](Argments& a) { ty_defmp3vol(a); });
    registerCommand("voicevol", [this](Argments& a) { ty_voicevol(a); });
    registerCommand("defvoicevol", [this](Argments& a) { ty_defvoicevol(a); });
    registerCommand("sevol", [this](Argments& a) { ty_sevol(a); });
    registerCommand("defsevol", [this](Argments& a) { ty_defsevol(a); });
    registerCommand("mp3vol", [this](Argments& a) { ty_mp3vol(a); });
    registerCommand("kidokuskip", [this](Argments& a) { ty_kidokuskip(a); });
    registerCommand("kidokumode", [this](Argments& a) { ty_kidokumode(a); });
    registerCommand("reset", [this](Argments& a) { ty_reset(a); });
    registerCommand("menu_window", [this](Argments& a) { ty_menu_window(a); });
    registerCommand("menu_full", [this](Argments& a) { ty_menu_full(a); });
    registerCommand("savename", [this](Argments& a) { ty_savename(a); });
    registerCommand("systemcall", [this](Argments& a) { ty_systemcall(a); });
    registerCommand("rmenu", [this](Argments& a) { ty_rmenu(a); });
    registerCommand("menusetwindow", [this](Argments& a) { ty_menusetwindow(a); });
    registerCommand("menuselectcolor", [this](Argments& a) { ty_menuselectcolor(a); });
    registerCommand("lookbackcolor", [this](Argments& a) { ty_lookbackcolor(a); });
    registerCommand("lookbackbutton", [this](Argments& a) { ty_lookbackbutton(a); });
    registerCommand("getmousepos", [this](Argments& a) { ty_getmousepos(a); });
    registerCommand("exec_dll", [this](Argments& a) { ty_exec_dll(a); });
    registerCommand("getret", [this](Argments& a) { ty_getret(a); });
}

}  // namespace ty
