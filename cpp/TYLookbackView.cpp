//
//  TYLookbackView.m
//  Tukuyomi
//
//  Created by toveta on Thu Mar 06 2003.
//  Copyright (c) 2003 toveta All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR 
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. 
 * IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE FOR ANY 
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND 
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT 
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF 
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "TYLookbackView.h"

#include <string>
#include <vector>

#include "TYCellImage.h"
#include "TYControllButton.h"
#include "TYEnviroment.h"
#include "TYKeyBind.h"
#include "TYLookbackLayer.h"
#include "TYMainController.h"
#include "TYStageManager.h"

namespace {

// 原 @implementation TYLookbackView の `static id manager;`。
// （全インスタンスで共有される。原実装と同じ振る舞いを保つ）
TYStageManager* sManager = nullptr;

// 原 -[ [ self retain ] autorelease ] 相当。
// 無頭 View は親の subviews が唯一の所有者なので、ビュー木から所有 Ptr を
// 取り出して、removeFromSuperview の間だけ寿命を保証する。
Ptr<View> owningPointerFor(View* view) {
    if (view == nullptr) {
        return Ptr<View>();
    }
    if (View* parent = view->superview()) {
        for (const Ptr<View>& subview : parent->subviews()) {
            if (subview.get() == view) {
                return subview;
            }
        }
    }
    if (Window* window = view->window()) {
        Ptr<View> content = window->contentView();
        if (content.get() == view) {
            return content;
        }
    }
    return Ptr<View>();
}

// TYCellImage の論理サイズ。原実装の [ (NSImage*)uImage size ] 相当
// （TYCellImage は currentImage へ -size を転送していた）。
Size cellImageSize(const Ptr<TYCellImage>& image) {
    if (!image) {
        return zeroSize();
    }
    if (Image* current = image->currentImagePtr()) {
        if (!isZeroSize(current->size())) {
            return current->size();
        }
        if (current->bitmap() && current->bitmap()->isValid()) {
            return current->bitmap()->size();
        }
    }
    return image->size();
}

// イベント位置にあるボタン番号（無ければ -1）。
// 原実装の「trackingNumber からボタンを引く」処理の置き換え。
int buttonIndexAtEvent(const View* view, const Rect* rects, int count, Event* event) {
    if (view == nullptr || event == nullptr) {
        return -1;
    }
    const Point local = view->convertPointFromWindow(event->locationInWindow());
    for (int i = 0; i < count; ++i) {
        if (pointInRect(local, rects[i])) {
            return i;
        }
    }
    return -1;
}

// ボタンがホバー中か（＝セルが 0 以外）。原実装の mouseEntered:/mouseExited: が
// 切り替えていたセル番号を、そのままホバー状態として読み替える。
bool isHovered(const Ptr<TYControllButton>& button) {
    if (!button) {
        return false;
    }
    const Ptr<TYCellImage> cellImage = button->cellImage();
    return cellImage && cellImage->currentCell() != 0;
}

}  // namespace

// 原 - (id)initWithFrame:(NSRect)aFrame controller:(id)aObj attributes:(NSDictionary*)aDict
//                layout:(NSMutableDictionary*)layoutDic buffer:(NSArray*)aArray
//                ubutton:(TYCellImage*)uImage dbutton:(TYCellImage*)dImage
TYLookbackView::TYLookbackView(Rect aFrame, TYMainController* aObj, const Dictionary& aDict,
                               const Dictionary& layoutDic,
                               const std::vector<Ptr<TYLookbackLayer>>& aArray,
                               Ptr<TYCellImage> uImage, Ptr<TYCellImage> dImage)
    : View(aFrame) {
    // 原：manager = [ TYStageManager sharedManager ];
    sManager = TYStageManager::sharedManager();

    controller = aObj;

    // 原：//menuWindowColor = [ [ layoutDic objectForKey:TYRMenuBGColor ] retain ];
    //     （回想画面では背景色を使わない）
    (void)layoutDic;

    // 原：attDict = [ aDict retain ]; / lookbackArray = [ aArray retain ];
    attDict = aDict;
    lookbackArray = aArray;

    // 原：drawBuffer = [ [ [ manager visualLayer ] copy ];
    //     [ drawBuffer lockFocus ]; [ manager drawTextWindow ]; [ drawBuffer unlockFocus ];
    if (sManager != nullptr && sManager->visualLayer() && sManager->visualLayer()->bitmap()) {
        drawBuffer = Image::imageWithBitmap(sManager->visualLayer()->bitmap()->copy());
    } else {
        // manager が無い（テスト等）場合は仮想画面サイズの空バッファで代替する。
        drawBuffer = Image::imageWithSize(TYVirtualScreenSize());
    }
    drawBuffer->lockFocus();
    if (sManager != nullptr) {
        sManager->drawTextWindow();
    }
    drawBuffer->unlockFocus();

    // ボタン配置
    button[0] = nullptr;
    button[1] = nullptr;
    {
        // 原：twrect = [ manager textWindowRect ];
        const Rect twrect = (sManager != nullptr) ? sManager->textWindowRect() : zeroRect();

        if (uImage) {
            btnRect[0].size = cellImageSize(uImage);
            // 原：NSMaxX(twrect) -size.width / NSMaxY(twrect) -size.height
            btnRect[0].origin.x = rectMaxX(twrect) - btnRect[0].size.width;
            btnRect[0].origin.y = rectMaxY(twrect) - btnRect[0].size.height;
            button[0] = make<TYControllButton>(btnRect[0], uImage);
            const Ptr<TYControllButton> up = button[0];
            addSubview(up);
            TYControllButton* raw = up.get();
            up->setTarget([this, raw] { execButton(raw); });
            up->setAction([this, raw] { execButton(raw); });
        }

        if (dImage) {
            btnRect[1].size = cellImageSize(dImage);
            // 原：NSMaxX(twrect) -size.width / NSMinY(twrect)
            btnRect[1].origin.x = rectMaxX(twrect) - btnRect[1].size.width;
            btnRect[1].origin.y = rectMinY(twrect);
            button[1] = make<TYControllButton>(btnRect[1], dImage);
            const Ptr<TYControllButton> down = button[1];
            addSubview(down);
            TYControllButton* raw = down.get();
            down->setTarget([this, raw] { execButton(raw); });
            down->setAction([this, raw] { execButton(raw); });
        }
    }

    // 原：[ self setPageIndex:[ lookbackArray count ] -1 ];
    setPageIndex(static_cast<int>(lookbackArray.size()) - 1);
}

// 原 -(void)setPageIndex:(int)aInt
void TYLookbackView::setPageIndex(int aInt) {
    if (lookbackArray.empty()) {
        // 原実装は範囲外アクセスで例外になる。ページが無い場合は何もしない。
        index = 0;
        return;
    }
    // 原実装は範囲チェックをしないが、範囲外アクセスで落ちないようクランプする。
    if (aInt < 0) {
        aInt = 0;
    }
    if (aInt >= static_cast<int>(lookbackArray.size())) {
        aInt = static_cast<int>(lookbackArray.size()) - 1;
    }
    index = aInt;

    Ptr<TYLookbackLayer> layer = lookbackArray[static_cast<size_t>(index)];
    if (!layer) {
        return;
    }

    // 原：[ [ lookbackArray objectAtIndex:index ] setManager:manager ];
    //     [ [ lookbackArray objectAtIndex:index ] setAttribute:attDict ];
    layer->setManager(sManager);
    layer->setAttribute(attDict);

    // ボイスのリプレイ
    // 原：if([ TYEnviroment boolForKey:TYLookbackVoiceReplayEnviroment ]){
    //         if(voiceArray = [ [ lookbackArray objectAtIndex:index ] voiceArray ]){
    //             [ controller playWaveChannel:DIRECT_WAVE_REPLAY
    //                                     path:[ [ voiceArray objectAtIndex:0 ]
    //                                              objectForKey:TYPathVoiceLookbackData ]
    //                                     loop:NO ];
    if (TYEnviroment::boolForKey(Value(TYLookbackVoiceReplayEnviroment))) {
        const Array voiceArray = layer->voiceArray();
        if (voiceArray.count() > 0 && controller != nullptr) {
            const Dictionary voice = voiceArray.objectAtIndex(0).dictValue();
            controller->playWaveChannel(DIRECT_WAVE_REPLAY,
                                        voice.objectForKey(TYPathVoiceLookbackData).stringValue(),
                                        false);
        }
    }

    // ボタンの表示、非表示
    // 原：frame.size = (index == 0) ? NSZeroSize : btnRect[0].size ;
    //     frame.size = (index == cnt -1) ? NSZeroSize : btnRect[1].size ;
    if (button[0]) {
        Rect frame = button[0]->frame();
        frame.size = (index == 0) ? zeroSize() : btnRect[0].size;
        button[0]->setFrame(frame);
    }
    if (button[1]) {
        Rect frame = button[1]->frame();
        const int last = static_cast<int>(lookbackArray.size()) - 1;
        frame.size = (index == last) ? zeroSize() : btnRect[1].size;
        button[1]->setFrame(frame);
    }
}

// 原 -(void)updatesTrackingRect
void TYLookbackView::updatesTrackingRect() {
    // 原：rectTag[0] = [ self addTrackingRect:btnRect[0] owner:self userData:nil assumeInside:NO ];
    //     rectTag[1] = [ self addTrackingRect:btnRect[1] ... ];
    // 移植後はトラッキングレクトが無いので、タグ番号を採番するだけにする
    // （ホバー判定は mouseMoved が行う。ファイル冒頭のコメント参照）。
    if (button[0]) {
        rectTag[0] = 1;
    }
    if (button[1]) {
        rectTag[1] = 2;
    }
}

// 原 -(void)removeAllTrackingRect
void TYLookbackView::removeAllTrackingRect() {
    // 原：if(rectTag[0]) [ self removeTrackingRect:rectTag[0] ];
    //     if(rectTag[1]) [ self removeTrackingRect:rectTag[1] ];
    rectTag[0] = 0;
    rectTag[1] = 0;
}

// 原 - (void)drawRect:(NSRect)rect {
//     [ drawBuffer compositeToPoint:rect.origin fromRect:rect operation:NSCompositeCopy ];
//     if(NSEqualRects(rect,TYVirtualScreenRect()))
//         [ [ lookbackArray objectAtIndex:index ] drawImage ];
void TYLookbackView::drawRect(Rect rect) {
    if (drawBuffer) {
        drawBuffer->compositeToPointFromRect(rect.origin, rect, CompositingOperation::Copy);
    }

    if (equalRects(rect, TYVirtualScreenRect())) {
        if (index >= 0 && index < static_cast<int>(lookbackArray.size())) {
            Ptr<TYLookbackLayer> layer = lookbackArray[static_cast<size_t>(index)];
            if (layer) {
                layer->drawImage();
            }
        }
    }
}

// 原 -(IBAction)execButton:(id)sender
void TYLookbackView::execButton(Object* sender) {
    if (sender != nullptr && sender == button[0].get()) {
        up_action();
    } else {
        down_action();
    }
}

// 原 -(void)mouseEntered:(NSEvent*)theEvent
void TYLookbackView::mouseEntered(Event* event) {
    // 原実装の判定は「rectTag[0] == trackingNumber なら button[0]、そうでなければ
    // button[1]」。移植後はイベント位置からボタンを引く。
    const int no = buttonIndexAtEvent(this, btnRect, 2, event);
    if (no >= 0 && button[no]) {
        button[no]->changeCell(1);
    }
}

// 原 -(void)mouseExited:(NSEvent*)theEvent
void TYLookbackView::mouseExited(Event* event) {
    // 原実装は該当ボタンのセルを 0 に戻す。移植後はイベント位置に無いボタン
    // （＝カーソルが外れたボタン）を 0 に戻す。
    const int no = buttonIndexAtEvent(this, btnRect, 2, event);
    for (int i = 0; i < 2; ++i) {
        if (i == no || !button[i]) {
            continue;
        }
        button[i]->changeCell(0);
    }
}

// 原 -(void)mouseMoved:(NSEvent*)theEvent  （原実装は空。ホバーは tracking rect 任せ）
//
// 移植メモ：トラッキングレクトが無いので、ここで出入りを合成する。
void TYLookbackView::mouseMoved(Event* event) {
    if (event == nullptr) {
        return;
    }
    const int no = buttonIndexAtEvent(this, btnRect, 2, event);
    for (int i = 0; i < 2; ++i) {
        if (!button[i]) {
            continue;
        }
        const bool hovered = isHovered(button[i]);
        if (i == no && !hovered) {
            mouseEntered(event);
        } else if (i != no && hovered) {
            mouseExited(event);
        }
    }
}

// 原 -(void)mouseDown:(NSEvent*)theEvent  （原実装は空）
void TYLookbackView::mouseDown(Event* event) {
    (void)event;
}

// 原 -(void)rightMouseDown:(NSEvent*)theEvent
void TYLookbackView::rightMouseDown(Event* event) {
    (void)event;
    cancel_action(nullptr);
}

// 原 -(void)keyDown:(NSEvent*)theEvent
//     [ self performSelector:TYSelectorForKeycode([ theEvent keyCode ]) withObject:nil ];
void TYLookbackView::keyDown(Event* event) {
    if (event == nullptr) {
        return;
    }
    switch (TYKeyBind::actionForKeyCode(event->keyCode())) {
        case TYKeyAction::SelectAction:
            // 移植メモ：原実装は select_action を動的呼び出しするが、TYLookbackView に
            //   select_action は無いため doesNotRecognizeSelector になっていた
            //   （＝確定キーで例外）。ここでは「次のページへ（最終ページなら閉じる）」
            //   として扱い、例外を再現しない。
            down_action();
            break;
        case TYKeyAction::CancelAction:
            cancel_action(nullptr);
            break;
        case TYKeyAction::UpAction:
            up_action();
            break;
        case TYKeyAction::DownAction:
            down_action();
            break;
        case TYKeyAction::None:
            break;
    }
}

// 原 -(void)cancel_action:(id)sender
void TYLookbackView::cancel_action(Object* sender) {
    (void)sender;
    endMode();
}

// 原 -(void)down_action
void TYLookbackView::down_action() {
    if (index + 1 >= static_cast<int>(lookbackArray.size())) {
        endMode();
        return;
    }

    setPageIndex(index + 1);
    setNeedsDisplay(true);
}

// 原 -(void)up_action
void TYLookbackView::up_action() {
    if (index - 1 < 0) {
        return;
    }

    setPageIndex(index - 1);
    setNeedsDisplay(true);
}

// 原 - (void)scrollWheel:(NSEvent *)theEvent
void TYLookbackView::scrollWheel(Event* event) {
    if (event == nullptr) {
        return;
    }
    if (event->deltaY() > 0.0) {
        up_action();
    } else {
        down_action();
    }
}

// 原 -(void)endMode
void TYLookbackView::endMode() {
    // 原：[ [ self retain ] autorelease ] 相当（removeFromSuperview 対策）。
    Ptr<View> keepAlive = owningPointerFor(this);

    Window* targetWindow = window();
    Ptr<View> parentView = owningPointerFor(superview());

    // 原：[ self removeAllTrackingRect ];
    removeAllTrackingRect();

    // 原：[ [ self window ] makeFirstResponder:[ self superview ] ];
    if (targetWindow != nullptr) {
        targetWindow->makeFirstResponder(parentView);
    }

    // 原：[ controller exitSystemModeResumeStatus:YES ];
    if (controller != nullptr) {
        controller->exitSystemModeResumeStatus(true);
    }

    // 原：[ [ self retain ] autorelease ]; [ self removeFromSuperview ];
    removeFromSuperview();
}

// -----------------------------------------------------------------------------
//  delegate methods
// -----------------------------------------------------------------------------
// 原 -(void)drawTextWindow { /* do nothing */ ; }
//
//  回想画面では背景を drawBuffer に焼き込んでから描くので、
//  テキストウインドウの再描画要求は無視する（原実装どおり）。
void TYLookbackView::drawTextWindow() {}

// 原 -(void)drawAttStr:(id)str atColumn:(int)col atRow:(int)row
//     [ manager drawAttStr:str atColumn:col atRow:row ];
void TYLookbackView::drawAttStr(const AttributedString& str, int col, int row) {
    if (sManager != nullptr) {
        sManager->drawAttStr(str, col, row);
    }
}
