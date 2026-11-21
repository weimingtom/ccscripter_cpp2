// =============================================================================
//  ty/TYPreferencePanelController.h
//  移植元：source/TYPreferencePanelController.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  nib（Preference.nib）を使わず、パネルの中身は .cpp でコード構築する。
//  アウトレットは型付きメンバとして保持し、showWindow()/closeWindow() で
//  表示・非表示を行う（原 -orderFront: / -orderOut: の置き換え）。
// =============================================================================
#ifndef TY_TYPREFERENCEPANELCONTROLLER_H
#define TY_TYPREFERENCEPANELCONTROLLER_H

#include "Foundation.h"

namespace ty {

// 環境設定パネル。
class TYPreferencePanelController : public Object {
public:
    TYPreferencePanelController();
    ~TYPreferencePanelController() override;

    std::string className() const override { return "TYPreferencePanelController"; }

    // 原 +showDialog（唯一のインスタンスを使い回す）
    static int showDialog();

    void loadEnviroment();
    Window* panel() const;
    void dialogOK(Object* sender);
    void dialogCancel(Object* sender);
    void changeFullScreen(Object* sender);

    // 原 -orderFront:self / -orderOut:self の置き換え（nib レイアウトは .cpp で構築）
    bool showWindow();
    void closeWindow();

protected:
    Ptr<TextField> bufferPage;
    Ptr<Stepper> bufferStepper;
    Ptr<Button> enableAutoReplay;
    Ptr<Button> enableBold;
    Ptr<Button> enableMovie;
    Ptr<Button> hideOtherFullScreen;
    // 原 IBOutlet NSPanel *panel;（同名メソッド -panel があるため改名）
    Ptr<Window> panel_;
    Ptr<Button> scaleInFullScreen;
};

}  // namespace ty

#endif  // TY_TYPREFERENCEPANELCONTROLLER_H
