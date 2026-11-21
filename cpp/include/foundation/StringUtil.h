// =============================================================================
//  ty/foundation/StringUtil.h
//  NSString の基本操作と、文字（コードポイント）単位のインデックス操作。
//
//  移植コードでは [str length] を charCount(str) に、
//  [str substringWithRange:] を charsInRange(str, r) に置き換えること。
//  （std::string::size() はバイト数なので文字数と一致しない）
// =============================================================================
#ifndef TY_FOUNDATION_STRINGUTIL_H
#define TY_FOUNDATION_STRINGUTIL_H

#include <cstdarg>
#include <ostream>
#include <string>
#include <vector>

#include "foundation/Types.h"
#include "foundation/Value.h"

namespace ty {

// -----------------------------------------------------------------------------
// 文字（コードポイント）単位の操作
// -----------------------------------------------------------------------------

// UTF-8 文字列をコードポイント列に分解する
std::vector<char32_t> codepoints(const std::string& s);

// コードポイントを UTF-8 文字列にする
std::string utf8FromCodepoint(char32_t cp);

// [str length] 相当（文字数）
int charCount(const std::string& s);

// [str characterAtIndex:i] 相当（範囲外は 0）
char32_t charAtIndex(const std::string& s, int index);

// 文字インデックスをバイトオフセットに変換（見つからなければ s.size()）
size_t byteOffsetOfChar(const std::string& s, int charIndex);

// [str substringWithRange:] 相当（文字単位）
std::string charsInRange(const std::string& s, Range range);
std::string charsFromIndex(const std::string& s, int index);
std::string charsToIndex(const std::string& s, int index);

// 文字単位で先頭/末尾を切り落とす
std::string removeFirstChars(const std::string& s, int count);
std::string removeLastChars(const std::string& s, int count);

// -----------------------------------------------------------------------------
// NSString 由来のユーティリティ
// -----------------------------------------------------------------------------
std::string stringByAppendingString(const std::string& a, const std::string& b);
std::string stringByReplacingOccurrencesOfString(const std::string& s, const std::string& target,
                                                const std::string& replacement);
// 対象文字列をすべて置換（in-place、原コードの書き換えに使う）
void replaceAllInPlace(std::string& s, const std::string& target, const std::string& replacement);

std::vector<std::string> componentsSeparatedByString(const std::string& s, const std::string& sep);
std::vector<std::string> componentsSeparatedByCharactersInString(const std::string& s,
                                                                 const std::string& chars);
std::string componentsJoinedByString(const std::vector<std::string>& items, const std::string& sep);

bool isEqualToString(const std::string& a, const std::string& b);
bool hasPrefix(const std::string& s, const std::string& prefix);
bool hasSuffix(const std::string& s, const std::string& suffix);
bool containsString(const std::string& s, const std::string& needle);
int indexOfString(const std::string& s, const std::string& needle);  // 見つからなければ -1

std::string lowercase(const std::string& s);   // ASCII のみ（原 lowercaseString 相当）
std::string uppercase(const std::string& s);
std::string trimmed(const std::string& s);     // 前後の空白・改行を除去
std::string trimmedLeft(const std::string& s);
std::string trimmedRight(const std::string& s);

// [a compare:b] 相当
ComparisonResult compareToString(const std::string& a, const std::string& b);

// 数値変換（NSString -intValue 相当。失敗時は 0）
int intValue(const std::string& s);
double doubleValue(const std::string& s);
bool boolValue(const std::string& s);

// 1 文字で構成されているか（全角・半角を問わない）
bool isSingleChar(const std::string& s);

// -----------------------------------------------------------------------------
// パス操作（NSString のパス関連メソッド相当）
// -----------------------------------------------------------------------------
std::string stringByAppendingPathComponent(const std::string& path, const std::string& component);
std::string stringByAppendingPathExtension(const std::string& path, const std::string& ext);
std::string lastPathComponent(const std::string& path);
std::string deletingLastPathComponent(const std::string& path);
std::string pathExtension(const std::string& path);
std::string deletingPathExtension(const std::string& path);
std::string standardizingPath(const std::string& path);
std::string expandingTildeInPath(const std::string& path);
bool isAbsolutePath(const std::string& path);
std::vector<std::string> pathComponents(const std::string& path);
// Windows の区切り文字を / に統一（移植コードの内部表現は常に /）
std::string normalizedPath(const std::string& path);
char pathSeparator();

// -----------------------------------------------------------------------------
// フォーマット
// -----------------------------------------------------------------------------

// printf 形式（NSString stringWithFormat の %d/%s 相当）
std::string format(const char* fmt, ...);
std::string formatV(const char* fmt, std::va_list args);

// 可変長連結（%1$@ / %@ の代替）。数値・文字列・Value・図形を受け付ける。
namespace detail {
void appendValue(std::ostream& os, const std::string& v);
void appendValue(std::ostream& os, const char* v);
void appendValue(std::ostream& os, char v);
void appendValue(std::ostream& os, bool v);
void appendValue(std::ostream& os, const Value& v);
void appendValue(std::ostream& os, const Point& v);
void appendValue(std::ostream& os, const Size& v);
void appendValue(std::ostream& os, const Rect& v);
inline void appendValue(std::ostream& os, const std::string_view& v) { os << std::string(v); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T> && !std::is_same_v<T, bool> &&
                                         !std::is_same_v<T, char>, int> = 0>
void appendValue(std::ostream& os, T v) {
    os << v;
}
}  // namespace detail

template <class... Args>
std::string str(const Args&... args) {
    std::ostringstream os;
    (detail::appendValue(os, args), ...);
    return os.str();
}

// Value / 図形のストリーム出力（ログ用）
std::ostream& operator<<(std::ostream& os, const Value& v);
std::ostream& operator<<(std::ostream& os, const Point& v);
std::ostream& operator<<(std::ostream& os, const Size& v);
std::ostream& operator<<(std::ostream& os, const Rect& v);

// 大文字小文字を無視した比較（ファイルパス判定などで使用）
bool equalsIgnoreCase(const std::string& a, const std::string& b);
bool endsWithIgnoreCase(const std::string& s, const std::string& suffix);

}  // namespace ty

#endif  // TY_FOUNDATION_STRINGUTIL_H
