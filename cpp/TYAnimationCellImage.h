// =============================================================================
//  ty/TYAnimationCellImage.h
//  移植元：source/TYAnimationCellImage.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYANIMATIONCELLIMAGE_H
#define TY_TYANIMATIONCELLIMAGE_H

#include <string>
#include <vector>

#include "Foundation.h"
#include "TYCellImage.h"

namespace ty {

enum TYAnimationMode {
    TYAnimationLoopingPlayback = 0,
    TYAnimationNormalPlayback,
    TYAnimationLoopingBackAndForthPlayback,
    TYAnimationNoPlay,
};

// Animation-Infomateion Dictionary-Key（原 NSString* const、定義は .cpp）
extern const std::string TYAnimationModeInfo;      // number of constant
extern const std::string TYAnimationIntervalInfo;  // number or numbers in Array

// アニメーションするセルイメージ。
// 原コードは TYCellImage を継承し、AnimationCellImage 用のタイマで changingCell を回す。
class TYAnimationCellImage : public TYCellImage {
public:
    // 原 -initWithImages:infoDict:
    TYAnimationCellImage(const std::vector<Ptr<Image>>& aArray, const Dictionary& aDict);
    ~TYAnimationCellImage() override;

    std::string className() const override { return "TYAnimationCellImage"; }

    void setDelegate(Object* aObject) override;

    void changingCell();

    // implementation for delegate
    //   原コードは自分の delegate（TYNScrSprite / TYWaitCursor）の didChangeCell: を呼ぶ。
    void didChangeCell(Object* sender);

    // animation operate（Image のフックを override する）
    void play() override;
    bool isPlaying() const override { return isPlaying_; }
    void stop() override;
    void resume() override;
    bool isAnimate() const override { return true; }
    // 原コードには無いが、Image のアニメーションフックを塞がないよう実装する
    void animate() override;

protected:
    // private
    void setNextTimer();

    Object* delegate = nullptr;  // 原 id delegate（TYNScrSprite / TYWaitCursor）
    // 原 id interval（NSNumber か NSArray）。Value は双方を保持できる。
    Value interval;
    TYAnimationMode mode = TYAnimationLoopingPlayback;
    bool isPlaying_ = false;  // 原 BOOL isPlaying（同名メソッドがあるため末尾 _）
    bool intervalIsArray = false;
    bool back = false;
};

}  // namespace ty

#endif  // TY_TYANIMATIONCELLIMAGE_H
