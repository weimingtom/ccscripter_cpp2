// =============================================================================
//  ty/TYLoopValue.h
//  移植元：source/TYLoopValue.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYLOOPVALUE_H
#define TY_TYLOOPVALUE_H

#include "Foundation.h"
#include "TYArgment.h"

namespace ty {

// スクリプトにおける "座標"（原 typedef struct tyScriptPoint）
struct TYScriptPoint {
    unsigned int line = 0;
    unsigned int column = 0;

    bool operator==(const TYScriptPoint& other) const {
        return line == other.line && column == other.column;
    }
};

// for~next ループの情報（原 typedef struct tyLoopStruct）
struct TYLoopStruct {
    TYScriptPoint point;  // ループ先頭の座標
    Value varNo;          // ループ変数（配列型も許すため Value）
    int limit = 0;
    int step = 0;
};

inline TYLoopStruct TYMakeLoopStruct(TYScriptPoint point, Value varNo, int limit, int step) {
    TYLoopStruct loop;
    loop.point = point;
    loop.varNo = std::move(varNo);
    loop.limit = limit;
    loop.step = step;
    return loop;
}

// スクリプト中のループ情報オブジェクト。
class TYLoopValue : public Object {
public:
    explicit TYLoopValue(const TYLoopStruct& loop);

    std::string className() const override { return "TYLoopValue"; }

    // 原 -initWithStruct:
    static Ptr<TYLoopValue> loopValueWithStruct(const TYLoopStruct& loop);

    const TYLoopStruct& loopStruct() const { return loop_; }
    TYLoopStruct& mutableLoopStruct() { return loop_; }

    // 原 NSCoding（移植後は Coder）。原実装は NSValue でラップしていた。
    void encodeWithCoder(Coder& coder) const;
    bool decodeWithCoder(Coder& coder);

private:
    TYLoopStruct loop_;
};

}  // namespace ty

#endif  // TY_TYLOOPVALUE_H
