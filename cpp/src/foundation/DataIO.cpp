// =============================================================================
//  ty/foundation/DataIO.cpp
//  Data のファイル入出力（原ファイル：source/TY_NSDataAddtion.m の NSData 拡張、
//  source/TYSarArchiver.m の +dataWithContentsOfFile: 使用箇所）。
//
//  Data.h はヘッダオンリーだが、この 2 つだけはファイルシステムに触るため
//  .cpp に分離する（ガイド §2 の「1 クラス 1 ファイル」に対応する分割）。
//  実体は ty::file（FileManager.cpp）へ委譲し、パス変換や原子的書き込みの
//  実装を 1 箇所に集約する。
//
//  Copyright (c) 2004-2006 toveta / CCScripter (BSD License) を引き継ぐ。
// =============================================================================
#include <string>

#include "foundation/Data.h"
#include "foundation/FileManager.h"

namespace ty {

// 原 +dataWithContentsOfFile:
//  読み込みに失敗した場合（存在しない／開けない）は「未設定の Data」を返す。
//  原コードの nil 判定（if (!data) ...）は isNone() で置き換えられる。
//  空ファイルのときは長さ 0 だが isNone() == false の Data を返す。
Data Data::withContentsOfFile(const std::string& path) {
    return file::readData(path);
}

// 原 -writeToFile:atomically:
//  atomically が真なら同階層の一時ファイルへ書いてから置き換える
//  （Windows でも rename が通るよう、FileManager 側で宛先を削除して再試行する）。
//  親ディレクトリが無ければ作成する。失敗時は false。
bool Data::writeToFile(const std::string& path, bool atomically) const {
    return file::writeData(*this, path, atomically);
}

}  // namespace ty
