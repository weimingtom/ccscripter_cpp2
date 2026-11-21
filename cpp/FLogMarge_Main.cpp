// =============================================================================
//  ty/tools/FLogMarge_Main.cpp
//  移植元：source/FLogMarge_Main.m
//
//  usage.. FLogMarge file1 file2 margeFile
//  NScripter のファイルアクセスログ（既読ログ）をマージする。
// =============================================================================
#include <cstdio>
#include <string>

#include "Foundation.h"
#include "TYFileLog.h"

int main(int argc, const char* argv[]) {
    if (argc < 4) {
        std::fprintf(stderr, "usage.. FLogMarge file1 file2 margeFile\n");
        return -1;
    }

    const std::string path1 = argv[1];
    const std::string path2 = argv[2];
    const std::string path3 = argv[3];

    ty::TYFileLog log1(path1);
    ty::TYFileLog log2(path2);

    log1.addTYFileLog(&log2);

    if (!log1.writeToFile(path3)) {
        std::fprintf(stderr, "FLogMarge: failed to write %s\n", path3.c_str());
        return 1;
    }
    return 0;
}
