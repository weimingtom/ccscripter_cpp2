// =============================================================================
//  ty/TYQTMusicPlayer.h
//  移植元：source/TYQTMusicPlayer.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  原実装は NSView で、`@protocol TYQTMusicPlayer` を実装しつつ QuickTime の
//  Movie ハンドルを直接叩いていた（+initialize で EnterMovies() を呼ぶなど）。
//
//  移植方針：
//    * QuickTime 依存は ty/platform/Movie.h の MoviePlayer に閉じ込める。
//    * 原 @protocol TYQTMusicPlayer は独立した C++ インターフェースとしては宣言せず
//      （クラス名と衝突するため）、その全メッセージを本クラスの public メソッドとして
//      保持する。C++ 側の受け手は MoviePlayer を使う。
//    * 原メンバ `Movie qtmovie` は MoviePlayer が内包するため削除した。
//    * +initialize（EnterMovies）に相当する処理は .cpp の makeNullMoviePlayer() 等が担う。
// =============================================================================
#ifndef TY_TYQTMUSICPLAYER_H
#define TY_TYQTMUSICPLAYER_H

#include <string>

#include "Foundation.h"

namespace ty {

class TYQTMusicPlayer : public View {
public:
    TYQTMusicPlayer();
    explicit TYQTMusicPlayer(Rect aFrame);
    ~TYQTMusicPlayer() override;

    std::string className() const override { return "TYQTMusicPlayer"; }

    // 原 -setMovie:（NSMovie* → MoviePlayer。所有は Ptr で共有）
    void setMovie(Ptr<MoviePlayer> aMovie);

    void start(Object* sender);
    void stop(Object* sender);
    bool isPlaying() const;

    void gotoBeginning(Object* sender);

    void setVolume(float volume);
    float volume() const;

    // 原 NSQTMovieLoopMode → MovieLoopMode
    void setLoopMode(MovieLoopMode mode);
    MovieLoopMode loopMode() const;

    void showController(bool show, bool adjustSize);  // do nothing
    void setEditable(bool editable);                  // do nothing

protected:
    Ptr<MoviePlayer> movie;
    float fvolume = 1.0f;
    // 原 NSQTMovieLoopMode loopMode;（同名メソッド -loopMode があるため改名）
    MovieLoopMode loopMode_ = MovieLoopMode::NormalPlayback;
    // 原 BOOL isPlaying;（同名メソッド -isPlaying があるため改名）
    bool isPlaying_ = false;
};

}  // namespace ty

#endif  // TY_TYQTMUSICPLAYER_H
