#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <commctrl.h>
#include <ole2.h>
#include <shellapi.h>

#include "cli/CliRunner.hpp"
#include "core/AppSettings.hpp"
#include "core/ArchiveEngine.hpp"
#include "ui/MainWindow.hpp"

#include <string>
#include <vector>

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int nCmdShow) {
    OleInitialize(nullptr);

    INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES};
    InitCommonControlsEx(&icc);

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::wstring> args;
    if (argv) {
        args.reserve(static_cast<size_t>(argc));
        for (int i = 0; i < argc; ++i) {
            args.emplace_back(argv[i]);
        }
        LocalFree(argv);
    }

    hzip::AppSettings settings = hzip::AppSettings::load();
    hzip::ArchiveEngine engine;

    const auto launch = hzip::cli::parseAndMaybeRunCli(args, engine, settings);
    if (launch.isHeadlessCli) {
        OleUninitialize();
        return launch.exitCode;
    }

    hzip::ui::MainWindow win(engine, settings);
    if (!win.create(hInst, nCmdShow)) {
        OleUninitialize();
        return 1;
    }
    win.handleLaunchAction(launch);
    const int rc = win.runMessageLoop();

    OleUninitialize();
    return rc;
}
