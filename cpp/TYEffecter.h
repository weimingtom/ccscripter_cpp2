// =============================================================================
//  ty/TYEffecter.h
//  移植元：source/TYEffecter.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYEFFECTER_H
#define TY_TYEFFECTER_H

#include <string>

#include "Foundation.h"

namespace ty {

// 原コードでは @interface の外（一部は @interface の中）に enum が置かれ、
// 列挙子がグローバルに見えていた。移植後は名前空間スコープに置く。
enum TYEffectType {
    TYEffectCached = 0,          // 変更しない。キャッシングのみ
    TYEffectInstant,             // 一瞬で表示
    TYEffectLeftShutter,         // 2  左シャッター
    TYEffectRightShutter,        // 3  右シャッター
    TYEffectTopShutter,          // 4  上シャッター
    TYEffectBottomShutter,       // 5  下シャッター
    TYEffectLeftCartain,         // 6  左カーテン
    TYEffectRightCartain,        // 7  右カーテン
    TYEffectTopCartain,          // 8  上カーテン
    TYEffectBottomCartain,       // 9  下カーテン
    TYEffectCrossFadeWithPixel,  // 10 ピクセル単位のクロスフェード
    TYEffectLeftScroll,          // 11 左からスクロール
    TYEffectRightScroll,         // 12 右からスクロール
    TYEffectTopScroll,           // 13 上からスクロール
    TYEffectBottomScroll,        // 14 下からスクロール
    TYEffectFadeWithMask,        // 15 マスクパターンによるフェード。
    TYEffectMosaicOut,           // 16 モザイクアウト
    TYEffectMosaicIn,            // 17 モザイクイン
    TYEffectCrossFadeWithMask,   // 18 マスクパターンによるクロスフェード
};

// エフェクトの方向
enum TYEffectDirection {
    TYTopDirection = 1,
    TYBottomDirection = 2,
    TYLeftDirection = 4,
    TYRightDirection = 8,
};

// 特殊なエフェクト番号
enum {
    TYEffectNoWindow = -2,
    TYEffectNoLocal = -1,
    TYEffectNoChached = 0,
    TYEffectNoInstant = 1,
};

class TYEffectRegister;

// エフェクト情報の管理、エフェクト画像の生成管理、更新タイマイベントの実行を行うクラスです。もう使ってないけど。
class TYEffecter : public Object {
public:
    TYEffecter();
    ~TYEffecter() override;

    std::string className() const override { return "TYEffecter"; }

    // 原 +effecter
    static TYEffecter* effecter();

    void setEffectNo(int effectNo, int effectType, int time, const std::string& path);
    void setBeforeImage(Ptr<Image> aImage);
    Ptr<Image> beforeImage() const { return beforeImage_; }

    // エフェクト効果開始準備
    bool startEffect(Ptr<Image> newImage, int effectNo);
    // エフェクトのかかったイメージを取得（原 -(BOOL)getEffectionImage:(NSImage**)drawImage）
    bool getEffectionImage(Ptr<Image>* drawImage);

protected:
    Dictionary ty_effectDict;  // ユーザー定義エフェクト番号格納辞書
    Date startDate;            // エフェクト開始時刻
    double beforeParsentage = 0.0;
    Ptr<TYEffectRegister> nowEffect;
    Ptr<Image> beforeImage_;  // 原 beforeImage（同名 getter があるため末尾 _）
    Ptr<Image> afterImage;
    Ptr<Image> nowImage;
};

// 辞書に登録されるエフェクトオブジェクト
class TYEffectRegister : public Object {
public:
    TYEffectRegister(int type, int time, const std::string& path);
    ~TYEffectRegister() override = default;

    // 原 +effectRegisterType:time:path:
    static Ptr<TYEffectRegister> effectRegisterType(int type, int time, const std::string& path);

    std::string className() const override { return "TYEffectRegister"; }

    int getType() const { return ty_effectType; }
    int getTime() const { return ty_time; }
    std::string getPath() const { return ty_path; }

protected:
    int ty_effectType = 0;
    int ty_time = 0;
    std::string ty_path;
};

// エフェクト定義（原 typedef struct tyEffectDefinition）
struct TYEffectDefinition {
    TYEffectType type = TYEffectCached;
    int time = 0;
    std::string path;  // 原 NSString *path
};

// 原 static __inline__ TYMakeEffectDefinition
inline TYEffectDefinition TYMakeEffectDefinition(TYEffectType aType, int aTime,
                                                 const std::string& aPath) {
    TYEffectDefinition effdef;
    effdef.type = aType;
    effdef.time = aTime;
    effdef.path = aPath;
    return effdef;
}

// NSValue はクラスクラスタなのでオブジェクトを含む構造体を管理するにはラッパを作るしかないわけで。
// 移植後は構造体をそのまま保持する（NSValue に相当する型が無いため）。
class TYEffectDefinitionValue : public Object {
public:
    explicit TYEffectDefinitionValue(const TYEffectDefinition& aDefinition);
    ~TYEffectDefinitionValue() override = default;

    // 原 +valueWithEffectDefinition:
    static Ptr<TYEffectDefinitionValue> valueWithEffectDefinition(
        const TYEffectDefinition& aDefinition);

    std::string className() const override { return "TYEffectDefinitionValue"; }

    // 原 -getValue:（第 2 波で def へコピーする）
    void getValue(TYEffectDefinition* buffer) const;
    // 移植後の追加 API：値として取り出す（.cpp の可読性のため）
    const TYEffectDefinition& definition() const { return value; }

protected:
    TYEffectDefinition value;  // 原 NSValue *value
};

}  // namespace ty

#endif  // TY_TYEFFECTER_H
