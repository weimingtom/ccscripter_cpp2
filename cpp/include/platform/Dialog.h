// =============================================================================
//  ty/platform/Dialog.h
//  NSOpenPanel / NSSavePanel / NSRunAlertPanel 相当。
//  無頭バックエンドでは「既定の応答」を返す（テストでは setAutoResponse で指定）。
// =============================================================================
#ifndef TY_PLATFORM_DIALOG_H
#define TY_PLATFORM_DIALOG_H

#include <string>
#include <vector>

#include "foundation/Object.h"

namespace ty {

// 原 NSAlertButtonReturn / NSOKButton / NSCancelButton
inline constexpr int NSOKButton = 1;
inline constexpr int NSCancelButton = 0;
inline constexpr int NSAlertDefaultReturn = 1;
inline constexpr int NSAlertAlternateReturn = 0;
inline constexpr int NSAlertOtherReturn = -1;

class FilePanel : public Object {
public:
    FilePanel() = default;

    std::string className() const override { return "FilePanel"; }

    void setTitle(const std::string& title) { title_ = title; }
    const std::string& title() const { return title_; }

    // 原 -setCanChooseDirectories: / -setCanChooseFiles: / -setAllowsMultipleSelection:
    void setCanChooseDirectories(bool flag) { canChooseDirectories_ = flag; }
    void setCanChooseFiles(bool flag) { canChooseFiles_ = flag; }
    void setAllowsMultipleSelection(bool flag) { allowsMultipleSelection_ = flag; }
    // 原 -setDirectory:
    void setDirectory(const std::string& directory) { directory_ = directory; }
    // 原 -setRequiredFileType: / -setAllowedFileTypes:
    void setRequiredFileType(const std::string& type) { requiredFileType_ = type; }
    void setAllowedFileTypes(const std::vector<std::string>& types) { allowedFileTypes_ = types; }

    // 原 -runModal（NSOKButton / NSCancelButton）
    int runModal();

    // 原 -filename / -filenames / -directory
    std::string filename() const;
    std::vector<std::string> filenames() const { return filenames_; }
    std::string directory() const { return directory_; }

    // テスト／無頭用：応答を固定する
    void setAutoResponse(bool ok, const std::string& path);

private:
    std::string title_;
    std::string directory_;
    std::string requiredFileType_;
    std::vector<std::string> allowedFileTypes_;
    bool canChooseDirectories_ = false;
    bool canChooseFiles_ = true;
    bool allowsMultipleSelection_ = false;

    bool autoResponseSet_ = false;
    bool autoResponseOk_ = false;
    std::string autoResponsePath_;
    std::vector<std::string> filenames_;
};

// 原 NSRunAlertPanel 系。既定ボタンは NSAlertDefaultReturn を返す。
int runAlertPanel(const std::string& title, const std::string& message,
                  const std::string& defaultButton = "OK",
                  const std::string& alternateButton = std::string(),
                  const std::string& otherButton = std::string());
int runInformationalAlertPanel(const std::string& title, const std::string& message,
                               const std::string& defaultButton = "OK",
                               const std::string& alternateButton = std::string(),
                               const std::string& otherButton = std::string());
int runCriticalAlertPanel(const std::string& title, const std::string& message,
                          const std::string& defaultButton = "OK",
                          const std::string& alternateButton = std::string(),
                          const std::string& otherButton = std::string());

// 応答の固定（テスト・無頭用）。clearAutoResponses() で解除。
void setAutoAlertResponse(int response);
void clearAutoAlertResponses();

// 原 -stopModalWithCode: / NSApp のモーダル関連（無頭では何もしない）
void stopModalWithCode(int code);
void abortModal();

}  // namespace ty

#endif  // TY_PLATFORM_DIALOG_H
