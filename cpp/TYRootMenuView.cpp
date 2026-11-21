// =============================================================================
//  src/TYRootMenuView.cpp
//  移植元：source/TYRootMenuView.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  右クリックメニュー（ty_rmenu で登録された「表示文字列, アクション名」の
//  並びを縦にボタンとして並べる）。nib は使わず、レイアウト辞書
//  （TYMainController の rightMenuLayout）からフォント寸法・色を取り出して
//  コードでメニュー模型を組み立てる。
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//  1. Redistributions of source code must retain the above copyright notice.
//  2. Redistributions in binary form must reproduce the above copyright notice.
//  THIS SOFTWARE IS PROVIDED ``AS IS'' WITHOUT ANY WARRANTY.
// =============================================================================
#include "TYRootMenuView.h"

#include <string>
#include <vector>

#include "TYCellImage.h"
#include "TYControllButton.h"
#include "TYMainController.h"
#include "TYStageManager.h"  // VSCREEN_WIDTH / VSCREEN_HEIGHT
#include "TYStringImage.h"

namespace ty {

namespace {

// -----------------------------------------------------------------------------
// レイアウト辞書（TYRMenu*）の読み出し。
// 原実装は NSDictionary に NSValue(NSSize) と NSColor を直接入れていたが、
// 移植後の Value は Color を保持できないため、色は HTML 形式の文字列
// （"#rrggbb"）で持つ（TextLayout の属性辞書と同じ約束）。
// -----------------------------------------------------------------------------
Color colorFromLayout(const Dictionary& layoutDict, const std::string& key) {
    const Value value = layoutDict.objectForKey(key);
    if (!value.isString()) {
        // 原実装の nil（＝辞書に無い）に対応。透明色＝「塗らない」。
        return Color::clearColor();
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
    std::vector<Color> buttonColors;  // [0]=非選択色, [1]=選択色（原 buttonColors）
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

    // 原：buttonColors = [NSArray arrayWithObjects: NoSelectColor, SelectColor, nil];
    layout.buttonColors.push_back(colorFromLayout(layoutDict, TYRMenuNoSelectColor));
    layout.buttonColors.push_back(layout.selectColor);
    return layout;
}

struct MenuRow {
    Ptr<TYCellImage> cellImage;
    Rect frame;
};

// 1 行分のセル画像とボタン矩形を作る（原 initWithFrame: のループ本体）。
MenuRow makeMenuRow(const std::string& text, const Dictionary& attributes, const MenuLayout& layout,
                    const std::vector<Color>& colors, int y) {
    MenuRow row;

    std::vector<Ptr<Image>> images = TYStringImage::imagesWithString(
        text, attributes, colors, layout.fontHeight, layout.fontWidth, layout.pitchX, layout.shadow);
    if (images.empty()) {
        // 色配列が空だと原実装は 0 セルの TYCellImage を作る。0 サイズの
        // ビューになって描画も当たり判定も効かなくなるため、1x1 で代替する。
        images.push_back(Image::imageWithSize(1, 1));
    }

    // 原：size = [ (NSImage*)image size ];（TYCellImage は currentImage へ転送）
    const Size imageSize = images.front()->size();

    // 原：origin = [ (TYStringImage*)image origin ];（同じく currentImage へ転送）
    Point origin{0.0, 0.0};
    if (auto* stringImage = dynamic_cast<TYStringImage*>(images.front().get())) {
        origin = stringImage->origin();
    }

    Rect frame = makeRect((static_cast<double>(VSCREEN_WIDTH) - imageSize.width) / 2.0,
                          static_cast<double>(y), imageSize.width, imageSize.height);
    frame.origin.x += origin.x;
    frame.origin.y += origin.y;
    row.frame = frame;

    // 原：[(NSArray*)image makeObjectsPerformSelector:@selector(setOriginByValue:)
    //          withObject:[NSValue valueWithPoint:NSZeroPoint]];
    for (const Ptr<Image>& image : images) {
        if (auto* stringImage = dynamic_cast<TYStringImage*>(image.get())) {
            stringImage->setOriginByValue(Value(zeroPoint()));
        }
    }

    row.cellImage = make<TYCellImage>(images);
    return row;
}

}  // namespace

// 原 -(id)initWithFrame:(NSRect)aFrame
TYRootMenuView::TYRootMenuView() = default;

// 原 - (id)initWithFrame:(NSRect)aFrame controller:(id)aObj attributes:(NSDictionary*)aDict
//                menuItems:(NSArray*)aArray layout:(NSMutableDictionary*)layoutDict
TYRootMenuView::TYRootMenuView(Rect aFrame, TYMainController* aObj, const Dictionary& aDict,
                               const Array& aArray, const Dictionary& layoutDic)
    : TYMenuModeView(aFrame) {
    Array buttonArray;
    Array actionArray;

    // メニューレイアウトの読み込み
    const MenuLayout layout = readMenuLayout(layoutDic);

    // 原：cnt = [aArray count] / 2;
    const int cnt = static_cast<int>(aArray.count()) / 2;

    // 1行目の位置取得。
    // 原：y = VSCREEN_HEIGHT -(VSCREEN_HEIGHT + (-fontHeight -pitchY) *(cnt -1)) /2;
    int y = VSCREEN_HEIGHT -
            (VSCREEN_HEIGHT + (-layout.fontHeight - layout.pitchY) * (cnt - 1)) / 2;

    int tag = 0;
    for (size_t index = 0; index < aArray.count(); index += 2) {
        // 原：while(temp = [enu nextObject])（表示文字列とアクション名の 2 つ組）
        const Value temp = aArray.objectAtIndex(index);

        // イメージ生成＋button生成
        const MenuRow row =
            makeMenuRow(temp.stringValue(), aDict, layout, layout.buttonColors, y);

        Ptr<TYControllButton> button = make<TYControllButton>(row.frame, row.cellImage);
        TYControllButton* raw = button.get();
        // 原：setTarget:self / setAction:@selector(execButton:)
        //     ラムダでボタン自身の Ptr を捕まえると循環参照になるため raw を持つ
        //     （ボタンの所有はこのビューの subviews）。
        button->setTarget([this, raw] { execButton(raw); });
        button->setAction([this, raw] { execButton(raw); });
        button->setTag(tag++);

        // 移植メモ：原実装のコメント「初期化されてない自身に対する呼び出し。
        //   このメソッドを initWithFrame: と setController:〜 に分割」はそのままとし、
        //   原実装どおり addSubview してから setController する。
        addSubview(button);
        buttonArray.addObject(Value::fromObject(raw));

        // 原：actionArray addObject:[enu nextObject]
        if (index + 1 < aArray.count()) {
            actionArray.addObject(aArray.objectAtIndex(index + 1));
        }

        y -= layout.fontHeight + layout.pitchY;
    }

    // 初期化完了
    setController(aObj, buttonArray, actionArray, layout.menuColor);
}

}  // namespace ty
