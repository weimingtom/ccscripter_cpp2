// =============================================================================
//  ty/tools/WaveBooster_Main.cpp
//  移植元：source/WaveBooster_Main.m
//
//  usage.. WaveBooster volume infile outfile
//  Wave サウンドファイルのボリュームを増減させたファイルを書き出す。
//  ただし、増幅させた場合のオーバーフローチェックは行っていない。
// =============================================================================
#include <cstdio>
#include <cstdlib>
#include <string>

#include "Foundation.h"
#include "TYWaveBooster.h"

int main(int argc, const char* argv[]) {
    if (argc < 4) {
        std::printf("usage.. WaveBooster volume infile outfile\n");
        return -1;
    }

    const int volume = std::atoi(argv[1]);

    const std::string inPath = ty::expandingTildeInPath(argv[2]);
    const std::string outPath = argv[3];

    const ty::Data waveData = ty::Data::withContentsOfFile(inPath);
    if (waveData.isNone()) {
        std::fprintf(stderr, "WaveBooster: cannot read %s\n", inPath.c_str());
        return 1;
    }

    const ty::Data convData = ty::TYWaveBoost(waveData, volume);
    if (convData.length() == 0) {
        std::fprintf(stderr, "WaveBooster: unsupported wave data\n");
        return 1;
    }

    if (!convData.writeToFile(outPath, false)) {
        std::fprintf(stderr, "WaveBooster: failed to write %s\n", outPath.c_str());
        return 1;
    }
    return 0;
}
