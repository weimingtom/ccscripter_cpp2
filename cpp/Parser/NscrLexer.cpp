// =============================================================================
//  ty/NscrLexer.cpp
//  移植元：source/Parser/NscrParser.l（flex 定義）
//          source/Parser/NscrParser.m（flex の生成物。開始条件の扱いを参照）
//
//  原実装は flex が生成した字句解析器だった。移植後は外部ツールに依存しない
//  よう、同じ規則・同じ優先順位（最長一致、同長は規則の登場順）を手書きで実装
//  する。規則の並びは NscrParser.l の順序をそのまま保っている。
//
//  文字コードについて：
//    原実装は Shift_JIS を前提にしており、`([\x80-\xFF].)+` で 2 バイト文字の
//    連続を表現していた。移植後のスクリプトは UTF-8 なので、同じ規則を
//    「UTF-8 マルチバイト列の連続」として読み替えている（変換は行わない）。
//
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
// NscrParser.tab.h は TYArgment.h を include していない（TYOpType / Argments /
// ArgmentPtr を使用しているのに宣言が無い）ため、必ず先に読み込む。
#include "TYArgment.h"
#include "NscrParser.tab.h"

#include <climits>
#include <string>
#include <utility>

#include "TYScriptEngine.h"
#include "foundation/Log.h"

namespace ty {

namespace {

// -----------------------------------------------------------------------------
// 開始条件（原 NscrParser.l の %s SEARCH_ARG / %s PRINTING）
// -----------------------------------------------------------------------------
enum NscrStartCondition {
    NscrInitialCondition = 0,   // INITIAL
    NscrSearchArgCondition = 1, // SEARCH_ARG: 引数部
    NscrPrintingCondition = 2,  // PRINTING: 表示文
};

// -----------------------------------------------------------------------------
// 原ファイル先頭にあったグローバル変数
//     BOOL TYParserSelCmdMode;   … 選択肢コマンドの複数行モード
//     int  TYParserPredictLine;  … 先読みした行数
// に対応する状態。
//
// NscrLexer には開始条件を保持するメンバが無く、ヘッダは変更できないため、
// 翻訳単位ローカルの状態として保持する（原実装でも flex のグローバル状態
// だったので意味は等価）。状態は字句解析器インスタンスごとに、
// コンストラクタで初期化する。
// -----------------------------------------------------------------------------
struct NscrLexerRuntime {
    const NscrLexer* owner = nullptr;
    int condition = NscrInitialCondition;
    bool selCmdMode = false;
    unsigned predictedLine = 0;
    // 原実装では YY_INPUT が行テキスト＋終端 NUL を返すため、バッファ末尾の
    // NUL が規則 16（行末）に一致してから yywrap が呼ばれる。その「NUL を
    // 1 回読んだ」状態を表す。
    bool endMarkerConsumed = false;
};

thread_local NscrLexerRuntime g_lexerRuntime;

// 字句解析器の内部状態を初期化する（原 TYParserSetCString の
// BEGIN INITIAL / TYParserSelCmdMode = NO / TYParserPredictLine = 0 に相当）。
void resetLexerRuntime(const NscrLexer* owner) {
    g_lexerRuntime.owner = owner;
    g_lexerRuntime.condition = NscrInitialCondition;
    g_lexerRuntime.selCmdMode = false;
    g_lexerRuntime.predictedLine = 0;
    g_lexerRuntime.endMarkerConsumed = false;
}

NscrLexerRuntime& lexerRuntime(const NscrLexer* owner) {
    if (g_lexerRuntime.owner != owner) resetLexerRuntime(owner);
    return g_lexerRuntime;
}

// -----------------------------------------------------------------------------
// 文字判定
// -----------------------------------------------------------------------------
inline bool isDigitByte(char c) { return c >= '0' && c <= '9'; }
inline bool isLowerByte(char c) { return c >= 'a' && c <= 'z'; }
inline bool isIdentStartByte(char c) { return isLowerByte(c) || c == '_'; }
inline bool isIdentByte(char c) { return isIdentStartByte(c) || isDigitByte(c); }
inline bool isHexLowerByte(char c) { return isDigitByte(c) || (c >= 'a' && c <= 'f'); }
inline bool isUtf8ContinuationByte(unsigned char c) { return (c & 0xC0) == 0x80; }

// 原実装 `([\x80-\xFF].)+` の UTF-8 版。
// pos から始まるマルチバイト列の連続長を返す。壊れたバイトは 1 バイトとして
// 取り込み、そこで連続を止める（原実装で奇数バイトが残る場合と同じ扱い）。
size_t utf8RunLength(const std::string& source, size_t pos) {
    size_t begin = pos;
    while (pos < source.size() && static_cast<unsigned char>(source[pos]) >= 0x80) {
        const unsigned char lead = static_cast<unsigned char>(source[pos]);
        size_t length = 1;
        if ((lead & 0xE0) == 0xC0) {
            length = 2;
        } else if ((lead & 0xF0) == 0xE0) {
            length = 3;
        } else if ((lead & 0xF8) == 0xF0) {
            length = 4;
        }
        bool complete = (length > 1) && (pos + length <= source.size());
        if (complete) {
            for (size_t i = 1; i < length; ++i) {
                if (!isUtf8ContinuationByte(static_cast<unsigned char>(source[pos + i]))) {
                    complete = false;
                    break;
                }
            }
        }
        if (complete) {
            pos += length;
        } else {
            pos += 1;  // 不正なバイト。取り込んで次へ
        }
    }
    return pos - begin;
}

// 原実装 `\#[0-9a-f]{6}` に一致するか（pos は '#' の位置）。
bool matchColorTag(const std::string& source, size_t pos) {
    if (pos + 7 > source.size()) return false;  // '#' + 6 桁
    for (size_t i = 1; i <= 6; ++i) {
        if (!isHexLowerByte(source[pos + i])) return false;
    }
    return true;
}

// 原実装 `![dsw][0-9]+ | !sd` の最長一致長を返す（0 = 不一致。pos は '!' の位置）。
size_t matchPrintTag(const std::string& source, size_t pos) {
    if (pos + 1 >= source.size()) return 0;
    const char c = source[pos + 1];
    size_t length = 0;
    // !sd
    if (c == 's' && pos + 2 < source.size() && source[pos + 2] == 'd') {
        length = 3;
    }
    // ![dsw][0-9]+
    if (c == 'd' || c == 's' || c == 'w') {
        size_t p = pos + 2;
        if (p < source.size() && isDigitByte(source[p])) {
            while (p < source.size() && isDigitByte(source[p])) ++p;
            const size_t candidate = p - pos;
            if (candidate > length) length = candidate;
        }
    }
    return length;
}

// 字句エラーで行を打ち切るときの後始末。
//
// 原実装では文法に無い文字は 1 文字トークンになり bison の構文エラーになるが、
// その場合 runColumn が戻らないまま runScript が同じ列を解析し続けて無限ループに
// なる入力がある（例: `:y"` のような閉じない文字列）。壊れた入力で停止しなく
// なるのを避けるため、字句エラーでは行末と同じ扱いで resetRunColumn を呼ぶ。
void abortLineOnLexerError() {
    if (TYScriptEngine* engine = TYScriptEngine::sharedEngine()) {
        engine->resetRunColumn();
    }
}

}  // namespace

// =============================================================================
// 構築
// =============================================================================

// 原 TYParserSetCString() 相当。1 行分のテキストと、その行内の開始位置を受け取る。
NscrLexer::NscrLexer(std::string source, size_t startOffset)
    : source_(std::move(source)),
      offset_(startOffset),
      line_(0),
      column_(0),
      hasPending_(false) {
    if (offset_ > source_.size()) offset_ = source_.size();
    resetLexerRuntime(this);
}

NscrLexer::NscrLexer(const std::string& source) : NscrLexer(std::string(source), 0) {}

// =============================================================================
// トークン生成
// =============================================================================
NscrToken NscrLexer::makeToken(NscrTokenType type) const {
    NscrToken token;
    token.type = type;
    token.line = line_;
    token.column = column_;
    return token;
}

// 原規則 15: [ \t]+ （読み飛ばす）
void NscrLexer::skipSpaces() {
    while (offset_ < source_.size() &&
           (source_[offset_] == ' ' || source_[offset_] == '\t')) {
        ++offset_;
    }
}

// 原規則 16: [:;\r\n\0]
//   ':' は列の区切り（次のコマンドへ進む）ので incRunColumn、
//   それ以外は行末なので resetRunColumn を呼ぶ。
//   戻り値は「行末（または列区切り）を消費したか」。
bool NscrLexer::consumeLineBreak() {
    if (offset_ >= source_.size()) return false;  // 終端は nextToken 側で処理する
    const char c = source_[offset_];
    TYScriptEngine* engine = TYScriptEngine::sharedEngine();
    if (c == ':') {
        if (engine) engine->incRunColumn();
        ++column_;  // 実行中の列番号（原 runColumn 相当）
        ++offset_;
        return true;
    }
    if (c == ';' || c == '\r' || c == '\n') {
        if (engine) engine->resetRunColumn();
        column_ = 0;
        if (c == ';') ++offset_;  // ';' 以降はコメント。改行は消費しない
        return true;
    }
    return false;
}

// =============================================================================
// 次のトークン
// =============================================================================
NscrToken NscrLexer::nextToken() {
    NscrLexerRuntime& runtime = lexerRuntime(this);

    // 先読みバッファ（原 flex の unput 相当。現在のパーサは使用しない）
    if (hasPending_ && !pending_.empty()) {
        NscrToken token = pending_.back();
        pending_.pop_back();
        hasPending_ = !pending_.empty();
        return token;
    }

    for (;;) {
        // ---- バッファ終端 ---------------------------------------------------
        // 原実装では YY_INPUT が「行テキスト＋NUL」を返すので、まず末尾の NUL が
        // 規則 16 に一致して行末トークンになる。バッファを読み切った後の次の
        // yylex 呼び出しで初めて yywrap（＝次行の読み込み）が走る。
        if (offset_ >= source_.size()) {
            if (!runtime.endMarkerConsumed) {
                runtime.endMarkerConsumed = true;
                if (TYScriptEngine* engine = TYScriptEngine::sharedEngine()) {
                    engine->resetRunColumn();
                }
                column_ = 0;
                return makeToken(runtime.selCmdMode ? NscrTokCR_LF : NscrTokEOF);
            }
            if (runtime.selCmdMode) {
                // 原 yywrap: 選択肢コマンドの複数行モードでは次行を読み込んで継続する
                TYScriptEngine* engine = TYScriptEngine::sharedEngine();
                bool fetched = false;
                if (engine) {
                    const int lineBefore = engine->runLine();
                    char* nextLineText = nullptr;
                    try {
                        nextLineText = engine->nextLine();
                    } catch (const std::exception&) {
                        nextLineText = nullptr;
                    } catch (...) {
                        nextLineText = nullptr;
                    }
                    // nextLine() が行を進めない実装の場合の無限ループを防ぐ
                    if (nextLineText && engine->runLine() != lineBefore) {
                        source_ = nextLineText;
                        offset_ = 0;
                        column_ = 0;
                        ++runtime.predictedLine;
                        runtime.endMarkerConsumed = false;
                        fetched = true;
                    }
                }
                if (fetched) continue;
                // 継続行が取得できない → 行末として扱う
            }
            return makeToken(runtime.selCmdMode ? NscrTokCR_LF : NscrTokEOF);
        }

        const unsigned char byte = static_cast<unsigned char>(source_[offset_]);

        // 原規則 15
        if (byte == ' ' || byte == '\t') {
            skipSpaces();
            continue;
        }
        // 原規則 1
        if (isDigitByte(static_cast<char>(byte))) return lexNumber();
        // 原規則 2
        if (byte == '"') return lexString();
        // 原規則 3 / 6 / 7 / 8 / 9 / 12
        if (isIdentStartByte(static_cast<char>(byte))) return lexIdentifier();
        // 原規則 18（<INITIAL,PRINTING> のマルチバイト列）
        if (byte >= 0x80) {
            if (runtime.condition != NscrSearchArgCondition) return lexPrintChunk();
            ty::log(ty::str("NscrLexer: 引数部にマルチバイト文字があります（行 ", line_ + 1, "）"),
                    LogLevel::Warning);
            offset_ += utf8RunLength(source_, offset_);
            abortLineOnLexerError();
            column_ = 0;
            return makeToken(NscrTokEOF);
        }
        // 原規則 4 / 10 / 11 / 13 / 14 / 16 / 17 / 19 / 20
        return lexSymbol();
    }
}

// =============================================================================
// 原規則 1: [0-9]+ → DIGIT
// =============================================================================
NscrToken NscrLexer::lexNumber() {
    const size_t begin = offset_;
    while (offset_ < source_.size() && isDigitByte(source_[offset_])) ++offset_;
    NscrToken token = makeToken(NscrTokDIGIT);
    token.text = source_.substr(begin, offset_ - begin);

    // 原実装は atoi()。桁あふれで未定義動作にならないようクランプする。
    long long value = 0;
    for (char c : token.text) {
        value = value * 10 + (c - '0');
        if (value > INT_MAX) {
            value = INT_MAX;
            break;
        }
    }
    token.intValue = static_cast<int>(value);
    return token;
}

// =============================================================================
// 原規則 2: \"[^"\0]*\x22 → CONST_STR
//   移植後はソースが UTF-8 なので、SJIS 変換は行わず中身をそのまま返す。
// =============================================================================
NscrToken NscrLexer::lexString() {
    if (offset_ >= source_.size() || source_[offset_] != '"') return makeToken(NscrTokEOF);
    ++offset_;  // 開きクォート
    const size_t begin = offset_;
    while (offset_ < source_.size() && source_[offset_] != '"') ++offset_;
    if (offset_ >= source_.size()) {
        // 閉じクォートが無い。原実装では 1 文字トークンになり構文エラーになる。
        ty::log(ty::str("NscrLexer: 文字列リテラルの終端がありません（行 ", line_ + 1, "）"),
                LogLevel::Warning);
        abortLineOnLexerError();
        column_ = 0;
        return makeToken(NscrTokEOF);
    }
    NscrToken token = makeToken(NscrTokCONST_STR);
    token.text = source_.substr(begin, offset_ - begin);
    ++offset_;  // 閉じクォート
    return token;
}

// =============================================================================
// 原規則 3/6/7/8/9/12: 識別子とキーワード
//
//   flex は最長一致なので、キーワード規則は「識別子全体が一致したとき」だけ
//   勝つ。同長のときは規則の登場順で決まるので、判定もその順序で行う。
//     fchk / lchk               … 全開始条件（規則 3。規則 8/12 より先）
//     if / notif                … INITIAL のみ（規則 6 → 8 より先）
//     select / selgosub / csel  … INITIAL のみ（規則 7 → 8 より先）
//     その他の識別子            … INITIAL なら COMMAND（規則 8）
//     mod                       … 規則 9（規則 8 より後、規則 12 より前）
//     ALNUM_                    … 規則 12
// =============================================================================
NscrToken NscrLexer::lexIdentifier() {
    NscrLexerRuntime& runtime = lexerRuntime(this);
    const size_t begin = offset_;
    ++offset_;  // 先頭は [a-z_]
    while (offset_ < source_.size() && isIdentByte(source_[offset_])) ++offset_;
    const std::string word = source_.substr(begin, offset_ - begin);

    // 原規則 3（開始条件なし）
    if (word == "fchk") return makeToken(NscrTokFUNC_FCHK);
    if (word == "lchk") return makeToken(NscrTokFUNC_LCHK);

    if (runtime.condition == NscrInitialCondition) {
        // 原規則 6
        if (word == "if" || word == "notif") {
            NscrToken token = makeToken(NscrTokCMD_IF);
            token.text = word;
            token.boolValue = (word[0] == 'i');
            runtime.condition = NscrSearchArgCondition;
            return token;
        }
        // 原規則 7
        if (word == "select" || word == "selgosub" || word == "csel") {
            NscrToken token = makeToken(NscrTokSEL_CMD);
            token.text = word;
            runtime.condition = NscrSearchArgCondition;
            runtime.selCmdMode = true;
            return token;
        }
        // 原規則 8
        NscrToken token = makeToken(NscrTokCOMMAND);
        token.text = word;
        runtime.condition = NscrSearchArgCondition;
        return token;
    }

    // 原規則 9（SEARCH_ARG / PRINTING では規則 8 が適用されないので mod が勝つ）
    if (word == "mod") return makeToken(NscrTokMOD);

    // 原規則 12
    NscrToken token = makeToken(NscrTokALNUM);
    token.text = word;
    return token;
}

// =============================================================================
// 原規則 17/18: 表示文の塊（<INITIAL,PRINTING>）
//   \#[0-9a-f]{6} | ![dsw][0-9]+ | !sd | [_@\\/] | ([^\x00-\x7F].)+
// =============================================================================
NscrToken NscrLexer::lexPrintChunk() {
    NscrLexerRuntime& runtime = lexerRuntime(this);
    if (offset_ >= source_.size()) return makeToken(NscrTokEOF);
    const size_t begin = offset_;
    const unsigned char byte = static_cast<unsigned char>(source_[offset_]);

    if (byte >= 0x80) {
        const size_t length = utf8RunLength(source_, offset_);
        if (length == 0) return makeToken(NscrTokEOF);
        offset_ += length;
    } else if (byte == '#') {
        if (!matchColorTag(source_, offset_)) {
            ty::log(ty::str("NscrLexer: 色指定 '#……' の書式が不正です（行 ", line_ + 1, "）"),
                    LogLevel::Warning);
            ++offset_;
            abortLineOnLexerError();
            column_ = 0;
            return makeToken(NscrTokEOF);
        }
        offset_ += 7;
    } else if (byte == '!') {
        const size_t length = matchPrintTag(source_, offset_);
        if (length == 0) {
            ty::log(ty::str("NscrLexer: 表示タグ '!……' の書式が不正です（行 ", line_ + 1, "）"),
                    LogLevel::Warning);
            ++offset_;
            abortLineOnLexerError();
            column_ = 0;
            return makeToken(NscrTokEOF);
        }
        offset_ += length;
    } else if (byte == '_' || byte == '@' || byte == '\\' || byte == '/') {
        ++offset_;
    } else {
        // 呼び出し側の判定漏れ（防御的）
        ++offset_;
        abortLineOnLexerError();
        column_ = 0;
        return makeToken(NscrTokEOF);
    }

    NscrToken token = makeToken(NscrTokPRINT);
    token.text = source_.substr(begin, offset_ - begin);
    runtime.condition = NscrPrintingCondition;
    return token;
}

// =============================================================================
// 原規則 4/10/11/13/14/16/17/19/20: 記号・ラベル・表示タグなど
// =============================================================================
NscrToken NscrLexer::lexSymbol() {
    NscrLexerRuntime& runtime = lexerRuntime(this);
    const unsigned char byte = static_cast<unsigned char>(source_[offset_]);
    const char c = static_cast<char>(byte);
    // INITIAL / PRINTING では表示文として扱える（SEARCH_ARG では扱えない）
    const bool printable = (runtime.condition != NscrSearchArgCondition);

    // 文法に無い文字。原実装では 1 文字トークンとして構文エラーになる。
    auto unknown = [this](char ch) -> NscrToken {
        ty::log(ty::str("NscrLexer: 解釈できない文字 '", ch, "' がありました"), LogLevel::Warning);
        ++offset_;
        abortLineOnLexerError();
        column_ = 0;
        return makeToken(NscrTokEOF);
    };

    // ---- 原規則 16: 行末（':' は列区切り） ----------------------------------
    if (consumeLineBreak()) {
        return makeToken(runtime.selCmdMode ? NscrTokCR_LF : NscrTokEOF);
    }

    // ---- 原規則 10: 比較演算子 ----------------------------------------------
    if (c == '=') {
        // ={1,2} → いずれも等号
        const size_t length = (offset_ + 1 < source_.size() && source_[offset_ + 1] == '=') ? 2 : 1;
        offset_ += length;
        NscrToken token = makeToken(NscrTokOP_CMP);
        token.op = TYEqualOpType;
        return token;
    }
    if (c == '<') {
        NscrToken token = makeToken(NscrTokOP_CMP);
        if (offset_ + 1 < source_.size() && source_[offset_ + 1] == '=') {
            token.op = TYLessOrEqualOpType;
            offset_ += 2;
        } else if (offset_ + 1 < source_.size() && source_[offset_ + 1] == '>') {
            token.op = TYNotEqualOpType;
            offset_ += 2;
        } else {
            token.op = TYLessThanOpType;
            offset_ += 1;
        }
        return token;
    }
    if (c == '>') {
        NscrToken token = makeToken(NscrTokOP_CMP);
        if (offset_ + 1 < source_.size() && source_[offset_ + 1] == '=') {
            token.op = TYGreatOrEqualOpType;
            offset_ += 2;
        } else {
            token.op = TYGreatThanOpTYpe;
            offset_ += 1;
        }
        return token;
    }
    if (c == '!') {
        // 規則 10（!= / <>）が規則 17 より先
        if (offset_ + 1 < source_.size() && source_[offset_ + 1] == '=') {
            offset_ += 2;
            NscrToken token = makeToken(NscrTokOP_CMP);
            token.op = TYNotEqualOpType;
            return token;
        }
        if (printable && matchPrintTag(source_, offset_) > 0) return lexPrintChunk();
        return unknown(c);
    }

    // ---- 原規則 11: &{1,2} → OP_AND ------------------------------------------
    if (c == '&') {
        const size_t length = (offset_ + 1 < source_.size() && source_[offset_ + 1] == '&') ? 2 : 1;
        offset_ += length;
        return makeToken(NscrTokOP_AND);
    }

    // ---- 原規則 4 / 13: '*' で始まるラベル・エイリアス ----------------------
    if (c == '*') {
        const size_t after = offset_ + 1;
        size_t length = 0;
        if (after < source_.size()) {
            if (isIdentStartByte(source_[after])) {
                size_t p = after + 1;
                while (p < source_.size() && isIdentByte(source_[p])) ++p;
                length = p - offset_;
            } else if (static_cast<unsigned char>(source_[after]) >= 0x80) {
                length = 1 + utf8RunLength(source_, after);
            }
        }
        if (length > 0 && runtime.condition == NscrInitialCondition) {
            // 原規則 4: ラベル。原実装は yytext（'*' を含む）をそのまま
            // addLabelLog: へ渡し、return 0 で行の解析を終える。
            const std::string label = source_.substr(offset_, length);
            offset_ += length;
            if (TYScriptEngine* engine = TYScriptEngine::sharedEngine()) {
                engine->addLabelLog(label);
            }
            return makeToken(NscrTokEOF);
        }
        if (length > 0) {
            // 原規則 13: '*' を含んだままエイリアス引数になる
            NscrToken token = makeToken(NscrTokALNUM);
            token.text = source_.substr(offset_, length);
            offset_ += length;
            return token;
        }
        // '*' 単独（乗算、または文法エラー）
        ++offset_;
        return makeToken(NscrTokStar);
    }

    // ---- 原規則 14 / 17: '#' 色指定 -----------------------------------------
    if (c == '#') {
        if (!matchColorTag(source_, offset_)) return unknown(c);
        if (printable) return lexPrintChunk();  // 規則 17（表示タグ）
        // 規則 14: 引数部の色指定はエイリアス引数
        NscrToken token = makeToken(NscrTokALNUM);
        token.text = source_.substr(offset_, 7);
        offset_ += 7;
        return token;
    }

    // ---- 原規則 19 / 20: '$' / '%' ------------------------------------------
    if (c == '$' || c == '%') {
        ++offset_;
        if (runtime.condition == NscrInitialCondition) {
            // 規則 19: 表示文の開始（変数の内容を表示する）
            runtime.condition = NscrPrintingCondition;
        }
        return makeToken(c == '$' ? NscrTokDollar : NscrTokPercent);
    }

    // ---- 原規則 17 の 1 文字表示タグ [_@\\/] --------------------------------
    if (c == '@' || c == '\\' || c == '/') {
        if (printable) return lexPrintChunk();
        if (c == '/') {
            ++offset_;
            return makeToken(NscrTokSlash);
        }
        return unknown(c);
    }

    // ---- 原規則 20: その他の 1 文字記号 -------------------------------------
    switch (c) {
        case ',':
            ++offset_;
            return makeToken(NscrTokComma);
        case '+':
            ++offset_;
            return makeToken(NscrTokPlus);
        case '-':
            ++offset_;
            return makeToken(NscrTokMinus);
        case '(':
            ++offset_;
            return makeToken(NscrTokLParen);
        case ')':
            ++offset_;
            return makeToken(NscrTokRParen);
        case '[':
            ++offset_;
            return makeToken(NscrTokLBracket);
        case ']':
            ++offset_;
            return makeToken(NscrTokRBracket);
        case '?':
            ++offset_;
            return makeToken(NscrTokQuestion);
        default:
            break;
    }

    // 文法に無い文字（'"' の閉じ忘れ、'~'、大文字など）
    return unknown(c);
}

// =============================================================================
// NScrParser.cpp から参照する内部状態
//
// NscrLexer に開始条件や先読み行数を保持するメンバが無く、ヘッダも変更でき
// ないため、翻訳単位をまたぐこの 1 関数だけを非公開の窓口として用意する。
// 戻り値は原 TYParserPredictLine（yywrap で先読みした行数）。
// =============================================================================
unsigned nscrLexerPredictedLine(const NscrLexer& lexer) {
    if (g_lexerRuntime.owner != &lexer) return 0;
    return g_lexerRuntime.predictedLine;
}

}  // namespace ty
