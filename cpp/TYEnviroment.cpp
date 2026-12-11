//
//  TYEnviroment.m
//  Tukuyomi
//
//  Created by toveta on Thu Jan 17 2002.
//  Copyright (c) 2001 toveta All rights reserved.
//
/*
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY toveta ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL toveta OR CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
    * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "TYEnviroment.h"

#include <string>

#include "foundation/FileManager.h"
#include "foundation/Plist.h"
#include "foundation/StringUtil.h"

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
