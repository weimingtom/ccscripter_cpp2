// =============================================================================
//  ty/foundation/ContainersIO.h
//  Dictionary のファイル入出力（原 -dictionaryWithContentsOfFile: /
//  -writeToFile:atomically:）の「置き場所」を示すためのドキュメント用ヘッダ。
//
//  なぜこのヘッダがあるか:
//    Containers.h は Array / Dictionary / Set / Value が相互再帰するため
//    1 ファイルにまとめられている。一方、Dictionary のファイル入出力は
//    XML プロパティリスト（Plist.h の実装）に依存する。Containers.h から
//    Plist.h をインクルードすると
//        Containers.h → Plist.h → Containers.h
//    の循環になるため、実装（定義）だけを Plist.cpp とは別の
//    src/foundation/ContainersIO.cpp へ追い出している。
//
//  宣言は Containers.h 側にあり、このヘッダは宣言を持たない（空）。
//  実装している関数は次の 2 つ（どちらも Containers.h で宣言済み）:
//    Dictionary Dictionary::dictionaryWithContentsOfFile(const std::string& path);
//    bool Dictionary::writeToFile(const std::string& path, bool atomically) const;
//
//  含めなくてもビルドは通るが、実装の所在を明示するために
//  ContainersIO.cpp からインクルードしている。
// =============================================================================
#ifndef TY_FOUNDATION_CONTAINERSIO_H
#define TY_FOUNDATION_CONTAINERSIO_H

// 宣言は ty/foundation/Containers.h にある（本ヘッダは意図的に空）。

#endif  // TY_FOUNDATION_CONTAINERSIO_H
