#include "MainWindow.hpp"
#include "DarkTheme.hpp"
#include "Dialogs.hpp"
#include "../i18n/Strings.hpp"
#include "../shell/ShellIntegration.hpp"

#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>

#include <algorithm>
#include <cstdio>
#include <cwctype>
#include <set>
#include <unordered_map>

namespace fs = std::filesystem;

namespace hzip::ui {

namespace {

std::wstring toLower(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) {
        return static_cast<wchar_t>(std::towlower(c));
    });
    return s;
}

std::wstring normalizeArcPath(std::wstring p) {
    std::replace(p.begin(), p.end(), L'\\', L'/');
    while (!p.empty() && p.front() == L'/') p.erase(p.begin());
    while (!p.empty() && p.back() == L'/') p.pop_back();
    return p;
}

bool isKnownArchiveExt(const fs::path& p) {
    const std::wstring ext = toLower(p.extension().wstring());
    for (const auto& k : ArchiveEngine::supportedArchiveExtensions()) {
        if (ext == k) return true;
    }
    return false;
}

fs::path getKnownDir(REFKNOWNFOLDERID id) {
    PWSTR p = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p)) && p) {
        fs::path out(p);
        CoTaskMemFree(p);
        return out;
    }
    return fs::current_path();
}

std::wstring describeItemType(const std::wstring& nameOrExt, bool isDir, const i18n::Strings& s) {
    if (isDir) return s.typeFolder;
    const auto dot = nameOrExt.rfind(L'.');
    if (dot == std::wstring::npos || dot + 1 >= nameOrExt.size()) {
        return s.typeFile;
    }
    std::wstring ext = nameOrExt.substr(dot + 1);
    for (auto& c : ext) c = static_cast<wchar_t>(std::towupper(c));
    if (isKnownArchiveExt(fs::path(L"x." + toLower(ext)))) {
        return ext + L" " + s.typeArchive;
    }
    return ext + L" " + s.typeFile;
}

std::int64_t fileTimeToTicks(const fs::file_time_type& ft) {
    // Convert std::filesystem::file_time_type to Win32 FILETIME ticks cleanly
    const auto sysNow = std::chrono::system_clock::now();
    const auto fileNow = fs::file_time_type::clock::now();
    const auto diff = ft - fileNow;
    const auto sysTp = std::chrono::time_point_cast<std::chrono::system_clock::duration>(sysNow + diff);
    const auto unixNs = std::chrono::duration_cast<std::chrono::nanoseconds>(sysTp.time_since_epoch()).count();
    constexpr std::int64_t kWinEpochDiff100ns = 116444736000000000LL;
    return kWinEpochDiff100ns + unixNs / 100;
}

} // namespace

MainWindow::MainWindow(ArchiveEngine& engine, AppSettings settings)
    : m_engine(engine), m_settings(settings) {
    m_currentLocalDir = getKnownDir(FOLDERID_Desktop);
}

MainWindow::~MainWindow() {
    if (m_dropTarget) {
        RevokeDragDrop(m_hwnd);
        m_dropTarget->Release();
        m_dropTarget = nullptr;
    }
    if (m_menuBar) {
        DestroyMenu(m_menuBar);
        m_menuBar = nullptr;
    }
}

bool MainWindow::create(HINSTANCE hInst, int nCmdShow) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(101));
    wc.hIconSm = LoadIconW(hInst, MAKEINTRESOURCEW(101));
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = theme().bgBrush;
    wc.lpszClassName = L"HZIP_MainWindow";
    RegisterClassExW(&wc);

    const auto& s = i18n::getStrings(m_settings.language);
    const DWORD exStyle = m_settings.language == UiLanguage::Arabic ? WS_EX_LAYOUTRTL : 0;

    m_hwnd = CreateWindowExW(
        exStyle,
        L"HZIP_MainWindow",
        s.appTitle,
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
        CW_USEDEFAULT, CW_USEDEFAULT, 1120, 700,
        nullptr, nullptr, hInst, this
    );
    if (!m_hwnd) return false;

    enableDarkTitleBar(m_hwnd);
    ShowWindow(m_hwnd, nCmdShow);
    UpdateWindow(m_hwnd);
    return true;
}

int MainWindow::runMessageLoop() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN && GetFocus() == m_editPath) {
            int len = GetWindowTextLengthW(m_editPath);
            if (len > 0) {
                std::wstring txt(static_cast<size_t>(len) + 1, L'\0');
                GetWindowTextW(m_editPath, txt.data(), len + 1);
                txt.resize(static_cast<size_t>(len));
                fs::path p(txt);
                std::error_code ec;
                if (fs::is_directory(p, ec)) {
                    openLocalFolder(p);
                } else if (fs::is_regular_file(p, ec) && isKnownArchiveExt(p)) {
                    openArchiveFile(p);
                }
            }
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK MainWindow::wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_CREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<MainWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->m_hwnd = hwnd;
        self->createControls();
        return 0;
    }
    if (self) {
        return self->handleMessage(msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void MainWindow::rebuildMenuBar() {
    if (m_menuBar) {
        SetMenu(m_hwnd, nullptr);
        DestroyMenu(m_menuBar);
        m_menuBar = nullptr;
    }
    const auto& s = i18n::getStrings(m_settings.language);
    m_menuBar = CreateMenu();

    HMENU mFile = CreatePopupMenu();
    AppendMenuW(mFile, MF_STRING, ID_MENU_OPEN_ARCHIVE, s.menuFileOpen);
    AppendMenuW(mFile, MF_STRING, ID_MENU_BROWSE_FOLDER, s.menuFileBrowseFolder);
    AppendMenuW(mFile, MF_STRING, ID_MENU_CLOSE_ARCHIVE, s.menuFileCloseArchive);
    AppendMenuW(mFile, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(mFile, MF_STRING, ID_MENU_EXIT, s.menuFileExit);
    AppendMenuW(m_menuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(mFile), s.menuFile);

    HMENU mCommands = CreatePopupMenu();
    AppendMenuW(mCommands, MF_STRING, ID_BTN_ADD, s.btnAdd);
    AppendMenuW(mCommands, MF_STRING, ID_BTN_EXTRACT, s.btnExtractTo);
    AppendMenuW(mCommands, MF_STRING, ID_BTN_TEST, s.btnTest);
    AppendMenuW(mCommands, MF_STRING, ID_BTN_VIEW, s.btnView);
    AppendMenuW(mCommands, MF_STRING, ID_BTN_DELETE, s.btnDelete);
    AppendMenuW(mCommands, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(mCommands, MF_STRING, ID_BTN_INFO, s.btnInfo);
    AppendMenuW(m_menuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(mCommands), s.menuCommands);

    HMENU mTools = CreatePopupMenu();
    AppendMenuW(mTools, MF_STRING, ID_BTN_TEST, s.btnTest);
    AppendMenuW(mTools, MF_STRING, ID_MENU_QUICK_7Z, s.menuToolsQuick7z);
    AppendMenuW(mTools, MF_STRING, ID_MENU_QUICK_ZIP, s.menuToolsQuickZip);
    AppendMenuW(m_menuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(mTools), s.menuTools);

    HMENU mFav = CreatePopupMenu();
    AppendMenuW(mFav, MF_STRING, ID_MENU_FAV_DESKTOP, s.favDesktop);
    AppendMenuW(mFav, MF_STRING, ID_MENU_FAV_DOCUMENTS, s.favDocuments);
    AppendMenuW(mFav, MF_STRING, ID_MENU_FAV_DOWNLOADS, s.favDownloads);
    AppendMenuW(mFav, MF_STRING, ID_MENU_FAV_HOME, s.favHome);
    AppendMenuW(m_menuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(mFav), s.menuFavorites);

    HMENU mOpt = CreatePopupMenu();
    AppendMenuW(mOpt, MF_STRING, ID_BTN_SETTINGS, s.btnSettings);
    AppendMenuW(mOpt, MF_STRING, ID_MENU_TOGGLE_LANG,
        m_settings.language == UiLanguage::Arabic ? L"English (LTR)" : L"العربية (RTL)");
    AppendMenuW(mOpt, MF_STRING, ID_MENU_TOGGLE_CTX, s.menuOptionsToggleCtx);
    AppendMenuW(m_menuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(mOpt), s.menuOptions);

    HMENU mHelp = CreatePopupMenu();
    AppendMenuW(mHelp, MF_STRING, ID_MENU_ABOUT, s.menuHelpAbout);
    AppendMenuW(m_menuBar, MF_POPUP, reinterpret_cast<UINT_PTR>(mHelp), s.menuHelp);

    SetMenu(m_hwnd, m_menuBar);
    DrawMenuBar(m_hwnd);
}

void MainWindow::createControls() {
    HINSTANCE hInst = GetModuleHandleW(nullptr);
    const auto& s = i18n::getStrings(m_settings.language);

    rebuildMenuBar();

    auto mkToolBtn = [&](const wchar_t* txt, int id) {
        HWND b = CreateWindowExW(0, L"BUTTON", txt,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 82, 56, m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
        SendMessageW(b, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontSmall), TRUE);
        return b;
    };

    m_btnAdd      = mkToolBtn(s.btnAdd, ID_BTN_ADD);
    m_btnExtract  = mkToolBtn(s.btnExtractTo, ID_BTN_EXTRACT);
    m_btnTest     = mkToolBtn(s.btnTest, ID_BTN_TEST);
    m_btnView     = mkToolBtn(s.btnView, ID_BTN_VIEW);
    m_btnDelete   = mkToolBtn(s.btnDelete, ID_BTN_DELETE);
    m_btnInfo     = mkToolBtn(s.btnInfo, ID_BTN_INFO);
    m_btnSettings = mkToolBtn(s.btnSettings, ID_BTN_SETTINGS);

    m_btnUp = CreateWindowExW(0, L"BUTTON", s.btnUp,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        0, 0, 68, 28, m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_BTN_UP)), hInst, nullptr);
    SendMessageW(m_btnUp, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontRegular), TRUE);

    m_lblPath = CreateWindowExW(0, L"STATIC", s.lblPath, WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
        0, 0, 56, 26, m_hwnd, nullptr, hInst, nullptr);
    SendMessageW(m_lblPath, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontBold), TRUE);

    m_editPath = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
        0, 0, 320, 26, m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EDIT_PATH)), hInst, nullptr);
    SendMessageW(m_editPath, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontRegular), TRUE);

    m_lblSearch = CreateWindowExW(0, L"STATIC", s.lblSearch, WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
        0, 0, 52, 26, m_hwnd, nullptr, hInst, nullptr);
    SendMessageW(m_lblSearch, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontRegular), TRUE);

    m_editSearch = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
        0, 0, 180, 26, m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EDIT_SEARCH)), hInst, nullptr);
    SendMessageW(m_editSearch, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontRegular), TRUE);

    m_list = CreateWindowExW(0, WC_LISTVIEWW, L"",
        WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SHOWSELALWAYS | LVS_SHAREIMAGELISTS,
        0, 0, 600, 400, m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_LIST_FILES)), hInst, nullptr);
    ListView_SetExtendedListViewStyle(m_list, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    ListView_SetBkColor(m_list, colors::kPanelAlt);
    ListView_SetTextBkColor(m_list, colors::kPanelAlt);
    ListView_SetTextColor(m_list, colors::kTextPrimary);
    applyDarkScrollbars(m_list);
    SendMessageW(m_list, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontRegular), TRUE);

    if (HWND hdr = ListView_GetHeader(m_list)) {
        applyDarkScrollbars(hdr);
    }

    // Columns: Name, Size, Packed Size, Type, Modified, Ratio
    const wchar_t* cols[] = {s.colName, s.colSize, s.colPacked, s.colType, s.colModified, s.colRatio};
    const int widths[] = {310, 105, 115, 145, 150, 95};
    for (int i = 0; i < 6; ++i) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
        col.fmt = (i == 1 || i == 2 || i == 5) ? LVCFMT_RIGHT : LVCFMT_LEFT;
        col.cx = widths[i];
        col.pszText = const_cast<wchar_t*>(cols[i]);
        ListView_InsertColumn(m_list, i, &col);
    }

    m_dropTarget = new shell::ArchiveDropTarget(m_hwnd, [this](const std::vector<fs::path>& paths) {
        onFilesDropped(paths);
    });
    RegisterDragDrop(m_hwnd, m_dropTarget);

    layoutControls();
    openLocalFolder(m_currentLocalDir);
}

void MainWindow::layoutControls() {
    RECT rc{};
    GetClientRect(m_hwnd, &rc);
    const int W = rc.right - rc.left;
    const int H = rc.bottom - rc.top;

    // WinRAR-style Toolbar strip: 74px height (reserved 184px leading space for H-ZIP icon & brand)
    const int topY = 10;
    const int btnW = 86;
    const int btnH = 56;
    int x = 186;
    for (HWND b : {m_btnAdd, m_btnExtract, m_btnTest, m_btnView, m_btnDelete, m_btnInfo, m_btnSettings}) {
        MoveWindow(b, x, topY, btnW, btnH, TRUE);
        x += btnW + 8;
    }

    // Navigation & Path bar
    const int navY = 82;
    MoveWindow(m_btnUp, 16, navY, 68, 28, TRUE);
    MoveWindow(m_lblPath, 92, navY, 52, 28, TRUE);
    const int searchW = 190;
    const int lblSearchW = 48;
    const int pathW = std::max(150, W - 16 - 144 - searchW - lblSearchW - 28);
    MoveWindow(m_editPath, 148, navY + 1, pathW, 26, TRUE);
    MoveWindow(m_lblSearch, 148 + pathW + 10, navY, lblSearchW, 28, TRUE);
    MoveWindow(m_editSearch, 148 + pathW + 10 + lblSearchW + 4, navY + 1, searchW, 26, TRUE);

    // File Table
    const int listTop = 120;
    const int listH = std::max(120, H - listTop - 36);
    MoveWindow(m_list, 16, listTop, std::max(220, W - 32), listH, TRUE);
}

void MainWindow::refreshLanguageTexts() {
    const auto& s = i18n::getStrings(m_settings.language);
    applyRtlLayout(m_hwnd, m_settings.language == UiLanguage::Arabic);
    rebuildMenuBar();

    SetWindowTextW(m_btnAdd, s.btnAdd);
    SetWindowTextW(m_btnExtract, s.btnExtractTo);
    SetWindowTextW(m_btnTest, s.btnTest);
    SetWindowTextW(m_btnView, s.btnView);
    SetWindowTextW(m_btnDelete, s.btnDelete);
    SetWindowTextW(m_btnInfo, s.btnInfo);
    SetWindowTextW(m_btnSettings, s.btnSettings);
    SetWindowTextW(m_btnUp, s.btnUp);
    SetWindowTextW(m_lblPath, s.lblPath);
    SetWindowTextW(m_lblSearch, s.lblSearch);

    const wchar_t* cols[] = {s.colName, s.colSize, s.colPacked, s.colType, s.colModified, s.colRatio};
    for (int i = 0; i < 6; ++i) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT;
        col.pszText = const_cast<wchar_t*>(cols[i]);
        ListView_SetColumn(m_list, i, &col);
    }

    rebuildVisibleRows();
    updateTitleAndStatus();
    InvalidateRect(m_hwnd, nullptr, TRUE);
}

void MainWindow::updateTitleAndStatus() {
    const auto& s = i18n::getStrings(m_settings.language);
    if (m_hasOpenArchive) {
        const std::wstring title = m_currentArchive.filename().wstring() + L" — " + s.appTitle;
        SetWindowTextW(m_hwnd, title.c_str());
        std::wstring nav = m_currentArchive.wstring();
        if (!m_innerDir.empty()) {
            nav += L"\\" + m_innerDir;
        }
        SetWindowTextW(m_editPath, nav.c_str());
    } else {
        SetWindowTextW(m_hwnd, s.appTitle);
        SetWindowTextW(m_editPath, m_currentLocalDir.wstring().c_str());
    }
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

LRESULT MainWindow::handleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_SIZE:
            layoutControls();
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(m_hwnd, &ps);
            RECT rc{};
            GetClientRect(m_hwnd, &rc);

            RECT hdrRc{0, 0, rc.right, 74};
            FillRect(hdc, &hdrRc, theme().panelBrush);

            RECT botRc{0, rc.bottom - 30, rc.right, rc.bottom};
            FillRect(hdc, &botRc, theme().panelBrush);

            HPEN pen = CreatePen(PS_SOLID, 1, colors::kBorder);
            HGDIOBJ oldPen = SelectObject(hdc, pen);
            MoveToEx(hdc, 0, 74, nullptr);
            LineTo(hdc, rc.right, 74);
            MoveToEx(hdc, 0, rc.bottom - 30, nullptr);
            LineTo(hdc, rc.right, rc.bottom - 30);
            SelectObject(hdc, oldPen);
            DeleteObject(pen);

            // Free-floating 3D H-ZIP icon + Brand title
            HICON hIcon = static_cast<HICON>(LoadImageW(
                GetModuleHandleW(nullptr), MAKEINTRESOURCEW(101), IMAGE_ICON, 40, 40, LR_DEFAULTCOLOR));
            if (hIcon) {
                DrawIconEx(hdc, 14, 17, hIcon, 40, 40, 0, nullptr, DI_NORMAL);
                DestroyIcon(hIcon);
            }

            SetBkMode(hdc, TRANSPARENT);
            HGDIOBJ oldFont = SelectObject(hdc, theme().fontTitle);
            SetTextColor(hdc, colors::kTextPrimary);
            RECT brandTitleRc{62, 15, 180, 40};
            DrawTextW(hdc, L"H-ZIP", -1, &brandTitleRc, DT_LEFT | DT_SINGLELINE);

            SelectObject(hdc, theme().fontSmall);
            SetTextColor(hdc, colors::kGold);
            const auto& s = i18n::getStrings(m_settings.language);
            RECT subRc{62, 41, 180, 59};
            DrawTextW(hdc, s.brandSubtitle, -1, &subRc, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

            // Status bar
            SetTextColor(hdc, colors::kTextMuted);
            RECT statusRc{16, rc.bottom - 26, rc.right - 16, rc.bottom - 4};
            wchar_t buf[512]{};
            if (m_hasOpenArchive) {
                const double saved = m_listing.metadata.totalSize > 0
                    ? (1.0 - static_cast<double>(m_listing.metadata.packedSize) /
                             static_cast<double>(m_listing.metadata.totalSize)) * 100.0
                    : 0.0;
                swprintf_s(buf, s.statusItemsSummary,
                    m_visibleRows.size(),
                    formatByteSize(m_listing.metadata.totalSize).c_str(),
                    formatByteSize(m_listing.metadata.packedSize).c_str(),
                    std::max(0.0, saved));
            } else {
                std::uint64_t totalLocal = 0;
                for (const auto& r : m_visibleRows) {
                    if (!r.isFolderEntry) totalLocal += r.size;
                }
                swprintf_s(buf, s.statusFolderSummary,
                    m_visibleRows.size(),
                    formatByteSize(totalLocal).c_str());
            }
            DrawTextW(hdc, buf, -1, &statusRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

            SelectObject(hdc, oldFont);
            EndPaint(m_hwnd, &ps);
            return 0;
        }

        case WM_CTLCOLORSTATIC: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetTextColor(hdc, colors::kTextPrimary);
            SetBkColor(hdc, colors::kBg);
            return reinterpret_cast<LRESULT>(theme().bgBrush);
        }

        case WM_CTLCOLOREDIT: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetTextColor(hdc, colors::kTextPrimary);
            SetBkColor(hdc, colors::kPanelAlt);
            return reinterpret_cast<LRESULT>(theme().inputBrush);
        }

        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            switch (dis->CtlID) {
                case ID_BTN_ADD:      drawToolbarButton(dis, ToolbarIconKind::Add); return TRUE;
                case ID_BTN_EXTRACT:  drawToolbarButton(dis, ToolbarIconKind::Extract); return TRUE;
                case ID_BTN_TEST:     drawToolbarButton(dis, ToolbarIconKind::Test); return TRUE;
                case ID_BTN_VIEW:     drawToolbarButton(dis, ToolbarIconKind::View); return TRUE;
                case ID_BTN_DELETE:   drawToolbarButton(dis, ToolbarIconKind::Delete); return TRUE;
                case ID_BTN_INFO:     drawToolbarButton(dis, ToolbarIconKind::Info); return TRUE;
                case ID_BTN_SETTINGS: drawToolbarButton(dis, ToolbarIconKind::Settings); return TRUE;
                default:              drawOwnerButton(dis, false, false); return TRUE;
            }
        }

        case WM_NOTIFY: {
            auto* hdr = reinterpret_cast<const NMHDR*>(lParam);
            if (hdr->idFrom == ID_LIST_FILES) {
                if (hdr->code == NM_CUSTOMDRAW) {
                    auto* cd = reinterpret_cast<NMLVCUSTOMDRAW*>(lParam);
                    if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) {
                        return CDRF_NOTIFYITEMDRAW;
                    }
                    if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
                        const size_t row = static_cast<size_t>(cd->nmcd.dwItemSpec);
                        const bool isSel = (ListView_GetItemState(m_list, static_cast<int>(row), LVIS_SELECTED) & LVIS_SELECTED) != 0;
                        cd->clrTextBk = isSel ? colors::kSelection : ((row % 2 == 0) ? colors::kPanelAlt : RGB(25, 26, 35));
                        if (row < m_visibleRows.size()) {
                            if (m_visibleRows[row].isFolderEntry) {
                                cd->clrText = colors::kAccentHover;
                            } else if (m_visibleRows[row].isArchiveFile) {
                                cd->clrText = colors::kGold;
                            } else {
                                cd->clrText = colors::kTextPrimary;
                            }
                        }
                        return CDRF_NEWFONT;
                    }
                } else if (hdr->code == NM_DBLCLK) {
                    actionActivateSelected();
                } else if (hdr->code == LVN_BEGINDRAG) {
                    actionBeginOutDrag();
                } else if (hdr->code == LVN_COLUMNCLICK) {
                    auto* lv = reinterpret_cast<const NMLISTVIEW*>(lParam);
                    auto clicked = static_cast<SortColumn>(lv->iSubItem);
                    if (m_sortCol == clicked) {
                        m_sortAsc = !m_sortAsc;
                    } else {
                        m_sortCol = clicked;
                        m_sortAsc = true;
                    }
                    rebuildVisibleRows();
                }
            }
            return 0;
        }

        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            const int code = HIWORD(wParam);
            if (id == ID_EDIT_SEARCH && code == EN_CHANGE) {
                rebuildVisibleRows();
                return 0;
            }
            switch (id) {
                case ID_BTN_ADD:            actionAdd(); break;
                case ID_BTN_EXTRACT:        actionExtract(); break;
                case ID_BTN_TEST:           actionTest(); break;
                case ID_BTN_VIEW:           actionViewSelected(); break;
                case ID_BTN_DELETE:         actionDelete(); break;
                case ID_BTN_INFO:           actionInfo(); break;
                case ID_BTN_SETTINGS:       actionSettings(); break;
                case ID_BTN_UP:             actionGoUp(); break;

                case ID_MENU_OPEN_ARCHIVE:  actionOpenArchiveDialog(); break;
                case ID_MENU_BROWSE_FOLDER: actionBrowseFolderDialog(); break;
                case ID_MENU_CLOSE_ARCHIVE: closeArchive(); break;
                case ID_MENU_EXIT:          DestroyWindow(m_hwnd); break;
                case ID_MENU_QUICK_7Z:      actionQuickCompress(ArchiveFormat::SevenZip); break;
                case ID_MENU_QUICK_ZIP:     actionQuickCompress(ArchiveFormat::Zip); break;
                case ID_MENU_FAV_DESKTOP:
                case ID_MENU_FAV_DOCUMENTS:
                case ID_MENU_FAV_DOWNLOADS:
                case ID_MENU_FAV_HOME:      actionNavigateFavorite(id); break;
                case ID_MENU_TOGGLE_LANG:   actionToggleLanguage(); break;
                case ID_MENU_TOGGLE_CTX: {
                    m_settings.contextMenuEnabled = !m_settings.contextMenuEnabled;
                    m_settings.save();
                    if (m_settings.contextMenuEnabled) {
                        shell::ShellIntegration::installContextMenu(m_settings.language);
                    } else {
                        shell::ShellIntegration::uninstallContextMenu();
                    }
                    break;
                }
                case ID_MENU_ABOUT: {
                    const auto& s = i18n::getStrings(m_settings.language);
                    MessageBoxW(m_hwnd, s.aboutText, s.menuHelpAbout, MB_ICONINFORMATION);
                    break;
                }
            }
            return 0;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(m_hwnd, msg, wParam, lParam);
}

void MainWindow::openLocalFolder(const fs::path& dir) {
    std::error_code ec;
    if (fs::exists(dir, ec) && fs::is_directory(dir, ec)) {
        m_currentLocalDir = dir;
    }
    m_hasOpenArchive = false;
    m_currentArchive.clear();
    m_currentPassword.clear();
    m_innerDir.clear();
    rebuildVisibleRows();
    updateTitleAndStatus();
}

void MainWindow::closeArchive() {
    if (!m_hasOpenArchive) return;
    if (m_currentArchive.has_parent_path()) {
        m_currentLocalDir = m_currentArchive.parent_path();
    }
    openLocalFolder(m_currentLocalDir);
}

void MainWindow::openArchiveFile(const fs::path& path, const std::wstring& pwd) {
    const auto& s = i18n::getStrings(m_settings.language);
    if (!m_engine.isReady()) {
        MessageBoxW(m_hwnd, s.msgDllMissing, s.msgErrorTitle, MB_ICONERROR);
        return;
    }
    try {
        m_listing = m_engine.listArchive(path, pwd);
        m_currentArchive = path;
        if (path.has_parent_path()) {
            m_currentLocalDir = path.parent_path();
        }
        m_currentPassword = pwd;
        m_innerDir.clear();
        m_hasOpenArchive = true;
        rebuildVisibleRows();
        updateTitleAndStatus();
    } catch (const std::exception& ex) {
        if (pwd.empty()) {
            if (auto entered = showPasswordDialog(m_hwnd, m_settings.language)) {
                openArchiveFile(path, *entered);
                return;
            }
        }
        std::wstring msg;
        int n = MultiByteToWideChar(CP_UTF8, 0, ex.what(), -1, nullptr, 0);
        if (n > 0) {
            msg.resize(static_cast<size_t>(n) - 1);
            MultiByteToWideChar(CP_UTF8, 0, ex.what(), -1, msg.data(), n);
        }
        MessageBoxW(m_hwnd, msg.c_str(), s.msgErrorTitle, MB_ICONERROR);
    }
}

void MainWindow::rebuildVisibleRows() {
    m_visibleRows.clear();
    const auto& s = i18n::getStrings(m_settings.language);

    int len = GetWindowTextLengthW(m_editSearch);
    std::wstring filter;
    if (len > 0) {
        filter.resize(static_cast<size_t>(len) + 1);
        GetWindowTextW(m_editSearch, filter.data(), len + 1);
        filter.resize(static_cast<size_t>(len));
        filter = toLower(filter);
    }

    if (!m_hasOpenArchive) {
        // Browse local filesystem directory (WinRAR style)
        std::error_code ec;
        for (const auto& entry : fs::directory_iterator(m_currentLocalDir, fs::directory_options::skip_permission_denied, ec)) {
            const std::wstring name = entry.path().filename().wstring();
            if (!filter.empty() && toLower(name).find(filter) == std::wstring::npos) {
                continue;
            }
            std::error_code itemEc;
            const bool isDir = entry.is_directory(itemEc);
            VisibleRow r;
            r.isFolderEntry = isDir;
            r.isArchiveFile = (!isDir && isKnownArchiveExt(entry.path()));
            r.displayName = name;
            r.fullPath = entry.path().wstring();
            r.typeLabel = describeItemType(name, isDir, s);
            if (!isDir) {
                r.size = entry.file_size(itemEc);
                r.packedSize = r.size;
            }
            const auto lwt = entry.last_write_time(itemEc);
            if (!itemEc) {
                r.mtime = fileTimeToTicks(lwt);
            }
            m_visibleRows.push_back(std::move(r));
        }
    } else {
        std::unordered_map<std::wstring, VisibleRow> folders;
        std::vector<VisibleRow> files;
        const std::wstring prefix = m_innerDir.empty() ? L"" : (m_innerDir + L"/");

        for (const auto& item : m_listing.items) {
            std::wstring p = normalizeArcPath(item.path);
            if (p.empty()) continue;

            if (!filter.empty()) {
                if (toLower(p).find(filter) == std::wstring::npos) continue;
                VisibleRow r;
                r.isFolderEntry = item.isDir;
                r.displayName = p;
                r.fullPath = p;
                r.typeLabel = describeItemType(p, item.isDir, s);
                r.size = item.size;
                r.packedSize = item.packedSize;
                r.mtime = item.mtimeFileTime;
                r.itemIndex = item.index;
                if (!item.isDir) r.childIndices.push_back(item.index);
                files.push_back(std::move(r));
                continue;
            }

            if (!prefix.empty()) {
                if (p.rfind(prefix, 0) != 0) continue;
                p = p.substr(prefix.size());
                if (p.empty()) continue;
            }

            const auto slash = p.find(L'/');
            if (slash != std::wstring::npos || item.isDir) {
                const std::wstring folderName = (slash != std::wstring::npos) ? p.substr(0, slash) : p;
                auto& fRow = folders[folderName];
                if (fRow.displayName.empty()) {
                    fRow.isFolderEntry = true;
                    fRow.displayName = folderName;
                    fRow.fullPath = prefix + folderName;
                    fRow.typeLabel = s.typeFolder;
                    fRow.itemIndex = item.index;
                    fRow.mtime = item.mtimeFileTime;
                }
                if (!item.isDir) {
                    fRow.size += item.size;
                    fRow.packedSize += item.packedSize;
                    fRow.childIndices.push_back(item.index);
                }
            } else {
                VisibleRow r;
                r.isFolderEntry = false;
                r.displayName = p;
                r.fullPath = prefix + p;
                r.typeLabel = describeItemType(p, false, s);
                r.size = item.size;
                r.packedSize = item.packedSize;
                r.mtime = item.mtimeFileTime;
                r.itemIndex = item.index;
                r.childIndices.push_back(item.index);
                files.push_back(std::move(r));
            }
        }

        for (auto& kv : folders) {
            m_visibleRows.push_back(std::move(kv.second));
        }
        for (auto& f : files) {
            m_visibleRows.push_back(std::move(f));
        }
    }

    std::sort(m_visibleRows.begin(), m_visibleRows.end(), [this](const VisibleRow& a, const VisibleRow& b) {
        if (a.isFolderEntry != b.isFolderEntry) return a.isFolderEntry > b.isFolderEntry;
        int cmp = 0;
        switch (m_sortCol) {
            case SortColumn::Name:     cmp = _wcsicmp(a.displayName.c_str(), b.displayName.c_str()); break;
            case SortColumn::Size:     cmp = (a.size < b.size) ? -1 : (a.size > b.size ? 1 : 0); break;
            case SortColumn::Packed:   cmp = (a.packedSize < b.packedSize) ? -1 : (a.packedSize > b.packedSize ? 1 : 0); break;
            case SortColumn::Type:     cmp = _wcsicmp(a.typeLabel.c_str(), b.typeLabel.c_str()); break;
            case SortColumn::Modified: cmp = (a.mtime < b.mtime) ? -1 : (a.mtime > b.mtime ? 1 : 0); break;
            case SortColumn::Ratio: {
                double ra = a.size > 0 ? static_cast<double>(a.packedSize) / a.size : 1.0;
                double rb = b.size > 0 ? static_cast<double>(b.packedSize) / b.size : 1.0;
                cmp = (ra < rb) ? -1 : (ra > rb ? 1 : 0);
                break;
            }
        }
        return m_sortAsc ? (cmp < 0) : (cmp > 0);
    });

    populateListView();
    updateTitleAndStatus();
}

void MainWindow::populateListView() {
    SendMessageW(m_list, WM_SETREDRAW, FALSE, 0);
    ListView_DeleteAllItems(m_list);

    for (size_t i = 0; i < m_visibleRows.size(); ++i) {
        const auto& r = m_visibleRows[i];
        std::wstring disp = r.isFolderEntry ? (L"[+] " + r.displayName) : r.displayName;
        LVITEMW lvi{};
        lvi.mask = LVIF_TEXT;
        lvi.iItem = static_cast<int>(i);
        lvi.pszText = disp.data();
        ListView_InsertItem(m_list, &lvi);

        const std::wstring sz = (r.isFolderEntry && !m_hasOpenArchive) ? L"" : formatByteSize(r.size);
        const std::wstring pk = (!m_hasOpenArchive) ? L"" : formatByteSize(r.packedSize);
        wchar_t ratio[32]{};
        if (m_hasOpenArchive && r.size > 0) {
            swprintf_s(ratio, L"%.1f%%", (static_cast<double>(r.packedSize) * 100.0) / r.size);
        } else {
            wcscpy_s(ratio, L"-");
        }
        const std::wstring mt = formatFileTimeLocal(r.mtime);

        // Columns: 0=Name, 1=Size, 2=Packed, 3=Type, 4=Modified, 5=Ratio
        ListView_SetItemText(m_list, static_cast<int>(i), 1, const_cast<wchar_t*>(sz.c_str()));
        ListView_SetItemText(m_list, static_cast<int>(i), 2, const_cast<wchar_t*>(pk.c_str()));
        ListView_SetItemText(m_list, static_cast<int>(i), 3, const_cast<wchar_t*>(r.typeLabel.c_str()));
        ListView_SetItemText(m_list, static_cast<int>(i), 4, const_cast<wchar_t*>(mt.c_str()));
        ListView_SetItemText(m_list, static_cast<int>(i), 5, ratio);
    }

    SendMessageW(m_list, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(m_list, nullptr, TRUE);
}

std::vector<std::uint32_t> MainWindow::gatherSelectedIndices() const {
    std::set<std::uint32_t> uniqueIdx;
    int pos = -1;
    while ((pos = ListView_GetNextItem(m_list, pos, LVNI_SELECTED)) != -1) {
        if (pos >= 0 && static_cast<size_t>(pos) < m_visibleRows.size()) {
            for (auto idx : m_visibleRows[static_cast<size_t>(pos)].childIndices) {
                uniqueIdx.insert(idx);
            }
        }
    }
    return {uniqueIdx.begin(), uniqueIdx.end()};
}

std::vector<std::wstring> MainWindow::gatherSelectedPaths() const {
    std::vector<std::wstring> out;
    int pos = -1;
    while ((pos = ListView_GetNextItem(m_list, pos, LVNI_SELECTED)) != -1) {
        if (pos >= 0 && static_cast<size_t>(pos) < m_visibleRows.size()) {
            out.push_back(m_visibleRows[static_cast<size_t>(pos)].fullPath);
        }
    }
    return out;
}

std::vector<fs::path> MainWindow::gatherSelectedLocalPaths() const {
    std::vector<fs::path> out;
    int pos = -1;
    while ((pos = ListView_GetNextItem(m_list, pos, LVNI_SELECTED)) != -1) {
        if (pos >= 0 && static_cast<size_t>(pos) < m_visibleRows.size()) {
            out.emplace_back(m_visibleRows[static_cast<size_t>(pos)].fullPath);
        }
    }
    return out;
}

void MainWindow::actionOpenArchiveDialog() {
    wchar_t buf[MAX_PATH * 4]{};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = m_hwnd;
    ofn.lpstrFilter = L"All Archives (*.7z;*.zip;*.rar;*.tar;*.gz;*.bz2;*.xz;*.zst;*.wim;*.iso;*.cab;*.dmg;*.deb;*.rpm;*.arj;*.lzh;*.cpio;*.lzma)\0*.7z;*.zip;*.rar;*.tar;*.gz;*.tgz;*.bz2;*.tbz2;*.xz;*.txz;*.zst;*.zstd;*.tzst;*.wim;*.iso;*.cab;*.dmg;*.deb;*.rpm;*.nsis;*.arj;*.lzh;*.lha;*.cpio;*.lzma\0All Files\0*.*\0";
    ofn.lpstrFile = buf;
    ofn.nMaxFile = static_cast<DWORD>(std::size(buf));
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        openArchiveFile(buf);
    }
}

void MainWindow::actionBrowseFolderDialog() {
    if (auto folder = browseForFolder(m_hwnd, i18n::getStrings(m_settings.language).menuFileBrowseFolder)) {
        openLocalFolder(*folder);
    }
}

void MainWindow::actionAdd(const std::vector<fs::path>& preselected) {
    const auto& s = i18n::getStrings(m_settings.language);
    if (!m_engine.isReady()) {
        MessageBoxW(m_hwnd, s.msgDllMissing, s.msgErrorTitle, MB_ICONERROR);
        return;
    }

    std::vector<fs::path> sources = preselected;
    if (sources.empty() && !m_hasOpenArchive) {
        sources = gatherSelectedLocalPaths();
    }
    if (sources.empty()) {
        IFileOpenDialog* pDlg = nullptr;
        if (SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pDlg)))) {
            DWORD opts = 0;
            pDlg->GetOptions(&opts);
            pDlg->SetOptions(opts | FOS_ALLOWMULTISELECT | FOS_FORCEFILESYSTEM);
            if (SUCCEEDED(pDlg->Show(m_hwnd))) {
                IShellItemArray* arr = nullptr;
                if (SUCCEEDED(pDlg->GetResults(&arr)) && arr) {
                    DWORD cnt = 0;
                    arr->GetCount(&cnt);
                    for (DWORD i = 0; i < cnt; ++i) {
                        IShellItem* it = nullptr;
                        if (SUCCEEDED(arr->GetItemAt(i, &it)) && it) {
                            PWSTR p = nullptr;
                            if (SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH, &p)) && p) {
                                sources.emplace_back(p);
                                CoTaskMemFree(p);
                            }
                            it->Release();
                        }
                    }
                    arr->Release();
                }
            }
            pDlg->Release();
        }
    }
    if (sources.empty()) return;

    fs::path defaultOut;
    if (m_hasOpenArchive && isWritableFormat(ArchiveEngine::detectFormatFromPath(m_currentArchive))) {
        defaultOut = m_currentArchive;
    } else {
        defaultOut = sources.front().parent_path() / (sources.front().stem().wstring() + L".7z");
    }

    auto dlgRes = showCompressDialog(m_hwnd, defaultOut, m_settings);
    if (!dlgRes) return;

    std::wstring err;
    const bool appendExisting = m_hasOpenArchive && dlgRes->outputArchive == m_currentArchive;
    const bool ok = runOperationWithProgress(m_hwnd, s.dlgProgressCompress, m_settings.language,
        [&](ProgressController& ctrl, const ProgressCallbackFn& cb) {
            if (appendExisting) {
                m_engine.addToArchive(dlgRes->outputArchive, sources, dlgRes->options, &ctrl, cb);
            } else {
                m_engine.compress(sources, dlgRes->outputArchive, dlgRes->options, &ctrl, cb);
            }
        }, &err);

    if (ok) {
        openArchiveFile(dlgRes->outputArchive, dlgRes->options.password);
    } else if (!err.empty()) {
        MessageBoxW(m_hwnd, err.c_str(), s.msgErrorTitle, MB_ICONERROR);
    }
}

void MainWindow::actionExtract() {
    const auto& s = i18n::getStrings(m_settings.language);
    fs::path targetArc;
    std::vector<std::uint32_t> selected;
    std::wstring basePwd;

    if (m_hasOpenArchive) {
        targetArc = m_currentArchive;
        selected = gatherSelectedIndices();
        basePwd = m_currentPassword;
    } else {
        const auto localSel = gatherSelectedLocalPaths();
        if (!localSel.empty() && isKnownArchiveExt(localSel.front())) {
            targetArc = localSel.front();
        }
    }

    if (targetArc.empty()) {
        MessageBoxW(m_hwnd, s.msgNoArchiveOpen, s.msgErrorTitle, MB_ICONINFORMATION);
        return;
    }

    auto dlgRes = showExtractDialog(m_hwnd, targetArc, m_settings);
    if (!dlgRes) return;

    fs::path dest = dlgRes->destinationDir;
    if (dlgRes->createSubfolder) {
        dest /= targetArc.stem();
    }
    const std::wstring pwd = dlgRes->password.empty() ? basePwd : dlgRes->password;

    std::wstring err;
    const bool ok = runOperationWithProgress(m_hwnd, s.dlgProgressExtract, m_settings.language,
        [&](ProgressController& ctrl, const ProgressCallbackFn& cb) {
            m_engine.extract(targetArc, dest, pwd, selected, m_settings.threadCount, &ctrl, cb);
        }, &err);

    if (ok) {
        MessageBoxW(m_hwnd, s.msgCompleted, s.msgSuccessTitle, MB_ICONINFORMATION);
    } else if (!err.empty()) {
        MessageBoxW(m_hwnd, err.c_str(), s.msgErrorTitle, MB_ICONERROR);
    }
}

void MainWindow::actionTest() {
    const auto& s = i18n::getStrings(m_settings.language);
    fs::path targetArc = m_hasOpenArchive ? m_currentArchive : fs::path{};
    if (targetArc.empty()) {
        const auto localSel = gatherSelectedLocalPaths();
        if (!localSel.empty() && isKnownArchiveExt(localSel.front())) {
            targetArc = localSel.front();
        }
    }
    if (targetArc.empty()) {
        MessageBoxW(m_hwnd, s.msgNoArchiveOpen, s.msgErrorTitle, MB_ICONINFORMATION);
        return;
    }
    std::wstring err;
    const bool ok = runOperationWithProgress(m_hwnd, s.dlgProgressTest, m_settings.language,
        [&](ProgressController& ctrl, const ProgressCallbackFn& cb) {
            m_engine.testArchive(targetArc, m_currentPassword, m_settings.threadCount, &ctrl, cb);
        }, &err);

    if (ok) {
        MessageBoxW(m_hwnd, s.msgTestOk, s.msgSuccessTitle, MB_ICONINFORMATION);
    } else if (!err.empty()) {
        MessageBoxW(m_hwnd, err.c_str(), s.msgErrorTitle, MB_ICONERROR);
    }
}

void MainWindow::actionViewSelected() {
    actionActivateSelected();
}

void MainWindow::actionDelete() {
    const auto& s = i18n::getStrings(m_settings.language);
    if (!m_hasOpenArchive) {
        // Delete local selected items to Recycle Bin
        const auto localSel = gatherSelectedLocalPaths();
        if (localSel.empty()) {
            MessageBoxW(m_hwnd, s.msgSelectItemsDelete, s.msgErrorTitle, MB_ICONINFORMATION);
            return;
        }
        if (MessageBoxW(m_hwnd, s.msgConfirmDelete, s.appTitle, MB_YESNO | MB_ICONQUESTION) != IDYES) {
            return;
        }
        std::wstring fromList;
        for (const auto& p : localSel) {
            fromList += p.wstring();
            fromList.push_back(L'\0');
        }
        fromList.push_back(L'\0');
        SHFILEOPSTRUCTW op{};
        op.hwnd = m_hwnd;
        op.wFunc = FO_DELETE;
        op.pFrom = fromList.c_str();
        op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION;
        SHFileOperationW(&op);
        rebuildVisibleRows();
        return;
    }

    const ArchiveFormat fmt = ArchiveEngine::detectFormatFromPath(m_currentArchive);
    if (!isWritableFormat(fmt)) {
        MessageBoxW(m_hwnd, s.msgReadOnlyFormat, s.msgErrorTitle, MB_ICONWARNING);
        return;
    }
    const auto paths = gatherSelectedPaths();
    if (paths.empty()) {
        MessageBoxW(m_hwnd, s.msgSelectItemsDelete, s.msgErrorTitle, MB_ICONINFORMATION);
        return;
    }
    if (MessageBoxW(m_hwnd, s.msgConfirmDelete, s.appTitle, MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }
    std::wstring err;
    const bool ok = runOperationWithProgress(m_hwnd, s.dlgProgressDelete, m_settings.language,
        [&](ProgressController& ctrl, const ProgressCallbackFn& cb) {
            m_engine.deleteItems(m_currentArchive, paths, m_currentPassword, &ctrl, cb);
        }, &err);

    if (ok) {
        openArchiveFile(m_currentArchive, m_currentPassword);
    } else if (!err.empty()) {
        MessageBoxW(m_hwnd, err.c_str(), s.msgErrorTitle, MB_ICONERROR);
    }
}

void MainWindow::actionInfo() {
    const auto& s = i18n::getStrings(m_settings.language);
    if (m_hasOpenArchive) {
        showInfoDialog(m_hwnd, m_listing.metadata, m_settings.language);
        return;
    }
    const auto localSel = gatherSelectedLocalPaths();
    if (!localSel.empty() && isKnownArchiveExt(localSel.front())) {
        try {
            auto listing = m_engine.listArchive(localSel.front());
            showInfoDialog(m_hwnd, listing.metadata, m_settings.language);
            return;
        } catch (...) {
        }
    }
    MessageBoxW(m_hwnd, s.msgNoArchiveOpen, s.msgErrorTitle, MB_ICONINFORMATION);
}

void MainWindow::actionSettings() {
    const bool curAssoc = shell::ShellIntegration::areFileAssociationsInstalled();
    if (auto res = showSettingsDialog(m_hwnd, m_settings, curAssoc)) {
        const bool langChanged = (res->settings.language != m_settings.language);
        m_settings = res->settings;
        m_settings.save();

        if (m_settings.contextMenuEnabled) {
            shell::ShellIntegration::installContextMenu(m_settings.language);
        } else {
            shell::ShellIntegration::uninstallContextMenu();
        }
        if (res->fileAssociations) {
            shell::ShellIntegration::installFileAssociations();
        } else if (curAssoc) {
            shell::ShellIntegration::uninstallFileAssociations();
        }
        if (langChanged) {
            refreshLanguageTexts();
        }
    }
}

void MainWindow::actionToggleLanguage() {
    m_settings.language = (m_settings.language == UiLanguage::Arabic)
        ? UiLanguage::English
        : UiLanguage::Arabic;
    m_settings.save();
    refreshLanguageTexts();
}

void MainWindow::actionGoUp() {
    if (m_hasOpenArchive) {
        if (m_innerDir.empty()) {
            closeArchive();
            return;
        }
        const auto slash = m_innerDir.rfind(L'/');
        if (slash == std::wstring::npos) {
            m_innerDir.clear();
        } else {
            m_innerDir = m_innerDir.substr(0, slash);
        }
        rebuildVisibleRows();
        return;
    }
    if (m_currentLocalDir.has_parent_path() && m_currentLocalDir.parent_path() != m_currentLocalDir) {
        openLocalFolder(m_currentLocalDir.parent_path());
    }
}

void MainWindow::actionActivateSelected() {
    const int sel = ListView_GetNextItem(m_list, -1, LVNI_SELECTED);
    if (sel < 0 || static_cast<size_t>(sel) >= m_visibleRows.size()) return;
    const auto& row = m_visibleRows[static_cast<size_t>(sel)];

    if (!m_hasOpenArchive) {
        const fs::path p(row.fullPath);
        if (row.isFolderEntry) {
            openLocalFolder(p);
        } else if (row.isArchiveFile) {
            openArchiveFile(p);
        } else {
            ShellExecuteW(m_hwnd, L"open", p.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        }
        return;
    }

    if (row.isFolderEntry) {
        m_innerDir = row.fullPath;
        rebuildVisibleRows();
        return;
    }

    const fs::path tempDir = fs::temp_directory_path() / (L"HZIP_View_" + std::to_wstring(GetCurrentProcessId()));
    std::wstring err;
    if (runOperationWithProgress(m_hwnd, i18n::getStrings(m_settings.language).dlgProgressExtract, m_settings.language,
        [&](ProgressController& ctrl, const ProgressCallbackFn& cb) {
            m_engine.extract(m_currentArchive, tempDir, m_currentPassword, {row.itemIndex}, m_settings.threadCount, &ctrl, cb);
        }, &err)) {
        const fs::path extractedFile = tempDir / fs::path(row.fullPath);
        ShellExecuteW(m_hwnd, L"open", extractedFile.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
}

void MainWindow::actionBeginOutDrag() {
    if (!m_hasOpenArchive) {
        const auto localPaths = gatherSelectedLocalPaths();
        if (!localPaths.empty()) {
            shell::startOutDragDrop(localPaths);
        }
        return;
    }
    const auto indices = gatherSelectedIndices();
    if (indices.empty()) return;

    const fs::path tempDir = fs::temp_directory_path() /
        (L"HZIP_Drag_" + std::to_wstring(GetCurrentProcessId()) + L"_" + std::to_wstring(GetTickCount64()));
    std::error_code ec;
    fs::create_directories(tempDir, ec);

    try {
        ProgressController ctrl;
        m_engine.extract(m_currentArchive, tempDir, m_currentPassword, indices, m_settings.threadCount, &ctrl, nullptr);

        std::vector<fs::path> topPaths;
        for (const auto& it : fs::directory_iterator(tempDir, ec)) {
            topPaths.push_back(it.path());
        }
        if (!topPaths.empty()) {
            shell::startOutDragDrop(topPaths);
        }
    } catch (...) {
    }
}

void MainWindow::actionQuickCompress(ArchiveFormat fmt) {
    const auto& s = i18n::getStrings(m_settings.language);
    if (m_hasOpenArchive) return;
    const auto sources = gatherSelectedLocalPaths();
    if (sources.empty()) {
        MessageBoxW(m_hwnd, s.msgSelectItemsAdd, s.msgErrorTitle, MB_ICONINFORMATION);
        return;
    }
    const fs::path outArc = sources.front().parent_path() /
        (sources.front().stem().wstring() + formatExtension(fmt));
    CompressionOptions opt;
    opt.format = fmt;
    opt.preset = m_settings.defaultPreset;
    opt.threads = m_settings.threadCount;
    std::wstring err;
    if (runOperationWithProgress(m_hwnd, s.dlgProgressCompress, m_settings.language,
        [&](ProgressController& ctrl, const ProgressCallbackFn& cb) {
            m_engine.compress(sources, outArc, opt, &ctrl, cb);
        }, &err)) {
        openArchiveFile(outArc);
    } else if (!err.empty()) {
        MessageBoxW(m_hwnd, err.c_str(), s.msgErrorTitle, MB_ICONERROR);
    }
}

void MainWindow::actionNavigateFavorite(int favId) {
    switch (favId) {
        case ID_MENU_FAV_DESKTOP:   openLocalFolder(getKnownDir(FOLDERID_Desktop)); break;
        case ID_MENU_FAV_DOCUMENTS: openLocalFolder(getKnownDir(FOLDERID_Documents)); break;
        case ID_MENU_FAV_DOWNLOADS: openLocalFolder(getKnownDir(FOLDERID_Downloads)); break;
        case ID_MENU_FAV_HOME:      openLocalFolder(getKnownDir(FOLDERID_Profile)); break;
    }
}

void MainWindow::onFilesDropped(const std::vector<fs::path>& paths) {
    if (paths.empty()) return;
    if (paths.size() == 1 && fs::is_regular_file(paths.front()) && isKnownArchiveExt(paths.front())) {
        openArchiveFile(paths.front());
        return;
    }
    actionAdd(paths);
}

void MainWindow::handleLaunchAction(const cli::LaunchParseResult& launch) {
    if (launch.targetPaths.empty()) return;
    std::vector<fs::path> targets;
    for (const auto& p : launch.targetPaths) targets.emplace_back(p);

    const auto& s = i18n::getStrings(m_settings.language);

    switch (launch.guiAction) {
        case cli::LaunchParseResult::GuiAction::OpenArchive:
            openArchiveFile(targets.front());
            break;

        case cli::LaunchParseResult::GuiAction::AddDialog:
            actionAdd(targets);
            break;

        case cli::LaunchParseResult::GuiAction::ExtractHere: {
            const fs::path& arc = targets.front();
            std::wstring err;
            runOperationWithProgress(m_hwnd, s.dlgProgressExtract, m_settings.language,
                [&](ProgressController& ctrl, const ProgressCallbackFn& cb) {
                    m_engine.extract(arc, arc.parent_path(), L"", {}, m_settings.threadCount, &ctrl, cb);
                }, &err);
            if (!err.empty()) MessageBoxW(m_hwnd, err.c_str(), s.msgErrorTitle, MB_ICONERROR);
            break;
        }

        case cli::LaunchParseResult::GuiAction::ExtractFolder: {
            const fs::path& arc = targets.front();
            const fs::path dest = arc.parent_path() / arc.stem();
            std::wstring err;
            runOperationWithProgress(m_hwnd, s.dlgProgressExtract, m_settings.language,
                [&](ProgressController& ctrl, const ProgressCallbackFn& cb) {
                    m_engine.extract(arc, dest, L"", {}, m_settings.threadCount, &ctrl, cb);
                }, &err);
            if (!err.empty()) MessageBoxW(m_hwnd, err.c_str(), s.msgErrorTitle, MB_ICONERROR);
            break;
        }

        case cli::LaunchParseResult::GuiAction::Quick7z:
        case cli::LaunchParseResult::GuiAction::QuickZip: {
            const bool isZip = (launch.guiAction == cli::LaunchParseResult::GuiAction::QuickZip);
            const fs::path outArc = targets.front().parent_path() /
                (targets.front().stem().wstring() + (isZip ? L".zip" : L".7z"));
            CompressionOptions opt;
            opt.format = isZip ? ArchiveFormat::Zip : ArchiveFormat::SevenZip;
            opt.preset = m_settings.defaultPreset;
            opt.threads = m_settings.threadCount;
            std::wstring err;
            if (runOperationWithProgress(m_hwnd, s.dlgProgressCompress, m_settings.language,
                [&](ProgressController& ctrl, const ProgressCallbackFn& cb) {
                    m_engine.compress(targets, outArc, opt, &ctrl, cb);
                }, &err)) {
                openArchiveFile(outArc);
            } else if (!err.empty()) {
                MessageBoxW(m_hwnd, err.c_str(), s.msgErrorTitle, MB_ICONERROR);
            }
            break;
        }
        case cli::LaunchParseResult::GuiAction::None:
            break;
    }
}

} // namespace hzip::ui
