# ccscripter_cpp2
[Very WIP, DO NOT USE ME] my second ccscripter cpp port by DSH and DeepSeek-v4.1-Flash

## How to build and run under Xubuntu 20.04 64bit
* cd src/cpp  
* mkdir build  
* cd build  
* cmake ..  
* make -j8  
* ./ccscripter_headless ~/onscripter_jp_test/  

# CCScripter / Tukuyomi — C++17 移植版

Mac OS X 用 NScripter 互換エンジン **CCScripter（内部名 Tukuyomi）** の
Objective-C / Cocoa 実装を、移植可能な C++17 に書き直したものです。

- 原実装：`CCScripter_objc/`（作者 toveta、BSD ライセンス、`COPYRIGHT.txt` / `COPYRIGHT-ja.txt`）
- 本移植：`cpp/`（同じ BSD ライセンス。著作権表示は `cpp/COPYRIGHT.txt` に保持）

```
ccscripter/
├── CCScripter_objc/     原 Objective-C 実装（参照用・未変更）
├── cpp/                 本移植（C++17）
└── ...
```

## 特徴

- **Cocoa 非依存**：`NSObject`/`NSString`/`NSArray`/`NSImage` などは
  `cpp/include/ty/foundation/` の移植レイヤで代替。標準 C++ ライブラリのみでビルドできます。
- **構造を保持**：クラス名・メソッド名・メンバ名・制御フローは原実装と対応が取れる形で移植。
  日本語コメントも可能な限り保持しています。
- **プラットフォーム抽象化**：ウィンドウ・ビュー・メニュー・ダイアログ・音声・動画は
  `cpp/include/ty/platform/` のインターフェース越しに利用。既定の **無頭（headless）バックエンド**
  は画像を自前の RGBA ビットマップに描画するため、GUI なしでスクリプトを実行・検証できます。
- **画像処理は完全移植**：`Image`/`Bitmap` は NSImage/NSBitmapImageRep 相当を自前実装。
  合成演算・拡大縮小・マスク合成・モノクロ化・ネガ・パックドアルファ展開などを含みます。
- **Shift_JIS 対応**：`Encoding.h` に CP932 ⇔ UTF-8 変換を内蔵（生成表 `SjisTable.inc`）。
  NScripter の `nscript.dat` / `.sar` / `.nsa` をそのまま読み込めます。

## ビルド

### CMake（推奨）

```sh
cmake -S cpp -B cpp/build
cmake --build cpp/build --config Release
ctest --test-dir cpp/build --output-on-failure
```

### 単体コンパイラ（依存なし）

```sh
# ライブラリ＋無頭実行ファイル
g++ -std=c++17 -Icpp/include cpp/src/**/*.cpp cpp/src/*.cpp -o ccscripter_headless
```

### Windows / 同梱ツールチェーン

Clang が無い環境でも、リポジトリ外の Python に `ziglang` を入れて検証できます。

```powershell
python -m pip install ziglang
python -m ziglang c++ -std=c++17 -Icpp/include -c cpp/src/foundation/Bitmap.cpp -o bitmap.obj
# 全ファイルのシンタックスチェックとビルド
.\cpp\build.ps1 -SyntaxCheck
.\cpp\build.ps1
# テスト（cpp/tests/*.cpp を個別の実行ファイルにして全部走らせる）
powershell -NoProfile -ExecutionPolicy Bypass -File cpp/tests/run_tests.ps1
```

zig はキャッシュ先を明示しないと `failed to rename ...` で落ちることがあります。
その場合は次の 2 つを設定してください。

```powershell
$env:ZIG_GLOBAL_CACHE_DIR = "$env:TEMP\zigcache-global"
$env:ZIG_LOCAL_CACHE_DIR  = "$env:TEMP\zigcache-local"
```

`cpp/build.ps1` は `TY_CXX` 環境変数 → `python -m ziglang c++` → `clang++` → `g++` の順で
コンパイラを自動選択します。

### 検証済みの状態（この移植の最終確認）

```text
コンパイル      : cpp/src の 134 ファイルすべて成功
無頭実行ファイル: cpp/build/ccscripter_headless.exe リンク成功
テスト          : 7 バイナリ / 1,267 チェック / 失敗 0
スモーク実行    : nscript.dat を読み込み、コマンド実行・描画・BMP 書き出しまで成功
```

スモークテスト（NScripter スクリプトを生成して実際に走らせる）:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File cpp/tests/smoke_run.ps1 `
    -Exe cpp/build/ccscripter_headless.exe
```

## 実行（無頭モード）

```sh
# ゲームディレクトリ（nscript.dat と arc*.nsa / *.sar がある場所）を指定
./ccscripter_headless --dir /path/to/game --steps 2000
```

- 無頭バックエンドはウィンドウを持たず、描画結果は `Image` に保持されます。
- `--screenshot out.bmp` で最終画面を BMP として保存できます。
- `--steps N` はイベントループの上限（無限ループ対策の安全弁）です。
- クリック待ち・選択肢待ちは自動で応答してスクリプトを進めます（無頭の自動操作）。
- 画像デコードは BMP を内蔵。PNG/JPEG を使うゲームでは
  `ImageCodec::registerDecoder()` にデコーダを登録してください。
- 音声・動画は `platform/Audio.h` / `platform/Movie.h` のバックエンド実装に差し替えます
  （同梱の無頭実装は状態のみ保持）。

## 移植状況

- 原実装の 200 ファイル（`.m` / `.h`）をすべて移植済み
  （4 ファイルは設計上、別ファイルへ統合）。
- `cpp/docs/STATUS.md` は `python cpp/tools/gen_status.py` で再生成できます。
- 移植後の規模：ヘッダ約 7.6k 行＋実装約 26k 行（C++17）。

## ディレクトリ構成

| パス | 内容 |
| --- | --- |
| `cpp/include/ty/foundation/` | Foundation 相当の基盤（Value/Array/Dictionary/Data/Image/Bitmap/Font/TextLayout/Encoding/File/Plist/Coder/Scheduler/Notification/CommandReceiver） |
| `cpp/include/ty/platform/` | プラットフォーム抽象（Application/Window/View/Menu/Controls/Dialog/Audio/Movie/Event） |
| `cpp/include/ty/` | 移植した CCScripter のクラス（原 `source/*.h` と 1:1） |
| `cpp/src/foundation/`, `cpp/src/platform/headless/` | 基盤・無頭バックエンドの実装 |
| `cpp/src/` | 移植したクラスの実装（原 `source/*.m` と 1:1） |
| `cpp/src/parser/` | 字句解析器・再帰下降パーサ（原 flex/bison の置き換え） |
| `cpp/src/tools/` | FLogMarge / GlovalMarge / WaveBooster / Wave2Aiff（原 Tools/） |
| `cpp/tests/` | 自動テスト（`ctest` または `run_tests.ps1`） |
| `cpp/docs/PORTING_GUIDE.md` | 移植規約（型対応表・命名・所有権・翻訳パターン） |
| `cpp/docs/STATUS.md` | ファイル単位の移植状況と既知の差異 |
| `cpp/SUMMARY.md` | 移植完了サマリ（成果・設計・既知の差異・検証結果） |

## ライセンス

原実装の BSD ライセンスを継承します。`COPYRIGHT.txt` / `COPYRIGHT-ja.txt` を参照してください。
各ソースファイル冒頭の著作権表示は `cpp/COPYRIGHT.txt` に集約しています。
