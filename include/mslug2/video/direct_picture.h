#pragma once

// Draws what the game wants to be seen (recomp/game_picture.h) without the original's video chip: no sprite list, no video memory,
// and none of the chip's limits. Where the original has to leave something out, because more than 96 strips meet on a line or a
// picture has more than 380 of them, this has everything; otherwise the two are the same, pixel for pixel
// (tools/check_direct_picture.py).

#include "mslug2/hal/storage.h"
#include "mslug2/recomp/cartridge.h"
#include "mslug2/recomp/game_picture.h"
#include "mslug2/video/reference_renderer.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace mslug2::video {

struct TileClock;       // src/video/tile_row.h

// Whether a column of a scroll plane that stands at pixel `x`, right of the original's picture, shows what stood there 512 pixels
// earlier, because its map ends before it: the game never fills such a column (P1 0x0966F4, 0x096C62). Skies are made for that:
// their maps have 32 columns, or a multiple, and go round for ever. Other maps end where the original's screen ends, and what
// follows was never meant to be seen. Two maps of other widths do go round on the original's screen, in Missions 2 and 4.
[[nodiscard]] bool is_old_column(std::span<const std::uint8_t> p1, std::uint32_t map, int map_column, int x);

// For changing over during play: what the game does not give again for the next picture. That is the letters, the planes' tiles,
// and where a plane is that stands still: the game only writes that while bit 0 of the plane's byte 0x80 is set (P1 0x096DF0), and
// after that the chip keeps showing it. `picture` is empty before; its figures come with the next list.
void picture_from_chip(const LspcState& chip, const recomp::CartridgeRam& ram, recomp::GamePicture& picture);
void chip_from_picture(const recomp::GamePicture& picture, LspcState& chip);

class DirectPicture {
public:
    // Parts have numbers that say whose they are: the columns of the planes always the same ones, from 1 on, then the strips
    // of the figures as they come.
    static constexpr std::size_t kFirstStrip = 1U + recomp::GamePicture::kPlanes * recomp::GamePicture::kSide;
    static constexpr std::size_t kParts = 1024U;
    struct Part {
        std::uint16_t figure = 0U;          // in the game's list; for a plane's column its plane
        recomp::FigureStrip strip{};
    };
    struct Options {
        bool wide = false;                  // what lies beside the original's picture, too
        bool original_limits = false;       // for the check: as many strips as the original has room for
    };

    // At the beginning of a picture. `picture` and the ROMs must stay until the next call.
    void read(const recomp::GamePicture& picture, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, Options options);
    void read(const recomp::GamePicture& picture, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2) { read(picture, p1, p2, Options{}); }

    // Beam line `line` (16..239 are visible) as palette entries. `clock`: of the tiles that are animated by themselves.
    void draw_line(hal::TileSource& tiles, TileClock clock, int line, LineIndices& out) const;
    void draw_line(hal::TileSource& tiles, const LspcState& clock, int line, LineIndices& out) const;
    // The same as parts that can be moved, back to front, and the letters, as ReferenceRenderer::read_line has them.
    using Spans = std::array<SpriteSpan, kParts>;
    std::size_t read_line(hal::TileSource& tiles, const LspcState& clock, int line, std::span<SpriteSpan> spans, LineIndices& letters) const;

    // All parts from back to front, by their numbers.
    [[nodiscard]] std::span<const std::uint16_t> order() const { return std::span(order_).first(ordered_); }
    [[nodiscard]] static bool of_plane(std::size_t part) { return part >= 1U && part < kFirstStrip; }
    [[nodiscard]] const Part& part(std::size_t number) const { return parts_[number]; }
    [[nodiscard]] const recomp::GamePicture& picture() const { return *picture_; }
    // Where it is now; a plane's column can move while the picture is drawn.
    struct Shape { int x = 0, y = 0, rows = 0; std::uint8_t shrink_x = 15U, shrink_y = 0xFFU; bool beside = false; };
    [[nodiscard]] Shape shape(std::size_t part) const;

private:
    template <typename Emit> void visit(hal::TileSource& tiles, TileClock clock, int line, bool beside, Emit&& emit) const;
    void add_figures(bool in_front, Options options);

    const recomp::GamePicture* picture_ = nullptr;
    std::span<const std::uint8_t> p1_{}, p2_{};
    bool wide_ = false;
    std::array<Part, kParts> parts_{};          // those of the planes are not used
    std::array<std::uint16_t, kParts> order_{};
    std::size_t ordered_ = 0U, strips_ = 0U;
};

}  // namespace mslug2::video
