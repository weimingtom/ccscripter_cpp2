// =============================================================================
//  ty/TYEnviroment.h
//  移植元：source/TYEnviroment.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYENVIROMENT_H
#define TY_TYENVIROMENT_H

#include "Foundation.h"

namespace ty {

// パッケージ内の定義ファイル（Settings.plist）を読み込み、
// さらにアプリのディレクトリ内の環境設定保存ファイル（envdata.plist）を読み込む。
class TYEnviroment : public Object {
public:
    TYEnviroment() = default;
    ~TYEnviroment() override = default;

    std::string className() const override { return "TYEnviroment"; }

    static Value objectForKey(Value aObj);
    static Value defaultObjectForKey(Value aObj);
    static void setObject(Value aObj, Value aKey);
    static void save();
    static float floatForKey(Value aObj);
    static bool boolForKey(Value aKey);

    static void reload();
};

inline constexpr char ENVDATA_FILENAME[] = "envdata.plist";

// 辞書キー（原 NSString* const）
extern const std::string TYFontNameEnviroment;
extern const std::string TYAudioFilePathEnviroment;
extern const std::string TYWindowPointXEnviroment;
extern const std::string TYWindowPointYEnviroment;
extern const std::string TYBGMVolumeEnviroment;
extern const std::string TYVoiceVolumeEnviroment;
extern const std::string TYSEVolumeEnviroment;
extern const std::string TYScaleInFullScreenModeEnviroment;
extern const std::string TYEnableBoldFontEnviroment;
extern const std::string TYFullScreenModeEnviroment;
extern const std::string TYWaveExtraNameEnviroment;
extern const std::string TYDisableSelectScriptEnviroment;
extern const std::string TYLookbackBufferPageEnviroment;
extern const std::string TYLookbackVoiceReplayEnviroment;
extern const std::string TYDisplayResizeAtFullScreenEnviroment;
extern const std::string TYAutomodeWaitTypeEnviroment;
extern const std::string TYAutomodeWaitTimeEnviroment;
extern const std::string TYKidokumodeEnviroment;
extern const std::string TYEnablePlayMovieEnviroment;
extern const std::string TYHideOtherFullScreenEnviroment;

extern const std::string TYLastSelectedFolderPref;

}  // namespace ty

#endif  // TY_TYENVIROMENT_H
