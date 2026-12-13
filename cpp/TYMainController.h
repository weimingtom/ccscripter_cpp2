//
//  TYMainController.h
//  Tukuyomi
//
//  Created by toveta on Tue Sep 25 2001.
//  Copyright (c) 2001 toveta. All rights reserved.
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

#pragma once //TY_TYMAINCONTROLLER_H

#include <string>
#include <cocoa/Cocoa.h>
#include "TYArgment.h" //originally no
#include "TYSaveDataCoding.h"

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

inline constexpr char SAVEDATA_NAME[] = "save%d.msav";
inline constexpr char REGISTRY_NAME[] = "REGISTRY.plist";
inline constexpr char AUDIO_TEMP[] = ".temp";
inline constexpr int DIRECT_WAVE_MAX = 51;
inline constexpr int DIRECT_WAVE_REPLAY = 50;

class TYController {
public:
    virtual void select_action() = 0;
    virtual void cancel_action(Object* sender) = 0;
    virtual void up_action() = 0;
    virtual void down_action() = 0;
    virtual void move_mouse(Point point) = 0;
    virtual void other_action(Value code) = 0;



    virtual ~TYController() = default;
};

class TYScriptEngine;
class TYStageManager;
class TYSoundController;
//@class TYSaveLoadDialogController;
class TYSaveLoadManager;
class TYBGMVolumeController;
class TYAudioPathController;
class TYVisualNovelView;
class TYMenuModeView;
class TYMovieControllerView;

//originally TYRmodeStatusMask here

// Appのデレゲート、および各Viewに対するコントローラーの役割を果たす。
class TYMainController : public Object, public TYController, public TYSaveDataCoding, public CommandReceiver {
protected:
    Ptr<Menu> MainMenu;
    Ptr<TYVisualNovelView> MainView;
    Ptr<Window> MainWindow;
    Ptr<Window> FullScrrenWindow;
    Ptr<Menu> SpeedMenu;
    Ptr<MenuItem> SkipMenu;
    Ptr<MenuItem> NScrMenu;
    Ptr<Menu> ContextMenu;

    Ptr<Window> targetWindow;
    Ptr<View> defaultContentView;

    Ptr<TYSaveLoadManager> saveLoadController;

    Ptr<MoviePlayer> bgmMovie;
    Ptr<MoviePlayer> qtMovie;
    TimerToken gMyTimer = 0;
    std::string bgmPath;
    bool bgmForceSave = false;
    std::string tmpPath;

    bool isFullScreenMode = false;
    
    TYScriptEngine* ScriptEngine = nullptr;
    TYStageManager* StageManager = nullptr;

    std::string audioSearchPath;
    int autoclickTimer_ = 0;
    
    // 状態定義定数
//enum {
//    TYScriptRunningStatus = 1,  // スクリプト動作中
//    //TYEffectStatus,  // エフェクトの表示処理中(スクリプト動作中と同義なので統合）
//    TYClickWaitStatus = 2,  // クリック待ち
//    TYTimeWaitStatus = 3,   // 時間待ちイベント
//    //TYClickAndTimeWaitStatus,  // 時間、クリックのどちらも受け付ける(クリック待ちと統合）
//    TYSelectStatus = 4,     // 選択肢を待つ
//    TYButtonWaitStatus = 5, // ボタン選択を待つ
//    TYPrinting = 6,         // 文字列表示中
//    TYRmodeStatusMask = 8,
//};  
    int TYStatus = TYScriptRunningStatus;

    std::string scriptVersionStr;

    bool trapSelectAction = false;

    Ptr<TYAudioPathController> audioPathController;

    float BGMVolume = 1.0f;
    Ptr<TYBGMVolumeController> volumeController;
    float defBGMVol = 1.0f, defVoiceVol = 1.0f, defSEVol = 1.0f;
    Ptr<TYSoundController> waveController;
    Ptr<TYSoundController> directWaveController[DIRECT_WAVE_MAX];
    int voiceVol = 0, seVol = 0;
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
    Ptr<Color> lookbackColor;
    Array lookbackBtn;
public:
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

    void enterSystemMode();
    void exitSystemModeResumeStatus(bool aBool);
    void enterYesNoModeTitle(const std::string& title, 
	                         const std::string& yAction,
                             const std::string& nAction);
    bool isPossibleEnterSystemMode() const;

    static void alertAndTerminate(const std::string& title, const std::string& msg);
    static TYMainController* controller();

//- (void)openSaveLoadDialog:(int)loadmode;
    void enterSaveLoadMenu(int loadmode);

    void closeBGMVolumeDialog(Object* sender);
    void changeBGMVolume(Object* sender);

    void setStatus(int aStatus);
    int status() const;
    void saveLocalData(int number);
    bool loadLocalData(int number);

    int autoclickTimer() const;
    void setTrap(bool aBool);
//-(void)endButton;

    void setImage(Ptr<Image> aImage);
    void setImage(Ptr<Image> aImage, Rect inRect);
    Ptr<Image> image() const;
    void directDrawImage(Ptr<Image> sourceImage, Rect inRect, Rect fromRect);
    Ptr<Image> makeImageFromMainView();
    void setNeedsDisplayMainView(bool needs);
    void setAcceptsMouseMovedEvents(bool flag);

    void disableContextMenu();

    void playSound(const std::string& argment, bool aBool, bool save);  // private
    void playWaveSound(const std::string& argment, bool aBool);         // private
    void playWaveChannel(int ch, const std::string& aPath, bool aBool); // private
    void playMovie(const std::string& aPath, bool aBool);
    void endCheckMovie();
    void endPlayMovie();

    void lockFocusMainView();
    void unlockFocusMainView();
    Window* mainWindow() const;

    void changeFont(Object* fontManager);

    void setAudioPath(const std::string& aPath);

    int selectedSpeedTag() const;
// recept Notification
    void didChangeKeyWindow(Notification* notification);

    void setEnableAutomode(bool aBool);

// 公開ハンドラ
    void ty_playstop(Argments& argments);
    void ty_defvoicevol(Argments& argments);
    void ty_defsevol(Argments& argments);
    void ty_systemcall(Argments& argments);
    void ty_menusetwindow(Argments& argments);
    void ty_dwave(Argments& argments);





private:
    void registerCommands();

public:
    TYMainController();
    ~TYMainController() override;
    std::string className() const override { return "TYMainController"; }
    void applicationDidFinishLaunching(Notification* aNote);
    int applicationShouldTerminate(Application* sender);
    void idleTimer(Object* sender);
    Value encodeWithSaveData() const override;
    void decodeWithSaveData(Object* object) override;



    void changeAudioPath(const std::string& aPath);





    void select_action() override;
    void cancel_action(Object* sender) override;
    void up_action() override;
    void down_action() override;
    void move_mouse(Point point) override;
    void other_action(Value code) override;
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


    void ty_avi(Argments& argments);
    void ty_mpegplay(Argments& argments);
    void ty_v(Argments& argments);
    void ty_wave(Argments& argments);
    void ty_waveloop(Argments& argments);
    void ty_wavestop(Argments& argments);
    void ty_dv(Argments& argments);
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
	
    void ty_sevol(Argments& argments);
    void ty_mp3vol(Argments& argments);
    void ty_kidokuskip(Argments& argments);
    void ty_kidokumode(Argments& argments);
    void ty_reset(Argments& argments);
    void ty_menu_window(Argments& argments);
    void ty_menu_full(Argments& argments);
    void ty_savename(Argments& argments);
    void ty_rmenu(Argments& argments);
    void ty_menuselectcolor(Argments& argments);
    void ty_lookbackcolor(Argments& argments);
    void ty_lookbackbutton(Argments& argments);
    void ty_getmousepos(Argments& argments);
    void ty_exec_dll(Argments& argments);
    void ty_getret(Argments& argments);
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
