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
        // Toolbar buttons
        ID_BTN_ADD = 1001,
        ID_BTN_EXTRACT,
        ID_BTN_TEST,
        ID_BTN_VIEW,
        ID_BTN_DELETE,
        ID_BTN_INFO,
        ID_BTN_SETTINGS,

        // Navigation & List
        ID_BTN_UP,
        ID_EDIT_PATH,
        ID_EDIT_SEARCH,
        ID_LIST_FILES,

        // Menu Bar commands
        ID_MENU_OPEN_ARCHIVE = 2001,
        ID_MENU_BROWSE_FOLDER,
        ID_MENU_CLOSE_ARCHIVE,
        ID_MENU_EXIT,
        ID_MENU_QUICK_7Z,
        ID_MENU_QUICK_ZIP,
        ID_MENU_FAV_DESKTOP,
        ID_MENU_FAV_DOCUMENTS,
        ID_MENU_FAV_DOWNLOADS,
        ID_MENU_FAV_HOME,
        ID_MENU_TOGGLE_LANG,
        ID_MENU_TOGGLE_CTX,
        ID_MENU_ABOUT
    };

    enum class SortColumn { Name = 0, Size, Packed, Type, Modified, Ratio };

    ArchiveEngine& m_engine;
    AppSettings m_settings;

    HWND m_hwnd = nullptr;
    HMENU m_menuBar = nullptr;

    HWND m_btnAdd = nullptr;
    HWND m_btnExtract = nullptr;
    HWND m_btnTest = nullptr;
    HWND m_btnView = nullptr;
    HWND m_btnDelete = nullptr;
    HWND m_btnInfo = nullptr;
    HWND m_btnSettings = nullptr;

    HWND m_btnUp = nullptr;
    HWND m_lblPath = nullptr;
    HWND m_editPath = nullptr;
    HWND m_lblSearch = nullptr;
    HWND m_editSearch = nullptr;
    HWND m_list = nullptr;

    shell::ArchiveDropTarget* m_dropTarget = nullptr;

    bool m_hasOpenArchive = false;
    std::filesystem::path m_currentLocalDir;
    std::filesystem::path m_currentArchive;
    std::wstring m_currentPassword;
    std::wstring m_innerDir;
    ArchiveListingResult m_listing;

    struct VisibleRow {
        bool isFolderEntry = false;
        bool isArchiveFile = false;
        std::wstring displayName;
        std::wstring fullPath; // Archive-internal path or local filesystem path
        std::wstring typeLabel;
        std::uint64_t size = 0;
        std::uint64_t packedSize = 0;
        std::int64_t mtime = 0;
        std::uint32_t itemIndex = 0;
        std::vector<std::uint32_t> childIndices;
    };
    std::vector<VisibleRow> m_visibleRows;
    SortColumn m_sortCol = SortColumn::Name;
    bool m_sortAsc = true;

    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void rebuildMenuBar();
    void createControls();
    void layoutControls();
    void refreshLanguageTexts();
    void updateTitleAndStatus();

    void openLocalFolder(const std::filesystem::path& dir);
    void openArchiveFile(const std::filesystem::path& path, const std::wstring& pwd = L"");
    void closeArchive();
    void rebuildVisibleRows();
    void populateListView();

    void actionOpenArchiveDialog();
    void actionBrowseFolderDialog();
    void actionAdd(const std::vector<std::filesystem::path>& preselected = {});
    void actionExtract();
    void actionTest();
    void actionViewSelected();
    void actionDelete();
    void actionInfo();
    void actionSettings();
    void actionToggleLanguage();
    void actionGoUp();
    void actionActivateSelected();
    void actionBeginOutDrag();
    void actionQuickCompress(ArchiveFormat fmt);
    void actionNavigateFavorite(int favId);

    void onFilesDropped(const std::vector<std::filesystem::path>& paths);
    std::vector<std::uint32_t> gatherSelectedIndices() const;
    std::vector<std::wstring> gatherSelectedPaths() const;
    std::vector<std::filesystem::path> gatherSelectedLocalPaths() const;
};

} // namespace hzip::ui
