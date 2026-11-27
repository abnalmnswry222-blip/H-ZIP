#include "Dialogs.hpp"
#include "DarkTheme.hpp"
#include "../i18n/Strings.hpp"

#include <commctrl.h>
#include <commdlg.h>
#include <d2d1.h>
#include <dwrite.h>
#include <shobjidl.h>
#include <uxtheme.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

namespace hzip::ui {

namespace {

constexpr UINT WM_APP_PROGRESS = WM_APP + 101;
constexpr UINT WM_APP_DONE     = WM_APP + 102;

void registerDialogClass(const wchar_t* clsName, WNDPROC proc) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    if (GetClassInfoExW(GetModuleHandleW(nullptr), clsName, &wc)) {
        return;
    }
    wc.lpfnWndProc = proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(wc.hInstance, MAKEINTRESOURCEW(101));
    wc.hbrBackground = theme().bgBrush;
    wc.lpszClassName = clsName;
    RegisterClassExW(&wc);
}

void centerOverParent(HWND hwnd, HWND parent) {
    RECT rc{}, prc{};
    GetWindowRect(hwnd, &rc);
    if (parent && IsWindow(parent)) {
        GetWindowRect(parent, &prc);
    } else {
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &prc, 0);
    }
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    int x = prc.left + ((prc.right - prc.left) - w) / 2;
    int y = prc.top + ((prc.bottom - prc.top) - h) / 2;
    SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

HWND createLabel(HWND parent, const wchar_t* text, int x, int y, int w, int h, int id = 0, bool bold = false) {
    HWND ctrl = CreateWindowExW(0, L"STATIC", text,
        WS_CHILD | WS_VISIBLE | SS_LEFT,
        x, y, w, h, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(bold ? theme().fontBold : theme().fontRegular), TRUE);
    return ctrl;
}

HWND createEdit(HWND parent, const wchar_t* text, int x, int y, int w, int h, int id, DWORD extraStyle = 0) {
    HWND ctrl = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", text,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL | extraStyle,
        x, y, w, h, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontRegular), TRUE);
    return ctrl;
}

HWND createCombo(HWND parent, int x, int y, int w, int h, int id) {
    HWND ctrl = CreateWindowExW(0, L"COMBOBOX", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL,
        x, y, w, h, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontRegular), TRUE);
    return ctrl;
}

HWND createCheckbox(HWND parent, const wchar_t* text, int x, int y, int w, int h, int id, bool checked) {
    HWND ctrl = CreateWindowExW(0, L"BUTTON", text,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
        x, y, w, h, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    SetWindowTheme(ctrl, L"", L"");
    SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontRegular), TRUE);
    SendMessageW(ctrl, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
    return ctrl;
}

HWND createButton(HWND parent, const wchar_t* text, int x, int y, int w, int h, int id) {
    HWND ctrl = CreateWindowExW(0, L"BUTTON", text,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
        x, y, w, h, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        GetModuleHandleW(nullptr), nullptr);
    SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontRegular), TRUE);
    return ctrl;
}

std::wstring getWindowTextStr(HWND hwnd) {
    int len = GetWindowTextLengthW(hwnd);
    if (len <= 0) return {};
    std::wstring s(static_cast<size_t>(len) + 1, L'\0');
    GetWindowTextW(hwnd, s.data(), len + 1);
    s.resize(static_cast<size_t>(len));
    return s;
}

LRESULT handleCommonDarkColors(UINT msg, WPARAM wParam) {
    HDC hdc = reinterpret_cast<HDC>(wParam);
    switch (msg) {
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
            SetTextColor(hdc, colors::kTextPrimary);
            SetBkColor(hdc, colors::kBg);
            return reinterpret_cast<LRESULT>(theme().bgBrush);
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
            SetTextColor(hdc, colors::kTextPrimary);
            SetBkColor(hdc, colors::kPanelAlt);
            return reinterpret_cast<LRESULT>(theme().inputBrush);
        default:
            return 0;
    }
}

void runModalLoop(HWND dlg, HWND parent) {
    if (parent) EnableWindow(parent, FALSE);
    ShowWindow(dlg, SW_SHOW);
    UpdateWindow(dlg);

    MSG msg{};
    while (IsWindow(dlg) && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_ESCAPE) {
            SendMessageW(dlg, WM_CLOSE, 0, 0);
            continue;
        }
        if (!IsDialogMessageW(dlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (parent) {
        EnableWindow(parent, TRUE);
        SetForegroundWindow(parent);
    }
}

// ---------- Compress Dialog ----------
struct CompressDlgState {
    bool accepted = false;
    CompressDialogResult result;
    UiLanguage lang = UiLanguage::Arabic;
    int selectedFmtIdx = 0;
    HWND editOut = nullptr;
    HWND radioFmt[8]{};
    HWND cmbPreset = nullptr;
    HWND cmbThreads = nullptr;
    HWND editPwd = nullptr;
    HWND chkEncryptNames = nullptr;
    HWND cmbSplit = nullptr;
    HWND editCustomSplit = nullptr;
    HWND chkSolid = nullptr;
};

static constexpr ArchiveFormat kCompressFormats[] = {
    ArchiveFormat::SevenZip,
    ArchiveFormat::Zip,
    ArchiveFormat::Tar,
    ArchiveFormat::GZip,
    ArchiveFormat::BZip2,
    ArchiveFormat::Xz,
    ArchiveFormat::Zstd,
    ArchiveFormat::Wim
};

LRESULT CALLBACK compressDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<CompressDlgState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            st = static_cast<CompressDlgState*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            enableDarkTitleBar(hwnd);
            break;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLOREDIT:
        case WM_CTLCOLORLISTBOX:
            return handleCommonDarkColors(msg, wParam);

        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            drawOwnerButton(dis, dis->CtlID == IDOK, false);
            return TRUE;
        }

        case WM_COMMAND: {
            const int id = LOWORD(wParam);
            const int code = HIWORD(wParam);
            if (!st) break;

            if (id >= 210 && id < 218) {
                const int idx = id - 210;
                st->selectedFmtIdx = idx;
                const ArchiveFormat fmt = kCompressFormats[idx];
                fs::path p = getWindowTextStr(st->editOut);
                if (!p.empty()) {
                    p.replace_extension(formatExtension(fmt));
                    SetWindowTextW(st->editOut, p.wstring().c_str());
                }
                EnableWindow(st->chkEncryptNames, fmt == ArchiveFormat::SevenZip);
                EnableWindow(st->chkSolid, fmt == ArchiveFormat::SevenZip);
                EnableWindow(st->editPwd, fmt == ArchiveFormat::SevenZip || fmt == ArchiveFormat::Zip);
            } else if (id == 206 && code == CBN_SELCHANGE) {
                const int idx = static_cast<int>(SendMessageW(st->cmbSplit, CB_GETCURSEL, 0, 0));
                EnableWindow(st->editCustomSplit, idx == 4);
            } else if (id == 209) {
                wchar_t fileBuf[MAX_PATH * 2]{};
                const std::wstring cur = getWindowTextStr(st->editOut);
                wcsncpy_s(fileBuf, cur.c_str(), _TRUNCATE);
                OPENFILENAMEW ofn{};
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = hwnd;
                ofn.lpstrFilter = L"Archives (*.7z;*.zip;*.zst;*.tar;*.gz;*.bz2;*.xz;*.wim)\0*.7z;*.zip;*.zst;*.tar;*.gz;*.bz2;*.xz;*.wim\0All Files\0*.*\0";
                ofn.lpstrFile = fileBuf;
                ofn.nMaxFile = static_cast<DWORD>(std::size(fileBuf));
                ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
                if (GetSaveFileNameW(&ofn)) {
                    SetWindowTextW(st->editOut, fileBuf);
                }
            } else if (id == IDOK) {
                st->result.outputArchive = getWindowTextStr(st->editOut);
                const int fmtIdx = std::clamp(st->selectedFmtIdx, 0, 7);
                st->result.options.format = kCompressFormats[fmtIdx];
                const int preIdx = std::max(0, static_cast<int>(SendMessageW(st->cmbPreset, CB_GETCURSEL, 0, 0)));
                st->result.options.preset = static_cast<SpeedPreset>(preIdx);
                const int thrIdx = std::max(0, static_cast<int>(SendMessageW(st->cmbThreads, CB_GETCURSEL, 0, 0)));
                st->result.options.threads = static_cast<std::uint32_t>(thrIdx); // 0 = auto
                st->result.options.password = getWindowTextStr(st->editPwd);
                st->result.options.encryptHeaders = (SendMessageW(st->chkEncryptNames, BM_GETCHECK, 0, 0) == BST_CHECKED);
                st->result.options.solidMode = (SendMessageW(st->chkSolid, BM_GETCHECK, 0, 0) == BST_CHECKED);

                const int splIdx = static_cast<int>(SendMessageW(st->cmbSplit, CB_GETCURSEL, 0, 0));
                constexpr std::uint64_t MB = 1024ULL * 1024ULL;
                if (splIdx == 1) st->result.options.volumeSizeBytes = 100ULL * MB;
                else if (splIdx == 2) st->result.options.volumeSizeBytes = 500ULL * MB;
                else if (splIdx == 3) st->result.options.volumeSizeBytes = 1024ULL * MB;
                else if (splIdx == 4) {
                    const std::wstring customStr = getWindowTextStr(st->editCustomSplit);
                    try {
                        std::uint64_t mb = customStr.empty() ? 0ULL : std::stoull(customStr);
                        st->result.options.volumeSizeBytes = mb * MB;
                    } catch (...) {
                        st->result.options.volumeSizeBytes = 0;
                    }
                }
                st->accepted = true;
                DestroyWindow(hwnd);
            } else if (id == IDCANCEL) {
                DestroyWindow(hwnd);
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ---------- Extract Dialog ----------
struct ExtractDlgState {
    bool accepted = false;
    ExtractDialogResult result;
    HWND editDest = nullptr;
    HWND chkSub = nullptr;
    HWND editPwd = nullptr;
    std::wstring archiveStem;
};

LRESULT CALLBACK extractDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<ExtractDlgState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            st = static_cast<ExtractDlgState*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            enableDarkTitleBar(hwnd);
            break;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLOREDIT:
            return handleCommonDarkColors(msg, wParam);
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            drawOwnerButton(dis, dis->CtlID == IDOK, false);
            return TRUE;
        }
        case WM_COMMAND: {
            if (!st) break;
            const int id = LOWORD(wParam);
            if (id == 301) {
                if (auto picked = browseForFolder(hwnd, L"Select Destination Folder")) {
                    SetWindowTextW(st->editDest, picked->wstring().c_str());
                }
            } else if (id == IDOK) {
                st->result.destinationDir = getWindowTextStr(st->editDest);
                st->result.createSubfolder = (SendMessageW(st->chkSub, BM_GETCHECK, 0, 0) == BST_CHECKED);
                st->result.password = getWindowTextStr(st->editPwd);
                st->accepted = true;
                DestroyWindow(hwnd);
            } else if (id == IDCANCEL) {
                DestroyWindow(hwnd);
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ---------- Password Dialog ----------
struct PasswordDlgState {
    bool accepted = false;
    std::wstring password;
    HWND editPwd = nullptr;
};

LRESULT CALLBACK passwordDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<PasswordDlgState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            st = static_cast<PasswordDlgState*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            enableDarkTitleBar(hwnd);
            break;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLOREDIT:
            return handleCommonDarkColors(msg, wParam);
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            drawOwnerButton(dis, dis->CtlID == IDOK, false);
            return TRUE;
        }
        case WM_COMMAND: {
            if (!st) break;
            if (LOWORD(wParam) == IDOK) {
                st->password = getWindowTextStr(st->editPwd);
                st->accepted = true;
                DestroyWindow(hwnd);
            } else if (LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hwnd);
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ---------- Info Dialog ----------
LRESULT CALLBACK infoDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            enableDarkTitleBar(hwnd);
            break;
        case WM_CTLCOLORSTATIC:
            return handleCommonDarkColors(msg, wParam);
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            drawOwnerButton(dis, true, false);
            return TRUE;
        }
        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hwnd);
            }
            break;
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ---------- Settings Dialog ----------
struct SettingsDlgState {
    bool accepted = false;
    SettingsDialogResult result;
    HWND cmbLang = nullptr;
    HWND cmbThreads = nullptr;
    HWND cmbPreset = nullptr;
    HWND chkCtx = nullptr;
    HWND chkAssoc = nullptr;
};

LRESULT CALLBACK settingsDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<SettingsDlgState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            st = static_cast<SettingsDlgState*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            enableDarkTitleBar(hwnd);
            break;
        }
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
        case WM_CTLCOLORLISTBOX:
            return handleCommonDarkColors(msg, wParam);
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            drawOwnerButton(dis, dis->CtlID == IDOK, false);
            return TRUE;
        }
        case WM_COMMAND: {
            if (!st) break;
            if (LOWORD(wParam) == IDOK) {
                const int langIdx = static_cast<int>(SendMessageW(st->cmbLang, CB_GETCURSEL, 0, 0));
                st->result.settings.language = (langIdx == 1) ? UiLanguage::English : UiLanguage::Arabic;
                st->result.settings.threadCount = static_cast<std::uint32_t>(
                    std::max(0, static_cast<int>(SendMessageW(st->cmbThreads, CB_GETCURSEL, 0, 0))));
                st->result.settings.defaultPreset = static_cast<SpeedPreset>(
                    std::max(0, static_cast<int>(SendMessageW(st->cmbPreset, CB_GETCURSEL, 0, 0))));
                st->result.settings.contextMenuEnabled = (SendMessageW(st->chkCtx, BM_GETCHECK, 0, 0) == BST_CHECKED);
                st->result.fileAssociations = (SendMessageW(st->chkAssoc, BM_GETCHECK, 0, 0) == BST_CHECKED);
                st->accepted = true;
                DestroyWindow(hwnd);
            } else if (LOWORD(wParam) == IDCANCEL) {
                DestroyWindow(hwnd);
            }
            break;
        }
        case WM_CLOSE:
            DestroyWindow(hwnd);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ---------- Direct2D Live Progress Dialog ----------
struct ProgressDlgState {
    UiLanguage lang = UiLanguage::Arabic;
    ProgressController controller;
    std::mutex snapMutex;
    ProgressSnapshot latest;
    bool finished = false;
    bool ok = false;
    std::wstring errorMsg;

    HWND lblFile = nullptr;
    HWND lblStats = nullptr;
    HWND btnPause = nullptr;
    HWND btnCancel = nullptr;
    RECT barRect{24, 52, 496, 80};

    ID2D1Factory* d2dFactory = nullptr;
    ID2D1HwndRenderTarget* renderTarget = nullptr;
};

void ensureD2DTarget(HWND hwnd, ProgressDlgState* st) {
    if (st->renderTarget) return;
    if (!st->d2dFactory) {
        D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &st->d2dFactory);
    }
    if (!st->d2dFactory) return;
    RECT rc{};
    GetClientRect(hwnd, &rc);
    D2D1_SIZE_U size = D2D1::SizeU(
        static_cast<UINT32>(std::max(1L, rc.right - rc.left)),
        static_cast<UINT32>(std::max(1L, rc.bottom - rc.top))
    );
    st->d2dFactory->CreateHwndRenderTarget(
        D2D1::RenderTargetProperties(),
        D2D1::HwndRenderTargetProperties(hwnd, size),
        &st->renderTarget
    );
}

void paintProgressBarD2D(HWND hwnd, ProgressDlgState* st) {
    ensureD2DTarget(hwnd, st);
    if (!st->renderTarget) return;

    ProgressSnapshot snap;
    {
        std::lock_guard<std::mutex> lock(st->snapMutex);
        snap = st->latest;
    }

    double pct = 0.0;
    if (snap.totalBytes > 0) {
        pct = std::clamp(static_cast<double>(snap.processedBytes) / static_cast<double>(snap.totalBytes), 0.0, 1.0);
    } else if (snap.completed && snap.success) {
        pct = 1.0;
    }

    st->renderTarget->BeginDraw();
    st->renderTarget->Clear(D2D1::ColorF(18.0f / 255.0f, 18.0f / 255.0f, 22.0f / 255.0f));

    // Metrics card backdrop
    ID2D1SolidColorBrush* cardBrush = nullptr;
    ID2D1SolidColorBrush* borderBrush = nullptr;
    ID2D1SolidColorBrush* trackBrush = nullptr;
    ID2D1SolidColorBrush* fillBrush = nullptr;
    ID2D1SolidColorBrush* goldBrush = nullptr;

    st->renderTarget->CreateSolidColorBrush(D2D1::ColorF(28.0f / 255.0f, 28.0f / 255.0f, 36.0f / 255.0f), &cardBrush);
    st->renderTarget->CreateSolidColorBrush(D2D1::ColorF(46.0f / 255.0f, 48.0f / 255.0f, 62.0f / 255.0f), &borderBrush);
    st->renderTarget->CreateSolidColorBrush(D2D1::ColorF(22.0f / 255.0f, 22.0f / 255.0f, 29.0f / 255.0f), &trackBrush);
    st->renderTarget->CreateSolidColorBrush(
        snap.paused ? D2D1::ColorF(224.0f / 255.0f, 180.0f / 255.0f, 84.0f / 255.0f)
                    : D2D1::ColorF(91.0f / 255.0f, 140.0f / 255.0f, 255.0f / 255.0f),
        &fillBrush
    );
    st->renderTarget->CreateSolidColorBrush(D2D1::ColorF(224.0f / 255.0f, 180.0f / 255.0f, 84.0f / 255.0f), &goldBrush);

    if (cardBrush && borderBrush) {
        const D2D1_ROUNDED_RECT card = D2D1::RoundedRect(D2D1::RectF(16.0f, 14.0f, 504.0f, 210.0f), 10.0f, 10.0f);
        st->renderTarget->FillRoundedRectangle(card, cardBrush);
        st->renderTarget->DrawRoundedRectangle(card, borderBrush, 1.0f);
    }

    if (trackBrush && fillBrush && borderBrush) {
        const D2D1_ROUNDED_RECT track = D2D1::RoundedRect(D2D1::RectF(28.0f, 54.0f, 492.0f, 76.0f), 11.0f, 11.0f);
        st->renderTarget->FillRoundedRectangle(track, trackBrush);
        st->renderTarget->DrawRoundedRectangle(track, borderBrush, 1.0f);

        const float fillW = static_cast<float>(464.0 * pct);
        if (fillW > 2.0f) {
            const D2D1_ROUNDED_RECT bar = D2D1::RoundedRect(
                D2D1::RectF(28.0f, 54.0f, 28.0f + fillW, 76.0f), 11.0f, 11.0f);
            st->renderTarget->FillRoundedRectangle(bar, fillBrush);
            if (goldBrush && fillW > 14.0f) {
                st->renderTarget->FillRoundedRectangle(
                    D2D1::RoundedRect(D2D1::RectF(28.0f + fillW - 10.0f, 54.0f, 28.0f + fillW, 76.0f), 5.0f, 5.0f),
                    goldBrush
                );
            }
        }
    }

    if (cardBrush) cardBrush->Release();
    if (borderBrush) borderBrush->Release();
    if (trackBrush) trackBrush->Release();
    if (fillBrush) fillBrush->Release();
    if (goldBrush) goldBrush->Release();

    if (st->renderTarget->EndDraw() == D2DERR_RECREATE_TARGET) {
        st->renderTarget->Release();
        st->renderTarget = nullptr;
    }
}

void updateProgressLabels(ProgressDlgState* st) {
    ProgressSnapshot snap;
    {
        std::lock_guard<std::mutex> lock(st->snapMutex);
        snap = st->latest;
    }
    const auto& s = i18n::getStrings(st->lang);

    double pct = 0.0;
    if (snap.totalBytes > 0) {
        pct = std::min(100.0, (static_cast<double>(snap.processedBytes) * 100.0) / static_cast<double>(snap.totalBytes));
    }

    std::wstring fileLine = snap.currentFile.empty() ? L"..." : snap.currentFile;
    if (fileLine.size() > 54) {
        fileLine = L"..." + fileLine.substr(fileLine.size() - 51);
    }
    wchar_t topText[256]{};
    swprintf_s(topText, L"%.1f%%   |   %s", pct, fileLine.c_str());
    SetWindowTextW(st->lblFile, topText);

    const std::wstring szIn = formatByteSize(snap.processedBytes > 0 ? snap.processedBytes : snap.totalBytes);
    const std::wstring szOut = snap.compressedBytes > 0 ? formatByteSize(snap.compressedBytes) : L"--";
    const std::wstring etaStr = formatEta(snap.etaSeconds);

    wchar_t ratioBuf[32]{};
    if (snap.ratioPercent > 0.01) {
        swprintf_s(ratioBuf, L"%.1f%%", snap.ratioPercent);
    } else {
        wcscpy_s(ratioBuf, L"--");
    }

    wchar_t stats[512]{};
    swprintf_s(stats,
        L"%s %.1f MB/s      %s %s\n"
        L"%s %s -> %s\n"
        L"%s %u      %s %s",
        s.lblSpeed, snap.speedMBps, s.lblRatio, ratioBuf,
        s.lblSizeBeforeAfter, szIn.c_str(), szOut.c_str(),
        s.lblThreadsActive, snap.threadsUsed, s.lblEta, etaStr.c_str()
    );
    SetWindowTextW(st->lblStats, stats);
    SetWindowTextW(st->btnPause, snap.paused ? s.btnResume : s.btnPause);
}

LRESULT CALLBACK progressDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* st = reinterpret_cast<ProgressDlgState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
        case WM_CREATE: {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            st = static_cast<ProgressDlgState*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
            enableDarkTitleBar(hwnd);
            break;
        }
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            BeginPaint(hwnd, &ps);
            if (st) paintProgressBarD2D(hwnd, st);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_CTLCOLORSTATIC: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetTextColor(hdc, colors::kTextPrimary);
            SetBkColor(hdc, colors::kPanel);
            return reinterpret_cast<LRESULT>(theme().panelBrush);
        }
        case WM_DRAWITEM: {
            auto* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
            drawOwnerButton(dis, dis->CtlID == 401, dis->CtlID == IDCANCEL);
            return TRUE;
        }
        case WM_APP_PROGRESS:
            if (st) {
                updateProgressLabels(st);
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;
        case WM_APP_DONE:
            if (st) {
                st->finished = true;
                DestroyWindow(hwnd);
            }
            return 0;
        case WM_COMMAND:
            if (!st) break;
            if (LOWORD(wParam) == 401) {
                st->controller.togglePause();
                updateProgressLabels(st);
                InvalidateRect(hwnd, nullptr, FALSE);
            } else if (LOWORD(wParam) == IDCANCEL) {
                st->controller.cancel();
                EnableWindow(st->btnCancel, FALSE);
            }
            break;
        case WM_CLOSE:
            if (st && !st->finished) {
                st->controller.cancel();
                return 0;
            }
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            if (st) {
                if (st->renderTarget) { st->renderTarget->Release(); st->renderTarget = nullptr; }
                if (st->d2dFactory) { st->d2dFactory->Release(); st->d2dFactory = nullptr; }
            }
            break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

std::optional<fs::path> browseForFolder(HWND owner, const std::wstring& title) {
    IFileOpenDialog* pDlg = nullptr;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pDlg)))) {
        return std::nullopt;
    }
    DWORD opts = 0;
    pDlg->GetOptions(&opts);
    pDlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
    pDlg->SetTitle(title.c_str());

    std::optional<fs::path> out;
    if (SUCCEEDED(pDlg->Show(owner))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(pDlg->GetResult(&item)) && item) {
            PWSTR pszPath = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &pszPath)) && pszPath) {
                out = fs::path(pszPath);
                CoTaskMemFree(pszPath);
            }
            item->Release();
        }
    }
    pDlg->Release();
    return out;
}

std::optional<CompressDialogResult> showCompressDialog(
    HWND parent,
    const fs::path& defaultOutput,
    const AppSettings& settings
) {
    const auto& s = i18n::getStrings(settings.language);
    registerDialogClass(L"HZIP_CompressDlg", compressDlgProc);

    CompressDlgState st;
    st.lang = settings.language;
    const DWORD exStyle = WS_EX_DLGMODALFRAME | (settings.language == UiLanguage::Arabic ? WS_EX_LAYOUTRTL : 0);

    HWND dlg = CreateWindowExW(exStyle, L"HZIP_CompressDlg", s.dlgAddTitle,
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        0, 0, 560, 470, parent, nullptr, GetModuleHandleW(nullptr), &st);
    if (!dlg) return std::nullopt;

    createLabel(dlg, s.lblOutputArchive, 20, 16, 510, 20, 0, true);
    st.editOut = createEdit(dlg, defaultOutput.wstring().c_str(), 20, 40, 422, 26, 200);
    createButton(dlg, s.btnBrowse, 450, 39, 88, 28, 209);

    createLabel(dlg, s.lblFormat, 20, 78, 260, 20, 0, true);
    const wchar_t* fmtLabels[] = {L"7z", L"ZIP", L"TAR", L"GZ", L"BZ2", L"XZ", L"ZST", L"WIM"};
    for (int i = 0; i < 8; ++i) {
        const int col = i % 4;
        const int row = i / 4;
        const DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTORADIOBUTTON | (i == 0 ? WS_GROUP : 0);
        st.radioFmt[i] = CreateWindowExW(0, L"BUTTON", fmtLabels[i], style,
            20 + col * 62, 102 + row * 26, 58, 22,
            dlg, reinterpret_cast<HMENU>(static_cast<INT_PTR>(210 + i)), GetModuleHandleW(nullptr), nullptr);
        SetWindowTheme(st.radioFmt[i], L"", L"");
        SendMessageW(st.radioFmt[i], WM_SETFONT, reinterpret_cast<WPARAM>(theme().fontBold), TRUE);
    }
    SendMessageW(st.radioFmt[0], BM_SETCHECK, BST_CHECKED, 0);

    createLabel(dlg, s.lblSpeedPreset, 286, 78, 252, 20, 0, true);
    st.cmbPreset = createCombo(dlg, 286, 102, 252, 200, 202);
    const wchar_t* presets[] = {
        s.presetStore, s.presetUltraFastZstd, s.presetFast, s.presetNormal, s.presetUltraLzma2
    };
    for (const auto* p : presets) {
        SendMessageW(st.cmbPreset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(p));
    }
    SendMessageW(st.cmbPreset, CB_SETCURSEL, static_cast<WPARAM>(settings.defaultPreset), 0);

    createLabel(dlg, s.lblThreads, 20, 168, 246, 20);
    st.cmbThreads = createCombo(dlg, 20, 190, 246, 220, 203);
    const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
    const std::wstring autoLbl = std::wstring(s.threadsAuto) + L" (" + std::to_wstring(hw) + L")";
    SendMessageW(st.cmbThreads, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(autoLbl.c_str()));
    for (unsigned t = 1; t <= hw; ++t) {
        const std::wstring tStr = std::to_wstring(t);
        SendMessageW(st.cmbThreads, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(tStr.c_str()));
    }
    SendMessageW(st.cmbThreads, CB_SETCURSEL,
        settings.threadCount <= hw ? settings.threadCount : 0, 0);

    createLabel(dlg, s.lblSplitVolume, 286, 168, 252, 20);
    st.cmbSplit = createCombo(dlg, 286, 190, 252, 180, 206);
    SendMessageW(st.cmbSplit, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s.splitNone));
    SendMessageW(st.cmbSplit, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"100 MB"));
    SendMessageW(st.cmbSplit, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"500 MB"));
    SendMessageW(st.cmbSplit, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"1 GB (1024 MB)"));
    SendMessageW(st.cmbSplit, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s.splitCustomPlaceholder));
    SendMessageW(st.cmbSplit, CB_SETCURSEL, 0, 0);

    st.editCustomSplit = createEdit(dlg, L"250", 286, 222, 252, 24, 207, ES_NUMBER);
    EnableWindow(st.editCustomSplit, FALSE);

    createLabel(dlg, s.lblPassword, 20, 232, 246, 20);
    st.editPwd = createEdit(dlg, L"", 20, 254, 246, 26, 204, ES_PASSWORD);
    st.chkEncryptNames = createCheckbox(dlg, s.chkEncryptNames, 20, 294, 256, 24, 205, true);
    st.chkSolid = createCheckbox(dlg, s.chkSolid, 286, 294, 252, 24, 208, settings.solidArchive);

    createButton(dlg, s.btnStartCompress, 276, 376, 150, 36, IDOK);
    createButton(dlg, s.btnCancel, 434, 376, 104, 36, IDCANCEL);

    centerOverParent(dlg, parent);
    runModalLoop(dlg, parent);

    return st.accepted ? std::optional<CompressDialogResult>(st.result) : std::nullopt;
}

std::optional<ExtractDialogResult> showExtractDialog(
    HWND parent,
    const fs::path& archivePath,
    const AppSettings& settings
) {
    const auto& s = i18n::getStrings(settings.language);
    registerDialogClass(L"HZIP_ExtractDlg", extractDlgProc);

    ExtractDlgState st;
    st.archiveStem = archivePath.stem().wstring();
    const DWORD exStyle = WS_EX_DLGMODALFRAME | (settings.language == UiLanguage::Arabic ? WS_EX_LAYOUTRTL : 0);

    HWND dlg = CreateWindowExW(exStyle, L"HZIP_ExtractDlg", s.dlgExtractTitle,
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        0, 0, 500, 270, parent, nullptr, GetModuleHandleW(nullptr), &st);
    if (!dlg) return std::nullopt;

    const fs::path defaultDir = archivePath.parent_path();
    createLabel(dlg, s.lblExtractDest, 20, 18, 450, 20, 0, true);
    st.editDest = createEdit(dlg, defaultDir.wstring().c_str(), 20, 44, 362, 26, 300);
    createButton(dlg, s.btnBrowse, 390, 43, 86, 28, 301);

    st.chkSub = createCheckbox(dlg, s.chkExtractFolder, 20, 86, 440, 24, 302, true);
    createLabel(dlg, s.lblExtractPassword, 20, 122, 450, 20);
    st.editPwd = createEdit(dlg, L"", 20, 146, 280, 26, 303, ES_PASSWORD);

    createButton(dlg, s.btnStartExtract, 256, 190, 112, 34, IDOK);
    createButton(dlg, s.btnCancel, 376, 190, 100, 34, IDCANCEL);

    centerOverParent(dlg, parent);
    runModalLoop(dlg, parent);

    return st.accepted ? std::optional<ExtractDialogResult>(st.result) : std::nullopt;
}

std::optional<std::wstring> showPasswordDialog(HWND parent, UiLanguage lang) {
    const auto& s = i18n::getStrings(lang);
    registerDialogClass(L"HZIP_PasswordDlg", passwordDlgProc);

    PasswordDlgState st;
    const DWORD exStyle = WS_EX_DLGMODALFRAME | (lang == UiLanguage::Arabic ? WS_EX_LAYOUTRTL : 0);
    HWND dlg = CreateWindowExW(exStyle, L"HZIP_PasswordDlg", s.dlgPasswordTitle,
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        0, 0, 380, 175, parent, nullptr, GetModuleHandleW(nullptr), &st);
    if (!dlg) return std::nullopt;

    createLabel(dlg, s.msgEnterPassword, 20, 18, 330, 20, 0, true);
    st.editPwd = createEdit(dlg, L"", 20, 44, 330, 26, 500, ES_PASSWORD);
    createButton(dlg, s.btnStartExtract, 150, 92, 96, 32, IDOK);
    createButton(dlg, s.btnCancel, 254, 92, 96, 32, IDCANCEL);

    centerOverParent(dlg, parent);
    SetFocus(st.editPwd);
    runModalLoop(dlg, parent);

    return st.accepted ? std::optional<std::wstring>(st.password) : std::nullopt;
}

void showInfoDialog(HWND parent, const ArchiveMetadata& meta, UiLanguage lang) {
    const auto& s = i18n::getStrings(lang);
    registerDialogClass(L"HZIP_InfoDlg", infoDlgProc);

    const DWORD exStyle = WS_EX_DLGMODALFRAME | (lang == UiLanguage::Arabic ? WS_EX_LAYOUTRTL : 0);
    HWND dlg = CreateWindowExW(exStyle, L"HZIP_InfoDlg", s.dlgInfoTitle,
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        0, 0, 460, 320, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!dlg) return;

    const double ratio = meta.totalSize > 0
        ? (static_cast<double>(meta.packedSize) * 100.0) / static_cast<double>(meta.totalSize)
        : 100.0;

    wchar_t body[1024]{};
    swprintf_s(body,
        L"%s %s\n\n"
        L"%s %llu / %llu\n\n"
        L"%s %s\n\n"
        L"%s %s\n\n"
        L"%s %.1f%%\n\n"
        L"%s %s   |   %s %s\n\n"
        L"%s %s   |   %s %u",
        s.infoFormat, meta.formatName.c_str(),
        s.infoFilesDirs, static_cast<unsigned long long>(meta.fileCount), static_cast<unsigned long long>(meta.dirCount),
        s.infoOriginalSize, formatByteSize(meta.totalSize).c_str(),
        s.infoPackedSize, formatByteSize(meta.packedSize).c_str(),
        s.infoRatio, ratio,
        s.infoSolid, meta.solid ? s.yesText : s.noText,
        s.infoEncrypted, meta.encrypted ? s.yesText : s.noText,
        s.infoMethod, meta.method.empty() ? L"-" : meta.method.c_str(),
        s.infoVolumes, meta.volumes
    );

    createLabel(dlg, body, 22, 18, 410, 210);
    createButton(dlg, L"OK", 344, 240, 92, 32, IDOK);

    centerOverParent(dlg, parent);
    runModalLoop(dlg, parent);
}

std::optional<SettingsDialogResult> showSettingsDialog(
    HWND parent,
    const AppSettings& current,
    bool currentFileAssoc
) {
    const auto& s = i18n::getStrings(current.language);
    registerDialogClass(L"HZIP_SettingsDlg", settingsDlgProc);

    SettingsDlgState st;
    st.result.settings = current;
    st.result.fileAssociations = currentFileAssoc;

    const DWORD exStyle = WS_EX_DLGMODALFRAME | (current.language == UiLanguage::Arabic ? WS_EX_LAYOUTRTL : 0);
    HWND dlg = CreateWindowExW(exStyle, L"HZIP_SettingsDlg", s.dlgSettingsTitle,
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        0, 0, 470, 350, parent, nullptr, GetModuleHandleW(nullptr), &st);
    if (!dlg) return std::nullopt;

    createLabel(dlg, s.lblUiLang, 22, 18, 200, 20);
    st.cmbLang = createCombo(dlg, 22, 42, 200, 120, 600);
    SendMessageW(st.cmbLang, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s.langArabic));
    SendMessageW(st.cmbLang, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(s.langEnglish));
    SendMessageW(st.cmbLang, CB_SETCURSEL, current.language == UiLanguage::English ? 1 : 0, 0);

    createLabel(dlg, s.lblDefaultThreads, 240, 18, 204, 20);
    st.cmbThreads = createCombo(dlg, 240, 42, 204, 200, 601);
    const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
    const std::wstring autoLbl = std::wstring(s.threadsAuto) + L" (" + std::to_wstring(hw) + L")";
    SendMessageW(st.cmbThreads, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(autoLbl.c_str()));
    for (unsigned t = 1; t <= hw; ++t) {
        const std::wstring ts = std::to_wstring(t);
        SendMessageW(st.cmbThreads, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(ts.c_str()));
    }
    SendMessageW(st.cmbThreads, CB_SETCURSEL, current.threadCount <= hw ? current.threadCount : 0, 0);

    createLabel(dlg, s.lblDefaultPreset, 22, 84, 422, 20);
    st.cmbPreset = createCombo(dlg, 22, 108, 422, 180, 602);
    const wchar_t* presets[] = {
        s.presetStore, s.presetUltraFastZstd, s.presetFast, s.presetNormal, s.presetUltraLzma2
    };
    for (const auto* p : presets) {
        SendMessageW(st.cmbPreset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(p));
    }
    SendMessageW(st.cmbPreset, CB_SETCURSEL, static_cast<WPARAM>(current.defaultPreset), 0);

    st.chkCtx = createCheckbox(dlg, s.chkContextMenu, 22, 158, 422, 26, 603, current.contextMenuEnabled);
    st.chkAssoc = createCheckbox(dlg, s.chkFileAssoc, 22, 192, 422, 26, 604, currentFileAssoc);

    createButton(dlg, s.btnApplySave, 224, 262, 114, 34, IDOK);
    createButton(dlg, s.btnCancel, 346, 262, 98, 34, IDCANCEL);

    centerOverParent(dlg, parent);
    runModalLoop(dlg, parent);

    return st.accepted ? std::optional<SettingsDialogResult>(st.result) : std::nullopt;
}

bool runOperationWithProgress(
    HWND parent,
    const wchar_t* title,
    UiLanguage lang,
    const std::function<void(ProgressController&, const ProgressCallbackFn&)>& workFn,
    std::wstring* outError
) {
    const auto& s = i18n::getStrings(lang);
    registerDialogClass(L"HZIP_ProgressDlg", progressDlgProc);

    auto st = std::make_unique<ProgressDlgState>();
    st->lang = lang;

    const DWORD exStyle = WS_EX_DLGMODALFRAME | (lang == UiLanguage::Arabic ? WS_EX_LAYOUTRTL : 0);
    HWND dlg = CreateWindowExW(exStyle, L"HZIP_ProgressDlg", title,
        WS_POPUP | WS_CAPTION | WS_SYSMENU,
        0, 0, 536, 304, parent, nullptr, GetModuleHandleW(nullptr), st.get());
    if (!dlg) return false;

    st->lblFile = createLabel(dlg, L"0.0%", 28, 24, 464, 22, 400, true);
    st->lblStats = createLabel(dlg, L"...", 28, 92, 464, 108, 402);
    st->btnPause = createButton(dlg, s.btnPause, 272, 222, 112, 34, 401);
    st->btnCancel = createButton(dlg, s.btnCancel, 392, 222, 104, 34, IDCANCEL);

    centerOverParent(dlg, parent);

    std::thread worker([dlg, &st, &workFn]() {
        try {
            workFn(st->controller, [dlg, &st](const ProgressSnapshot& snap) {
                {
                    std::lock_guard<std::mutex> lock(st->snapMutex);
                    st->latest = snap;
                }
                if (IsWindow(dlg)) {
                    PostMessageW(dlg, WM_APP_PROGRESS, 0, 0);
                }
            });
            st->ok = !st->controller.isCancelled();
        } catch (const std::exception& ex) {
            st->ok = false;
            int n = MultiByteToWideChar(CP_UTF8, 0, ex.what(), -1, nullptr, 0);
            if (n > 0) {
                st->errorMsg.resize(static_cast<size_t>(n) - 1);
                MultiByteToWideChar(CP_UTF8, 0, ex.what(), -1, st->errorMsg.data(), n);
            }
        }
        if (IsWindow(dlg)) {
            PostMessageW(dlg, WM_APP_DONE, 0, 0);
        }
    });

    runModalLoop(dlg, parent);
    if (worker.joinable()) {
        worker.join();
    }

    if (outError) {
        *outError = st->errorMsg;
    }
    return st->ok;
}

} // namespace hzip::ui
