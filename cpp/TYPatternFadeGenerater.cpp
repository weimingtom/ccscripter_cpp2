// =============================================================================
//  ty/TYPatternFadeGenerater.cpp
//  移植元：source/TYPatternFadeGenerater.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  マスクパターンによるフェード（TYEffectFadeWithMask）。
//  パターン（TYEffectPatternMap の R 成分を 1 画素 1 バイトで詰めた表）の値を
//  しきい値にして、before / after のどちらを見せるかを切り替える。
//      patternptr[patternWide * ph + pw] < phase  → after
//      それ以外                                    → before
//  パターンは画面全体にタイル状に繰り返される（pw / ph は端で 0 に戻る）。
//
//  パターン画像が読めないとき原実装の init は nil を返していた。C++ の
//  コンストラクタは失敗を返せないので isValid() で照会し、ファクトリ
//  （TYEffectGenerater::createWithBeforeImage）が TYCrossFadeGenerater へ
//  フォールバックする。この場合コンストラクタは最初のフレームを予約しない。
// =============================================================================
#include "TYPatternFadeGenerater.h"

#include <algorithm>
#include <chrono>

#include "TYEffectPatternMap.h"
#include "TYImageUtil.h"
#include "TYResourceServer.h"
#include "TYStageManager.h"

namespace ty {
namespace {

// 開始時刻の記録（原 startDate = [ [ NSDate alloc ] init ]）。
//   移植メモ：スケジューラと同じ単調増加クロックを Date に詰めて使う
//   （ty::advanceVirtualClock() で時間を進められるようにするため）。
Date startClock() {
    const double seconds = monotonicNow();
    return Date(Date::TimePoint(std::chrono::duration_cast<Date::Clock::duration>(
        std::chrono::duration<double>(seconds))));
}

// 原 -[NSDate timeIntervalSinceNow] の符号を反転した経過秒。
double secondsSince(const Date& start) {
    const double startSeconds = std::chrono::duration_cast<std::chrono::duration<double>>(
                                    start.timePoint().time_since_epoch())
                                    .count();
    return monotonicNow() - startSeconds;
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 -(id)initWithBeforeImage:afterImage:effect:（override）
// -----------------------------------------------------------------------------
TYPatternFadeGenerater::TYPatternFadeGenerater(Ptr<Image> aBeforeImage, Ptr<Image> aAfterImage,
                                               TYEffectDefinitionValue* effect) {
    TYEffectDefinition effdef;
    if (effect) {
        effect->getValue(&effdef);
    }

    // 原 patternMap = [ [ TYResourceServer sharedServer ] getEffectPattern:effdef.path ];
    TYResourceServer* server = TYResourceServer::sharedServer();
    TYEffectPatternMap* loadedPattern = server ? server->getEffectPattern(effdef.path) : nullptr;
    if (!loadedPattern) {
        // 原 NSLog(@"can't load pattern Map"); → nil を返していた
        log("can't load pattern Map");
        return;  // isValid() == false（ファクトリがクロスフェードへ落とす）
    }

    // パターンマップは TYResourceServer の effectPatternDict が所有している。
    // 所有権を二重に持たないよう、ここでは no-op デリータの非所有 Ptr にする。
    patternMap = Ptr<TYEffectPatternMap>(loadedPattern, [](TYEffectPatternMap*) {});
    patternptr = patternMap->patternMapData();
    patternWide = static_cast<int>(patternMap->pixelsWide());
    patternHigh = static_cast<int>(patternMap->pixelsHigh());
    if (!patternptr || patternWide <= 0 || patternHigh <= 0) {
        // パターンが空。原実装なら nil 相当なので無効扱いにする。
        patternptr = nullptr;
        return;
    }

    phaseInterval = effdef.time / 1000.0 / 256.0;
    time = effdef.time;

    // 原：最初のフレームを delay 0 で予約
    performLater(this, 0.0, [this] { drawEffect(); });

    // 原 afterImage = [ atImage copyWithZone:[ atImage zone ] ];
    if (aAfterImage) {
        const Ptr<Bitmap> bitmap = aAfterImage->bitmap();
        afterImage = (bitmap && bitmap->isValid()) ? make<Image>(bitmap->copy()) : aAfterImage;
    }

    if (aBeforeImage && aBeforeImage->bitmap() && aBeforeImage->bitmap()->isValid()) {
        beforeBitmap = aBeforeImage->bitmap();
    } else {
        beforeBitmap = blankBitmap(VSCREEN_WIDTH, VSCREEN_HEIGHT);
    }
    if (aAfterImage && aAfterImage->bitmap() && aAfterImage->bitmap()->isValid()) {
        afterBitmap = aAfterImage->bitmap();
    } else {
        afterBitmap = blankBitmap(VSCREEN_WIDTH, VSCREEN_HEIGHT);
    }

    nowImage = make<Image>(TYVirtualScreenSize());
    nowBitmapptr = nowImage->bitmap() ? nowImage->bitmap()->bitmapData() : nullptr;

    startDate = startClock();
}

// -----------------------------------------------------------------------------
// 原 -(void)drawEffect（override）
// -----------------------------------------------------------------------------
void TYPatternFadeGenerater::drawEffect() {
    if (!nowBitmapptr || !beforeBitmap || !afterBitmap || !patternptr) {
        // パターンが無い（本来は生成されない）場合は何もせず終了する。
        changeEffectionImage(afterImage.get());
        effectFinished();
        return;
    }

    // 経過時間を 256 分割単位で取得
    int phase = 256;
    if (time > 0) {
        phase = static_cast<int>(secondsSince(startDate) * 1000.0 / time * 256.0);
    }

    if (phase >= 256) {
        // エフェクト終了
        changeEffectionImage(afterImage.get());
        effectFinished();
        return;
    }

    // 次のフレームを予約（原 -performSelector:withObject:afterDelay:phaseInterval）
    performLater(this, phaseInterval, [this] { drawEffect(); });

    int pixel = VSCREEN_WIDTH * VSCREEN_HEIGHT;
    pixel = std::min(pixel, nowImage->bitmap()->pixelsWide() * nowImage->bitmap()->pixelsHigh());
    pixel = std::min(pixel, beforeBitmap->pixelsWide() * beforeBitmap->pixelsHigh());
    pixel = std::min(pixel, afterBitmap->pixelsWide() * afterBitmap->pixelsHigh());

    const int width = nowImage->bitmap()->pixelsWide();
    const unsigned char* dst = beforeBitmap->bitmapData();
    const unsigned char* src = afterBitmap->bitmapData();
    unsigned char* now = const_cast<unsigned char*>(nowBitmapptr);
    const int spps = afterBitmap->samplesPerPixel();
    const int sppd = beforeBitmap->samplesPerPixel();
    const int sppn = nowImage->bitmap()->samplesPerPixel();

    // 原実装は VSCREEN_WIDTH 単位で 1 行ずつパターンを引く。
    int ph = 0;
    for (int h = 0; h < pixel / width; h++) {
        int pw = 0;
        for (int w = 0; w < width; w++) {
            if (patternptr[patternWide * ph + pw] < phase) {
                now[0] = src[0];
                now[1] = src[1];
                now[2] = src[2];
            } else {
                now[0] = dst[0];
                now[1] = dst[1];
                now[2] = dst[2];
            }
            now[3] = 0xFF;  // 原 NSDrawBitmap は 24bit なので不透明になる

            pw++;
            if (pw >= patternWide) pw = 0;
            src += spps;
            dst += sppd;
            now += sppn;
        }
        ph++;
        if (ph >= patternHigh) ph = 0;
    }

    changeEffectionImage(nowImage.get());
}

}  // namespace ty
