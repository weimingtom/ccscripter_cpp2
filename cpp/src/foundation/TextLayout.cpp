// =============================================================================
//  ty/foundation/TextLayout.cpp
//  NSAttributedString / NSTextStorage / NSTextContainer / NSLayoutManager 相当。
//
//  原エンジンは「1 文字ずつ描画」する（NScripter の文字グリッド）ため、
//  LayoutManager も文字＝グリフの 1:1 対応で実装する。
//
//  移植元：source/TYStageManager.m
//      drawChar:color:atColumn:atRow: / drawAttStr:atColumn:atRow:
//      printing（layoutManager drawGlyphsForGlyphRange:atPoint: の呼び出し）
// =============================================================================
#include "foundation/TextLayout.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "foundation/Image.h"
#include "foundation/StringUtil.h"

namespace ty {

// 原 NSFontAttributeName 等に相当するキー
const std::string NSFontAttributeName = "NSFont";
const std::string NSForegroundColorAttributeName = "NSColor";
const std::string NSBackgroundColorAttributeName = "NSBackgroundColor";
const std::string NSShadowAttributeName = "NSShadow";
const std::string NSUnderlineStyleAttributeName = "NSUnderline";

namespace {

// フォントを文字列化する（属性辞書のシリアライズ用）
std::string encodeFont(const Font& font) {
    return font.fontName() + "|" + std::to_string(static_cast<long long>(std::lround(font.pointSize()))) +
           (font.isBold() ? "|b" : "") + (font.isItalic() ? "|i" : "");
}

Font decodeFont(const std::string& text, const Font& fallback) {
    const std::vector<std::string> parts = componentsSeparatedByString(text, "|");
    if (parts.empty() || parts[0].empty()) return fallback;
    Font font(parts[0], fallback.pointSize());
    if (parts.size() >= 2) {
        try {
            font.setPointSize(std::stod(parts[1]));
        } catch (...) {
        }
    }
    for (size_t i = 2; i < parts.size(); ++i) {
        if (parts[i] == "b") font.setBold(true);
        if (parts[i] == "i") font.setItalic(true);
    }
    return font;
}

}  // namespace

// -----------------------------------------------------------------------------
// TextAttributes
// -----------------------------------------------------------------------------
TextAttributes TextAttributes::fromDictionary(const Dictionary& dict) {
    return fromDictionary(dict, TextAttributes());
}

TextAttributes TextAttributes::fromDictionary(const Dictionary& dict, const TextAttributes& defaults) {
    TextAttributes attributes = defaults;
    if (dict.containsKey(NSFontAttributeName)) {
        attributes.font = decodeFont(dict.objectForKey(NSFontAttributeName).stringValue(), defaults.font);
    }
    if (dict.containsKey(NSForegroundColorAttributeName)) {
        attributes.foregroundColor =
            Color::colorWithHTMLFormat(dict.objectForKey(NSForegroundColorAttributeName).stringValue());
    }
    if (dict.containsKey(NSBackgroundColorAttributeName)) {
        attributes.hasBackground = true;
        attributes.backgroundColor =
            Color::colorWithHTMLFormat(dict.objectForKey(NSBackgroundColorAttributeName).stringValue());
    }
    if (dict.containsKey(NSShadowAttributeName)) {
        const Value shadow = dict.objectForKey(NSShadowAttributeName);
        attributes.shadowed = shadow.boolValue();
    }
    if (dict.containsKey("shadowColor")) {
        attributes.shadowColor = Color::colorWithHTMLFormat(dict.objectForKey("shadowColor").stringValue());
    }
    if (dict.containsKey("shadowOffset")) {
        attributes.shadowOffset = dict.objectForKey("shadowOffset").pointValue();
    }
    if (dict.containsKey("shadowBlur")) {
        attributes.shadowBlur = dict.objectForKey("shadowBlur").floatValue();
    }
    if (dict.containsKey(NSUnderlineStyleAttributeName)) {
        attributes.underlined = dict.objectForKey(NSUnderlineStyleAttributeName).boolValue();
    }
    attributes.extra = dict;
    return attributes;
}

Dictionary TextAttributes::toDictionary() const {
    Dictionary dict = extra;
    dict.setObjectForKey(Value(encodeFont(font)), NSFontAttributeName);
    dict.setObjectForKey(Value(foregroundColor.HTMLFormat()), NSForegroundColorAttributeName);
    if (hasBackground) {
        dict.setObjectForKey(Value(backgroundColor.HTMLFormat()), NSBackgroundColorAttributeName);
    }
    dict.setObjectForKey(Value(shadowed), NSShadowAttributeName);
    dict.setObjectForKey(Value(shadowColor.HTMLFormat()), "shadowColor");
    dict.setObjectForKey(Value(shadowOffset), "shadowOffset");
    dict.setObjectForKey(Value(shadowBlur), "shadowBlur");
    dict.setObjectForKey(Value(underlined), NSUnderlineStyleAttributeName);
    return dict;
}

// -----------------------------------------------------------------------------
// AttributedString
// -----------------------------------------------------------------------------
AttributedString::AttributedString(const std::string& text) : text_(text) {}

AttributedString::AttributedString(const std::string& text, const TextAttributes& attributes)
    : text_(text), attributes_(attributes) {
    attributes_.font = attributes.font;
}

int AttributedString::length() const { return charCount(text_); }

TextAttributes AttributedString::attributesAtIndex(int index) const {
    (void)index;
    // 移植実装では 1 つの属性ランしか持たない（原コードも 1 文字単位で
    // TextStorage を作り直しているため、これで挙動は一致する）。
    return attributes_;
}

void AttributedString::setAttributes(const TextAttributes& attributes) {
    attributes_ = attributes;
}

void AttributedString::addAttribute(const std::string& key, const Value& value) {
    attributes_.extra.setObjectForKey(value, key);
    if (key == NSShadowAttributeName) {
        attributes_.shadowed = value.boolValue();
    } else if (key == NSUnderlineStyleAttributeName) {
        attributes_.underlined = value.boolValue();
    } else if (key == "shadowBlur") {
        attributes_.shadowBlur = value.floatValue();
    } else if (key == "shadowOffset") {
        attributes_.shadowOffset = value.pointValue();
    }
}

void AttributedString::addAttribute(const std::string& key, const Color& color) {
    if (key == NSForegroundColorAttributeName) {
        attributes_.foregroundColor = color;
    } else if (key == NSBackgroundColorAttributeName) {
        attributes_.backgroundColor = color;
        attributes_.hasBackground = true;
    } else if (key == "shadowColor") {
        attributes_.shadowColor = color;
    }
    attributes_.extra.setObjectForKey(Value(color.HTMLFormat()), key);
}

void AttributedString::addAttribute(const std::string& key, const Font& font) {
    if (key == NSFontAttributeName) {
        attributes_.font = font;
    }
    attributes_.extra.setObjectForKey(Value(encodeFont(font)), key);
}

// -----------------------------------------------------------------------------
// TextStorage
// -----------------------------------------------------------------------------
void TextStorage::replaceCharactersInRange(Range range, const std::string& replacement) {
    std::string result;
    const int total = charCount(text_);
    int location = std::clamp(range.location, 0, total);
    int length = std::max(0, range.length);
    if (location + length > total) length = total - location;
    result += charsInRange(text_, makeRange(0, location));
    result += replacement;
    result += charsFromIndex(text_, location + length);
    text_ = result;
}

void TextStorage::appendAttributedString(const AttributedString& other) {
    text_ += other.string();
}

// -----------------------------------------------------------------------------
// LayoutManager
// -----------------------------------------------------------------------------
void LayoutManager::addTextContainer(Ptr<TextContainer> container) {
    if (container) containers_.push_back(std::move(container));
}

void LayoutManager::removeTextContainerAtIndex(int index) {
    if (index < 0 || index >= static_cast<int>(containers_.size())) return;
    containers_.erase(containers_.begin() + index);
}

char32_t LayoutManager::glyphAtIndex(int index) const {
    if (!storage_) return 0;
    return charAtIndex(storage_->string(), index);
}

Range LayoutManager::glyphRangeForCharacterRange(Range charRange, Range* actualCharRange) const {
    const int total = storage_ ? charCount(storage_->string()) : 0;
    int location = std::clamp(charRange.location, 0, total);
    int length = std::max(0, charRange.length);
    if (location + length > total) length = total - location;
    if (actualCharRange) *actualCharRange = makeRange(location, length);
    // 文字＝グリフの 1:1 対応
    return makeRange(location, length);
}

Range LayoutManager::characterRangeForGlyphRange(Range glyphRange, Range* actualGlyphRange) const {
    const Range range = glyphRangeForCharacterRange(glyphRange, actualGlyphRange);
    if (actualGlyphRange) *actualGlyphRange = range;
    return range;
}

TextAttributes LayoutManager::attributesAt(int index) const {
    if (storage_) {
        return storage_->attributesAtIndex(index);
    }
    return defaultAttributes_;
}

// 移植元：TYStageManager.m の
//   [ layoutManager drawGlyphsForGlyphRange:actRange atPoint:drawPoint ];
// atPoint は 1 文字目のベースライン位置（Cocoa 座標系＝左下原点）。
void LayoutManager::drawGlyphsForGlyphRange(Range glyphRange, Point atPoint) {
    Image* target = graphics::currentTarget();
    if (!storage_ || !target || !target->bitmap()) return;

    const std::string text = storage_->string();
    const int total = charCount(text);
    int start = std::clamp(glyphRange.location, 0, total);
    int end = std::clamp(glyphRange.location + std::max(0, glyphRange.length), start, total);

    const Ptr<GlyphProvider> provider = glyphProvider();
    Bitmap& bitmap = *target->bitmap();
    double x = atPoint.x;

    for (int i = start; i < end; ++i) {
        const TextAttributes attributes = attributesAt(i);
        const char32_t c = charAtIndex(text, i);

        // 影（原コードの textShadowAttDict 相当）
        if (attributes.shadowed) {
            provider->drawGlyph(bitmap, c,
                                Point{x + attributes.shadowOffset.x, atPoint.y + attributes.shadowOffset.y},
                                attributes.font, attributes.shadowColor);
        }
        provider->drawGlyph(bitmap, c, Point{x, atPoint.y}, attributes.font,
                            attributes.foregroundColor);

        // 下線
        if (attributes.underlined) {
            const Rect lineRect{Point{x, atPoint.y - std::max(1.0, attributes.font.descent() * 0.5)},
                                Size{attributes.font.advance(c), std::max(1.0, attributes.font.pointSize() / 12.0)}};
            bitmap.fillRect(lineRect, attributes.foregroundColor, CompositingOperation::SourceOver);
        }
        x += attributes.font.advance(c);
    }
}

Rect LayoutManager::boundingRectForGlyphRange(Range glyphRange, Point atPoint) const {
    const TextAttributes attributes = attributesAt(glyphRange.location);
    const double width = attributes.font.advance(0) * 0.0;  // 明示的に 0 起点
    double total = width;
    if (storage_) {
        const std::string text = storage_->string();
        const int count = charCount(text);
        const int start = std::clamp(glyphRange.location, 0, count);
        const int end = std::clamp(glyphRange.location + std::max(0, glyphRange.length), start, count);
        for (int i = start; i < end; ++i) {
            total += attributes.font.advance(charAtIndex(text, i));
        }
    }
    return Rect{Point{atPoint.x, atPoint.y - attributes.font.descent()},
                Size{total, attributes.font.lineHeight()}};
}

}  // namespace ty
