/* TYBGMVolumeController */

#pragma once //TY_TYBGMVOLUMECONTROLLER_H
#include <cocoa/Cocoa.h>

class TYMainController;

class TYBGMVolumeController : public Object {
protected:
    Ptr<Slider> BGMSlider;

    TYMainController* delegate = nullptr;
public:
    void changeBGMVolume(Object* sender);
    void dialogOK(Object* sender);

    explicit TYBGMVolumeController(float volume);
    void setDelegate(TYMainController* aObj);
    void showDialog();
    void setBGMVolume(float volume);

    bool showWindow();
    void closeWindow();
    TYBGMVolumeController();
    ~TYBGMVolumeController() override;
    std::string className() const override { return "TYBGMVolumeController"; }
};

