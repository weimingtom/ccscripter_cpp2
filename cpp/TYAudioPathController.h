// =============================================================================
//  ty/TYAudioPathController.h
//  移植元：source/TYAudioPathController.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  nib（AudioPath.nib）を使わず、ダイアログの中身は .cpp でコード構築する。
//  アウトレットは型付きメンバとして保持し、showWindow()/closeWindow() で
//  表示・非表示を行う（原 -orderFront: / -orderOut: の置き換え）。
// =============================================================================
#ifndef TY_TYAUDIOPATHCONTROLLER_H
#define TY_TYAUDIOPATHCONTROLLER_H

#include <string>

#include "Foundation.h"

namespace ty {

class TYMainController;

// BGM／CD-DA の検索パス設定ダイアログ。
// delegate（原 id）は changeAudioPath: を受ける TYMainController。
class TYAudioPathController : public Object {
public:
    TYAudioPathController();
    ~TYAudioPathController() override;

    std::string className() const override { return "TYAudioPathController"; }

    void dialogOk(Object* sender);
    void dialogCancel(Object* sender);
    void restoreDefault(Object* sender);
    void selectDirectory(Object* sender);

    void openWithPath(const std::string& aPath, const std::string& defPath);

    // delegate implementation
    void setDelegate(TYMainController* aObject);
    void changeAudioPath(const std::string& aPath);

    // 原 -orderFront:self / -orderOut:self の置き換え（nib レイアウトは .cpp で構築）
    bool showWindow();
    void closeWindow();

protected:
    Ptr<Window> window;
    Ptr<TextField> directory;
    Ptr<TextField> filename;
    // 原 IBOutlet id delegate;（非所有）
    TYMainController* delegate = nullptr;
    Ptr<TextField> errorField;

    std::string defaultPath;
    std::string initPath;
};

}  // namespace ty

#endif  // TY_TYAUDIOPATHCONTROLLER_H
