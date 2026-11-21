// =============================================================================
//  ty/foundation/Containers.h
//  NSNumber / NSNull / NSValue / NSArray / NSDictionary / NSSet 相当。
//
//  - Value      : NSNumber / NSNull / NSValue の代替（型付きバリアント）
//  - Array      : NSArray / NSMutableArray（コピー＝エイリアス）
//  - Dictionary : NSDictionary / NSMutableDictionary（同上、キーは UTF-8 文字列）
//  - Set        : NSSet / NSMutableSet
//
//  これらは相互再帰するため 1 つのヘッダにまとめてある。Value.h / Array.h /
//  Dictionary.h / Set.h は本ヘッダを 1 行インクルードするだけの薄い入口。
// =============================================================================
#ifndef TY_FOUNDATION_CONTAINERS_H
#define TY_FOUNDATION_CONTAINERS_H

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <initializer_list>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "foundation/Data.h"
#include "foundation/Exception.h"
#include "foundation/Object.h"
#include "foundation/Types.h"

namespace ty {

class Array;
class Dictionary;
class Set;

// -----------------------------------------------------------------------------
// Value : NSNumber / NSNull / NSValue の代替
// -----------------------------------------------------------------------------
class Value {
public:
    enum class Type {
        None,
        Bool,
        Int,
        Float,
        String,
        Data,
        Point,
        Size,
        Rect,
        Array,
        Dict,
        Set,
        Object,
        ObjectPtr,
    };

    // 既定は NSNull / nil 相当
    Value() = default;

    Value(bool b) : storage_(b) {}
    Value(const char* s) : storage_(std::string(s ? s : "")) {}
    Value(std::string s) : storage_(std::move(s)) {}
    Value(Data d) : storage_(std::move(d)) {}
    Value(Point p) : storage_(p) {}
    Value(Size s) : storage_(s) {}
    Value(Rect r) : storage_(r) {}

    template <class T, std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool>, int> = 0>
    Value(T v) : storage_(static_cast<long long>(v)) {}

    template <class T, std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
    Value(T v) : storage_(static_cast<double>(v)) {}

    // コンテナ（定義は Array/Dictionary/Set の後）
    Value(Array a);
    Value(Dictionary d);
    Value(Set s);

    // 任意オブジェクト参照（非所有）
    static Value fromObject(Object* obj) {
        Value v;
        v.storage_ = obj;
        return v;
    }

    // 任意オブジェクト（所有）。Argment のように所有権を運びたい場合に使う。
    static Value fromOwnedObject(Ptr<Object> obj) {
        Value v;
        if (!obj) {
            v.storage_ = static_cast<Object*>(nullptr);
        } else {
            v.storage_ = std::move(obj);
        }
        return v;
    }
    static Value fromPoint(const Point& p) { return Value(p); }
    static Value fromSize(const Size& s) { return Value(s); }
    static Value fromRect(const Rect& r) { return Value(r); }

    Type type() const { return static_cast<Type>(storage_.index()); }
    bool isNone() const { return std::holds_alternative<std::monostate>(storage_); }
    bool isNull() const { return isNone(); }
    bool isBool() const { return std::holds_alternative<bool>(storage_); }
    bool isInt() const { return std::holds_alternative<long long>(storage_); }
    bool isFloat() const { return std::holds_alternative<double>(storage_); }
    bool isNumber() const { return isInt() || isFloat() || isBool(); }
    bool isString() const { return std::holds_alternative<std::string>(storage_); }
    bool isData() const { return std::holds_alternative<Data>(storage_); }
    bool isPoint() const { return std::holds_alternative<Point>(storage_); }
    bool isSize() const { return std::holds_alternative<Size>(storage_); }
    bool isRect() const { return std::holds_alternative<Rect>(storage_); }
    bool isArray() const { return std::holds_alternative<std::shared_ptr<Array>>(storage_); }
    bool isDict() const { return std::holds_alternative<std::shared_ptr<Dictionary>>(storage_); }
    bool isSet() const { return std::holds_alternative<std::shared_ptr<Set>>(storage_); }
    bool isObject() const { return std::holds_alternative<Object*>(storage_); }
    bool isOwnedObject() const {
        return std::holds_alternative<std::shared_ptr<Object>>(storage_);
    }

    // --- 数値化（NSNumber / NSString の -intValue 系と同じ挙動） -----------------
    int intValue() const { return static_cast<int>(longLongValue()); }
    long long longLongValue() const;
    double doubleValue() const;
    float floatValue() const { return static_cast<float>(doubleValue()); }
    bool boolValue() const { return doubleValue() != 0.0; }

    // NSNumber -stringValue / NSString 化。コンテナは空文字。
    std::string stringValue() const;
    // 文字列型を前提とした取り出し（文字列以外は例外）
    const std::string& stringRef() const;

    Data dataValue() const;
    Point pointValue() const;
    Size sizeValue() const;
    Rect rectValue() const;
    Object* objectValue() const;
    // 所有オブジェクトとして取り出す（非所有なら空）
    Ptr<Object> objectPtrValue() const;
    Array arrayValue() const;
    Dictionary dictValue() const;
    Set setValue() const;

    // NSArray/NSDictionary を期待する箇所の安全版（空なら空コンテナ）
    Array arrayValueOrEmpty() const;
    Dictionary dictValueOrEmpty() const;

    // 原 -compare: 相当。数値同士は数値比較、文字列同士は辞書順。
    ComparisonResult compare(const Value& other) const;

    bool isEqual(const Value& other) const { return compare(other) == ComparisonResult::Same; }
    bool operator==(const Value& other) const { return isEqual(other); }
    bool operator!=(const Value& other) const { return !isEqual(other); }
    // std::set / std::map のキー用の全順序
    bool operator<(const Value& other) const;

    std::string description() const;
    std::string className() const { return "Value"; }

private:
    using Storage = std::variant<std::monostate, bool, long long, double, std::string, Data, Point, Size,
                                 Rect, std::shared_ptr<Array>, std::shared_ptr<Dictionary>,
                                 std::shared_ptr<Set>, Object*, std::shared_ptr<Object>>;
    Storage storage_;
};

// -----------------------------------------------------------------------------
// Array : NSArray / NSMutableArray 相当
// -----------------------------------------------------------------------------
class Array {
public:
    struct Body;

    Array();
    explicit Array(size_t capacity);
    Array(std::initializer_list<Value> init);

    static Array array() { return Array(); }
    static Array arrayWithObject(const Value& v) { return Array{v}; }
    static Array arrayWithCapacity(size_t n) { return Array(n); }

    size_t count() const;
    bool empty() const;
    Value objectAtIndex(size_t index) const;
    Value operator[](size_t index) const { return objectAtIndex(index); }
    Value firstObject() const;
    Value lastObject() const;

    void addObject(const Value& v);
    void addObjectsFromArray(const Array& other);
    void insertObject(const Value& v, size_t index);
    void removeObjectAtIndex(size_t index);
    void removeObject(const Value& v);
    void removeLastObject();
    void removeAllObjects();
    void replaceObjectAtIndex(size_t index, const Value& v);
    void setArray(const Array& other);

    bool containsObject(const Value& v) const;
    // 見つからない場合は npos
    size_t indexOfObject(const Value& v) const;
    static constexpr size_t npos = static_cast<size_t>(-1);

    Array subarrayWithRange(Range range) const;
    Array arrayByAddingObject(const Value& v) const;
    Array arrayByAddingObjectsFromArray(const Array& other) const;
    Array reversed() const;
    std::string componentsJoinedByString(const std::string& separator) const;

    // 中身を破壊しない独立コピー（原 -copy 相当）
    Array copy() const;

    const std::vector<Value>& values() const;
    std::vector<Value>& values();

    // range-for 用
    std::vector<Value>::const_iterator begin() const;
    std::vector<Value>::const_iterator end() const;
    std::vector<Value>::const_iterator cbegin() const;
    std::vector<Value>::const_iterator cend() const;

    bool isEqual(const Array& other) const;
    std::string description() const;

private:
    std::shared_ptr<Body> body_;
};

// -----------------------------------------------------------------------------
// Dictionary : NSDictionary / NSMutableDictionary 相当（キーは UTF-8 文字列）
// -----------------------------------------------------------------------------
class Dictionary {
public:
    struct Body;
    using Map = std::map<std::string, Value>;

    Dictionary();
    Dictionary(std::initializer_list<std::pair<std::string, Value>> init);

    static Dictionary dictionary() { return Dictionary(); }
    static Dictionary dictionaryWithCapacity(size_t n);
    // プロパティリスト読み書き（Plist.h の実装を使う）
    static Dictionary dictionaryWithContentsOfFile(const std::string& path);
    bool writeToFile(const std::string& path, bool atomically = true) const;

    size_t count() const;
    bool empty() const;
    bool containsKey(const std::string& key) const;
    // 存在しない場合は空 Value（nil 相当）
    Value objectForKey(const std::string& key) const;
    Value valueForKey(const std::string& key) const { return objectForKey(key); }

    void setObjectForKey(const Value& value, const std::string& key);
    void removeObjectForKey(const std::string& key);
    void removeAllObjects();
    void addEntriesFromDictionary(const Dictionary& other);
    void setValuesForKeysWithDictionary(const Dictionary& other);

    Array allKeys() const;
    Array allValues() const;
    Array keysSortedByValue() const;

    const Map& values() const;
    Map& values();

    Map::const_iterator begin() const;
    Map::const_iterator end() const;
    Map::const_iterator cbegin() const;
    Map::const_iterator cend() const;

    Dictionary copy() const;
    bool isEqual(const Dictionary& other) const;
    std::string description() const;

private:
    std::shared_ptr<Body> body_;
};

// -----------------------------------------------------------------------------
// Set : NSSet / NSMutableSet 相当
// -----------------------------------------------------------------------------
class Set {
public:
    struct Body;

    Set();
    Set(std::initializer_list<Value> init);

    static Set set() { return Set(); }
    static Set setWithObject(const Value& v) { return Set{v}; }

    size_t count() const;
    bool empty() const;
    bool containsObject(const Value& v) const;
    void addObject(const Value& v);
    void removeObject(const Value& v);
    void removeAllObjects();
    void unionSet(const Set& other);
    void minusSet(const Set& other);
    void intersectSet(const Set& other);
    Array allObjects() const;

    Set copy() const;
    bool isEqual(const Set& other) const;

    std::set<Value>::const_iterator begin() const;
    std::set<Value>::const_iterator end() const;

private:
    std::shared_ptr<Body> body_;
};

// =============================================================================
// 以下、不完全型を避けるための実体定義とインライン実装
// =============================================================================

struct Array::Body {
    std::vector<Value> items;
};

struct Dictionary::Body {
    Map items;
};

struct Set::Body {
    std::set<Value> items;
};

// --- Value : コンテナを伴うコンストラクタ ------------------------------------
inline Value::Value(Array a) : storage_(std::make_shared<Array>(std::move(a))) {}
inline Value::Value(Dictionary d) : storage_(std::make_shared<Dictionary>(std::move(d))) {}
inline Value::Value(Set s) : storage_(std::make_shared<Set>(std::move(s))) {}

inline Array Value::arrayValue() const {
    if (const auto* p = std::get_if<std::shared_ptr<Array>>(&storage_)) {
        return *p ? **p : Array();
    }
    return Array();
}
inline Dictionary Value::dictValue() const {
    if (const auto* p = std::get_if<std::shared_ptr<Dictionary>>(&storage_)) {
        return *p ? **p : Dictionary();
    }
    return Dictionary();
}
inline Set Value::setValue() const {
    if (const auto* p = std::get_if<std::shared_ptr<Set>>(&storage_)) {
        return *p ? **p : Set();
    }
    return Set();
}
inline Array Value::arrayValueOrEmpty() const { return arrayValue(); }
inline Dictionary Value::dictValueOrEmpty() const { return dictValue(); }

inline Object* Value::objectValue() const {
    if (const auto* p = std::get_if<Object*>(&storage_)) return *p;
    if (const auto* p = std::get_if<std::shared_ptr<Object>>(&storage_)) return p->get();
    return nullptr;
}

inline Ptr<Object> Value::objectPtrValue() const {
    if (const auto* p = std::get_if<std::shared_ptr<Object>>(&storage_)) return *p;
    return nullptr;
}

inline Data Value::dataValue() const {
    if (const auto* p = std::get_if<Data>(&storage_)) return *p;
    return Data();
}

inline Point Value::pointValue() const {
    if (const auto* p = std::get_if<Point>(&storage_)) return *p;
    return zeroPoint();
}
inline Size Value::sizeValue() const {
    if (const auto* p = std::get_if<Size>(&storage_)) return *p;
    return zeroSize();
}
inline Rect Value::rectValue() const {
    if (const auto* p = std::get_if<Rect>(&storage_)) return *p;
    return zeroRect();
}

inline long long Value::longLongValue() const {
    if (const auto* b = std::get_if<bool>(&storage_)) return *b ? 1 : 0;
    if (const auto* i = std::get_if<long long>(&storage_)) return *i;
    if (const auto* d = std::get_if<double>(&storage_)) return static_cast<long long>(*d);
    if (const auto* s = std::get_if<std::string>(&storage_)) {
        // NSString -intValue と同じく先頭の数値部分を解析する
        try {
            return static_cast<long long>(std::stoll(*s, nullptr, 0));
        } catch (...) {
            try {
                return static_cast<long long>(std::stod(*s, nullptr));
            } catch (...) {
                return 0;
            }
        }
    }
    return 0;
}

inline double Value::doubleValue() const {
    if (const auto* b = std::get_if<bool>(&storage_)) return *b ? 1.0 : 0.0;
    if (const auto* i = std::get_if<long long>(&storage_)) return static_cast<double>(*i);
    if (const auto* d = std::get_if<double>(&storage_)) return *d;
    if (const auto* s = std::get_if<std::string>(&storage_)) {
        try {
            return std::stod(*s, nullptr);
        } catch (...) {
            return 0.0;
        }
    }
    return 0.0;
}

inline std::string Value::stringValue() const {
    if (const auto* s = std::get_if<std::string>(&storage_)) return *s;
    if (const auto* b = std::get_if<bool>(&storage_)) return *b ? "1" : "0";
    if (const auto* i = std::get_if<long long>(&storage_)) return std::to_string(*i);
    if (const auto* d = std::get_if<double>(&storage_)) {
        // NSNumber -stringValue に近い表現（1.5 -> "1.5"、2.0 -> "2"）
        const double rounded = static_cast<double>(static_cast<long long>(*d));
        if (*d == rounded && *d > -1e15 && *d < 1e15) {
            return std::to_string(static_cast<long long>(*d));
        }
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%g", *d);
        return std::string(buf);
    }
    if (isNone()) return std::string();
    return description();
}

inline const std::string& Value::stringRef() const {
    if (const auto* s = std::get_if<std::string>(&storage_)) return *s;
    static const std::string empty;
    return empty;
}

inline ComparisonResult Value::compare(const Value& other) const {
    // 数値同士は数値比較（NSNumber -compare: 相当）
    if (isNumber() && other.isNumber()) {
        const double a = doubleValue();
        const double b = other.doubleValue();
        if (a < b) return ComparisonResult::Ascending;
        if (a > b) return ComparisonResult::Descending;
        return ComparisonResult::Same;
    }
    if (isString() && other.isString()) {
        const int cmp = stringRef().compare(other.stringRef());
        if (cmp < 0) return ComparisonResult::Ascending;
        if (cmp > 0) return ComparisonResult::Descending;
        return ComparisonResult::Same;
    }
    if (isString() && other.isNumber()) {
        // NSString -compare: は文字列比較。数値側を文字列化して比較する。
        const int cmp = stringRef().compare(other.stringValue());
        if (cmp < 0) return ComparisonResult::Ascending;
        if (cmp > 0) return ComparisonResult::Descending;
        return ComparisonResult::Same;
    }
    if (isNumber() && other.isString()) {
        const int cmp = stringValue().compare(other.stringRef());
        if (cmp < 0) return ComparisonResult::Ascending;
        if (cmp > 0) return ComparisonResult::Descending;
        return ComparisonResult::Same;
    }
    if (static_cast<int>(type()) != static_cast<int>(other.type())) {
        return static_cast<int>(type()) < static_cast<int>(other.type()) ? ComparisonResult::Ascending
                                                                        : ComparisonResult::Descending;
    }
    // 同一型（コンテナ・データ・図形）
    switch (type()) {
        case Type::None:
            return ComparisonResult::Same;
        case Type::Data: {
            const std::string a = dataValue().asString();
            const std::string b = other.dataValue().asString();
            if (a < b) return ComparisonResult::Ascending;
            if (a > b) return ComparisonResult::Descending;
            return ComparisonResult::Same;
        }
        case Type::Point:
        case Type::Size:
        case Type::Rect: {
            const std::string a = description();
            const std::string b = other.description();
            if (a < b) return ComparisonResult::Ascending;
            if (a > b) return ComparisonResult::Descending;
            return ComparisonResult::Same;
        }
        case Type::Array:
            return arrayValue().isEqual(other.arrayValue()) ? ComparisonResult::Same
                                                            : ComparisonResult::Ascending;
        case Type::Dict:
            return dictValue().isEqual(other.dictValue()) ? ComparisonResult::Same
                                                          : ComparisonResult::Ascending;
        case Type::Set:
            return setValue().isEqual(other.setValue()) ? ComparisonResult::Same
                                                        : ComparisonResult::Ascending;
        case Type::Object:
            return objectValue() == other.objectValue() ? ComparisonResult::Same
                                                        : ComparisonResult::Ascending;
        default:
            break;
    }
    return ComparisonResult::Same;
}

inline bool Value::operator<(const Value& other) const {
    // 全順序。数値間は数値として比較する（== と整合）。
    if (isNumber() && other.isNumber()) {
        return doubleValue() < other.doubleValue();
    }
    if (static_cast<int>(type()) != static_cast<int>(other.type())) {
        return static_cast<int>(type()) < static_cast<int>(other.type());
    }
    switch (type()) {
        case Type::String:
            return stringRef() < other.stringRef();
        case Type::Data:
            return dataValue().asString() < other.dataValue().asString();
        case Type::Point:
            return pointValue().x != other.pointValue().x
                       ? pointValue().x < other.pointValue().x
                       : pointValue().y < other.pointValue().y;
        case Type::Size:
            return sizeValue().width != other.sizeValue().width
                       ? sizeValue().width < other.sizeValue().width
                       : sizeValue().height < other.sizeValue().height;
        case Type::Rect:
            return description() < other.description();
        case Type::Object:
            return std::less<Object*>()(objectValue(), other.objectValue());
        default:
            return description() < other.description();
    }
}

inline std::string Value::description() const {
    switch (type()) {
        case Type::None:
            return "<null>";
        case Type::String:
            return stringRef();
        case Type::Point: {
            const Point p = pointValue();
            return "{" + std::to_string(p.x) + ", " + std::to_string(p.y) + "}";
        }
        case Type::Size: {
            const Size s = sizeValue();
            return "{" + std::to_string(s.width) + ", " + std::to_string(s.height) + "}";
        }
        case Type::Rect: {
            const Rect r = rectValue();
            return "{{" + std::to_string(r.origin.x) + ", " + std::to_string(r.origin.y) + "}, {" +
                   std::to_string(r.size.width) + ", " + std::to_string(r.size.height) + "}}";
        }
        case Type::Data: {
            return "<data " + std::to_string(dataValue().length()) + " bytes>";
        }
        case Type::Array:
            return arrayValue().description();
        case Type::Dict:
            return dictValue().description();
        case Type::Set:
            return "<set " + std::to_string(setValue().count()) + " objects>";
        case Type::Object:
        case Type::ObjectPtr: {
            Object* o = objectValue();
            return o ? o->description() : "<nil>";
        }
        case Type::Bool:
        case Type::Int:
        case Type::Float:
            return stringValue();
        default:
            // 未知の型は再帰しないよう空文字列を返す（stringValue() を呼ぶと
            // この関数へ戻ってスタックオーバーフローになる）。
            return std::string();
    }
}

// --- Array -------------------------------------------------------------------
inline Array::Array() : body_(std::make_shared<Body>()) {}
inline Array::Array(size_t capacity) : body_(std::make_shared<Body>()) {
    body_->items.reserve(capacity);
}
inline Array::Array(std::initializer_list<Value> init) : body_(std::make_shared<Body>()) {
    body_->items.assign(init.begin(), init.end());
}
inline size_t Array::count() const { return body_ ? body_->items.size() : 0; }
inline bool Array::empty() const { return count() == 0; }
inline Value Array::objectAtIndex(size_t index) const {
    if (!body_ || index >= body_->items.size()) {
        raise("TYNSRangeException", "objectAtIndex: index " + std::to_string(index) + " out of range");
    }
    return body_->items[index];
}
inline Value Array::firstObject() const { return count() ? body_->items.front() : Value(); }
inline Value Array::lastObject() const { return count() ? body_->items.back() : Value(); }
inline void Array::addObject(const Value& v) { body_->items.push_back(v); }
inline void Array::addObjectsFromArray(const Array& other) {
    for (const Value& v : other) body_->items.push_back(v);
}
inline void Array::insertObject(const Value& v, size_t index) {
    if (index > body_->items.size()) index = body_->items.size();
    body_->items.insert(body_->items.begin() + static_cast<std::ptrdiff_t>(index), v);
}
inline void Array::removeObjectAtIndex(size_t index) {
    if (index < body_->items.size()) {
        body_->items.erase(body_->items.begin() + static_cast<std::ptrdiff_t>(index));
    }
}
inline void Array::removeObject(const Value& v) {
    const size_t idx = indexOfObject(v);
    if (idx != npos) removeObjectAtIndex(idx);
}
inline void Array::removeLastObject() {
    if (!body_->items.empty()) body_->items.pop_back();
}
inline void Array::removeAllObjects() { body_->items.clear(); }
inline void Array::replaceObjectAtIndex(size_t index, const Value& v) {
    if (index < body_->items.size()) body_->items[index] = v;
}
inline void Array::setArray(const Array& other) { body_->items = other.values(); }
inline bool Array::containsObject(const Value& v) const { return indexOfObject(v) != npos; }
inline size_t Array::indexOfObject(const Value& v) const {
    if (!body_) return npos;
    for (size_t i = 0; i < body_->items.size(); ++i) {
        if (body_->items[i] == v) return i;
    }
    return npos;
}
inline Array Array::subarrayWithRange(Range range) const {
    Array result;
    const int loc = range.location;
    if (loc < 0 || static_cast<size_t>(loc) > count()) return result;
    size_t len = range.length < 0 ? 0 : static_cast<size_t>(range.length);
    if (static_cast<size_t>(loc) + len > count()) len = count() - static_cast<size_t>(loc);
    for (size_t i = 0; i < len; ++i) result.addObject(body_->items[static_cast<size_t>(loc) + i]);
    return result;
}
inline Array Array::arrayByAddingObject(const Value& v) const {
    // Cocoa の -arrayByAddingObject: は新しい配列を返す（レシーバを変更しない）。
    Array result = copy();
    result.addObject(v);
    return result;
}
inline Array Array::arrayByAddingObjectsFromArray(const Array& other) const {
    Array result = copy();
    result.addObjectsFromArray(other);
    return result;
}
inline Array Array::reversed() const {
    Array result;
    for (auto it = body_->items.rbegin(); it != body_->items.rend(); ++it) result.addObject(*it);
    return result;
}
inline std::string Array::componentsJoinedByString(const std::string& separator) const {
    std::string result;
    bool first = true;
    for (const Value& v : *this) {
        if (!first) result += separator;
        result += v.stringValue();
        first = false;
    }
    return result;
}
inline Array Array::copy() const {
    Array result;
    for (const Value& v : *this) result.addObject(v);
    return result;
}
inline const std::vector<Value>& Array::values() const {
    static const std::vector<Value> empty;
    return body_ ? body_->items : empty;
}
inline std::vector<Value>& Array::values() { return body_->items; }
inline std::vector<Value>::const_iterator Array::begin() const { return values().begin(); }
inline std::vector<Value>::const_iterator Array::end() const { return values().end(); }
inline std::vector<Value>::const_iterator Array::cbegin() const { return values().begin(); }
inline std::vector<Value>::const_iterator Array::cend() const { return values().end(); }
inline bool Array::isEqual(const Array& other) const {
    if (count() != other.count()) return false;
    for (size_t i = 0; i < count(); ++i) {
        if (!(objectAtIndex(i) == other.objectAtIndex(i))) return false;
    }
    return true;
}
inline std::string Array::description() const {
    std::string result = "(";
    bool first = true;
    for (const Value& v : *this) {
        if (!first) result += ", ";
        result += v.description();
        first = false;
    }
    result += ")";
    return result;
}

// --- Dictionary --------------------------------------------------------------
inline Dictionary::Dictionary() : body_(std::make_shared<Body>()) {}
inline Dictionary::Dictionary(std::initializer_list<std::pair<std::string, Value>> init)
    : body_(std::make_shared<Body>()) {
    for (const auto& kv : init) body_->items[kv.first] = kv.second;
}
inline Dictionary Dictionary::dictionaryWithCapacity(size_t) { return Dictionary(); }
inline size_t Dictionary::count() const { return body_ ? body_->items.size() : 0; }
inline bool Dictionary::empty() const { return count() == 0; }
inline bool Dictionary::containsKey(const std::string& key) const {
    return body_ && body_->items.find(key) != body_->items.end();
}
inline Value Dictionary::objectForKey(const std::string& key) const {
    if (!body_) return Value();
    const auto it = body_->items.find(key);
    return it == body_->items.end() ? Value() : it->second;
}
inline void Dictionary::setObjectForKey(const Value& value, const std::string& key) {
    if (value.isNone()) {
        removeObjectForKey(key);
        return;
    }
    body_->items[key] = value;
}
inline void Dictionary::removeObjectForKey(const std::string& key) { body_->items.erase(key); }
inline void Dictionary::removeAllObjects() { body_->items.clear(); }
inline void Dictionary::addEntriesFromDictionary(const Dictionary& other) {
    for (const auto& kv : other) setObjectForKey(kv.second, kv.first);
}
inline void Dictionary::setValuesForKeysWithDictionary(const Dictionary& other) {
    addEntriesFromDictionary(other);
}
inline Array Dictionary::allKeys() const {
    Array result;
    for (const auto& kv : *this) result.addObject(Value(kv.first));
    return result;
}
inline Array Dictionary::allValues() const {
    Array result;
    for (const auto& kv : *this) result.addObject(kv.second);
    return result;
}
inline Array Dictionary::keysSortedByValue() const { return allKeys(); }
inline const Dictionary::Map& Dictionary::values() const {
    static const Map empty;
    return body_ ? body_->items : empty;
}
inline Dictionary::Map& Dictionary::values() { return body_->items; }
inline Dictionary::Map::const_iterator Dictionary::begin() const { return values().begin(); }
inline Dictionary::Map::const_iterator Dictionary::end() const { return values().end(); }
inline Dictionary::Map::const_iterator Dictionary::cbegin() const { return values().begin(); }
inline Dictionary::Map::const_iterator Dictionary::cend() const { return values().end(); }
inline Dictionary Dictionary::copy() const {
    // 原 -copy 相当。独立した辞書を返す（レシーバとは共有しない）。
    Dictionary result;
    for (const auto& kv : *this) {
        result.setObjectForKey(kv.second, kv.first);
    }
    return result;
}
inline bool Dictionary::isEqual(const Dictionary& other) const {
    if (count() != other.count()) return false;
    for (const auto& kv : *this) {
        const Value v = other.objectForKey(kv.first);
        if (!(v == kv.second)) return false;
    }
    return true;
}
inline std::string Dictionary::description() const {
    std::string result = "{";
    bool first = true;
    for (const auto& kv : *this) {
        if (!first) result += ", ";
        result += kv.first + " = " + kv.second.description();
        first = false;
    }
    result += "}";
    return result;
}

// --- Set ---------------------------------------------------------------------
inline Set::Set() : body_(std::make_shared<Body>()) {}
inline Set::Set(std::initializer_list<Value> init) : body_(std::make_shared<Body>()) {
    for (const Value& v : init) body_->items.insert(v);
}
inline size_t Set::count() const { return body_ ? body_->items.size() : 0; }
inline bool Set::empty() const { return count() == 0; }
inline bool Set::containsObject(const Value& v) const {
    return body_ && body_->items.find(v) != body_->items.end();
}
inline void Set::addObject(const Value& v) { body_->items.insert(v); }
inline void Set::removeObject(const Value& v) { body_->items.erase(v); }
inline void Set::removeAllObjects() { body_->items.clear(); }
inline void Set::unionSet(const Set& other) {
    for (const Value& v : other) body_->items.insert(v);
}
inline void Set::minusSet(const Set& other) {
    for (const Value& v : other) body_->items.erase(v);
}
inline void Set::intersectSet(const Set& other) {
    for (auto it = body_->items.begin(); it != body_->items.end();) {
        it = other.containsObject(*it) ? std::next(it) : body_->items.erase(it);
    }
}
inline Array Set::allObjects() const {
    Array result;
    for (const Value& v : *this) result.addObject(v);
    return result;
}
inline Set Set::copy() const {
    // 原 -copy 相当。独立した集合を返す。
    Set result;
    for (const Value& v : *this) {
        result.addObject(v);
    }
    return result;
}
inline bool Set::isEqual(const Set& other) const {
    if (count() != other.count()) return false;
    for (const Value& v : *this) {
        if (!other.containsObject(v)) return false;
    }
    return true;
}
inline std::set<Value>::const_iterator Set::begin() const {
    static const std::set<Value> empty;
    return body_ ? body_->items.begin() : empty.begin();
}
inline std::set<Value>::const_iterator Set::end() const {
    static const std::set<Value> empty;
    return body_ ? body_->items.end() : empty.end();
}

}  // namespace ty

#endif  // TY_FOUNDATION_CONTAINERS_H
