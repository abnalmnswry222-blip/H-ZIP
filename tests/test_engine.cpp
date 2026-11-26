#include "../core/ArchiveEngine.hpp"
#include "../core/AppSettings.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace hzip;

namespace {

void writeSampleFile(const fs::path& p, const std::string& content) {
    fs::create_directories(p.parent_path());
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out << content;
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

} // namespace

int main() {
    ArchiveEngine engine;
    if (!engine.isReady()) {
        std::wcerr << L"7z.dll failed to load: " << engine.initError() << L"\n";
        return 1;
    }
    std::wcout << L"Loaded 7z.dll: " << engine.loadedDllPath() << L"\n";

    const fs::path root = fs::temp_directory_path() / L"hzip_unit_tests";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);

    const fs::path srcDir = root / L"sample_data";
    const std::string payloadA(12000, 'A');
    const std::string payloadB = "Hello H-ZIP from AlHamza Apps! Arabic test: \xD9\x85\xD8\xB1\xD8\xAD\xD8\xA8\xD8\xA7";
    writeSampleFile(srcDir / L"alpha.txt", payloadA);
    writeSampleFile(srcDir / L"sub" / L"beta.txt", payloadB);

    ProgressController ctrl;

    // 1. Test 7z with Ultra-Fast Zstd + AES-256 + Encrypt File Names
    {
        const fs::path out7z = root / L"test_zstd.7z";
        CompressionOptions opt;
        opt.format = ArchiveFormat::SevenZip;
        opt.preset = SpeedPreset::UltraFastZstd;
        opt.password = L"HZipSecret2026!";
        opt.encryptHeaders = true;
        engine.compress({srcDir}, out7z, opt, &ctrl, nullptr);
        assert(fs::exists(out7z));

        auto listing = engine.listArchive(out7z, opt.password);
        assert(listing.metadata.fileCount == 2);
        assert(listing.metadata.encrypted);

        engine.testArchive(out7z, opt.password, 0, &ctrl, nullptr);

        const fs::path extDir = root / L"out_7z";
        engine.extract(out7z, extDir, opt.password, {}, 0, &ctrl, nullptr);
        assert(readFile(extDir / L"sample_data" / L"alpha.txt") == payloadA);
        assert(readFile(extDir / L"sample_data" / L"sub" / L"beta.txt") == payloadB);
        std::cout << "[PASS] 7z + ZSTD + AES-256 + Encrypted Headers\n";
    }

    // 2. Test standalone .zst (single file & tar.zst multi-file)
    {
        const fs::path outZst = root / L"single.txt.zst";
        CompressionOptions opt;
        opt.format = ArchiveFormat::Zstd;
        opt.preset = SpeedPreset::UltraFastZstd;
        engine.compress({srcDir / L"alpha.txt"}, outZst, opt, &ctrl, nullptr);
        assert(fs::exists(outZst));

        const fs::path outTarZst = root / L"bundle.tar.zst";
        engine.compress({srcDir}, outTarZst, opt, &ctrl, nullptr);
        assert(fs::exists(outTarZst));
        std::cout << "[PASS] ZSTD (.zst & .tar.zst)\n";
    }

    // 3. Test ZIP (AES-256), TAR, GZ, BZ2, XZ, WIM
    {
        for (ArchiveFormat fmt : {ArchiveFormat::Zip, ArchiveFormat::Tar, ArchiveFormat::GZip,
                                  ArchiveFormat::BZip2, ArchiveFormat::Xz, ArchiveFormat::Wim}) {
            CompressionOptions opt;
            opt.format = fmt;
            opt.preset = SpeedPreset::Fast;
            if (fmt == ArchiveFormat::Zip) {
                opt.password = L"ZipPass99";
            }
            const fs::path outArc = root / (L"fmt_test" + formatExtension(fmt));
            engine.compress({srcDir / L"alpha.txt"}, outArc, opt, &ctrl, nullptr);
            assert(fs::exists(outArc));
            engine.testArchive(outArc, opt.password, 0, &ctrl, nullptr);
        }
        std::cout << "[PASS] ZIP / TAR / GZ / BZ2 / XZ / WIM\n";
    }

    // 4. Test Split Volumes & Delete Item
    {
        const fs::path split7z = root / L"split_test.7z";
        CompressionOptions opt;
        opt.format = ArchiveFormat::SevenZip;
        opt.preset = SpeedPreset::Store;
        opt.volumeSizeBytes = 6000; // force multiple volumes
        engine.compress({srcDir / L"alpha.txt"}, split7z, opt, &ctrl, nullptr);
        assert(fs::exists(root / L"split_test.7z.001"));
        assert(fs::exists(root / L"split_test.7z.002"));

        const fs::path editZip = root / L"edit_test.zip";
        CompressionOptions zopt;
        zopt.format = ArchiveFormat::Zip;
        engine.compress({srcDir / L"alpha.txt", srcDir / L"sub" / L"beta.txt"}, editZip, zopt, &ctrl, nullptr);
        engine.deleteItems(editZip, {L"beta.txt"}, L"", &ctrl, nullptr);
        auto afterList = engine.listArchive(editZip);
        assert(afterList.metadata.fileCount == 1);
        std::cout << "[PASS] Split Volumes & Archive Item Deletion\n";
    }

    fs::remove_all(root, ec);
    std::cout << "All H-ZIP core engine tests passed!\n";
    return 0;
}
