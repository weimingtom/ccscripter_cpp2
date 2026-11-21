// =============================================================================
//  ty/TYLIBSNDFileDecorder.h
//  移植元：source/TYLIBSNDFileDecorder.h
//
//  TYLIBSNDFileDecorder.h
//  Tukuyomi
//
//  Created by toveta on Sat Sep 28 2002.
//  Copyright (c) 2002 toveta All rights reserved.
//
//  （原ファイルには BSD ライセンスブロックは無い。ここでも追加しない）
// =============================================================================
#ifndef TY_TYLIBSNDFILEDECORDER_H
#define TY_TYLIBSNDFILEDECORDER_H

#include "TYWaveDecorder.h"

namespace ty {

// libsndfile を使う波形デコーダ。
//
// 移植メモ：
//  - 原実装は一時ファイルに書き出して libsndfile に読ませていた（tempPath）。
//    移植後も同じ手順を踏む。libsndfile が無い環境では initWithData が false を
//    返し、呼び出し側は次のデコーダへフォールバックする。
class TYLIBSNDFileDecorder : public Object, public TYWaveDecorder {
public:
    TYLIBSNDFileDecorder() = default;
    // 原 -dealloc 相当（内部で確保した波形バッファ samples を解放する）
    ~TYLIBSNDFileDecorder() override;

    std::string className() const override { return "TYLIBSNDFileDecorder"; }

    // 原 -(id)initWithData:(NSData*)sourceData
    bool initWithData(const Data& sourceData) override;
    // 原 -(BOOL)getSamples:frames:channels:rate:
    bool getSamples(short** samplesPtr, int* frames, int* channels, int* rate) override;

protected:
    std::string tempPath;
    short* samples = nullptr;
};

}  // namespace ty

#endif  // TY_TYLIBSNDFILEDECORDER_H
