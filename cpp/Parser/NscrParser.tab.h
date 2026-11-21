// =============================================================================
//  ty/NscrParser.tab.h
//  移植元：source/Parser/NScrParser.tab.h（bison 生成ヘッダ）および
//          source/Parser/NScrParser.y（文法）
//
//  原実装は flex（NscrParser.l → NscrParser.m）＋ bison（NScrParser.y →
//  NScrParser.tab.m）で構成されていた。移植後は外部ツールに依存しないよう
//  手書きの字句解析器（NscrLexer）＋再帰下降パーサ（NScrParser）に置き換える。
//  文法・評価順序・エラー時の挙動は原実装に合わせる。
//
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_NSCRPARSER_TAB_H
#define TY_NSCRPARSER_TAB_H

#include <string>
#include <vector>

#include "Foundation.h"
#include "TYArgment.h"  // TYOpType / Argments / ArgmentPtr

namespace ty {

class TYScriptEngine;

// 原 bison のトークン（%token 宣言）に対応する字句種別。
enum NscrTokenType {
    NscrTokEOF = 0,
    NscrTokMOD,
    NscrTokALNUM,       // <obj> ALNUM_   識別子・エイリアス
    NscrTokBLANK_LINE,  // BLANK_LINE
    NscrTokCOMMAND,     // <obj> COMMAND
    NscrTokCONST_STR,   // <obj> CONST_STR  "..." 文字列
    NscrTokCMD_IF,      // <b> CMD_IF
    NscrTokOP_CMP,      // <op> OP_CMP
    NscrTokOP_AND,      // OP_AND
    NscrTokFUNC_FCHK,   // FUNC_FCHK
    NscrTokFUNC_LCHK,   // FUNC_LCHK
    NscrTokPRINT,       // <obj> PRINT（表示文字列の塊）
    NscrTokSEL_CMD,     // <obj> SEL_CMD（選択肢コマンド）
    NscrTokCR_LF,       // CR_LF
    NscrTokDIGIT,       // 数値
    // 1 文字記号
    NscrTokComma,
    NscrTokPlus,
    NscrTokMinus,
    NscrTokStar,
    NscrTokSlash,
    NscrTokLParen,
    NscrTokRParen,
    NscrTokLBracket,
    NscrTokRBracket,
    NscrTokPercent,
    NscrTokQuestion,
    NscrTokDollar,
    NscrTokAmpersand,
};

// 1 トークン
struct NscrToken {
    NscrTokenType type = NscrTokEOF;
    std::string text;         // ALNUM_ / COMMAND / CONST_STR / PRINT / SEL_CMD の本文
    int intValue = 0;         // DIGIT
    TYOpType op = TYEqualOpType;  // OP_CMP
    bool boolValue = false;   // CMD_IF
    unsigned line = 0;        // 元の行番号（デバッグ用）
    unsigned column = 0;      // 元の列番号
};

// 字句解析器（原 flex の NscrParser.l 相当）。行単位でトークンを返す。
class NscrLexer {
public:
    NscrLexer(std::string source, size_t startOffset);
    explicit NscrLexer(const std::string& source);

    // 次のトークンを取り出す。末尾で NscrTokEOF。
    NscrToken nextToken();

    size_t offset() const { return offset_; }
    void setOffset(size_t offset) { offset_ = offset; }
    unsigned line() const { return line_; }
    unsigned column() const { return column_; }

    // 原 TYParserReadLine++ / TYParserFixPredictLine() 相当
    void incrementLine() { ++line_; }
    unsigned readLine() const { return line_; }

private:
    NscrToken makeToken(NscrTokenType type) const;
    void skipSpaces();
    bool consumeLineBreak();
    NscrToken lexString();
    NscrToken lexNumber();
    NscrToken lexIdentifier();
    NscrToken lexPrintChunk();
    NscrToken lexSymbol();

    std::string source_;
    size_t offset_ = 0;
    unsigned line_ = 0;
    unsigned column_ = 0;
    std::vector<NscrToken> pending_;  // 先読みバッファ
    bool hasPending_ = false;
};

// 再帰下降パーサ（原 bison の NScrParser.y 相当）。
// 生成規則の評価は原実装と同じく TYScriptEngine を直接呼び出す。
class NscrParser {
public:
    explicit NscrParser(TYScriptEngine& engine);
    ~NscrParser() = default;

    // 原 TYParserSetCString(const char*) 相当。
    // 解析対象の 1 行分のテキストを設定する（startOffset は原 runColumn のスライド位置）。
    void setSource(std::string line, size_t startOffset = 0);

    // setSource() で与えられた 1 行を解析する（原 yyparse 1 回に相当）。
    // エラー時は false を返し、例外は投げない。
    bool parse();

    // 行番号から始めたい場合の便宜メソッド（解析自体は 1 行分）。
    bool parseFromLine(int line);

    // 現在の解析位置（行）
    int currentLine() const { return static_cast<int>(currentLine_); }

    // 原 yyerror 相当
    void error(const std::string& message);

private:
    // 文法規則（NScrParser.y の各ノードに対応）
    bool parseStatement();
    bool parseExecStatement();
    bool parseCommandStatement();
    bool parseIfStatement();
    std::string parsePrintStatement();
    bool parseForArgments();
    Argments parseArgments();
    ArgmentPtr parseArg();
    ArgmentPtr parseExpression();
    ArgmentPtr parseNumber();
    ArgmentPtr parseString();
    std::vector<Value> parseArrayIndex();

    // 原ラッパ関数（NScrParser.y の静的関数）
    static Argments arrayIfNotArray(ArgmentPtr receiver);
    static Argments arrayWithAddObject(Argments receiver, ArgmentPtr object);
    static Argments arrayOfForCmd(ArgmentPtr bindVar, TYOpType op, ArgmentPtr start,
                                 ArgmentPtr toToken, ArgmentPtr end, ArgmentPtr stepToken,
                                 ArgmentPtr step);

    TYScriptEngine& engine_;
    NscrLexer lexer_;
    NscrToken current_;
    unsigned currentLine_ = 0;
    std::string sourceLine_;   // setSource() で与えられた行テキスト
    size_t sourceOffset_ = 0;  // 開始バイト位置（原 runColumn のスライド相当）
    bool hasSource_ = false;   // setSource() が呼ばれたか
};

}  // namespace ty

#endif  // TY_NSCRPARSER_TAB_H
