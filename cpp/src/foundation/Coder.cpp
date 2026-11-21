// =============================================================================
//  ty/foundation/Coder.cpp
//  NSCoder / NSArchiver / NSUnarchiver 相当の実装（移植後はプロパティリスト保存）。
//
//  移植元：source/TYSaveDataCoding.m の NSCoder 利用部分
//          （セーブデータは元々 NSArchiver で -encodeValueOfObjCType:at: /
//            -decodeValueOfObjCType:at: / -encodeObject: / -decodeObject を順に
//            呼び出す「位置ベース」の形式で書かれていた）
//  移植元：source/TYArrayValue.m の -encodeWithCoder: / -initWithCoder:
//          （int → NSArray → NSData の順に 3 つ書く）
//  移植元：source/TYLoopValue.m の NSValue による構造体の梱包
//          （移植後は Value(Point/Size/Rect) がその役割を担う）
//
//  移植メモ:
//    * 位置ベース API は内部で辞書の "0" "1" "2" ... というキーに展開する。
//      復号は書いた順に同じ添字で読むため、None（nil 相当）を書かなかった場合でも
//      添字は飛ばさない（encodeIndex_ / decodeIndex_ は常に進む）。
//    * 型コードは元コードで使われているものだけを扱う:
//      'c'(char/BOOL) 'i'(int) 'l'(long) 'q'(long long) 'f'(float) 'd'(double)
//      'I'(unsigned int) 'Q'(unsigned long long) '@'(オブジェクト)
//      'c' は元コードでは BOOL に使われていたため、値は整数（0/1）として保存される。
//      すなわち XML 上は <integer>0</integer> / <integer>1</integer> になる。
//      未対応の型コードは何も書かない／読まない（原 NSCoder は例外を投げるが、
//      移植後は「知らない型は無視」に緩和している）。
//    * '@' は address が Value を指しているものとして扱う（通常は encodeObject /
//      decodeObject を直接使うこと）。
//    * -versionForClassName: は原コードでも常に 0 を返していたため、
//      Coder::versionForClassName の既定実装（0 固定）をそのまま使う。
//      クラス名ごとのバージョン管理は行わない。
// =============================================================================
#include "foundation/Coder.h"

#include <cstring>

#include "foundation/Plist.h"

namespace ty {

// -----------------------------------------------------------------------------
// プリミティブ（原 -encodeValueOfObjCType:at:）
// -----------------------------------------------------------------------------
void Coder::encodeValueOfObjCType(char type, const void* address) {
    if (!address) return;

    switch (type) {
        case 'c': {
            // BOOL / char。1 バイトだけ読み、整数として保存する。
            char value = 0;
            std::memcpy(&value, address, sizeof(char));
            encodeObject(Value(static_cast<long long>(value)));
            break;
        }
        case 'i': {
            int value = 0;
            std::memcpy(&value, address, sizeof(int));
            encodeObject(Value(static_cast<long long>(value)));
            break;
        }
        case 'I': {
            unsigned int value = 0;
            std::memcpy(&value, address, sizeof(unsigned int));
            encodeObject(Value(static_cast<long long>(value)));
            break;
        }
        case 'l': {
            long value = 0;
            std::memcpy(&value, address, sizeof(long));
            encodeObject(Value(static_cast<long long>(value)));
            break;
        }
        case 'q': {
            long long value = 0;
            std::memcpy(&value, address, sizeof(long long));
            encodeObject(Value(value));
            break;
        }
        case 'Q': {
            unsigned long long value = 0;
            std::memcpy(&value, address, sizeof(unsigned long long));
            encodeObject(Value(static_cast<long long>(value)));
            break;
        }
        case 'f': {
            float value = 0.0f;
            std::memcpy(&value, address, sizeof(float));
            encodeObject(Value(static_cast<double>(value)));
            break;
        }
        case 'd': {
            double value = 0.0;
            std::memcpy(&value, address, sizeof(double));
            encodeObject(Value(value));
            break;
        }
        case '@': {
            // address は Value を指している（移植コードでは encodeObject を使う）
            encodeObject(*static_cast<const Value*>(address));
            break;
        }
        default:
            // 未対応の型コードは無視する（移植メモ参照）
            break;
    }
}

// 原 -decodeValueOfObjCType:at:
void Coder::decodeValueOfObjCType(char type, void* address) {
    if (!address) return;

    const Value value = decodeObject();

    switch (type) {
        case 'c': {
            // bool の内部表現に依存しないよう 1 バイトの 0/1 を書く
            const unsigned char raw = value.boolValue() ? 1u : 0u;
            std::memcpy(address, &raw, sizeof(unsigned char));
            break;
        }
        case 'i': {
            const int decoded = value.intValue();
            std::memcpy(address, &decoded, sizeof(int));
            break;
        }
        case 'I': {
            const unsigned int decoded = static_cast<unsigned int>(value.longLongValue());
            std::memcpy(address, &decoded, sizeof(unsigned int));
            break;
        }
        case 'l': {
            const long decoded = static_cast<long>(value.longLongValue());
            std::memcpy(address, &decoded, sizeof(long));
            break;
        }
        case 'q': {
            const long long decoded = value.longLongValue();
            std::memcpy(address, &decoded, sizeof(long long));
            break;
        }
        case 'Q': {
            const unsigned long long decoded =
                static_cast<unsigned long long>(value.longLongValue());
            std::memcpy(address, &decoded, sizeof(unsigned long long));
            break;
        }
        case 'f': {
            const float decoded = value.floatValue();
            std::memcpy(address, &decoded, sizeof(float));
            break;
        }
        case 'd': {
            const double decoded = value.doubleValue();
            std::memcpy(address, &decoded, sizeof(double));
            break;
        }
        case '@': {
            *static_cast<Value*>(address) = value;
            break;
        }
        default:
            break;
    }
}

// -----------------------------------------------------------------------------
// 図形（原 -encodePoint: / -decodePoint: など。NSValue の代わりに Value を使う）
// -----------------------------------------------------------------------------
void Coder::encodePoint(const Point& p) { encodeObject(Value(p)); }

Point Coder::decodePoint() { return decodeObject().pointValue(); }

void Coder::encodeSize(const Size& s) { encodeObject(Value(s)); }

Size Coder::decodeSize() { return decodeObject().sizeValue(); }

void Coder::encodeRect(const Rect& r) { encodeObject(Value(r)); }

Rect Coder::decodeRect() { return decodeObject().rectValue(); }

// -----------------------------------------------------------------------------
// DictionaryCoder（位置ベースを "0" "1" "2" ... のキーへ展開する）
// -----------------------------------------------------------------------------
void DictionaryCoder::encodeObject(const Value& value) {
    // nil 相当（None）は辞書に入れない（XML plist に null が無いため）。
    // 添字は必ず進めるので、復号側のキー対応は変わらない。
    dict_.setObjectForKey(value, std::to_string(encodeIndex_++));
}

Value DictionaryCoder::decodeObject() {
    // 存在しないキー（＝書かなかった None）は空 Value（nil 相当）になる
    return dict_.objectForKey(std::to_string(decodeIndex_++));
}

// -----------------------------------------------------------------------------
// ファイル入出力（移植後フォーマット＝XML プロパティリスト）
// -----------------------------------------------------------------------------
bool writeCoderToFile(const DictionaryCoder& coder, const std::string& path) {
    return writePlistFile(Value(coder.dictionary()), path);
}

DictionaryCoder readCoderFromFile(const std::string& path) {
    // 読めない・壊れている場合は空のコーダを返す（例外は投げない）
    const Value value = parsePlistFile(path);
    if (!value.isDict()) return DictionaryCoder();
    return DictionaryCoder(value.dictValue());
}

}  // namespace ty
