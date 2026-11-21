// =============================================================================
//  ty/foundation/Coder.h
//  NSCoder / NSArchiver / NSUnarchiver 相当。
//
//  原コードは「位置ベース」（encodeObject を順に呼ぶ）で保存しているため、
//  位置ベース API を主に用意する。加えてキー付き API も提供する。
//  実際のバイト列化は Plist/独自バイナリで行い、移植後は属性リスト形式で保存する。
// =============================================================================
#ifndef TY_FOUNDATION_CODER_H
#define TY_FOUNDATION_CODER_H

#include <cstring>
#include <string>

#include "foundation/Containers.h"
#include "foundation/Data.h"
#include "foundation/Types.h"

namespace ty {

class Coder {
public:
    virtual ~Coder() = default;

    // --- 位置ベース（NSArchiver 相当） ---------------------------------------
    virtual void encodeObject(const Value& value) = 0;
    virtual Value decodeObject() = 0;

    // プリミティブ（原 -encodeValueOfObjCType:at: / -decodeValueOfObjCType:at:）
    void encodeValueOfObjCType(char type, const void* address);
    void decodeValueOfObjCType(char type, void* address);

    void encodeInt(int value) { encodeValueOfObjCType('i', &value); }
    int decodeInt() {
        int v = 0;
        decodeValueOfObjCType('i', &v);
        return v;
    }
    void encodeBool(bool value) { encodeValueOfObjCType('c', &value); }
    bool decodeBool() {
        bool v = false;
        decodeValueOfObjCType('c', &v);
        return v;
    }
    void encodeFloat(double value) { encodeValueOfObjCType('d', &value); }
    double decodeFloat() {
        double v = 0;
        decodeValueOfObjCType('d', &v);
        return v;
    }
    void encodePoint(const Point& p);
    Point decodePoint();
    void encodeSize(const Size& s);
    Size decodeSize();
    void encodeRect(const Rect& r);
    Rect decodeRect();

    // --- キー付き（NSKeyedArchiver 相当） -----------------------------------
    virtual void encodeObjectForKey(const Value& value, const std::string& key) = 0;
    virtual Value decodeObjectForKey(const std::string& key) = 0;
    virtual bool containsValueForKey(const std::string& key) const = 0;

    void encodeStringForKey(const std::string& value, const std::string& key) {
        encodeObjectForKey(Value(value), key);
    }
    std::string decodeStringForKey(const std::string& key) {
        return decodeObjectForKey(key).stringValue();
    }
    void encodeIntForKey(int value, const std::string& key) {
        encodeObjectForKey(Value(value), key);
    }
    int decodeIntForKey(const std::string& key) { return decodeObjectForKey(key).intValue(); }
    void encodeBoolForKey(bool value, const std::string& key) {
        encodeObjectForKey(Value(value), key);
    }
    bool decodeBoolForKey(const std::string& key) { return decodeObjectForKey(key).boolValue(); }
    void encodePointForKey(const Point& p, const std::string& key) {
        encodeObjectForKey(Value(p), key);
    }
    Point decodePointForKey(const std::string& key) { return decodeObjectForKey(key).pointValue(); }
    void encodeRectForKey(const Rect& r, const std::string& key) {
        encodeObjectForKey(Value(r), key);
    }
    Rect decodeRectForKey(const std::string& key) { return decodeObjectForKey(key).rectValue(); }
    void encodeDataForKey(const Data& d, const std::string& key) {
        encodeObjectForKey(Value(d), key);
    }
    Data decodeDataForKey(const std::string& key) { return decodeObjectForKey(key).dataValue(); }

    // 原 -versionForClassName:
    virtual int versionForClassName(const std::string& className) const {
        (void)className;
        return 0;
    }
};

// 辞書ベースの実装（位置ベースは内部で 0,1,2... のキーに展開する）
class DictionaryCoder : public Coder {
public:
    explicit DictionaryCoder(Dictionary dict = Dictionary()) : dict_(std::move(dict)) {}

    void encodeObject(const Value& value) override;
    Value decodeObject() override;

    void encodeObjectForKey(const Value& value, const std::string& key) override {
        dict_.setObjectForKey(value, key);
    }
    Value decodeObjectForKey(const std::string& key) override { return dict_.objectForKey(key); }
    bool containsValueForKey(const std::string& key) const override { return dict_.containsKey(key); }

    const Dictionary& dictionary() const { return dict_; }
    Dictionary& dictionary() { return dict_; }

private:
    Dictionary dict_;
    int encodeIndex_ = 0;
    int decodeIndex_ = 0;
};

// ファイル保存（移植後フォーマット＝プロパティリスト）
bool writeCoderToFile(const DictionaryCoder& coder, const std::string& path);
DictionaryCoder readCoderFromFile(const std::string& path);

}  // namespace ty

#endif  // TY_FOUNDATION_CODER_H
