// =============================================================================
//  ty/foundation/FileHandle.cpp
//  NSFileHandle 相当（原ファイル：source/TYSarArchiver.m / source/TYArchiver.m /
//  source/TYNsaArchiver.m の NSFileHandle 使用箇所）。
//
//  移植元の使われ方：
//    sarhandle = [NSFileHandle fileHandleForReadingAtPath:path];
//    readDatabuf = [sarhandle readDataOfLength:2];      // ヘッダ読み出し
//    [handle seekToFileOffset:fileOffset + baseOffset];
//    readData = [handle readDataOfLength:length];       // データ部読み出し
//    [handle closeFile];
//  つまり「シークして指定長だけ読む」だけの用途なので、std::FILE* で十分。
//  ヘッダ側のメンバ（std::shared_ptr<std::FILE> file_）をそのまま実体にする。
//
//  Copyright (c) 2004-2006 toveta / CCScripter (BSD License) を引き継ぐ。
// =============================================================================
#include "foundation/FileHandle.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#endif

namespace ty {
namespace {

// 読み出しの 1 回あたりのバイト数（原 -readDataOfLength: のチャンク読み）
constexpr size_t kReadChunkSize = 8192;

#ifdef _WIN32
// UTF-8 -> UTF-16。Windows の *_w 系 API にパスを渡すために使う。
// 非 ASCII パス（日本語のアーカイブ名など）を扱うために必要。
std::wstring utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) return std::wstring();
    const int length = ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(),
                                             static_cast<int>(utf8.size()), nullptr, 0);
    if (length <= 0) return std::wstring();
    std::wstring wide(static_cast<size_t>(length), L'\0');
    const int written = ::MultiByteToWideChar(CP_UTF8, 0, utf8.data(),
                                              static_cast<int>(utf8.size()),
                                              wide.data(), length);
    if (written <= 0) return std::wstring();
    wide.resize(static_cast<size_t>(written));
    return wide;
}
#endif

// 原 -fileHandleForReadingAtPath: / -fileHandleForWritingAtPath: /
//   -fileHandleForUpdatingAtPath: の実体。
//  Windows では非 ASCII パスのために _wfopen を使う。
//  std::filesystem には依存しない（ツールチェーンの制約を避けるため）。
std::FILE* openFile(const std::string& path, const char* mode) {
    if (path.empty() || mode == nullptr) return nullptr;
#ifdef _WIN32
    const std::wstring widePath = utf8ToWide(path);
    if (widePath.empty()) return nullptr;
    // mode は ASCII（"rb" / "wb" / "r+b"）なので 1 バイトずつ変換すれば足りる
    std::wstring wideMode;
    wideMode.reserve(std::strlen(mode));
    for (const char* p = mode; *p != '\0'; ++p) {
        wideMode.push_back(static_cast<wchar_t>(static_cast<unsigned char>(*p)));
    }
    return ::_wfopen(widePath.c_str(), wideMode.c_str());
#else
    return std::fopen(path.c_str(), mode);
#endif
}

// -offsetInFile 相当（失敗時は 0）。Windows の long は 32bit なので 64bit 版を使う。
long long tellFile(std::FILE* file) {
    if (file == nullptr) return 0;
#ifdef _WIN32
    const __int64 offset = ::_ftelli64(file);
#else
    const long offset = std::ftell(file);  // LP64 では long が 64bit
#endif
    return offset < 0 ? 0 : static_cast<long long>(offset);
}

// -seekToFileOffset: 相当（origin は SEEK_SET 等）。成功で true。
bool seekFile(std::FILE* file, long long offset, int origin) {
    if (file == nullptr) return false;
#ifdef _WIN32
    return ::_fseeki64(file, static_cast<__int64>(offset), origin) == 0;
#else
    return std::fseek(file, static_cast<long>(offset), origin) == 0;
#endif
}

}  // namespace

// -----------------------------------------------------------------------------
// 生成（原 +fileHandleForReadingAtPath: など）
//  失敗時は「空ハンドル」（isOpen() == false）を返す。例外は投げない。
//  原コードは戻り値 nil を if(!handle) で判定していたので、その形を保つ。
// -----------------------------------------------------------------------------
FileHandle FileHandle::fileHandleForReadingAtPath(const std::string& path) {
    FileHandle handle;
    std::FILE* file = openFile(path, "rb");  // 読み込み専用
    if (file == nullptr) return handle;
    handle.file_ = std::shared_ptr<std::FILE>(file, FileCloser());
    return handle;
}

FileHandle FileHandle::fileHandleForWritingAtPath(const std::string& path) {
    FileHandle handle;
    std::FILE* file = openFile(path, "wb");  // 新規作成／切り詰め
    if (file == nullptr) return handle;
    handle.file_ = std::shared_ptr<std::FILE>(file, FileCloser());
    return handle;
}

FileHandle FileHandle::fileHandleForUpdatingAtPath(const std::string& path) {
    FileHandle handle;
    // 原 -fileHandleForUpdatingAtPath: は既存ファイルの読み書き両用。
    // 存在しない場合は失敗（"r+b" は作成しない）。
    std::FILE* file = openFile(path, "r+b");
    if (file == nullptr) return handle;
    handle.file_ = std::shared_ptr<std::FILE>(file, FileCloser());
    return handle;
}

// -----------------------------------------------------------------------------
// 読み出し（原 -readDataOfLength: / -readDataToEndOfFile）
// -----------------------------------------------------------------------------
Data FileHandle::readDataOfLength(size_t length) {
    Data data;
    if (!file_ || length == 0) return data;

    std::vector<uint8_t> buffer(length < kReadChunkSize ? length : kReadChunkSize);
    size_t remaining = length;
    while (remaining > 0) {
        const size_t want = remaining < kReadChunkSize ? remaining : kReadChunkSize;
        const size_t got = std::fread(buffer.data(), 1, want, file_.get());
        if (got == 0) break;  // EOF もしくは読み出しエラー：原同様に打ち切る
        data.appendBytes(buffer.data(), got);
        remaining -= got;
    }
    return data;
}

Data FileHandle::readDataToEndOfFile() {
    Data data;
    if (!file_) return data;

    std::vector<uint8_t> buffer(kReadChunkSize);
    for (;;) {
        const size_t got = std::fread(buffer.data(), 1, buffer.size(), file_.get());
        if (got == 0) break;  // EOF
        data.appendBytes(buffer.data(), got);
    }
    return data;
}

// -----------------------------------------------------------------------------
// 位置（原 -offsetInFile / -seekToFileOffset: / -seekToEndOfFile）
//  クローズ済みは 0。負のオフセットは 0 に丸める（原は例外を投げていたが、
//  移植後は「失敗時 0」で統一する）。
// -----------------------------------------------------------------------------
long long FileHandle::offsetInFile() const {
    if (!file_) return 0;
    return tellFile(file_.get());
}

long long FileHandle::seekToFileOffset(long long offset) {
    if (!file_) return 0;
    const long long clamped = offset < 0 ? 0 : offset;
    if (!seekFile(file_.get(), clamped, SEEK_SET)) return 0;
    return tellFile(file_.get());
}

long long FileHandle::seekToEndOfFile() {
    if (!file_) return 0;
    if (!seekFile(file_.get(), 0, SEEK_END)) return 0;
    return tellFile(file_.get());
}

// -----------------------------------------------------------------------------
// 書き込み（原 -writeData: / -writeBytes:length:）
//  原コード同様、ここではフラッシュしない（-synchronizeFile で明示的に行う）。
// -----------------------------------------------------------------------------
void FileHandle::writeData(const Data& data) {
    writeBytes(data.bytes(), data.length());
}

void FileHandle::writeBytes(const void* bytes, size_t length) {
    if (!file_ || bytes == nullptr || length == 0) return;
    // 戻り値は見ない（原 -writeData: も書き込み失敗を通知しない）
    std::fwrite(bytes, 1, length, file_.get());
}

// 原 -synchronizeFile（成功で true）
bool FileHandle::synchronizeFile() {
    if (!file_) return false;
    return std::fflush(file_.get()) == 0;
}

// 原 -closeFile。二重に呼んでも安全（ハンドルを手放すだけ）。
void FileHandle::closeFile() {
    file_.reset();
}

// -----------------------------------------------------------------------------
// 拡張（原コードのカテゴリ拡張に相当）：
//  source/TYSarArchiver.m
//    [handle seekToFileOffset:offset + baseOffset];
//    readData = [handle readDataOfLength:length];
//  と同じ「シークして読むだけ」の動作。読み出し後の位置は戻さない
//  （呼び出し側が改めてシークする前提。原実装も復元していない）。
// -----------------------------------------------------------------------------
Data FileHandle::readDataOffset(long long offset, size_t length) {
    if (!file_) return Data();
    const long long clamped = offset < 0 ? 0 : offset;
    if (seekToFileOffset(clamped) != clamped) {
        return Data();  // シーク失敗（閉じた／範囲外のストリーム等）
    }
    return readDataOfLength(length);
}

}  // namespace ty
