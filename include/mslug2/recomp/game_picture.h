#pragma once

// What the game shows, in its own terms and without the video chip: figures, four scroll planes, letters, and the shimmer of
// hot air. The translated code fills this in where it decides what is to be seen (CartridgeRam::picture, if somebody wants it);
// no game code reads it. video/direct_picture.h draws it. Colours are the game's palettes, which are kept apart.
//
// Coordinates are the original's: x from the picture's left edge, y upwards, both going round after 512 pixels.

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

namespace mslug2::recomp {

struct GamePicture {
    static constexpr std::size_t kFigures = 384U, kPlanes = 4U, kSide = 32U, kTextColumns = 40U, kTextRows = 32U;

    // One of the game's drawings, made of one or more blocks of tiles, as an actor asks for it.
    struct Figure {
        std::uint32_t drawing = 0U;             // where the cartridge describes it
        std::uint32_t actor = 0U;               // whose it is, if somebody says so
        std::int16_t x = 0, y = 0;              // of its origin
        std::uint16_t order = 0U;               // the lower the farther back; of two equal ones the later is in front
        std::uint8_t palette = 0U;
        std::uint8_t width = 0xFFU, height = 0xFFU;     // its size, in 256ths less one
        bool flip_x = false, flip_y = false;
        bool in_front = false;                  // which of the two depths for figures
        std::uint16_t listed = 0U;              // of its strips inside of the picture: how many the original's list has room for
    };
    struct Figures {
        std::array<Figure, kFigures> figures{};
        std::uint16_t count = 0U;
        bool whole = false;     // everything in it was added since this picture is kept
    };

    // A cell of a map: the tile's lower 16 bits, and what the cartridge says about its look: palette (bits 8..15), the tile's
    // upper bits (4..7), which of its lower bits count through an animation (3: three of them, 2: two), upside down (1), mirrored (0).
    struct Tile { std::uint16_t number = 0U, look = 0U; };

    // A scroll plane: 32 columns of 32 tiles, side by side, that the game keeps filled with the part of its map around the
    // picture. They go round: what leaves on one side is filled anew and comes in on the other.
    struct Plane {
        struct Column {
            std::uint16_t y = 0U;           // of its upper edge
            std::uint8_t rows = 0U;         // that are shown, from the first tile on
            bool beside = false;            // outside of the original's picture, which does not show it
        };
        bool shown = false;
        std::uint16_t depth = 0U;           // in units of a strip; the plane takes 32 of them
        std::uint16_t x = 0U;               // of the left edge of column 0
        std::array<Column, kSide> columns{};
        std::array<std::array<Tile, kSide>, kSide> tiles{};     // by column and row
        std::uint16_t filled_at = 0U;       // the plane's depth when it was filled: at another one it begins empty
        std::uint32_t filled = 0U;          // the greater, the later it got its last tile
        std::uint32_t map = 0U;             // the map, and where its first column and the picture's are, for what lies beside the picture
        std::uint16_t window = 0U, origin = 0U;
        // The column of the map that belongs here; the map need not have it.
        [[nodiscard]] int map_column(std::size_t column) const noexcept {
            return static_cast<int>(((window + ((static_cast<unsigned>(column) - window) & 0x1FU) - origin) & 0xFFFU) ^ 0x800U) - 0x800;
        }
    };

    // Hot air: while the picture is drawn, the columns of plane 1 move up and down a little, one after the other.
    struct Shake {
        int pixel = 0;              // when, in pixels from the beginning of the display period
        std::uint8_t column = 0U, rows = 0U;
        std::uint16_t y = 0U;
    };
    static constexpr std::size_t kShakes = 128U, kShakenPlane = 1U;     // at once; 21 every four lines

    // For the game's code.
    void add(bool second_list, const Figure& figure) noexcept {
        auto& list = lists[being_filled[second_list ? 1U : 0U]];
        if (list.count == kFigures) return;
        list.figures[list.count] = figure;
        list.figures[list.count++].actor = actor;
    }
    void has_room_for(bool second_list, std::uint16_t strips) noexcept {       // the figure that was added last
        auto& list = lists[being_filled[second_list ? 1U : 0U]];
        if (list.count != 0U) list.figures[list.count - 1U].listed = strips;
    }
    void begin_list(bool second_list) noexcept {
        auto& list = lists[being_filled[second_list ? 1U : 0U]];
        list.count = 0U;
        list.whole = true;
    }
    // The list is shown from now on. `depths`: where the figures behind and those in front begin and end, in units of a strip.
    struct Depths { std::uint16_t begin = 0U, end = 0U; };
    void show_list(bool second_list, bool filled_backwards, Depths behind, Depths front) noexcept {
        auto& index = being_filled[second_list ? 1U : 0U];
        std::swap(index, shown_list);
        lists[index].count = 0U;
        lists[index].whole = false;
        backwards = filled_backwards;
        depths = {behind, front};
    }
    void set_tile(std::size_t plane, std::size_t column, std::size_t row, Tile tile) noexcept {
        if (plane >= kPlanes) return;
        planes[plane].tiles[column & 31U][row & 31U] = tile;
        planes[plane].filled = ++fills;
    }
    void clear_tiles(std::size_t plane, std::uint16_t depth) noexcept {
        if (plane >= kPlanes) return;
        planes[plane].tiles = {};
        planes[plane].filled_at = depth;
        planes[plane].filled = ++fills;
    }
    void fill_plane(std::size_t plane, std::uint16_t depth) noexcept { if (plane < kPlanes && planes[plane].filled_at != depth) clear_tiles(plane, depth); }
    void hide_plane(std::size_t plane) noexcept { if (plane < kPlanes) planes[plane].shown = false; }
    void shake(std::uint16_t column, std::uint16_t y, std::uint8_t rows) noexcept {
        if (shake_count < kShakes) shakes[shake_count++] = {0, static_cast<std::uint8_t>(column & 31U), rows, static_cast<std::uint16_t>(y & 0x1FFU)};
    }
    // What has shaken until this pixel, or, at the end of a display period, `period` pixels later.
    void run_shakes(int pixel, int period = 0) noexcept {
        std::size_t done = 0U;
        for (; done < shake_count && shakes[done].pixel < pixel; ++done)
            planes[kShakenPlane].columns[shakes[done].column] = {shakes[done].y, shakes[done].rows, false};
        if (done == 0U && period == 0) return;
        for (std::size_t i = done; i < shake_count; ++i) {
            shakes[i - done] = shakes[i];
            shakes[i - done].pixel -= period;
        }
        shake_count -= done;
    }
    // A scene is over: no figures, no planes. The letters stay.
    void end_scene() noexcept {
        lists[shown_list].count = 0U;
        for (auto& plane : planes) plane.shown = false;
    }

    // Letters: the game names a cell of the grid, and how far it is from there to the next one, and then writes cell after cell.
    // `port`: 0 the place, 2 a cell's contents, 4 the distance. Everything that does not concern the grid is left out.
    void write_letters(std::uint32_t port, std::uint16_t value) noexcept {
        constexpr std::uint16_t kGrid = 0x7000U;
        if (port == 0U) {
            pen = value;
        } else if (port == 2U) {
            if (const auto cell = static_cast<std::size_t>(pen - kGrid); pen >= kGrid && cell < text.size()) text[cell] = value;
            pen = static_cast<std::uint16_t>((pen & 0x8000U) | ((pen + pen_step) & 0x7FFFU));
        } else if (port == 4U) {
            pen_step = value;
        }
    }

    // Which plane the game keeps at this address; kPlanes: none.
    static constexpr std::size_t plane_at(std::uint32_t address) noexcept {
        constexpr std::array<std::uint32_t, kPlanes> kAddresses{0x0010C538U, 0x0010D5BEU, 0x0010E644U, 0x0010E6CAU};
        std::size_t plane = 0U;
        while (plane < kPlanes && kAddresses[plane] != (address & 0x00FFFFFFU)) ++plane;
        return plane;
    }
    [[nodiscard]] const Figures& shown() const noexcept { return lists[shown_list]; }

    bool alone = false;                                 // nobody keeps what the original's video chip has: the game need not fill it
    std::uint32_t actor = 0U;                           // the one whose frame runs
    std::array<Figures, 3> lists{};
    std::array<std::uint8_t, 2> being_filled{0U, 1U};   // the game has two lists, and shows one while it fills the other
    std::uint8_t shown_list = 2U;
    bool backwards = false;                             // the original gave out its strips from the front; the last of a drawing is then behind
    std::array<Depths, 2> depths{};
    std::array<Plane, kPlanes> planes{};
    std::uint32_t fills = 0U;                           // tiles that the planes got so far
    std::array<std::uint16_t, kTextColumns * kTextRows> text{};     // column by column: palette (bits 12..15) and letter
    std::uint16_t pen = 0U, pen_step = 0U;
    std::array<Shake, kShakes> shakes{};                // that are still to come in this picture
    std::size_t shake_count = 0U;
};

// A column of tiles, 16 pixels wide before it is made smaller: what a figure is made of.
struct FigureStrip {
    std::int16_t x = 0;                 // its left edge; does not go round
    std::uint16_t y = 0U;               // its upper edge, upwards from the same point as a plane's
    std::uint8_t rows = 0U;             // tiles that it covers, 16 lines each
    std::uint8_t width = 15U;           // pixels less one
    std::uint8_t height = 0xFFU;        // of 32 tiles, in 256ths less one
    std::uint16_t look = 0U;            // GamePicture::Tile::look of every tile
    std::uint8_t tiles = 0U;            // how many it has
    bool upside_down = false;           // the last one first
    std::uint32_t numbers = 0U;         // where the tiles' numbers are in the second program ROM
    bool beside = false;                // not in the original's picture: it leaves a strip out that is half outside of it or more
};
// The strips of a figure, in the order in which the original lists them; the same numbers as P1 0x07A87E..0x07EC2B. Those
// that are not between `from` and `to` are left out. Returns how many there are; `out` gets no more than it has room for.
std::size_t cut_figure(const GamePicture::Figure& figure, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
                       int from, int to, std::span<FigureStrip> out) noexcept;

}  // namespace mslug2::recomp
