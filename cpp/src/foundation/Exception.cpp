// =============================================================================
//  ty/foundation/Exception.cpp
//  原ファイル：source/TYScriptEngine.m 等で使われている例外名定数の実体。
//
//  原コードでは [NSException raise:@"TYNScriptSyntaxErrorException" format:...] の
//  ように例外名を文字列リテラルで直接書いていた。移植後はヘッダで宣言した
//  extern 定数を参照し、綴り間違いをコンパイル時に検出できるようにする。
// =============================================================================
#include "foundation/Exception.h"

namespace ty {

// スクリプト実行時のエラー（原 TYNScriptRunTimeErrorException）
const char* const TYNScriptRunTimeErrorException = "TYNScriptRunTimeErrorException";

// スクリプト構文エラー（原 TYNScriptSyntaxErrorException）
const char* const TYNScriptSyntaxErrorException = "TYNScriptSyntaxErrorException";

// 未実装命令（原の綴り "Impelement" をそのまま踏襲する）
const char* const TYNotImpelementException = "TYNotImpelementException";

// 描画コンテキスト不正（原 TYNSCRInvalidContextException）
const char* const TYNSCRInvalidContextException = "TYNSCRInvalidContextException";

// 範囲外アクセス（NSRangeException 相当）
const char* const TYNSRangeException = "TYNSRangeException";

// 引数不正（NSInvalidArgumentException 相当）
const char* const TYNSInvalidArgumentException = "TYNSInvalidArgumentException";

}  // namespace ty
