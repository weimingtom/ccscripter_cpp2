// =============================================================================
//  ty/Foundation.h
//  原コードの
//      #import <Cocoa/Cocoa.h>
//      #import <Foundation/Foundation.h>
//  を置き換える傘头文件。
//
//  移植コードは原則これを 1 つインクルードすればよい。
// =============================================================================
#ifndef TY_FOUNDATION_H
#define TY_FOUNDATION_H

// --- 基本 -------------------------------------------------------------------
#include "foundation/Types.h"
#include "foundation/Object.h"
#include "foundation/Exception.h"
#include "foundation/Log.h"
#include "foundation/StringUtil.h"

// --- 値・コンテナ -----------------------------------------------------------
#include "foundation/Data.h"
#include "foundation/Containers.h"
#include "foundation/Array.h"
#include "foundation/Dictionary.h"
#include "foundation/Set.h"
#include "foundation/Value.h"

// --- 文字列・ファイル -------------------------------------------------------
#include "foundation/Encoding.h"
#include "foundation/CharacterSet.h"
#include "foundation/Scanner.h"
#include "foundation/FileHandle.h"
#include "foundation/FileManager.h"
#include "foundation/Date.h"
#include "foundation/Plist.h"
#include "foundation/Coder.h"

// --- 画像・テキスト ---------------------------------------------------------
#include "foundation/Color.h"
#include "foundation/Bitmap.h"
#include "foundation/Image.h"
#include "foundation/ImageCodec.h"
#include "foundation/Font.h"
#include "foundation/TextLayout.h"

// --- 制御 -------------------------------------------------------------------
#include "foundation/Notification.h"
#include "foundation/Scheduler.h"
#include "foundation/CommandReceiver.h"

// --- プラットフォーム -------------------------------------------------------
#include "platform/Platform.h"
#include "platform/Event.h"
#include "platform/View.h"
#include "platform/Window.h"
#include "platform/Menu.h"
#include "platform/Controls.h"
#include "platform/Dialog.h"
#include "platform/Audio.h"
#include "platform/Movie.h"
#include "platform/Application.h"

#endif  // TY_FOUNDATION_H
