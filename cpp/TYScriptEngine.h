// =============================================================================
//  ty/TYScriptEngine.h
//  移植元：source/TYScriptEngine.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYSCRIPTENGINE_H
#define TY_TYSCRIPTENGINE_H

#include <functional>
#include <string>

#include "Foundation.h"
#include "TYArgment.h"
#include "TYLoopValue.h"
#include "TYSaveDataCoding.h"

namespace ty {

class TYFileLog;
class TYStageManager;
class TYMainController;
class TYScripterValues;
class NscrParser;

// スクリプトファイルの読み込み、変換、初期化、内部処理を一手に引き受けるクラス。
// 原実装ではコマンド名から `ty_xxx:` セレクタを組み立てて performSelector: していた。
// 移植後は CommandReceiver のコマンドテーブルで同じディスパッチを行う。
class TYScriptEngine : public Object, public TYSaveDataCoding, public CommandReceiver {
public:
    TYScriptEngine();
    ~TYScriptEngine() override;

    std::string className() const override { return "TYScriptEngine"; }

    // 原 +sharedEngine
    static TYScriptEngine* sharedEngine();

    // 原 -initWithContentsOfFile:
    static Ptr<TYScriptEngine> createWithContentsOfFile(const std::string& path);
    bool initWithContentsOfFile(const std::string& path);

    // 処理を依頼するオブジェクトを指定（原 -setController:stageManager:）
    void setController(TYMainController* cont, TYStageManager* manager);

    TYMainController* controller() const { return controller_; }
    TYStageManager* stageManager() const { return stageManager_; }

    void runScript();
    // 原 -(BOOL)eval:
    bool eval(Argments& argments);
    bool breakRun() const { return breakRun_; }
    void setBreakRun(bool aFlag) { breakRun_ = aFlag; }
    // 行の終了を通知
    void lineEnd();
    void jump(unsigned int target);
    void labeljump(const std::string& label);
    void labeljump(const std::string& label, int line, bool reverse);
    void jumpToLoopEnd();
    void saveExternalData();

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

    // TYSaveDataCoding
    Value encodeWithSaveData() const override;
    void decodeWithSaveData(Object* object) override;

    // 公開ハンドラ
    void ty_mov(Argments& argments);
    void ty_goto(Argments& argments);
    void ty_nsa(Argments& argments);
    void ty_trap(Argments& argments);

private:
    // コマンドテーブル登録（原 respondsToSelector: + performSelector: の置き換え）
    void registerCommands();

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
};

inline constexpr char DEFALUT_NSA_ARCHIVE[] = "arc%s.nsa";
inline constexpr char GLOBAL_SAVEFILE_NAME[] = "gloval.sav";
inline constexpr char LABELLOG_FILENAME[] = "NScrllog.dat";
inline constexpr char KIDOKU_FILENAME[] = "ccs_kidoku.dat";

// 複数行にまたがるコマンド名（原 MULTILINE_CMD_STRINGS）
inline const std::vector<std::string> MULTILINE_CMD_STRINGS = {"select", "selnum", "selgosub", "csel"};

// 例外名は ty/foundation/Exception.h で宣言済み
// （TYNScriptRunTimeErrorException / TYNScriptSyntaxErrorException）。

}  // namespace ty

#endif  // TY_TYSCRIPTENGINE_H
