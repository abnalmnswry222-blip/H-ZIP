#include "CliRunner.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <iomanip>
#include <iostream>

namespace fs = std::filesystem;

namespace hzip::cli {

namespace {

std::wstring toLower(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) {
        return static_cast<wchar_t>(std::towlower(c));
    });
    return s;
}

std::uint64_t parseSizeBytes(const std::wstring& val) {
    if (val.empty()) return 0;
    std::wstring numPart;
    wchar_t unit = L'm';
    for (wchar_t ch : val) {
        if (std::iswdigit(ch)) {
            numPart.push_back(ch);
        } else {
            unit = static_cast<wchar_t>(std::towlower(ch));
            break;
        }
    }
    if (numPart.empty()) return 0;
    const std::uint64_t n = std::stoull(numPart);
    switch (unit) {
        case L'b': return n;
        case L'k': return n * 1024ULL;
        case L'm': return n * 1024ULL * 1024ULL;
        case L'g': return n * 1024ULL * 1024ULL * 1024ULL;
        default:   return n * 1024ULL * 1024ULL;
    }
}

ArchiveFormat parseFormatArg(const std::wstring& s) {
    const std::wstring l = toLower(s);
    if (l == L"7z") return ArchiveFormat::SevenZip;
    if (l == L"zip") return ArchiveFormat::Zip;
    if (l == L"tar") return ArchiveFormat::Tar;
    if (l == L"gz" || l == L"gzip") return ArchiveFormat::GZip;
    if (l == L"bz2" || l == L"bzip2") return ArchiveFormat::BZip2;
    if (l == L"xz") return ArchiveFormat::Xz;
    if (l == L"zst" || l == L"zstd") return ArchiveFormat::Zstd;
    if (l == L"wim") return ArchiveFormat::Wim;
    return ArchiveFormat::Auto;
}

SpeedPreset parsePresetArg(const std::wstring& s) {
    const std::wstring l = toLower(s);
    if (l == L"0" || l == L"store") return SpeedPreset::Store;
    if (l == L"1" || l == L"zstd" || l == L"ultra-zstd") return SpeedPreset::UltraFastZstd;
    if (l == L"3" || l == L"fast") return SpeedPreset::Fast;
    if (l == L"5" || l == L"normal") return SpeedPreset::Normal;
    if (l == L"9" || l == L"ultra" || l == L"lzma2") return SpeedPreset::UltraLzma2;
    return SpeedPreset::Normal;
}

void attachParentConsoleIfNeeded() {
    if (GetConsoleWindow() == nullptr) {
        if (AttachConsole(ATTACH_PARENT_PROCESS)) {
            FILE* fp = nullptr;
            freopen_s(&fp, "CONOUT$", "w", stdout);
            freopen_s(&fp, "CONOUT$", "w", stderr);
        }
    }
}

void printHelp() {
    std::wcout
        << L"H-ZIP v1.0.0 — AlHamza Apps (تطبيقات الحمزه)\n"
        << L"Usage:\n"
        << L"  H-ZIP.exe <command> [switches] <archive> [files...]\n\n"
        << L"Commands:\n"
        << L"  a | add      Create or add files to archive\n"
        << L"  x | extract  Extract archive with full paths\n"
        << L"  t | test     Test archive integrity\n"
        << L"  l | list     List archive contents\n"
        << L"  --help       Show this help\n\n"
        << L"Switches:\n"
        << L"  -t<fmt>      Format: 7z, zip, tar, gz, bz2, xz, zst, wim\n"
        << L"  -mx=<mode>   Speed: store, ultra-zstd, fast, normal, ultra (or 0/1/3/5/9)\n"
        << L"  -mmt=<n>     CPU threads (0 = all cores)\n"
        << L"  -p<pwd>      AES-256 Password\n"
        << L"  -mhe         Encrypt file names (7z)\n"
        << L"  -v<size>     Split volumes (e.g. -v100m, -v1g)\n"
        << L"  -o<dir>      Output directory for extraction\n";
}

} // namespace

LaunchParseResult parseAndMaybeRunCli(
    const std::vector<std::wstring>& args,
    ArchiveEngine& engine,
    const AppSettings& settings
) {
    LaunchParseResult res;
    if (args.size() <= 1) {
        return res;
    }

    const std::wstring cmd = toLower(args[1]);

    // GUI shell-integration verbs
    if (cmd == L"--gui-add" || cmd == L"--extract-here" || cmd == L"--extract-folder" ||
        cmd == L"--quick-7z" || cmd == L"--quick-zip") {
        for (size_t i = 2; i < args.size(); ++i) {
            res.targetPaths.push_back(args[i]);
        }
        if (cmd == L"--gui-add") res.guiAction = LaunchParseResult::GuiAction::AddDialog;
        else if (cmd == L"--extract-here") res.guiAction = LaunchParseResult::GuiAction::ExtractHere;
        else if (cmd == L"--extract-folder") res.guiAction = LaunchParseResult::GuiAction::ExtractFolder;
        else if (cmd == L"--quick-7z") res.guiAction = LaunchParseResult::GuiAction::Quick7z;
        else if (cmd == L"--quick-zip") res.guiAction = LaunchParseResult::GuiAction::QuickZip;
        return res;
    }

    const bool isCliCmd = (cmd == L"a" || cmd == L"add" || cmd == L"x" || cmd == L"extract" ||
                           cmd == L"t" || cmd == L"test" || cmd == L"l" || cmd == L"list" ||
                           cmd == L"-h" || cmd == L"--help" || cmd == L"/?");

    if (!isCliCmd) {
        // Treat argument as archive path to open in GUI
        res.guiAction = LaunchParseResult::GuiAction::OpenArchive;
        for (size_t i = 1; i < args.size(); ++i) {
            res.targetPaths.push_back(args[i]);
        }
        return res;
    }

    res.isHeadlessCli = true;
    attachParentConsoleIfNeeded();

    if (cmd == L"-h" || cmd == L"--help" || cmd == L"/?") {
        printHelp();
        res.exitCode = 0;
        return res;
    }

    if (!engine.isReady()) {
        std::wcerr << L"[H-ZIP] Error: 7z.dll not loaded: " << engine.initError() << L"\n";
        res.exitCode = 2;
        return res;
    }

    CompressionOptions opts;
    opts.format = ArchiveFormat::Auto;
    opts.preset = settings.defaultPreset;
    opts.threads = settings.threadCount;

    std::wstring outDir = L".";
    std::vector<std::wstring> positionals;

    for (size_t i = 2; i < args.size(); ++i) {
        const std::wstring& a = args[i];
        const std::wstring al = toLower(a);
        if (al.rfind(L"-t", 0) == 0) {
            opts.format = parseFormatArg(a.substr(2));
        } else if (al.rfind(L"-mx=", 0) == 0) {
            opts.preset = parsePresetArg(a.substr(4));
        } else if (al.rfind(L"-mx", 0) == 0 && a.size() > 3) {
            opts.preset = parsePresetArg(a.substr(3));
        } else if (al.rfind(L"-mmt=", 0) == 0) {
            opts.threads = static_cast<std::uint32_t>(std::stoul(a.substr(5)));
        } else if (al.rfind(L"-p", 0) == 0) {
            opts.password = a.substr(2);
        } else if (al == L"-mhe" || al == L"-mhe=on") {
            opts.encryptHeaders = true;
        } else if (al.rfind(L"-v", 0) == 0) {
            opts.volumeSizeBytes = parseSizeBytes(a.substr(2));
        } else if (al.rfind(L"-o", 0) == 0) {
            outDir = a.substr(2);
        } else {
            positionals.push_back(a);
        }
    }

    if (positionals.empty()) {
        printHelp();
        res.exitCode = 1;
        return res;
    }

    const fs::path archivePath = positionals[0];
    ProgressController ctrl;
    auto progressPrinter = [](const ProgressSnapshot& snap) {
        if (snap.totalBytes > 0) {
            const double pct = std::min(100.0, (static_cast<double>(snap.processedBytes) * 100.0) / snap.totalBytes);
            std::wcout << L"\r[" << std::fixed << std::setprecision(1) << pct << L"%] "
                       << snap.speedMBps << L" MB/s | Threads: " << snap.threadsUsed << L"   " << std::flush;
        }
    };

    try {
        if (cmd == L"a" || cmd == L"add") {
            if (positionals.size() < 2) {
                std::wcerr << L"[H-ZIP] Error: No input files specified.\n";
                res.exitCode = 1;
                return res;
            }
            std::vector<fs::path> sources;
            for (size_t i = 1; i < positionals.size(); ++i) {
                sources.emplace_back(positionals[i]);
            }
            engine.compress(sources, archivePath, opts, &ctrl, progressPrinter);
            std::wcout << L"\n[H-ZIP] Compressed successfully: " << archivePath.wstring() << L"\n";
        } else if (cmd == L"x" || cmd == L"extract") {
            engine.extract(archivePath, outDir, opts.password, {}, opts.threads, &ctrl, progressPrinter);
            std::wcout << L"\n[H-ZIP] Extracted successfully to: " << outDir << L"\n";
        } else if (cmd == L"t" || cmd == L"test") {
            engine.testArchive(archivePath, opts.password, opts.threads, &ctrl, progressPrinter);
            std::wcout << L"\n[H-ZIP] Test OK: " << archivePath.wstring() << L"\n";
        } else if (cmd == L"l" || cmd == L"list") {
            auto listing = engine.listArchive(archivePath, opts.password);
            std::wcout << L"Archive: " << listing.metadata.archivePath << L" (" << listing.metadata.formatName << L")\n";
            std::wcout << L"Items: " << listing.metadata.itemCount << L" | Original: "
                       << listing.metadata.totalSize << L" B | Packed: " << listing.metadata.packedSize << L" B\n";
            for (const auto& item : listing.items) {
                std::wcout << (item.isDir ? L"[DIR]  " : L"[FILE] ")
                           << std::setw(12) << item.size << L"  " << item.path << L"\n";
            }
        }
        res.exitCode = 0;
    } catch (const std::exception& ex) {
        std::cerr << "\n[H-ZIP] Failed: " << ex.what() << "\n";
        res.exitCode = 1;
    }

    return res;
}

} // namespace hzip::cli
