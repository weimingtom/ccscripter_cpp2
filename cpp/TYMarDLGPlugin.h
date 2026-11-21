// =============================================================================
//  ty/TYMarDLGPlugin.h
//  移植元：source/TYMarDLGPlugin.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  原実装は .bundle として動的ロードされ、nib（Sis3qDialog.nib）を
//  NSBundle 経由で開いていた。移植後は静的プラグイン（TYPlugin）として
//  TYPluginRegistry に登録し、ダイアログの中身は .cpp でコード構築する
//  （登録方法は ty/TYExecutablePlugin.h のコメント参照）。
// =============================================================================
#ifndef TY_TYMARDLGPLUGIN_H
#define TY_TYMARDLGPLUGIN_H

#include <string>

#include "Foundation.h"
#include "TYExecutablePlugin.h"

namespace ty {

// 立ち絵（マーキー）用の名前入力ダイアログを出すプラグイン。
class TYMarDLGPlugin : public Object, public TYPlugin {
public:
    TYMarDLGPlugin();
    ~TYMarDLGPlugin() override;

    std::string className() const override { return "TYMarDLGPlugin"; }

    // 原 -execPlugin:argment:（"姓名/ヨミ/ニックネーム" 形式を受け取る）
    void execPlugin(TYCCScripterProxy* ccsProxy, const std::string& aStr) override;
    std::string pluginName() const override { return "MarDLG"; }

    void dialogOK(Object* sender);
    void dialogCancel(Object* sender);

    // 原 -[NSBundle loadNibFile:] / -[NSWindow orderOut:] の置き換え
    // （nib レイアウトは .cpp で構築）
    bool showWindow();
    void closeWindow();

protected:
    Ptr<TextField> FirstName;
    Ptr<TextField> KanaName;
    Ptr<TextField> NickName;
    Ptr<TextField> SecondName;

    bool loaded = false;
};

}  // namespace ty

#endif  // TY_TYMARDLGPLUGIN_H
