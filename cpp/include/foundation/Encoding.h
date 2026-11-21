// =============================================================================
//  ty/foundation/Encoding.h
//  Shift_JIS（CP932）と UTF-8 の相互変換、および TY-NSStringAddition の移植。
//
//  NScripter の nscript.dat / .sar / .nsa は Shift_JIS で書かれているため、
//  ファイル入出力の境界で本ヘッダの変換を使う。内部表現は常に UTF-8。
// =============================================================================
#ifndef TY_FOUNDATION_ENCODING_H
#define TY_FOUNDATION_ENCODING_H

#include <cstdint>
#include <string>
#include <vector>

#include "foundation/Data.h"
#include "foundation/Types.h"

namespace ty {

// -----------------------------------------------------------------------------
// Shift_JIS <-> UTF-8
// -----------------------------------------------------------------------------

// Shift_JIS(CP932) バイト列を UTF-8 へ変換する。不正バイトは U+FFFD に置換。
std::string sjisToUtf8(const std::string& sjis);
std::string sjisToUtf8(const uint8_t* bytes, size_t length);

// UTF-8 を Shift_JIS(CP932) へ変換する。表現できない文字は '?' に置換。
std::string utf8ToSjis(const std::string& utf8);

// 変換可否の判定（変換できない文字を含む場合 false）
bool canEncodeToSjis(const std::string& utf8);

// Shift_JIS の先行バイト判定（0x81-0x9F, 0xE0-0xFC）
bool isSjisLeadByte(uint8_t byte);

// Shift_JIS バイト列の「文字数」（全角 2 バイトを 1 文字と数える）
int sjisLength(const std::string& sjis);

// -----------------------------------------------------------------------------
// TY-NSStringAddition（NSString カテゴリ）の移植
// 原: +stringWithCSJISString: / -cSJISString / -getCSJISData / -sjisData /
//     -cSJISStringLength / -getCSJISString: / -substringSJISRange:
// -----------------------------------------------------------------------------
std::string stringWithCSJISString(const char* cString);
std::string stringWithCSJISString(const char* cString, unsigned int length);

// SJIS バイト列（NUL 終端なし）を返す
std::string cSJISString(const std::string& utf8);
// NUL 終端付き SJIS バッファ
Data getCSJISData(const std::string& utf8);
Data sjisData(const std::string& utf8);
unsigned int cSJISStringLength(const std::string& utf8);
// buffer は cSJISStringLength(utf8)+1 バイト以上必要
void getCSJISString(const std::string& utf8, char* buffer);

// SJIS のバイト範囲で切り出す（原 -substringSJISRange:）。
// 移植後は文字単位の範囲に読み替えて動作する。
std::string substringSJISRange(const std::string& utf8, Range range);

// 原 getBackSlashString()
std::string getBackSlashString();

// -----------------------------------------------------------------------------
// その他の文字コード（テキストスクリプト読み込み用）
// -----------------------------------------------------------------------------
enum class TextEncoding {
    ShiftJIS,
    UTF8,
    UTF16LE,
    UTF16BE,
    Auto,
};

// BOM を判定しつつバイト列を UTF-8 文字列にする
std::string decodeText(const Data& data, TextEncoding encoding = TextEncoding::Auto);

// 文字列を指定エンコーディングのバイト列にする
Data encodeText(const std::string& utf8, TextEncoding encoding);

}  // namespace ty

#endif  // TY_FOUNDATION_ENCODING_H
