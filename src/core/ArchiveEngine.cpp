#include "ArchiveEngine.hpp"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <bit7z/bit7z.hpp>
#include <bit7z/bitarchiveeditor.hpp>
#include <bit7z/bitarchivereader.hpp>
#include <bit7z/bitarchivewriter.hpp>
#include <bit7z/bitcompressionlevel.hpp>
#include <bit7z/bitcompressionmethod.hpp>
#include <bit7z/bitexception.hpp>
#include <bit7z/bitformat.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cwctype>
#include <filesystem>
#include <mutex>
#include <stdexcept>

namespace fs = std::filesystem;

namespace hzip {

namespace {

// 7-Zip-zstd exposes format ID 0x0E as bidirectional (encode + decode) for .zst
const bit7z::BitInOutFormat kZstdInOutFormat(
    0x0E,
    BIT7Z_STRING(".zst"),
    bit7z::BitCompressionMethod::Copy,
    bit7z::FormatFeatures::CompressionLevel
);

std::wstring toLower(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t ch) {
        return static_cast<wchar_t>(std::towlower(ch));
    });
    return s;
}

std::wstring utf8ToWide(const std::string& str) {
    if (str.empty()) return {};
    int needed = MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), nullptr, 0);
    if (needed <= 0) {
        return std::wstring(str.begin(), str.end());
    }
    std::wstring out(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), out.data(), needed);
    return out;
}

std::wstring executableDir() {
    wchar_t buf[MAX_PATH * 4]{};
    DWORD len = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
    if (len == 0) return L".";
    return fs::path(std::wstring(buf, len)).parent_path().wstring();
}

std::wstring findBest7zDll(const std::wstring& customPath) {
    if (!customPath.empty() && fs::exists(customPath)) {
        return customPath;
    }
    const fs::path exeDir = executableDir();
    const std::vector<fs::path> candidates = {
        exeDir / L"7z.dll",
        exeDir / L"codecs" / L"7z.dll",
        exeDir / L"bin" / L"7z.dll",
        fs::current_path() / L"7z.dll",
        fs::path(L"C:\\Program Files\\7-Zip-Zstandard\\7z.dll"),
        fs::path(L"C:\\Program Files\\7-Zip\\7z.dll"),
    };
    for (const auto& c : candidates) {
        std::error_code ec;
        if (fs::exists(c, ec) && fs::is_regular_file(c, ec)) {
            return c.wstring();
        }
    }
    return L"7z.dll";
}

struct ProgressStateTracker {
    using Clock = std::chrono::steady_clock;

    Clock::time_point startTime = Clock::now();
    Clock::time_point lastEmitTime = Clock::now();
    Clock::time_point pausedAccumStart{};
    std::chrono::nanoseconds totalPausedTime{0};

    std::atomic<std::uint64_t> totalBytes{0};
    std::atomic<std::uint64_t> processedBytes{0};
    std::atomic<std::uint64_t> outBytes{0};
    std::uint32_t threadsUsed = 1;

    std::mutex fileMutex;
    std::wstring currentFile;

    ProgressController* controller = nullptr;
    ProgressCallbackFn callback;

    ProgressSnapshot buildSnapshot(bool completed, bool success, const std::wstring& errorMsg = L"") {
        ProgressSnapshot snap;
        const std::uint64_t tot = totalBytes.load(std::memory_order_relaxed);
        const std::uint64_t proc = processedBytes.load(std::memory_order_relaxed);
        const std::uint64_t out = outBytes.load(std::memory_order_relaxed);

        snap.totalBytes = tot;
        snap.processedBytes = proc;
        snap.compressedBytes = out;
        snap.threadsUsed = threadsUsed;
        snap.paused = controller ? controller->isPaused() : false;
        snap.cancelled = controller ? controller->isCancelled() : false;
        snap.completed = completed;
        snap.success = success;
        snap.errorMessage = errorMsg;

        {
            std::lock_guard<std::mutex> lock(fileMutex);
            snap.currentFile = currentFile;
        }

        const auto now = Clock::now();
        const double elapsedSec = std::chrono::duration<double>(now - startTime - totalPausedTime).count();
        if (elapsedSec > 0.05 && proc > 0) {
            snap.speedMBps = (static_cast<double>(proc) / (1024.0 * 1024.0)) / elapsedSec;
            if (tot > proc && snap.speedMBps > 0.001) {
                const double remMB = static_cast<double>(tot - proc) / (1024.0 * 1024.0);
                snap.etaSeconds = remMB / snap.speedMBps;
            }
        }
        if (proc > 0 && out > 0) {
            snap.ratioPercent = (static_cast<double>(out) * 100.0) / static_cast<double>(proc);
        } else if (tot > 0 && out > 0) {
            snap.ratioPercent = (static_cast<double>(out) * 100.0) / static_cast<double>(tot);
        }
        return snap;
    }

    void emit(bool force = false, bool completed = false, bool success = false, const std::wstring& err = L"") {
        if (!callback) return;
        const auto now = Clock::now();
        if (!force && (now - lastEmitTime) < std::chrono::milliseconds(50)) {
            return;
        }
        lastEmitTime = now;
        callback(buildSnapshot(completed, success, err));
    }

    void bindTo(bit7z::BitAbstractArchiveHandler& handler) {
        handler.setTotalCallback([this](std::uint64_t total) {
            totalBytes.store(total, std::memory_order_relaxed);
            emit(true);
        });
        handler.setRatioCallback([this](std::uint64_t inputSize, std::uint64_t outputSize) {
            if (inputSize > 0) {
                processedBytes.store(std::max(processedBytes.load(), inputSize), std::memory_order_relaxed);
            }
            if (outputSize > 0) {
                outBytes.store(outputSize, std::memory_order_relaxed);
            }
        });
        handler.setFileCallback([this](const bit7z::tstring& file) {
            {
                std::lock_guard<std::mutex> lock(fileMutex);
                currentFile = file;
            }
            emit(false);
        });
        handler.setProgressCallback([this](std::uint64_t processed) -> bool {
            processedBytes.store(processed, std::memory_order_relaxed);
            if (controller && controller->isPaused()) {
                pausedAccumStart = Clock::now();
                emit(true);
                const bool ok = controller->waitIfPaused();
                totalPausedTime += Clock::now() - pausedAccumStart;
                emit(true);
                if (!ok) return false;
            } else if (controller && controller->isCancelled()) {
                return false;
            }
            emit(false);
            return true;
        });
    }
};

void configureWriterOptions(
    bit7z::BitAbstractArchiveCreator& writer,
    ArchiveFormat fmt,
    const CompressionOptions& opt,
    std::uint32_t threadsUsed
) {
    writer.setThreadsCount(threadsUsed);
    writer.setStoreOpenFiles(opt.storeOpenFiles);

    if (fmt == ArchiveFormat::SevenZip) {
        writer.setSolidMode(opt.solidMode && opt.preset != SpeedPreset::Store);
    }

    if (opt.volumeSizeBytes > 0) {
        writer.setVolumeSize(opt.volumeSizeBytes);
    }

    if (!opt.password.empty()) {
        if (fmt == ArchiveFormat::SevenZip) {
            writer.setPassword(
                opt.password,
                opt.encryptHeaders ? bit7z::EncryptionScope::DataAndHeaders : bit7z::EncryptionScope::DataOnly
            );
        } else if (fmt == ArchiveFormat::Zip) {
            writer.setPassword(opt.password);
            writer.setFormatProperty(L"em", std::wstring(L"AES256"));
        }
    }

    // Streaming / memory dictionary tuning and speed presets
    switch (opt.preset) {
        case SpeedPreset::Store:
            writer.setCompressionLevel(bit7z::BitCompressionLevel::None);
            if (fmt == ArchiveFormat::SevenZip || fmt == ArchiveFormat::Zip) {
                writer.setCompressionMethod(bit7z::BitCompressionMethod::Copy);
            }
            break;

        case SpeedPreset::UltraFastZstd:
            if (fmt == ArchiveFormat::Zstd) {
                writer.setCompressionLevel(bit7z::BitCompressionLevel::Fast);
            } else if (fmt == ArchiveFormat::SevenZip) {
                writer.setCompressionLevel(bit7z::BitCompressionLevel::Fast);
                // 7-Zip-zstd registers "ZSTD" as a 7z codec method
                writer.setFormatProperty(L"0", std::wstring(L"ZSTD"));
            } else if (fmt == ArchiveFormat::Zip) {
                writer.setCompressionLevel(bit7z::BitCompressionLevel::Fastest);
                writer.setCompressionMethod(bit7z::BitCompressionMethod::Deflate);
            } else {
                writer.setCompressionLevel(bit7z::BitCompressionLevel::Fastest);
            }
            break;

        case SpeedPreset::Fast:
            writer.setCompressionLevel(bit7z::BitCompressionLevel::Fast);
            if (fmt == ArchiveFormat::SevenZip) {
                writer.setCompressionMethod(bit7z::BitCompressionMethod::Lzma2);
                writer.setDictionarySize((opt.dictionaryMB > 0 ? opt.dictionaryMB : 4u) * 1024u * 1024u);
            }
            break;

        case SpeedPreset::Normal:
            writer.setCompressionLevel(bit7z::BitCompressionLevel::Normal);
            if (fmt == ArchiveFormat::SevenZip) {
                writer.setCompressionMethod(bit7z::BitCompressionMethod::Lzma2);
                writer.setDictionarySize((opt.dictionaryMB > 0 ? opt.dictionaryMB : 16u) * 1024u * 1024u);
            }
            break;

        case SpeedPreset::UltraLzma2:
            writer.setCompressionLevel(bit7z::BitCompressionLevel::Ultra);
            if (fmt == ArchiveFormat::SevenZip) {
                writer.setCompressionMethod(bit7z::BitCompressionMethod::Lzma2);
                // Large 64 MB dictionary for ultra ratio while keeping multi-threaded speed
                writer.setDictionarySize((opt.dictionaryMB > 0 ? opt.dictionaryMB : 64u) * 1024u * 1024u);
                writer.setWordSize(64);
            } else if (fmt == ArchiveFormat::Xz) {
                writer.setCompressionMethod(bit7z::BitCompressionMethod::Lzma2);
            } else if (fmt == ArchiveFormat::Zip) {
                writer.setCompressionMethod(bit7z::BitCompressionMethod::Deflate);
            }
            break;
    }
}

void addSourcesToWriter(
    bit7z::BitOutputArchive& writer,
    const std::vector<fs::path>& sources
) {
    for (const auto& src : sources) {
        std::error_code ec;
        if (fs::is_directory(src, ec)) {
            writer.addDirectory(src.wstring());
        } else if (fs::exists(src, ec)) {
            writer.addFile(src.wstring());
        }
    }
}

} // namespace

ArchiveEngine::ArchiveEngine(const std::wstring& customDllPath) {
    m_dllPath = findBest7zDll(customDllPath);
    try {
        m_lib = std::make_unique<bit7z::Bit7zLibrary>(m_dllPath);
        try {
            m_lib->useLargePages();
        } catch (...) {
            // SeLockMemoryPrivilege may not be enabled for standard user accounts; safe to ignore.
        }
    } catch (const bit7z::BitException& ex) {
        m_initError = utf8ToWide(ex.what());
    } catch (const std::exception& ex) {
        m_initError = utf8ToWide(ex.what());
    }
}

ArchiveEngine::~ArchiveEngine() = default;

bool ArchiveEngine::isReady() const noexcept {
    return m_lib != nullptr;
}

const std::wstring& ArchiveEngine::loadedDllPath() const noexcept {
    return m_dllPath;
}

const std::wstring& ArchiveEngine::initError() const noexcept {
    return m_initError;
}

const bit7z::BitInFormat& ArchiveEngine::toInFormat(ArchiveFormat fmt) {
    switch (fmt) {
        case ArchiveFormat::SevenZip: return bit7z::BitFormat::SevenZip;
        case ArchiveFormat::Zip:      return bit7z::BitFormat::Zip;
        case ArchiveFormat::Tar:      return bit7z::BitFormat::Tar;
        case ArchiveFormat::GZip:     return bit7z::BitFormat::GZip;
        case ArchiveFormat::BZip2:    return bit7z::BitFormat::BZip2;
        case ArchiveFormat::Xz:       return bit7z::BitFormat::Xz;
        case ArchiveFormat::Zstd:     return kZstdInOutFormat;
        case ArchiveFormat::Wim:      return bit7z::BitFormat::Wim;
        case ArchiveFormat::Rar:      return bit7z::BitFormat::Rar;
        case ArchiveFormat::Rar5:     return bit7z::BitFormat::Rar5;
        case ArchiveFormat::Iso:      return bit7z::BitFormat::Iso;
        case ArchiveFormat::Cab:      return bit7z::BitFormat::Cab;
        case ArchiveFormat::Dmg:      return bit7z::BitFormat::Dmg;
        case ArchiveFormat::Deb:      return bit7z::BitFormat::Deb;
        case ArchiveFormat::Rpm:      return bit7z::BitFormat::Rpm;
        case ArchiveFormat::Nsis:     return bit7z::BitFormat::Nsis;
        case ArchiveFormat::Arj:      return bit7z::BitFormat::Arj;
        case ArchiveFormat::Lzh:      return bit7z::BitFormat::Lzh;
        case ArchiveFormat::Cpio:     return bit7z::BitFormat::Cpio;
        case ArchiveFormat::Lzma:     return bit7z::BitFormat::Lzma;
        case ArchiveFormat::Auto:
        default:                      return bit7z::BitFormat::Auto;
    }
}

const bit7z::BitInOutFormat& ArchiveEngine::toInOutFormat(ArchiveFormat fmt) {
    switch (fmt) {
        case ArchiveFormat::SevenZip: return bit7z::BitFormat::SevenZip;
        case ArchiveFormat::Zip:      return bit7z::BitFormat::Zip;
        case ArchiveFormat::Tar:      return bit7z::BitFormat::Tar;
        case ArchiveFormat::GZip:     return bit7z::BitFormat::GZip;
        case ArchiveFormat::BZip2:    return bit7z::BitFormat::BZip2;
        case ArchiveFormat::Xz:       return bit7z::BitFormat::Xz;
        case ArchiveFormat::Zstd:     return kZstdInOutFormat;
        case ArchiveFormat::Wim:      return bit7z::BitFormat::Wim;
        default:
            throw std::runtime_error("Selected format does not support archive creation.");
    }
}

ArchiveFormat ArchiveEngine::detectFormatFromPath(const fs::path& p) {
    const std::wstring name = toLower(p.filename().wstring());
    if (name.ends_with(L".7z")) return ArchiveFormat::SevenZip;
    if (name.ends_with(L".zip") || name.ends_with(L".zipx")) return ArchiveFormat::Zip;
    if (name.ends_with(L".tar")) return ArchiveFormat::Tar;
    if (name.ends_with(L".gz") || name.ends_with(L".tgz")) return ArchiveFormat::GZip;
    if (name.ends_with(L".bz2") || name.ends_with(L".tbz2") || name.ends_with(L".tbz")) return ArchiveFormat::BZip2;
    if (name.ends_with(L".xz") || name.ends_with(L".txz")) return ArchiveFormat::Xz;
    if (name.ends_with(L".zst") || name.ends_with(L".zstd") || name.ends_with(L".tzst")) return ArchiveFormat::Zstd;
    if (name.ends_with(L".wim") || name.ends_with(L".esd")) return ArchiveFormat::Wim;
    if (name.ends_with(L".rar")) return ArchiveFormat::Auto; // auto-distinguishes RAR vs RAR5
    if (name.ends_with(L".iso")) return ArchiveFormat::Iso;
    if (name.ends_with(L".cab")) return ArchiveFormat::Cab;
    if (name.ends_with(L".dmg")) return ArchiveFormat::Dmg;
    if (name.ends_with(L".deb")) return ArchiveFormat::Deb;
    if (name.ends_with(L".rpm")) return ArchiveFormat::Rpm;
    if (name.ends_with(L".nsis")) return ArchiveFormat::Nsis;
    if (name.ends_with(L".arj")) return ArchiveFormat::Arj;
    if (name.ends_with(L".lzh") || name.ends_with(L".lha")) return ArchiveFormat::Lzh;
    if (name.ends_with(L".cpio")) return ArchiveFormat::Cpio;
    if (name.ends_with(L".lzma")) return ArchiveFormat::Lzma;
    return ArchiveFormat::Auto;
}

std::wstring ArchiveEngine::formatDisplayName(ArchiveFormat fmt) {
    switch (fmt) {
        case ArchiveFormat::SevenZip: return L"7z";
        case ArchiveFormat::Zip:      return L"ZIP";
        case ArchiveFormat::Tar:      return L"TAR";
        case ArchiveFormat::GZip:     return L"GZIP";
        case ArchiveFormat::BZip2:    return L"BZIP2";
        case ArchiveFormat::Xz:       return L"XZ";
        case ArchiveFormat::Zstd:     return L"ZSTD";
        case ArchiveFormat::Wim:      return L"WIM";
        case ArchiveFormat::Rar:      return L"RAR";
        case ArchiveFormat::Rar5:     return L"RAR5";
        case ArchiveFormat::Iso:      return L"ISO";
        case ArchiveFormat::Cab:      return L"CAB";
        case ArchiveFormat::Dmg:      return L"DMG";
        case ArchiveFormat::Deb:      return L"DEB";
        case ArchiveFormat::Rpm:      return L"RPM";
        case ArchiveFormat::Nsis:     return L"NSIS";
        case ArchiveFormat::Arj:      return L"ARJ";
        case ArchiveFormat::Lzh:      return L"LZH";
        case ArchiveFormat::Cpio:     return L"CPIO";
        case ArchiveFormat::Lzma:     return L"LZMA";
        default:                      return L"AUTO";
    }
}

std::vector<std::wstring> ArchiveEngine::supportedArchiveExtensions() {
    return {
        L".7z", L".zip", L".rar", L".tar", L".gz", L".tgz", L".bz2", L".tbz2",
        L".xz", L".txz", L".zst", L".zstd", L".tzst", L".wim", L".iso", L".cab",
        L".dmg", L".deb", L".rpm", L".arj", L".lzh", L".lha", L".cpio", L".lzma"
    };
}

ArchiveListingResult ArchiveEngine::listArchive(
    const fs::path& archivePath,
    const std::wstring& password
) const {
    if (!m_lib) {
        throw std::runtime_error("7z.dll is not loaded.");
    }
    ArchiveListingResult result;
    result.metadata.archivePath = archivePath.wstring();

    std::error_code ec;
    if (fs::exists(archivePath, ec)) {
        result.metadata.physicalFileSize = fs::file_size(archivePath, ec);
    }

    bit7z::BitArchiveReader reader(*m_lib, archivePath.wstring(), bit7z::BitFormat::Auto, password);

    const auto& fmt = reader.detectedFormat();
    if (fmt == bit7z::BitFormat::SevenZip) result.metadata.formatName = L"7z";
    else if (fmt == bit7z::BitFormat::Zip) result.metadata.formatName = L"ZIP";
    else if (fmt == bit7z::BitFormat::Rar5) result.metadata.formatName = L"RAR5";
    else if (fmt == bit7z::BitFormat::Rar) result.metadata.formatName = L"RAR";
    else if (fmt == bit7z::BitFormat::Tar) result.metadata.formatName = L"TAR";
    else if (fmt == bit7z::BitFormat::GZip) result.metadata.formatName = L"GZIP";
    else if (fmt == bit7z::BitFormat::BZip2) result.metadata.formatName = L"BZIP2";
    else if (fmt == bit7z::BitFormat::Xz) result.metadata.formatName = L"XZ";
    else if (fmt == kZstdInOutFormat) result.metadata.formatName = L"ZSTD";
    else if (fmt == bit7z::BitFormat::Wim) result.metadata.formatName = L"WIM";
    else if (fmt == bit7z::BitFormat::Iso) result.metadata.formatName = L"ISO";
    else if (fmt == bit7z::BitFormat::Cab) result.metadata.formatName = L"CAB";
    else if (fmt == bit7z::BitFormat::Dmg) result.metadata.formatName = L"DMG";
    else if (fmt == bit7z::BitFormat::Deb) result.metadata.formatName = L"DEB";
    else if (fmt == bit7z::BitFormat::Rpm) result.metadata.formatName = L"RPM";
    else if (fmt == bit7z::BitFormat::Nsis) result.metadata.formatName = L"NSIS";
    else if (fmt == bit7z::BitFormat::Arj) result.metadata.formatName = L"ARJ";
    else if (fmt == bit7z::BitFormat::Lzh) result.metadata.formatName = L"LZH";
    else if (fmt == bit7z::BitFormat::Cpio) result.metadata.formatName = L"CPIO";
    else if (fmt == bit7z::BitFormat::Lzma) result.metadata.formatName = L"LZMA";
    else result.metadata.formatName = L"Archive";

    auto propSolid = reader.archiveProperty(bit7z::BitProperty::Solid);
    if (propSolid.isBool()) result.metadata.solid = propSolid.getBool();

    auto propMethod = reader.archiveProperty(bit7z::BitProperty::Method);
    if (propMethod.isString()) result.metadata.method = propMethod.getString();

    auto propVols = reader.archiveProperty(bit7z::BitProperty::NumVolumes);
    if (propVols.isUInt32()) result.metadata.volumes = propVols.getUInt32();

    const auto items = reader.items();
    result.items.reserve(items.size());
    result.metadata.itemCount = items.size();

    for (const auto& item : items) {
        ArchiveItemEntry entry;
        entry.index = item.index();
        entry.path = item.path();
        entry.name = item.name();
        entry.isDir = item.isDir();
        entry.encrypted = item.isEncrypted();
        entry.size = item.size();
        entry.packedSize = item.packSize();
        entry.crc = item.crc();

        const auto& props = item.itemProperties();
        if (auto it = props.find(bit7z::BitProperty::Method); it != props.end() && it->second.isString()) {
            entry.method = it->second.getString();
        }
        if (auto it = props.find(bit7z::BitProperty::MTime); it != props.end() && it->second.isFileTime()) {
            const FILETIME ft = it->second.getFileTime();
            ULARGE_INTEGER uli;
            uli.LowPart = ft.dwLowDateTime;
            uli.HighPart = ft.dwHighDateTime;
            entry.mtimeFileTime = static_cast<std::int64_t>(uli.QuadPart);
        }

        if (entry.encrypted) {
            result.metadata.encrypted = true;
        }
        if (entry.isDir) {
            ++result.metadata.dirCount;
        } else {
            ++result.metadata.fileCount;
            result.metadata.totalSize += entry.size;
            result.metadata.packedSize += entry.packedSize;
        }
        if (result.metadata.method.empty() && !entry.method.empty()) {
            result.metadata.method = entry.method;
        }
        result.items.push_back(std::move(entry));
    }

    if (result.metadata.packedSize == 0) {
        result.metadata.packedSize = result.metadata.physicalFileSize;
    }
    return result;
}

void ArchiveEngine::extract(
    const fs::path& archivePath,
    const fs::path& outputDir,
    const std::wstring& password,
    const std::vector<std::uint32_t>& itemIndices,
    std::uint32_t threads,
    ProgressController* controller,
    const ProgressCallbackFn& onProgress
) const {
    if (!m_lib) {
        throw std::runtime_error("7z.dll is not loaded.");
    }
    if (controller) controller->reset();

    ProgressStateTracker tracker;
    tracker.threadsUsed = resolveThreadCount(threads);
    tracker.controller = controller;
    tracker.callback = onProgress;

    try {
        std::error_code ec;
        fs::create_directories(outputDir, ec);

        bit7z::BitArchiveReader reader(*m_lib, archivePath.wstring(), bit7z::BitFormat::Auto, password);
        reader.setOverwriteMode(bit7z::OverwriteMode::Overwrite);
        reader.useFormatProperty(L"mt", tracker.threadsUsed);
        tracker.bindTo(reader);

        if (itemIndices.empty()) {
            reader.extractTo(outputDir.wstring());
        } else {
            reader.extractTo(outputDir.wstring(), itemIndices);
        }
        tracker.emit(true, true, true);
    } catch (const bit7z::BitException& ex) {
        const std::wstring msg = utf8ToWide(ex.what());
        tracker.emit(true, true, false, msg);
        throw;
    }
}

void ArchiveEngine::testArchive(
    const fs::path& archivePath,
    const std::wstring& password,
    std::uint32_t threads,
    ProgressController* controller,
    const ProgressCallbackFn& onProgress
) const {
    if (!m_lib) {
        throw std::runtime_error("7z.dll is not loaded.");
    }
    if (controller) controller->reset();

    ProgressStateTracker tracker;
    tracker.threadsUsed = resolveThreadCount(threads);
    tracker.controller = controller;
    tracker.callback = onProgress;

    try {
        bit7z::BitArchiveReader reader(*m_lib, archivePath.wstring(), bit7z::BitFormat::Auto, password);
        reader.useFormatProperty(L"mt", tracker.threadsUsed);
        tracker.bindTo(reader);
        reader.test();
        tracker.emit(true, true, true);
    } catch (const bit7z::BitException& ex) {
        const std::wstring msg = utf8ToWide(ex.what());
        tracker.emit(true, true, false, msg);
        throw;
    }
}

void ArchiveEngine::compress(
    const std::vector<fs::path>& sources,
    const fs::path& outputArchive,
    const CompressionOptions& options,
    ProgressController* controller,
    const ProgressCallbackFn& onProgress
) const {
    if (!m_lib) {
        throw std::runtime_error("7z.dll is not loaded.");
    }
    if (sources.empty()) {
        throw std::runtime_error("No input files specified.");
    }
    if (controller) controller->reset();

    ProgressStateTracker tracker;
    tracker.threadsUsed = resolveThreadCount(options.threads);
    tracker.controller = controller;
    tracker.callback = onProgress;

    ArchiveFormat fmt = options.format;
    if (fmt == ArchiveFormat::Auto) {
        fmt = detectFormatFromPath(outputArchive);
        if (!isWritableFormat(fmt)) {
            fmt = ArchiveFormat::SevenZip;
        }
    }

    try {
        if (outputArchive.has_parent_path()) {
            std::error_code ec;
            fs::create_directories(outputArchive.parent_path(), ec);
        }

        // Single-stream formats (.gz, .bz2, .xz, .zst) only hold 1 stream.
        // When given multiple inputs or a directory, wrap in TAR first (.tar.zst / .tar.gz / ...).
        bool needsTarWrapper = isSingleStreamFormat(fmt) &&
                               (sources.size() > 1 || fs::is_directory(sources.front()));

        if (needsTarWrapper) {
            const fs::path tempTar = fs::temp_directory_path() /
                (outputArchive.stem().wstring() + L"_hzip_stage_" +
                 std::to_wstring(GetCurrentProcessId()) + L".tar");

            struct TempGuard {
                fs::path p;
                ~TempGuard() {
                    std::error_code ec;
                    fs::remove(p, ec);
                }
            } guard{tempTar};

            {
                bit7z::BitArchiveWriter tarWriter(*m_lib, bit7z::BitFormat::Tar);
                tarWriter.setThreadsCount(tracker.threadsUsed);
                tarWriter.setStoreOpenFiles(options.storeOpenFiles);
                tracker.bindTo(tarWriter);
                addSourcesToWriter(tarWriter, sources);
                tarWriter.compressTo(tempTar.wstring());
            }

            {
                bit7z::BitArchiveWriter streamWriter(*m_lib, toInOutFormat(fmt));
                configureWriterOptions(streamWriter, fmt, options, tracker.threadsUsed);
                tracker.bindTo(streamWriter);
                streamWriter.addFile(tempTar.wstring(), outputArchive.stem().wstring() + L".tar");
                streamWriter.compressTo(outputArchive.wstring());
            }
        } else {
            bit7z::BitArchiveWriter writer(*m_lib, toInOutFormat(fmt));
            configureWriterOptions(writer, fmt, options, tracker.threadsUsed);
            tracker.bindTo(writer);
            addSourcesToWriter(writer, sources);
            writer.compressTo(outputArchive.wstring());
        }

        tracker.emit(true, true, true);
    } catch (const bit7z::BitException& ex) {
        const std::wstring msg = utf8ToWide(ex.what());
        tracker.emit(true, true, false, msg);
        throw;
    }
}

void ArchiveEngine::addToArchive(
    const fs::path& archivePath,
    const std::vector<fs::path>& sources,
    const CompressionOptions& options,
    ProgressController* controller,
    const ProgressCallbackFn& onProgress
) const {
    if (!m_lib) {
        throw std::runtime_error("7z.dll is not loaded.");
    }
    if (!fs::exists(archivePath)) {
        compress(sources, archivePath, options, controller, onProgress);
        return;
    }
    if (controller) controller->reset();

    ProgressStateTracker tracker;
    tracker.threadsUsed = resolveThreadCount(options.threads);
    tracker.controller = controller;
    tracker.callback = onProgress;

    ArchiveFormat fmt = options.format == ArchiveFormat::Auto
        ? detectFormatFromPath(archivePath)
        : options.format;

    try {
        bit7z::BitArchiveWriter writer(*m_lib, archivePath.wstring(), toInOutFormat(fmt), options.password);
        writer.setUpdateMode(bit7z::UpdateMode::Update);
        configureWriterOptions(writer, fmt, options, tracker.threadsUsed);
        tracker.bindTo(writer);
        addSourcesToWriter(writer, sources);
        writer.compressTo(archivePath.wstring());
        tracker.emit(true, true, true);
    } catch (const bit7z::BitException& ex) {
        const std::wstring msg = utf8ToWide(ex.what());
        tracker.emit(true, true, false, msg);
        throw;
    }
}

void ArchiveEngine::deleteItems(
    const fs::path& archivePath,
    const std::vector<std::wstring>& itemPaths,
    const std::wstring& password,
    ProgressController* controller,
    const ProgressCallbackFn& onProgress
) const {
    if (!m_lib) {
        throw std::runtime_error("7z.dll is not loaded.");
    }
    if (itemPaths.empty()) return;
    if (controller) controller->reset();

    ProgressStateTracker tracker;
    tracker.threadsUsed = resolveThreadCount(0);
    tracker.controller = controller;
    tracker.callback = onProgress;

    const ArchiveFormat fmt = detectFormatFromPath(archivePath);
    try {
        bit7z::BitArchiveEditor editor(*m_lib, archivePath.wstring(), toInOutFormat(fmt), password);
        editor.setThreadsCount(tracker.threadsUsed);
        tracker.bindTo(editor);
        for (const auto& p : itemPaths) {
            editor.deleteItem(p, bit7z::DeletePolicy::RecurseDirs);
        }
        editor.applyChanges();
        tracker.emit(true, true, true);
    } catch (const bit7z::BitException& ex) {
        const std::wstring msg = utf8ToWide(ex.what());
        tracker.emit(true, true, false, msg);
        throw;
    }
}

} // namespace hzip
