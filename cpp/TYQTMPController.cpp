#include "TYQTMPController.h"
#include "TYQTMusicPlayer.h"
#include "foundation/Log.h"
#include "platform/Movie.h"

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
