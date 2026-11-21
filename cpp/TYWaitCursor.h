// =============================================================================
//  ty/TYWaitCursor.h
//  移植元：source/TYWaitCursor.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYWAITCURSOR_H
#define TY_TYWAITCURSOR_H

#include <string>

#include "Foundation.h"

namespace ty {

class TYStageManager;

// クリック待ちカーソル／改頁待ちカーソル。
//
// 移植メモ：
//   id delegate は実体が TYStageManager（-compositeLayer を呼ぶ）だが、
//   TYStageManager 側が本クラスを前方宣言で持つため、ここでは Object* に留める
//   （.cpp 側で static_cast<TYStageManager*> する）。
//   id targetView は View*（描画先。原 -directDrawImage:inRect:fromRect: を呼ぶ）。
class TYWaitCursor : public Object {
public:
    // 原 -initWithResource:offset:absolute:
    //   パスが空なら nil を返すため、static ファクトリにして失敗時は空の Ptr を返す。
    static Ptr<TYWaitCursor> createWithResource(const std::string& aPath, Point point, bool aBool);

    ~TYWaitCursor() override = default;

    std::string className() const override { return "TYWaitCursor"; }

    void setDelegate(Object* aObject) { delegate = aObject; }
    void loadImage();
    void drawToView(View* aView, Point point);
    void clear();
    void stop();
    void resume();

    // implementation of delegate（原 -compositeLayer は delegate へ転送する）
    Ptr<Image> compositeLayer();

    std::string description() const override;

    // 原 TYAnimationCellImage の delegate（didChangeCell:）実装。
    //   原 .h には宣言が無いが .m で実装しているため宣言する。
    void didChangeCell(Object* sender);

    // implementation of NSCoding
    void encodeWithCoder(Coder& coder) const;
    bool decodeWithCoder(Coder& coder);

protected:
    // createWithResource() からのみ生成する
    TYWaitCursor(const std::string& aPath, Point point, bool aBool);

    // private
    void drawImage(bool aBool);

    Object* delegate = nullptr;  // 実体は TYStageManager
    View* targetView = nullptr;  // 原 id targetView
    Point targetPoint;
    Size cursorSize;

    std::string resourcePath;
    Ptr<Image> cursorImage;
    Point offset;
    bool isAbsolute = false;
    bool isLoad = false;

    Ptr<Image> bufferImage;
};

}  // namespace ty

#endif  // TY_TYWAITCURSOR_H
