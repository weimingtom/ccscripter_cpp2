// =============================================================================
//  ty/TYSaveDataCoding.h
//  移植元：source/TYSaveDataCoding.h
//  著作権表示は cpp/COPYRIGHT.txt（原 COPYRIGHT.txt）を参照。
// =============================================================================
#ifndef TY_TYSAVEDATACODING_H
#define TY_TYSAVEDATACODING_H

#include "Foundation.h"

namespace ty {

// 原 @protocol TYSaveDataCoding
//   保存データへ自分自身を書き出す／復元するインターフェース。
//   原コードの -(id)encodeWithSaveData は実体として NSDictionary を返し、
//   -(void)decodeWithSaveData: はその辞書を受け取る。
class TYSaveDataCoding {
public:
    virtual ~TYSaveDataCoding() = default;

    // 原 -(id)encodeWithSaveData
    virtual Value encodeWithSaveData() const = 0;
    // 原 -(void)decodeWithSaveData:
    virtual void decodeWithSaveData(Object* object) = 0;
};

// -----------------------------------------------------------------------------
//  SaveDataDictionary
//  原実装では NSDictionary をそのまま受け渡していた。移植後のインターフェースは
//  Object* なので、辞書を包む薄いラッパーを用意して受け渡す。
//
//  使い方：
//      const Dictionary dict = ...;
//      SaveDataDictionary carrier(dict);
//      target->decodeWithSaveData(&carrier);
//      // 受け取り側
//      const Dictionary data = SaveDataDictionary::dictionaryOf(object);
// -----------------------------------------------------------------------------
class SaveDataDictionary : public Object {
public:
    explicit SaveDataDictionary(Dictionary dict) : dict_(std::move(dict)) {}

    std::string className() const override { return "SaveDataDictionary"; }

    const Dictionary& dictionary() const { return dict_; }
    Dictionary& mutableDictionary() { return dict_; }

    // Object* から辞書を取り出す（型が違えば空辞書）
    static Dictionary dictionaryOf(Object* object);

    // 辞書を Value として運ぶための便宜（保存データの入れ子に使う）
    static Value valueOf(const Dictionary& dict);
    static Dictionary dictionaryOfValue(const Value& value);

private:
    Dictionary dict_;
};

// セーブデータキー（原 NSString* const）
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

// セーブデータ種別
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

inline constexpr int TYSaveDataVersion = 250;
inline constexpr int TYSpriteAlphaFixSaveDataVersion = 210;

}  // namespace ty

#endif  // TY_TYSAVEDATACODING_H
