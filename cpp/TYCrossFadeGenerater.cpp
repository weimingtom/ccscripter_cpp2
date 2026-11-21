// =============================================================================
//  ty/TYCrossFadeGenerater.cpp
//  移植元：source/TYCrossFadeGenerater.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  ピクセル単位のクロスフェード（TYEffectCrossFadeWithPixel）。
//  原実装は 3 バイト（RGB）の作業バッファ nowBitmapptr に
//      now = (src * phase + dst * (0xFF - phase)) >> 8
//  で混合した画素を作り、NSDrawBitmap で nowImage へ描いていた。
//  移植後の Bitmap は RGBA8 なので、同じ式で 4 バイト（alpha は 0xFF）を
//  直接 nowImage のビットマップへ書く（NSDrawBitmap の代わり）。
// =============================================================================
#include "TYCrossFadeGenerater.h"

#include <algorithm>
#include <chrono>

#include "TYImageUtil.h"
#include "TYStageManager.h"

namespace ty {
namespace {

// 開始時刻の記録（原 startDate = [ [ NSDate alloc ] init ]）。
//   移植メモ：ty::Date は実時間（system_clock）なので、スケジューラ
//   （ty::performLater）と同じ単調増加クロック ty::monotonicNow() の値を
//   Date に詰めて開始時刻とし、差分を経過秒として使う。これにより
//   ty::advanceVirtualClock() でテストから時間を進められる。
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
TYCrossFadeGenerater::TYCrossFadeGenerater(Ptr<Image> aBeforeImage, Ptr<Image> aAfterImage,
                                           TYEffectDefinitionValue* effect) {
    TYEffectDefinition effdef;
    if (effect) {
        effect->getValue(&effdef);
    }

    // 1 段階の時間（256 分割）
    phaseInterval = effdef.time / 1000.0 / 256.0;
    time = effdef.time;

    // 原：最初のフレームを delay 0 で予約（コンストラクタ内で予約しても、
    //     発火は次の runScheduledWorkOnce なのでメンバは設定済みになる）
    performLater(this, 0.0, [this] { drawEffect(); });

    // 原 afterImage = [ atImage copyWithZone:[ atImage zone ] ];
    if (aAfterImage) {
        const Ptr<Bitmap> bitmap = aAfterImage->bitmap();
        afterImage = (bitmap && bitmap->isValid()) ? make<Image>(bitmap->copy()) : aAfterImage;
    }

    // 原 beforeBitmap = [ [ NSBitmapImageRep alloc ] initWithData:[ befImage TIFFRepresentation ] ];
    //   失敗したら blankBitmap(VSCREEN_WIDTH,VSCREEN_HEIGHT) で代用する。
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

    // 原 nowImage = [ [ NSImage alloc ] initWithSize:TYVirtualScreenSize() ];
    nowImage = make<Image>(TYVirtualScreenSize());

    // 原 nowBitmapptr = malloc(VSCREEN_WIDTH *VSCREEN_HEIGHT *3);
    //   移植後は nowImage のビットマップを直接作業領域にする。
    nowBitmapptr = nowImage->bitmap() ? nowImage->bitmap()->bitmapData() : nullptr;

    // 原 startDate = [ [ NSDate alloc ] init ];
    startDate = startClock();
}

// -----------------------------------------------------------------------------
// 原 -(void)drawEffect（override）
// -----------------------------------------------------------------------------
void TYCrossFadeGenerater::drawEffect() {
    // 作業できる画素数。原実装は画面サイズ固定のバッファを前提にしていたので、
    // 画像が仮想画面より小さい場合でも範囲外へ書かないよう最小値を取る。
    int pixel = VSCREEN_WIDTH * VSCREEN_HEIGHT;
    if (!nowBitmapptr || !beforeBitmap || !afterBitmap) {
        changeEffectionImage(afterImage.get());
        effectFinished();
        return;
    }
    pixel = std::min(pixel, nowImage->bitmap()->pixelsWide() * nowImage->bitmap()->pixelsHigh());
    pixel = std::min(pixel, beforeBitmap->pixelsWide() * beforeBitmap->pixelsHigh());
    pixel = std::min(pixel, afterBitmap->pixelsWide() * afterBitmap->pixelsHigh());

    // 経過時間を 256 分割単位で取得
    int phase = 256;
    if (time > 0) {
        phase = static_cast<int>(secondsSince(startDate) * 1000.0 / time * 256.0);
    }
    // time <= 0 は時間 0 のエフェクト。原実装は 0 除算になっていたため、
    // 移植後は即終了として扱う。

    if (phase >= 256) {
        // エフェクト終了
        changeEffectionImage(afterImage.get());
        effectFinished();
        return;
    }

    // 次のフレームを予約（原 -performSelector:withObject:afterDelay:phaseInterval）
    performLater(this, phaseInterval, [this] { drawEffect(); });

    const unsigned char* src = afterBitmap->bitmapData();
    const unsigned char* dst = beforeBitmap->bitmapData();
    unsigned char* now = const_cast<unsigned char*>(nowBitmapptr);
    const int spps = afterBitmap->samplesPerPixel();
    const int sppd = beforeBitmap->samplesPerPixel();
    const int sppn = nowImage->bitmap()->samplesPerPixel();

    for (int i = 0; i < pixel; i++, src += spps, dst += sppd, now += sppn) {
        now[0] = static_cast<unsigned char>((src[0] * phase + dst[0] * (0xFF - phase)) >> 8);
        now[1] = static_cast<unsigned char>((src[1] * phase + dst[1] * (0xFF - phase)) >> 8);
        now[2] = static_cast<unsigned char>((src[2] * phase + dst[2] * (0xFF - phase)) >> 8);
        now[3] = 0xFF;  // 原 NSDrawBitmap は 24bit なので不透明になる
    }

    changeEffectionImage(nowImage.get());
}

}  // namespace ty
