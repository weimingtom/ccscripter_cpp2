//
//  TYScriptEngine.m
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

#include "TYScriptEngine.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>

#include "NscrParser.tab.h"
#include "TYAliasArgment.h"
#include "TYArrayVarArgment.h"
#include "TYConstStringArgment.h"
#include "TYEnviroment.h"
#include "TYFileLog.h"
#include "TYIntVarArgment.h"
#include "TYMainController.h"
#include "TYMiscUtil.h"
#include "TYNsaArchiver.h"
#include "TYResourceServer.h"
#include "TYScripterValues.h"
#include "TYStageManager.h"
#include "TYStringVarArgment.h"
#include "foundation/Encoding.h"
#include "foundation/StringUtil.h"

// =============================================================================
//  原ファイル内の static 定義・マクロ相当（ファイル内限定）
// =============================================================================
namespace {

// 原: #define MAX_LINE_LENGTH 1024
constexpr int MAX_LINE_LENGTH = 1024;

// 原: myisdigit / myishexdigit / myisalpha / myisalnum / myvarchar
// 原実装は SJIS のバイト列を対象にしていたため、引数は unsigned char として扱う。
bool myisdigit(unsigned char c) { return c >= '0' && c <= '9'; }
bool myisalpha(unsigned char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}
bool myisalnum(unsigned char c) { return myisdigit(c) || myisalpha(c); }
bool myvarchar(unsigned char c) {
    return myisalnum(c) || c == '%' || c == '$' || c == '[' || c == ']' || c == '?';
}

// 原: #define getbit(b,i)
bool getbit(const unsigned char* b, unsigned int i) {
    return (b[i >> 3] & (1 << (i & 0x7))) != 0;
}
void setbit(unsigned char* b, unsigned int i) {
    b[i >> 3] |= static_cast<unsigned char>(1 << (i & 0x7));
}

// 原: typedef enum { TYNoArgContext,... } TYArgContext
enum TYArgContext {
    TYNoArgContext = -1,
    TYUndefinedArgContext,
    TYOperandArgContext,
    TYStringArgContext,
    TYIntergerArgContext,
    TYSeparaterArgContext,
    TYChainArgContext,
};

int slideColumn(char** ptr, unsigned int toColumn);  // 列スキップ処理
int get_item(char** ptr, std::string& buffer);
std::string get_vararg(char** ptr);
void space_skip(char** ptr);
int chkNext(char** ptr, int stColumn);

// UTF-8 文字列を NUL 終端付きの可変バッファにする。
// 原実装の [currentString getCSJISData] + mutableBytes に相当するが、
// 移植後の内部表現は UTF-8 なので SJIS 変換は行わない。
Data makeCStringData(const std::string& text) {
    Data data;
    if (!text.empty()) data.appendBytes(text.data(), text.size());
    data.appendByte(0);
    return data;
}

// 原: static __inline__ TYScriptPoint TYMakeScriptPoint(unsigned,unsigned)
TYScriptPoint TYMakeScriptPoint(unsigned int line, unsigned int column) {
    TYScriptPoint scPoint;
    scPoint.line = line;
    scPoint.column = column;
    return scPoint;
}

// 数値（または数値引数）を Value から取り出す。
// 原実装では Argment の -intNumber が呼ばれていた。
Value intNumberOfValue(const Value& value) {
    if (ArgmentPtr argment = std::dynamic_pointer_cast<TYArgment>(value.objectPtrValue())) {
        return argment->intNumber();
    }
    return value;
}

// 引数（Value は Argment か素の文字列・数値）の「元のテキスト」を取り出す。
// 原実装の [argments objectAtIndex:i] を NSString として扱っていた箇所に相当する。
//  - TYConstStringArgment / TYStringVarArgment / TYFchkStringArgment は stringObj
//  - TYAliasArgment は（エイリアス解決前の）rawString
//  - 数値引数は数値の文字列化
std::string rawStringOfValue(const Value& value) {
    if (ArgmentPtr argment = std::dynamic_pointer_cast<TYArgment>(value.objectPtrValue())) {
        switch (argment->argType()) {
            case TYConstStringArgType:
            case TYStringVarArgType:
            case TYFchkArgType:
                return argment->stringObj();
            case TYAliasArgType:
                return argment->rawString();
            case TYDigitArgType:
            case TYIntVarArgType:
                return argment->intNumber().stringValue();
        }
        return argment->stringObj();
    }
    if (value.isObject() || value.isOwnedObject()) {
        // Argment 以外のオブジェクト（ループ値など）。Value::description() の
        // 再帰を避けるため、オブジェクト自身の description を直接呼ぶ。
        Object* object = value.objectValue();
        return object ? object->description() : std::string();
    }
    return value.stringValue();
}

// 原: [[argments objectAtIndex:i] lowercaseString]
std::string lowercasedTextOfValue(const Value& value) { return lowercase(rawStringOfValue(value)); }

// 引数を「文字列」として取り出す。Argment なら -stringObj、素の文字列ならその値。
// （原実装は NSMutableArray に NSString と Argment の両方が入り得たため、
//   移植後の Argments でも Value の文字列と Argment の両方を受け付ける）
std::string textOfValue(const Value& value) {
    if (ArgmentPtr argment = std::dynamic_pointer_cast<TYArgment>(value.objectPtrValue())) {
        return argment->stringObj();
    }
    if (value.isObject() || value.isOwnedObject()) {
        Object* object = value.objectValue();
        return object ? object->description() : std::string();
    }
    return value.stringValue();
}

// 原: カレンダー日付から年・月・日・時・分・秒を取り出す部分
struct CalendarNow {
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    int second = 0;
};

CalendarNow calendarNow() {
    const std::time_t now = std::time(nullptr);
    std::tm tmv{};
#if defined(_WIN32)
    localtime_s(&tmv, &now);
#else
    localtime_r(&now, &tmv);
#endif
    CalendarNow result;
    result.year = tmv.tm_year + 1900;
    result.month = tmv.tm_mon + 1;
    result.day = tmv.tm_mday;
    result.hour = tmv.tm_hour;
    result.minute = tmv.tm_min;
    result.second = tmv.tm_sec;
    return result;
}

// 原: static int slideColumn(char **ptr,unsigned toColumn)
// 行中の列（':' 区切り）を toColumn 個ぶん読み飛ばす。行末に達したら 1 を返す。
int slideColumn(char** ptr, unsigned int toColumn) {
    unsigned int column = 0;
    bool escape = false;

    while (column < toColumn) {
        if (**ptr == '\0') {
            return 1;  // line up
        }
        if (**ptr == '"') {
            escape = escape ? false : true;
        }
        if ((!escape) && (**ptr == ':')) {
            column++;
        }
        (*ptr)++;
    }
    return 0;
}

// 引数を取得し、そのコンテキストを返す（原 static int get_item(char**,char*)）。
// buffer は原実装の char バッファに相当する（NUL 終端は不要）。
int get_item(char** ptr, std::string& buffer) {
    int context = TYUndefinedArgContext;

    buffer.clear();

    if ((**ptr == '%') || (**ptr == '?')) {
        context = TYIntergerArgContext;
        buffer = get_vararg(ptr);
        return context;
    } else if (**ptr == '$') {
        context = TYStringArgContext;
        buffer = get_vararg(ptr);
        return context;
    } else if (**ptr == '"') {
        context = TYStringArgContext;
        buffer += **ptr;
        (*ptr)++;
        while (**ptr && **ptr != '"') {
            buffer += **ptr;
            (*ptr)++;
        }
        // 原実装は終端の '"' を無条件にコピーして進める（無い場合は NUL を飛ばす）。
        // 移植後はバッファ終端を越えないよう、閉じ引用符があるときだけ進める。
        if (**ptr == '"') {
            buffer += **ptr;
            (*ptr)++;
        }
        return context;
    } else if (**ptr == '(') {
        // MEMO (string) string string 構文に対応
        std::string strbuffer;
        context = TYStringArgContext;

        buffer += **ptr;
        (*ptr)++;
        while (**ptr && std::isspace(static_cast<unsigned char>(**ptr))) {
            buffer += **ptr;
            (*ptr)++;
        }
        get_item(ptr, strbuffer);
        buffer += strbuffer;
        while (**ptr && std::isspace(static_cast<unsigned char>(**ptr))) {
            buffer += **ptr;
            (*ptr)++;
        }
        if (**ptr) {
            buffer += **ptr;
            (*ptr)++;
        }
        // second
        while (**ptr && std::isspace(static_cast<unsigned char>(**ptr))) {
            buffer += **ptr;
            (*ptr)++;
        }
        get_item(ptr, strbuffer);
        // Obj-C のパーサで楽するために必ずスペースを追加
        buffer += strbuffer + " ";
        // third
        while (**ptr && std::isspace(static_cast<unsigned char>(**ptr))) {
            buffer += **ptr;
            (*ptr)++;
        }
        get_item(ptr, strbuffer);
        buffer += strbuffer;

        return context;
    } else if (myisdigit(static_cast<unsigned char>(**ptr)) || (**ptr == '-')) {
        context = TYIntergerArgContext;
        buffer += **ptr;
        (*ptr)++;
        while (**ptr && myisdigit(static_cast<unsigned char>(**ptr))) {
            buffer += **ptr;
            (*ptr)++;
        }
        return context;
    } else if (myisalpha(static_cast<unsigned char>(**ptr))) {
        context = TYUndefinedArgContext;
        while (**ptr && myisalnum(static_cast<unsigned char>(**ptr))) {
            buffer += **ptr;
            (*ptr)++;
        }
        return context;
    } else if (**ptr && std::strchr("!<>=", **ptr) != nullptr) {
        context = TYOperandArgContext;
        while (**ptr && std::strchr("!<>=", **ptr) != nullptr) {
            buffer += **ptr;
            (*ptr)++;
        }
        return context;
    } else if (**ptr == ',') {
        context = TYSeparaterArgContext;
        buffer += **ptr;
        (*ptr)++;
        return context;
    } else if (**ptr == '&') {
        context = TYChainArgContext;
        while (**ptr && **ptr == '&') {
            buffer += **ptr;
            (*ptr)++;
        }
        return context;
    } else if (**ptr == '*' || **ptr == '#') {
        context = TYStringArgContext;
        buffer += **ptr;
        (*ptr)++;
        while (**ptr && myisalnum(static_cast<unsigned char>(**ptr))) {
            buffer += **ptr;
            (*ptr)++;
        }
        return context;
    }

    return TYNoArgContext;
}

// 原: static int get_vararg(char** ptr,char* buffer)
std::string get_vararg(char** ptr) {
    std::string buffer;

    while (**ptr) {
        if (myisalnum(static_cast<unsigned char>(**ptr))) {
            while (**ptr && myvarchar(static_cast<unsigned char>(**ptr))) {
                buffer += **ptr;
                (*ptr)++;
            }
            return buffer;
        } else {
            buffer += **ptr;
            (*ptr)++;
        }
    }
    return buffer;
}

// 原: static void space_skip(char** ptr)
void space_skip(char** ptr) {
    while (**ptr && std::isspace(static_cast<unsigned char>(**ptr))) (*ptr)++;
}

// 原: static int chkNext(char**,int)
int chkNext(char** ptr, int stColumn) {
    int result = -1;
    const int start = stColumn < 0 ? 0 : stColumn;

    for (int column = start; !slideColumn(ptr, static_cast<unsigned int>(column)); column++) {
        space_skip(ptr);
        if (std::strncmp("next", *ptr, 4) == 0) {
            result = column;
            break;
        }
    }
    return result;
}

// 原 TYInputStrController（InputStrDialog.nib）は nib 依存のため移植対象外。
// ここでは同じ構成（キャプション＋入力欄＋OK/Cancel）をコードで組み立て、
// 原 -runModalForWindow: の代わりにイベントループを回す。
// 無頭バックエンドではキー入力の経路が無いため、既定値をそのまま返す。
class InputStrDialog {
public:
    InputStrDialog() { build(); }

    // 原 -runModalCaption:defaultStr:length:notAscii: は
    // NSOKButton / NSCancelButton を返していた。移植後は入力文字列を返す。
    std::string runModal(const std::string& caption, const std::string& defaultStr, int maxLength,
                         bool notAscii);

private:
    void build();
    // 原 -textDidChange: の入力チェック（最大文字数・全角チェック）
    bool validate(const std::string& text, int maxLength, bool notAscii) const;

    Ptr<Window> window_;
    Ptr<View> content_;
    Ptr<TextField> input_;
    Ptr<Button> okButton_;
    Ptr<Button> cancelButton_;
};

void InputStrDialog::build() {
    window_ = make<Window>(makeRect(0, 0, 400, 120), static_cast<unsigned int>(TitledWindowMask));
    content_ = make<View>(makeRect(0, 0, 400, 120));
    window_->setContentView(content_);

    input_ = make<TextField>(makeRect(20, 60, 360, 24));
    input_->setEditable(true);
    content_->addSubview(input_);

    okButton_ = make<Button>(makeRect(215, 20, 80, 28));
    okButton_->setTitle("OK");
    content_->addSubview(okButton_);

    cancelButton_ = make<Button>(makeRect(305, 20, 80, 28));
    cancelButton_->setTitle("Cancel");
    content_->addSubview(cancelButton_);
}

bool InputStrDialog::validate(const std::string& text, int maxLength, bool notAscii) const {
    // 最大文字数チェック（原実装は SJIS バイト長で判定していた）
    if (maxLength > 0 && static_cast<int>(cSJISStringLength(text)) > maxLength) {
        return false;
    }
    // 全角チェック：原実装は「文字数*2 != SJISバイト長」で ASCII 混在を検出していた
    if (notAscii) {
        if (static_cast<int>(charCount(text)) * 2 != static_cast<int>(cSJISStringLength(text))) {
            return false;
        }
    }
    return true;
}

std::string InputStrDialog::runModal(const std::string& caption, const std::string& defaultStr,
                                     int maxLength, bool notAscii) {
    window_->setTitle(caption);
    input_->setStringValue(defaultStr);

    bool finished = false;
    bool accepted = false;
    okButton_->setTarget([&finished, &accepted] {
        accepted = true;
        finished = true;
    });
    cancelButton_->setTarget([&finished, &accepted] {
        accepted = false;
        finished = true;
    });

    window_->makeKeyAndOrderFront();
    window_->makeFirstResponder(input_);

    // 原: [[NSApplication sharedApplication] runModalForWindow:window]
    // 無頭では入力経路が無いため既定値で確定する（ハングしない）。
    if (!Application::shared().isHeadless()) {
        while (!finished) {
            Application::shared().stepEventLoop(0.01);
        }
    }

    window_->orderOut();
    window_->close();

    if (!accepted) {
        return defaultStr;
    }

    const std::string result = input_->stringValue();
    if (!validate(result, maxLength, notAscii)) {
        // 原 -textDidChange: は入力前の文字列に戻してビープを鳴らす。
        beep();
        return defaultStr;
    }
    return result;
}

// セーブデータ辞書の受け渡し用ラッパ（ty/TYSaveDataCoding.h の
// SaveDataDictionary を使う。ここでは定義しない）。

}  // namespace

// 原: static id sharedEngine;
// 変数はファイル内に置き、コンストラクタで設定する（原 +sharedEngine）。
namespace {
TYScriptEngine* gSharedEngine = nullptr;
}  // namespace

// =============================================================================
//  生成・破棄
// =============================================================================

// 原 -initWithContentsOfFile: のうち、ファイルに依存しない初期化。
// 原実装は init 内でこれらのインスタンス変数を初期化し、
// 最後に sharedEngine = self を代入していた。
TYScriptEngine::TYScriptEngine() {
    for (const std::string& command : MULTILINE_CMD_STRINGS) {
        multiLineCmdStringSet_.addObject(Value(command));
    }
    returnStack_ = Array();
    loopStack_ = Array();
    numAliases_ = Dictionary();
    strAliases_ = Dictionary();
    labelDict_ = Dictionary();
    timerStartDate_ = Date();
    textgosubPointIndex_ = -1;
    undefinedComSet_ = Set();
    scripterValues_ = TYScripterValues::ScripterValues();

    // コマンド表の登録（原 respondsToSelector: + performSelector: の置き換え）
    registerCommands();

    // 原: sharedEngine = self;
    // 引数（TYIntVarArgment 等）は sharedEngine() 経由でエンジンを参照するため、
    // 初期化の最初に設定しておく。
    gSharedEngine = this;
}

TYScriptEngine::~TYScriptEngine() {
    // performSelector:afterDelay: で予約した runScript をキャンセルする。
    cancelPerformRequests(this);
    if (gSharedEngine == this) {
        gSharedEngine = nullptr;
    }
}

// プログラム中で起動するエンジンは常に一つ。それを返す。
TYScriptEngine* TYScriptEngine::sharedEngine() { return gSharedEngine; }

// 原 +initWithContentsOfFile: 相当（失敗＝nil を空ポインタで表す）
Ptr<TYScriptEngine> TYScriptEngine::createWithContentsOfFile(const std::string& path) {
    Ptr<TYScriptEngine> engine = make<TYScriptEngine>();
    if (!engine->initWithContentsOfFile(path)) {
        return nullptr;
    }
    return engine;
}

// 指定されたパスからスクリプトファイルを探し、読み込み、デコード、
// 初期化（行ごとにスプリットして Array に格納）を行う。
bool TYScriptEngine::initWithContentsOfFile(const std::string& path) {
    Data scriptData;
    bool scriptIsMulti = false;

    // path フォルダ内を検索してスクリプトファイルをさがす。
    // 0.txt~ を探し、それがなければ nscript.dat を探す。
    {
        const std::vector<std::string> filesArray = file::directoryContents(path);
        for (const std::string& name : filesArray) {
            if (name == "0.txt") {
                scriptIsMulti = true;
                break;
            }
        }
    }

    if (!scriptIsMulti) {
        // 暗号化されたスクリプトをバイナリのまま読み込み
        const std::string truePath = stringByAppendingPathComponent(path, "nscript.dat");
        scriptData = Data::withContentsOfFile(truePath);
        if (scriptData.isNone() || scriptData.length() == 0) {
            logf("Script File is not Found");
            return false;
        }

        // 各バイトを 132 による XOR で変換
        unsigned char* encodedCharptr = scriptData.mutableBytes();
        const size_t scriptLength = scriptData.length();
        for (size_t i = 0; i < scriptLength; i++, encodedCharptr++) {
            *encodedCharptr = static_cast<unsigned char>((*encodedCharptr) ^ 132);
        }
    } else {
        // 暗号化されていないテキストファイル 0.txt~ を読み込み、連結していく。
        scriptData = Data::withCapacity(1);
        for (int i = 0;; i++) {
            const std::string fileName = format("%d.txt", i);
            const Data addData =
                Data::withContentsOfFile(stringByAppendingPathComponent(path, fileName));
            if (addData.length() == 0) {
                break;
            }
            scriptData.appendData(addData);
            scriptData.appendBytes("\r\n", 2);
        }
        if (scriptData.length() == 0) {
            logf("Script File is not Found");
            return false;
        }
    }

    // 改行コードの判別を行う。
    // MEMO:暗号化されてない場合でなおかつスクリプトが複数ファイルに分かれていると、
    //      改行コードは CR+LF 限定。
    {
        const unsigned char* stringSourceptr = scriptData.bytes();
        const size_t scriptLength = scriptData.length();
        std::memcpy(newLineCode_, "\n", 2);  // 既定は Unix
        for (size_t i = 0; i < scriptLength; i++) {
            if (stringSourceptr[i] == '\n') {
                std::memcpy(newLineCode_, "\n", 2);
                break;
            } else if (stringSourceptr[i] == '\r') {
                if (i + 1 < scriptLength && stringSourceptr[i + 1] == '\n') {
                    std::memcpy(newLineCode_, "\r\n", 3);
                    break;
                } else {
                    std::memcpy(newLineCode_, "\r", 2);
                }
            }
        }
    }

    // 変換したバイトデータから文字列の生成、および行単位での配列への格納を行う。
    // encoding は "Japanese(Win,DOS)" を指定する（移植後は sjisToUtf8）。
    // MEMO:初期化時点でラベルマップを作成する必要がある。多重定義があればエラーにすること。
    {
        const std::string sjisString = scriptData.asString();
        const std::string decoded = sjisToUtf8(sjisString);
        const std::string newLineString(reinterpret_cast<const char*>(newLineCode_));

        ScriptArray_ = Array();
        for (const std::string& line : componentsSeparatedByString(decoded, newLineString)) {
            ScriptArray_.addObject(Value(line));
        }
    }

    // ラベル辞書作成
    {
        const CharacterSet cset = varNameCharacterSet();
        const CharacterSet blankSet = CharacterSet::whitespaceAndNewlineCharacterSet();

        labelDict_ = Dictionary();
        for (size_t line = 0; line < ScriptArray_.count(); line++) {
            Scanner scanner(ScriptArray_.objectAtIndex(line).stringValue());
            scanner.scanCharactersFromSet(blankSet, nullptr);
            if (scanner.scanString("*", nullptr)) {  // 行の前後に空白が入っても大丈夫
                std::string buff;
                // 原実装は scan 結果を確認せず stringByAppendingString: していた
                // （ラベル名が無い場合は例外）。移植後は空名を無視する。
                if (scanner.scanCharactersFromSet(cset, &buff)) {
                    labelDict_.setObjectForKey(Value(static_cast<int>(line)),
                                               "*" + lowercase(buff));
                }
            }
        }
    }

    // その他のインスタンス変数の初期化（ファイル非依存のものはコンストラクタで済み）
    numAliases_ = Dictionary();
    strAliases_ = Dictionary();
    returnStack_ = Array();
    loopStack_ = Array();
    textgosubPointIndex_ = -1;
    undefinedComSet_ = Set();
    timerStartDate_ = Date();
    if (!scripterValues_) {
        scripterValues_ = TYScripterValues::ScripterValues();
    }

    // グローバル変数のロード前に value 宣言のチェック
    {
        const int value = scanGlobalValue();
        if (value > 0) {
            logf("change global ID bottom = %d", value);
            TYScripterValues::setMinGlobalNo(value);
        }
    }

    // グローバル変数は開始直後にあらかじめロードされる。
    if (scripterValues_) {
        scripterValues_->loadGlobalValues(
            stringByAppendingPathComponent(getNScrRootDirectory(), GLOBAL_SAVEFILE_NAME));
    }

    // 開始位置初期化
    labeljump("*define");

    // 乱数の種を設定
    {
        const CalendarNow cDate = calendarNow();
        const unsigned int seed =
            static_cast<unsigned int>((cDate.hour * 60 + cDate.minute) * 60 + cDate.second);
        std::srand(seed);
    }

    // shared に格納
    gSharedEngine = this;

    return true;
}

// 原 -(BOOL)isModeSVGA
bool TYScriptEngine::isModeSVGA() const {
    if (ScriptArray_.count() == 0) {
        return false;
    }
    Scanner scanner(ScriptArray_.objectAtIndex(0).stringValue());
    scanner.scanCharactersFromSet(CharacterSet::whitespaceAndNewlineCharacterSet(), nullptr);
    return scanner.scanString(";mode800", nullptr);
}

// 原 -(int)scanGlobalValue
int TYScriptEngine::scanGlobalValue() {
    if (ScriptArray_.count() == 0) {
        return 0;
    }

    Scanner scanner(ScriptArray_.objectAtIndex(0).stringValue());
    scanner.scanCharactersFromSet(CharacterSet::whitespaceAndNewlineCharacterSet(), nullptr);
    scanner.scanUpToString("value", nullptr);
    if (scanner.isAtEnd()) {
        return 0;
    }

    scanner.scanString("value", nullptr);
    std::string strBuf;
    if (scanner.scanCharactersFromSet(CharacterSet::decimalDigitCharacterSet(), &strBuf)) {
        return intValue(strBuf);
    }
    return 0;
}

// =============================================================================
//  セーブデータ
// =============================================================================

// 原 -(id)encodeWithSaveData
Value TYScriptEngine::encodeWithSaveData() const {
    const Value valueData =
        scripterValues_ ? scripterValues_->encodeWithSaveData() : Value(Dictionary());

    // 選択肢のクリック待ちの間に呼ばれたのであれば、該当行（列）の処理を
    // 復帰時にやり直す必要があるので。
    // 原実装はメンバ savePoint を直接書き換えていたが、const メソッドのため
    // 移植後はローカルに複製して調整する（外部から見た結果は同じ）。
    TYScriptPoint point = savePoint_;
    if (controller_) {
        if (controller_->status() == TYSelectStatus) {
            if (point.column == 0) {
                point.line--;
            }
        } else if (controller_->status() == TYScriptRunningStatus) {
            // スクリプト処理中なら再開時に次のカラムに進んでいる必要がある。
            point.column++;
        }
    }
    // 原: [NSValue valueWithBytes:&savePoint objCType:@encode(TYScriptPoint)]
    const Value pointValue =
        Value::fromPoint(Point{static_cast<double>(point.line), static_cast<double>(point.column)});

    Dictionary aDict;
    aDict.setObjectForKey(valueData, TYLocalValuesSaveData);
    aDict.setObjectForKey(pointValue, TYScriptPointSaveData);
    // 原: returnStack は NSValue(TYScriptPoint) の配列
    aDict.setObjectForKey(Value(returnStack_), TYReturnStackSaveData);
    if (textgosubPointIndex_ != -1) {
        aDict.setObjectForKey(Value(textgosubPointIndex_), TYTextgosubIndexSaveData);
    }

    return Value(aDict);
}

// 原 -(void)decodeWithSaveData:
void TYScriptEngine::decodeWithSaveData(Object* object) {
    // 原実装は NSDictionary を直接受け取っていた。移植後は Dictionary を包む
    // Object を介して受け取る（SaveDataDictionary のコメント参照）。
    Dictionary aObject;
    if (auto* saveData = dynamic_cast<SaveDataDictionary*>(object)) {
        aObject = saveData->dictionary();
    } else {
        logf("TYScriptEngine::decodeWithSaveData: save data dictionary is not given (%s)",
             object ? object->className().c_str() : "null");
        return;
    }

    if (scripterValues_) {
        const Value localValues = aObject.objectForKey(TYLocalValuesSaveData);
        if (!localValues.isNone()) {
            // 原: [scripterValues decodeWithSaveData:...]
            // TYScripterValues::decodeWithSaveData も Object* を取るため、
            // ここでも同じ受け渡し規約（SaveDataDictionary）で包む。
            SaveDataDictionary localObject(localValues.dictValueOrEmpty());
            scripterValues_->decodeWithSaveData(&localObject);
        }
    }

    Value tmp = aObject.objectForKey(TYReturnStackSaveData);
    if (!tmp.isNone()) {
        returnStack_ = tmp.arrayValue();
    }

    tmp = aObject.objectForKey(TYScriptPointSaveData);
    if (!tmp.isNone()) {
        const Point point = tmp.pointValue();
        runLine_ = static_cast<unsigned int>(point.x < 0 ? 0 : point.x);
        runColumn_ = static_cast<unsigned int>(point.y < 0 ? 0 : point.y);
    }

    tmp = aObject.objectForKey(TYTextgosubIndexSaveData);
    if (!tmp.isNone()) {
        textgosubPointIndex_ = tmp.intValue();
    } else {
        textgosubPointIndex_ = -1;
    }
}

// 原 -(void)resetGame
void TYScriptEngine::resetGame() {
    if (scripterValues_) {
        scripterValues_->resetGame();
    }

    returnStack_ = Array();

    textgosubPointIndex_ = -1;

    labeljump("*start");
}

// 原 -(void)setController:stageManager:
void TYScriptEngine::setController(TYMainController* cont, TYStageManager* manager) {
    controller_ = cont;
    stageManager_ = manager;
}

// =============================================================================
//  スクリプト実行
// =============================================================================

// NScript を実行します。スクリプトを解釈し、コマンド名からメソッドを生成して起動します。
void TYScriptEngine::runScript() {
    breakRun_ = false;

    if (controller_) {
        controller_->setStatus(TYScriptRunningStatus);
    }
    // イベントを待つ必要が来るまで、処理を続けます。
    while (true) {
        // trap の捕捉チェック
        if (!labelWithTrap_.empty() && fireOfTrap_) {
            const std::string trapLabel = labelWithTrap_;
            labelWithTrap_.clear();
            labeljump(trapLabel);
            if (controller_) {
                controller_->setTrap(false);
            }
            fireOfTrap_ = false;
        }

        // 列の処理中でなければ行を進める
        if (runColumn_ == 0) {
            runLine_++;
        }
        if (runLine_ >= ScriptArray_.count()) {
            // 原実装は範囲外アクセス（NSRangeException）になっていた。
            // 移植後はログを出して停止する（異常終了させない）。
            log(format("script line over flow at LINE %d", static_cast<int>(runLine_) + 1), LogLevel::Debug);
            breakRun_ = true;
            break;
        }

        std::string lineText = ScriptArray_.objectAtIndex(runLine_).stringValue();
        currentData_ = makeCStringData(lineText);
        char* currentchars = reinterpret_cast<char*>(currentData_.mutableBytes());
        if (currentchars == nullptr) {
            breakRun_ = true;
            break;
        }
        // バッファオーバーフロー対策
        if (currentData_.length() > static_cast<size_t>(MAX_LINE_LENGTH)) {
            logf("too long line. omit data over %d", MAX_LINE_LENGTH);
            currentchars[MAX_LINE_LENGTH - 1] = '\0';
            // 原実装は切り詰めたバッファをそのまま字句解析器へ渡していた。
            lineText.assign(currentchars);
        }
        // 列の処理中なら開始位置までずらす
        size_t startOffset = 0;
        if (runColumn_) {
            char* scan = reinterpret_cast<char*>(currentData_.mutableBytes());
            if (slideColumn(&scan, runColumn_)) {
                // 次行にシフトした
                runLine_++;
                runColumn_ = 0;
                if (runLine_ >= ScriptArray_.count()) {
                    log(format("script line over flow at LINE %d", static_cast<int>(runLine_) + 1), LogLevel::Debug);
                    breakRun_ = true;
                    break;
                }
                lineText = ScriptArray_.objectAtIndex(runLine_).stringValue();
                currentData_ = makeCStringData(lineText);
                currentchars = reinterpret_cast<char*>(currentData_.mutableBytes());
                if (currentchars == nullptr) {
                    breakRun_ = true;
                    break;
                }
            } else {
                // 原実装の currentchars の進み幅＝移植後の開始バイト位置
                startOffset = static_cast<size_t>(
                    scan - reinterpret_cast<char*>(currentData_.mutableBytes()));
            }
        }
        savePoint_.line = runLine_;
        savePoint_.column = runColumn_;

        // 原: TYParserSetCString(currentchars); yyparse();
        // 移植後: NscrParser は 1 行分のテキストを受け取り、1 文
        //         （＝原実装の yyparse() 1 回）を解析する。
        //         評価は engine の eval / incRunColumn 等に戻ってくる。
        NscrParser parser(*this);
        parser.setSource(lineText, startOffset);
        if (!parser.parse()) {
            // 原 yyerror は例外を投げていた。移植後はログを出して停止する。
            logf("parse error at LINE %d", static_cast<int>(runLine_) + 1);
            breakRun_ = true;
            break;
        }

        if (breakRun_) {
            break;
        }
    }
}

// 原 -(void)lineEnd // 行の終了を通知。
void TYScriptEngine::lineEnd() {
    // 原実装は空（runColumn++ はコメントアウトされている）。
}

// =============================================================================
//  引数解析（原実装の splitArgNormal:Array: 系）
// =============================================================================

// 引き数部を分割して、cmdArray に格納する
int TYScriptEngine::splitArgNormal(char* currentchars, Argments& cmdArray) {
    char* buffer = currentchars;
    std::string command;
    bool multiLinePossible = true;

    // 引数とれなくなるまでループ
    space_skip(&buffer);
    int context = get_item(&buffer, command);

    while (context != TYNoArgContext) {
        // 原: [cmdArray addObject:[NSString stringWithCSJISString:command]]
        //      （Argment ではなく素の文字列を積んでいた）
        cmdArray.addObject(Value(command));
        space_skip(&buffer);
        context = get_item(&buffer, command);
        if (context == TYSeparaterArgContext) {
            space_skip(&buffer);
            context = get_item(&buffer, command);
        } else {
            multiLinePossible = false;
            break;
        }
    }

    // 列のインクリメントチェック。そうでなければ複数行サポートコマンドかチェック
    if (*buffer == ':') {
        runColumn_++;
    } else {
        const std::string commandName =
            cmdArray.count() > 0 ? cmdArray.objectAtIndex(0).stringValue() : std::string();
        if (multiLinePossible && isMultLineSupport(commandName)) {
            splitArgNormal(nextLine(), cmdArray);
        } else {
            runColumn_ = 0;
        }
    }

    return 0;
}

// コマンドが複数行に渡る記述を許されているかどうかを返す
bool TYScriptEngine::isMultLineSupport(const std::string& command) {
    return multiLineCmdStringSet_.containsObject(Value(command));
}

// 次の行へ処理を進め、スクリプトを取り出す。
char* TYScriptEngine::nextLine() {
    runLine_++;
    // 原実装は範囲外で NSRangeException になっていた。移植後は空行を返す。
    std::string line;
    if (runLine_ < ScriptArray_.count()) {
        line = ScriptArray_.objectAtIndex(runLine_).stringValue();
    } else {
        log(format("script line over flow in nextLine at LINE %d", static_cast<int>(runLine_) + 1), LogLevel::Debug);
    }
    currentData_ = makeCStringData(line);
    return reinterpret_cast<char*>(currentData_.mutableBytes());
}

// for ループの登録
// 原実装の -registLoop: 本体はコメントアウトされていた（現行の解析は
// NscrParser が行い、registLoopTargetID: を呼ぶ）。ここではコメントアウト
// されていた元の処理を、例外ではなくログで回復する形で移植している。
void TYScriptEngine::registLoop(char* currentchars) {
    char* buffer = currentchars;
    std::string token;

    // バインドする変数番号を取得
    space_skip(&buffer);
    int context = get_item(&buffer, token);
    if (context != TYIntergerArgContext || token.empty() || token[0] != '%') {
        logf("for: invalid loop variable [%s]", token.c_str());
        return;
    }
    const Value targetNo(intValue(token.substr(1)));

    // 演算子 = のチェック
    space_skip(&buffer);
    context = get_item(&buffer, token);
    if (context != TYOperandArgContext || token != "=") {
        logf("for: '=' is required, but [%s]", token.c_str());
        return;
    }

    // 初期化する値を取得
    space_skip(&buffer);
    context = get_item(&buffer, token);
    if (context != TYIntergerArgContext && context != TYUndefinedArgContext) {
        logf("for: invalid initial value [%s]", token.c_str());
        return;
    }
    const Value initValue = getValueOfArgment(TYAliasArgment::argmentWithString(token));

    // to 句チェック
    space_skip(&buffer);
    context = get_item(&buffer, token);
    if (context != TYUndefinedArgContext || token != "to") {
        logf("for: 'to' is required, but [%s]", token.c_str());
        return;
    }

    // 脱出条件の値を取得
    space_skip(&buffer);
    context = get_item(&buffer, token);
    if (context != TYUndefinedArgContext && context != TYIntergerArgContext) {
        logf("for: invalid limit value [%s]", token.c_str());
        return;
    }
    const Value limitValue = getValueOfArgment(TYAliasArgment::argmentWithString(token));

    // step 句の存在チェック
    space_skip(&buffer);
    context = get_item(&buffer, token);
    Value stepValue(1);
    if (context != TYNoArgContext) {
        if (context != TYUndefinedArgContext || token != "step") {
            logf("for: invalid step clause [%s]", token.c_str());
            return;
        }
        space_skip(&buffer);
        context = get_item(&buffer, token);
        if (context != TYUndefinedArgContext && context != TYIntergerArgContext) {
            logf("for: invalid step value [%s]", token.c_str());
            return;
        }
        stepValue = getValueOfArgment(TYAliasArgment::argmentWithString(token));
    }

    if (!scripterValues_) {
        return;
    }

    // 変数に初期化値セット
    scripterValues_->setIntValue(targetNo, initValue);

    const int initInt = initValue.intValue();
    const int limitInt = limitValue.intValue();
    const int stepInt = stepValue.intValue();

    // 初期化値が既にループの脱出条件を満たしている場合
    if (stepInt > 0) {
        if (initInt > limitInt) {
            jumpToLoopEnd();  // next にジャンプ?
            return;
        }
    } else if (stepInt < 0) {
        if (initInt < limitInt) {
            jumpToLoopEnd();  // next にジャンプ?
            return;
        }
    }

    // loop オブジェクト作成。スタックに積む。
    const TYLoopStruct loop =
        TYMakeLoopStruct(TYMakeScriptPoint(runLine_, runColumn_), targetNo, limitInt, stepInt);
    loopStack_.addObject(Value::fromOwnedObject(TYLoopValue::loopValueWithStruct(loop)));

    runColumn_++;
}

// 原 -(void)registLoopTargetID:initValue:limitValue:step:
void TYScriptEngine::registLoopTargetID(Value varID, Value initValue, Value limitValue,
                                        Value stepValue) {
    logf("push for stack at %d", static_cast<int>(runLine_));

    if (!scripterValues_) {
        return;
    }

    // 変数に初期化値セット
    scripterValues_->setIntValue(varID, intNumberOfValue(initValue));

    // MEMO:初期化値が既にループの脱出条件を満たしている場合の対処が必要?

    // loop オブジェクト作成。スタックに積む。
    const TYLoopStruct loop = TYMakeLoopStruct(TYMakeScriptPoint(runLine_, runColumn_), varID,
                                               limitValue.intValue(), stepValue.intValue());
    loopStack_.addObject(Value::fromOwnedObject(TYLoopValue::loopValueWithStruct(loop)));
}

// 直後の next 文までジャンプします。
void TYScriptEngine::jumpToLoopEnd() {
    int column = static_cast<int>(runColumn_) + 1;
    // バイナリィ・ポットの連結文中の next にも対応。
    while (true) {
        if (runLine_ >= ScriptArray_.count()) {
            // 原実装は範囲外アクセスで例外になっていた。
            logf("jumpToLoopEnd: 'next' is not found");
            return;
        }
        std::string line = ScriptArray_.objectAtIndex(runLine_).stringValue();
        // 原: [self cSJISString] が指すバッファを走査（移植後はローカル複製を走査）
        if (line.empty()) {
            runLine_++;
            column = 0;
            continue;
        }
        char* ptr = &line[0];
        column = chkNext(&ptr, column);
        if (column >= 0) {
            runColumn_ = static_cast<unsigned int>(column) + 1;
            break;
        } else {
            runLine_++;
            column = 0;
        }
    }
}

// if 系構文の解釈と条件判定。
int TYScriptEngine::splitArgCondition(char** currentcharsptr, bool trueflg) {
    Array conditions;
    std::string buffer;
    std::string sentence;
    int context = TYChainArgContext;

    while (context == TYChainArgContext) {
        space_skip(currentcharsptr);
        context = get_item(currentcharsptr, buffer);
        sentence = buffer;
        if (context == TYIntergerArgContext) {
            // 左辺確定。続けて演算子と右辺を取得
            space_skip(currentcharsptr);
            context = get_item(currentcharsptr, buffer);
            if (context != TYOperandArgContext) {
                logf("invalid argment [%s]. it needs operand here", buffer.c_str());
                return 0;
            }
            sentence += buffer;

            space_skip(currentcharsptr);
            context = get_item(currentcharsptr, buffer);
            if ((context != TYIntergerArgContext) && (context != TYUndefinedArgContext)) {
                logf("invalid argment [%s]. it needs interger here", buffer.c_str());
                return 0;
            }
            sentence += buffer;
            conditions.addObject(Value(sentence));
        } else if (context == TYStringArgContext) {
            // 左辺確定。続けて演算子と右辺を取得
            conditions.addObject(Value("string"));
            space_skip(currentcharsptr);
            context = get_item(currentcharsptr, buffer);
            if (context != TYOperandArgContext) {
                logf("invalid argment [%s]. it needs operand here", buffer.c_str());
                return 0;
            }
            sentence += buffer;

            space_skip(currentcharsptr);
            context = get_item(currentcharsptr, buffer);
            if ((context != TYStringArgContext) && (context != TYUndefinedArgContext)) {
                logf("invalid argment [%s]. it needs string here", buffer.c_str());
                return 0;
            }
            sentence += buffer;
            conditions.addObject(Value(sentence));
        } else if (context == TYUndefinedArgContext) {
            if ((buffer == "fchk") || (buffer == "lchk")) {
                conditions.addObject(Value(buffer));
                space_skip(currentcharsptr);
                context = get_item(currentcharsptr, buffer);
                if ((context == TYStringArgContext) || (context == TYUndefinedArgContext)) {
                    conditions.addObject(Value(buffer));
                } else {
                    logf("invalid argment [%s]. it needs string here", buffer.c_str());
                    return 0;
                }
            } else {
                // とりあえず左辺とみなす。続けて演算子と右辺を取得。
                space_skip(currentcharsptr);
                context = get_item(currentcharsptr, buffer);
                if (context != TYOperandArgContext) {
                    logf("invalid argment [%s]. it needs operand here", buffer.c_str());
                    return 0;
                }
                sentence += buffer;

                space_skip(currentcharsptr);
                context = get_item(currentcharsptr, buffer);
                if (context != TYOperandArgContext) {
                    logf("invalid argment [%s]. it needs interger here", buffer.c_str());
                    return 0;
                }
                sentence += buffer;
                conditions.addObject(Value(sentence));
            }
        } else {
            logf("invalid argment [%s].it needs interger or \"fchk\" or \"lchk\" here",
                 buffer.c_str());
            return 0;
        }

        space_skip(currentcharsptr);
        if (**currentcharsptr == '&') {
            context = get_item(currentcharsptr, buffer);
        } else {
            break;
        }
    }

    // 条件文の真偽を判定。trueflg=true のとき全て真なら実行、
    // trueflg=false のとき全て偽なら実行
    const size_t count = conditions.count();
    for (size_t k = 0; k < count; k++) {
        const std::string condition = conditions.objectAtIndex(k).stringValue();
        bool judgeResult = false;
        if (condition == "fchk") {
            k++;
            if (k >= count) {
                logf("fchk: argument is missing");
                return 0;
            }
            judgeResult = judgefchk(conditions.objectAtIndex(k).stringValue());
        } else if (condition == "lchk") {
            k++;
            if (k >= count) {
                logf("lchk: argument is missing");
                return 0;
            }
            judgeResult = judgelchk(conditions.objectAtIndex(k).stringValue());
        } else if (condition == "string") {
            k++;
            if (k >= count) {
                logf("string condition: argument is missing");
                return 0;
            }
            judgeResult = judgeCondition(conditions.objectAtIndex(k).stringValue(), true);
        } else {
            judgeResult = judgeCondition(condition, false);
        }

        if (judgeResult != trueflg) {
            return 0;  // 実行されないことが判明したら抜ける。
        }
    }

    return 1;
}

// =============================================================================
//  条件判定
// =============================================================================

// その画像（タグ情報含む）が読み込まれたかどうかを返す。
bool TYScriptEngine::judgefchk(const std::string& file) {
    // 原: [[TYResourceServer sharedServer] fchk:[self getStringOfArgment:file]]
    //     file は NSString（エイリアス解決前のテキスト）なので、
    //     移植後は TYAliasArgment を経由して同じ解決を行う。
    return TYResourceServer::sharedServer()->fchk(
        getStringOfArgment(TYAliasArgment::argmentWithString(file)));
}

bool TYScriptEngine::judgelchk(const std::string& label) {
    if (!labelLog_) {
        return false;
    }
    return labelLog_->isRead(getStringOfArgment(TYAliasArgment::argmentWithString(label)));
}

void TYScriptEngine::addLabelLog(const std::string& string) {
    if (labelLog_) {
        labelLog_->addLog(string);
    }
}

// 原 -(BOOL)judgeCondition:string:
bool TYScriptEngine::judgeCondition(const std::string& condition, bool aBool) {
    std::string valueString1;
    std::string valueString2;
    std::string cond;
    const char* operandchars = "!<>=";
    size_t i = 0;

    // 左辺の取得
    while (i < condition.size() && std::strchr(operandchars, condition[i]) == nullptr) {
        valueString1 += condition[i];
        i++;
    }
    // 演算子の取得
    while (i < condition.size() && std::strchr(operandchars, condition[i]) != nullptr) {
        cond += condition[i];
        i++;
    }
    // 右辺の取得
    while (i < condition.size()) {
        valueString2 += condition[i];
        i++;
    }

    if (aBool) {
        // 文字列の場合の処理
        const std::string string1 =
            getStringOfArgment(TYAliasArgment::argmentWithString(valueString1));
        const std::string string2 =
            getStringOfArgment(TYAliasArgment::argmentWithString(valueString2));

        // 判定
        if (cond == "==" || cond == "=") {  // 等しい
            return string1 == string2;
        } else if (cond == "!=" || cond == "<>") {  // 等しく無い
            return string1 != string2;
        } else if (cond == ">") {  // 左辺＞右辺
            return compareToString(string1, string2) == ComparisonResult::Descending;
        } else if (cond == "<") {  // 左辺＜右辺
            return compareToString(string1, string2) == ComparisonResult::Ascending;
        } else if (cond == ">=") {  // 左辺＞＝右辺
            const ComparisonResult result = compareToString(string1, string2);
            return result == ComparisonResult::Descending || result == ComparisonResult::Same;
        } else if (cond == "<=") {  // 左辺＜＝右辺
            const ComparisonResult result = compareToString(string1, string2);
            return result == ComparisonResult::Ascending || result == ComparisonResult::Same;
        } else {
            logf("It's illegal operand![%s]", condition.c_str());
            // 原実装は BOOL を返すメソッドで -1 を返していた（＝YES）。
            return true;
        }
    } else {
        // 数値の場合の処理
        const int value1 =
            getValueOfArgment(TYAliasArgment::argmentWithString(valueString1)).intValue();
        const int value2 =
            getValueOfArgment(TYAliasArgment::argmentWithString(valueString2)).intValue();

        // 判定
        if (cond == "==" || cond == "=") {  // 等しい
            return value1 == value2;
        } else if (cond == "!=" || cond == "<>") {  // 等しく無い
            return value1 != value2;
        } else if (cond == ">") {  // 左辺＞右辺
            return value1 > value2;
        } else if (cond == "<") {  // 左辺＜右辺
            return value1 < value2;
        } else if (cond == ">=") {  // 左辺＞＝右辺
            return value1 >= value2;
        } else if (cond == "<=") {  // 左辺＜＝右辺
            return value1 <= value2;
        } else {
            logf("It's illegal operand![%s]", condition.c_str());
            // 原実装は BOOL を返すメソッドで -1 を返していた（＝YES）。
            return true;
        }
    }
}

// =============================================================================
//  ジャンプ
// =============================================================================

void TYScriptEngine::jump(unsigned int target) {
    runLine_ = target;
    runColumn_ = 0;
}

// 指定されたラベルを探しそこに移動
void TYScriptEngine::labeljump(const std::string& label) {
    const Value tmp = labelDict_.objectForKey(lowercase(label));
    if (!tmp.isNone()) {
        // ラベルログに追加
        if (labelLog_) {
            labelLog_->addLog(label);
        }
        runLine_ = static_cast<unsigned int>(tmp.intValue() < 0 ? 0 : tmp.intValue());
        runColumn_ = 0;
        return;
    }

    logf("Not Found Label:%s", label.c_str());
    // 原実装の例外名は @"TYNScriptRuntimeError"（定数名とは異なる綴り）。
    raise(TYNScriptRunTimeErrorException, "Not Found Label:" + label);
}

void TYScriptEngine::labeljump(const std::string& label, int line, bool reverse) {
    if (labelLog_) {
        labelLog_->addLog(label);
    }

    const CharacterSet blankSet = CharacterSet::whitespaceAndNewlineCharacterSet();

    if (!reverse) {
        const int length = static_cast<int>(ScriptArray_.count());

        for (int l = line; l < length; l++) {
            const std::string str = ScriptArray_.objectAtIndex(static_cast<size_t>(l)).stringValue();
            if (str.empty()) {
                continue;
            }
            Scanner scanner(str);
            scanner.scanCharactersFromSet(blankSet, nullptr);

            if (scanner.scanString(label, nullptr)) {  // 行の前後に空白が入っても大丈夫
                if (scanner.isAtEnd() || scanner.scanCharactersFromSet(blankSet, nullptr)) {
                    runLine_ = static_cast<unsigned int>(l);
                    runColumn_ = 0;
                    return;
                }
            }
        }
    } else {
        // 原実装は unsigned のループ変数で `l >= 0` を回していたため、
        // ラベルが見つからないと無限ループになっていた。移植後は int で数える。
        for (int l = line; l >= 0; l--) {
            if (static_cast<size_t>(l) >= ScriptArray_.count()) {
                continue;
            }
            const std::string str = ScriptArray_.objectAtIndex(static_cast<size_t>(l)).stringValue();
            if (str.empty()) {
                continue;
            }
            Scanner scanner(str);
            scanner.scanCharactersFromSet(blankSet, nullptr);
            if (scanner.scanString(label, nullptr)) {  // 行の前後に空白が入っても大丈夫
                if (scanner.isAtEnd() || scanner.scanCharactersFromSet(blankSet, nullptr)) {
                    runLine_ = static_cast<unsigned int>(l);
                    runColumn_ = 0;
                    return;
                }
            }
        }
    }

    logf("Not Found Label:%s", label.c_str());
    raise(TYNScriptRunTimeErrorException, "Not Found Label:" + label);
}

// =============================================================================
//  引数 → 値の変換
// =============================================================================

// 引き数から数値オブジェクトを取り出す。
// MEMO:数字変数による再帰的な参照を可能にしなければならない
Value TYScriptEngine::getValueOfArgment(ArgmentPtr argment) {
    if (!argment) {
        logf("getValueOfArgment: argument is missing");
        return Value(0);
    }
    // 原: return [argment intNumber];
    return argment->intNumber();
}

// 引き数から文字列オブジェクトを取り出す。
std::string TYScriptEngine::getStringOfArgment(ArgmentPtr argment) {
    if (!argment) {
        logf("getStringOfArgment: argument is missing");
        return std::string();
    }
    // 原: return [argment stringObj];
    return argment->stringObj();
}

Value TYScriptEngine::getIdNoOfArgment(const TYArgment& argment) {
    // 原: return [argment varID];
    return argment.varID();
}

// 配列変数の指定（?123[1][2] 形式）から変数番号を取り出す。
// 原実装は NSString のカテゴリメソッド -varID に委譲しており、
// 移植後は TYArrayVarArgment が同じ情報を持つ。ここでは文字列から
// 「?」に続く数値部分を取り出して変数番号とする。
Value TYScriptEngine::getArrayIdOfArgment(const std::string& argment) {
    std::string text = argment;
    if (!text.empty() && text[0] == '?') {
        text.erase(0, 1);
    }
    std::string digits;
    for (char c : text) {
        if (c >= '0' && c <= '9') {
            digits += c;
        } else {
            break;
        }
    }
    if (digits.empty()) {
        logf("getArrayIdOfArgment: invalid array variable [%s]", argment.c_str());
        return Value(0);
    }
    return Value(intValue(digits));
}

// エフェクト番号を返す。或いは、TYEffecter の -1 番に登録し、-1 を返す。
Value TYScriptEngine::getEffectNoOfArgments(const Argments& argments) {
    const int count = static_cast<int>(argments.count());

    if (count == 1) {
        return getValueOfArgment(argmentAt(argments, 0));
    }

    // 原実装は渡された配列自体を書き換えていた（呼び出し側は部分配列の複製）。
    // 移植後は引数が const なので複製してから同じ形に組み替える。
    Argments edited = argments.copy();
    edited.insertObject(Value(), 0);    // 原: [NSNull null]
    edited.insertObject(Value(-1), 1);  // 原: [NSNumber numberWithInt:-1]
    if (stageManager_) {
        // 原: [stageManager performSelector:@selector(ty_effect:) withObject:argments]
        stageManager_->ty_effect(edited);
    }
    return Value(-1);
}

Value TYScriptEngine::intNumberWithVarID(Value varID) {
    if (!scripterValues_) {
        return Value(0);
    }
    return scripterValues_->getIntValue(varID);
}

Value TYScriptEngine::stringValueWithVarID(Value varID) {
    if (!scripterValues_) {
        return Value(std::string());
    }
    return scripterValues_->getStringValue(varID);
}

Value TYScriptEngine::intNumberWithAlias(const std::string& aStr) {
    return numAliases_.objectForKey(aStr);
}

Value TYScriptEngine::stringValueWithAlias(const std::string& aStr) {
    return strAliases_.objectForKey(aStr);
}

// 文字列中の変数を展開した文字列を返す。
std::string TYScriptEngine::stringOfReplaceVars(const std::string& aString) {
    const CharacterSet varHeaderSet = CharacterSet::withCharactersInString("$%");
    const CharacterSet varNameSet = varNameCharacterSet();
    std::string str;
    std::string replaceStr;

    Scanner scanner(aString);
    // 原: [scanner scanUpToCharactersFromSet:... intoString:&str]（失敗時 str は nil）
    if (!scanner.scanUpToCharactersFromSet(varHeaderSet, &str)) {
        str.clear();
    }
    if (scanner.isAtEnd()) {
        return aString;
    }

    Array array;
    while (true) {
        if (!str.empty()) {
            array.addObject(Value(str));
        }
        const std::string symbol =
            charsInRange(scanner.string(), Range{scanner.scanLocation(), 1});
        scanner.setScanLocation(scanner.scanLocation() + 1);
        str.clear();
        scanner.scanCharactersFromSet(varNameSet, &str);
        if (symbol == "$") {
            array.addObject(Value(getStringOfArgment(
                TYStringVarArgment::argmentWithVarID(Value(intValue(str))))));
        } else if (symbol == "%") {
            const Value number =
                getValueOfArgment(TYIntVarArgment::argmentWithVarID(Value(intValue(str))));
            array.addObject(Value(number.stringValue()));
        } else {
            // 展開記号以外（行末など）。無限ループを避けるため打ち切る。
            if (!str.empty()) {
                array.addObject(Value(str));
            }
            break;
        }

        str.clear();
        scanner.scanUpToCharactersFromSet(varHeaderSet, &str);
        if (scanner.isAtEnd()) {
            break;
        }
    }
    if (!str.empty()) {
        array.addObject(Value(str));
    }

    replaceStr = array.componentsJoinedByString("");
    return replaceStr;
}

// 原 -(void)saveExternalData
void TYScriptEngine::saveExternalData() {
    const std::string root = getNScrRootDirectory();

    if (globalOn_ && scripterValues_) {
        scripterValues_->saveGlobalValues(
            stringByAppendingPathComponent(root, GLOBAL_SAVEFILE_NAME));
    }

    if (labelLog_) {
        labelLog_->writeToFile(stringByAppendingPathComponent(root, LABELLOG_FILENAME));
    }

    if (!kidokuData_.isNone() && kidokuData_.length() > 0) {
        kidokuData_.writeToFile(stringByAppendingPathComponent(root, KIDOKU_FILENAME), true);
    }
}

// =============================================================================
//  実行位置
// =============================================================================

void TYScriptEngine::moveRunLine(int aInt) {
    // 原: runLine += aInt;（unsigned のため負値はラップする）
    const long long target = static_cast<long long>(runLine_) + aInt;
    runLine_ = target < 0 ? 0U : static_cast<unsigned int>(target);
}

void TYScriptEngine::incRunColumn() { runColumn_++; }

void TYScriptEngine::resetRunColumn() { runColumn_ = 0; }

// =============================================================================
//  コマンド表
// =============================================================================

// 原実装はコマンド名から "ty_<cmd>:" セレクタを組み立てて
// -respondsToSelector: / -performSelector: で自分自身を呼んでいた。
// 移植後は "ty_" を除いた小文字名をキーにしたコマンド表へ登録する。
void TYScriptEngine::registerCommands() {
    // -------------------------------------------------------------------------
    // 引数取り出しの補助（原 [argments objectAtIndex:n] 相当）
    // 原実装の配列には Argment と素の文字列・数値が混在し得たため、
    // 移植後もどちらでも受け取れるようにしている。
    // -------------------------------------------------------------------------
    auto valueAt = [](Argments& argments, int index) -> Value {
        if (index < 0 || static_cast<size_t>(index) >= argments.count()) {
            return Value();
        }
        return argments.objectAtIndex(static_cast<size_t>(index));
    };
    auto argmentOf = [](Argments& argments, int index) { return argmentAt(argments, index); };
    // 原: [[argments objectAtIndex:i] intValue] / getValueOfArgment:
    auto valueOf = [this, valueAt](Argments& argments, int index) {
        const Value value = valueAt(argments, index);
        if (ArgmentPtr argment = std::dynamic_pointer_cast<TYArgment>(value.objectPtrValue())) {
            return getValueOfArgment(argment);
        }
        return value;
    };
    // 原: getStringOfArgment:
    auto stringOf = [valueAt](Argments& argments, int index) {
        return textOfValue(valueAt(argments, index));
    };
    // 原: [self getIdNoOfArgment:[argments objectAtIndex:i]]
    auto idOf = [this, valueAt](Argments& argments, int index) -> Value {
        const Value value = valueAt(argments, index);
        if (ArgmentPtr argment = std::dynamic_pointer_cast<TYArgment>(value.objectPtrValue())) {
            return getIdNoOfArgment(*argment);
        }
        // 素の数値は変数番号そのものとして扱う（原の NSNumber 経由と同じ）
        return value;
    };

    // -------------------------------------------------------------------------
    // 表示（原 -ty__print:）
    // -------------------------------------------------------------------------
    registerCommand("_print",
                    [this, valueAt](Argments& argments) {
                        startPrint(textOfValue(valueAt(argments, 1)));
                    });

    // -------------------------------------------------------------------------
    // デバッグ（原 -ty__log:）
    // -------------------------------------------------------------------------
    registerCommand("_log", [argmentOf](Argments& argments) {
        ArgmentPtr arg = argmentOf(argments, 1);
        if (!arg) {
            logf("_log: argument is missing");
            return;
        }
        switch (arg->argType()) {
            case TYDigitArgType:
            case TYIntVarArgType:
                logf("log it's number,[%d]", arg->intNumber().intValue());
                break;
            case TYConstStringArgType:
            case TYStringVarArgType:
            case TYFchkArgType:
                logf("log it's string,[%s]", arg->stringObj().c_str());
                break;
            case TYAliasArgType:
                logf("log it's alias,name[%s],string[%s],number[%d]", arg->rawString().c_str(),
                     arg->stringObj().c_str(), arg->intNumber().intValue());
                break;
        }
    });

    // 原 -ty_globalon:
    registerCommand("globalon", [this](Argments&) {
        // グローバル変数をロードし、終了時に保存するようにする。
        globalOn_ = true;
    });

    // 原 -ty_labellog:
    registerCommand("labellog", [this](Argments&) {
        labelLog_ = make<TYFileLog>(
            stringByAppendingPathComponent(getNScrRootDirectory(), LABELLOG_FILENAME));
    });

    // 原 -ty_getversion:
    registerCommand("getversion", [this, idOf](Argments& argments) {
        const Value verNum = TYEnviroment::objectForKey(Value("NScripterVersion"));
        const Value idno = idOf(argments, 1);
        if (scripterValues_) {
            scripterValues_->setIntValue(idno, verNum);
        }
    });

    // 配列変数の宣言（原 -ty_dim:）
    registerCommand("dim", [this, idOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        if (!scripterValues_) {
            return;
        }
        // 原: [scripterValues defineArrayValue:idno]
        //     移植後の defineArrayValue は「先頭が ID、以降が上限」の配列を取る。
        Array array;
        array.addObject(idno);
        scripterValues_->defineArrayValue(array);
    });

    // 原 -ty_movl:
    registerCommand("movl", [this, argmentOf, valueOf](Argments& argments) {
        ArgmentPtr target = argmentOf(argments, 1);
        if (!target) {
            logf("movl: array variable is missing");
            return;
        }
        // 原: [self getArrayIdOfArgment:[enu nextObject]] は [argment varID] を返す
        const Value idno = target->varID();

        Array array;
        for (size_t i = 2; i < argments.count(); i++) {
            array.addObject(valueOf(argments, static_cast<int>(i)));
        }
        if (scripterValues_) {
            scripterValues_->setArrayLine(idno, array);
        }
    });

    // 変数に代入（原 -ty_mov:）
    registerCommand("mov", [this](Argments& argments) { ty_mov(argments); });

    // 原 -ty_mov3: 〜 -ty_mov10:（まとめて n 個の変数へ代入）
    registerCommand("mov3", [this](Argments& a) { movRepeat(3, a); });
    registerCommand("mov4", [this](Argments& a) { movRepeat(4, a); });
    registerCommand("mov5", [this](Argments& a) { movRepeat(5, a); });
    registerCommand("mov6", [this](Argments& a) { movRepeat(6, a); });
    registerCommand("mov7", [this](Argments& a) { movRepeat(7, a); });
    registerCommand("mov8", [this](Argments& a) { movRepeat(8, a); });
    registerCommand("mov9", [this](Argments& a) { movRepeat(9, a); });
    registerCommand("mov10", [this](Argments& a) { movRepeat(10, a); });

    // 原 -ty_intlimit:
    registerCommand("intlimit", [this, valueOf](Argments& argments) {
        if (!scripterValues_) {
            return;
        }
        scripterValues_->setIntLimitID(valueOf(argments, 1), valueOf(argments, 2),
                                       valueOf(argments, 3));
    });

    // 変数のインクリメント（原 -ty_inc:）
    registerCommand("inc", [this, idOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        if (!scripterValues_) {
            return;
        }
        const Value number = scripterValues_->getIntValue(idno);
        scripterValues_->setIntValue(idno, Value(number.intValue() + 1));
    });

    // 変数のデクリメント（原 -ty_dec:）
    registerCommand("dec", [this, idOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        if (!scripterValues_) {
            return;
        }
        const Value number = scripterValues_->getIntValue(idno);
        scripterValues_->setIntValue(idno, Value(number.intValue() - 1));
    });

    // 変数の足し算。文字列なら連結処理（原 -ty_add:）
    registerCommand("add", [this, idOf, valueOf, stringOf](Argments& argments) {
        ArgmentPtr target = argmentAt(argments, 1);
        if (!target) {
            logf("add: variable is missing");
            return;
        }
        const Value idno = idOf(argments, 1);
        if (!scripterValues_) {
            return;
        }
        if (target->varType() == TYStringVarType) {
            const std::string argstr = stringOf(argments, 2);
            const std::string string = scripterValues_->getStringValue(idno).stringValue();
            scripterValues_->setStringValue(idno, string + argstr);
        } else {
            const Value argnum = valueOf(argments, 2);
            const Value number = scripterValues_->getIntValue(idno);
            scripterValues_->setIntValue(idno, Value(number.intValue() + argnum.intValue()));
        }
    });

    // 変数の引き算（原 -ty_sub:）
    registerCommand("sub", [this, idOf, valueOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        const Value argnum = valueOf(argments, 2);
        if (!scripterValues_) {
            return;
        }
        const Value number = scripterValues_->getIntValue(idno);
        scripterValues_->setIntValue(idno, Value(number.intValue() - argnum.intValue()));
    });

    // 原 -ty_mul:
    registerCommand("mul", [this, idOf, valueOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        const Value argnum = valueOf(argments, 2);
        if (!scripterValues_) {
            return;
        }
        const Value number = scripterValues_->getIntValue(idno);
        scripterValues_->setIntValue(idno, Value(number.intValue() * argnum.intValue()));
    });

    // 原 -ty_div:
    registerCommand("div", [this, idOf, valueOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        const Value argnum = valueOf(argments, 2);
        if (!scripterValues_) {
            return;
        }
        if (argnum.intValue() == 0) {
            // 原実装は 0 除算で停止していた。移植後はログのみで値を据え置く。
            logf("div: division by zero");
            return;
        }
        const Value number = scripterValues_->getIntValue(idno);
        scripterValues_->setIntValue(idno, Value(number.intValue() / argnum.intValue()));
    });

    // 原 -ty_mod:
    registerCommand("mod", [this, idOf, valueOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        const Value argnum = valueOf(argments, 2);
        if (!scripterValues_) {
            return;
        }
        if (argnum.intValue() == 0) {
            logf("mod: division by zero");
            return;
        }
        const Value number = scripterValues_->getIntValue(idno);
        scripterValues_->setIntValue(idno, Value(number.intValue() % argnum.intValue()));
    });

    // 原 -ty_cmp:
    registerCommand("cmp", [this, idOf, stringOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        const int result =
            static_cast<int>(compareToString(stringOf(argments, 2), stringOf(argments, 3)));
        if (scripterValues_) {
            scripterValues_->setIntValue(idno, Value(result));
        }
    });

    // 原 -ty_atoi:
    registerCommand("atoi", [this, idOf, stringOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        const std::string str = stringOf(argments, 2);
        if (scripterValues_) {
            scripterValues_->setIntValue(idno, Value(intValue(str)));
        }
    });

    // 原 -ty_itoa:
    registerCommand("itoa", [this, idOf, valueOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        const int value = valueOf(argments, 2).intValue();
        if (scripterValues_) {
            scripterValues_->setStringValue(idno, std::to_string(value));
        }
    });

    // 原 -ty_len:
    registerCommand("len", [this, idOf, stringOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        const unsigned int length = cSJISStringLength(stringOf(argments, 2));
        if (scripterValues_) {
            scripterValues_->setIntValue(idno, Value(static_cast<int>(length)));
        }
    });

    // 原 -ty_mid:
    registerCommand("mid", [this, idOf, stringOf, valueOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        const std::string inStr = stringOf(argments, 2);
        const int offset = valueOf(argments, 3).intValue();
        const int length = valueOf(argments, 4).intValue();
        if (scripterValues_) {
            scripterValues_->setStringValue(idno, substringSJISRange(inStr, Range{offset, length}));
        }
    });

    // 原 -ty_splitstring:
    registerCommand("splitstring", [this, argmentOf](Argments& argments) {
        ArgmentPtr scrArg = argmentOf(argments, 1);
        ArgmentPtr separatorArg = argmentOf(argments, 2);
        if (!scrArg || !separatorArg) {
            logf("splitstring: arguments are missing");
            return;
        }
        const std::string scrStr = scrArg->stringObj();
        const std::string separator = separatorArg->stringObj();
        if (separator.empty()) {
            logf("splitstring: separator is empty");
            return;
        }

        int destinationIndex = 3;
        for (const std::string& tmpStr : componentsSeparatedByString(scrStr, separator)) {
            ArgmentPtr destination = argmentOf(argments, destinationIndex);
            if (!destination) {
                logf("splitstring: destination variable is missing");
                return;
            }
            Argments movArgments;
            addArgment(movArgments, TYConstStringArgment::argmentWithString("mov"));
            movArgments.addObject(Value::fromOwnedObject(destination));
            addArgment(movArgments, TYConstStringArgment::argmentWithString(tmpStr));
            ty_mov(movArgments);
            destinationIndex++;
        }
    });

    // 原 -ty_rnd:
    registerCommand("rnd", [this, idOf, valueOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        const int max = valueOf(argments, 2).intValue();
        const int result = TYRandom(0, max - 1);
        if (scripterValues_) {
            scripterValues_->setIntValue(idno, Value(result));
        }
    });

    // 原 -ty_rnd2:
    registerCommand("rnd2", [this, idOf, valueOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        const int min = valueOf(argments, 2).intValue();
        const int max = valueOf(argments, 3).intValue();
        const int result = TYRandom(min, max);
        if (scripterValues_) {
            scripterValues_->setIntValue(idno, Value(result));
        }
    });

    // 原 -ty_date:
    registerCommand("date", [this, idOf](Argments& argments) {
        const CalendarNow cDate = calendarNow();
        if (!scripterValues_) {
            return;
        }
        scripterValues_->setIntValue(idOf(argments, 1), Value(cDate.year));
        scripterValues_->setIntValue(idOf(argments, 2), Value(cDate.month));
        scripterValues_->setIntValue(idOf(argments, 3), Value(cDate.day));
    });

    // 原 -ty_time:
    registerCommand("time", [this, idOf](Argments& argments) {
        const CalendarNow cDate = calendarNow();
        if (!scripterValues_) {
            return;
        }
        scripterValues_->setIntValue(idOf(argments, 1), Value(cDate.hour));
        scripterValues_->setIntValue(idOf(argments, 2), Value(cDate.minute));
        scripterValues_->setIntValue(idOf(argments, 3), Value(cDate.second));
    });

    // 文字列エイリアスの登録（原 -ty_stralias:）
    registerCommand("stralias", [this, valueAt, stringOf](Argments& argments) {
        // 原: [strAliases setObject:[self getStringOfArgment:arg2]
        //               forKey:[[argments objectAtIndex:1] lowercaseString]]
        const std::string key = lowercasedTextOfValue(valueAt(argments, 1));
        strAliases_.setObjectForKey(Value(stringOf(argments, 2)), key);
    });

    // 数字エイリアスの登録（原 -ty_numalias:）
    registerCommand("numalias", [this, valueAt, valueOf](Argments& argments) {
        const std::string key = lowercasedTextOfValue(valueAt(argments, 1));
        numAliases_.setObjectForKey(valueOf(argments, 2), key);
    });

    // アーカイバを登録（原 -ty_arc:）
    registerCommand("arc", [stringOf](Argments& argments) {
        TYResourceServer::sharedServer()->addArchiver(stringOf(argments, 1));
    });

    // NSA アーカイブを読む（原 -ty_nsa:）
    registerCommand("nsa", [this](Argments& argments) { ty_nsa(argments); });

    // 原 -ty_nsadir:
    registerCommand("nsadir", [this, stringOf](Argments& argments) { nsaDir_ = stringOf(argments, 1); });

    // 原 -ty_ns2:
    registerCommand("ns2", [this](Argments& argments) {
        TYNsaArchiver::setMode(TY2TypeNsaFileMode);
        ty_nsa(argments);
    });

    // 原 -ty_ns3:
    registerCommand("ns3", [this](Argments& argments) {
        TYNsaArchiver::setMode(TY3TypeNsaFileMode);
        ty_nsa(argments);
    });

    // 原 -ty_jumpf:
    registerCommand("jumpf",
                    [this](Argments&) { labeljump("~", static_cast<int>(runLine_), false); });

    // 原 -ty_jumpb:
    registerCommand("jumpb",
                    [this](Argments&) { labeljump("~", static_cast<int>(runLine_), true); });

    // 原 -ty_goto:
    registerCommand("goto", [this](Argments& argments) { ty_goto(argments); });

    // 原 -ty_gosub:
    registerCommand("gosub", [this, stringOf](Argments& argments) {
        const TYScriptPoint sPoint = TYMakeScriptPoint(runLine_, runColumn_);
        returnStack_.addObject(Value::fromPoint(Point{static_cast<double>(sPoint.line),
                                                      static_cast<double>(sPoint.column)}));
        labeljump(stringOf(argments, 1));
    });

    // 原 -ty_return:
    registerCommand("return", [this](Argments&) {
        TYScriptPoint sPoint{0, 0};
        const Value last = returnStack_.lastObject();
        if (!last.isNone()) {
            const Point point = last.pointValue();
            sPoint.line = static_cast<unsigned int>(point.x < 0 ? 0 : point.x);
            sPoint.column = static_cast<unsigned int>(point.y < 0 ? 0 : point.y);
        } else {
            logf("return: no gosub stack");
        }
        jump(sPoint.line);
        runColumn_ = sPoint.column;
        if (!returnStack_.empty()) {
            returnStack_.removeLastObject();
        }

        // システムカスタマイズ時、textgosub で呼ばれたところから返るなら
        if ((textgosubPointIndex_ > -1) &&
            (textgosubPointIndex_ == static_cast<int>(returnStack_.count()))) {
            setBreakRun(true);
            if (stageManager_) {
                stageManager_->resumePrinting();
            }
            textgosubPointIndex_ = -1;
        }
    });

    // 原 -ty_tablegoto:
    registerCommand("tablegoto", [this](Argments& argments) {
        const int num = getValueOfArgment(argmentAt(argments, 1)).intValue();
        const int index = 2 + num;
        if (index < 0 || static_cast<size_t>(index) >= argments.count()) {
            logf("tablegoto: index %d is out of range", index);
            return;
        }
        Argments gotoArgments;
        addArgment(gotoArgments, TYConstStringArgment::argmentWithString("goto"));
        gotoArgments.addObject(argments.objectAtIndex(static_cast<size_t>(index)));
        ty_goto(gotoArgments);
    });

    // 原 -ty_skip:
    registerCommand("skip", [this, valueOf](Argments& argments) {
        const int step = valueOf(argments, 1).intValue();
        if (step) {
            const long long target = static_cast<long long>(runLine_) + step - 1;
            // 原実装は unsigned のまま加算していた（負値はラップ）。
            // 移植後は範囲外にならないよう 0 で止める。
            runLine_ = target < 0 ? 0U : static_cast<unsigned int>(target);
        }
    });

    // 原 -ty_next:
    registerCommand("next", [this](Argments&) {
        if (loopStack_.empty()) {
            // 原: NSAssert(([loopStack count] > 0),@"do next,but no loop stack")
            logf("do next,but no loop stack");
            return;
        }
        TYLoopStruct loop;
        {
            const Value last = loopStack_.lastObject();
            Ptr<TYLoopValue> loopValue =
                std::dynamic_pointer_cast<TYLoopValue>(last.objectPtrValue());
            if (!loopValue) {
                logf("next: invalid loop stack entry");
                return;
            }
            loop = loopValue->loopStruct();
        }

        if (!scripterValues_) {
            return;
        }
        const int now = scripterValues_->getIntValue(loop.varNo).intValue() + loop.step;
        scripterValues_->setIntValue(loop.varNo, Value(now));

        if ((loop.step > 0 && now > loop.limit) || (loop.step < 0 && now < loop.limit)) {
            logf("remove for stack");
            loopStack_.removeLastObject();
        } else {
            runLine_ = loop.point.line;
            runColumn_ = loop.point.column;
            if (runColumn_ == 0) {
                runColumn_++;
            }
        }
    });

    // 原 -ty_break:
    registerCommand("break", [this](Argments& argments) {
        logf("remove for stack");
        if (!loopStack_.empty()) {
            loopStack_.removeLastObject();
        }
        if (argments.count() >= 2) {
            ty_goto(argments);
        } else {
            jumpToLoopEnd();
        }
    });

    // 原 -ty_game:
    registerCommand("game", [this](Argments&) { labeljump("*start"); });

    // 原 -ty_resettimer:
    registerCommand("resettimer", [this](Argments&) { timerStartDate_ = Date(); });

    // 原 -ty_waittimer:
    registerCommand("waittimer", [this, valueOf](Argments& argments) {
        const int timerValue = valueOf(argments, 1).intValue();
        const double interval = timerStartDate_.timeIntervalSinceNow();

        double delay = timerValue / 1000.0 + interval;
        if (delay < 0) {
            delay = 0;
        }

        setBreakRun(true);

        // 原: [self performSelector:@selector(runScript) withObject:nil
        //               afterDelay:timerValue/1000.0 + [timerStartDate timeIntervalSinceNow]]
        // 原はクランプ前の値を渡していたが（負値は即時発火）、移植後は
        // 上でクランプした delay を使う。
        performLater(this, delay, [this] { runScript(); });
    });

    // 原 -ty_gettimer:
    registerCommand("gettimer", [this, idOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        const int number = static_cast<int>(-timerStartDate_.timeIntervalSinceNow() * 1000.0);
        if (scripterValues_) {
            scripterValues_->setIntValue(idno, Value(number));
        }
    });

    // 原 -ty_loadgame:
    registerCommand("loadgame", [this, valueOf](Argments& argments) {
        const Value number = valueOf(argments, 1);
        if (controller_) {
            controller_->loadLocalData(number.intValue());
        }
    });

    // 原 -ty_savegame:
    registerCommand("savegame", [this, valueOf](Argments& argments) {
        const Value number = valueOf(argments, 1);
        if (controller_) {
            controller_->saveLocalData(number.intValue());
        }
    });

    // プログラムの終了（原 -ty_end:）
    registerCommand("end", [](Argments&) {
        // 初期設定のセーブ／グローバル変数のセーブはアプリ終了時に
        // TYMainController -applicationShouldTerminate: が行う。
        Application::shared().terminate();
    });

    // 原 -ty_inputstr:
    registerCommand("inputstr", [this, idOf, stringOf, valueOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        InputStrDialog dialog;
        const std::string result =
            dialog.runModal(stringOf(argments, 2), std::string(),
                            valueOf(argments, 3).intValue(),
                            valueOf(argments, 4).intValue() != 0);
        if (scripterValues_) {
            scripterValues_->setStringValue(idno, result);
        }
    });

    // 原 -ty_input:
    registerCommand("input", [this, idOf, stringOf, valueOf](Argments& argments) {
        const Value idno = idOf(argments, 1);
        InputStrDialog dialog;
        const std::string result =
            dialog.runModal(stringOf(argments, 2), stringOf(argments, 3),
                            valueOf(argments, 4).intValue(),
                            valueOf(argments, 5).intValue() != 0);
        if (scripterValues_) {
            scripterValues_->setStringValue(idno, result);
        }
    });

    // 原 -ty_mesbox:
    registerCommand("mesbox", [stringOf](Argments& argments) {
        // 原: NSRunInformationalAlertPanel(title, msg, @"OK", nil, nil)
        runInformationalAlertPanel(stringOf(argments, 2), stringOf(argments, 1), "OK");
    });

    // 原 -ty_getreg:
    registerCommand("getreg", [this, idOf, stringOf](Argments& argments) {
        const Dictionary aDict = Dictionary::dictionaryWithContentsOfFile(
            stringByAppendingPathComponent(getNScrRootDirectory(), REGISTRY_NAME));
        const std::string key = stringOf(argments, 2);
        const std::string name = stringOf(argments, 3);

        const Value keyDict = aDict.objectForKey(key);
        if (!aDict.empty() && !keyDict.isNone()) {
            const Value value = keyDict.dictValueOrEmpty().objectForKey(name);
            const Value idno = idOf(argments, 1);
            if (scripterValues_) {
                scripterValues_->setStringValue(idno, value.stringValue());
            }
        }
    });

    // 原 -ty_getcursorpos:
    registerCommand("getcursorpos", [this, idOf](Argments& argments) {
        const Value varX = idOf(argments, 1);
        const Value varY = idOf(argments, 2);

        Point point = zeroPoint();
        if (stageManager_) {
            point = stageManager_->drawPoint();
        }
        if (scripterValues_) {
            scripterValues_->setIntValue(varX, Value(static_cast<int>(point.x)));
            scripterValues_->setIntValue(varY, Value(VSCREEN_HEIGHT - static_cast<int>(point.y)));
        }
    });

    // 原 -ty_lr_trap:
    registerCommand("lr_trap", [this](Argments& argments) { ty_trap(argments); });

    // 原 -ty_trap:
    registerCommand("trap", [this](Argments& argments) { ty_trap(argments); });

    // 原 -ty__yydebug:（#if YYDEBUG == 1 のデバッグ専用コマンド）
    // 移植後のパーサは bison ではないため yydebug 変数が存在しない。
    // コマンド自体はスクリプト中の未定義コマンドエラーを避けるため登録し、
    // 要求された値をログに出す（デバッグ用途のみ）。
    registerCommand("yydebug", [valueOf](Argments& argments) {
        logf("yydebug = %d (the ported parser has no bison debug flag)",
             valueOf(argments, 1).intValue());
    });
}

// =============================================================================
//  公開ハンドラ（ヘッダで宣言されているもの）
// =============================================================================

// 変数に代入（原 -ty_mov:）
void TYScriptEngine::ty_mov(Argments& argments) {
    ArgmentPtr target = argmentAt(argments, 1);
    if (!target || !scripterValues_) {
        logf("mov: variable is missing");
        return;
    }

    // 変数の型と ID を取得
    const TYVarType type = target->varType();
    const Value idno = getIdNoOfArgment(*target);

    if (type == TYStringVarType) {
        scripterValues_->setStringValue(idno, getStringOfArgment(argmentAt(argments, 2)));
    } else if (type & TYDigitVarTypeMask) {
        scripterValues_->setIntValue(idno, getValueOfArgment(argmentAt(argments, 2)));
    }
}

// 原 -ty_goto:
void TYScriptEngine::ty_goto(Argments& argments) {
    labeljump(getStringOfArgment(argmentAt(argments, 1)));
}

// NSA アーカイブを読む（原 -ty_nsa:）
void TYScriptEngine::ty_nsa(Argments& argments) {
    (void)argments;  // 原実装も引数は使わない

    const std::string dir = nsaDir_;  // 原: (nsaDir) ? nsaDir : @""
    TYResourceServer* server = TYResourceServer::sharedServer();

    server->addArchiver(stringByAppendingPathComponent(dir, format(DEFALUT_NSA_ARCHIVE, "")));

    for (int i = 1; i <= 9; i++) {
        const std::string number = std::to_string(i);
        server->addArchiver(
            stringByAppendingPathComponent(dir, format(DEFALUT_NSA_ARCHIVE, number.c_str())));
    }
}

// 原 -ty_trap:
void TYScriptEngine::ty_trap(Argments& argments) {
    ArgmentPtr arg = argmentAt(argments, 1);
    if (!arg) {
        logf("trap: argument is missing");
        return;
    }

    // 原: NSString *arg=[argments objectAtIndex:1]; NSString *carg=[self getStringOfArgment:arg];
    const std::string argText = rawStringOfValue(argments.objectAtIndex(1));
    const std::string carg = getStringOfArgment(arg);

    if (equalsIgnoreCase(argText, "off")) {
        labelWithTrap_.clear();
        fireOfTrap_ = false;
        if (controller_) {
            controller_->setTrap(false);
        }
    } else if (equalsIgnoreCase(argText, "stop")) {
        fireOfTrap_ = false;
        if (controller_) {
            controller_->setTrap(false);
        }
    } else if (equalsIgnoreCase(argText, "resume")) {
        fireOfTrap_ = false;
        if (controller_) {
            controller_->setTrap(true);
        }
    } else {
        labelWithTrap_ = carg;
        fireOfTrap_ = false;
        if (controller_) {
            controller_->setTrap(true);
        }
    }
}

// =============================================================================
//  繰り返し代入（原 -movRepeat:argments:）
// =============================================================================

void TYScriptEngine::movRepeat(int repeatTimes, Argments& argments) {
    ArgmentPtr temp = argmentAt(argments, 1);
    if (!temp) {
        logf("movX,error of arg 1,invalid context");
        return;
    }

    const TYVarType type = temp->varType();
    int intId = getIdNoOfArgment(*temp).intValue();
    if (!scripterValues_) {
        return;
    }

    if (type & TYDigitVarTypeMask) {
        for (int i = 0; i < repeatTimes; i++, intId++) {
            scripterValues_->setIntValue(Value(intId),
                                         getValueOfArgment(argmentAt(argments, 2 + i)));
        }
    } else if (type == TYStringVarType) {
        for (int i = 0; i < repeatTimes; i++, intId++) {
            scripterValues_->setStringValue(Value(intId),
                                            getStringOfArgment(argmentAt(argments, 2 + i)));
        }
    } else {
        logf("movX,error of arg 1,invalid context");
    }
}

// =============================================================================
//  トラップ・textgosub
// =============================================================================

void TYScriptEngine::fireOfTrap() {
    if (!labelWithTrap_.empty()) {
        fireOfTrap_ = true;
    }
}

void TYScriptEngine::fireOfTextgosub(const std::string& aLabel) {
    // 原: point = TYMakeScriptPoint(runLine,runColumn);（未使用）
    const TYScriptPoint point = TYMakeScriptPoint(runLine_, runColumn_);
    (void)point;

    // 原: [self ty_gosub:[NSMutableArray arrayWithObjects:@"gosub",aLabel,nil]]
    //     gosub はコール地点を returnStack に積んでからラベルへ飛ぶ。
    {
        Argments gosubArgments;
        addArgment(gosubArgments, TYConstStringArgment::argmentWithString("gosub"));
        addArgment(gosubArgments, TYConstStringArgment::argmentWithString(aLabel));

        const TYScriptPoint sPoint = TYMakeScriptPoint(runLine_, runColumn_);
        returnStack_.addObject(Value::fromPoint(Point{static_cast<double>(sPoint.line),
                                                      static_cast<double>(sPoint.column)}));
        labeljump(getStringOfArgment(argmentAt(gosubArgments, 1)));
    }

    textgosubPointIndex_ = static_cast<int>(returnStack_.count()) - 1;
    runScript();
}

// =============================================================================
//  既読管理
// =============================================================================

// 既読スキップをフォロー開始（原 -enableKidoku）
void TYScriptEngine::enableKidoku() {
    kidokuData_ = Data::withContentsOfFile(
        stringByAppendingPathComponent(getNScrRootDirectory(), KIDOKU_FILENAME));

    const size_t needLength = ScriptArray_.count() / 8 + 1;
    if (kidokuData_.isNone() || kidokuData_.length() == 0) {
        kidokuData_ = Data::withLength(needLength);
    } else if (kidokuData_.length() < needLength) {
        kidokuData_.setLength(needLength);
    }

    kidokuptr_ = kidokuData_.mutableBytes();
}

void TYScriptEngine::setWatchKidoku(bool aBool) { isWatchKidoku_ = aBool; }

// 原 -ty__print: の中にあった表示処理。
// 原実装は startPrint: を宣言だけして実装しておらず、同じ処理が ty__print: に
// 書かれていた。移植後は startPrint() にまとめ、_print コマンドから呼ぶ。
void TYScriptEngine::startPrint(const std::string& aStr) {
    // 既読スキップ使用時のチェック
    if (kidokuptr_ && kidokuData_.length() > 0) {
        const unsigned int line = runLine_;
        if (line / 8 < kidokuData_.length()) {
            if (isWatchKidoku_) {
                if (!getbit(kidokuptr_, line)) {
                    if (stageManager_) {
                        stageManager_->setSkipStatus(TYNoSkip);
                    }
                    isWatchKidoku_ = false;
                    setbit(kidokuptr_, line);
                }
            } else {
                setbit(kidokuptr_, line);
            }
        }
    }

    if (stageManager_) {
        stageManager_->textPrint(aStr);
    }
}

// =============================================================================
//  コマンドディスパッチ（原 -(BOOL)eval:）
// =============================================================================

bool TYScriptEngine::eval(Argments& argments) {
    if (argments.count() == 0) {
        logf("eval: empty command");
        return false;
    }

    // コマンド名からセレクタを生成（プレフィックス "ty_" を付与する。メソッド名の衝突防止）
    // NScript では大小文字の区別をしない。
    // 原: NSSelectorFromString([[NSString stringWithFormat:@"ty_%@:", arg0] lowercaseString])
    // 移植後: CommandReceiver のキーは "ty_" を除いた小文字名。
    const std::string commandName = lowercasedTextOfValue(argments.objectAtIndex(0));
    // 原実装はデバッグ用に NSLog2 でコマンド名を出していた。
    // 移植後は既定で抑制される Debug レベルにする（--verbose 相当でのみ表示）。
    log(format("[%5d]ty_%s:", static_cast<int>(runLine_) + 1, commandName.c_str()), LogLevel::Debug);

    // セレクタを自身が実装しているかどうかチェック。
    if (respondsToCommand(commandName)) {
        performCommand(commandName, argments);
    } else if (stageManager_ && stageManager_->respondsToCommand(commandName)) {
        stageManager_->performCommand(commandName, argments);
    } else if (controller_ && controller_->respondsToCommand(commandName)) {
        controller_->performCommand(commandName, argments);
    } else {
        // vXXXX: および dvXXXX: への対応
        // 原: NSScanner で "dv" / "v" を前置として読み、続く数字を numStr にする。
        std::string cmdStr;
        std::string numStr;
        Scanner scanner(rawStringOfValue(argments.objectAtIndex(0)));
        if (scanner.scanString("dv", &cmdStr) || scanner.scanString("v", &cmdStr)) {
            scanner.scanCharactersFromSet(CharacterSet::decimalDigitCharacterSet(), &numStr);

            Argments subArgments;
            addArgment(subArgments, TYConstStringArgment::argmentWithString(cmdStr));
            if (!numStr.empty()) {
                // 原の +arrayWithObjects: は nil 終端のため、numStr が無ければ 1 要素。
                addArgment(subArgments, TYConstStringArgment::argmentWithString(numStr));
            }
            if (controller_) {
                controller_->performCommand(cmdStr, subArgments);
            }
        } else {
            const Value commandValue(commandName);
            if (!undefinedComSet_.containsObject(commandValue)) {
                logf("Undefined script '%s' at LINE %d\n", commandName.c_str(),
                     static_cast<int>(runLine_) + 1);
                undefinedComSet_.addObject(commandValue);
            }
            return false;
        }
    }

    return true;
}

// =============================================================================
//  セーブデータ辞書の受け渡し（ヘッダ未宣言・移植上の橋渡し）
// =============================================================================

// Dictionary を Object* として受け渡すための生成関数。
// TYSaveDataCoding::decodeWithSaveData(Object*) は原実装の NSDictionary を
// 受け取る設計だったため、移植後はこの型で包んで渡す。
Ptr<Object> makeSaveDataDictionary(Dictionary dict) {
    return make<SaveDataDictionary>(std::move(dict));
}


