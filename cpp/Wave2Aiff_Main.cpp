//
//  Wave2Aiff_Main.m
//  Tukuyomi
//
//  Created by toveta on Wed Jul 03 2002.
//  Copyright (c) 2002 toveta All rights reserved.
//
/*
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY toveta ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL toveta OR CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
    * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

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
