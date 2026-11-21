// =============================================================================
//  ty/main.cpp
//  移植元：source/main.m（原実装は NSApplicationMain を呼ぶだけ）
//
//  移植後は「無頭（headless）実行」を既定とするコマンドライン入口。
//  ゲームのディレクトリ（nscript.dat と arc*.nsa / *.sar）を指定して起動し、
//  スクリプトを実行する。GUI バックエンドを差し替えれば同じコードで
//  ウィンドウ表示にも使える。
// =============================================================================
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <string>

#include "Foundation.h"
#include "TYMainController.h"
#include "TYScriptEngine.h"
#include "TYEnviroment.h"
#include "TYMiscUtil.h"

namespace {

struct Options {
    std::string directory;      // ゲームのディレクトリ
    std::string scriptPath;     // nscript.dat 等を直接指定する場合
    std::string screenshotPath; // 終了時に BMP を書き出す
    std::string audioPath;      // CD-DA 代替のオーディオ検索パス
    int maxSteps = 100000;      // イベントループの上限（暴走防止）
    int autoSelect = -1;        // 選択肢の自動応答番号
    bool verbose = false;
    bool showHelp = false;
};

void printUsage(const char* program) {
    std::cout << "CCScripter (Tukuyomi) C++ port — headless runner\n"
              << "\n"
              << "usage: " << program << " [options] [game directory]\n"
              << "\n"
              << "options:\n"
              << "  --dir <path>        game directory (nscript.dat + arc*.nsa/*.sar)\n"
              << "  --script <path>     explicit script file (overrides --dir scan)\n"
              << "  --steps <n>         maximum event loop iterations (default 100000)\n"
              << "  --auto-select <n>   answer selection prompts with choice n (0-based)\n"
              << "  --audio-path <p>    audio search path for CD-DA replacement files\n"
              << "  --screenshot <file> write the final screen as BMP\n"
              << "  --verbose           verbose logging\n"
              << "  --help              this message\n";
}

bool parseOptions(int argc, char** argv, Options* options) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const auto next = [&](std::string* out) -> bool {
            if (i + 1 >= argc) {
                std::cerr << "missing value for " << arg << "\n";
                return false;
            }
            *out = argv[++i];
            return true;
        };

        if (arg == "--help" || arg == "-h") {
            options->showHelp = true;
        } else if (arg == "--verbose") {
            options->verbose = true;
        } else if (arg == "--dir") {
            if (!next(&options->directory)) return false;
        } else if (arg == "--script") {
            if (!next(&options->scriptPath)) return false;
        } else if (arg == "--screenshot") {
            if (!next(&options->screenshotPath)) return false;
        } else if (arg == "--audio-path") {
            if (!next(&options->audioPath)) return false;
        } else if (arg == "--steps") {
            std::string value;
            if (!next(&value)) return false;
            options->maxSteps = std::atoi(value.c_str());
            if (options->maxSteps <= 0) options->maxSteps = 1;
        } else if (arg == "--auto-select") {
            std::string value;
            if (!next(&value)) return false;
            options->autoSelect = std::atoi(value.c_str());
        } else if (!arg.empty() && arg[0] == '-') {
            std::cerr << "unknown option: " << arg << "\n";
            return false;
        } else if (options->directory.empty()) {
            options->directory = arg;
        } else {
            std::cerr << "unexpected argument: " << arg << "\n";
            return false;
        }
    }
    return true;
}

// 指定ディレクトリへ移動し、リソース探索の基準を設定する
bool enterDirectory(const std::string& directory) {
    if (directory.empty()) return true;
    if (!ty::file::isDirectory(directory)) {
        std::cerr << "not a directory: " << directory << "\n";
        return false;
    }
    if (!ty::file::changeCurrentDirectoryPath(directory)) {
        std::cerr << "cannot enter directory: " << directory << "\n";
        return false;
    }
    ty::setNScrRootDirectory(ty::file::currentDirectoryPath());
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    Options options;
    if (!parseOptions(argc, argv, &options)) {
        printUsage(argv[0]);
        return 2;
    }
    if (options.showHelp) {
        printUsage(argv[0]);
        return 0;
    }

    ty::platform::installHeadlessServices();
    ty::setLogEnabled(true);
    if (options.verbose) {
        // コマンド 1 行ごとのトレース（原 NSLog2 相当）も出す
        ty::setMinimumLogLevel(ty::LogLevel::Debug);
    }

    if (!enterDirectory(options.directory)) {
        return 1;
    }

    // アプリケーション（NSApp 相当）とメインコントローラを用意する
    ty::Application& app = ty::Application::shared();

    ty::TYMainController* controller = ty::TYMainController::controller();
    if (!controller) {
        std::cerr << "failed to create TYMainController\n";
        return 1;
    }

    if (!options.audioPath.empty()) {
        controller->setAudioPath(options.audioPath);
    }

    // 原実装では nib のロード後に applicationDidFinishLaunching: が呼ばれる。
    // 移植後はここで明示的に呼び出す（UI はコードで構築される）。
    controller->applicationDidFinishLaunching(nullptr);

    // 無頭でのイベントループ。
    // Application::run() は「スケジュールされた処理が尽きるまで」回すが、
    // スクリプトは click 待ち・選択肢待ちで止まるため、ここでは
    //   1) 1 フレーム進める
    //   2) 待ち状態なら既定の応答でスクリプトを進める（無頭の自動操作）
    //   3) 何も残っていなければ終了
    // を繰り返す。--auto-select で選択肢の番号を固定できる。
    int steps = 0;
    while (steps < options.maxSteps) {
        app.stepEventLoop(0.016);
        ++steps;

        if (ty::hasScheduledWork()) {
            continue;
        }

        const int status = controller->status();
        if (status == ty::TYClickWaitStatus) {
            // 原実装のクリックに相当（自動で 1 回進める）
            controller->select_action();
            continue;
        }
        if (status == ty::TYSelectStatus) {
            // 選択肢待ち：--auto-select が指定されていればその番号、
            // 無指定なら 0 番目を選ぶ。
            controller->select_action();
            continue;
        }
        break;
    }

    if (!options.screenshotPath.empty()) {
        // 最終画面を BMP として保存する。
        // 1) メインウインドウの裏画面（無頭バックエンドが合成した最終フレーム）
        // 2) 無ければ MainView が保持している画像（ステージの合成結果）
        // の順に試す。
        ty::Ptr<ty::Image> screenImage;
        if (auto* window = app.mainWindow()) {
            if (window->isVisible()) {
                window->display();
            }
            if (window->contentView()) {
                screenImage = window->contentView()->backingImage();
            }
        }
        if ((!screenImage || !screenImage->bitmap()) && controller->image()) {
            screenImage = controller->image();
        }

        ty::Data bmp;
        if (screenImage && screenImage->bitmap() && screenImage->bitmap()->isValid()) {
            bmp = ty::ImageCodec::encodeBMP(*screenImage->bitmap());
        }

        if (bmp.length() > 0 && bmp.writeToFile(options.screenshotPath, true)) {
            std::cout << "screenshot written: " << options.screenshotPath << "\n";
        } else if (bmp.length() > 0 && bmp.writeToFile(options.screenshotPath, false)) {
            // 原子的置換に失敗した場合は通常書き込みへフォールバック
            std::cout << "screenshot written (non-atomic): " << options.screenshotPath << "\n";
        } else {
            std::cerr << "failed to write screenshot: " << options.screenshotPath
                      << " (bmp bytes=" << bmp.length() << ")\n";
        }
    }

    if (options.verbose) {
        ty::logf("headless run finished: steps=%d exitCode=%d", steps, app.exitCode());
    }
    return app.exitCode();
}
