//
//  TYFullScreenContentView.h
//  Tukuyomi
//
//  Created by toveta on Sat Feb 16 2002.
//  Copyright (c) 2001 toveta All rights reserved.
//

#pragma once //TY_TYFULLSCREENCONTENTVIEW_H
#include <cocoa/Cocoa.h>

class TYFullScreenContentView : public View {
public:

    void drawRect(Rect rect) override;



    TYFullScreenContentView();
    explicit TYFullScreenContentView(Rect frame);
    std::string className() const override { return "TYFullScreenContentView"; }
};
