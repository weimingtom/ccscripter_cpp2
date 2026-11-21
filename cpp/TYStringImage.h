// =============================================================================
//  ty/TYStringImage.h
//  移植元：source/TYStringImage.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYSTRINGIMAGE_H
#define TY_TYSTRINGIMAGE_H

#include <string>
#include <vector>

#include "Foundation.h"

namespace ty {

// 文字列を 1 文字ずつ描画してイメージ列にしたもの（選択肢・メニューの文字表示）。
//
// 移植メモ：
//   原コードは NSObject で、-compositeToPoint: 等を内部の image へ転送する際に
//   origin を加算していた（-forwardInvocation:）。C++ には動的転送が無いため
//   Image の派生クラスとし、描画メソッドを同名で隠蔽して origin を加算する。
class TYStringImage : public Image {
public:
    // 原 +imagesWithString:attributes:colors:fontHeight:fontWidth:interval:shadow:
    //   戻り値は NSArray（要素は TYStringImage）。移植後は所有権付きの vector で返し、
    //   要素型は TYCellImage に渡せるよう Image にする。
    //   colors は NSArray of NSColor だが、Value に Color を格納できないため
    //   std::vector<Color> にしている（移植後の差異）。
    static std::vector<Ptr<Image>> imagesWithString(const std::string& aStr,
                                                    const Dictionary& attributes,
                                                    const std::vector<Color>& colorsArray,
                                                    int fontHeight, int fontWidth, int interval,
                                                    bool shadow);

    // 原 -initWithImage:size:offset:
    TYStringImage(Ptr<Image> aImage, Size aSize, Point point);
    ~TYStringImage() override = default;

    std::string className() const override { return "TYStringImage"; }

    Point origin() const { return origin_; }
    void setOrigin(Point point) { origin_ = point; }
    void setOriginByValue(const Value& pointValue);  // 原 NSValue*

    // 描画（origin を加算して内部イメージへ転送する）
    void compositeToPoint(Point point, CompositingOperation op = CompositingOperation::SourceOver);
    void compositeToPointFromRect(Point point, Rect fromRect,
                                  CompositingOperation op = CompositingOperation::SourceOver);
    // 原 -compositeToPoint:operation:fraction: 相当（Image 側は dissolveToPoint）
    void dissolveToPoint(Point point, double fraction);
    void drawInRect(Rect inRect, Rect fromRect, CompositingOperation op, double fraction = 1.0);

protected:
    Point origin_;        // 原 NSPoint origin（同名 getter があるため末尾 _）
    Ptr<Image> image;     // 原 NSImage *image
    // 原 NSSize size は Image::setSize()/size() で代替する（移植後の差異）
};

}  // namespace ty

#endif  // TY_TYSTRINGIMAGE_H
