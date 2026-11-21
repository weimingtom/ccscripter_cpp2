// =============================================================================
//  ty/TYResourceServer.cpp
//  移植元：source/TYResourceServer.m
//
//  TYResourceServer.m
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
// -----------------------------------------------------------------------------
//  移植メモ
//
//  * 原 -init は「アーカイバ配列（NSMutableArray）を用意し、effectPatternDict を
//    作り、defaultTransmode = DEFAULT_TRANSMODE を設定し、みずいろ DVD 版用に
//    NBZ サウンドプレスプラグインを先読みする」だけだった。
//    移植ヘッダにはコンストラクタが宣言されていない（TYResourceServer は
//    Object を継承するだけの既定コンストラクタで生成される）ため、
//    唯一の生成経路である sharedServer() の中で同じ初期化を行う
//    （ヘッダ未変更。docs/SHIM_REQUESTS.md 行きの差分として報告）。
//    メンバはどれも値ハンドル（std::vector / Dictionary / std::map / std::string）
//    なので、既定コンストラクタのままで未初期化状態にはならない。
//  * 原 NSString* を返すメソッドの nil は空文字列で、NSData* の nil は空の Data で、
//    NSImage* / NSBitmapImageRep* の nil は空の Ptr で表す。
//  * 原 -getBitmap: の「NSData なら NSBitmapImageRep を作る」分岐は、
//    移植後は ImageCodec::decode() に一本化した（NSA の SPB 圧縮 BMP も
//    BG-LZSS/NBZ も、アーカイバが返すのは画像 *バイト列* のため）。
//  * スレッドセーフは原実装と同じく保証しない（単一スレッド前提）が、
//    見つからないデータ・壊れたタグで落ちないようにはしてある。
// -----------------------------------------------------------------------------
#include "TYResourceServer.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "TYAnimationCellImage.h"
#include "TYCCSProxy.h"
#include "TYCellImage.h"
#include "TYEffectPatternMap.h"
#include "TYExecutablePlugin.h"
#include "TYImageUtil.h"
#include "TYMiscUtil.h"
#include "TYNBZDecompresser.h"
#include "TYScriptEngine.h"
#include "TYStageManager.h"
#include "TYStringImage.h"
#include "TY_NSDataAddtion.h"
#include "foundation/Encoding.h"   // sjisData / stringWithCSJISString
#include "foundation/ImageCodec.h"
#include "foundation/Log.h"
#include "foundation/Scheduler.h"
#include "foundation/StringUtil.h"

namespace ty {

namespace {

// 原 read(fd,&buf,1) 相当。EOF なら false。
bool readByte(FileHandle& handle, unsigned char& out) {
    const Data data = handle.readDataOfLength(1);
    if (data.length() < 1) {
        return false;
    }
    out = data.byteAt(0);
    return true;
}

// 原 -getBitmap: の「アーカイブ／ディスクのファイルサイズを得る」処理。
// 原実装は fileAttributesAtPath: の有無で存在判定していた。
// 存在すればサイズ（0 バイトでも 0 を返す）を、無ければ -1 を返す。
long long fileLengthOnDisk(const std::string& path) {
    if (!file::exists(path)) {
        return -1;
    }
    return file::fileSize(path);
}

}  // namespace

// 原 +(id)sharedServer
TYResourceServer* TYResourceServer::sharedServer() {
    static TYResourceServer* sharedServer = nullptr;

    if (!sharedServer) {
        sharedServer = new TYResourceServer();

        // 原 -init 相当。
        //   ty_archivers / effectPatternDict は値ハンドルなので宣言時に空で用意される。
        sharedServer->defaultTransmode = DEFAULT_TRANSMODE;

        // みずいろDVD版用暫定処理。NBZプラグインをあらかじめロードする。
        // （原: [ self addSoundPressPlugin:nil extension:@"nbz" ]）
        sharedServer->addSoundPressPlugin(std::string(), "nbz");
    }

    return sharedServer;
}

// 原 -(void)addArchiver:(NSString*)path
void TYResourceServer::addArchiver(const std::string& path) {
    // path にDLLの指定が含まれていたら破棄する。
    const std::vector<std::string> pathArray = componentsSeparatedByString(path, "|");
    const std::string arcPath = pathArray.empty() ? path : pathArray[0];

    Ptr<TYArchiver> arc = TYArchiver::archiverWithContentsOfFile(
        stringByAppendingPathComponent(getNScrRootDirectory(), arcPath));

    if (arc) {
        ty_archivers.push_back(arc);
    }
}

// 原 -(NSString*)getFilePath:(NSString*)path
std::string TYResourceServer::getFilePath(const std::string& path) {
    std::string convPath = winPathToUnix(path);
    convPath = stringByAppendingPathComponent(getNScrRootDirectory(), convPath);

    return file::exists(convPath) ? convPath : std::string();
}

// 原 -(NSString*)getFilePathMakeTemp:(NSString*)path
// MEMO: 原実装は「存在しなければ Temp ファイルを作る」とコメントされているが、
//       実際には -getFilePath: を呼ぶだけで、無ければ nil を返していた。
//       移植後も挙動をそのまま残す（勝手にファイルを作らない）。
std::string TYResourceServer::getFilePathMakeTemp(const std::string& path) {
    const std::string diskPath = getFilePath(path);
    if (!diskPath.empty()) {
        return diskPath;
    }
    return std::string();
}

// 原 -(NSData*)getData:(NSString*)path
Data TYResourceServer::getData(const std::string& path) {
    if (path.empty()) {
        return Data();
    }

    const std::string unixPath = winPathToUnix(path);

    for (const Ptr<TYArchiver>& arc : ty_archivers) {
        if (!arc) {
            continue;
        }
        const Data data = arc->unArchivedFile(unixPath);
        if (!data.isEmpty()) {
            return data;
        }
    }

    // 登録されたアーカイバからファイルが取得できなかった。
    // パスをディスク内のものに変換してファイルを検索。
    const std::string convPath = stringByAppendingPathComponent(getNScrRootDirectory(), unixPath);
    return Data::withContentsOfFile(convPath);
}

// 原 -(NSBitmapImageRep*)getBitmap:(NSString*)path
Ptr<Bitmap> TYResourceServer::getBitmap(const std::string& path) {
    const std::string lowerPath = lowercase(path);

    // プラグイン定義があればそれを使う。しかしなんですかこの汚いコードは
    if (!spiPluginDict.empty()) {
        const std::string extension = pathExtension(lowerPath);
        const auto decompresser = spiPluginDict.find(extension);
        if (decompresser != spiPluginDict.end() && decompresser->second) {
            // 原実装の spiPluginDict は TYDecompresser<TYBitmapDecoder> だった。
            // 移植ヘッダでは Ptr<TYDecompresser> で保持しているため、
            // デコーダインターフェースへは dynamic_cast で降りる。
            TYBitmapDecoder* decoder = dynamic_cast<TYBitmapDecoder*>(decompresser->second.get());
            if (!decoder) {
                return nullptr;
            }

            for (const Ptr<TYArchiver>& arc : ty_archivers) {
                if (!arc) {
                    continue;
                }
                int length = 0;
                FileHandle handle = arc->fileHandleWithPath(lowerPath, &length);
                if (handle.isOpen()) {
                    return decoder->decodeBitmapWithFileHandle(handle, length);
                }
            }

            const std::string diskPath =
                stringByAppendingPathComponent(getNScrRootDirectory(), lowerPath);
            const long long length = fileLengthOnDisk(diskPath);
            if (length >= 0) {
                FileHandle handle = FileHandle::fileHandleForReadingAtPath(diskPath);
                return decoder->decodeBitmapWithFileHandle(handle, static_cast<int>(length));
            }
            return nullptr;
        }
    }

    // アーカイブ中のspb圧縮データはbitmapを返してくるので、
    // 移植後はどちらの経路でも「画像バイト列」を ImageCodec でデコードする。
    const Data decodeObj = getData(path);
    if (decodeObj.isEmpty()) {
        return nullptr;
    }
    return ImageCodec::decode(decodeObj);
}

// 原 -(NSImage*)getImage:(NSString*)path transMode:(BOOL)aBool animate:(BOOL)isAnimate
Ptr<Image> TYResourceServer::getImage(const std::string& path, bool transMode, bool isAnimate) {
    std::string filePath;
    std::vector<std::string> pathArray;
    std::vector<std::string> tagArray;
    std::string transmode;

    // 画像タグ取得
    pathArray = componentsSeparatedByString(path, ";");
    if (pathArray.size() != 1) {
        tagArray = componentsSeparatedByString(pathArray[0], "/");
    }

    if (!transMode) {
        transmode = TYTRANSMODE_COPY;
    } else if (path.size() > 2 && charsInRange(path, makeRange(0, 2)) == ":s") {
        // 文字列スプライト
        return getImageFromString(charsFromIndex(path, 2));
    } else if (pathArray.size() == 1) {
        transmode = defaultTransmode;
    } else {
        // 最初のタグの先頭 1 文字（区切り記号 ':'）を落として透過モードにする。
        transmode = tagArray.empty() ? std::string() : charsFromIndex(tagArray[0], 1);
    }

    if (filelog_) {
        addlog(path);
    }

    // ファイルのパスを切り出し（最後の ';' 区切り要素）
    filePath = winPathToUnix(componentsSeparatedByString(path, ";").back());

    Ptr<Bitmap> bitmap = getBitmap(filePath);

    if (!bitmap) {
        logf("failed to load Image from Archives and disk [%s]", path.c_str());
        return nullptr;
    }

    // アニメーションタグ取得
    if (isAnimate) {
        if (tagArray.size() == 2) {
            // とりあえず単一インターバルのループのみで。
            const std::string animeOperate = tagArray.back();
            const std::vector<std::string> animeOperateArray =
                componentsSeparatedByString(animeOperate, ",");

            if (animeOperateArray.size() >= 3) {
                // 原: cellCount / interval / loopType
                int cellCount = intValue(animeOperateArray[0]);
                const Value intervalValue(intValue(animeOperateArray[1]));
                const Value loopType(intValue(animeOperateArray[2]));

                // 原実装は 0 以下を渡すと分割数 0 のビットマップを作っていた。
                // 移植後は 1 以上に丸める（落ちないための安全策）。
                if (cellCount <= 0) {
                    cellCount = 1;
                }

                resizeToPixelsSize(*bitmap);
                std::vector<Ptr<Bitmap>> bitmapArray;
                bitmap->divideHorizontally(cellCount, &bitmapArray);

                std::vector<Ptr<Image>> imageArray;
                const size_t cells = std::min(static_cast<size_t>(cellCount), bitmapArray.size());
                for (size_t i = 0; i < cells; i++) {
                    imageArray.push_back(transrateImageFromBitmap(bitmapArray[i], transmode));
                }

                const Dictionary infoDict{
                    {TYAnimationModeInfo, loopType},
                    {TYAnimationIntervalInfo, intervalValue},
                };
                return make<TYAnimationCellImage>(imageArray, infoDict);
            }

            // タグが壊れている場合は通常画像として返す（原実装は例外送出）。
            logf("invalid animation tag [%s] in [%s]", animeOperate.c_str(), path.c_str());
        }
    }

    // ビットマップ変換
    return transrateImageFromBitmap(bitmap, transmode);
}

// 原 -(NSImage*)getImage:(NSString*)path transMode:(BOOL)aBool
Ptr<Image> TYResourceServer::getImage(const std::string& path, bool transMode) {
    return getImage(path, transMode, false);
}

// 原 -(NSImage*)transrateImageFromBitmap:(NSBitmapImageRep*)bitmap
//                                  transMode:(NSString*)transmode // private
Ptr<Image> TYResourceServer::transrateImageFromBitmap(Ptr<Bitmap> bitmap,
                                                      const std::string& transMode) {
    if (!bitmap) {
        return nullptr;
    }

    Ptr<Image> image = std::make_shared<Image>();
    image->addRepresentation(bitmap);

    if (transMode == TYTRANSMODE_ALPHA) {
        // マスク付き画像ファイル
        image = ConvertImagePackedAlpha(image.get());
    } else if (transMode == TYTRANSMODE_COPY) {
        // そのまま
        ;
    } else if (transMode == TYTRANSMODE_LEFTTOP) {
        image = ConvertImageTransrateLeftTop(image.get());
    } else if (hasPrefix(transMode, TYTRANSMODE_MASK)) {
        // マスク画像付き（モード文字列は "m" + マスク画像パス。原実装と同じく
        // 先頭 2 文字を落としてマスクのパスにする）。
        // MEMO: 原実装はマスク画像を作るところで空の NSImage を渡してしまい、
        //       さらに ConvertImageWithMaskImage 側が srcImage をマスクに使う
        //       バグがあった。移植後の ConvertImageWithMaskImage は
        //       渡されたマスク画像を正しく使う（docs/STATUS.md の既知の差異）。
        const std::string maskPath =
            charCount(transMode) > 2 ? charsFromIndex(transMode, 2) : std::string();
        const Ptr<Bitmap> maskBitmap = getBitmap(maskPath);
        Ptr<Image> maskImage;
        if (maskBitmap) {
            maskImage = Image::imageWithBitmap(maskBitmap);
        } else {
            logf("failed to load mask Image [%s]", maskPath.c_str());
        }
        image = ConvertImageWithMaskImage(image.get(), maskImage.get());
    } else {
        // そのまま
        ;
    }

    // pixelサイズに補正
    // 原: rep = [image bestRepresentationForDevice:nil]; [rep setSize:...]; [image setSize:...]
    if (!image) {
        return nullptr;
    }
    if (Ptr<Bitmap> rep = image->bestRepresentationForDevice()) {
        resizeToPixelsSize(*rep);
        image->setSize(rep->size());
    }

    return image;
}

// 原 -(NSImage*)getImageFromString:(NSString*)str
Ptr<Image> TYResourceServer::getImageFromString(const std::string& str) {
    // NSCharacterSet *cset = [ NSCharacterSet alphanumericCharacterSet ];
    std::string text = str;
    std::vector<Color> colors;
    TYStageManager* manager = TYStageManager::sharedManager();
    bool isOrgSize = false;  // サイズ指定フラグ
    int fontWidth = 0;
    int fontHeight = 0;
    int fontInterval = 0;
    Dictionary textAttDict;

    // 文字列の変数展開
    // 原: str = [[TYScriptEngine sharedEngine] stringOfReplaceVars:str];
    // エンジン未生成（テスト・単体利用）のときは展開しない。
    if (TYScriptEngine* engine = TYScriptEngine::sharedEngine()) {
        text = engine->stringOfReplaceVars(text);
    }

    // 原は常に TYStageManager のテキスト属性を参照していた。
    // マネージャ未生成のときは TextAttributes の既定値で代替する。
    const TextAttributes defaultAttributes;
    const Dictionary managerAttDict =
        manager ? manager->textAttDict() : defaultAttributes.toDictionary();

    if (hasPrefix(text, "/")) {
        // サイズ指定付きスプライト
        std::string substr;
        Scanner scanner(charsFromIndex(text, 1));

        isOrgSize = true;

        scanner.scanUpToString(",", &substr);
        fontWidth = intValue(substr);
        scanner.setScanLocation(scanner.scanLocation() + 1);

        substr.clear();
        scanner.scanUpToString(",", &substr);
        fontHeight = intValue(substr);
        scanner.setScanLocation(scanner.scanLocation() + 1);

        substr.clear();
        scanner.scanUpToString(";", &substr);
        fontInterval = intValue(substr);
        scanner.setScanLocation(scanner.scanLocation() + 1);

        // フォントサイズは縦、横の小さい方に合わせる
        if (fontWidth < fontHeight) {
            fontHeight = fontWidth;
        } else if (fontWidth > fontHeight) {
            fontWidth = fontHeight;
        }

        // 原: textAttDict = [[manager textAttDict] mutableCopy] して
        //     NSFontAttributeName をサイズ fontHeight のフォントに差し替える。
        // 移植後は TextAttributes（フォント名 + ポイントサイズ）を経由して
        // 属性辞書を作り直す。
        TextAttributes attributes = TextAttributes::fromDictionary(managerAttDict);
        attributes.font = Font::fontWithName(attributes.font.fontName(), fontHeight);
        textAttDict = attributes.toDictionary();

        text = charsFromIndex(scanner.string(), scanner.scanLocation());
    }

    // '/' 指定の interval（fontInterval）は原実装でも読み捨てられている。
    // （実際の字間は常に [manager textPitchx] が使われる）
    (void)fontInterval;

    // 先頭に並ぶ '#rrggbb' 形式の色指定をすべて取り出す。
    int i = 0;
    const int len = charCount(text);
    while (i < len && charAtIndex(text, i) == U'#') {
        const std::string buffer = charsInRange(text, makeRange(i, 7));
        colors.push_back(getColorWithHTMLFormat(buffer));
        i += 7;
    }

    const Dictionary attributes = isOrgSize ? textAttDict : managerAttDict;
    const int useFontHeight = isOrgSize ? fontHeight
                                        : (manager ? manager->textFontHeight()
                                                   : static_cast<int>(defaultAttributes.font.pointSize()));
    const int useFontWidth = isOrgSize ? fontWidth
                                       : (manager ? manager->textFontWidth()
                                                  : static_cast<int>(defaultAttributes.font.pointSize()));
    const int interval = manager ? manager->textPitchx() : 0;
    const bool shadow = manager ? manager->isShadow() : false;

    std::vector<Ptr<Image>> images = TYStringImage::imagesWithString(
        charsFromIndex(text, i), attributes, colors, useFontHeight, useFontWidth, interval, shadow);

    return make<TYCellImage>(images);
}

// 原 -(void)addSpi:(NSString*)pluginName extension:(NSString*)extension
void TYResourceServer::addSpi(const std::string& pluginName, const std::string& extension) {
    // 画像データ解凍プラグインのロード
    (void)pluginName;  // MEMO: いずれ外部バンドルの読み込みを可能にする。

    const std::string ext = lowercase(extension);
    if (ext == "nbz") {
        spiPluginDict[ext] = make<TYNBZDecompresser>();
    }
}

// 原 -(void)addSoundPressPlugin:(NSString*)pluginName extension:(NSString*)extension
void TYResourceServer::addSoundPressPlugin(const std::string& pluginName,
                                           const std::string& extension) {
    // 音声データ解凍プラグインのロード
    (void)pluginName;  // MEMO: いずれ外部バンドルの読み込みを可能にする。

    const std::string ext = lowercase(extension);
    if (ext == "nbz") {
        soundPressPluginDict[ext] = make<TYNBZDecompresser>();
    }
}

// 原 -(NSData*)getSoundData:(NSString*)path
Data TYResourceServer::getSoundData(const std::string& path) {
    if (path.empty()) {
        return Data();
    }

    // パスのデリミタを変換
    const std::string convPath = lowercase(winPathToUnix(path));

    // プラグイン定義があればそれを使う。しかしなんですかこの汚いコードは
    if (!soundPressPluginDict.empty()) {
        const std::string extension = pathExtension(convPath);
        const auto decompresser = soundPressPluginDict.find(extension);
        if (decompresser != soundPressPluginDict.end() && decompresser->second) {
            // 原実装の soundPressPluginDict は TYDecompresser<TYDataDecoder> だった。
            // 移植ヘッダでは Ptr<TYDecompresser> なので dynamic_cast で降りる。
            TYDataDecoder* decoder = dynamic_cast<TYDataDecoder*>(decompresser->second.get());
            if (!decoder) {
                return Data();
            }

            for (const Ptr<TYArchiver>& arc : ty_archivers) {
                if (!arc) {
                    continue;
                }
                int length = 0;
                FileHandle handle = arc->fileHandleWithPath(convPath, &length);
                if (handle.isOpen()) {
                    return decoder->decodeDataWithFileHandle(handle, length);
                }
            }

            const std::string diskPath =
                stringByAppendingPathComponent(getNScrRootDirectory(), convPath);
            const long long length = fileLengthOnDisk(diskPath);
            if (length >= 0) {
                FileHandle handle = FileHandle::fileHandleForReadingAtPath(diskPath);
                return decoder->decodeDataWithFileHandle(handle, static_cast<int>(length));
            }
            return Data();
        }
    }

    return getData(convPath);
}

// 原 -(void)addlog:(NSString*)filename
void TYResourceServer::addlog(const std::string& filename) {
    filelogDict.setObjectForKey(Value(true), uppercase(filename));
}

// 原 -(void)setDefaultTransMode:(NSString*)transmode
void TYResourceServer::setDefaultTransMode(const std::string& transMode) {
    defaultTransmode = transMode;
}

// 原 -(BOOL)fchk:(NSString*)filename
bool TYResourceServer::fchk(const std::string& filename) {
    return !filelogDict.objectForKey(uppercase(filename)).isNone();
}

// 原 -(BOOL)filelog:(NSString*)path
bool TYResourceServer::filelog(const std::string& path) {
    unsigned char buf = 0;

    filelogDict = Dictionary();

    // MEMO:ここでまずログを書き出すディレクトリの書き込み権限チェックを入れる。

    filelog_ = true;

    FileHandle handle = FileHandle::fileHandleForReadingAtPath(path);
    if (!handle.isOpen()) {
        return true;
    }

    // 1 行目＝記録件数（10 進テキスト）
    Data numData = Data::withCapacity(1);
    while (readByte(handle, buf)) {
        if (buf == 0x0a) {
            break;
        }
        numData.appendByte(buf);
    }
    const int fileNum = intValue(numData.asString());

    for (int i = 0; i < fileNum; i++) {
        if (!readByte(handle, buf)) {
            break;
        }
        if (buf != '"') {
            break;
        }

        Data entryData = Data::withCapacity(1);
        for (;;) {
            if (!readByte(handle, buf)) {
                break;
            }
            if (buf == '"') {
                break;
            }
            entryData.appendByte(buf);
        }
        // XORマスクをかけられているので戻す。
        XORMaskToAllBytes(entryData, 132);

        // 原: [NSString stringWithCSJISString:[bufData bytes]]
        filelogDict.setObjectForKey(Value(true),
                                   stringWithCSJISString(entryData.asString().c_str()));
    }

    handle.closeFile();

    return true;
}

// 原 -(BOOL)saveLog:(NSString*)path
bool TYResourceServer::saveLog(const std::string& path) {
    if (!filelog_) {
        return true;
    }

    char numbuf[12];
    Data writeData = Data::withCapacity(2);

    const int count = static_cast<int>(filelogDict.count());
    std::snprintf(numbuf, sizeof(numbuf), "%d\n", count);
    writeData.appendBytes(numbuf, std::strlen(numbuf));

    for (const auto& entry : filelogDict) {
        writeData.appendBytes("\"", 1);
        Data data = sjisData(entry.first);
        XORMaskToAllBytes(data, 132);
        writeData.appendData(data);
        writeData.appendBytes("\"", 1);
    }

    writeData.writeToFile(path, true);

    return true;
}

// 原 -(void)addEffectPattern:(NSString*)path
void TYResourceServer::addEffectPattern(const std::string& path) {
    // 原実装は getBitmap: で得たビットマップから TYEffectPatternMap を作っていた
    // （移植ヘッダの TYEffectPatternMap は Ptr<Bitmap> を受け取るコンストラクタのみ）。
    const Ptr<Bitmap> bmp = getBitmap(path);
    if (bmp) {
        Ptr<TYEffectPatternMap> pattern = make<TYEffectPatternMap>(bmp);
        if (pattern) {
            effectPatternDict[path] = pattern;
        }
    }
}

// 原 -(TYEffectPatternMap*)getEffectPattern:(NSString*)path
TYEffectPatternMap* TYResourceServer::getEffectPattern(const std::string& path) {
    const auto found = effectPatternDict.find(path);
    if (found != effectPatternDict.end()) {
        return found->second.get();
    }

    addEffectPattern(path);

    const auto added = effectPatternDict.find(path);
    return added == effectPatternDict.end() ? nullptr : added->second.get();
}

// 原 -(void)executeBundle:(NSString*)pathAndArg
void TYResourceServer::executeBundle(const std::string& pathAndArg) {
    std::string bundlePath;
    std::string dllPath;
    std::string argStr = std::string();

    // DLL名と引数のパース
    {
        Scanner scanner(pathAndArg);
        std::string str;

        if (!scanner.scanUpToString("/", &str)) {
            dllPath = pathAndArg;
        } else {
            dllPath = str;
            argStr = charsFromIndex(pathAndArg, scanner.scanLocation() + 1);
        }

        bundlePath = stringByAppendingPathExtension(deletingPathExtension(dllPath), "bundle");
    }

    Ptr<TYExecutablePlugin> plugin;
    const auto foundBundle = executableBundles.find(bundlePath);
    if (foundBundle != executableBundles.end()) {
        plugin = foundBundle->second;
    }

    if (!plugin) {
        // 原: NSBundle をロードして principalClass をインスタンス化していた。
        // 移植後は TYPluginRegistry から名前で引く（動的ロードは行わない）。
        Ptr<TYPlugin> found = TYPluginRegistry::shared().pluginWithName(bundlePath);
        if (!found) {
            found = TYPluginRegistry::shared().pluginWithName(dllPath);
        }
        if (!found) {
            // 大文字小文字の違い（"MarDLG" / "mardlg" など）を吸収する。
            const std::string wantedBundle = lowercase(bundlePath);
            const std::string wantedDll = lowercase(dllPath);
            for (const std::string& name : TYPluginRegistry::shared().pluginNames()) {
                const std::string lowerName = lowercase(name);
                if (lowerName == wantedBundle || lowerName == wantedDll) {
                    found = TYPluginRegistry::shared().pluginWithName(name);
                    break;
                }
            }
        }

        if (!found) {
            // 原実装はここで「bundle をロードできなければ何もせず戻る」だった。
            logf("can't load bundle [%s]", bundlePath.c_str());
            return;
        }

        plugin = found;
        executableBundles[bundlePath] = plugin;
    }

    plugin->execPlugin(TYCCSProxy::proxy(), argStr);
}

}  // namespace ty
