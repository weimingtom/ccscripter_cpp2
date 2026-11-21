// =============================================================================
//  ty/TYInstantGenerater.cpp
//  移植元：source/TYInstantGenerater.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  一瞬で切り替えるエフェクト（TYEffectInstant）。
//  原実装は nowImage に afterImage のコピーを入れておき、delay 0 で
//  -drawEffect（イメージを渡す）→ delay 0 で -effectFinished を予約するだけ。
//  フレームは 1 枚だけになる。
// =============================================================================
#include "TYInstantGenerater.h"

namespace ty {
namespace {

// 原 -[NSImage copyWithZone:] 相当。
//   移植後の Image は Ptr で共有されるので、原実装の「コピー」と同じく
//   ビットマップを複製した独立イメージを作る。
Ptr<Image> copyImage(const Ptr<Image>& source) {
    if (!source) return nullptr;
    const Ptr<Bitmap> bitmap = source->bitmap();
    if (!bitmap || !bitmap->isValid()) return make<Image>(source->size());
    return make<Image>(bitmap->copy());
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 -(id)initWithBeforeImage:afterImage:effect:（override）
// -----------------------------------------------------------------------------
TYInstantGenerater::TYInstantGenerater(Ptr<Image> aBeforeImage, Ptr<Image> aAfterImage,
                                       TYEffectDefinitionValue* effect) {
    // 原実装は effect を使わない（時間もパターンも不要）。
    (void)effect;

    beforeImage = aBeforeImage;
    afterImage = aAfterImage;

    // 原 nowImage = [ atImage copyWithZone:[ atImage zone ] ];
    nowImage = copyImage(aAfterImage);

    // 原 [ self performSelector:@selector(drawEffect) withObject:nil afterDelay:0 ];
    performLater(this, 0.0, [this] { drawEffect(); });
}

// -----------------------------------------------------------------------------
// 原 -(void)drawEffect
// -----------------------------------------------------------------------------
void TYInstantGenerater::drawEffect() {
    changeEffectionImage(nowImage.get());
    // 原 [ self performSelector:@selector(effectFinished) withObject:nil afterDelay:0 ];
    //   effectFinished は次のタイマで送る（原実装と同じ順序）。
    performLater(this, 0.0, [this] { effectFinished(); });
}

}  // namespace ty
