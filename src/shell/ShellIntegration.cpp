#include "ShellIntegration.hpp"
#include "../core/ArchiveEngine.hpp"
#include "../i18n/Strings.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shlobj.h>

#include <string>

namespace hzip::shell {

namespace {

std::wstring exePath() {
    wchar_t buf[MAX_PATH * 4]{};
    DWORD len = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
    return len ? std::wstring(buf, len) : L"H-ZIP.exe";
}

bool setRegStr(HKEY root, const std::wstring& subKey, const std::wstring& name, const std::wstring& value) {
    HKEY hKey = nullptr;
    LONG rc = RegCreateKeyExW(root, subKey.c_str(), 0, nullptr, REG_OPTION_NON_VOLATILE, KEY_WRITE, nullptr, &hKey, nullptr);
    if (rc != ERROR_SUCCESS) return false;
    const DWORD bytes = static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t));
    rc = RegSetValueExW(hKey, name.empty() ? nullptr : name.c_str(), 0, REG_SZ, reinterpret_cast<const BYTE*>(value.c_str()), bytes);
    RegCloseKey(hKey);
    return rc == ERROR_SUCCESS;
}

void deleteRegTree(HKEY root, const std::wstring& subKey) {
    RegDeleteTreeW(root, subKey.c_str());
}

void cleanupLegacyKeys() {
    for (HKEY root : {HKEY_CURRENT_USER, HKEY_CLASSES_ROOT}) {
        deleteRegTree(root, L"Software\\Classes\\*\\shell\\HZIP");
        deleteRegTree(root, L"Software\\Classes\\Directory\\shell\\HZIP");
        deleteRegTree(root, L"Software\\Classes\\Directory\\Background\\shell\\HZIP");
        deleteRegTree(root, L"Software\\Classes\\HZIP.ContextMenu");
        deleteRegTree(root, L"Software\\Classes\\HZIP.DirMenu");
        // Any legacy flat keys
        deleteRegTree(root, L"Software\\Classes\\*\\shell\\HZIP.ExtractHere");
        deleteRegTree(root, L"Software\\Classes\\*\\shell\\HZIP.ExtractFolder");
        deleteRegTree(root, L"Software\\Classes\\*\\shell\\HZIP.AddArchive");
        deleteRegTree(root, L"Software\\Classes\\*\\shell\\HZIP.Quick7z");
        deleteRegTree(root, L"Software\\Classes\\*\\shell\\HZIP.QuickZip");
    }
}

void writeSubCommand(
    const std::wstring& parentShellKey,
    const std::wstring& verbKey,
    const std::wstring& label,
    const std::wstring& icon,
    const std::wstring& command
) {
    const std::wstring k = parentShellKey + L"\\" + verbKey;
    setRegStr(HKEY_CURRENT_USER, k, L"MUIVerb", label);
    setRegStr(HKEY_CURRENT_USER, k, L"Icon", icon);
    setRegStr(HKEY_CURRENT_USER, k + L"\\command", L"", command);
}

} // namespace

bool ShellIntegration::isContextMenuInstalled() {
    HKEY hKey = nullptr;
    const LONG rc = RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Classes\\*\\shell\\HZIP", 0, KEY_READ, &hKey);
    if (rc == ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return true;
    }
    return false;
}

bool ShellIntegration::installContextMenu(UiLanguage) {
    const std::wstring exe = exePath();
    const std::wstring iconApp = L"\"" + exe + L"\",0";
    // Always use full Arabic UTF-16 labels for the context menu
    const auto& s = i18n::getStrings(UiLanguage::Arabic);

    // Purge any old English/legacy keys first to prevent duplicates
    cleanupLegacyKeys();

    const std::wstring menuStoreKey = L"Software\\Classes\\HZIP.ContextMenu\\shell";
    writeSubCommand(menuStoreKey, L"01ExtractHere",   s.ctxExtractHere,   iconApp, L"\"" + exe + L"\" --extract-here \"%1\"");
    writeSubCommand(menuStoreKey, L"02ExtractFolder", s.ctxExtractFolder, iconApp, L"\"" + exe + L"\" --extract-folder \"%1\"");
    writeSubCommand(menuStoreKey, L"03AddArchive",    s.ctxAddToArchive,  iconApp, L"\"" + exe + L"\" --gui-add \"%1\"");
    writeSubCommand(menuStoreKey, L"04Quick7z",       s.ctxQuick7z,       iconApp, L"\"" + exe + L"\" --quick-7z \"%1\"");
    writeSubCommand(menuStoreKey, L"05QuickZip",      s.ctxQuickZip,      iconApp, L"\"" + exe + L"\" --quick-zip \"%1\"");

    const std::wstring dirMenuKey = L"Software\\Classes\\HZIP.DirMenu\\shell";
    writeSubCommand(dirMenuKey, L"01AddArchive", s.ctxAddToArchive, iconApp, L"\"" + exe + L"\" --gui-add \"%1\"");
    writeSubCommand(dirMenuKey, L"02Quick7z",    s.ctxQuick7z,      iconApp, L"\"" + exe + L"\" --quick-7z \"%1\"");
    writeSubCommand(dirMenuKey, L"03QuickZip",   s.ctxQuickZip,     iconApp, L"\"" + exe + L"\" --quick-zip \"%1\"");

    setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\*\\shell\\HZIP", L"MUIVerb", L"H-ZIP");
    setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\*\\shell\\HZIP", L"Icon", iconApp);
    setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\*\\shell\\HZIP", L"ExtendedSubCommandsKey", L"HZIP.ContextMenu");

    setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\Directory\\shell\\HZIP", L"MUIVerb", L"H-ZIP");
    setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\Directory\\shell\\HZIP", L"Icon", iconApp);
    setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\Directory\\shell\\HZIP", L"ExtendedSubCommandsKey", L"HZIP.DirMenu");

    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    return true;
}

bool ShellIntegration::uninstallContextMenu() {
    cleanupLegacyKeys();
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    return true;
}

bool ShellIntegration::areFileAssociationsInstalled() {
    HKEY hKey = nullptr;
    const LONG rc = RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Classes\\HZIP.Archive", 0, KEY_READ, &hKey);
    if (rc == ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return true;
    }
    return false;
}

bool ShellIntegration::installFileAssociations() {
    const std::wstring exe = exePath();
    const std::wstring iconArc = L"\"" + exe + L"\",1";
    const std::wstring openCmd = L"\"" + exe + L"\" \"%1\"";

    setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\HZIP.Archive", L"", L"H-ZIP Archive");
    setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\HZIP.Archive\\DefaultIcon", L"", iconArc);
    setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\HZIP.Archive\\shell\\open\\command", L"", openCmd);

    for (const auto& ext : ArchiveEngine::supportedArchiveExtensions()) {
        setRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\" + ext, L"", L"HZIP.Archive");
    }

    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    return true;
}

bool ShellIntegration::uninstallFileAssociations() {
    for (const auto& ext : ArchiveEngine::supportedArchiveExtensions()) {
        HKEY hKey = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, (L"Software\\Classes\\" + ext).c_str(), 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
            wchar_t val[128]{};
            DWORD sz = sizeof(val);
            if (RegQueryValueExW(hKey, nullptr, nullptr, nullptr, reinterpret_cast<LPBYTE>(val), &sz) == ERROR_SUCCESS) {
                if (std::wstring(val) == L"HZIP.Archive") {
                    RegCloseKey(hKey);
                    deleteRegTree(HKEY_CURRENT_USER, L"Software\\Classes\\" + ext);
                    continue;
                }
            }
            RegCloseKey(hKey);
        }
    }
    deleteRegTree(HKEY_CURRENT_USER, L"Software\\Classes\\HZIP.Archive");
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    return true;
}

} // namespace hzip::shell
