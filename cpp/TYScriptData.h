// =============================================================================
//  ty/TYScriptData.h
//  移植元：source/TYScriptData.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYSCRIPTDATA_H
#define TY_TYSCRIPTDATA_H

#include "Foundation.h"

namespace ty {

// スクリプトファイルのデータを管理するユーティリティクラス。
class TYScriptData : public Object {
public:
    TYScriptData() = default;
    ~TYScriptData() override = default;

    std::string className() const override { return "TYScriptData"; }

    // public initializer（原 -initWithDirectory:）
    explicit TYScriptData(const std::string& path);

    // private initializer 群（移植後は static ファクトリ）
    static Ptr<TYScriptData> scriptDataWithTextFiles(const Array& pathArray);
    static Ptr<TYScriptData> scriptDataWithEncodingFile(const std::string& path);

    int lineOfLabel();
    int lineOfInstantLabelWithNowLine(int nowLine, bool reverse);

    Value stringAtIndex(int aInt);
    Value dataAtIndex(int aInt);

private:
    bool initFromDirectory(const std::string& path);
    bool initFromTextFiles(const Array& pathArray);
    bool initFromEncodingFile(const std::string& path);
};

}  // namespace ty

#endif  // TY_TYSCRIPTDATA_H
