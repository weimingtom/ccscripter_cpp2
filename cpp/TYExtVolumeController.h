/* TYExtVolumeController */
#pragma once //TY_TYEXTVOLUMECONTROLLER_H

#include <cocoa/Cocoa.h>
#include "TYBGMVolumeController.h"

class TYExtVolumeController : public TYBGMVolumeController {
protected:
    Ptr<Slider> SESlider;
    Ptr<Slider> VoiceSlider;

    float defaultBGMVolume = 1.0f;
    float defaultVoiceVolume = 1.0f;
    float defaultSEVolume = 1.0f;
public:
    void setDefault(Object* sender);

    TYExtVolumeController(float defBGMVol, 
	                      float bgmVol, 
						  float defVoiceVol, 
						  float voiceVol, 
						  float defSEVol, 
						  float seVol);

    float voiceVolume() const;
    float seVolume() const;



    TYExtVolumeController();
    ~TYExtVolumeController() override;
    std::string className() const override { return "TYExtVolumeController"; }
};