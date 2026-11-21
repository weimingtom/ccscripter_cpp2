// =============================================================================
//  ty/TYAutoModeController.h
//  移植元：source/TYAutoModeController.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  nib（Automode.nib）を使わず、パネルの中身は .cpp でコード構築する。
//  アウトレットは型付きメンバとして保持し、showWindow()/closeWindow() で
//  表示・非表示を行う（原 -orderFront: / -orderOut: の置き換え）。
// =============================================================================
#ifndef TY_TYAUTOMODECONTROLLER_H
#define TY_TYAUTOMODECONTROLLER_H

#include "Foundation.h"

namespace ty {

enum TYAutoModeWaitType {
    TYNumOfCharsAutomodeWait,
    TYEndFromDispAutomodeWait,
};

// オートモード（自動送り）の設定ダイアログ。
class TYAutoModeController : public Object {
public:
    TYAutoModeController();
    ~TYAutoModeController() override;

    std::string className() const override { return "TYAutoModeController"; }

    // 原 +(id)dialog（毎回新しいインスタンスを返す）
    static Ptr<TYAutoModeController> dialog();

    void dialogOk(Object* sender);
    void dialogCancel(Object* sender);

    // 原 -runModalTextSpeed:waitValue:waitType:
    // 戻り値は原 NSApplication -runModalForWindow: の結果（NSOKButton / NSCancelButton）。
    int runModalTextSpeed(int speed, int wait, TYAutoModeWaitType type);

    int textSpeed() const;
    int waitType() const;
    int waitNum() const;

    // 原 -orderFront:self / -orderOut:self の置き換え（nib レイアウトは .cpp で構築）
    bool showWindow();
    void closeWindow();

protected:
    // 移植後の追加：nib のウインドウをコードで保持するためのメンバー
    Ptr<Window> window_;
    Ptr<TextField> TextSpeed;
    Ptr<TextField> WaitNum;
    // 原 IBOutlet id WaitType;（NSMatrix。単一選択の行を持つ表として TableView で表現）
    Ptr<TableView> WaitType;
};

}  // namespace ty

#endif  // TY_TYAUTOMODECONTROLLER_H
