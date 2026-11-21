// =============================================================================
//  ty/foundation/Plist.h
//  プロパティリスト（XML plist）の読み書き。NSDictionary/NSArray/NSString/
//  NSNumber/NSData/NSDate を Value に写像する。
//  依存を増やさないため自前の簡易 XML パーサで実装する。
// =============================================================================
#ifndef TY_FOUNDATION_PLIST_H
#define TY_FOUNDATION_PLIST_H

#include <string>

#include "foundation/Containers.h"
#include "foundation/Data.h"

namespace ty {

// 文字列をパースする。失敗時は空 Value（isNone() が真）。
Value parsePlist(const std::string& text);
Value parsePlistFile(const std::string& path);

// Value を XML plist 文字列にする。
std::string plistToString(const Value& value);
bool writePlistFile(const Value& value, const std::string& path);

// 先頭が plist かどうかの簡易判定
bool looksLikePlist(const std::string& text);

// Dictionary 専用の便利関数（原 +dictionaryWithContentsOfFile: 相当）
Dictionary dictionaryWithContentsOfFile(const std::string& path);

}  // namespace ty

#endif  // TY_FOUNDATION_PLIST_H
