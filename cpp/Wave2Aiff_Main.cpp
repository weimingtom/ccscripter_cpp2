// =============================================================================
//  ty/tools/Wave2Aiff_Main.cpp
//  移植元：source/Wave2Aiff_Main.m
//
//  usage.. WAVE2AIFF volume infile outfile
//  Wave サウンドファイルのボリュームを増減させたファイルを AIFF 形式で書き出す。
//  ただし、増幅させた場合のオーバーフローチェックは行っていない。
// =============================================================================
#include <cstdio>
#include <cstdlib>
#include <string>

#include "Foundation.h"
#include "TYEnviroment.h"
#include "TYMiscUtil.h"
#include "TYWave2Aiff.h"

int main(int argc, const char* argv[]) {
    if (argc < 4) {
        std::printf("usage.. WAVE2AIFF volume infile outfile\n");
        return -1;
    }

    const int volume = std::atoi(argv[1]);

    const std::string inPath = ty::expandingTildeInPath(argv[2]);
    const std::string outPath = argv[3];

    const ty::Data waveData = ty::Data::withContentsOfFile(inPath);
    if (waveData.isNone()) {
        std::fprintf(stderr, "WAVE2AIFF: cannot read %s\n", inPath.c_str());
        return 1;
    }

    // 原実装と同じく、変換前に環境設定へ WaveExtra を指定する
    ty::TYEnviroment::setObject(ty::Value("WaveExtra"), ty::Value(ty::TYWaveExtraNameEnviroment));

    const ty::Data convData = ty::TYWave2Aiff(waveData, volume);
    if (convData.length() == 0) {
        std::fprintf(stderr, "WAVE2AIFF: unsupported wave data\n");
        return 1;
    }

    if (!convData.writeToFile(outPath, false)) {
        std::fprintf(stderr, "WAVE2AIFF: failed to write %s\n", outPath.c_str());
        return 1;
    }
    return 0;
}
