#include "mslug2/video/direct_picture.h"

#include "mslug2/recomp/stage_data.h"
#include "tile_row.h"

#include <algorithm>

namespace mslug2::video {

namespace {

using recomp::GamePicture;

constexpr std::size_t kPlacesInChip = static_cast<std::size_t>(kSpritesPerScreen);
constexpr int kSpare = 32;      // pixels beyond a wide picture's edges, for figures that glide in

TileClock clock_of(const LspcState& state) { return {(state.mode & kModeAutoAnimationOff) != 0U, state.animation_counter}; }

}  // namespace

bool is_old_column(std::span<const std::uint8_t> p1, std::uint32_t map, int map_column, int x) {
    constexpr std::uint32_t kGoesRound33 = 0x0C7A66U, kGoesRound144 = 0x0CAC82U;
    if (map_column < 0 || map == kGoesRound33 || map == kGoesRound144 || std::size_t{map} + 10U > p1.size()) return false;
    const int width = p1[map + 8U] << 8U | p1[map + 9U];
    // Places from here on are at the picture's left side already, where the old column is the right one.
    return map_column >= width && width % 32 != 0 && x < kScreenWidth + kWideRight;
}

void picture_from_chip(const LspcState& chip, const recomp::CartridgeRam& ram, GamePicture& picture) {
    constexpr std::array<std::size_t, GamePicture::kPlanes> kInRam{0xC538U, 0xD5BEU, 0xE644U, 0xE6CAU};     // where the game keeps them
    for (std::size_t i = 0U; i < picture.planes.size(); ++i) {
        const auto word = [&b = ram.bytes, at = kInRam[i]](std::size_t offset) { return static_cast<std::uint16_t>(b[at + offset] << 8U | b[at + offset + 1U]); };
        auto& plane = picture.planes[i];
        plane.filled_at = plane.depth = word(0x2AU);
        const std::size_t first = plane.depth + std::size_t{1U};
        if (first + GamePicture::kSide > kPlacesInChip) continue;
        for (std::size_t at = 0U; at < 1024U; ++at)
            plane.tiles[at / 32U][at % 32U] = {chip.vram[(first * 32U + at) * 2U], chip.vram[(first * 32U + at) * 2U + 1U]};
        plane.map = std::uint32_t{word(0x2CU)} << 16U | word(0x2EU);
        plane.window = word(0x34U);
        plane.origin = word(0x30U);
        // Nothing but a plane has 32 strips side by side: those of figures end beside the picture.
        const auto left = chip.vram[0x8400U + first];
        plane.x = static_cast<std::uint16_t>(left >> 7U);
        bool side_by_side = true, seen = false;
        for (std::size_t column = 0U; column < plane.columns.size(); ++column) {
            const auto x = chip.vram[0x8400U + first + column];
            auto place = chip.vram[0x8200U + first + column];
            const bool beside = static_cast<std::uint16_t>(x + recomp::kStageLayerLspcClipBias) >= recomp::kStageLayerLspcVisibleLimit;
            side_by_side = side_by_side && x == static_cast<std::uint16_t>(left + column * recomp::kStageLayerLspcColumnStep);
            seen = seen || (place & 0x3FU) != 0U;
            if (beside) place = static_cast<std::uint16_t>(place + word(0x40U + column * 2U));      // the chip gets its place without its height
            plane.columns[column] = {static_cast<std::uint16_t>(place >> 7U), static_cast<std::uint8_t>(place & 0x3FU), beside};
        }
        plane.shown = side_by_side && seen;
    }
    std::copy_n(chip.vram.begin() + 0x7000, picture.text.size(), picture.text.begin());
    picture.pen = chip.address;
    picture.pen_step = chip.modulo;
}

void chip_from_picture(const GamePicture& picture, LspcState& chip) {
    std::fill_n(chip.vram.begin() + 0x8201, kSpritesPerScreen - 1, std::uint16_t{0U});
    // Two planes can have the same places in the chip, one that is hidden and one that is not: what was filled last is there.
    std::array<const GamePicture::Plane*, GamePicture::kPlanes> planes{};
    for (std::size_t i = 0U; i < planes.size(); ++i) planes[i] = &picture.planes[i];
    std::ranges::sort(planes, [](const auto* a, const auto* b) { return a->filled != b->filled ? a->filled < b->filled : a < b; });
    for (const auto* plane : planes) {
        const std::size_t first = plane->filled_at + std::size_t{1U};
        if (first + GamePicture::kSide > kPlacesInChip) continue;
        for (std::size_t at = 0U; at < 1024U; ++at) {
            const auto tile = plane->tiles[at / 32U][at % 32U];
            chip.vram[(first * 32U + at) * 2U] = tile.number;
            chip.vram[(first * 32U + at) * 2U + 1U] = tile.look;
        }
        std::fill_n(chip.vram.begin() + static_cast<std::ptrdiff_t>(0x8000U + first), GamePicture::kSide, std::uint16_t{0x0FFFU});
        for (std::size_t column = 0U; plane->shown && column < plane->columns.size(); ++column) {
            const auto& [y, rows, beside] = plane->columns[column];
            chip.vram[0x8200U + first + column] = static_cast<std::uint16_t>(y << 7U | (beside ? 0U : rows));
            chip.vram[0x8400U + first + column] = static_cast<std::uint16_t>((plane->x << 7U) + column * recomp::kStageLayerLspcColumnStep);
        }
    }
    std::copy(picture.text.begin(), picture.text.end(), chip.vram.begin() + 0x7000);
    chip.address = picture.pen;
    chip.modulo = picture.pen_step;
}

void DirectPicture::read(const GamePicture& picture, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, Options options) {
    picture_ = &picture;
    p1_ = p1;
    p2_ = p2;
    wide_ = options.wide;
    ordered_ = strips_ = 0U;
    // The planes and the two kinds of figures, from back to front.
    constexpr std::size_t kKinds = GamePicture::kPlanes + 2U;
    std::array<std::size_t, kKinds> kinds;
    const auto depth = [&](std::size_t kind) { return kind < GamePicture::kPlanes ? picture.planes[kind].depth : picture.depths[kind - GamePicture::kPlanes].begin; };
    std::size_t count = 0U;
    for (std::size_t kind = 0U; kind < kKinds; ++kind) {
        auto at = count++;
        for (; at != 0U && depth(kinds[at - 1U]) > depth(kind); --at) kinds[at] = kinds[at - 1U];
        kinds[at] = kind;
    }
    for (const auto kind : kinds) {
        if (kind >= GamePicture::kPlanes) {
            add_figures(kind != GamePicture::kPlanes, options);
        } else if (picture.planes[kind].shown) {
            const auto& plane = picture.planes[kind];
            for (std::size_t column = 0U; column < GamePicture::kSide; ++column) {
                if (wide_ && plane.columns[column].beside && is_old_column(p1, plane.map, plane.map_column(column), static_cast<int>((plane.x + column * 16U) & 0x1FFU))) continue;
                const auto part = 1U + kind * GamePicture::kSide + column;
                parts_[part].figure = static_cast<std::uint16_t>(kind);
                order_[ordered_++] = static_cast<std::uint16_t>(part);
            }
        }
    }
}

void DirectPicture::add_figures(bool in_front, Options options) {
    const auto& list = picture_->shown();
    std::array<std::uint16_t, GamePicture::kFigures> order;
    std::size_t count = 0U;
    for (std::size_t i = 0U; i < list.count; ++i) {
        if (list.figures[i].in_front != in_front) continue;
        auto at = count++;
        for (; at != 0U && list.figures[order[at - 1U]].order > list.figures[i].order; --at) order[at] = order[at - 1U];
        order[at] = static_cast<std::uint16_t>(i);
    }
    const int from = options.wide ? -kWideLeft - kSpare - 15 : -8, to = options.wide ? kScreenWidth + kWideRight + kSpare : kScreenWidth - 8;
    const auto first_ordered = ordered_;
    for (const auto figure : std::span(order).first(count)) {
        std::array<recomp::FigureStrip, 256> strips;
        auto cut = std::min(recomp::cut_figure(list.figures[figure], p1_, p2_, from, to, strips), strips.size());
        if (options.original_limits) cut = std::min<std::size_t>(cut, list.figures[figure].listed);
        if (picture_->backwards) std::reverse(strips.begin(), strips.begin() + static_cast<std::ptrdiff_t>(cut));
        for (const auto& strip : std::span(strips).first(cut)) {
            const auto part = kFirstStrip + strips_;
            if (part >= kParts) break;
            parts_[part] = {figure, strip};
            order_[ordered_++] = static_cast<std::uint16_t>(part);
            ++strips_;
        }
    }
    if (!options.original_limits) return;
    // The original gives out its places from the back, and in every other picture from the front: the rest gets none.
    const auto& depths = picture_->depths[in_front ? 1U : 0U];
    const std::size_t room = depths.end > depths.begin ? depths.end - depths.begin : 0U, used = ordered_ - first_ordered;
    if (used <= room) return;
    if (picture_->backwards) std::copy(order_.begin() + static_cast<std::ptrdiff_t>(ordered_ - room), order_.begin() + static_cast<std::ptrdiff_t>(ordered_), order_.begin() + static_cast<std::ptrdiff_t>(first_ordered));
    ordered_ = first_ordered + room;
}

DirectPicture::Shape DirectPicture::shape(std::size_t part) const {
    if (of_plane(part)) {
        const auto& plane = picture_->planes[(part - 1U) / GamePicture::kSide];
        const auto column = (part - 1U) % GamePicture::kSide;
        const int x = static_cast<int>((plane.x + column * 16U) & 0x1FFU), right = kScreenWidth + (wide_ ? kWideRight : 0);
        return {x >= right ? x - 0x200 : x, 0x200 - plane.columns[column].y, plane.columns[column].rows, 15U, 0xFFU, plane.columns[column].beside};
    }
    const auto& strip = parts_[part].strip;
    return {strip.x, 0x200 - strip.y, strip.rows, strip.width, strip.height, strip.beside};
}

// Calls emit(part, x, pixels) for what each part shows on the line, from back to front.
template <typename Emit>
void DirectPicture::visit(hal::TileSource& tiles, TileClock clock, int line, bool beside, Emit&& emit) const {
    for (const auto part : order()) {
        const auto at = shape(part);
        if (at.rows == 0 || (at.beside && !beside) || !covers_line(line, at.y, at.rows)) continue;
        const auto [tile, row] = tile_line(line, {at.y, at.rows, at.shrink_x, at.shrink_y});
        std::uint16_t number = 0U, look = 0U;
        if (of_plane(part)) {
            const auto& cell = picture_->planes[(part - 1U) / GamePicture::kSide].tiles[(part - 1U) % GamePicture::kSide][tile];
            number = cell.number;
            look = cell.look;
        } else {
            const auto& strip = parts_[part].strip;
            if (tile >= strip.tiles) continue;
            const auto from = strip.numbers + (strip.upside_down ? strip.tiles - 1U - tile : tile) * 2U;
            number = static_cast<std::uint16_t>(p2_[from] << 8U | p2_[from + 1U]);
            look = strip.look;
        }
        TilePixels pixels;
        if (read_tile_line(tiles, tile_code(number, look, clock), look, row, at.shrink_x, pixels)) emit(part, at.x, pixels);
    }
}

void DirectPicture::draw_line(hal::TileSource& tiles, TileClock clock, int line, LineIndices& out) const {
    out.fill(kBackdropColor);
    visit(tiles, clock, line, false, [&out](unsigned, int x, const TilePixels& pixels) {
        if (x > -16 && x < kScreenWidth) draw_tile_line(pixels, x, out);
    });
    const auto text_row = static_cast<std::size_t>(line) >> 3U;
    draw_letters(tiles, static_cast<unsigned>(line) & 7U, out, [&](unsigned column) { return picture_->text[column * GamePicture::kTextRows + text_row]; });
}

void DirectPicture::draw_line(hal::TileSource& tiles, const LspcState& clock, int line, LineIndices& out) const { draw_line(tiles, clock_of(clock), line, out); }

std::size_t DirectPicture::read_line(hal::TileSource& tiles, const LspcState& clock, int line, std::span<SpriteSpan> spans, LineIndices& letters) const {
    std::size_t count = 0U;
    visit(tiles, clock_of(clock), line, wide_, [&](unsigned part, int x, const TilePixels& pixels) {
        if (count < spans.size()) set_span(spans[count++], part, x, pixels);
    });
    letters.fill(0U);
    if (line < kFirstVisibleLine || line >= kVblankLine) return count;
    const auto text_row = static_cast<std::size_t>(line) >> 3U;
    draw_letters(tiles, static_cast<unsigned>(line) & 7U, letters, [&](unsigned column) { return picture_->text[column * GamePicture::kTextRows + text_row]; });
    return count;
}

}  // namespace mslug2::video
