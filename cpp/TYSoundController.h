// =============================================================================
//  ty/TYSoundController.h
//  移植元：source/TYSoundController.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  原実装は NSSound を保持していた。移植後は AudioPlayer
//  （ty/platform/Audio.h）を保持する。デコード（TYWave2Aiff）は .cpp 側。
// =============================================================================
#ifndef TY_TYSOUNDCONTROLLER_H
#define TY_TYSOUNDCONTROLLER_H

#include <string>

#include "Foundation.h"

namespace ty {

inline constexpr int TYSOUND_VOLUME_MAX = 256;

// 効果音を扱うクラス。
class TYSoundController : public Object {
public:
    // 原 -initWithResource:loop: と -initWithResource:loop:volume: を 1 つに統合
    // （volume 省略時は TYSOUND_VOLUME_MAX）。
    explicit TYSoundController(const std::string& path, bool aBool,
                               int volume = TYSOUND_VOLUME_MAX);
    ~TYSoundController() override;

    std::string className() const override { return "TYSoundController"; }

    void play();
    void stop();
    void setPostingNotification(bool aBool);
    // ロード時に演奏中だった場合のパスを返す（原 nil は空文字列で表す）。
    std::string soundPathIfNeedPlayingAtLoad() const;

    // サウンド演奏終了時のdelegate（原 -sound:didFinishPlaying:）
    void soundDidFinishPlaying(AudioPlayer* sound, bool aBool);

protected:
    Ptr<AudioPlayer> playSound;
    std::string soundPath;
    bool isLoop = false;
    bool postingNotification = false;
};

// 原 NSDistributedNotificationCenter で送っていた通知。
// 移植後は NotificationCenter::distributedCenter()（プロセス内）で送る。
extern const std::string TYSoundStartNotification;
extern const std::string TYSoundFinishNotification;

}  // namespace ty

#endif  // TY_TYSOUNDCONTROLLER_H
