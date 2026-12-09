//
//  TYScriptEngine.h
//  Tukuyomi
//
//  Created by toveta on Thu Jun 07 2001.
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
#pragma once //TY_TYSCRIPTENGINE_H
// スクリプトファイルの読み込み、変換、初期化、内部処理を一手に引き受けるクラスです。
#include <functional>
#include <string>
#include <cocoa/Cocoa.h>
#include "TYArgment.h"
#include "TYSaveDataCoding.h"
#include "TYLoopValue.h" //before TYSaveDataCoding

class TYFileLog;
class TYStageManager;
class TYMainController;
class TYScripterValues;
class NscrParser;
class TYScriptEngine : public Object, public TYSaveDataCoding, public CommandReceiver {
private:
    TYMainController* controller_ = nullptr;
    TYStageManager* stageManager_ = nullptr;

    bool breakRun_ = false;
    Array ScriptArray_;
    Data currentData_;  // 処理中の行を保存しておくバッファー
    unsigned int runColumn_ = 0;
    unsigned int runLine_ = 0;
    TYScriptPoint savePoint_;
    unsigned char newLineCode_[3] = {0, 0, 0};
    Array returnStack_;           // gosub 系ルーチンのコール地点のスタック
    Set multiLineCmdStringSet_;   // 複数行にまたがるコマンドの設定
    Array loopStack_;             // for~next ループのスタック

    Dictionary numAliases_;  // ユーザー定義エイリアス
    Dictionary strAliases_;
    Ptr<TYScripterValues> scripterValues_;  // ユーザー定義変数領域
    bool globalOn_ = false;
    std::string nsaDir_;

    Ptr<TYFileLog> labelLog_;
    
    Date timerStartDate_;  // waittimer 命令用の内部タイマ

    std::string labelWithTrap_;
    bool fireOfTrap_ = false;

    Dictionary labelDict_;

    Data kidokuData_;
    unsigned char* kidokuptr_ = nullptr;
    bool isWatchKidoku_ = false;
    
    TYScriptPoint textgosubPoint_;
    int textgosubPointIndex_ = 0;
    
    Set undefinedComSet_;
public:
    static TYScriptEngine* sharedEngine();
    bool initWithContentsOfFile(const std::string& path);

// 処理を依頼するオブジェクトを指定
    void setController(TYMainController* cont, TYStageManager* manager);

    void runScript();
    bool eval(Argments& argments);
    bool breakRun() const { return breakRun_; }
    void setBreakRun(bool aFlag) { breakRun_ = aFlag; }
   
    void lineEnd();  // 行の終了を通知
    void jump(unsigned int target);
    void labeljump(const std::string& label);
    void labeljump(const std::string& label, int line, bool reverse);
    void jumpToLoopEnd();
    void saveExternalData();
//-(void)saveGlobal;
//-(void)saveLabelLog;

    int runLine() const { return static_cast<int>(runLine_); }
    void moveRunLine(int aInt);
    void incRunColumn();
    void resetRunColumn();

    void registLoop(char* currentchars);
    void registLoopTargetID(Value varID, Value initValue, Value limitValue, Value stepValue);
    int splitArgNormal(char* currentchars, Argments& cmdArray);
    int splitArgCondition(char** currentcharsptr, bool trueflg);
    bool isMultLineSupport(const std::string& command);
    char* nextLine();
    Value getIdNoOfArgment(const TYArgment& argment);
    Value getArrayIdOfArgment(const std::string& argment);
    Value getValueOfArgment(ArgmentPtr argment);
    std::string getStringOfArgment(ArgmentPtr argment);
    Value getEffectNoOfArgments(const Argments& argments);
    std::string stringOfReplaceVars(const std::string& aString);
    bool judgefchk(const std::string& file);
    bool judgelchk(const std::string& label);
    bool judgeCondition(const std::string& condition, bool aBool);

    void addLabelLog(const std::string& string);

    Value intNumberWithVarID(Value varID);
    Value stringValueWithVarID(Value varID);
    Value intNumberWithAlias(const std::string& aStr);
    Value stringValueWithAlias(const std::string& aStr);

    void movRepeat(int repeatTimes, Argments& argments);

    void fireOfTrap();

    void fireOfTextgosub(const std::string& aLabel);

    void enableKidoku();  // 既読スキップをフォロー開始
    void setWatchKidoku(bool aBool);

    void resetGame();

    bool isModeSVGA() const;
    int scanGlobalValue();

    void startPrint(const std::string& aStr);

// 公開ハンドラ
    void ty_mov(Argments& argments);
    void ty_goto(Argments& argments);
    void ty_nsa(Argments& argments);
    void ty_trap(Argments& argments);






public:
    static Ptr<TYScriptEngine> createWithContentsOfFile(const std::string& path);
    TYScriptEngine();
    ~TYScriptEngine() override;
    std::string className() const override { return "TYScriptEngine"; }
    TYMainController* controller() const { return controller_; }
    TYStageManager* stageManager() const { return stageManager_; }
    Value encodeWithSaveData() const override;
    void decodeWithSaveData(Object* object) override;
private:
    void registerCommands();
};

inline constexpr char DEFALUT_NSA_ARCHIVE[] = "arc%s.nsa";
inline constexpr char GLOBAL_SAVEFILE_NAME[] = "gloval.sav";
inline constexpr char LABELLOG_FILENAME[] = "NScrllog.dat";
inline constexpr char KIDOKU_FILENAME[] = "ccs_kidoku.dat";











inline const std::vector<std::string> MULTILINE_CMD_STRINGS = {"select", "selnum", "selgosub", "csel"};





