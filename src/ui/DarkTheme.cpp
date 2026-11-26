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
    // DWMWA_USE_IMMERSIVE_DARK_MODE = 20 (Win11 / Win10 20H1+), fallback 19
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

    HBRUSH parentBg = theme().bgBrush;
    FillRect(hdc, &rc, parentBg);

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
