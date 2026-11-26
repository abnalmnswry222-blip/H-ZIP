#pragma once

#include "../core/AppSettings.hpp"
#include "../core/ArchiveEngine.hpp"
#include "../cli/CliRunner.hpp"
#include "../shell/OleDragDrop.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <filesystem>
#include <string>
#include <vector>

namespace hzip::ui {

class MainWindow {
public:
    MainWindow(ArchiveEngine& engine, AppSettings settings);
    ~MainWindow();

    bool create(HINSTANCE hInst, int nCmdShow);
    void handleLaunchAction(const cli::LaunchParseResult& launch);
    int runMessageLoop();

private:
    enum ControlId {
        ID_BTN_OPEN = 1001,
        ID_BTN_ADD,
        ID_BTN_EXTRACT,
        ID_BTN_TEST,
        ID_BTN_DELETE,
        ID_BTN_INFO,
        ID_BTN_SETTINGS,
        ID_BTN_LANG,
        ID_BTN_UP,
        ID_EDIT_PATH,
        ID_EDIT_SEARCH,
        ID_LIST_FILES
    };

    enum class SortColumn { Name = 0, Size, Packed, Ratio, Method, Modified };

    ArchiveEngine& m_engine;
    AppSettings m_settings;

    HWND m_hwnd = nullptr;
    HWND m_btnOpen = nullptr;
    HWND m_btnAdd = nullptr;
    HWND m_btnExtract = nullptr;
    HWND m_btnTest = nullptr;
    HWND m_btnDelete = nullptr;
    HWND m_btnInfo = nullptr;
    HWND m_btnSettings = nullptr;
    HWND m_btnLang = nullptr;
    HWND m_btnUp = nullptr;
    HWND m_lblPath = nullptr;
    HWND m_editPath = nullptr;
    HWND m_lblSearch = nullptr;
    HWND m_editSearch = nullptr;
    HWND m_list = nullptr;
    HWND m_emptyHint = nullptr;

    shell::ArchiveDropTarget* m_dropTarget = nullptr;

    bool m_hasOpenArchive = false;
    std::filesystem::path m_currentArchive;
    std::wstring m_currentPassword;
    std::wstring m_innerDir; // e.g. "" or "src/core"
    ArchiveListingResult m_listing;

    struct VisibleRow {
        bool isFolderEntry = false;
        std::wstring displayName;
        std::wstring fullArchivePath; // for files or folder prefix
        std::uint64_t size = 0;
        std::uint64_t packedSize = 0;
        std::wstring method;
        std::int64_t mtime = 0;
        std::uint32_t itemIndex = 0;
        std::vector<std::uint32_t> childIndices;
    };
    std::vector<VisibleRow> m_visibleRows;
    SortColumn m_sortCol = SortColumn::Name;
    bool m_sortAsc = true;

    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void createControls();
    void layoutControls();
    void refreshLanguageTexts();
    void updateTitleAndStatus();

    void openArchiveFile(const std::filesystem::path& path, const std::wstring& pwd = L"");
    void rebuildVisibleRows();
    void populateListView();

    void actionOpen();
    void actionAdd(const std::vector<std::filesystem::path>& preselected = {});
    void actionExtract();
    void actionTest();
    void actionDelete();
    void actionInfo();
    void actionSettings();
    void actionToggleLanguage();
    void actionGoUp();
    void actionActivateSelected();
    void actionBeginOutDrag();

    void onFilesDropped(const std::vector<std::filesystem::path>& paths);
    std::vector<std::uint32_t> gatherSelectedIndices() const;
    std::vector<std::wstring> gatherSelectedPaths() const;
};

} // namespace hzip::ui
