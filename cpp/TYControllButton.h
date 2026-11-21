// =============================================================================
//  ty/TYControllButton.h
//  移植元：source/TYControllButton.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYCONTROLLBUTTON_H
#define TY_TYCONTROLLBUTTON_H

#include <string>

#include "Foundation.h"

namespace ty {

class TYCellImage;

// セルイメージを表示するコントロール（原 NSControl 派生）。
class TYControllButton : public Control {
public:
    // 原 -initWithFrame:cellImage:
    TYControllButton(Rect aFrame, Ptr<TYCellImage> aImage);
    ~TYControllButton() override = default;

    std::string className() const override { return "TYControllButton"; }

    Ptr<TYCellImage> cellImage() const { return cellImage_; }
    void changeCell(int aIndex);

    void mouseDown(Event* event) override;
    void rightMouseDown(Event* event) override;

protected:
    Ptr<TYCellImage> cellImage_;  // 同名 getter があるため末尾 _
};

}  // namespace ty

#endif  // TY_TYCONTROLLBUTTON_H
