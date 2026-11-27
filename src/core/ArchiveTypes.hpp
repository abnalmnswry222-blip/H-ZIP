#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace hzip {

enum class ArchiveFormat {
    Auto = 0,
    // Read & Write
    SevenZip,
    Zip,
    Tar,
    GZip,
    BZip2,
    Xz,
    Zstd,
    Wim,
    // Read & Browse Only
    Rar,
    Rar5,
    Iso,
    Cab,
    Dmg,
    Deb,
    Rpm,
    Nsis,
    Arj,
    Lzh,
    Cpio,
    Lzma
};

enum class SpeedPreset {
    Store = 0,      // Level 0 (Copy)
    UltraFastZstd,  // Zstandard ultra-fast compression
    Fast,           // Fast compression
    Normal,         // Balanced compression
    UltraLzma2      // Maximum LZMA2 compression
};

struct ArchiveItemEntry {
    std::uint32_t index = 0;
    std::wstring path;
    std::wstring name;
    bool isDir = false;
    bool encrypted = false;
    std::uint64_t size = 0;
    std::uint64_t packedSize = 0;
    std::wstring method;
    std::uint32_t crc = 0;
    std::int64_t mtimeFileTime = 0; // Win32 FILETIME ticks (100ns since 1601)
};

struct ArchiveMetadata {
    std::wstring archivePath;
    std::wstring formatName;
    std::uint64_t totalSize = 0;
    std::uint64_t packedSize = 0;
    std::uint64_t physicalFileSize = 0;
    std::uint64_t itemCount = 0;
    std::uint64_t fileCount = 0;
    std::uint64_t dirCount = 0;
    bool solid = false;
    bool encrypted = false;
    std::uint32_t volumes = 1;
    std::wstring method;
};

struct CompressionOptions {
    ArchiveFormat format = ArchiveFormat::SevenZip;
    SpeedPreset preset = SpeedPreset::Normal;
    std::uint32_t threads = 0; // 0 = auto (hardware_concurrency)
    std::wstring password;
    bool encryptHeaders = false;
    std::uint64_t volumeSizeBytes = 0; // 0 = single archive
    bool solidMode = true;
    bool storeOpenFiles = true;
    std::uint32_t dictionaryMB = 0; // 0 = preset optimal
};

struct ProgressSnapshot {
    std::uint64_t totalBytes = 0;
    std::uint64_t processedBytes = 0;
    std::uint64_t compressedBytes = 0;
    double speedMBps = 0.0;
    double ratioPercent = 0.0;
    double etaSeconds = 0.0;
    std::uint32_t threadsUsed = 1;
    std::wstring currentFile;
    bool paused = false;
    bool completed = false;
    bool cancelled = false;
    bool success = false;
    std::wstring errorMessage;
};

using ProgressCallbackFn = std::function<void(const ProgressSnapshot&)>;

class ProgressController {
public:
    void reset() {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_paused.store(false, std::memory_order_relaxed);
        m_cancelled.store(false, std::memory_order_relaxed);
    }

    void pause() {
        m_paused.store(true, std::memory_order_release);
    }

    void resume() {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_paused.store(false, std::memory_order_release);
        }
        m_cv.notify_all();
    }

    void togglePause() {
        if (isPaused()) {
            resume();
        } else {
            pause();
        }
    }

    void cancel() {
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_cancelled.store(true, std::memory_order_release);
            m_paused.store(false, std::memory_order_release);
        }
        m_cv.notify_all();
    }

    bool isPaused() const noexcept {
        return m_paused.load(std::memory_order_acquire);
    }

    bool isCancelled() const noexcept {
        return m_cancelled.load(std::memory_order_acquire);
    }

    // Blocks while paused; returns false if cancelled.
    bool waitIfPaused() {
        if (!m_paused.load(std::memory_order_acquire)) {
            return !m_cancelled.load(std::memory_order_acquire);
        }
        std::unique_lock<std::mutex> lock(m_mutex);
        m_cv.wait(lock, [this] {
            return !m_paused.load(std::memory_order_acquire) ||
                   m_cancelled.load(std::memory_order_acquire);
        });
        return !m_cancelled.load(std::memory_order_acquire);
    }

private:
    std::atomic<bool> m_paused{false};
    std::atomic<bool> m_cancelled{false};
    std::mutex m_mutex;
    std::condition_variable m_cv;
};

inline std::uint32_t resolveThreadCount(std::uint32_t requested) noexcept {
    if (requested > 0) {
        return requested;
    }
    const unsigned int hw = std::thread::hardware_concurrency();
    return hw > 0 ? static_cast<std::uint32_t>(hw) : 4u;
}

inline std::wstring formatExtension(ArchiveFormat fmt) {
    switch (fmt) {
        case ArchiveFormat::SevenZip: return L".7z";
        case ArchiveFormat::Zip:      return L".zip";
        case ArchiveFormat::Tar:      return L".tar";
        case ArchiveFormat::GZip:     return L".gz";
        case ArchiveFormat::BZip2:    return L".bz2";
        case ArchiveFormat::Xz:       return L".xz";
        case ArchiveFormat::Zstd:     return L".zst";
        case ArchiveFormat::Wim:      return L".wim";
        case ArchiveFormat::Rar:
        case ArchiveFormat::Rar5:     return L".rar";
        case ArchiveFormat::Iso:      return L".iso";
        case ArchiveFormat::Cab:      return L".cab";
        case ArchiveFormat::Dmg:      return L".dmg";
        case ArchiveFormat::Deb:      return L".deb";
        case ArchiveFormat::Rpm:      return L".rpm";
        case ArchiveFormat::Nsis:     return L".exe";
        case ArchiveFormat::Arj:      return L".arj";
        case ArchiveFormat::Lzh:      return L".lzh";
        case ArchiveFormat::Cpio:     return L".cpio";
        case ArchiveFormat::Lzma:     return L".lzma";
        default:                      return L".7z";
    }
}

inline bool isWritableFormat(ArchiveFormat fmt) noexcept {
    switch (fmt) {
        case ArchiveFormat::SevenZip:
        case ArchiveFormat::Zip:
        case ArchiveFormat::Tar:
        case ArchiveFormat::GZip:
        case ArchiveFormat::BZip2:
        case ArchiveFormat::Xz:
        case ArchiveFormat::Zstd:
        case ArchiveFormat::Wim:
            return true;
        default:
            return false;
    }
}

inline bool isSingleStreamFormat(ArchiveFormat fmt) noexcept {
    return fmt == ArchiveFormat::GZip ||
           fmt == ArchiveFormat::BZip2 ||
           fmt == ArchiveFormat::Xz ||
           fmt == ArchiveFormat::Zstd;
}

} // namespace hzip
