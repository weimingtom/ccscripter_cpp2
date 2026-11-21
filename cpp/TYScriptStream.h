// =============================================================================
//  ty/TYScriptStream.h
//  移植元：source/TYScriptStream.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYSCRIPTSTREAM_H
#define TY_TYSCRIPTSTREAM_H

#include <string>

#include "Foundation.h"

namespace ty {

// スクリプトファイルからデータを取り出すクラス。
class TYScriptStream : public Object {
public:
    explicit TYScriptStream(Data data);

    std::string className() const override { return "TYScriptStream"; }

    // 原 +sharedStream
    static Ptr<TYScriptStream> sharedStream();
    // 原 -initWithData:
    static Ptr<TYScriptStream> streamWithData(Data aData);

    void addNewLine(const char* aChar);
    void addLabel(const std::string& label);

    Value objectAtIndex(int aIndex);
    // 原 -(char*)cStringAtIndex:。
    // 移植後は内部バッファの寿命を気にせず使えるよう std::string を返す。
    std::string stringAtIndex(int aIndex);
    // 原 -(char*)cStringAtIndex: と同等の生ポインタが欲しい場合（内部バッファを指す）
    const char* cStringAtIndex(int aIndex);

    const Dictionary& labelDict() const { return labelDict_; }
    Dictionary& mutableLabelDict() { return labelDict_; }

    int lineCount() const { return linePtrArray_.count(); }
    int line() const { return line_; }
    void setLine(int line) { line_ = line; }

private:
    void ensureBuffer();

    Data data_;
    Array linePtrArray_;
    Dictionary labelDict_;
    int line_ = 0;
    std::string buffer_;  // cStringAtIndex 用（内部バッファ）
};

}  // namespace ty

#endif  // TY_TYSCRIPTSTREAM_H
