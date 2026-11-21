// =============================================================================
//  ty/TYSaveDataCoding.cpp
//  移植元：source/TYSaveDataCoding.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  セーブデータのキー定数の定義。原ファイルの
//      NSString* const TYFooSaveData = @"TYFooSaveData";
//  を
//      const std::string TYFooSaveData = "TYFooSaveData";
//  に置き換えただけ。文字列値は原ファイルと完全に同一
//  （"TYEraseTextWindowSavedata" の語尾が小文字 "data" なのも原文どおり）。
//
//  併せてヘッダには SaveDataDictionary（原実装の「NSDictionary をそのまま
//  受け渡す」を Object* で運ぶための薄いラッパー）が宣言されているが、
//  その実装は cpp/src/SaveDataDictionary.cpp にある（本ファイルでは定義しない）。
// =============================================================================
#include "TYSaveDataCoding.h"

namespace ty {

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

}  // namespace ty
