// =============================================================================
//  ty/foundation/FileManager.h
//  NSFileManager 相当の自由関数群。
// =============================================================================
#ifndef TY_FOUNDATION_FILEMANAGER_H
#define TY_FOUNDATION_FILEMANAGER_H

#include <string>
#include <vector>

#include "foundation/Data.h"

namespace ty {
namespace file {

bool exists(const std::string& path);
bool isDirectory(const std::string& path);
bool isReadable(const std::string& path);
bool isWritable(const std::string& path);
long long fileSize(const std::string& path);
long long modificationTime(const std::string& path);  // epoch 秒

// 原 -directoryContentsAtPath:
std::vector<std::string> directoryContents(const std::string& path);
// 原 -fileExistsAtPath:isDirectory:
bool fileExistsAtPath(const std::string& path, bool* isDirectory = nullptr);

bool createDirectory(const std::string& path, bool withIntermediateDirectories = true);
bool removeFile(const std::string& path);
bool removeDirectory(const std::string& path);
bool copyFile(const std::string& from, const std::string& to);
bool moveFile(const std::string& from, const std::string& to);

std::string currentDirectoryPath();
bool changeCurrentDirectoryPath(const std::string& path);

// 原 NSBundle の資源探索に相当（実行ファイルのあるディレクトリを基準にする）
std::string applicationDirectory();
void setApplicationDirectory(const std::string& path);
std::string resourceDirectory();  // applicationDirectory() 内の Resources
std::string homeDirectory();
std::string temporaryDirectory();

// 実行ファイル／リソースの探索（見つからなければ空文字）
std::string pathForResource(const std::string& name, const std::string& extension);
std::string findFileInSearchPaths(const std::string& fileName,
                                  const std::vector<std::string>& searchPaths = {});

std::string absolutePath(const std::string& path);
std::string fullPath(const std::string& path, const std::string& base = std::string());

// ディレクトリ内のファイル一覧（拡張子フィルタ、再帰可）
std::vector<std::string> filesWithExtension(const std::string& directory,
                                            const std::string& extension,
                                            bool recursive = false);

// 一時ファイル名の生成
std::string uniqueTemporaryPath(const std::string& prefix, const std::string& extension);

// 書き込み（原子的）／読み込み
bool writeData(const Data& data, const std::string& path, bool atomically = true);
Data readData(const std::string& path);

// テキスト入出力（UTF-8 想定）
bool writeString(const std::string& text, const std::string& path);
std::string readString(const std::string& path);

}  // namespace file
}  // namespace ty

#endif  // TY_FOUNDATION_FILEMANAGER_H
