//
//  TYFullScreenContentView.m
//  Tukuyomi
//
//  Created by toveta on Sat Feb 16 2002.
//  Copyright (c) 2001 toveta All rights reserved.
//

#include "TYFullScreenContentView.h"

#include <foundation/Foundation.h>

TYFullScreenContentView::TYFullScreenContentView() = default;

TYFullScreenContentView::TYFullScreenContentView(Rect frame) : View(frame) {}

// 原 -drawRect:
void TYFullScreenContentView::drawRect(Rect rect) { graphics::fillRect(rect, Color::blackColor()); }
