// =============================================================================
//  ty/tools/GlovalMarge_Main.cpp
//  移植元：source/GlovalMarge_Main.m
//
//  usage.. GlovalMarge baseFile supportFile margeFile
//  グローバル変数を記録したファイルをマージする。
//  baseFile に記録された変数で 0（または空文字列）のものがあれば、
//  supportFile の内容で上書きする。
//
//  当然ながら、このツールによるデータの統合は機械的な作業であり、
//  スクリプトの内容によっては期待した動作をしない場合もあることをご了承下さい。
// =============================================================================
#include <cstdio>
#include <memory>
#include <string>

#include "Foundation.h"
#include "TYScripterValues.h"

int main(int argc, const char* argv[]) {
    if (argc < 4) {
        std::fprintf(stderr, "usage.. GlovalMarge baseFile supportFile margeFile\n");
        return -1;
    }

    const std::string path1 = argv[1];
    const std::string path2 = argv[2];
    const std::string path3 = argv[3];

    auto val1 = std::make_shared<ty::TYScripterValues>();
    auto val2 = std::make_shared<ty::TYScripterValues>();

    if (!val1->loadGlobalValues(path1)) {
        std::fprintf(stderr, "GlovalMarge: cannot read base file %s\n", path1.c_str());
        return 1;
    }
    if (!val2->loadGlobalValues(path2)) {
        std::fprintf(stderr, "GlovalMarge: cannot read support file %s\n", path2.c_str());
        return 1;
    }

    val1->margeGlobalValues(val2.get());

    if (!val1->saveGlobalValues(path3)) {
        std::fprintf(stderr, "GlovalMarge: failed to write %s\n", path3.c_str());
        return 1;
    }
    return 0;
}
