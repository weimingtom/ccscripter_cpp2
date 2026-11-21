// =============================================================================
//  ty/foundation/Object.h
//  NSObject 相当。移植コードの全クラスの基底。
//  参照カウント（retain/release）は持たず、所有権は std::shared_ptr (Ptr<T>) で表す。
// =============================================================================
#ifndef TY_FOUNDATION_OBJECT_H
#define TY_FOUNDATION_OBJECT_H

#include <memory>
#include <string>
#include <utility>

namespace ty {

template <class T>
using Ptr = std::shared_ptr<T>;

// std::make_shared の短縮形。移植コードでは [[Foo alloc] init...] の置き換えに使う。
template <class T, class... Args>
Ptr<T> make(Args&&... args) {
    return std::make_shared<T>(std::forward<Args>(args)...);
}

class Object {
public:
    Object() = default;
    virtual ~Object() = default;

    // デバッグ用クラス名（原 -className 相当）
    virtual std::string className() const { return "Object"; }

    // 原 -isEqual: 相当。既定はポインタ同一性。
    virtual bool isEqual(const Object* other) const { return this == other; }

    // 原 -description 相当
    virtual std::string description() const { return className(); }

    // 原 -respondsToSelector: を置き換える能力問い合わせ。
    // 文字列セレクタは廃止したため、必要なクラスだけが true を返す。
    virtual bool isCommandReceiver() const { return false; }
};

}  // namespace ty

#endif  // TY_FOUNDATION_OBJECT_H
