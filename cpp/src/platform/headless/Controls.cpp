// =============================================================================
//  ty/platform/headless/Controls.cpp
//  NSControl / NSTableView / NSBezierPath 相当の最小実装（無頭バックエンド）。
//  Control・Button・TextField・Slider・Stepper・ImageView はヘッダで完結する
//  モデルなので、ここでは描画と選択状態を持つ TableView / BezierPath を実装する。
//
//  原 NSBezierPath は Cocoa の描画コンテキストへ直接ストロークしていたが、
//  移植後は点列（Point のリスト）だけを保持し、stroke()/fill() が
//  ty::graphics の現在の描画先へ描く。これにより業務ロジック（座標計算）は
//  完全に移植したまま、最終的な描画先だけをバックエンドへ委ねられる。
//
//  Original: Copyright (c) 2001-2003 toveta. All rights reserved.
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the BSD-style license conditions of
//  the original CCScripter / Tukuyomi distribution are met.
// =============================================================================
#include "platform/Controls.h"

#include <cstddef>

#include "foundation/Image.h"

namespace ty {

namespace {

// 点列の範囲計算用の小さなヘルパ（ファイル内に閉じる）
double minOf(double a, double b) { return a < b ? a : b; }
double maxOf(double a, double b) { return a > b ? a : b; }

}  // namespace

// -----------------------------------------------------------------------------
// TableView（原 NSTableView）
// -----------------------------------------------------------------------------

// 原 -selectRow:byExtendingSelection:（拡張選択は無頭では扱わない）。
// 行番号は -1（選択なし）〜 numberOfRows()-1 に丸め、
// 実際に選択が変化したときだけ select ハンドラを呼ぶ
// （デリゲートの -tableViewSelectionDidChange: 相当）。
void TableView::selectRow(int row) {
    const int count = numberOfRows();

    int clamped = row;
    if (clamped > count - 1) {
        clamped = count - 1;
    }
    if (clamped < -1) {
        clamped = -1;
    }

    // 同じ行を再選択しても通知しない（Cocoa の選択変更通知と同じ）
    if (clamped == selectedRow_) {
        return;
    }
    selectedRow_ = clamped;

    if (select_) {
        select_(selectedRow_);
    }
}

// -----------------------------------------------------------------------------
// BezierPath（原 NSBezierPath、矩形と線のみ）
// -----------------------------------------------------------------------------

// 原 +bezierPathWithRect:。
// 矩形は 4 隅を (minX,minY) → (maxX,minY) → (maxX,maxY) → (minX,maxY) の順に
// 点として持つ（閉路の終点は保持しない）。
BezierPath BezierPath::bezierPathWithRect(Rect rect) {
    BezierPath path;
    path.appendRect(rect);
    return path;
}

// 原 -moveToPoint:。
// 無頭モデルは単一の点列しか持てないため、サブパスの区切りは表現せず
// 点を 1 つ追加する（続く lineTo が線分の始点として使う）。
void BezierPath::moveTo(Point point) {
    points_.push_back(point);
}

// 原 -lineToPoint:。
void BezierPath::lineTo(Point point) {
    points_.push_back(point);
}

// 原 -appendBezierPathWithRect:。
// 矩形の 4 隅を順に追加する。
void BezierPath::appendRect(Rect rect) {
    const double minX = rectMinX(rect);
    const double minY = rectMinY(rect);
    const double maxX = rectMaxX(rect);
    const double maxY = rectMaxY(rect);

    points_.push_back(Point{minX, minY});
    points_.push_back(Point{maxX, minY});
    points_.push_back(Point{maxX, maxY});
    points_.push_back(Point{minX, maxY});
}

// 原 -stroke。連続する点の間を線で結ぶ（線幅・色は現在の設定を使う）。
void BezierPath::stroke() {
    if (points_.size() < 2) {
        return;
    }
    for (size_t i = 1; i < points_.size(); ++i) {
        graphics::drawLine(points_[i - 1], points_[i], color_, lineWidth_);
    }
}

// 原 -fill。点列の外接矩形を現在の色で塗りつぶす
// （無頭モデルは閉路判定を持たないため、矩形パスを想定した簡易実装）。
void BezierPath::fill() {
    if (points_.empty()) {
        return;
    }
    graphics::fillRect(bounds(), color_);
}

// 原 -bounds。点列の外接矩形を返す（点が無ければ NSZeroRect）。
Rect BezierPath::bounds() const {
    if (points_.empty()) {
        return zeroRect();
    }

    double minX = points_[0].x;
    double maxX = points_[0].x;
    double minY = points_[0].y;
    double maxY = points_[0].y;
    for (size_t i = 1; i < points_.size(); ++i) {
        minX = minOf(minX, points_[i].x);
        maxX = maxOf(maxX, points_[i].x);
        minY = minOf(minY, points_[i].y);
        maxY = maxOf(maxY, points_[i].y);
    }

    return Rect{Point{minX, minY}, Size{maxX - minX, maxY - minY}};
}

}  // namespace ty
