// =============================================================================
//  ty/TYExtVolumeController.h
//  移植元：source/TYExtVolumeController.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  nib（ExtVolume.nib）を使わず、ダイアログの中身は .cpp でコード構築する。
// =============================================================================
#ifndef TY_TYEXTVOLUMECONTROLLER_H
#define TY_TYEXTVOLUMECONTROLLER_H

#include "Foundation.h"
#include "TYBGMVolumeController.h"

namespace ty {

// BGM・ボイス・効果音の 3 系統の音量ダイアログ（mode_ext 用）。
class TYExtVolumeController : public TYBGMVolumeController {
public:
    TYExtVolumeController();
    TYExtVolumeController(float defBGMVol, float bgmVol, float defVoiceVol, float voiceVol,
                          float defSEVol, float seVol);
    ~TYExtVolumeController() override;

    std::string className() const override { return "TYExtVolumeController"; }

    void setDefault(Object* sender);

    float voiceVolume() const;
    float seVolume() const;

protected:
    Ptr<Slider> SESlider;
    Ptr<Slider> VoiceSlider;

    float defaultBGMVolume = 1.0f;
    float defaultVoiceVolume = 1.0f;
    float defaultSEVolume = 1.0f;
};

}  // namespace ty

#endif  // TY_TYEXTVOLUMECONTROLLER_H
