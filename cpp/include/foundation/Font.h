// =============================================================================
//  ty/foundation/Font.h
//  NSFont 相当。字形の実体は GlyphProvider（プラットフォーム／バックエンド）が
//  供給し、本クラスはフォント指定とメトリクス問い合わせを担う。
// =============================================================================
#ifndef TY_FOUNDATION_FONT_H
#define TY_FOUNDATION_FONT_H

#include <memory>
#include <string>

#include "foundation/Color.h"
#include "foundation/Object.h"
#include "foundation/Types.h"

namespace ty {

class Bitmap;

class Font {
public:
    Font();
    Font(std::string name, double size);

    static Font systemFontOfSize(double size);
    static Font boldSystemFontOfSize(double size);
    static Font monospacedFontOfSize(double size);
    static Font fontWithName(const std::string& name, double size);

    const std::string& fontName() const { return name_; }
    void setFontName(const std::string& name) { name_ = name; }
    double pointSize() const { return size_; }
    void setPointSize(double size) { size_ = size; }

    bool isBold() const { return bold_; }
    void setBold(bool bold) { bold_ = bold; }
    bool isItalic() const { return italic_; }
    void setItalic(bool italic) { italic_ = italic; }

    // 1 文字分の送り幅（原 -boundingRectForGlyph: 相当の横送り）
    double advance(char32_t c) const;
    // 文字列全体の幅・高さ
    Size measure(const std::string& text) const;

    double lineHeight() const;
    double ascent() const;
    double descent() const;

    // 原 -boundingRectForFont （フォント全体の外接矩形）
    Rect boundingRectForFont() const;
    // 原 -boundingRectForGlyph:
    Rect boundingRectForGlyph(char32_t glyph) const;

    bool isEqual(const Font& other) const;
    bool operator==(const Font& other) const { return isEqual(other); }
    std::string description() const;

private:
    std::string name_ = "Helvetica";
    double size_ = 12.0;
    bool bold_ = false;
    bool italic_ = false;
};

// -----------------------------------------------------------------------------
// 字形供給インターフェース
//  無頭バックエンドでは等幅の矩形で代替する。実バックエンドでは FreeType 等で
//  実装し、setGlyphProvider() で差し替える。
// -----------------------------------------------------------------------------
class GlyphProvider {
public:
    virtual ~GlyphProvider() = default;

    // 送り幅（ピクセル）
    virtual double advance(const Font& font, char32_t c) const;
    // グリフの描画。出力先は Bitmap、左上原点座標ではなくベースライン基準。
    virtual void drawGlyph(Bitmap& target, char32_t c, Point baselineOrigin, const Font& font,
                           const Color& color) const;
    // フォントの最大外接矩形
    virtual Rect fontBoundingRect(const Font& font) const;
};

// 現在の字形供給者（既定は等幅の無頭実装）
Ptr<GlyphProvider> glyphProvider();
void setGlyphProvider(Ptr<GlyphProvider> provider);
Ptr<GlyphProvider> makeHeadlessGlyphProvider();

}  // namespace ty

#endif  // TY_FOUNDATION_FONT_H
