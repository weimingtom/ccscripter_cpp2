// =============================================================================
//  ty/StopNSLog.h
//  移植元：source/StopNSLog.h
//
//  StopNSLog.h
//  Tukuyomi
//
//  Created by toveta on Thu Oct 04 2001.
//
//  --- 移植メモ ---------------------------------------------------------------
//  原ファイルはログ出力マクロだけを定義していた（宣言・型は持たない）。
//
//      static __inline__ void Stop_the_NSLog(NSString *format,...)
//      //#define UNFATAL_LOG_NO_OUTPUT
//      「致命的でないログの出力を抑止する」オプションが有効な場合、
//      NSLog2 を無効化する。
//      #if defined UNFATAL_LOG_NO_OUTPUT
//      #define NSLog2 YES ? (void)0 : Stop_the_NSLog
//      #else
//      #define NSLog2 NSLog
//      #endif
//
//  移植後はマクロを使わない。ログはすべて
//      ty::logf(...)   // 原 NSLog / NSLog2 / NSLog3
//      ty::log(...)    // std::string 版
//  （ty/foundation/Log.h）に統一する。
//
//  原 UNFATAL_LOG_NO_OUTPUT の「致命的でないログを抑制する」動作は、
//      ty::setLogEnabled(false)   // 出力の有効/無効
//      ty::setLogSink(...)        // 出力先の差し替え
//  で実現する（LogLevel で致命的／非致命的を区別できる）。
//
//  したがってこのヘッダは互換のために残すコメントのみのヘッダであり、
//  宣言・マクロ・型は一切持たない。原 #define NSLog2 を使っていた箇所は
//  ty::logf(...) に置き換えること。
// =============================================================================
#ifndef TY_STOPNSLOG_H
#define TY_STOPNSLOG_H

// 宣言なし（上記コメント参照）

#endif  // TY_STOPNSLOG_H
