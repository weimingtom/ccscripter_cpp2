// =============================================================================
//  ty/TYRespondRectManager.h
//  移植元：source/TYRespondRectManager.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYRESPONDRECTMANAGER_H
#define TY_TYRESPONDRECTMANAGER_H

#include <vector>

#include "Foundation.h"

namespace ty {

class TYStageManager;

// 選択肢モード、メニューモード、ボタンモードなどの時に画面を制御する抽象クラス
// MEMO:ボタンもそのうちこちらのサブクラスに移行させるか？
//
// 移植メモ：btnArray の要素は TYCellImage（TYSelectionManager）と
// TYButton / TYSpriteButton / TYCselButton（TYExtraButtonManager）が混在する。
// 原コードは id + respondsToSelector: で動的に判定していたため、
// 移植後は Ptr<Object> で保持し、.cpp 側で dynamic_cast して判定する。
class TYRespondRectManager : public Object {
public:
    explicit TYRespondRectManager(TYStageManager* manager);
    ~TYRespondRectManager() override = default;

    std::string className() const override { return "TYRespondRectManager"; }

    // 原 -addSelection:rect:（aButton は上記いずれかのオブジェクト）
    void addSelection(Ptr<Object> aButton, Rect rect);

    virtual void initialButtonImage();  // モード開始処理

    virtual int selectedButtonID();
    virtual int selectedIndex();
    int incToIndex();  // インデックスをひとつ増やす
    int decToIndex();  // インデックスをひとつ減らす
    Data rectMap() const { return rectMap_; }
    virtual bool changeSelection(int index);  // 変更があったかどうかを返り値で通知。

    virtual void draw();

    virtual void clear();

protected:
    TYStageManager* stageManager = nullptr;
    std::vector<Ptr<Object>> btnArray;  // 原 NSMutableArray *btnArray
    Ptr<Image> drawBuffer;
    int beforeSelection = -1;
    Data rectMap_;  // 原 NSMutableData *rectMap（同名 getter があるため末尾 _）
};

}  // namespace ty

#endif  // TY_TYRESPONDRECTMANAGER_H
