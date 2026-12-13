/*
 *  TYSaveDataCoding.h
 *  Tukuyomi
 *
 *  Created by toveta on Mon Dec 24 2001.
 *  Copyright (c) 2001 toveta All rights reserved.
 *
 */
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

#pragma once //TY_TYSAVEDATACODING_H

#include <foundation/Foundation.h>

class TYSaveDataCoding {
public:
    virtual Value encodeWithSaveData() const = 0;
    virtual void decodeWithSaveData(Object* object) = 0;




    virtual ~TYSaveDataCoding() = default;
};


class SaveDataDictionary : public Object {
private:
    Dictionary dict_;
public:
    explicit SaveDataDictionary(Dictionary dict) : dict_(std::move(dict)) {}
    const Dictionary& dictionary() const { return dict_; }
    Dictionary& mutableDictionary() { return dict_; }
    static Dictionary dictionaryOf(Object* object);
    static Value valueOf(const Dictionary& dict);
    static Dictionary dictionaryOfValue(const Value& value);





    std::string className() const override { return "SaveDataDictionary"; }
};

// constants of savedata-key
extern const std::string TYDataTypeSaveData;
extern const std::string TYVersionSaveData;
extern const std::string TYNumberSaveData;
extern const std::string TYLocalValuesSaveData;
extern const std::string TYScriptPointSaveData;
extern const std::string TYReturnStackSaveData;
// from ver2.00
extern const std::string TYMakeDateSaveData;
extern const std::string TYNovelLayerSaveData;
extern const std::string TYTextWindowSaveData;
extern const std::string TYPrintingInfoSaveData;
extern const std::string TYNovelLayerVisibleSaveData;
extern const std::string TYBGMPathSaveData;
extern const std::string TYWavePathSaveData;
extern const std::string TYSpritesSaveData;
extern const std::string TYBGImagePathSaveData;
extern const std::string TYLeftCharSaveData;
extern const std::string TYCenterCharSaveData;
extern const std::string TYRightCharSaveData;
extern const std::string TYMonocroSampleSaveData;
extern const std::string TYNegaSpecifySaveData;
// from ver2.2
extern const std::string TYHumanZSaveData;
// from ver2.3
extern const std::string TYAutoClickTimerSaveData;
extern const std::string TYClickWaitCursorSaveData;
extern const std::string TYPageWaitCursorSaveData;
// from ver2.3.1
extern const std::string TYUnderlineSaveData;
// from ver2.3.2
extern const std::string TYClickWaitTypeSaveData;
// from ver2.3.3
extern const std::string TYBGMNoLoopSaveData;
// from ver2.3.4
extern const std::string TYSpeedModeSaveData;
// from ver2.4
extern const std::string TYLoopStackSaveData;
extern const std::string TYTextgosubIndexSaveData;
extern const std::string TYEraseTextWindowSavedata;
extern const std::string TYIspageSaveData;
extern const std::string TYCustomSelectInfoSaveData;
// from ver2.5
extern const std::string TYLookbackBufferSaveData;

enum TYSaveDataType {
    TYScriptingSaveData,
    TYPrintingWaitSaveData,
};

enum TYClickWaitType {
    TYNormalClickWaitType,
    TYPageClickWaitType,
};

enum TYSpeedMode {
    TYUserSpeedMode,
    TYScriptSpeedMode,
};

//#define TYSaveDataVersion 100
//#define TYSaveDataVersion 201
//#define TYSaveDataVersion 233
//#define TYSaveDataVersion 234
inline constexpr int TYSaveDataVersion = 250;
inline constexpr int TYSpriteAlphaFixSaveDataVersion = 210;

