// =============================================================================
//  src/TYNovelLayer.cpp
//  移植元：source/TYNovelLayer.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  文字とテキストウインドウのレイヤー。
//
//  移植メモ（設計）：
//    原実装は NSObject で、bufferImage（NSImage）へ -forwardInvocation: により
//    全メッセージを転送していた（TYStageManager は novelLayer を NSImage として
//    compositeToPoint: している）。C++ には動的転送が無いため Image の派生クラス
//    とし、bufferImage は「自分のビットマップ」がその役割を果たす。
//    したがって recache() は自分自身を lockFocus して drawImage するだけでよい。
//
//  移植メモ（通知）：
//    原実装は -initNovelLayer で TYVoicePlayNotification を購読し、-dealloc で
//    removeObserver: していた。移植ヘッダでは ~TYNovelLayer() が = default に
//    なっており購読解除の機会が無い。生の this を購読者として登録すると、
//    TYStageManager::flushNovelLayer()（改頁のたびにレイヤーを作り直す）で
//    解放済み領域を指してしまう。そこで購読はプロセスで 1 回だけ行い、通知は
//    「直近に setManager: された本編レイヤー」へ静的ポインタ経由で配送する。
//    （回想用の TYLookbackLayer は記録対象にしない）
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//  1. Redistributions of source code must retain the above copyright notice.
//  2. Redistributions in binary form must reproduce the above copyright notice.
//  THIS SOFTWARE IS PROVIDED ``AS IS'' WITHOUT ANY WARRANTY.
// =============================================================================
#include "TYNovelLayer.h"

#include <string>
#include <vector>

#include "TYLookbackLayer.h"
#include "TYMainController.h"  // TYVoicePlayNotification
#include "TYStageManager.h"    // TYVirtualScreenSize / drawTextWindow / drawAttStr

namespace ty {

// 原 NSString* const TYPathVoiceLookbackData / TYPointVoiceLookbackData
const std::string TYPathVoiceLookbackData = "TYPathVoiceLookbackData";
const std::string TYPointVoiceLookbackData = "TYPointVoiceLookbackData";

namespace {

// 音声再生通知の配送先（原実装の「購読しているレイヤー自身」の置き換え）。
// TYStageManager はレイヤーを生成した直後に必ず setManager: するので、
// ここには常に「生きている本編レイヤー」が入る。
TYNovelLayer* sVoiceRecordingLayer = nullptr;
// 通知購読を 1 回だけ行うためのフラグ。
bool sVoiceObserverInstalled = false;

}  // namespace

// 原 - (id)initNovelLayer
TYNovelLayer::TYNovelLayer() : Image(TYVirtualScreenSize()) {
    tempString = make<AttributedString>(std::string());
    needRefresh = true;

    // 原：[ [ NSNotificationCenter defaultCenter ] addObserver:self
    //          selector:@selector(playVoice:) name:TYVoicePlayNotification object:nil ];
    //
    // 上記ヘッダ冒頭のコメントのとおり、購読は 1 回だけ行い、配送先は
    // 静的ポインタで解決する（購読解除の機会が無いため）。
    if (!sVoiceObserverInstalled) {
        sVoiceObserverInstalled = true;
        NotificationCenter::defaultCenter().addObserver(
            this, TYVoicePlayNotification, [](Notification* aNotification) {
                // ---- 原 -(void)playVoice:(NSNotification*)aNotification ----
                TYNovelLayer* layer = sVoiceRecordingLayer;
                if (layer == nullptr || !layer->tempString) {
                    return;
                }

                // 原：[ aNotification object ] は音声のパス（NSString）。
                // 移植後の Notification::object() は Object* なので、
                //   1) userInfo に文字列が入っていればそれを使う
                //   2) そうでなければ object の description() を使う
                // という順で取り出す。TYMainController 側は
                //   postNotificationName(TYVoicePlayNotification, nullptr, Value(path))
                // の形で投稿する約束にする（Object* に std::string を載せられないため）。
                std::string path;
                if (aNotification != nullptr) {
                    const Value info = aNotification->userInfo();
                    if (info.isString()) {
                        path = info.stringRef();
                    } else if (aNotification->object() != nullptr) {
                        path = aNotification->object()->description();
                    }
                }

                // 原：NSValue valueWithPoint:NSMakePoint([tempString length],[textArray count])
                const Point point = makePoint(
                    static_cast<double>(charCount(layer->tempString->string())),
                    static_cast<double>(layer->textArray.size()));

                Dictionary voice;
                voice.setObjectForKey(Value(path), TYPathVoiceLookbackData);
                voice.setObjectForKey(Value(point), TYPointVoiceLookbackData);
                layer->voiceArray_.addObject(Value(voice));
            });
    }
}

// 原 -(void)setManager:(id)manager
void TYNovelLayer::setManager(Object* manager) {
    delegate = manager;

    // 原実装は delegate の設定のみ。移植後は上記の通知配送のため
    // 「本編のレイヤー」を記録する（回想用レイヤーは記録しない）。
    if (dynamic_cast<TYLookbackLayer*>(this) == nullptr) {
        sVoiceRecordingLayer = this;
    }
}

// 原 -(void)recache
//
// 原実装：bufferImage を lockFocus して drawImage する。
// 移植後：自分のビットマップが bufferImage の役割を果たすので、自分自身を
//         lockFocus して drawImage する。
void TYNovelLayer::recache() {
    if (!needRefresh) {
        return;
    }
    needRefresh = false;

    // 原：//NSRectFillUsingOperation(TYVirtualScreenRect(),NSCompositeClear);
    //     （クリアは元コードでもコメントアウトされていた）
    lockFocus();
    drawImage();
    unlockFocus();
}

// 原 -(void)pushAttributedString:(NSAttributedString*)str
void TYNovelLayer::pushAttributedString(Ptr<AttributedString> str) {
    if (!str) {
        return;
    }
    needRefresh = true;

    // 原：[ tempString appendAttributedString:str ];
    //
    // 移植メモ：移植後の AttributedString は 1 組の属性しか持てない（NSAttributedString
    // のようなラン単位の属性を持たない）。文字列を連結し、tempString が空のときは
    // 追加する文字列の属性を引き継ぐことで、原実装と同じ見た目になるようにする。
    if (tempString->string().empty()) {
        tempString->setAttributes(str->defaultAttributes());
    }
    tempString->setString(tempString->string() + str->string());
}

// 原 -(void)pushNewLine
void TYNovelLayer::pushNewLine() {
    needRefresh = true;

    textArray.push_back(tempString);
    // 原：tempString = [ [ NSMutableAttributedString alloc ] initWithString:@"" ];
    // 属性は直後の pushAttributedString: が引き継ぐ（上記コメント参照）。
    tempString = make<AttributedString>(std::string());
    nowColumn = 0;
}

// 原 -(TYLookbackLayer*)lookbackObject
Ptr<TYLookbackLayer> TYNovelLayer::lookbackObject() {
    // 原：[[[TYLookbackLayer alloc] initWithStrings:[self stringArray]
    //                                        voices:[self voiceArray]] autorelease]
    return make<TYLookbackLayer>(stringArray(), voiceArray_);
}

// 原 -(NSArray*)stringArray
Array TYNovelLayer::stringArray() const {
    Array array;

    for (const Ptr<AttributedString>& temp : textArray) {
        if (temp) {
            array.addObject(Value(temp->string()));
        }
    }
    if (tempString && charCount(tempString->string()) > 0) {
        array.addObject(Value(tempString->string()));
    }

    return array;
}

// 原 -(NSString*)getText
std::string TYNovelLayer::getText() const {
    // 原：return [ [ self stringArray ] componentsJoinedByString:@"" ];
    return stringArray().componentsJoinedByString("");
}

// 原 -(void)drawImage
//
//  delegate（実体は TYStageManager）へ 1 文字ずつ描画を依頼する。
void TYNovelLayer::drawImage() {
    // 原：delegate は id（実体は TYStageManager）。
    // 型が違う delegate が入っていても落ちないよう dynamic_cast で確認する。
    TYStageManager* manager = dynamic_cast<TYStageManager*>(delegate);

    // 移植メモ：原 TYLookbackLayer は -drawImage を上書きしており、
    //   ・テキストウインドウの再描画（delegate drawTextWindow）を行わない
    //   ・nowRow / nowColumn を更新しない（＝毎回すべて描き直す）
    // という違いがある。移植ヘッダには上書き宣言が無い（基底の drawImage は
    // non-virtual）ため、ここで動的型を見て同じ経路に振り分ける。
    const bool lookbackLayer = (dynamic_cast<TYLookbackLayer*>(this) != nullptr);

    if (!isDrawTextWindow) {
        if (!lookbackLayer && manager != nullptr) {
            manager->drawTextWindow();
        }
        isDrawTextWindow = true;
    }

    int column = 0;
    int row = 0;

    for (const Ptr<AttributedString>& temp : textArray) {
        if (!temp) {
            column = 0;
            ++row;
            continue;
        }
        if (nowRow <= row && manager != nullptr) {
            const int length = temp->length();
            for (int location = 0; location < length; ++location, ++column) {
                // 原：[ temp attributedSubstringFromRange:range ]
                const AttributedString piece(charsInRange(temp->string(), makeRange(location, 1)),
                                             temp->attributesAtIndex(location));
                manager->drawAttStr(piece, column, row);
            }
        }
        column = 0;
        ++row;
    }

    if (lookbackLayer) {
        // 原 TYLookbackLayer::drawImage はここで終わり（nowRow/nowColumn を更新しない）。
        return;
    }

    if (!tempString) {
        nowRow = row;
        nowColumn = column;
        return;
    }

    const int length = tempString->length();
    column = nowColumn;
    for (int location = nowColumn; location < length; ++location, ++column) {
        if (manager == nullptr) {
            break;
        }
        const AttributedString piece(charsInRange(tempString->string(), makeRange(location, 1)),
                                     tempString->attributesAtIndex(location));
        manager->drawAttStr(piece, column, row);
    }

    nowRow = row;
    nowColumn = column;
}

// -----------------------------------------------------------------------------
//  implementation of NSCoding
// -----------------------------------------------------------------------------
// 原 - (void)encodeWithCoder:(NSCoder *)aCoder
//
// 移植メモ：AttributedString は Value に直接格納できないため、
//   「文字列＋属性辞書」の Dictionary に変換して保存する（位置ベースは同じ）。
void TYNovelLayer::encodeWithCoder(Coder& coder) const {
    Array encodedText;
    for (const Ptr<AttributedString>& temp : textArray) {
        Dictionary entry;
        if (temp) {
            entry.setObjectForKey(Value(temp->string()), "string");
            entry.setObjectForKey(Value(temp->defaultAttributes().toDictionary()), "attributes");
        } else {
            entry.setObjectForKey(Value(std::string()), "string");
            entry.setObjectForKey(Value(Dictionary()), "attributes");
        }
        encodedText.addObject(Value(entry));
    }

    Dictionary encodedTemp;
    if (tempString) {
        encodedTemp.setObjectForKey(Value(tempString->string()), "string");
        encodedTemp.setObjectForKey(Value(tempString->defaultAttributes().toDictionary()), "attributes");
    }

    coder.encodeObject(Value(encodedText));
    coder.encodeObject(Value(encodedTemp));
    coder.encodeObject(Value(voiceArray_));
}

// 原 - (id)initWithCoder:(NSCoder *)aDecoder
bool TYNovelLayer::decodeWithCoder(Coder& coder) {
    const Array encodedText = coder.decodeObject().arrayValue();
    textArray.clear();
    for (const Value& value : encodedText) {
        const Dictionary entry = value.dictValue();
        const TextAttributes attributes =
            TextAttributes::fromDictionary(entry.objectForKey("attributes").dictValue());
        textArray.push_back(
            make<AttributedString>(entry.objectForKey("string").stringValue(), attributes));
    }

    const Dictionary encodedTemp = coder.decodeObject().dictValue();
    const TextAttributes tempAttributes =
        TextAttributes::fromDictionary(encodedTemp.objectForKey("attributes").dictValue());
    tempString = make<AttributedString>(encodedTemp.objectForKey("string").stringValue(),
                                        tempAttributes);

    voiceArray_ = coder.decodeObject().arrayValue();

    // 原：bufferImage = [ [ NSImage alloc ] initWithSize:TYVirtualScreenSize() ];
    //     移植後は自分のビットマップが bufferImage なので、大きさを合わせて作り直す。
    addRepresentation(Bitmap::create(static_cast<int>(TYVirtualScreenSize().width),
                                     static_cast<int>(TYVirtualScreenSize().height), true));

    needRefresh = true;

    return true;
}

}  // namespace ty
