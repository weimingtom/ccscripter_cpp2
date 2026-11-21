// =============================================================================
//  ty/TYSoundController.cpp
//  移植元：source/TYSoundController.m
//
//  TYSoundController.m
//  Tukuyomi
//
//  Created by toveta on Sun Oct 07 2001.
//  Copyright (c) 2001 toveta. All rights reserved.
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
// -----------------------------------------------------------------------------
//  移植メモ
//
//  * 原実装は NSSound を 1 つ保持し、WAVE を TYWave2Aiff で音量スケーリングしつつ
//    AIFF へ変換してから -initWithData: していた。移植後は
//      「データを保持する NSSound 相当（SoundDataPlayer）」
//    を AudioPlayer（ty/platform/Audio.h）の実装として用意し、実際の発音だけを
//    バックエンドへ委譲する。これで音量・ループ・再生状態の管理は元実装のまま。
//
//  * 原実装は NSDistributedNotificationCenter で TYSoundStartNotification /
//    TYSoundFinishNotification を投げていた。移植後は
//    NotificationCenter::distributedCenter()（プロセス内）へ送る。
//    （移植ガイド §11-6：分散通知はプロセス内通知に退化する）
//
//  * ダイレクトウェーブのチャンネル管理（DIRECT_WAVE_MAX = 51、
//    DIRECT_WAVE_REPLAY = 50、usingDirectWaveCannelSet）は元実装では
//    TYMainController::playWaveChannel:path:loop: が持っていた。このクラスは
//    「1 チャンネル分の音」（原 TYSoundController）であり、チャンネル表は
//    TYMainController 側の責務のままである。
//
//  * 音声バックエンドの差し替え点は createAudioPlayerBackend()。
// -----------------------------------------------------------------------------
#include "TYSoundController.h"

#include <string>
#include <utility>

#include "TYResourceServer.h"
#include "TYWave2Aiff.h"
#include "foundation/Log.h"
#include "foundation/Notification.h"
#include "platform/Audio.h"

namespace ty {

// 原 NSString* const TYSoundStartNotification / TYSoundFinishNotification
const std::string TYSoundStartNotification = "TYSoundStartNotification";
const std::string TYSoundFinishNotification = "TYSoundFinishNotification";

namespace {

// =============================================================================
//  音声バックエンドの取得（差し替え点）
//
//  実バックエンド（CoreAudio / SDL_mixer / WASAPI 等）を積む場合は、この関数が
//  その AudioPlayer を返すようにする。既定は無頭実装で、状態だけを保持する。
// =============================================================================
Ptr<AudioPlayer> createAudioPlayerBackend() { return makeNullAudioPlayer(); }

// =============================================================================
//  SoundDataPlayer : 原 NSSound の移植
//
//  原実装は
//      playSound = [[[NSSound alloc] initWithData:data] retain];
//  のように「デコード済みデータを保持するプレイヤー」を作り、-play / -stop /
//  -isPlaying / -volume をそれに委譲していた。AudioPlayer はパス／データを都度
//  渡すインタフェースなので、データ保持の役割をこのクラスで受け持つ。
// =============================================================================
class SoundDataPlayer : public AudioPlayer {
public:
    explicit SoundDataPlayer(Ptr<AudioPlayer> output) : output_(std::move(output)) {}

    std::string className() const override { return "SoundDataPlayer"; }

    // 原 -[NSSound initWithData:]
    void setSoundData(const Data& data, bool loop, float volume) {
        data_ = data;
        loop_ = loop;
        volume_ = volume;
    }

    const Data& soundData() const { return data_; }

    // 原 -[NSSound play]
    bool play() {
        if (!output_) {
            return false;
        }
        return output_->playData(data_, loop_, volume_);
    }

    // --- AudioPlayer ---------------------------------------------------------
    // 原 NSSound はデータ保持型なので、ここではパスを使わず保持データを鳴らす。
    bool playFile(const std::string& path, bool loop, float volume) override {
        (void)path;
        loop_ = loop;
        volume_ = volume;
        return play();
    }

    bool playData(const Data& data, bool loop, float volume) override {
        data_ = data;
        loop_ = loop;
        volume_ = volume;
        return play();
    }

    void stop() override {
        if (output_) {
            output_->stop();
        }
    }

    bool isPlaying() const override { return output_ && output_->isPlaying(); }

    void pause() override {
        if (output_) {
            output_->pause();
        }
    }

    void resume() override {
        if (output_) {
            output_->resume();
        }
    }

    // 音量はデコード時にデータへ焼き込まれるため既定は 1.0。
    void setVolume(float volume) override {
        volume_ = volume;
        if (output_) {
            output_->setVolume(volume);
        }
    }

    // 原 NSSound と同じく、このオブジェクトが要求した状態を返す。
    // 実際の発音は play()/playData() でバックエンドへ同じ値を渡している。
    float volume() const override { return volume_; }

    void setLoop(bool loop) override {
        loop_ = loop;
        if (output_) {
            output_->setLoop(loop);
        }
    }

    bool loop() const override { return loop_; }

    double duration() const override { return output_ ? output_->duration() : 0.0; }
    double currentTime() const override { return output_ ? output_->currentTime() : 0.0; }

    void setCurrentTime(double time) override {
        if (output_) {
            output_->setCurrentTime(time);
        }
    }

    void setFinishHandler(std::function<void()> handler) override {
        if (output_) {
            output_->setFinishHandler(std::move(handler));
        }
    }

private:
    Ptr<AudioPlayer> output_;  // 実際に音を出すバックエンド
    Data data_;                // デコード済み AIFF データ（原 NSSound が保持していた）
    float volume_ = 1.0f;
};

// playSound が SoundDataPlayer かどうか（原 NSSound 相当か）の判定。
SoundDataPlayer* soundDataPlayer(AudioPlayer* player) {
    return dynamic_cast<SoundDataPlayer*>(player);
}

}  // namespace

// =============================================================================
//  原 -(id)initWithResource:loop: / -(id)initWithResource:loop:volume:
//  （移植後は 1 つのコンストラクタに統合。volume 省略時は TYSOUND_VOLUME_MAX）
// =============================================================================
TYSoundController::TYSoundController(const std::string& path, bool aBool, int volume) {
    isLoop = aBool;

    if (volume > TYSOUND_VOLUME_MAX) {
        volume = TYSOUND_VOLUME_MAX;
    }
    if (volume < 0) {
        volume = 0;
    }

    // 原:
    //   data = TYWave2Aiff([[TYResourceServer sharedServer] getSoundData:path], volume);
    // 音量はデコード時に AIFF のサンプルへ焼き込まれる（原実装と同じ）。
    TYResourceServer* server = TYResourceServer::sharedServer();
    Data data = server ? TYWave2Aiff(server->getSoundData(path), volume) : Data();
    // TYVerifyAiff(data);  // 原実装ではコメントアウトされていた

    // 原:
    //   if(data)
    //       playSound = [[[[NSSound alloc] initWithData:data] retain] retain];
    //   （Mac OS X 10.3 の NSSound -stop が参照カウントを壊すバグの回避。
    //     移植後は Ptr による所有なので retain の多重化は不要）
    if (!data.isEmpty()) {
        Ptr<SoundDataPlayer> player = make<SoundDataPlayer>(createAudioPlayerBackend());
        // 音量はデータへ焼き込み済みなので、プレイヤー側は既定音量で鳴らす。
        player->setSoundData(data, isLoop, 1.0f);
        playSound = player;
    }

    // 原 [playSound setDelegate:self];（nil へのメッセージは無効なので同義）
    if (playSound) {
        // 原 -sound:didFinishPlaying: は「ループなら再演奏」していたが、移植後は
        // ループをバックエンド（playData の loop 引数）へ委ねる。よって終了通知では
        // 再演奏せず、完了通知の送出だけを行う。
        playSound->setFinishHandler([this] { soundDidFinishPlaying(playSound.get(), false); });
    }

    soundPath = path;
}

// 原 -dealloc
TYSoundController::~TYSoundController() {
    if (playSound) {
        // 終了ハンドラは this を掴んでいるので、必ず先に外してから止める。
        playSound->setFinishHandler(nullptr);
        playSound->stop();
    }

    isLoop = false;
    soundPath.clear();
}

// 原 -(void)play
void TYSoundController::play() {
    // 原:
    //   if(postingNotification && (!isLoop) && playSound)
    //       [[NSDistributedNotificationCenter defaultCenter]
    //           postNotificationName:TYSoundStartNotification object:nil];
    if (postingNotification && (!isLoop) && playSound) {
        NotificationCenter::distributedCenter().postNotificationName(TYSoundStartNotification,
                                                                     nullptr);
    }

    // 原 aBool = [playSound play];
    bool aBool = false;
    if (playSound) {
        if (SoundDataPlayer* player = soundDataPlayer(playSound.get())) {
            aBool = player->play();
        } else {
            aBool = playSound->playFile(soundPath, isLoop, playSound->volume());
        }
    }

    if (!aBool) {
        ty::log("can't play wave file. path=" + soundPath, LogLevel::Warning);
    }
}

// 原 -(void)setPostingNotification:(BOOL)aBool
void TYSoundController::setPostingNotification(bool aBool) { postingNotification = aBool; }

// 原 -(NSString*)soundPathIfNeedPlayingAtLoad
//   ロード時に演奏中だった場合のパスを返す（原 nil は空文字列で表す）。
std::string TYSoundController::soundPathIfNeedPlayingAtLoad() const {
    if (playSound) {
        if (playSound->isPlaying() && isLoop) {
            return soundPath;
        }
    }

    return std::string();
}

// 原 -(void)stop
void TYSoundController::stop() {
    if (postingNotification && (!isLoop)) {
        NotificationCenter::distributedCenter().postNotificationName(TYSoundFinishNotification,
                                                                     nullptr);
    }

    // 原 [playSound stop];（nil へのメッセージは無効）
    if (playSound) {
        // バックエンドによっては停止時に終了ハンドラ（原 -sound:didFinishPlaying:）を
        // 呼ぶため、そのままだと TYSoundFinishNotification が二重に出る。
        // 明示的な停止では 1 回だけ通知するよう、停止の間だけハンドラを外す。
        playSound->setFinishHandler(nullptr);
        playSound->stop();
        playSound->setFinishHandler([this] { soundDidFinishPlaying(playSound.get(), false); });
    }
}

// 原 - (void)sound:(NSSound*)sound didFinishPlaying:(BOOL)aBool
//   サウンド演奏終了時の delegate。
void TYSoundController::soundDidFinishPlaying(AudioPlayer* sound, bool aBool) {
    if (aBool && isLoop) {
        // 原 [sound play];（ループ演奏の継続）
        bool started = false;
        if (SoundDataPlayer* player = soundDataPlayer(sound)) {
            started = player->play();
        } else if (sound != nullptr) {
            started = sound->playFile(soundPath, isLoop, sound->volume());
        }
        if (!started) {
            ty::log("can't replay looped wave file. path=" + soundPath, LogLevel::Warning);
        }
    } else {
        if (postingNotification) {
            NotificationCenter::distributedCenter().postNotificationName(TYSoundFinishNotification,
                                                                         nullptr);
        }
    }
}

}  // namespace ty
