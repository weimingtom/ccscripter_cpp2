// =============================================================================
//  src/TYSaveLoadMenuView.cpp
//  移植元：source/TYSaveLoadMenuView.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  セーブ／ロードのスロット一覧メニュー。
//    dArray = 各行の表示文字列（日付つきスロット名）
//    eArray = 各行のセーブデータ有無（bool）
//  0 行目は見出し（＜ＳＡＶＥ＞／＜ＬＯＡＤ＞）でボタン化しない。
//  ロード時はデータの無い行をグレー（TYRMenuNoDataColor）で表示し、
//  ボタンにも登録しない（＝選べない）。
//
//  行の当たり判定は、各行の文字画像から求めたボタン矩形をそのまま
//  サブビューとして登録することで実現する（原実装と同じ）。
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//  1. Redistributions of source code must retain the above copyright notice.
//  2. Redistributions in binary form must reproduce the above copyright notice.
//  THIS SOFTWARE IS PROVIDED ``AS IS'' WITHOUT ANY WARRANTY.
// =============================================================================
#include "TYSaveLoadMenuView.h"

#include <string>
#include <vector>

#include "TYCellImage.h"
#include "TYControllButton.h"
#include "TYMainController.h"
#include "TYStageManager.h"  // VSCREEN_WIDTH / VSCREEN_HEIGHT
#include "TYStringImage.h"

namespace ty {

namespace {

// レイアウト辞書の読み出し（TYRootMenuView.cpp と同じ規則）。
// 色は Value が保持できないため HTML 形式の文字列で持つ。
Color colorFromLayout(const Dictionary& layoutDict, const std::string& key) {
    const Value value = layoutDict.objectForKey(key);
    if (!value.isString()) {
        // 原の nil 相当。透明色＝「塗らない」。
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
    Color noDataColor = Color::clearColor();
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
    layout.noDataColor = colorFromLayout(layoutDict, TYRMenuNoDataColor);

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
        // 0 セルの TYCellImage は 0 サイズになり当たり判定が消えるため 1x1 で代替。
        images.push_back(Image::imageWithSize(1, 1));
    }

    const Size imageSize = images.front()->size();

    Point origin{0.0, 0.0};
    if (auto* stringImage = dynamic_cast<TYStringImage*>(images.front().get())) {
        origin = stringImage->origin();
    }

    Rect frame = makeRect((static_cast<double>(VSCREEN_WIDTH) - imageSize.width) / 2.0,
                          static_cast<double>(y), imageSize.width, imageSize.height);
    frame.origin.x += origin.x;
    frame.origin.y += origin.y;
    row.frame = frame;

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
TYSaveLoadMenuView::TYSaveLoadMenuView() = default;

// 原 -(id)initWithFrame:(NSRect)aFrame controller:(id)aObj layout:(NSMutableDictionary*)layoutDict
//                attributes:(NSDictionary*)aDict dateStrArray:(NSArray*)dArray
//                existsArray:(NSArray*)eArray doLoad:(BOOL)doLoad
TYSaveLoadMenuView::TYSaveLoadMenuView(Rect aFrame, TYMainController* aObj,
                                       const Dictionary& layoutDict, const Dictionary& aDict,
                                       const Array& dArray, const Array& eArray, bool doLoad)
    : TYMenuModeView(aFrame) {
    Array buttonArray;
    Array actionArray;

    // メニューレイアウトの読み込み
    const MenuLayout layout = readMenuLayout(layoutDict);

    // 原：cnt = [dArray count];
    const int cnt = static_cast<int>(dArray.count());

    // 1行目の位置取得。
    int y = VSCREEN_HEIGHT -
            (VSCREEN_HEIGHT + (-layout.fontHeight - layout.pitchY) * (cnt - 1)) / 2;

    int tag = 0;
    for (int idx = 0; idx < cnt; ++idx) {
        const std::string temp = dArray.objectAtIndex(static_cast<size_t>(idx)).stringValue();

        // 原：if(idx != 0) existsNum = [eenu nextObject];
        //   eenu は idx==1 から順に消費されるので、eArray では idx-1 番目。
        bool exists = false;
        if (idx != 0) {
            const size_t existsIndex = static_cast<size_t>(idx - 1);
            if (existsIndex < eArray.count()) {
                exists = eArray.objectAtIndex(existsIndex).boolValue();
            }
        }

        // 原：0 行目は見出しなので選択色 1 色、ロードでデータ無しなら NoDataColor。
        std::vector<Color> colors;
        if (idx == 0) {
            colors.push_back(layout.selectColor);
        } else if (doLoad && !exists) {
            colors.push_back(layout.noDataColor);
        } else {
            colors = layout.buttonColors;
        }

        // イメージ生成＋button生成
        const MenuRow row = makeMenuRow(temp, aDict, layout, colors, y);
        Ptr<TYControllButton> button = make<TYControllButton>(row.frame, row.cellImage);
        TYControllButton* raw = button.get();

        // 原：if(idx != 0 && (!doLoad || [existsNum boolValue])) のときだけ
        //     ターゲット／アクション／タグを設定し、一覧へ登録する。
        if (idx != 0 && (!doLoad || exists)) {
            button->setTarget([this, raw] { execButton(raw); });
            button->setAction([this, raw] { execButton(raw); });
            button->setTag(tag++);
            buttonArray.addObject(Value::fromObject(raw));
            // 原：[NSString stringWithFormat:(doLoad) ? @"_qload%d" : @"_qsave%d", idx]
            actionArray.addObject(Value(ty::str(doLoad ? "_qload" : "_qsave", idx)));
        }

        addSubview(button);

        y -= layout.fontHeight + layout.pitchY;
    }

    // 初期化完了
    setController(aObj, buttonArray, actionArray, layout.menuColor);
}

}  // namespace ty
