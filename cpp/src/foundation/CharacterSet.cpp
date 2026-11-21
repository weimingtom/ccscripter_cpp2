// =============================================================================
//  ty/foundation/CharacterSet.cpp
//  移植元：source/TYStageManager.m / TYScriptEngine.m 等で使われていた
//         NSCharacterSet（+characterSetWithCharactersInString: と標準セット）相当。
//
//  文字集合はコードポイント（char32_t）の集合として保持する。
//  withCharactersInString: 等に渡す文字列は UTF-8 としてデコードする。
// =============================================================================
#include "foundation/CharacterSet.h"

#include <algorithm>
#include <cstddef>

#include "foundation/StringUtil.h"  // ty::codepoints()

namespace ty {
namespace {

// 集合に [from, to] を追加する（from > to のときは入れ替える）
void addRange(std::set<char32_t>& chars, char32_t from, char32_t to) {
    if (from > to) std::swap(from, to);
    if (to > 0x10FFFF) to = 0x10FFFF;
    for (char32_t c = from; c <= to; ++c) {
        chars.insert(c);
        if (c == 0x10FFFF) break;  // 上限での桁あふれ防止
    }
}

// 符号位置の集合を作る小さなヘルパ
CharacterSet makeSet(std::set<char32_t> chars) { return CharacterSet(std::move(chars)); }

}  // namespace

CharacterSet CharacterSet::withCharactersInString(const std::string& s) {
    std::set<char32_t> chars;
    for (char32_t cp : codepoints(s)) chars.insert(cp);
    return makeSet(std::move(chars));
}

// U+0020, U+0009-U+000D, U+00A0, U+3000
CharacterSet CharacterSet::whitespaceAndNewlineCharacterSet() {
    std::set<char32_t> chars;
    chars.insert(0x0020);
    addRange(chars, 0x0009, 0x000D);
    chars.insert(0x00A0);
    chars.insert(0x3000);
    return makeSet(std::move(chars));
}

// 空白（スペース・タブ・全角空白・NBSP）。改行は含まない。
CharacterSet CharacterSet::whitespaceCharacterSet() {
    std::set<char32_t> chars;
    chars.insert(0x0020);
    chars.insert(0x0009);
    chars.insert(0x00A0);
    chars.insert(0x3000);
    return makeSet(std::move(chars));
}

// U+000A, U+000D, U+2028, U+2029
CharacterSet CharacterSet::newlineCharacterSet() {
    std::set<char32_t> chars;
    chars.insert(0x000A);
    chars.insert(0x000D);
    chars.insert(0x2028);  // LINE SEPARATOR
    chars.insert(0x2029);  // PARAGRAPH SEPARATOR
    return makeSet(std::move(chars));
}

// ASCII [0-9A-Za-z] + 全角英数字
CharacterSet CharacterSet::alphanumericCharacterSet() {
    std::set<char32_t> chars;
    addRange(chars, '0', '9');
    addRange(chars, 'A', 'Z');
    addRange(chars, 'a', 'z');
    addRange(chars, 0xFF10, 0xFF19);  // 全角 0-9
    addRange(chars, 0xFF21, 0xFF3A);  // 全角 A-Z
    addRange(chars, 0xFF41, 0xFF5A);  // 全角 a-z
    return makeSet(std::move(chars));
}

// ASCII 数字 + 全角数字
CharacterSet CharacterSet::decimalDigitCharacterSet() {
    std::set<char32_t> chars;
    addRange(chars, '0', '9');
    addRange(chars, 0xFF10, 0xFF19);
    return makeSet(std::move(chars));
}

// ASCII 記号 + 日本語の句読点・括弧類（原コードの禁則処理で使われていたもの）
CharacterSet CharacterSet::punctuationCharacterSet() {
    std::set<char32_t> chars;
    addRange(chars, 0x21, 0x2F);  // ! " # $ % & ' ( ) * + , - . /
    addRange(chars, 0x3A, 0x40);  // : ; < = > ? @
    addRange(chars, 0x5B, 0x60);  // [ \ ] ^ _ `
    addRange(chars, 0x7B, 0x7E);  // { | } ~
    addRange(chars, 0x3001, 0x3002);  // 、。
    addRange(chars, 0x300C, 0x300F);  // 「」『』
    addRange(chars, 0x3010, 0x3011);  // 【】
    addRange(chars, 0xFF01, 0xFF0F);  // ！＂＃＄％＆＇（）＊＋，－．／
    addRange(chars, 0xFF1A, 0xFF20);  // ：；＜＝＞？＠
    addRange(chars, 0xFF3B, 0xFF40);  // ［＼］＾＿｀
    addRange(chars, 0xFF5B, 0xFF65);  // ｛｜｝～｟｠｡｢｣､･
    return makeSet(std::move(chars));
}

// U+0000-U+001F, U+007F
CharacterSet CharacterSet::controlCharacterSet() {
    std::set<char32_t> chars;
    addRange(chars, 0x0000, 0x001F);
    chars.insert(0x007F);
    return makeSet(std::move(chars));
}

// 不正文字セット（原コードでは明示的に空を使っていた）
CharacterSet CharacterSet::illegalCharacterSet() { return CharacterSet(); }

// 全角空白のみ
CharacterSet CharacterSet::fullWidthSpaceCharacterSet() {
    std::set<char32_t> chars;
    chars.insert(0x3000);
    return makeSet(std::move(chars));
}

bool CharacterSet::hasMember(const std::string& firstChar) const {
    const std::vector<char32_t> cps = codepoints(firstChar);
    if (cps.empty()) return false;
    return hasMember(cps.front());
}

void CharacterSet::addCharactersInString(const std::string& s) {
    for (char32_t cp : codepoints(s)) chars_.insert(cp);
}

void CharacterSet::addCharactersInRange(char32_t from, char32_t to) { addRange(chars_, from, to); }

void CharacterSet::removeCharactersInString(const std::string& s) {
    for (char32_t cp : codepoints(s)) chars_.erase(cp);
}

void CharacterSet::formUnion(const CharacterSet& other) {
    chars_.insert(other.chars_.begin(), other.chars_.end());
}

void CharacterSet::formIntersection(const CharacterSet& other) {
    for (auto it = chars_.begin(); it != chars_.end();) {
        it = other.hasMember(*it) ? std::next(it) : chars_.erase(it);
    }
}

// 補集合をとる。
// ヘッダに「反転フラグ」を持てないため、U+0000..U+FFFF の範囲で補集合を実体化する。
// 制限：U+10000 以上の面（サロゲートが必要な範囲）は補集合に含まれない。
// 原コードの用途（禁則処理・クリック待ち文字）は BMP 内で完結するため実用上問題ない。
void CharacterSet::invert() {
    constexpr char32_t kLowest = 0x0000;
    constexpr char32_t kHighest = 0xFFFF;
    std::set<char32_t> flipped;
    for (char32_t c = kLowest; c <= kHighest; ++c) {
        if (chars_.find(c) == chars_.end()) flipped.insert(c);
    }
    chars_.swap(flipped);
}

}  // namespace ty
