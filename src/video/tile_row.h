#pragma once

// One line of a sprite, for every renderer: which line of which tile it shows when it is shrunk, mirrored or repeated, and the
// pixels of that line.

#include "mslug2/hal/storage.h"
#include "mslug2/video/reference_renderer.h"

#include <array>
#include <bit>
#include <cstdint>

namespace mslug2::video {

// A column of tiles on the screen. `y`: the beam line of its upper edge; lines go round after 512.
struct ColumnShape { int y = 0, rows = 0; unsigned shrink_x = 0U, shrink_y = 0U; };

// 32 tiles and more fill all 512 lines.
inline bool covers_line(int line, int y, int rows) noexcept { return ((line - y) & 0x1FF) < rows * 16; }

// Which of its 32 tiles and of that one's 16 lines a column shows on this line.
struct TileLine { unsigned tile = 0U, row = 0U; };
inline TileLine tile_line(int line, const ColumnShape& shape) noexcept {
    // Source line within the 32-tile column. The lower half mirrors the upper half's shrink pattern.
    const unsigned column_line = static_cast<unsigned>(line - shape.y) & 0x1FFU;
    unsigned half_line = column_line & 0xFFU;
    bool mirrored = (column_line & 0x100U) != 0U;
    if (mirrored) half_line ^= 0xFFU;
    if (shape.rows > 0x20) {
        // Full-height strips repeat the shrunk column, every other time mirrored.
        const unsigned period = (shape.shrink_y + 1U) * 2U;
        half_line %= period;
        if (half_line > shape.shrink_y) {
            half_line = period - 1U - half_line;
            mirrored = !mirrored;
        }
    }
    const unsigned source = shrunk_source_line(static_cast<std::uint8_t>(shape.shrink_y), static_cast<std::uint8_t>(half_line));
    return mirrored ? TileLine{source >> 4U ^ 0x1FU, (source & 0x0FU) ^ 0x0FU} : TileLine{source >> 4U, source & 0x0FU};
}

// The tile itself: its number with the upper bits that `attribute` has, or the one whose turn it is if it is animated.
struct TileClock { bool stopped = false; std::uint8_t count = 0U; };
inline std::uint32_t tile_code(std::uint16_t number, std::uint16_t attribute, TileClock clock) noexcept {
    const std::uint32_t code = number | (static_cast<std::uint32_t>(attribute) << 12U & 0x70000U);
    if (clock.stopped) return code;
    if ((attribute & 0x08U) != 0U) return (code & ~7U) | (clock.count & 7U);
    return (attribute & 0x04U) != 0U ? (code & ~3U) | (clock.count & 3U) : code;
}

// What a sprite shows on a line: 16 pixels at most, 4 bits each, and which of them are not transparent.
struct TilePixels {
    std::array<std::uint32_t, 2> nibbles{};
    unsigned palette = 0U, opaque = 0U;
    [[nodiscard]] std::uint16_t color(unsigned pixel) const noexcept {
        return static_cast<std::uint16_t>(palette | (nibbles[pixel >> 3U] >> (pixel & 7U) * 4U & 0x0FU));
    }
};

namespace detail {

inline constexpr std::array<std::uint8_t, 16> kReverseNibble{0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE,
                                                             0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF};

// Bit x set: source pixel x is drawn at horizontal shrink value n (n + 1 pixels are kept).
inline constexpr std::array<std::uint16_t, 16> kShrinkX = [] {
    constexpr std::array<std::uint8_t, 16> order{8, 4, 12, 2, 14, 6, 10, 0, 9, 3, 15, 7, 13, 1, 11, 5};
    std::array<std::uint16_t, 16> table{};
    std::uint16_t mask = 0U;
    for (std::size_t n = 0; n < 16U; ++n) {
        mask = static_cast<std::uint16_t>(mask | (1U << order[n]));
        table[n] = mask;
    }
    return table;
}();

// kSpread[b]: bit n of b as the lowest bit of nibble n.
inline constexpr auto kSpread = [] {
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t byte = 0; byte < 256U; ++byte)
        for (std::uint32_t bit = 0; bit < 8U; ++bit) table[byte] |= (byte >> bit & 1U) << bit * 4U;
    return table;
}();

inline std::uint32_t reversed_nibbles(std::uint32_t value) noexcept {
    value = (value >> 4U & 0x0F0F0F0FU) | (value & 0x0F0F0F0FU) << 4U;
    value = (value >> 8U & 0x00FF00FFU) | (value & 0x00FF00FFU) << 8U;
    return std::rotl(value, 16);
}

inline unsigned reversed_bits(unsigned value) noexcept {     // 16 of them
    return static_cast<unsigned>(kReverseNibble[value & 0xFU] << 12U | kReverseNibble[value >> 4U & 0xFU] << 8U |
                                 kReverseNibble[value >> 8U & 0xFU] << 4U | kReverseNibble[value >> 12U & 0xFU]);
}

}  // namespace detail

// Line `row` of a tile. False: all of it is transparent.
inline bool read_tile_line(hal::TileSource& tiles, std::uint32_t code, std::uint16_t attribute, unsigned row, unsigned shrink_x, TilePixels& pixels) noexcept {
    if ((attribute & 0x02U) != 0U) row ^= 0x0FU;
    const auto data = tiles.sprite_tile(code);
    if (data.planes01 == nullptr || data.planes23 == nullptr) return false;
    // Gather each bitplane as 16 bits, bit n = pixel n from the left.
    const auto plane = [row](const std::uint8_t* rom, unsigned odd) {
        return static_cast<unsigned>(rom[32U + row * 2U + odd] | rom[row * 2U + odd] << 8U);
    };
    const unsigned p0 = plane(data.planes01, 0U), p1 = plane(data.planes01, 1U);
    const unsigned p2 = plane(data.planes23, 0U), p3 = plane(data.planes23, 1U);
    pixels.opaque = p0 | p1 | p2 | p3;
    if (pixels.opaque == 0U) return false;
    const auto eight = [&](unsigned from) {
        using detail::kSpread;
        return kSpread[p0 >> from & 0xFFU] | kSpread[p1 >> from & 0xFFU] << 1U | kSpread[p2 >> from & 0xFFU] << 2U | kSpread[p3 >> from & 0xFFU] << 3U;
    };
    pixels.nibbles = {eight(0U), eight(8U)};
    if ((attribute & 0x01U) != 0U) {
        pixels.nibbles = {detail::reversed_nibbles(pixels.nibbles[1]), detail::reversed_nibbles(pixels.nibbles[0])};
        pixels.opaque = detail::reversed_bits(pixels.opaque);
    }
    if (shrink_x != 0x0FU) {
        TilePixels kept;
        unsigned count = 0U;
        for (unsigned left = detail::kShrinkX[shrink_x]; left != 0U; left &= left - 1U, ++count) {
            const auto pixel = static_cast<unsigned>(std::countr_zero(left));
            kept.nibbles[count >> 3U] |= (pixels.nibbles[pixel >> 3U] >> (pixel & 7U) * 4U & 0x0FU) << (count & 7U) * 4U;
            kept.opaque |= (pixels.opaque >> pixel & 1U) << count;
        }
        if (kept.opaque == 0U) return false;
        pixels = kept;
    }
    pixels.palette = static_cast<unsigned>(attribute >> 8U) << 4U;
    return true;
}

inline void set_span(SpriteSpan& span, unsigned sprite, int x, const TilePixels& pixels) noexcept {
    span.sprite = static_cast<std::uint16_t>(sprite);
    span.x = static_cast<std::int16_t>(x);
    span.opaque = static_cast<std::uint16_t>(pixels.opaque);
    for (unsigned pixel = 0U; pixel < 16U; ++pixel) span.colors[pixel] = pixels.color(pixel);
}

// Draws the part of it that is inside of the original's picture.
inline void draw_tile_line(const TilePixels& pixels, int x, LineIndices& out) noexcept {
    unsigned opaque = pixels.opaque;
    if (x < 0) opaque &= 0xFFFFU << -x;
    else if (x > kScreenWidth - 16) opaque &= 0xFFFFU >> (x - (kScreenWidth - 16));
    if (opaque == 0xFFFFU) {
        auto* at = out.data() + x;
        for (auto nibbles : pixels.nibbles)
            for (unsigned pixel = 0U; pixel < 8U; ++pixel, nibbles >>= 4U) *at++ = static_cast<std::uint16_t>(pixels.palette | (nibbles & 0x0FU));
        return;
    }
    for (; opaque != 0U; opaque &= opaque - 1U) {
        const auto pixel = static_cast<unsigned>(std::countr_zero(opaque));
        out[static_cast<std::size_t>(x + static_cast<int>(pixel))] = pixels.color(pixel);
    }
}

// The letters of one line over everything: 40 cells of 8x8 pixels. cell(column): palette (bits 12..15) and letter of the line's row.
template <typename Cell>
void draw_letters(hal::TileSource& tiles, unsigned tile_row, LineIndices& out, Cell&& cell_at) noexcept {
    constexpr std::array<std::uint8_t, 4> pair_offsets{0x10, 0x18, 0x00, 0x08};
    for (unsigned column = 0; column < 40U; ++column) {
        const std::uint16_t cell = cell_at(column);
        const auto* tile = tiles.fix_tile(static_cast<std::uint16_t>(cell & 0x0FFFU));
        if (tile == nullptr) continue;
        const auto palette = static_cast<unsigned>(cell >> 12U) << 4U;
        if ((tile[tile_row] | tile[0x08U + tile_row] | tile[0x10U + tile_row] | tile[0x18U + tile_row]) == 0U) continue;
        for (unsigned pair = 0; pair < 4U; ++pair) {
            const auto data = tile[pair_offsets[pair] + tile_row];
            const auto at = static_cast<std::size_t>(column * 8U + pair * 2U);
            if ((data & 0x0FU) != 0U) out[at] = static_cast<std::uint16_t>(palette | (data & 0x0FU));
            if ((data & 0xF0U) != 0U) out[at + 1U] = static_cast<std::uint16_t>(palette | data >> 4U);
        }
    }
}

}  // namespace mslug2::video
