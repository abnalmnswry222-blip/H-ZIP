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

} // namespace

MainWindow::MainWindow(ArchiveEngine& engine, AppSettings settings)
    : m_engine(engine), m_settings(settings) {}

MainWindow::~MainWindow() {
    if (m_dropTarget) {
        RevokeDragDrop(m_hwnd);
        m_dropTarget->Release();
        m_dropTarget = nullptr;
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
        CW_USEDEFAULT, CW_USEDEFAULT, 1080, 680,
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

void MainWindow::createControls() {
    HINSTANCE hInst = GetModuleHandleW(nullptr);
    const auto& s = i18n::getStrings(m_settings.language);

    auto mkBtn = [&](const wchar_t* txt, int id) {
        HWND b = CreateWindowExW(0, L"BUTTON", txt,
            WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
            0, 0, 80, 32, m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), hInst, nullptr);
        SendMessageW(b, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontRegular), TRUE);
        return b;
    };

    m_btnOpen     = mkBtn(s.btnOpen, ID_BTN_OPEN);
    m_btnAdd      = mkBtn(s.btnAdd, ID_BTN_ADD);
    m_btnExtract  = mkBtn(s.btnExtract, ID_BTN_EXTRACT);
    m_btnTest     = mkBtn(s.btnTest, ID_BTN_TEST);
    m_btnDelete   = mkBtn(s.btnDelete, ID_BTN_DELETE);
    m_btnInfo     = mkBtn(s.btnInfo, ID_BTN_INFO);
    m_btnSettings = mkBtn(s.btnSettings, ID_BTN_SETTINGS);
    m_btnLang     = mkBtn(s.btnLanguage, ID_BTN_LANG);
    m_btnUp       = mkBtn(s.btnUp, ID_BTN_UP);

    m_lblPath = CreateWindowExW(0, L"STATIC", s.lblPath, WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
        0, 0, 60, 26, m_hwnd, nullptr, hInst, nullptr);
    SendMessageW(m_lblPath, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontBold), TRUE);

    m_editPath = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL | ES_READONLY,
        0, 0, 300, 26, m_hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EDIT_PATH)), hInst, nullptr);
    SendMessageW(m_editPath, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontRegular), TRUE);

    m_lblSearch = CreateWindowExW(0, L"STATIC", s.lblSearch, WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
        0, 0, 60, 26, m_hwnd, nullptr, hInst, nullptr);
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

    // Subclass/dark header
    if (HWND hdr = ListView_GetHeader(m_list)) {
        applyDarkScrollbars(hdr);
    }

    const wchar_t* cols[] = {s.colName, s.colSize, s.colPacked, s.colRatio, s.colMethod, s.colModified};
    const int widths[] = {320, 110, 110, 80, 120, 150};
    for (int i = 0; i < 6; ++i) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
        col.fmt = (i == 1 || i == 2 || i == 3) ? LVCFMT_RIGHT : LVCFMT_LEFT;
        col.cx = widths[i];
        col.pszText = const_cast<wchar_t*>(cols[i]);
        ListView_InsertColumnW(m_list, i, &col);
    }

    m_emptyHint = CreateWindowExW(0, L"STATIC", s.emptyDropHint,
        WS_CHILD | WS_VISIBLE | SS_CENTER,
        0, 0, 500, 60, m_hwnd, nullptr, hInst, nullptr);
    SendMessageW(m_emptyHint, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontRegular), TRUE);

    m_dropTarget = new shell::ArchiveDropTarget(m_hwnd, [this](const std::vector<fs::path>& paths) {
        onFilesDropped(paths);
    });
    RegisterDragDrop(m_hwnd, m_dropTarget);

    layoutControls();
    updateTitleAndStatus();
}

void MainWindow::layoutControls() {
    RECT rc{};
    GetClientRect(m_hwnd, &rc);
    const int W = rc.right - rc.left;
    const int H = rc.bottom - rc.top;

    // Header band: 72px (brand + toolbar)
    const int topY = 18;
    const int btnH = 34;
    int x = 180; // reserve 180px on leading edge for H-ZIP icon + brand
    auto placeBtn = [&](HWND b, int w) {
        MoveWindow(b, x, topY, w, btnH, TRUE);
        x += w + 8;
    };
    placeBtn(m_btnOpen, 76);
    placeBtn(m_btnAdd, 78);
    placeBtn(m_btnExtract, 88);
    placeBtn(m_btnTest, 74);
    placeBtn(m_btnDelete, 74);
    placeBtn(m_btnInfo, 84);
    placeBtn(m_btnSettings, 90);
    MoveWindow(m_btnLang, std::max(x + 6, W - 74), topY, 58, btnH, TRUE);

    // Navigation / Search bar: y = 76..114
    const int navY = 78;
    MoveWindow(m_btnUp, 16, navY, 64, 28, TRUE);
    MoveWindow(m_lblPath, 88, navY, 54, 28, TRUE);
    const int searchW = 190;
    const int lblSearchW = 54;
    const int pathW = std::max(140, W - 16 - 142 - searchW - lblSearchW - 28);
    MoveWindow(m_editPath, 146, navY + 1, pathW, 26, TRUE);
    MoveWindow(m_lblSearch, 146 + pathW + 10, navY, lblSearchW, 28, TRUE);
    MoveWindow(m_editSearch, 146 + pathW + 10 + lblSearchW + 4, navY + 1, searchW, 26, TRUE);

    // File list: y = 118 .. H - 36
    const int listTop = 118;
    const int listH = std::max(120, H - listTop - 36);
    MoveWindow(m_list, 16, listTop, std::max(200, W - 32), listH, TRUE);

    if (m_emptyHint) {
        const int hintW = std::min(560, std::max(260, W - 80));
        MoveWindow(m_emptyHint, (W - hintW) / 2, listTop + listH / 2 - 28, hintW, 56, TRUE);
        ShowWindow(m_emptyHint, m_hasOpenArchive ? SW_HIDE : SW_SHOW);
    }
}

void MainWindow::refreshLanguageTexts() {
    const auto& s = i18n::getStrings(m_settings.language);
    applyRtlLayout(m_hwnd, m_settings.language == UiLanguage::Arabic);

    SetWindowTextW(m_btnOpen, s.btnOpen);
    SetWindowTextW(m_btnAdd, s.btnAdd);
    SetWindowTextW(m_btnExtract, s.btnExtract);
    SetWindowTextW(m_btnTest, s.btnTest);
    SetWindowTextW(m_btnDelete, s.btnDelete);
    SetWindowTextW(m_btnInfo, s.btnInfo);
    SetWindowTextW(m_btnSettings, s.btnSettings);
    SetWindowTextW(m_btnLang, s.btnLanguage);
    SetWindowTextW(m_btnUp, s.btnUp);
    SetWindowTextW(m_lblPath, s.lblPath);
    SetWindowTextW(m_lblSearch, s.lblSearch);
    SetWindowTextW(m_emptyHint, s.emptyDropHint);

    const wchar_t* cols[] = {s.colName, s.colSize, s.colPacked, s.colRatio, s.colMethod, s.colModified};
    for (int i = 0; i < 6; ++i) {
        LVCOLUMNW col{};
        col.mask = LVCF_TEXT;
        col.pszText = const_cast<wchar_t*>(cols[i]);
        ListView_SetColumnW(m_list, i, &col);
    }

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
            nav += L"  >  " + m_innerDir;
        }
        SetWindowTextW(m_editPath, nav.c_str());
    } else {
        SetWindowTextW(m_hwnd, s.appTitle);
        SetWindowTextW(m_editPath, L"");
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

            // Top dark card header
            RECT hdrRc{0, 0, rc.right, 70};
            FillRect(hdc, &hdrRc, theme().panelBrush);

            // Bottom status bar
            RECT botRc{0, rc.bottom - 30, rc.right, rc.bottom};
            FillRect(hdc, &botRc, theme().panelBrush);

            // Subtle divider lines
            HPEN pen = CreatePen(PS_SOLID, 1, colors::kBorder);
            HGDIOBJ oldPen = SelectObject(hdc, pen);
            MoveToEx(hdc, 0, 70, nullptr);
            LineTo(hdc, rc.right, 70);
            MoveToEx(hdc, 0, rc.bottom - 30, nullptr);
            LineTo(hdc, rc.right, rc.bottom - 30);
            SelectObject(hdc, oldPen);
            DeleteObject(pen);

            // Draw app icon + brand in header
            HICON hIcon = static_cast<HICON>(LoadImageW(
                GetModuleHandleW(nullptr), MAKEINTRESOURCEW(101), IMAGE_ICON, 36, 36, LR_DEFAULTCOLOR));
            if (hIcon) {
                DrawIconEx(hdc, 16, 17, hIcon, 36, 36, 0, nullptr, DI_NORMAL);
                DestroyIcon(hIcon);
            }

            SetBkMode(hdc, TRANSPARENT);
            HGDIOBJ oldFont = SelectObject(hdc, theme().fontTitle);
            SetTextColor(hdc, colors::kTextPrimary);
            RECT brandTitleRc{60, 13, 178, 38};
            DrawTextW(hdc, L"H-ZIP", -1, &brandTitleRc, DT_LEFT | DT_SINGLELINE);

            SelectObject(hdc, theme().fontSmall);
            SetTextColor(hdc, colors::kGold);
            const auto& s = i18n::getStrings(m_settings.language);
            RECT subRc{60, 38, 178, 56};
            DrawTextW(hdc, s.brandSubtitle, -1, &subRc, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

            // Status bar text
            SetTextColor(hdc, colors::kTextMuted);
            RECT statusRc{16, rc.bottom - 26, rc.right - 16, rc.bottom - 4};
            if (m_hasOpenArchive) {
                const double saved = m_listing.metadata.totalSize > 0
                    ? (1.0 - static_cast<double>(m_listing.metadata.packedSize) /
                             static_cast<double>(m_listing.metadata.totalSize)) * 100.0
                    : 0.0;
                wchar_t buf[512]{};
                swprintf_s(buf, s.statusItemsSummary,
                    m_visibleRows.size(),
                    formatByteSize(m_listing.metadata.totalSize).c_str(),
                    formatByteSize(m_listing.metadata.packedSize).c_str(),
                    std::max(0.0, saved));
                DrawTextW(hdc, buf, -1, &statusRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            } else {
                const std::wstring readyLine = std::wstring(s.statusReady) + L"  |  " +
                    (m_engine.isReady() ? L"7z-zstd Engine Active" : s.msgDllMissing);
                DrawTextW(hdc, readyLine.c_str(), -1, &statusRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            }

            SelectObject(hdc, oldFont);
            EndPaint(m_hwnd, &ps);
            return 0;
        }

        case WM_CTLCOLORSTATIC: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            HWND ctrl = reinterpret_cast<HWND>(lParam);
            if (ctrl == m_emptyHint) {
                SetTextColor(hdc, colors::kTextMuted);
                SetBkColor(hdc, colors::kPanelAlt);
                return reinterpret_cast<LRESULT>(theme().inputBrush);
            }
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
            const bool primary = (dis->CtlID == ID_BTN_ADD || dis->CtlID == ID_BTN_EXTRACT);
            const bool danger = (dis->CtlID == ID_BTN_DELETE);
            drawOwnerButton(dis, primary, danger);
            return TRUE;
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
                        if (row < m_visibleRows.size() && m_visibleRows[row].isFolderEntry) {
                            cd->clrText = colors::kGold;
                        } else {
                            cd->clrText = colors::kTextPrimary;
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
                case ID_BTN_OPEN:     actionOpen(); break;
                case ID_BTN_ADD:      actionAdd(); break;
                case ID_BTN_EXTRACT:  actionExtract(); break;
                case ID_BTN_TEST:     actionTest(); break;
                case ID_BTN_DELETE:   actionDelete(); break;
                case ID_BTN_INFO:     actionInfo(); break;
                case ID_BTN_SETTINGS: actionSettings(); break;
                case ID_BTN_LANG:     actionToggleLanguage(); break;
                case ID_BTN_UP:       actionGoUp(); break;
            }
            return 0;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(m_hwnd, msg, wParam, lParam);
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
        m_currentPassword = pwd;
        m_innerDir.clear();
        m_hasOpenArchive = true;
        ShowWindow(m_emptyHint, SW_HIDE);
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
    if (!m_hasOpenArchive) {
        populateListView();
        return;
    }

    int len = GetWindowTextLengthW(m_editSearch);
    std::wstring filter;
    if (len > 0) {
        filter.resize(static_cast<size_t>(len) + 1);
        GetWindowTextW(m_editSearch, filter.data(), len + 1);
        filter.resize(static_cast<size_t>(len));
        filter = toLower(filter);
    }

    std::unordered_map<std::wstring, VisibleRow> folders;
    std::vector<VisibleRow> files;
    const std::wstring prefix = m_innerDir.empty() ? L"" : (m_innerDir + L"/");

    for (const auto& item : m_listing.items) {
        std::wstring p = normalizeArcPath(item.path);
        if (p.empty()) continue;

        if (!filter.empty()) {
            // Flat search across entire archive
            if (toLower(p).find(filter) == std::wstring::npos) continue;
            VisibleRow r;
            r.isFolderEntry = item.isDir;
            r.displayName = p;
            r.fullArchivePath = p;
            r.size = item.size;
            r.packedSize = item.packedSize;
            r.method = item.method;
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
                fRow.fullArchivePath = prefix + folderName;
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
            r.fullArchivePath = prefix + p;
            r.size = item.size;
            r.packedSize = item.packedSize;
            r.method = item.method;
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

    std::sort(m_visibleRows.begin(), m_visibleRows.end(), [this](const VisibleRow& a, const VisibleRow& b) {
        if (a.isFolderEntry != b.isFolderEntry) return a.isFolderEntry > b.isFolderEntry;
        int cmp = 0;
        switch (m_sortCol) {
            case SortColumn::Name:     cmp = _wcsicmp(a.displayName.c_str(), b.displayName.c_str()); break;
            case SortColumn::Size:     cmp = (a.size < b.size) ? -1 : (a.size > b.size ? 1 : 0); break;
            case SortColumn::Packed:   cmp = (a.packedSize < b.packedSize) ? -1 : (a.packedSize > b.packedSize ? 1 : 0); break;
            case SortColumn::Ratio: {
                double ra = a.size > 0 ? static_cast<double>(a.packedSize) / a.size : 1.0;
                double rb = b.size > 0 ? static_cast<double>(b.packedSize) / b.size : 1.0;
                cmp = (ra < rb) ? -1 : (ra > rb ? 1 : 0);
                break;
            }
            case SortColumn::Method:   cmp = _wcsicmp(a.method.c_str(), b.method.c_str()); break;
            case SortColumn::Modified: cmp = (a.mtime < b.mtime) ? -1 : (a.mtime > b.mtime ? 1 : 0); break;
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
        std::wstring disp = (r.isFolderEntry ? L"[DIR] " : L"") + r.displayName;
        LVITEMW lvi{};
        lvi.mask = LVIF_TEXT;
        lvi.iItem = static_cast<int>(i);
        lvi.pszText = disp.data();
        ListView_InsertItemW(m_list, &lvi);

        const std::wstring sz = formatByteSize(r.size);
        const std::wstring pk = formatByteSize(r.packedSize);
        wchar_t ratio[32]{};
        if (r.size > 0) {
            swprintf_s(ratio, L"%.1f%%", (static_cast<double>(r.packedSize) * 100.0) / r.size);
        } else {
            wcscpy_s(ratio, L"-");
        }
        const std::wstring mt = formatFileTimeLocal(r.mtime);

        ListView_SetItemText(m_list, static_cast<int>(i), 1, const_cast<wchar_t*>(sz.c_str()));
        ListView_SetItemText(m_list, static_cast<int>(i), 2, const_cast<wchar_t*>(pk.c_str()));
        ListView_SetItemText(m_list, static_cast<int>(i), 3, ratio);
        ListView_SetItemText(m_list, static_cast<int>(i), 4, const_cast<wchar_t*>(r.method.c_str()));
        ListView_SetItemText(m_list, static_cast<int>(i), 5, const_cast<wchar_t*>(mt.c_str()));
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
            out.push_back(m_visibleRows[static_cast<size_t>(pos)].fullArchivePath);
        }
    }
    return out;
}

void MainWindow::actionOpen() {
    wchar_t buf[MAX_PATH * 4]{};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = m_hwnd;
    ofn.lpstrFilter = L"All Archives (*.7z;*.zip;*.rar;*.tar;*.gz;*.bz2;*.xz;*.zst;*.wim;*.iso;*.cab;*.dmg;*.deb;*.rpm;*.arj;*.lzh)\0*.7z;*.zip;*.rar;*.tar;*.gz;*.tgz;*.bz2;*.tbz2;*.xz;*.txz;*.zst;*.zstd;*.tzst;*.wim;*.iso;*.cab;*.dmg;*.deb;*.rpm;*.nsis;*.arj;*.lzh;*.lha\0All Files\0*.*\0";
    ofn.lpstrFile = buf;
    ofn.nMaxFile = static_cast<DWORD>(std::size(buf));
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        openArchiveFile(buf);
    }
}

void MainWindow::actionAdd(const std::vector<fs::path>& preselected) {
    const auto& s = i18n::getStrings(m_settings.language);
    if (!m_engine.isReady()) {
        MessageBoxW(m_hwnd, s.msgDllMissing, s.msgErrorTitle, MB_ICONERROR);
        return;
    }

    std::vector<fs::path> sources = preselected;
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
    if (!m_hasOpenArchive) {
        MessageBoxW(m_hwnd, s.msgNoArchiveOpen, s.msgErrorTitle, MB_ICONINFORMATION);
        return;
    }
    auto dlgRes = showExtractDialog(m_hwnd, m_currentArchive, m_settings);
    if (!dlgRes) return;

    fs::path dest = dlgRes->destinationDir;
    if (dlgRes->createSubfolder) {
        dest /= m_currentArchive.stem();
    }
    const std::wstring pwd = dlgRes->password.empty() ? m_currentPassword : dlgRes->password;
    const auto selected = gatherSelectedIndices();

    std::wstring err;
    const bool ok = runOperationWithProgress(m_hwnd, s.dlgProgressExtract, m_settings.language,
        [&](ProgressController& ctrl, const ProgressCallbackFn& cb) {
            m_engine.extract(m_currentArchive, dest, pwd, selected, m_settings.threadCount, &ctrl, cb);
        }, &err);

    if (ok) {
        MessageBoxW(m_hwnd, s.msgCompleted, s.msgSuccessTitle, MB_ICONINFORMATION);
    } else if (!err.empty()) {
        MessageBoxW(m_hwnd, err.c_str(), s.msgErrorTitle, MB_ICONERROR);
    }
}

void MainWindow::actionTest() {
    const auto& s = i18n::getStrings(m_settings.language);
    if (!m_hasOpenArchive) {
        MessageBoxW(m_hwnd, s.msgNoArchiveOpen, s.msgErrorTitle, MB_ICONINFORMATION);
        return;
    }
    std::wstring err;
    const bool ok = runOperationWithProgress(m_hwnd, s.dlgProgressTest, m_settings.language,
        [&](ProgressController& ctrl, const ProgressCallbackFn& cb) {
            m_engine.testArchive(m_currentArchive, m_currentPassword, m_settings.threadCount, &ctrl, cb);
        }, &err);

    if (ok) {
        MessageBoxW(m_hwnd, s.msgTestOk, s.msgSuccessTitle, MB_ICONINFORMATION);
    } else if (!err.empty()) {
        MessageBoxW(m_hwnd, err.c_str(), s.msgErrorTitle, MB_ICONERROR);
    }
}

void MainWindow::actionDelete() {
    const auto& s = i18n::getStrings(m_settings.language);
    if (!m_hasOpenArchive) {
        MessageBoxW(m_hwnd, s.msgNoArchiveOpen, s.msgErrorTitle, MB_ICONINFORMATION);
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
    if (!m_hasOpenArchive) {
        MessageBoxW(m_hwnd, s.msgNoArchiveOpen, s.msgErrorTitle, MB_ICONINFORMATION);
        return;
    }
    showInfoDialog(m_hwnd, m_listing.metadata, m_settings.language);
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
    if (m_settings.contextMenuEnabled) {
        shell::ShellIntegration::installContextMenu(m_settings.language);
    }
    refreshLanguageTexts();
}

void MainWindow::actionGoUp() {
    if (!m_hasOpenArchive || m_innerDir.empty()) return;
    const auto slash = m_innerDir.rfind(L'/');
    if (slash == std::wstring::npos) {
        m_innerDir.clear();
    } else {
        m_innerDir = m_innerDir.substr(0, slash);
    }
    rebuildVisibleRows();
}

void MainWindow::actionActivateSelected() {
    const int sel = ListView_GetNextItem(m_list, -1, LVNI_SELECTED);
    if (sel < 0 || static_cast<size_t>(sel) >= m_visibleRows.size()) return;
    const auto& row = m_visibleRows[static_cast<size_t>(sel)];
    if (row.isFolderEntry) {
        m_innerDir = row.fullArchivePath;
        rebuildVisibleRows();
        return;
    }
    // Extract single file to temp folder and open
    const fs::path tempDir = fs::temp_directory_path() / (L"HZIP_View_" + std::to_wstring(GetCurrentProcessId()));
    std::wstring err;
    if (runOperationWithProgress(m_hwnd, i18n::getStrings(m_settings.language).dlgProgressExtract, m_settings.language,
        [&](ProgressController& ctrl, const ProgressCallbackFn& cb) {
            m_engine.extract(m_currentArchive, tempDir, m_currentPassword, {row.itemIndex}, m_settings.threadCount, &ctrl, cb);
        }, &err)) {
        const fs::path extractedFile = tempDir / fs::path(row.fullArchivePath);
        ShellExecuteW(m_hwnd, L"open", extractedFile.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
}

void MainWindow::actionBeginOutDrag() {
    if (!m_hasOpenArchive) return;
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
