// =============================================================================
//  ty/TYNScrSprite.h
//  移植元：source/TYNScrSprite.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYNSCRSPRITE_H
#define TY_TYNSCRSPRITE_H

#include <string>

#include "Foundation.h"
#include "TYSprite.h"

namespace ty {

// NScriptで定義するところのスプライト
class TYNScrSprite : public TYSprite {
public:
    // 原 -initWithID:path:point:alpha:visible:
    //   alphaNum は nil 可（Value の isNone() で判定する）
    TYNScrSprite(int idNo, const std::string& aPath, Point point, const Value& alphaNum,
                 bool aBool);
    ~TYNScrSprite() override = default;

    std::string className() const override { return "TYNScrSprite"; }

    void moveX(const Value& x, const Value& y, const Value& alphaNum);
    void absoluteMoveX(const Value& x, const Value& y, const Value& alphaNum);
    void setVisible(bool aBool);
    bool visible() const { return visible_; }
    int spriteID() const { return spriteID_; }

    void draw() override;
    void loadImageFromPath() override;

    // 原 TYAnimationCellImage の delegate（didChangeCell:）実装。
    //   原 .h には宣言が無いが .m で実装しているため宣言する。
    void didChangeCell(Object* sender);

    std::string description() const override;

    // implementation of NSCoding
    void encodeWithCoder(Coder& coder) const override;
    bool decodeWithCoder(Coder& coder) override;

protected:
    int spriteID_ = 0;  // 原 int spriteID（同名 getter があるため末尾 _）
    bool visible_ = false;  // 原 BOOL visible（同名 getter があるため末尾 _）
    bool registDelegate = false;
};

// 原 extern NSString* const TYSpriteAnimationNotification
extern const std::string TYSpriteAnimationNotification;

}  // namespace ty

#endif  // TY_TYNSCRSPRITE_H
