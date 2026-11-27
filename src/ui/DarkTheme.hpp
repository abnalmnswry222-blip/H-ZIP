#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstdint>
#include <string>

namespace hzip::ui {

namespace colors {
inline constexpr COLORREF kBg           = RGB(18, 18, 22);     // #121216
inline constexpr COLORREF kPanel        = RGB(28, 28, 36);     // #1C1C24
inline constexpr COLORREF kPanelAlt     = RGB(22, 22, 29);     // #16161D
inline constexpr COLORREF kHover        = RGB(41, 44, 58);     // #292C3A
inline constexpr COLORREF kPressed      = RGB(52, 56, 74);     // #34384A
inline constexpr COLORREF kBorder       = RGB(46, 48, 62);     // #2E303E
inline constexpr COLORREF kAccent       = RGB(91, 140, 255);   // #5B8CFF
inline constexpr COLORREF kAccentHover  = RGB(114, 158, 255);  // #729EFF
inline constexpr COLORREF kGold         = RGB(224, 180, 84);   // #E0B454
inline constexpr COLORREF kSuccess      = RGB(62, 201, 143);   // #3EC98F
inline constexpr COLORREF kDanger       = RGB(224, 90, 109);   // #E05A6D
inline constexpr COLORREF kTextPrimary  = RGB(240, 242, 248);  // #F0F2F8
inline constexpr COLORREF kTextMuted    = RGB(154, 161, 184);  // #9AA1B8
inline constexpr COLORREF kSelection    = RGB(45, 66, 112);    // #2D4270
} // namespace colors

enum class ToolbarIconKind {
    Add,
    Extract,
    Test,
    View,
    Delete,
    Info,
    Settings
};

class ThemeResources {
public:
    ThemeResources();
    ~ThemeResources();

    HBRUSH bgBrush = nullptr;
    HBRUSH panelBrush = nullptr;
    HBRUSH inputBrush = nullptr;
    HPEN borderPen = nullptr;
    HFONT fontRegular = nullptr;
    HFONT fontBold = nullptr;
    HFONT fontTitle = nullptr;
    HFONT fontSmall = nullptr;
};

ThemeResources& theme();

void enableDarkTitleBar(HWND hwnd);
void applyDarkScrollbars(HWND hwnd);
void applyRtlLayout(HWND hwnd, bool rtl);
int dpiScale(HWND hwnd, int px);

void drawOwnerButton(const DRAWITEMSTRUCT* dis, bool isPrimary = false, bool isDanger = false);
void drawToolbarButton(const DRAWITEMSTRUCT* dis, ToolbarIconKind kind);

std::wstring formatByteSize(std::uint64_t bytes);
std::wstring formatEta(double seconds);
std::wstring formatFileTimeLocal(std::int64_t fileTimeTicks);

} // namespace hzip::ui
