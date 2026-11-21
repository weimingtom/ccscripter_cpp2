// =============================================================================
//  ty/TYScreenManager.h
//  移植元：source/TYScreenManager.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  原実装は Carbon（CGDisplay）で画面モードを切り替えていた。
//  移植後は platform バックエンド（Application::mainScreenSize / バックエンドの
//  画面モード切り替え）に委譲し、ここでは同じシグネチャの自由関数だけを宣言する。
//  引数 minWidth/minHeight 以上のうち最小の画面モードを選ぶ、という選択規則は
//  .cpp 側で保持する。
// =============================================================================
#ifndef TY_TYSCREENMANAGER_H
#define TY_TYSCREENMANAGER_H

#include "Foundation.h"

namespace ty {

// 原 TYGetDisplayInfo（利用可能な画面モードをログに出す）
void TYGetDisplayInfo();

// 原 NSSize TYStartFullScreen(int,int)。
// 見つかったモードのサイズを返す。失敗時は Size{0,0}（原 NSZeroSize）。
Size TYStartFullScreen(int minWidth, int minHeight);
void TYEndFullScreen();

/*
void TYFullScreenBlackOut();
void TYReadyFullScreenBlackIn();
void TYFullScreenBlackIn();
 */

}  // namespace ty

#endif  // TY_TYSCREENMANAGER_H
