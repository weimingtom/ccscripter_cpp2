// =============================================================================
//  ty/platform/Audio.h
//  NSSound / QuickTime / libsndfile 相当の音声再生インターフェース。
//  デコード（WAVE/AIFF/Ogg）は移植コード側、再生はバックエンド側の責務。
// =============================================================================
#ifndef TY_PLATFORM_AUDIO_H
#define TY_PLATFORM_AUDIO_H

#include <functional>
#include <string>

#include "foundation/Data.h"
#include "foundation/Object.h"

namespace ty {

class AudioPlayer : public Object {
public:
    ~AudioPlayer() override = default;

    std::string className() const override { return "AudioPlayer"; }

    // 原 -play: / -stop / -isPlaying / -setVolume:
    virtual bool playFile(const std::string& path, bool loop, float volume) = 0;
    virtual bool playData(const Data& data, bool loop, float volume) = 0;
    virtual void stop() = 0;
    virtual bool isPlaying() const = 0;
    virtual void pause() {}
    virtual void resume() {}
    virtual void setVolume(float volume) = 0;
    virtual float volume() const = 0;
    virtual void setLoop(bool loop) { loop_ = loop; }
    virtual bool loop() const { return loop_; }
    virtual double duration() const { return 0.0; }
    virtual double currentTime() const { return 0.0; }
    virtual void setCurrentTime(double) {}
    // 再生完了コールバック（無頭では即時 or 未使用）
    virtual void setFinishHandler(std::function<void()> handler) { finish_ = std::move(handler); }

protected:
    bool loop_ = false;
    std::function<void()> finish_;
};

// 無頭実装（再生はせず状態のみ保持。テストで検証可能）
Ptr<AudioPlayer> makeNullAudioPlayer();

}  // namespace ty

#endif  // TY_PLATFORM_AUDIO_H
