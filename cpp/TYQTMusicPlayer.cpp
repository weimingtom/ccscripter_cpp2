// =============================================================================
//  ty/TYQTMusicPlayer.cpp
//  移植元：source/TYQTMusicPlayer.m
//
//  TYQTMusicPlayer.m
//  Tukuyomi
//
//  Created by toveta on Thu Aug 29 2002.
//  Copyright (c) 2002 toveta All rights reserved.
// =============================================================================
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
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
// -----------------------------------------------------------------------------
//  移植メモ
//
//  * 原実装は NSView で QuickTime の Movie ハンドル（GetMovieDuration /
//    StartMovie / StopMovie / SetMovieVolume …）を直接叩いていた。移植後は
//    ty/platform/Movie.h の MoviePlayer に閉じ込め、このクラスは
//    「ムービーの再生状態・音量・ループモード」の管理だけを行う。
//
//  * 原 +initialize の EnterMovies()（QuickTime ムービーツールボックスの初期化）に
//    相当する処理は initializeMovieToolbox()。実バックエンドは
//    makeNullMoviePlayer() 側で自前の初期化を行う。
//
//  * 原実装の performSelector:@selector(start:) ... afterDelay:
//    （ループ再生のための再スタート予約）は performLater / cancelPerformRequests で
//    置き換えた（移植ガイド §6.5）。
//
//  * -volume が fvolume / 100 を返すのは原実装のまま
//    （-setVolume: は fvolume * 100 を QuickTime へ渡す。対称ではない）。

#include "TYQTMusicPlayer.h"

#include <string>
#include <utility>

#include "foundation/Log.h"
#include "foundation/Scheduler.h"
#include "platform/Movie.h"

namespace ty {

namespace {

// 原 +initialize:
//   「we must initialize the movie toolbox before calling any of it's functions」
//   → EnterMovies() を 1 度だけ呼んでいた。
// 移植後は QuickTime が無いので、バックエンド初期化の済んだことだけを記録する
// （実バックエンドは makeNullMoviePlayer() を置き換える際にここで初期化する）。
void initializeMovieToolbox() {
    static bool initialized = false;
    if (initialized) {
        return;
    }
    initialized = true;
    ty::log("TYQTMusicPlayer: movie backend initialized", LogLevel::Debug);
}

}  // namespace

// 原 -initWithFrame:NSZeroRect
TYQTMusicPlayer::TYQTMusicPlayer() : TYQTMusicPlayer(zeroRect()) {}

// 原 - (id)initWithFrame:(NSRect)aFrame
TYQTMusicPlayer::TYQTMusicPlayer(Rect aFrame) : View(aFrame) {
    initializeMovieToolbox();

    // 原: fvolume = 1.0; loopMode = NSQTMovieNormalPlayback;
    fvolume = 1.0f;
    loopMode_ = MovieLoopMode::NormalPlayback;
    isPlaying_ = false;
}

// 原 -(void)dealloc（movie を release していた。再生は止めない）
TYQTMusicPlayer::~TYQTMusicPlayer() {
    // 予約済みの start: は this を掴んでいるので、破棄前に必ず取り消す。
    cancelPerformRequests(this);
    isPlaying_ = false;
    movie.reset();
}

// 原 - (void)setMovie:(NSMovie*)aMovie
void TYQTMusicPlayer::setMovie(Ptr<MoviePlayer> aMovie) {
    // 原: [self stop:nil]; if(movie) [movie release]; movie = [aMovie retain];
    stop(nullptr);
    movie = std::move(aMovie);
}

// 原 - (void)start:(id)sender
void TYQTMusicPlayer::start(Object* sender) {
    (void)sender;

    if (movie) {
        if (loopMode_ == MovieLoopMode::LoopingPlayback) {
            // 原:
            //   [self performSelector:@selector(start:) withObject:nil
            //              afterDelay:GetMovieDuration(qtmovie) / GetMovieTimeScale(qtmovie)];
            // QuickTime の duration / timescale は秒になるので、そのまま遅延秒として使う。
            const double delay = movie->duration();
            if (delay > 0.0) {
                performLater(this, delay, [this] { start(nullptr); });
            }
        }
        // 原: GoToBeginningOfMovie(qtmovie); StartMovie(qtmovie);
        movie->gotoBeginning();
        movie->play();
        isPlaying_ = true;
    }
}

// 原 - (void)stop:(id)sender
void TYQTMusicPlayer::stop(Object* sender) {
    (void)sender;

    if (movie) {
        movie->stop();
    }

    // 原:
    //   [NSObject cancelPreviousPerformRequestsWithTarget:self
    //                                           selector:@selector(start:)
    //                                             object:nil];
    cancelPerformRequests(this);

    isPlaying_ = false;
}

// 原 - (BOOL)isPlaying
//   原: isPlaying = (movie && isPlaying && !IsMovieDone(qtmovie));
bool TYQTMusicPlayer::isPlaying() const {
    TYQTMusicPlayer* self = const_cast<TYQTMusicPlayer*>(this);
    self->isPlaying_ = (movie && isPlaying_ && !movie->isFinished());

    return isPlaying_;
}

// 原 - (void)gotoBeginning:(id)sender
void TYQTMusicPlayer::gotoBeginning(Object* sender) {
    (void)sender;

    if (movie) {
        movie->gotoBeginning();
    }
}

// 原 - (void)setVolume:(float)volume
void TYQTMusicPlayer::setVolume(float volume) {
    fvolume = volume;
    if (movie) {
        // 原: SetMovieVolume(qtmovie, fvolume * 100);
        movie->setVolume(fvolume * 100.0f);
    }
}

// 原 - (float)volume
//   原実装のまま fvolume / 100 を返す（-setVolume: と対称ではない）。
float TYQTMusicPlayer::volume() const { return fvolume / 100.0f; }

// 原 - (void)setLoopMode:(NSQTMovieLoopMode)mode
void TYQTMusicPlayer::setLoopMode(MovieLoopMode mode) { loopMode_ = mode; }

// 原 - (NSQTMovieLoopMode)loopMode
MovieLoopMode TYQTMusicPlayer::loopMode() const { return loopMode_; }

// 原 - (void)showController:(BOOL)show adjustingSize:(BOOL)adjustSize
//   無頭バックエンドにはムービーコントローラが無いので何もしない
//   （原実装も「do nothing」）。
void TYQTMusicPlayer::showController(bool show, bool adjustSize) {
    (void)show;
    (void)adjustSize;
}

// 原 - (void)setEditable:(BOOL)editable
//   原実装も「do nothing」。
void TYQTMusicPlayer::setEditable(bool editable) { (void)editable; }

}  // namespace ty
