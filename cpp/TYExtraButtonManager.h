// =============================================================================
//  ty/TYExtraButtonManager.h
//  移植元：source/TYExtraButtonManager.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYEXTRABUTTONMANAGER_H
#define TY_TYEXTRABUTTONMANAGER_H

#include <string>

#include "Foundation.h"
#include "TYButtonManager.h"  // 原 TYExtraButtonManager.h の TYButton / enum はここに一本化
#include "TYRespondRectManager.h"

namespace ty {

class TYCellImage;

// ボタン／スプライトボタン／カスタム選択肢を扱うモード制御クラス。
class TYExtraButtonManager : public TYRespondRectManager {
public:
    // 原 -initWithStageManager:sourceImage:
    TYExtraButtonManager(TYStageManager* manager, Ptr<Image> sImage);
    ~TYExtraButtonManager() override = default;

    std::string className() const override { return "TYExtraButtonManager"; }

    void addButton(const Value& no, const Value& x, const Value& y, const Value& width,
                   const Value& height, const Value& selx, const Value& sely);
    void addSpriteButton(const Value& no, const Value& sNo, const std::string& aString);
    void addCselButton(const Value& no, const Value& sNo, Ptr<TYCellImage> image, Point aPoint);
    void setNoSelectAction(const std::string& aStr);

    void initialButtonImage() override;  // override
    bool changeSelection(int index) override;  // override
    int selectedButtonID() override;
    void clear() override;

    Ptr<Image> sourceImage() const { return sourceImage_; }

protected:
    Ptr<Image> sourceImage_;  // 同名 getter があるため末尾 _
    std::string noSelectAction;
    bool isOverlayButton = false;  // 画像ボタン含有フラグ
    bool isSpriteButton = false;   // スプライトボタン含有フラグ
    bool isCustomSel = false;      // カスタム選択肢モードフラグ
};

// スプライトボタン。
class TYSpriteButton : public Object {
public:
    // 原 -initWithID:spriteNo:appendAction:
    TYSpriteButton(const Value& no, const Value& sNo, const std::string& string);
    ~TYSpriteButton() override = default;

    std::string className() const override { return "TYSpriteButton"; }

    Value idNo() const { return idno; }
    int spriteNo() const { return spriteNo_.intValue(); }
    std::string appendString() const { return appendAction; }

protected:
    Value idno;
    Value spriteNo_;  // 同名 getter があるため末尾 _
    std::string appendAction;
};

// カスタム選択肢ボタン。
class TYCselButton : public Object {
public:
    // 原 -initWithID:selctionNo:image:point:
    TYCselButton(const Value& no, int sNo, Ptr<TYCellImage> image, Point aPoint);
    ~TYCselButton() override = default;

    std::string className() const override { return "TYCselButton"; }

    void drawWithSelect(bool aBool);
    Value idNo() const { return idno; }
    int cselNo() const { return selNo; }

protected:
    Value idno;
    int selNo = 0;
    Ptr<TYCellImage> strImage;
    Point drawPoint;
};

}  // namespace ty

#endif  // TY_TYEXTRABUTTONMANAGER_H
