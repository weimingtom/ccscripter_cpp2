// =============================================================================
//  ty/foundation/Encoding.cpp
//  Shift_JIS（CP932）と UTF-8 の相互変換、および TY-NSStringAddition の移植。
//
//  NScripter のスクリプト（nscript.dat / .sar / .nsa）は Shift_JIS なので、
//  ファイル入出力の境界で本ファイルの変換を通す。内部表現は常に UTF-8。
//
//  移植元：source/TY-NSStringAddition.m（BSD ライセンス / 作者 toveta）
//  変換表：tools/gen_sjis_table.py が生成する SjisTable.inc
// =============================================================================

#include "foundation/Encoding.h"

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

#include "foundation/StringUtil.h"

namespace ty {

// -----------------------------------------------------------------------------
//  変換表（tools/gen_sjis_table.py の生成物）
//  .inc 自体がインクルードガードを持つので、ここで一度だけ取り込む。
// -----------------------------------------------------------------------------
namespace sjis_detail {
#include "SjisTable.inc"
}  // namespace sjis_detail

// =============================================================================
//  内部ヘルパ（この翻訳単位だけで使う）
// =============================================================================

// 不正バイトの置換先（U+FFFD REPLACEMENT CHARACTER）
static const char32_t kReplacementCharacter = 0xFFFD;

// -----------------------------------------------------------------------------
// UTF-8 の 1 文字を読む。消費バイト数（1-4）を返し、不正なら 0 を返す。
// overlong / サロゲート / U+10FFFF 超も不正として扱う。
// -----------------------------------------------------------------------------
static size_t utf8SequenceLength(const uint8_t* bytes, size_t length, char32_t& codepoint) {
    if (length == 0) return 0;
    const uint8_t b0 = bytes[0];

    if (b0 < 0x80) {  // ASCII
        codepoint = b0;
        return 1;
    }
    if (b0 >= 0xC2 && b0 <= 0xDF) {  // 2 バイト
        if (length < 2) return 0;
        const uint8_t b1 = bytes[1];
        if ((b1 & 0xC0) != 0x80) return 0;
        codepoint = static_cast<char32_t>(((b0 & 0x1F) << 6) | (b1 & 0x3F));
        return 2;
    }
    if (b0 >= 0xE0 && b0 <= 0xEF) {  // 3 バイト
        if (length < 3) return 0;
        const uint8_t b1 = bytes[1];
        const uint8_t b2 = bytes[2];
        if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80) return 0;
        if (b0 == 0xE0 && b1 < 0xA0) return 0;   // overlong
        if (b0 == 0xED && b1 >= 0xA0) return 0;  // サロゲート (U+D800-DFFF)
        codepoint = static_cast<char32_t>(((b0 & 0x0F) << 12) | ((b1 & 0x3F) << 6) | (b2 & 0x3F));
        return 3;
    }
    if (b0 >= 0xF0 && b0 <= 0xF4) {  // 4 バイト
        if (length < 4) return 0;
        const uint8_t b1 = bytes[1];
        const uint8_t b2 = bytes[2];
        const uint8_t b3 = bytes[3];
        if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80 || (b3 & 0xC0) != 0x80) return 0;
        if (b0 == 0xF0 && b1 < 0x90) return 0;  // overlong
        if (b0 == 0xF4 && b1 >= 0x90) return 0;  // U+10FFFF 超
        codepoint = static_cast<char32_t>(((b0 & 0x07) << 18) | ((b1 & 0x3F) << 12) |
                                          ((b2 & 0x3F) << 6) | (b3 & 0x3F));
        return 4;
    }
    return 0;  // 0x80-0xC1, 0xF5-0xFF は UTF-8 の先頭バイトになり得ない
}

// -----------------------------------------------------------------------------
// 厳密な UTF-8 検証（BOM なしデータの自動判定に使う）
// -----------------------------------------------------------------------------
static bool isValidUtf8(const uint8_t* bytes, size_t length) {
    size_t index = 0;
    while (index < length) {
        char32_t codepoint = 0;
        const size_t sequence = utf8SequenceLength(bytes + index, length - index, codepoint);
        if (sequence == 0) return false;
        index += sequence;
    }
    return true;
}

// -----------------------------------------------------------------------------
// コードポイントを UTF-8 で追記（呼び出し側で妥当性を保証する）
// -----------------------------------------------------------------------------
static void appendUtf8(std::string& out, char32_t codepoint) {
    if (codepoint < 0x80) {
        out.push_back(static_cast<char>(codepoint));
    } else if (codepoint < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (codepoint >> 6)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else if (codepoint < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (codepoint >> 12)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (codepoint >> 18)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (codepoint & 0x3F)));
    }
}

// -----------------------------------------------------------------------------
// SJIS の後続バイト判定（0x40-0x7E, 0x80-0xFC）
// -----------------------------------------------------------------------------
static bool isSjisTrailByte(uint8_t byte) {
    return (byte >= 0x40 && byte <= 0x7E) || (byte >= 0x80 && byte <= 0xFC);
}

// -----------------------------------------------------------------------------
// 1 バイトコード -> Unicode。未定義なら false。
// 0x00 は U+0000 として有効（表の 0 は「未定義」なので唯一の例外）。
// -----------------------------------------------------------------------------
static bool singleByteToUnicode(uint8_t byte, char32_t& codepoint) {
    if (byte == 0) {
        codepoint = 0;
        return true;
    }
    const unsigned short unicode = sjis_detail::kSjisSingle[byte];
    if (unicode == 0) return false;
    codepoint = unicode;
    return true;
}

// -----------------------------------------------------------------------------
// 2 バイトコード -> Unicode。表は sjis 昇順なので二分探索する。
// -----------------------------------------------------------------------------
static bool twoByteToUnicode(unsigned short sjis, char32_t& codepoint) {
    unsigned int low = 0;
    unsigned int high = sjis_detail::kSjisPairCount;
    while (low < high) {
        const unsigned int mid = low + (high - low) / 2;
        const unsigned short key = sjis_detail::kSjisPairs[mid].sjis;
        if (key == sjis) {
            codepoint = sjis_detail::kSjisPairs[mid].unicode;
            return true;
        }
        if (key < sjis) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }
    return false;
}

// -----------------------------------------------------------------------------
// Unicode -> SJIS の逆引き表。
// 同じ文字に複数の SJIS コードが対応する場合（NEC/IBM 拡張などの重複が 398 件）
// は最小のコードを選ぶ。これは Python の cp932 エンコーダと同じ規則。
// -----------------------------------------------------------------------------
struct ReverseEntry {
    uint32_t codepoint;
    unsigned short sjis;
};

// CP932 は JIS X 0208 由来の互換文字を「符号化のみ」受け付ける。
// 復号結果は全角形（￠ など）になるが、Windows と同じ挙動に合わせておく。
static const ReverseEntry kCompatEncodePairs[] = {
    {0x00A2, 0x8191},  // ¢ -> ￠
    {0x00A3, 0x8192},  // £ -> ￡
    {0x00AC, 0x81CA},  // ¬ -> ￢
    {0x2016, 0x8161},  // ‖ -> ∥
    {0x2212, 0x817C},  // − -> －
    {0x301C, 0x8160},  // 〜 -> ～
};

static bool reverseEntryLess(const ReverseEntry& a, const ReverseEntry& b) {
    if (a.codepoint != b.codepoint) return a.codepoint < b.codepoint;
    return a.sjis < b.sjis;  // 同一文字は小さいコードを先に（std::unique で残る）
}

static const std::vector<ReverseEntry>& reverseTable() {
    static const std::vector<ReverseEntry> table = [] {
        std::vector<ReverseEntry> entries;
        entries.reserve(sjis_detail::kSjisPairCount + 512u);
        // 1 バイトコード
        for (int byte = 0; byte < 256; ++byte) {
            const unsigned short unicode = sjis_detail::kSjisSingle[byte];
            if (byte == 0 || unicode != 0) {
                entries.push_back(ReverseEntry{unicode, static_cast<unsigned short>(byte)});
            }
        }
        // 2 バイトコード
        for (unsigned int i = 0; i < sjis_detail::kSjisPairCount; ++i) {
            entries.push_back(
                ReverseEntry{sjis_detail::kSjisPairs[i].unicode, sjis_detail::kSjisPairs[i].sjis});
        }
        // CP932 の片方向互換写像
        for (const ReverseEntry& entry : kCompatEncodePairs) {
            entries.push_back(entry);
        }
        std::sort(entries.begin(), entries.end(), reverseEntryLess);
        entries.erase(std::unique(entries.begin(), entries.end(),
                                  [](const ReverseEntry& a, const ReverseEntry& b) {
                                      return a.codepoint == b.codepoint;
                                  }),
                      entries.end());
        return entries;
    }();
    return table;
}

// -----------------------------------------------------------------------------
// Unicode -> SJIS。表現できなければ false。
// -----------------------------------------------------------------------------
static bool unicodeToSjis(char32_t codepoint, unsigned short& sjis) {
    const std::vector<ReverseEntry>& table = reverseTable();
    const uint32_t key = static_cast<uint32_t>(codepoint);
    const auto it = std::lower_bound(
        table.begin(), table.end(), key,
        [](const ReverseEntry& entry, uint32_t value) { return entry.codepoint < value; });
    if (it == table.end() || it->codepoint != key) return false;
    sjis = it->sjis;
    return true;
}

// -----------------------------------------------------------------------------
// UTF-16（LE/BE）バイト列 -> UTF-8。BOM は呼び出し側で除いておく。
// -----------------------------------------------------------------------------
static std::string utf16ToUtf8(const uint8_t* bytes, size_t length, bool littleEndian) {
    std::string out;
    if (!bytes || length < 2) return out;
    out.reserve(length);
    const size_t count = length / 2;  // 端数バイトは捨てる
    const auto unitAt = [bytes, littleEndian](size_t index) -> uint32_t {
        const uint8_t a = bytes[index * 2];
        const uint8_t b = bytes[index * 2 + 1];
        return littleEndian ? static_cast<uint32_t>(a | (b << 8))
                            : static_cast<uint32_t>((a << 8) | b);
    };
    for (size_t i = 0; i < count; ++i) {
        const uint32_t unit = unitAt(i);
        if (unit >= 0xD800 && unit <= 0xDBFF) {  // 上位サロゲート
            if (i + 1 < count) {
                const uint32_t low = unitAt(i + 1);
                if (low >= 0xDC00 && low <= 0xDFFF) {  // 下位サロゲートと対になる
                    const char32_t codepoint =
                        0x10000 + ((unit - 0xD800) << 10) + (low - 0xDC00);
                    appendUtf8(out, codepoint);
                    ++i;
                    continue;
                }
            }
            appendUtf8(out, kReplacementCharacter);  // 対にならない上位サロゲート
            continue;
        }
        if (unit >= 0xDC00 && unit <= 0xDFFF) {  // 単独の下位サロゲート
            appendUtf8(out, kReplacementCharacter);
            continue;
        }
        appendUtf8(out, static_cast<char32_t>(unit));
    }
    return out;
}

// =============================================================================
//  Shift_JIS <-> UTF-8
// =============================================================================

// 移植元：+[NSString stringWithCSJISString:] の変換部
std::string sjisToUtf8(const uint8_t* bytes, size_t length) {
    std::string out;
    if (!bytes || length == 0) return out;
    out.reserve(length + length / 2);  // 全角は 2 バイト -> 3 バイト

    size_t index = 0;
    while (index < length) {
        const uint8_t byte = bytes[index];
        char32_t codepoint = 0;

        // 1 バイト（ASCII / 半角カタカナ）
        if (singleByteToUnicode(byte, codepoint)) {
            appendUtf8(out, codepoint);
            ++index;
            continue;
        }
        // 2 バイト
        if (isSjisLeadByte(byte) && index + 1 < length && isSjisTrailByte(bytes[index + 1])) {
            const unsigned short sjis =
                static_cast<unsigned short>((byte << 8) | bytes[index + 1]);
            if (twoByteToUnicode(sjis, codepoint)) {
                appendUtf8(out, codepoint);
                index += 2;
                continue;
            }
        }
        // 不正・切り詰め（先行バイトだけ残った場合など）は U+FFFD
        appendUtf8(out, kReplacementCharacter);
        ++index;
    }
    return out;
}

std::string sjisToUtf8(const std::string& sjis) {
    return sjisToUtf8(reinterpret_cast<const uint8_t*>(sjis.data()), sjis.size());
}

// 表現できない文字は '?' に置換する（原 -dataUsingEncoding: の失敗時と同じ扱い）
std::string utf8ToSjis(const std::string& utf8) {
    std::string out;
    out.reserve(utf8.size());

    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(utf8.data());
    const size_t length = utf8.size();
    size_t index = 0;
    while (index < length) {
        char32_t codepoint = 0;
        const size_t sequence = utf8SequenceLength(bytes + index, length - index, codepoint);
        if (sequence == 0) {
            out.push_back('?');  // 不正な UTF-8
            ++index;
            continue;
        }
        index += sequence;

        unsigned short sjis = 0;
        if (!unicodeToSjis(codepoint, sjis)) {
            out.push_back('?');  // CP932 に無い文字
            continue;
        }
        if (sjis < 0x100) {
            out.push_back(static_cast<char>(sjis));
        } else {
            out.push_back(static_cast<char>((sjis >> 8) & 0xFF));
            out.push_back(static_cast<char>(sjis & 0xFF));
        }
    }
    return out;
}

bool canEncodeToSjis(const std::string& utf8) {
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(utf8.data());
    const size_t length = utf8.size();
    size_t index = 0;
    while (index < length) {
        char32_t codepoint = 0;
        const size_t sequence = utf8SequenceLength(bytes + index, length - index, codepoint);
        if (sequence == 0) return false;  // 不正な UTF-8 は変換不可
        index += sequence;
        unsigned short sjis = 0;
        if (!unicodeToSjis(codepoint, sjis)) return false;
    }
    return true;
}

bool isSjisLeadByte(uint8_t byte) {
    return (byte >= 0x81 && byte <= 0x9F) || (byte >= 0xE0 && byte <= 0xFC);
}

int sjisLength(const std::string& sjis) {
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(sjis.data());
    const size_t length = sjis.size();
    size_t index = 0;
    int count = 0;
    while (index < length) {
        // 先行バイト + 妥当な後続バイトで 1 文字
        if (isSjisLeadByte(bytes[index]) && index + 1 < length && isSjisTrailByte(bytes[index + 1])) {
            index += 2;
        } else {
            ++index;
        }
        ++count;
    }
    return count;
}

// =============================================================================
//  TY-NSStringAddition（NSString カテゴリ）の移植
//  移植元：source/TY-NSStringAddition.m
// =============================================================================

std::string stringWithCSJISString(const char* cString) {
    if (!cString) return std::string();
    return sjisToUtf8(reinterpret_cast<const uint8_t*>(cString), std::strlen(cString));
}

std::string stringWithCSJISString(const char* cString, unsigned int length) {
    if (!cString || length == 0) return std::string();
    return sjisToUtf8(reinterpret_cast<const uint8_t*>(cString), length);
}

// 原 -cSJISString（NUL 終端なしの SJIS バイト列）
std::string cSJISString(const std::string& utf8) {
    return utf8ToSjis(utf8);
}

// 原 -getCSJISData（SJIS バイト列 + 終端 0x00）
Data getCSJISData(const std::string& utf8) {
    const std::string sjis = utf8ToSjis(utf8);
    Data data(sjis.data(), sjis.size());
    data.appendByte(0x00);
    return data;
}

// 原 -sjisData
Data sjisData(const std::string& utf8) {
    const std::string sjis = utf8ToSjis(utf8);
    return Data(sjis.data(), sjis.size());
}

// 原 -cSJISStringLength
unsigned int cSJISStringLength(const std::string& utf8) {
    return static_cast<unsigned int>(utf8ToSjis(utf8).size());
}

// 原 -getCSJISString:（buffer は cSJISStringLength(utf8)+1 バイト以上必要）
void getCSJISString(const std::string& utf8, char* buffer) {
    if (!buffer) return;
    const std::string sjis = utf8ToSjis(utf8);
    if (!sjis.empty()) std::memcpy(buffer, sjis.data(), sjis.size());
    buffer[sjis.size()] = '\0';
}

// 原 -substringSJISRange:（原実装は SJIS バイト範囲を切り出していた）
// 移植後は文字（コードポイント）単位の範囲として扱い、範囲外は切りつめる。
std::string substringSJISRange(const std::string& utf8, Range range) {
    const std::vector<char32_t> characters = codepoints(utf8);
    const int total = static_cast<int>(characters.size());

    int location = range.location;
    if (location < 0) location = 0;  // 負の位置はクランプ
    if (location > total) location = total;

    int length = range.length;
    if (length < 0) length = 0;
    // 自身の長さを超える値を指定されたら切りつめる（原実装と同じ）
    if (location + length > total) length = total - location;
    if (length == 0) return std::string();

    std::string out;
    out.reserve(static_cast<size_t>(length) * 3);
    for (int i = 0; i < length; ++i) {
        out += utf8FromCodepoint(characters[static_cast<size_t>(location + i)]);
    }
    return out;
}

// 原 getBackSlashString()
std::string getBackSlashString() {
    return std::string("\\");
}

// =============================================================================
//  その他の文字コード（テキストスクリプト読み込み用）
// =============================================================================

std::string decodeText(const Data& data, TextEncoding encoding) {
    const uint8_t* bytes = data.bytes();
    const size_t length = data.length();
    if (!bytes || length == 0) return std::string();

    TextEncoding actual = encoding;
    size_t offset = 0;  // BOM のバイト数

    if (encoding == TextEncoding::Auto) {
        // BOM があればそれで確定、無ければ UTF-8 として妥当か試す
        if (length >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) {
            actual = TextEncoding::UTF8;
            offset = 3;
        } else if (length >= 2 && bytes[0] == 0xFF && bytes[1] == 0xFE) {
            actual = TextEncoding::UTF16LE;
            offset = 2;
        } else if (length >= 2 && bytes[0] == 0xFE && bytes[1] == 0xFF) {
            actual = TextEncoding::UTF16BE;
            offset = 2;
        } else {
            actual = isValidUtf8(bytes, length) ? TextEncoding::UTF8 : TextEncoding::ShiftJIS;
        }
    } else if (encoding == TextEncoding::UTF8) {
        if (length >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) offset = 3;
    } else if (encoding == TextEncoding::UTF16LE) {
        if (length >= 2 && bytes[0] == 0xFF && bytes[1] == 0xFE) offset = 2;
    } else if (encoding == TextEncoding::UTF16BE) {
        if (length >= 2 && bytes[0] == 0xFE && bytes[1] == 0xFF) offset = 2;
    }

    switch (actual) {
        case TextEncoding::ShiftJIS:
            return sjisToUtf8(bytes + offset, length - offset);
        case TextEncoding::UTF16LE:
            return utf16ToUtf8(bytes + offset, length - offset, true);
        case TextEncoding::UTF16BE:
            return utf16ToUtf8(bytes + offset, length - offset, false);
        case TextEncoding::UTF8:
        case TextEncoding::Auto:
            break;
    }
    // UTF-8（BOM は取り除く）
    return std::string(reinterpret_cast<const char*>(bytes + offset), length - offset);
}

Data encodeText(const std::string& utf8, TextEncoding encoding) {
    switch (encoding) {
        case TextEncoding::ShiftJIS: {
            const std::string sjis = utf8ToSjis(utf8);
            return Data(sjis.data(), sjis.size());
        }
        case TextEncoding::UTF16LE:
        case TextEncoding::UTF16BE: {
            // BOM は付けない（呼び出し側が必要なら付与する）
            const bool littleEndian = (encoding == TextEncoding::UTF16LE);
            const auto appendUnit = [littleEndian](std::string& out, uint32_t unit) {
                if (littleEndian) {
                    out.push_back(static_cast<char>(unit & 0xFF));
                    out.push_back(static_cast<char>((unit >> 8) & 0xFF));
                } else {
                    out.push_back(static_cast<char>((unit >> 8) & 0xFF));
                    out.push_back(static_cast<char>(unit & 0xFF));
                }
            };
            std::string out;
            out.reserve(utf8.size() * 2);
            const uint8_t* bytes = reinterpret_cast<const uint8_t*>(utf8.data());
            const size_t length = utf8.size();
            size_t index = 0;
            while (index < length) {
                char32_t codepoint = 0;
                const size_t sequence = utf8SequenceLength(bytes + index, length - index, codepoint);
                if (sequence == 0) {  // 不正な UTF-8 は U+FFFD
                    appendUnit(out, 0xFFFD);
                    ++index;
                    continue;
                }
                index += sequence;
                if (codepoint > 0xFFFF) {  // BMP 外はサロゲートペア
                    const uint32_t value = static_cast<uint32_t>(codepoint) - 0x10000;
                    appendUnit(out, 0xD800 + ((value >> 10) & 0x3FF));
                    appendUnit(out, 0xDC00 + (value & 0x3FF));
                } else if (codepoint >= 0xD800 && codepoint <= 0xDFFF) {
                    appendUnit(out, 0xFFFD);  // 単独サロゲートは不正
                } else {
                    appendUnit(out, static_cast<uint32_t>(codepoint));
                }
            }
            return Data(out.data(), out.size());
        }
        case TextEncoding::UTF8:
        case TextEncoding::Auto:
        default:
            break;
    }
    // UTF-8（BOM なし）。Auto は書き出し時は UTF-8 とみなす。
    return Data(utf8.data(), utf8.size());
}

}  // namespace ty
