#include "mslug2/video/reference_renderer.h"

#include <bit>

namespace mslug2::video {

namespace {

constexpr std::array<std::uint8_t, 16> kReverseNibble{0x0, 0x8, 0x4, 0xC, 0x2, 0xA, 0x6, 0xE,
                                                      0x1, 0x9, 0x5, 0xD, 0x3, 0xB, 0x7, 0xF};

// kKeptOfSixteen[n][k]: k-th kept line of a 16-line group that keeps n lines. Lines return in the order
// reverse(i) ^ 8: 8, 0, 12, 4, 10, ...
constexpr auto kKeptOfSixteen = [] {
    std::array<std::array<std::uint8_t, 16>, 17> table{};
    for (std::size_t n = 0; n <= 16U; ++n) {
        std::array<bool, 16> kept{};
        for (std::size_t i = 0; i < n; ++i) kept[kReverseNibble[i] ^ 8U] = true;
        std::size_t k = 0U;
        for (std::size_t line = 0; line < 16U; ++line)
            if (kept[line]) table[n][k++] = static_cast<std::uint8_t>(line);
    }
    return table;
}();

// Bit x set: source pixel x is drawn at horizontal shrink value n (n + 1 pixels are kept).
constexpr std::array<std::uint16_t, 16> kShrinkX = [] {
    constexpr std::array<std::uint8_t, 16> order{8, 4, 12, 2, 14, 6, 10, 0, 9, 3, 15, 7, 13, 1, 11, 5};
    std::array<std::uint16_t, 16> table{};
    std::uint16_t mask = 0U;
    for (std::size_t n = 0; n < 16U; ++n) {
        mask = static_cast<std::uint16_t>(mask | (1U << order[n]));
        table[n] = mask;
    }
    return table;
}();

// The video DAC: five resistors per channel (bit 0 weakest), the dark bit and the shadow latch each pull the sum down
// through one more resistor. Levels are scaled so that full brightness without pull-downs is 255.
constexpr auto kLevels = [] {
    constexpr std::array<double, 5> ladder{3900.0, 2200.0, 1000.0, 470.0, 220.0};
    constexpr std::array<double, 4> pulldown{1e12, 8200.0, 150.0, 147.0};   // none, dark, shadow, both
    std::array<std::array<std::uint8_t, 32>, 4> table{};
    double total = 0.0;
    for (const double r : ladder) total += 1.0 / r;
    for (std::size_t mode = 0; mode < 4U; ++mode) {
        for (std::size_t value = 0; value < 32U; ++value) {
            double on = 0.0;
            for (std::size_t bit = 0; bit < 5U; ++bit)
                if ((value >> bit & 1U) != 0U) on += 1.0 / ladder[bit];
            table[mode][value] = static_cast<std::uint8_t>(255.0 * on / (total + 1.0 / pulldown[mode]) + 0.5);
        }
    }
    return table;
}();

// 32 tiles and more fill all 512 lines.
bool covers_line(int line, int y, int rows) noexcept { return ((line - y) & 0x1FF) < rows * 16; }

// kSpread[b]: bit n of b as the lowest bit of nibble n.
constexpr auto kSpread = [] {
    std::array<std::uint32_t, 256> table{};
    for (std::uint32_t byte = 0; byte < 256U; ++byte)
        for (std::uint32_t bit = 0; bit < 8U; ++bit) table[byte] |= (byte >> bit & 1U) << bit * 4U;
    return table;
}();

std::uint32_t reversed_nibbles(std::uint32_t value) noexcept {
    value = (value >> 4U & 0x0F0F0F0FU) | (value & 0x0F0F0F0FU) << 4U;
    value = (value >> 8U & 0x00FF00FFU) | (value & 0x00FF00FFU) << 8U;
    return std::rotl(value, 16);
}

unsigned reversed_bits(unsigned value) noexcept {     // 16 of them
    return static_cast<unsigned>(kReverseNibble[value & 0xFU] << 12U | kReverseNibble[value >> 4U & 0xFU] << 8U |
                                 kReverseNibble[value >> 8U & 0xFU] << 4U | kReverseNibble[value >> 12U & 0xFU]);
}

}  // namespace

std::uint8_t shrunk_source_line(std::uint8_t shrink, std::uint8_t line) noexcept {
    if (shrink == 0xFFU) return line;
    if (line > shrink) return 0xFFU;
    // `shrink` + 1 lines are spread over 16 tiles: each keeps `base` lines, and the first `extra` tiles in return
    // order keep one more.
    const unsigned kept = shrink + 1U;
    const unsigned base = kept >> 4U, extra = kept & 0x0FU;
    unsigned remaining = line;
    for (unsigned tile = 0; tile < 16U; ++tile) {
        const unsigned in_tile = base + (kReverseNibble[tile ^ 8U] < extra ? 1U : 0U);
        if (remaining < in_tile) return static_cast<std::uint8_t>(tile << 4U | kKeptOfSixteen[in_tile][remaining]);
        remaining -= in_tile;
    }
    return 0xFFU;
}

std::uint32_t palette_word_to_rgb(std::uint16_t word, bool shadow) noexcept {
    const auto& levels = kLevels[(shadow ? 2U : 0U) | (word >> 15U)];
    const std::uint32_t r = levels[(word >> 7U & 0x1EU) | (word >> 14U & 1U)];
    const std::uint32_t g = levels[(word >> 3U & 0x1EU) | (word >> 13U & 1U)];
    const std::uint32_t b = levels[(word << 1U & 0x1EU) | (word >> 12U & 1U)];
    return r << 16U | g << 8U | b;
}

void palette_to_rgb(std::span<const std::uint16_t> palette, bool shadow, const LineIndices& line, std::uint32_t* out) noexcept {
    for (const auto index : line) *out++ = palette_word_to_rgb(palette[index], shadow);
}

void ReferenceRenderer::select_sprites(const LspcState& state, int line) noexcept {
    count_ = 0;
    bool covers = false;
    for (int sprite = 0; sprite < kSpritesPerScreen; ++sprite) {
        const auto scb3 = state.vram[0x8200U + static_cast<unsigned>(sprite)];
        if ((scb3 & 0x40U) == 0U) covers = covers_line(line, 0x200 - (scb3 >> 7U), scb3 & 0x3F);
        if (!covers) continue;
        sprites_[static_cast<std::size_t>(count_++)] = static_cast<std::uint16_t>(sprite);
        if (count_ == kSpritesPerLine) break;
    }
}

// What a sprite shows on a line: 16 pixels at most, 4 bits each, and which of them are not transparent.
struct ReferenceRenderer::Pixels {
    std::array<std::uint32_t, 2> nibbles{};
    unsigned palette = 0U, opaque = 0U;
    [[nodiscard]] std::uint16_t color(unsigned pixel) const noexcept {
        return static_cast<std::uint16_t>(palette | (nibbles[pixel >> 3U] >> (pixel & 7U) * 4U & 0x0FU));
    }
};

// Calls emit(sprite, x, pixels) for what each sprite shows on the line, from pixel x on.
template <int Left, int Right, typename Emit>
void ReferenceRenderer::visit_sprites(const LspcState& state, hal::TileSource& tiles, int line, Emit&& emit) const noexcept {
    // Sprites, lowest number first; the state of a sticky chain carries over from entry to entry.
    Shape shape;
    auto& [x, y, rows, shrink_x, shrink_y] = shape;
    // A list that holds at most sprite 0 is not followed by it again.
    const bool repeat_zero = count_ < kSpritesPerLine && !(count_ == 1 && sprites_[0] == 0U);
    for (int entry = 0; entry < count_ + (repeat_zero ? 1 : 0); ++entry) {
        const unsigned sprite = entry < count_ ? sprites_[static_cast<std::size_t>(entry)] : 0U;
        const auto scb2 = state.vram[0x8000U + sprite];
        const auto scb3 = state.vram[0x8200U + sprite];
        if ((scb3 & 0x40U) != 0U) {
            x = (x + static_cast<int>(shrink_x) + 1) & 0x1FF;
            shrink_x = scb2 >> 8U & 0x0FU;
        } else {
            y = 0x200 - (scb3 >> 7U);
            rows = scb3 & 0x3F;
            x = state.vram[0x8400U + sprite] >> 7U;
            shrink_x = scb2 >> 8U & 0x0FU;
            shrink_y = scb2 & 0xFFU;
        }
        visit_sprite<Left, Right>(state, tiles, line, sprite, entry < count_ ? sprite : static_cast<unsigned>(kSpritesPerScreen), shape, emit);
    }
}

// The same for one of them; emit gets it as `number`.
template <int Left, int Right, typename Emit>
void ReferenceRenderer::visit_sprite(const LspcState& state, hal::TileSource& tiles, int line, unsigned sprite, unsigned number, const Shape& shape, Emit&& emit) noexcept {
    const auto& [x, y, rows, shrink_x, shrink_y] = shape;
    {
        static_assert(kScreenWidth + Right <= 0x1F0 - Left);
        if (x >= kScreenWidth + Right && x <= 0x1F0 - Left) return;
        // Checked again because VRAM may have changed since the selection. A height of 0 covers every line here, which
        // only the repeated sprite 0 can reach: MAME shows it, and so does this renderer.
        if (rows != 0 && !covers_line(line, y, rows)) return;

        // Source line within the 32-tile column. The lower half mirrors the upper half's shrink pattern.
        const unsigned column_line = static_cast<unsigned>(line - y) & 0x1FFU;
        unsigned half_line = column_line & 0xFFU;
        bool mirrored = (column_line & 0x100U) != 0U;
        if (mirrored) half_line ^= 0xFFU;
        if (rows > 0x20) {
            // Full-height strips repeat the shrunk column, every other time mirrored.
            const unsigned period = (shrink_y + 1U) * 2U;
            half_line %= period;
            if (half_line > shrink_y) {
                half_line = period - 1U - half_line;
                mirrored = !mirrored;
            }
        }
        const unsigned source = shrunk_source_line(static_cast<std::uint8_t>(shrink_y), static_cast<std::uint8_t>(half_line));
        unsigned row = source & 0x0FU, tile = source >> 4U;
        if (mirrored) {
            row ^= 0x0FU;
            tile ^= 0x1FU;
        }

        const auto scb1 = static_cast<std::size_t>(sprite * 64U + tile * 2U);
        const auto attribute = state.vram[scb1 + 1U];
        std::uint32_t code = state.vram[scb1] | (static_cast<std::uint32_t>(attribute) << 12U & 0x70000U);
        if ((state.mode & kModeAutoAnimationOff) == 0U) {
            if ((attribute & 0x08U) != 0U) code = (code & ~7U) | (state.animation_counter & 7U);
            else if ((attribute & 0x04U) != 0U) code = (code & ~3U) | (state.animation_counter & 3U);
        }
        if ((attribute & 0x02U) != 0U) row ^= 0x0FU;
        const auto data = tiles.sprite_tile(code);
        if (data.planes01 == nullptr || data.planes23 == nullptr) return;
        // Gather each bitplane as 16 bits, bit n = pixel n from the left.
        const auto plane = [row](const std::uint8_t* rom, unsigned odd) {
            return static_cast<unsigned>(rom[32U + row * 2U + odd] | rom[row * 2U + odd] << 8U);
        };
        const unsigned p0 = plane(data.planes01, 0U), p1 = plane(data.planes01, 1U);
        const unsigned p2 = plane(data.planes23, 0U), p3 = plane(data.planes23, 1U);
        Pixels pixels;
        pixels.opaque = p0 | p1 | p2 | p3;
        if (pixels.opaque == 0U) return;
        const auto eight = [&](unsigned from) {
            return kSpread[p0 >> from & 0xFFU] | kSpread[p1 >> from & 0xFFU] << 1U | kSpread[p2 >> from & 0xFFU] << 2U | kSpread[p3 >> from & 0xFFU] << 3U;
        };
        pixels.nibbles = {eight(0U), eight(8U)};
        if ((attribute & 0x01U) != 0U) {
            pixels.nibbles = {reversed_nibbles(pixels.nibbles[1]), reversed_nibbles(pixels.nibbles[0])};
            pixels.opaque = reversed_bits(pixels.opaque);
        }
        if (shrink_x != 0x0FU) {
            Pixels kept;
            unsigned count = 0U;
            for (unsigned left = kShrinkX[shrink_x]; left != 0U; left &= left - 1U, ++count) {
                const auto pixel = static_cast<unsigned>(std::countr_zero(left));
                kept.nibbles[count >> 3U] |= (pixels.nibbles[pixel >> 3U] >> (pixel & 7U) * 4U & 0x0FU) << (count & 7U) * 4U;
                kept.opaque |= (pixels.opaque >> pixel & 1U) << count;
            }
            if (kept.opaque == 0U) return;
            pixels = kept;
        }
        pixels.palette = static_cast<unsigned>(attribute >> 8U) << 4U;
        emit(number, x >= 0x1F0 - Left ? x - 0x200 : x, pixels);
    }
}

namespace {

// Fix layer: 40 columns of 8x8 tiles over everything.
void draw_fix_line(const LspcState& state, hal::TileSource& tiles, int line, LineIndices& out) noexcept {
    const unsigned fix_row = static_cast<unsigned>(line) >> 3U, tile_row = static_cast<unsigned>(line) & 7U;
    constexpr std::array<std::uint8_t, 4> pair_offsets{0x10, 0x18, 0x00, 0x08};
    for (unsigned column = 0; column < 40U; ++column) {
        const auto cell = state.vram[0x7000U + column * 32U + fix_row];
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

}  // namespace

void ReferenceRenderer::draw_line(const LspcState& state, hal::TileSource& tiles, int line,
                                  LineIndices& out) const noexcept {
    out.fill(kBackdropColor);
    visit_sprites<0, 0>(state, tiles, line, [&out](unsigned, int x, const Pixels& pixels) {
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
    });
    draw_fix_line(state, tiles, line, out);
}

void ReferenceRenderer::set_span(SpriteSpan& span, unsigned sprite, int x, const Pixels& pixels) noexcept {
    span.sprite = static_cast<std::uint16_t>(sprite);
    span.x = static_cast<std::int16_t>(x);
    span.opaque = static_cast<std::uint16_t>(pixels.opaque);
    for (unsigned pixel = 0U; pixel < 16U; ++pixel) span.colors[pixel] = pixels.color(pixel);
}

std::size_t ReferenceRenderer::read_line(const LspcState& state, hal::TileSource& tiles, int line, LineSpans& spans,
                                         LineIndices& fix, bool wide) const noexcept {
    std::size_t count = 0U;
    const auto take = [&](unsigned sprite, int x, const Pixels& pixels) { set_span(spans[count++], sprite, x, pixels); };
    if (wide) visit_sprites<kWideLeft, kWideRight>(state, tiles, line, take);
    else visit_sprites<kSpanMargin, kSpanMargin>(state, tiles, line, take);
    fix.fill(0U);
    if (line >= kFirstVisibleLine && line < kVblankLine) draw_fix_line(state, tiles, line, fix);
    return count;
}

std::size_t ReferenceRenderer::read_columns(const LspcState& state, hal::TileSource& tiles, int line, std::span<const Column> columns, LineSpans& spans) noexcept {
    std::size_t count = 0U;
    for (const auto& column : columns) {
        const auto scb2 = state.vram[0x8000U + column.sprite];
        const Shape shape{state.vram[0x8400U + column.sprite] >> 7U, 0x200 - (column.position_and_height >> 7U), column.position_and_height & 0x3F,
                          scb2 >> 8U & 0x0FU, scb2 & 0xFFU};
        if (shape.rows == 0) continue;
        visit_sprite<kWideLeft, kWideRight>(state, tiles, line, column.sprite, column.sprite, shape, [&](unsigned sprite, int x, const Pixels& pixels) {
            if (count < spans.size()) set_span(spans[count++], sprite, x, pixels);
        });
    }
    return count;
}

}  // namespace mslug2::video
