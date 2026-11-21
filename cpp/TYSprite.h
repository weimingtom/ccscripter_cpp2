// =============================================================================
//  ty/TYSprite.h
//  移植元：source/TYSprite.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYSPRITE_H
#define TY_TYSPRITE_H

#include <string>

#include "Foundation.h"

namespace ty {

// 立ち絵とスプライトを作るための抽象クラス
//
// 移植メモ：原 @interface は NSObject <NSCoding>。foundation に NSCoding 相当の
// インターフェースクラスが無いため、Coder を使う 2 メソッドを virtual で宣言する
// （docs/PORTING_GUIDE.md §6.8）。
class TYSprite : public Object {
public:
    TYSprite();
    ~TYSprite() override = default;

    std::string className() const override { return "TYSprite"; }

    virtual void loadImageFromPath();
    Ptr<Image> sourceImage();
    virtual void draw();
    Rect rect();
    void setCell(int cellNo);
    void convertAlphaOfFix();

    // implementation of NSCoding
    virtual void encodeWithCoder(Coder& coder) const;
    virtual bool decodeWithCoder(Coder& coder);

protected:
    Ptr<Image> sourceImage_;  // 原 NSImage *sourceImage（同名 getter があるため末尾 _）
    std::string imagePath;
    Point drawPoint;
    int alpha = 0;
};

// 原 #define SPRITE_ALPHA_MAX 255
inline constexpr int SPRITE_ALPHA_MAX = 255;

}  // namespace ty

#endif  // TY_TYSPRITE_H
