// =============================================================================
//  cpp/tests/foundation_imaging_test.cpp
//  画像・描画まわりのテスト（Color / Bitmap / Image / ImageCodec / graphics /
//  Font / GlyphProvider / TextLayout）。
//
//  最重要の仕様：Bitmap は **左下原点**（移植ガイド §8）。
//    「内部バッファの先頭行が画面最下行（y == height-1）に対応する」
//  ことを、内部バイト列と BMP 往復の両方で確認する。
// =============================================================================
#include <cstddef>
#include <string>
#include <vector>

#include "Foundation.h"

#include "test_support.h"

namespace {

// -----------------------------------------------------------------------------
// Color（NSColor 相当）
// -----------------------------------------------------------------------------
void testColor() {
    // 0-255 への量子化（四捨五入）
    TS_CHECK_EQ(ty::Color(1.0, 1.0, 1.0, 1.0).red255(), 255);
    TS_CHECK_EQ(ty::Color(0.0, 0.0, 0.0, 0.0).alpha255(), 0);
    TS_CHECK_EQ(ty::Color(0.5, 0.5, 0.5, 1.0).red255(), 128);
    TS_CHECK_EQ(ty::Color(0.5, 0.5, 0.5, 1.0).green255(), 128);
    TS_CHECK_EQ(ty::Color(0.5, 0.5, 0.5, 1.0).blue255(), 128);

    // 名前付きカラー（NSColor の標準色）
    TS_CHECK_EQ(ty::Color::blackColor().red255(), 0);
    TS_CHECK_EQ(ty::Color::whiteColor().red255(), 255);
    TS_CHECK_EQ(ty::Color::redColor().green255(), 0);
    TS_CHECK_EQ(ty::Color::redColor().red255(), 255);
    TS_CHECK_EQ(ty::Color::greenColor().green255(), 255);
    TS_CHECK_EQ(ty::Color::blueColor().blue255(), 255);
    TS_CHECK_EQ(ty::Color::yellowColor().blue255(), 0);
    TS_CHECK_EQ(ty::Color::grayColor().red255(), 128);
    TS_CHECK_EQ(ty::Color::lightGrayColor().red255(), 170);
    TS_CHECK_EQ(ty::Color::darkGrayColor().red255(), 85);
    TS_CHECK(ty::Color::clearColor().isClear());
    TS_CHECK(!ty::Color::blackColor().isClear());
    TS_CHECK(ty::Color::blackColor() != ty::Color::whiteColor());

    // HTML 形式の往復（'#rrggbb'）
    const ty::Color original(0.2, 0.4, 0.6, 1.0);
    const std::string html = original.HTMLFormat();
    TS_CHECK_EQ(html, std::string("#336699"));
    const ty::Color parsed = ty::Color::colorWithHTMLFormat(html);
    TS_CHECK(parsed == original);
    TS_CHECK_EQ(parsed.red255(), 51);
    TS_CHECK_EQ(parsed.green255(), 102);
    TS_CHECK_EQ(parsed.blue255(), 153);

    // '#' 無し・短すぎる文字列は黒
    TS_CHECK(ty::Color::colorWithHTMLFormat("336699") == ty::Color::blackColor());
    TS_CHECK(ty::Color::colorWithHTMLFormat("") == ty::Color::blackColor());

    // '#rrggbbaa' 拡張（移植後の独自拡張）
    const ty::Color withAlpha = ty::Color::colorWithHTMLFormat("#ff000080");
    TS_CHECK_EQ(withAlpha.red255(), 255);
    TS_CHECK_EQ(withAlpha.alpha255(), 128);

    // isEqual は 0-255 に量子化して比較する
    TS_CHECK(ty::Color(0.5001, 0.5, 0.5, 1.0).isEqual(ty::Color(0.5, 0.5, 0.5, 1.0)));
    TS_CHECK(!ty::Color(0.5, 0.5, 0.5, 1.0).isEqual(ty::Color(0.5, 0.5, 0.5, 0.5)));

    // set() は以降の塗りつぶし色を変更する（原 -[NSColor set]）
    ty::Color::blueColor().set();
    TS_CHECK(ty::graphics::currentColor() == ty::Color::blueColor());
    ty::Color::blackColor().setFill();
    TS_CHECK(ty::graphics::currentColor() == ty::Color::blackColor());

    TS_CHECK(!original.description().empty());
}

// -----------------------------------------------------------------------------
// Bitmap（NSBitmapImageRep 相当・左下原点）
// -----------------------------------------------------------------------------
void testBitmapOrigin() {
    const ty::Ptr<ty::Bitmap> bitmap = ty::Bitmap::create(4, 4, true);
    TS_CHECK_EQ(bitmap->pixelsWide(), 4);
    TS_CHECK_EQ(bitmap->pixelsHigh(), 4);
    TS_CHECK_EQ(bitmap->bytesPerRow(), 16);
    TS_CHECK_EQ(bitmap->bitsPerPixel(), 32);
    TS_CHECK_EQ(bitmap->samplesPerPixel(), 4);
    TS_CHECK(bitmap->hasAlpha());
    TS_CHECK(bitmap->isValid());

    bitmap->setColorAt(ty::Color::redColor(), 0, 0);   // 左下
    bitmap->setColorAt(ty::Color::blueColor(), 0, 3);  // 左上

    // 内部バッファは「先頭行が最下行」。y == 0 は最後の行（行番号 height-1）に書かれる。
    const unsigned char* pixels = bitmap->bitmapData();
    const size_t lastRow = static_cast<size_t>(3) * 4u * 4u;  // (height-1) * width * 4
    TS_CHECK_EQ(static_cast<int>(pixels[lastRow + 0]), 255);  // 赤の R
    TS_CHECK_EQ(static_cast<int>(pixels[lastRow + 1]), 0);
    TS_CHECK_EQ(static_cast<int>(pixels[lastRow + 3]), 255);  // 不透明
    TS_CHECK_EQ(static_cast<int>(pixels[0]), 0);              // 青（y == 3）は先頭行
    TS_CHECK_EQ(static_cast<int>(pixels[2]), 255);            // 青の B

    // 範囲外アクセスは透明（例外は投げない）
    TS_CHECK(bitmap->colorAt(-1, 0).isClear());
    TS_CHECK(bitmap->colorAt(0, 4).isClear());
    bitmap->setColorAt(ty::Color::whiteColor(), 99, 99);  // 無視される

    // BMP に書いて読み直しても向きが保たれる（ボトムアップ BMP と一致）
    const ty::Data encoded = ty::ImageCodec::encodeBMP(*bitmap, true);
    const ty::Ptr<ty::Bitmap> decoded = ty::ImageCodec::decode(encoded);
    TS_CHECK(decoded != nullptr);
    TS_CHECK(decoded->colorAt(0, 0) == ty::Color::redColor());
    TS_CHECK(decoded->colorAt(0, 3) == ty::Color::blueColor());
    TS_CHECK_EQ(decoded->colorAt(0, 1).alpha255(), 0);
}

void testBitmapFill() {
    const ty::Ptr<ty::Bitmap> bitmap = ty::Bitmap::create(4, 4, true);

    // Copy は単純上書き
    bitmap->fillRect(ty::makeRect(0, 0, 2, 2), ty::Color::redColor(),
                     ty::CompositingOperation::Copy);
    TS_CHECK(bitmap->colorAt(1, 1) == ty::Color::redColor());
    TS_CHECK_EQ(bitmap->colorAt(2, 2).alpha255(), 0);
    // 矩形の外（y == 2）は塗られない
    TS_CHECK_EQ(bitmap->colorAt(1, 2).alpha255(), 0);

    // SourceOver: 白地に alpha 0.5 の赤 → 赤 255 / 緑 127 / 不透明
    const ty::Ptr<ty::Bitmap> over = ty::Bitmap::create(2, 2, true);
    over->fillRect(ty::makeRect(0, 0, 2, 2), ty::Color::whiteColor(),
                   ty::CompositingOperation::Copy);
    over->fillRect(ty::makeRect(0, 0, 2, 2), ty::Color(1.0, 0.0, 0.0, 0.5),
                   ty::CompositingOperation::SourceOver);
    TS_CHECK_EQ(over->colorAt(0, 0).red255(), 255);
    TS_CHECK_EQ(over->colorAt(0, 0).green255(), 127);
    TS_CHECK_EQ(over->colorAt(0, 0).alpha255(), 255);

    // Clear は透明化
    const ty::Ptr<ty::Bitmap> cleared = ty::Bitmap::create(2, 2, true);
    cleared->fillRect(ty::makeRect(0, 0, 2, 2), ty::Color::whiteColor(),
                      ty::CompositingOperation::Copy);
    cleared->fillRect(ty::makeRect(0, 0, 2, 2), ty::Color::redColor(),
                      ty::CompositingOperation::Clear);
    TS_CHECK_EQ(cleared->colorAt(0, 0).alpha255(), 0);
    cleared->fillRect(ty::makeRect(0, 0, 2, 2), ty::Color::whiteColor(),
                      ty::CompositingOperation::Copy);
    cleared->clearRect(ty::makeRect(0, 0, 1, 1));
    TS_CHECK_EQ(cleared->colorAt(0, 0).alpha255(), 0);
    TS_CHECK_EQ(cleared->colorAt(1, 1).red255(), 255);

    // PlusLighter は加算合成（255 で飽和）
    const ty::Ptr<ty::Bitmap> lighter = ty::Bitmap::create(1, 1, true);
    lighter->fillRect(ty::makeRect(0, 0, 1, 1), ty::Color(0.4, 0.4, 0.4, 1.0),
                      ty::CompositingOperation::Copy);
    lighter->fillRect(ty::makeRect(0, 0, 1, 1), ty::Color(0.4, 0.4, 0.4, 1.0),
                      ty::CompositingOperation::PlusLighter);
    TS_CHECK_EQ(lighter->colorAt(0, 0).red255(), 204);
    lighter->fillRect(ty::makeRect(0, 0, 1, 1), ty::Color::whiteColor(),
                      ty::CompositingOperation::PlusLighter);
    TS_CHECK_EQ(lighter->colorAt(0, 0).red255(), 255);

    // 負の原点・はみ出す矩形でも落ちない
    bitmap->fillRect(ty::makeRect(-2, -2, 4, 4), ty::Color::greenColor(),
                     ty::CompositingOperation::Copy);
    TS_CHECK(bitmap->colorAt(0, 0) == ty::Color::greenColor());
}

void testBitmapTransfer() {
    const ty::Ptr<ty::Bitmap> source = ty::Bitmap::create(4, 4, true);
    for (int y = 0; y < 4; ++y) {
        for (int x = 0; x < 4; ++x) {
            source->setPixel(x, y, static_cast<unsigned char>(x * 10),
                             static_cast<unsigned char>(y * 10), 0, 255);
        }
    }

    // copyRegion は新しいビットマップを返す
    const ty::Ptr<ty::Bitmap> region = source->copyRegion(ty::makeRect(1, 1, 2, 2));
    TS_CHECK_EQ(region->width(), 2);
    TS_CHECK_EQ(region->height(), 2);
    TS_CHECK(region->colorAt(0, 0) == source->colorAt(1, 1));
    TS_CHECK(region->colorAt(1, 1) == source->colorAt(2, 2));

    // blit（sourceRect 指定）
    const ty::Ptr<ty::Bitmap> dest = ty::Bitmap::create(4, 4, true);
    dest->blit(*source, ty::makePoint(0.0, 0.0), ty::makeRect(1, 1, 2, 2),
               ty::CompositingOperation::Copy);
    TS_CHECK(dest->colorAt(0, 0) == source->colorAt(1, 1));
    TS_CHECK(dest->colorAt(1, 1) == source->colorAt(2, 2));
    TS_CHECK_EQ(dest->colorAt(2, 0).alpha255(), 0);

    // 全体 blit
    const ty::Ptr<ty::Bitmap> whole = ty::Bitmap::create(4, 4, true);
    whole->blit(*source, ty::makePoint(0.0, 0.0), ty::CompositingOperation::Copy);
    TS_CHECK(whole->colorAt(3, 3) == source->colorAt(3, 3));

    // drawScaled はニアレストネイバー（x*sw/dw で写像する）
    const ty::Ptr<ty::Bitmap> small = ty::Bitmap::create(2, 2, true);
    small->setPixel(0, 0, 255, 0, 0, 255);
    small->setPixel(1, 0, 0, 255, 0, 255);
    small->setPixel(0, 1, 0, 0, 255, 255);
    small->setPixel(1, 1, 255, 255, 0, 255);

    const ty::Ptr<ty::Bitmap> big = ty::Bitmap::create(4, 4, true);
    big->drawScaled(*small, ty::makeRect(0, 0, 4, 4), ty::makeRect(0, 0, 2, 2),
                    ty::CompositingOperation::Copy);
    TS_CHECK(big->colorAt(0, 0) == small->colorAt(0, 0));
    TS_CHECK(big->colorAt(1, 1) == small->colorAt(0, 0));
    TS_CHECK(big->colorAt(2, 0) == small->colorAt(1, 0));
    TS_CHECK(big->colorAt(2, 2) == small->colorAt(1, 1));
    TS_CHECK(big->colorAt(3, 3) == small->colorAt(1, 1));

    // copy() は独立した複製
    const ty::Ptr<ty::Bitmap> duplicate = source->copy();
    duplicate->setPixel(0, 0, 1, 2, 3, 4);
    TS_CHECK_EQ(source->colorAt(0, 0).red255(), 0);
}

void testBitmapConversions() {
    // applyPackedAlpha: 左半分が画像、右半分がマスク（黒＝不透明）
    const ty::Ptr<ty::Bitmap> packed = ty::Bitmap::create(4, 2, true);
    for (int y = 0; y < 2; ++y) {
        packed->setPixel(0, y, 255, 0, 0, 255);
        packed->setPixel(1, y, 255, 0, 0, 255);
        packed->setPixel(2, y, 0, 0, 0, 255);        // 黒 = 不透明
        packed->setPixel(3, y, 255, 255, 255, 255);  // 白 = 透明
    }
    packed->applyPackedAlpha();
    TS_CHECK_EQ(packed->width(), 2);  // マスク半分は切り落とされる
    TS_CHECK_EQ(packed->height(), 2);
    TS_CHECK_EQ(packed->colorAt(0, 0).alpha255(), 255);
    TS_CHECK_EQ(packed->colorAt(0, 0).red255(), 255);
    TS_CHECK_EQ(packed->colorAt(1, 0).alpha255(), 0);
    TS_CHECK_EQ(packed->colorAt(1, 0).red255(), 0);

    // applyMaskImage: マスク（黒＝不透明）からアルファを合成
    const ty::Ptr<ty::Bitmap> image = ty::Bitmap::create(2, 1, true);
    image->setPixel(0, 0, 200, 100, 50, 255);
    image->setPixel(1, 0, 200, 100, 50, 255);
    const ty::Ptr<ty::Bitmap> mask = ty::Bitmap::create(2, 1, true);
    mask->setPixel(0, 0, 0, 0, 0, 255);
    mask->setPixel(1, 0, 255, 255, 255, 255);
    image->applyMaskImage(*mask);
    TS_CHECK_EQ(image->colorAt(0, 0).alpha255(), 255);
    TS_CHECK_EQ(image->colorAt(0, 0).red255(), 200);
    TS_CHECK_EQ(image->colorAt(1, 0).alpha255(), 0);

    // サイズの違うマスクは無視される（警告ログのみ）
    const ty::Ptr<ty::Bitmap> wrongMask = ty::Bitmap::create(3, 1, true);
    const ty::Ptr<ty::Bitmap> untouched = ty::Bitmap::create(2, 1, true);
    untouched->fillRect(ty::makeRect(0, 0, 2, 1), ty::Color::redColor(),
                        ty::CompositingOperation::Copy);
    untouched->applyMaskImage(*wrongMask);
    TS_CHECK_EQ(untouched->colorAt(0, 0).red255(), 255);

    // applyTransparentLeftTop: 左上画素の色を透明色として扱う
    const ty::Ptr<ty::Bitmap> keyed = ty::Bitmap::create(2, 2, true);
    keyed->fillRect(ty::makeRect(0, 0, 2, 2), ty::Color::greenColor(),
                    ty::CompositingOperation::Copy);
    keyed->setPixel(0, 0, 255, 0, 0, 255);  // 左下だけ赤
    keyed->applyTransparentLeftTop();
    TS_CHECK_EQ(keyed->colorAt(0, 1).alpha255(), 0);  // 左上（緑）は透明
    TS_CHECK_EQ(keyed->colorAt(1, 1).alpha255(), 0);
    TS_CHECK_EQ(keyed->colorAt(0, 0).alpha255(), 255);
    TS_CHECK_EQ(keyed->colorAt(0, 0).red255(), 255);

    // monocro: 3 バイトの LUT（RGB 係数）で単色化
    const ty::Ptr<ty::Bitmap> mono = ty::Bitmap::create(1, 1, true);
    mono->fillRect(ty::makeRect(0, 0, 1, 1), ty::Color::whiteColor(),
                   ty::CompositingOperation::Copy);
    const unsigned char sample[3] = {255, 0, 0};
    mono->monocro(sample);
    TS_CHECK_EQ(mono->colorAt(0, 0).red255(), 255);
    TS_CHECK_EQ(mono->colorAt(0, 0).green255(), 0);
    TS_CHECK_EQ(mono->colorAt(0, 0).blue255(), 0);

    // negate は alpha を変えずに RGB を反転
    const ty::Ptr<ty::Bitmap> negative = ty::Bitmap::create(1, 1, true);
    negative->setPixel(0, 0, 0, 10, 250, 128);
    negative->negate();
    TS_CHECK_EQ(negative->colorAt(0, 0).red255(), 255);
    TS_CHECK_EQ(negative->colorAt(0, 0).green255(), 245);
    TS_CHECK_EQ(negative->colorAt(0, 0).blue255(), 5);
    TS_CHECK_EQ(negative->colorAt(0, 0).alpha255(), 128);

    // divideHorizontally は横方向に等分する
    const ty::Ptr<ty::Bitmap> strip = ty::Bitmap::create(4, 2, true);
    for (int y = 0; y < 2; ++y) {
        strip->setPixel(0, y, 10, 0, 0, 255);
        strip->setPixel(1, y, 20, 0, 0, 255);
        strip->setPixel(2, y, 30, 0, 0, 255);
        strip->setPixel(3, y, 40, 0, 0, 255);
    }
    std::vector<ty::Ptr<ty::Bitmap>> pieces;
    strip->divideHorizontally(2, &pieces);
    TS_CHECK_EQ(pieces.size(), static_cast<size_t>(2));
    if (pieces.size() == 2) {
        TS_CHECK_EQ(pieces[0]->width(), 2);
        TS_CHECK_EQ(pieces[0]->colorAt(0, 0).red255(), 10);
        TS_CHECK_EQ(pieces[0]->colorAt(1, 0).red255(), 20);
        TS_CHECK_EQ(pieces[1]->colorAt(0, 0).red255(), 30);
        TS_CHECK_EQ(pieces[1]->colorAt(1, 0).red255(), 40);
    }
}

// -----------------------------------------------------------------------------
// Image（NSImage 相当）
// -----------------------------------------------------------------------------
void testImageFocus() {
    TS_CHECK(ty::graphics::currentTarget() == nullptr);

    const ty::Ptr<ty::Image> image = ty::Image::imageWithSize(4, 4);
    image->lockFocus();
    TS_CHECK(ty::graphics::currentTarget() == image.get());
    TS_CHECK(image->isFocused());
    // 入れ子の lockFocus はスタックとして積まれる
    image->lockFocus();
    TS_CHECK(ty::graphics::currentTarget() == image.get());
    image->unlockFocus();
    TS_CHECK(ty::graphics::currentTarget() == image.get());
    image->unlockFocus();
    TS_CHECK(ty::graphics::currentTarget() == nullptr);
    TS_CHECK(!image->isFocused());

    // 対応しない unlockFocus は描画先スタックを壊さない
    image->unlockFocus();
    TS_CHECK(ty::graphics::currentTarget() == nullptr);
}

void testImageComposition() {
    const ty::Ptr<ty::Image> target = ty::Image::imageWithSize(4, 4);
    const ty::Ptr<ty::Image> source = ty::Image::imageWithSize(1, 1);
    source->fillWithColor(ty::Color::redColor());

    target->lockFocus();
    // compositeToPoint は「自分を現在の描画先へ」合成する
    source->compositeToPoint(ty::makePoint(1.0, 1.0), ty::CompositingOperation::Copy);
    // fromRect 指定版
    source->compositeToPointFromRect(ty::makePoint(3.0, 3.0), ty::makeRect(0, 0, 1, 1),
                                     ty::CompositingOperation::Copy);
    // drawInRect（拡大）も現在の描画先へ
    source->drawInRect(ty::makeRect(0, 0, 2, 2), ty::makeRect(0, 0, 1, 1),
                       ty::CompositingOperation::Copy);
    target->unlockFocus();

    TS_CHECK(target->bitmap()->colorAt(1, 1) == ty::Color::redColor());
    TS_CHECK(target->bitmap()->colorAt(3, 3) == ty::Color::redColor());
    TS_CHECK(target->bitmap()->colorAt(0, 0) == ty::Color::redColor());
    TS_CHECK_EQ(target->bitmap()->colorAt(2, 2).alpha255(), 0);

    // 描画先が無いときは何もしない（原 nil コンテキストと同じ）
    const ty::Ptr<ty::Image> orphan = ty::Image::imageWithSize(2, 2);
    orphan->compositeToPoint(ty::makePoint(0.0, 0.0), ty::CompositingOperation::Copy);
    TS_CHECK_EQ(orphan->bitmap()->colorAt(0, 0).alpha255(), 0);

    // 自分自身への合成はコピーを取ってから行うので破壊されない
    const ty::Ptr<ty::Image> self = ty::Image::imageWithSize(2, 2);
    self->bitmap()->setColorAt(ty::Color::redColor(), 0, 0);
    self->bitmap()->setColorAt(ty::Color::greenColor(), 1, 0);
    self->bitmap()->setColorAt(ty::Color::blueColor(), 0, 1);
    self->bitmap()->setColorAt(ty::Color::whiteColor(), 1, 1);
    self->lockFocus();
    self->compositeToPoint(ty::makePoint(1.0, 0.0), ty::CompositingOperation::Copy);
    self->unlockFocus();
    // 1 列ずらした結果：dest(1,0) <- src(0,0)、dest(1,1) <- src(0,1)
    TS_CHECK(self->bitmap()->colorAt(0, 0) == ty::Color::redColor());
    TS_CHECK(self->bitmap()->colorAt(1, 0) == ty::Color::redColor());
    TS_CHECK(self->bitmap()->colorAt(0, 1) == ty::Color::blueColor());
    TS_CHECK(self->bitmap()->colorAt(1, 1) == ty::Color::blueColor());

    // size と bitmap の関係
    const ty::Ptr<ty::Image> sized = ty::Image::imageWithSize(ty::makeSize(10.0, 20.0));
    TS_CHECK_EQ(sized->width(), 10);
    TS_CHECK_EQ(sized->height(), 20);
    TS_CHECK_EQ(sized->size().width, 10.0);
    TS_CHECK_EQ(sized->size().height, 20.0);
    TS_CHECK(sized->bitmap() != nullptr);
    TS_CHECK_EQ(sized->bitmap()->pixelsWide(), 10);
    TS_CHECK_EQ(sized->bitmap()->pixelsHigh(), 20);
    TS_CHECK_EQ(sized->representationsCount(), 1);
    TS_CHECK(sized->isValid());

    // デコードできないデータからは nil（nullptr）
    TS_CHECK(ty::Image::imageWithData(ty::Data::withBytes("junk", 4)) == nullptr);
}

// -----------------------------------------------------------------------------
// ImageCodec（BMP 内蔵デコーダ）
// -----------------------------------------------------------------------------
void testImageCodec() {
    const ty::Ptr<ty::Bitmap> bitmap = ty::Bitmap::create(3, 2, true);
    bitmap->setPixel(0, 0, 255, 0, 0, 255);
    bitmap->setPixel(1, 0, 0, 255, 0, 128);
    bitmap->setPixel(2, 0, 0, 0, 255, 255);
    bitmap->setPixel(0, 1, 10, 20, 30, 255);
    bitmap->setPixel(1, 1, 40, 50, 60, 200);
    bitmap->setPixel(2, 1, 70, 80, 90, 255);

    // 32bit（アルファ付き）往復
    const ty::Data withAlpha = ty::ImageCodec::encodeBMP(*bitmap, true);
    TS_CHECK_EQ(ty::ImageCodec::sniffFormat(withAlpha), std::string("BMP"));
    const ty::Ptr<ty::Bitmap> decoded32 = ty::ImageCodec::decode(withAlpha);
    TS_CHECK(decoded32 != nullptr);
    TS_CHECK_EQ(decoded32->width(), 3);
    TS_CHECK_EQ(decoded32->height(), 2);
    for (int y = 0; y < 2; ++y) {
        for (int x = 0; x < 3; ++x) {
            TS_CHECK(decoded32->colorAt(x, y) == bitmap->colorAt(x, y));
        }
    }

    // 24bit（アルファ無し）往復
    const ty::Data noAlpha = ty::ImageCodec::encodeBMP(*bitmap, false);
    const ty::Ptr<ty::Bitmap> decoded24 = ty::ImageCodec::decode(noAlpha);
    TS_CHECK(decoded24 != nullptr);
    TS_CHECK_EQ(decoded24->colorAt(0, 0).red255(), 255);
    TS_CHECK_EQ(decoded24->colorAt(1, 0).green255(), 255);
    // 24bit はアルファが無いので不透明として読む
    TS_CHECK_EQ(decoded24->colorAt(1, 1).alpha255(), 255);
    TS_CHECK_EQ(decoded24->colorAt(1, 1).blue255(), 60);

    // sniffFormat はマジックバイトで判定する
    const unsigned char pngMagic[] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    TS_CHECK_EQ(ty::ImageCodec::sniffFormat(ty::Data(pngMagic, sizeof(pngMagic))),
                std::string("PNG"));
    const unsigned char jpgMagic[] = {0xFF, 0xD8, 0xFF, 0xE0};
    TS_CHECK_EQ(ty::ImageCodec::sniffFormat(ty::Data(jpgMagic, sizeof(jpgMagic))),
                std::string("JPG"));
    TS_CHECK_EQ(ty::ImageCodec::sniffFormat(ty::Data("GIF89a", 6)), std::string("GIF"));
    const unsigned char tiffLE[] = {'I', 'I', 0x2A, 0x00};
    TS_CHECK_EQ(ty::ImageCodec::sniffFormat(ty::Data(tiffLE, sizeof(tiffLE))),
                std::string("TIFF"));
    const unsigned char tiffBE[] = {'M', 'M', 0x00, 0x2A};
    TS_CHECK_EQ(ty::ImageCodec::sniffFormat(ty::Data(tiffBE, sizeof(tiffBE))),
                std::string("TIFF"));
    TS_CHECK_EQ(ty::ImageCodec::sniffFormat(ty::Data("xy", 2)), std::string("unknown"));
    // 2 バイト未満は判定しない
    TS_CHECK_EQ(ty::ImageCodec::sniffFormat(ty::Data("B", 1)), std::string("unknown"));

    // デコードできないデータは nullptr
    TS_CHECK(ty::ImageCodec::decode(ty::Data("not an image", 12)) == nullptr);
    TS_CHECK(ty::ImageCodec::decode(ty::Data()) == nullptr);
    TS_CHECK(ty::ImageCodec::decode(ty::Data("BM", 2)) == nullptr);  // ヘッダ不足

    // 拡張子判定
    TS_CHECK(ty::ImageCodec::canDecodePath("a/b.bmp"));
    TS_CHECK(ty::ImageCodec::canDecodePath("a/b.BMP"));
    TS_CHECK(ty::ImageCodec::canDecodePath("a/b.dib"));
    // PNG/JPEG はデコーダ未登録なので不可
    TS_CHECK(!ty::ImageCodec::canDecodePath("a/b.png"));

    // Bitmap のファクトリ経由でも同じ結果
    TS_CHECK(ty::Bitmap::bitmapWithData(withAlpha) != nullptr);
    TS_CHECK(ty::Bitmap::bitmapWithData(ty::Data("junk", 4)) == nullptr);
}

// -----------------------------------------------------------------------------
// graphics（現在の描画色と描画先スタック）
// -----------------------------------------------------------------------------
void testGraphics() {
    const ty::Ptr<ty::Image> image = ty::Image::imageWithSize(8, 8);
    image->lockFocus();

    // fillRect は現在の描画色を使う（原 -[NSColor set] + NSRectFill）
    ty::setCurrentColor(ty::Color::redColor());
    TS_CHECK(ty::graphics::currentColor() == ty::Color::redColor());
    ty::graphics::fillRect(ty::makeRect(0, 0, 2, 2));
    TS_CHECK(image->bitmap()->colorAt(0, 0) == ty::Color::redColor());
    TS_CHECK(image->bitmap()->colorAt(1, 1) == ty::Color::redColor());

    // 色を明示する版
    ty::graphics::fillRect(ty::makeRect(2, 0, 1, 1), ty::Color::whiteColor());
    TS_CHECK(image->bitmap()->colorAt(2, 0) == ty::Color::whiteColor());

    // eraseRect は透明化
    ty::graphics::eraseRect(ty::makeRect(0, 0, 2, 2));
    TS_CHECK_EQ(image->bitmap()->colorAt(0, 0).alpha255(), 0);

    // strokeRect は枠だけを描く
    ty::graphics::strokeRect(ty::makeRect(0, 2, 4, 4), ty::Color::blueColor(), 1.0);
    TS_CHECK(image->bitmap()->colorAt(0, 2) == ty::Color::blueColor());
    TS_CHECK(image->bitmap()->colorAt(3, 2) == ty::Color::blueColor());
    TS_CHECK(image->bitmap()->colorAt(0, 5) == ty::Color::blueColor());
    TS_CHECK_EQ(image->bitmap()->colorAt(1, 3).alpha255(), 0);

    // drawLine（Bresenham）
    ty::graphics::drawLine(ty::makePoint(0.0, 7.0), ty::makePoint(3.0, 7.0),
                           ty::Color::greenColor(), 1.0);
    TS_CHECK(image->bitmap()->colorAt(0, 7) == ty::Color::greenColor());
    TS_CHECK(image->bitmap()->colorAt(2, 7) == ty::Color::greenColor());
    TS_CHECK(image->bitmap()->colorAt(3, 7) == ty::Color::greenColor());
    TS_CHECK_EQ(image->bitmap()->colorAt(4, 7).alpha255(), 0);

    // saveState / restoreState は描画先と色を復元する
    const ty::graphics::State saved = ty::graphics::saveState();
    TS_CHECK(saved.target == image.get());
    TS_CHECK(saved.color == ty::Color::redColor());

    image->unlockFocus();
    TS_CHECK(ty::graphics::currentTarget() == nullptr);
    ty::graphics::restoreState(saved);
    TS_CHECK(ty::graphics::currentTarget() == image.get());
    TS_CHECK(ty::graphics::currentColor() == ty::Color::redColor());

    // 後始末（スタックを空に戻す）
    ty::graphics::popTarget();
    TS_CHECK(ty::graphics::currentTarget() == nullptr);
    ty::setCurrentColor(ty::Color::blackColor());
}

// -----------------------------------------------------------------------------
// Font / GlyphProvider
// -----------------------------------------------------------------------------
class FixedGlyphProvider : public ty::GlyphProvider {
public:
    double advance(const ty::Font& font, char32_t c) const override {
        (void)font;
        (void)c;
        return 7.0;
    }
};

void testFont() {
    const ty::Font font("Test", 20.0);
    TS_CHECK_EQ(font.fontName(), std::string("Test"));
    TS_CHECK_EQ(font.pointSize(), 20.0);

    // 無頭の字形供給は「半角 = size/2、全角 = size、行高 = size*1.2」（移植ガイド §8）
    TS_CHECK_EQ(font.advance(U'A'), 10.0);
    TS_CHECK_EQ(font.advance(U'あ'), 20.0);
    TS_CHECK_EQ(font.advance(U'\t'), 40.0);
    TS_CHECK_EQ(font.advance(0x01), 0.0);

    TS_CHECK_EQ(font.lineHeight(), 24.0);
    TS_CHECK_EQ(font.ascent(), 20.0);
    TS_CHECK_EQ(font.descent(), 4.0);

    const ty::Size measured = font.measure("ABあ");
    TS_CHECK_EQ(measured.width, 40.0);
    TS_CHECK_EQ(measured.height, 24.0);

    const ty::Rect fontRect = font.boundingRectForFont();
    TS_CHECK_EQ(fontRect.origin.y, -4.0);
    TS_CHECK_EQ(fontRect.size.width, 20.0);
    TS_CHECK_EQ(fontRect.size.height, 24.0);

    const ty::Rect glyphRect = font.boundingRectForGlyph(U'A');
    TS_CHECK_EQ(glyphRect.size.width, 10.0);
    TS_CHECK_EQ(glyphRect.size.height, 20.0);

    // 標準フォント
    TS_CHECK(ty::Font::boldSystemFontOfSize(12.0).isBold());
    TS_CHECK(!ty::Font::systemFontOfSize(12.0).isBold());
    TS_CHECK(ty::Font::fontWithName("Test", 20.0).isEqual(font));
    TS_CHECK(!ty::Font::fontWithName("Test", 21.0).isEqual(font));
    TS_CHECK_EQ(ty::Font::monospacedFontOfSize(10.0).fontName(), std::string("Courier"));
    TS_CHECK(!font.description().empty());

    // GlyphProvider を差し替えるとメトリクスが変わる
    TS_CHECK(ty::glyphProvider() != nullptr);
    ty::setGlyphProvider(ty::make<FixedGlyphProvider>());
    TS_CHECK_EQ(ty::Font("Test", 20.0).advance(U'A'), 7.0);
    TS_CHECK_EQ(ty::Font("Test", 20.0).advance(U'あ'), 7.0);
    // nullptr を渡すと無頭実装へ戻る
    ty::setGlyphProvider(nullptr);
    TS_CHECK_EQ(ty::Font("Test", 20.0).advance(U'A'), 10.0);
}

// -----------------------------------------------------------------------------
// TextLayout（NSAttributedString / NSTextStorage / NSLayoutManager 相当）
// -----------------------------------------------------------------------------
void testTextLayout() {
    ty::TextAttributes attributes;
    attributes.font = ty::Font("Test", 10.0);
    attributes.foregroundColor = ty::Color::whiteColor();

    ty::AttributedString attributed("abc", attributes);
    TS_CHECK_EQ(attributed.length(), 3);
    TS_CHECK_EQ(attributed.attributesAtIndex(0).font.pointSize(), 10.0);
    TS_CHECK(attributed.attributesAtIndex(0).foregroundColor == ty::Color::whiteColor());

    attributed.addAttribute(ty::NSForegroundColorAttributeName, ty::Color::blueColor());
    TS_CHECK(attributed.attributesAtIndex(0).foregroundColor == ty::Color::blueColor());
    attributed.addAttribute(ty::NSShadowAttributeName, ty::Value(true));
    TS_CHECK(attributed.attributesAtIndex(0).shadowed);

    // 属性辞書への往復（TextAttributes::toDictionary / fromDictionary）
    ty::TextAttributes rich;
    rich.font = ty::Font("Test", 10.0);
    rich.foregroundColor = ty::Color::redColor();
    rich.shadowed = true;
    rich.shadowOffset = ty::makePoint(2.0, -2.0);
    rich.shadowColor = ty::Color::greenColor();
    rich.underlined = true;
    const ty::Dictionary dictionary = rich.toDictionary();
    const ty::TextAttributes restored = ty::TextAttributes::fromDictionary(dictionary);
    TS_CHECK(restored.shadowed);
    TS_CHECK(restored.underlined);
    TS_CHECK_EQ(restored.shadowOffset.x, 2.0);
    TS_CHECK(restored.shadowColor == ty::Color::greenColor());
    TS_CHECK(restored.foregroundColor == ty::Color::redColor());
    TS_CHECK_EQ(restored.font.pointSize(), 10.0);

    // TextStorage の文字置換・追加
    ty::TextStorage storage("abcdef", attributes);
    storage.replaceCharactersInRange(ty::makeRange(2, 2), "XY");
    TS_CHECK_EQ(storage.string(), std::string("abXYef"));
    storage.appendAttributedString(ty::AttributedString("!"));
    TS_CHECK_EQ(storage.string(), std::string("abXYef!"));

    // LayoutManager: 文字とグリフは 1:1
    const ty::Ptr<ty::LayoutManager> layout = ty::make<ty::LayoutManager>();
    layout->addTextContainer(ty::make<ty::TextContainer>(ty::makeSize(64.0, 64.0)));
    TS_CHECK_EQ(layout->textContainers().size(), static_cast<size_t>(1));
    layout->removeTextContainerAtIndex(0);
    TS_CHECK_EQ(layout->textContainers().size(), static_cast<size_t>(0));
    layout->removeTextContainerAtIndex(5);  // 範囲外は無視

    // 影付き描画：本体は前景色、影は offset の分だけずれた位置に描かれる
    ty::TextAttributes drawAttributes;
    drawAttributes.font = ty::Font("Test", 8.0);  // 半角の送り幅 = 4、グリフ高さ = 8
    drawAttributes.foregroundColor = ty::Color::whiteColor();
    drawAttributes.shadowed = true;
    drawAttributes.shadowColor = ty::Color::redColor();
    drawAttributes.shadowOffset = ty::makePoint(3.0, 0.0);

    const ty::Ptr<ty::TextStorage> drawStorage = ty::make<ty::TextStorage>("A", drawAttributes);
    layout->replaceTextStorage(drawStorage);
    TS_CHECK_EQ(static_cast<int>(layout->glyphAtIndex(0)), static_cast<int>('A'));

    const ty::Ptr<ty::Image> image = ty::Image::imageWithSize(32, 24);
    image->lockFocus();
    layout->drawGlyphsForGlyphRange(ty::makeRange(0, 1), ty::makePoint(0.0, 8.0));
    image->unlockFocus();

    TS_CHECK(image->bitmap()->colorAt(0, 10) == ty::Color::whiteColor());   // 本体
    TS_CHECK(image->bitmap()->colorAt(5, 10) == ty::Color::redColor());     // 影のみの領域
    TS_CHECK_EQ(image->bitmap()->colorAt(7, 10).alpha255(), 0);             // 影の外側

    // 下線はベースライン直下に描かれる
    ty::TextAttributes underlineAttributes;
    underlineAttributes.font = ty::Font("Test", 8.0);
    underlineAttributes.foregroundColor = ty::Color::greenColor();
    underlineAttributes.underlined = true;
    layout->replaceTextStorage(ty::make<ty::TextStorage>("A", underlineAttributes));
    image->fillWithColor(ty::Color::clearColor());
    image->lockFocus();
    layout->drawGlyphsForGlyphRange(ty::makeRange(0, 1), ty::makePoint(0.0, 8.0));
    image->unlockFocus();
    TS_CHECK(image->bitmap()->colorAt(0, 7) == ty::Color::greenColor());

    // boundingRectForGlyphRange: 幅は送り幅の合計、高さは行高
    ty::TextAttributes boundsAttributes;
    boundsAttributes.font = ty::Font("Test", 10.0);  // 送り幅 5 / 行高 12 / descent 2
    layout->replaceTextStorage(ty::make<ty::TextStorage>("ABC", boundsAttributes));
    const ty::Rect bounds =
        layout->boundingRectForGlyphRange(ty::makeRange(0, 3), ty::makePoint(10.0, 20.0));
    TS_CHECK_EQ(bounds.origin.x, 10.0);
    TS_CHECK_EQ(bounds.origin.y, 18.0);
    TS_CHECK_EQ(bounds.size.width, 15.0);
    TS_CHECK_EQ(bounds.size.height, 12.0);

    // 文字範囲とグリフ範囲は同じ（文字＝グリフ）
    const ty::Range glyphRange = layout->glyphRangeForCharacterRange(ty::makeRange(1, 2));
    TS_CHECK_EQ(glyphRange.location, 1);
    TS_CHECK_EQ(glyphRange.length, 2);
    ty::Range actualCharacter = ty::zeroRange();
    layout->glyphRangeForCharacterRange(ty::makeRange(2, 99), &actualCharacter);
    TS_CHECK_EQ(actualCharacter.length, 1);  // "ABC" なので 1 文字に切り詰め
}

}  // namespace

int main() {
    ts::setFile("foundation_imaging_test.cpp");

    TS_RUN(testColor);
    TS_RUN(testBitmapOrigin);
    TS_RUN(testBitmapFill);
    TS_RUN(testBitmapTransfer);
    TS_RUN(testBitmapConversions);
    TS_RUN(testImageFocus);
    TS_RUN(testImageComposition);
    TS_RUN(testImageCodec);
    TS_RUN(testGraphics);
    TS_RUN(testFont);
    TS_RUN(testTextLayout);

    return ts::finish();
}
