// =============================================================================
//  ty/foundation/Font.cpp
//  NSFont 相当。字形は GlyphProvider が供給する。
//  無頭バックエンドでは半角＝size/2、全角＝size の等幅メトリクスを使い、
//  描画は「塗りつぶし矩形」で代替する（ヘッドレスでの可視化・デバッグ用）。
//
//  移植元：source/TYStageManager.m（textFont / boundingRectForFont /
//          boundingRectForGlyph: の利用箇所）
// =============================================================================
#include "foundation/Font.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "foundation/Image.h"
#include "foundation/StringUtil.h"

namespace ty {

namespace {

// 全角文字（CJK・全角記号・全角英数）かどうかの簡易判定
bool isFullWidthCodepoint(char32_t c) {
    if (c >= 0x1100 && c <= 0x115F) return true;    // ハングル字母
    if (c >= 0x2E80 && c <= 0xA4CF) return true;    // CJK 部首・かな・漢字
    if (c >= 0xAC00 && c <= 0xD7A3) return true;    // ハングル音節
    if (c >= 0xF900 && c <= 0xFAFF) return true;    // CJK 互換漢字
    if (c >= 0xFE30 && c <= 0xFE4F) return true;    // CJK 互換形
    if (c >= 0xFF01 && c <= 0xFF60) return true;    // 全角英数・記号
    if (c >= 0xFFE0 && c <= 0xFFE6) return true;    // 全角記号
    if (c >= 0x20000 && c <= 0x3FFFF) return true;  // 漢字拡張
    return false;
}

class HeadlessGlyphProvider : public GlyphProvider {
public:
    double advance(const Font& font, char32_t c) const override {
        const double size = font.pointSize();
        // 制御文字は 0、半角は size/2、全角は size
        if (c == '\t') return size * 2.0;
        if (c < 0x20) return 0.0;
        const double width = isFullWidthCodepoint(c) ? size : size * 0.5;
        return std::max(1.0, std::round(width));
    }

    void drawGlyph(Bitmap& target, char32_t c, Point baselineOrigin, const Font& font,
                   const Color& color) const override {
        if (c < 0x20) return;
        const double width = advance(font, c);
        const double height = std::max(1.0, std::round(font.pointSize()));
        // 実字形の代わりに、ベースライン上に矩形を描く。
        // 実バックエンドでは FreeType 等で本物のグリフを描画する。
        const Rect rect{Point{baselineOrigin.x, baselineOrigin.y}, Size{width, height}};
        target.fillRect(rect, color, CompositingOperation::SourceOver);
    }

    Rect fontBoundingRect(const Font& font) const override {
        const double height = font.lineHeight();
        return Rect{Point{0.0, -font.descent()}, Size{std::round(font.pointSize()), height}};
    }
};

Ptr<GlyphProvider>& providerStorage() {
    static Ptr<GlyphProvider> provider;
    return provider;
}

}  // namespace

// --- GlyphProvider の既定実装 -------------------------------------------------
double GlyphProvider::advance(const Font& font, char32_t c) const {
    return std::max(1.0, std::round(font.pointSize() / 2.0));
}

void GlyphProvider::drawGlyph(Bitmap& target, char32_t c, Point baselineOrigin, const Font& font,
                              const Color& color) const {
    (void)c;
    const Rect rect{baselineOrigin, Size{advance(font, c), font.pointSize()}};
    target.fillRect(rect, color, CompositingOperation::SourceOver);
}

Rect GlyphProvider::fontBoundingRect(const Font& font) const {
    return Rect{Point{0.0, 0.0}, Size{font.pointSize(), font.lineHeight()}};
}

Ptr<GlyphProvider> makeHeadlessGlyphProvider() { return std::make_shared<HeadlessGlyphProvider>(); }

Ptr<GlyphProvider> glyphProvider() {
    auto& provider = providerStorage();
    if (!provider) {
        provider = makeHeadlessGlyphProvider();
    }
    return provider;
}

void setGlyphProvider(Ptr<GlyphProvider> provider) {
    providerStorage() = provider ? std::move(provider) : makeHeadlessGlyphProvider();
}

// --- Font ---------------------------------------------------------------------
Font::Font() = default;

Font::Font(std::string name, double size) : name_(std::move(name)), size_(size) {}

Font Font::systemFontOfSize(double size) { return Font("Helvetica", size); }
Font Font::boldSystemFontOfSize(double size) {
    Font font("Helvetica-Bold", size);
    font.setBold(true);
    return font;
}
Font Font::monospacedFontOfSize(double size) { return Font("Courier", size); }
Font Font::fontWithName(const std::string& name, double size) { return Font(name, size); }

double Font::advance(char32_t c) const { return glyphProvider()->advance(*this, c); }

Size Font::measure(const std::string& text) const {
    double width = 0.0;
    for (char32_t c : codepoints(text)) {
        width += advance(c);
    }
    return Size{width, lineHeight()};
}

double Font::lineHeight() const {
    const double height = std::round(size_ * 1.2);
    return height < 1.0 ? 1.0 : height;
}

double Font::ascent() const { return std::max(1.0, std::round(size_)); }

double Font::descent() const { return std::max(0.0, lineHeight() - ascent()); }

// 移植元：-[NSFont boundingRectForFont]（TYStageManager が displayFontSize を得る箇所）
Rect Font::boundingRectForFont() const {
    Rect rect = glyphProvider()->fontBoundingRect(*this);
    if (rect.size.width <= 0.0) rect.size.width = std::round(size_);
    if (rect.size.height <= 0.0) rect.size.height = lineHeight();
    return rect;
}

// 移植元：-[NSFont boundingRectForGlyph:]
Rect Font::boundingRectForGlyph(char32_t glyph) const {
    const double width = advance(glyph);
    const double height = std::round(size_);
    return Rect{Point{0.0, -descent()}, Size{width, height}};
}

bool Font::isEqual(const Font& other) const {
    return name_ == other.name_ && size_ == other.size_ && bold_ == other.bold_ &&
           italic_ == other.italic_;
}

std::string Font::description() const {
    return name_ + " " + std::to_string(static_cast<int>(std::lround(size_))) + "pt" +
           (bold_ ? " bold" : "") + (italic_ ? " italic" : "");
}

}  // namespace ty
