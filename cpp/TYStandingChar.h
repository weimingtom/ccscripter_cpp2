// =============================================================================
//  ty/TYStandingChar.h
//  移植元：source/TYStandingChar.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYSTANDINGCHAR_H
#define TY_TYSTANDINGCHAR_H

#include <string>

#include "Foundation.h"
#include "TYSprite.h"

namespace ty {

// 立ちキャラ（左／中央／右）。
class TYStandingChar : public TYSprite {
public:
    // 原 +setUnderline: / +underline
    static void setUnderline(int aInt);
    static int underline();

    // 原 -initWithPosition:path:
    //   位置文字列が LD_LOCATE_LEFT/CENTER/RIGHT 以外なら nil を返すため、
    //   static ファクトリにして失敗時は空の Ptr を返す（規則 §3）。
    static Ptr<TYStandingChar> createWithPosition(const std::string& str, const std::string& aPath);

    ~TYStandingChar() override = default;

    std::string className() const override { return "TYStandingChar"; }

    void draw() override;

    // implementation of NSCoding
    void encodeWithCoder(Coder& coder) const override;
    bool decodeWithCoder(Coder& coder) override;

protected:
    // createWithPosition() からのみ生成する（位置文字列の検査はファクトリで行う）
    TYStandingChar(const std::string& str, const std::string& aPath);

    std::string position;
};

}  // namespace ty

#endif  // TY_TYSTANDINGCHAR_H
