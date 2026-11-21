// =============================================================================
//  ty/TYBGMVolumeController.h
//  移植元：source/TYBGMVolumeController.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  nib（BGMVolume.nib）を使わず、ダイアログの中身は .cpp でコード構築する。
//  アウトレットは型付きメンバとして保持し、showWindow()/closeWindow() で
//  表示・非表示を行う（原 -orderFront: / -orderOut: の置き換え）。
// =============================================================================
#ifndef TY_TYBGMVOLUMECONTROLLER_H
#define TY_TYBGMVOLUMECONTROLLER_H

#include "Foundation.h"

namespace ty {

class TYMainController;

// BGM 音量ダイアログ。
// delegate（原 id）は changeBGMVolume: を受ける TYMainController。
class TYBGMVolumeController : public Object {
public:
    TYBGMVolumeController();
    explicit TYBGMVolumeController(float volume);
    ~TYBGMVolumeController() override;

    std::string className() const override { return "TYBGMVolumeController"; }

    void changeBGMVolume(Object* sender);
    void dialogOK(Object* sender);

    void setDelegate(TYMainController* aObj);
    void showDialog();
    void setBGMVolume(float volume);

    // 原 -orderFront:self / -orderOut:self の置き換え（nib レイアウトは .cpp で構築）
    bool showWindow();
    void closeWindow();

protected:
    Ptr<Slider> BGMSlider;
    // 原 IBOutlet id delegate;（非所有）
    TYMainController* delegate = nullptr;
};

}  // namespace ty

#endif  // TY_TYBGMVOLUMECONTROLLER_H
