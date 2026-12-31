#include "mslug2/runtime/file_storage.h"

#include "mslug2/runtime/zip_file.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <string_view>
#include <system_error>
#include <utility>

namespace mslug2::runtime {

std::vector<std::uint8_t> read_file(const std::filesystem::path& path) {
    constexpr std::uintmax_t kLargest = 0x20000000U;
    std::error_code error;
    const auto size = std::filesystem::is_regular_file(path, error) ? std::filesystem::file_size(path, error) : 0U;
    if (error || size == 0U || size > kLargest) return {};
    std::ifstream file(path, std::ios::binary);
    std::vector<std::uint8_t> data(static_cast<std::size_t>(size));
    if (!file.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()))) return {};
    return data;
}

bool write_file(const std::filesystem::path& path, std::string_view content) {
    std::error_code error;
    if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path(), error);
    auto fresh = path;
    fresh += ".new";
    {
        std::ofstream file(fresh, std::ios::binary | std::ios::trunc);
        file.write(content.data(), static_cast<std::streamsize>(content.size()));
        file.flush();
        if (!file) return false;
    }
    std::filesystem::rename(fresh, path, error);
    if (!error) return true;
    std::filesystem::remove(fresh, error);
    return false;
}

std::string shown(const std::filesystem::path& path) {
    try {
        const auto text = path.u8string();
        return {text.begin(), text.end()};
    } catch (const std::system_error&) {        // Windows allows half letters in a name
        return "(a name that cannot be shown)";
    }
}

std::filesystem::path to_path(std::string_view text) {
    try {
        return std::u8string(text.begin(), text.end());
    } catch (const std::system_error&) {
        return {};
    }
}

bool FileStorage::load(const std::filesystem::path& place, std::string& error) {
    replacements_.clear();
    std::error_code none;
    if (std::filesystem::is_regular_file(place, none)) return load_archive(place, error);
    const auto archive = place / "mslug2.zip";
    if (!std::filesystem::is_regular_file(place / "241-p1.be.bin", none) && std::filesystem::is_regular_file(archive, none)) return load_archive(archive, error);
    return load_directory(place, error);
}

bool FileStorage::load_archive(const std::filesystem::path& path, std::string& error) {
    ZipFile archive;
    if (!archive.open(read_file(path))) {
        error = shown(path) + " is not a ZIP archive, or it is damaged";
        return false;
    }
    // By content, whatever the files are called: a set can hold those of other versions as well.
    const auto load_rom = [&](const char* name, std::uint32_t crc, std::size_t size, std::vector<std::uint8_t>& out) {
        const auto entry = std::ranges::find_if(archive.entries(), [&](const ZipFile::Entry& one) { return one.crc == crc && one.size == size; });
        if (entry == archive.entries().end()) {
            error = std::string(name) + " of Metal Slug 2 (NGM-2410) is not in " + shown(path) + ". It may be the set of another version";
            return false;
        }
        out = archive.read(*entry);
        if (!out.empty()) return true;
        error = std::string(name) + " in " + shown(path) + " is damaged";
        return false;
    };
    // The 68000 has the other order of bytes in a word than the program ROMs' files.
    const auto swap_words = [](std::vector<std::uint8_t>& rom) {
        for (std::size_t i = 0U; i + 1U < rom.size(); i += 2U) std::swap(rom[i], rom[i + 1U]);
    };
    std::vector<std::uint8_t> second_samples;
    if (!load_rom("241-p1.p1", 0x2A53C5DAU, 0x100000U, p1_) || !load_rom("241-p2.sp2", 0x38883F44U, 0x200000U, p2_) ||
        !load_rom("241-s1.s1", 0xF3D32F0FU, 0x20000U, fix_) || !load_rom("241-c1.c1", 0x394B5E0DU, 0x800000U, sprites_[0]) ||
        !load_rom("241-c2.c2", 0xE5806221U, 0x800000U, sprites_[1]) || !load_rom("241-c3.c3", 0x9F6BFA6FU, 0x800000U, sprites_[2]) ||
        !load_rom("241-c4.c4", 0x7D3E306FU, 0x800000U, sprites_[3]) || !load_rom("241-m1.m1", 0x94520EBDU, 0x20000U, m1_) ||
        !load_rom("241-v1.v1", 0x99EC20E8U, 0x400000U, samples_) || !load_rom("241-v2.v2", 0xECB16799U, 0x400000U, second_samples)) return false;
    swap_words(p1_);
    swap_words(p2_);
    samples_.insert(samples_.end(), second_samples.begin(), second_samples.end());
    system_fix_.clear();
    if (ZipFile system; system.open(read_file(path.parent_path() / "neogeo.zip"))) {
        const auto font = std::ranges::find_if(system.entries(), [](const ZipFile::Entry& one) { return one.crc == 0xC2EA0CFDU && one.size == 0x20000U; });
        if (font != system.entries().end()) system_fix_ = system.read(*font);
    }
    return true;
}

bool FileStorage::load_directory(const std::filesystem::path& directory, std::string& error) {
    const auto load_rom = [&](const char* name, std::size_t size, std::vector<std::uint8_t>& out) {
        out = read_file(directory / name);
        if (out.size() == size) return true;
        error = "missing or wrong size: " + shown(directory / name);
        return false;
    };
    std::vector<std::uint8_t> second_samples;
    const bool loaded = load_rom("241-p1.be.bin", 0x100000U, p1_) && load_rom("241-p2.be.bin", 0x200000U, p2_) &&
        load_rom("241-s1.s1", 0x20000U, fix_) && load_rom("241-c1.c1", 0x800000U, sprites_[0]) &&
        load_rom("241-c2.c2", 0x800000U, sprites_[1]) && load_rom("241-c3.c3", 0x800000U, sprites_[2]) &&
        load_rom("241-c4.c4", 0x800000U, sprites_[3]) && load_rom("241-m1.m1", 0x20000U, m1_) &&
        load_rom("241-v1.v1", 0x400000U, samples_) && load_rom("241-v2.v2", 0x400000U, second_samples);
    samples_.insert(samples_.end(), second_samples.begin(), second_samples.end());
    system_fix_ = read_file(directory / "sfix.sfix");
    if (system_fix_.size() != 0x20000U) system_fix_.clear();
    return loaded;
}

void FileStorage::set_replacement_sounds(std::vector<hal::ReplacementSound> sounds) {
    replacements_ = std::move(sounds);
    std::ranges::stable_sort(replacements_, {}, &hal::ReplacementSound::request);
}

const hal::ReplacementSound* FileStorage::replacement_sound(std::uint16_t request) const {
    // Of two for one request the last one counts.
    const auto after = std::ranges::upper_bound(replacements_, request, {}, &hal::ReplacementSound::request);
    return after != replacements_.begin() && std::prev(after)->request == request ? &*std::prev(after) : nullptr;
}

hal::SpriteTile FileStorage::sprite_tile(std::uint32_t code) {
    // 0x40000 tiles in two ROM pairs; higher tile bits are not connected.
    const std::size_t pair = (code >> 17U & 1U) * 2U;
    const std::size_t at = static_cast<std::size_t>(code & 0x1FFFFU) * 64U;
    return {sprites_[pair].data() + at, sprites_[pair + 1U].data() + at};
}

const std::uint8_t* FileStorage::fix_tile(std::uint16_t code) {
    return fix_.data() + static_cast<std::size_t>(code & 0x0FFFU) * 32U;
}

const std::uint8_t* FileStorage::system_fix_tile(std::uint16_t code) {
    return system_fix_.empty() ? nullptr : system_fix_.data() + static_cast<std::size_t>(code & 0x0FFFU) * 32U;
}

namespace {

constexpr std::string_view kBackupTag = "MSLUG2B1";

std::uint32_t checksum(std::span<const std::uint8_t> block) {
    std::uint32_t hash = 0x811C9DC5U;   // FNV-1a
    for (const auto byte : block) hash = (hash ^ byte) * 0x01000193U;
    return hash;
}

}  // namespace

bool FileBackup::read(std::span<std::uint8_t> block) {
    const auto data = read_file(path_);
    if (format_ == Format::plain) {
        if (data.size() != block.size()) return false;
        std::copy(data.begin(), data.end(), block.begin());
        return true;
    }
    if (data.size() != kBackupTag.size() + block.size() + 4U || !std::equal(kBackupTag.begin(), kBackupTag.end(), data.begin()))
        return false;
    const auto saved = std::span(data).subspan(kBackupTag.size(), block.size());
    const auto sum = std::span(data).last(4U);
    if ((std::uint32_t{sum[0]} << 24U | std::uint32_t{sum[1]} << 16U | std::uint32_t{sum[2]} << 8U | sum[3]) != checksum(saved)) return false;
    std::copy(saved.begin(), saved.end(), block.begin());
    return true;
}

void FileBackup::write(std::span<const std::uint8_t> block) {
    std::string content;
    if (format_ == Format::checked) content = kBackupTag;
    content.append(reinterpret_cast<const char*>(block.data()), block.size());
    if (format_ == Format::checked)
        for (int shift = 24; shift >= 0; shift -= 8) content += static_cast<char>(checksum(block) >> shift);
    good_ = write_file(path_, content);
}

}  // namespace mslug2::runtime
