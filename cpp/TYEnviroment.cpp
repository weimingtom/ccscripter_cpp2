// =============================================================================
//  ty/TYEnviroment.cpp
//  移植元：source/TYEnviroment.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  パッケージ内の定義ファイル（Settings.plist）と、アプリのディレクトリ内の
//  環境設定保存ファイル（envdata.plist）を読み書きするクラス。
//
//  原実装は +initialize で 2 つの辞書を static 変数に読み込んでいた。
//  移植後も同じ構成（ファイルスコープの static）だが、+initialize に
//  相当する処理は最初のアクセス時に遅延実行する（ensureInitialized）。
//
//  原 getNScrRootDirectory() はアプリケーションバンドルのディレクトリだったので、
//  移植後は ty::file::applicationDirectory() を使う。
// =============================================================================
#include "TYEnviroment.h"

#include <string>

#include "foundation/FileManager.h"
#include "foundation/Plist.h"
#include "foundation/StringUtil.h"

namespace ty {

// 原 NSString* const TYFooEnviroment=@"..."; の定義（文字列値は原文どおり）
const std::string TYFontNameEnviroment = "DefaultFontName";
const std::string TYAudioFilePathEnviroment = "DefaultAudioTrackPath";
const std::string TYWindowPointXEnviroment = "WindowPointX";
const std::string TYWindowPointYEnviroment = "WindowPointY";
const std::string TYBGMVolumeEnviroment = "BGMVolume";
const std::string TYVoiceVolumeEnviroment = "VoiceVolume";
const std::string TYSEVolumeEnviroment = "SEVolume";
const std::string TYScaleInFullScreenModeEnviroment = "ScaleInFullScreenMode";
const std::string TYEnableBoldFontEnviroment = "EnableBoldFont";
const std::string TYFullScreenModeEnviroment = "isFullScreen";
const std::string TYWaveExtraNameEnviroment = "WAVExtraBundleName";
const std::string TYDisableSelectScriptEnviroment = "DisableSelectScript";
const std::string TYLookbackBufferPageEnviroment = "LookbackBufferPage";
const std::string TYLookbackVoiceReplayEnviroment = "LookbackVoiceReplay";
const std::string TYDisplayResizeAtFullScreenEnviroment = "DisplayResizeInFullScreenMode";
const std::string TYAutomodeWaitTypeEnviroment = "AutomodeWaitType";
const std::string TYAutomodeWaitTimeEnviroment = "AutomodeWaitTime";
const std::string TYKidokumodeEnviroment = "Kidokumode";
const std::string TYEnablePlayMovieEnviroment = "EnablePlayMovie";
const std::string TYHideOtherFullScreenEnviroment = "HideOtherInFullScreenMode";

const std::string TYLastSelectedFolderPref = "LastSelectedFolder";

namespace {

// 原 static NSDictionary *packageDict;（バンドル内 Settings.plist）
Dictionary sPackageDict;
// 原 static NSMutableDictionary *userDict;（envdata.plist）
Dictionary sUserDict;
// 原 +initialize を 1 度だけ実行するためのフラグ
bool sInitialized = false;

// envdata.plist のパス（原
//   [ getNScrRootDirectory() stringByAppendingPathComponent:ENVDATA_FILENAME ]）
std::string userDataPath() {
    return stringByAppendingPathComponent(file::applicationDirectory(), ENVDATA_FILENAME);
}

// 原 +initialize 相当（初回アクセス時に実行）
void ensureInitialized() {
    if (sInitialized) return;
    sInitialized = true;

    // bundle = [ NSBundle mainBundle ];
    // packageDict = [ NSDictionary dictionaryWithContentsOfFile:
    //                   [ bundle pathForResource:@"Settings" ofType:@"plist" ] ]
    const std::string settingsPath = file::pathForResource("Settings", "plist");
    sPackageDict = settingsPath.empty() ? Dictionary() : dictionaryWithContentsOfFile(settingsPath);

    // userDict = [ NSMutableDictionary dictionaryWithContentsOfFile:envdata.plist ]
    // if(!userDict) userDict = [ NSMutableDictionary dictionary ]
    const std::string path = userDataPath();
    sUserDict = file::exists(path) ? dictionaryWithContentsOfFile(path) : Dictionary();
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 +reload
//  原実装は userDict を読み直していた。移植後はキャッシュ（packageDict /
//  userDict）を破棄してから +initialize 相当をやり直す。
// -----------------------------------------------------------------------------
void TYEnviroment::reload() {
    sInitialized = false;
    sPackageDict = Dictionary();
    sUserDict = Dictionary();
    ensureInitialized();
}

// -----------------------------------------------------------------------------
// 原 +objectForKey:
//   envdata.plist（ユーザー設定）→ Settings.plist（パッケージ既定値）の順。
//   どちらにも無ければ nil（空 Value）。
// -----------------------------------------------------------------------------
Value TYEnviroment::objectForKey(Value aObj) {
    ensureInitialized();

    const std::string key = aObj.stringValue();

    const Value userValue = sUserDict.objectForKey(key);
    if (!userValue.isNone()) return userValue;

    const Value packageValue = sPackageDict.objectForKey(key);
    if (!packageValue.isNone()) return packageValue;

    return Value();
}

// -----------------------------------------------------------------------------
// 原 +floatForKey:
// -----------------------------------------------------------------------------
float TYEnviroment::floatForKey(Value aObj) {
    return objectForKey(aObj).floatValue();
}

// -----------------------------------------------------------------------------
// 原 +boolForKey:
// -----------------------------------------------------------------------------
bool TYEnviroment::boolForKey(Value aKey) {
    const Value value = objectForKey(aKey);
    if (value.isNone()) return false;

    return value.boolValue();
}

// -----------------------------------------------------------------------------
// 原 +defaultObjectForKey:（パッケージ既定値のみ）
// -----------------------------------------------------------------------------
Value TYEnviroment::defaultObjectForKey(Value aObj) {
    ensureInitialized();

    return sPackageDict.objectForKey(aObj.stringValue());
}

// -----------------------------------------------------------------------------
// 原 +setObject:forKey:
// -----------------------------------------------------------------------------
void TYEnviroment::setObject(Value aObj, Value aKey) {
    ensureInitialized();

    sUserDict.setObjectForKey(aObj, aKey.stringValue());
}

// -----------------------------------------------------------------------------
// 原 +save
//   envdata.plist へ書き出す（原実装は atomically:NO）。
// -----------------------------------------------------------------------------
void TYEnviroment::save() {
    ensureInitialized();

    writePlistFile(Value(sUserDict), userDataPath());
}

}  // namespace ty
