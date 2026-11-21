// =============================================================================
//  ty/TYInputStrController.h
//  移植元：source/TYInputStrController.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  nib（InputStrDialog.nib）を使わず、ダイアログの中身は .cpp でコード構築する。
//  アウトレットは型付きメンバとして保持し、showWindow()/closeWindow() で
//  表示・非表示を行う（原 -orderFront: / -orderOut: の置き換え）。
// =============================================================================
#ifndef TY_TYINPUTSTRCONTROLLER_H
#define TY_TYINPUTSTRCONTROLLER_H

#include "Foundation.h"

namespace ty {

// 文字列入力ダイアログ（getstr コマンド用）。
class TYInputStrController : public Object {
public:
    TYInputStrController();
    ~TYInputStrController() override;

    std::string className() const override { return "TYInputStrController"; }

    void dialogOk(Object* sender);

    // 原 +(id)dialog
    static Ptr<TYInputStrController> dialog();

    // 原 -runModalCaption:length:notAscii: （引数の個数違いで多重定義）
    int runModalCaption(const std::string& aStr, int aInt, bool aBool);
    // 原 -runModalCaption:defaultStr:length:notAscii:
    int runModalCaption(const std::string& aStr, const std::string& defStr, int aInt, bool aBool);

    std::string string() const;

    // notification methods of NSTextField
    void textDidChange(Notification* aNotification);

    // 原 -dialogOk: / -dialogCancel:（IBAction）
    void dialogCancel(Object* sender);

    // 原 -orderFront:self / -orderOut:self の置き換え（nib レイアウトは .cpp で構築）
    bool showWindow();
    void closeWindow();

protected:
    Ptr<Window> window;
    Ptr<TextField> caption;
    Ptr<TextField> input;
    Ptr<Button> okButton;

    std::string beforeString;
    int length = 0;
    bool notAscii = false;  // 全角のみ受け付けるフラグ
};

}  // namespace ty

#endif  // TY_TYINPUTSTRCONTROLLER_H
