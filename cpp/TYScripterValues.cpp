// =============================================================================
//  ty/TYScripterValues.cpp
//  移植元：source/TYScripterValues.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  ユーザー定義変数（数値変数 10000 個 / 文字列変数 10000 個 / 配列変数）を
//  保持するクラス。
//
//  移植に伴う差異:
//    * 原実装のグローバル変数ファイル（gloval.sav）は
//        「リトルエンディアンの int32」＋「NUL 終端の Shift_JIS 文字列」
//      を MIN_GLOBAL_IDNO から MAX_GLOBAL_IDNO-1 まで並べたバイナリ形式だった。
//      移植後もこの形式をそのまま読み書きする（既存の .sav と互換）。
//    * セーブデータ（-encodeWithSaveData / -decodeWithSaveData:）は
//      原実装では NSArchiver ＋ NSArray（0:バイト列, 1:配列変数辞書）だった。
//      移植後はプロパティリスト（Coder.h の writeCoderToFile / readCoderFromFile）
//      で保存できる Dictionary を Value に包んで返す。キーは本ファイル内の
//      kLocalValuesKey / kLocalArrayValuesKey（原 NSArray の 0 番目 / 1 番目に相当）。
//    * 配列変数は TYArrayValue を DictionaryCoder で 1 個ずつ符号化して
//      Dictionary に詰める（原実装は NSArchiver が TYArrayValue を
//      -encodeWithCoder: で自動的に符号化していた）。
//
//  decodeWithSaveData: の引数について:
//    TYSaveDataCoding の移植後シグネチャは Object* だが、Value は Object を
//    継承していないため辞書をそのまま運べない。移植後の共通取り決めとして
//    ty/TYSaveDataCoding.h の SaveDataDictionary（辞書を包む薄いラッパー）を
//    受け取る。噛み合わない型・nullptr が渡された場合は空辞書として扱い、
//    何も復元しない。
// =============================================================================
#include "TYScripterValues.h"

#include <algorithm>
#include <cstddef>
#include <string>

#include "TYArrayValue.h"
#include "foundation/Encoding.h"
#include "foundation/FileManager.h"

namespace ty {

namespace {

// これ以上の idno ならグローバル変数（原 static int MIN_GLOBAL_IDNO = 200）
int sMinGlobalIDNO = 200;
// ここまでの idno ならグローバル変数（原 #define MAX_GLOBAL_IDNO 4095）
constexpr int MAX_GLOBAL_IDNO = 4095;

// セーブデータ内のキー（原 NSArray の 0 番目 / 1 番目に相当）
constexpr char kLocalValuesKey[] = "TYLocalValues";
constexpr char kLocalArrayValuesKey[] = "TYLocalArrayValues";

// 配列変数辞書から TYArrayValue を取り出す（id は Value の文字列キー）
Ptr<TYArrayValue> arrayValueInDict(const Dictionary& dict, const Value& key) {
    const Value value = dict.objectForKey(key.stringValue());
    return std::dynamic_pointer_cast<TYArrayValue>(value.objectPtrValue());
}

// 原 -[NSArray subarrayFromIndex:]（count > index を要求していた）
Array subarrayFromIndex(const Array& array, int index) {
    if (index < 0) index = 0;
    if (static_cast<int>(array.count()) <= index) return Array();

    return array.subarrayWithRange(
        Range{index, static_cast<int>(array.count()) - index});
}

// 範囲外参照の表明（原 NSAssert1 相当）
void assertValueRange(int intId) {
    if (intId < 0 || intId >= NUM_OF_VALUES) {
        raise(TYNSRangeException,
              "value referance over flow " + std::to_string(static_cast<long long>(intId)));
    }
}

}  // namespace

// -----------------------------------------------------------------------------
// 原 -init（暗黙）。文字列変数領域を空文字列で初期化する。
// -----------------------------------------------------------------------------
TYScripterValues::TYScripterValues() : strValues_(NUM_OF_VALUES) {}

// 原 +[TYScripterValues ScripterValues]
Ptr<TYScripterValues> TYScripterValues::ScripterValues() {
    auto values = make<TYScripterValues>();
    values->initScripterValues();
    return values;
}

// 原 +setMinGlobalNo:
void TYScripterValues::setMinGlobalNo(int aInt) { sMinGlobalIDNO = aInt; }

int TYScripterValues::minGlobalNo() { return sMinGlobalIDNO; }

// -----------------------------------------------------------------------------
// 原 -initScripterValues
// -----------------------------------------------------------------------------
Ptr<TYScripterValues> TYScripterValues::initScripterValues() {
    // for(i=0; i < NUM_OF_VALUES; i++) strValues[i] = @""
    strValues_.assign(NUM_OF_VALUES, std::string());
    // 数値変数領域も 0 で初期化する（原実装は alloc 直後の 0 に頼っていた）
    std::fill(values_, values_ + NUM_OF_VALUES, 0);
    // arrayValues = [ [ NSMutableDictionary alloc ] initWithCapacity:1 ]
    arrayValues_ = Dictionary();
    limitDict_ = Dictionary();
    // 原実装は self を返す。移植後は所有権の二重管理を避けるため、
    // 自分自身を指す非所有 Ptr（no-op deleter）を返す。
    return Ptr<TYScripterValues>(this, [](TYScripterValues*) {});
}

// -----------------------------------------------------------------------------
// 原 -getStringValue:
// -----------------------------------------------------------------------------
Value TYScripterValues::getStringValue(Value idno) {
    const int intId = idno.intValue();

    // 原実装には表明が無く範囲外で落ちていた。移植後は空文字列を返す。
    if (intId < 0 || intId >= NUM_OF_VALUES) return Value(std::string());

    return Value(strValues_[static_cast<size_t>(intId)]);
}

// -----------------------------------------------------------------------------
// 原 -getIntValue:
//   idno が配列（Value の配列）なら配列変数、そうでなければ数値変数。
// -----------------------------------------------------------------------------
Value TYScripterValues::getIntValue(Value idno) {
    if (idno.isArray()) {
        // 配列変数の場合
        const Array idArray = idno.arrayValue();
        const Ptr<TYArrayValue> array = arrayValueInDict(arrayValues_, idArray.objectAtIndex(0));
        if (!array) return Value(0);

        return array->getNumOfAddress(subarrayFromIndex(idArray, 1));
    }

    const int intId = idno.intValue();
    assertValueRange(intId);

    return Value(values_[intId]);
}

// -----------------------------------------------------------------------------
// 原 -setStringValue:object:
// -----------------------------------------------------------------------------
void TYScripterValues::setStringValue(Value idno, const std::string& setString) {
    const int intId = idno.intValue();
    assertValueRange(intId);

    strValues_[static_cast<size_t>(intId)] = setString;
}

// -----------------------------------------------------------------------------
// 原 -setIntValue:object:
// -----------------------------------------------------------------------------
void TYScripterValues::setIntValue(Value idno, Value setNumber) {
    if (idno.isArray()) {
        // 配列変数の場合
        const Array idArray = idno.arrayValue();
        const Ptr<TYArrayValue> array = arrayValueInDict(arrayValues_, idArray.objectAtIndex(0));
        if (!array) return;

        array->setNum(setNumber, subarrayFromIndex(idArray, 1));
        return;
    }

    const int intId = idno.intValue();
    assertValueRange(intId);

    values_[intId] = setNumber.intValue();

    // 値の範囲制限（原 limitDict の処理）
    const Value limit = limitDict_.objectForKey(idno.stringValue());
    if (limit.isArray()) {
        const Array limitArray = limit.arrayValue();
        if (limitArray.count() >= 2) {
            if (values_[intId] < limitArray.objectAtIndex(0).intValue()) {
                values_[intId] = limitArray.objectAtIndex(0).intValue();
            } else if (values_[intId] > limitArray.objectAtIndex(1).intValue()) {
                values_[intId] = limitArray.objectAtIndex(1).intValue();
            }
        }
    }
}

// -----------------------------------------------------------------------------
// 原 -setArrayLine:values:
// -----------------------------------------------------------------------------
void TYScripterValues::setArrayLine(Value idno, Array aArray) {
    const Array idArray = idno.arrayValue();
    const Ptr<TYArrayValue> array = arrayValueInDict(arrayValues_, idArray.objectAtIndex(0));
    if (!array) return;

    array->setNumbers(aArray, subarrayFromIndex(idArray, 1));
}

// -----------------------------------------------------------------------------
// 原 -defineArrayValue:
//   添字+1 の長さを実際には確保する必要があるため、ここで加工する。
// -----------------------------------------------------------------------------
void TYScripterValues::defineArrayValue(Array aArray) {
    if (aArray.count() == 0) return;

    const Value idNo = aArray.objectAtIndex(0);

    Array incArray = Array::arrayWithCapacity(aArray.count() - 1);
    for (size_t i = 1; i < aArray.count(); i++) {
        incArray.addObject(Value(aArray.objectAtIndex(i).intValue() + 1));
    }

    auto array = make<TYArrayValue>(idNo.intValue(), incArray);
    arrayValues_.setObjectForKey(Value::fromOwnedObject(array), idNo.stringValue());
}

// -----------------------------------------------------------------------------
// 原 -setIntLimitID:low:high:
// -----------------------------------------------------------------------------
void TYScripterValues::setIntLimitID(Value idno, Value aLow, Value aHigh) {
    limitDict_.setObjectForKey(Value(Array{aLow, aHigh}), idno.stringValue());
}

// -----------------------------------------------------------------------------
// 原 -loadGlobalValues:
//   リトルエンディアンの int32 ＋ NUL 終端 Shift_JIS 文字列の繰り返し。
//   読み込めなければ NO。
// -----------------------------------------------------------------------------
bool TYScripterValues::loadGlobalValues(const std::string& path) {
    if (!file::exists(path)) return false;

    const Data data = Data::withContentsOfFile(path);
    if (data.length() == 0) return false;

    const uint8_t* bytes = data.bytes();
    const size_t length = data.length();
    size_t cursor = 0;

    for (int i = sMinGlobalIDNO; i < MAX_GLOBAL_IDNO; i++) {
        if (i < 0 || i >= NUM_OF_VALUES) continue;

        // 数値変数の取得。リトルエンディアンの int 型で格納されている。
        int number = 0;
        if (cursor + 4 <= length) {
            number = static_cast<int>(bytes[cursor]) |
                     (static_cast<int>(bytes[cursor + 1]) << 8) |
                     (static_cast<int>(bytes[cursor + 2]) << 16) |
                     (static_cast<int>(bytes[cursor + 3]) << 24);
            cursor += 4;
        } else {
            cursor = length;
        }
        values_[i] = number;

        // 文字変数の取得。C 文字列（NUL 終端）で格納されている。
        const size_t start = cursor;
        while (cursor < length && bytes[cursor] != 0) cursor++;

        if (cursor > start) {
            strValues_[static_cast<size_t>(i)] = stringWithCSJISString(
                reinterpret_cast<const char*>(bytes + start),
                static_cast<unsigned int>(cursor - start));
        }
        if (cursor < length) cursor++;  // 終端 NUL を飛ばす
    }

    return true;
}

// -----------------------------------------------------------------------------
// 原 -saveGlobalValues:
//   原実装は書き込み結果を無視して常に YES を返していたので、それに合わせる。
// -----------------------------------------------------------------------------
bool TYScripterValues::saveGlobalValues(const std::string& path) {
    Data saveData = Data::withCapacity(
        static_cast<size_t>(MAX_GLOBAL_IDNO - sMinGlobalIDNO) * 5);
    unsigned char buf[4];

    for (int i = sMinGlobalIDNO; i < MAX_GLOBAL_IDNO; i++) {
        if (i < 0 || i >= NUM_OF_VALUES) continue;

        // 数値変数の格納。リトルエンディアンの int 型で格納する。
        buf[0] = static_cast<unsigned char>(values_[i] & 0xFF);
        buf[1] = static_cast<unsigned char>((values_[i] >> 8) & 0xFF);
        buf[2] = static_cast<unsigned char>((values_[i] >> 16) & 0xFF);
        buf[3] = static_cast<unsigned char>((values_[i] >> 24) & 0xFF);
        saveData.appendBytes(buf, 4);

        // 文字列変数の格納。Shift_JIS の C 文字列（NUL 終端込み）で格納する。
        const Data stringData = getCSJISData(strValues_[static_cast<size_t>(i)]);
        saveData.appendBytes(stringData.bytes(), stringData.length());
    }

    saveData.writeToFile(path, true);

    return true;
}

// -----------------------------------------------------------------------------
// 原 -margeGlobalValues:
//   自分の未設定（0 / 空文字列）のグローバル変数だけ相手の値で埋める。
// -----------------------------------------------------------------------------
void TYScripterValues::margeGlobalValues(TYScripterValues* margeValues) {
    if (margeValues == nullptr) return;

    for (int i = sMinGlobalIDNO; i < MAX_GLOBAL_IDNO; i++) {
        if (i < 0 || i >= NUM_OF_VALUES) continue;

        if (values_[i] == 0) {
            values_[i] = margeValues->values_[i];
        }
        if (strValues_[static_cast<size_t>(i)].empty()) {
            strValues_[static_cast<size_t>(i)] = margeValues->strValues_[static_cast<size_t>(i)];
        }
    }
}

// -----------------------------------------------------------------------------
// 原 -resetGame
// -----------------------------------------------------------------------------
void TYScripterValues::resetGame() {
    for (int i = 0; i < sMinGlobalIDNO; i++) {
        if (i < 0 || i >= NUM_OF_VALUES) continue;

        values_[i] = 0;
        strValues_[static_cast<size_t>(i)].clear();
    }
}

// -----------------------------------------------------------------------------
// TYSaveDataCoding: 原 -encodeWithSaveData
// -----------------------------------------------------------------------------
Value TYScripterValues::encodeWithSaveData() const {
    // ローカル変数の値を Data に詰める。形式はグローバル変数ファイルと同じ。
    Data saveData = Data::withCapacity(static_cast<size_t>(sMinGlobalIDNO) * 5);
    unsigned char buf[4];

    for (int i = 0; i < sMinGlobalIDNO; i++) {
        if (i < 0 || i >= NUM_OF_VALUES) continue;

        // 数値変数の格納。リトルエンディアンの int 型で格納する。
        buf[0] = static_cast<unsigned char>(values_[i] & 0xFF);
        buf[1] = static_cast<unsigned char>((values_[i] >> 8) & 0xFF);
        buf[2] = static_cast<unsigned char>((values_[i] >> 16) & 0xFF);
        buf[3] = static_cast<unsigned char>((values_[i] >> 24) & 0xFF);
        saveData.appendBytes(buf, 4);

        // 文字列変数の格納。Shift_JIS の C 文字列（NUL 終端込み）で格納する。
        const Data stringData = getCSJISData(strValues_[static_cast<size_t>(i)]);
        saveData.appendBytes(stringData.bytes(), stringData.length());
    }

    Dictionary result;
    result.setObjectForKey(Value(saveData), kLocalValuesKey);

    // 配列変数の符号化（原実装は arrayValues をそのままアーカイブしていた）
    Dictionary arrays;
    for (const auto& entry : arrayValues_) {
        const Ptr<TYArrayValue> array =
            std::dynamic_pointer_cast<TYArrayValue>(entry.second.objectPtrValue());
        if (!array) continue;

        DictionaryCoder coder;
        array->encodeWithCoder(coder);
        arrays.setObjectForKey(Value(coder.dictionary()), entry.first);
    }
    result.setObjectForKey(Value(arrays), kLocalArrayValuesKey);

    // 原実装は NSDictionary をそのまま返していた。移植後は
    // SaveDataDictionary（ty/TYSaveDataCoding.h）の規則で Value に包む。
    return SaveDataDictionary::valueOf(result);
}

// -----------------------------------------------------------------------------
// TYSaveDataCoding: 原 -decodeWithSaveData:
// -----------------------------------------------------------------------------
void TYScripterValues::decodeWithSaveData(Object* object) {
    // 復元元の辞書（ty/TYSaveDataCoding.h の共通ラッパー経由で受け取る）
    const Dictionary source = SaveDataDictionary::dictionaryOf(object);
    if (source.empty()) return;

    // --- 数値変数・文字列変数の復元 -----------------------------------------
    const Value values = source.objectForKey(kLocalValuesKey);
    const Data data = values.isData() ? values.dataValue() : Data();

    if (data.length() > 0) {
        const uint8_t* bytes = data.bytes();
        const size_t length = data.length();
        size_t cursor = 0;

        for (int i = 0; i < sMinGlobalIDNO; i++) {
            if (i < 0 || i >= NUM_OF_VALUES) continue;

            // 数値変数の取得。リトルエンディアンの int 型で格納されている。
            int number = 0;
            if (cursor + 4 <= length) {
                number = static_cast<int>(bytes[cursor]) |
                         (static_cast<int>(bytes[cursor + 1]) << 8) |
                         (static_cast<int>(bytes[cursor + 2]) << 16) |
                         (static_cast<int>(bytes[cursor + 3]) << 24);
                cursor += 4;
            } else {
                cursor = length;
            }
            values_[i] = number;

            // 文字変数の取得。C 文字列（NUL 終端）で格納されている。
            const size_t start = cursor;
            while (cursor < length && bytes[cursor] != 0) cursor++;

            if (cursor > start) {
                strValues_[static_cast<size_t>(i)] = stringWithCSJISString(
                    reinterpret_cast<const char*>(bytes + start),
                    static_cast<unsigned int>(cursor - start));
            } else {
                strValues_[static_cast<size_t>(i)].clear();
            }
            if (cursor < length) cursor++;  // 終端 NUL を飛ばす
        }
    }

    // --- 配列変数の復元 -----------------------------------------------------
    const Value arrays = source.objectForKey(kLocalArrayValuesKey);
    if (arrays.isDict()) {
        // 原実装は arrayValues を丸ごと差し替えていた
        arrayValues_ = Dictionary();
        for (const auto& entry : arrays.dictValue()) {
            if (!entry.second.isDict()) continue;

            DictionaryCoder coder(entry.second.dictValue());
            auto array = make<TYArrayValue>(0, Array());
            array->decodeWithCoder(coder);
            arrayValues_.setObjectForKey(Value::fromOwnedObject(array), entry.first);
        }
    }
}

}  // namespace ty
