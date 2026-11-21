// =============================================================================
//  ty/foundation/FileManager.cpp
//  NSFileManager / NSBundle 相当（原ファイル：source/TYResourceServer.m /
//  source/TYFileLog.m / source/TYMainController.m などでの NSFileManager 使用箇所）。
//
//  移植方針：
//    * パスの内部表現は常に UTF-8 かつ '/' 区切り（ガイド §4.1 の文字列規約）。
//    * Windows では *_W 系 API を使い、UTF-8 -> UTF-16 変換を挟む
//      （日本語ファイル名を扱えるようにするため）。
//    * POSIX では <dirent.h> / <sys/stat.h> / <unistd.h> を使う。
//    * std::filesystem には依存しない（ツールチェーン（zig + libc++）での
//      可用性を前提にしないため）。確認済みで使えるが必要がない。
//    * どの関数も空文字列・存在しないパスに対して false / 空を返し、例外は投げない。
//
//  Copyright (c) 2004-2006 toveta / CCScripter (BSD License) を引き継ぐ。
// =============================================================================
#include "foundation/FileManager.h"

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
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
#  include <io.h>
#else
#  include <dirent.h>
#  include <sys/stat.h>
#  include <sys/types.h>
#  include <unistd.h>
#endif

namespace ty {
namespace file {
namespace {

constexpr char kSeparator = '/';
constexpr size_t kCopyBufferSize = 64 * 1024;

// -----------------------------------------------------------------------------
// パスユーティリティ（StringUtil に依存せず完結させる。ここは Foundation の
// 最も下層なので、他ユニットの実装に引きずられないようにしておく）
// -----------------------------------------------------------------------------

bool isPathSeparator(char c) { return c == '/' || c == '\\'; }

// Windows の区切り '\' を内部表現 '/' に統一する。
std::string normalizeSeparators(const std::string& path) {
    std::string result = path;
    for (char& c : result) {
        if (c == '\\') c = '/';
    }
    return result;
}

// 末尾の余分な区切りを落とす（ルート "/" や "C:/" は残す）。
std::string trimTrailingSeparators(const std::string& path) {
    if (path.empty()) return path;
    std::string result = path;
    while (result.size() > 1 && isPathSeparator(result.back())) {
        if (result.size() == 3 && result[1] == ':') break;  // "C:/" はそのまま
        result.pop_back();
    }
    return result;
}

// dir + "/" + name（どちらかが空なら他方。区切りの重複は作らない）
std::string joinPath(const std::string& dir, const std::string& name) {
    if (dir.empty()) return name;
    if (name.empty()) return dir;
    std::string result = dir;
    if (!isPathSeparator(result.back())) result.push_back(kSeparator);
    size_t begin = 0;
    while (begin < name.size() && isPathSeparator(name[begin])) ++begin;
    result.append(name, begin, std::string::npos);
    return result;
}

bool isAbsolutePathName(const std::string& path) {
    if (path.empty()) return false;
    if (isPathSeparator(path[0])) return true;  // "/foo" も "\\foo" も絶対
    if (path.size() >= 2 && path[1] == ':') return true;  // "C:/foo"
    return false;
}

// 親ディレクトリ（無ければ空文字列）。"a" の親は ""、"C:/a" の親は "C:/"。
std::string parentOf(const std::string& path) {
    if (path.empty()) return std::string();
    size_t end = path.size();
    while (end > 0 && isPathSeparator(path[end - 1])) --end;
    size_t separator = end;
    while (separator > 0 && !isPathSeparator(path[separator - 1])) --separator;
    if (separator == 0) return std::string();  // 相対名のみ → 親なし

    std::string result = path.substr(0, separator);
    while (result.size() > 1 && isPathSeparator(result.back())) {
        if (result.size() == 3 && result[1] == ':') break;  // "C:/"
        result.pop_back();
    }
    return result;
}

// 最後のパス要素（原 -lastPathComponent）
std::string baseNameOf(const std::string& path) {
    if (path.empty()) return std::string();
    size_t end = path.size();
    while (end > 0 && isPathSeparator(path[end - 1])) --end;
    size_t begin = end;
    while (begin > 0 && !isPathSeparator(path[begin - 1])) --begin;
    return path.substr(begin, end - begin);
}

// 拡張子（ドットを含まない）。".bashrc" のような隠しファイルは拡張子なし扱い。
std::string extensionOf(const std::string& path) {
    const std::string name = baseNameOf(path);
    const size_t dot = name.rfind('.');
    if (dot == std::string::npos || dot == 0) return std::string();
    return name.substr(dot + 1);
}

// ASCII 限定の大文字小文字無視比較（拡張子の比較に使う）
char asciiLower(char c) {
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
}

bool equalsIgnoreCaseAscii(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (asciiLower(a[i]) != asciiLower(b[i])) return false;
    }
    return true;
}

#ifdef _WIN32
// -----------------------------------------------------------------------------
// UTF-8 <-> UTF-16（Windows の *_W API 用）
// -----------------------------------------------------------------------------

// UTF-8 -> UTF-16。区切りは Win32 API が受け付ける '\' に寄せる。
std::wstring widePath(const std::string& utf8Path) {
    if (utf8Path.empty()) return std::wstring();
    std::string normalized = normalizeSeparators(utf8Path);
    for (char& c : normalized) {
        if (c == '/') c = '\\';
    }
    const int length = ::MultiByteToWideChar(CP_UTF8, 0, normalized.data(),
                                             static_cast<int>(normalized.size()), nullptr, 0);
    if (length <= 0) return std::wstring();
    std::wstring wide(static_cast<size_t>(length), L'\0');
    const int written = ::MultiByteToWideChar(CP_UTF8, 0, normalized.data(),
                                              static_cast<int>(normalized.size()),
                                              wide.data(), length);
    if (written <= 0) return std::wstring();
    wide.resize(static_cast<size_t>(written));
    return wide;
}

// UTF-16 -> UTF-8。区切りは内部表現の '/' に統一する。
std::string narrowPath(const std::wstring& wide) {
    if (wide.empty()) return std::string();
    const int length = ::WideCharToMultiByte(CP_UTF8, 0, wide.data(),
                                             static_cast<int>(wide.size()), nullptr, 0,
                                             nullptr, nullptr);
    if (length <= 0) return std::string();
    std::string utf8(static_cast<size_t>(length), '\0');
    const int written = ::WideCharToMultiByte(CP_UTF8, 0, wide.data(),
                                              static_cast<int>(wide.size()),
                                              utf8.data(), length, nullptr, nullptr);
    if (written <= 0) return std::string();
    utf8.resize(static_cast<size_t>(written));
    for (char& c : utf8) {
        if (c == '\\') c = '/';
    }
    return utf8;
}

// 環境変数の読み出し（未設定なら空文字列）
std::string environmentVariable(const wchar_t* name) {
    const DWORD length = ::GetEnvironmentVariableW(name, nullptr, 0);
    if (length == 0) return std::string();
    std::vector<wchar_t> buffer(static_cast<size_t>(length) + 1, L'\0');
    const DWORD written = ::GetEnvironmentVariableW(name, buffer.data(), length + 1);
    if (written == 0) return std::string();
    return narrowPath(std::wstring(buffer.data(), written));
}
#endif  // _WIN32

// -----------------------------------------------------------------------------
// 基本操作の下請け
// -----------------------------------------------------------------------------

// 1 階層だけ作る。既に存在してディレクトリなら成功（mkdir -p の 1 歩）。
bool makeDirectoryPath(const std::string& path) {
    if (path.empty()) return false;
#ifdef _WIN32
    const std::wstring wide = widePath(path);
    if (wide.empty()) return false;
    if (::CreateDirectoryW(wide.c_str(), nullptr)) return true;
    const DWORD error = ::GetLastError();
    return (error == ERROR_ALREADY_EXISTS || error == ERROR_FILE_EXISTS) && isDirectory(path);
#else
    if (::mkdir(path.c_str(), 0777) == 0) return true;
    return errno == EEXIST && isDirectory(path);
#endif
}

// バイト列をそのままファイルへ書き出す（親ディレクトリの作成は呼び出し側の責務）。
bool writeFileBytes(const std::string& path, const void* bytes, size_t length) {
    if (path.empty()) return false;
#ifdef _WIN32
    const std::wstring wide = widePath(path);
    if (wide.empty()) return false;
    std::FILE* stream = ::_wfopen(wide.c_str(), L"wb");
#else
    std::FILE* stream = std::fopen(path.c_str(), "wb");
#endif
    if (stream == nullptr) return false;

    bool ok = true;
    if (bytes != nullptr && length > 0) {
        ok = std::fwrite(bytes, 1, length, stream) == length;
    }
    if (std::fflush(stream) != 0) ok = false;
    if (std::fclose(stream) != 0) ok = false;
    if (!ok) removeFile(path);  // 中途半端なファイルを残さない
    return ok;
}

// 原子的な置き換え（rename 相当）。Windows では宛先を消してから再試行する。
bool replaceFile(const std::string& from, const std::string& to) {
    if (from.empty() || to.empty()) return false;
#ifdef _WIN32
    const std::wstring wideFrom = widePath(from);
    const std::wstring wideTo = widePath(to);
    if (wideFrom.empty() || wideTo.empty()) return false;
    if (::MoveFileExW(wideFrom.c_str(), wideTo.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    // 宛先が読み取り専用などで置換できない場合は一度削除してから再試行する
    if (exists(to)) {
        if (!removeFile(to)) return false;
        if (::MoveFileExW(wideFrom.c_str(), wideTo.c_str(), MOVEFILE_REPLACE_EXISTING)) return true;
    }
    return false;
#else
    return ::rename(from.c_str(), to.c_str()) == 0;
#endif
}

// 一時ファイル名用の連番（プロセス内で一意）
unsigned long long nextSerial() {
    static std::atomic<unsigned long long> counter{0};
    return counter.fetch_add(1, std::memory_order_relaxed) + 1;
}

// -----------------------------------------------------------------------------
// applicationDirectory の上書き値と自動検出
// -----------------------------------------------------------------------------
std::string& applicationDirectoryOverride() {
    static std::string value;
    return value;
}

// 実行ファイルのあるディレクトリ（原 NSBundle -bundlePath 相当の基準）
std::string detectApplicationDirectory() {
#ifdef _WIN32
    std::vector<wchar_t> buffer(MAX_PATH, L'\0');
    for (;;) {
        ::SetLastError(ERROR_SUCCESS);
        const DWORD written = ::GetModuleFileNameW(nullptr, buffer.data(),
                                                   static_cast<DWORD>(buffer.size()));
        if (written == 0) return currentDirectoryPath();
        if (written < buffer.size()) {
            const std::string executablePath =
                narrowPath(std::wstring(buffer.data(), written));
            const std::string directory = parentOf(executablePath);
            return directory.empty() ? currentDirectoryPath() : directory;
        }
        // バッファ不足（UNC パスなど）→ 倍にして再試行
        buffer.resize(buffer.size() * 2);
    }
#else
    // Linux は /proc/self/exe、それ以外は呼び出し側で setApplicationDirectory する
    std::vector<char> buffer(1024, '\0');
    for (;;) {
        const ssize_t length = ::readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);
        if (length <= 0) return currentDirectoryPath();
        if (static_cast<size_t>(length) < buffer.size() - 1) {
            buffer[static_cast<size_t>(length)] = '\0';
            const std::string executablePath(buffer.data());
            const std::string directory = parentOf(executablePath);
            return directory.empty() ? currentDirectoryPath() : directory;
        }
        buffer.resize(buffer.size() * 2);
    }
#endif
}

}  // namespace

// -----------------------------------------------------------------------------
// 存在・種別・属性
// -----------------------------------------------------------------------------
bool exists(const std::string& path) {
    if (path.empty()) return false;
#ifdef _WIN32
    const std::wstring wide = widePath(path);
    if (wide.empty()) return false;
    return ::GetFileAttributesW(wide.c_str()) != INVALID_FILE_ATTRIBUTES;
#else
    struct stat info;
    return ::stat(path.c_str(), &info) == 0;
#endif
}

bool isDirectory(const std::string& path) {
    if (path.empty()) return false;
#ifdef _WIN32
    const std::wstring wide = widePath(path);
    if (wide.empty()) return false;
    const DWORD attributes = ::GetFileAttributesW(wide.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) return false;
    return (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
#else
    struct stat info;
    if (::stat(path.c_str(), &info) != 0) return false;
    return S_ISDIR(info.st_mode);
#endif
}

bool isReadable(const std::string& path) {
    if (path.empty()) return false;
#ifdef _WIN32
    if (!exists(path)) return false;
    if (isDirectory(path)) return true;  // 一覧取得できるものとみなす
    const std::wstring wide = widePath(path);
    if (wide.empty()) return false;
    return ::_waccess(wide.c_str(), 4) == 0;  // 4 == 読み取り
#else
    return ::access(path.c_str(), R_OK) == 0;
#endif
}

bool isWritable(const std::string& path) {
    if (path.empty()) return false;
#ifdef _WIN32
    const std::wstring wide = widePath(path);
    if (wide.empty()) return false;
    const DWORD attributes = ::GetFileAttributesW(wide.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) return false;
    if ((attributes & FILE_ATTRIBUTE_READONLY) != 0) return false;
    return ::_waccess(wide.c_str(), 2) == 0;  // 2 == 書き込み
#else
    return ::access(path.c_str(), W_OK) == 0;
#endif
}

// サイズ（取得できない場合・ディレクトリは 0）
long long fileSize(const std::string& path) {
    if (path.empty()) return 0;
#ifdef _WIN32
    const std::wstring wide = widePath(path);
    if (wide.empty()) return 0;
    WIN32_FILE_ATTRIBUTE_DATA data;
    if (!::GetFileAttributesExW(wide.c_str(), GetFileExInfoStandard, &data)) return 0;
    if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) return 0;
    return (static_cast<long long>(data.nFileSizeHigh) << 32) |
           static_cast<long long>(data.nFileSizeLow);
#else
    struct stat info;
    if (::stat(path.c_str(), &info) != 0) return 0;
    if (S_ISDIR(info.st_mode)) return 0;
    return static_cast<long long>(info.st_size);
#endif
}

// 更新時刻（epoch 秒）。取得できない場合は 0（1970-01-01）。
long long modificationTime(const std::string& path) {
    if (path.empty()) return 0;
#ifdef _WIN32
    const std::wstring wide = widePath(path);
    if (wide.empty()) return 0;
    WIN32_FILE_ATTRIBUTE_DATA data;
    if (!::GetFileAttributesExW(wide.c_str(), GetFileExInfoStandard, &data)) return 0;
    const unsigned long long fileTime =
        (static_cast<unsigned long long>(data.ftLastWriteTime.dwHighDateTime) << 32) |
        static_cast<unsigned long long>(data.ftLastWriteTime.dwLowDateTime);
    // FILETIME は 1601-01-01 からの 100ns 単位。Unix epoch との差を引く。
    constexpr unsigned long long kEpochDifference = 116444736000000000ULL;
    if (fileTime >= kEpochDifference) {
        return static_cast<long long>((fileTime - kEpochDifference) / 10000000ULL);
    }
    return -static_cast<long long>((kEpochDifference - fileTime) / 10000000ULL);
#else
    struct stat info;
    if (::stat(path.c_str(), &info) != 0) return 0;
    return static_cast<long long>(info.st_mtime);
#endif
}

// -----------------------------------------------------------------------------
// ディレクトリ内容（原 -directoryContentsAtPath:）
//  ファイル名のみを返す（フルパスではない）。"." と ".." は除外し、
//  結果は決定的にするためバイト順でソートする。
// -----------------------------------------------------------------------------
std::vector<std::string> directoryContents(const std::string& path) {
    std::vector<std::string> names;
    if (path.empty()) return names;
#ifdef _WIN32
    std::wstring pattern = widePath(path);
    if (pattern.empty()) return names;
    if (!pattern.empty() && pattern.back() != L'\\' && pattern.back() != L'/') {
        pattern.push_back(L'\\');
    }
    pattern.push_back(L'*');

    WIN32_FIND_DATAW entry;
    HANDLE handle = ::FindFirstFileW(pattern.c_str(), &entry);
    if (handle == INVALID_HANDLE_VALUE) return names;
    do {
        const std::wstring name(entry.cFileName);
        if (name == L"." || name == L"..") continue;
        names.push_back(narrowPath(name));
    } while (::FindNextFileW(handle, &entry));
    ::FindClose(handle);
#else
    DIR* directory = ::opendir(path.c_str());
    if (directory == nullptr) return names;
    while (struct dirent* entry = ::readdir(directory)) {
        const std::string name(entry->d_name);
        if (name == "." || name == "..") continue;
        names.push_back(name);
    }
    ::closedir(directory);
#endif
    std::sort(names.begin(), names.end());
    return names;
}

// 原 -fileExistsAtPath:isDirectory:
bool fileExistsAtPath(const std::string& path, bool* isDirectory) {
    if (isDirectory != nullptr) *isDirectory = false;
    if (!exists(path)) return false;
    if (isDirectory != nullptr) *isDirectory = file::isDirectory(path);
    return true;
}

// -----------------------------------------------------------------------------
// ディレクトリ操作（原 -createDirectoryAtPath:withIntermediateDirectories:）
// -----------------------------------------------------------------------------
bool createDirectory(const std::string& path, bool withIntermediateDirectories) {
    const std::string target = trimTrailingSeparators(normalizeSeparators(path));
    if (target.empty()) return false;
    if (isDirectory(target)) return true;
    if (!withIntermediateDirectories) return makeDirectoryPath(target);

    // 先頭から 1 階層ずつ作る（mkdir -p 相当）
    std::vector<std::string> prefixes;
    for (size_t i = 1; i <= target.size(); ++i) {
        if (i == target.size() || isPathSeparator(target[i])) {
            prefixes.push_back(target.substr(0, i));
        }
    }
    for (const std::string& prefix : prefixes) {
        if (prefix.empty()) continue;
        if (isDirectory(prefix)) continue;
        if (!makeDirectoryPath(prefix) && !isDirectory(prefix)) return false;
    }
    return isDirectory(target);
}

bool removeFile(const std::string& path) {
    if (path.empty()) return false;
#ifdef _WIN32
    const std::wstring wide = widePath(path);
    if (wide.empty()) return false;
    if (::DeleteFileW(wide.c_str())) return true;
    // 原 -removeFileAtPath: はディレクトリも削除対象
    if (isDirectory(path)) return removeDirectory(path);
    return false;
#else
    if (::unlink(path.c_str()) == 0) return true;
    if (isDirectory(path)) return removeDirectory(path);
    return false;
#endif
}

// 原 -removeFileAtPath: に合わせて再帰削除する（空でないディレクトリも消える）。
bool removeDirectory(const std::string& path) {
    if (path.empty() || !isDirectory(path)) return false;
    for (const std::string& name : directoryContents(path)) {
        const std::string child = joinPath(path, name);
        if (isDirectory(child)) {
            if (!removeDirectory(child)) return false;
            continue;
        }
#ifdef _WIN32
        const std::wstring wide = widePath(child);
        if (wide.empty() || !::DeleteFileW(wide.c_str())) return false;
#else
        if (::unlink(child.c_str()) != 0) return false;
#endif
    }
#ifdef _WIN32
    const std::wstring wide = widePath(path);
    if (wide.empty()) return false;
    if (::RemoveDirectoryW(wide.c_str())) return true;
    return !exists(path);
#else
    if (::rmdir(path.c_str()) == 0) return true;
    return !exists(path);
#endif
}

// 原 -copyPath:toPath:handler:（ディレクトリの再帰コピーは対象外）
bool copyFile(const std::string& from, const std::string& to) {
    if (from.empty() || to.empty()) return false;
    if (!exists(from) || isDirectory(from)) return false;

    // 出力先の親ディレクトリが無ければ作る
    const std::string parent = parentOf(normalizeSeparators(to));
    if (!parent.empty() && !isDirectory(parent)) {
        if (!createDirectory(parent)) return false;
    }

#ifdef _WIN32
    const std::wstring wideFrom = widePath(from);
    const std::wstring wideTo = widePath(to);
    if (wideFrom.empty() || wideTo.empty()) return false;
    return ::CopyFileW(wideFrom.c_str(), wideTo.c_str(), FALSE) != 0;
#else
    std::FILE* source = std::fopen(from.c_str(), "rb");
    if (source == nullptr) return false;
    std::FILE* destination = std::fopen(to.c_str(), "wb");
    if (destination == nullptr) {
        std::fclose(source);
        return false;
    }
    std::vector<char> buffer(kCopyBufferSize);
    bool ok = true;
    for (;;) {
        const size_t got = std::fread(buffer.data(), 1, buffer.size(), source);
        if (got == 0) break;
        if (std::fwrite(buffer.data(), 1, got, destination) != got) {
            ok = false;
            break;
        }
    }
    if (std::ferror(source) != 0) ok = false;
    std::fclose(source);
    if (std::fflush(destination) != 0) ok = false;
    if (std::fclose(destination) != 0) ok = false;
    if (!ok) ::unlink(to.c_str());
    return ok;
#endif
}

// 原 -movePath:toPath:handler:（宛先が存在すれば置き換える）
bool moveFile(const std::string& from, const std::string& to) {
    if (from.empty() || to.empty()) return false;
    if (!exists(from)) return false;

    const std::string parent = parentOf(normalizeSeparators(to));
    if (!parent.empty() && !isDirectory(parent)) {
        if (!createDirectory(parent)) return false;
    }

#ifdef _WIN32
    const std::wstring wideFrom = widePath(from);
    const std::wstring wideTo = widePath(to);
    if (wideFrom.empty() || wideTo.empty()) return false;
    const DWORD flags = MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED;
    if (::MoveFileExW(wideFrom.c_str(), wideTo.c_str(), flags)) return true;
    // 宛先が残っていると失敗することがあるので、消してから再試行
    if (exists(to)) {
        if (!removeFile(to)) return false;
        if (::MoveFileExW(wideFrom.c_str(), wideTo.c_str(), flags)) return true;
    }
    return false;
#else
    if (::rename(from.c_str(), to.c_str()) == 0) return true;
    if (errno == EXDEV && !isDirectory(from)) {
        // デバイスをまたぐ移動はコピー＋削除で代替する
        if (!copyFile(from, to)) return false;
        return removeFile(from);
    }
    return false;
#endif
}

// -----------------------------------------------------------------------------
// カレントディレクトリ
// -----------------------------------------------------------------------------
std::string currentDirectoryPath() {
#ifdef _WIN32
    const DWORD required = ::GetCurrentDirectoryW(0, nullptr);
    if (required == 0) return std::string();
    std::vector<wchar_t> buffer(static_cast<size_t>(required) + 1, L'\0');
    const DWORD written = ::GetCurrentDirectoryW(required + 1, buffer.data());
    if (written == 0) return std::string();
    return narrowPath(std::wstring(buffer.data(), written));
#else
    std::vector<char> buffer(4096, '\0');
    for (;;) {
        if (::getcwd(buffer.data(), buffer.size()) != nullptr) {
            return std::string(buffer.data());
        }
        if (errno != ERANGE) return std::string();
        buffer.resize(buffer.size() * 2);
    }
#endif
}

bool changeCurrentDirectoryPath(const std::string& path) {
    if (path.empty()) return false;
#ifdef _WIN32
    const std::wstring wide = widePath(path);
    if (wide.empty()) return false;
    return ::SetCurrentDirectoryW(wide.c_str()) != 0;
#else
    return ::chdir(path.c_str()) == 0;
#endif
}

// -----------------------------------------------------------------------------
// アプリケーション／資源ディレクトリ（原 NSBundle の資源探索に相当）
// -----------------------------------------------------------------------------
std::string applicationDirectory() {
    const std::string& override = applicationDirectoryOverride();
    if (!override.empty()) return override;
    // 実行ファイルの位置はプロセス中に変わらないので 1 度だけ求めてキャッシュする
    static const std::string cached = detectApplicationDirectory();
    return cached;
}

void setApplicationDirectory(const std::string& path) {
    applicationDirectoryOverride() =
        trimTrailingSeparators(normalizeSeparators(path));
}

std::string resourceDirectory() {
    return joinPath(applicationDirectory(), "Resources");
}

std::string homeDirectory() {
#ifdef _WIN32
    std::string home = environmentVariable(L"USERPROFILE");
    if (home.empty()) {
        const std::string drive = environmentVariable(L"HOMEDRIVE");
        const std::string path = environmentVariable(L"HOMEPATH");
        if (!drive.empty() || !path.empty()) home = drive + path;
    }
    return trimTrailingSeparators(home);
#else
    const char* home = ::getenv("HOME");
    if (home == nullptr || *home == '\0') return std::string();
    return trimTrailingSeparators(home);
#endif
}

std::string temporaryDirectory() {
#ifdef _WIN32
    const DWORD required = ::GetTempPathW(0, nullptr);
    if (required == 0) return currentDirectoryPath();
    std::vector<wchar_t> buffer(static_cast<size_t>(required) + 1, L'\0');
    const DWORD written = ::GetTempPathW(required + 1, buffer.data());
    if (written == 0) return currentDirectoryPath();
    const std::string directory =
        trimTrailingSeparators(narrowPath(std::wstring(buffer.data(), written)));
    return directory.empty() ? currentDirectoryPath() : directory;
#else
    const char* environment = ::getenv("TMPDIR");
    if (environment != nullptr && *environment != '\0') {
        return trimTrailingSeparators(environment);
    }
    return std::string("/tmp");
#endif
}

// -----------------------------------------------------------------------------
// 資源探索（原 -pathForResource:ofType:）
//  resourceDirectory() → applicationDirectory() → currentDirectoryPath() の順に探す。
// -----------------------------------------------------------------------------
std::string pathForResource(const std::string& name, const std::string& extension) {
    if (name.empty() && extension.empty()) return std::string();

    std::string fileName = name;
    if (!extension.empty()) {
        std::string ext = extension;
        if (ext.front() == '.') ext.erase(0, 1);
        if (!ext.empty()) {
            fileName += ".";
            fileName += ext;
        }
    }
    if (fileName.empty()) return std::string();

    const std::string directories[] = {resourceDirectory(), applicationDirectory(),
                                       currentDirectoryPath()};
    for (const std::string& directory : directories) {
        if (directory.empty()) continue;
        const std::string candidate = joinPath(directory, fileName);
        if (exists(candidate)) return candidate;
    }
    return std::string();
}

// 原コードの探索パス（アプリケーションディレクトリ → カレント）
std::string findFileInSearchPaths(const std::string& fileName,
                                  const std::vector<std::string>& searchPaths) {
    if (fileName.empty()) return std::string();
    if (isAbsolutePathName(fileName)) {
        return exists(fileName) ? fileName : std::string();
    }

    std::vector<std::string> directories = searchPaths;
    if (directories.empty()) {
        directories.push_back(applicationDirectory());
        directories.push_back(currentDirectoryPath());
    }
    for (const std::string& directory : directories) {
        if (directory.empty()) continue;
        const std::string candidate = joinPath(directory, fileName);
        if (exists(candidate)) return candidate;
    }
    return std::string();
}

// -----------------------------------------------------------------------------
// パス解決（原 -absolutePath / -fullPath:forBase:）
// -----------------------------------------------------------------------------
std::string absolutePath(const std::string& path) {
    if (path.empty()) return std::string();
    const std::string normalized = normalizeSeparators(path);
    if (isAbsolutePathName(normalized)) return normalized;
    const std::string current = currentDirectoryPath();
    if (current.empty()) return normalized;
    return joinPath(current, normalized);
}

std::string fullPath(const std::string& path, const std::string& base) {
    if (path.empty()) return std::string();
    const std::string normalized = normalizeSeparators(path);
    if (base.empty() || isAbsolutePathName(normalized)) return normalized;
    return joinPath(normalizeSeparators(base), normalized);
}

// -----------------------------------------------------------------------------
// 拡張子フィルタ付き一覧（フルパスを返す）
// -----------------------------------------------------------------------------
std::vector<std::string> filesWithExtension(const std::string& directory,
                                            const std::string& extension,
                                            bool recursive) {
    std::vector<std::string> result;
    if (directory.empty()) return result;

    std::string wanted = extension;
    if (!wanted.empty() && wanted.front() == '.') wanted.erase(0, 1);

    for (const std::string& name : directoryContents(directory)) {
        const std::string full = joinPath(directory, name);
        if (isDirectory(full)) {
            if (recursive) {
                const std::vector<std::string> nested =
                    filesWithExtension(full, extension, true);
                result.insert(result.end(), nested.begin(), nested.end());
            }
            continue;
        }
        if (wanted.empty() || equalsIgnoreCaseAscii(extensionOf(name), wanted)) {
            result.push_back(full);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

// -----------------------------------------------------------------------------
// 一時ファイル名（原 NSTemporaryDirectory + 連番。ファイルは作らない）
// -----------------------------------------------------------------------------
std::string uniqueTemporaryPath(const std::string& prefix, const std::string& extension) {
    std::string ext = extension;
    if (!ext.empty() && ext.front() == '.') ext.erase(0, 1);

    const std::string directory = temporaryDirectory();
    for (int attempt = 0; attempt < 1000; ++attempt) {
        std::string name = prefix;
        name += std::to_string(static_cast<long long>(std::time(nullptr)));
        name += "-";
        name += std::to_string(nextSerial());
        if (!ext.empty()) {
            name += ".";
            name += ext;
        }
        const std::string candidate = joinPath(directory, name);
        if (!exists(candidate)) return candidate;  // 実ファイルは作らない
    }
    // ここに来るのは異常だが、呼び出し側が困らないよう最後の候補を返す
    return joinPath(directory, prefix + "tmp");
}

// -----------------------------------------------------------------------------
// データ入出力（原 -writeToFile:atomically: / +dataWithContentsOfFile:）
// -----------------------------------------------------------------------------
bool writeData(const Data& data, const std::string& path, bool atomically) {
    if (path.empty()) return false;
    if (isDirectory(path)) return false;

    const std::string parent = parentOf(normalizeSeparators(path));
    if (!parent.empty() && !isDirectory(parent)) {
        if (!createDirectory(parent)) return false;
    }

    if (!atomically) {
        return writeFileBytes(path, data.bytes(), data.length());
    }

    // 原子的書き込み：同階層の一時ファイルに書いてから置き換える
    const std::string temporary =
        path + ".tmp" + std::to_string(nextSerial());
    if (!writeFileBytes(temporary, data.bytes(), data.length())) {
        removeFile(temporary);
        return false;
    }
    if (!replaceFile(temporary, path)) {
        removeFile(temporary);
        return false;
    }
    return true;
}

Data readData(const std::string& path) {
    if (path.empty()) return Data();
    if (isDirectory(path)) return Data();  // ディレクトリは読めない

#ifdef _WIN32
    const std::wstring wide = widePath(path);
    if (wide.empty()) return Data();
    std::FILE* stream = ::_wfopen(wide.c_str(), L"rb");
#else
    std::FILE* stream = std::fopen(path.c_str(), "rb");
#endif
    if (stream == nullptr) return Data();  // 存在しない／開けない → 空（isNone）

    Data data;
    std::vector<uint8_t> buffer(kCopyBufferSize);
    for (;;) {
        const size_t got = std::fread(buffer.data(), 1, buffer.size(), stream);
        if (got == 0) break;
        data.appendBytes(buffer.data(), got);
    }
    const bool failed = std::ferror(stream) != 0;
    std::fclose(stream);
    if (failed) return Data();
    // 空ファイルでも「オープンに成功した」ことを表す長さ 0 の Data を返す
    //（既定の Data() は isNone() == true なので区別できる）
    if (data.isNone()) return Data(0);
    return data;
}

// 原 -writeToFile:atomically:（テキスト）。バイト列をそのまま書き、文字コード変換はしない。
bool writeString(const std::string& text, const std::string& path) {
    const Data data = Data::withBytes(text.data(), text.size());
    return writeData(data, path, false);
}

// 原 +stringWithContentsOfFile:。バイト列をそのまま返し、文字コード変換はしない。
std::string readString(const std::string& path) {
    const Data data = readData(path);
    if (data.isNone()) return std::string();
    return data.asString();
}

}  // namespace file
}  // namespace ty
