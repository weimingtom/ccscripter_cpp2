// =============================================================================
//  ty/TYScripterValues.h
//  移植元：source/TYScripterValues.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYSCRIPTERVALUES_H
#define TY_TYSCRIPTERVALUES_H

#include "Foundation.h"
#include "TYSaveDataCoding.h"

namespace ty {

inline constexpr int NUM_OF_VALUES = 10000;

// ユーザー定義変数を格納するオブジェクト。
class TYScripterValues : public Object, public TYSaveDataCoding {
public:
    TYScripterValues();
    ~TYScripterValues() override = default;

    std::string className() const override { return "TYScripterValues"; }

    // 原 +ScripterValues
    static Ptr<TYScripterValues> ScripterValues();
    // 原 +setMinGlobalNo:
    static void setMinGlobalNo(int aInt);
    static int minGlobalNo();

    // 原 -initScripterValues
    Ptr<TYScripterValues> initScripterValues();

    Value getStringValue(Value idno);
    Value getIntValue(Value idno);
    void setStringValue(Value idno, const std::string& setString);
    void setIntValue(Value idno, Value setNumber);
    void setArrayLine(Value idno, Array aArray);
    void setIntLimitID(Value idno, Value aLow, Value aHigh);

    void defineArrayValue(Array aArray);

    bool loadGlobalValues(const std::string& path);
    bool saveGlobalValues(const std::string& path);
    void margeGlobalValues(TYScripterValues* margeValues);
    void resetGame();

    // TYSaveDataCoding
    Value encodeWithSaveData() const override;
    void decodeWithSaveData(Object* object) override;

private:
    int values_[NUM_OF_VALUES] = {0,};
    std::vector<std::string> strValues_;
    Dictionary arrayValues_;
    Dictionary limitDict_;
};

}  // namespace ty

#endif  // TY_TYSCRIPTERVALUES_H
