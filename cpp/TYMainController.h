// =============================================================================
//  ty/TYMainController.h
//  移植元：source/TYMainController.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYMAINCONTROLLER_H
#define TY_TYMAINCONTROLLER_H

#include <string>

#include "Foundation.h"
#include "TYArgment.h"
#include "TYSaveDataCoding.h"

namespace ty {

class TYScriptEngine;
class TYStageManager;
class TYSoundController;
class TYSaveLoadManager;
class TYBGMVolumeController;
class TYAudioPathController;
class TYVisualNovelView;
class TYMenuModeView;
class TYMovieControllerView;

// 原 #define。printf 書式のまま保持する（ty::format(SAVEDATA_NAME, n) で使う）。
inline constexpr char SAVEDATA_NAME[] = "save%d.msav";
inline constexpr char REGISTRY_NAME[] = "REGISTRY.plist";
inline constexpr char AUDIO_TEMP[] = ".temp";
inline constexpr int DIRECT_WAVE_MAX = 51;
inline constexpr int DIRECT_WAVE_REPLAY = 50;

// 原 @protocol TYController
class TYController {
public:
    virtual ~TYController() = default;
    virtual void select_action() = 0;
    virtual void cancel_action(Object* sender) = 0;
    virtual void up_action() = 0;
    virtual void down_action() = 0;
    virtual void move_mouse(Point point) = 0;
    virtual void other_action(Value code) = 0;
};

// 状態定義定数（原 TYMainController 内の `enum { ... } TYStatus;`）。
// 原コードでは TYScriptEngine / TYStageManager からも裸の名前で参照されるため、
// クラス外（namespace ty）に置いて同じ使い勝手を保つ。
enum {
    TYScriptRunningStatus = 1,  // スクリプト動作中
    //TYEffectStatus,  // エフェクトの表示処理中(スクリプト動作中と同義なので統合）
    TYClickWaitStatus = 2,  // クリック待ち
    TYTimeWaitStatus = 3,   // 時間待ちイベント
    //TYClickAndTimeWaitStatus,  // 時間、クリックのどちらも受け付ける(クリック待ちと統合）
    TYSelectStatus = 4,     // 選択肢を待つ
    TYButtonWaitStatus = 5, // ボタン選択を待つ
    TYPrinting = 6,         // 文字列表示中
    TYRmodeStatusMask = 8,
};

// Appのデレゲート、および各Viewに対するコントローラーの役割を果たす。
class TYMainController : public Object, public TYController, public TYSaveDataCoding,
                         public CommandReceiver {
public:
    TYMainController();
    ~TYMainController() override;

    std::string className() const override { return "TYMainController"; }

    // ---------------------------------------------------------------------
    // 生成・ライフサイクル
    // 原 +(id)controller（唯一のインスタンスを返す。所有はアプリ側）
    // ---------------------------------------------------------------------
    static TYMainController* controller();
    // 原 +alertAndTerminate:msg:
    static void alertAndTerminate(const std::string& title, const std::string& msg);

    // 原 -applicationDidFinishLaunching: / -applicationShouldTerminate:
    // applicationShouldTerminate の戻り値は原 NSApplicationTerminateReply
    // （1 = NSTerminateNow / 0 = NSTerminateCancel）。
    void applicationDidFinishLaunching(Notification* aNote);
    int applicationShouldTerminate(Application* sender);

    // ---------------------------------------------------------------------
    // ユーティリティ
    // ---------------------------------------------------------------------
    void disableContextMenu();

    void setAudioPath(const std::string& aPath);

    void setStatus(int aStatus);
    int status() const;

    // 原 -saveLocalData: / -loadLocalData:（引数は NSNumber* → int）
    void saveLocalData(int number);
    bool loadLocalData(int number);

    // TYSaveDataCoding
    Value encodeWithSaveData() const override;
    void decodeWithSaveData(Object* object) override;

    int autoclickTimer() const;

    // 原 -setImage: / -setImage:inRect:（引数の個数違いで多重定義）
    void setImage(Ptr<Image> aImage);
    void setImage(Ptr<Image> aImage, Rect inRect);
    Ptr<Image> image() const;
    void directDrawImage(Ptr<Image> sourceImage, Rect inRect, Rect fromRect);
    // 原 -makeImageFromMainView（失敗時は空ポインタ = 原 nil）
    Ptr<Image> makeImageFromMainView();
    void setNeedsDisplayMainView(bool needs);
    void setAcceptsMouseMovedEvents(bool flag);

    Window* mainWindow() const;

    // ---------------------------------------------------------------------
    // サウンド／ムービー（private 扱い）
    // ---------------------------------------------------------------------
    void playSound(const std::string& argment, bool aBool, bool save);  // private
    void playWaveSound(const std::string& argment, bool aBool);         // private
    void playWaveChannel(int ch, const std::string& aPath, bool aBool); // private
    void playMovie(const std::string& aPath, bool aBool);
    void endCheckMovie();
    void endPlayMovie();
    // 原 -idleTimer:（.m のみで定義されていたヘルパ）
    void idleTimer(Object* sender);

    // ---------------------------------------------------------------------
    // MainView のフォーカス操作
    // ---------------------------------------------------------------------
    void lockFocusMainView();
    void unlockFocusMainView();

    // 原 -changeFont:（NSFontManager* → Object*）
    void changeFont(Object* fontManager);

    int selectedSpeedTag() const;

    // recept Notification
    void didChangeKeyWindow(Notification* notification);

    void setEnableAutomode(bool aBool);

    // ---------------------------------------------------------------------
    // メニュー／ダイアログのアクション（原 -(IBAction)xxx:(id)sender）
    // ---------------------------------------------------------------------
    void changeTextSpeed(Object* sender);
    void skipToSelection(Object* sender);
    void skipWhileKidoku(Object* sender);
    void openAutoMode(Object* sender);
    void versionDisp(Object* sender);
    void openSaveDialog(Object* sender);
    void openLoadDialog(Object* sender);
    void openAudioPathWindow(Object* sender);
    void showDebugInfo(Object* sender);
    void windowMode(Object* sender);
    void fullScreenMode(Object* sender);
    void openBGMVolumeDialog(Object* sender);
    void eraseTextWindowMode(Object* sender);
    void preference(Object* sender);
    void resetGame(Object* sender);
    void forceResume(Object* sender);
    void openRightclickMenu(Object* sender);
    void enterLookback(Object* sender);

    // 原 -closeBGMVolumeDialog: / -changeBGMVolume:
    void closeBGMVolumeDialog(Object* sender);
    void changeBGMVolume(Object* sender);
    // 原 -changeAudioPath:（TYAudioPathController の delegate 実装）
    void changeAudioPath(const std::string& aPath);

    // ---------------------------------------------------------------------
    // システムモード
    // ---------------------------------------------------------------------
    void enterSystemMode();
    void exitSystemModeResumeStatus(bool aBool);
    void enterYesNoModeTitle(const std::string& title, const std::string& yAction,
                             const std::string& nAction);
    bool isPossibleEnterSystemMode() const;

    // 原 -enterSaveLoadMenu:
    void enterSaveLoadMenu(int loadmode);

    void setTrap(bool aBool);

    // TYController（原 @protocol TYController の実装）
    void select_action() override;
    void cancel_action(Object* sender) override;
    void up_action() override;
    void down_action() override;
    void move_mouse(Point point) override;
    void other_action(Value code) override;

    // ---------------------------------------------------------------------
    // 公開ハンドラ（原 -ty_xxx: 。CommandReceiver のコマンド表から呼ばれる）
    // コマンド名は "ty_" を除いた小文字名（例：ty_systemcall → "systemcall"）。
    // ---------------------------------------------------------------------
    void ty_savenumber(Argments& argments);
    void ty_savefileexist(Argments& argments);
    void ty_savetime(Argments& argments);
    void ty_filelog(Argments& argments);
    void ty_mp3(Argments& argments);
    void ty_mp3save(Argments& argments);
    void ty_mp3loop(Argments& argments);
    void ty_mp3stop(Argments& argments);
    void ty_play(Argments& argments);
    void ty_playonce(Argments& argments);
    void ty_bgm(Argments& argments);
    void ty_bgmonce(Argments& argments);
    void ty_playstop(Argments& argments);
    void ty_avi(Argments& argments);
    void ty_mpegplay(Argments& argments);
    void ty_v(Argments& argments);
    void ty_wave(Argments& argments);
    void ty_waveloop(Argments& argments);
    void ty_wavestop(Argments& argments);
    void ty_dv(Argments& argments);
    void ty_dwave(Argments& argments);
    void ty_dwaveloop(Argments& argments);
    void ty_dwavestop(Argments& argments);
    void ty_stop(Argments& argments);
    void ty_caption(Argments& argments);
    void ty_versionstr(Argments& argments);
    void ty_click(Argments& argments);
    void ty_autoclick(Argments& argments);
    void ty_wait(Argments& argments);
    void ty_delay(Argments& argments);
    void ty_spi(Argments& argments);
    void ty_soundpressplgin(Argments& argments);
    void ty_mode_ext(Argments& argments);
    void ty_automode_time(Argments& argments);
    void ty_defmp3vol(Argments& argments);
    void ty_voicevol(Argments& argments);
    void ty_defvoicevol(Argments& argments);
    void ty_sevol(Argments& argments);
    void ty_defsevol(Argments& argments);
    void ty_mp3vol(Argments& argments);
    void ty_kidokuskip(Argments& argments);
    void ty_kidokumode(Argments& argments);
    void ty_reset(Argments& argments);
    void ty_menu_window(Argments& argments);
    void ty_menu_full(Argments& argments);
    void ty_savename(Argments& argments);
    void ty_systemcall(Argments& argments);
    void ty_rmenu(Argments& argments);
    void ty_menusetwindow(Argments& argments);
    void ty_menuselectcolor(Argments& argments);
    void ty_lookbackcolor(Argments& argments);
    void ty_lookbackbutton(Argments& argments);
    void ty_getmousepos(Argments& argments);
    void ty_exec_dll(Argments& argments);
    void ty_getret(Argments& argments);

protected:
    // ---- アウトレット（原 IBOutlet。nib の代わりにコードで設定する） ----
    Ptr<Menu> MainMenu;
    Ptr<TYVisualNovelView> MainView;  // TYVisualNovelView 固有の API を使うため派生型で保持
    Ptr<Window> MainWindow;
    Ptr<Window> FullScrrenWindow;  // 原スペルミスをそのまま保持
    Ptr<Menu> SpeedMenu;           // 原 NSMenu（-itemArray で項目を列挙）
    Ptr<MenuItem> SkipMenu;        // 原 NSMenuItem（-setTitle:/-setAction:）
    Ptr<MenuItem> NScrMenu;        // 原 NSMenuItem（-submenu で NSMenu を取得）
    Ptr<Menu> ContextMenu;

    Ptr<Window> targetWindow;
    Ptr<View> defaultContentView;

    Ptr<TYSaveLoadManager> saveLoadController;

    // 原 NSMovieView *BGMView; → MoviePlayer
    Ptr<MoviePlayer> bgmMovie;
    // 原 Movie qtMovie; → MoviePlayer（QuickTime ハンドルの代替）
    Ptr<MoviePlayer> qtMovie;
    // 原 NSTimer *gMyTimer;
    TimerToken gMyTimer = 0;
    std::string bgmPath;
    bool bgmForceSave = false;
    std::string tmpPath;

    bool isFullScreenMode = false;

    // 原実装ではどちらも生成後 retain し続ける（実質シングルトン）ため非所有参照。
    TYScriptEngine* ScriptEngine = nullptr;
    TYStageManager* StageManager = nullptr;

    std::string audioSearchPath;
    // 原 int autoclickTimer;（同名メソッド -autoclickTimer があるため改名）
    int autoclickTimer_ = 0;

    // 原 `enum { ... } TYStatus;` のメンバ（状態値は namespace ty の定数）
    int TYStatus = TYScriptRunningStatus;

    std::string scriptVersionStr;

    bool trapSelectAction = false;

    Ptr<TYAudioPathController> audioPathController;

    float BGMVolume = 1.0f;
    // 原 TYExtVolumeController *volumeController;
    // 実体は TYBGMVolumeController / TYExtVolumeController のどちらも入るため基底型で保持する
    // （.cpp で mode_ext のとき dynamic_cast する）。
    Ptr<TYBGMVolumeController> volumeController;
    float defBGMVol = 1.0f;
    float defVoiceVol = 1.0f;
    float defSEVol = 1.0f;
    Ptr<TYSoundController> waveController;
    Ptr<TYSoundController> directWaveController[DIRECT_WAVE_MAX];
    int voiceVol = 0;
    int seVol = 0;
    Set usingDirectWaveCannelSet;

    bool mode_ext = false;
    bool enable_automode = false;
    int automode_time = 0;

    bool isModal = false;

    Ptr<MoviePlayer> movieView;
    Ptr<TYMovieControllerView> ctrlView;

    // 右クリックメニュー
    Array rightMenuItemArray;
    Dictionary rightMenuLayout;
    Ptr<TYMenuModeView> menuModeView;
    bool isSystemMode = false;
    // 原 NSColor *lookbackColor;（nil 可）→ 空ポインタを nil として扱う
    Ptr<Color> lookbackColor;
    Array lookbackBtn;

private:
    // コマンドテーブル登録（原 respondsToSelector: + performSelector: の置き換え）
    void registerCommands();
};

// 右クリックメニューのレイアウト辞書キー（原 NSString* const）
extern const std::string TYRMenuFontSize;
extern const std::string TYRMenuFontPitchSize;
extern const std::string TYRMenuShadowed;
extern const std::string TYRMenuBold;
extern const std::string TYRMenuBGColor;
extern const std::string TYRMenuSelectColor;
extern const std::string TYRMenuNoSelectColor;
extern const std::string TYRMenuNoDataColor;

extern const std::string TYVoicePlayNotification;

}  // namespace ty

#endif  // TY_TYMAINCONTROLLER_H
