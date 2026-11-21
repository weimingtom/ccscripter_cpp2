// =============================================================================
//  ty/foundation/TextLayout.h
//  NSAttributedString / NSTextStorage / NSTextContainer / NSLayoutManager 相当。
//
//  原エンジンは「1 文字ずつ座標を計算して描画する」方式（NScripter の文字グリッド）
//  なので、LayoutManager も文字＝グリフの 1:1 対応で実装する。
// =============================================================================
#ifndef TY_FOUNDATION_TEXTLAYOUT_H
#define TY_FOUNDATION_TEXTLAYOUT_H

#include <string>
#include <vector>

#include "foundation/Color.h"
#include "foundation/Containers.h"
#include "foundation/Font.h"
#include "foundation/Object.h"
#include "foundation/Types.h"

namespace ty {

// NSFontAttributeName 等に相当する属性キー（文字列として残しておく）
extern const std::string NSFontAttributeName;
extern const std::string NSForegroundColorAttributeName;
extern const std::string NSBackgroundColorAttributeName;
extern const std::string NSShadowAttributeName;
extern const std::string NSUnderlineStyleAttributeName;

// 属性一式（原コードの textAttDict / textShadowAttDict に相当）
struct TextAttributes {
    Font font;
    Color foregroundColor = Color::blackColor();
    Color backgroundColor = Color::clearColor();
    bool hasBackground = false;
    bool shadowed = false;
    Color shadowColor = Color::blackColor();
    Point shadowOffset{1.0, -1.0};
    double shadowBlur = 0.0;
    bool underlined = false;
    Dictionary extra;

    static TextAttributes fromDictionary(const Dictionary& dict);
    static TextAttributes fromDictionary(const Dictionary& dict, const TextAttributes& defaults);
    Dictionary toDictionary() const;
};

// -----------------------------------------------------------------------------
// NSAttributedString 相当
// -----------------------------------------------------------------------------
class AttributedString : public Object {
public:
    AttributedString() = default;
    explicit AttributedString(const std::string& text);
    AttributedString(const std::string& text, const TextAttributes& attributes);

    std::string className() const override { return "AttributedString"; }

    const std::string& string() const { return text_; }
    void setString(const std::string& text) { text_ = text; }
    int length() const;

    TextAttributes attributesAtIndex(int index) const;
    void setAttributes(const TextAttributes& attributes);
    const TextAttributes& defaultAttributes() const { return attributes_; }
    void addAttribute(const std::string& key, const Value& value);
    // 型付きの上書き（移植コードで使いやすいように用意）
    void addAttribute(const std::string& key, const Color& color);
    void addAttribute(const std::string& key, const Font& font);

    std::string description() const override { return text_; }

protected:
    std::string text_;
    TextAttributes attributes_;
};

// -----------------------------------------------------------------------------
// NSTextStorage 相当
// -----------------------------------------------------------------------------
class TextStorage : public AttributedString {
public:
    TextStorage() = default;
    TextStorage(const std::string& text) : AttributedString(text) {}
    TextStorage(const std::string& text, const TextAttributes& attributes)
        : AttributedString(text, attributes) {}
    TextStorage(const AttributedString& str) : AttributedString(str) {}

    std::string className() const override { return "TextStorage"; }
    // 原 -replaceCharactersInRange:withString:
    void replaceCharactersInRange(Range range, const std::string& replacement);
    void appendAttributedString(const AttributedString& other);
};

// -----------------------------------------------------------------------------
// NSTextContainer 相当（レイアウト領域）
// -----------------------------------------------------------------------------
class TextContainer : public Object {
public:
    TextContainer() = default;
    explicit TextContainer(Size containerSize) : size_(containerSize) {}

    std::string className() const override { return "TextContainer"; }
    Size containerSize() const { return size_; }
    void setContainerSize(Size size) { size_ = size; }
    double lineFragmentPadding() const { return padding_; }
    void setLineFragmentPadding(double padding) { padding_ = padding; }

private:
    Size size_{0.0, 0.0};
    double padding_ = 0.0;
};

// -----------------------------------------------------------------------------
// NSLayoutManager 相当
// -----------------------------------------------------------------------------
class LayoutManager : public Object {
public:
    LayoutManager() = default;

    std::string className() const override { return "LayoutManager"; }

    // テキストコンテナ
    void addTextContainer(Ptr<TextContainer> container);
    void removeTextContainerAtIndex(int index);
    std::vector<Ptr<TextContainer>> textContainers() const { return containers_; }

    // テキストストレージ
    void replaceTextStorage(Ptr<TextStorage> storage) { storage_ = std::move(storage); }
    Ptr<TextStorage> textStorage() const { return storage_; }

    // グリフ（移植実装ではコードポイントそのもの）
    char32_t glyphAtIndex(int index) const;
    Range glyphRangeForCharacterRange(Range charRange, Range* actualCharRange = nullptr) const;
    Range characterRangeForGlyphRange(Range glyphRange, Range* actualGlyphRange = nullptr) const;

    // 描画（現在の描画先へ、atPoint をベースライン起点として描く）
    void drawGlyphsForGlyphRange(Range glyphRange, Point atPoint);

    // 外接矩形
    Rect boundingRectForGlyphRange(Range glyphRange, Point atPoint) const;

    // 既定の属性（textStorage 側の属性を使うが、明示指定も可能）
    void setDefaultAttributes(const TextAttributes& attributes) { defaultAttributes_ = attributes; }
    const TextAttributes& defaultAttributes() const { return defaultAttributes_; }

private:
    TextAttributes attributesAt(int index) const;

    Ptr<TextStorage> storage_;
    std::vector<Ptr<TextContainer>> containers_;
    TextAttributes defaultAttributes_;
};

}  // namespace ty

#endif  // TY_FOUNDATION_TEXTLAYOUT_H
