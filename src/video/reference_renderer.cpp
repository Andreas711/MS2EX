#include "mslug2/video/reference_renderer.h"

#include "tile_row.h"

namespace mslug2::video {

namespace {

using detail::kReverseNibble;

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

// Calls emit(sprite, x, pixels) for what each sprite shows on the line, from pixel x on.
template <int Left, int Right, typename Emit>
void ReferenceRenderer::visit_sprites(const LspcState& state, hal::TileSource& tiles, int line, Emit&& emit) const noexcept {
    // Sprites, lowest number first; the state of a sticky chain carries over from entry to entry.
    ColumnShape shape;
    int x = 0;
    auto& [y, rows, shrink_x, shrink_y] = shape;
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
        visit_sprite<Left, Right>(state, tiles, line, sprite, entry < count_ ? sprite : static_cast<unsigned>(kSpritesPerScreen), x, shape, emit);
    }
}

// The same for one of them; emit gets it as `number`.
template <int Left, int Right, typename Emit>
void ReferenceRenderer::visit_sprite(const LspcState& state, hal::TileSource& tiles, int line, unsigned sprite, unsigned number, int x, const ColumnShape& shape,
                                     Emit&& emit) noexcept {
    static_assert(kScreenWidth + Right <= 0x1F0 - Left);
    if (x >= kScreenWidth + Right && x <= 0x1F0 - Left) return;
    // Checked again because VRAM may have changed since the selection. A height of 0 covers every line here, which
    // only the repeated sprite 0 can reach: MAME shows it, and so does this renderer.
    if (shape.rows != 0 && !covers_line(line, shape.y, shape.rows)) return;
    const auto [tile, row] = tile_line(line, shape);
    const auto scb1 = static_cast<std::size_t>(sprite * 64U + tile * 2U);
    const auto attribute = state.vram[scb1 + 1U];
    const auto code = tile_code(state.vram[scb1], attribute, {(state.mode & kModeAutoAnimationOff) != 0U, state.animation_counter});
    TilePixels pixels;
    if (read_tile_line(tiles, code, attribute, row, shape.shrink_x, pixels)) emit(number, x >= 0x1F0 - Left ? x - 0x200 : x, pixels);
}

namespace {

// Fix layer: 40 columns of 8x8 tiles over everything.
void draw_fix_line(const LspcState& state, hal::TileSource& tiles, int line, LineIndices& out) noexcept {
    const auto fix_row = static_cast<std::size_t>(line) >> 3U;
    draw_letters(tiles, static_cast<unsigned>(line) & 7U, out, [&](unsigned column) { return state.vram[0x7000U + column * 32U + fix_row]; });
}

}  // namespace

void ReferenceRenderer::draw_line(const LspcState& state, hal::TileSource& tiles, int line,
                                  LineIndices& out) const noexcept {
    out.fill(kBackdropColor);
    visit_sprites<0, 0>(state, tiles, line, [&out](unsigned, int x, const TilePixels& pixels) { draw_tile_line(pixels, x, out); });
    draw_fix_line(state, tiles, line, out);
}

std::size_t ReferenceRenderer::read_line(const LspcState& state, hal::TileSource& tiles, int line, LineSpans& spans,
                                         LineIndices& fix, bool wide) const noexcept {
    std::size_t count = 0U;
    const auto take = [&](unsigned sprite, int x, const TilePixels& pixels) { set_span(spans[count++], sprite, x, pixels); };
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
        const ColumnShape shape{0x200 - (column.position_and_height >> 7U), column.position_and_height & 0x3F, scb2 >> 8U & 0x0FU, scb2 & 0xFFU};
        if (shape.rows == 0) continue;
        visit_sprite<kWideLeft, kWideRight>(state, tiles, line, column.sprite, column.sprite, state.vram[0x8400U + column.sprite] >> 7U, shape, [&](unsigned sprite, int x, const TilePixels& pixels) {
            if (count < spans.size()) set_span(spans[count++], sprite, x, pixels);
        });
    }
    return count;
}

}  // namespace mslug2::video
