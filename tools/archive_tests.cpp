// Unit tests of the archive reader with synthetic data, and of what the ROM loader says about a wrong file.
//   archive_tests                                       no ROM set needed
//   archive_tests ROM/mslug2.zip ROM/extracted          also: both give the same game

#include "mslug2/recomp/rom_identity.h"
#include "mslug2/runtime/file_storage.h"
#include "mslug2/runtime/zip_file.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

namespace {

using namespace mslug2::runtime;
using Bytes = std::vector<std::uint8_t>;

int failures = 0;

void check(bool good, const char* what, int line) {
    if (good) return;
    ++failures;
    std::cerr << "archive_tests.cpp:" << line << ": " << what << '\n';
}
#define CHECK(condition) check((condition), #condition, __LINE__)

// pattern(90) with the usual codes and pattern(3000) with codes of its own, as zlib packs them.
constexpr std::array<std::uint8_t, 89> kUsual{
    0x63, 0x60, 0x60, 0x60, 0x64, 0x62, 0x66, 0x65, 0xE7, 0x64, 0x60, 0x66, 0xE3, 0x64, 0x62, 0xE3, 0x62, 0xE6, 0x60, 0x62,
    0x67, 0xE2, 0x60, 0xE6, 0x64, 0x65, 0xE4, 0x60, 0x65, 0xE2, 0x62, 0x67, 0x65, 0x66, 0x64, 0xE0, 0xE2, 0xE4, 0xE0, 0xE0,
    0x90, 0x90, 0x94, 0x12, 0x10, 0x14, 0x16, 0x15, 0x97, 0x12, 0x12, 0x95, 0x10, 0x14, 0x95, 0x14, 0x96, 0x10, 0x12, 0x17,
    0x92, 0x10, 0x96, 0x12, 0x13, 0x92, 0x14, 0x13, 0x16, 0x90, 0x14, 0x17, 0x15, 0x16, 0x12, 0x14, 0x00, 0x01, 0x45, 0x25,
    0x65, 0x55, 0x75, 0x4D, 0x05, 0x65, 0x35, 0x4D, 0x00};
constexpr std::array<std::uint8_t, 512> kOwn{
    0x8D, 0xD3, 0xC9, 0xCA, 0xAB, 0x40, 0x14, 0x04, 0x60, 0x6D, 0x31, 0x51, 0x57, 0x0E, 0x98, 0xD8, 0xAE, 0x1C, 0x30, 0x51,
    0x57, 0x51, 0x31, 0x51, 0x57, 0x0E, 0x18, 0x87, 0xF7, 0x7F, 0xA0, 0xBF, 0xE5, 0xE6, 0xBA, 0x68, 0x68, 0xA8, 0xF3, 0x04,
    0xA7, 0xA8, 0xFA, 0x24, 0x49, 0x92, 0x89, 0xA2, 0x5E, 0x75, 0x49, 0xB9, 0xE8, 0xE4, 0x62, 0x28, 0x1A, 0xB9, 0x12, 0x4D,
    0xD1, 0x55, 0x59, 0x53, 0x89, 0x71, 0x55, 0x15, 0x59, 0x32, 0x74, 0x4D, 0xD3, 0x3C, 0xEA, 0x9B, 0x96, 0xE3, 0xDE, 0x7D,
    0xDB, 0xF5, 0x2C, 0x97, 0x3A, 0x9E, 0x7D, 0xB7, 0x3D, 0xC7, 0xBF, 0xD9, 0xF4, 0xE6, 0x98, 0xF4, 0xEE, 0x3A, 0xB6, 0x65,
    0x1E, 0x17, 0x46, 0x71, 0xF2, 0xCC, 0x82, 0xF8, 0x91, 0x45, 0x8F, 0x3C, 0x4E, 0xA3, 0x67, 0x94, 0xC6, 0x59, 0x12, 0xA6,
    0x49, 0x94, 0x3F, 0x93, 0x38, 0x0C, 0xF2, 0x2C, 0x65, 0x97, 0xE5, 0xAF, 0xA2, 0xAA, 0x3F, 0x5D, 0x59, 0x37, 0x45, 0xDD,
    0x56, 0x4D, 0xF9, 0x29, 0x9B, 0xAA, 0x7B, 0x97, 0xED, 0xBB, 0x7A, 0xB5, 0x9F, 0xBA, 0x2A, 0x8B, 0xD7, 0x71, 0x45, 0x59,
    0xCD, 0xCB, 0xD6, 0x4F, 0xDF, 0x6D, 0xFC, 0xEE, 0xD3, 0x3A, 0x2E, 0xE3, 0x3A, 0x6D, 0xF3, 0xB0, 0xCE, 0xE3, 0xBE, 0xCC,
    0xD3, 0xD0, 0xEF, 0xDB, 0xCA, 0x6E, 0xDB, 0xFB, 0x61, 0x52, 0xAF, 0x06, 0x51, 0x35, 0x59, 0xD5, 0x7F, 0x01, 0x8C, 0x0B,
    0xD1, 0x2F, 0x8A, 0xA4, 0xB3, 0x04, 0x44, 0x96, 0x8E, 0xFB, 0x17, 0xD3, 0x74, 0x6E, 0xD4, 0xBE, 0xF9, 0xBF, 0xFF, 0xA9,
    0x6B, 0x79, 0xAE, 0xED, 0xB3, 0xF7, 0x2D, 0xD3, 0xA7, 0x1E, 0xBB, 0xFF, 0x31, 0xA3, 0x24, 0x0D, 0x93, 0xEC, 0x17, 0x20,
    0x7F, 0x44, 0xD9, 0x23, 0x0E, 0x32, 0x96, 0x20, 0x0A, 0x83, 0xE3, 0xCE, 0x98, 0x6D, 0xF9, 0xEE, 0x7E, 0xFF, 0xB7, 0x75,
    0xD1, 0xD4, 0x65, 0xC7, 0xDE, 0x2F, 0x5E, 0x5D, 0xDB, 0xB0, 0x6B, 0xBB, 0x33, 0xE6, 0x30, 0x6F, 0xBF, 0x00, 0xFB, 0x77,
    0xDC, 0xBE, 0x53, 0xBF, 0xB1, 0x04, 0xE3, 0xD0, 0x1F, 0x37, 0x8C, 0xD3, 0x19, 0x53, 0x58, 0x80, 0xA6, 0x1B, 0x92, 0xAC,
    0x9C, 0x31, 0x85, 0x05, 0x58, 0x36, 0x7B, 0x9F, 0x9E, 0x31, 0x85, 0x05, 0x04, 0x21, 0x4B, 0x90, 0x9F, 0x31, 0x85, 0x05,
    0xD4, 0x9F, 0xF6, 0x55, 0xBD, 0xCF, 0x98, 0xC2, 0x02, 0xE6, 0x65, 0x1F, 0xE7, 0xF5, 0x8C, 0x29, 0x2C, 0x80, 0xDB, 0x99,
    0xB0, 0x00, 0x6E, 0x67, 0xC2, 0x02, 0xB8, 0x9D, 0x09, 0x0B, 0xE0, 0x76, 0x26, 0x2C, 0x80, 0xDB, 0x99, 0xB0, 0x00, 0x6E,
    0x67, 0xC2, 0x02, 0xB8, 0x9D, 0x09, 0x0B, 0xE0, 0x76, 0x26, 0x2C, 0x80, 0xDB, 0x99, 0xB0, 0x00, 0x6E, 0x67, 0xC2, 0x02,
    0xB8, 0x9D, 0x79, 0x20, 0xF4, 0x00, 0x84, 0xDE, 0x81, 0xD0, 0x27, 0x10, 0xBA, 0x02, 0x42, 0xA7, 0x20, 0xF4, 0x1C, 0x84,
    0xFE, 0x06, 0xA1, 0xAF, 0x20, 0xF4, 0x0B, 0x08, 0x9D, 0x82, 0xD0, 0x53, 0x10, 0x7A, 0x09, 0x42, 0x1F, 0x41, 0xE8, 0x1A,
    0x08, 0x9D, 0x82, 0xD0, 0x1F, 0x20, 0xF4, 0x06, 0x84, 0xFE, 0x05, 0xA1, 0x1B, 0x20, 0x74, 0x0A, 0x42, 0x8F, 0x41, 0xE8,
    0x15, 0x08, 0x7D, 0x07, 0xA1, 0x4B, 0x20, 0x74, 0x0F, 0x84, 0x1E, 0x80, 0xD0, 0x5B, 0x10, 0xFA, 0x08, 0x42, 0x97, 0x41,
    0xE8, 0x77, 0x10, 0xFA, 0x13, 0x84, 0x5E, 0x81, 0xD0, 0x67, 0x10, 0x3A, 0x01, 0xA1, 0xBB, 0x20, 0xF4, 0x18, 0x84, 0xDE,
    0x80, 0xD0, 0x17, 0x10, 0x3A, 0x01, 0xA1, 0x3B, 0x20, 0xF4, 0x1C, 0x84, 0x5E, 0x80, 0xD0, 0x37, 0x10, 0x3A, 0x01, 0xA1,
    0x9B, 0x20, 0xF4, 0x04, 0x84, 0x5E, 0x83, 0xD0, 0x7B, 0x10, 0xFA, 0x1F};

Bytes pattern(std::size_t size) {
    Bytes data(size);
    for (std::size_t i = 0U; i < size; ++i) data[i] = static_cast<std::uint8_t>(i * i / 7U % 11U + i / 40U % 5U * 16U);
    return data;
}

struct File {
    std::string name;
    Bytes contents, packed;
    std::uint16_t method = 0U, flags = 0U;
};

void put(Bytes& out, std::uint32_t value, int bytes) {
    for (int i = 0; i < bytes; ++i) out.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
}

Bytes archive(const std::vector<File>& files, std::string_view comment = {}) {
    Bytes out, directory;
    for (const auto& file : files) {
        const auto at = static_cast<std::uint32_t>(out.size());
        const auto header = [&](Bytes& to) {
            put(to, file.flags, 2);
            put(to, file.method, 2);
            put(to, 0U, 4);
            put(to, mslug2::recomp::crc32(file.contents), 4);
            put(to, static_cast<std::uint32_t>(file.packed.size()), 4);
            put(to, static_cast<std::uint32_t>(file.contents.size()), 4);
            put(to, static_cast<std::uint32_t>(file.name.size()), 2);
        };
        put(out, 0x04034B50U, 4);
        put(out, 20U, 2);
        header(out);
        put(out, 3U, 2);        // three bytes of extra data
        out.insert(out.end(), file.name.begin(), file.name.end());
        put(out, 0U, 3);
        out.insert(out.end(), file.packed.begin(), file.packed.end());
        put(directory, 0x02014B50U, 4);
        put(directory, 20U, 2);
        put(directory, 20U, 2);
        header(directory);
        put(directory, 0U, 12);
        put(directory, at, 4);
        directory.insert(directory.end(), file.name.begin(), file.name.end());
    }
    const auto begin = static_cast<std::uint32_t>(out.size());
    out.insert(out.end(), directory.begin(), directory.end());
    put(out, 0x06054B50U, 4);
    put(out, 0U, 4);
    put(out, static_cast<std::uint32_t>(files.size()), 2);
    put(out, static_cast<std::uint32_t>(files.size()), 2);
    put(out, static_cast<std::uint32_t>(directory.size()), 4);
    put(out, begin, 4);
    put(out, static_cast<std::uint32_t>(comment.size()), 2);
    out.insert(out.end(), comment.begin(), comment.end());
    return out;
}

std::vector<File> three_files() {
    return {{"a.bin", pattern(50U), pattern(50U), 0U, 0U},
            {"folder/b.bin", pattern(90U), {kUsual.begin(), kUsual.end()}, 8U, 2U},
            {"c.bin", pattern(3000U), {kOwn.begin(), kOwn.end()}, 8U, 0U}};
}

void test_inflate() {
    CHECK(inflate(kUsual, 90U) == pattern(90U));
    CHECK(inflate(kOwn, 3000U) == pattern(3000U));
    const Bytes stored{0x01, 0x03, 0x00, 0xFC, 0xFF, 7, 8, 9};
    CHECK(inflate(stored, 3U) == Bytes({7, 8, 9}));
    // Not the size that was asked for, or something missing.
    CHECK(inflate(kOwn, 2999U).empty() && inflate(kOwn, 3001U).empty() && inflate(stored, 2U).empty());
    for (std::size_t size = 0U; size + 1U < kOwn.size(); ++size) CHECK(inflate(std::span(kOwn).first(size), 3000U).empty());
    CHECK(inflate(Bytes{0x07}, 1U).empty());                        // a kind of block that does not exist
    CHECK(inflate(Bytes{0x01, 0x03, 0x00, 0xFC, 0xFE, 7, 8, 9}, 3U).empty());
    CHECK(inflate(Bytes{0x03, 0x02, 0x00}, 3U).empty());            // repeats what was never there
}

void test_archive() {
    const auto files = three_files();
    for (const std::string_view comment : {"", "a comment"}) {
        ZipFile zip;
        CHECK(zip.open(archive(files, comment)) && zip.entries().size() == files.size());
        for (std::size_t i = 0U; i < zip.entries().size(); ++i)
            CHECK(zip.entries()[i].name == files[i].name && zip.read(zip.entries()[i]) == files[i].contents);
    }
    ZipFile zip;
    CHECK(!zip.open({}) && !zip.open(pattern(3000U)));
    auto locked = files;
    locked[0].flags = 1U;
    locked[1].method = 12U;
    CHECK(zip.open(archive(locked)) && zip.read(zip.entries()[0]).empty() && zip.read(zip.entries()[1]).empty() && !zip.read(zip.entries()[2]).empty());
}

// Whatever is missing or wrong: the right contents or none.
void test_damage() {
    const auto files = three_files();
    const auto whole = archive(files);
    const auto harmless = [&](Bytes data) {
        ZipFile zip;
        if (!zip.open(std::move(data))) return true;
        return std::ranges::all_of(zip.entries(), [&](const ZipFile::Entry& entry) {
            if (entry.size > 100000U) return true;                  // nobody asks for such a file
            const auto contents = zip.read(entry);
            return contents.empty() || std::ranges::any_of(files, [&](const File& file) { return file.contents == contents; });
        });
    };
    for (std::size_t size = 0U; size < whole.size(); ++size) CHECK(harmless({whole.begin(), whole.begin() + static_cast<std::ptrdiff_t>(size)}));
    for (std::size_t bit = 0U; bit < whole.size() * 8U; ++bit) {
        auto data = whole;
        data[bit / 8U] ^= static_cast<std::uint8_t>(1U << bit % 8U);
        CHECK(harmless(std::move(data)));
    }
}

void test_loader() {
    const auto directory = std::filesystem::temp_directory_path() / std::filesystem::path(u8"mslug2 archive tests \u03A9\u30E1");
    std::error_code error;
    std::filesystem::remove_all(directory, error);
    std::filesystem::create_directories(directory);
    const auto write = [&](const char* name, const Bytes& data) {
        std::ofstream(directory / name, std::ios::binary).write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    };
    FileStorage storage;
    std::string message;
    CHECK(!storage.load(directory, message) && message.starts_with("missing or wrong size: "));
    write("mslug2.zip", pattern(3000U));
    CHECK(!storage.load(directory, message) && message.find("is not a ZIP archive") != std::string::npos && message.find("\xCE\xA9") != std::string::npos);
    write("mslug2.zip", archive(three_files()));
    CHECK(!storage.load(directory / "mslug2.zip", message) && message.starts_with("241-p1.p1 of Metal Slug 2 (NGM-2410) is not in "));
    std::filesystem::remove_all(directory, error);
}

// Names and files as players have them, not as they should be.
void test_files() {
    const auto directory = std::filesystem::temp_directory_path() / std::filesystem::path(u8"mslug2 file tests \u03A9\u30E1");
    std::error_code error;
    std::filesystem::remove_all(directory, error);
    const auto text = [&](const std::filesystem::path& path) {
        const auto data = read_file(path);
        return std::string(data.begin(), data.end());
    };
    // The folder is made, too. What was there stays until the new file is complete, and nothing else is left.
    const auto file = directory / "save" / "options.txt";
    CHECK(write_file(file, "one") && text(file) == "one" && write_file(file, "two\n") && text(file) == "two\n");
    CHECK(std::distance(std::filesystem::directory_iterator(directory / "save"), std::filesystem::directory_iterator{}) == 1);
    std::filesystem::create_directories(directory / "blocked.new");
    CHECK(!write_file(directory / "blocked", "") && !write_file(directory / "save", "a folder") && !std::filesystem::exists(directory / "save.new"));
    CHECK(read_file(directory).empty() && read_file(directory / "save").empty() && read_file(directory / "nothing").empty() && read_file({}).empty());
    // UTF-8, or no path at all.
    CHECK(to_path("a/\xCE\xA9") == std::filesystem::path(u8"a/\u03A9") && shown(to_path("a/\xCE\xA9")) == "a/\xCE\xA9" && to_path("").empty());
    (void)shown(to_path("fl\xE4" "che.png"));           // as an old editor writes it
#ifdef _WIN32
    CHECK(to_path("fl\xE4" "che.png").empty());
    CHECK(!shown(std::filesystem::path(std::wstring(L"half ") + static_cast<wchar_t>(0xD800))).empty());
#endif
    // A few bytes cannot become four gigabytes, whatever the archive says.
    CHECK(inflate(kUsual, 0xFFFFFFFFU).empty());
    std::filesystem::remove_all(directory, error);
}

void test_rom_set(const std::filesystem::path& zip, const std::filesystem::path& extracted) {
    FileStorage packed, files;
    std::string message;
    if (!packed.load(zip, message) || !files.load(extracted, message)) {
        std::cerr << message << '\n';
        ++failures;
        return;
    }
    const auto a = packed.data(), b = files.data();
    CHECK(std::ranges::equal(a.p1, b.p1) && std::ranges::equal(a.p2, b.p2) && std::ranges::equal(a.fix, b.fix));
    for (std::size_t i = 0U; i < 4U; ++i) CHECK(std::ranges::equal(a.sprites[i], b.sprites[i]));
    CHECK(std::ranges::equal(packed.sound_rom(), files.sound_rom()) && std::ranges::equal(packed.sample_rom(), files.sample_rom()));
    if (failures == 0) std::cout << "archive_tests: the archive and the extracted files hold the same game\n";
}

}  // namespace

int main(int argc, char** argv) {
    test_inflate();
    test_archive();
    test_damage();
    test_loader();
    test_files();
    if (argc == 3) test_rom_set(argv[1], argv[2]);
    if (failures == 0) std::cout << "archive_tests: all passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
