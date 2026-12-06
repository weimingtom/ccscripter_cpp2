//
//  TYLIBSNDFileDecorder.h
//  Tukuyomi
//
//  Created by toveta on Sat Sep 28 2002.
//  Copyright (c) 2002 toveta All rights reserved.
//

#pragma once //TY_TYLIBSNDFILEDECORDER_H

#include <foundation/Foundation.h> //originally no this
#include "TYWaveDecorder.h"

class TYLIBSNDFileDecorder : public Object, public TYWaveDecorder {
protected:
    std::string tempPath;
    short* samples = nullptr;
public:
    TYLIBSNDFileDecorder() = default;
    ~TYLIBSNDFileDecorder() override;
    std::string className() const override { return "TYLIBSNDFileDecorder"; }
    bool initWithData(const Data& sourceData) override;
    bool getSamples(short** samplesPtr, int* frames, int* channels, int* rate) override;
};
