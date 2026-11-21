// =============================================================================
//  ty/SaveDataDictionary.cpp
//  原実装では NSDictionary をそのまま受け渡していたセーブデータを、
//  移植後の Object* インターフェース越しに運ぶためのラッパー実装。
//  （原ファイルに対応する .m は無い。TYSaveDataCoding の移植用ヘルパー）
// =============================================================================
#include "TYSaveDataCoding.h"

namespace ty {

// Object* から辞書を取り出す（型が違えば空辞書）
Dictionary SaveDataDictionary::dictionaryOf(Object* object) {
    if (auto* carrier = dynamic_cast<SaveDataDictionary*>(object)) {
        return carrier->dictionary();
    }
    return Dictionary();
}

// 辞書を Value に包む（保存データの入れ子用）
Value SaveDataDictionary::valueOf(const Dictionary& dict) { return Value(dict); }

// Value から辞書を取り出す（辞書でなければ空辞書）
Dictionary SaveDataDictionary::dictionaryOfValue(const Value& value) {
    return value.isDict() ? value.dictValue() : Dictionary();
}

}  // namespace ty
