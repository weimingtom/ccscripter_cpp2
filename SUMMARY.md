# 移植完了サマリ／移植完成总结

`CCScripter_objc/` の Objective-C コードを、移植可能な C++17 に変換して `cpp/` に出力した結果のまとめ。
（原実装：Tukuyomi / CCScripter、作者 toveta、BSD ライセンス）

---

## 成果概要

| 项目 | 结果 |
| --- | --- |
| 原文件覆盖 | **200 / 200**（196 个逐一移植、4 个按设计合并，例如 flex/bison 生成物 → 手写解析器） |
| 输出规模 | 139 个头文件 + 134 个 `.cpp`（约 28,300 行实现）+ CMake / 构建脚本 |
| 编译 | 全部 134 个源文件用 `zig c++ -std=c++17` 编译通过（0 错误） |
| 测试 | 7 个测试程序、**1,267 项检查、0 失败** |
| 端到端 | `ccscripter_headless` 成功链接；读取真实 `nscript.dat`（Shift_JIS + XOR 132）执行脚本、渲染、写出 1.2 MB BMP 截图 |

### 目录构成

```text
cpp/
├── README.md                    概要・ビルド/実行方法・検証結果
├── SUMMARY.md                   本ファイル（移植完了サマリ）
├── CMakeLists.txt                CMake ビルド（ライブラリ／無頭 exe／テスト／ツール）
├── build.ps1                     CMake 不要の簡易ビルド（zig / clang++ / g++ 自動選択）
├── .gitignore
├── COPYRIGHT.txt, COPYRIGHT-ja.txt  原実装の BSD ライセンス（著作権表示を保持）
├── docs/
│   ├── PORTING_GUIDE.md          移植規約（型対応表・命名・所有権・翻訳パターン）
│   ├── HEADER_PORTING_RULES.md   ヘッダ移植ルール（段階移植の内部規約）
│   └── STATUS.md                 原ファイル 200 個の移植状況マトリクスと既知の差異
├── include/ty/
│   ├── Foundation.h              傘头文件
│   ├── foundation/               Foundation 相当（値型・コンテナ・画像・文字コード…）
│   ├── platform/                 プラットフォーム抽象（Window/View/Menu/Audio/Movie…）
│   └── TY*.h                     移植した CCScripter のクラス（原 source/*.h と 1:1）
├── src/
│   ├── foundation/ platform/headless/
│   ├── parser/                   字句解析器・再帰下降パーサ（原 flex/bison の置換）
│   ├── tools/                    FLogMarge / GlovalMarge / WaveBooster / Wave2Aiff
│   ├── main.cpp                  無頭エントリ
│   └── TY*.cpp                   移植したクラスの実装（原 source/*.m と 1:1）
├── tests/                        自動テスト 7 本＋スモーク実行（run_tests.ps1 / smoke_run.ps1）
└── tools/                        gen_sjis_table.py（SJIS 表生成）, gen_status.py（STATUS 再生成）
```

---

## 关键设计

- **自包含 Foundation/AppKit 子集**：`cpp/include/ty/foundation/` 提供
  `Value / Array / Dictionary / Data / Image / Bitmap / Color / Font / TextLayout /
  Encoding / FileHandle / Plist / Coder / Scheduler / Notification / CommandReceiver` 等，
  不依赖 Cocoa；含自研 CP932 ⇔ UTF-8 转换表（`src/foundation/SjisTable.inc`、
  9,604 组，与 Python `cp932` 全量比对一致）。
- **结构可对照**：类名、方法名、成员名、控制流与原实现一一对应
  （成员与访问器同名时加 `_` 后缀并注明），日语注释尽量保留。
- **平台抽象**：窗口／视图／菜单／对话框／音频／影片经 `ty/platform/` 接口，
  随附**无头后端**（自研 RGBA 位图绘制，可直接跑脚本并出图）。
- **完全移植的部分**：脚本解析器（flex/bison → 手写词法＋递归下降，保持规则顺序与
  求值时机）、`TYScriptEngine`（65 条命令）、`TYStageManager`（71 条命令、
  文字显示状态机）、`TYMainController`（55 条命令），以及 LZSS / SPB /
  **bzip2（NBZ）**、SAR/NSA 归档、WAVE→AIFF 等格式代码。
- **命令分派**：原 `NSSelectorFromString(@"ty_xxx:") + performSelector` 改为
  `CommandReceiver` 命令表（引擎→stage→controller 顺序不变）。
- **坐标与绘图**：`Image`/`Bitmap` は Cocoa と同じ**左下原点**で、
  `lockFocus` による「現在の描画先」セマンティクスも再現しているため、
  原実装の矩形計算・合成呼び出しがそのまま移植できる。
- **保存データ**：`TYSaveDataCoding` は `SaveDataDictionary` キャリア経由で
  `Dictionary` を受け渡し、XML plist に保存する。

---

## 需要在文档中了解的差异（既知の差異）

1. **存档格式**：改为可移植属性列表（`DictionaryCoder` / plist），
   与原 Mac 版 `.msav`（NSArchiver 二进制归档）不兼容。
2. **nib 界面**：改为代码构建（`platform/Menu.h` / `platform/Controls.h`）。
3. **QuickTime / CD-DA**：改为 `MoviePlayer` 接口；无头后端仅保持状态。
4. **音声解码**：libsndfile 专有格式与 Ogg Vorbis 解码需要后端实现
   （内置 WAV PCM 8/16、AIFF、AU）。
5. **字体渲染**：无头后端用矩形代替实际字形；真实字形由 `GlyphProvider` 提供。
6. **图像解码**：内置 BMP；PNG/JPEG 通过 `ImageCodec::registerDecoder()` 追加。
7. **ObjC 运行时特性**（KVC、动态方法解析、NSConnection 插件）不支持；
   插件改为静态注册表方式。
8. **`ConvertImageWithMaskImage`**：修正了原实现把源图当作掩码的 bug。

すべての詳細は `docs/STATUS.md` の「既知の差異」に記載。

---

## ビルドと検証（构建与验证）

```sh
# CMake
cmake -S cpp -B cpp/build
cmake --build cpp/build
ctest --test-dir cpp/build --output-on-failure
```

```powershell
# Windows / CMake なし（zig を Python から利用）
python -m pip install ziglang
$env:ZIG_GLOBAL_CACHE_DIR = "$env:TEMP\zigcache-global"
$env:ZIG_LOCAL_CACHE_DIR  = "$env:TEMP\zigcache-local"

.\cpp\build.ps1 -SyntaxCheck     # 全 .cpp のシンタックスチェック
.\cpp\build.ps1                  # 無頭実行ファイルのビルド

# テスト（1,267 チェック）
powershell -NoProfile -ExecutionPolicy Bypass -File cpp/tests/run_tests.ps1

# スモーク実行（nscript.dat を生成して実際に走らせる）
powershell -NoProfile -ExecutionPolicy Bypass -File cpp/tests/smoke_run.ps1 `
    -Exe cpp/build/ccscripter_headless.exe
```

### 最終検証結果（クリーンなツリーで再確認済み）

```text
コンパイル      : cpp/src の 134 ファイルすべて成功
無頭実行ファイル: cpp/build/ccscripter_headless.exe リンク成功
テスト          : 7 バイナリ / 1,267 チェック / 失敗 0
   foundation_containers_test 214 / foundation_text_test 239
   foundation_io_test 176      / foundation_imaging_test 233
   foundation_runtime_test 111 / platform_headless_test 294
スモーク実行    : nscript.dat を読み込み、コマンド実行・描画・BMP 書き出しまで成功
```

実行例：

```sh
./ccscripter_headless --dir /path/to/game --steps 2000 --screenshot screen.bmp
```

---

## 引き継ぎ事項（后续工作建议）

- 実 GUI バックエンド（Win32/Cocoa/X11）を `platform/` のインターフェースに実装すれば、
  同じコードでウィンドウ表示・音声再生・動画再生が可能。
- PNG/JPEG デコーダ（zlib / libjpeg）、Vorbis、libsndfile 相当は
  `ImageCodec::registerDecoder()` と各デコーダの「バックエンド挿入点」コメント位置に追加する。
- 原 Mac 版セーブデータからの移行が必要な場合は、
  `TYSaveDataCoding` のキー集合は同一なので、NSArchiver 読み込み用の
  コンバータ（1 回限りのツール）を追加すれば対応できる。
