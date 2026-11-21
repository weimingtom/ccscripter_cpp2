// =============================================================================
//  ty/TYCellImage.h
//  移植元：source/TYCellImage.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYCELLIMAGE_H
#define TY_TYCELLIMAGE_H

#include <string>
#include <vector>

#include "Foundation.h"

namespace ty {

// Cell構造を持つイメージ。複数のImageを保持し、現在指定されている番号のImageにメッセージを転送することで機能を実現する。
// imageに転送できない場合はArrayへの転送も試みる。
//
// 移植メモ：
//   原コードは NSObject で -forwardInvocation: により全メッセージを currentImage へ
//   転送していた（NSImage のカテゴリ TYCellImageExtension も参照）。
//   C++ には動的転送が無いため Image の派生クラスとし、
//   ・描画系は同名メソッドで隠蔽して currentImage へ転送する
//   ・その他の Image の状態（size 等）は changeCell() で currentImage に同期させる
//   という方針で移植する（Image 側の描画メソッドが非 virtual のため）。
class TYCellImage : public Image {
public:
    // 原 -initWithImages:
    explicit TYCellImage(const std::vector<Ptr<Image>>& aArray);
    ~TYCellImage() override = default;

    std::string className() const override { return "TYCellImage"; }
    std::string description() const override;

    void changeCell(int index);
    int currentCell() const { return currentCell_; }
    int cells() const { return static_cast<int>(imageArray.size()); }
    bool isCellImage() const { return true; }

    // Image のアニメーションフック（原 -isAnimate）
    bool isAnimate() const override { return false; }

    // 転送先のイメージ（原 -forwardInvocation: が転送していた currentImage）
    Image* currentImagePtr() const { return currentImage.get(); }

    // 描画の転送（原 -forwardInvocation: 相当）
    void compositeToPoint(Point point, CompositingOperation op = CompositingOperation::SourceOver);
    void compositeToPointFromRect(Point point, Rect fromRect,
                                  CompositingOperation op = CompositingOperation::SourceOver);
    // 原 -compositeToPoint:operation:fraction: 相当（Image 側は dissolveToPoint）
    void dissolveToPoint(Point point, double fraction);
    void drawInRect(Rect inRect, Rect fromRect, CompositingOperation op, double fraction = 1.0);

protected:
    std::vector<Ptr<Image>> imageArray;  // 原 NSArray *imageArray
    Ptr<Image> currentImage;             // 原 NSImage *currentImage
    int currentCell_ = 0;                // 原 int currentCell（同名 getter があるため末尾 _）
};

}  // namespace ty

#endif  // TY_TYCELLIMAGE_H
