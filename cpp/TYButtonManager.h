// =============================================================================
//  ty/TYButtonManager.h
//  移植元：source/TYButtonManager.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYBUTTONMANAGER_H
#define TY_TYBUTTONMANAGER_H

#include <string>
#include <vector>

#include "Foundation.h"

namespace ty {

class TYStageManager;

// 移植メモ：
//   原 TYButtonManager.h と TYExtraButtonManager.h は、同じ TYButton クラスを
//   別々のメンバ構成で二重に宣言している（同一バイナリには共存できない）。
//   C++ ではクラス定義を 1 箇所にしか置けないため、TYButton は本ヘッダで
//   （両方のメンバを併せて）定義し、TYExtraButtonManager.h から include する。
//   また両ヘッダに重複していた enum（下記）も本ヘッダに一本化する。
enum {
    TYButtonUnInitialize = -1,
    TYButtonNoSelected = 0,
};

// 画像ボタン。原 @interface TYButton : NSObject <NSCopying>
//   （NSCopying は Ptr<TYButton> のコピーで代替するため宣言しない）
class TYButton : public Object {
public:
    // 原 -initWithID:image:selectedImage:rect:（TYButtonManager.h 側）
    TYButton(const Value& no, Ptr<Image> unselImage, Ptr<Image> selImage, Rect aRect);
    // 原 -initWithID:selectedImage:rect:（TYExtraButtonManager.h 側）
    TYButton(const Value& no, Ptr<Image> selImage, Rect aRect);
    ~TYButton() override = default;

    std::string className() const override { return "TYButton"; }

    void drawWithSelect(bool aBool);
    // 原 -(NSRect*)boundingRect（drawRect へのポインタを返していた）→ 値返しに変更
    Rect boundingRect() const { return drawRect; }
    Value idNo() const { return idno; }
    std::string description() const override;
    bool isOverlay() const { return false; }

protected:
    Value idno;  // 原 NSNumber *idno
    Ptr<Image> unselectedImage;
    Ptr<Image> selectedImage;
    Rect drawRect;
};

// （旧実装。現在 TYStageManager からは使われていない）
class TYButtonManager : public Object {
public:
    // 原 -initWithImage:
    explicit TYButtonManager(Ptr<Image> srcImage);
    ~TYButtonManager() override = default;

    std::string className() const override { return "TYButtonManager"; }

    Ptr<Image> image() const { return sourceImage_; }
    void addButton(const Value& no, const Value& x, const Value& y, const Value& width,
                   const Value& height, const Value& selx, const Value& sely);

    Data rectMap() const { return rectMap_; }
    int selectedButtonID();
    int incToIndex();  // 上キーを押した結果のインデックス
    int decToIndex();  // 下キーを押した結果のインデックス
    void initialButtonImage();
    void drawWithSelection(int status);

    std::string description() const override;

protected:
    TYStageManager* stageManager = nullptr;
    Ptr<Image> sourceImage_;  // 同名 getter があるため末尾 _
    std::vector<Ptr<TYButton>> btnArray;
    Ptr<Image> drawBuffer;
    int beforeSelection = TYButtonUnInitialize;
    Data rectMap_;  // 同名 getter があるため末尾 _
};

}  // namespace ty

#endif  // TY_TYBUTTONMANAGER_H
