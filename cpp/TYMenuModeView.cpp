// =============================================================================
//  src/TYMenuModeView.cpp
//  移植元：source/TYMenuModeView.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  右クリックメニュー／セーブロードメニュー／Yes-No メニューの基底ビュー。
//
//  移植メモ（トラッキングレクトのエミュレーション）：
//    原実装は -addTrackingRect:owner:userData:assumeInside: でボタン矩形を
//    登録し、AppKit が送出する -mouseEntered: / -mouseExited: の
//    -trackingNumber からボタンを引いていた（btnDict はタグ→ボタンの表）。
//    移植後の View にはトラッキングレクト API が無いため、
//      ／ updatesTrackingRect() は「タグ番号 → ボタン」の表（btnDict）を作るだけ
//      ／ ホバー判定は mouseMoved() でイベント位置を hitTest して行い、
//        変化があったときに mouseEntered:/mouseExited: 相当の処理を呼ぶ
//    という形で同じ観測結果（選択中のボタンだけセル 1）を作る。
//    btnDict のキーは原実装と同じ「追跡番号の文字列」（"1"〜"n"）。
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//  1. Redistributions of source code must retain the above copyright notice.
//  2. Redistributions in binary form must reproduce the above copyright notice.
//  THIS SOFTWARE IS PROVIDED ``AS IS'' WITHOUT ANY WARRANTY.
// =============================================================================
#include "TYMenuModeView.h"

#include <string>

#include "TYControllButton.h"
#include "TYKeyBind.h"
#include "TYMainController.h"

namespace ty {

namespace {

// 原 -[ [ self retain ] autorelease ] 相当（TYEraseModeView.cpp と同じ理由）。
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

// イベント位置にあるボタン（btnArray の要素）を返す。無ければ nullptr。
// 原実装の「trackingNumber → btnDict」引き当ての置き換え。
TYControllButton* buttonAtEvent(View* view, const Array& buttons, Event* event) {
    if (view == nullptr || event == nullptr) {
        return nullptr;
    }
    // Event の位置はウインドウ座標なので、自分のローカル座標へ直す。
    const Point local = view->convertPointFromWindow(event->locationInWindow());
    if (!pointInRect(local, view->bounds())) {
        return nullptr;
    }
    View* hit = view->hitTest(local);
    if (hit == nullptr || hit == view) {
        return nullptr;
    }
    TYControllButton* button = dynamic_cast<TYControllButton*>(hit);
    if (button == nullptr) {
        return nullptr;
    }
    // 表に載っているボタン（＝メニュー項目）だけをホバー対象にする。
    for (const Value& value : buttons) {
        if (value.objectValue() == button) {
            return button;
        }
    }
    return nullptr;
}

// Value から TYControllButton* を取り出す補助（btnArray の要素は非所有ポインタ）。
TYControllButton* buttonFromValue(const Value& value) {
    return dynamic_cast<TYControllButton*>(value.objectValue());
}

}  // namespace

// 原 -(id)initWithFrame:(NSRect)aFrame
TYMenuModeView::TYMenuModeView() = default;

TYMenuModeView::TYMenuModeView(Rect aFrame) : View(aFrame) {}

// 原 -(void) setController:(id)aObj buttonArray:(id)bArray actionArray:(id)aArray
//                   bgColor:(NSColor*)aColor
void TYMenuModeView::setController(TYMainController* aObj, const Array& bArray,
                                   const Array& aArray, Color aColor) {
    controller = aObj;

    selectedButton = nullptr;

    btnArray = bArray;
    actArray = aArray;

    menuWindowColor = aColor;
}

// 原 -(IBAction)execButton:(id)sender
void TYMenuModeView::execButton(Object* sender) {
    (void)sender;
    select_action();
}

// 原 - (void)drawRect:(NSRect)rect
//     [menuWindowColor set];
//     NSRectFillUsingOperation(rect, NSCompositeSourceOver);
void TYMenuModeView::drawRect(Rect rect) {
    Image* target = graphics::currentTarget();
    if (target == nullptr || !target->bitmap()) {
        return;
    }
    // 原は NSCompositeSourceOver で塗る（半透明のメニュー背景を許す）。
    // graphics::fillRect() は Copy 固定なので、ここでは Bitmap へ直接合成する。
    //
    // 移植メモ：原実装の menuWindowColor が nil（レイアウト辞書に色が無い）場合、
    // [nil set] は何もしないので塗りつぶされない。移植後は nil を
    // alpha == 0 の透明色で表し、同じく塗りつぶしを行わない。
    if (menuWindowColor.isClear()) {
        return;
    }
    target->bitmap()->fillRect(rect, menuWindowColor, CompositingOperation::SourceOver);
}

// 原 -(void)updatesTrackingRect
void TYMenuModeView::updatesTrackingRect() {
    // 原：if(btnDict) [self removeAllTrackingRect];
    if (!btnDict.empty()) {
        removeAllTrackingRect();
    }

    // 原：btnDict = [[NSMutableDictionary dictionary] retain];
    btnDict = Dictionary();

    // 原：addTrackingRect: が返すタグをキーにしてボタンを登録する。
    // 移植後はタグを 1 から順に振り、同じ形の表を作る。
    int tag = 1;
    for (const Value& value : btnArray) {
        TYControllButton* button = buttonFromValue(value);
        if (button == nullptr) {
            continue;
        }
        btnDict.setObjectForKey(Value::fromObject(button), std::to_string(tag));
        ++tag;
    }
}

// 原 -(void)removeAllTrackingRect
void TYMenuModeView::removeAllTrackingRect() {
    // 原：if(!btnDict) return;
    // 移植後は Dictionary が常に有効なので「登録が 1 件も無い」を空で判定する。
    // ボタンが 0 個のときは selectedButton も立ち得ないため、観測結果は同じ。
    if (btnDict.empty()) {
        return;
    }

    if (selectedButton != nullptr) {
        selectedButton->changeCell(0);
        selectedButton->setNeedsDisplay(true);
    }

    selectedButton = nullptr;

    // 原：キー（追跡番号）を列挙して removeTrackingRect: する。
    // 移植後はトラッキングレクトが無いので、表を捨てるだけでよい。
    btnDict = Dictionary();
}

// 原 -(void)setButtonArray:(NSArray*)aArray
void TYMenuModeView::setButtonArray(const Array& aArray) {
    btnArray = aArray;
}

// 原 -(void)setActionArray:(NSArray*)aArray
void TYMenuModeView::setActionArray(const Array& aArray) {
    actArray = aArray;
}

// 原 - (BOOL)acceptsFirstResponder
bool TYMenuModeView::acceptsFirstResponder() const {
    return true;
}

// 原 -(void)mouseEntered:(NSEvent*)theEvent
//
// 移植メモ：原実装は -trackingNumber でボタンを引いていた。Event に追跡番号は
// 無いので、イベント位置の hitTest でボタンを特定する（mouseMoved から呼ばれる）。
void TYMenuModeView::mouseEntered(Event* theEvent) {
    TYControllButton* button = buttonAtEvent(this, btnArray, theEvent);
    if (button == nullptr) {
        return;
    }

    button->changeCell(1);
    button->setNeedsDisplay(true);

    if (selectedButton != nullptr && button != selectedButton) {
        selectedButton->changeCell(0);
    }

    selectedButton = button;
}

// 原 -(void)mouseExited:(NSEvent*)theEvent
void TYMenuModeView::mouseExited(Event* theEvent) {
    // 原実装は追跡番号のボタンのセルを 0 に戻す。移植後はイベント位置に
    // 無いボタン（＝カーソルが外れたボタン）を 0 に戻す。
    TYControllButton* underCursor = buttonAtEvent(this, btnArray, theEvent);
    for (const Value& value : btnArray) {
        TYControllButton* button = buttonFromValue(value);
        if (button == nullptr || button == underCursor) {
            continue;
        }
        if (button == selectedButton) {
            button->changeCell(0);
            button->setNeedsDisplay(true);
            selectedButton = nullptr;
        }
    }
}

// 原 -(void)mouseMoved:(NSEvent*)theEvent  （原実装は空。ホバーは tracking rect 任せ）
//
// 移植メモ：トラッキングレクトが無いので、ここでホバー状態の遷移を合成する。
void TYMenuModeView::mouseMoved(Event* theEvent) {
    if (theEvent == nullptr) {
        return;
    }
    TYControllButton* underCursor = buttonAtEvent(this, btnArray, theEvent);
    if (underCursor == selectedButton) {
        return;  // 状態に変化なし
    }
    if (selectedButton != nullptr) {
        // カーソルが外れたボタン（原 -mouseExited: 相当）
        mouseExited(theEvent);
    }
    if (underCursor != nullptr) {
        // カーソルが入ったボタン（原 -mouseEntered: 相当）
        mouseEntered(theEvent);
    }
}

// 原 -(void)mouseDown:(NSEvent*)theEvent  （原実装は空）
void TYMenuModeView::mouseDown(Event* theEvent) {
    (void)theEvent;
}

// 原 -(void)keyDown:(NSEvent*)theEvent
//     [self performSelector:TYSelectorForKeycode([theEvent keyCode]) withObject:nil];
void TYMenuModeView::keyDown(Event* theEvent) {
    if (theEvent == nullptr) {
        return;
    }
    // 原 TYSelectorForKeycode は文字列セレクタを返していた。移植後は
    // TYKeyAction の列挙を switch で分派する（PORTING_GUIDE §6.6）。
    switch (TYKeyBind::actionForKeyCode(theEvent->keyCode())) {
        case TYKeyAction::SelectAction:
            select_action();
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

// 原 - (void)scrollWheel:(NSEvent *)theEvent
void TYMenuModeView::scrollWheel(Event* theEvent) {
    if (theEvent == nullptr) {
        return;
    }
    if (theEvent->deltaY() > 0.0) {
        up_action();
    } else {
        down_action();
    }
}

// 原 -(void)down_action
void TYMenuModeView::down_action() {
    if (btnArray.empty()) {
        // 原実装は objectAtIndex:0 で例外になる。空メニューでは何もしない。
        return;
    }

    const size_t index =
        (selectedButton == nullptr) ? Array::npos : btnArray.indexOfObject(Value::fromObject(selectedButton));

    TYControllButton* button = nullptr;
    if (index == btnArray.count() - 1 || index == Array::npos) {
        button = buttonFromValue(btnArray.objectAtIndex(0));
    } else {
        button = buttonFromValue(btnArray.objectAtIndex(index + 1));
    }
    if (button == nullptr) {
        return;
    }

    if (selectedButton != button) {
        if (selectedButton != nullptr) {
            selectedButton->changeCell(0);
            selectedButton->setNeedsDisplay(true);
        }
        button->changeCell(1);
        button->setNeedsDisplay(true);
        selectedButton = button;
    }
}

// 原 -(void)rightMouseDown:(NSEvent*)theEvent
void TYMenuModeView::rightMouseDown(Event* theEvent) {
    (void)theEvent;
    cancel_action(nullptr);
}

// 原 -(void)select_action
void TYMenuModeView::select_action() {
    if (selectedButton == nullptr) {
        return;
    }

    const size_t index = btnArray.indexOfObject(Value::fromObject(selectedButton));
    if (index == Array::npos || index >= actArray.count()) {
        // 原実装は actArray の範囲外で例外になる。項目が対になっていない
        // 場合はメニューを閉じるだけにする。
        endMode();
        return;
    }

    // endMode() は removeFromSuperview まで行うため、この時点で自分が破棄され得る。
    // 原実装は [self retain]/autorelease でこれを回避していたので、
    // 必要な値（controller と アクション名）を先に取り出しておく。
    TYMainController* target = controller;
    const Value action = actArray.objectAtIndex(index);

    endMode();

    if (target != nullptr) {
        // 原：[controller ty_systemcall:
        //          [NSMutableArray arrayWithObjects:@"systemcall", action, nil]];
        Argments argments;
        argments.addObject(Value(std::string("systemcall")));
        argments.addObject(action);
        target->ty_systemcall(argments);
    }
}

// 原 -(void)cancel_action:(id)sender
void TYMenuModeView::cancel_action(Object* sender) {
    (void)sender;
    /*
    原実装では下記 2 行がコメントアウトされていた（endMode のみ）。
    [ controller exitSystemModeResumeStatus:YES ];
    [ self removeFromSuperview ];
    */
    endMode();
}

// 原 -(void)up_action
void TYMenuModeView::up_action() {
    if (btnArray.empty()) {
        return;  // 原実装は lastObject が nil になり、以降の比較が失敗する
    }

    const size_t index =
        (selectedButton == nullptr) ? Array::npos : btnArray.indexOfObject(Value::fromObject(selectedButton));

    TYControllButton* button = nullptr;
    if (index == 0 || index == Array::npos) {
        button = buttonFromValue(btnArray.lastObject());
    } else {
        button = buttonFromValue(btnArray.objectAtIndex(index - 1));
    }
    if (button == nullptr) {
        return;
    }

    if (selectedButton != button) {
        if (selectedButton != nullptr) {
            selectedButton->changeCell(0);
            selectedButton->setNeedsDisplay(true);
        }
        button->changeCell(1);
        button->setNeedsDisplay(true);
        selectedButton = button;
    }
}

// 原 -(void)endMode
void TYMenuModeView::endMode() {
    // 原：[ [ self retain ] autorelease ] 相当（removeFromSuperview 対策）。
    Ptr<View> keepAlive = owningPointerFor(this);

    Window* targetWindow = window();
    Ptr<View> parentView = owningPointerFor(superview());

    // 原：[ [ self window ] makeFirstResponder:[ self superview ] ];
    if (targetWindow != nullptr) {
        targetWindow->makeFirstResponder(parentView);
    }

    // 原：[ self removeAllTrackingRect ];
    removeAllTrackingRect();

    // 原：[ controller exitSystemModeResumeStatus:YES ];
    if (controller != nullptr) {
        controller->exitSystemModeResumeStatus(true);
    }

    // 原：[ [ self retain ] autorelease ]; [ self removeFromSuperview ];
    //     keepAlive が関数を抜けるまで自分を生かしておく。
    removeFromSuperview();
}

}  // namespace ty
