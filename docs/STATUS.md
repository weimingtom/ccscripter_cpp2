# 移植状況（ファイル単位）

原実装 `CCScripter_objc/source` の各ファイルと、本移植 `cpp/` の対応表。
`python cpp/tools/gen_status.py` で再生成できます。

- 原ファイル総数: **200**
- 移植済: **196**
- 置換（設計上、別ファイルに統合）: **4**
- 未移植: **0**

## 既知の差異

1. セーブデータ形式は原 Mac 版（NSArchiver バイナリ）と互換でない。
   移植後はプロパティリスト（Coder/DictionaryCoder）で保存する。
2. `.nib` による UI はコードで構築する（`platform/Menu.h`, `platform/Controls.h`）。
3. QuickTime（`NSMovie`/`NSMovieView`）と CD-DA は `MoviePlayer` インターフェースに置換。
   無頭バックエンドは状態のみ保持する。
4. フォント描画は無頭バックエンドでは矩形代替。実字形は `GlyphProvider` を差し替えて供給する。
5. 画像デコードは BMP を内蔵。PNG/JPEG は `ImageCodec::registerDecoder` で追加する。
6. ObjC ランタイム機能（KVC、動的メソッド解決、NSConnection によるプラグイン）は非対応。
   プラグインは静的レジストリ方式に置換。
7. `ConvertImageWithMaskImage` は原実装のバグ（マスク画像ではなく元画像を参照）を修正している。

## ファイル対応表

| 原ファイル | 行数 | 状態 | 移植先 |
| --- | ---: | --- | --- |
| `source/FLogMarge_Main.m` | 61 | 移植済 | `cpp/src/tools/FLogMarge_Main.cpp` |
| `source/GlovalMarge_Main.m` | 66 | 移植済 | `cpp/src/tools/GlovalMarge_Main.cpp` |
| `source/Parser/NscrParser.m` | 1814 | 置換 | `cpp/src/parser/NscrLexer.cpp に統合（flex 生成物）` |
| `source/Parser/NscrParser.tab.h` | 23 | 移植済 | `cpp/include/ty/NscrParser.tab.h` |
| `source/Parser/NscrParser.tab.m` | 1279 | 置換 | `cpp/src/parser/NScrParser.cpp に統合（bison 生成物）` |
| `source/Parser/TYAliasArgment.h` | 46 | 移植済 | `cpp/include/ty/TYAliasArgment.h` |
| `source/Parser/TYAliasArgment.m` | 78 | 移植済 | `cpp/src/parser/TYAliasArgment.cpp` |
| `source/Parser/TYArgment.h` | 77 | 移植済 | `cpp/include/ty/TYArgment.h` |
| `source/Parser/TYArgment.m` | 113 | 移植済 | `cpp/src/parser/TYArgment.cpp` |
| `source/Parser/TYArrayVarArgment.h` | 45 | 移植済 | `cpp/include/ty/TYArrayVarArgment.h` |
| `source/Parser/TYArrayVarArgment.m` | 65 | 移植済 | `cpp/src/parser/TYArrayVarArgment.cpp` |
| `source/Parser/TYConstStringArgment.h` | 45 | 移植済 | `cpp/include/ty/TYConstStringArgment.h` |
| `source/Parser/TYConstStringArgment.m` | 65 | 移植済 | `cpp/src/parser/TYConstStringArgment.cpp` |
| `source/Parser/TYDigitArgment.h` | 45 | 移植済 | `cpp/include/ty/TYDigitArgment.h` |
| `source/Parser/TYDigitArgment.m` | 70 | 移植済 | `cpp/src/parser/TYDigitArgment.cpp` |
| `source/Parser/TYFchkStringArgment.h` | 42 | 移植済 | `cpp/include/ty/TYFchkStringArgment.h` |
| `source/Parser/TYFchkStringArgment.m` | 72 | 移植済 | `cpp/src/parser/TYFchkStringArgment.cpp` |
| `source/Parser/TYIntVarArgment.h` | 46 | 移植済 | `cpp/include/ty/TYIntVarArgment.h` |
| `source/Parser/TYIntVarArgment.m` | 76 | 移植済 | `cpp/src/parser/TYIntVarArgment.cpp` |
| `source/Parser/TYStringVarArgment.h` | 45 | 移植済 | `cpp/include/ty/TYStringVarArgment.h` |
| `source/Parser/TYStringVarArgment.m` | 75 | 移植済 | `cpp/src/parser/TYStringVarArgment.cpp` |
| `source/StopNSLog.h` | 21 | 移植済 | `cpp/include/ty/StopNSLog.h` |
| `source/TY-NSStringAddition.h` | 46 | 移植済 | `cpp/include/ty/TY-NSStringAddition.h` |
| `source/TY-NSStringAddition.m` | 127 | 置換 | `cpp/src/foundation/Encoding.cpp（NSString カテゴリ → 自由関数）` |
| `source/TYAnimationCellImage.h` | 71 | 移植済 | `cpp/include/ty/TYAnimationCellImage.h` |
| `source/TYAnimationCellImage.m` | 171 | 移植済 | `cpp/src/TYAnimationCellImage.cpp` |
| `source/TYArchiver.h` | 42 | 移植済 | `cpp/include/ty/TYArchiver.h` |
| `source/TYArchiver.m` | 74 | 移植済 | `cpp/src/TYArchiver.cpp` |
| `source/TYArgmentArray.h` | 55 | 移植済 | `cpp/include/ty/TYArgmentArray.h` |
| `source/TYArgmentArray.m` | 266 | 移植済 | `cpp/src/TYArgmentArray.cpp` |
| `source/TYArrayValue.h` | 51 | 移植済 | `cpp/include/ty/TYArrayValue.h` |
| `source/TYArrayValue.m` | 176 | 移植済 | `cpp/src/TYArrayValue.cpp` |
| `source/TYAudioPathController.h` | 54 | 移植済 | `cpp/include/ty/TYAudioPathController.h` |
| `source/TYAudioPathController.m` | 125 | 移植済 | `cpp/src/TYAudioPathController.cpp` |
| `source/TYAutoModeController.h` | 55 | 移植済 | `cpp/include/ty/TYAutoModeController.h` |
| `source/TYAutoModeController.m` | 75 | 移植済 | `cpp/src/TYAutoModeController.cpp` |
| `source/TYBGLZSSDecorder.h` | 38 | 移植済 | `cpp/include/ty/TYBGLZSSDecorder.h` |
| `source/TYBGLZSSDecorder.m` | 45 | 移植済 | `cpp/src/TYBGLZSSDecorder.cpp` |
| `source/TYBGMVolumeController.h` | 18 | 移植済 | `cpp/include/ty/TYBGMVolumeController.h` |
| `source/TYBGMVolumeController.m` | 39 | 移植済 | `cpp/src/TYBGMVolumeController.cpp` |
| `source/TYBar.h` | 39 | 移植済 | `cpp/include/ty/TYBar.h` |
| `source/TYBar.m` | 72 | 移植済 | `cpp/src/TYBar.cpp` |
| `source/TYBitOperator.h` | 57 | 移植済 | `cpp/include/ty/TYBitOperator.h` |
| `source/TYBitOperator.m` | 139 | 移植済 | `cpp/src/TYBitOperator.cpp` |
| `source/TYButtonManager.h` | 78 | 移植済 | `cpp/include/ty/TYButtonManager.h` |
| `source/TYButtonManager.m` | 279 | 移植済 | `cpp/src/TYButtonManager.cpp` |
| `source/TYCCSProxy.h` | 39 | 移植済 | `cpp/include/ty/TYCCSProxy.h` |
| `source/TYCCSProxy.m` | 63 | 移植済 | `cpp/src/TYCCSProxy.cpp` |
| `source/TYCCScripterProxy.h` | 42 | 移植済 | `cpp/include/ty/TYCCScripterProxy.h` |
| `source/TYCartainEffectGenerater.h` | 47 | 移植済 | `cpp/include/ty/TYCartainEffectGenerater.h` |
| `source/TYCartainEffectGenerater.m` | 144 | 移植済 | `cpp/src/TYCartainEffectGenerater.cpp` |
| `source/TYCellImage.h` | 56 | 移植済 | `cpp/include/ty/TYCellImage.h` |
| `source/TYCellImage.m` | 113 | 移植済 | `cpp/src/TYCellImage.cpp` |
| `source/TYControllButton.h` | 41 | 移植済 | `cpp/include/ty/TYControllButton.h` |
| `source/TYControllButton.m` | 95 | 移植済 | `cpp/src/TYControllButton.cpp` |
| `source/TYCrossFadeGenerater.h` | 47 | 移植済 | `cpp/include/ty/TYCrossFadeGenerater.h` |
| `source/TYCrossFadeGenerater.m` | 122 | 移植済 | `cpp/src/TYCrossFadeGenerater.cpp` |
| `source/TYDecompresser.h` | 43 | 移植済 | `cpp/include/ty/TYDecompresser.h` |
| `source/TYDecompresser.m` | 43 | 移植済 | `cpp/src/TYDecompresser.cpp` |
| `source/TYEffectGenerater.h` | 50 | 移植済 | `cpp/include/ty/TYEffectGenerater.h` |
| `source/TYEffectGenerater.m` | 148 | 移植済 | `cpp/src/TYEffectGenerater.cpp` |
| `source/TYEffectPatternMap.h` | 41 | 移植済 | `cpp/include/ty/TYEffectPatternMap.h` |
| `source/TYEffectPatternMap.m` | 92 | 移植済 | `cpp/src/TYEffectPatternMap.cpp` |
| `source/TYEffecter.h` | 132 | 移植済 | `cpp/include/ty/TYEffecter.h` |
| `source/TYEffecter.m` | 267 | 移植済 | `cpp/src/TYEffecter.cpp` |
| `source/TYEnviroment.h` | 71 | 移植済 | `cpp/include/ty/TYEnviroment.h` |
| `source/TYEnviroment.m` | 138 | 移植済 | `cpp/src/TYEnviroment.cpp` |
| `source/TYEraseModeView.h` | 39 | 移植済 | `cpp/include/ty/TYEraseModeView.h` |
| `source/TYEraseModeView.m` | 83 | 移植済 | `cpp/src/TYEraseModeView.cpp` |
| `source/TYExecutablePlugin.h` | 41 | 移植済 | `cpp/include/ty/TYExecutablePlugin.h` |
| `source/TYExtVolumeController.h` | 27 | 移植済 | `cpp/include/ty/TYExtVolumeController.h` |
| `source/TYExtVolumeController.m` | 44 | 移植済 | `cpp/src/TYExtVolumeController.cpp` |
| `source/TYExtraButtonManager.h` | 93 | 移植済 | `cpp/include/ty/TYExtraButtonManager.h` |
| `source/TYExtraButtonManager.m` | 378 | 移植済 | `cpp/src/TYExtraButtonManager.cpp` |
| `source/TYFileLog.h` | 42 | 移植済 | `cpp/include/ty/TYFileLog.h` |
| `source/TYFileLog.m` | 142 | 移植済 | `cpp/src/TYFileLog.cpp` |
| `source/TYFullScreenContentView.h` | 16 | 移植済 | `cpp/include/ty/TYFullScreenContentView.h` |
| `source/TYFullScreenContentView.m` | 20 | 移植済 | `cpp/src/TYFullScreenContentView.cpp` |
| `source/TYFullScreenWindow.h` | 38 | 移植済 | `cpp/include/ty/TYFullScreenWindow.h` |
| `source/TYFullScreenWindow.m` | 79 | 移植済 | `cpp/src/TYFullScreenWindow.cpp` |
| `source/TYImageUtil.h` | 82 | 移植済 | `cpp/include/ty/TYImageUtil.h` |
| `source/TYImageUtil.m` | 490 | 移植済 | `cpp/src/TYImageUtil.cpp` |
| `source/TYInputStrController.h` | 54 | 移植済 | `cpp/include/ty/TYInputStrController.h` |
| `source/TYInputStrController.m` | 119 | 移植済 | `cpp/src/TYInputStrController.cpp` |
| `source/TYInstantGenerater.h` | 43 | 移植済 | `cpp/include/ty/TYInstantGenerater.h` |
| `source/TYInstantGenerater.m` | 55 | 移植済 | `cpp/src/TYInstantGenerater.cpp` |
| `source/TYKeyBind.h` | 36 | 移植済 | `cpp/include/ty/TYKeyBind.h` |
| `source/TYKeyBind.m` | 58 | 移植済 | `cpp/src/TYKeyBind.cpp` |
| `source/TYLIBSNDFileDecorder.h` | 17 | 移植済 | `cpp/include/ty/TYLIBSNDFileDecorder.h` |
| `source/TYLIBSNDFileDecorder.m` | 75 | 移植済 | `cpp/src/TYLIBSNDFileDecorder.cpp` |
| `source/TYLookbackLayer.h` | 39 | 移植済 | `cpp/include/ty/TYLookbackLayer.h` |
| `source/TYLookbackLayer.m` | 162 | 移植済 | `cpp/src/TYLookbackLayer.cpp` |
| `source/TYLookbackView.h` | 68 | 移植済 | `cpp/include/ty/TYLookbackView.h` |
| `source/TYLookbackView.m` | 285 | 移植済 | `cpp/src/TYLookbackView.cpp` |
| `source/TYLoopValue.h` | 63 | 移植済 | `cpp/include/ty/TYLoopValue.h` |
| `source/TYLoopValue.m` | 75 | 移植済 | `cpp/src/TYLoopValue.cpp` |
| `source/TYMainController.h` | 230 | 移植済 | `cpp/include/ty/TYMainController.h` |
| `source/TYMainController.m` | 2019 | 移植済 | `cpp/src/TYMainController.cpp` |
| `source/TYMarDLGPlugin.h` | 45 | 移植済 | `cpp/include/ty/TYMarDLGPlugin.h` |
| `source/TYMarDLGPlugin.m` | 82 | 移植済 | `cpp/src/TYMarDLGPlugin.cpp` |
| `source/TYMenuModeView.h` | 58 | 移植済 | `cpp/include/ty/TYMenuModeView.h` |
| `source/TYMenuModeView.m` | 279 | 移植済 | `cpp/src/TYMenuModeView.cpp` |
| `source/TYMiscUtil.h` | 67 | 移植済 | `cpp/include/ty/TYMiscUtil.h` |
| `source/TYMiscUtil.m` | 165 | 移植済 | `cpp/src/TYMiscUtil.cpp` |
| `source/TYMosaicEffectGenerater.h` | 47 | 移植済 | `cpp/include/ty/TYMosaicEffectGenerater.h` |
| `source/TYMosaicEffectGenerater.m` | 155 | 移植済 | `cpp/src/TYMosaicEffectGenerater.cpp` |
| `source/TYMovieControllerView.h` | 38 | 移植済 | `cpp/include/ty/TYMovieControllerView.h` |
| `source/TYMovieControllerView.m` | 58 | 移植済 | `cpp/src/TYMovieControllerView.cpp` |
| `source/TYNBZDecompresser.h` | 36 | 移植済 | `cpp/include/ty/TYNBZDecompresser.h` |
| `source/TYNBZDecompresser.m` | 103 | 移植済 | `cpp/src/TYNBZDecompresser.cpp` |
| `source/TYNScrSprite.h` | 56 | 移植済 | `cpp/include/ty/TYNScrSprite.h` |
| `source/TYNScrSprite.m` | 222 | 移植済 | `cpp/src/TYNScrSprite.cpp` |
| `source/TYNew_QuakeEffectGenerater.h` | 45 | 移植済 | `cpp/include/ty/TYNew_QuakeEffectGenerater.h` |
| `source/TYNew_QuakeEffectGenerater.m` | 89 | 移植済 | `cpp/src/TYNew_QuakeEffectGenerater.cpp` |
| `source/TYNovelLayer.h` | 61 | 移植済 | `cpp/include/ty/TYNovelLayer.h` |
| `source/TYNovelLayer.m` | 219 | 移植済 | `cpp/src/TYNovelLayer.cpp` |
| `source/TYNsaArchivedFile.h` | 43 | 移植済 | `cpp/include/ty/TYNsaArchivedFile.h` |
| `source/TYNsaArchivedFile.m` | 58 | 移植済 | `cpp/src/TYNsaArchivedFile.cpp` |
| `source/TYNsaArchiver.h` | 52 | 移植済 | `cpp/include/ty/TYNsaArchiver.h` |
| `source/TYNsaArchiver.m` | 224 | 移植済 | `cpp/src/TYNsaArchiver.cpp` |
| `source/TYOggVorbisDecoder.h` | 40 | 移植済 | `cpp/include/ty/TYOggVorbisDecoder.h` |
| `source/TYOggVorbisDecoder.m` | 241 | 移植済 | `cpp/src/TYOggVorbisDecoder.cpp` |
| `source/TYPatternCrossFadeGenerater.h` | 49 | 移植済 | `cpp/include/ty/TYPatternCrossFadeGenerater.h` |
| `source/TYPatternCrossFadeGenerater.m` | 150 | 移植済 | `cpp/src/TYPatternCrossFadeGenerater.cpp` |
| `source/TYPatternFadeGenerater.h` | 51 | 移植済 | `cpp/include/ty/TYPatternFadeGenerater.h` |
| `source/TYPatternFadeGenerater.m` | 151 | 移植済 | `cpp/src/TYPatternFadeGenerater.cpp` |
| `source/TYPreferencePanelController.h` | 49 | 移植済 | `cpp/include/ty/TYPreferencePanelController.h` |
| `source/TYPreferencePanelController.m` | 102 | 移植済 | `cpp/src/TYPreferencePanelController.cpp` |
| `source/TYQTMPController.h` | 9 | 移植済 | `cpp/include/ty/TYQTMPController.h` |
| `source/TYQTMPController.m` | 20 | 移植済 | `cpp/src/TYQTMPController.cpp` |
| `source/TYQTMusicPlayer.h` | 72 | 移植済 | `cpp/include/ty/TYQTMusicPlayer.h` |
| `source/TYQTMusicPlayer.m` | 207 | 移植済 | `cpp/src/TYQTMusicPlayer.cpp` |
| `source/TYQuakeEffectGenerater.h` | 54 | 移植済 | `cpp/include/ty/TYQuakeEffectGenerater.h` |
| `source/TYQuakeEffectGenerater.m` | 138 | 移植済 | `cpp/src/TYQuakeEffectGenerater.cpp` |
| `source/TYResourceServer.h` | 82 | 移植済 | `cpp/include/ty/TYResourceServer.h` |
| `source/TYResourceServer.m` | 629 | 移植済 | `cpp/src/TYResourceServer.cpp` |
| `source/TYRespondRectManager.h` | 63 | 移植済 | `cpp/include/ty/TYRespondRectManager.h` |
| `source/TYRespondRectManager.m` | 175 | 移植済 | `cpp/src/TYRespondRectManager.cpp` |
| `source/TYRootMenuView.h` | 42 | 移植済 | `cpp/include/ty/TYRootMenuView.h` |
| `source/TYRootMenuView.m` | 144 | 移植済 | `cpp/src/TYRootMenuView.cpp` |
| `source/TYSarArchivedFile.h` | 41 | 移植済 | `cpp/include/ty/TYSarArchivedFile.h` |
| `source/TYSarArchivedFile.m` | 56 | 移植済 | `cpp/src/TYSarArchivedFile.cpp` |
| `source/TYSarArchiver.h` | 48 | 移植済 | `cpp/include/ty/TYSarArchiver.h` |
| `source/TYSarArchiver.m` | 223 | 移植済 | `cpp/src/TYSarArchiver.cpp` |
| `source/TYSaveDataCoding.h` | 103 | 移植済 | `cpp/include/ty/TYSaveDataCoding.h` |
| `source/TYSaveDataCoding.m` | 66 | 移植済 | `cpp/src/TYSaveDataCoding.cpp` |
| `source/TYSaveLoadDialogController.h` | 60 | 移植済 | `cpp/include/ty/TYSaveLoadDialogController.h` |
| `source/TYSaveLoadDialogController.m` | 160 | 移植済 | `cpp/src/TYSaveLoadDialogController.cpp` |
| `source/TYSaveLoadManager.h` | 52 | 移植済 | `cpp/include/ty/TYSaveLoadManager.h` |
| `source/TYSaveLoadManager.m` | 171 | 移植済 | `cpp/src/TYSaveLoadManager.cpp` |
| `source/TYSaveLoadMenuView.h` | 43 | 移植済 | `cpp/include/ty/TYSaveLoadMenuView.h` |
| `source/TYSaveLoadMenuView.m` | 163 | 移植済 | `cpp/src/TYSaveLoadMenuView.cpp` |
| `source/TYScreenManager.h` | 42 | 移植済 | `cpp/include/ty/TYScreenManager.h` |
| `source/TYScreenManager.m` | 148 | 移植済 | `cpp/src/TYScreenManager.cpp` |
| `source/TYScriptData.h` | 51 | 移植済 | `cpp/include/ty/TYScriptData.h` |
| `source/TYScriptData.m` | 35 | 移植済 | `cpp/src/TYScriptData.cpp` |
| `source/TYScriptEngine.h` | 156 | 移植済 | `cpp/include/ty/TYScriptEngine.h` |
| `source/TYScriptEngine.m` | 2581 | 移植済 | `cpp/src/TYScriptEngine.cpp` |
| `source/TYScriptStream.h` | 51 | 移植済 | `cpp/include/ty/TYScriptStream.h` |
| `source/TYScriptStream.m` | 55 | 移植済 | `cpp/src/TYScriptStream.cpp` |
| `source/TYScripterValues.h` | 62 | 移植済 | `cpp/include/ty/TYScripterValues.h` |
| `source/TYScripterValues.m` | 333 | 移植済 | `cpp/src/TYScripterValues.cpp` |
| `source/TYScrollEffectGenerater.h` | 47 | 移植済 | `cpp/include/ty/TYScrollEffectGenerater.h` |
| `source/TYScrollEffectGenerater.m` | 118 | 移植済 | `cpp/src/TYScrollEffectGenerater.cpp` |
| `source/TYSelectionManager.h` | 39 | 移植済 | `cpp/include/ty/TYSelectionManager.h` |
| `source/TYSelectionManager.m` | 91 | 移植済 | `cpp/src/TYSelectionManager.cpp` |
| `source/TYShutterEffectGenerater.h` | 47 | 移植済 | `cpp/include/ty/TYShutterEffectGenerater.h` |
| `source/TYShutterEffectGenerater.m` | 128 | 移植済 | `cpp/src/TYShutterEffectGenerater.cpp` |
| `source/TYSoundController.h` | 62 | 移植済 | `cpp/include/ty/TYSoundController.h` |
| `source/TYSoundController.m` | 191 | 移植済 | `cpp/src/TYSoundController.cpp` |
| `source/TYSprite.h` | 51 | 移植済 | `cpp/include/ty/TYSprite.h` |
| `source/TYSprite.m` | 104 | 移植済 | `cpp/src/TYSprite.cpp` |
| `source/TYStageManager.h` | 313 | 移植済 | `cpp/include/ty/TYStageManager.h` |
| `source/TYStageManager.m` | 3093 | 移植済 | `cpp/src/TYStageManager.cpp` |
| `source/TYStandingChar.h` | 41 | 移植済 | `cpp/include/ty/TYStandingChar.h` |
| `source/TYStandingChar.m` | 109 | 移植済 | `cpp/src/TYStandingChar.cpp` |
| `source/TYStringImage.h` | 54 | 移植済 | `cpp/include/ty/TYStringImage.h` |
| `source/TYStringImage.m` | 274 | 移植済 | `cpp/src/TYStringImage.cpp` |
| `source/TYVerticalScrollGenerater.h` | 47 | 移植済 | `cpp/include/ty/TYVerticalScrollGenerater.h` |
| `source/TYVerticalScrollGenerater.m` | 95 | 移植済 | `cpp/src/TYVerticalScrollGenerater.cpp` |
| `source/TYVisualNovelView.h` | 70 | 移植済 | `cpp/include/ty/TYVisualNovelView.h` |
| `source/TYVisualNovelView.m` | 205 | 移植済 | `cpp/src/TYVisualNovelView.cpp` |
| `source/TYWaitCursor.h` | 61 | 移植済 | `cpp/include/ty/TYWaitCursor.h` |
| `source/TYWaitCursor.m` | 201 | 移植済 | `cpp/src/TYWaitCursor.cpp` |
| `source/TYWave2Aiff.h` | 36 | 移植済 | `cpp/include/ty/TYWave2Aiff.h` |
| `source/TYWave2Aiff.m` | 414 | 移植済 | `cpp/src/TYWave2Aiff.cpp` |
| `source/TYWaveBooster.h` | 33 | 移植済 | `cpp/include/ty/TYWaveBooster.h` |
| `source/TYWaveBooster.m` | 108 | 移植済 | `cpp/src/TYWaveBooster.cpp` |
| `source/TYWaveDecorder.h` | 39 | 移植済 | `cpp/include/ty/TYWaveDecorder.h` |
| `source/TYYesNoMenuView.h` | 42 | 移植済 | `cpp/include/ty/TYYesNoMenuView.h` |
| `source/TYYesNoMenuView.m` | 174 | 移植済 | `cpp/src/TYYesNoMenuView.cpp` |
| `source/TY_NSDataAddtion.h` | 48 | 移植済 | `cpp/include/ty/TY_NSDataAddtion.h` |
| `source/TY_NSDataAddtion.m` | 81 | 移植済 | `cpp/src/TY_NSDataAddtion.cpp` |
| `source/Wave2Aiff_Main.m` | 63 | 移植済 | `cpp/src/tools/Wave2Aiff_Main.cpp` |
| `source/WaveBooster_Main.m` | 58 | 移植済 | `cpp/src/tools/WaveBooster_Main.cpp` |
| `source/lzss.h` | 35 | 移植済 | `cpp/include/ty/lzss.h` |
| `source/lzss.m` | 102 | 移植済 | `cpp/src/lzss.cpp` |
| `source/main.m` | 6 | 置換 | `cpp/src/main.cpp（無頭エントリに置き換え）` |
| `source/spb.h` | 32 | 移植済 | `cpp/include/ty/spb.h` |
| `source/spb.m` | 164 | 移植済 | `cpp/src/spb.cpp` |
