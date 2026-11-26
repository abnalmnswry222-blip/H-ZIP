#pragma once

#include "../core/AppSettings.hpp"
#include "../core/ArchiveEngine.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <filesystem>
#include <functional>
#include <optional>
#include <string>

namespace hzip::ui {

struct CompressDialogResult {
    std::filesystem::path outputArchive;
    CompressionOptions options;
};

struct ExtractDialogResult {
    std::filesystem::path destinationDir;
    bool createSubfolder = true;
    std::wstring password;
};

struct SettingsDialogResult {
    AppSettings settings;
    bool fileAssociations = false;
};

std::optional<CompressDialogResult> showCompressDialog(
    HWND parent,
    const std::filesystem::path& defaultOutput,
    const AppSettings& settings
);

std::optional<ExtractDialogResult> showExtractDialog(
    HWND parent,
    const std::filesystem::path& archivePath,
    const AppSettings& settings
);

std::optional<std::wstring> showPasswordDialog(
    HWND parent,
    UiLanguage lang
);

void showInfoDialog(
    HWND parent,
    const ArchiveMetadata& meta,
    UiLanguage lang
);

std::optional<SettingsDialogResult> showSettingsDialog(
    HWND parent,
    const AppSettings& current,
    bool currentFileAssoc
);

// Shows live Direct2D Dark Mode progress window with Pause/Resume & Cancel
// Runs `workFn(ProgressController&, const ProgressCallbackFn&)` on a background thread.
// Returns true if completed without error or cancellation.
bool runOperationWithProgress(
    HWND parent,
    const wchar_t* title,
    UiLanguage lang,
    const std::function<void(ProgressController&, const ProgressCallbackFn&)>& workFn,
    std::wstring* outError = nullptr
);

// Folder picker helper (IFileOpenDialog FOS_PICKFOLDERS)
std::optional<std::filesystem::path> browseForFolder(HWND owner, const std::wstring& title);

} // namespace hzip::ui
