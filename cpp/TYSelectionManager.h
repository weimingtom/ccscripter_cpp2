// =============================================================================
//  ty/TYSelectionManager.h
//  移植元：source/TYSelectionManager.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYSELECTIONMANAGER_H
#define TY_TYSELECTIONMANAGER_H

#include "Foundation.h"
#include "TYRespondRectManager.h"

namespace ty {

class TYCellImage;

// 通常の選択肢モード（btnArray の要素は TYCellImage）。
class TYSelectionManager : public TYRespondRectManager {
public:
    // 原コードは init を実装していないため、基底のコンストラクタを継承する。
    using TYRespondRectManager::TYRespondRectManager;

    ~TYSelectionManager() override = default;

    std::string className() const override { return "TYSelectionManager"; }

    void initialButtonImage() override;
    bool changeSelection(int index) override;
};

}  // namespace ty

#endif  // TY_TYSELECTIONMANAGER_H
