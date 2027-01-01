#include "mslug2/recomp/game_picture.h"

#include "mslug2/recomp/stage_data.h"
#include "rom_words.h"

namespace mslug2::recomp {
using detail::be16;

std::size_t cut_figure(const GamePicture::Figure& figure, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
                       int from, int to, std::span<FigureStrip> out) noexcept {
    // The game counts the two halves of the second program ROM from $100000 on. The tiles' numbers are always in the first one.
    std::size_t at = figure.drawing - 0x100000U;
    if (at + 2U > p2.size() || p1.size() < kLspcPaletteFadeRampLutOffset + kLspcPaletteFadeRampLutSize) return 0U;
    const unsigned blocks = p2[at] == 0U ? 256U : p2[at];
    const auto flips = static_cast<unsigned>((figure.flip_x ? 1U : 0U) | (figure.flip_y ? 2U : 0U));
    const auto look = static_cast<std::uint16_t>(figure.palette << 8U | (flips ^ p2[at + 1U]));
    at += 2U;
    const bool smaller = (figure.width & figure.height) != 0xFFU;
    const int x_scale = figure.width + 1, y_scale = figure.height + 1;
    // A full strip's share of the width, and how often one is a pixel narrower, in 16ths of 16ths.
    const unsigned full = (figure.width >> 4U) + 1U;
    const auto share = static_cast<std::uint8_t>((figure.width << 4U & 0xF0U) ^ 0xF0U);
    const auto word = [](int value) { return static_cast<int>(static_cast<std::int16_t>(value)); };
    std::size_t count = 0U;
    for (unsigned block = 0U; block < blocks && at + 6U <= p2.size(); ++block) {
        int x = static_cast<std::int16_t>(be16(p2, at)), y = static_cast<std::int16_t>(be16(p2, at + 2U));
        const unsigned columns = ((p2[at + 4U] - 1U) & 0x1FU) + 1U, tiles = p2[at + 5U];
        at += 6U;
        if (at + std::size_t{columns} * tiles * 2U > p2.size()) break;
        if (figure.flip_x) x = ~x;
        if (figure.flip_y) y = word(~y + static_cast<int>(tiles) * 16);
        FigureStrip strip;
        strip.look = look;
        strip.tiles = static_cast<std::uint8_t>(tiles);
        strip.upside_down = figure.flip_y;
        strip.rows = static_cast<std::uint8_t>(tiles);
        std::uint8_t rest = 0U;
        if (smaller) {
            strip.rows = static_cast<std::uint8_t>((static_cast<int>(tiles) * y_scale + 0xFF) >> 8);
            // Which lines of the tiles are left depends on how many tiles there are, so that the last line always is.
            strip.height = static_cast<std::uint8_t>((figure.height & 0xF0U) |
                p1[kLspcPaletteFadeRampLutOffset + (static_cast<std::size_t>(figure.height & 0x0FU) << 4U) + ((tiles - 1U) & 0x0FU)]);
            const int wide = x * x_scale;
            rest = static_cast<std::uint8_t>(wide);
            x = wide >> 8;
            y = y * y_scale;
            y = ((y & ~0xFFFF) | ((y + 0x80) & 0xFFFF)) >> 8;       // the original rounds the lower word alone
        }
        strip.y = static_cast<std::uint16_t>((y + figure.y) & 0x1FF);
        x = word(x + figure.x);
        for (unsigned column = 0U; column < columns; ++column, at += tiles * 2U) {
            unsigned width = full;
            if (smaller) {
                const unsigned sum = figure.flip_x ? rest + share : rest - share;
                if (sum > 0xFFU) --width;       // over or under
                rest = static_cast<std::uint8_t>(sum);
            }
            if (width == 0U) continue;
            if (figure.flip_x) x = word(x - static_cast<int>(width));
            if (x >= from && x < to && count < out.size()) {
                strip.x = static_cast<std::int16_t>(x);
                strip.width = static_cast<std::uint8_t>(width - 1U);
                strip.numbers = static_cast<std::uint32_t>(at & 0xFFFFFU);
                strip.beside = static_cast<std::uint16_t>(x + 8) >= 0x140U;
                out[count++] = strip;
            }
            if (!figure.flip_x) x = word(x + static_cast<int>(width));
        }
    }
    return count;
}

}  // namespace mslug2::recomp
