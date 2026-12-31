#pragma once

// Reference renderer: LSPC state + palette + tile ROMs -> pixels, one scanline at a time, matching MAME's output
// exactly (tools/check_display_renderer.py). Working line by line lets raster interrupts change VRAM mid-frame and
// keeps the memory need to a few hundred bytes, so the same code can feed a scanline display on a small device.

#include "mslug2/hal/storage.h"
#include "mslug2/video/lspc.h"

#include <array>
#include <cstdint>
#include <span>

namespace mslug2::video {

inline constexpr int kSpritesPerScreen = 381;
inline constexpr int kSpritesPerLine = 96;
inline constexpr std::uint16_t kBackdropColor = 0x0FFFU;   // palette entry shown where nothing is drawn

using LineIndices = std::array<std::uint16_t, kScreenWidth>;

// Source line (0..255) shown on output line `line` of a 256-line sprite column shrunk to `shrink` + 1 lines, or 0xFF
// past its end. This is the content of the system's LO ROM: shrinking by one step drops one more line, in a fixed
// bit-reversed order, so the table is generated here instead of being loaded.
std::uint8_t shrunk_source_line(std::uint8_t shrink, std::uint8_t line) noexcept;

// 0x00RRGGBB of a palette word, through the DAC's resistor ladder (dark bit 15; `shadow` darkens the whole screen).
std::uint32_t palette_word_to_rgb(std::uint16_t word, bool shadow) noexcept;
// The same for a whole line of palette entries, kScreenWidth pixels.
void palette_to_rgb(std::span<const std::uint16_t> palette, bool shadow, const LineIndices& line, std::uint32_t* out) noexcept;

// What one sprite shows on one line: up to 16 pixels from `x` on, as palette entries.
struct SpriteSpan {
    std::uint16_t sprite = 0U;      // kSpritesPerScreen for sprite 0 when the chip draws it once more at the end
    std::int16_t x = 0;
    std::uint16_t opaque = 0U;      // bit n: pixel n shows
    std::array<std::uint16_t, 16> colors{};
};
using LineSpans = std::array<SpriteSpan, static_cast<std::size_t>(kSpritesPerLine) + 1U>;

class ReferenceRenderer {
public:
    // Picks the sprites of beam line `line`. The chip does this one line ahead, so a frame calls select_sprites(line),
    // applies the VRAM writes that land during `line`, then calls draw_line(line).
    void select_sprites(const LspcState& state, int line) noexcept;

    // Draws beam line `line` (16..239 are visible) as palette entries 0..0xFFF.
    void draw_line(const LspcState& state, hal::TileSource& tiles, int line, LineIndices& out) const noexcept;

    // The same as parts that can be moved: the sprites' spans, back to front, including those up to kSpanMargin pixels
    // outside of the picture (if `wide`, wherever the chip can have them: from kWideLeft + 16 pixels left of it to kWideRight
    // right of it), and the fix layer, 0 where it is transparent. Drawn over each other they give draw_line's line.
    static constexpr int kSpanMargin = 32;
    std::size_t read_line(const LspcState& state, hal::TileSource& tiles, int line, LineSpans& spans, LineIndices& fix, bool wide = false) const noexcept;

    // Sprites that the chip has switched off by a height of 0, shown with another word for position and height, as far out as
    // for a wide line. Whether the line has room for them does not matter.
    struct Column { std::uint16_t sprite = 0U, position_and_height = 0U; };
    static std::size_t read_columns(const LspcState& state, hal::TileSource& tiles, int line, std::span<const Column> columns, LineSpans& spans) noexcept;

private:
    template <int Left, int Right, typename Emit>
    void visit_sprites(const LspcState& state, hal::TileSource& tiles, int line, Emit&& emit) const noexcept;
    struct Pixels;
    static void set_span(SpriteSpan& span, unsigned sprite, int x, const Pixels& pixels) noexcept;
    struct Shape { int x = 0, y = 0, rows = 0; unsigned shrink_x = 0U, shrink_y = 0U; };
    template <int Left, int Right, typename Emit>
    static void visit_sprite(const LspcState& state, hal::TileSource& tiles, int line, unsigned sprite, unsigned number, const Shape& shape, Emit&& emit) noexcept;
    // The sprite list ends in one 0 entry unless it is full: the chip then draws sprite 0 once more.
    std::array<std::uint16_t, kSpritesPerLine> sprites_{};
    int count_ = 0;
};

}  // namespace mslug2::video
