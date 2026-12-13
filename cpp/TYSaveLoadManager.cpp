//
//  TYSaveLoadManager.m
//  Tukuyomi
//
//  Created by toveta on Sun Mar 02 2003.
//  Copyright (c) 2003 toveta All rights reserved.
//
/*
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR 
 * IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES
 * OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. 
 * IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE FOR ANY 
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND 
 * &ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT 
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF 
 * THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "TYSaveLoadManager.h"

#include <string>

#include <foundation/Foundation.h>
#include "TYMainController.h"
#include "TYMiscUtil.h"

// 原 NSString* const（通知名・キー名）
const std::string TYDataSaveNotification = "TYDataSaveNotification";
const std::string TYSaveNumberKey = "TYSaveNumberKey";
const std::string TYSaveDateStringKey = "TYSaveDateStringKey";

namespace {

// 原 Localizable.strings（Japanese）の該当エントリ
constexpr char kLocalizedSave[] = "＜ＳＡＶＥ＞";
constexpr char kLocalizedLoad[] = "＜ＬＯＡＤ＞";
constexpr char kLocalizedBookmark[] = "しおり";
constexpr char kLocalizedWideSpace[] = "　";
constexpr char kLocalizedNoSaveDataDate[] = "－－－－－－－－－－－－－";
constexpr char kLocalizedSaveDateFormat[] = "%@月%@日　%@時%@分";

// 原 NSLocalizedString(@"WSPACE", nil)
std::string wideSpace() { return std::string(kLocalizedWideSpace); }

// 原 [NSString stringWithFormat:NSLocalizedString(@"NScrSaveDateFormat"), ...]
//   %@ を順に置き換える簡易実装。
std::string formatSaveDate(const std::string& month, const std::string& day,
                           const std::string& hour, const std::string& minute) {
    std::string format = kLocalizedSaveDateFormat;
    const std::string values[4] = {month, day, hour, minute};
    size_t position = 0;
    for (const std::string& value : values) {
        const size_t found = format.find("%@", position);
        if (found == std::string::npos) break;
        format.replace(found, 2, value);
        position = found + value.size();
    }
    return format;
}

}  // namespace

// 原 -init
TYSaveLoadManager::TYSaveLoadManager() {
    setNames(Array{Value(std::string(kLocalizedSave)), Value(std::string(kLocalizedLoad)),
                   Value(std::string(kLocalizedBookmark))});
}

TYSaveLoadManager::~TYSaveLoadManager() = default;

// 原 -setNames:
void TYSaveLoadManager::setNames(const Array& aArray) { names_ = aArray; }

// 原 -names
Array TYSaveLoadManager::names() const { return names_; }

// 原 -setNumber:
void TYSaveLoadManager::setNumber(int number) {
    dataNum = number;
    bookmarkArray = Array();
    existsArray_ = Array();

    for (int i = 0; i < number; ++i) {
        bookmarkArray.addObject(Value());
        existsArray_.addObject(Value());
    }
}

// 原 -number
int TYSaveLoadManager::number() const { return dataNum; }

// 原 -resetDateWithNumber:
void TYSaveLoadManager::resetDateWithNumber(int number) {
    if (dataNum < number || number <= 0) {
        return;
    }

    const std::string filename = format(SAVEDATA_NAME, number);
    const std::string path = stringByAppendingPathComponent(getNScrRootDirectory(), filename);

    // 原実装のブックマーク名組み立て
    std::string bookMark = names_.count() > 2 ? names_.objectAtIndex(2).stringValue()
                                             : std::string(kLocalizedBookmark);
    bookMark += TYWideCharDecimalString(number);
    if (number < 10) {
        bookMark += wideSpace();
    }
    bookMark += wideSpace();

    const bool exists = file::exists(path);
    if (!exists) {
        bookMark += std::string(kLocalizedNoSaveDataDate);
    } else {
        // 原: fileAttributesAtPath: の NSFileModificationDate を "%m,%d,%H,%M" で整形
        const Date aDate = Date::dateWithTimeIntervalSince1970(
            static_cast<double>(file::modificationTime(path)));
        const std::string dateStr = aDate.descriptionWithCalendarFormat("%m,%d,%H,%M");
        const std::vector<std::string> calArray = componentsSeparatedByString(dateStr, ",");

        std::string month;
        std::string day;
        std::string hour;
        std::string minute;
        if (calArray.size() > 0) month = TYWideCharDecimalStringWithString(calArray[0]);
        if (calArray.size() > 1) day = TYWideCharDecimalStringWithString(calArray[1]);
        if (calArray.size() > 2) hour = TYWideCharDecimalStringWithString(calArray[2]);
        if (calArray.size() > 3) minute = TYWideCharDecimalStringWithString(calArray[3]);

        bookMark += formatSaveDate(month, day, hour, minute);
    }

    bookmarkArray.replaceObjectAtIndex(static_cast<size_t>(number - 1), Value(bookMark));
    existsArray_.replaceObjectAtIndex(static_cast<size_t>(number - 1), Value(exists));
}

// 原 -dataLoad
void TYSaveLoadManager::dataLoad() {
    if (!loaded) {
        loaded = true;
        // Load されていなければセーブデータファイルを検索
        for (int i = 1; i <= dataNum; ++i) {
            resetDateWithNumber(i);
        }
    }
}

// 原 -dateStrings:
Array TYSaveLoadManager::dateStrings(bool isLoad) {
    const std::string strTitle =
        names_.count() > (isLoad ? 1u : 0u) ? names_.objectAtIndex(isLoad ? 1 : 0).stringValue()
                                           : std::string();

    dataLoad();

    Array result;
    result.addObject(Value(strTitle));
    result.addObjectsFromArray(bookmarkArray);
    return result;
}

// 原 -existsArray
Array TYSaveLoadManager::existsArray() const { return existsArray_; }


