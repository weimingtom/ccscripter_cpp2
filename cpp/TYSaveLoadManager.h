// =============================================================================
//  ty/TYSaveLoadManager.h
//  移植元：source/TYSaveLoadManager.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYSAVELOADMANAGER_H
#define TY_TYSAVELOADMANAGER_H

#include "Foundation.h"

namespace ty {

// セーブデータの一覧（ブックマーク名・存在フラグ）を管理する。
class TYSaveLoadManager : public Object {
public:
    TYSaveLoadManager();
    ~TYSaveLoadManager() override;

    std::string className() const override { return "TYSaveLoadManager"; }

    void setNames(const Array& aArray);
    Array names() const;
    void setNumber(int number);
    int number() const;
    void resetDateWithNumber(int number);
    void dataLoad();  // カレントディレクトリを走査してファイルをロードする
    // 原 -dateStrings:（内部で dataLoad を呼ぶため非 const）
    Array dateStrings(bool isLoad);
    Array existsArray() const;

protected:
    Array bookmarkArray;
    // 原 NSMutableArray *existsArray;（同名メソッド -existsArray があるため改名）
    Array existsArray_;
    // 原 NSArray *names;（同名メソッド -names があるため改名）
    Array names_;
    int dataNum = 0;
    bool loaded = false;
};

// 原 NSString* const
extern const std::string TYDataSaveNotification;
extern const std::string TYSaveNumberKey;
extern const std::string TYSaveDateStringKey;

}  // namespace ty

#endif  // TY_TYSAVELOADMANAGER_H
