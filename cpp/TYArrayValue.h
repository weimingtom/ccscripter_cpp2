// =============================================================================
//  ty/TYArrayValue.h
//  移植元：source/TYArrayValue.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYARRAYVALUE_H
#define TY_TYARRAYVALUE_H

#include "Foundation.h"

namespace ty {

// 配列変数クラス。
class TYArrayValue : public Object {
public:
    TYArrayValue(int idNo, Array limits);

    std::string className() const override { return "TYArrayValue"; }

    // 原 -initWithID:limits:
    static Ptr<TYArrayValue> arrayValueWithID(int idNo, Array limits);

    // 単体でセット
    void setNum(Value num, Array address);

    // 行に対して連続でセット
    void setNumbers(Array numbers, Array address);

    // 値を取得
    Value getNumOfAddress(Array address);

    int idNo() const { return idNo_; }
    const Array& limitArray() const { return limitArray_; }

    // 原 NSCoding（移植後は Coder）
    void encodeWithCoder(Coder& coder) const;
    bool decodeWithCoder(Coder& coder);

private:
    // 多次元アドレスから線形インデックスを求める
    int indexOfAddress(const Array& address) const;
    void ensureData();

    int idNo_ = 0;
    Array limitArray_;
    Data data_;
    int* dataPtr_ = nullptr;
    int lastLimit_ = 0;
};

}  // namespace ty

#endif  // TY_TYARRAYVALUE_H
