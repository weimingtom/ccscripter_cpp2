// =============================================================================
//  cpp/tests/foundation_containers_test.cpp
//  ty/foundation/Containers.h（Value / Array / Dictionary / Set）と
//  ty/foundation/Data.h の挙動テスト。
//
//  方針：実装の内部構造ではなく「移植ガイド §4.2/§4.3 が定めたセマンティクス」
//  （コピー＝共有、Value の数値化、辞書のキー順など）を検証する。
// =============================================================================
#include <cstddef>
#include <string>
#include <utility>

#include "Foundation.h"

#include "test_support.h"

namespace {

// 例外名を検証する小さなヘルパ（原 NSException の name に対応）。
template <class Function>
bool throwsNamed(Function function, const std::string& expectedName) {
    try {
        function();
    } catch (const ty::Exception& error) {
        return error.name() == expectedName;
    } catch (...) {
        return false;
    }
    return false;
}

// Object* / Ptr<Object> のテスト用（className で識別できるようにする）。
class TestObject : public ty::Object {
public:
    explicit TestObject(std::string name) : name_(std::move(name)) {}
    std::string className() const override { return name_; }

private:
    std::string name_;
};

// -----------------------------------------------------------------------------
// Value : NSNumber / NSNull / NSValue 相当
// -----------------------------------------------------------------------------
void testValueTypes() {
    const ty::Value none;
    TS_CHECK(none.isNone());
    TS_CHECK(none.isNull());
    TS_CHECK(!none.isBool());
    TS_CHECK(!none.isNumber());
    TS_CHECK_EQ(none.stringValue(), std::string());

    TS_CHECK(ty::Value(true).isBool());
    TS_CHECK(ty::Value(7).isInt());
    TS_CHECK(ty::Value(1.5).isFloat());
    TS_CHECK(ty::Value("s").isString());
    TS_CHECK(ty::Value(ty::Data(2)).isData());
    TS_CHECK(ty::Value(ty::makePoint(1.0, 2.0)).isPoint());
    TS_CHECK(ty::Value(ty::makeSize(3.0, 4.0)).isSize());
    TS_CHECK(ty::Value(ty::makeRect(1.0, 2.0, 3.0, 4.0)).isRect());
    TS_CHECK(ty::Value(ty::Array()).isArray());
    TS_CHECK(ty::Value(ty::Dictionary()).isDict());
    TS_CHECK(ty::Value(ty::Set()).isSet());

    // isNumber は Bool/Int/Float のいずれか
    TS_CHECK(ty::Value(true).isNumber());
    TS_CHECK(ty::Value(3).isNumber());
    TS_CHECK(ty::Value(3.5).isNumber());
    TS_CHECK(!ty::Value("3").isNumber());

    // 型付きアクセサ
    TS_CHECK_EQ(ty::Value(ty::makePoint(1.0, 2.0)).pointValue().x, 1.0);
    TS_CHECK_EQ(ty::Value(ty::makeSize(3.0, 4.0)).sizeValue().height, 4.0);
    TS_CHECK_EQ(ty::Value(ty::makeRect(1.0, 2.0, 3.0, 4.0)).rectValue().size.width, 3.0);
    // 型違いのアクセサは既定値（ゼロ）を返す
    TS_CHECK_EQ(ty::Value("x").pointValue().x, 0.0);
}

void testValueCoercion() {
    // stringValue は NSNumber -stringValue 相当（Bool は "1"/"0"）
    TS_CHECK_EQ(ty::Value(true).stringValue(), std::string("1"));
    TS_CHECK_EQ(ty::Value(false).stringValue(), std::string("0"));
    TS_CHECK_EQ(ty::Value(42).stringValue(), std::string("42"));
    TS_CHECK_EQ(ty::Value(-7).stringValue(), std::string("-7"));
    TS_CHECK_EQ(ty::Value(1.5).stringValue(), std::string("1.5"));
    // 整数値の浮動小数は小数点以下を出さない（NSNumber -stringValue 相当）
    TS_CHECK_EQ(ty::Value(2.0).stringValue(), std::string("2"));
    TS_CHECK_EQ(ty::Value("abc").stringValue(), std::string("abc"));

    // intValue は「先頭の数値部分」を解析する（NSString -intValue 相当）
    TS_CHECK_EQ(ty::Value("42abc").intValue(), 42);
    TS_CHECK_EQ(ty::Value("   -7px").intValue(), -7);
    TS_CHECK_EQ(ty::Value("3.9").intValue(), 3);
    TS_CHECK_EQ(ty::Value("abc").intValue(), 0);
    TS_CHECK_EQ(ty::Value(12).intValue(), 12);
    TS_CHECK_EQ(ty::Value(true).intValue(), 1);

    // doubleValue / floatValue
    TS_CHECK_NEAR(ty::Value(2).doubleValue(), 2.0, 1e-12);
    TS_CHECK_NEAR(ty::Value("1.25").doubleValue(), 1.25, 1e-12);
    TS_CHECK_NEAR(ty::Value(true).doubleValue(), 1.0, 1e-12);
    TS_CHECK_NEAR(static_cast<double>(ty::Value(2).floatValue()), 2.0, 1e-6);

    // boolValue は「0 でないか」
    TS_CHECK(ty::Value(true).boolValue());
    TS_CHECK(!ty::Value(false).boolValue());
    TS_CHECK(!ty::Value(0).boolValue());
    TS_CHECK(ty::Value(3).boolValue());
    TS_CHECK(!ty::Value("0").boolValue());
    TS_CHECK(ty::Value("0.5").boolValue());

    // description（ログ用）
    TS_CHECK_EQ(ty::Value().description(), std::string("<null>"));
    TS_CHECK_EQ(ty::Value("text").description(), std::string("text"));
    TS_CHECK_EQ(ty::Value(ty::Data(4)).description(), std::string("<data 4 bytes>"));
    // 数値の description は stringValue と同じ表記（NSNumber -description 相当）
    TS_CHECK_EQ(ty::Value(3).description(), std::string("3"));
    TS_CHECK_EQ(ty::Value(1.5).description(), std::string("1.5"));
    TS_CHECK_EQ(ty::Value(true).description(), std::string("1"));
}

void testValueCompare() {
    using ty::ComparisonResult;

    // 数値同士は数値比較（文字列比較にならない）
    TS_CHECK(ty::Value(1).compare(ty::Value(2)) == ComparisonResult::Ascending);
    TS_CHECK(ty::Value(2).compare(ty::Value(2)) == ComparisonResult::Same);
    TS_CHECK(ty::Value(10).compare(ty::Value(9)) == ComparisonResult::Descending);
    TS_CHECK(ty::Value(2.5).compare(ty::Value(2)) == ComparisonResult::Descending);
    TS_CHECK(ty::Value(true).compare(ty::Value(2)) == ComparisonResult::Ascending);

    // 文字列同士は辞書順
    TS_CHECK(ty::Value("abc").compare(ty::Value("abd")) == ComparisonResult::Ascending);
    TS_CHECK(ty::Value("same").compare(ty::Value("same")) == ComparisonResult::Same);

    // 文字列 vs 数値は文字列化して比較する（"2" > "10"）
    TS_CHECK(ty::Value(2).compare(ty::Value("10")) == ComparisonResult::Descending);
    TS_CHECK(ty::Value("10").compare(ty::Value(2)) == ComparisonResult::Ascending);

    // 数値でも文字列でもない型同士は Value::Type の宣言順
    //   Point(6) > String(4)
    TS_CHECK(ty::Value(ty::makePoint(0.0, 0.0)).compare(ty::Value("x")) ==
             ComparisonResult::Descending);

    TS_CHECK(ty::Value(3) == ty::Value(3));
    TS_CHECK(ty::Value(3) != ty::Value(4));
    TS_CHECK(ty::Value("a").isEqual(ty::Value("a")));
    TS_CHECK(ty::Value().isEqual(ty::Value()));
}

void testValueTotalOrder() {
    // 数値は数値として比較する（std::set のキーに使えること）
    TS_CHECK(ty::Value(2) < ty::Value(10));
    TS_CHECK(!(ty::Value(10) < ty::Value(2)));
    TS_CHECK(ty::Value("a") < ty::Value("b"));
    // 型が違えば Value::Type の宣言順（Int(2) < String(4)）
    TS_CHECK(ty::Value(99) < ty::Value("a"));
    TS_CHECK(!(ty::Value("a") < ty::Value(99)));

    // Set は Value::operator< で並ぶ
    ty::Set ordered;
    ordered.addObject(ty::Value(10));
    ordered.addObject(ty::Value(2));
    ordered.addObject(ty::Value(7));
    const ty::Array all = ordered.allObjects();
    TS_CHECK_EQ(all.count(), static_cast<size_t>(3));
    if (all.count() == 3) {
        TS_CHECK_EQ(all.objectAtIndex(0).intValue(), 2);
        TS_CHECK_EQ(all.objectAtIndex(1).intValue(), 7);
        TS_CHECK_EQ(all.objectAtIndex(2).intValue(), 10);
    }
}

void testValueObjects() {
    TestObject objectA("A");
    const ty::Value nonOwned = ty::Value::fromObject(&objectA);
    TS_CHECK(nonOwned.isObject());
    TS_CHECK(!nonOwned.isOwnedObject());
    TS_CHECK(nonOwned.objectValue() == &objectA);
    TS_CHECK(nonOwned.objectPtrValue() == nullptr);
    // 非所有オブジェクトの description は Object::description（className）へ委譲される
    TS_CHECK_EQ(nonOwned.description(), std::string("A"));

    const ty::Ptr<TestObject> owned = ty::make<TestObject>("B");
    const ty::Value ownedValue = ty::Value::fromOwnedObject(owned);
    TS_CHECK(ownedValue.isOwnedObject());
    TS_CHECK(ownedValue.objectValue() == owned.get());
    TS_CHECK(ownedValue.objectPtrValue().get() == owned.get());
    TS_CHECK_EQ(ownedValue.objectValue()->className(), std::string("B"));
    TS_CHECK(ownedValue.objectPtrValue().use_count() >= 2);
    // 所有オブジェクト Value でも description/stringValue が無限再帰しないこと
    // （description ⇄ stringValue の相互再帰でスタックオーバーフローした不具合の回帰テスト）
    TS_CHECK_EQ(ownedValue.description(), std::string("B"));
    TS_CHECK_EQ(ownedValue.stringValue(), std::string("B"));

    // 空の所有ポインタは「非所有の nullptr」として保持される
    const ty::Value nullOwned = ty::Value::fromOwnedObject(nullptr);
    TS_CHECK(nullOwned.isObject());
    TS_CHECK(nullOwned.objectValue() == nullptr);
    TS_CHECK(nullOwned.objectPtrValue() == nullptr);
}

// -----------------------------------------------------------------------------
// Array : NSArray / NSMutableArray 相当
// -----------------------------------------------------------------------------
void testArrayBasics() {
    ty::Array array;
    TS_CHECK(array.empty());
    array.addObject(ty::Value(1));
    array.addObject(ty::Value("two"));
    array.addObject(ty::Value(ty::makePoint(3.0, 4.0)));
    TS_CHECK_EQ(array.count(), static_cast<size_t>(3));
    TS_CHECK(!array.empty());
    TS_CHECK_EQ(array.firstObject().intValue(), 1);
    TS_CHECK_EQ(array.objectAtIndex(1).stringValue(), std::string("two"));

    // コピーは共有（ObjC のオブジェクトポインタ代入と同じ）
    ty::Array alias = array;
    alias.addObject(ty::Value(4));
    TS_CHECK_EQ(array.count(), static_cast<size_t>(4));

    // copy() は中身を破壊しない独立コピー
    ty::Array independent = array.copy();
    TS_CHECK_EQ(independent.count(), static_cast<size_t>(4));
    independent.addObject(ty::Value(5));
    TS_CHECK_EQ(independent.count(), static_cast<size_t>(5));
    TS_CHECK_EQ(array.count(), static_cast<size_t>(4));  // 独立コピーなので元は変わらない

    // 範囲外アクセスは例外（原 TYNSRangeException）
    TS_CHECK(throwsNamed([&array] { array.objectAtIndex(99); }, "TYNSRangeException"));

    // range-for は要素を順に返す
    int sum = 0;
    for (const ty::Value& value : array) {
        if (value.isInt()) sum += value.intValue();
    }
    TS_CHECK_EQ(sum, 5);  // 1 + 4
}

void testArrayMutation() {
    // insertObject は範囲外のインデックスを末尾に丸める
    ty::Array array;
    array.addObject(ty::Value(1));
    array.insertObject(ty::Value(2), 99);
    TS_CHECK_EQ(array.count(), static_cast<size_t>(2));
    TS_CHECK_EQ(array.objectAtIndex(1).intValue(), 2);
    array.insertObject(ty::Value(0), 0);
    TS_CHECK_EQ(array.objectAtIndex(0).intValue(), 0);
    TS_CHECK_EQ(array.count(), static_cast<size_t>(3));

    // removeObjectAtIndex は範囲外で何もしない（例外を投げない）
    array.removeObjectAtIndex(99);
    TS_CHECK_EQ(array.count(), static_cast<size_t>(3));
    array.removeObjectAtIndex(0);
    TS_CHECK_EQ(array.count(), static_cast<size_t>(2));

    // removeObject は最初の一致だけを消す
    ty::Array duplicates;
    duplicates.addObject(ty::Value(1));
    duplicates.addObject(ty::Value(1));
    duplicates.removeObject(ty::Value(1));
    TS_CHECK_EQ(duplicates.count(), static_cast<size_t>(1));

    // removeLastObject / removeAllObjects
    duplicates.addObject(ty::Value(2));
    duplicates.removeLastObject();
    TS_CHECK_EQ(duplicates.count(), static_cast<size_t>(1));
    duplicates.removeAllObjects();
    TS_CHECK(duplicates.empty());
    duplicates.removeLastObject();  // 空でも落ちない
    TS_CHECK(duplicates.empty());

    // replaceObjectAtIndex は範囲内のみ反映、範囲外は無視
    ty::Array replaced;
    replaced.addObject(ty::Value(1));
    replaced.replaceObjectAtIndex(0, ty::Value(9));
    TS_CHECK_EQ(replaced.objectAtIndex(0).intValue(), 9);
    replaced.replaceObjectAtIndex(99, ty::Value(5));
    TS_CHECK_EQ(replaced.count(), static_cast<size_t>(1));

    // setArray は中身を差し替える（別名なので参照側にも見える）
    ty::Array target;
    target.addObject(ty::Value(1));
    ty::Array source;
    source.addObject(ty::Value(7));
    source.addObject(ty::Value(8));
    target.setArray(source);
    TS_CHECK_EQ(target.count(), static_cast<size_t>(2));

    // addObjectsFromArray / arrayByAddingObject
    ty::Array merged;
    merged.addObjectsFromArray(source);
    TS_CHECK_EQ(merged.count(), static_cast<size_t>(2));

    // 注意：arrayByAddingObject は新しい配列を返し、レシーバは変更しない
    //       （Cocoa の -arrayByAddingObject: と同じ）。
    ty::Array appendedOwner;
    appendedOwner.addObject(ty::Value(7));
    appendedOwner.addObject(ty::Value(8));
    const ty::Array appended = appendedOwner.arrayByAddingObject(ty::Value(9));
    TS_CHECK_EQ(appended.count(), static_cast<size_t>(3));
    TS_CHECK_EQ(appended.lastObject().intValue(), 9);
    TS_CHECK_EQ(appendedOwner.count(), static_cast<size_t>(2));  // 元は変わらない

    const ty::Array concatenated = appendedOwner.arrayByAddingObjectsFromArray(merged);
    TS_CHECK_EQ(concatenated.count(), static_cast<size_t>(4));
    TS_CHECK_EQ(appendedOwner.count(), static_cast<size_t>(2));
}

void testArraySearchAndSlice() {
    ty::Array haystack;
    haystack.addObject(ty::Value("a"));
    haystack.addObject(ty::Value("b"));
    TS_CHECK_EQ(haystack.indexOfObject(ty::Value("b")), static_cast<size_t>(1));
    TS_CHECK_EQ(haystack.indexOfObject(ty::Value("z")), ty::Array::npos);
    TS_CHECK(haystack.containsObject(ty::Value("a")));
    TS_CHECK(!haystack.containsObject(ty::Value("z")));

    ty::Array numbers;
    for (int i = 0; i < 5; ++i) numbers.addObject(ty::Value(i));

    // subarrayWithRange は範囲を切り詰める
    const ty::Array sub = numbers.subarrayWithRange(ty::makeRange(2, 10));
    TS_CHECK_EQ(sub.count(), static_cast<size_t>(3));
    if (sub.count() == 3) {
        TS_CHECK_EQ(sub.objectAtIndex(0).intValue(), 2);
        TS_CHECK_EQ(sub.objectAtIndex(2).intValue(), 4);
    }
    TS_CHECK_EQ(numbers.subarrayWithRange(ty::makeRange(9, 2)).count(), static_cast<size_t>(0));
    TS_CHECK_EQ(numbers.subarrayWithRange(ty::makeRange(0, 0)).count(), static_cast<size_t>(0));

    // componentsJoinedByString は各要素の stringValue() を連結する
    TS_CHECK_EQ(numbers.componentsJoinedByString(","), std::string("0,1,2,3,4"));
    TS_CHECK_EQ(ty::Array().componentsJoinedByString(","), std::string());
    TS_CHECK_EQ(ty::Array{ty::Value("x")}.componentsJoinedByString(","), std::string("x"));

    // reversed は逆順
    const ty::Array backwards = numbers.reversed();
    TS_CHECK_EQ(backwards.count(), static_cast<size_t>(5));
    if (backwards.count() == 5) {
        TS_CHECK_EQ(backwards.objectAtIndex(0).intValue(), 4);
    }

    // isEqual は要素比較
    ty::Array same;
    for (int i = 0; i < 5; ++i) same.addObject(ty::Value(i));
    TS_CHECK(numbers.isEqual(same));
    same.addObject(ty::Value(5));
    TS_CHECK(!numbers.isEqual(same));
}

// -----------------------------------------------------------------------------
// Dictionary : NSDictionary / NSMutableDictionary 相当
// -----------------------------------------------------------------------------
void testDictionary() {
    ty::Dictionary dict;
    dict.setObjectForKey(ty::Value(1), "one");
    dict.setObjectForKey(ty::Value("二"), "two");
    TS_CHECK_EQ(dict.count(), static_cast<size_t>(2));
    TS_CHECK(!dict.empty());
    TS_CHECK(dict.containsKey("one"));
    TS_CHECK(!dict.containsKey("three"));

    // 存在しないキーは none（nil 相当）
    const ty::Value missing = dict.objectForKey("nope");
    TS_CHECK(missing.isNone());
    TS_CHECK_EQ(dict.valueForKey("one").intValue(), 1);

    // 辞書はキー順（std::map）で列挙される
    ty::Dictionary ordered;
    ordered.setObjectForKey(ty::Value(1), "b");
    ordered.setObjectForKey(ty::Value(2), "a");
    ordered.setObjectForKey(ty::Value(3), "c");
    const ty::Array keys = ordered.allKeys();
    TS_CHECK_EQ(keys.count(), static_cast<size_t>(3));
    if (keys.count() == 3) {
        TS_CHECK_EQ(keys.objectAtIndex(0).stringValue(), std::string("a"));
        TS_CHECK_EQ(keys.objectAtIndex(1).stringValue(), std::string("b"));
        TS_CHECK_EQ(keys.objectAtIndex(2).stringValue(), std::string("c"));
    }
    const ty::Array values = ordered.allValues();
    TS_CHECK_EQ(values.count(), static_cast<size_t>(3));
    if (values.count() == 3) {
        TS_CHECK_EQ(values.objectAtIndex(0).intValue(), 2);  // キー "a" の値
    }

    // range-for もキー順
    std::string joinedKeys;
    for (const auto& entry : ordered) joinedKeys += entry.first;
    TS_CHECK_EQ(joinedKeys, std::string("abc"));

    // addEntriesFromDictionary は上書きマージ
    ty::Dictionary merged;
    merged.setObjectForKey(ty::Value(1), "x");
    ty::Dictionary other;
    other.setObjectForKey(ty::Value(2), "x");
    other.setObjectForKey(ty::Value(3), "y");
    merged.addEntriesFromDictionary(other);
    TS_CHECK_EQ(merged.count(), static_cast<size_t>(2));
    TS_CHECK_EQ(merged.objectForKey("x").intValue(), 2);

    // None を set するとそのキーは消える（nil 相当の削除）
    merged.setObjectForKey(ty::Value(), "x");
    TS_CHECK(!merged.containsKey("x"));

    // isEqual は内容比較
    ty::Dictionary left;
    ty::Dictionary right;
    left.setObjectForKey(ty::Value(1), "k");
    right.setObjectForKey(ty::Value(1), "k");
    TS_CHECK(left.isEqual(right));
    right.setObjectForKey(ty::Value(2), "k2");
    TS_CHECK(!left.isEqual(right));
    TS_CHECK(left.isEqual(left.copy()));

    // コピーは共有（別名）セマンティクス
    ty::Dictionary alias = left;
    alias.setObjectForKey(ty::Value(9), "k9");
    TS_CHECK(left.containsKey("k9"));

    // copy() は独立した辞書を返す（原 -copy 相当）
    ty::Dictionary original;
    original.setObjectForKey(ty::Value(1), "one");
    ty::Dictionary independentCopy = original.copy();
    independentCopy.setObjectForKey(ty::Value(2), "two");
    TS_CHECK(independentCopy.containsKey("two"));
    TS_CHECK(!original.containsKey("two"));
    TS_CHECK_EQ(original.count(), static_cast<size_t>(1));

    // removeObjectForKey / removeAllObjects
    left.removeObjectForKey("k");
    TS_CHECK(!left.containsKey("k"));
    left.removeAllObjects();
    TS_CHECK(left.empty());
    TS_CHECK_EQ(left.count(), static_cast<size_t>(0));

    // 初期化リスト（キーと値の組を順に登録）
    const ty::Dictionary literal{{"a", ty::Value(1)}, {"b", ty::Value(2)}};
    TS_CHECK_EQ(literal.count(), static_cast<size_t>(2));
    TS_CHECK_EQ(literal.objectForKey("b").intValue(), 2);
}

// -----------------------------------------------------------------------------
// Set : NSSet / NSMutableSet 相当
// -----------------------------------------------------------------------------
void testSet() {
    ty::Set a;
    a.addObject(ty::Value(1));
    a.addObject(ty::Value(2));
    a.addObject(ty::Value(2));  // 重複は増えない
    TS_CHECK_EQ(a.count(), static_cast<size_t>(2));
    TS_CHECK(a.containsObject(ty::Value(1)));
    TS_CHECK(!a.containsObject(ty::Value(3)));

    ty::Set b;
    b.addObject(ty::Value(2));
    b.addObject(ty::Value(3));

    // Set の代入は別名（共有）なので、破壊的な集合演算はそのつど新しい集合で行う
    ty::Set united;
    united.addObject(ty::Value(1));
    united.addObject(ty::Value(2));
    united.unionSet(b);
    TS_CHECK_EQ(united.count(), static_cast<size_t>(3));

    ty::Set subtracted;
    subtracted.addObject(ty::Value(1));
    subtracted.addObject(ty::Value(2));
    subtracted.minusSet(b);
    TS_CHECK_EQ(subtracted.count(), static_cast<size_t>(1));
    TS_CHECK(subtracted.containsObject(ty::Value(1)));

    ty::Set intersected;
    intersected.addObject(ty::Value(1));
    intersected.addObject(ty::Value(2));
    intersected.intersectSet(b);
    TS_CHECK_EQ(intersected.count(), static_cast<size_t>(1));
    TS_CHECK(intersected.containsObject(ty::Value(2)));

    // allObjects は Value の全順序で並ぶ
    const ty::Array all = united.allObjects();
    TS_CHECK_EQ(all.count(), static_cast<size_t>(3));
    if (all.count() == 3) {
        TS_CHECK_EQ(all.objectAtIndex(0).intValue(), 1);
        TS_CHECK_EQ(all.objectAtIndex(2).intValue(), 3);
    }

    // コピーは共有（別名）セマンティクス
    ty::Set alias = a;
    alias.addObject(ty::Value(4));
    TS_CHECK(a.containsObject(ty::Value(4)));

    // copy() は独立した集合を返す（原 -copy 相当）
    ty::Set independent = a.copy();
    independent.addObject(ty::Value(6));
    TS_CHECK(independent.containsObject(ty::Value(6)));
    TS_CHECK(!a.containsObject(ty::Value(6)));

    // isEqual は内容比較
    ty::Set same;
    same.addObject(ty::Value(1));
    same.addObject(ty::Value(2));
    same.addObject(ty::Value(4));
    TS_CHECK(a.isEqual(same));
    same.addObject(ty::Value(5));
    TS_CHECK(!a.isEqual(same));

    // removeObject / removeAllObjects
    a.removeObject(ty::Value(1));
    TS_CHECK(!a.containsObject(ty::Value(1)));
    a.removeAllObjects();
    TS_CHECK(a.empty());

    // 初期化リスト
    const ty::Set literal{ty::Value("x"), ty::Value("y"), ty::Value("x")};
    TS_CHECK_EQ(literal.count(), static_cast<size_t>(2));
    TS_CHECK_EQ(ty::Set::setWithObject(ty::Value(8)).count(), static_cast<size_t>(1));
}

// -----------------------------------------------------------------------------
// Data : NSData / NSMutableData 相当
// -----------------------------------------------------------------------------
void testData() {
    ty::Data data;
    TS_CHECK(data.isNone());
    TS_CHECK_EQ(data.length(), static_cast<size_t>(0));

    data.appendByte(1);
    data.appendByte(2);
    TS_CHECK(!data.isNone());
    TS_CHECK_EQ(data.length(), static_cast<size_t>(2));
    TS_CHECK_EQ(static_cast<int>(data.byteAt(0)), 1);
    // 範囲外の byteAt は 0
    TS_CHECK_EQ(static_cast<int>(data.byteAt(99)), 0);

    data.appendString("AB");
    TS_CHECK_EQ(data.length(), static_cast<size_t>(4));
    TS_CHECK_EQ(static_cast<int>(data.byteAt(2)), static_cast<int>('A'));

    data.appendData(ty::Data::withBytes("xy", 2));
    TS_CHECK_EQ(data.length(), static_cast<size_t>(6));
    TS_CHECK_EQ(static_cast<int>(data.byteAt(4)), static_cast<int>('x'));

    // 共有バッファ：代入は別名になる（NSMutableData の参照セマンティクス）
    ty::Data alias = data;
    alias.appendByte(9);
    TS_CHECK_EQ(data.length(), static_cast<size_t>(7));

    // withBytes / asString
    const ty::Data text = ty::Data::withBytes("hello", 5);
    TS_CHECK_EQ(text.asString(), std::string("hello"));
    TS_CHECK_EQ(text.length(), static_cast<size_t>(5));
    TS_CHECK_EQ(ty::Data::withData(text).length(), static_cast<size_t>(5));

    // subdataWithRange は範囲を切り詰める
    TS_CHECK_EQ(text.subdataWithRange(ty::makeRange(1, 3)).asString(), std::string("ell"));
    TS_CHECK_EQ(text.subdataWithRange(ty::makeRange(3, 100)).asString(), std::string("lo"));
    TS_CHECK_EQ(text.subdataWithRange(ty::makeRange(100, 3)).length(), static_cast<size_t>(0));

    // setLength は伸ばすとゼロ埋め、縮めると切り捨て
    ty::Data sized = ty::Data::withBytes("abc", 3);
    sized.setLength(5);
    TS_CHECK_EQ(sized.length(), static_cast<size_t>(5));
    TS_CHECK_EQ(static_cast<int>(sized.byteAt(4)), 0);
    TS_CHECK_EQ(sized.asString().substr(0, 3), std::string("abc"));
    sized.setLength(2);
    TS_CHECK_EQ(sized.length(), static_cast<size_t>(2));
    TS_CHECK_EQ(sized.asString(), std::string("ab"));

    // getBytes は要求長を実長に丸める
    char buffer[8] = {0};
    text.getBytes(buffer, sizeof(buffer));
    TS_CHECK_EQ(std::string(buffer, 5), std::string("hello"));

    // isEqual
    TS_CHECK(ty::Data::withBytes("ab", 2).isEqual(ty::Data::withBytes("ab", 2)));
    TS_CHECK(!ty::Data::withBytes("ab", 2).isEqual(ty::Data::withBytes("ac", 2)));

    // 「未設定」と「長さ 0 の空データ」は区別できる（nil と空 NSData の差）
    const ty::Data emptyButValid(0);
    TS_CHECK(!emptyButValid.isNone());
    TS_CHECK(emptyButValid.isEmpty());
    TS_CHECK(ty::Data().isNone());
    TS_CHECK(!ty::Data::withCapacity(16).isNone());
}

}  // namespace

int main() {
    ts::setFile("foundation_containers_test.cpp");

    TS_RUN(testValueTypes);
    TS_RUN(testValueCoercion);
    TS_RUN(testValueCompare);
    TS_RUN(testValueTotalOrder);
    TS_RUN(testValueObjects);
    TS_RUN(testArrayBasics);
    TS_RUN(testArrayMutation);
    TS_RUN(testArraySearchAndSlice);
    TS_RUN(testDictionary);
    TS_RUN(testSet);
    TS_RUN(testData);

    return ts::finish();
}
