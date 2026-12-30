// Unit tests of the portable display and runtime layers. Synthetic data only: no ROM, no MAME, no window.

#include "mslug2/hal/clock.h"
#include "mslug2/recomp/diagnostics.h"
#include "mslug2/recomp/motion.h"
#include "mslug2/runtime/bios_system_io.h"
#include "mslug2/runtime/file_storage.h"
#include "mslug2/runtime/game_session.h"
#include "mslug2/runtime/memory_card.h"
#include "mslug2/runtime/original_pacing.h"
#include "mslug2/runtime/start_state.h"
#include "mslug2/runtime/system_rom_display.h"
#include "mslug2/video/lspc.h"
#include "mslug2/video/reference_renderer.h"

#include "memory_backup.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

using namespace mslug2;

int failures = 0;

void check(bool condition, const char* what, int line) {
    if (condition) return;
    ++failures;
    std::cerr << "display_tests.cpp:" << line << ": " << what << '\n';
}
#define CHECK(condition) check((condition), #condition, __LINE__)

void test_registers() {
    auto state = std::make_unique<video::LspcState>();
    const auto word = [&](std::uint32_t address, std::uint32_t value) { return video::write_register(*state, address, value, 2U); };
    // Data writes step the address by the modulo.
    word(0x3C0004U, 0x20U);
    word(0x3C0000U, 0x7000U);
    word(0x3C0002U, 0x1111U);
    word(0x3C0002U, 0x2222U);
    CHECK(state->vram[0x7000U] == 0x1111U && state->vram[0x7020U] == 0x2222U && state->address == 0x7040U);
    // The step never carries into bit 15, in either direction.
    word(0x3C0004U, 1U);
    word(0x3C0000U, 0x7FFFU);
    word(0x3C0002U, 3U);
    CHECK(state->address == 0x0000U);
    word(0x3C0004U, 0xFFFFU);
    word(0x3C0000U, 0x8000U);
    word(0x3C0002U, 4U);
    CHECK(state->address == 0xFFFFU && state->vram[0x8000U] == 4U);
    // The upper 2K words repeat up to 0xFFFF.
    word(0x3C0002U, 5U);
    CHECK(state->vram[0x87FFU] == 5U);
    // A long write is an address and a data word; a byte is seen on both bus halves; odd byte addresses do nothing.
    CHECK(video::write_register(*state, 0x3C0000U, 0x1234ABCDU, 4U));
    CHECK(state->vram[0x1234U] == 0xABCDU);
    video::write_register(*state, 0x3C0004U, 0x12U, 1U);
    CHECK(state->modulo == 0x1212U);
    video::write_register(*state, 0x3C0005U, 0x99U, 1U);
    CHECK(state->modulo == 0x1212U);
    // Timer reload, shadow latches, foreign addresses.
    word(0x3C0008U, 0x0001U);
    word(0x3C000AU, 0x0600U);
    CHECK(state->timer_reload == 0x10600U);
    video::write_register(*state, 0x3A0011U, 0U, 1U);
    CHECK(state->shadow);
    video::write_register(*state, 0x3A0001U, 0U, 1U);
    CHECK(!state->shadow);
    CHECK(!video::write_register(*state, 0x2FFFF0U, 0U, 2U) && video::write_register(*state, 0x3C000CU, 4U, 2U));
}

void test_auto_animation() {
    auto state = std::make_unique<video::LspcState>();
    state->mode = 0x0200U;   // speed 2: one step every 3 display frames
    std::array<int, 7> seen{};
    for (auto& value : seen) {
        video::step_auto_animation(*state);
        value = state->animation_counter;
    }
    CHECK((seen == std::array<int, 7>{1, 1, 1, 2, 2, 2, 3}));
}

void test_shrink_lines() {
    // Definition (equal to the LO ROM, 000-lo.lo): shrink value n shows the lines order(0..n) in ascending order.
    const auto reverse = [](unsigned n) { return (n & 1U) << 3U | (n & 2U) << 1U | (n & 4U) >> 1U | (n & 8U) >> 3U; };
    std::vector<unsigned> lines;
    bool equal = true;
    for (unsigned shrink = 0; shrink < 256U; ++shrink) {
        lines.push_back((reverse(shrink & 0x0FU) << 4U | reverse(shrink >> 4U)) ^ 0x88U);
        auto sorted = lines;
        std::sort(sorted.begin(), sorted.end());
        for (unsigned line = 0; line < 256U; ++line) {
            const unsigned expected = line < sorted.size() ? sorted[line] : 0xFFU;
            equal &= video::shrunk_source_line(static_cast<std::uint8_t>(shrink), static_cast<std::uint8_t>(line)) == expected;
        }
    }
    CHECK(equal);
}

void test_colors() {
    // Every output level of MAME 0.273, read from its palette device: normal, dark, shadow, dark and shadow.
    constexpr std::array<std::array<std::uint8_t, 32>, 4> levels{{
        {0x00, 0x08, 0x0e, 0x16, 0x1e, 0x26, 0x2c, 0x34, 0x41, 0x49, 0x4f, 0x56, 0x5f, 0x67, 0x6d, 0x75,
         0x8a, 0x92, 0x98, 0xa0, 0xa9, 0xb0, 0xb6, 0xbe, 0xcb, 0xd3, 0xd9, 0xe1, 0xe9, 0xf1, 0xf7, 0xff},
        {0x00, 0x08, 0x0e, 0x15, 0x1e, 0x26, 0x2c, 0x33, 0x40, 0x47, 0x4d, 0x55, 0x5e, 0x65, 0x6b, 0x73,
         0x88, 0x90, 0x96, 0x9e, 0xa6, 0xae, 0xb4, 0xbc, 0xc8, 0xd0, 0xd6, 0xdd, 0xe6, 0xee, 0xf4, 0xfb},
        {0x00, 0x04, 0x08, 0x0c, 0x11, 0x15, 0x19, 0x1d, 0x24, 0x28, 0x2c, 0x30, 0x35, 0x39, 0x3d, 0x41,
         0x4d, 0x51, 0x55, 0x59, 0x5e, 0x62, 0x66, 0x6a, 0x71, 0x75, 0x79, 0x7d, 0x82, 0x86, 0x8a, 0x8e},
        {0x00, 0x04, 0x08, 0x0c, 0x11, 0x15, 0x18, 0x1d, 0x24, 0x28, 0x2b, 0x30, 0x35, 0x39, 0x3c, 0x40,
         0x4c, 0x51, 0x54, 0x58, 0x5d, 0x61, 0x65, 0x69, 0x70, 0x74, 0x78, 0x7c, 0x81, 0x85, 0x88, 0x8d},
    }};
    bool equal = true;
    for (unsigned mode = 0; mode < 4U; ++mode) {
        for (unsigned value = 0; value < 32U; ++value) {
            const auto grey = static_cast<std::uint16_t>((mode & 1U) << 15U | (value & 1U) * 0x7000U | (value >> 1U) * 0x0111U);
            equal &= video::palette_word_to_rgb(grey, (mode & 2U) != 0U) == levels[mode][value] * 0x010101U;
        }
    }
    CHECK(equal);
    // The channels of a mixed word.
    CHECK(video::palette_word_to_rgb(0x4246U, false) == 0x26415FU && video::palette_word_to_rgb(0xB1FCU, false) == 0x0EFBD0U);
    CHECK(video::palette_word_to_rgb(0x08A8U, true) == 0x4D5E4DU && video::palette_word_to_rgb(0xCC4CU, true) == 0x742470U);
}

// Sprite tile n is solid color (n % 15) + 1, except tile 0x100: color 1 on its left column and top row only.
// Fix tile 1 is solid color 5, every other fix tile is empty.
class TestTiles final : public hal::TileSource {
public:
    hal::SpriteTile sprite_tile(std::uint32_t code) override {
        last_code = code;
        if (code == 0x100U) {
            even_.fill(0U);
            odd_.fill(0U);
            for (std::size_t row = 0; row < 16U; ++row) odd_[32U + row * 2U] = 0x01U;
            odd_[0] = 0xFFU;
            odd_[32] = 0xFFU;
        } else {
            const auto color = code % 15U + 1U;
            for (std::size_t i = 0; i < 64U; ++i) {
                odd_[i] = (color >> (i & 1U) & 1U) != 0U ? 0xFFU : 0U;
                even_[i] = (color >> (2U + (i & 1U)) & 1U) != 0U ? 0xFFU : 0U;
            }
        }
        return {odd_.data(), even_.data()};
    }
    const std::uint8_t* fix_tile(std::uint16_t code) override {
        fix_.fill(code == 1U ? 0x55U : 0U);
        return fix_.data();
    }
    std::uint32_t last_code = 0U;

private:
    std::array<std::uint8_t, 64> odd_{}, even_{};
    std::array<std::uint8_t, 32> fix_{};
};

constexpr std::uint16_t scb3(int y, unsigned tiles, bool sticky = false) {
    return static_cast<std::uint16_t>(((0x200 - y) & 0x1FF) << 7 | (sticky ? 0x40 : 0) | static_cast<int>(tiles));
}

void test_renderer() {
    auto state = std::make_unique<video::LspcState>();
    auto& vram = state->vram;
    TestTiles tiles;
    video::ReferenceRenderer renderer;
    video::LineIndices line{};
    const auto draw = [&](int y) {
        renderer.select_sprites(*state, y);
        renderer.draw_line(*state, tiles, y, line);
    };
    const auto place = [&](std::size_t sprite, int x, int y, unsigned height, std::uint16_t tile, std::uint16_t attribute,
                           std::uint16_t shrink = 0x0FFFU, bool sticky = false) {
        for (std::size_t row = 0; row < 32U; ++row) {
            vram[sprite * 64U + row * 2U] = tile;
            vram[sprite * 64U + row * 2U + 1U] = attribute;
        }
        vram[0x8000U + sprite] = shrink;
        vram[0x8200U + sprite] = scb3(y, height, sticky);
        vram[0x8400U + sprite] = static_cast<std::uint16_t>((x & 0x1FF) << 7);
    };
    vram[0x8400U] = 0x180U << 7U;   // sprite 0 ends every unfilled line list: keep it off screen
    draw(100);
    CHECK(std::ranges::all_of(line, [](auto v) { return v == video::kBackdropColor; }));

    // Position, palette and edges: x 10..25, lines 50..65.
    place(1, 10, 50, 1, 3, 0x1200U);
    draw(50);
    CHECK(line[9] == video::kBackdropColor && line[10] == 0x124U && line[25] == 0x124U && line[26] == video::kBackdropColor);
    draw(49);
    CHECK(line[10] == video::kBackdropColor);
    draw(66);
    CHECK(line[10] == video::kBackdropColor);

    // A sticky sprite continues at the right edge with its own shrink and the leader's Y; a later sprite covers.
    place(2, 300, 0, 0, 6, 0x0100U, 0x00FFU, true);   // 1 pixel wide
    place(3, 0, 0, 0, 7, 0x0100U, 0x07FFU, true);     // 8 pixels wide
    draw(50);
    CHECK(line[25] == 0x124U && line[26] == 0x017U && line[27] == 0x018U && line[34] == 0x018U && line[35] == video::kBackdropColor);
    place(4, 20, 50, 1, 0, 0x0000U);
    draw(50);
    CHECK(line[19] == 0x124U && line[20] == 0x001U && line[35] == 0x001U);

    // Left-edge wrap: x = -6 shows the sprite's last 10 pixels.
    place(5, -6, 80, 1, 4, 0x0000U);
    draw(80);
    CHECK(line[0] == 0x005U && line[9] == 0x005U && line[10] == video::kBackdropColor);

    // Flips: tile 0x100 has a lit left column and top row.
    place(6, 100, 120, 1, 0x100, 0x0000U);
    draw(121);
    CHECK(line[100] == 0x001U && line[101] == video::kBackdropColor);
    place(6, 100, 120, 1, 0x100, 0x0003U);
    draw(121);
    CHECK(line[100] == video::kBackdropColor && line[115] == 0x001U);
    draw(135);
    CHECK(line[100] == 0x001U && line[107] == 0x001U);

    // Auto-animation replaces the low 3 or 2 tile bits, unless mode bit 3 stops it.
    state->animation_counter = 6U;
    place(7, 200, 150, 1, 0x1001, 0x0008U);
    draw(150);
    CHECK(tiles.last_code == 0x1006U);
    place(7, 200, 150, 1, 0x1001, 0x0014U);
    draw(150);
    CHECK(tiles.last_code == 0x11002U);
    state->mode = video::kModeAutoAnimationOff;
    draw(150);
    CHECK(tiles.last_code == 0x11001U);

    // Only the first 96 sprites of a line are drawn.
    for (std::size_t sprite = 10; sprite < 10U + 97U; ++sprite)
        place(sprite, static_cast<int>(sprite - 10U) * 3, 200, 1, 1, 0x0000U, 0x00FFU);
    draw(200);
    CHECK(line[95U * 3U] == 0x002U && line[96U * 3U] == video::kBackdropColor);

    // The fix layer covers sprites; its color 0 is transparent.
    vram[0x7000U + 2U * 32U + 50U / 8U] = 0x3001U;
    draw(50);
    CHECK(line[15] == 0x124U && line[16] == 0x035U && line[23] == 0x035U && line[24] == 0x001U);
}

void test_bios_input() {
    // The values MAME's BIOS leaves: a change starts the repeat timer at 16, then the held state repeats every 9 calls.
    auto ram = std::make_unique<recomp::CartridgeRam>();
    auto& bytes = ram->bytes;
    bytes[0xFE8BU] = 0xFFU;
    hal::PadState pad{};
    pad.pads[0] = hal::kPadRight | hal::kPadA;
    runtime::BiosCoins coins{};
    const auto system_io = [&] { return runtime::run_bios_system_io_in_work_ram(*ram, coins, pad); };
    system_io();
    const auto block = [&] { return std::array<int, 5>{bytes[0xFD95U], bytes[0xFD96U], bytes[0xFD97U], bytes[0xFD98U], bytes[0xFD99U]}; };
    CHECK((block() == std::array<int, 5>{0x00, 0x18, 0x18, 0x18, 0x10}));
    CHECK(bytes[0xFE8AU] == 1U && bytes[0xFE8BU] == 0U);
    for (int i = 0; i < 16; ++i) system_io();
    CHECK((block() == std::array<int, 5>{0x18, 0x18, 0x00, 0x00, 0x00}));
    system_io();
    CHECK((block() == std::array<int, 5>{0x18, 0x18, 0x00, 0x18, 0x08}));
    pad.pads[0] = hal::kPadRight;   // a release restarts the timer too
    system_io();
    CHECK((block() == std::array<int, 5>{0x18, 0x08, 0x00, 0x08, 0x10}));
    CHECK(std::equal(&bytes[0xFD95U], &bytes[0xFD9AU], &bytes[0xFEE9U]));
    const auto ports = runtime::input_ports(pad);
    CHECK(ports.reg_p1cnt_300000 == 0xF7U && ports.reg_p2cnt_340000 == 0xFFU && ports.reg_status_b_380000 == 0xFFU);
    // Start rising edge during Continue (state 2) requests P1 via player_start_entry (0x000A3C).
    bytes[0xFDAFU] = 2U; bytes[0xFDB6U] = 2U; bytes[0xF003U] = 1U; bytes[0xF004U] = 0U; bytes[0x0004U] = 3U;
    pad.start_select = 0x01U;
    system_io();
    CHECK(bytes[0xFDACU] == 0x01U && bytes[0xFDADU] == 0x01U && bytes[0xF004U] == 0x01U && bytes[0x0004U] == 2U);
    // Holding Start does not re-trigger.
    system_io();
    CHECK(bytes[0xFDADU] == 0x00U && bytes[0x0004U] == 2U);
}

class TestClock final : public hal::Clock {
public:
    std::uint64_t now_ns() override { return now; }
    void sleep_until_ns(std::uint64_t deadline) override { now = std::max(now, deadline); }
    std::uint64_t now = 12345U;
};

// Coins, credits, Start and the title clock on the MVS, with the values recorded in MAME
// (tools/check_system_return.py replays the recordings themselves).
void test_credits() {
    auto ram = std::make_unique<recomp::CartridgeRam>();
    auto& bytes = ram->bytes;
    runtime::BiosCoins coins{};
    hal::PadState pad{};
    const auto call = [&](std::uint8_t buttons) {
        pad.start_select = buttons;
        return runtime::run_bios_system_io_in_work_ram(*ram, coins, pad);
    };
    const auto clock = [&] { return bytes[0xFDDAU] << 8U | bytes[0xFDDBU]; };
    const auto title = [&](std::uint8_t credits) {
        bytes.fill(0U);
        bytes[0xFD82U] = 0x80U; bytes[0xFDAEU] = 3U; bytes[0xFDAFU] = 1U; bytes[0xF003U] = 3U;
        coins = {.credits = {credits, 0U}};
        call(0U);
    };
    // A coin counts once however long the slot stays closed, starts the clock and calls COIN_SOUND.
    title(8U);
    CHECK(clock() == 0U);
    call(hal::kCoin1);
    CHECK(coins.credits[0] == 9U && clock() == 0x303A && bytes[0xF002U] == 0xFFU);
    call(hal::kCoin1);
    CHECK(coins.credits[0] == 9U && clock() == 0x3039);
    call(0U);
    call(hal::kCoin1);
    CHECK(coins.credits[0] == 0x10U && clock() == 0x303A);
    // 2P Start needs two credits: refused with one, and the press takes the clock's turn.
    title(1U);
    call(hal::kCoin1);
    coins.credits[0] = 1U;
    call(hal::kStart2);
    CHECK(coins.credits[0] == 1U && bytes[0xFDB4U] == 0U && bytes[0xF004U] == 0U && clock() == 0x303A);
    call(0U);
    CHECK(clock() == 0x3039);
    call(hal::kStart1);
    CHECK(coins.credits[0] == 0U && bytes[0xFDB4U] == 1U && bytes[0xF004U] == 1U && clock() == 0U);
    title(0x10U);
    call(hal::kStart2);
    CHECK(coins.credits[0] == 8U && bytes[0xFDB4U] == 3U);
    // In play each player pays for one, and a player who is still in the game is not charged.
    title(2U);
    bytes[0xFDAFU] = 2U; bytes[0xFDB6U] = 1U;
    call(hal::kStart1);
    CHECK(coins.credits[0] == 2U && bytes[0xFDB4U] == 0U);
    call(0U);
    call(hal::kStart1 | hal::kStart2);
    CHECK(coins.credits[0] == 0U || (coins.credits[0] == 1U && bytes[0xFDB4U] == 2U));
    // The clock presses 1P Start when it runs out.
    title(1U);
    bytes[0xFDDAU] = 1U; bytes[0xFDDBU] = 1U;
    CHECK(!call(0U).title_expired && clock() == 0x0100);
    CHECK(call(0U).title_expired && bytes[0xFDB4U] == 1U && coins.credits[0] == 0U && clock() == 0U);
    // The attract sequence with a credit leaves the cartridge; without one it goes on.
    title(0U);
    bytes[0xFDAEU] = 2U;
    CHECK(!call(0U).leaves_cartridge && bytes[0xFEC5U] == 0U);
    CHECK(call(hal::kCoin1).leaves_cartridge && bytes[0xFEC5U] == 1U);
}

void test_system_logo() {
    auto display = std::make_unique<runtime::DisplayState>();
    auto& vram = display->lspc.vram;
    auto& bank = display->palettes.bank1;
    vram.fill(0x1234U);
    display->palettes.bank0.fill(0x7FFFU);
    bank.fill(0x7FFFU);
    display->palettes.active_bank = 0U;
    runtime::clear_system_display(*display);
    CHECK(vram[0] == 0x00FFU && vram[1] == 0U && vram[0x40] == 0x1234U && vram[0x7000] == 0x0020U && vram[0x74FF] == 0x0020U);
    CHECK(vram[0x8000] == 0x0FFFU && vram[0x8200] == 0U && vram[0x8400] == 0xBE00U && vram[0x85FF] == 0xBE00U);
    CHECK(display->palettes.bank0[0xFFFU] == 0U && bank[0xFFFU] == 0x7FFFU);
    // The game's colors stay in the bank that is turned on until the logo is placed.
    for (unsigned period = 1U; period <= runtime::kLogoStartPeriod; ++period) runtime::step_system_logo(*display, period);
    CHECK(display->palettes.active_bank == 1U && bank[2] == 0x7FFFU && vram[0x7025] == 0x0020U);
    runtime::place_system_logo(*display);
    CHECK(bank[1] == 0x0DDDU && bank[2] == 0U && vram[0x7025] == 0x00FFU && vram[0x7005] == 0x0020U);
    for (unsigned period = 4U; period <= 100U; ++period) runtime::step_system_logo(*display, period);
    const auto colors = bank;
    runtime::step_system_logo(*display, 102U, true);     // a coin holds the colors
    CHECK(bank == colors);
    runtime::step_system_logo(*display, 104U);
    CHECK(bank != colors);
    for (unsigned period = 105U; period < runtime::kLogoPeriods; ++period) runtime::step_system_logo(*display, period);
    CHECK(vram[0x7469] == 0x007BU && bank[0xF1] == 0x0FFFU && bank[0xFFF] == 0U);
}

void test_hardware_test() {
    constexpr std::uint32_t kPeriod = video::kPixelsPerLine * video::kLinesPerFrame;
    constexpr std::uint32_t kEnd = runtime::kHardwareTestPeriods * kPeriod;
    auto display = std::make_unique<runtime::DisplayState>();
    const auto& vram = display->lspc.vram;
    const auto& banks = display->palettes;
    std::uint32_t reached = 0U;
    const auto run_to = [&](std::uint32_t pixel) {      // line by line, as the session does
        while (reached < pixel) {
            const auto next = std::min(pixel, reached + video::kPixelsPerLine);
            runtime::run_hardware_test(*display, reached, next);
            reached = next;
        }
    };
    run_to(38U * kPeriod);
    CHECK(display->lspc.mode == 0x4000U && banks.active_bank == 0U && banks.bank1[0] == 0U && vram[0] == 0U);
    // The word written at a pixel is there from the next pixel on.
    run_to(3868458U + 13U * 9U);
    CHECK(banks.active_bank == 1U && banks.bank1[8] == 0x5555U && banks.bank1[9] == 0U);
    run_to(3868458U + 13U * 9U + 1U);
    CHECK(banks.bank1[9] == 0x5555U && banks.bank1[10] == 0U);
    run_to(42U * kPeriod);
    CHECK(banks.bank1[0xFFF] == 0x1FFEU && banks.bank0[0] == 0U);
    run_to(92U * kPeriod);
    CHECK(banks.active_bank == 1U && banks.bank0[0x123] == 0x0246U && banks.bank1[0x123] == 0x0246U);
    CHECK(vram[0x7123] == 0x7123U && vram[0x7FFF] == 0x7FFFU && vram[0x8000] == 0U && vram[0x85FF] == 0x05FFU && vram[0x8600] == 0U);
    // The palettes are cleared downwards, the shown bank first.
    run_to(24163181U + 100U);
    CHECK(banks.active_bank == 0U && banks.bank0[0xFFF] == 0U && banks.bank0[1] == 2U && banks.bank1[0xFFF] == 0x1FFEU);
    run_to(kEnd);
    CHECK(banks.active_bank == 1U && std::ranges::all_of(banks.bank0, [](auto word) { return word == 0U; }));
    CHECK(std::ranges::all_of(banks.bank1, [](auto word) { return word == 0U; }) && vram[0x7123] == 0x7123U);
    CHECK(!runtime::hardware_test_shows_cartridge_fix(24070614U) && runtime::hardware_test_shows_cartridge_fix(24070615U));
    CHECK(runtime::hardware_test_shows_cartridge_fix(24073305U) && !runtime::hardware_test_shows_cartridge_fix(24073306U));
    // The steps do not depend on how the time is divided.
    auto whole = std::make_unique<runtime::DisplayState>();
    runtime::run_hardware_test(*whole, 0U, kEnd);
    CHECK(whole->lspc.vram == vram && whole->palettes.bank0 == banks.bank0 && whole->palettes.bank1 == banks.bank1);
}

void test_pacing() {
    CHECK(std::abs(video::kFrameRateHz - 59.185606) < 1e-6);
    TestClock clock;
    hal::FramePacer pacer;
    const auto begin = clock.now;
    for (int i = 0; i < 59186; ++i) pacer.wait_next_frame(clock);
    CHECK(std::abs(static_cast<double>(clock.now - begin) * 1e-9 - 59186.0 / video::kFrameRateHz) < 1e-6);
    // A short delay is absorbed; after a long one the pacer does not race to catch up.
    clock.now += 10'000'000U;
    const auto late = clock.now;
    pacer.wait_next_frame(clock);
    CHECK(clock.now - late < 10'000'000U);
    clock.now += 1'000'000'000U;
    const auto resumed = clock.now;
    pacer.wait_next_frame(clock);
    CHECK(clock.now - resumed > 16'000'000U);
}

void test_original_pacing() {
    using runtime::OriginalPacing;
    constexpr std::size_t kPalettesReady = 0xC247U, kListReady = 0x6658U + 0x15D4U;
    auto ram = std::make_unique<recomp::CartridgeRam>();
    ram->bytes[0x6656U] = 0x80U;    // the first sprite list is staged
    OriginalPacing load;
    // The number of periods until the interrupt sees the frame, and until it sees its palettes.
    const auto play = [&](std::uint32_t palette_cycles, std::uint32_t staging_cycles) {
        ram->bytes[kPalettesReady] = ram->bytes[kListReady] = 0xFFU;
        recomp::NativeFrameResult frame{};
        frame.palette_cycles = palette_cycles;
        frame.staging_cycles = staging_cycles;
        load.begin_frame(nullptr);
        load.end_frame(*ram, frame);
        CHECK(ram->bytes[kPalettesReady] == 0U && ram->bytes[kListReady] == 0U);
        std::pair<int, int> seen{0, 0};
        for (int period = 1; period < 20 && seen.first == 0; ++period) {
            load.before_vblank(*ram);
            load.after_vblank(*ram);
            load.end_period();
            load.settle(*ram);
            if (seen.second == 0 && ram->bytes[kPalettesReady] != 0U) seen.second = period;
            if (ram->bytes[kListReady] != 0U) seen.first = period;
        }
        return seen;
    };
    CHECK(play(24098U, 6500U) == std::pair(1, 1));
    CHECK(play(350000U, 6500U) == std::pair(2, 2));
    CHECK(play(350000U, 83800U).first == 3);
    // Released early, when the slowdown is switched off, a held frame shows both at once and nothing stays held.
    ram->bytes[kPalettesReady] = ram->bytes[kListReady] = 0xFFU;
    recomp::NativeFrameResult heavy{};
    heavy.palette_cycles = 350000U;
    heavy.staging_cycles = 83800U;
    load.begin_frame(nullptr);
    load.end_frame(*ram, heavy);
    CHECK(ram->bytes[kPalettesReady] == 0U && ram->bytes[kListReady] == 0U);
    load.release(*ram);
    CHECK(ram->bytes[kPalettesReady] == 0xFFU && ram->bytes[kListReady] == 0xFFU && !load.late());
    // The palettes are ready while the sprites are still being staged.
    CHECK(play(OriginalPacing::kCyclesPerPeriod - 60000U, 83800U) == std::pair(2, 1));
    // Reference tooling can give one frame its length: any load then takes as long, and the next frame is the model's again.
    load.prescribe(3, false);
    CHECK(play(24098U, 6500U) == std::pair(4, 4));
    CHECK(play(24098U, 6500U) == std::pair(1, 1));
    load.prescribe(1, true);
    CHECK(play(350000U, 83800U) == std::pair(2, 1));
    // A frame that is given up hands its flags back.
    ram->bytes[kPalettesReady] = ram->bytes[kListReady] = 0xFFU;
    load.begin_frame(nullptr);
    load.end_frame(*ram, {});
    load.release(*ram);
    CHECK(ram->bytes[kPalettesReady] == 0xFFU && ram->bytes[kListReady] == 0xFFU);

    // A frame that begins before the last one was shown is rendered only once its actors are done.
    CHECK(!OriginalPacing::last_list_waits(*ram) == (ram->bytes[kListReady] == 0U));
    ram->bytes[kListReady] = 0U;
    CHECK(!OriginalPacing::last_list_waits(*ram));
    ram->bytes[kListReady] = 0xFFU;
    CHECK(OriginalPacing::last_list_waits(*ram));
    ram->bytes[kListReady] = 0U;
    load.prescribe(2, false);
    load.begin_frame(nullptr, true);        // it began in the last period, which counts as its first
    load.end_actors(*ram);
    CHECK(load.holding() && load.render_left() && !load.render_due());
    load.end_period();
    CHECK(!load.render_due());
    load.settle(*ram);
    CHECK(load.holding());
    load.end_period();
    CHECK(load.render_due());
    ram->bytes[kListReady] = 0xFFU;
    load.end_frame(*ram, {});
    CHECK(!load.render_left() && ram->bytes[kListReady] == 0U);
    load.settle(*ram);
    CHECK(!load.holding() && ram->bytes[kListReady] == 0xFFU);
    // The cartridge starts again while a frame is worked on: the frame never becomes ready, and its list is staged anew.
    ram->bytes[kPalettesReady] = 0xFFU;
    ram->bytes[0x6658U + 0x11D0U - 12U + 2U] = 0xC1U;
    load.begin_frame(nullptr);
    load.end_frame(*ram, {});
    load.abandon(*ram);
    CHECK(!load.holding() && ram->bytes[kPalettesReady] == 0U && ram->bytes[kListReady] == 0U);
    CHECK((ram->bytes[0x6656U] & 0x80U) == 0U && ram->bytes[0x6658U + 0x11D0U - 12U + 2U] == 0x81U);
    ram->bytes[0x6656U] = 0x80U;

    // Showing a frame of very many sprites outlasts the period: the next frame starts one period late, once.
    const auto show = [&](std::int32_t cycles) {
        load.before_vblank(*ram);
        ram->cycles += static_cast<std::uint32_t>(cycles);
        load.after_vblank(*ram);
        return load.starts_late();
    };
    constexpr auto kPeriod = OriginalPacing::kCyclesPerPeriod;
    CHECK(!show(kPeriod - OriginalPacing::kVblankCycles - 1000) && !load.late());
    CHECK(show(kPeriod - OriginalPacing::kVblankCycles - 600) && load.late());
    CHECK(!show(0) && !load.late());

    // What the translated code counted during an actor's frame is part of the frame's work, whatever its state.
    const auto counting = [&](std::uint32_t handler, std::uint32_t cycles) {
        constexpr std::uint32_t actor = 0x00102000U;
        for (std::size_t i = 0U; i < 4U; ++i) ram->bytes[0x2000U + i] = static_cast<std::uint8_t>(handler >> (24U - 8U * i));
        load.begin_frame(nullptr);
        load.before_actor_frame(*ram, actor);
        ram->cycles += cycles;
        load.end_actors(*ram);
        load.end_frame(*ram, {});
        int periods = 0;
        for (; load.holding() && periods < 9; ++periods) {
            load.end_period();
            load.settle(*ram);
        }
        return periods;
    };
    for (const std::uint32_t handler : {0x0000DD24U, 0x00000001U}) {
        CHECK(counting(handler, 0U) == 1 && counting(handler, 3U * OriginalPacing::kCyclesPerPeriod) == 4);
        CHECK(OriginalPacing::actor_cycles(handler, false, 0, 5000) == OriginalPacing::actor_cycles(handler, false, 0, 0) + 5000);
    }

    // Leaving a dead slot costs what the scheduler's own code does.
    CHECK(OriginalPacing::actor_cycles(0x0000214AU, false, 0, 0) == 98);
    CHECK(OriginalPacing::actor_cycles(0x0000214AU, false, 0, 0) < OriginalPacing::actor_cycles(0x00000001U, false, 0, 0));
}

void test_start_state() {
    std::vector<std::uint8_t> data(0x10000U + 4U + 36U + (video::kVramWords + 2U * video::kPaletteWords) * 2U);
    auto* const display = data.data() + 0x10004U;
    std::copy_n("MSDS", 4, display);
    display[5] = 1U;              // version
    display[6] = 0x82U;           // VRAM address 0x8200
    display[4 + 6 * 2 + 1] = 1U;  // active palette bank
    display[36] = 0x12U;          // first VRAM word
    data[0x10000U] = 7U;
    auto state = std::make_unique<runtime::StartState>();
    CHECK(runtime::read_start_state(data, *state));
    CHECK(state->bios_d00046 == 7U && state->display.lspc.address == 0x8200U && state->display.lspc.vram[0] == 0x1200U &&
          state->display.palettes.active_bank == 1U);
    display[5] = 2U;
    CHECK(!runtime::read_start_state(data, *state));
    data.pop_back();
    CHECK(!runtime::read_start_state(data, *state));
}

// The high scores' file: what was written comes back, and a damaged or foreign file is refused without touching the block.
void test_file_backup() {
    const auto folder = std::filesystem::temp_directory_path() / ("mslug2_backup_test_" + std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto path = folder / "deep" / "scores.sav";
    std::array<std::uint8_t, 0x78> block{}, back{};
    for (std::size_t i = 0U; i < block.size(); ++i) block[i] = static_cast<std::uint8_t>(i * 7U + 3U);
    runtime::FileBackup backup(path);
    CHECK(!backup.read(back) && back == decltype(back){});
    backup.write(block);
    CHECK(backup.good() && backup.read(back) && back == block);
    CHECK(!std::filesystem::exists(path.string() + ".new"));
    block[5] ^= 0x40U;
    backup.write(block);        // over the old one
    CHECK(backup.good() && backup.read(back) && back == block);
    std::array<std::uint8_t, 0x77> shorter{};
    CHECK(!backup.read(shorter) && shorter == decltype(shorter){});
    auto data = runtime::read_file(path);
    data[20] ^= 1U;
    std::ofstream(path, std::ios::binary | std::ios::trunc)
        .write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    back = {};
    CHECK(!backup.read(back) && back == decltype(back){});
    std::ofstream(path, std::ios::binary | std::ios::trunc) << "MSLUG2B1";
    CHECK(!backup.read(back));
    // A folder in the way: the write fails and says so.
    std::filesystem::create_directories(folder / "taken");
    std::ofstream(folder / "taken" / "file") << "x";
    runtime::FileBackup blocked(folder / "taken");
    blocked.write(block);
    CHECK(!blocked.good());
    std::filesystem::remove_all(folder);
}

// What an operator can change. tools/check_full_play.py --settings compares whole games with MAME.
void test_operator_settings() {
    using runtime::OperatorSettings;
    std::array<std::uint8_t, OperatorSettings::kBytes> block{};
    const auto fresh = [&block] { for (std::size_t i = 0U; i < block.size(); ++i) block[i] = static_cast<std::uint8_t>(0xA0U + i); };
    OperatorSettings settings;
    fresh();
    const auto untouched = block;
    settings.apply(block);
    CHECK(block == untouched);
    CHECK(settings.script_entries().empty());
    CHECK(settings.set("lives", "99") && settings.set("difficulty", "8") && settings.set("blood", "on") && settings.set("play-time", "70"));
    CHECK(settings.set("show", "both") && settings.set("language", "spanish") && settings.set("continues", "off"));
    settings.apply(block);
    auto expected = untouched;
    expected[4] = 99U; expected[6] = 0U; expected[7] = 7U; expected[8] = 1U; expected[11] = 1U; expected[13] = 3U; expected[14] = 3U;
    CHECK(block == expected);
    // Wrong names and values change nothing.
    CHECK(!settings.set("lives", "0") && !settings.set("lives", "100") && !settings.set("lives", "3x") && !settings.set("lives", ""));
    CHECK(!settings.set("difficulty", "9") && !settings.set("blood", "yes") && !settings.set("card", "on"));
    CHECK(!settings.set_all("lives=5,difficulty=0") && !settings.set_all("lives"));
    fresh();
    settings.apply(block);
    CHECK(block == expected);
    // A replay's script gives them back, and other entries of a script are none.
    OperatorSettings replayed;
    const auto entries = settings.script_entries();
    CHECK(entries == "0:lives=99,0:continues=off,0:difficulty=8,0:play-time=70,0:blood=on,0:show=both,0:language=spanish");
    for (std::size_t at = 0U; at < entries.size();) {
        const auto end = std::min(entries.find(',', at), entries.size());
        CHECK(replayed.parse_script_entry(std::string_view(entries).substr(at, end - at)));
        at = end + 1U;
    }
    fresh();
    replayed.apply(block);
    CHECK(block == expected);
    CHECK(!replayed.parse_script_entry("0:10fd8b=7") && !replayed.parse_script_entry("0:save=00") && !replayed.parse_script_entry("0:80:0:0"));
    CHECK(!replayed.parse_script_entry("5:lives=4"));
}

// The system ROM's card service. tools/check_system_return.py compares it with MAME; this covers what the game never does.
void test_memory_card() {
    tools::MemoryBackup image;
    runtime::MemoryCard card(image);
    auto ram_storage = std::make_unique<recomp::CartridgeRam>();
    auto& ram = *ram_storage;
    auto& b = ram.bytes;
    static constexpr std::size_t kData = 0x2000U, kBack = 0x3000U;
    const auto call = [&](std::uint8_t command, std::uint8_t number, std::size_t at = 0x2000U, std::uint16_t size = 32U) {
        b[0xFDC4U] = command;
        b[0xFDC8U] = 0U; b[0xFDC9U] = 0x10U;
        b[0xFDCAU] = static_cast<std::uint8_t>(at >> 8U); b[0xFDCBU] = static_cast<std::uint8_t>(at);
        b[0xFDCCU] = static_cast<std::uint8_t>(size >> 8U); b[0xFDCDU] = static_cast<std::uint8_t>(size);
        b[0xFDCEU] = 0x02U; b[0xFDCFU] = 0x41U;
        b[0xFDD0U] = number;
        card.call(ram);
        return b[0xFDC6U];
    };
    enum : std::uint8_t { kFormat, kSearch, kLoad, kSave, kDelete };
    const auto same = [&](std::uint16_t size) { return std::equal(b.begin() + kData, b.begin() + kData + size, b.begin() + kBack); };
    for (std::size_t i = 0U; i < 0x800U; ++i) b[kData + i] = static_cast<std::uint8_t>(i * 13U + (i >> 6U));

    // A new card: refused, then formatted and saved to on an arcade machine; a home console would ask first.
    CHECK(!card.formatted() && call(kSearch, 0U) == 0x81U && call(kSave, 0U) == 0x81U);
    card.handle_error(ram);
    CHECK(b[0xFDC6U] == 0x81U && b[0xFDC7U] == 0x81U && !card.formatted());
    b[0xFD82U] = 0x80U;
    card.handle_error(ram);
    CHECK(b[0xFDC4U] == kSave && b[0xFDC6U] == 0U && card.formatted() && image.block.size() == 2048U);
    CHECK(image.block[0x0DU] == 11U && image.block[0x0EU] == 11U && image.block[0xC5U] == 1U && image.block[0x40U] == 0U);

    // Files of several blocks, found by their numbers.
    CHECK(call(kSave, 3U, kData, 130U) == 0U && call(kSearch, 0U) == 0U && b[0xFDD0U] == 0U && b[0xFDD1U] == 0x09U);
    CHECK(call(kLoad, 3U, kBack, 130U) == 0U && same(130U) && b[0xFDCAU] == 0x30U && b[0xFDCBU] == 130U);
    const auto sum = image.block[0x0DU];
    b[kData + 100U] ^= 0xFFU;
    CHECK(call(kSave, 3U, kData, 130U) == 0U && image.block[0x0DU] != 0U && call(kLoad, 3U, kBack, 130U) == 0U && same(130U));
    CHECK(std::count(image.block.begin() + 0xC0, image.block.begin() + 0xE0, std::uint8_t{0U}) == 23);    // no block was lost
    CHECK(call(kLoad, 5U, kBack) == 0x82U && call(kDelete, 5U) == 0x82U);
    CHECK(call(kDelete, 3U) == 0U && call(kLoad, 3U, kBack) == 0x82U && image.block[0x0DU] == 11U && sum != 11U);

    // The card outlives the machine. Either copy of the block table repairs the other; without both the card is damaged.
    for (const std::size_t table : {std::size_t{0xC5U}, std::size_t{0x105U}}) {
        auto hurt = image;
        hurt.block[table] = 9U;
        runtime::MemoryCard other(hurt);
        b[0xFDC4U] = kLoad; b[0xFDD0U] = 0U;
        other.call(ram);
        CHECK(b[0xFDC6U] == 0U);
    }
    {
        auto hurt = image;
        hurt.block[0xC5U] = hurt.block[0x105U] = 9U;
        runtime::MemoryCard other(hurt);
        b[0xFDC4U] = kLoad;
        other.call(ram);
        CHECK(b[0xFDC6U] == 0x83U);
    }

    // A full card refuses and keeps what it has.
    CHECK(call(kSave, 1U, kData, 26U * 64U) == 0U && call(kSave, 2U) == 0x84U && call(kSave, 0U) == 0x84U);
    CHECK(call(kLoad, 1U, kBack, 0x100U) == 0U && same(0x100U) && call(kLoad, 0U, kBack) == 0U);
    CHECK(call(kDelete, 1U) == 0U && call(kSave, 2U, kData, 27U * 64U) == 0x84U && call(kSave, 2U, kData, 26U * 64U) == 0U);

    // Switching on tests a card: one that is not formatted is overwritten, any other is left alone.
    CHECK(card.test_at_power_on());
    tools::MemoryBackup blank;
    runtime::MemoryCard fresh(blank);
    CHECK(!fresh.test_at_power_on() && !fresh.formatted() && blank.block[0x202U] == 0x04U && blank.block[0x203U] == 0x04U);
}

void test_stop_text() {
    MSLUG_RESET_TRAIL();
    recomp::reset_terrain_decline_trail();
    CHECK(!recomp::project_grounded_speed(0, 0, {}));
    MSLUG_NOTE("actor_rejection", "Synthetic caller");
#if defined(MSLUG_DEV_DIAGNOSTICS)
    const auto& trail = recomp::diagnostics::trail;
    CHECK(trail.count == 2);
    CHECK(std::string_view(trail.events[0].category) == "terrain");
    CHECK(std::string_view(trail.events[0].site.function_name()).find("project_grounded_speed") != std::string_view::npos);
    CHECK(trail.events[0].site.line() > 0);
    CHECK(std::string_view(trail.events[1].category) == "actor_rejection");
    MSLUG_RESET_TRAIL();
    CHECK(trail.count == 0);
#else
    CHECK(recomp::terrain_decline_trail().empty());
#endif
    runtime::SessionStop stop{};
    stop.stage = recomp::NativeFrameStage::actors;
    stop.actor_stop = recomp::NativeActorSegmentStop::unknown_handler;
    stop.handler = 0x045FDAU;
    stop.actor = 0x101884U;
    CHECK(runtime::describe(stop) == "handler $045FDA (actor $101884) has no native translation");
}

}  // namespace

int main() {
    test_registers();
    test_auto_animation();
    test_shrink_lines();
    test_colors();
    test_renderer();
    test_bios_input();
    test_credits();
    test_system_logo();
    test_hardware_test();
    test_pacing();
    test_original_pacing();
    test_start_state();
    test_file_backup();
    test_operator_settings();
    test_memory_card();
    test_stop_text();
    if (failures != 0) {
        std::cerr << failures << " checks failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "display tests passed\n";
    return EXIT_SUCCESS;
}
