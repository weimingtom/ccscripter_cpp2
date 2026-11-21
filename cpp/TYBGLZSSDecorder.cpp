// =============================================================================
//  ty/TYBGLZSSDecorder.cpp
//  移植元：source/TYBGLZSSDecorder.m
//
//  TYBGLZSSDecorder.m
//  Tukuyomi
//
//  Created by toveta on Sat Nov 02 2002.
//  Copyright (c) 2002 toveta All rights reserved.
// =============================================================================
//
//  （原ファイルに BSD ライセンスブロックは無い。ヘッダ側のコメントのみ。）
//
#include "TYBGLZSSDecorder.h"

#include "foundation/Log.h"
#include "lzss.h"

namespace ty {

// 原実装のファイルスコープ静的変数（名前だけ移植用に接頭辞を付けた）
static Data g_decodeData;   // 原 static NSData *decodeData;
static int g_encode_size;   // 原 static int encode_size
static int g_original_size; // 原 static int original_size
static bool g_is_end;       // 原 static BOOL is_end;

// 原 +(NSData*)decodeWithFileHandle:(NSFileHandle*)fh encode_size:(int)e original_size:(int)o
//
// 移植メモ：原実装は
//     [NSThread detachNewThreadSelector:@selector(decode:) ...]
//     while(!is_end) [[NSRunLoop currentRunLoop] runUntilDate:...];
// として別スレッドで展開し、GUI の応答性を保っていた。
// C++ 移植にはスレッド／ランループの抽象（foundation/Scheduler.h）があるが、
// この API は「展開し終わった Data を返す」同期 API であり、呼び出し側
// （TYNsaArchiver::unArchivedFile）も同期呼び出ししかしていないため、
// 移植後は同じ処理をそのまま同期実行する（結果は等価）。
Data TYBGLZSSDecorder::decodeWithFileHandle(FileHandle& fh, int encode_size, int original_size) {
    if (encode_size < 0 || original_size < 0) {
        logf("TYBGLZSSDecorder: negative size (encode=%d original=%d)", encode_size, original_size);
        return Data();
    }

    g_is_end = false;
    g_encode_size = encode_size;
    g_original_size = original_size;

    decode(fh);  // 原実装ではこの呼び出しが別スレッドで走る

    return g_decodeData;
}

// private
// 原 +(void)decode:(NSFileHandle*)fh
void TYBGLZSSDecorder::decode(FileHandle& fh) {
    g_decodeData = TYDataWithLzssDecodeFromFile(
        fh, static_cast<size_t>(g_encode_size), static_cast<size_t>(g_original_size));
    g_is_end = true;
}

}  // namespace ty
