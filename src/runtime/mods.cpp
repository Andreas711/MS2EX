#include "mslug2/runtime/mods.h"

#include "mslug2/hal/audio.h"
#include "mslug2/runtime/mod_files.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cmath>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <system_error>
#include <unordered_map>
#include <utility>

namespace mslug2::runtime {

namespace {

constexpr const char* kFile = "mod.txt";
constexpr std::uint32_t kRamFirst = 0x100000U, kRamEnd = 0x110000U, kRomEnd = 0x300000U;
constexpr std::size_t kSpriteRecordsEnd = 0x9D0DEU;     // P2: 20,816 records without a gap
constexpr std::size_t kPalettes = 0x100000U, kPaletteCount = 0x600U, kPaletteBytes = 32U;   // P2
constexpr std::uint32_t kSpriteTiles = 0x40000U, kFixTiles = 0x1000U;

struct Mistake { std::string text; };
[[noreturn]] void fail(std::string why) { throw Mistake{std::move(why)}; }

std::string_view trim(std::string_view text) {
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0) text.remove_prefix(1U);
    while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())) != 0) text.remove_suffix(1U);
    return text;
}

std::string hex(std::uint32_t value) {
    std::ostringstream out;
    out << "0x" << std::hex << std::uppercase << value;
    return out.str();
}

std::optional<std::int64_t> read_number(std::string_view text) {
    text = trim(text);
    const bool minus = text.starts_with('-');
    if (minus) text.remove_prefix(1U);
    const bool hexadecimal = text.starts_with("0x") || text.starts_with("0X");
    if (hexadecimal) text.remove_prefix(2U);
    std::uint32_t value = 0U;
    const auto [end, code] = std::from_chars(text.data(), text.data() + text.size(), value, hexadecimal ? 16 : 10);
    if (text.empty() || code != std::errc{} || end != text.data() + text.size()) return std::nullopt;
    return minus ? -std::int64_t{value} : std::int64_t{value};
}

std::uint32_t number(std::string_view text, std::uint32_t limit, const char* what) {
    const auto value = read_number(text);
    if (!value) fail("expected " + std::string(what) + (text.empty() ? "" : " instead of \"" + std::string(text) + "\""));
    if (*value < 0 || *value >= limit) fail(std::string(what) + " has to be below " + hex(limit));
    return static_cast<std::uint32_t>(*value);
}

// The parts between commas, and the parts between spaces with "quoted ones" in one piece.
std::vector<std::string_view> split(std::string_view text, char separator) {
    std::vector<std::string_view> parts;
    for (;;) {
        const auto end = text.find(separator);
        parts.push_back(trim(text.substr(0U, end)));
        if (end == std::string_view::npos) return parts;
        text.remove_prefix(end + 1U);
    }
}
std::vector<std::string_view> words(std::string_view text) {
    std::vector<std::string_view> parts;
    for (text = trim(text); !text.empty(); text = trim(text)) {
        std::size_t end = 0U;
        if (text[0] == '"') {
            end = text.find('"', 1U);
            if (end == std::string_view::npos) fail("a quotation mark is missing");
            ++end;
        } else while (end < text.size() && std::isspace(static_cast<unsigned char>(text[end])) == 0) ++end;
        parts.push_back(text.substr(0U, end));
        text.remove_prefix(end);
    }
    return parts;
}
std::string_view unquote(std::string_view text) {
    text = trim(text);
    if (text.size() >= 2U && text.front() == '"' && text.back() == '"') return text.substr(1U, text.size() - 2U);
    return text;
}
// The first of these characters outside quotation marks.
std::size_t find_outside(std::string_view text, std::string_view wanted) {
    bool quoted = false;
    for (std::size_t i = 0U; i < text.size(); ++i) {
        if (text[i] == '"') quoted = !quoted;
        else if (!quoted && text.substr(i).starts_with(wanted)) return i;
    }
    return std::string_view::npos;
}

struct Line {
    unsigned number = 0U;
    std::string text{};
};
std::vector<Line> read_lines(const std::filesystem::path& path) {
    std::vector<Line> lines;
    std::ifstream file(path);
    std::string text;
    for (unsigned number = 1U; std::getline(file, text); ++number) {
        std::string_view line(text);
        if (number == 1U && line.starts_with("\xEF\xBB\xBF")) line.remove_prefix(3U);
        line = trim(line);
        if (line.starts_with('#') || line.starts_with("//")) continue;
        if (const auto comment = find_outside(line, " //"); comment != std::string_view::npos) line = trim(line.substr(0U, comment));
        if (!line.empty()) lines.push_back({number, std::string(line)});
    }
    return lines;
}
bool take_info(ModInfo& info, std::string_view line) {
    const auto equals = line.find('=');
    if (equals == std::string_view::npos) return false;
    const auto what = trim(line.substr(0U, equals));
    auto* const field = what == "name" ? &info.name : what == "author" ? &info.author : what == "version" ? &info.version
        : what == "about" ? &info.about : nullptr;
    if (field != nullptr) *field = std::string(unquote(line.substr(equals + 1U)));
    return field != nullptr;
}

// Five bits a channel, as the palettes in the ROM: 0RRRRRGGGGGBBBBB.
struct Colour {
    int red = 0, green = 0, blue = 0;
    explicit Colour(std::uint16_t raw) : red(raw >> 10 & 31), green(raw >> 5 & 31), blue(raw & 31) {}
    static Colour from_rgb(std::uint32_t rgb) {
        return Colour(static_cast<std::uint16_t>((rgb >> 19U & 31U) << 10U | (rgb >> 11U & 31U) << 5U | (rgb >> 3U & 31U)));
    }
    std::uint16_t raw() const { return static_cast<std::uint16_t>(red << 10 | green << 5 | blue); }
    int distance(const Colour& other) const {
        const int r = red - other.red, g = green - other.green, b = blue - other.blue;
        return 3 * r * r + 6 * g * g + b * b;
    }
};

using Tile = std::array<std::uint8_t, 256>;     // 16x16 colour numbers, row by row

class Loader {
public:
    Loader(const FileStorage::Data& data, const std::filesystem::path& directory, ModSet& out) : data_(data), directory_(directory), out_(out) {
        const auto raw = data_.p2.subspan(kPalettes, kPaletteCount * kPaletteBytes);
        palettes_.assign(raw.begin(), raw.end());
    }

    bool load(const std::string& id) {
        folder_ = directory_ / id;
        ModInfo info{.id = id};
        const auto lines = read_lines(folder_ / kFile);
        if (!is_mod_id(id) || lines.empty()) {
            messages_.push_back("there is no mod " + id + " in " + shown(directory_));
            return false;
        }
        mod_ = &id;
        changes_from_ = changes_.size();
        const auto rules = out_.rules.size(), sounds = out_.sounds.size(), recordings = out_.recordings.size();
        const auto notes = notes_.size(), rules_text = out_.rules_text.size();
        out_.rules.begin_mod();
        const auto leave_out = [&](const std::string& why) {
            messages_.push_back(where() + why);
            undo();
            out_.rules.keep(rules);
            out_.rules_text.resize(rules_text);
            out_.sounds.resize(sounds);
            out_.recordings.resize(recordings);
            notes_.resize(notes);
            return false;
        };
        // Pictures come last: their colours are looked up in the palettes as the mod leaves them.
        for (const bool pictures : {false, true}) {
            for (const auto& line : lines) {
                line_ = line.number;
                try {
                    if (!take_info(info, line.text)) take(line.text, pictures);
                } catch (const Mistake& mistake) {
                    return leave_out(mistake.text);
                } catch (const std::exception& error) {     // whatever a mod does, the game has to start
                    return leave_out(error.what());
                }
            }
        }
        if (info.name.empty()) info.name = id;
        out_.active.push_back(std::move(info));
        return true;
    }

    // Mistakes first.
    void finish() {
        out_.messages = std::move(messages_);
        out_.messages.insert(out_.messages.end(), notes_.begin(), notes_.end());
    }

private:
    struct Change {
        std::span<std::uint8_t> where;
        std::vector<std::uint8_t> before;
        const std::string* mod;
    };

    std::string where() const { return *mod_ + "/" + kFile + ", line " + std::to_string(line_) + ": "; }
    void note(const std::string& text) { notes_.push_back(where() + text); }

    // --- Changing data ---

    void write(std::span<std::uint8_t> where, std::span<const std::uint8_t> bytes, const std::string& what) {
        // Only where another mod has been in the same 64 bytes the exact places have to be compared.
        bool shared = false;
        const auto begin = reinterpret_cast<std::uintptr_t>(where.data());
        for (auto block = begin / 64U; block <= (begin + where.size() - 1U) / 64U; ++block) {
            const auto [owner, fresh] = blocks_.try_emplace(block, mod_);
            shared = shared || (!fresh && owner->second != mod_);
        }
        if (shared) for (const auto& change : changes_) {
            if (change.mod == mod_ || change.where.data() + change.where.size() <= where.data() || where.data() + where.size() <= change.where.data())
                continue;
            if (std::equal(bytes.begin(), bytes.end(), where.begin())) continue;
            if (clashes_.insert(*change.mod + "+" + *mod_).second)
                note(what + " was already changed by " + *change.mod + "; " + *mod_ + " counts here, because it comes later");
        }
        changes_.push_back({where, {where.begin(), where.end()}, mod_});
        std::copy(bytes.begin(), bytes.end(), where.begin());
    }
    void undo() {
        for (; changes_.size() > changes_from_; changes_.pop_back())
            std::copy(changes_.back().before.begin(), changes_.back().before.end(), changes_.back().where.begin());
    }
    // The ROM at a program address: P1 from 0, P2 from 0x100000.
    std::span<std::uint8_t> rom(std::uint32_t address, std::size_t size) {
        if (address >= kRamFirst && address < kRamEnd)
            fail(hex(address) + " is work RAM, which only rules can change (frame: ...)");
        if (address + size > kRomEnd || (address < kRamFirst && address + size > kRamFirst)) fail(hex(address) + " is outside the ROM");
        return address < kRamFirst ? data_.p1.subspan(address, size) : data_.p2.subspan(address - kRamFirst, size);
    }
    void write_rom(std::uint32_t address, std::span<const std::uint8_t> bytes) {
        for (std::uint32_t i = 0U; i < bytes.size(); ++i)
            if (is_program_code(address + i)) {
                note(hex(address + i) + " is program code. The native game does not read it, so this has no effect; a rule may do it");
                break;
            }
        write(rom(address, bytes.size()), bytes, hex(address));
    }

    // --- Lines ---

    void take(std::string_view line, bool pictures) {
        const auto keyword = line.substr(0U, std::min(line.find_first_of(" \t:="), line.size()));
        if (ModRules::takes(keyword)) {
            std::string error;
            if (pictures) return;
            if (!out_.rules.add(line, error)) fail(error);
            out_.rules_text.append(line).push_back('\n');
            return;
        }
        const bool picture = keyword == "sprite" || keyword == "tiles" || keyword == "fix";
        if (picture != pictures) return;
        const auto equals = find_outside(line, "=");
        if (equals == std::string_view::npos) fail("do not understand \"" + std::string(line.substr(0U, 40U)) + "\"");
        const auto left = words(line.substr(0U, equals));
        const auto right = trim(line.substr(equals + 1U));
        if (left.size() < 2U || right.empty()) fail("the line is not complete");
        if (keyword == "byte") return values(left, right, 1U);
        if (keyword == "word") return values(left, right, 2U);
        if (keyword == "long") return values(left, right, 4U);
        if (keyword == "text") return text(left, right);
        if (keyword == "palette") return palette(left, right);
        if (keyword == "sound" || keyword == "music") return sound(left, right, keyword == "music");
        if (keyword == "sprite") return sprite(left, right);
        if (picture) return tiles(left, right, keyword == "fix");
        fail("unknown word: " + std::string(keyword));
    }

    // byte|word|long ADDRESS [was N, ...] = N, ...
    void values(const std::vector<std::string_view>& left, std::string_view right, std::size_t size) {
        const auto address = number(left[1], kRomEnd, "an address");
        if (size > 1U && (address & 1U) != 0U) fail("a word or long begins at an even address");
        const auto bytes_of = [size](std::string_view list) {
            std::vector<std::uint8_t> bytes;
            for (const auto part : split(list, ',')) {
                const auto value = read_number(part);
                if (!value) fail("expected a number instead of \"" + std::string(part) + "\"");
                const auto limit = std::int64_t{1} << (8U * size);
                if (*value >= limit || *value < -limit / 2) fail(std::string(part) + " does not fit");
                for (std::size_t i = size; i-- != 0U;) bytes.push_back(static_cast<std::uint8_t>(*value >> (8U * i)));
            }
            return bytes;
        };
        if (left.size() > 2U) {
            if (left[2] != "was" || left.size() < 4U) fail("expected was or =");
            const auto begin = static_cast<std::size_t>(left[3].data() - left[0].data());
            const std::string_view all(left[0].data(), static_cast<std::size_t>(left.back().data() - left[0].data()) + left.back().size());
            const auto expected = bytes_of(all.substr(begin));
            const auto there = rom(address, expected.size());
            if (!std::equal(expected.begin(), expected.end(), there.begin())) fail("something else is at " + hex(address));
        }
        write_rom(address, bytes_of(right));
    }

    // text ADDRESS [was "..."] = "..."
    void text(const std::vector<std::string_view>& left, std::string_view right) {
        const auto address = number(left[1], kRomEnd, "an address");
        std::size_t length = 0U;
        if (left.size() > 2U) {
            if (left[2] != "was" || left.size() != 4U) fail("expected was \"...\" or =");
            const auto expected = unquote(left[3]);
            length = expected.size();
            if (!std::ranges::equal(rom(address, length), expected, {}, {}, [](char c) { return static_cast<std::uint8_t>(c); }))
                fail("something else is at " + hex(address));
        } else {
            constexpr std::size_t kLongest = 80U;
            const auto from = address < kRamFirst ? data_.p1.subspan(address) : data_.p2.subspan(address - kRamFirst);
            while (length < std::min(kLongest, from.size()) && from[length] != 0U) ++length;
            if (length == 0U || length == kLongest) fail("no text ends behind " + hex(address) + "; say what is there: text ... was \"...\" = \"...\"");
        }
        const auto made = unquote(right);
        if (made.size() > length) fail("the text is too long: there is room for " + std::to_string(length) + " characters");
        std::vector<std::uint8_t> bytes(length, std::uint8_t{' '});
        std::ranges::transform(made, bytes.begin(), [](char c) { return static_cast<std::uint8_t>(c); });
        if (std::ranges::any_of(bytes, [](std::uint8_t byte) { return byte < 0x20U || byte > 0x7EU; }))
            fail("only letters, digits and signs of plain English can be written");
        write_rom(address, bytes);
    }

    // --- Colours ---

    std::span<std::uint8_t> colours_of(std::uint32_t palette) {
        return data_.p2.subspan(kPalettes + palette * kPaletteBytes, kPaletteBytes);
    }
    static std::uint32_t palette_number(std::string_view text) { return number(text, kPaletteCount, "the number of a palette"); }
    static Colour colour(std::span<const std::uint8_t> palette, std::size_t index) {
        return Colour(static_cast<std::uint16_t>(palette[index * 2U] << 8U | palette[index * 2U + 1U]));
    }
    static Colour read_colour(std::string_view text) {
        std::uint32_t rgb = 0U;
        const auto digits = text.starts_with('#') ? text.substr(1U) : std::string_view{};
        const auto [end, code] = std::from_chars(digits.data(), digits.data() + digits.size(), rgb, 16);
        if (digits.size() != 6U || code != std::errc{} || end != digits.data() + digits.size())
            fail("expected a colour like #FF8000 instead of \"" + std::string(text) + "\"");
        return Colour::from_rgb(rgb);
    }
    static Colour turned(const Colour& from, double degrees) {
        const double r = from.red, g = from.green, b = from.blue;
        const double high = std::max({r, g, b}), low = std::min({r, g, b}), range = high - low;
        if (range == 0.0) return from;
        const double sector = high == r ? (g - b) / range : high == g ? 2.0 + (b - r) / range : 4.0 + (r - g) / range;
        const double hue = std::fmod(sector * 60.0 + degrees + 720.0, 360.0) / 60.0;
        const double middle = range * (1.0 - std::abs(std::fmod(hue, 2.0) - 1.0));
        constexpr std::array<std::array<int, 3>, 6> order{{{2, 1, 0}, {1, 2, 0}, {0, 2, 1}, {0, 1, 2}, {1, 0, 2}, {2, 0, 1}}};
        const auto channel = [&](std::size_t which) {
            const int part = order[static_cast<std::size_t>(hue) % 6U][which];
            return static_cast<int>(std::lround(low + (part == 2 ? range : part == 1 ? middle : 0.0)));
        };
        Colour made = from;
        made.red = channel(0U);
        made.green = channel(1U);
        made.blue = channel(2U);
        return made;
    }

    // palette N [colour C] = #RRGGBB, ...; palette N = "picture.png"; palette N = palette M; palette N hue = DEGREES
    void palette(const std::vector<std::string_view>& left, std::string_view right) {
        const auto which = palette_number(left[1]);
        const auto there = colours_of(which);
        std::vector<std::uint8_t> bytes(there.begin(), there.end());
        const auto put = [&bytes](std::size_t index, const Colour& made) {
            bytes[index * 2U] = static_cast<std::uint8_t>(made.raw() >> 8U);
            bytes[index * 2U + 1U] = static_cast<std::uint8_t>(made.raw());
        };
        if (left.size() == 3U && left[2] == "hue") {
            const auto degrees = read_number(right.starts_with('+') ? right.substr(1U) : right);
            if (!degrees || std::abs(*degrees) > 360) fail("expected degrees from -360 to 360");
            for (std::size_t i = 1U; i < 16U; ++i) put(i, turned(colour(bytes, i), static_cast<double>(*degrees)));
        } else if (left.size() == 2U && right.starts_with("palette")) {
            const auto from = palette_number(trim(right.substr(7U)));
            std::copy_n(palettes_.begin() + static_cast<std::ptrdiff_t>(from * kPaletteBytes), kPaletteBytes, bytes.begin());
        } else if (left.size() == 2U && right.starts_with('"')) {
            const auto picture = read_picture(right);
            if (picture.colours.empty()) fail("the picture has no palette of its own");
            for (std::size_t i = 1U; i < std::min<std::size_t>(16U, picture.colours.size()); ++i) put(i, Colour::from_rgb(picture.colours[i]));
        } else {
            std::size_t index = 1U;
            if (left.size() == 4U && (left[2] == "colour" || left[2] == "color")) index = number(left[3], 16U, "the number of a colour");
            else if (left.size() != 2U) fail("expected colour, hue or =");
            for (const auto part : split(right, ',')) {
                if (index >= 16U) fail("a palette has only 16 colours");
                put(index++, read_colour(part));
            }
        }
        write(there, bytes, "palette " + hex(which));
    }

    // --- Pictures ---

    std::vector<std::uint8_t> read(std::string_view quoted) const {
        const auto name = unquote(quoted);
        const auto path = to_path(name);
        if (path.empty() && !name.empty()) fail("the name of the file cannot be read: save mod.txt as UTF-8");
        if (path.empty() || path.has_root_path() || std::ranges::find(path, std::filesystem::path("..")) != path.end())
            fail("a mod can only use files of its own folder");
        auto data = read_file(folder_ / path);
        if (data.empty()) fail("cannot read " + std::string(name));
        return data;
    }
    Picture read_picture(std::string_view quoted) const {
        Picture picture;
        std::string error;
        if (!read_png(read(quoted), picture, error)) fail(std::string(unquote(quoted)) + " " + error);
        return picture;
    }
    // The picture as colour numbers of a palette; 0 is transparent.
    std::vector<std::uint8_t> numbers(const Picture& picture, std::optional<std::uint32_t> palette) {
        std::vector<std::uint8_t> out(picture.pixels.size());
        if (!palette) {
            if (picture.index.empty() || std::ranges::any_of(picture.index, [](std::uint8_t index) { return index > 15U; }))
                fail("the picture does not have a palette of 16 colours; name the game's palette: ... palette 0x20E = ...");
            return picture.index;
        }
        const auto game = colours_of(*palette);
        std::map<std::uint32_t, std::uint8_t> known;    // number of the picture's colour in the high byte
        std::size_t strange = 0U;
        for (std::size_t i = 0U; i < out.size(); ++i) {
            const auto pixel = picture.pixels[i];
            // Magenta marks what is transparent in the pictures of tools/mod_tool.py, for programs that lose transparency.
            if ((pixel >> 24U) < 0x80U || (pixel & 0xFFFFFFU) == 0xFF00FFU) continue;
            const std::uint32_t number = picture.index.empty() ? 0U : picture.index[i];
            const auto wanted = Colour::from_rgb(pixel);
            const auto [found, fresh] = known.try_emplace(number << 24U | wanted.raw(), std::uint8_t{0});
            if (fresh) {
                std::size_t best = number > 0U && number < 16U && colour(game, number).raw() == wanted.raw() ? number : 1U;
                for (std::size_t other = 1U; other < 16U; ++other)
                    if (colour(game, other).distance(wanted) < colour(game, best).distance(wanted)) best = other;
                found->second = static_cast<std::uint8_t>(best);
            }
            out[i] = found->second;
            if (colour(game, out[i]).raw() != wanted.raw()) ++strange;
        }
        if (strange != 0U)
            note(std::to_string(strange) + " pixels have colours that palette " + hex(*palette) + " does not have; the nearest ones are used");
        return out;
    }
    static std::optional<std::uint32_t> palette_option(const std::vector<std::string_view>& left) {
        if (left.size() == 2U) return std::nullopt;
        if (left.size() != 4U || left[2] != "palette") fail("expected palette or =");
        return palette_number(left[3]);
    }

    // A tile that looks as it did in the ROM is left alone, so that an unchanged picture never undoes a change to a tile that
    // two pictures share.
    void write_tile(std::uint32_t code, const Tile& pixels, const std::string& what) {
        std::array<std::uint8_t, 128> bytes{};
        for (std::size_t y = 0U; y < 16U; ++y)
            for (std::size_t x = 0U; x < 16U; ++x)
                for (std::size_t plane = 0U; plane < 4U; ++plane)
                    if ((pixels[y * 16U + x] >> plane & 1U) != 0U) {
                        auto& byte = bytes[(plane / 2U) * 64U + (x < 8U ? 32U : 0U) + y * 2U + plane % 2U];
                        byte = static_cast<std::uint8_t>(byte | 1U << (x % 8U));
                    }
        const std::size_t pair = (code >> 17U & 1U) * 2U, at = std::size_t{code & 0x1FFFFU} * 64U;
        const std::array halves{data_.sprites[pair].subspan(at, 64U), data_.sprites[pair + 1U].subspan(at, 64U)};
        auto [first, fresh] = first_tiles_.try_emplace(code);
        if (fresh) for (std::size_t half = 0U; half < 2U; ++half) std::copy_n(halves[half].begin(), 64U, first->second.begin() + static_cast<std::ptrdiff_t>(half * 64U));
        if (bytes == first->second) return;
        const auto [owner, alone] = tile_owners_.try_emplace(code, what);
        const bool same = std::equal(halves[0].begin(), halves[0].end(), bytes.begin()) && std::equal(halves[1].begin(), halves[1].end(), bytes.begin() + 64);
        if (!alone && !same && clashes_.insert(owner->second + "+" + what).second)
            note(what + " and " + owner->second + " share tile " + hex(code) + " but change it differently; the later one counts");
        for (std::size_t half = 0U; half < 2U; ++half)
            write(halves[half], std::span<const std::uint8_t>(bytes).subspan(half * 64U, 64U), "tile " + hex(code));
    }

    // sprite ADDRESS [palette N] = "picture.png"
    void sprite(const std::vector<std::string_view>& left, std::string_view right) {
        const auto address = number(left[1], kRomEnd, "the address of a sprite");
        if (sprites_.empty()) list_sprites();
        if (address < kRamFirst || !std::ranges::binary_search(sprites_, address - kRamFirst)) fail("no sprite begins at " + hex(address));
        const auto picture = read_picture(right);
        const auto pixels = numbers(picture, palette_option(left));

        struct Block { int x, y, columns, rows; std::size_t codes; };
        const auto word = [this](std::size_t at) { return static_cast<std::uint16_t>(data_.p2[at] << 8U | data_.p2[at + 1U]); };
        std::size_t at = address - kRamFirst;
        const unsigned count = data_.p2[at], attribute = data_.p2[at + 1U];
        at += 2U;
        std::vector<Block> blocks;
        int west = 0x7FFF, north = 0x7FFF, east = -0x8000, south = -0x8000;
        for (unsigned i = 0U; i < count; ++i) {
            // Another line may have written over it.
            const auto room = std::size_t{kSpriteRecordsEnd} - std::min<std::size_t>(at, kSpriteRecordsEnd);
            if (room < 6U || room - 6U < std::size_t{data_.p2[at + 4U]} * data_.p2[at + 5U] * 2U) fail("the sprite at " + hex(address) + " is broken");
            const Block block{static_cast<std::int16_t>(word(at)), -static_cast<std::int16_t>(word(at + 2U)), data_.p2[at + 4U], data_.p2[at + 5U], at + 6U};
            blocks.push_back(block);
            west = std::min(west, block.x);
            north = std::min(north, block.y);
            east = std::max(east, block.x + block.columns * 16);
            south = std::max(south, block.y + block.rows * 16);
            at = block.codes + static_cast<std::size_t>(block.columns * block.rows) * 2U;
        }
        const auto width = static_cast<unsigned>(east - west), height = static_cast<unsigned>(south - north);
        if (picture.width != width || picture.height != height)
            fail("the picture has to be " + std::to_string(width) + " x " + std::to_string(height) + " pixels like the original; it is " +
                 std::to_string(picture.width) + " x " + std::to_string(picture.height));
        const auto name = "sprite " + hex(address);
        for (const auto& block : blocks) {
            auto codes = block.codes;
            for (int column = 0; column < block.columns; ++column)
                for (int row = 0; row < block.rows; ++row, codes += 2U) {
                    Tile tile{};
                    for (unsigned i = 0U; i < 256U; ++i) {
                        const unsigned x = i % 16U, y = i / 16U;
                        const auto from = static_cast<std::size_t>(block.y - north + row * 16 + static_cast<int>(y)) * width +
                            static_cast<std::size_t>(block.x - west + column * 16 + static_cast<int>(x));
                        tile[((attribute & 2U) != 0U ? 15U - y : y) * 16U + ((attribute & 1U) != 0U ? 15U - x : x)] = pixels[from];
                    }
                    write_tile((attribute & 0x30U) << 12U | word(codes), tile, name);
                }
        }
    }
    void list_sprites() {
        for (std::size_t at = 0U; at + 2U < kSpriteRecordsEnd;) {
            sprites_.push_back(static_cast<std::uint32_t>(at));
            const unsigned count = data_.p2[at];
            at += 2U;
            for (unsigned i = 0U; i < count && at + 6U <= kSpriteRecordsEnd; ++i) at += 6U + std::size_t{data_.p2[at + 4U]} * data_.p2[at + 5U] * 2U;
        }
    }

    // tiles N [N ...] [palette N] = "picture.png" and fix N ...: tiles of 16 or 8 pixels, row by row. N-M are all from N to M;
    // a single number stands for as many as the picture has.
    void tiles(std::vector<std::string_view> left, std::string_view right, bool fix) {
        const unsigned size = fix ? 8U : 16U, limit = fix ? kFixTiles : kSpriteTiles;
        const auto option = std::ranges::find(left, std::string_view("palette"));
        std::vector<std::uint32_t> codes;
        for (auto part = left.begin() + 1; part != option; ++part) {
            const auto dash = part->find('-');
            const auto from = number(part->substr(0U, dash), limit, "the number of a tile");
            const auto to = dash == std::string_view::npos ? from : number(part->substr(dash + 1U), limit, "the number of a tile");
            if (to < from) fail("the numbers of " + std::string(*part) + " are the wrong way round");
            for (auto code = from; code <= to; ++code) codes.push_back(code);
        }
        const bool alone = codes.size() == 1U && option == left.begin() + 2 && left[1].find('-') == std::string_view::npos;
        if (codes.empty()) fail("the number of a tile is missing");
        left.erase(left.begin() + 2, option);
        const auto first = codes.front();
        const auto picture = read_picture(right);
        if (picture.width % size != 0U || picture.height % size != 0U)
            fail("width and height have to be multiples of " + std::to_string(size));
        const unsigned columns = picture.width / size, rows = picture.height / size;
        if (alone) while (codes.size() < std::size_t{columns} * rows) codes.push_back(codes.back() + 1U);
        if (codes.back() >= limit) fail("there are not that many tiles");
        if (codes.size() > std::size_t{columns} * rows || codes.size() + columns <= std::size_t{columns} * rows)
            fail("the picture has " + std::to_string(columns * rows) + " tiles, the line names " + std::to_string(codes.size()));
        const auto pixels = numbers(picture, palette_option(left));
        const auto name = std::string(left[0]) + " " + hex(first);
        for (unsigned number = 0U; number < codes.size(); ++number) {
            const auto corner = std::size_t{number / columns} * size * picture.width + std::size_t{number % columns} * size;
            if (!fix) {
                Tile tile{};
                for (std::size_t i = 0U; i < 256U; ++i) tile[i] = pixels[corner + i / 16U * picture.width + i % 16U];
                write_tile(codes[number], tile, name);
                continue;
            }
            // Two pixels a byte, columns in the order 4-5, 6-7, 0-1, 2-3.
            std::array<std::uint8_t, 32> bytes{};
            constexpr std::array<std::size_t, 4> pairs{16U, 24U, 0U, 8U};
            for (std::size_t i = 0U; i < 64U; ++i) {
                auto& byte = bytes[pairs[i % 8U / 2U] + i / 8U];
                byte = static_cast<std::uint8_t>(byte | pixels[corner + i / 8U * picture.width + i % 8U] << (i % 2U * 4U));
            }
            write(data_.fix.subspan(std::size_t{codes[number]} * 32U, 32U), bytes, "fix tile " + hex(codes[number]));
        }
    }

    // --- Sounds ---

    // Such as 12.345. Not every C++ library reads fractions with from_chars yet. Whole numbers of 15 digits are exact in a double, so
    // that only the division rounds.
    static double seconds(std::string_view text) {
        double digits = 0.0, parts = 1.0;
        std::size_t count = 0U;
        bool point = false;
        for (const char letter : text) {
            if (letter == '.' && !point) {
                point = true;
            } else if (letter >= '0' && letter <= '9' && ++count <= 15U) {
                digits = digits * 10.0 + (letter - '0');
                if (point) parts *= 10.0;
            } else {
                count = 0U;
                break;
            }
        }
        if (count == 0U || digits / parts >= 3600.0) fail("expected seconds after from");
        return digits / parts;
    }

    // sound|music REQUEST [volume PERCENT] [once] [loop [from SECONDS]] = "sound.wav"
    void sound(const std::vector<std::string_view>& left, std::string_view right, bool music) {
        const auto request = number(left[1], 0x2000U, "the number of a sound");
        if ((request < 0x1000U) != music) fail(music ? "songs have numbers below 0x1000; use sound" : "numbers below 0x1000 are songs; use music");
        if ((request & 0xFFU) < 0x20U) fail("the number of a sound ends in 0x20 to 0xFF");
        hal::ReplacementSound made{.request = static_cast<std::uint16_t>(request), .loops = music};
        double from = 0.0;
        for (std::size_t i = 2U; i < left.size(); ++i) {
            if (left[i] == "volume" && i + 1U < left.size()) made.volume = static_cast<std::uint16_t>(number(left[++i], 401U, "a volume in percent") * 0x100U / 100U);
            else if (left[i] == "once") made.loops = false;
            else if (left[i] == "loop") made.loops = true;
            else if (left[i] == "from" && i + 1U < left.size() && left[i - 1U] == "loop") {
                from = seconds(left[++i]);
            } else fail("do not understand \"" + std::string(left[i]) + "\"");
        }
        Recording recording;
        std::string error;
        if (!read_wav(read(right), recording, error)) fail(std::string(unquote(right)) + " " + error);
        made.step = static_cast<std::uint64_t>(recording.rate / hal::kAudioRateHz * 4294967296.0);
        made.loop_from = static_cast<std::size_t>(from * recording.rate);
        if (made.loops && made.loop_from >= recording.samples.size() / 2U) fail("the sound is shorter than that");
        for (const auto& other : out_.sounds)
            if (other.request == made.request) note("sound " + hex(request) + " is replaced twice; the last one counts");
        out_.recordings.push_back(std::move(recording.samples));
        made.samples = out_.recordings.back();
        out_.sounds.push_back(made);
    }

    FileStorage::Data data_;
    const std::filesystem::path& directory_;
    ModSet& out_;
    std::vector<std::uint8_t> palettes_;        // as in the ROM
    std::vector<std::uint32_t> sprites_{};      // where their records begin in P2
    std::map<std::uint32_t, std::array<std::uint8_t, 128>> first_tiles_{};
    std::map<std::uint32_t, std::string> tile_owners_{};
    std::vector<Change> changes_{};
    std::unordered_map<std::uintptr_t, const std::string*> blocks_{};   // who changed these 64 bytes first
    std::size_t changes_from_ = 0U;
    std::set<std::string> clashes_{};
    std::vector<std::string> messages_{}, notes_{};
    const std::string* mod_ = nullptr;
    std::filesystem::path folder_{};
    unsigned line_ = 0U;
};

struct CodeRange { std::uint32_t first, end; };
constexpr CodeRange kCode[] = {
#include "program_code.inc"
};

}  // namespace

bool is_program_code(std::uint32_t address) {
    const auto after = std::ranges::upper_bound(kCode, address, {}, &CodeRange::first);
    return after != std::begin(kCode) && address < std::prev(after)->end;
}

bool is_mod_id(std::string_view id) {
    return !id.empty() && std::ranges::all_of(id, [](char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_' || c == '-'; });
}

std::vector<std::string> split_mod_list(std::string_view list) {
    std::vector<std::string> ids;
    while (!list.empty()) {
        const auto end = std::min(list.find_first_of(",+"), list.size());
        if (const auto id = trim(list.substr(0U, end)); !id.empty() && std::ranges::find(ids, id) == ids.end()) ids.emplace_back(id);
        list.remove_prefix(std::min(end + 1U, list.size()));
    }
    return ids;
}

std::vector<ModInfo> find_mods(const std::filesystem::path& directory) {
    std::vector<ModInfo> found;
    std::error_code error;
    for (std::filesystem::directory_iterator at(directory, error), end; !error && at != end; at.increment(error)) {
        const auto& entry = *at;
        std::error_code ignored;
        ModInfo info{.id = shown(entry.path().filename())};
        if (!is_mod_id(info.id) || !std::filesystem::is_regular_file(entry.path() / kFile, ignored)) continue;
        for (const auto& line : read_lines(entry.path() / kFile)) (void)take_info(info, line.text);
        if (info.name.empty()) info.name = info.id;
        found.push_back(std::move(info));
    }
    std::ranges::sort(found, {}, &ModInfo::id);
    return found;
}

std::string ModSet::names() const {
    std::string text;
    for (const auto& mod : active) text += (text.empty() ? "" : "+") + mod.id;
    return text;
}

bool load_mods(const FileStorage::Data& data, const std::filesystem::path& directory, std::span<const std::string> ids, ModSet& out) {
    out = {};
    if (ids.empty()) return true;
    Loader loader(data, directory, out);
    bool good = true;
    for (const auto& id : ids) good = loader.load(id) && good;
    loader.finish();
    out.rules.reset();
    return good;
}

}  // namespace mslug2::runtime
