// =============================================================================
//  ty/foundation/Data.h
//  NSData / NSMutableData 相当。内部は共有バッファ（コピー＝エイリアス）で、
//  原コードの参照セマンティクスを保つ。
// =============================================================================
#ifndef TY_FOUNDATION_DATA_H
#define TY_FOUNDATION_DATA_H

#include <cstdint>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "foundation/Types.h"

namespace ty {

class Data {
public:
    using Buffer = std::vector<uint8_t>;

    // 空データ（原 [[NSMutableData alloc] init] 相当）
    Data() = default;

    // 長さ指定でゼロ初期化（原 +dataWithLength:）
    explicit Data(size_t length) : body_(std::make_shared<Buffer>(length, 0)) {}

    Data(const void* bytes, size_t length) {
        body_ = std::make_shared<Buffer>(length);
        if (bytes && length > 0) {
            std::memcpy(body_->data(), bytes, length);
        }
    }

    static Data withCapacity(size_t capacity) {
        Data d;
        d.body_ = std::make_shared<Buffer>();
        d.body_->reserve(capacity);
        return d;
    }
    static Data withLength(size_t length) { return Data(length); }
    static Data withBytes(const void* bytes, size_t length) { return Data(bytes, length); }
    static Data withData(const Data& other) { return other; }

    // ファイル入出力（原 +dataWithContentsOfFile: / -writeToFile:atomically:）
    static Data withContentsOfFile(const std::string& path);
    static Data withContentsOfMappedFile(const std::string& path) {
        return withContentsOfFile(path);
    }
    bool writeToFile(const std::string& path, bool atomically = true) const;

    size_t length() const { return body_ ? body_->size() : 0; }
    bool isEmpty() const { return length() == 0; }
    bool isNone() const { return !body_; }

    const uint8_t* bytes() const { return body_ && !body_->empty() ? body_->data() : nullptr; }
    uint8_t* mutableBytes() { return body_ && !body_->empty() ? body_->data() : nullptr; }

    // 原 -getBytes:length:
    void getBytes(void* buffer, size_t count) const {
        if (count > length()) count = length();
        if (buffer && count > 0) std::memcpy(buffer, bytes(), count);
    }

    void appendBytes(const void* bytes, size_t count) {
        if (!bytes || count == 0) return;
        if (!body_) body_ = std::make_shared<Buffer>();
        const uint8_t* p = static_cast<const uint8_t*>(bytes);
        body_->insert(body_->end(), p, p + count);
    }
    void appendData(const Data& other) { appendBytes(other.bytes(), other.length()); }
    void appendString(const std::string& s) { appendBytes(s.data(), s.size()); }
    void appendByte(uint8_t b) {
        if (!body_) body_ = std::make_shared<Buffer>();
        body_->push_back(b);
    }

    // 原 -subdataWithRange:（バイト単位）
    Data subdataWithRange(Range range) const {
        Data result;
        const size_t loc = static_cast<size_t>(range.location < 0 ? 0 : range.location);
        if (loc >= length()) return result;
        size_t len = static_cast<size_t>(range.length < 0 ? 0 : range.length);
        if (loc + len > length()) len = length() - loc;
        result.body_ = std::make_shared<Buffer>(body_->begin() + static_cast<std::ptrdiff_t>(loc),
                                                body_->begin() + static_cast<std::ptrdiff_t>(loc + len));
        return result;
    }

    void setLength(size_t newLength) {
        if (!body_) body_ = std::make_shared<Buffer>();
        body_->resize(newLength, 0);
    }
    void replaceBytesInRange(Range range, const void* replacement, size_t replacementLength) {
        if (!body_) body_ = std::make_shared<Buffer>();
        for (int i = 0; i < range.length && static_cast<size_t>(range.location + i) < length(); ++i) {
            (*body_)[static_cast<size_t>(range.location + i)] =
                (replacement && static_cast<size_t>(i) < replacementLength)
                    ? static_cast<const uint8_t*>(replacement)[i]
                    : 0;
        }
    }

    // 1 バイト読み出し（範囲外は 0）
    uint8_t byteAt(size_t index) const { return index < length() ? (*body_)[index] : 0; }

    // 生バイト列を std::string として見る（文字列化は Encoding.h を使うこと）
    std::string asString() const {
        return length() ? std::string(reinterpret_cast<const char*>(bytes()), length()) : std::string();
    }

    bool isEqual(const Data& other) const {
        return length() == other.length() && asString() == other.asString();
    }

    const Buffer& buffer() const {
        static const Buffer empty;
        return body_ ? *body_ : empty;
    }
    Buffer& mutableBuffer() {
        if (!body_) body_ = std::make_shared<Buffer>();
        return *body_;
    }

private:
    std::shared_ptr<Buffer> body_;
};

}  // namespace ty

#endif  // TY_FOUNDATION_DATA_H
