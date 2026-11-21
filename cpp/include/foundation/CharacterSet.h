// =============================================================================
//  ty/foundation/CharacterSet.h
//  NSCharacterSet 相当。禁則処理やクリック待ち文字の判定に使う。
// =============================================================================
#ifndef TY_FOUNDATION_CHARACTERSET_H
#define TY_FOUNDATION_CHARACTERSET_H

#include <cstdint>
#include <set>
#include <string>

namespace ty {

class CharacterSet {
public:
    CharacterSet() = default;
    explicit CharacterSet(std::set<char32_t> chars) : chars_(std::move(chars)) {}

    static CharacterSet withCharactersInString(const std::string& s);
    static CharacterSet whitespaceAndNewlineCharacterSet();
    static CharacterSet whitespaceCharacterSet();
    static CharacterSet newlineCharacterSet();
    static CharacterSet alphanumericCharacterSet();
    static CharacterSet decimalDigitCharacterSet();
    static CharacterSet punctuationCharacterSet();
    static CharacterSet controlCharacterSet();
    static CharacterSet illegalCharacterSet();
    // 全角記号・全角空白など（原コードが独自定義していたもの）
    static CharacterSet fullWidthSpaceCharacterSet();

    bool hasMember(char32_t c) const { return chars_.find(c) != chars_.end(); }
    bool hasMember(const std::string& firstChar) const;
    bool isEmpty() const { return chars_.empty(); }
    size_t count() const { return chars_.size(); }

    void addCharactersInString(const std::string& s);
    void addCharactersInRange(char32_t from, char32_t to);
    void removeCharactersInString(const std::string& s);
    void formUnion(const CharacterSet& other);
    void formIntersection(const CharacterSet& other);
    void invert();

    const std::set<char32_t>& characters() const { return chars_; }

private:
    std::set<char32_t> chars_;
};

}  // namespace ty

#endif  // TY_FOUNDATION_CHARACTERSET_H
