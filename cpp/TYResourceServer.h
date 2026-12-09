//
//  TYResourceServer.h
//  Tukuyomi
//
//  Created by toveta on Thu Jun 14 2001.
//  Copyright (c) 2001 toveta. All rights reserved.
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
#pragma once //TY_TYRESOURCESERVER_H

#include <map>
#include <string>
#include <vector>
#include <foundation/Foundation.h>
#include "TYArchiver.h"
#include "TYDecompresser.h"

class TYEffectPatternMap;
class TYExecutablePlugin;

// NScripterのシナリオファイル以外の外部リソースを管理します。
// リソースの要求があった場合、まず各アーカイバの仮想パスとして検索し、次にディスク内の実ファイルを探します。
class TYResourceServer : public Object {
protected:
    std::vector<Ptr<TYArchiver>> ty_archivers;

    std::string defaultTransmode; 
    bool filelog_ = false;
    Dictionary filelogDict;

    std::map<std::string, Ptr<TYDecompresser>> spiPluginDict;
    std::map<std::string, Ptr<TYDecompresser>> soundPressPluginDict;
    std::map<std::string, Ptr<TYEffectPatternMap>> effectPatternDict;
    std::map<std::string, Ptr<TYExecutablePlugin>> executableBundles;
public:
    static TYResourceServer* sharedServer();

    void addArchiver(const std::string& path);

    std::string getFilePath(const std::string& path); // ディスク中にファイルが存在するならそのパスを返す。

    Data getData(const std::string& path); // プラグインを使用せずにデータ取得。

    Ptr<Image> getImage(const std::string& path, bool transMode, bool isAnimate);
    Ptr<Image> getImage(const std::string& path, bool transMode); // イメージを取得し、タグに従い加工して返す
    Ptr<Image> getImageFromString(const std::string& str);
    Ptr<Bitmap> getBitmap(const std::string& path);
    Ptr<Image> transrateImageFromBitmap(Ptr<Bitmap> bitmap, const std::string& transMode); // private
    Data getSoundData(const std::string& path);
    TYEffectPatternMap* getEffectPattern(const std::string& path);
    std::string getFilePathMakeTemp(const std::string& path); // ファイルがディスク中に存在しなければ、Tempファイルを作成し、そのパスを返す。

    void addSpi(const std::string& pluginName, const std::string& extension);
    void addSoundPressPlugin(const std::string& pluginName, const std::string& extension);
    void setDefaultTransMode(const std::string& transMode);
    void addEffectPattern(const std::string& path);

    void executeBundle(const std::string& pathAndArg);

    bool filelog(const std::string& path);
    void addlog(const std::string& filename);
    bool fchk(const std::string& filename);
    bool saveLog(const std::string& path);






    std::string className() const override { return "TYResourceServer"; }
};

inline const std::string FILELOG_FILENAME = "NScrflog.dat";
inline const std::string WIN_PATH_DELIMITER = "\\";
