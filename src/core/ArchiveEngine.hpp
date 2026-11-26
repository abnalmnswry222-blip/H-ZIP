#pragma once

#include "ArchiveTypes.hpp"

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace bit7z {
class Bit7zLibrary;
class BitInFormat;
class BitInOutFormat;
} // namespace bit7z

namespace hzip {

struct ArchiveListingResult {
    ArchiveMetadata metadata;
    std::vector<ArchiveItemEntry> items;
};

class ArchiveEngine {
public:
    explicit ArchiveEngine(const std::wstring& customDllPath = L"");
    ~ArchiveEngine();

    ArchiveEngine(const ArchiveEngine&) = delete;
    ArchiveEngine& operator=(const ArchiveEngine&) = delete;

    bool isReady() const noexcept;
    const std::wstring& loadedDllPath() const noexcept;
    const std::wstring& initError() const noexcept;

    // Browse archive contents without extracting
    ArchiveListingResult listArchive(
        const std::filesystem::path& archivePath,
        const std::wstring& password = L""
    ) const;

    // Extract entire archive (or specific item indices if non-empty)
    void extract(
        const std::filesystem::path& archivePath,
        const std::filesystem::path& outputDir,
        const std::wstring& password,
        const std::vector<std::uint32_t>& itemIndices,
        std::uint32_t threads,
        ProgressController* controller,
        const ProgressCallbackFn& onProgress
    ) const;

    // Test archive integrity
    void testArchive(
        const std::filesystem::path& archivePath,
        const std::wstring& password,
        std::uint32_t threads,
        ProgressController* controller,
        const ProgressCallbackFn& onProgress
    ) const;

    // Create a new archive from files/folders
    void compress(
        const std::vector<std::filesystem::path>& sources,
        const std::filesystem::path& outputArchive,
        const CompressionOptions& options,
        ProgressController* controller,
        const ProgressCallbackFn& onProgress
    ) const;

    // Append files/folders to an existing writable archive
    void addToArchive(
        const std::filesystem::path& archivePath,
        const std::vector<std::filesystem::path>& sources,
        const CompressionOptions& options,
        ProgressController* controller,
        const ProgressCallbackFn& onProgress
    ) const;

    // Delete items (by path in archive) from an existing archive
    void deleteItems(
        const std::filesystem::path& archivePath,
        const std::vector<std::wstring>& itemPaths,
        const std::wstring& password,
        ProgressController* controller,
        const ProgressCallbackFn& onProgress
    ) const;

    // Infer ArchiveFormat from extension (e.g. .tar.zst, .7z, .rar)
    static ArchiveFormat detectFormatFromPath(const std::filesystem::path& p);
    static std::wstring formatDisplayName(ArchiveFormat fmt);
    static std::vector<std::wstring> supportedArchiveExtensions();

private:
    std::unique_ptr<bit7z::Bit7zLibrary> m_lib;
    std::wstring m_dllPath;
    std::wstring m_initError;

    static const bit7z::BitInFormat& toInFormat(ArchiveFormat fmt);
    static const bit7z::BitInOutFormat& toInOutFormat(ArchiveFormat fmt);
};

} // namespace hzip
