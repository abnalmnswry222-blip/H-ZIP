#include "DarkTheme.hpp"

#include <dwmapi.h>
#include <uxtheme.h>

#include <cstdio>

namespace hzip::ui {

ThemeResources::ThemeResources() {
    bgBrush = CreateSolidBrush(colors::kBg);
    panelBrush = CreateSolidBrush(colors::kPanel);
    inputBrush = CreateSolidBrush(colors::kPanelAlt);
    borderPen = CreatePen(PS_SOLID, 1, colors::kBorder);

    fontRegular = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    fontBold = CreateFontW(-14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    fontTitle = CreateFontW(-18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    fontSmall = CreateFontW(-12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
}

ThemeResources::~ThemeResources() {
    if (bgBrush) DeleteObject(bgBrush);
    if (panelBrush) DeleteObject(panelBrush);
    if (inputBrush) DeleteObject(inputBrush);
    if (borderPen) DeleteObject(borderPen);
    if (fontRegular) DeleteObject(fontRegular);
    if (fontBold) DeleteObject(fontBold);
    if (fontTitle) DeleteObject(fontTitle);
    if (fontSmall) DeleteObject(fontSmall);
}

ThemeResources& theme() {
    static ThemeResources inst;
    return inst;
}

void enableDarkTitleBar(HWND hwnd) {
    BOOL dark = TRUE;
    if (FAILED(DwmSetWindowAttribute(hwnd, 20, &dark, sizeof(dark)))) {
        DwmSetWindowAttribute(hwnd, 19, &dark, sizeof(dark));
    }
}

void applyDarkScrollbars(HWND hwnd) {
    SetWindowTheme(hwnd, L"DarkMode_Explorer", nullptr);
}

void applyRtlLayout(HWND hwnd, bool rtl) {
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (rtl) {
        ex |= WS_EX_LAYOUTRTL;
    } else {
        ex &= ~WS_EX_LAYOUTRTL;
    }
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex);
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
}

int dpiScale(HWND hwnd, int px) {
    UINT dpi = hwnd ? GetDpiForWindow(hwnd) : 96;
    if (dpi == 0) dpi = 96;
    return MulDiv(px, static_cast<int>(dpi), 96);
}

void drawOwnerButton(const DRAWITEMSTRUCT* dis, bool isPrimary, bool isDanger) {
    if (!dis) return;
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;

    const bool disabled = (dis->itemState & ODS_DISABLED) != 0;
    const bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    const bool focused = (dis->itemState & ODS_FOCUS) != 0;

    COLORREF fill = colors::kPanel;
    COLORREF border = colors::kBorder;
    COLORREF text = colors::kTextPrimary;

    if (isPrimary) {
        fill = pressed ? RGB(70, 114, 224) : colors::kAccent;
        border = focused ? colors::kGold : colors::kAccentHover;
        text = RGB(255, 255, 255);
    } else if (isDanger) {
        fill = pressed ? RGB(170, 60, 76) : RGB(68, 30, 38);
        border = colors::kDanger;
        text = RGB(255, 224, 228);
    } else {
        fill = pressed ? colors::kPressed : colors::kPanel;
        border = focused ? colors::kAccent : colors::kBorder;
    }

    if (disabled) {
        fill = colors::kPanelAlt;
        border = colors::kBorder;
        text = colors::kTextMuted;
    }

    FillRect(hdc, &rc, theme().bgBrush);

    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ oldBr = SelectObject(hdc, br);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, 8, 8);
    SelectObject(hdc, oldBr);
    SelectObject(hdc, oldPen);
    DeleteObject(br);
    DeleteObject(pen);

    wchar_t label[256]{};
    GetWindowTextW(dis->hwndItem, label, static_cast<int>(std::size(label)));

    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, text);
    HGDIOBJ oldFont = SelectObject(hdc, isPrimary ? theme().fontBold : theme().fontRegular);
    DrawTextW(hdc, label, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oldFont);
}

void drawToolbarButton(const DRAWITEMSTRUCT* dis, ToolbarIconKind kind) {
    if (!dis) return;
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;

    const bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    const bool focused = (dis->itemState & ODS_FOCUS) != 0;
    const bool disabled = (dis->itemState & ODS_DISABLED) != 0;

    FillRect(hdc, &rc, theme().panelBrush);

    COLORREF fill = pressed ? colors::kPressed : RGB(33, 35, 46);
    COLORREF border = focused ? colors::kAccent : colors::kBorder;
    if (disabled) {
        fill = colors::kPanelAlt;
    }

    HBRUSH cardBr = CreateSolidBrush(fill);
    HPEN cardPen = CreatePen(PS_SOLID, 1, border);
    HGDIOBJ oldBr = SelectObject(hdc, cardBr);
    HGDIOBJ oldPen = SelectObject(hdc, cardPen);
    RoundRect(hdc, rc.left + 1, rc.top + 1, rc.right - 1, rc.bottom - 1, 8, 8);
    SelectObject(hdc, oldBr);
    SelectObject(hdc, oldPen);
    DeleteObject(cardBr);
    DeleteObject(cardPen);

    const int cx = (rc.left + rc.right) / 2;
    const int cy = rc.top + 19;

    auto drawColoredRect = [&](int l, int t, int r, int b, COLORREF c, COLORREF rim) {
        HBRUSH br = CreateSolidBrush(c);
        HPEN p = CreatePen(PS_SOLID, 1, rim);
        HGDIOBJ ob = SelectObject(hdc, br);
        HGDIOBJ op = SelectObject(hdc, p);
        RoundRect(hdc, l, t, r, b, 3, 3);
        SelectObject(hdc, ob);
        SelectObject(hdc, op);
        DeleteObject(br);
        DeleteObject(p);
    };

    switch (kind) {
        case ToolbarIconKind::Add: {
            // Mini stacked books + green '+' badge
            drawColoredRect(cx - 11, cy - 10, cx + 7, cy - 4, RGB(70, 82, 118), RGB(140, 160, 210));
            drawColoredRect(cx - 11, cy - 3,  cx + 7, cy + 3, RGB(40, 62, 112), RGB(100, 145, 240));
            drawColoredRect(cx - 11, cy + 4,  cx + 7, cy + 10, RGB(34, 52, 48), RGB(90, 140, 120));
            drawColoredRect(cx + 2, cy + 1, cx + 14, cy + 13, colors::kSuccess, RGB(150, 245, 200));
            HPEN wp = CreatePen(PS_SOLID, 2, RGB(12, 22, 16));
            HGDIOBJ op = SelectObject(hdc, wp);
            MoveToEx(hdc, cx + 8, cy + 3, nullptr); LineTo(hdc, cx + 8, cy + 11);
            MoveToEx(hdc, cx + 4, cy + 7, nullptr); LineTo(hdc, cx + 12, cy + 7);
            SelectObject(hdc, op);
            DeleteObject(wp);
            break;
        }
        case ToolbarIconKind::Extract: {
            // Golden folder + upward/outward blue arrow
            drawColoredRect(cx - 12, cy - 5, cx + 12, cy + 10, colors::kGold, RGB(255, 230, 145));
            drawColoredRect(cx - 12, cy - 9, cx - 1,  cy - 4, RGB(195, 152, 62), colors::kGold);
            HPEN ap = CreatePen(PS_SOLID, 2, colors::kAccentHover);
            HGDIOBJ op = SelectObject(hdc, ap);
            MoveToEx(hdc, cx + 2, cy + 5, nullptr); LineTo(hdc, cx + 2, cy - 11);
            MoveToEx(hdc, cx - 3, cy - 6, nullptr); LineTo(hdc, cx + 2, cy - 11); LineTo(hdc, cx + 7, cy - 6);
            SelectObject(hdc, op);
            DeleteObject(ap);
            break;
        }
        case ToolbarIconKind::Test: {
            // Emerald check circle
            HBRUSH br = CreateSolidBrush(RGB(28, 72, 56));
            HPEN p = CreatePen(PS_SOLID, 2, colors::kSuccess);
            HGDIOBJ ob = SelectObject(hdc, br);
            HGDIOBJ op = SelectObject(hdc, p);
            Ellipse(hdc, cx - 11, cy - 11, cx + 11, cy + 11);
            MoveToEx(hdc, cx - 5, cy, nullptr);
            LineTo(hdc, cx - 1, cy + 5);
            LineTo(hdc, cx + 6, cy - 5);
            SelectObject(hdc, ob);
            SelectObject(hdc, op);
            DeleteObject(br);
            DeleteObject(p);
            break;
        }
        case ToolbarIconKind::View: {
            // Document + cyan magnifier
            drawColoredRect(cx - 10, cy - 11, cx + 6, cy + 10, RGB(44, 49, 66), RGB(140, 154, 190));
            HBRUSH br = CreateSolidBrush(RGB(30, 58, 92));
            HPEN p = CreatePen(PS_SOLID, 2, colors::kAccentHover);
            HGDIOBJ ob = SelectObject(hdc, br);
            HGDIOBJ op = SelectObject(hdc, p);
            Ellipse(hdc, cx - 2, cy - 4, cx + 11, cy + 9);
            MoveToEx(hdc, cx + 9, cy + 7, nullptr);
            LineTo(hdc, cx + 13, cy + 12);
            SelectObject(hdc, ob);
            SelectObject(hdc, op);
            DeleteObject(br);
            DeleteObject(p);
            break;
        }
        case ToolbarIconKind::Delete: {
            // Crimson X badge
            HBRUSH br = CreateSolidBrush(RGB(78, 28, 38));
            HPEN p = CreatePen(PS_SOLID, 2, colors::kDanger);
            HGDIOBJ ob = SelectObject(hdc, br);
            HGDIOBJ op = SelectObject(hdc, p);
            RoundRect(hdc, cx - 11, cy - 10, cx + 11, cy + 10, 5, 5);
            MoveToEx(hdc, cx - 5, cy - 5, nullptr); LineTo(hdc, cx + 5, cy + 5);
            MoveToEx(hdc, cx + 5, cy - 5, nullptr); LineTo(hdc, cx - 5, cy + 5);
            SelectObject(hdc, ob);
            SelectObject(hdc, op);
            DeleteObject(br);
            DeleteObject(p);
            break;
        }
        case ToolbarIconKind::Info: {
            // Blue 'i' circle
            HBRUSH br = CreateSolidBrush(RGB(36, 56, 102));
            HPEN p = CreatePen(PS_SOLID, 2, colors::kAccent);
            HGDIOBJ ob = SelectObject(hdc, br);
            HGDIOBJ op = SelectObject(hdc, p);
            Ellipse(hdc, cx - 11, cy - 11, cx + 11, cy + 11);
            SelectObject(hdc, ob);
            SelectObject(hdc, op);
            DeleteObject(br);
            DeleteObject(p);
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, colors::kGold);
            HGDIOBJ of = SelectObject(hdc, theme().fontBold);
            RECT ir{cx - 8, cy - 10, cx + 8, cy + 10};
            DrawTextW(hdc, L"i", 1, &ir, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(hdc, of);
            break;
        }
        case ToolbarIconKind::Settings: {
            // Silver-gold gear ring
            HBRUSH br = CreateSolidBrush(RGB(44, 48, 64));
            HPEN p = CreatePen(PS_SOLID, 3, colors::kTextMuted);
            HGDIOBJ ob = SelectObject(hdc, br);
            HGDIOBJ op = SelectObject(hdc, p);
            Ellipse(hdc, cx - 10, cy - 10, cx + 10, cy + 10);
            SelectObject(hdc, ob);
            SelectObject(hdc, op);
            DeleteObject(br);
            DeleteObject(p);
            HBRUSH ib = CreateSolidBrush(colors::kGold);
            HPEN ip = CreatePen(PS_SOLID, 1, colors::kGold);
            ob = SelectObject(hdc, ib);
            op = SelectObject(hdc, ip);
            Ellipse(hdc, cx - 4, cy - 4, cx + 4, cy + 4);
            SelectObject(hdc, ob);
            SelectObject(hdc, op);
            DeleteObject(ib);
            DeleteObject(ip);
            break;
        }
    }

    wchar_t label[128]{};
    GetWindowTextW(dis->hwndItem, label, static_cast<int>(std::size(label)));
    RECT textRc{rc.left + 2, rc.top + 33, rc.right - 2, rc.bottom - 3};
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, disabled ? colors::kTextMuted : colors::kTextPrimary);
    HGDIOBJ oldFont = SelectObject(hdc, theme().fontSmall);
    DrawTextW(hdc, label, -1, &textRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(hdc, oldFont);
}

std::wstring formatByteSize(std::uint64_t bytes) {
    static constexpr const wchar_t* kUnits[] = {L"B", L"KB", L"MB", L"GB", L"TB"};
    double val = static_cast<double>(bytes);
    size_t u = 0;
    while (val >= 1024.0 && u < 4) {
        val /= 1024.0;
        ++u;
    }
    wchar_t buf[64]{};
    if (u == 0) {
        swprintf_s(buf, L"%llu %s", static_cast<unsigned long long>(bytes), kUnits[0]);
    } else {
        swprintf_s(buf, L"%.2f %s", val, kUnits[u]);
    }
    return buf;
}

std::wstring formatEta(double seconds) {
    if (seconds <= 0.5 || seconds > 86400.0 * 7.0) {
        return L"--:--";
    }
    const auto totalSec = static_cast<long long>(seconds + 0.5);
    const long long hrs = totalSec / 3600;
    const long long mins = (totalSec % 3600) / 60;
    const long long secs = totalSec % 60;
    wchar_t buf[64]{};
    if (hrs > 0) {
        swprintf_s(buf, L"%02lld:%02lld:%02lld", hrs, mins, secs);
    } else {
        swprintf_s(buf, L"%02lld:%02lld", mins, secs);
    }
    return buf;
}

std::wstring formatFileTimeLocal(std::int64_t fileTimeTicks) {
    if (fileTimeTicks <= 0) return L"";
    FILETIME ft{};
    ULARGE_INTEGER uli;
    uli.QuadPart = static_cast<ULONGLONG>(fileTimeTicks);
    ft.dwLowDateTime = uli.LowPart;
    ft.dwHighDateTime = uli.HighPart;

    FILETIME localFt{};
    SYSTEMTIME st{};
    if (!FileTimeToLocalFileTime(&ft, &localFt) || !FileTimeToSystemTime(&localFt, &st)) {
        return L"";
    }
    wchar_t buf[64]{};
    swprintf_s(buf, L"%04u-%02u-%02u %02u:%02u",
               st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    return buf;
}

} // namespace hzip::ui
