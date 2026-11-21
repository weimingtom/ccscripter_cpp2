// =============================================================================
//  ty/platform/headless/Audio.cpp
//  NSSound / QuickTime 音楽再生相当の無頭実装（makeNullAudioPlayer）。
//
//  元実装は source/TYSoundController.m で、WAVE を AIFF へ変換したデータから
//      playSound = [[[NSSound alloc] initWithData:data] retain];
//      [playSound play] / [playSound stop] / [playSound setVolume:]
//  と NSSound に再生を任せていた。無頭バックエンドには音声出力デバイスが無いため、
//  「再生状態・ループ・音量・最後に要求されたパス／データ」だけを保持する。
//  デコード（WAVE/AIFF/Ogg）は移植コード側の責務のままで、ここでは扱わない。
//
//  Original: Copyright (c) 2001-2003 toveta. All rights reserved.
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the BSD-style license conditions of
//  the original CCScripter / Tukuyomi distribution are met.
// =============================================================================
#include <string>

#include "platform/Audio.h"

namespace ty {

namespace {

// NSSound の代わりに状態だけを保持する無頭プレイヤー。
// 例外は投げない（失敗は戻り値で通知する）。
class NullAudioPlayer : public AudioPlayer {
public:
    NullAudioPlayer() = default;

    std::string className() const override { return "NullAudioPlayer"; }

    // 原 -initWithResource:loop:volume: + -play。
    // パスが空なら「再生できなかった」として false を返す（NSSound の
    // -play が NO を返すケースに相当）。
    bool playFile(const std::string& path, bool loop, float volume) override {
        if (path.empty()) {
            isPlaying_ = false;
            return false;
        }
        lastPath_ = path;
        lastData_ = Data();
        loop_ = loop;
        volume_ = volume;
        finishNotified_ = false;
        isPlaying_ = true;
        return true;
    }

    // 原 [[NSSound alloc] initWithData:data] + -play。
    // データ長 0 は再生不可（false）。
    bool playData(const Data& data, bool loop, float volume) override {
        if (data.length() == 0) {
            isPlaying_ = false;
            return false;
        }
        lastData_ = data;
        lastPath_.clear();
        loop_ = loop;
        volume_ = volume;
        finishNotified_ = false;
        isPlaying_ = true;
        return true;
    }

    // 原 -stop。
    // 再生フラグを落とし、完了ハンドラ（原 -sound:didFinishPlaying: 相当）を
    // 1 回だけ呼ぶ。同一の再生に対して二重に呼ばないよう
    // finishNotified_ で抑止する（次に play されると再び通知可能になる）。
    void stop() override {
        isPlaying_ = false;
        if (finish_ && !finishNotified_) {
            finishNotified_ = true;
            finish_();
        }
    }

    bool isPlaying() const override { return isPlaying_; }

    // 原 -pause / -resume。無頭では音声を止めないので再生フラグは維持する。
    void pause() override {}
    void resume() override {}

    // 原 -setVolume: / -volume（0.0〜1.0。値はそのまま保持する）。
    void setVolume(float volume) override { volume_ = volume; }
    float volume() const override { return volume_; }

    // 原 -duration / -currentTime。無頭では長さ情報を持たない。
    double duration() const override { return 0.0; }
    double currentTime() const override { return 0.0; }

private:
    std::string lastPath_;  // 最後に再生要求されたパス
    Data lastData_;         // 最後に再生要求されたデータ
    float volume_ = 1.0f;
    bool isPlaying_ = false;
    bool finishNotified_ = false;
};

}  // namespace

// 無頭オーディオプレイヤーのファクトリ。
Ptr<AudioPlayer> makeNullAudioPlayer() {
    return make<NullAudioPlayer>();
}

}  // namespace ty
