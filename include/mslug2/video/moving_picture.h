#pragma once

// A picture taken apart into its sprites, so that it can be drawn again at any size with the sprites moved by parts of a pixel.
// Drawn without moving anything it is the reference renderer's picture, every pixel enlarged: raster effects, shrinking and
// the limit of 96 sprites on a line included. runtime/smooth_display.h decides how far the sprites move.
//
// It can also be drawn wider than the original's. The chip knows positions across 512 pixels, and the game keeps its scroll planes
// filled beyond both edges; the strips of its sprites that it leaves out there come from recomp::SpriteLog. The game covers the
// first and the last 8 pixels of every line with black cells of the fix layer. The wide picture leaves these away, unless the
// column next to them is part of a wipe: then the wipe goes on to the wide picture's edge. Where the scenery beside the picture
// ends, at the beginning of a stage or behind a wall, there is nothing more to see: best_view() shows more of the other side.

#include "mslug2/video/direct_picture.h"
#include "mslug2/video/reference_renderer.h"
#include "mslug2/video/scene.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace mslug2::video {

struct Move { float x = 0.0F, y = 0.0F; };      // pixels of the game, y downwards

class MovingPicture {
public:
    static constexpr int kPlaces = kSpritesPerScreen + 1;
    static constexpr int kStrips = 256;     // beside the picture; their places follow those of the chip
    static constexpr int kAllPlaces = static_cast<int>(DirectPicture::kParts);      // without the chip every part has one (add_direct_line)
    static_assert(kAllPlaces >= kPlaces + kStrips);
    static constexpr int kMargin = 16;      // lines above and below the picture that are kept for sprites that move in
    using Moves = std::array<Move, static_cast<std::size_t>(kAllPlaces)>;

    // Position, height and size of a sprite as the chip has it, chains resolved, on the first line of the picture.
    struct Place {
        std::int16_t x = 0, y = 0;              // left edge -192..319 (wide: -80..431) and beam line of the top edge -256..255
        std::uint16_t rows = 0U, shrink = 0U;   // 0 rows: not there
        std::uint16_t tile = 0U, attribute = 0U;
        std::uint16_t chain = 0U;               // the sprite that this one hangs on
    };

    void clear();
    void set_wide(bool wide) { wide_ = wide; }      // keep what a wide picture shows, too
    // Beam line kFirstVisibleLine - kMargin .. kVblankLine + kMargin - 1, top to bottom. The renderer has chosen its sprites.
    void add_line(const ReferenceRenderer& renderer, const LspcState& state, std::span<const std::uint16_t> palette, hal::TileSource& tiles, int line);
    // The places, as the picture begins. `planes`: the columns of the scroll planes; those that only the wide picture shows with
    // their word for position and height, the others with 0.
    void read_places(const LspcState& state, std::span<const ReferenceRenderer::Column> planes = {});
    // The strips beside the picture as sprites 1, 2, ... of a chip of their own, all at its left edge, because they can be farther
    // apart than its 512 pixels; `behind`: the places that they are just behind of, never falling. After read_places, and then
    // add_strips for every line that add_line gets.
    void set_strips(const LspcState& state, std::span<const std::uint16_t> behind, std::span<const std::int16_t> left_edges);
    void add_strips(const ReferenceRenderer& renderer, const LspcState& state, std::span<const std::uint16_t> palette, hal::TileSource& tiles, int line);
    // Instead of all that: the picture as the game describes it. Parts keep their numbers as places. read_direct comes before the
    // first line.
    void read_direct(const DirectPicture& picture);
    void add_direct_line(const DirectPicture& picture, const LspcState& clock, std::span<const std::uint16_t> palette, hal::TileSource& tiles, int line);
    // After the last line. `before`: the picture before this one; where its scenery ended, this one's does, too, if it can.
    void sort(const MovingPicture* before = nullptr);

    [[nodiscard]] const std::array<Place, static_cast<std::size_t>(kAllPlaces)>& places() const { return places_; }

    // The part of the scene to be drawn, in enlarged pixels: `left` counts from the original's left edge. Only a wide one, for
    // which the picture has to be kept wide, shows the strips beside the picture and leaves the black columns away. The text
    // stays in its middle.
    struct View {
        int left = 0, width = 0;
        bool wide = false;
        bool continued = false;     // beyond the scenery's ends its outermost strips go on, again and again
    };
    static constexpr View original(int scale) { return {0, kScreenWidth * scale, false}; }
    // As much of the scene as there is, up to `width` enlarged pixels: with the original's picture in the middle, or, where the
    // scenery ends, with that end at the edge. A picture that was painted for the original's screen, such as the title, keeps
    // its place in the middle, and its background goes on to both sides.
    [[nodiscard]] View best_view(const Moves& moves, int width, int scale) const;

    // Draws the lines [first, last) of this view, enlarged `scale` times, into `out`, which holds only these lines, 0xFFRRGGBB.
    // `extra` is drawn between the others: sprites of another picture (`other`), moved in their own way, just behind the
    // sprite `behind` of this one.
    struct Extra {
        const MovingPicture* other = nullptr;
        std::uint16_t sprite = 0U, behind = 0U;
        Move move{};
    };
    void draw(const Moves& moves, std::span<const Extra> extra, View view, int scale, int first, int last, std::span<std::uint32_t> out) const;
    // The same as a list, without drawing anything.
    void read_scene(const Moves& moves, std::span<const Extra> extra, View view, int scale, Scene& out) const;
    // Which places are sprites of their own, and not scenery; only read_scene tells them apart.
    using Actors = std::array<bool, static_cast<std::size_t>(kAllPlaces)>;
    void set_actors(const Actors& actors) { actors_ = actors; }

    // Where the scenery ends beside the picture: the first pixel (left) or the one after the last (right) that is still shown,
    // and the place in the chip whose movement it follows, or -1 if it does not end.
    struct End { std::int16_t x = 0, place = -1; };
    [[nodiscard]] const std::array<End, 2>& ends() const { return ends_; }

    // For tests: a colour that the game does not have in the place of the backdrop, to find gaps.
    void mark_backdrop(std::uint32_t color) { backdrop_.fill(color); }

private:
    struct Span {
        std::int16_t x = 0, line = 0;
        std::uint16_t sprite = 0U, opaque = 0U;
        std::array<std::uint32_t, 16> pixels{};
    };
    // The palette's colours as they were last seen; converting them for every pixel would take longer than anything else.
    struct Color { std::uint32_t source = 0U, rgb = 0U; };
    std::uint32_t color(std::uint16_t index, std::uint16_t word, bool shadow);
    std::vector<Color> colors_ = std::vector<Color>(0x1000U);
    // A sprite of this or another picture and where it goes; the spans from `next` on have not been drawn completely.
    struct Piece {
        const MovingPicture* picture;
        std::uint32_t next, end;
        int x, y;
    };
    // Calls add(picture, sprite, move) for everything in this view, back to front.
    template <typename Add> void visit_pieces(const Moves& moves, std::span<const Extra> extra, View view, bool continued, Add&& add) const;
    [[nodiscard]] bool continues(View view) const { return view.wide && view.continued && ends_[0].place >= 0 && ends_[1].place >= 0; }
    // The black beyond an end of the scenery, and the text: the colour of a pixel in the line `row`, or 0.
    struct Black { int from = 0, to = 0; };
    [[nodiscard]] Black black_beyond(std::size_t right, const Moves& moves, View view, int scale) const;
    [[nodiscard]] std::uint32_t text_at(std::size_t row, int x, bool wide) const;
    struct TextColumns { int text = 0, first = 0, last = 0; };      // where it begins in enlarged pixels; the columns that this view has
    static TextColumns text_columns(View view, int scale);
    void draw_piece(Piece& piece, int width, int scale, int first, int last, std::span<std::uint32_t> out) const;
    void draw_front(const Moves& moves, View view, bool continued, int scale, int first, int last, std::span<std::uint32_t> out) const;
    void add_spans(std::span<const SpriteSpan> found, std::size_t first_place, std::span<const std::uint16_t> palette, bool shadow, int line);
    // The text of a line, the backdrop, and what covers both ends of it. cell(column): the letter there.
    template <typename Cell> void add_front(const LineIndices& letters, std::span<const std::uint16_t> palette, bool shadow, int line, Cell&& cell);

    bool wide_ = false;
    Actors actors_{};
    std::vector<Span> spans_{};             // line by line; keeps its room from picture to picture
    std::vector<std::uint32_t> order_{};    // the same sorted by sprite
    std::array<std::uint32_t, static_cast<std::size_t>(kAllPlaces) + 1U> begins_{};
    std::array<Place, static_cast<std::size_t>(kAllPlaces)> places_{};
    std::array<ReferenceRenderer::Column, static_cast<std::size_t>(kPlaces)> columns_{};
    std::size_t column_count_ = 0U;
    std::array<bool, static_cast<std::size_t>(kAllPlaces)> only_wide_{}, of_plane_{};   // not in the original's picture; of a scroll plane
    std::array<bool, static_cast<std::size_t>(kPlaces)> put_away_{};
    std::array<std::uint16_t, static_cast<std::size_t>(kAllPlaces)> sequence_{};    // the places from back to front
    std::size_t sequence_count_ = 0U;
    static constexpr int kSeen = kWideLeft + kScreenWidth + kWideRight;
    using SceneryLine = std::array<std::uint64_t, static_cast<std::size_t>(kSeen + 63) / 64U>;       // bit 0: kWideLeft pixels left of the original's picture
    std::array<SceneryLine, static_cast<std::size_t>(kScreenHeight)> scenery_{}, anything_{};    // where a plane is; where that or a sprite is
    std::array<End, 2> ends_{};             // left and right
    [[nodiscard]] int end_at(std::size_t right, const Moves& moves, int scale) const;
    static void see(SceneryLine& seen, int x, unsigned opaque);
    void find_ends(const MovingPicture* before);
    std::size_t strips_ = 0U;
    std::array<std::uint32_t, static_cast<std::size_t>(kScreenHeight)> backdrop_{};
    std::array<std::array<std::uint32_t, static_cast<std::size_t>(kScreenWidth)>, static_cast<std::size_t>(kScreenHeight)> fix_{};     // 0: transparent
    std::array<bool, static_cast<std::size_t>(kScreenHeight)> has_fix_{};
    struct Side {
        bool covered = false;                       // by the black column
        std::array<std::uint32_t, 8> pixels{};      // of the wipe that goes on there; 0: transparent
    };
    std::array<std::array<Side, 2>, static_cast<std::size_t>(kScreenHeight)> sides_{};      // left and right
};

}  // namespace mslug2::video
