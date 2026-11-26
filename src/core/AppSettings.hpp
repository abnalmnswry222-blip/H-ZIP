#pragma once

#include "ArchiveTypes.hpp"
#include <cstdint>
#include <filesystem>
#include <string>

namespace hzip {

enum class UiLanguage {
    Arabic = 0,
    English = 1
};

struct AppSettings {
    UiLanguage language = UiLanguage::Arabic;
    std::uint32_t threadCount = 0; // 0 = auto (hardware_concurrency)
    SpeedPreset defaultPreset = SpeedPreset::Normal;
    ArchiveFormat defaultFormat = ArchiveFormat::SevenZip;
    bool contextMenuEnabled = false;
    bool solidArchive = true;
    bool storeOpenFiles = true;

    static std::filesystem::path settingsFilePath();
    static AppSettings load();
    bool save() const;
};

} // namespace hzip
