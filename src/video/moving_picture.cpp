#include "mslug2/video/moving_picture.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace mslug2::video {

namespace {

using recomp::GamePicture;

constexpr std::uint32_t kOpaque = 0xFF000000U;
constexpr int kMaxScale = 8;
constexpr int kBandPixels = 0x8000;     // 128 KiB

// Cells of the game's fix layer: solid black, which covers the outer columns and is a finished wipe, and the steps of a wipe.
constexpr std::uint16_t kBlackCell = 0x0000U, kFirstWipeCell = 0x04E0U, kLastWipeCell = 0x04E8U;
constexpr bool is_wipe(std::uint16_t cell) { return cell == kBlackCell || (cell >= kFirstWipeCell && cell <= kLastWipeCell); }

// Between two scenes all sprites stand here, at 480, switched off, while the next one's tiles arrive in them (P1 0x0027F4). The hot air
// does not know that the scene is over and switches some of them on again (P1 0x053A9E), where the original's picture never ends.
constexpr std::uint16_t kPutAway = 0xF000U;

}  // namespace

void MovingPicture::clear() {
    spans_.clear();
    has_fix_.fill(false);
    strips_ = 0U;
    column_count_ = 0U;
    sequence_count_ = 0U;
    only_wide_.fill(false);
    of_plane_.fill(false);
    put_away_.fill(false);
    scenery_.fill({});
    anything_.fill({});
    ends_.fill({});
}

std::uint32_t MovingPicture::color(std::uint16_t index, std::uint16_t word, bool shadow) {
    auto& known = colors_[index];
    const std::uint32_t source = 0x10000U | word | (shadow ? 0x20000U : 0U);
    if (known.source != source) known = {source, palette_word_to_rgb(word, shadow) | kOpaque};
    return known.rgb;
}

void MovingPicture::add_line(const ReferenceRenderer& renderer, const LspcState& state, std::span<const std::uint16_t> palette,
                             hal::TileSource& tiles, int line) {
    LineSpans found;
    LineIndices fix;
    if (column_count_ != 0U) add_spans(std::span(found).first(ReferenceRenderer::read_columns(state, tiles, line, std::span(columns_).first(column_count_), found)), 0U, palette, state.shadow, line);
    std::size_t count = 0U;
    for (const auto& span : std::span(found).first(renderer.read_line(state, tiles, line, found, fix, wide_))) {
        // The chip shows sprite 0 once more at the end, wherever it is. That was never meant to be seen.
        const bool again = wide_ && span.sprite == kSpritesPerScreen && (span.x <= -16 || span.x >= kScreenWidth);
        if (!again && !put_away_[span.sprite]) found[count++] = span;
    }
    add_spans(std::span(found).first(count), 0U, palette, state.shadow, line);
    const auto row = static_cast<std::size_t>(line) >> 3U;
    add_front(fix, palette, state.shadow, line, [&](std::size_t column) { return state.vram[0x7000U + column * 32U + row]; });
}

template <typename Cell>
void MovingPicture::add_front(const LineIndices& letters, std::span<const std::uint16_t> palette, bool shadow, int line, Cell&& cell) {
    if (line < kFirstVisibleLine || line >= kVblankLine) return;
    const auto row = static_cast<std::size_t>(line - kFirstVisibleLine);
    backdrop_[row] = palette_word_to_rgb(palette[kBackdropColor], shadow) | kOpaque;
    for (std::size_t x = 0U; x < letters.size(); ++x) {
        fix_[row][x] = letters[x] != 0U ? color(letters[x], palette[letters[x]], shadow) : 0U;
        has_fix_[row] = has_fix_[row] || letters[x] != 0U;
    }
    for (const std::size_t right : {0U, 1U}) {
        const auto from_edge = [&](std::size_t columns) { return cell(right != 0U ? GamePicture::kTextColumns - 1U - columns : columns); };
        auto& side = sides_[row][right];
        const auto outer = std::span(fix_[row]).subspan(right != 0U ? 39U * 8U : 0U, 8U);
        side = {from_edge(0U) == kBlackCell || std::all_of(outer.begin(), outer.end(), [](std::uint32_t pixel) { return pixel == kOpaque; }), {}};
        if (side.covered && is_wipe(from_edge(1U))) std::copy_n(fix_[row].begin() + (right != 0U ? 38 * 8 : 8), 8, side.pixels.begin());
    }
}

void MovingPicture::read_direct(const DirectPicture& picture) {
    places_.fill({});
    for (const auto number : picture.order()) {
        const auto shape = picture.shape(number);
        const int y = shape.y & 0x1FF;
        places_[number] = {static_cast<std::int16_t>(shape.x), static_cast<std::int16_t>(y >= 0x100 ? y - 0x200 : y),
            static_cast<std::uint16_t>(shape.beside && !wide_ ? 0 : shape.rows), static_cast<std::uint16_t>(shape.shrink_x << 8U | shape.shrink_y), 0U, 0U, number};
        of_plane_[number] = DirectPicture::of_plane(number);
        only_wide_[number] = shape.beside && wide_;
        sequence_[sequence_count_++] = number;
    }
}

void MovingPicture::add_direct_line(const DirectPicture& picture, const LspcState& clock, std::span<const std::uint16_t> palette, hal::TileSource& tiles, int line) {
    DirectPicture::Spans found;
    LineIndices letters;
    add_spans(std::span(found).first(picture.read_line(tiles, clock, line, found, letters)), 0U, palette, clock.shadow, line);
    const auto& text = picture.picture().text;
    const auto row = static_cast<std::size_t>(line) >> 3U;
    add_front(letters, palette, clock.shadow, line, [&](std::size_t column) { return text[column * GamePicture::kTextRows + row]; });
}

void MovingPicture::add_spans(std::span<const SpriteSpan> found, std::size_t first_place, std::span<const std::uint16_t> palette, bool shadow, int line) {
    for (const auto& from : found) {
        if (first_place != 0U && from.sprite > strips_) continue;
        auto& span = spans_.emplace_back();
        span.sprite = static_cast<std::uint16_t>(first_place + from.sprite);
        span.x = first_place != 0U ? static_cast<std::int16_t>(places_[span.sprite].x + from.x) : from.x;
        span.line = static_cast<std::int16_t>(line - kFirstVisibleLine);
        span.opaque = from.opaque;
        if (wide_ && span.line >= 0 && span.line < kScreenHeight) {
            const auto row = static_cast<std::size_t>(span.line);
            see(anything_[row], span.x, from.opaque);
            if (first_place == 0U && of_plane_[from.sprite]) see(scenery_[row], span.x, from.opaque);
        }
        for (unsigned left = from.opaque; left != 0U; left &= left - 1U) {
            const auto pixel = static_cast<std::size_t>(std::countr_zero(left));
            span.pixels[pixel] = color(from.colors[pixel], palette[from.colors[pixel]], shadow);
        }
    }
}

void MovingPicture::see(SceneryLine& seen, int x, unsigned opaque) {
    int at = x + kWideLeft;
    if (at < 0) {
        if (at <= -16) return;
        opaque >>= -at;
        at = 0;
    }
    const auto word = static_cast<std::size_t>(at) / 64U;
    const int bit = at % 64;
    if (word >= seen.size()) return;
    seen[word] |= std::uint64_t{opaque} << bit;
    if (bit > 48 && word + 1U < seen.size()) seen[word + 1U] |= std::uint64_t{opaque} >> (64 - bit);
}

// The scenery ends where a column of a scroll plane ends and the planes cover many lines less than anywhere in the original's
// picture. Some stages have such holes on purpose, but then they have them inside of the picture as well, or a large sprite stands
// in front: at an end the backdrop can be seen. Only when it comes into view, though; later somebody may stand there.
// If the planes leave a part of the picture open from top to bottom, they are not its background. Sprites may be: the title has
// its letters on a plane, before a background of sprites.
void MovingPicture::find_ends(const MovingPicture* before) {
    constexpr int kLines = 56, kVisibleLines = 24;
    using Lines = std::array<std::uint16_t, static_cast<std::size_t>(kSeen)>;
    const auto count = [](const auto& rows, Lines& lines) {     // returns the least in the original's picture
        lines.fill(0U);
        for (const auto& row : rows)
            for (std::size_t i = 0U; i < lines.size(); ++i) lines[i] = static_cast<std::uint16_t>(lines[i] + (row[i / 64U] >> (i % 64U) & 1U));
        return static_cast<int>(*std::min_element(lines.begin() + kWideLeft + 8, lines.end() - kWideRight - 8));
    };
    Lines covered, with_sprites;
    int least = count(scenery_, covered);
    const int least_with_sprites = count(anything_, with_sprites);
    const bool planes = least >= kLines;
    if (!planes) {
        covered = with_sprites;
        least = least_with_sprites;
    }
    for (const std::size_t right : {0U, 1U}) {
        for (int away = -8; away < (right != 0U ? kWideRight : kWideLeft) && ends_[right].place < 0; ++away) {      // from the original's edge
            const int at = right != 0U ? kWideLeft + kScreenWidth + away : kWideLeft - 1 - away;
            if (covered[static_cast<std::size_t>(at)] + kLines > least) continue;
            const int x = right != 0U ? kScreenWidth + away : -away;
            const bool visible = with_sprites[static_cast<std::size_t>(at)] + kVisibleLines <= least_with_sprites;
            const auto was_there = [&](std::size_t place) { return before != nullptr && before->ends_[right].place == static_cast<int>(place) && std::abs(before->ends_[right].x - x) <= 32; };
            for (const std::size_t place : std::span(sequence_).first(sequence_count_))
                if ((of_plane_[place] || (!planes && !only_wide_[place])) && places_[place].rows != 0U && places_[place].x + (right != 0U ? 16 : 0) == x && (visible || was_there(place))) {
                    ends_[right] = {static_cast<std::int16_t>(x), static_cast<std::int16_t>(place)};
                    break;
                }
        }
    }
}

void MovingPicture::set_strips(const LspcState& state, std::span<const std::uint16_t> behind, std::span<const std::int16_t> left_edges) {
    strips_ = std::min({behind.size(), left_edges.size(), static_cast<std::size_t>(kStrips)});
    sequence_count_ = 0U;
    std::size_t next = 0U;
    const auto add_strips_behind = [&](std::size_t place) {
        for (; next < strips_ && behind[next] <= place; ++next) {
            const auto strip = static_cast<std::size_t>(kPlaces) + next;
            only_wide_[strip] = true;
            sequence_[sequence_count_++] = static_cast<std::uint16_t>(strip);
        }
    };
    for (std::size_t place = 0U; place < static_cast<std::size_t>(kPlaces); ++place) {
        add_strips_behind(place);
        sequence_[sequence_count_++] = static_cast<std::uint16_t>(place);
    }
    add_strips_behind(static_cast<std::size_t>(kPlaces));
    for (std::size_t i = 0U; i < strips_; ++i) {
        const auto sprite = i + 1U;
        const auto scb3 = state.vram[0x8200U + sprite];
        const int y = (0x200 - (scb3 >> 7U)) & 0x1FF;
        places_[static_cast<std::size_t>(kPlaces) + i] = {left_edges[i], static_cast<std::int16_t>(y >= 0x100 ? y - 0x200 : y), static_cast<std::uint16_t>(scb3 & 0x3FU),
            static_cast<std::uint16_t>(state.vram[0x8000U + sprite] & 0x0FFFU), state.vram[sprite * 64U], state.vram[sprite * 64U + 1U], static_cast<std::uint16_t>(static_cast<std::size_t>(kPlaces) + i)};
    }
}

void MovingPicture::add_strips(const ReferenceRenderer& renderer, const LspcState& state, std::span<const std::uint16_t> palette, hal::TileSource& tiles, int line) {
    LineSpans found;
    LineIndices fix;
    add_spans(std::span(found).first(renderer.read_line(state, tiles, line, found, fix, true)), static_cast<std::size_t>(kPlaces) - 1U, palette, state.shadow, line);
}

void MovingPicture::sort(const MovingPicture* before) {
    begins_.fill(0U);
    for (const auto& span : spans_) ++begins_[span.sprite + 1U];
    for (std::size_t i = 1U; i < begins_.size(); ++i) begins_[i] += begins_[i - 1U];
    order_.resize(spans_.size());
    auto next = begins_;
    for (std::uint32_t i = 0U; i < spans_.size(); ++i) order_[next[spans_[i].sprite]++] = i;
    if (wide_) find_ends(before);
}

void MovingPicture::read_places(const LspcState& state, std::span<const ReferenceRenderer::Column> planes) {
    // Where the chip's 512 pixels go round.
    const int right = kScreenWidth + (wide_ ? kWideRight : 0);
    std::fill(places_.begin() + kPlaces, places_.end(), Place{});
    Place place;
    for (std::size_t sprite = 0U; sprite < static_cast<std::size_t>(kSpritesPerScreen); ++sprite) {
        const auto scb2 = state.vram[0x8000U + sprite], scb3 = state.vram[0x8200U + sprite];
        if ((scb3 & 0x40U) != 0U) {
            const int x = (place.x + (place.shrink >> 8U & 0x0F) + 1) & 0x1FF;
            place.x = static_cast<std::int16_t>(x >= right ? x - 0x200 : x);
            place.shrink = static_cast<std::uint16_t>((scb2 & 0x0F00U) | (place.shrink & 0xFFU));
        } else {
            const int x = state.vram[0x8400U + sprite] >> 7U, y = (0x200 - (scb3 >> 7U)) & 0x1FF;
            place.x = static_cast<std::int16_t>(x >= right ? x - 0x200 : x);
            place.y = static_cast<std::int16_t>(y >= 0x100 ? y - 0x200 : y);
            place.rows = scb3 & 0x3FU;
            place.shrink = scb2 & 0x0FFFU;
            place.chain = static_cast<std::uint16_t>(sprite);
        }
        place.tile = state.vram[sprite * 64U];
        place.attribute = state.vram[sprite * 64U + 1U];
        places_[sprite] = place;
    }
    places_[static_cast<std::size_t>(kSpritesPerScreen)] = places_[0];
    for (sequence_count_ = 0U; sequence_count_ < static_cast<std::size_t>(kPlaces); ++sequence_count_) sequence_[sequence_count_] = static_cast<std::uint16_t>(sequence_count_);
    for (const auto& column : planes) {
        if (column.sprite >= kSpritesPerScreen) continue;
        of_plane_[column.sprite] = true;
        if (column.position_and_height == 0U || column_count_ == columns_.size()) continue;
        columns_[column_count_++] = column;
        only_wide_[column.sprite] = true;
        const int y = (0x200 - (column.position_and_height >> 7U)) & 0x1FF;
        places_[column.sprite].y = static_cast<std::int16_t>(y >= 0x100 ? y - 0x200 : y);
        places_[column.sprite].rows = column.position_and_height & 0x3FU;
    }
    for (std::size_t sprite = 0U; sprite < static_cast<std::size_t>(kSpritesPerScreen); ++sprite) {
        put_away_[sprite] = state.vram[0x8400U + sprite] == kPutAway && (state.vram[0x8200U + sprite] & 0x40U) == 0U && !of_plane_[sprite];
        if (put_away_[sprite]) places_[sprite].rows = 0U;
    }
}

int MovingPicture::end_at(std::size_t right, const Moves& moves, int scale) const {
    const auto& end = ends_[right];
    return end.x * scale + static_cast<int>(std::floor(moves[static_cast<std::size_t>(end.place)].x * static_cast<float>(scale) + 0.5F));
}

MovingPicture::View MovingPicture::best_view(const Moves& moves, int width, int scale) const {
    scale = std::clamp(scale, 1, kMaxScale);
    // The original's picture stays whole, but for what its black columns cover.
    int from = -kWideLeft * scale, to = (kScreenWidth + kWideRight) * scale;
    if (ends_[0].place >= 0) from = std::clamp(end_at(0U, moves, scale), from, 8 * scale);
    if (ends_[1].place >= 0) to = std::clamp(end_at(1U, moves, scale), (kScreenWidth - 8) * scale, to);
    if (ends_[0].place >= 0 && ends_[1].place >= 0 && to - from <= kScreenWidth * scale && width > to - from)
        return {(kScreenWidth * scale - width) / 2, width, true, true};
    width = std::min(width, to - from);
    return {std::clamp((kScreenWidth * scale - width) / 2, from, to - width), width, true};
}

void MovingPicture::draw(const Moves& moves, std::span<const Extra> extra, View view, int scale, int first, int last, std::span<std::uint32_t> out) const {
    scale = std::clamp(scale, 1, kMaxScale);
    view.wide = view.wide && wide_;
    const bool continued = continues(view);
    const auto width = static_cast<std::size_t>(view.width);
    // A few lines at a time, all sprites in each: what is painted over again and again then stays in the processor's cache.
    const int band = std::max(kBandPixels / std::max(view.width, 1), 1);
    std::array<Piece, 1024> pieces;
    std::size_t count = 0U;
    bool begun = false;
    const auto paint = [&](bool ends) {
        for (int from = first; from < last; from += band) {
            const int to = std::min(from + band, last);
            const auto lines = out.subspan(static_cast<std::size_t>(from - first) * width, static_cast<std::size_t>(to - from) * width);
            for (int y = from; y < to && !begun; ++y)
                std::fill_n(lines.data() + static_cast<std::size_t>(y - from) * width, width, backdrop_[static_cast<std::size_t>(y / scale)]);
            for (auto& piece : std::span(pieces).first(count)) piece.picture->draw_piece(piece, view.width, scale, from, to, lines);
            if (ends) draw_front(moves, view, continued, scale, from, to, lines);
        }
        begun = true;
        count = 0U;
    };
    const auto add = [&](const MovingPicture& picture, std::size_t sprite, Move move) {
        const auto begin = picture.begins_[sprite], end = picture.begins_[sprite + 1U];
        if (begin == end) return;
        // Rounded the same way to both sides of 0.
        const int x = static_cast<int>(std::floor(move.x * static_cast<float>(scale) + 0.5F)) - view.left;
        const int y = static_cast<int>(std::floor(move.y * static_cast<float>(scale) + 0.5F));
        if (picture.spans_[picture.order_[begin]].line * scale + y >= last || (picture.spans_[picture.order_[end - 1U]].line + 1) * scale + y <= first) return;
        if (count == pieces.size()) paint(false);
        pieces[count++] = {&picture, begin, end, x, y};
    };
    visit_pieces(moves, extra, view, continued, add);
    paint(true);
}

template <typename Add>
void MovingPicture::visit_pieces(const Moves& moves, std::span<const Extra> extra, View view, bool continued, Add&& add) const {
    const auto add_place = [&](std::size_t place) {
        for (const auto& other : extra)
            if (other.behind == place && other.other != nullptr) add(*other.other, other.sprite, other.move);
        add(*this, place, moves[place]);
        if (!continued) return;
        // Behind everything that is in front of them, so that a figure can still walk before them.
        for (const std::size_t right : {0U, 1U}) {
            if (places_[place].x + (right != 0U ? 16 : 0) != ends_[right].x || !(of_plane_[place] || ends_[right].place == static_cast<int>(place))) continue;
            for (int away = 16; away < (right != 0U ? kWideRight : kWideLeft) + 16; away += 16)
                add(*this, place, {moves[place].x + static_cast<float>(right != 0U ? away : -away), moves[place].y});
        }
    };
    for (const std::size_t place : std::span(sequence_).first(sequence_count_))
        if (view.wide || !only_wide_[place]) add_place(place);
}

void MovingPicture::read_scene(const Moves& moves, std::span<const Extra> extra, View view, int scale, Scene& out) const {
    scale = std::clamp(scale, 1, kMaxScale);
    view.wide = view.wide && wide_;
    const bool continued = continues(view);
    out.width = view.width;
    out.scale = scale;
    out.strips.clear();
    const auto fill = [&](int from, int to, int line, int lines, std::uint32_t color) {
        auto& strip = out.strips.emplace_back();
        strip = {static_cast<std::int16_t>(from), static_cast<std::int16_t>(line * scale), Scene::plain, static_cast<std::uint8_t>(lines), static_cast<std::uint16_t>(to - from), {}};
        strip.pixels[0] = color;
    };
    for (int line = 0, next = 0; line < kScreenHeight; line = next) {
        do ++next; while (next < kScreenHeight && backdrop_[static_cast<std::size_t>(next)] == backdrop_[static_cast<std::size_t>(line)]);
        fill(0, view.width, line, next - line, backdrop_[static_cast<std::size_t>(line)]);
    }
    visit_pieces(moves, extra, view, continued, [&](const MovingPicture& picture, std::size_t sprite, Move move) {
        const auto begin = picture.begins_[sprite], end = picture.begins_[sprite + 1U];
        const int x = static_cast<int>(std::floor(move.x * static_cast<float>(scale) + 0.5F)) - view.left;
        const int y = static_cast<int>(std::floor(move.y * static_cast<float>(scale) + 0.5F));
        const std::uint8_t kind = picture.actors_[sprite] ? Scene::actor : Scene::scenery;
        for (auto at = begin; at < end; ++at) {
            const auto& span = picture.spans_[picture.order_[at]];
            const int left = span.x * scale + x, top = span.line * scale + y;
            if (left >= view.width || left + 16 * scale <= 0 || top >= kScreenHeight * scale || top + scale <= 0) continue;
            out.strips.push_back({static_cast<std::int16_t>(left), static_cast<std::int16_t>(top), kind, 1U, 0U, span.pixels});
        }
    });
    for (const std::size_t right : {0U, 1U}) {
        if (!view.wide || continued || ends_[right].place < 0) continue;
        if (const auto black = black_beyond(right, moves, view, scale); black.from < black.to) fill(black.from, black.to, 0, kScreenHeight, kOpaque);
    }
    const auto columns = text_columns(view, scale);
    out.front_left = columns.text + columns.first * scale;
    out.front_first = -columns.first;
    out.front_columns = columns.last - columns.first;
    out.front.assign(static_cast<std::size_t>(out.front_columns * kScreenHeight), 0U);
    for (std::size_t row = 0U; row < has_fix_.size(); ++row) {
        if (!has_fix_[row]) continue;
        auto* const line = out.front.data() + row * static_cast<std::size_t>(out.front_columns);
        for (int x = columns.first; x < columns.last; ++x) line[x - columns.first] = text_at(row, x, view.wide);
    }
}

MovingPicture::Black MovingPicture::black_beyond(std::size_t right, const Moves& moves, View view, int scale) const {
    const int at = end_at(right, moves, scale);
    return {right != 0U ? std::clamp(std::max(at, (kScreenWidth - 8) * scale) - view.left, 0, view.width) : 0,
            right != 0U ? view.width : std::clamp(std::min(at, 8 * scale) - view.left, 0, view.width)};
}

std::uint32_t MovingPicture::text_at(std::size_t row, int x, bool wide) const {
    const auto& side = sides_[row][x < kScreenWidth / 2 ? 0U : 1U];
    const bool outer = wide && (x < 8 || x >= kScreenWidth - 8);
    return outer && side.covered ? side.pixels[static_cast<std::size_t>(x & 7)] : x >= 0 && x < kScreenWidth ? fix_[row][static_cast<std::size_t>(x)] : 0U;
}

MovingPicture::TextColumns MovingPicture::text_columns(View view, int scale) {
    const int text = view.wide ? (view.width - kScreenWidth * scale) / 2 : -view.left;
    return {text, -((text + scale - 1) / scale) - 1, (view.width - text) / scale + 1};
}

// What is in front of all sprites: the black beyond the scenery's end, and the text.
void MovingPicture::draw_front(const Moves& moves, View view, bool continued, int scale, int first, int last, std::span<std::uint32_t> out) const {
    const auto line = [&](int y) { return out.data() + static_cast<std::size_t>(y - first) * static_cast<std::size_t>(view.width); };
    for (const std::size_t right : {0U, 1U}) {
        if (!view.wide || continued || ends_[right].place < 0) continue;
        const auto [from, to] = black_beyond(right, moves, view, scale);
        for (int y = first; y < last && from < to; ++y) std::fill_n(line(y) + from, to - from, kOpaque);
    }
    const auto [text, left, right] = text_columns(view, scale);
    for (int y = first, next = first; y < last; y = next) {
        const auto row = static_cast<std::size_t>(y / scale);
        next = std::min((y / scale + 1) * scale, last);
        if (!has_fix_[row]) continue;
        const auto color_at = [&](int x) { return text_at(row, x, view.wide); };
        for (int x = left; x < right;) {        // run by run
            const auto color = color_at(x);
            const int begin = x;
            do ++x; while (x < right && color_at(x) == color);
            const int x0 = std::max(text + begin * scale, 0), x1 = std::min(text + x * scale, view.width);
            for (int at = y; at < next && color != 0U && x0 < x1; ++at) std::fill_n(line(at) + x0, x1 - x0, color);
        }
    }
}

// The piece's part of the lines [first, last), which follow those of the call before.
void MovingPicture::draw_piece(Piece& piece, int width, int scale, int first, int last, std::span<std::uint32_t> out) const {
    std::array<std::uint32_t, 16U * kMaxScale> wide;
    for (auto at = piece.next; at < piece.end; ++at) {
        const auto& span = spans_[order_[at]];
        const int top = span.line * scale + piece.y, from = std::max(top, first), to = std::min(top + scale, last);
        if (top >= last) return;            // they come from top to bottom
        if (top + scale <= last) piece.next = at + 1U;
        const int left = span.x * scale + piece.x;
        if (from >= to || left >= width || left + 16 * scale <= 0) continue;
        for (std::size_t pixel = 0U; pixel < 16U; ++pixel) std::fill_n(wide.begin() + static_cast<std::ptrdiff_t>(pixel) * scale, scale, span.pixels[pixel]);
        for (unsigned opaque = span.opaque; opaque != 0U;) {        // run by run
            const int begin = std::countr_zero(opaque), length = std::countr_one(opaque >> begin);
            opaque &= ~(((1U << length) - 1U) << begin);
            const int x0 = std::max(left + begin * scale, 0), x1 = std::min(left + (begin + length) * scale, width);
            if (x0 >= x1) continue;
            for (int y = from; y < to; ++y)
                std::memcpy(out.data() + static_cast<std::ptrdiff_t>(y - first) * width + x0, wide.data() + (x0 - left), static_cast<std::size_t>(x1 - x0) * sizeof(std::uint32_t));
        }
    }
}

}  // namespace mslug2::video
