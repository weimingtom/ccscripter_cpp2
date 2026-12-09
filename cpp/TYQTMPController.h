/* TYQTMPController */
#pragma once //TY_TYQTMPCONTROLLER_H

#include <cocoa/Cocoa.h>

class TYQTMPController : public Object {
protected:
    Ptr<MoviePlayer> MovieViewObject;
public:









    TYQTMPController() = default;
    ~TYQTMPController() override = default;
    std::string className() const override { return "TYQTMPController"; }
    void applicationDidFinishLaunching(Notification* aNote);
};
