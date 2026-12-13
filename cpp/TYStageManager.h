//
//  TYStageManager.h
//  Tukuyomi
//
//  Created by toveta on Sun Aug 19 2001.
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

#pragma once //TY_TYSTAGEMANAGER_H

#include <functional>
#include <map>
#include <string>
#include <vector>
#include <foundation/Foundation.h>
#include "TYArgment.h"
#include "TYEffecter.h"
#include "TYScriptEngine.h" //originally after TYSaveDataCoding.h
#include "TYMainController.h"  // TYController
#include "TYSaveDataCoding.h"
#include "TYEffectGenerater.h" //originally before TYEffecter.h

class TYSelectionManager;
class TYStandingChar;
class TYWaitCursor;
class TYExtraButtonManager;
class TYNovelLayer;
class TYLookbackLayer;
class TYNScrSprite;
class TYCellImage;
class TYBar;
enum TYSkipStatusMask {
    TYNoSkip = 0,
    TYOnetimeSkipMask = 1,
    TYSelectionSkipMask = 1 << 1,
    TYKidokuSkipMask = 1 << 2,
    TYAutoModeSkipMask = 1 << 3,
    TYEffectCancelSkipMask = TYSelectionSkipMask | TYKidokuSkipMask ,
    TYNoTimeWaitSkipMask = TYOnetimeSkipMask | TYSelectionSkipMask | TYKidokuSkipMask,
};

inline constexpr int BAR_NUMBER_MAX = 99;

// オフスクリーンバッファの変更を行うクラス。テキスト表示中の制御も兼ねてる
class TYStageManager : public Object, public TYController, public TYSaveDataCoding, public CommandReceiver, public TYEffectDelegate {
protected:
    TYMainController* controller = nullptr;  // イメージを引き渡すコントローラー。
    TYScriptEngine* engine = nullptr;        // スクリプトエンジン
    Ptr<Image> compositeLayer_;  // 画像レイヤーとテキストレイヤーを統合したレイヤー
    std::map<int, Ptr<TYEffectDefinitionValue>> effectDefDict;
    Ptr<TYEffectGenerater> effectGenerater;  // エフェクト効果作成クラス
    Object* afterEffectTarget = nullptr;     // エフェクト終了時に叩かれるオブジェクト
    std::function<void()> afterEffectAction;  // 同セレクタ
    Object* afterEffectObject = nullptr;      // 同引数オブジェクト
    //TYEffecter *effecter; // エフェクトを実現する下請けオブジェクト。
    
    Ptr<Image> visualLayer_;  // 背景とか立ちキャラとかスプライトとか。
    
    // 背景情報
    Ptr<Image> bgImage;
    std::string bgPath;
    Rect bgRect;  // 背景の描画領域
    
    // 立ちキャラ情報
    double underline = 0.0;  // 原 float underline
    Ptr<TYStandingChar> leftCharImage;
    Ptr<TYStandingChar> centerCharImage;
    Ptr<TYStandingChar> rightCharImage;
    
    // スプライト
    std::vector<Ptr<TYNScrSprite>> spriteArray;
    int humanz = 25;          // 立ち絵がこの番号までのスプライトの上に表示される。
    bool isUseHumanz = false;  // スクリプト中からhumanz命令が使われたことを示すフラグ。
    bool isWindowback = false;  // スプライトをテキストウインドウの上に描画する。
    Array hideSpriteArray;      // allsphide 命令で一時的にvisible:NO にしたスプライト
    
    // 特殊フィルタ
    Data monocroSample;  
    int nega = 0;
    
    //NSMutableArray *textQueue;
    Ptr<TYNovelLayer> novelLayer;  // 文字とテキストウインドウのレイヤー
    Ptr<LayoutManager> layoutManager;
    std::string textQueue;
    
    Ptr<Image> overNovelLayer;
    
    TextAttributes textAttDict_;
    TextAttributes textShadowAttDict_;
    std::string textFontName;
    Font textFont;
    Size displayFontSize;  // 実際に表示されるフォントのサイズ
    
    bool novelLayerOn = false;  // テキストウインドウ表示フラグ
    bool eraseTextWindow = true;
    
    int textLeftOffset = 0;
    int textTopOffset = 0;
    int textColumn = 0;
    int textRow = 0;
    int textFontWidth_ = 0;
    int textFontHeight_ = 0;
    Color textFontColor; 
    int textPitchx_ = 0;
    int textPitchy = 0;
    int* textSpeed = nullptr;
    int userTextSpeed_ = 0;
    int scriptTextSpeed = 0;
    Array defaultSpeed;
    int selectedSpeedTag = 0;
    bool textBold = false;
    bool textShadowed = false;
    
    int locateX = 0;
    
    Ptr<Image> textWindow;
    Color textWindowColor;
    bool textWindowIsColor = false;
    std::string textWindowPath;
    Rect textWindowRect_;
    //NSPoint textWindowPoint;
    //NSSize textWindowSize;

public:
    enum TYTPStatus { // テキスト表示状態時のステータス
        TYTPOff,
        TYTPPrinting,
        TYTPClickWait,
        TYTPTimeWait,
    }; TYTPStatus tpStatus = TYTPOff;
protected:
    bool waitNewPage = false;      // 改頁待ちフラグ
    bool forceClickWait = false;   // 強制クリック待ちフラグ
    bool forceWaitNewPage = false;  // 強制改ページ待ちフラグ
    bool invalidNewLine = false;   // 次改行無効フラグ
    CharacterSet clickStrSet;
    int clickStrUnderLimit = 0;
    CharacterSet hyphenationSet;  // 禁則処理用文字セット

    int nowColumn = 0;
    int nowRow = 0;
    int nowStorageLength = 0;
    int nowStorageOffset = 0;
    
    //NSString *textQueue;

    // エフェクト終了後に起動するメソッドとレシーバー
    /*
    id nextTarget;
    id nextObject;
    SEL nextSelector;
    */
    
    // ボタン処理関連
    Ptr<TYExtraButtonManager> buttonManager;
    int beforeSelectButtonID = 0;
    std::string buttonTargetValue;
    bool releaseButtonAfterSelect = false;
    bool isDrawButton = false;
    Value btnTime;
    Date btnStartDate;
    
    // 選択肢処理
    Ptr<TYSelectionManager> selectionManager;
    int beforeSelectIndex = 0;
    Array selectAction;
    Color selectColor;
    Color unSelectColor;
    
    // スキップ制御
    int skipStatus_ = 0;
    int automodeWait = 0;
    int automodeWaitType = 0;
    int waitCountOfChar = 0;
    bool playingSoundFlg = false;
    bool waitFinishSound = false;
    bool waitFinishSoundOnBtnTime2 = false;

    // クリック待ちカーソル
    Ptr<TYWaitCursor> clickWaitCursor;
    Ptr<TYWaitCursor> pageWaitCursor;
    Ptr<TYWaitCursor> currentCursor;
    
    bool linepage = false, linepageWait = false;
    
    // システムカスタマイズ
    std::string textgosubLabel;
    bool isPage = false;
    Array cselInfo;  // 文字列、コマンドの順に格納。
    std::vector<Ptr<TYCellImage>> cselImage;
    
    // 回想バッファ
    std::vector<Ptr<TYLookbackLayer>> lookbackQueue_;
    
    // バー
    std::map<int, Ptr<TYBar>> barDict;
public:
    static TYStageManager* sharedManager();

    static void setModeSVGA();

    void setController(TYMainController* aController, TYScriptEngine* aEngine);

    void enterSystemMode();
    void exitSystemModeResumeStatus(bool aBool);
    bool isPossibleEnterSystemMode();

    void loadTextWindow(const std::string& path);
    void loadBGImage(const std::string& aPath);
    void addSprite(const Argments& argments, bool aBool);  // スプライトを追加

    void startSelect(const Array& messages, const Array& respondArray);
 
    void updateStage();  // 画像の再構築
    void updateStageOnlyButton();
    Ptr<Image> visualLayer() const { return visualLayer_; }
    Ptr<Image> compositeLayer() const { return compositeLayer_; }
    void changeVisualLayer(Value effectNum);  // 背景等に変更があったときに呼ばれる
    void flushNovelLayer();  // novelLayerの初期化とcompositeLayerの再描画。
    void startEraseTextWindow(Value effectNum);
//-(void)setNextPerformSelector:(SEL)aSelector target:(id)target withObject:(id)object;
    std::vector<Ptr<TYLookbackLayer>> lookbackQueue() const { return lookbackQueue_; }

//-(void)addTextQueue:(NSString*)aString; // テキストをキューに追加
    void textPrint(const std::string& aString);  // テキストの表示開始
    void drawTextWindow();
    Rect textWindowRect() const { return textWindowRect_; }
    void drawChar(const std::string& charStr, const Color& color, int column, int row);
    void drawAttStr(const AttributedString& str, int column, int row);
    Point drawPoint() const;
    void setSkipStatus(int aStatus);
    int skipStatus() const { return skipStatus_; }
    void setClickWait(bool pageWait);
//-(void)rectOfColumnRange:(NSRange)columnRange rowRange:(NSRange)rowRange;
//-(void)ty_bg:(NSString*)path effectNo:(int)effectNo; // 背景画像変更

    void resetGame();

    int status() const { return static_cast<int>(tpStatus); }
    void setStatus(int aStatus);

    void printing();
    void resumePrinting();
    void automode_select_action();  // Automodeフラグを保持したままになる。

// 公開ハンドラ
    void ty_select(Argments& argments);
    void ty_spstr(Argments& argments);
    void ty_textclear(Argments& argments);
    void ty_lookbackflush(Argments& argments);

//-(void)setTextWindow:(NSArray)argments;
    void makeAttributeDict();  // フォントの修飾情報の再構築
    Dictionary textAttDict() const;
    int textFontWidth() const { return textFontWidth_; }
    int textFontHeight() const { return textFontHeight_; }
    int textPitchx() const { return textPitchx_; }
    bool isShadow() const { return textShadowed; }

    void changeFont(Object* fontManager);
    void changeTextSpeed(int index);
    void setAutoMode(int speed, 
	                 int type, 
					 int wait);
    int userTextSpeed() const { return userTextSpeed_; }

    void startButtonWait(const Argments& argments, bool aBool);
    void changeSelectedButton(unsigned int btnIndex);
    void responseButton(int result);
    void changeSelection(int index);
    void responseSelection();
    void makeCselImage();

// sprite operation
    Rect rectOfSprite(int idNo);
    void setSprite(int idNo, bool aBool);
    void setSprite(int idNo, int cellNo);

/* delegate methods of EffectGeneraters*/
    void changeEffectionImage(Image* drawImage) override;
    void effectFinished() override;

// notification
    void updateSprites(Notification* aNotification);   // from TYNScrSprite
    void startWaveSound(Notification* aNotification);  // from TYWaveController
    void stopWaveSound(Notification* aNotification);

//#define VSCREEN_WIDTH 640
//#define VSCREEN_HEIGHT 480

//extern int VSCREEN_WIDTH;
//extern int VSCREEN_HEIGHT;

//inline constexpr char LD_LOCATE_LEFT[] = "l";
//inline constexpr char LD_LOCATE_CENTER[] = "c";
//inline constexpr char LD_LOCATE_RIGHT[] = "r";
//inline constexpr char CL_LOCATE_ALL[] = "a";
//inline constexpr int WINDOW_EFFECT_NO = -2;
//inline constexpr int SHADOW_TICKNESS = 1;
//inline constexpr int SPRITE_MAX = 255;
//inline constexpr char DEFAULT_TEXTWINDOW[] = "#999999";
//inline constexpr int CSEL_SPRITE_NO = 500;
//extern const std::string CSEL_LABEL;















    void ty_effect(Argments& argments);
    void ty_windoweffect(Argments& argments);
    void ty_setwindow(Argments& argments);
    void ty_erasetextwindow(Argments& argments);
    void ty_textoff(Argments& argments);
    void ty_texton(Argments& argments);
    void ty_bg(Argments& argments);
    void ty_transmode(Argments& argments);
    void ty_underline(Argments& argments);
    void ty_ld(Argments& argments);
    void ty_cl(Argments& argments);
    void ty_humanz(Argments& argments);
    void ty_lsp(Argments& argments);
    void ty_lsph(Argments& argments);
    void ty_csp(Argments& argments);
    void ty_vsp(Argments& argments);
    void ty_msp(Argments& argments);
    void ty_amsp(Argments& argments);
    void ty_cell(Argments& argments);
    void ty_allsphide(Argments& argments);
    void ty_allspresume(Argments& argments);
    void ty_bar(Argments& argments);
    void ty_barclear(Argments& argments);
    void ty_monocro(Argments& argments);
    void ty_nega(Argments& argments);
    void ty_print(Argments& argments);
    void ty_repaint(Argments& argments);
    void ty_btndef(Argments& argments);
    void ty_btntime(Argments& argments);
    void ty_btntime2(Argments& argments);
    void ty_btn(Argments& argments);
    void ty_spbtn(Argments& argments);
    void ty_cellcheckspbtn(Argments& argments);
    void ty_exbtn(Argments& argments);
    void ty_exbtn_d(Argments& argments);
    void ty_btnwait(Argments& argments);
    void ty_btnwait2(Argments& argments);
    void ty_textbtnwait(Argments& argments);
    void ty_selectbtnwait(Argments& argments);
    void ty_getbtntimer(Argments& argments);
    void ty_gettext(Argments& argments);
    void ty_blt(Argments& argments);
    void ty_ofscpy(Argments& argments);
    void ty_selectcolor(Argments& argments);
    void ty_csel(Argments& argments);
    void ty_getcselnum(Argments& argments);
    void ty_cselbtn(Argments& argments);
    void ty_cselgoto(Argments& argments);

    void ty_selgosub(Argments& argments);
    void ty_selnum(Argments& argments);
    void ty_br(Argments& argments);
    void ty_locate(Argments& argments);

    void ty_puttext(Argments& argments);
    void ty_clickstr(Argments& argments);
    void ty_linepage(Argments& argments);
    void ty_defaultspeed(Argments& argments);
    void ty_textspeed(Argments& argments);
    void ty_skipoff(Argments& argments);
    void ty_quakex(Argments& argments);
    void ty_quakey(Argments& argments);
    void ty_quake(Argments& argments);
    void ty_setcursor(Argments& argments);
    void ty_abssetcursor(Argments& argments);
    void ty_textgosub(Argments& argments);
    void ty_ispage(Argments& argments);
    void ty_texec(Argments& argments);
    void ty_windowback(Argments& argments);

    void quakeFinished() override;
    void select_action() override;
    void cancel_action(Object* sender) override;
    void up_action() override;
    void down_action() override;
    void move_mouse(Point point) override;
    void other_action(Value code) override;
    Value encodeWithSaveData() const override;
    void decodeWithSaveData(Object* object) override;
    TYStageManager();
    ~TYStageManager() override;
    std::string className() const override { return "TYStageManager"; }
private:
    void registerCommands();
    void startAppearTextWindow(Value effectNum);
};


Size TYVirtualScreenSize();
Rect TYVirtualScreenRect();
Rect TYFromRect(Point* aPoint, Size* aSize, Size* aScreenSize);

inline constexpr TYStageManager::TYTPStatus TYTPOff = TYStageManager::TYTPOff; //FIXME:originally outside class
inline constexpr TYStageManager::TYTPStatus TYTPPrinting = TYStageManager::TYTPPrinting;
inline constexpr TYStageManager::TYTPStatus TYTPClickWait = TYStageManager::TYTPClickWait;
inline constexpr TYStageManager::TYTPStatus TYTPTimeWait = TYStageManager::TYTPTimeWait;



extern int VSCREEN_WIDTH;
extern int VSCREEN_HEIGHT;
inline constexpr char LD_LOCATE_LEFT[] = "l";
inline constexpr char LD_LOCATE_CENTER[] = "c";
inline constexpr char LD_LOCATE_RIGHT[] = "r";
inline constexpr char CL_LOCATE_ALL[] = "a";
inline constexpr int WINDOW_EFFECT_NO = -2;
inline constexpr int SHADOW_TICKNESS = 1;
inline constexpr int SPRITE_MAX = 255;
inline constexpr char DEFAULT_TEXTWINDOW[] = "#999999";
inline constexpr int CSEL_SPRITE_NO = 500;
extern const std::string CSEL_LABEL;



