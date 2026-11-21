// =============================================================================
//  ty/foundation/ImageCodec.h
//  画像ファイル⇔ Bitmap の変換。NScripter の主形式は BMP のため BMP は内蔵。
//  PNG/JPEG などは registerDecoder() でバックエンドから追加する。
// =============================================================================
#ifndef TY_FOUNDATION_IMAGECODEC_H
#define TY_FOUNDATION_IMAGECODEC_H

#include <functional>
#include <string>
#include <vector>

#include "foundation/Bitmap.h"
#include "foundation/Data.h"
#include "foundation/Object.h"

namespace ty {

class ImageCodec {
public:
    // マジックバイトから形式を判定する（"BMP", "PNG", "JPG", "GIF", "TIFF", "unknown"）
    static std::string sniffFormat(const Data& data);

    // データをデコードする。失敗時は nullptr。
    static Ptr<Bitmap> decode(const Data& data);
    static Ptr<Bitmap> decodeFile(const std::string& path);

    // BMP エンコード（32bit / 24bit 非圧縮）
    static Data encodeBMP(const Bitmap& bitmap, bool withAlpha = true);

    // 追加デコーダの登録（戻り値は登録 ID。0 で解除）
    static int registerDecoder(std::function<Ptr<Bitmap>(const Data&)> decoder);
    static void unregisterDecoder(int id);

    // デコード可能な拡張子か
    static bool canDecodePath(const std::string& path);

private:
    static Ptr<Bitmap> decodeBMP(const Data& data);
};

}  // namespace ty

#endif  // TY_FOUNDATION_IMAGECODEC_H
