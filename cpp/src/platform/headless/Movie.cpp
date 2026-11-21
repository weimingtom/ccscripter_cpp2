// =============================================================================
//  ty/platform/headless/Movie.cpp
//  QuickTime（NSMovie / NSMovieView）相当の無頭実装（makeNullMoviePlayer）。
//
//  元実装は source/TYQTMusicPlayer.m で、
//      GoToBeginningOfMovie(qtmovie);
//      StartMovie(qtmovie);
//      StopMovie(qtmovie);
//      SetMovieVolume(qtmovie, ...);
//  と QuickTime に再生を任せていた。無頭バックエンドには映像出力が無いため、
//  「開いているパス・再生状態・ループモード・音量・再生位置」だけを保持する。
//  movieSize()/duration()/currentTime() は情報源が無いので 0 を返す。
//
//  Original: Copyright (c) 2001-2003 toveta. All rights reserved.
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the BSD-style license conditions of
//  the original CCScripter / Tukuyomi distribution are met.
// =============================================================================
#include <string>

#include "platform/Movie.h"

namespace ty {

namespace {

// NSMovie + QuickTime の代わりに状態だけを保持する無頭プレイヤー。
// 例外は投げない（失敗は戻り値で通知する）。
class NullMoviePlayer : public MoviePlayer {
public:
    NullMoviePlayer() = default;

    std::string className() const override { return "NullMoviePlayer"; }

    // 原 -initWithURL:byReference:。- (id)init... の「失敗したら nil」を
    // bool で表し、空パスは失敗として扱う（既存の状態は変更しない）。
    bool open(const std::string& path) override {
        if (path.empty()) {
            return false;
        }
        path_ = path;
        isPlaying_ = false;
        isFinished_ = false;
        currentTime_ = 0.0;
        finishNotified_ = false;
        return true;
    }

    // 原 -start:。GoToBeginningOfMovie してから StartMovie する流れを再現する。
    // ムービーが開かれていない場合は何もしない（原 -start: の if(movie) 相当）。
    void play() override {
        if (path_.empty()) {
            return;
        }
        currentTime_ = 0.0;
        isFinished_ = false;
        isPlaying_ = true;
        finishNotified_ = false;
    }

    // 原 -stop:。
    // 再生フラグを落とし、再生中だった場合のみ完了ハンドラ
    // （原 -movie:didFinishPlaying: 相当）を 1 回だけ呼ぶ。
    // 停止していない（= 再生していない）ムービーに対しては通知しない。
    void stop() override {
        const bool wasPlaying = isPlaying_;
        isPlaying_ = false;
        if (!wasPlaying) {
            return;
        }
        // 停止要求で再生が終わったものとして扱う（無頭では終端検出が無いため）。
        isFinished_ = true;
        if (finish_ && !finishNotified_) {
            finishNotified_ = true;
            finish_();
        }
    }

    // 原 GoToBeginningOfMovie。
    // 再生位置を先頭へ戻す。再生中かどうかは変えない（QuickTime も同様）。
    void gotoBeginning() override {
        currentTime_ = 0.0;
        isFinished_ = false;
    }

    bool isPlaying() const override { return isPlaying_; }
    bool isFinished() const override { return isFinished_; }

    // 原 SetMovieVolume / GetMovieVolume（0.0〜1.0。値はそのまま保持する）。
    void setVolume(float volume) override { volume_ = volume; }
    float volume() const override { return volume_; }

    // 原 GetMovieNaturalBoundsRect / GetMovieDuration / GetMovieTime。
    // 無頭では情報源が無いため 0 を返す。
    Size movieSize() const override { return Size{0.0, 0.0}; }
    double duration() const override { return 0.0; }
    double currentTime() const override { return currentTime_; }

private:
    float volume_ = 1.0f;
    bool isPlaying_ = false;
    bool isFinished_ = false;
    double currentTime_ = 0.0;
    bool finishNotified_ = false;
};

}  // namespace

// 無頭ムービープレイヤーのファクトリ。
Ptr<MoviePlayer> makeNullMoviePlayer() {
    return make<NullMoviePlayer>();
}

}  // namespace ty
