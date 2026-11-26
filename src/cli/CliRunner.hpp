#pragma once

#include "../core/AppSettings.hpp"
#include "../core/ArchiveEngine.hpp"

#include <string>
#include <vector>

namespace hzip::cli {

// Returns exit code if command-line arguments represent a headless CLI invocation;
// returns -1 if GUI mode should be launched (possibly with a GUI verb like --gui-add).
struct LaunchParseResult {
    bool isHeadlessCli = false;
    int exitCode = 0;

    enum class GuiAction {
        None,
        OpenArchive,
        AddDialog,
        ExtractHere,
        ExtractFolder,
        Quick7z,
        QuickZip
    };
    GuiAction guiAction = GuiAction::None;
    std::vector<std::wstring> targetPaths;
};

LaunchParseResult parseAndMaybeRunCli(
    const std::vector<std::wstring>& args,
    ArchiveEngine& engine,
    const AppSettings& settings
);

} // namespace hzip::cli
