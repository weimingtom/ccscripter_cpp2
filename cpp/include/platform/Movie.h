// =============================================================================
//  ty/platform/Movie.h
//  QuickTime（NSMovie / NSMovieView）相当の動画再生インターフェース。
// =============================================================================
#ifndef TY_PLATFORM_MOVIE_H
#define TY_PLATFORM_MOVIE_H

#include <functional>
#include <string>

#include "foundation/Object.h"
#include "foundation/Types.h"

namespace ty {

// NSQTMovieLoopMode 相当
enum class MovieLoopMode {
    NormalPlayback,          // NSQTMovieNormalPlayback
    LoopingPlayback,         // NSQTMovieLoopingPlayback
    PalindromeLoopingPlayback,
};

class MoviePlayer : public Object {
public:
    ~MoviePlayer() override = default;

    std::string className() const override { return "MoviePlayer"; }

    virtual bool open(const std::string& path) = 0;
    virtual void play() = 0;
    virtual void stop() = 0;
    virtual void gotoBeginning() = 0;
    virtual bool isPlaying() const = 0;
    virtual bool isFinished() const = 0;

    virtual void setVolume(float volume) = 0;
    virtual float volume() const = 0;
    virtual void setLoopMode(MovieLoopMode mode) { loopMode_ = mode; }
    virtual MovieLoopMode loopMode() const { return loopMode_; }

    virtual Size movieSize() const { return Size{0.0, 0.0}; }
    virtual double duration() const { return 0.0; }
    virtual double currentTime() const { return 0.0; }

    virtual void setFinishHandler(std::function<void()> handler) { finish_ = std::move(handler); }
    virtual const std::string& moviePath() const { return path_; }

protected:
    MovieLoopMode loopMode_ = MovieLoopMode::NormalPlayback;
    std::function<void()> finish_;
    std::string path_;
};

// 無頭実装（再生せず状態のみ保持）
Ptr<MoviePlayer> makeNullMoviePlayer();

}  // namespace ty

#endif  // TY_PLATFORM_MOVIE_H
