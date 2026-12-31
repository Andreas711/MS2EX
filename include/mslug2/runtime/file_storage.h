#pragma once

// hal::Storage for hosts with a file system: the ROM set, held in memory. Either mslug2.zip as it is, or the files that
// tools/extract_rom.py takes out of it.

#include "mslug2/hal/backup.h"
#include "mslug2/hal/storage.h"

#include <array>
#include <filesystem>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mslug2::runtime {

// The whole file, or an empty vector: also if it is a folder, or larger than anything that belongs to the game.
std::vector<std::uint8_t> read_file(const std::filesystem::path& path);
// Writes the file, and its folder if there is none. The new file takes the old one's place only when it is complete, so that
// nothing is lost if the disk is full or the machine goes off. False if it failed.
bool write_file(const std::filesystem::path& path, std::string_view content);
// A path for a message, in UTF-8. Never fails: not every name of a file can be written down.
std::string shown(const std::filesystem::path& path);
// The other way round. Text that is not UTF-8 gives an empty path.
std::filesystem::path to_path(std::string_view text);

class FileStorage final : public hal::Storage, private hal::TileSource {
public:
    // Loads the program, sprite, fix and sound ROMs from `place`: a directory with the extracted files or with mslug2.zip, or an
    // archive. Also the system ROM's sfix.sfix, if it or a neogeo.zip is there. On failure returns false and sets `error`.
    bool load(const std::filesystem::path& place, std::string& error);

    std::span<const std::uint8_t> p1_rom() const override { return p1_; }
    std::span<const std::uint8_t> p2_rom() const override { return p2_; }
    std::span<const std::uint8_t> sound_rom() const override { return m1_; }
    std::span<const std::uint8_t> sample_rom() const override { return samples_; }
    hal::TileSource& tiles() override { return *this; }
    const hal::ReplacementSound* replacement_sound(std::uint16_t request) const override;

    // For mods (mods.h), which change the loaded data before the game starts. The files stay as they are.
    struct Data {
        std::span<std::uint8_t> p1, p2, fix;
        std::array<std::span<std::uint8_t>, 4> sprites;     // C1 to C4
    };
    Data data() { return {p1_, p2_, fix_, {sprites_[0], sprites_[1], sprites_[2], sprites_[3]}}; }
    // The samples they show must outlive the storage or the next call.
    void set_replacement_sounds(std::vector<hal::ReplacementSound> sounds);

private:
    bool load_directory(const std::filesystem::path& directory, std::string& error);
    bool load_archive(const std::filesystem::path& path, std::string& error);

    hal::SpriteTile sprite_tile(std::uint32_t code) override;
    const std::uint8_t* fix_tile(std::uint16_t code) override;
    const std::uint8_t* system_fix_tile(std::uint16_t code) override;

    std::vector<std::uint8_t> p1_, p2_, fix_, system_fix_, m1_, samples_;
    std::vector<hal::ReplacementSound> replacements_;       // by request
    std::array<std::vector<std::uint8_t>, 4> sprites_;   // C1..C4
};

// hal::BackupMemory in a file: a tag, the block and a checksum, or only the block. A file that does not check is left alone
// until the next write.
class FileBackup final : public hal::BackupMemory {
public:
    enum class Format { checked, plain };
    explicit FileBackup(std::filesystem::path path, Format format = Format::checked) : path_(std::move(path)), format_(format) {}
    bool read(std::span<std::uint8_t> block) override;
    void write(std::span<const std::uint8_t> block) override;
    // False if the last write failed.
    bool good() const { return good_; }

private:
    std::filesystem::path path_;
    Format format_;
    bool good_ = true;
};

}  // namespace mslug2::runtime
