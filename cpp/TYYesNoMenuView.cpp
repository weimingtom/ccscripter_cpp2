//
//  TYYesNoMenuView.m
//  Tukuyomi
//
//  Created by toveta on Sun Mar 02 2003.
//  Copyright (c) 2003 toveta. All rights reserved.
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

#include "TYYesNoMenuView.h"

#include <string>
#include <vector>

#include "TYCellImage.h"
#include "TYControllButton.h"
#include "TYMainController.h"
#include "TYStageManager.h"  // VSCREEN_WIDTH / VSCREEN_HEIGHT
#include "TYStringImage.h"

namespace {

// 原 NSLocalizedString(@"YES", nil) / (@"NO", nil)。
// 移植後はローカライズ表（Japanese.lproj/Localizable.strings）を持たないため、
// 日本語リソースの値をそのまま組み込みの既定値として使う。
inline constexpr char kLocalizedYes[] = "は い";
inline constexpr char kLocalizedNo[] = "いいえ";

// レイアウト辞書の読み出し（TYRootMenuView.cpp と同じ規則）。
// 色は Value が保持できないため HTML 形式の文字列で持つ。
Color colorFromLayout(const Dictionary& layoutDict, const std::string& key) {
    const Value value = layoutDict.objectForKey(key);
    if (!value.isString()) {
        return Color::clearColor();  // 原の nil 相当（塗らない）
    }
    return Color::colorWithHTMLFormat(value.stringRef());
}

struct MenuLayout {
    int fontWidth = 0;
    int fontHeight = 0;
    int pitchX = 0;
    int pitchY = 0;
    bool shadow = false;
    Color menuColor = Color::clearColor();
    Color selectColor = Color::clearColor();
    std::vector<Color> buttonColors;  // [0]=非選択色, [1]=選択色
};

MenuLayout readMenuLayout(const Dictionary& layoutDict) {
    MenuLayout layout;

    Size size = layoutDict.objectForKey(TYRMenuFontSize).sizeValue();
    layout.fontWidth = static_cast<int>(size.width);
    layout.fontHeight = static_cast<int>(size.height);

    size = layoutDict.objectForKey(TYRMenuFontPitchSize).sizeValue();
    layout.pitchX = static_cast<int>(size.width);
    layout.pitchY = static_cast<int>(size.height);

    layout.shadow = layoutDict.objectForKey(TYRMenuShadowed).boolValue();
    layout.menuColor = colorFromLayout(layoutDict, TYRMenuBGColor);
    layout.selectColor = colorFromLayout(layoutDict, TYRMenuSelectColor);

    layout.buttonColors.push_back(colorFromLayout(layoutDict, TYRMenuNoSelectColor));
    layout.buttonColors.push_back(layout.selectColor);
    return layout;
}

// 1 行分の文字画像（原 TYStringImage + TYCellImage）と、
// 矩形計算に必要な「画像サイズ」と「origin」をまとめたもの。
struct MenuCell {
    Ptr<TYCellImage> cellImage;
    Size size{0.0, 0.0};
    Point origin{0.0, 0.0};
};

MenuCell makeMenuCell(const std::string& text, const Dictionary& attributes,
                      const MenuLayout& layout, const std::vector<Color>& colors) {
    MenuCell cell;

    std::vector<Ptr<Image>> images = TYStringImage::imagesWithString(
        text, attributes, colors, layout.fontHeight, layout.fontWidth, layout.pitchX, layout.shadow);
    if (images.empty()) {
        // 0 セルの TYCellImage は 0 サイズになり当たり判定が消えるため 1x1 で代替。
        images.push_back(Image::imageWithSize(1, 1));
    }

    // 原：size = [ (NSImage*)image size ];（TYCellImage は currentImage へ転送）
    cell.size = images.front()->size();

    // 原：origin = [ (TYStringImage*)image origin ];
    if (auto* stringImage = dynamic_cast<TYStringImage*>(images.front().get())) {
        cell.origin = stringImage->origin();
    }

    // 原：[(NSArray*)image makeObjectsPerformSelector:@selector(setOriginByValue:)
    //          withObject:[NSValue valueWithPoint:NSZeroPoint]];
    for (const Ptr<Image>& image : images) {
        if (auto* stringImage = dynamic_cast<TYStringImage*>(image.get())) {
            stringImage->setOriginByValue(Value(zeroPoint()));
        }
    }

    cell.cellImage = make<TYCellImage>(images);
    return cell;
}

}  // namespace

// 原 -(id)initWithFrame:(NSRect)aFrame
TYYesNoMenuView::TYYesNoMenuView() = default;

// 原 -(id)initWithFrame:(NSRect)aFrame controller:(id)aObj attributes:(NSDictionary*)aDict
//                titleAndAction:(NSArray*)aArray layout:(NSMutableDictionary*)layoutDict
TYYesNoMenuView::TYYesNoMenuView(Rect aFrame, TYMainController* aObj, const Dictionary& aDict,
                                 const Array& aArray, const Dictionary& layoutDic)
    : TYMenuModeView(aFrame) {
    Array buttonArray;
    Array actionArray;

    // メニューレイアウトの読み込み
    const MenuLayout layout = readMenuLayout(layoutDic);

    // 原：cnt = 2;（タイトル行 + 選択行 2 行分の高さ計算）
    const int cnt = 2;

    // 1行目の位置取得。
    int y = VSCREEN_HEIGHT -
            (VSCREEN_HEIGHT + (-layout.fontHeight - layout.pitchY) * (cnt - 1)) / 2;

    int tag = 0;
    for (size_t index = 0; index < aArray.count(); ++index) {
        const Value temp = aArray.objectAtIndex(index);

        std::string aStr;
        switch (tag) {
            case 0:
                // 原：aStr = [aArray objectAtIndex:0];（タイトル）
                aStr = aArray.firstObject().stringValue();
                break;
            case 1:
                aStr = kLocalizedYes;
                break;
            case 2:
                aStr = kLocalizedNo;
                break;
            default:
                aStr.clear();
                break;
        }

        // 原：タイトル行だけ選択色 1 色、それ以外は buttonColors 2 色。
        std::vector<Color> colors;
        if (tag == 0) {
            colors.push_back(layout.selectColor);
        } else {
            colors = layout.buttonColors;
        }

        // イメージ生成
        const MenuCell cell = makeMenuCell(aStr, aDict, layout, colors);

        // button生成
        Rect frame;
        if (tag == 0) {
            // 原：frame = NSMakeRect((VSCREEN_WIDTH -size.width) / 2, y, size.width, size.height);
            frame = makeRect((static_cast<double>(VSCREEN_WIDTH) - cell.size.width) / 2.0,
                             static_cast<double>(y), cell.size.width, cell.size.height);
        } else {
            // 原：x = VSCREEN_WIDTH /2 + size.width *((tag == 1) ? -1.3 : 0.3);
            //     （int x への代入なので端数は切り捨て）
            const int x = VSCREEN_WIDTH / 2 +
                          static_cast<int>(cell.size.width * ((tag == 1) ? -1.3 : 0.3));
            frame = makeRect(static_cast<double>(x), static_cast<double>(y), cell.size.width,
                             cell.size.height);
        }
        frame.origin.x += cell.origin.x;
        frame.origin.y += cell.origin.y;

        Ptr<TYControllButton> button = nullptr;
        if (tag == 0) {
            // 原：cellImage:(tag == 0) ? [(NSArray*)image objectAtIndex:0] : image
            //     タイトル行は 1 セルだけの TYCellImage に包んで渡す
            //     （TYControllButton は TYCellImage を受け取るため）。
            std::vector<Ptr<Image>> singleCell;
            Image* current = cell.cellImage ? cell.cellImage->currentImagePtr() : nullptr;
            if (current != nullptr) {
                singleCell.push_back(Ptr<Image>(cell.cellImage, current));
            } else {
                singleCell.push_back(Image::imageWithSize(1, 1));
            }
            button = make<TYControllButton>(frame, make<TYCellImage>(singleCell));
        } else {
            button = make<TYControllButton>(frame, cell.cellImage);
        }

        TYControllButton* raw = button.get();
        addSubview(button);

        if (tag != 0) {
            // 原：[button setTarget:self]; setAction:@selector(execButton:);
            //     setTag:tag -1; buttonArray/actionArray へ登録
            button->setTarget([this, raw] { execButton(raw); });
            button->setAction([this, raw] { execButton(raw); });
            button->setTag(tag - 1);
            buttonArray.addObject(Value::fromObject(raw));
            actionArray.addObject(temp);
        }

        // 原：if(tag == 0) y -= fontHeight +pitchY;
        if (tag == 0) {
            y -= layout.fontHeight + layout.pitchY;
        }

        ++tag;
    }

    // 初期化完了
    setController(aObj, buttonArray, actionArray, layout.menuColor);
}

/*
原実装では -mouseEntered: の上書きがコメントアウトされていた（基底の実装を使う）。
-(void)mouseEntered:(NSEvent*)theEvent
{
    [ super mouseEntered:theEvent ];
}
*/

