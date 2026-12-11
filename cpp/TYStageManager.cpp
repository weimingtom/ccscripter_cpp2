//
//  TYStageManager.m
//  Tukuyomi
//
//  Created by toveta on Sun Aug 19 2001.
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

#include "TYStageManager.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "TYAliasArgment.h"
#include "TYAutoModeController.h"
#include "TYBar.h"
#include "TYCellImage.h"
#include "TYConstStringArgment.h"
#include "TYEnviroment.h"
#include "TYExtraButtonManager.h"
#include "TYImageUtil.h"
#include "TYIntVarArgment.h"
#include "TYLookbackLayer.h"
#include "TYMiscUtil.h"
#include "TYNew_QuakeEffectGenerater.h"
#include "TYNovelLayer.h"
#include "TYNScrSprite.h"
#include "TYQuakeEffectGenerater.h"
#include "TYResourceServer.h"
#include "TYSelectionManager.h"
#include "TYSoundController.h"
#include "TYStandingChar.h"
#include "TYStringImage.h"
#include "TYWaitCursor.h"

// 原：int VSCREEN_WIDTH=640; int VSCREEN_HEIGHT=480;
// 画面モードにより 640x480 / 800x600 が入る（setModeSVGA）。
int VSCREEN_WIDTH = 640;
int VSCREEN_HEIGHT = 480;

// 原：NSString* const CSEL_LABEL=@"*customsel";
const std::string CSEL_LABEL = "*customsel";

namespace {

// -----------------------------------------------------------------------------
// 原 static NSCharacterSet *charcterOfReferenceVarSet;
//   （+initialize で @"$%" から作成。テキスト中の変数展開記号）
// -----------------------------------------------------------------------------
const CharacterSet& charcterOfReferenceVarSet() {
    static const CharacterSet set = CharacterSet::withCharactersInString("$%");
    return set;
}

// 原 static NSRect TYFontRect(const NSPoint*,NSRect*,BOOL)
Rect TYFontRect(const Point* drawPoint, Rect* fontRect, bool shadowed) {
    const double thickness = shadowed ? static_cast<double>(SHADOW_TICKNESS) : 0.0;
    return makeRect(drawPoint->x + fontRect->origin.x,
                    drawPoint->y + fontRect->origin.y - thickness,
                    fontRect->size.width + thickness,
                    fontRect->size.height + thickness);
}

// 原 -init で NSBundle のローカライズ文字列から取得していたキー。
// 移植後は同じキーで TYEnviroment を引く。
const char JAPANESE_HYPHENATION_CHARSET[] = "JAPANESE_HYPHENATION_CHARSET";

// 起動時に生成するクリック待ちカーソルのリソース（原 .m の文字列そのまま）
const char DEFAULT_CLICK_WAIT_CURSOR[] = ":l/3,160,2;cursor0.bmp";
const char DEFAULT_PAGE_WAIT_CURSOR[] = ":l/3,160,2;cursor1.bmp";

// -----------------------------------------------------------------------------
// 引数オブジェクトを文字列として取り出す。
//   原コードは「NSString でも TYArgment でも同じメッセージが通る」ことを
//   前提にしていた。移植後は引数の型（TYArgType）で場合分けする。
//   数値系の引数に stringObj を送ると例外になるため、必ず型で分岐する。
// -----------------------------------------------------------------------------
std::string argmentText(const ArgmentPtr& argment) {
    if (!argment) return std::string();
    switch (argment->argType()) {
        case TYConstStringArgType:
        case TYStringVarArgType:
        case TYFchkArgType:
        case TYAliasArgType:
            return argment->stringObj();
        case TYDigitArgType:
        case TYIntVarArgType:
        default:
            return argment->intNumber().stringValue();
    }
}

// -----------------------------------------------------------------------------
// コマンド引数の読み出しヘルパ。
//   原コードは
//       [ [ engine getValueOfArgment:[ argments objectAtIndex:i ] ] intValue ]
//   を多用していた。範囲外アクセスは例外で落ちていたため、移植後は
//   要求された操作をログに残したうえで既定値を返す（クラッシュさせない）。
// -----------------------------------------------------------------------------
class Args {
public:
    Args(TYScriptEngine* engine, const Argments& argments, const char* commandName)
        : engine_(engine), argments_(argments), commandName_(commandName) {}

    size_t count() const { return argments_.count(); }

    bool has(int index) const {
        return index >= 0 && static_cast<size_t>(index) < argments_.count();
    }

    ArgmentPtr argment(int index) const {
        ArgmentPtr argment = argmentAt(argments_, index);
        if (!has(index)) reportMissing(index);
        return argment;
    }

    // 原 [engine getValueOfArgment:[argments objectAtIndex:index]]
    Value value(int index) const {
        if (!has(index)) {
            reportMissing(index);
            return Value();
        }
        if (const ArgmentPtr argment = argmentAt(argments_, index)) {
            if (engine_) return engine_->getValueOfArgment(argment);
            return Value(argmentText(argment));
        }
        // 引数オブジェクトではなく素の Value が入っている場合
        return argments_.objectAtIndex(static_cast<size_t>(index));
    }

    int intValue(int index) const { return value(index).intValue(); }

    // 原 [engine getStringOfArgment:[argments objectAtIndex:index]]
    std::string string(int index) const {
        if (!has(index)) {
            reportMissing(index);
            return std::string();
        }
        if (const ArgmentPtr argment = argmentAt(argments_, index)) {
            if (engine_) return engine_->getStringOfArgment(argment);
            return argmentText(argment);
        }
        return argments_.objectAtIndex(static_cast<size_t>(index)).stringValue();
    }

    // 原 [ [ argments objectAtIndex:index ] stringValue ]（変数展開しない素の値）
    std::string rawString(int index) const {
        if (!has(index)) {
            reportMissing(index);
            return std::string();
        }
        if (const ArgmentPtr argment = argmentAt(argments_, index)) {
            return argmentText(argment);
        }
        return argments_.objectAtIndex(static_cast<size_t>(index)).stringValue();
    }

    // 原 [ [ argments objectAtIndex:index ] lowercaseString ]
    std::string lowercaseString(int index) const { return lowercase(rawString(index)); }

    // 原 [ [ argments objectAtIndex:index ] argType ]
    TYArgType argType(int index) const {
        if (!has(index)) {
            reportMissing(index);
            return TYConstStringArgType;
        }
        if (const ArgmentPtr argment = argmentAt(argments_, index)) return argment->argType();
        return TYConstStringArgType;
    }

private:
    void reportMissing(int index) const {
        ty::log(str("TYStageManager: ", commandName_, " の第 ", index, " 引数が不足しています（引数 ",
                    static_cast<int>(argments_.count()), " 個）"),
                LogLevel::Warning);
    }

    TYScriptEngine* engine_ = nullptr;
    const Argments& argments_;
    const char* commandName_;
};

// -----------------------------------------------------------------------------
// 所有権を持たない Ptr<Image>。
//   原コードは -changeEffectionImage: などで retain せずにイメージを渡していた。
// -----------------------------------------------------------------------------
Ptr<Image> nonOwningImage(Image* image) {
    return Ptr<Image>(image, [](Image*) {});
}

// -----------------------------------------------------------------------------
// 原 NSRectFillUsingOperation(rect, op) 相当。
//   graphics::fillRect は Copy 固定なので、合成演算を指定できる版を用意する。
// -----------------------------------------------------------------------------
void fillRectUsingOperation(Rect rect, const Color& color, CompositingOperation op) {
    Image* target = graphics::currentTarget();
    if (!target || !target->bitmap() || !target->bitmap()->isValid()) return;
    target->bitmap()->fillRect(rect, color, op);
}

// -----------------------------------------------------------------------------
// TYNScrSprite の検索（原 -objectEnumerator による線形探索と同じ順序）
// -----------------------------------------------------------------------------
int indexOfSprite(const std::vector<Ptr<TYNScrSprite>>& sprites, int idNo) {
    for (size_t i = 0; i < sprites.size(); ++i) {
        if (sprites[i] && sprites[i]->spriteID() == idNo) return static_cast<int>(i);
    }
    return -1;
}

Ptr<TYNScrSprite> spriteWithID(const std::vector<Ptr<TYNScrSprite>>& sprites, int idNo) {
    const int index = indexOfSprite(sprites, idNo);
    return index < 0 ? nullptr : sprites[static_cast<size_t>(index)];
}

// -----------------------------------------------------------------------------
// エフェクト定義の取り出し。
//   原：[ effectDefDict objectForKey:[ NSNumber numberWithInt:effectNo ] ]
//   移植後は std::map<int, Ptr<TYEffectDefinitionValue>>。
// -----------------------------------------------------------------------------
Ptr<TYEffectDefinitionValue> effectDefinitionOf(
    const std::map<int, Ptr<TYEffectDefinitionValue>>& dictionary, int effectNo) {
    const auto it = dictionary.find(effectNo);
    return it == dictionary.end() ? nullptr : it->second;
}

// -----------------------------------------------------------------------------
// カーソル描画先のビュー。
//   原コードは -drawToView: に controller 自身を渡していた（controller が
//   -directDrawImage:inRect:fromRect: を実装していたため）。移植後は
//   メインウインドウの内容ビューを渡す。
// -----------------------------------------------------------------------------
View* mainContentView(TYMainController* controller) {
    if (!controller) return nullptr;
    Window* window = controller->mainWindow();
    return window ? window->contentView().get() : nullptr;
}

// -----------------------------------------------------------------------------
// NSCoding オブジェクトの保存／復元（原 NSArchiver 相当）。
//   移植後は DictionaryCoder で辞書化し、SaveDataDictionary::valueOf で
//   Value としてセーブデータに埋め込む（ty/TYSaveDataCoding.h）。
// -----------------------------------------------------------------------------
template <class T>
Value encodeCodedObject(const Ptr<T>& object) {
    if (!object) return Value();
    DictionaryCoder coder;
    object->encodeWithCoder(coder);
    return SaveDataDictionary::valueOf(coder.dictionary());
}

// セーブデータ中の入れ子辞書（NSCoding オブジェクト相当）を取り出す。
//   辞書でなければ空辞書を返す。
Dictionary decodeCodedDictionary(const Value& value) {
    return SaveDataDictionary::dictionaryOfValue(value);
}

// -----------------------------------------------------------------------------
// TYNovelLayer / TYLookbackLayer の保存・復元。
//
// 移植メモ（重要）：
//   原実装のセーブデータは、この 2 つを「NSCoding オブジェクト」として
//   NSArchiver に書いていた（-encodeWithCoder: は textArray / tempString /
//   voiceArray を保存する）。移植後も同じ形、つまり DictionaryCoder で辞書化
//   した値を格納する。
//   画素（BMP）で保存することも検討したが、
//     * 移植後の TYNovelLayer::recache / TYLookbackView は textArray から
//       描き直すため、画素だけではロード後の再描画で失われる
//     * -getText（ty_gettext 命令）が空文字列になり原実装と挙動が変わる
//     * 1 セーブあたり数百 KB 増える
//   という理由で採用していない（原実装と同じ「テキストを保存する」形）。
// -----------------------------------------------------------------------------
template <class T>
Value encodeCodedLayer(const Ptr<T>& layer) {
    if (!layer) return Value();
    DictionaryCoder coder;
    layer->encodeWithCoder(coder);
    return SaveDataDictionary::valueOf(coder.dictionary());
}

// 辞書からレイヤーを復元する（辞書が空なら false）
template <class T>
bool decodeCodedLayer(const Value& value, const Ptr<T>& layer) {
    if (!layer) return false;
    const Dictionary dictionary = decodeCodedDictionary(value);
    if (dictionary.count() == 0) return false;
    DictionaryCoder coder(dictionary);
    layer->decodeWithCoder(coder);
    return true;
}

// 原 +sharedManager が返していた実体（.m の static id sharedManager）
TYStageManager* sSharedManager = nullptr;

}  // namespace

// -----------------------------------------------------------------------------
// 原 NSRect TYVirtualScreenRect() / NSSize TYVirtualScreenSize()
// -----------------------------------------------------------------------------
Size TYVirtualScreenSize() {
    return makeSize(static_cast<double>(VSCREEN_WIDTH), static_cast<double>(VSCREEN_HEIGHT));
}

Rect TYVirtualScreenRect() {
    return makeRect(0.0, 0.0, static_cast<double>(VSCREEN_WIDTH),
                    static_cast<double>(VSCREEN_HEIGHT));
}

// 原 NSRect TYFromRect(NSPoint* drawPoint,NSSize* imageSize,NSSize* bgSize)
//   画像を drawPoint に置いたときに画面内に残る領域を返す。
Rect TYFromRect(Point* aPoint, Size* aSize, Size* aScreenSize) {
    const Rect imageRect = makeRect(0.0, 0.0, aSize->width, aSize->height);
    const Rect backgroundRect = makeRect(-aPoint->x, -aPoint->y, aScreenSize->width,
                                         aScreenSize->height);

    return intersectRect(imageRect, backgroundRect);
}

// -----------------------------------------------------------------------------
// 原 +(id)sharedManager
// -----------------------------------------------------------------------------
TYStageManager* TYStageManager::sharedManager() {
    return sSharedManager;
}

// -----------------------------------------------------------------------------
// 原 +(void)setModeSVGA
// -----------------------------------------------------------------------------
void TYStageManager::setModeSVGA() {
    VSCREEN_WIDTH = 800;
    VSCREEN_HEIGHT = 600;
}

// -----------------------------------------------------------------------------
// 原 - (id)init
//
// 移植メモ：原実装は「既に sharedManager があればそれを返す」ため init が
//   2 回目以降は別インスタンスを捨てていた。C++ のコンストラクタは値を
//   返せないので、最初に生成されたインスタンスを sharedManager() が返す
//   という形で同じ観測結果にしている（2 個目以降は生成されても共有されない）。
// -----------------------------------------------------------------------------
TYStageManager::TYStageManager() {
    if (!sSharedManager) {
        sSharedManager = this;
    }

    // エフェクト定義辞書作成
    //effecter = [ [ TYEffecter alloc ] init ];
    effectDefDict[WINDOW_EFFECT_NO] = TYEffectDefinitionValue::valueWithEffectDefinition(
        TYMakeEffectDefinition(TYEffectInstant, 0, std::string()));
    effectDefDict[0] = TYEffectDefinitionValue::valueWithEffectDefinition(
        TYMakeEffectDefinition(TYEffectCached, 0, std::string()));
    effectDefDict[1] = TYEffectDefinitionValue::valueWithEffectDefinition(
        TYMakeEffectDefinition(TYEffectInstant, 0, std::string()));

    visualLayer_ = Image::imageWithSize(TYVirtualScreenSize());
    compositeLayer_ = Image::imageWithSize(TYVirtualScreenSize());
    bgImage = Image::imageWithSize(TYVirtualScreenSize());
    bgImage->lockFocus();
    graphics::fillRect(TYVirtualScreenRect(), Color::blackColor());
    bgImage->unlockFocus();

    bgRect = makeRect(0.0, 0.0, static_cast<double>(VSCREEN_WIDTH),
                      static_cast<double>(VSCREEN_HEIGHT));

    underline = 0.0;

    eraseTextWindow = true;

    textLeftOffset = 8;
    textTopOffset = 16;
    textColumn = 23;
    textRow = 16;
    textFontWidth_ = 26;
    textFontHeight_ = 26;
    textPitchx_ = 0;
    textPitchy = 2;
    defaultSpeed = Array{Value(40), Value(20), Value(10)};
    userTextSpeed_ = 20;
    textSpeed = &userTextSpeed_;
    textBold = true;
    textShadowed = true;
    textFontName = TYEnviroment::objectForKey(Value(TYFontNameEnviroment)).stringValue();
    textFont = Font::fontWithName(textFontName, (textFontWidth_ <= textFontHeight_)
                                                  ? static_cast<double>(textFontWidth_)
                                                  : static_cast<double>(textFontHeight_));
    textFontColor = Color::whiteColor();
    makeAttributeDict();
    textWindowRect_ = TYVirtualScreenRect();

    {
        const std::string str =
            TYEnviroment::objectForKey(Value(JAPANESE_HYPHENATION_CHARSET)).stringValue();
        if (charCount(str)) {
            hyphenationSet = CharacterSet::withCharactersInString(str);
        }
    }
    // テキストウインドウとノベルレイヤーの初期化
    loadTextWindow(DEFAULT_TEXTWINDOW);
    novelLayer = make<TYNovelLayer>();
    novelLayer->setManager(this);

    layoutManager = make<LayoutManager>();
    layoutManager->addTextContainer(make<TextContainer>(zeroSize()));
    // 原：[[[NSTextStorage alloc] initWithString:@""] addLayoutManager:layoutManager]; // dummy
    layoutManager->replaceTextStorage(make<TextStorage>(std::string()));

    // 空のボタンマネージャを用意
    buttonManager = make<TYExtraButtonManager>(this, nullptr);

    // スプライト配列の初期化
    spriteArray.clear();
    spriteArray.reserve(1);
    humanz = 25;

    selectColor = Color(1.0, 1.0, 1.0, 1.0);
    unSelectColor = Color((255 - 99) / 255.0, (255 - 99) / 255.0, (255 - 99) / 255.0, 1.0);

    // カーソル初期設定
    clickWaitCursor = TYWaitCursor::createWithResource(DEFAULT_CLICK_WAIT_CURSOR, zeroPoint(), false);
    if (clickWaitCursor) clickWaitCursor->setDelegate(this);
    pageWaitCursor = TYWaitCursor::createWithResource(DEFAULT_PAGE_WAIT_CURSOR, zeroPoint(), false);
    if (pageWaitCursor) pageWaitCursor->setDelegate(this);

    NotificationCenter::defaultCenter().addObserver(
        this, TYSpriteAnimationNotification, [this](Notification* aNotification) {
            updateSprites(aNotification);
        });

    // MEMO:CCScripterが二つ以上同時に起動してるとその通知も受け取ってしまう？
    // スレッド間でのみ受け付けたい場合には、objectにNSAppを設定してみるというのはどうか。
    NotificationCenter::distributedCenter().addObserver(
        this, TYSoundStartNotification, [this](Notification* aNotification) {
            startWaveSound(aNotification);
        });
    NotificationCenter::distributedCenter().addObserver(
        this, TYSoundFinishNotification, [this](Notification* aNotification) {
            stopWaveSound(aNotification);
        });

    // 原 -respondsToSelector: + -performSelector: の置き換え
    registerCommands();
}

// -----------------------------------------------------------------------------
// コマンドテーブル登録（原 .m の ty_* セレクタ 71 個）
//   コマンド名 = セレクタ名から "ty_" と末尾の ":" を除いたもの。
// -----------------------------------------------------------------------------
void TYStageManager::registerCommands() {
    registerCommand("effect", [this](Argments& argments) { ty_effect(argments); });
    registerCommand("windoweffect", [this](Argments& argments) { ty_windoweffect(argments); });
    registerCommand("setwindow", [this](Argments& argments) { ty_setwindow(argments); });
    registerCommand("erasetextwindow",
                    [this](Argments& argments) { ty_erasetextwindow(argments); });
    registerCommand("textoff", [this](Argments& argments) { ty_textoff(argments); });
    registerCommand("texton", [this](Argments& argments) { ty_texton(argments); });
    registerCommand("bg", [this](Argments& argments) { ty_bg(argments); });
    registerCommand("transmode", [this](Argments& argments) { ty_transmode(argments); });
    registerCommand("underline", [this](Argments& argments) { ty_underline(argments); });
    registerCommand("ld", [this](Argments& argments) { ty_ld(argments); });
    registerCommand("cl", [this](Argments& argments) { ty_cl(argments); });
    registerCommand("humanz", [this](Argments& argments) { ty_humanz(argments); });
    registerCommand("lsp", [this](Argments& argments) { ty_lsp(argments); });
    registerCommand("lsph", [this](Argments& argments) { ty_lsph(argments); });
    registerCommand("csp", [this](Argments& argments) { ty_csp(argments); });
    registerCommand("vsp", [this](Argments& argments) { ty_vsp(argments); });
    registerCommand("msp", [this](Argments& argments) { ty_msp(argments); });
    registerCommand("amsp", [this](Argments& argments) { ty_amsp(argments); });
    registerCommand("cell", [this](Argments& argments) { ty_cell(argments); });
    registerCommand("allsphide", [this](Argments& argments) { ty_allsphide(argments); });
    registerCommand("allspresume", [this](Argments& argments) { ty_allspresume(argments); });
    registerCommand("spstr", [this](Argments& argments) { ty_spstr(argments); });
    registerCommand("bar", [this](Argments& argments) { ty_bar(argments); });
    registerCommand("barclear", [this](Argments& argments) { ty_barclear(argments); });
    registerCommand("monocro", [this](Argments& argments) { ty_monocro(argments); });
    registerCommand("nega", [this](Argments& argments) { ty_nega(argments); });
    registerCommand("print", [this](Argments& argments) { ty_print(argments); });
    registerCommand("repaint", [this](Argments& argments) { ty_repaint(argments); });
    registerCommand("btndef", [this](Argments& argments) { ty_btndef(argments); });
    registerCommand("btntime", [this](Argments& argments) { ty_btntime(argments); });
    registerCommand("btntime2", [this](Argments& argments) { ty_btntime2(argments); });
    registerCommand("btn", [this](Argments& argments) { ty_btn(argments); });
    registerCommand("spbtn", [this](Argments& argments) { ty_spbtn(argments); });
    registerCommand("cellcheckspbtn",
                    [this](Argments& argments) { ty_cellcheckspbtn(argments); });
    registerCommand("exbtn", [this](Argments& argments) { ty_exbtn(argments); });
    registerCommand("exbtn_d", [this](Argments& argments) { ty_exbtn_d(argments); });
    registerCommand("btnwait", [this](Argments& argments) { ty_btnwait(argments); });
    registerCommand("btnwait2", [this](Argments& argments) { ty_btnwait2(argments); });
    registerCommand("textbtnwait", [this](Argments& argments) { ty_textbtnwait(argments); });
    registerCommand("selectbtnwait", [this](Argments& argments) { ty_selectbtnwait(argments); });
    registerCommand("getbtntimer", [this](Argments& argments) { ty_getbtntimer(argments); });
    registerCommand("gettext", [this](Argments& argments) { ty_gettext(argments); });
    registerCommand("blt", [this](Argments& argments) { ty_blt(argments); });
    registerCommand("ofscpy", [this](Argments& argments) { ty_ofscpy(argments); });
    registerCommand("selectcolor", [this](Argments& argments) { ty_selectcolor(argments); });
    registerCommand("csel", [this](Argments& argments) { ty_csel(argments); });
    registerCommand("getcselnum", [this](Argments& argments) { ty_getcselnum(argments); });
    registerCommand("cselbtn", [this](Argments& argments) { ty_cselbtn(argments); });
    registerCommand("cselgoto", [this](Argments& argments) { ty_cselgoto(argments); });
    registerCommand("select", [this](Argments& argments) { ty_select(argments); });
    registerCommand("selgosub", [this](Argments& argments) { ty_selgosub(argments); });
    registerCommand("selnum", [this](Argments& argments) { ty_selnum(argments); });
    registerCommand("br", [this](Argments& argments) { ty_br(argments); });
    registerCommand("locate", [this](Argments& argments) { ty_locate(argments); });
    registerCommand("textclear", [this](Argments& argments) { ty_textclear(argments); });
    registerCommand("puttext", [this](Argments& argments) { ty_puttext(argments); });
    registerCommand("clickstr", [this](Argments& argments) { ty_clickstr(argments); });
    registerCommand("linepage", [this](Argments& argments) { ty_linepage(argments); });
    registerCommand("defaultspeed", [this](Argments& argments) { ty_defaultspeed(argments); });
    registerCommand("textspeed", [this](Argments& argments) { ty_textspeed(argments); });
    registerCommand("skipoff", [this](Argments& argments) { ty_skipoff(argments); });
    registerCommand("quakex", [this](Argments& argments) { ty_quakex(argments); });
    registerCommand("quakey", [this](Argments& argments) { ty_quakey(argments); });
    registerCommand("quake", [this](Argments& argments) { ty_quake(argments); });
    registerCommand("setcursor", [this](Argments& argments) { ty_setcursor(argments); });
    registerCommand("abssetcursor", [this](Argments& argments) { ty_abssetcursor(argments); });
    registerCommand("textgosub", [this](Argments& argments) { ty_textgosub(argments); });
    registerCommand("ispage", [this](Argments& argments) { ty_ispage(argments); });
    registerCommand("texec", [this](Argments& argments) { ty_texec(argments); });
    registerCommand("windowback", [this](Argments& argments) { ty_windowback(argments); });
    registerCommand("lookbackflush", [this](Argments& argments) { ty_lookbackflush(argments); });
}

// -----------------------------------------------------------------------------
// 原 -(void)setController:(id)aController engine:(id)aEngine
// -----------------------------------------------------------------------------
void TYStageManager::setController(TYMainController* aController, TYScriptEngine* aEngine) {
    controller = aController;
    engine = aEngine;
}

// -----------------------------------------------------------------------------
// 原 -(id)encodeWithSaveData
//
// 移植メモ：
//   - NSCoding オブジェクト（ノベルレイヤー／スプライト／立ち絵／カーソル／
//     回想バッファ）は DictionaryCoder で辞書化して格納する（原 NSArchiver 相当）。
//   - キーと配列要素の並びは原実装と完全に同一。
// -----------------------------------------------------------------------------
Value TYStageManager::encodeWithSaveData() const {
    Dictionary aDict;

    aDict.setObjectForKey(encodeCodedLayer(novelLayer), TYNovelLayerSaveData);

    // TextWindow情報作成
    Array array{
        Value(textLeftOffset),
        Value(textTopOffset),
        Value(textColumn),
        Value(textRow),
        Value(textFontWidth_),
        Value(textFontHeight_),
        Value(textPitchx_),
        Value(textPitchy),
        Value(userTextSpeed_),
        Value(textBold),
        Value(textShadowed),
        Value(textWindowPath),
        Value(textWindowRect_.origin),
        Value(textWindowRect_.size),
    };
    aDict.setObjectForKey(Value(array), TYTextWindowSaveData);

    aDict.setObjectForKey(
        Value((textSpeed == &userTextSpeed_) ? TYUserSpeedMode : TYScriptSpeedMode),
        TYSpeedModeSaveData);

    // 処理中の情報を記録
    Array printingInfo{
        Value(textQueue),
        Value(nowStorageOffset),
        Value(nowRow),
        Value(nowColumn),
        Value(waitNewPage),
        Value(invalidNewLine),
    };
    aDict.setObjectForKey(Value(printingInfo), TYPrintingInfoSaveData);
    aDict.setObjectForKey(Value(isPage), TYIspageSaveData);

    aDict.setObjectForKey(Value(novelLayerOn), TYNovelLayerVisibleSaveData);

    {
        Array sprites;
        for (const Ptr<TYNScrSprite>& sprite : spriteArray) {
            if (sprite) sprites.addObject(encodeCodedObject(sprite));
        }
        aDict.setObjectForKey(Value(sprites), TYSpritesSaveData);
    }

    if (!bgPath.empty()) aDict.setObjectForKey(Value(bgPath), TYBGImagePathSaveData);
    if (leftCharImage) {
        aDict.setObjectForKey(encodeCodedObject(leftCharImage), TYLeftCharSaveData);
    }
    if (centerCharImage) {
        aDict.setObjectForKey(encodeCodedObject(centerCharImage), TYCenterCharSaveData);
    }
    if (rightCharImage) {
        aDict.setObjectForKey(encodeCodedObject(rightCharImage), TYRightCharSaveData);
    }
    aDict.setObjectForKey(Value(static_cast<int>(TYStandingChar::underline())), TYUnderlineSaveData);

    if (!monocroSample.isEmpty()) {
        aDict.setObjectForKey(Value(monocroSample), TYMonocroSampleSaveData);
    }

    if (nega) aDict.setObjectForKey(Value(nega), TYNegaSpecifySaveData);

    if (clickWaitCursor) {
        aDict.setObjectForKey(encodeCodedObject(clickWaitCursor), TYClickWaitCursorSaveData);
    }

    if (pageWaitCursor) {
        aDict.setObjectForKey(encodeCodedObject(pageWaitCursor), TYPageWaitCursorSaveData);
    }

    if (currentCursor && status() == TYTPClickWait) {
        if (currentCursor == clickWaitCursor) {
            aDict.setObjectForKey(Value(static_cast<int>(TYNormalClickWaitType)),
                                  TYClickWaitTypeSaveData);
        } else if (currentCursor == pageWaitCursor) {
            aDict.setObjectForKey(Value(static_cast<int>(TYPageClickWaitType)),
                                  TYClickWaitTypeSaveData);
        }
    }

    if (cselInfo.count()) {
        aDict.setObjectForKey(Value(cselInfo), TYCustomSelectInfoSaveData);
    }

    aDict.setObjectForKey(Value(eraseTextWindow), TYEraseTextWindowSavedata);

    {
        Array lookback;
        for (const Ptr<TYLookbackLayer>& layer : lookbackQueue_) {
            if (layer) lookback.addObject(encodeCodedLayer(layer));
        }
        aDict.setObjectForKey(Value(lookback), TYLookbackBufferSaveData);
    }

    return Value(aDict);
}

// -----------------------------------------------------------------------------
// 原 -(void)decodeWithSaveData:(id)aObject
//
// 移植メモ：原実装は NSDictionary を受け取る。移植後のシグネチャは Object* の
//   ため、辞書は SaveDataDictionary（ty/TYSaveDataCoding.h）で包んで渡される。
//   型が違う／nullptr の場合はログを残して戻る（クラッシュさせない）。
// -----------------------------------------------------------------------------
void TYStageManager::decodeWithSaveData(Object* object) {
    if (!object) return;

    const Dictionary aObject = SaveDataDictionary::dictionaryOf(object);
    if (aObject.count() == 0) {
        ty::log("TYStageManager: decodeWithSaveData に辞書以外のオブジェクトが渡されました",
                LogLevel::Warning);
        return;
    }

    if (const Value temp = aObject.objectForKey(TYNovelLayerSaveData); !temp.isNone()) {
        Ptr<TYNovelLayer> layer = make<TYNovelLayer>();
        layer->setManager(this);
        decodeCodedLayer(temp, layer);
        novelLayer = layer;
    }

    if (const Value arrayValue = aObject.objectForKey(TYTextWindowSaveData);
        arrayValue.isArray() && arrayValue.arrayValue().count() >= 14) {
        const Array array = arrayValue.arrayValue();
        size_t index = 0;
        const auto nextInt = [&array, &index]() {
            const int value = array.objectAtIndex(index).intValue();
            ++index;
            return value;
        };
        const auto nextValue = [&array, &index]() {
            const Value value = array.objectAtIndex(index);
            ++index;
            return value;
        };
        textLeftOffset = nextInt();
        textTopOffset = nextInt();
        textColumn = nextInt();
        textRow = nextInt();
        textFontWidth_ = nextInt();
        textFontHeight_ = nextInt();
        textPitchx_ = nextInt();
        textPitchy = nextInt();
        userTextSpeed_ = nextInt();
        textBold = nextValue().boolValue();
        textShadowed = nextValue().boolValue();
        textWindowPath = nextValue().stringValue();
        textWindowRect_.origin = nextValue().pointValue();
        textWindowRect_.size = nextValue().sizeValue();
        makeAttributeDict();
    }

    if (const Value temp = aObject.objectForKey(TYSpeedModeSaveData); !temp.isNone()) {
        if (temp.intValue() == TYScriptSpeedMode) {
            textSpeed = &scriptTextSpeed;
        } else {
            textSpeed = &userTextSpeed_;
        }
    } else {
        textSpeed = &userTextSpeed_;
    }

    if (const Value temp = aObject.objectForKey(TYIspageSaveData); !temp.isNone()) {
        isPage = temp.boolValue();
    }

    if (const Value printValue = aObject.objectForKey(TYPrintingInfoSaveData);
        printValue.isArray() && printValue.arrayValue().count() >= 6) {
        const Array array = printValue.arrayValue();
        textQueue = array.objectAtIndex(0).stringValue();
        nowStorageLength = charCount(textQueue);
        nowStorageOffset = array.objectAtIndex(1).intValue();
        nowRow = array.objectAtIndex(2).intValue();
        nowColumn = array.objectAtIndex(3).intValue();
        waitNewPage = array.objectAtIndex(4).boolValue();
        invalidNewLine = array.objectAtIndex(5).boolValue();
        waitCountOfChar = nowRow * textColumn + nowColumn;
    }

    if (const Value temp = aObject.objectForKey(TYNovelLayerVisibleSaveData); !temp.isNone()) {
        novelLayerOn = temp.boolValue();
    }

    // 画面の作り直し
    // テキストウインドウ
    { loadTextWindow(textWindowPath); }

    // いくつかのフラグを強制初期化
    forceWaitNewPage = false;
    forceClickWait = false;

    // まず背景、立ち絵を全て解放
    bgImage = nullptr;
    bgPath.clear();
    {
        const Value temp = aObject.objectForKey(TYBGImagePathSaveData);
        std::string path = temp.isNone() ? std::string() : temp.stringValue();
        if (path.empty()) {
            bgPath = "black";
            path = bgPath;
        }
        loadBGImage(path);
    }

    leftCharImage = nullptr;
    {
        const Dictionary leftCharDict =
            decodeCodedDictionary(aObject.objectForKey(TYLeftCharSaveData));
        if (leftCharDict.count()) {
            leftCharImage = TYStandingChar::createWithPosition(LD_LOCATE_LEFT, std::string());
            if (leftCharImage) {
                DictionaryCoder coder(leftCharDict);
                leftCharImage->decodeWithCoder(coder);
                leftCharImage->loadImageFromPath();
            }
        }
    }

    centerCharImage = nullptr;
    {
        const Dictionary centerCharDict =
            decodeCodedDictionary(aObject.objectForKey(TYCenterCharSaveData));
        if (centerCharDict.count()) {
            centerCharImage = TYStandingChar::createWithPosition(LD_LOCATE_CENTER, std::string());
            if (centerCharImage) {
                DictionaryCoder coder(centerCharDict);
                centerCharImage->decodeWithCoder(coder);
                centerCharImage->loadImageFromPath();
            }
        }
    }

    rightCharImage = nullptr;
    {
        const Dictionary rightCharDict =
            decodeCodedDictionary(aObject.objectForKey(TYRightCharSaveData));
        if (rightCharDict.count()) {
            rightCharImage = TYStandingChar::createWithPosition(LD_LOCATE_RIGHT, std::string());
            if (rightCharImage) {
                DictionaryCoder coder(rightCharDict);
                rightCharImage->decodeWithCoder(coder);
                rightCharImage->loadImageFromPath();
            }
        }
    }

    if (const Value temp = aObject.objectForKey(TYUnderlineSaveData); !temp.isNone()) {
        TYStandingChar::setUnderline(temp.intValue());
    } else {
        TYStandingChar::setUnderline(0);
    }

    spriteArray.clear();
    if (const Value temp = aObject.objectForKey(TYSpritesSaveData); temp.isArray()) {
        const Array array = temp.arrayValue();
        for (const Value& spriteValue : array) {
            const Dictionary spriteDict = decodeCodedDictionary(spriteValue);
            if (spriteDict.count() == 0) continue;
            Ptr<TYNScrSprite> sprite =
                make<TYNScrSprite>(0, std::string(), zeroPoint(), Value(), false);
            DictionaryCoder coder(spriteDict);
            sprite->decodeWithCoder(coder);
            sprite->loadImageFromPath();
            spriteArray.push_back(sprite);
        }
    }

    barDict.clear();

    // スプライト、および立ち絵の透過度設定に関するバグに対する対処
    {
        const Value versionValue = aObject.objectForKey(TYVersionSaveData);
        if (!versionValue.isNone() && versionValue.intValue() < TYSpriteAlphaFixSaveDataVersion) {
            if (leftCharImage) leftCharImage->convertAlphaOfFix();
            if (centerCharImage) centerCharImage->convertAlphaOfFix();
            if (rightCharImage) rightCharImage->convertAlphaOfFix();
            for (const Ptr<TYNScrSprite>& sprite : spriteArray) {
                if (sprite) sprite->convertAlphaOfFix();
            }
        }
    }

    monocroSample = Data();
    if (const Value temp = aObject.objectForKey(TYMonocroSampleSaveData); !temp.isNone()) {
        monocroSample = temp.dataValue();
    }

    nega = TYNoNegaPriority;
    if (const Value temp = aObject.objectForKey(TYNegaSpecifySaveData); !temp.isNone()) {
        nega = temp.intValue();
    }

    if (const Value temp = aObject.objectForKey(TYEraseTextWindowSavedata); !temp.isNone()) {
        eraseTextWindow = temp.intValue() ? true : false;
    }

    // オフスクリーンの再描画
    updateStage();

    // Viewにオフスクリーンを転送
    if (controller) controller->setImage(compositeLayer_);

    if (currentCursor) currentCursor->stop();
    currentCursor = nullptr;
    // カーソル処理
    {
        const Dictionary clickCursorDict =
            decodeCodedDictionary(aObject.objectForKey(TYClickWaitCursorSaveData));
        if (clickCursorDict.count()) {
            Ptr<TYWaitCursor> cursor =
                TYWaitCursor::createWithResource(DEFAULT_CLICK_WAIT_CURSOR, zeroPoint(), false);
            if (cursor) {
                DictionaryCoder coder(clickCursorDict);
                cursor->decodeWithCoder(coder);
                cursor->setDelegate(this);
                clickWaitCursor = cursor;
            }
        }
    }
    {
        const Dictionary pageCursorDict =
            decodeCodedDictionary(aObject.objectForKey(TYPageWaitCursorSaveData));
        if (pageCursorDict.count()) {
            Ptr<TYWaitCursor> cursor =
                TYWaitCursor::createWithResource(DEFAULT_PAGE_WAIT_CURSOR, zeroPoint(), false);
            if (cursor) {
                DictionaryCoder coder(pageCursorDict);
                cursor->decodeWithCoder(coder);
                cursor->setDelegate(this);
                pageWaitCursor = cursor;
            }
        }
    }
    // ここで（必要なら）カーソルの表示処理
    if (const Value temp = aObject.objectForKey(TYClickWaitTypeSaveData); !temp.isNone()) {
        if (temp.intValue() == TYNormalClickWaitType) {
            currentCursor = clickWaitCursor;
        } else if (temp.intValue() == TYPageClickWaitType) {
            currentCursor = pageWaitCursor;
        }
        if (currentCursor) {
            const Point point = drawPoint();
            //point.y += textFontHeight;
            currentCursor->drawToView(mainContentView(controller), point);
        }
    }

    if (const Value temp = aObject.objectForKey(TYCustomSelectInfoSaveData); !temp.isNone()) {
        cselInfo = temp.arrayValue();
        makeCselImage();
    } else {
        cselInfo = Array();
        cselImage.clear();
    }

    lookbackQueue_.clear();
    if (const Value temp = aObject.objectForKey(TYLookbackBufferSaveData); temp.isArray()) {
        const Array array = temp.arrayValue();
        for (const Value& layerValue : array) {
            Ptr<TYLookbackLayer> layer = make<TYLookbackLayer>(Array(), Array());
            layer->setManager(this);
            if (decodeCodedLayer(layerValue, layer)) {
                lookbackQueue_.push_back(layer);
            }
        }
    }

    ty::logf("click_cur %s , page_cur %s", clickWaitCursor ? "yes" : "nil",
             pageWaitCursor ? "yes" : "nil");
}

// -----------------------------------------------------------------------------
// 原 -(void)resetGame
// -----------------------------------------------------------------------------
void TYStageManager::resetGame() {
    novelLayer = make<TYNovelLayer>();
    novelLayer->setManager(this);

    visualLayer_ = Image::imageWithSize(TYVirtualScreenSize());

    compositeLayer_ = Image::imageWithSize(TYVirtualScreenSize());

    bgImage = Image::imageWithSize(TYVirtualScreenSize());
    bgImage->lockFocus();
    graphics::fillRect(TYVirtualScreenRect(), Color::blackColor());
    bgImage->unlockFocus();
    bgPath.clear();

    eraseTextWindow = true;

    textLeftOffset = 8;
    textTopOffset = 16;
    textColumn = 23;
    textRow = 16;
    textFontWidth_ = 26;
    textFontHeight_ = 26;
    textPitchx_ = 0;
    textPitchy = 2;
    textSpeed = &userTextSpeed_;
    scriptTextSpeed = 20;
    textBold = true;
    textShadowed = true;
    textFontColor = Color::whiteColor();
    makeAttributeDict();
    textWindowPath.clear();
    textWindowRect_ = TYVirtualScreenRect();
    loadTextWindow(DEFAULT_TEXTWINDOW);

    textQueue.clear();
    nowStorageLength = 0;
    nowStorageOffset = 0;
    nowRow = 0;
    nowColumn = 0;
    waitNewPage = false;
    invalidNewLine = false;

    novelLayerOn = false;

    forceWaitNewPage = false;
    forceClickWait = false;

    spriteArray.clear();
    spriteArray.reserve(1);

    barDict.clear();

    leftCharImage = nullptr;
    centerCharImage = nullptr;
    rightCharImage = nullptr;

    monocroSample = Data();

    lookbackQueue_.clear();

    nega = TYNoNegaPriority;

    updateStage();

    if (controller) controller->setImage(compositeLayer_);

    if (currentCursor) currentCursor->stop();
    currentCursor = nullptr;
    // カーソル初期設定
    clickWaitCursor = TYWaitCursor::createWithResource(DEFAULT_CLICK_WAIT_CURSOR, zeroPoint(), false);
    if (clickWaitCursor) clickWaitCursor->setDelegate(this);
    pageWaitCursor = TYWaitCursor::createWithResource(DEFAULT_PAGE_WAIT_CURSOR, zeroPoint(), false);
    if (pageWaitCursor) pageWaitCursor->setDelegate(this);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_effect:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_effect(Argments& argments) {
    Args args(engine, argments, "effect");
    const int count = static_cast<int>(argments.count());
    Value effectNo;
    Value effectType;
    Value time;
    std::string path;

    switch (count) {
        case 5: {
            const std::vector<std::string> components = componentsSeparatedByString(args.string(4), ";");
            path = winPathToUnix(components.empty() ? std::string() : components.back());
            [[fallthrough]];
        }
        case 4:
            time = args.value(3);
            [[fallthrough]];
        case 3:
            effectType = args.value(2);
            effectNo = args.value(1);
            break;
        default:
            break;
    }

    if (effectNo.isNone()) {
        ty::log("TYStageManager: effect の引数が不足しています", LogLevel::Warning);
        return;
    }

    effectDefDict[effectNo.intValue()] = TYEffectDefinitionValue::valueWithEffectDefinition(
        TYMakeEffectDefinition(static_cast<TYEffectType>(effectType.intValue()), time.intValue(),
                               path));
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_windoweffect:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_windoweffect(Argments& argments) {
    argments.insertObject(Value(WINDOW_EFFECT_NO), 1);
    ty_effect(argments);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_setwindow:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_setwindow(Argments& argments) {
    Args args(engine, argments, "setwindow");
    nowRow = 0;
    nowColumn = 0;

    textLeftOffset = args.intValue(1);
    textTopOffset = args.intValue(2);
    textColumn = args.intValue(3);
    textRow = args.intValue(4);
    textFontWidth_ = args.intValue(5);
    textFontHeight_ = args.intValue(6);
    textPitchx_ = args.intValue(7);
    textPitchy = args.intValue(8);
    scriptTextSpeed = args.intValue(9);
    textSpeed = &userTextSpeed_;
    textBold = args.intValue(10) ? true : false;
    textShadowed = args.intValue(11) ? true : false;
    makeAttributeDict();

    // テキストウインドウの作成
    loadTextWindow(args.string(12));
    /*
    textWindowPath = [ engine getStringOfArgment:[ argments objectAtIndex:12 ] ];
    [ textWindowPath retain ];
     */
    if (argments.count() == 17) {
        const int leftTopX = args.intValue(13);
        const int leftTopY = args.intValue(14);
        const int rightBottomX = args.intValue(15) + 1;
        const int rightBottomY = args.intValue(16) + 1;
        // 色指定
        textWindowRect_.origin.x = leftTopX;
        textWindowRect_.origin.y = VSCREEN_HEIGHT - rightBottomY;
        textWindowRect_.size.height = rightBottomY - leftTopY;
        textWindowRect_.size.width = rightBottomX - leftTopX;
    } else {
        if (textWindow) {
            textWindowRect_.size = textWindow->size();
            textWindowRect_.origin.x = args.intValue(13);
            textWindowRect_.origin.y =
                VSCREEN_HEIGHT - args.intValue(14) - textWindowRect_.size.height;
        }
    }

    flushNovelLayer();

    // 回想バッファの解放
    {
        Argments noArgments;
        ty_lookbackflush(noArgments);
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)loadTextWindow:(NSString*)path
// -----------------------------------------------------------------------------
void TYStageManager::loadTextWindow(const std::string& path) {
    textWindowPath = path;

    textWindow = nullptr;

    if (textWindowPath.empty()) {
        // 原実装は空文字列に対して substringToIndex: で例外になっていた。
        // 移植後は「ウインドウ画像なし」として扱う。
        textWindowIsColor = false;
        return;
    }

    if (hasPrefix(textWindowPath, "#")) {
        // 色指定
        textWindowColor = getTextWindowColorWithHTMLFormat(textWindowPath);
        textWindowIsColor = true;
    } else {
        textWindow = TYResourceServer::sharedServer()->getImage(path, true);
        textWindowIsColor = false;
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_erasetextwindow:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_erasetextwindow(Argments& argments) {
    Args args(engine, argments, "erasetextwindow");
    eraseTextWindow = args.intValue(1) ? true : false;
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_textoff:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_textoff(Argments& argments) {
    (void)argments;
    novelLayerOn = false;
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_texton:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_texton(Argments& argments) {
    (void)argments;
    novelLayerOn = true;
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_bg:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_bg(Argments& argments) {
    //NSColor *color=nil;
    Args args(engine, argments, "bg");
    std::string aPath;
    const ArgmentPtr arg = args.argment(1);
    const int effectNo =
        engine ? engine->getEffectNoOfArgments(argments.subarrayWithRange(
                     makeRange(2, static_cast<int>(argments.count()) - 2)))
                     .intValue()
               : 0;

    // path のタイプを調べる
    if (!arg || arg->argType() != TYAliasArgType) {
        aPath = args.string(1);
    } else if ((!equalsIgnoreCase(arg->stringObj(), "black")) &&
               (!equalsIgnoreCase(arg->stringObj(), "white"))) {
        aPath = args.string(1);
    } else {
        aPath = arg->stringObj();
    }
    loadBGImage(aPath);

    // ドキュメントにはない仕様ですが、立ち絵が全てクリアされます。
    leftCharImage = nullptr;
    centerCharImage = nullptr;
    rightCharImage = nullptr;

    changeVisualLayer(Value(effectNo));
}

// -----------------------------------------------------------------------------
// 原 -(void)loadBGImage:(NSString*)aPath
// -----------------------------------------------------------------------------
void TYStageManager::loadBGImage(const std::string& aPath) {
    Color color;
    bool hasColor = false;

    // path のタイプを調べる
    if (hasPrefix(aPath, "#")) {
        color = getColorWithHTMLFormat(aPath);
        hasColor = true;
    } else if (equalsIgnoreCase(aPath, "black")) {
        color = Color::blackColor();
        hasColor = true;
    } else if (equalsIgnoreCase(aPath, "white")) {
        color = Color::whiteColor();
        hasColor = true;
    } else {
        //aPath = [ engine getStringOfArgment:aPath ];
        bgImage = TYResourceServer::sharedServer()->getImage(aPath, false);
    }

    bgPath = aPath;

    if (hasColor) {
        bgImage = Image::imageWithSize(bgRect.size);
        bgImage->lockFocus();
        graphics::fillRect(makeRect(0.0, 0.0, static_cast<double>(VSCREEN_WIDTH),
                                    static_cast<double>(VSCREEN_HEIGHT)),
                           color);
        bgImage->unlockFocus();
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_transmode:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_transmode(Argments& argments) {
    Args args(engine, argments, "transmode");
    const std::string symbol = TYTransmodeSymbolFromString(args.rawString(1));

    TYResourceServer::sharedServer()->setDefaultTransMode(symbol);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_underline:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_underline(Argments& argments) {
    Args args(engine, argments, "underline");
    TYStandingChar::setUnderline(VSCREEN_HEIGHT - args.intValue(1) - 1);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_ld:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_ld(Argments& argments) {
    Args args(engine, argments, "ld");
    Ptr<TYStandingChar>* targetImage = nullptr;

    const std::string locate = args.lowercaseString(1);
    const std::string path = args.string(2);

    const int effectNo =
        engine ? engine->getEffectNoOfArgments(argments.subarrayWithRange(
                     makeRange(3, static_cast<int>(argments.count()) - 3)))
                     .intValue()
               : 0;

    //loadImage = [ [ TYResourceServer sharedServer ] getImage:path transMode:YES ];

    if (locate == LD_LOCATE_LEFT) {
        targetImage = &leftCharImage;
    } else if (locate == LD_LOCATE_CENTER) {
        targetImage = &centerCharImage;
    } else if (locate == LD_LOCATE_RIGHT) {
        targetImage = &rightCharImage;
    } else {
        // 例外をあげるべき
        ty::log(str("TYStageManager: ld の位置指定 '", locate, "' は不正です"), LogLevel::Warning);
        return;
    }

    *targetImage = TYStandingChar::createWithPosition(locate, path);

    changeVisualLayer(Value(effectNo));
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_cl:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_cl(Argments& argments) {
    Args args(engine, argments, "cl");
    Ptr<TYStandingChar>* targetImage = nullptr;

    const std::string locate = args.lowercaseString(1);
    const int effectNo =
        engine ? engine->getEffectNoOfArgments(argments.subarrayWithRange(
                     makeRange(2, static_cast<int>(argments.count()) - 2)))
                     .intValue()
               : 0;

    if (locate == LD_LOCATE_LEFT) {
        targetImage = &leftCharImage;
    } else if (locate == LD_LOCATE_CENTER) {
        targetImage = &centerCharImage;
    } else if (locate == LD_LOCATE_RIGHT) {
        targetImage = &rightCharImage;
    } else if (locate == CL_LOCATE_ALL) {
        leftCharImage = nullptr;
        centerCharImage = nullptr;
        targetImage = &rightCharImage;
    } else {
        // 例外をあげるべき
        ty::log(str("TYStageManager: cl の位置指定 '", locate, "' は不正です"), LogLevel::Warning);
        return;
    }

    if (*targetImage) {
        *targetImage = nullptr;
    }

    changeVisualLayer(Value(effectNo));
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_humanz:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_humanz(Argments& argments) {
    Args args(engine, argments, "humanz");
    isUseHumanz = true;
    humanz = args.intValue(1);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_lsp:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_lsp(Argments& argments) { addSprite(argments, true); }

// -----------------------------------------------------------------------------
// 原 -(void)ty_lsph:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_lsph(Argments& argments) { addSprite(argments, false); }

// -----------------------------------------------------------------------------
// 原 -(void)addSprite:(NSMutableArray *)argments visible:(BOOL)aBool;
// -----------------------------------------------------------------------------
void TYStageManager::addSprite(const Argments& argments, bool aBool) {
    Args args(engine, argments, aBool ? "lsp" : "lsph");
    Value alphaNum;

    const int idNo = args.intValue(1);
    if (argments.count() >= 6) {
        // 透過度指定あり
        alphaNum = args.value(5);
    } else {
        // 透過度指定なし
        alphaNum = Value(SPRITE_ALPHA_MAX);
    }

    Ptr<TYNScrSprite> sprite =
        make<TYNScrSprite>(idNo, args.string(2),
                           makePoint(static_cast<double>(args.intValue(3)),
                                     static_cast<double>(args.intValue(4))),
                           alphaNum, aBool);

    // 作成したスプライトを配列の適切な位置に挿入する。
    size_t index = 0;
    bool found = false;
    for (; index < spriteArray.size(); ++index) {
        if (idNo >= spriteArray[index]->spriteID()) {
            found = true;
            break;
        }
    }
    if (found && idNo == spriteArray[index]->spriteID()) {
        spriteArray.erase(spriteArray.begin() + static_cast<std::ptrdiff_t>(index));
    }

    spriteArray.insert(spriteArray.begin() + static_cast<std::ptrdiff_t>(index), sprite);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_csp:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_csp(Argments& argments) {
    Args args(engine, argments, "csp");
    const int idNo = args.intValue(1);

    if (idNo == -1) {
        spriteArray.clear();
        spriteArray.reserve(SPRITE_MAX);
    } else {
        const int index = indexOfSprite(spriteArray, idNo);
        if (index >= 0) {
            spriteArray.erase(spriteArray.begin() + static_cast<std::ptrdiff_t>(index));
        }
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_vsp:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_vsp(Argments& argments) {
    Args args(engine, argments, "vsp");
    const int idNo = args.intValue(1);
    const bool visible = args.intValue(2) ? true : false;

    const int index = indexOfSprite(spriteArray, idNo);
    if (index >= 0) {
        Ptr<TYNScrSprite> temp = spriteArray[static_cast<size_t>(index)];
        temp->setVisible(visible);
        spriteArray[static_cast<size_t>(index)] = temp;
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_msp:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_msp(Argments& argments) {
    Args args(engine, argments, "msp");

    const int idNo = args.intValue(1);

    const int index = indexOfSprite(spriteArray, idNo);
    if (index < 0) {
        // MEMO:本来、例外（エラー？）が発生するはず。
        return;
    }

    Ptr<TYNScrSprite> temp = spriteArray[static_cast<size_t>(index)];

    temp->moveX(args.value(2), args.value(3), (argments.count() > 4) ? args.value(4) : Value());

    spriteArray[static_cast<size_t>(index)] = temp;
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_amsp:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_amsp(Argments& argments) {
    Args args(engine, argments, "amsp");

    const int idNo = args.intValue(1);

    const int index = indexOfSprite(spriteArray, idNo);
    if (index < 0) {
        // MEMO:本来、例外（エラー？）が発生するはず。
        return;
    }
    Ptr<TYNScrSprite> temp = spriteArray[static_cast<size_t>(index)];

    temp->absoluteMoveX(args.value(2), args.value(3),
                        (argments.count() > 4) ? args.value(4) : Value());

    spriteArray.erase(spriteArray.begin() + static_cast<std::ptrdiff_t>(index));
    spriteArray.insert(spriteArray.begin() + static_cast<std::ptrdiff_t>(index), temp);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_cell:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_cell(Argments& argments) {
    Args args(engine, argments, "cell");
    setSprite(args.intValue(1), args.intValue(2) - 1);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_allsphide:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_allsphide(Argments& argments) {
    (void)argments;

    hideSpriteArray = Array();

    for (const Ptr<TYNScrSprite>& temp : spriteArray) {
        if (temp->visible()) {
            hideSpriteArray.addObject(Value(temp->spriteID()));
            temp->setVisible(false);
        }
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_allspresume:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_allspresume(Argments& argments) {
    (void)argments;

    for (const Value& temp : hideSpriteArray) {
        // MEMO:最適化する余地あり
        setSprite(temp.intValue(), true);
    }

    hideSpriteArray = Array();
}

// -----------------------------------------------------------------------------
// 原 -(NSRect)rectOfSprite:(int)idNo
// -----------------------------------------------------------------------------
Rect TYStageManager::rectOfSprite(int idNo) {
    const Ptr<TYNScrSprite> temp = spriteWithID(spriteArray, idNo);

    return temp ? temp->rect() : zeroRect();
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_spstr:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_spstr(Argments& argments) {
    Args args(engine, argments, "spstr");
    const CharacterSet set = CharacterSet::withCharactersInString("PCS");
    const CharacterSet digitSet = CharacterSet::decimalDigitCharacterSet();
    std::string strOp;
    std::string strId;
    std::string strCell;

    Scanner scanner(args.string(1));

    while (scanner.scanCharactersFromSet(set, &strOp)) {
        scanner.scanCharactersFromSet(digitSet, &strId);
        if (strOp == "C") {
            setSprite(ty::intValue(strId), false);
        } else if (strOp == "P") {
            if (scanner.scanString(",")) {
                scanner.scanCharactersFromSet(digitSet, &strCell);
                setSprite(ty::intValue(strId), ty::intValue(strCell));
            } else {
                setSprite(ty::intValue(strId), true);
            }
        } else if (strOp == "S") {
            std::string fileName;
            scanner.scanString(",(");
            scanner.scanUpToString(")", &fileName);

            Argments waveArgments{Value(std::string("dwave")), Value(ty::intValue(strId))};
            addArgment(waveArgments, TYConstStringArgment::argmentWithString(fileName));
            if (controller) controller->ty_dwave(waveArgments);

            scanner.scanString(")");
        }
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)setSprite:(int)idNo visible:(BOOL)aBool
// -----------------------------------------------------------------------------
void TYStageManager::setSprite(int idNo, bool aBool) {
    const Ptr<TYNScrSprite> temp = spriteWithID(spriteArray, idNo);
    if (temp) temp->setVisible(aBool);
}

// -----------------------------------------------------------------------------
// 原 -(void)setSprite:(int)idNo cell:(int)cellNo
// -----------------------------------------------------------------------------
void TYStageManager::setSprite(int idNo, int cellNo) {
    const Ptr<TYNScrSprite> temp = spriteWithID(spriteArray, idNo);
    if (temp) temp->setCell(cellNo);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_bar:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_bar(Argments& argments) {
    Args args(engine, argments, "bar");

    const int barNumber = args.intValue(1);
    const int now = args.intValue(2);
    const int x = args.intValue(3);
    int y = args.intValue(4);
    int width = args.intValue(5);
    const int height = args.intValue(6);
    const int max = args.intValue(7);
    const Color color = getColorWithHTMLFormat(args.string(8));

    y = VSCREEN_HEIGHT - height - y;
    // 原：width *= max / now;
    //   原実装は now が 0 のときゼロ除算になる。移植後はガードしてログを残す。
    if (now != 0) {
        width *= max / now;
    } else {
        ty::log("TYStageManager: bar の now が 0 のため幅の計算をスキップします",
                LogLevel::Warning);
    }

    barDict[barNumber] = make<TYBar>(makeRect(x, y, width, height), color);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_barclear:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_barclear(Argments& argments) {
    (void)argments;
    barDict.clear();
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_monocro:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_monocro(Argments& argments) {
    Args args(engine, argments, "monocro");
    unsigned char sample[4];

    const std::string arg = args.rawString(1);

    if (arg == "off") {
        monocroSample = Data();
    } else {
        int r = 0;
        int g = 0;
        int b = 0;
        getRGBWithHTMLFormat(arg, &r, &g, &b);
        sample[0] = static_cast<unsigned char>(r);
        sample[1] = static_cast<unsigned char>(g);
        sample[2] = static_cast<unsigned char>(b);
        monocroSample = Data(sample, 3);
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_nega:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_nega(Argments& argments) {
    Args args(engine, argments, "nega");
    nega = args.intValue(1);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_print:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_print(Argments& argments) {
    if (!engine) {
        changeVisualLayer(Value(0));
        return;
    }
    changeVisualLayer(engine->getEffectNoOfArgments(argments.subarrayWithRange(
        makeRange(1, static_cast<int>(argments.count()) - 1))));
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_repaint:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_repaint(Argments& argments) {
    (void)argments;
    if (!engine) return;
    Argments argments2{Value(std::string("print")), Value(1)};
    engine->eval(argments2);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_btndef:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_btndef(Argments& argments) {
    Args args(engine, argments, "btndef");

    btnTime = Value();
    // 原 [ btnStartDate release ]; btnStartDate = nil;
    btnStartDate = Date();

    if (args.argType(1) == TYAliasArgType && args.rawString(1) == "clear") {
        if (buttonManager) buttonManager->clear();
    } else {
        Ptr<Image> image = TYResourceServer::sharedServer()->getImage(args.string(1), false);

        buttonManager = make<TYExtraButtonManager>(this, image);
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_btntime:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_btntime(Argments& argments) {
    Args args(engine, argments, "btntime");
    btnTime = args.value(1);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_btntime2:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_btntime2(Argments& argments) {
    if (playingSoundFlg == true) {
        waitFinishSoundOnBtnTime2 = true;
        btnTime = Value();
    } else {
        ty_btntime(argments);
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_btn:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_btn(Argments& argments) {
    Args args(engine, argments, "btn");
    if (!buttonManager) return;
    buttonManager->addButton(args.value(1), args.value(2), args.value(3), args.value(4),
                             args.value(5), args.value(6), args.value(7));
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_spbtn:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_spbtn(Argments& argments) {
    Args args(engine, argments, "spbtn");
    if (!buttonManager) return;
    buttonManager->addSpriteButton(args.value(2), args.value(1), std::string());
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_cellcheckspbtn:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_cellcheckspbtn(Argments& argments) {
    Args args(engine, argments, "cellcheckspbtn");
    bool isCell = false;

    const int idNo = args.intValue(1);

    const Ptr<TYNScrSprite> temp = spriteWithID(spriteArray, idNo);
    if (temp) {
        const Ptr<Image> sourceImage = temp->sourceImage();
        if (auto* cellImage = dynamic_cast<TYCellImage*>(sourceImage.get())) {
            isCell = cellImage->isCellImage();
        }
    }

    if (!isCell) return;

    if (!buttonManager) return;
    buttonManager->addSpriteButton(args.value(2), args.value(1), std::string());
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_exbtn:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_exbtn(Argments& argments) {
    Args args(engine, argments, "exbtn");
    if (!buttonManager) return;
    buttonManager->addSpriteButton(args.value(2), args.value(1), args.string(3));
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_exbtn_d:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_exbtn_d(Argments& argments) {
    Args args(engine, argments, "exbtn_d");
    if (!buttonManager) return;
    buttonManager->setNoSelectAction(args.string(1));
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_btnwait:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_btnwait(Argments& argments) { startButtonWait(argments, true); }

// -----------------------------------------------------------------------------
// 原 -(void)ty_btnwait2:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_btnwait2(Argments& argments) { startButtonWait(argments, false); }

// -----------------------------------------------------------------------------
// 原 -(void)ty_textbtnwait:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_textbtnwait(Argments& argments) {
    novelLayerOn = true;
    startButtonWait(argments, true);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_selectbtnwait:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_selectbtnwait(Argments& argments) {
    novelLayerOn = true;
    startButtonWait(argments, true);
}

// -----------------------------------------------------------------------------
// 原 -(void)startButtonWait:(NSMutableArray*)argments releaseAfterSelect:(BOOL)aBool
//
// 移植メモ：原実装は第 1 引数の引数オブジェクト（数値変数参照）をそのまま
//   buttonTargetValue に保持していたが、ヘッダの都合で std::string になって
//   いるため、変数番号を文字列として保持し、-responseButton: で数値変数引数
//   として再構築する。
// -----------------------------------------------------------------------------
void TYStageManager::startButtonWait(const Argments& argments, bool aBool) {
    Args args(engine, argments, aBool ? "btnwait" : "btnwait2");
    releaseButtonAfterSelect = aBool;
    isDrawButton = true;

    buttonTargetValue.clear();
    if (const ArgmentPtr argment = argmentAt(argments, 1)) {
        if (argment->argType() == TYIntVarArgType || argment->argType() == TYStringVarArgType) {
            buttonTargetValue = argment->varID().stringValue();
        } else {
            buttonTargetValue = argmentText(argment);
        }
    } else {
        ty::log("TYStageManager: btnwait の書き込み先変数が指定されていません",
                LogLevel::Warning);
    }

    if (buttonManager) buttonManager->initialButtonImage();
    if (controller) controller->setImage(compositeLayer_);

    beforeSelectButtonID = 0;
    if (controller) controller->setStatus(TYButtonWaitStatus);
    if (engine) engine->setBreakRun(true);

    if (!btnTime.isNone()) {
        btnStartDate = Date();
        const double delay = btnTime.intValue() / 1000.0;
        performLater(this, delay, [this] { other_action(Value(-5)); });
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_getbtntimer:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_getbtntimer(Argments& argments) {
    const int time = static_cast<int>(btnStartDate.timeIntervalSinceNow());

    argments.addObject(Value(time * 1000));

    if (engine) engine->ty_mov(argments);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_gettext:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_gettext(Argments& argments) {
    argments.addObject(Value(novelLayer ? novelLayer->getText() : std::string()));
    if (engine) engine->ty_mov(argments);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_blt:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_blt(Argments& argments) {
    Args args(engine, argments, "blt");

    const Ptr<Image> aImage = buttonManager ? buttonManager->sourceImage() : nullptr;
    if (!aImage) {
        ty::log("TYStageManager: blt のボタン画像がありません", LogLevel::Warning);
        return;
    }

    int dy = args.intValue(2);
    const int dx = args.intValue(1);
    const int dw = args.intValue(3);
    const int dh = args.intValue(4);
    int by = args.intValue(6);
    const int bx = args.intValue(5);
    const int bw = args.intValue(7);
    const int bh = args.intValue(8);

    // y座標変換
    dy = VSCREEN_HEIGHT - dy - dh;
    by = static_cast<int>(aImage->size().height) - by - bh;

    if (controller) {
        controller->directDrawImage(aImage, makeRect(dx, dy, dw, dh), makeRect(bx, by, bw, bh));
    }
    if (engine) {
        engine->setBreakRun(true);
        performLater(engine, 0.0, [this] {
            if (engine) engine->runScript();
        });
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_ofscpy:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_ofscpy(Argments& argments) {
    (void)argments;

    if (!controller) return;

    const Ptr<Image> image = controller->makeImageFromMainView();

    if (!image) {
        ty::log("can't make image from MainView ", LogLevel::Warning);
        return;
    }

    controller->setImage(image);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_selectcolor:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_selectcolor(Argments& argments) {
    Args args(engine, argments, "selectcolor");

    selectColor = getColorWithHTMLFormat(args.rawString(1));

    unSelectColor = getColorWithHTMLFormat(args.rawString(2));
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_csel:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_csel(Argments& argments) {
    Args args(engine, argments, "csel");
    std::string selStr;

    cselInfo = Array(4);

    // 原実装は列挙子を 1 つ進めてから（コマンド名を捨てて）「文字列, コマンド」の
    // 組を読む。argments[0] はコマンド名なので、選択肢文字列は index 1 から。
    for (size_t index = 1; index < argments.count(); index += 2) {
        selStr = args.string(static_cast<int>(index));
        if (selStr.empty()) {
            // 空文字列ならスキップ（対になるコマンドも読み飛ばす）
            continue;
        }
        if (index + 1 >= argments.count()) {
            ty::log("TYStageManager: csel の選択肢に対応するコマンドがありません",
                    LogLevel::Warning);
            break;
        }
        cselInfo.addObject(Value(selStr));
        Array command{Value(std::string("goto")), argments.objectAtIndex(index + 1)};
        cselInfo.addObject(Value(command));
    }

    makeCselImage();

    if (engine) {
        Argments gotoArgments{Value(std::string("goto")), Value(CSEL_LABEL)};
        engine->ty_goto(gotoArgments);
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)makeCselImage
// -----------------------------------------------------------------------------
void TYStageManager::makeCselImage() {
    cselImage.clear();

    for (size_t index = 0; index + 1 < cselInfo.count(); index += 2) {
        const std::string selStr = cselInfo.objectAtIndex(index).stringValue();
        std::vector<Ptr<Image>> strImage = TYStringImage::imagesWithString(
            selStr, textAttDict_.toDictionary(), std::vector<Color>{unSelectColor, selectColor},
            textFontHeight_, textFontWidth_, textPitchx_, textShadowed);
        cselImage.push_back(make<TYCellImage>(strImage));
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_getcselnum:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_getcselnum(Argments& argments) {
    if (!engine) return;
    Argments movArgments{Value(std::string("mov")), argments.objectAtIndex(1),
                         Value(static_cast<int>(cselInfo.count() / 2))};
    engine->ty_mov(movArgments);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_cselbtn:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_cselbtn(Argments& argments) {
    Args args(engine, argments, "cselbtn");
    const int sNo = args.intValue(1);
    const Point point = makePoint(static_cast<double>(args.intValue(3)),
                                  static_cast<double>(args.intValue(4)));

    if (!buttonManager) return;
    if (sNo < 0 || static_cast<size_t>(sNo) >= cselImage.size()) {
        ty::log(str("TYStageManager: cselbtn の選択肢番号 ", sNo, " が範囲外です"),
                LogLevel::Warning);
        return;
    }

    buttonManager->addCselButton(args.value(2), Value(sNo), cselImage[static_cast<size_t>(sNo)],
                                 point);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_cselgoto:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_cselgoto(Argments& argments) {
    Args args(engine, argments, "cselgoto");
    const int sNo = args.intValue(1);

    if (sNo < 0 || static_cast<size_t>(sNo * 2 + 1) >= cselInfo.count()) {
        ty::log(str("TYStageManager: cselgoto の選択肢番号 ", sNo, " が範囲外です"),
                LogLevel::Warning);
        return;
    }

    if (engine) {
        Array action = cselInfo.objectAtIndex(static_cast<size_t>(sNo * 2 + 1)).arrayValue();
        engine->eval(action);
    }
    {
        Argments noArgments;
        ty_textclear(noArgments);
    }

    cselInfo = Array();
    cselImage.clear();
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_select:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_select(Argments& argments) {
    Args args(engine, argments, "select");
    Array respondArgments(1);
    Array selStrArray(1);

    // argments[0] はコマンド名。選択肢文字列は index 1 から 2 個ずつ。
    for (size_t index = 1; index < argments.count(); index += 2) {
        const std::string selStr = args.string(static_cast<int>(index));
        if (selStr.empty()) {
            // 空文字列ならスキップ（対になるコマンドも読み飛ばす）
            continue;
        }
        if (index + 1 >= argments.count()) {
            ty::log("TYStageManager: select の選択肢に対応するコマンドがありません",
                    LogLevel::Warning);
            break;
        }
        selStrArray.addObject(Value(selStr));
        Array command{Value(std::string("goto")), argments.objectAtIndex(index + 1)};
        respondArgments.addObject(Value(command));
    }

    startSelect(selStrArray, respondArgments);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_selgosub:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_selgosub(Argments& argments) {
    Args args(engine, argments, "selgosub");
    Array respondArgments(1);
    Array selStrArray(1);

    // argments[0] はコマンド名。選択肢文字列は index 1 から 2 個ずつ。
    for (size_t index = 1; index < argments.count(); index += 2) {
        const std::string selStr = args.string(static_cast<int>(index));
        if (selStr.empty()) {
            // 空文字列ならスキップ（対になるコマンドも読み飛ばす）
            continue;
        }
        if (index + 1 >= argments.count()) {
            ty::log("TYStageManager: selgosub の選択肢に対応するコマンドがありません",
                    LogLevel::Warning);
            break;
        }
        selStrArray.addObject(Value(selStr));
        Array command{Value(std::string("gosub")), argments.objectAtIndex(index + 1)};
        respondArgments.addObject(Value(command));
    }

    //[ engine eval:[ NSMutableArray arrayWithObjects:@"skip",@"-1",nil ] ]; // われながらこれはあんまりだと思う。
    startSelect(selStrArray, respondArgments);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_selnum:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_selnum(Argments& argments) {
    Args args(engine, argments, "selnum");
    Array respondArgments(1);
    Array selStrArray(1);

    if (argments.count() < 2) return;
    Value targetVar = argments.objectAtIndex(1);
    int value = 0;
    for (size_t index = 2; index < argments.count(); ++index) {
        const std::string selStr = args.string(static_cast<int>(index));
        if (!selStr.empty()) {
            selStrArray.addObject(Value(selStr));

            Array command{Value(std::string("mov")), targetVar, Value(value)};
            respondArgments.addObject(Value(command));
        }
        value++;
    }

    startSelect(selStrArray, respondArgments);
}

// -----------------------------------------------------------------------------
// 原 -(void)startSelect:(NSArray*)messages responds:(NSArray*)respondArray
// -----------------------------------------------------------------------------
void TYStageManager::startSelect(const Array& messages, const Array& respondArray) {
    int startRow = nowRow;

    // テキストウインドウが表示されていなければ再描画
    if (!novelLayerOn) {
        novelLayerOn = true;
        updateStage();
    }

    selectAction = respondArray;

    selectionManager = make<TYSelectionManager>(this);

    for (size_t messageIndex = 0; messageIndex < messages.count(); ++messageIndex) {
        const std::string tempStr = messages.objectAtIndex(messageIndex).stringValue();
        int row;
        int column;
        Rect selRect;

        // 非選択状態を作成
        Ptr<Image> unselImage = Image::imageWithSize(TYVirtualScreenSize());
        row = startRow;
        column = locateX;
        unselImage->lockFocus();
        {
            const int length = charCount(tempStr);
            int stringIndex = 0;
            for (; stringIndex < length; ++stringIndex, ++column) {
                if (column >= textColumn) {
                    row++;
                    column = locateX;
                }
                drawChar(charsInRange(tempStr, makeRange(stringIndex, 1)), unSelectColor, column,
                         row);
            }
        }
        unselImage->unlockFocus();

        // 選択状態を作成
        Ptr<Image> selImage = Image::imageWithSize(TYVirtualScreenSize());
        row = startRow;
        column = locateX;
        selImage->lockFocus();
        {
            const int length = charCount(tempStr);
            int stringIndex = 0;
            for (; stringIndex < length; ++stringIndex, ++column) {
                if (column >= textColumn) {
                    row++;
                    column = locateX;
                }
                drawChar(charsInRange(tempStr, makeRange(stringIndex, 1)), selectColor, column,
                         row);
            }
        }
        selImage->unlockFocus();

        // CellImageを作成
        std::vector<Ptr<Image>> imageArray{unselImage, selImage};
        Ptr<TYCellImage> cellImage = make<TYCellImage>(imageArray);

        // Rectを求める
        selRect = makeRect(
            static_cast<double>(textLeftOffset),
            static_cast<double>(VSCREEN_HEIGHT - textTopOffset -
                                (textFontHeight_ + textPitchy) * row - textFontHeight_),
            static_cast<double>((row - startRow)
                                    ? textColumn * (textFontWidth_ + textPitchx_)
                                    : column * (textFontWidth_ + textPitchx_)),
            static_cast<double>((row - startRow + 1) * (textFontHeight_ + textPitchy) -
                                textPitchy));

        // マネージャに追加
        if (selectionManager) selectionManager->addSelection(cellImage, selRect);
        startRow = row;
        startRow++;
    }

    if (selectionManager) selectionManager->initialButtonImage();
    if (controller) {
        controller->setImage(compositeLayer_);
        controller->setStatus(TYSelectStatus);
    }
    if (engine) engine->setBreakRun(true);
    setSkipStatus(TYNoSkip);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_br:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_br(Argments& argments) {
    (void)argments;
    nowRow++;
    if (novelLayer) novelLayer->pushNewLine();
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_locate:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_locate(Argments& argments) {
    Args args(engine, argments, "locate");
    locateX = args.intValue(1);
    nowColumn = locateX;
    nowRow = args.intValue(2);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_textclear:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_textclear(Argments& argments) {
    (void)argments;
    nowRow = 0;
    nowColumn = 0;
    locateX = 0;
    flushNovelLayer();

    if (engine) {
        engine->setBreakRun(true);
        performLater(engine, 0.0, [this] {
            if (engine) engine->runScript();
        });
    }

    return;
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_puttext:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_puttext(Argments& argments) {
    Args args(engine, argments, "puttext");
    textPrint(args.string(1));
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_clickstr:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_clickstr(Argments& argments) {
    Args args(engine, argments, "clickstr");

    const std::string string = args.string(1);
    clickStrSet = CharacterSet::withCharactersInString(string);
    clickStrUnderLimit = args.intValue(2);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_linepage:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_linepage(Argments& argments) {
    (void)argments;
    linepage = true;
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_defaultspeed:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_defaultspeed(Argments& argments) {
    Args args(engine, argments, "defaultspeed");

    defaultSpeed = Array{args.value(1), args.value(2), args.value(3)};

    int tag = controller ? controller->selectedSpeedTag() : selectedSpeedTag;
    // 原実装は範囲チェック無しで objectAtIndex していた。移植後はクランプする。
    if (tag < 0 || static_cast<size_t>(tag) >= defaultSpeed.count()) {
        ty::log(str("TYStageManager: defaultspeed のスピード指定 ", tag, " が範囲外です"),
                LogLevel::Warning);
        tag = 0;
    }
    userTextSpeed_ = defaultSpeed.objectAtIndex(static_cast<size_t>(tag)).intValue();
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_textspeed:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_textspeed(Argments& argments) {
    Args args(engine, argments, "textspeed");
    scriptTextSpeed = args.intValue(1);

    textSpeed = &scriptTextSpeed;
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_skipoff:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_skipoff(Argments& argments) {
    (void)argments;
    skipStatus_ = TYNoSkip;
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_quakex:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_quakex(Argments& argments) {
    Args args(engine, argments, "quakex");

    const Ptr<Image> image = controller ? controller->image() : nullptr;
    const int times = args.intValue(1);
    const int second = args.intValue(2);

    effectGenerater = make<TYQuakeEffectGenerater>(image, TYQuakeTypeHorizontal, times, second);
    if (effectGenerater) effectGenerater->setDelegate(this);

    if (engine) engine->setBreakRun(true);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_quakey:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_quakey(Argments& argments) {
    Args args(engine, argments, "quakey");

    const Ptr<Image> image = controller ? controller->image() : nullptr;
    const int times = args.intValue(1);
    const int second = args.intValue(2);

    effectGenerater = make<TYQuakeEffectGenerater>(image, TYQuakeTypeVertical, times, second);
    if (effectGenerater) effectGenerater->setDelegate(this);

    if (engine) engine->setBreakRun(true);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_quake:(NSMutableArray *)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_quake(Argments& argments) {
    Args args(engine, argments, "quake");

    const Ptr<Image> image = controller ? controller->image() : nullptr;
    const int amplitude = args.intValue(1);
    const int time = args.intValue(2);

    effectGenerater = make<TYNew_QuakeEffectGenerater>(image, amplitude, time);

    if (effectGenerater) effectGenerater->setDelegate(this);

    if (engine) engine->setBreakRun(true);
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_setcursor:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_setcursor(Argments& argments) {
    Args args(engine, argments, "setcursor");

    const int cursorNo = args.intValue(1);
    const std::string path = args.string(2);
    const int x = args.intValue(3);
    const int y = args.intValue(4);

    if (cursorNo == 0) {
        clickWaitCursor = TYWaitCursor::createWithResource(
            path, makePoint(static_cast<double>(x), static_cast<double>(y)), false);
        if (clickWaitCursor) clickWaitCursor->setDelegate(this);
    } else {
        pageWaitCursor = TYWaitCursor::createWithResource(
            path, makePoint(static_cast<double>(x), static_cast<double>(y)), false);
        if (pageWaitCursor) pageWaitCursor->setDelegate(this);
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_abssetcursor:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_abssetcursor(Argments& argments) {
    Args args(engine, argments, "abssetcursor");

    const int cursorNo = args.intValue(1);
    const std::string path = args.string(2);
    const int x = args.intValue(3);
    const int y = args.intValue(4);

    if (cursorNo == 0) {
        clickWaitCursor = TYWaitCursor::createWithResource(
            path, makePoint(static_cast<double>(x), static_cast<double>(y)), true);
        if (clickWaitCursor) clickWaitCursor->setDelegate(this);
    } else {
        pageWaitCursor = TYWaitCursor::createWithResource(
            path, makePoint(static_cast<double>(x), static_cast<double>(y)), true);
        if (pageWaitCursor) pageWaitCursor->setDelegate(this);
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_textgosub:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_textgosub(Argments& argments) {
    Args args(engine, argments, "textgosub");
    textgosubLabel = args.string(1);
    if (controller) controller->disableContextMenu();
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_ispage:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_ispage(Argments& argments) {
    if (!engine) return;

    const Value var = argments.count() > 1 ? argments.objectAtIndex(1) : Value();
    Argments movArgments{Value(std::string("mov")), var, Value(isPage ? 1 : 0)};
    engine->ty_mov(movArgments);
}

// -----------------------------------------------------------------------------
// 原の ty_texec（.m ではコメントアウトされていたが、ヘッダに宣言があるため移植）
// -----------------------------------------------------------------------------
void TYStageManager::ty_texec(Argments& argments) {
    (void)argments;
    if (isPage) flushNovelLayer();
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_windowback:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_windowback(Argments& argments) {
    (void)argments;
    isWindowback = true;
    overNovelLayer = Image::imageWithSize(TYVirtualScreenSize());
}

// -----------------------------------------------------------------------------
// 原 -(void)ty_lookbackflush:(NSMutableArray*)argments
// -----------------------------------------------------------------------------
void TYStageManager::ty_lookbackflush(Argments& argments) {
    (void)argments;
    const int page = TYEnviroment::objectForKey(Value(TYLookbackBufferPageEnviroment)).intValue();

    lookbackQueue_.clear();
    if (page > 0) lookbackQueue_.reserve(static_cast<size_t>(page));
}

// -----------------------------------------------------------------------------
// 原 -(NSArray*)lookbackQueue はヘッダでインライン定義済み。
// -----------------------------------------------------------------------------

// *** implementation of make Image ***（原 .m の #pragma mark 相当）
// -----------------------------------------------------------------------------
// 原 - (void)updateStage
// -----------------------------------------------------------------------------
void TYStageManager::updateStage() {
    size_t spriteIndex = 0;

    visualLayer_->lockFocus();

    if (bgImage) {
        bgImage->compositeToPointFromRect(
            bgRect.origin, makeRect(0.0, 0.0, bgRect.size.width, bgRect.size.height),
            CompositingOperation::SourceOver);
    }

    // 立ち絵より下のスプライトを描画
    for (; spriteIndex < spriteArray.size(); ++spriteIndex) {
        if (spriteArray[spriteIndex]->spriteID() < humanz) {
            break;
        }
        spriteArray[spriteIndex]->draw();
    }

    if (leftCharImage) {
        leftCharImage->draw();
    }
    if (centerCharImage) {
        centerCharImage->draw();
    }

    if (rightCharImage) {
        rightCharImage->draw();
    }

    // windowbackが指定されている時は、これらはtextwindowの上に描画される
    if (!isWindowback) {
        // 立ち絵より上のスプライトを描画
        if (spriteIndex < spriteArray.size()) {
            spriteArray[spriteIndex]->draw();
            for (++spriteIndex; spriteIndex < spriteArray.size(); ++spriteIndex) {
                spriteArray[spriteIndex]->draw();
            }
        }
        // バーの描画（std::map はキー昇順なので原 -objectsSortedByKeyUsingSelector: と同じ）
        for (const auto& bar : barDict) {
            if (bar.second) bar.second->draw();
        }
    }
    visualLayer_->unlockFocus();

    // モノクロ・ネガ変換
    if (!monocroSample.isEmpty() || nega) {
        const unsigned char* sample = nullptr;
        if (!monocroSample.isEmpty()) sample = monocroSample.bytes();
        convertMonocroWithSample(*visualLayer_, sample, static_cast<TYNegaPriority>(nega));
    }

    compositeLayer_->lockFocus();
    visualLayer_->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
    // テキスト表示部
    if (novelLayerOn) {
        novelLayer->recache();
        novelLayer->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
    }
    // windowbackが指定されている場合にはテキストウインドウの上にスプライトを描画。
    if (isWindowback && overNovelLayer) {
        overNovelLayer->lockFocus();
        // NSRectFillUsingOperation(TYVirtualScreenRect(),NSCompositeClear)
        eraseRect(TYVirtualScreenRect());
        for (spriteIndex = 0; spriteIndex < spriteArray.size(); ++spriteIndex) {
            spriteArray[spriteIndex]->draw();
        }
        // バーの描画
        for (const auto& bar : barDict) {
            if (bar.second) bar.second->draw();
        }
        overNovelLayer->unlockFocus();
        overNovelLayer->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
    }
    // ボタンの描画
    if (isDrawButton) {
        if (buttonManager) buttonManager->draw();
    }

    compositeLayer_->unlockFocus();
}

// -----------------------------------------------------------------------------
// 原 - (void)updateStageOnlyButton
// -----------------------------------------------------------------------------
void TYStageManager::updateStageOnlyButton() {
    compositeLayer_->lockFocus();
    visualLayer_->compositeToPoint(zeroPoint(), CompositingOperation::Copy);
    if (novelLayerOn) {
        novelLayer->recache();
        novelLayer->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
    }
    // windowbackが指定されている場合にはテキストウインドウの上にスプライトを描画。
    if (isWindowback && overNovelLayer) {
        overNovelLayer->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
    }
    if (buttonManager) buttonManager->draw();
    compositeLayer_->unlockFocus();
}

// -----------------------------------------------------------------------------
// 原 -(NSImage*)visualLayer / -(NSImage*)compositeLayer はヘッダでインライン定義済み。
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// 原 -(void)changeVisualLayer:(NSNumber*)effectNum
// -----------------------------------------------------------------------------
void TYStageManager::changeVisualLayer(Value effectNum) {
    const int effectNo = effectNum.intValue();

    // erasetextwindow設定が真のとき、テキストウインドウが表示中ならまずはそれを消す
    if (eraseTextWindow && novelLayerOn) {
        startEraseTextWindow(effectNum);
        return;
    }

    updateStage();

    // エフェクトジェネレータ作成
    const int definitionNo = (skipStatus_ & TYEffectCancelSkipMask) ? 1 : effectNo;
    effectGenerater = TYEffectGenerater::createWithBeforeImage(
        controller ? controller->image() : nullptr, compositeLayer_,
        effectDefinitionOf(effectDefDict, definitionNo).get());
    if (effectGenerater) effectGenerater->setDelegate(this);

    if (engine) engine->setBreakRun(true);

    // エフェクト終了後の指示を作成
    afterEffectObject = nullptr;

    if (controller && controller->status() == TYPrinting) {
        afterEffectTarget = this;
        afterEffectAction = [this] { printing(); };
        afterEffectObject = nullptr;
    } else {
        afterEffectTarget = engine;
        afterEffectAction = [this] {
            if (engine) engine->runScript();
        };
        afterEffectObject = nullptr;
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)flushNovelLayer
// -----------------------------------------------------------------------------
void TYStageManager::flushNovelLayer() {
    const int page = TYEnviroment::objectForKey(Value(TYLookbackBufferPageEnviroment)).intValue();

    // 回想バッファに突っこむ
    if (novelLayer && page) {
        lookbackQueue_.push_back(novelLayer->lookbackObject());
        const int cnt = static_cast<int>(lookbackQueue_.size());
        if (cnt > page) {
            lookbackQueue_.erase(lookbackQueue_.begin(),
                                 lookbackQueue_.begin() + (cnt - page));
        }
    }

    novelLayer = make<TYNovelLayer>();
    novelLayer->setManager(this);
    novelLayer->recache();

    compositeLayer_->lockFocus();
    visualLayer_->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
    novelLayer->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
    // windowbackが指定されている場合にはテキストウインドウの上にスプライトを描画。
    if (isWindowback && overNovelLayer) {
        overNovelLayer->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
    }
    compositeLayer_->unlockFocus();
    if (controller) controller->setImage(compositeLayer_);
}

// このへんは後でちゃんと整理します。
// -----------------------------------------------------------------------------
// 原 -(void)startAppearTextWindow:(NSNumber*)effectNum
// -----------------------------------------------------------------------------
void TYStageManager::startAppearTextWindow(Value effectNum) {
    (void)effectNum;

    updateStage();

    // エフェクトジェネレータ生成
    const int definitionNo = (skipStatus_ & TYEffectCancelSkipMask) ? 1 : WINDOW_EFFECT_NO;
    effectGenerater = TYEffectGenerater::createWithBeforeImage(
        controller ? controller->image() : nullptr, compositeLayer_,
        effectDefinitionOf(effectDefDict, definitionNo).get());
    if (effectGenerater) effectGenerater->setDelegate(this);

    if (engine) engine->setBreakRun(true);

    // エフェクト終了後の指示を作成
    afterEffectTarget = this;
    afterEffectAction = [this] { resumePrinting(); };
    afterEffectObject = nullptr;
}

// -----------------------------------------------------------------------------
// 原 -(void)resumePrinting
// -----------------------------------------------------------------------------
void TYStageManager::resumePrinting() {
    if (controller) controller->setStatus(TYPrinting);
    setStatus(TYTPPrinting);
    printing();
}

// -----------------------------------------------------------------------------
// 原 -(void)startEraseTextWindow:(NSNumber*)effectNum
// -----------------------------------------------------------------------------
void TYStageManager::startEraseTextWindow(Value effectNum) {
    novelLayerOn = false;

    // -updatestageは行わない。この時点では変更が反映されないから。

    // windowbackが指定されている場合は、visualLayerにテキストウインドウ上のスプライトを描画する
    // FIXME:ていうかこのルーチンコピペしすぎなのでリファクタリングしる。
    visualLayer_->lockFocus();
    if (isWindowback && overNovelLayer) {
        overNovelLayer->compositeToPoint(zeroPoint(), CompositingOperation::SourceOver);
    }
    visualLayer_->unlockFocus();

    // エフェクトジェネレータ生成
    const int definitionNo = (skipStatus_ & TYEffectCancelSkipMask) ? 1 : WINDOW_EFFECT_NO;
    effectGenerater = TYEffectGenerater::createWithBeforeImage(
        controller ? controller->image() : nullptr, visualLayer_,
        effectDefinitionOf(effectDefDict, definitionNo).get());
    if (effectGenerater) effectGenerater->setDelegate(this);

    if (engine) engine->setBreakRun(true);

    // エフェクト終了後の指示を作成
    afterEffectTarget = this;
    afterEffectAction = [this, effectNum] { changeVisualLayer(effectNum); };
    afterEffectObject = nullptr;
}

// -----------------------------------------------------------------------------
// 原 -(void)changeEffectionImage:(NSImage*)drawImage
// -----------------------------------------------------------------------------
void TYStageManager::changeEffectionImage(Image* drawImage) {
    if (controller && drawImage) controller->setImage(nonOwningImage(drawImage));
}

// -----------------------------------------------------------------------------
// 原 -(void)effectFinished
// -----------------------------------------------------------------------------
void TYStageManager::effectFinished() {
    // MEMO:effectblankで設定された秒数後に叩くように
    // afterEffect～で設定された内容を叩く
    if (!afterEffectAction) return;
    performLater(afterEffectTarget ? afterEffectTarget : static_cast<Object*>(this), 0.0,
                 afterEffectAction);
}

// -----------------------------------------------------------------------------
// 原 -(void)quakeFinished
// -----------------------------------------------------------------------------
void TYStageManager::quakeFinished() {
    effectGenerater = nullptr;
    if (engine) engine->runScript();
}

// 原 -(int)status はヘッダでインライン定義済み。

// -----------------------------------------------------------------------------
// 原 -(void)setStatus:(int)status
// -----------------------------------------------------------------------------
void TYStageManager::setStatus(int aStatus) {
    tpStatus = static_cast<TYTPStatus>(aStatus);
    if (aStatus == TYTPClickWait) {
        const int timer = controller ? controller->autoclickTimer() : 0;
        if (timer) {
            performLater(this, timer / 1000.0, [this] { select_action(); });
        }
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)textPrint:(NSString*)aString
// -----------------------------------------------------------------------------
void TYStageManager::textPrint(const std::string& aString) {
    std::string str;
    std::string symbol;

    if (controller) controller->setStatus(TYPrinting);
    setStatus(TYTPPrinting);

    if (engine) engine->setBreakRun(true);

    // 必要なら文字列中の変数展開を行う
    std::string text = aString;
    Scanner scanner(text);
    scanner.scanUpToCharactersFromSet(charcterOfReferenceVarSet(), &str);
    if (scanner.isAtEnd() == false) {
        Array array(1);
        for (;;) {
            if (!str.empty()) array.addObject(Value(str));
            // 原：symbol = [[scanner string] substringWithRange:NSMakeRange(scanLocation,1)]
            const int location = scanner.scanLocation();
            symbol.clear();
            if (location < charCount(scanner.string())) {
                symbol = charsInRange(scanner.string(), makeRange(location, 1));
            }
            scanner.setScanLocation(location + 1);
            std::string name;
            scanner.scanCharactersFromSet(varNameCharacterSet(), &name);
            // 移植メモ：原実装は @"$name" / @"%name" という文字列を
            //   getStringOfArgment: / getValueOfArgment: に渡し、エンジン側で
            //   変数解決させていた。移植後は引数クラス（TYAliasArgment）で
            //   同じ意味を表す（変数名そのものを保持する）。
            if (symbol == "$") {
                if (engine) {
                    array.addObject(Value(
                        engine->getStringOfArgment(TYAliasArgment::argmentWithString(name))));
                }
            } else if (symbol == "%") {
                const int value =
                    engine ? engine->getValueOfArgment(TYAliasArgment::argmentWithString(name))
                                 .intValue()
                           : 0;
                array.addObject(Value(std::to_string(value)));
            }

            str.clear();
            scanner.scanUpToCharactersFromSet(charcterOfReferenceVarSet(), &str);
            if (scanner.isAtEnd()) break;
        }
        if (!str.empty()) array.addObject(Value(str));

        text = array.componentsJoinedByString("");
    }

    //textQueue = [ [ NSMutableAttributedString alloc ] initWithString:aString attributes:textAttDict ];
    textQueue = text;
    nowStorageOffset = 0;
    nowStorageLength = charCount(textQueue);
    //NSLog(@"%@",[ textQueue attributesAtIndex:0 effectiveRange:nil ] );

    // すでに表示してあれば文字描画処理開始
    performLater(this, 0.0, [this] { printing(); });
}

// -----------------------------------------------------------------------------
// 原 -(void)drawTextWindow
// -----------------------------------------------------------------------------
void TYStageManager::drawTextWindow() {
    if (textWindowIsColor) {
        // 原：[ textWindow set ]; NSRectFillUsingOperation(textWindowRect,NSCompositeSourceOver);
        fillRectUsingOperation(textWindowRect_, textWindowColor, CompositingOperation::SourceOver);
    } else if (textWindow) {
        textWindow->compositeToPoint(textWindowRect_.origin, CompositingOperation::SourceOver);
    }
}

// 原 -(NSRect)textWindowRect はヘッダでインライン定義済み。

// -----------------------------------------------------------------------------
// 原 -(void)drawChar:(NSString*)charStr color:(NSColor*)color atColumn:(int)column atRow:(int)row
// -----------------------------------------------------------------------------
void TYStageManager::drawChar(const std::string& charStr, const Color& color, int column,
                              int row) {
    Ptr<TextStorage> storage;
    Point drawPoint;
    Range actRange;

    drawPoint.x = textLeftOffset + (textFontWidth_ + textPitchx_) * column;
    drawPoint.y = VSCREEN_HEIGHT - textTopOffset - (textFontHeight_ + textPitchy) * row -
                  textFontHeight_;
    // 原：textShadowed && (floor(NSAppKitVersionNumber) < MAC_OS_X_VERSION_10_3)
    if (textShadowed && (!platform::isAppKitVersionAtLeast(10.3))) {
        storage = make<TextStorage>(charStr, textShadowAttDict_);
        layoutManager->replaceTextStorage(storage);
        layoutManager->glyphRangeForCharacterRange(makeRange(0, 1), &actRange);
        layoutManager->drawGlyphsForGlyphRange(
            actRange, makePoint(drawPoint.x + SHADOW_TICKNESS, drawPoint.y - SHADOW_TICKNESS));
        storage->addAttribute(NSForegroundColorAttributeName, color);
    } else {
        storage = make<TextStorage>(charStr, textShadowAttDict_);
        storage->addAttribute(NSForegroundColorAttributeName, color);
        layoutManager->replaceTextStorage(storage);
        layoutManager->glyphRangeForCharacterRange(makeRange(0, 1), &actRange);
    }

    layoutManager->replaceTextStorage(storage);
    layoutManager->drawGlyphsForGlyphRange(actRange, drawPoint);
}

// -----------------------------------------------------------------------------
// 原 -(void)drawAttStr:(NSAttributedString*)str atColumn:(int)column atRow:(int)row
// -----------------------------------------------------------------------------
void TYStageManager::drawAttStr(const AttributedString& str, int column, int row) {
    Color color;
    Ptr<TextStorage> storage;
    Point drawPoint;
    Range actRange;

    drawPoint.x = textLeftOffset + (textFontWidth_ + textPitchx_) * column;
    drawPoint.y = VSCREEN_HEIGHT - textTopOffset - (textFontHeight_ + textPitchy) * row -
                  textFontHeight_;
    // 原：textShadowed && (floor(NSAppKitVersionNumber) < NSAppKitVersionNumber10_2)
    if (textShadowed && (!platform::isAppKitVersionAtLeast(10.3))) {
        color = str.defaultAttributes().foregroundColor;
        storage = make<TextStorage>(str);
        storage->addAttribute(NSForegroundColorAttributeName, Color::blackColor());
        layoutManager->replaceTextStorage(storage);
        layoutManager->glyphRangeForCharacterRange(makeRange(0, 1), &actRange);
        layoutManager->drawGlyphsForGlyphRange(
            actRange, makePoint(drawPoint.x + SHADOW_TICKNESS, drawPoint.y - SHADOW_TICKNESS));
        storage->addAttribute(NSForegroundColorAttributeName, color);
    } else {
        storage = make<TextStorage>(str);
        layoutManager->replaceTextStorage(storage);
        layoutManager->glyphRangeForCharacterRange(makeRange(0, 1), &actRange);
    }

    layoutManager->replaceTextStorage(storage);
    layoutManager->drawGlyphsForGlyphRange(actRange, drawPoint);
}

// -----------------------------------------------------------------------------
// 原 -(NSPoint)drawPoint
// -----------------------------------------------------------------------------
Point TYStageManager::drawPoint() const {
    Point point;

    point.x = textLeftOffset + (textFontWidth_ + textPitchx_) * nowColumn;
    point.y = VSCREEN_HEIGHT - textTopOffset - (textFontHeight_ + textPitchy) * nowRow;

    return point;
}

// 本家が逐次処理ではなく、先に解析をすませて必要なら表示、という流れっぽいので大幅にこれとtextPrint:なおす必要があるかも。
// -----------------------------------------------------------------------------
// 原 -(void)printing
// -----------------------------------------------------------------------------
void TYStageManager::printing() {
    const Date date = Date::now();
    Ptr<TextStorage> charStorage;

    // 改ページ待ちだったのなら、novelLayer,compositeLayerをフラッシュ
    if (waitNewPage) {
        waitNewPage = false;
        nowRow = 0;
        nowColumn = 0;
        locateX = 0;
        waitCountOfChar = 0;
        flushNovelLayer();
        performLater(this, 0.0, [this] { printing(); });
        return;
    }

    // 残り文字を調べ、あれば処理。なければスクリプト再生に戻る
    if (nowStorageOffset >= nowStorageLength) {
        if (forceWaitNewPage) {
            forceWaitNewPage = false;
            waitNewPage = true;
            invalidNewLine = true;
            setClickWait(true);
            return;
        } else if (forceClickWait) {
            forceClickWait = false;
            setClickWait(false);
            return;
        }
        if (linepage && !linepageWait) {
            linepageWait = true;
            waitNewPage = true;
            setClickWait(true);
            return;
        }
        linepageWait = false;

        if ((!invalidNewLine) && (nowColumn)) {
            nowRow++;
            if (novelLayer) novelLayer->pushNewLine();
            nowColumn = locateX;
        }
        if (controller) controller->setStatus(TYScriptRunningStatus);
        if (engine) {
            engine->lineEnd();  // 行の終了を通知。
            performLater(engine, 0.0, [this] {
                if (engine) engine->runScript();
            });
        }
    } else {
        Point drawPoint;
        Range actRange;
        std::string currentStr;

        currentStr = charsInRange(textQueue, makeRange(nowStorageOffset, 1));

        invalidNewLine = false;

        // 表示文中の特殊命令かどうかのチェック
        if (currentStr == "@") {
            nowStorageOffset++;
            forceClickWait = false;
            setClickWait(false);
            return;
        } else if (currentStr == "\\") {
            nowStorageOffset++;
            forceWaitNewPage = false;
            forceClickWait = false;
            waitNewPage = true;
            invalidNewLine = true;
            setClickWait(true);
            return;
        } else if (currentStr == "/") {  // 直後の改行を無視
            invalidNewLine = true;
            nowStorageOffset++;
            performLater(this, 0.0, [this] { printing(); });
            return;
        } else if (currentStr == "#") {  // 色指定
            textFontColor = getColorWithHTMLFormat(charsInRange(textQueue, makeRange(nowStorageOffset, 7)));
            makeAttributeDict();
            nowStorageOffset += 7;
            performLater(this, 0.0, [this] { printing(); });
            return;
            /* 変数ダンプ
            } else if([ currentStr isEqualToString:@"%" ]){
            } else if([ currentStr isEqualToString:@"$" ]){
            */
        } else if (currentStr == "!") {
            int value = 0;
            int length = 0;

            // !のみで終わっている文への対処
            if (charCount(textQueue) < nowStorageOffset + 2) {
                nowStorageOffset++;
                return;
            }

            currentStr = charsInRange(textQueue, makeRange(nowStorageOffset + 1, 1));
            if (currentStr == "w") {  // ウェイト(キャンセル不可)
                if (!scanIntAndLengthFromString(charsFromIndex(textQueue, nowStorageOffset + 2),
                                                &value, &length)) {
                    // 例外をあげるべき
                    ;
                }
                performLater(this, value / 1000.0, [this] { printing(); });
                nowStorageOffset += length + 2;
                return;
            } else if (currentStr == "d") {  // ディレイ(キャンセル可)
                if (!scanIntAndLengthFromString(charsFromIndex(textQueue, nowStorageOffset + 2),
                                                &value, &length)) {
                    // 例外をあげるべき
                    ;
                }
                setStatus(TYTPClickWait);
                performLater(this, value / 1000.0, [this] { select_action(); });
                nowStorageOffset += length + 2;
                return;
            } else if (currentStr == "s") {  // テキストスピード調整
                if (charsInRange(textQueue, makeRange(nowStorageOffset + 2, 1)) == "d") {
                    // メニューから選ばれていたスピードに設定
                    textSpeed = &userTextSpeed_;
                    nowStorageOffset += 3;
                } else {
                    if (!scanIntAndLengthFromString(charsFromIndex(textQueue, nowStorageOffset + 2),
                                                    &value, &length)) {
                        ;
                    }
                    scriptTextSpeed = value;
                    textSpeed = &scriptTextSpeed;
                    nowStorageOffset += length + 2;
                }
                performLater(this, 0.0, [this] { printing(); });
                return;
            }
            // 例外を上げれ。
            ;
        }

        // テキストウインドウが表示されていなかったらまずは表示する。
        if (!novelLayerOn) {
            novelLayerOn = true;
            //[ self setNextPerformSelector:@selector(printing) ];
            startAppearTextWindow(Value(WINDOW_EFFECT_NO));
            return;
        }

        // 文字送り
        if (nowColumn >= textColumn) {
            nowColumn = locateX;
            nowRow++;
            if (novelLayer) novelLayer->pushNewLine();
        } else if (nowColumn + 1 == textColumn) {
            if ((nowStorageOffset + 1 < nowStorageLength) &&
                Scanner(charsInRange(textQueue, makeRange(nowStorageOffset + 1, 1)))
                    .scanCharactersFromSet(hyphenationSet, nullptr)) {
                nowColumn = locateX;
                nowRow++;
                if (novelLayer) novelLayer->pushNewLine();
            }
        }

        // 強制クリック待ち文字（設定されていれば）のチェック
        if (currentStr == "_") {
            nowStorageOffset++;
            if (nowStorageOffset >= nowStorageLength) {
                performLater(this, 0.0, [this] { printing(); });
                return;
            }
            currentStr = charsInRange(textQueue, makeRange(nowStorageOffset, 1));
        } else {
            // 直前が強制クリック待ちを無視以外の時だけチェックされる。連続する場合は最後のみ有効とする。
            // 移植メモ：原 clickStrSet は nil 判定だったが、移植後は値型のため
            //   「空でない」ことをタイ記号集合が設定済みの条件とする。
            if ((!clickStrSet.isEmpty()) &&
                (Scanner(currentStr).scanCharactersFromSet(clickStrSet, nullptr))) {
                if (textRow - nowRow - 1 <= clickStrUnderLimit) {
                    forceWaitNewPage = true;
                } else {
                    forceClickWait = true;
                }
            } else if (forceClickWait) {
                forceClickWait = false;
                setClickWait(false);
                return;
            } else if (forceWaitNewPage) {
                forceWaitNewPage = false;
                waitNewPage = true;
                invalidNewLine = true;
                setClickWait(true);
                return;
            }
        }

        drawPoint.x = textLeftOffset + (textFontWidth_ + textPitchx_) * nowColumn;
        drawPoint.y = VSCREEN_HEIGHT - textTopOffset - (textFontHeight_ + textPitchy) * nowRow -
                      textFontHeight_;
        //[ layoutManager replaceTextStorage:textQueue ];
        compositeLayer_->lockFocus();
        // 原：textShadowed && (floor(NSAppKitVersionNumber) < NSAppKitVersionNumber10_2)
        if (textShadowed && (!platform::isAppKitVersionAtLeast(10.3))) {
            charStorage = make<TextStorage>(currentStr, textShadowAttDict_);

            layoutManager->replaceTextStorage(charStorage);

            layoutManager->drawGlyphsForGlyphRange(
                layoutManager->glyphRangeForCharacterRange(makeRange(0, 1), &actRange),
                makePoint(drawPoint.x + SHADOW_TICKNESS, drawPoint.y - SHADOW_TICKNESS));
            charStorage->addAttribute(NSForegroundColorAttributeName, textFontColor);
            layoutManager->replaceTextStorage(charStorage);
            layoutManager->drawGlyphsForGlyphRange(actRange, drawPoint);
        } else {
            charStorage =
                make<TextStorage>(charsInRange(textQueue, makeRange(nowStorageOffset, 1)),
                                  textAttDict_);
            layoutManager->replaceTextStorage(charStorage);
            layoutManager->drawGlyphsForGlyphRange(
                layoutManager->glyphRangeForCharacterRange(makeRange(0, 1), &actRange), drawPoint);
        }

        /* 表示が乱れるため、コメントアウト
        if(isWindowback) {
            NSRect aRect;
            NSGlyph glyph;
            NSRect bRect;
            glyph = [ layoutManager glyphAtIndex:0 ];
            bRect = [ textFont boundingRectForGlyph:glyph ];
            aRect = TYFontRect(&drawPoint,&bRect,textShadowed);
            [ overNovelLayer compositeToPoint:aRect.origin fromRect:aRect operation:NSCompositeSourceOver ];
        }
         */

        compositeLayer_->unlockFocus();

        if (novelLayer) novelLayer->pushAttributedString(charStorage);

        {
            const char32_t glyph = layoutManager->glyphAtIndex(0);
            Rect bRect = textFont.boundingRectForGlyph(glyph);
            if (controller) {
                controller->setImage(compositeLayer_, TYFontRect(&drawPoint, &bRect, textShadowed));
            }
        }

        nowColumn++;
        nowStorageOffset++;
        const int speed = textSpeed ? *textSpeed : userTextSpeed_;
        performLater(this,
                     ((skipStatus_ & TYNoTimeWaitSkipMask) ? 0.0 : speed / 1000.0) +
                         date.timeIntervalSinceNow(),
                     [this] { printing(); });
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)setClickWait:(BOOL)pageWait
// -----------------------------------------------------------------------------
void TYStageManager::setClickWait(bool pageWait) {
    Point point;
    int count;

    if (skipStatus_ == TYNoSkip || skipStatus_ == TYOnetimeSkipMask ||
        (skipStatus_ & TYAutoModeSkipMask)) {
        int columnbuf;

        count = nowRow * textColumn + nowColumn;
        if (count < waitCountOfChar) waitCountOfChar = 0;

        if (!textgosubLabel.empty()) {
            isPage = pageWait;
            if (engine) engine->fireOfTextgosub(textgosubLabel);
        } else {
            currentCursor = (pageWait) ? pageWaitCursor : clickWaitCursor;
            if (nowColumn >= textColumn) {
                columnbuf = nowColumn;
                nowColumn = locateX;
                nowRow++;
                point = drawPoint();
                if (currentCursor) currentCursor->drawToView(mainContentView(controller), point);
                nowColumn = columnbuf;
                nowRow--;
            } else {
                point = drawPoint();
                if (currentCursor) currentCursor->drawToView(mainContentView(controller), point);
            }
            if (skipStatus_ & TYAutoModeSkipMask) {
                if (playingSoundFlg) {
                    waitFinishSound = true;
                } else {
                    if (automodeWaitType == TYNumOfCharsAutomodeWait) {
                        performLater(this, (count - waitCountOfChar) * automodeWait / 1000.0,
                                     [this] { automode_select_action(); });
                    } else {
                        performLater(this, automodeWait / 1000.0,
                                     [this] { automode_select_action(); });
                    }
                }
            }
        }
        setStatus(TYTPClickWait);

        if (skipStatus_ == TYOnetimeSkipMask) {
            setSkipStatus(TYNoSkip);
        }

        waitCountOfChar = count;

        return;
    } else {
        performLater(this, 0.0, [this] { printing(); });
        return;
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)setSkipStatus:(int)aStatus
// -----------------------------------------------------------------------------
void TYStageManager::setSkipStatus(int aStatus) {
    skipStatus_ = aStatus;
    if (aStatus && controller && controller->status() == TYPrinting && status() == TYTPClickWait) {
        if (aStatus != TYAutoModeSkipMask) {
            select_action();
        } else {
            automode_select_action();
        }
    }
}

// 原 -(int)skipStatus はヘッダでインライン定義済み。

// -----------------------------------------------------------------------------
// 原 -(void)makeAttributeDict
// -----------------------------------------------------------------------------
void TYStageManager::makeAttributeDict() {
    // MEMO:fontSizeは暫定処理。横長、縦長にも対応する必要性あり。
    const int fontSize =
        (textFontWidth_ <= textFontHeight_) ? textFontWidth_ : textFontHeight_;
    textFont = Font::fontWithName(textFontName, fontSize * 1.0);  // NScriptの描画と感覚が違うので調整が必要?
    // Bold処理
    if (textBold && TYEnviroment::boolForKey(Value(TYEnableBoldFontEnviroment))) {
        // 原：[ [ NSFontManager sharedFontManager ] convertFont:textFont toHaveTrait:NSBoldFontMask ]
        textFont.setBold(true);
    }

    displayFontSize = textFont.boundingRectForFont().size;

    /*
    if([ [ layoutManager textContainers ] count ]){
        [ layoutManager removeTextContainerAtIndex:0 ];
        [ layoutManager addTextContainer:[ [ NSTextContainer alloc ] initWithContainerSize:NSZeroSize ] ];
    }
    */

    textAttDict_ = TextAttributes();
    textAttDict_.font = textFont;
    textShadowAttDict_ = textAttDict_;

    // APIによるドロップシャドウ(10.3以降)
    if (platform::isAppKitVersionAtLeast(10.3) && (textShadowed == true)) {
        // 原 NSShadow（offset 2,-2 / blur 1.0 / 黒）
        textAttDict_.shadowed = true;
        textAttDict_.shadowOffset = makePoint(2.0, -2.0);
        textAttDict_.shadowBlur = 1.0;
        textAttDict_.shadowColor = Color(0, 0, 0, 1);
    } else {
        textShadowAttDict_ = textAttDict_;
    }

    textAttDict_.foregroundColor = textFontColor;

    //[ textShadowAttDict setObject:[ NSColor blackColor ] forKey:NSForegroundColorAttributeName ];
}

// -----------------------------------------------------------------------------
// 原 -(NSDictionary*)textAttDict
// -----------------------------------------------------------------------------
Dictionary TYStageManager::textAttDict() const { return textAttDict_.toDictionary(); }

// 原 -(int)textFontWidth / -(int)textFontHeight / -(int)textPitchx / -(BOOL)isShadow
// はヘッダでインライン定義済み。

// -----------------------------------------------------------------------------
// 原 -(void)updateSprites:(NSNotification*)notification
// -----------------------------------------------------------------------------
void TYStageManager::updateSprites(Notification* aNotification) {
    (void)aNotification;
    // MEMO:スプライトのRectのみの更新に最適化すべき。
    updateStage();
    if (controller) controller->setImage(compositeLayer_);
}

// -----------------------------------------------------------------------------
// 原 -(void)startWaveSound:(NSNotification*)aNotification
// -----------------------------------------------------------------------------
void TYStageManager::startWaveSound(Notification* aNotification) {
    (void)aNotification;
    playingSoundFlg = true;
}

// -----------------------------------------------------------------------------
// 原 -(void)stopWaveSound:(NSNotification*)aNotification
// -----------------------------------------------------------------------------
void TYStageManager::stopWaveSound(Notification* aNotification) {
    (void)aNotification;
    playingSoundFlg = false;
    if (waitFinishSound) {
        waitFinishSound = false;
        performLater(this, 0.0, [this] { automode_select_action(); });
    } else if (waitFinishSoundOnBtnTime2 == true) {
        waitFinishSoundOnBtnTime2 = false;
        performLater(this, 0.0, [this] { other_action(Value(-5)); });
    }
}

// -----------------------------------------------------------------------------
// 原 - (void)changeFont:(id)fontManager
//
// 移植メモ：原コードは NSFontManager から選択フォントを取り出していたが、
//   移植後の platform にはフォントパネル相当が無い（docs/PORTING_GUIDE.md §7）。
//   ここでは現在のフォント名（TYEnviroment 由来）を維持したまま属性辞書を
//   作り直す。フォント名の変更はホストが TYEnviroment を更新して行う。
// -----------------------------------------------------------------------------
void TYStageManager::changeFont(Object* fontManager) {
    if (fontManager) {
        // 原：NSLog(@"font Name = %@",[ newFont fontName ]);
        ty::logf("font Name = %s", textFontName.c_str());
    }
    TYEnviroment::setObject(Value(textFontName), Value(TYFontNameEnviroment));

    makeAttributeDict();
}

// -----------------------------------------------------------------------------
// 原 - (void)changeTextSpeed:(int)index
// -----------------------------------------------------------------------------
void TYStageManager::changeTextSpeed(int index) {
    if (index < 0 || static_cast<size_t>(index) >= defaultSpeed.count()) {
        ty::log(str("TYStageManager: changeTextSpeed の index ", index, " が範囲外です"),
                LogLevel::Warning);
        return;
    }
    userTextSpeed_ = defaultSpeed.objectAtIndex(static_cast<size_t>(index)).intValue();
}

// -----------------------------------------------------------------------------
// 原 - (void)setAutoMode:(int)speed waitType:(int)type wait:(int)wait
// -----------------------------------------------------------------------------
void TYStageManager::setAutoMode(int speed, int type, int wait) {
    setSkipStatus(TYAutoModeSkipMask);
    userTextSpeed_ = speed;
    textSpeed = &userTextSpeed_;
    automodeWait = wait;
    automodeWaitType = type;
}

// 原 - (int)userTextSpeed はヘッダでインライン定義済み。

// -----------------------------------------------------------------------------
// 原 -(void)responseButton:(int)result
// -----------------------------------------------------------------------------
void TYStageManager::responseButton(int result) {
    isDrawButton = false;

    // タイマ発生のアクションを解除。
    // 移植メモ：原実装は selector:@selector(other_action:) のみを解除していたが、
    //   移植後のキャンセル単位は owner（this）のため、まとめて解除する。
    cancelPerformRequests(this);

    // 変数に結果を書き込み
    Argments argments(3);
    argments.addObject(Value());  // 原 [ NSNull null ]
    // 原実装は引数オブジェクト（変数参照）をそのまま保持していた。
    // ヘッダの都合で文字列として保持しているため、数値変数引数として再構築する。
    addArgment(argments, TYIntVarArgment::argmentWithVarID(Value(ty::intValue(buttonTargetValue))));
    argments.addObject(Value((result < 0) ? result : (buttonManager ? buttonManager->selectedButtonID() : 0)));
    if (engine) engine->ty_mov(argments);

    // 選択した結果が0より大きい場合は即座に解放する。
    if (result > 0 && releaseButtonAfterSelect) {
        buttonManager = make<TYExtraButtonManager>(this, nullptr);
    }

    // Viewに現在のオフスクリーンのコピーを保存させる
    if (controller && compositeLayer_) {
        controller->setImage(make<Image>(*compositeLayer_));
    }

    // スクリプトの処理を再開
    if (engine) engine->runScript();
}

// -----------------------------------------------------------------------------
// 原 -(void)changeSelectedButton:(unsigned int)btnIndex
// -----------------------------------------------------------------------------
void TYStageManager::changeSelectedButton(unsigned int btnIndex) {
    if (btnIndex != static_cast<unsigned int>(beforeSelectButtonID)) {
        if (buttonManager) buttonManager->changeSelection(static_cast<int>(btnIndex));
        if (controller) controller->setImage(compositeLayer_);
        beforeSelectButtonID = static_cast<int>(btnIndex);
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)responseSelection
// -----------------------------------------------------------------------------
void TYStageManager::responseSelection() {
    const int result = selectionManager ? selectionManager->selectedButtonID() : 0;
    if (!result) {
        return;
    }

    flushNovelLayer();
    nowRow = 0;
    nowColumn = 0;
    locateX = 0;

    if (engine) {
        Array action = selectAction.objectAtIndex(static_cast<size_t>(result - 1)).arrayValue();
        engine->eval(action);
    }
    selectAction = Array();
    // 移植メモ：原実装は release のみで ivar を残していたが、移植後は
    //   破棄済みオブジェクトを参照しないよう nullptr を入れる。
    selectionManager = nullptr;
    if (engine) engine->runScript();
}

// -----------------------------------------------------------------------------
// 原 -(void)changeSelection:(int)index
// -----------------------------------------------------------------------------
void TYStageManager::changeSelection(int index) {
    if (selectionManager && selectionManager->changeSelection(index)) {
        if (controller) controller->setImage(compositeLayer_);
    }
}

// -----------------------------------------------------------------------------
// 原 - (void)dealloc
// -----------------------------------------------------------------------------
TYStageManager::~TYStageManager() {
    // 原 -dealloc は effectGenerater を release するだけだった。移植後は
    // Ptr が自動で解放するため、保留中のタイマーと通知の解除を行う。
    cancelPerformRequests(this);
    NotificationCenter::defaultCenter().removeObserver(this);
    NotificationCenter::distributedCenter().removeObserver(this);
    effectGenerater = nullptr;
    if (sSharedManager == this) sSharedManager = nullptr;
}

// -----------------------------------------------------------------------------
// 原 -(void)automode_select_action
// -----------------------------------------------------------------------------
void TYStageManager::automode_select_action() {
    if (tpStatus == TYTPClickWait) {
        setStatus(TYTPPrinting);
        //[ self performSelector:@selector(printing) withObject:nil afterDelay:0 ];
        if (currentCursor) currentCursor->clear();
        currentCursor = nullptr;
        resumePrinting();
    }
}

// protocol implementations
// -----------------------------------------------------------------------------
// 原 -(void)select_action
// -----------------------------------------------------------------------------
void TYStageManager::select_action() {
    if (!controller) return;

    switch (controller->status()) {
        case TYPrinting:
            switch (tpStatus) {
                case TYTPClickWait:
                    if (skipStatus_ == TYAutoModeSkipMask) {
                        setSkipStatus(TYNoSkip);
                        return;
                    }
                    // 原：[ NSObject cancelPreviousPerformRequestsWithTarget:self
                    //        selector:@selector(automode_select_action) object:nil ]
                    cancelPerformRequests(this);
                    setStatus(TYTPPrinting);
                    //[ self performSelector:@selector(printing) withObject:nil afterDelay:0 ];
                    if (currentCursor) currentCursor->clear();
                    currentCursor = nullptr;
                    resumePrinting();
                    break;
                case TYTPPrinting:
                    if (skipStatus_ == TYNoSkip) {
                        setSkipStatus(TYOnetimeSkipMask);
                    } else {
                        if (skipStatus_ == TYKidokuSkipMask) {
                            if (engine) engine->setWatchKidoku(false);
                        }
                        setSkipStatus(TYNoSkip);
                    }
                    break;
                default:
                    ;
            }
            break;
        case TYButtonWaitStatus:
            responseButton(beforeSelectButtonID);
            return;
        case TYSelectStatus:
            responseSelection();
            break;
        default:
            ;
    }
}

// -----------------------------------------------------------------------------
// 原 -(IBAction)cancel_action:(id)sender
// -----------------------------------------------------------------------------
void TYStageManager::cancel_action(Object* sender) {
    if (!controller) {
        (void)sender;
        return;
    }

    switch (controller->status()) {
        case TYButtonWaitStatus:
            responseButton(-1);
            return;
        default:
            if (status() == TYTPClickWait) {
                controller->openRightclickMenu(sender);
            }
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)up_action
// -----------------------------------------------------------------------------
void TYStageManager::up_action() {
    if (!controller) return;

    switch (controller->status()) {
        case TYButtonWaitStatus:
            if (buttonManager) changeSelectedButton(static_cast<unsigned int>(buttonManager->decToIndex()));
            return;
        case TYSelectStatus:
            if (!selectionManager) return;
            if (selectionManager->selectedIndex() <= 1) {
                controller->enterLookback(nullptr);
            } else {
                changeSelection(selectionManager->decToIndex());
            }
            break;
        default:
            if (status() == TYTPClickWait) {
                controller->enterLookback(nullptr);
            }
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)down_action
// -----------------------------------------------------------------------------
void TYStageManager::down_action() {
    if (!controller) return;

    switch (controller->status()) {
        case TYButtonWaitStatus:
            if (buttonManager) changeSelectedButton(static_cast<unsigned int>(buttonManager->incToIndex()));
            return;
        case TYSelectStatus:
            if (selectionManager) changeSelection(selectionManager->incToIndex());
            break;
        default:
            ;
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)move_mouse:(NSPoint)point
// -----------------------------------------------------------------------------
void TYStageManager::move_mouse(Point point) {
    const unsigned char* ptr;
    int btnIndex;

    //　Viewの範囲内かいちおうチェック

    if (!controller) return;

    switch (controller->status()) {
        case TYButtonWaitStatus:
            if (pointInRect(point, TYVirtualScreenRect())) {
                const Data map = buttonManager ? buttonManager->rectMap() : Data();
                ptr = map.bytes();
                // 移植メモ：原実装は範囲チェック無しで読んでいた。移植後は
                // バッファ長を超える場合は 0（未選択）とする。
                const size_t offset = static_cast<size_t>(static_cast<int>(point.x)) +
                                      static_cast<size_t>(static_cast<int>(point.y)) *
                                          static_cast<size_t>(VSCREEN_WIDTH);
                btnIndex = (ptr && offset < map.length()) ? ptr[offset] : 0;
            } else {
                btnIndex = 0;
            }
            changeSelectedButton(static_cast<unsigned int>(btnIndex));
            break;
        case TYSelectStatus:
            if (pointInRect(point, TYVirtualScreenRect())) {
                const Data map = selectionManager ? selectionManager->rectMap() : Data();
                ptr = map.bytes();
                const size_t offset = static_cast<size_t>(static_cast<int>(point.x)) +
                                      static_cast<size_t>(static_cast<int>(point.y)) *
                                          static_cast<size_t>(VSCREEN_WIDTH);
                btnIndex = (ptr && offset < map.length()) ? ptr[offset] : 0;
            } else {
                btnIndex = 0;
            }
            changeSelection(btnIndex);
            break;
        default:
            ;
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)other_action:(id)code
// -----------------------------------------------------------------------------
void TYStageManager::other_action(Value code) {
    if (!controller) return;

    switch (controller->status()) {
        case TYButtonWaitStatus:
            responseButton(code.intValue());
            break;
        default:
            ;
    }
}

// -----------------------------------------------------------------------------
// 原 -(void)enterSystemMode
// -----------------------------------------------------------------------------
void TYStageManager::enterSystemMode() {
    if (currentCursor) currentCursor->stop();
}

// -----------------------------------------------------------------------------
// 原 -(void)exitSystemModeResumeStatus:(BOOL)aBool
// -----------------------------------------------------------------------------
void TYStageManager::exitSystemModeResumeStatus(bool aBool) {
    if (!aBool) return;
    if (!controller) return;

    switch (controller->status()) {
        case TYPrinting:
            if (currentCursor) currentCursor->resume();
            [[fallthrough]];
        case TYSelectStatus:
        default:
            controller->setImage(compositeLayer_);
            break;
    }
}

// -----------------------------------------------------------------------------
// 原 -(BOOL)isPossibleEnterSystemMode
// -----------------------------------------------------------------------------
bool TYStageManager::isPossibleEnterSystemMode() {
    switch (status()) {
        case TYTPClickWait:
            return true;
        default:
            return false;
    }
}

