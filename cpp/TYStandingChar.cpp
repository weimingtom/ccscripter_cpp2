// =============================================================================
//  ty/TYStandingChar.cpp
//  移植元：source/TYStandingChar.m
//
//  立ちキャラ（左／中央／右）。位置は LD_LOCATE_LEFT/CENTER/RIGHT で指定し、
//  画面幅の 1/4・1/2・3/4 にセンタリングして配置する。
//  下線（underline）は全立ちキャラ共通の static 値で、描画時だけ y をずらす。
// =============================================================================
#include "TYStandingChar.h"

#include <string>

#include "TYStageManager.h"  // VSCREEN_WIDTH / LD_LOCATE_*

namespace ty {

// 原 static int underOffset;
namespace {

int& underlineOffset() {
    static int underOffset = 0;
    return underOffset;
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 +(void)setUnderline:(int)aInt
// -----------------------------------------------------------------------------
void TYStandingChar::setUnderline(int aInt) { underlineOffset() = aInt; }

// -----------------------------------------------------------------------------
// 原 +(int)underline
// -----------------------------------------------------------------------------
int TYStandingChar::underline() { return underlineOffset(); }

// -----------------------------------------------------------------------------
// 原 -(id)initWithPosition:path:
//   位置文字列が LD_LOCATE_LEFT/CENTER/RIGHT 以外なら nil を返すため、
//   移植後は static ファクトリ createWithPosition() で失敗を表現する。
// -----------------------------------------------------------------------------
TYStandingChar::TYStandingChar(const std::string& str, const std::string& aPath) {
    position = str;

    imagePath = aPath;

    loadImageFromPath();

    const Size imageSize = sourceImage_ ? sourceImage_->size() : zeroSize();

    drawPoint.y = 0.0;
    if (str == LD_LOCATE_LEFT) {
        drawPoint.x = VSCREEN_WIDTH / 4 - imageSize.width / 2;
    } else if (str == LD_LOCATE_CENTER) {
        drawPoint.x = VSCREEN_WIDTH / 2 - imageSize.width / 2;
    } else if (str == LD_LOCATE_RIGHT) {
        drawPoint.x = VSCREEN_WIDTH * 3 / 4 - imageSize.width / 2;
    }

    alpha = SPRITE_ALPHA_MAX;
}

Ptr<TYStandingChar> TYStandingChar::createWithPosition(const std::string& str,
                                                       const std::string& aPath) {
    // 原 -initWithPosition:path: の「それ以外は nil を返す」判定。
    if (str != LD_LOCATE_LEFT && str != LD_LOCATE_CENTER && str != LD_LOCATE_RIGHT) {
        return nullptr;
    }
    // コンストラクタが protected のため make<T>() (= std::make_shared) は使えない。
    return Ptr<TYStandingChar>(new TYStandingChar(str, aPath));
}

// -----------------------------------------------------------------------------
// 原 -(void)draw
// -----------------------------------------------------------------------------
void TYStandingChar::draw() {
    drawPoint.y += underlineOffset();
    TYSprite::draw();
    drawPoint.y -= underlineOffset();
}

// -----------------------------------------------------------------------------
// NSCoding
// -----------------------------------------------------------------------------
void TYStandingChar::encodeWithCoder(Coder& coder) const {
    TYSprite::encodeWithCoder(coder);
    coder.encodeObject(Value(position));
}

bool TYStandingChar::decodeWithCoder(Coder& coder) {
    TYSprite::decodeWithCoder(coder);
    position = coder.decodeObject().stringValue();

    return true;
}

}  // namespace ty
