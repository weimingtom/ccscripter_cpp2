// =============================================================================
//  ty/TYQTMPController.cpp
//  移植元：source/TYQTMPController.m
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  原実装（source/TYQTMPController.m）は 21 行のサンプルコントローラで、
//  applicationDidFinishLaunching: で TYQTMusicPlayer を作り、ハードコードされた
//  ムービーをループ再生するだけだった（製品版では未使用）。
// =============================================================================
//  移植メモ
//
//  * 原 IBOutlet NSMovieView *MovieViewObject は nib の代わりに MoviePlayer として
//    保持する（ヘッダの宣言どおり）。
//  * 原実装は NSMovie（QuickTime）を直接作っていた。移植後は
//    ty/platform/Movie.h の makeNullMoviePlayer() でバックエンドのプレイヤーを得る。
//  * 原実装はローカルの player を解放せずリークさせていた（再生を継続させるため）。
//    移植後はムービーの再生状態を MovieViewObject（MoviePlayer）が保持するので、
//    ビューである TYQTMusicPlayer は関数を抜ける時点で破棄してよい
//    （TYQTMusicPlayer のデストラクタは再生を止めない）。
// =============================================================================
#include "TYQTMPController.h"

#include "TYQTMusicPlayer.h"
#include "foundation/Log.h"
#include "platform/Movie.h"

namespace ty {

namespace {

// 原実装がハードコードしていたサンプルムービーのパス。
constexpr char SAMPLE_MOVIE_PATH[] = "/Users/shohei/SimpleCocoaMovie/MovieFile.mov";

}  // namespace

// 原 - (void)applicationDidFinishLaunching:(NSNotification*)aNote
void TYQTMPController::applicationDidFinishLaunching(Notification* aNote) {
    (void)aNote;

    // 原: aMovie = [[NSMovie alloc] initWithURL:[NSURL fileURLWithPath:...]
    //                               byReference:YES];
    Ptr<MoviePlayer> aMovie = makeNullMoviePlayer();
    if (!aMovie) {
        ty::log("TYQTMPController: movie backend is not available", LogLevel::Warning);
        return;
    }
    if (!aMovie->open(SAMPLE_MOVIE_PATH)) {
        ty::log(std::string("TYQTMPController: can't open movie = ") + SAMPLE_MOVIE_PATH,
                LogLevel::Warning);
        return;
    }

    // 原: [MovieViewObject setMovie:aMovie];（nib の IBOutlet。ここでは保持のみ）
    MovieViewObject = aMovie;

    // 原:
    //   player = [[TYQTMusicPlayer alloc] initWithFrame:NSZeroRect];
    //   [player setMovie:aMovie];
    //   [player setLoopMode:NSQTMovieLoopingPlayback];
    //   [player start:nil];
    Ptr<TYQTMusicPlayer> player = make<TYQTMusicPlayer>(zeroRect());
    player->setMovie(aMovie);
    player->setLoopMode(MovieLoopMode::LoopingPlayback);
    player->start(nullptr);
}

}  // namespace ty
