// =============================================================================
//  ty/TYResourceServer.h
//  移植元：source/TYResourceServer.h
//
//  TYResourceServer.h
//  Tukuyomi
//
//  Created by toveta on Thu Jun 14 2001.
//  Copyright (c) 2001 toveta. All rights reserved.
// =============================================================================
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
#ifndef TY_TYRESOURCESERVER_H
#define TY_TYRESOURCESERVER_H

#include <map>
#include <string>
#include <vector>

#include "Foundation.h"
#include "TYArchiver.h"
#include "TYDecompresser.h"

namespace ty {

// 原 @class TYEffectPatternMap;（実体は ty/TYEffectPatternMap.h）
class TYEffectPatternMap;
// 原 @protocol TYExecutablePlugin（実体は ty/TYExecutablePlugin.h のインターフェースクラス）
class TYExecutablePlugin;

// NScripterのシナリオファイル以外の外部リソースを管理します。
// リソースの要求があった場合、まず各アーカイバの仮想パスとして検索し、次にディスク内の実ファイルを探します。
//
// 移植メモ：
//  - 原 +sharedServer はシングルトンなので static TYResourceServer* を返す。
//  - 原 NSString* を返すメソッドの「見つからない = nil」は空文字列で表す。
//  - 原 NSData* を返すメソッドの「失敗 = nil」は空の Data で表す。
//  - 原 NSImage* / NSBitmapImageRep* を返すメソッドは Ptr<Image> / Ptr<Bitmap>（空 = 失敗）。
class TYResourceServer : public Object {
public:
    // 原 +(id)sharedServer
    static TYResourceServer* sharedServer();

    std::string className() const override { return "TYResourceServer"; }

    // 原 -(void)addArchiver:(NSString*)path
    // path に "|" で DLL 指定が含まれていれば前半だけを使う（原実装と同じ）。
    void addArchiver(const std::string& path);

    // ディスク中にファイルが存在するならそのパスを返す。無ければ空文字列（原 nil）。
    std::string getFilePath(const std::string& path);

    // プラグインを使用せずにデータ取得。失敗は空の Data（原 nil）。
    Data getData(const std::string& path);

    // 原 -(NSImage*)getImage:(NSString*)path transMode:(BOOL)aBool animate:(BOOL)isAnimate
    Ptr<Image> getImage(const std::string& path, bool transMode, bool isAnimate);
    // イメージを取得し、タグに従い加工して返す
    Ptr<Image> getImage(const std::string& path, bool transMode);
    // 原 -(NSImage*)getImageFromString:(NSString*)str（文字列スプライト）
    Ptr<Image> getImageFromString(const std::string& str);

    Ptr<Bitmap> getBitmap(const std::string& path);

    // private（原コメント）。
    // ビットマップを透過モード transMode に従って Image へ変換する。
    Ptr<Image> transrateImageFromBitmap(Ptr<Bitmap> bitmap, const std::string& transMode);

    // 原 -(NSData*)getSoundData:(NSString*)path
    Data getSoundData(const std::string& path);

    // 原 -(TYEffectPatternMap*)getEffectPattern:(NSString*)path
    // 戻り値は effectPatternDict が所有するオブジェクトへの非所有ポインタ。
    TYEffectPatternMap* getEffectPattern(const std::string& path);

    // ファイルがディスク中に存在しなければ、Tempファイルを作成し、そのパスを返す。
    std::string getFilePathMakeTemp(const std::string& path);

    void addSpi(const std::string& pluginName, const std::string& extension);
    void addSoundPressPlugin(const std::string& pluginName, const std::string& extension);
    void setDefaultTransMode(const std::string& transMode);
    void addEffectPattern(const std::string& path);

    void executeBundle(const std::string& pathAndArg);

    bool filelog(const std::string& path);
    void addlog(const std::string& filename);
    bool fchk(const std::string& filename);
    bool saveLog(const std::string& path);

protected:
    // 原 NSMutableArray *ty_archivers;
    // TYArchiver を所有する必要があるため Ptr の配列にした（原実装はリークしていた）。
    std::vector<Ptr<TYArchiver>> ty_archivers;
    std::string defaultTransmode;  // 原 defaultTransmode = DEFAULT_TRANSMODE
    // 原 BOOL filelog;（同名メソッド -filelog: があるため "_" を付けた）
    bool filelog_ = false;
    // 原 NSMutableDictionary *filelogDict;（大文字化したファイル名 -> YES）
    Dictionary filelogDict;

    // 原は NSMutableDictionary。値の所有権を明示するため std::map + Ptr にした。
    std::map<std::string, Ptr<TYDecompresser>> spiPluginDict;
    std::map<std::string, Ptr<TYDecompresser>> soundPressPluginDict;
    std::map<std::string, Ptr<TYEffectPatternMap>> effectPatternDict;
    std::map<std::string, Ptr<TYExecutablePlugin>> executableBundles;
};

// 原 #define FILELOG_FILENAME @"NScrflog.dat"
inline const std::string FILELOG_FILENAME = "NScrflog.dat";
// 原 #define WIN_PATH_DELIMITER "\\"
inline const std::string WIN_PATH_DELIMITER = "\\";

}  // namespace ty

#endif  // TY_TYRESOURCESERVER_H
