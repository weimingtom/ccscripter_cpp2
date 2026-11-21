// =============================================================================
//  ty/TYArgment.h
//  移植元：source/Parser/TYArgment.h
//  著作権表示は cpp/COPYRIGHT.txt（原 COPYRIGHT.txt）を参照。
// =============================================================================
#ifndef TY_TYARGMENT_H
#define TY_TYARGMENT_H

#include <string>

#include "Foundation.h"

namespace ty {

// 変数の型（原 typedef enum）
enum TYVarType {
    TYNotVarType = 0,
    TYStringVarType = 1,
    TYIntVarType = 2,
    TYArrayVarType = 3,
    TYDigitVarTypeMask = 2,
};

// 引数の型（原 typedef enum）
enum TYArgType {
    TYDigitArgType,
    TYConstStringArgType,
    TYIntVarArgType,
    TYStringVarArgType,
    TYAliasArgType,
    TYFchkArgType,
};

// Nスクの引数のベースクラス。
// 原実装では NSNumber / NSString のカテゴリで実装されていたが、
// 移植後は明示的なクラス階層にしている（各サブクラスのヘッダを参照）。
class TYArgment : public Object {
public:
    TYArgment() = default;
    ~TYArgment() override = default;

    std::string className() const override { return "TYArgment"; }

    // 下記メソッドのうち必要なものをオーバーライドする。
    // 既定実装は原コードと同じく例外（TYNSCRInvalidContextException）を投げる。
    virtual Value varID() const;
    virtual TYVarType varType() const;
    virtual TYArgType argType() const;
    virtual Value intNumber() const;
    virtual std::string stringObj() const;
    virtual std::string rawString() const;

    // 原 -(int)intValue
    int intValue() const { return intNumber().intValue(); }

    // 原コードで NSString のメソッドとして呼ばれている箇所のための便宜
    // （例：[ [ argments objectAtIndex:1 ] isEqualToString:@"clear" ]）
    bool isEqualToString(const std::string& text) const { return stringObj() == text; }
    bool isArgType(TYArgType type) const { return argType() == type; }
    // 原 NSString -lowercaseString 相当（引数種別の判定に使われる）
    std::string lowercaseString() const;

    std::string description() const override { return rawString(); }
};

// 引数比較用のフラグ（下位 3 ビットで比較結果を表す）
enum TYOpType {
    TYEqualOpType = 2,
    TYNotEqualOpType = 1 | 4,
    TYGreatThanOpTYpe = 4,
    TYGreatOrEqualOpType = 2 | 4,
    TYLessThanOpType = 1,
    TYLessOrEqualOpType = 1 | 2,
};

// 引数比較用の関数（原 BOOL TYCompareArgment(id,id,TYOpType)）
bool TYCompareArgment(const TYArgment& left, const TYArgment& right, TYOpType op);

// 所有権付きの引数ポインタ
using ArgmentPtr = Ptr<TYArgment>;

// 引数リスト。要素は Value（内部に ArgmentPtr を保持する）。
// 原コードの NSMutableArray *argments に対応する。
using Argments = Array;

// 引数リストから TYArgment を取り出す。範囲外・型違いは空ポインタ。
ArgmentPtr argmentAt(const Argments& argments, int index);

// Argments に引数を追加する（原 [argments addObject:] 相当）
void addArgment(Argments& argments, ArgmentPtr argment);

}  // namespace ty

#endif  // TY_TYARGMENT_H
