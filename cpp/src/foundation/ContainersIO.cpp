// =============================================================================
//  ty/foundation/ContainersIO.cpp
//  Dictionary のファイル入出力（原 -dictionaryWithContentsOfFile: /
//  -writeToFile:atomically:）の本体。
//
//  移植元：source/TYSaveDataCoding.m のセーブデータ読み書き
//          （元は NSDictionary の -writeToFile:atomically: で旧 NeXT 形式の
//            プロパティリストを書いていた。移植後は XML plist に統一する）
//  移植元：source/TYArrayValue.m / source/TYLoopValue.m が NSKeyedArchiver 経由で
//          間接的に使っていた NSDictionary のファイル保存経路
//
//  Containers.h の宣言（Dictionary::dictionaryWithContentsOfFile /
//  Dictionary::writeToFile）はここで定義する。Containers.h → Plist.h の循環を
//  避けるため、定義だけを別の翻訳単位に置いている（ContainersIO.h 参照）。
// =============================================================================
#include "foundation/ContainersIO.h"

#include <string>

#include "foundation/Containers.h"
#include "foundation/Data.h"
#include "foundation/FileManager.h"
#include "foundation/Plist.h"

namespace ty {

// 原 +dictionaryWithContentsOfFile:
// 読めない／辞書でない場合は空の辞書を返す（原実装の nil 相当）。
Dictionary Dictionary::dictionaryWithContentsOfFile(const std::string& path) {
    // メンバ名と自由関数名が同じため、名前空間修飾で自由関数を呼ぶ
    return ::ty::dictionaryWithContentsOfFile(path);
}

// 原 -writeToFile:atomically:
bool Dictionary::writeToFile(const std::string& path, bool atomically) const {
    const std::string text = ::ty::plistToString(Value(*this));
    const Data data(text.data(), text.size());
    return file::writeData(data, path, atomically);
}

}  // namespace ty
