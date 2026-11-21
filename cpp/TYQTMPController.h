// =============================================================================
//  ty/TYQTMPController.h
//  移植元：source/TYQTMPController.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  QuickTime 動作確認用のサンプルコントローラ（製品版では未使用）。
//  nib の IBOutlet NSMovieView *MovieViewObject は MoviePlayer として保持する。
// =============================================================================
#ifndef TY_TYQTMPCONTROLLER_H
#define TY_TYQTMPCONTROLLER_H

#include "Foundation.h"

namespace ty {

class TYQTMPController : public Object {
public:
    TYQTMPController() = default;
    ~TYQTMPController() override = default;

    std::string className() const override { return "TYQTMPController"; }

    void applicationDidFinishLaunching(Notification* aNote);

protected:
    // 原 IBOutlet NSMovieView *MovieViewObject;
    Ptr<MoviePlayer> MovieViewObject;
};

}  // namespace ty

#endif  // TY_TYQTMPCONTROLLER_H
