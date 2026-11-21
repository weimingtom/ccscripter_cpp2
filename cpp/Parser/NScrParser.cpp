// =============================================================================
//  ty/NScrParser.cpp
//  移植元：source/Parser/NScrParser.y（bison 文法）
//          source/Parser/NScrParser.tab.m（bison の生成物）
//
//  原実装は bison の生成した LALR パーサで、文法規則のアクションが
//  TYScriptEngine を直接呼び出して評価していた（構文解析＝実行）。
//  移植後も同じ「解析しながら評価する」構造を、手書きの再帰下降で実装する。
//  規則の順序・優先順位・エラー時の挙動は NScrParser.y に合わせている。
//
//  parse() は 1 回の yyparse() に相当し、1 行（または ':' で区切られた
//  1 区間）だけを解析する。runScript の while(1) ループから毎回呼ばれる。
//
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
// NscrParser.tab.h は TYArgment.h を include していない（TYOpType / Argments /
// ArgmentPtr を使用しているのに宣言が無い）ため、必ず先に読み込む。
#include "TYArgment.h"
#include "NscrParser.tab.h"

#include <climits>
#include <functional>
#include <string>
#include <vector>

#include "TYAliasArgment.h"
#include "TYArrayVarArgment.h"
#include "TYConstStringArgment.h"
#include "TYDigitArgment.h"
#include "TYFchkStringArgment.h"
#include "TYIntVarArgment.h"
#include "TYScriptEngine.h"
#include "TYStringVarArgment.h"
#include "foundation/Log.h"

namespace ty {

// -----------------------------------------------------------------------------
// NscrLexer.cpp 側の内部状態（原 TYParserPredictLine）
// -----------------------------------------------------------------------------
unsigned nscrLexerPredictedLine(const NscrLexer& lexer);

namespace {

// -----------------------------------------------------------------------------
// 1 回の parse() 呼び出しで共有する状態。
//
// bison では文法規則のアクションが $$ で値を受け渡していたが、ヘッダで宣言
// されている解析関数は引数も戻り値も値の受け渡しに使えないため、
// 翻訳単位ローカルの状態で受け渡す。
// -----------------------------------------------------------------------------
struct NscrParseRuntime {
    bool fatalError = false;  // 回復不能な構文エラー（行の実行を中止する）
    bool acceptLine = false;  // 原 YYACCEPT（行の解析を打ち切る）
    bool hasArgs = false;     // eval すべき引数がある
    Argments args;            // 原 statement 規則の $1
};

thread_local NscrParseRuntime g_parse;

// parseFromLine() で記録された行番号（次の parse() がエラーメッセージ用に使う）。
// -1 は未指定。
thread_local int g_pendingLine = -1;

// 式・文字列の入れ子の深さ。壊れた入力でスタックを食い潰さないための上限。
constexpr int kNscrMaxParseDepth = 128;
thread_local int g_parseDepth = 0;

// 入れ子の深さを数える RAII ガード（例外でも戻る）
class NscrDepthGuard {
public:
    NscrDepthGuard() {
        ++g_parseDepth;
        ok_ = (g_parseDepth <= kNscrMaxParseDepth);
    }
    ~NscrDepthGuard() { --g_parseDepth; }
    bool ok() const { return ok_; }

private:
    bool ok_ = true;
};

void resetParseRuntime() {
    g_parse.fatalError = false;
    g_parse.acceptLine = false;
    g_parse.hasArgs = false;
    g_parse.args = Argments();
    g_parseDepth = 0;
}

// -----------------------------------------------------------------------------
// ログ用
// -----------------------------------------------------------------------------
const char* tokenName(NscrTokenType type) {
    switch (type) {
        case NscrTokEOF: return "行末";
        case NscrTokMOD: return "mod";
        case NscrTokALNUM: return "エイリアス";
        case NscrTokBLANK_LINE: return "空行";
        case NscrTokCOMMAND: return "コマンド";
        case NscrTokCONST_STR: return "文字列";
        case NscrTokCMD_IF: return "if";
        case NscrTokOP_CMP: return "比較演算子";
        case NscrTokOP_AND: return "&&";
        case NscrTokFUNC_FCHK: return "fchk";
        case NscrTokFUNC_LCHK: return "lchk";
        case NscrTokPRINT: return "表示文";
        case NscrTokSEL_CMD: return "選択肢コマンド";
        case NscrTokCR_LF: return "改行";
        case NscrTokDIGIT: return "数値";
        case NscrTokComma: return "','";
        case NscrTokPlus: return "'+'";
        case NscrTokMinus: return "'-'";
        case NscrTokStar: return "'*'";
        case NscrTokSlash: return "'/'";
        case NscrTokLParen: return "'('";
        case NscrTokRParen: return "')'";
        case NscrTokLBracket: return "'['";
        case NscrTokRBracket: return "']'";
        case NscrTokPercent: return "'%'";
        case NscrTokQuestion: return "'?'";
        case NscrTokDollar: return "'$'";
        case NscrTokAmpersand: return "'&'";
    }
    return "不明なトークン";
}

void logSyntaxError(unsigned line, const std::string& message) {
    ty::log(ty::str("NscrParser: 構文エラー [", line + 1, " 行目] ", message), LogLevel::Warning);
}

// 原 string 規則の先頭になり得るトークンか
bool isStringStartToken(const NscrToken& token) {
    switch (token.type) {
        case NscrTokDollar:
        case NscrTokCONST_STR:
        case NscrTokALNUM:
        case NscrTokLParen:
            return true;
        default:
            return false;
    }
}

// エイリアス引数の生の文字列（エイリアス解決をしない）。
// 原実装の [to_token isEqualToString:@"to"] 相当。
std::string aliasText(const ArgmentPtr& argment) {
    if (!argment) return std::string();
    try {
        if (argment->argType() == TYAliasArgType) return argment->rawString();
        return argment->stringObj();
    } catch (const std::exception&) {
        return std::string();
    } catch (...) {
        return std::string();
    }
}

// コマンド名（引数リストの 0 番目）の Value を作る。
//
// 原実装では cmd は NSString（TYAliasArgment カテゴリ）で、eval: の先頭で
// [argments objectAtIndex:0] をそのまま命令名として使っていた。移植後の
// TYArgment は「エイリアス解決つきの引数」なので命令名には使わず、原実装と
// 同じく素の文字列として格納する（エイリアス解決も行わない）。
Value commandValue(const ArgmentPtr& command) { return Value(aliasText(command)); }

bool isStringArgment(const ArgmentPtr& argment) {
    if (!argment) return false;
    try {
        switch (argment->argType()) {
            case TYConstStringArgType:
            case TYStringVarArgType:
            case TYFchkArgType:
            case TYAliasArgType:
                return true;
            case TYDigitArgType:
            case TYIntVarArgType:
                return false;
        }
    } catch (const std::exception&) {
        return false;
    } catch (...) {
        return false;
    }
    return false;
}

// 引数を数値（Value）として評価する（原 [arg intNumber]）。
// 変数が未定義などの例外で行全体を失わないようにする。
Value resolveNumberValue(const ArgmentPtr& argment, unsigned line) {
    if (!argment) return Value(0);
    try {
        return argment->intNumber();
    } catch (const std::exception& exception) {
        ty::log(ty::str("NscrParser: 引数を数値として評価できません [", line + 1,
                        " 行目] ", exception.what()),
                LogLevel::Warning);
        return Value(0);
    } catch (...) {
        return Value(0);
    }
}

// 引数を数値として評価する（原 [arg intValue]）。
// 未定義の変数・エイリアスなどで例外が飛んできても行を失わないようにする。
int resolveIntValue(const ArgmentPtr& argment, unsigned line) {
    if (!argment) return 0;
    try {
        return argment->intNumber().intValue();
    } catch (const std::exception& exception) {
        ty::log(ty::str("NscrParser: 引数を数値として評価できません [", line + 1,
                        " 行目] ", exception.what()),
                LogLevel::Warning);
        return 0;
    } catch (...) {
        return 0;
    }
}

// 引数を文字列として評価する（原 [arg stringObj]）
std::string resolveStringValue(const ArgmentPtr& argment, unsigned line) {
    if (!argment) return std::string();
    try {
        return argment->stringObj();
    } catch (const std::exception& exception) {
        ty::log(ty::str("NscrParser: 引数を文字列として評価できません [", line + 1,
                        " 行目] ", exception.what()),
                LogLevel::Warning);
        return std::string();
    } catch (...) {
        return std::string();
    }
}

}  // namespace

// =============================================================================
// 構築
// =============================================================================
NscrParser::NscrParser(TYScriptEngine& engine) : engine_(engine), lexer_(std::string(), 0) {
    // 解析対象の行は setSource() で与えられる（原 TYParserSetCString）。
    // g_pendingLine は parseFromLine() による記録なので、明示的に呼ばれた場合だけ
    // 消費する（ここでは触らない）。
}

// =============================================================================
// 原 yyerror 相当。
// 例外は投げず、ログを出して現在の行の解析を打ち切る。
// =============================================================================
void NscrParser::error(const std::string& message) {
    logSyntaxError(currentLine_, message);
    g_parse.fatalError = true;
}

// =============================================================================
// 原 TYParserSetCString(const char*) 相当。
// 1 行分のテキストと、行内の読み取り開始位置（原 runColumn のスライド位置）を
// 受け取る。次の parse() はこの範囲だけを解析する。
// =============================================================================
void NscrParser::setSource(std::string line, size_t startOffset) {
    sourceLine_ = std::move(line);
    sourceOffset_ = startOffset;
    if (sourceOffset_ > sourceLine_.size()) sourceOffset_ = sourceLine_.size();
    hasSource_ = true;
}

// =============================================================================
// parse(): 1 回の yyparse() に相当。
//
// setSource() で与えられた 1 行（startOffset 以降）だけを解析する。
// 行の取得（runLine++ と ScriptArray からの取り出し、':' による列のスライド）は
// 呼び出し側の runScript が行う。複数行にまたがる選択肢コマンドの継続行だけは
// 字句解析器が engine_.nextLine() で読み込む（原 yywrap と同じ）。
// =============================================================================
bool NscrParser::parse() {
    resetParseRuntime();

    if (!hasSource_) {
        currentLine_ = static_cast<unsigned>(engine_.runLine() < 0 ? 0 : engine_.runLine());
        ty::log("NscrParser: setSource() が呼ばれていないため解析できません", LogLevel::Error);
        return false;
    }
    // 1 行分のテキストは parse() で消費する（二重実行を防ぐ）
    hasSource_ = false;

    // 行番号（エラーメッセージ用）。parseFromLine() の記録があればそちらを優先する。
    int lineNumber = engine_.runLine();
    if (g_pendingLine >= 0) {
        lineNumber = g_pendingLine;
        g_pendingLine = -1;
    }
    currentLine_ = static_cast<unsigned>(lineNumber < 0 ? 0 : lineNumber);

    // 原 TYParserSetCString() 相当（行テキストから字句解析器を組み直す）
    lexer_ = NscrLexer(sourceLine_, sourceOffset_);
    current_ = lexer_.nextToken();

    const bool parsed = parseStatement();

    if (g_parse.fatalError) {
        // 構文エラー時は列を戻して次の行へ進める（原 yyparse 失敗時と同じ挙動）
        engine_.resetRunColumn();
        return false;
    }
    return parsed;
}

// =============================================================================
// 移植上の便宜メソッド（原実装には無い）。
//
// 解析は行わず、次に setSource() されて parse() される行の行番号を記録するだけ。
// エラーメッセージの行番号と、呼び出し側の runLine / moveRunLine の勘定に使う。
// =============================================================================
bool NscrParser::parseFromLine(int line) {
    if (line < 0) {
        error("行番号が負です");
        return false;
    }
    currentLine_ = static_cast<unsigned>(line);
    g_pendingLine = line;
    return true;
}

// =============================================================================
// 原 statement 規則
//   statement : exec_statement
//             | exec_statement error
//             | （空）
// =============================================================================
bool NscrParser::parseStatement() {
    // 原 statement : （空）
    if (current_.type == NscrTokEOF) return true;

    if (!parseExecStatement()) return false;

    // 原 YYACCEPT（selcmd / for / if 条件不一致）
    if (g_parse.acceptLine) return true;

    if (current_.type != NscrTokEOF) {
        // 原 statement : exec_statement error
        //   文は完成しているが後ろに余分なトークンがある場合、原実装は
        //   エラー回復で列を進めて文を実行する。
        logSyntaxError(currentLine_,
                       ty::str("解釈できないトークンです: ", tokenName(current_.type)));
        engine_.incRunColumn();
        if (g_parse.hasArgs) engine_.eval(g_parse.args);
        g_parse.hasArgs = false;
        // 行末まで読み捨てる（行末で resetRunColumn が走る）
        while (current_.type != NscrTokEOF && current_.type != NscrTokCR_LF) {
            current_ = lexer_.nextToken();
        }
        return true;
    }

    // 原 statement : exec_statement { if($1) eval:$1 }
    if (g_parse.hasArgs) engine_.eval(g_parse.args);
    return true;
}

// =============================================================================
// 原 exec_statement 規則
//   exec_statement : cmd_statement
//                  | selcmd_statement            （YYACCEPT）
//                  | if_statement cmd_statement
//                  | if_statement
//                  | print_statement
// =============================================================================
bool NscrParser::parseExecStatement() {
    switch (current_.type) {
        case NscrTokCMD_IF: {
            // 原 if_statement（条件不一致なら内部で resetRunColumn + YYACCEPT）
            if (!parseIfStatement()) return false;
            if (g_parse.acceptLine) return true;
            if (current_.type == NscrTokEOF) return true;  // 原 if_statement のみ
            return parseCommandStatement();                // 原 if_statement cmd_statement
        }
        case NscrTokSEL_CMD: {
            // 原 selcmd_statement : SEL_CMD pre_blank argments CR_LF
            const std::string command = current_.text;
            current_ = lexer_.nextToken();
            // 原 pre_blank（先頭の空行を読み飛ばす）
            while (current_.type == NscrTokCR_LF) {
                current_ = lexer_.nextToken();
            }
            Argments args = parseArgments();
            if (g_parse.fatalError) return false;
            if (current_.type != NscrTokCR_LF) {
                error("選択肢コマンドの終端（改行）がありません");
                return false;
            }
            // 原 TYParserReadLine++（規則 selcmd_statement のアクション）
            lexer_.incrementLine();
            args.insertObject(commandValue(TYAliasArgment::argmentWithString(command)), 0);

            // 原 TYParserFixPredictLine(): 先読みした行数と実際に使った行数の差を
            // runLine に反映する。
            const int predictedLine = static_cast<int>(nscrLexerPredictedLine(lexer_));
            const int readLine = static_cast<int>(lexer_.readLine());
            if (predictedLine != readLine) engine_.moveRunLine(predictedLine - readLine);

            engine_.eval(args);
            g_parse.acceptLine = true;
            return true;
        }
        case NscrTokCOMMAND:
        case NscrTokALNUM:
            return parseCommandStatement();
        case NscrTokPRINT:
        case NscrTokDollar:
        case NscrTokPercent: {
            // 原 print_statement
            const std::string text = parsePrintStatement();
            if (g_parse.fatalError) return false;
            // 原 [NSMutableArray arrayWithObjects:CFSTR("_print"), $1, nil]
            Argments args;
            args.addObject(Value(std::string("_print")));
            args.addObject(Value(text));
            g_parse.args = args;
            g_parse.hasArgs = true;
            return true;
        }
        default:
            break;
    }
    error(ty::str("文の先頭に置けないトークンです: ", tokenName(current_.type)));
    return false;
}

// =============================================================================
// 原 cmd_statement 規則 / cmd 規則
//   cmd_statement : cmd argments          { [ $2 insertObject:$1 atIndex:0 ] }
//                 | cmd                   { arrayIfNotArray($1) }
//                 | cmd for_argments      （YYACCEPT）
//   cmd           : COMMAND | ALNUM_
// =============================================================================
bool NscrParser::parseCommandStatement() {
    if (current_.type != NscrTokCOMMAND && current_.type != NscrTokALNUM) {
        error(ty::str("コマンドが期待されますが ", tokenName(current_.type), " でした"));
        return false;
    }
    const std::string word = current_.text;
    current_ = lexer_.nextToken();

    // 原規則 cmd for_argments。for 以外のコマンドでは for 形式は文法エラーなので、
    // コマンド名で振り分ける（for 単独は原実装では cmd 単独として評価される）。
    if (word == "for" && current_.type != NscrTokEOF) {
        return parseForArgments();
    }

    ArgmentPtr command = TYAliasArgment::argmentWithString(lowercase(word));

    // 原 cmd_statement : cmd（引数なし）
    if (current_.type == NscrTokEOF) {
        g_parse.args = arrayIfNotArray(command);
        g_parse.hasArgs = true;
        return true;
    }

    // 原 cmd_statement : cmd argments
    Argments args = parseArgments();
    if (g_parse.fatalError) return false;
    if (args.count() == 0) {
        error(ty::str("コマンド '", word, "' の引数がありません"));
        return false;
    }
    args.insertObject(commandValue(command), 0);
    g_parse.args = args;
    g_parse.hasArgs = true;
    return true;
}

// =============================================================================
// 原 if_statement / cond_statements / cond_state 規則
//   if_statement    : CMD_IF cond_statements
//                     { if($1 != $2) { resetRunColumn; YYACCEPT; } }
//   cond_statements : cond_state
//                   | cond_statements OP_AND cond_state
//                     { if($1 != $3) { resetRunColumn; YYACCEPT; } else $$ = $1; }
//   cond_state      : arg OP_CMP arg   { TYCompareArgment($1,$3,$2) }
//                   | FUNC_FCHK arg    { judgefchk }
//                   | FUNC_LCHK arg    { judgelchk }
//
// 戻り値は「条件が成立して続く cmd_statement を解析すべきか」。
// 条件不一致のときは acceptLine を立てて true を返す（原 YYACCEPT）。
// =============================================================================
bool NscrParser::parseIfStatement() {
    const bool ifTrue = current_.boolValue;  // 'if' = true / 'notif' = false
    current_ = lexer_.nextToken();

    // 原 cond_state
    auto parseCondState = [this](bool& result) -> bool {
        if (current_.type == NscrTokFUNC_FCHK || current_.type == NscrTokFUNC_LCHK) {
            const bool isFchk = (current_.type == NscrTokFUNC_FCHK);
            current_ = lexer_.nextToken();
            ArgmentPtr argment = parseArg();
            if (!argment) return false;
            const std::string text = resolveStringValue(argment, currentLine_);
            result = isFchk ? engine_.judgefchk(text) : engine_.judgelchk(text);
            return true;
        }
        // 原 cond_state : arg OP_CMP arg
        ArgmentPtr left = parseArg();
        if (!left) return false;
        if (current_.type != NscrTokOP_CMP) {
            error(ty::str("条件に比較演算子がありません（", tokenName(current_.type), "）"));
            return false;
        }
        const TYOpType op = current_.op;
        current_ = lexer_.nextToken();
        ArgmentPtr right = parseArg();
        if (!right) return false;
        try {
            result = TYCompareArgment(*left, *right, op);
        } catch (const std::exception& exception) {
            error(ty::str("条件を評価できません: ", exception.what()));
            return false;
        } catch (...) {
            error("条件を評価できません");
            return false;
        }
        return true;
    };

    bool condition = false;
    if (!parseCondState(condition)) return false;

    // 原 cond_statements : cond_statements OP_AND cond_state
    while (current_.type == NscrTokOP_AND) {
        current_ = lexer_.nextToken();
        bool next = false;
        if (!parseCondState(next)) return false;
        if (next != condition) {
            // 真偽が食い違ったら行の解析を打ち切る
            engine_.resetRunColumn();
            g_parse.acceptLine = true;
            return true;
        }
        // 一致していれば最初の値を保持する（原 $$ = $1）
    }

    // 原 if_statement : CMD_IF cond_statements { if($1 != $2) { resetRunColumn; YYACCEPT; } }
    if (ifTrue != condition) {
        engine_.resetRunColumn();
        g_parse.acceptLine = true;
        return true;
    }
    return true;
}

// =============================================================================
// 原 for_argments 規則
//   for_argments : '%' number OP_CMP expression ALNUM_ expression
//                | '%' number OP_CMP expression ALNUM_ expression ALNUM_ expression
// =============================================================================
bool NscrParser::parseForArgments() {
    if (current_.type != NscrTokPercent) {
        error(ty::str("for 文には '%' が必要です（", tokenName(current_.type), "）"));
        return false;
    }
    current_ = lexer_.nextToken();
    ArgmentPtr bindNumber = parseNumber();
    if (!bindNumber) return false;
    ArgmentPtr bindVar =
        TYIntVarArgment::argmentWithVarID(resolveNumberValue(bindNumber, currentLine_));

    if (current_.type != NscrTokOP_CMP) {
        error(ty::str("for 文に比較演算子がありません（", tokenName(current_.type), "）"));
        return false;
    }
    const TYOpType op = current_.op;
    current_ = lexer_.nextToken();

    // 開始値
    ArgmentPtr start = parseExpression();
    if (!start) return false;

    // to 句
    if (current_.type != NscrTokALNUM) {
        error(ty::str("for 文に 'to' がありません（", tokenName(current_.type), "）"));
        return false;
    }
    ArgmentPtr toToken = TYAliasArgment::argmentWithString(lowercase(current_.text));
    current_ = lexer_.nextToken();

    // 脱出条件の値
    ArgmentPtr end = parseExpression();
    if (!end) return false;

    // step 句（省略可能）
    ArgmentPtr stepToken;
    ArgmentPtr step;
    if (current_.type == NscrTokALNUM) {
        stepToken = TYAliasArgment::argmentWithString(lowercase(current_.text));
        current_ = lexer_.nextToken();
        step = parseExpression();
        if (!step) return false;
    }

    // 原 arrayOfForCmd()。nil（空配列）が返ったら文法エラー。
    Argments loop = arrayOfForCmd(bindVar, op, start, toToken, end, stepToken, step);
    if (loop.count() < 4) {
        error("for 文の書式が不正です（'%変数=初期値 to 終了値 [step 増分]'）");
        return false;
    }
    ArgmentPtr loopVar = argmentAt(loop, 0);
    ArgmentPtr initValue = argmentAt(loop, 1);
    ArgmentPtr limitValue = argmentAt(loop, 2);
    ArgmentPtr stepValue = argmentAt(loop, 3);
    if (!loopVar || !initValue || !limitValue || !stepValue) {
        error("for 文の引数を組み立てられません");
        return false;
    }

    // 原 registLoopTargetID:initValue:limitValue:step: を呼んで行の解析を終える
    Value varID = Value(0);
    try {
        varID = loopVar->varID();
    } catch (const std::exception& exception) {
        error(ty::str("for 文の変数番号を取得できません: ", exception.what()));
        return false;
    } catch (...) {
        error("for 文の変数番号を取得できません");
        return false;
    }
    engine_.registLoopTargetID(varID, resolveNumberValue(initValue, currentLine_),
                               resolveNumberValue(limitValue, currentLine_),
                               resolveNumberValue(stepValue, currentLine_));
    g_parse.acceptLine = true;
    return true;
}

// =============================================================================
// 原 argments 規則
//   argments : arg
//            | argments ',' arg
//            | argments ',' CR_LF arg   （複数行引数。TYParserReadLine++）
// =============================================================================
Argments NscrParser::parseArgments() {
    Argments args;
    ArgmentPtr first = parseArg();
    if (!first) return Argments();
    // 原 argments : arg { arrayIfNotArray($1) } 相当（引数は配列ではないので 1 要素）
    addArgment(args, first);

    while (current_.type == NscrTokComma) {
        current_ = lexer_.nextToken();
        if (current_.type == NscrTokCR_LF) {
            // 原 TYParserReadLine++
            lexer_.incrementLine();
            current_ = lexer_.nextToken();
        }
        ArgmentPtr argment = parseArg();
        if (!argment) return Argments();
        // 原 argments : argments ',' arg { arrayWithAddObject($1,$3) }
        args = arrayWithAddObject(args, argment);
    }
    return args;
}

// =============================================================================
// 原 arg 規則
//   arg : expression | string
//
// bison では ALNUM_ は number より string に還元される（規則の登場順）ので、
// 文字列で始まる場合は string として読む。
// =============================================================================
ArgmentPtr NscrParser::parseArg() {
    if (current_.type == NscrTokDollar || current_.type == NscrTokCONST_STR ||
        current_.type == NscrTokALNUM) {
        return parseString();
    }
    return parseExpression();
}

// =============================================================================
// 原 string 規則
//   string : '$' number                       { TYStringVarArgment }
//          | CONST_STR
//          | '(' string ')' string string      { TYFchkStringArgment }
//          | ALNUM_
// =============================================================================
ArgmentPtr NscrParser::parseString() {
    NscrDepthGuard depth;
    if (!depth.ok()) {
        error("文字列の入れ子が深すぎます");
        return nullptr;
    }
    switch (current_.type) {
        case NscrTokDollar: {
            current_ = lexer_.nextToken();
            ArgmentPtr number = parseNumber();
            if (!number) return nullptr;
            return TYStringVarArgment::argmentWithVarID(resolveNumberValue(number, currentLine_));
        }
        case NscrTokCONST_STR: {
            ArgmentPtr argment = TYConstStringArgment::argmentWithString(current_.text);
            current_ = lexer_.nextToken();
            return argment;
        }
        case NscrTokALNUM: {
            // 原実装の argmentWithCString: は小文字化していた
            ArgmentPtr argment = TYAliasArgment::argmentWithString(lowercase(current_.text));
            current_ = lexer_.nextToken();
            return argment;
        }
        case NscrTokLParen: {
            // 原 string : '(' string ')' string string
            current_ = lexer_.nextToken();
            ArgmentPtr fileName = parseString();
            if (!fileName) return nullptr;
            if (current_.type != NscrTokRParen) {
                error(ty::str("')' がありません（", tokenName(current_.type), "）"));
                return nullptr;
            }
            current_ = lexer_.nextToken();
            ArgmentPtr trueValue = parseString();
            if (!trueValue) return nullptr;
            ArgmentPtr falseValue = parseString();
            if (!falseValue) return nullptr;
            return TYFchkStringArgment::argmentWithFileName(fileName, trueValue, falseValue);
        }
        default:
            break;
    }
    error(ty::str("文字列引数が期待されますが ", tokenName(current_.type), " でした"));
    return nullptr;
}

// =============================================================================
// 原 expression 規則（%left '-' '+' / %left '*' '/' MOD / %nonassoc UMINUS）
//   expression : expression '+' expression
//              | expression '-' expression
//              | expression '*' expression
//              | expression '/' expression
//              | expression MOD expression
//              | '-' expression %prec UMINUS
//              | '(' expression ')'
//              | number
//
// 演算は原実装と同じく解析時に int で評価する（変数は intNumber() で解決）。
// =============================================================================
ArgmentPtr NscrParser::parseExpression() {
    NscrDepthGuard depth;
    if (!depth.ok()) {
        error("式の入れ子が深すぎます");
        return nullptr;
    }

    // 二項演算子の評価（あふれ・0 除算で落ちないようにする）
    auto combine = [this](NscrTokenType op, const ArgmentPtr& left,
                          const ArgmentPtr& right) -> ArgmentPtr {
        const int leftValue = resolveIntValue(left, currentLine_);
        const int rightValue = resolveIntValue(right, currentLine_);
        long long value = 0;
        switch (op) {
            case NscrTokPlus:
                value = static_cast<long long>(leftValue) + rightValue;
                break;
            case NscrTokMinus:
                value = static_cast<long long>(leftValue) - rightValue;
                break;
            case NscrTokStar:
                value = static_cast<long long>(leftValue) * rightValue;
                break;
            case NscrTokSlash:
                if (rightValue == 0) {
                    logSyntaxError(currentLine_, "0 による除算がありました（結果は 0 にします）");
                    value = 0;
                } else {
                    value = static_cast<long long>(leftValue) / rightValue;
                }
                break;
            case NscrTokMOD:
                if (rightValue == 0) {
                    logSyntaxError(currentLine_, "0 による剰余算がありました（結果は 0 にします）");
                    value = 0;
                } else {
                    value = static_cast<long long>(leftValue) % rightValue;
                }
                break;
            default:
                value = 0;
                break;
        }
        if (value > INT_MAX) value = INT_MAX;
        if (value < INT_MIN) value = INT_MIN;
        return TYDigitArgment::argmentWithInt(static_cast<int>(value));
    };

    // 単項（オペランド）。'-' の再帰と括弧をここで処理する。
    std::function<ArgmentPtr()> operand;
    operand = [this, &operand]() -> ArgmentPtr {
        switch (current_.type) {
            case NscrTokMinus: {
                // 原 '-' expression %prec UMINUS
                current_ = lexer_.nextToken();
                ArgmentPtr inner = operand();
                if (!inner) return nullptr;
                long long value = -static_cast<long long>(resolveIntValue(inner, currentLine_));
                if (value > INT_MAX) value = INT_MAX;
                if (value < INT_MIN) value = INT_MIN;
                return TYDigitArgment::argmentWithInt(static_cast<int>(value));
            }
            case NscrTokLParen: {
                // 原 '(' expression ')' と string : '(' string ')' string string の
                // 両方がここに来る。括弧内を読み、')' の後ろに文字列が続く場合だけ
                // fchk 用の文字列引数とみなす。
                current_ = lexer_.nextToken();
                ArgmentPtr inner;
                if (current_.type == NscrTokCONST_STR || current_.type == NscrTokDollar) {
                    inner = parseString();
                } else if (current_.type == NscrTokALNUM) {
                    // ALNUM_ は文字列にも数値にもなり得る。文字列として読んでおき、
                    // ')' の後ろに文字列が続かなければ数値式として扱う。
                    inner = TYAliasArgment::argmentWithString(lowercase(current_.text));
                    current_ = lexer_.nextToken();
                } else {
                    inner = parseExpression();
                }
                if (!inner) return nullptr;
                if (current_.type != NscrTokRParen) {
                    error(ty::str("')' がありません（", tokenName(current_.type), "）"));
                    return nullptr;
                }
                current_ = lexer_.nextToken();
                if (isStringStartToken(current_)) {
                    // 原 string : '(' string ')' string string
                    if (!isStringArgment(inner)) {
                        error("fchk 文字列のファイル名が文字列ではありません");
                        return nullptr;
                    }
                    ArgmentPtr trueValue = parseString();
                    if (!trueValue) return nullptr;
                    ArgmentPtr falseValue = parseString();
                    if (!falseValue) return nullptr;
                    return TYFchkStringArgment::argmentWithFileName(inner, trueValue, falseValue);
                }
                return inner;
            }
            default:
                break;
        }
        return parseNumber();
    };

    // 優先度つきの式解析（左結合）。
    //   '+' '-'          … 優先度 1
    //   '*' '/' MOD      … 優先度 2
    //   単項 '-'         … 優先度 3（UMINUS）
    std::function<ArgmentPtr(int)> climb = [&](int minPrecedence) -> ArgmentPtr {
        ArgmentPtr left = operand();
        if (!left) return nullptr;
        for (;;) {
            int precedence = 0;
            switch (current_.type) {
                case NscrTokPlus:
                case NscrTokMinus:
                    precedence = 1;
                    break;
                case NscrTokStar:
                case NscrTokSlash:
                case NscrTokMOD:
                    precedence = 2;
                    break;
                default:
                    precedence = 0;
                    break;
            }
            if (precedence == 0 || precedence < minPrecedence) break;
            const NscrTokenType op = current_.type;
            current_ = lexer_.nextToken();
            ArgmentPtr right = climb(precedence + 1);  // 左結合
            if (!right) return nullptr;
            left = combine(op, left, right);
            if (!left) return nullptr;
        }
        return left;
    };

    return climb(0);
}

// =============================================================================
// 原 number 規則
//   number : DIGIT
//          | ALNUM_                  { [ $1 intNumber ] }
//          | '%' number             { TYIntVarArgment }
//          | '?' number array_index { TYArrayVarArgment }
// =============================================================================
ArgmentPtr NscrParser::parseNumber() {
    NscrDepthGuard depth;
    if (!depth.ok()) {
        error("数値の入れ子が深すぎます");
        return nullptr;
    }
    switch (current_.type) {
        case NscrTokDIGIT: {
            const int value = current_.intValue;
            current_ = lexer_.nextToken();
            return TYDigitArgment::argmentWithInt(value);
        }
        case NscrTokALNUM: {
            ArgmentPtr alias = TYAliasArgment::argmentWithString(lowercase(current_.text));
            current_ = lexer_.nextToken();
            return TYDigitArgment::argmentWithInt(resolveIntValue(alias, currentLine_));
        }
        case NscrTokPercent: {
            current_ = lexer_.nextToken();
            ArgmentPtr number = parseNumber();
            if (!number) return nullptr;
            return TYIntVarArgment::argmentWithVarID(resolveNumberValue(number, currentLine_));
        }
        case NscrTokQuestion: {
            current_ = lexer_.nextToken();
            ArgmentPtr number = parseNumber();
            if (!number) return nullptr;
            const std::vector<Value> indexes = parseArrayIndex();
            if (g_parse.fatalError) return nullptr;
            Array arrayIndex;
            for (const Value& index : indexes) arrayIndex.addObject(index);
            return TYArrayVarArgment::argmentWithVarID(resolveNumberValue(number, currentLine_),
                                                       arrayIndex);
        }
        default:
            break;
    }
    error(ty::str("数値が期待されますが ", tokenName(current_.type), " でした"));
    return nullptr;
}

// =============================================================================
// 原 array_index 規則
//   array_index : '[' expression ']'
//               | array_index array_index   （配列を連結＝平坦化）
//
// 平坦化した添字の並びを返す。
// =============================================================================
std::vector<Value> NscrParser::parseArrayIndex() {
    std::vector<Value> indexes;
    while (current_.type == NscrTokLBracket) {
        current_ = lexer_.nextToken();
        ArgmentPtr expression = parseExpression();
        if (!expression) return std::vector<Value>();
        if (current_.type != NscrTokRBracket) {
            error(ty::str("']' がありません（", tokenName(current_.type), "）"));
            return std::vector<Value>();
        }
        current_ = lexer_.nextToken();
        indexes.push_back(Value(resolveIntValue(expression, currentLine_)));
    }
    if (indexes.empty()) {
        error(ty::str("配列の添字がありません（", tokenName(current_.type), "）"));
    }
    return indexes;
}

// =============================================================================
// 原 print_statement / print_chunk 規則
//   print_statement : print_chunk+
//   print_chunk     : PRINT
//                   | '$' number  { [[TYStringVarArgment ...] stringObj] }
//                   | '%' number  { [[TYIntVarArgment ...] intNumber].stringValue }
//                   | ALNUM_
// =============================================================================
std::string NscrParser::parsePrintStatement() {
    std::string text;
    bool any = false;
    for (;;) {
        switch (current_.type) {
            case NscrTokPRINT:
                text += current_.text;
                any = true;
                current_ = lexer_.nextToken();
                break;
            case NscrTokDollar: {
                current_ = lexer_.nextToken();
                ArgmentPtr number = parseNumber();
                if (!number) return std::string();
                ArgmentPtr stringVar =
                    TYStringVarArgment::argmentWithVarID(resolveNumberValue(number, currentLine_));
                text += resolveStringValue(stringVar, currentLine_);
                any = true;
                break;
            }
            case NscrTokPercent: {
                current_ = lexer_.nextToken();
                ArgmentPtr number = parseNumber();
                if (!number) return std::string();
                ArgmentPtr intVar =
                    TYIntVarArgment::argmentWithVarID(resolveNumberValue(number, currentLine_));
                text += ty::str(resolveIntValue(intVar, currentLine_));
                any = true;
                break;
            }
            case NscrTokALNUM:
                // 原実装の ALNUM_ は小文字化される
                text += lowercase(current_.text);
                any = true;
                current_ = lexer_.nextToken();
                break;
            default:
                if (!any) error("表示文がありません");
                return text;
        }
    }
}

// =============================================================================
// 原 static 関数 arrayIfNotArray()
//   id が配列でなければ 1 要素の配列にする。
//   移植後の引数は常に TYArgment（配列ではない）ので、必ず 1 要素になる。
// =============================================================================
Argments NscrParser::arrayIfNotArray(ArgmentPtr receiver) {
    Argments result;
    if (!receiver) {
        ty::log("NscrParser: 引数がありません（配列化できません）", LogLevel::Warning);
        return result;
    }
    // 原実装は「配列でなければ 1 要素の配列にする」。ここに来るのは cmd の
    // コマンド名だけなので、原実装の NSString と同じく文字列として格納する。
    result.addObject(commandValue(receiver));
    return result;
}

// =============================================================================
// 原 static 関数 arrayWithAddObject()
//   receiver が配列でなければ配列にし、aObject が配列なら平坦化して追加する。
//   移植後の aObject は常に TYArgment なので平坦化は起こらない
//   （array_index の平坦化は parseArrayIndex() 側で行う）。
// =============================================================================
Argments NscrParser::arrayWithAddObject(Argments receiver, ArgmentPtr object) {
    if (object) addArgment(receiver, object);
    return receiver;
}

// =============================================================================
// 原 static 関数 arrayOfForCmd()
//   op が '=' 以外、to 句が "to" 以外、step 句が "step" 以外なら nil（空配列）。
//   step の省略時は 1。
// =============================================================================
Argments NscrParser::arrayOfForCmd(ArgmentPtr bindVar, TYOpType op, ArgmentPtr start,
                                   ArgmentPtr toToken, ArgmentPtr end, ArgmentPtr stepToken,
                                   ArgmentPtr step) {
    Argments result;
    if (op != TYEqualOpType) return result;
    if (aliasText(toToken) != "to") return result;
    if (stepToken && aliasText(stepToken) != "step") return result;

    ArgmentPtr stepValue = step ? step : TYDigitArgment::argmentWithInt(1);
    addArgment(result, bindVar);
    addArgment(result, start);
    addArgment(result, end);
    addArgment(result, stepValue);
    return result;
}

}  // namespace ty
