#include "AppSettings.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shlobj.h>

#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace hzip {

namespace {

fs::path exeDirectory() {
    wchar_t buf[MAX_PATH * 4]{};
    DWORD len = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
    return len ? fs::path(std::wstring(buf, len)).parent_path() : fs::current_path();
}

std::string wideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), static_cast<int>(w.size()), out.data(), n, nullptr, nullptr);
    return out;
}

} // namespace

fs::path AppSettings::settingsFilePath() {
    // Portable mode if hzip.portable or hzip.ini exists next to H-ZIP.exe
    const fs::path exeDir = exeDirectory();
    const fs::path portableMarker = exeDir / L"hzip.portable";
    const fs::path localIni = exeDir / L"hzip.ini";
    std::error_code ec;
    if (fs::exists(portableMarker, ec) || fs::exists(localIni, ec)) {
        return localIni;
    }

    PWSTR appData = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appData)) && appData) {
        fs::path dir = fs::path(appData) / L"AlHamzaApps" / L"H-ZIP";
        CoTaskMemFree(appData);
        fs::create_directories(dir, ec);
        return dir / L"hzip.ini";
    }
    return localIni;
}

AppSettings AppSettings::load() {
    AppSettings s;
    const fs::path path = settingsFilePath();
    std::ifstream in(path);
    if (!in.is_open()) {
        return s;
    }
    std::string line;
    while (std::getline(in, line)) {
        const auto eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq);
        const std::string val = line.substr(eq + 1);
        try {
            if (key == "language") {
                s.language = (val == "en" || val == "1") ? UiLanguage::English : UiLanguage::Arabic;
            } else if (key == "threads") {
                s.threadCount = static_cast<std::uint32_t>(std::stoul(val));
            } else if (key == "preset") {
                s.defaultPreset = static_cast<SpeedPreset>(std::stoi(val));
            } else if (key == "format") {
                s.defaultFormat = static_cast<ArchiveFormat>(std::stoi(val));
            } else if (key == "context_menu") {
                s.contextMenuEnabled = (val == "1" || val == "true");
            } else if (key == "solid") {
                s.solidArchive = (val == "1" || val == "true");
            } else if (key == "store_open") {
                s.storeOpenFiles = (val == "1" || val == "true");
            }
        } catch (...) {
        }
    }
    return s;
}

bool AppSettings::save() const {
    const fs::path path = settingsFilePath();
    std::error_code ec;
    if (path.has_parent_path()) {
        fs::create_directories(path.parent_path(), ec);
    }
    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) return false;
    out << "language=" << (language == UiLanguage::English ? "en" : "ar") << "\n";
    out << "threads=" << threadCount << "\n";
    out << "preset=" << static_cast<int>(defaultPreset) << "\n";
    out << "format=" << static_cast<int>(defaultFormat) << "\n";
    out << "context_menu=" << (contextMenuEnabled ? 1 : 0) << "\n";
    out << "solid=" << (solidArchive ? 1 : 0) << "\n";
    out << "store_open=" << (storeOpenFiles ? 1 : 0) << "\n";
    out.flush();
    (void)wideToUtf8(path.wstring());
    return out.good();
}

} // namespace hzip
