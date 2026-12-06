//
//  TYEnviroment.h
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

#pragma once //TY_TYENVIROMENT_H

#include "foundation/Foundation.h"

// パッケージ内の定義ファイルを読み込み、さらにアプリのディレクトリ内の環境設定保存ファイルを読み込む。
class TYEnviroment : public Object {
public:
    static Value objectForKey(Value aObj);
    static Value defaultObjectForKey(Value aObj);
    static void setObject(Value aObj, Value aKey);
    static void save();
    static float floatForKey(Value aObj);
    static bool boolForKey(Value aKey);

    static void reload();


    TYEnviroment() = default;
    ~TYEnviroment() override = default;
    std::string className() const override { return "TYEnviroment"; }
};

inline constexpr char ENVDATA_FILENAME[] = "envdata.plist";

// constants of dictionry-key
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
//extern NSString* const TYEnableContextMenuEnviroment;
extern const std::string TYLookbackBufferPageEnviroment;
extern const std::string TYLookbackVoiceReplayEnviroment;
extern const std::string TYDisplayResizeAtFullScreenEnviroment;
extern const std::string TYAutomodeWaitTypeEnviroment;
extern const std::string TYAutomodeWaitTimeEnviroment;
extern const std::string TYKidokumodeEnviroment;
extern const std::string TYEnablePlayMovieEnviroment;
extern const std::string TYHideOtherFullScreenEnviroment;

extern const std::string TYLastSelectedFolderPref;
