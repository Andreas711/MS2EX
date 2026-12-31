// Unit tests of the mod layer: picture and sound files, rules, the loader, the menu and the places of players 3 and 4. Synthetic data only: no ROM set.
// tools/check_mods.py and tools/check_four_players.py check the same with the real one.

#include "mslug2/runtime/file_storage.h"
#include "mslug2/runtime/mod_files.h"
#include "mslug2/runtime/mod_menu.h"
#include "mslug2/runtime/mod_rules.h"
#include "mslug2/runtime/mods.h"
#include "mslug2/runtime/second_pair.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <string_view>
#include <vector>

namespace {

using namespace mslug2;
using namespace mslug2::runtime;
using Bytes = std::vector<std::uint8_t>;

int failures = 0;

void check(bool condition, const std::string& what, int line) {
    if (condition) return;
    ++failures;
    std::cerr << "mod_tests.cpp:" << line << ": " << what << '\n';
}
#define CHECK(condition) check((condition), #condition, __LINE__)

void put32(Bytes& out, std::uint32_t value) {
    for (int shift = 24; shift >= 0; shift -= 8) out.push_back(static_cast<std::uint8_t>(value >> shift));
}
void put_little(Bytes& out, std::uint32_t value, int bytes) {
    for (int i = 0; i < bytes; ++i) out.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
}
std::uint32_t crc(std::span<const std::uint8_t> data) {
    std::uint32_t value = 0xFFFFFFFFU;
    for (const auto byte : data) {
        value ^= byte;
        for (int i = 0; i < 8; ++i) value = value >> 1U ^ ((value & 1U) != 0U ? 0xEDB88320U : 0U);
    }
    return ~value;
}
void chunk(Bytes& out, std::string_view kind, const Bytes& data) {
    put32(out, static_cast<std::uint32_t>(data.size()));
    Bytes body(kind.begin(), kind.end());
    body.insert(body.end(), data.begin(), data.end());
    out.insert(out.end(), body.begin(), body.end());
    put32(out, crc(body));
}
// `rows` with their filter bytes, in stored blocks.
Bytes make_png(unsigned width, unsigned height, unsigned depth, unsigned colour_type, const Bytes& rows, const Bytes& palette = {}) {
    Bytes out{0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    Bytes header;
    put32(header, width);
    put32(header, height);
    for (const unsigned value : {depth, colour_type, 0U, 0U, 0U}) header.push_back(static_cast<std::uint8_t>(value));
    chunk(out, "IHDR", header);
    if (!palette.empty()) chunk(out, "PLTE", palette);
    if (!palette.empty()) chunk(out, "tRNS", {0U});
    Bytes packed{0x78, 0x01, 0x01};
    const auto size = static_cast<std::uint32_t>(rows.size());
    put_little(packed, size, 2);
    put_little(packed, ~size, 2);
    packed.insert(packed.end(), rows.begin(), rows.end());
    std::uint32_t a = 1U, b = 0U;
    for (const auto byte : rows) { a = (a + byte) % 65521U; b = (b + a) % 65521U; }
    put32(packed, b << 16U | a);
    chunk(out, "IDAT", packed);
    chunk(out, "IEND", {});
    return out;
}

void test_png() {
    Picture picture;
    std::string error;
    // Two pixels of 24 bits, the second one as the difference to the first.
    CHECK(read_png(make_png(2U, 1U, 8U, 2U, {1U, 10U, 20U, 30U, 1U, 1U, 1U}), picture, error));
    CHECK(picture.width == 2U && picture.height == 1U && picture.index.empty());
    CHECK((picture.pixels == std::vector<std::uint32_t>{0xFF0A141EU, 0xFF0B151FU}));
    // Eight pixels of one bit with a palette whose first colour is transparent.
    CHECK(read_png(make_png(8U, 1U, 1U, 3U, {0U, 0x81U}, {255U, 0U, 255U, 1U, 2U, 3U}), picture, error));
    CHECK((picture.index == Bytes{1U, 0U, 0U, 0U, 0U, 0U, 0U, 1U}) && picture.colours.size() == 2U);
    CHECK((picture.pixels[1] >> 24U) == 0U && picture.pixels[0] == 0xFF010203U);
    CHECK(!read_png(Bytes{1U, 2U, 3U}, picture, error) && !error.empty());

    // Damaged files are refused or read, but never read beyond their end.
    const auto whole = make_png(8U, 4U, 8U, 6U, Bytes(4U * 33U, 0U));
    std::mt19937 random(7U);
    for (int i = 0; i < 20000; ++i) {
        auto damaged = whole;
        for (unsigned change = 0U; change < 1U + random() % 4U; ++change) damaged[random() % damaged.size()] = static_cast<std::uint8_t>(random());
        if (random() % 3U == 0U) damaged.resize(random() % damaged.size());
        (void)read_png(damaged, picture, error);
    }
}

Bytes make_wav(unsigned format, unsigned channels, unsigned rate, unsigned bits, const Bytes& data) {
    Bytes out{'R', 'I', 'F', 'F'};
    put_little(out, static_cast<std::uint32_t>(36U + data.size()), 4);
    for (const char c : std::string_view("WAVEfmt ")) out.push_back(static_cast<std::uint8_t>(c));
    put_little(out, 16U, 4);
    put_little(out, format, 2);
    put_little(out, channels, 2);
    put_little(out, rate, 4);
    put_little(out, rate * channels * bits / 8U, 4);
    put_little(out, channels * bits / 8U, 2);
    put_little(out, bits, 2);
    for (const char c : std::string_view("data")) out.push_back(static_cast<std::uint8_t>(c));
    put_little(out, static_cast<std::uint32_t>(data.size()), 4);
    out.insert(out.end(), data.begin(), data.end());
    return out;
}

void test_wav() {
    Recording recording;
    std::string error;
    CHECK(read_wav(make_wav(1U, 2U, 22050U, 16U, {0x01, 0x00, 0xFF, 0xFF, 0x00, 0x40, 0x00, 0xC0}), recording, error));
    CHECK(recording.rate == 22050U && (recording.samples == std::vector<std::int16_t>{1, -1, 16384, -16384}));
    CHECK(read_wav(make_wav(1U, 1U, 8000U, 8U, {0x80, 0xC0}), recording, error));
    CHECK((recording.samples == std::vector<std::int16_t>{0, 0, 16384, 16384}));
    CHECK(!read_wav(make_wav(2U, 1U, 8000U, 4U, {0x80, 0xC0}), recording, error) && !error.empty());
    std::mt19937 random(3U);
    const auto whole = make_wav(1U, 2U, 22050U, 24U, Bytes(60U, 1U));
    for (int i = 0; i < 20000; ++i) {
        auto damaged = whole;
        for (unsigned change = 0U; change < 1U + random() % 4U; ++change) damaged[random() % damaged.size()] = static_cast<std::uint8_t>(random());
        if (random() % 3U == 0U) damaged.resize(random() % damaged.size());
        (void)read_wav(damaged, recording, error);
    }
}

struct Machine {
    std::unique_ptr<recomp::CartridgeRam> ram = std::make_unique<recomp::CartridgeRam>();
    Bytes p1 = Bytes(0x100000U), p2 = Bytes(0x200000U);
    ModRules rules{};

    Machine() { ram->bytes[0xFDAFU] = 2U; rules.begin_mod(); }
    bool add(std::string_view line) { return rules.add(line, error); }
    void frame() { rules.run_frame(*ram, p1, p2, 0U); }
    bool before(std::uint32_t actor, std::uint32_t state) { return rules.before_actor({*ram, p1, p2, actor, state, 0U}); }
    std::uint32_t word(std::size_t at) const { return static_cast<std::uint32_t>(ram->bytes[at] << 8U | ram->bytes[at + 1U]); }
    std::string error{};
};

// The value of an expression, through a word of work RAM.
std::int32_t value_of(const std::string& expression, std::uint32_t self = 0x100200U) {
    Machine machine;
    machine.ram->bytes[0x200U + 0x4FU] = 7U;    // hit_points of `self`
    machine.p1[5] = 200U;
    machine.p2[0x100001U] = 9U;
    if (!machine.add("before 0x1234: long(0x100100) = " + expression)) { std::cerr << expression << ": " << machine.error << '\n'; return -99999; }
    machine.rules.reset();
    machine.before(self, 0x1234U);
    const auto* const at = &machine.ram->bytes[0x100U];
    return static_cast<std::int32_t>(std::uint32_t{at[0]} << 24U | std::uint32_t{at[1]} << 16U | std::uint32_t{at[2]} << 8U | at[3]);
}

void test_expressions() {
    const std::array<std::pair<const char*, std::int32_t>, 25> cases{{
        {"1 + 2 * 3", 7}, {"(1 + 2) * 3", 9}, {"10 - 3 - 2", 5}, {"-5 + 2", -3}, {"0x10 | 1", 17}, {"6 & 3", 2}, {"1 << 4", 16},
        {"-16 >> 2", -4}, {"7 / 2", 3}, {"7 % 4", 3}, {"7 / 0", 0}, {"3 > 2 && 1 == 1", 1}, {"0 || 0", 0}, {"!5", 0}, {"~0", -1},
        {"min(3, 9)", 3}, {"max(3, 9)", 9}, {"abs(-4)", 4}, {"hit_points", 7}, {"byte(5)", 200}, {"sbyte(5)", -56},
        {"byte(0x200001)", 9}, {"self - 0x100000", 0x200}, {"4 & 6 == 4", 1}, {"playing", 1},
    }};
    for (const auto& [text, value] : cases) check(value_of(text) == value, std::string(text) + " is " + std::to_string(value_of(text)), __LINE__);
    CHECK(value_of("random(10) < 10") == 1);
    // Far beyond what fits: no trap, whatever comes out.
    (void)value_of("0xFFFFFFFF * 0xFFFFFFFF * 0xFFFFFFFF * 0xFFFFFFFF");
    (void)value_of("(0 - 0x80000000 << 31) / -1");
    (void)value_of("byte(self * 0xFFFF) + long(self + 0xFFFE) + long(self + 0x1FFDFD)");
}

void test_rules() {
    Machine machine;
    CHECK(machine.add("let ammo = word(0x100010)") && machine.add("var count = 2"));
    CHECK(machine.add("frame if ammo < 10: ammo += 3; count *= 2; word(0x100020) = count"));
    CHECK(machine.add("before 0x4000, 0x5000 if hit_points == 0: hit_points = 5"));
    CHECK(machine.add("skip 0x6000 if x > 0"));
    machine.rules.reset();
    machine.frame();
    CHECK(machine.word(0x10U) == 3U && machine.word(0x20U) == 4U);
    machine.ram->bytes[0x11U] = 20U;
    machine.frame();
    CHECK(machine.word(0x10U) == 20U && machine.word(0x20U) == 4U);
    CHECK(machine.before(0x100300U, 0x4002U) && machine.word(0x34EU) == 0U);
    CHECK(machine.before(0x100300U, 0x5000U) && machine.word(0x34EU) == 5U);
    CHECK(machine.before(0x100300U, 0x6000U));
    machine.ram->bytes[0x329U] = 1U;
    CHECK(!machine.before(0x100300U, 0x6000U));
    // Back to the first values, and nothing at all while nobody plays.
    machine.rules.reset();
    machine.ram->bytes[0x11U] = 0U;
    machine.frame();
    CHECK(machine.word(0x20U) == 4U);
    machine.ram->bytes[0xFDAFU] = 1U;
    machine.ram->bytes[0x11U] = 0U;
    machine.frame();
    CHECK(machine.word(0x10U) == 0U);

    for (const char* const wrong : {"frame", "frame:", "frame: 5 = 3", "frame: ammo", "frame: ammo = ", "frame: nothing = 3", "frame: ammo = 1 +",
                                    "frame: byte(3) = 1 2", "let 5 = 3", "var ammo = 3", "before : ammo = 1", "skip any: ammo = 3", "after any if: x = 1",
                                    "frame: ammo = 99999999999", "frame: byte(0xFFFFFFFF) = 1"}) {
        Machine other;
        CHECK(other.add("let ammo = word(0x100010)"));
        const auto size = other.rules.size();
        check(!other.add(wrong) && !other.error.empty() && other.rules.size() == size, std::string("accepted: ") + wrong, __LINE__);
    }
    CHECK(!machine.add("frame: count = " + std::string(100000U, '(') + "1") && !machine.add("frame: count = " + std::string(100000U, '-') + "1"));
    // Nothing that can be written makes the compiler or a rule go astray.
    Machine other;
    std::mt19937 random(5U);
    constexpr std::array<const char*, 34> pieces{"frame", "before", "after", "skip", "let", "var", "if", ":", ";", "=", "+=", "/=", "ammo", "self", "x", "word", "byte",
        "long", "(", ")", "(", ")", "5", "0xFFFFFFFF", "-", "+", "*", "/", "%", "<<", "&&", "!", ",", "sound"};
    for (int i = 0; i < 30000; ++i) {
        other.rules = {};
        other.rules.begin_mod();
        (void)other.add("let ammo = word(0x100010)");
        for (int line = 0; line < 3; ++line) {
            std::string text = pieces[random() % 6U];
            for (unsigned piece = 0U; piece < random() % 14U; ++piece) text += " " + std::string(pieces[random() % pieces.size()]);
            (void)other.add(text);
        }
        other.rules.reset();
        other.frame();
        (void)other.before(0x100300U, 5U);
    }
}

// A ROM set of zeros with one sprite, and a folder for mods.
struct Shelf {
    Bytes p1 = Bytes(0x100000U), p2 = Bytes(0x200000U), fix = Bytes(0x20000U);
    std::array<Bytes, 4> sprites{};
    std::filesystem::path directory = std::filesystem::temp_directory_path() / ("mslug_mod_tests_" + std::to_string(std::random_device{}()));
    ModSet mods{};

    Shelf() {
        for (auto& rom : sprites) rom.resize(0x800000U);
        // One rectangle of 1 x 2 tiles, numbers 5 and 6, at (-8, 32); then empty records.
        const Bytes record{1U, 0U, 0xFFU, 0xF8U, 0U, 32U, 1U, 2U, 0U, 5U, 0U, 6U};
        std::copy(record.begin(), record.end(), p2.begin());
        for (std::size_t i = 1U; i < 16U; ++i) p2[0x100000U + 32U + i * 2U + 1U] = static_cast<std::uint8_t>(i);     // palette 1: shades of blue
    }
    ~Shelf() { std::error_code ignored; std::filesystem::remove_all(directory, ignored); }
    void mod(const std::string& id, const std::string& text) const {
        std::filesystem::create_directories(directory / id);
        std::ofstream(directory / id / "mod.txt", std::ios::binary) << text;
    }
    void file(const std::string& name, const Bytes& data) const {
        std::ofstream(directory / name, std::ios::binary).write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    }
    bool load(const std::vector<std::string>& ids) {
        return load_mods({p1, p2, fix, {sprites[0], sprites[1], sprites[2], sprites[3]}}, directory, ids, mods);
    }
    bool said(std::string_view text) const {
        return std::ranges::any_of(mods.messages, [text](const std::string& message) { return message.find(text) != std::string::npos; });
    }
};

void test_loader() {
    Shelf shelf;
    std::copy_n("HELLO", 5U, shelf.p1.begin() + 0x400);     // no code there
    shelf.mod("one", "\xEF\xBB\xBFname = The first // a comment\r\n# comment\r\nword 0x100 was 0 = 0x1234, -1 // comment\r\n"
                     "text 0x400 = \"HI //\"\r\npalette 2 = #FFFFFF, #080000\r\npalette 3 = palette 1\r\nframe: p1_ammo = 5\r\n");
    shelf.mod("two", "byte 0x101 = 0x34\nbyte 0x102 = 7\n");
    shelf.mod("bad", "name = Bad\nbyte 0x200 = 1\nframe: p1_ammo = 6\nword 0x100 was 5 = 6\n");
    shelf.mod("not a name", "name = x\n");
    CHECK(shelf.load({"one"}) && shelf.mods.messages.empty() && shelf.mods.rules.size() == 1U);
    for (const auto& message : shelf.mods.messages) std::cerr << message << '\n';
    if (shelf.mods.active.size() != 1U) return CHECK(!"one mod is loaded");
    CHECK(shelf.mods.active[0].name == "The first");
    CHECK(shelf.p1[0x100U] == 0x12U && shelf.p1[0x101U] == 0x34U && shelf.p1[0x102U] == 0xFFU && shelf.p1[0x103U] == 0xFFU);
    CHECK(std::string(shelf.p1.begin() + 0x400, shelf.p1.begin() + 0x406) == std::string("HI //\0", 6U));
    CHECK(shelf.p2[0x100042U] == 0x7FU && shelf.p2[0x100043U] == 0xFFU && shelf.p2[0x100044U] == 0x04U && shelf.p2[0x100045U] == 0U);
    CHECK(shelf.p2[0x100063U] == 1U);
    CHECK(find_mods(shelf.directory).size() == 3U);
    std::fill_n(shelf.p1.begin() + 0x100, 4, std::uint8_t{0});      // as loading the ROM set again does
    // The same value is no clash, another one is. A mod with a mistake is taken back whole, and the next one still loads.
    CHECK(!shelf.load({"one", "bad", "two"}) && shelf.mods.names() == "one+two" && shelf.mods.rules.size() == 1U);
    CHECK(shelf.said("bad/mod.txt, line 4: ") && shelf.said("already changed by one") && shelf.p1[0x200U] == 0U && shelf.p1[0x102U] == 7U);
    CHECK(split_mod_list("a, b+c,,a") == (std::vector<std::string>{"a", "b", "c"}));
    CHECK(!is_program_code(0x400U) && is_program_code(0x92F6AU));
}

void test_pictures() {
    Shelf shelf;
    // 16 x 32 pixels in the colours of palette 1; the pixel at (3, 17) is transparent, the one at (9, 17) is colour 7.
    Bytes rows;
    for (unsigned y = 0U; y < 32U; ++y) {
        rows.push_back(0U);
        for (unsigned x = 0U; x < 16U; ++x) {
            const unsigned colour = y == 17U && x == 9U ? 7U : 2U;
            rows.insert(rows.end(), {0U, 0U, static_cast<std::uint8_t>(colour << 3U), static_cast<std::uint8_t>(y == 17U && x == 3U ? 0U : 255U)});
        }
    }
    shelf.mod("paint", "sprite 0x100000 palette 1 = \"a.png\"\nfix 0x341 palette 1 = \"b.png\"\nsound 0x1130 volume 50 = \"c.wav\"\nmusic 0x21 loop from 0.001 = \"c.wav\"\n");
    shelf.file("paint/a.png", make_png(16U, 32U, 8U, 6U, rows));
    Bytes letter;
    for (unsigned y = 0U; y < 8U; ++y) {
        letter.push_back(0U);
        for (unsigned x = 0U; x < 8U; ++x) letter.push_back(static_cast<std::uint8_t>(x + 1U));
    }
    Bytes palette(48U);
    for (unsigned i = 0U; i < 16U; ++i) palette[i * 3U + 2U] = static_cast<std::uint8_t>(i << 3U);
    shelf.file("paint/b.png", make_png(8U, 8U, 8U, 3U, letter, palette));
    shelf.file("paint/c.wav", make_wav(1U, 2U, 22050U, 16U, Bytes(4000U, 1U)));
    CHECK(shelf.load({"paint"}));
    for (const auto& message : shelf.mods.messages) std::cerr << message << '\n';
    // Colour 2 is plane 1 alone. Row 1 of the second tile: x = 3 is bit 3 of the left half, x = 9 bit 1 of the right one.
    const auto byte = [&shelf](unsigned rom, unsigned tile, unsigned at) { return shelf.sprites[rom][tile * 64U + at]; };
    CHECK(byte(0U, 5U, 32U) == 0U && byte(0U, 5U, 33U) == 0xFFU && byte(1U, 5U, 32U) == 0U && byte(0U, 5U, 1U) == 0xFFU);
    CHECK(byte(0U, 6U, 32U + 3U) == 0xF7U && byte(0U, 6U, 2U) == 0x02U && byte(0U, 6U, 3U) == 0xFFU && byte(1U, 6U, 2U) == 0x02U);
    const auto* const fix = &shelf.fix[0x341U * 32U];
    CHECK(fix[16] == 0x21U && fix[24] == 0x43U && fix[0] == 0x65U && fix[8] == 0x87U);
    CHECK(shelf.mods.sounds.size() == 2U && shelf.mods.sounds[0].volume == 0x80U && !shelf.mods.sounds[0].loops && shelf.mods.sounds[1].loops &&
          shelf.mods.sounds[1].loop_from == 22U && shelf.mods.sounds[1].samples.size() == 2000U);
    shelf.mod("wrong", "sprite 0x100000 palette 1 = \"../paint/b.png\"\n");
    CHECK(!shelf.load({"wrong"}) && shelf.said("own folder"));
    shelf.mod("wrong", "sprite 0x100000 palette 1 = \"b.png\"\n");
    shelf.file("wrong/b.png", make_png(8U, 8U, 8U, 3U, letter, palette));
    CHECK(!shelf.load({"wrong"}) && shelf.said("16 x 32"));
}

// The game has to start with whatever a player finds in the folder of mods.
void test_odd_mods() {
    Shelf shelf;
    // Written by an editor that does not know UTF-8.
    shelf.mod("umlaut", "name = Fl\xE4" "che\nsprite 0x100000 palette 1 = \"fl\xE4" "che.png\"\n");
    CHECK(!shelf.load({"umlaut"}) && !shelf.mods.messages.empty() && shelf.mods.active.empty());
    // Sprites that another line has written over, up to the end of the ROM.
    shelf.mod("broken", "byte 0x19D0DA = 1\nsprite 0x19D0DA palette 1 = \"a.png\"\n");
    shelf.file("broken/a.png", make_png(1U, 1U, 8U, 6U, {0U, 0U, 0U, 0U, 255U}));
    CHECK(!shelf.load({"broken"}) && shelf.said("is broken"));
    // Every name twice as long as the one before: a thousand million steps.
    std::string rules = "let n0 = random(9)\n";
    for (int i = 1; i <= 30; ++i) rules += "let n" + std::to_string(i) + " = n" + std::to_string(i - 1) + " + n" + std::to_string(i - 1) + "\n";
    shelf.mod("long", rules + "frame: p1_ammo = n30\n");
    CHECK(!shelf.load({"long"}) && shelf.said("too long"));
    // Folders whose names this language of Windows does not know, and files among them.
    std::filesystem::create_directories(shelf.directory / std::filesystem::path(u8"\u30E1\u30BF\u30EB \u03A9 \u0416"));
    std::ofstream(shelf.directory / std::filesystem::path(u8"\u30E1.txt")) << "x";
#ifdef _WIN32
    std::filesystem::create_directories(shelf.directory / std::filesystem::path(std::wstring(L"half ") + static_cast<wchar_t>(0xD800)));
#endif
    CHECK(find_mods(shelf.directory).size() == 3U && find_mods(shelf.directory / "nowhere").empty());
}

void test_menu() {
    ModMenu menu;
    const auto press = [&menu](std::uint8_t button) {
        hal::PadState pads{};
        (void)menu.step(pads);
        pads.pads[0] = button;
        return menu.step(pads);
    };
    menu.open({{.id = "a"}, {.id = "b"}, {.id = "c"}}, {"c"});
    CHECK(press(hal::kPadB) == ModMenu::Result::closed && !menu.is_open());
    menu.open({{.id = "a"}, {.id = "b"}, {.id = "c"}}, {"c"});
    CHECK(press(hal::kPadDown) == ModMenu::Result::open && press(hal::kPadA) == ModMenu::Result::open);
    CHECK((menu.chosen() == std::vector<std::string>{"c", "b"}));
    CHECK(press(hal::kPadUp) == ModMenu::Result::open && press(hal::kPadUp) == ModMenu::Result::open && press(hal::kPadA) == ModMenu::Result::open);
    CHECK((menu.chosen() == std::vector<std::string>{"b"}) && press(hal::kPadB) == ModMenu::Result::apply);
    // A finger switches the one it points at, and nothing where there is none.
    menu.open({{.id = "a"}, {.id = "b"}, {.id = "c"}}, {"c"});
    menu.tap(100, 60);
    CHECK(menu.step({}) == ModMenu::Result::open && (menu.chosen() == std::vector<std::string>{"c", "b"}));
    menu.tap(100, 90);
    menu.tap(5, 60);
    CHECK(menu.step({}) == ModMenu::Result::open && menu.step({}) == ModMenu::Result::open && (menu.chosen() == std::vector<std::string>{"c", "b"}));
    // This program's own switches come first. They ask for no restart, and the mods below them are found as before.
    menu.open({{.id = "a"}, {.id = "b"}}, {"b"}, {{"one", "", false}, {"two", "", true}});
    CHECK(!menu.is_on(0U) && menu.is_on(1U) && !menu.is_on(2U));
    CHECK(press(hal::kPadA) == ModMenu::Result::open && menu.is_on(0U) && menu.is_on(1U));
    CHECK(press(hal::kPadDown) == ModMenu::Result::open && press(hal::kPadA) == ModMenu::Result::open && menu.is_on(0U) && !menu.is_on(1U));
    CHECK(press(hal::kPadB) == ModMenu::Result::closed && (menu.chosen() == std::vector<std::string>{"b"}) && menu.is_on(0U));
    menu.open({{.id = "a"}, {.id = "b"}}, {"b"}, {{"one", "", false}, {"two", "", true}});
    CHECK(press(hal::kPadUp) == ModMenu::Result::open && press(hal::kPadA) == ModMenu::Result::open && menu.chosen().empty() && menu.is_on(1U));
    menu.tap(100, 74);
    CHECK(menu.step({}) == ModMenu::Result::open && (menu.chosen() == std::vector<std::string>{"a"}));
    menu.tap(100, 45);
    CHECK(menu.step({}) == ModMenu::Result::open && menu.is_on(0U) && press(hal::kPadB) == ModMenu::Result::apply);
    menu.open({}, {}, {{"one", "", false}});
    CHECK(press(hal::kPadA) == ModMenu::Result::open && menu.is_on(0U) && press(hal::kPadB) == ModMenu::Result::closed);
    // One that counts only when the game begins anew does ask for it, but not when it is as before in the end.
    menu.open({}, {}, {{"one", "", false}, {"two", "", false, true}});
    CHECK(press(hal::kPadDown) == ModMenu::Result::open && press(hal::kPadA) == ModMenu::Result::open && menu.is_on(1U) && press(hal::kPadB) == ModMenu::Result::apply);
    menu.open({}, {}, {{"one", "", false}, {"two", "", true, true}});
    CHECK(press(hal::kPadA) == ModMenu::Result::open && press(hal::kPadDown) == ModMenu::Result::open && press(hal::kPadA) == ModMenu::Result::open);
    CHECK(press(hal::kPadA) == ModMenu::Result::open && menu.is_on(0U) && menu.is_on(1U) && press(hal::kPadB) == ModMenu::Result::closed);
    // A folder that is gone is switched off by looking.
    menu.open({}, {"gone"});
    CHECK(press(hal::kPadA) == ModMenu::Result::apply && menu.chosen().empty());
}

}  // namespace

// The object list as at the beginning of a game: the eight fixed actors in a ring, all others free.
struct Beginning {
    static constexpr std::uint32_t kFirst = 0x1010A4U, kBytes = 0xA8U, kFixed = 8U, kCount = SecondPair::kActors, kGone = 0x214AU, kDirects = 0x98FE6U;
    static constexpr std::uint32_t at(std::uint32_t slot) { return kFirst + slot * kBytes; }
    std::unique_ptr<recomp::CartridgeRam> ram = std::make_unique<recomp::CartridgeRam>();
    SecondPair pair;
    BiosCoins coins{};
    Beginning() {
        for (std::uint32_t slot = 0U; slot < kCount; ++slot) {
            const auto next = slot < kFixed ? at((slot + 1U) % kFixed) : slot + 1U < kCount ? at(slot + 1U) : 0U;
            set(at(slot), slot == 2U || slot == 3U ? kDirects : slot < kFixed ? 0x5000U : kGone);
            set(at(slot) + 4U, slot < kFixed ? at((slot + kFixed - 1U) % kFixed) : 0U);
            set(at(slot) + 8U, next);
        }
        set(0x105ACCU, at(kFixed));
        ram->bytes[0x5AD1U] = kCount - kFixed;
        ram->bytes[0xFDAFU] = ram->bytes[0x88U] = 2U;
        ram->bytes[0xF003U] = 3U;       // both may join
        ram->bytes[0xFD82U] = 0x80U;    // a cabinet, with coins
        pair.reset(nullptr);
    }
    void set(std::uint32_t address, std::uint32_t value) {
        for (std::uint32_t n = 0U; n < 4U; ++n) ram->bytes[(address & 0xFFFFU) + n] = static_cast<std::uint8_t>(value >> (24U - 8U * n));
    }
    [[nodiscard]] std::uint32_t get(std::uint32_t address) const {
        std::uint32_t value = 0U;
        for (std::uint32_t n = 0U; n < 4U; ++n) value = value << 8U | ram->bytes[(address & 0xFFFFU) + n];
        return value;
    }
    // One period with these Start buttons, and a frame.
    void run(std::uint8_t start, std::uint8_t pad = 0U) {
        hal::PadState pads{};
        pads.start_select = start;
        pads.more_pads = {pad, 0U};
        pair.press_start(*ram, coins, pads);
        pair.begin_frame(*ram, {}, {}, pads, nullptr, 0U);
    }
};

void test_second_pair() {
    constexpr std::uint32_t kStates = 0x10FDB6U, kPads = 0x10651CU;
    Beginning game;
    const auto before = game.ram->bytes;
    game.ram->bytes[0x88U] = 1U;        // no game yet
    game.run(hal::kStart3);
    CHECK(!game.pair.state().here && game.pair.player(0U) == 0U);
    game.ram->bytes[0x88U] = 2U;
    CHECK(game.ram->bytes == before);
    // Start for 0 credits does nothing; for one it counts as soon as the pair has its place.
    game.coins.credits[0] = 0x10U;
    game.run(0U);
    CHECK(game.pair.state().here && game.coins.credits[0] == 0x10U && game.pair.variable(kStates) == 0U);
    game.run(hal::kStart4);
    CHECK(game.coins.credits[0] == 0x09U && game.pair.variable(kStates) == 0U && game.pair.variable(kStates + 1U) == 1U);
    game.run(hal::kStart4);             // still held, and then in the game already
    game.run(0U);
    game.run(hal::kStart4);
    CHECK(game.coins.credits[0] == 0x09U);
    game.ram->bytes[0xF003U] = 2U;      // player 3 may not join now
    game.run(hal::kStart3);
    CHECK(game.coins.credits[0] == 0x09U && game.pair.variable(kStates) == 0U);
    // Every actor of the ring once, forwards and backwards, and the four new ones after the first pair's.
    std::vector<std::uint32_t> ring;
    for (std::uint32_t a = Beginning::kFirst; ring.empty() || (a != Beginning::kFirst && ring.size() < 20U); a = game.get(a + 8U)) {
        CHECK(game.get(game.get(a + 8U) + 4U) == a);
        ring.push_back(a);
    }
    using B = Beginning;
    const auto& places = game.pair.state().places;
    CHECK((ring == std::vector<std::uint32_t>{B::at(0U), B::at(1U), B::at(2U), B::at(3U), places[0], places[1], B::at(4U), B::at(5U), B::at(6U), B::at(7U), places[2], places[3]}));
    CHECK(game.ram->bytes[0x5AD1U] == B::kCount - B::kFixed - 4U && game.get(0x105ACCU) == B::at(12U));
    CHECK(game.get(places[0]) == B::kDirects && game.get(places[1] + 0x6EU) == places[3] && game.pair.player(1U) == places[3]);
    // Their controls are read as those of the first two.
    game.run(0U, hal::kPadA);
    CHECK(game.pair.variable(kPads + 2U) == hal::kPadA && game.pair.variable(kPads + 3U) == hal::kPadA && game.pair.variable(kPads + 1U) == 0U);
    game.run(0U, hal::kPadA);
    CHECK(game.pair.variable(kPads + 1U) == hal::kPadA && game.pair.variable(kPads + 3U) == 0U);
    // A copy goes on as the original does.
    SecondPair copy;
    copy.restore(game.pair.state());
    auto copy_ram = std::make_unique<recomp::CartridgeRam>(*game.ram);
    copy.begin_frame(*copy_ram, {}, {}, {}, nullptr, 0U);
    game.run(0U);
    CHECK(copy_ram->bytes == game.ram->bytes && copy.state().variables == game.pair.state().variables);
    game.ram->bytes[0x88U] = 1U;        // the game is over
    game.run(0U);
    CHECK(!game.pair.state().here && game.pair.player(1U) == 0U);

    // Who has paid before the game begins is in it at once.
    Beginning early;
    early.coins.credits[0] = 2U;
    early.ram->bytes[0x88U] = 1U;
    early.run(hal::kStart3);
    early.run(0U);
    CHECK(early.coins.credits[0] == 1U && early.pair.state().waiting == 1U);
    early.ram->bytes[0x88U] = 2U;
    early.run(0U);
    CHECK(early.pair.state().here && early.pair.variable(kStates) == 1U && early.pair.variable(kStates + 1U) == 0U);
    // Not with too few free places.
    Beginning full;
    full.ram->bytes[0x5AD1U] = 47U;
    full.run(0U);
    CHECK(!full.pair.state().here);
}

int main() {
    test_png();
    test_wav();
    test_expressions();
    test_rules();
    test_loader();
    test_pictures();
    test_odd_mods();
    test_menu();
    test_second_pair();
    if (failures != 0) return EXIT_FAILURE;
    std::cout << "mod tests passed\n";
    return EXIT_SUCCESS;
}
