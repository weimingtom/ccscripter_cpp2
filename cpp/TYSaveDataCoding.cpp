//
//  TYSaveDataCoding.m
//  Tukuyomi
//
//  Created by toveta on Tue Dec 25 2001.
//  Copyright (c) 2001 toveta All rights reserved.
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
 * THIS SOFTWARE IS PROVIDED BY toveta ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL toveta OR CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
    * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "TYSaveDataCoding.h"

const std::string TYDataTypeSaveData = "TYDataTypeSaveData";
const std::string TYVersionSaveData = "TYVersionSaveData";
const std::string TYNumberSaveData = "TYNumberSaveData";
const std::string TYLocalValuesSaveData = "TYLocalValuesSaveData";
const std::string TYScriptPointSaveData = "TYScriptPointSaveData";
const std::string TYReturnStackSaveData = "TYReturnStackSaveData";
// from ver2.00
const std::string TYMakeDateSaveData = "TYMakeDateSaveData";
const std::string TYNovelLayerSaveData = "TYNovelLayerSaveData";
const std::string TYTextWindowSaveData = "TYTextWindowSaveData";
const std::string TYPrintingInfoSaveData = "TYPrintingInfoSaveData";
const std::string TYNovelLayerVisibleSaveData = "TYNovelLayerVisibleSaveData";
const std::string TYBGMPathSaveData = "TYBGMPathSaveData";
const std::string TYWavePathSaveData = "TYWavePathSaveData";
const std::string TYSpritesSaveData = "TYSpritesSaveData";
const std::string TYBGImagePathSaveData = "TYBGImagePathSaveData";
const std::string TYLeftCharSaveData = "TYLeftCharSaveData";
const std::string TYCenterCharSaveData = "TYCenterCharSaveData";
const std::string TYRightCharSaveData = "TYRightCharSaveData";
const std::string TYMonocroSampleSaveData = "TYMonocroSampleSaveData";
const std::string TYNegaSpecifySaveData = "TYNegaSpecifySaveData";
// from ver2.2
const std::string TYHumanZSaveData = "TYHumanZSaveData";
// from ver2.3
const std::string TYAutoClickTimerSaveData = "TYAutoClickTimerSaveData";
const std::string TYClickWaitCursorSaveData = "TYClickWaitCursorSaveData";
const std::string TYPageWaitCursorSaveData = "TYPageWaitCursorSaveData";
// from ver2.3.1
const std::string TYUnderlineSaveData = "TYUnderlineSaveData";
// from ver2.3.2
const std::string TYClickWaitTypeSaveData = "TYClickWaitTypeSaveData";
// from ver2.3.3
const std::string TYBGMNoLoopSaveData = "TYBGMNoLoopSaveData";
// from ver2.3.4
const std::string TYSpeedModeSaveData = "TYSpeedModeSaveData";
// from ver2.4
const std::string TYLoopStackSaveData = "TYLoopStackSaveData";
const std::string TYTextgosubIndexSaveData = "TYTextgosubIndexSaveData";
const std::string TYEraseTextWindowSavedata = "TYEraseTextWindowSavedata";
const std::string TYIspageSaveData = "TYIspageSaveData";
const std::string TYCustomSelectInfoSaveData = "TYCustomSelectInfoSaveData";
// from ver2.5
const std::string TYLookbackBufferSaveData = "TYLookbackBufferSaveData";
