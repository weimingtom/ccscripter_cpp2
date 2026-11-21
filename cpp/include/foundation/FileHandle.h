// =============================================================================
//  ty/foundation/FileHandle.h
//  NSFileHandle 相当。アーカイブ（SAR/NSA）の走査で使う。
// =============================================================================
#ifndef TY_FOUNDATION_FILEHANDLE_H
#define TY_FOUNDATION_FILEHANDLE_H

#include <cstdio>
#include <memory>
#include <string>

#include "foundation/Data.h"
#include "foundation/Object.h"

namespace ty {

class FileHandle {
public:
    FileHandle() = default;

    static FileHandle fileHandleForReadingAtPath(const std::string& path);
    static FileHandle fileHandleForWritingAtPath(const std::string& path);
    static FileHandle fileHandleForUpdatingAtPath(const std::string& path);

    bool isOpen() const { return file_ != nullptr; }

    // 原 -readDataOfLength: / -readDataToEndOfFile
    Data readDataOfLength(size_t length);
    Data readDataToEndOfFile();

    // 原 -offsetInFile / -seekToFileOffset: / -seekToEndOfFile
    long long offsetInFile() const;
    long long seekToFileOffset(long long offset);
    long long seekToEndOfFile();

    void writeData(const Data& data);
    void writeBytes(const void* bytes, size_t length);
    void closeFile();
    bool synchronizeFile();

    // 拡張（原コードでカテゴリとして定義されているもの）
    Data readDataOffset(long long offset, size_t length);

private:
    struct FileCloser {
        void operator()(std::FILE* f) const {
            if (f) std::fclose(f);
        }
    };
    std::shared_ptr<std::FILE> file_;
};

}  // namespace ty

#endif  // TY_FOUNDATION_FILEHANDLE_H
