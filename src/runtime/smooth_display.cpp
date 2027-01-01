#include "mslug2/runtime/smooth_display.h"

#include "mslug2/runtime/host_text.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <utility>

namespace mslug2::runtime {

namespace {

constexpr int kFarthest = 64;       // pixels of a step; whatever goes farther has jumped

// Coordinates of the chip go round after 512 pixels.
int round_trip(int distance) { return ((distance + 0x100) & 0x1FF) - 0x100; }

bool is_step(int x, int y) { return std::abs(x) <= kFarthest && std::abs(y) <= kFarthest; }

// One sprite of the game's list, as the places show it: a metasprite of one or more strips.
struct Piece {
    std::uint32_t actor = 0U, record = 0U;
    std::int16_t x = 0, y = 0, first_place = -1;
    std::int16_t partner = -1;      // in the other picture
};
using Pieces = std::array<Piece, 512>;      // by their number in the list

template <typename Recorded>
void collect(const Recorded& recorded, Pieces& pieces) {
    pieces.fill({});
    for (std::size_t place = 0U; place < recorded.used(); ++place) {
        const auto& sprite = recorded.sprite(place);
        if (sprite.actor == 0U || sprite.number >= pieces.size()) continue;
        auto& piece = pieces[sprite.number];
        if (piece.first_place >= 0) continue;
        piece = {sprite.actor, sprite.record, sprite.x, sprite.y, static_cast<std::int16_t>(place), -1};
    }
}

}  // namespace

SmoothDisplay::SmoothDisplay(GameSession& session, hal::Storage& storage, const ModRules* rules, Options options)
    : options_(options), session_(session), ahead_(storage), ahead_rules_(rules != nullptr ? std::make_unique<ModRules>(*rules) : nullptr),
      snapshot_(std::make_unique<SessionSnapshot>()), unused_(std::make_unique<hal::FrameBuffer>()), log_(std::make_unique<recomp::SpriteLog>()) {
    if (options_.wide) {
        log_->beside_left = video::kWideLeft;
        log_->beside_right = video::kWideRight;
    }
    for (auto& recorded : recorded_) {
        recorded.picture.set_wide(options_.wide);
        recorded.p1 = storage.p1_rom();
        recorded.p2 = storage.p2_rom();
    }
    session_.ram_for_log().sprites = log_.get();
    session_.observe_actors(&actors_);
    ahead_.set_rules(ahead_rules_.get());
    ahead_.observe_actors(&actors_);
    extra_.reserve(kPlaces);
}

SmoothDisplay::~SmoothDisplay() {
    session_.ram_for_log().sprites = nullptr;
    session_.observe_actors(nullptr);
    session_.observe_picture(nullptr);
}

// The strips that the game left out, written into a video chip as it writes the others (P1 0x07ED04..0x07F0FF).
void SmoothDisplay::Recorded::place_strips(const video::LspcState& chip) {
    if (!strips_) {
        strips_ = std::make_unique<video::LspcState>();
    }
    auto& vram = strips_->vram;
    std::fill(vram.begin() + 0x8200, vram.begin() + 0x8400, std::uint16_t{0U});
    std::array<std::uint16_t, recomp::SpriteLog::kStrips> behind;
    std::array<std::int16_t, recomp::SpriteLog::kStrips> left_edges;
    std::size_t count = source->shown.count;
    // A scene that ends takes the list's sprites out of the chip without a new list. Then these have gone as well.
    bool any = false, listed = false;
    for (std::size_t place = 0U; place < source->places.size() && !any; ++place) {
        if (source->places[place].record == 0U) continue;
        listed = true;
        any = (chip.vram[0x8200U + place] & 0x3FU) != 0U;
    }
    if (listed && !any) count = 0U;
    for (std::size_t i = 0U; i < count; ++i) {
        const auto& strip = source->shown.strips[i];
        const auto sprite = i + 1U;
        vram[0x8000U + sprite] = strip.control;
        vram[0x8200U + sprite] = strip.height;
        const std::size_t from = strip.tiles & 0xFFFFFU, last = (static_cast<std::uint16_t>(strip.position - 2U) & 0x3EU) / 2U;
        for (std::size_t row = 0U; row < 32U; ++row) {
            const auto at = from + ((strip.control & 0x2000U) != 0U ? last - row : row) * 2U;
            const bool has = row <= last && at + 1U < p2.size();
            vram[sprite * 64U + row * 2U] = has ? static_cast<std::uint16_t>(p2[at] << 8U | p2[at + 1U]) : std::uint16_t{0U};
            vram[sprite * 64U + row * 2U + 1U] = has ? strip.attribute : std::uint16_t{0U};
        }
        behind[i] = strip.behind;
        left_edges[i] = strip.x;
    }
    picture.set_strips(*strips_, std::span(behind).first(count), std::span(left_edges).first(count));
}

bool shows_old_column(std::span<const std::uint8_t> p1, const recomp::SpriteLog::PlaneColumn& column, std::uint16_t position) {
    return video::is_old_column(p1, column.map, column.column, position >> 7U);
}

void SmoothDisplay::Recorded::line(int line, const DisplayState& display, hal::TileSource& tiles, const recomp::GamePicture& game) {
    const auto& palette = display.palettes.active_bank == 0U ? display.palettes.bank0 : display.palettes.bank1;
    const auto add = [&](int from, int to) {
        for (int at = from; at < to; ++at) picture.add_direct_line(described_, display.lspc, palette, tiles, at);
    };
    if (line == video::kFirstVisibleLine) {
        direct = true;
        described_.read(game, p1, p2, {source != nullptr, false});
        parts_.fill({});
        for (const auto part : described_.order()) {
            if (video::DirectPicture::of_plane(part)) continue;
            const auto number = described_.part(part).figure;
            const auto& figure = game.shown().figures[number];
            parts_[part] = {figure.actor, figure.drawing, figure.x, figure.y, number};
        }
        picture.read_direct(described_);
        add(line - video::MovingPicture::kMargin, line);
    }
    add(line, line + 1);
    if (line + 1 == video::kVblankLine) {
        add(line + 1, line + 1 + video::MovingPicture::kMargin);
        picture.sort(before);
    }
}

void SmoothDisplay::Recorded::line(int line, const DisplayState& display, hal::TileSource& tiles, video::ReferenceRenderer& renderer) {
    const auto& palette = display.palettes.active_bank == 0U ? display.palettes.bank0 : display.palettes.bank1;
    const auto beside = [&](int at) {
        if (source == nullptr) return;
        strips_->mode = display.lspc.mode;
        strips_->animation_counter = display.lspc.animation_counter;
        strips_->shadow = display.lspc.shadow;
        beside_.select_sprites(*strips_, at);
        picture.add_strips(beside_, *strips_, palette, tiles, at);
    };
    const auto margin = [&](int from, int to) {
        for (int other = from; other < to; ++other) {
            margin_.select_sprites(display.lspc, other);
            picture.add_line(margin_, display.lspc, palette, tiles, other);
            beside(other);
        }
    };
    if (line == video::kFirstVisibleLine) {
        direct = false;
        std::array<video::ReferenceRenderer::Column, kChipPlaces> columns;
        std::size_t count = 0U;
        for (std::size_t place = 0U; source != nullptr && place < kChipPlaces; ++place) {
            const auto& column = source->planes[place];
            if (!column.used || source->places[place].record != 0U) continue;
            // The hot air writes heights of its own. Then it is the chip that knows.
            const bool as_written = display.lspc.vram[0x8200U + place] == column.written;
            columns[count++] = {static_cast<std::uint16_t>(place), !as_written || shows_old_column(p1, column, display.lspc.vram[0x8400U + place]) ? std::uint16_t{0U} : column.full};
        }
        picture.read_places(display.lspc, std::span(columns).first(count));     // as the picture begins; raster interrupts only shake a few lines
        if (source != nullptr) place_strips(display.lspc);
        margin(line - video::MovingPicture::kMargin, line);
    }
    picture.add_line(renderer, display.lspc, palette, tiles, line);
    beside(line);
    if (line + 1 == video::kVblankLine) {
        margin(line + 1, line + 1 + video::MovingPicture::kMargin);
        picture.sort(before);
    }
}

float SmoothDisplay::half_step(std::uint16_t age) { return std::min(1.0F, static_cast<float>(age + 1U) / 2.0F); }

void SmoothDisplay::run_period(const hal::PadState& input, hal::FrameBuffer& frame) {
    if (session_.stopped()) {
        session_.run_period(input, frame);
        exact_picture(frame);
        available_ = false;
        return;
    }
    std::swap(last_, now_);
    auto& now = recorded_[now_];
    now.source = options_.wide ? log_.get() : nullptr;
    now.before = fresh_ ? nullptr : &recorded_[last_].picture;
    session_.ram_for_log().sprites = log_.get();
    session_.observe_picture(&now, true);
    session_.run_period(input, frame);
    session_.observe_picture(nullptr);
    menus_[0].take(session_);
    menus_[1].open = false;
    available_ = !session_.stopped();
    if (!available_) {
        exact_picture(frame);
        fresh_ = true;
        return;
    }
    mark_actors(now, *log_);
    if (!options_.glide) {
        fresh_ = false;
        return;
    }
    now.log = *log_;
    if (recorded_[last_].direct != now.direct) fresh_ = true;       // places mean something else

    // How everything came to where it is now.
    old_motions_ = motions_;
    gone_.clear();
    coming_.clear();
    if (fresh_) steps_.fill({});
    else compare(recorded_[last_], now, steps_, onward_, gone_, unused_strips_);
    for (std::size_t place = 0U; place < kPlaces; ++place) {
        const auto& step = steps_[place];
        auto& motion = motions_[place];
        motion = {};
        if (step.from < 0) continue;
        const auto& old = old_motions_[static_cast<std::size_t>(step.from)];
        if (step.move.x != 0.0F || step.move.y != 0.0F) {
            motion = {step.move, {}, half_step(old.age), 0U, step.recycled, false};
        } else {
            motion = {old.last, {}, old.half, static_cast<std::uint16_t>(std::min<unsigned>(old.age + 1U, kLongAgo)), false, false};
        }
    }
    fresh_ = false;

    // Where it goes from here.
    auto& next = recorded_[next_];
    next.source = options_.wide ? &next.log : nullptr;
    next.before = &now.picture;
    ahead_.ram_for_log().sprites = &next.log;
    session_.save(*snapshot_, false);
    if (session_.second_pair() != nullptr && !ahead_pair_) ahead_pair_ = std::make_unique<SecondPair>();
    ahead_.set_second_pair(session_.second_pair() != nullptr ? ahead_pair_.get() : nullptr);
    ahead_.restore(*snapshot_, false);
    ahead_.observe_picture(&next, true);
    ahead_.run_period(input, *unused_);
    if (ahead_.stopped()) return;
    mark_actors(next, next.log);
    menus_[1].take(ahead_);
    if (next.direct != now.direct) return;
    compare(now, next, steps_, onward_, unused_strips_, coming_);
    for (std::size_t place = 0U; place < kPlaces; ++place) {
        const auto& step = onward_[place];
        if (step.from < 0) continue;
        const bool moves = step.move.x != 0.0F || step.move.y != 0.0F;
        auto& motion = motions_[place];
        motion.next = step.move;
        motion.goes_round = step.recycled && moves;
        if (step.recycled) motion.age = motions_[static_cast<std::size_t>(step.from)].age;      // it may not have been there yet
        statistics_.moved += moves ? 1U : 0U;
        statistics_.still += moves ? 0U : 1U;
    }
    for (std::size_t place = 0U; place < kPlaces; ++place)
        if (steps_[place].from < 0 && next.picture.places()[place].rows != 0U) ++(place < next.used() && next.sprite(place).actor != 0U ? statistics_.appeared : statistics_.jumped);
}

void SmoothDisplay::mark_actors(Recorded& recorded, const recomp::SpriteLog& log) {
    video::MovingPicture::Actors actors;
    for (std::size_t place = 0U; place < kPlaces; ++place)
        actors[place] = recorded.direct ? place >= video::DirectPicture::kFirstStrip : place >= kChipPlaces || log.places[place].actor != 0U;
    recorded.picture.set_actors(actors);
}

void SmoothDisplay::compare(const Recorded& before, const Recorded& after, Steps& steps, Steps& onward,
                            std::vector<LeftOut>& only_before, std::vector<LeftOut>& only_after) const {
    only_before.clear();
    only_after.clear();
    steps.fill({});
    onward.fill({});
    // Sprites of the game's list: by the actor that drew them.
    Pieces old_pieces, pieces;
    collect(before, old_pieces);
    collect(after, pieces);
    for (std::size_t i = 0U; i < pieces.size(); ++i) {
        const auto actor = pieces[i].actor;
        if (actor == 0U || pieces[i].partner >= 0) continue;
        if (std::any_of(pieces.begin(), pieces.begin() + static_cast<std::ptrdiff_t>(i), [actor](const Piece& other) { return other.actor == actor; })) continue;
        // All pieces of this actor at once. As many as before: one after the other.
        std::array<std::int16_t, std::tuple_size_v<Pieces>> mine, old;
        std::size_t count = 0U, old_count = 0U;
        for (std::size_t j = i; j < pieces.size(); ++j) if (pieces[j].actor == actor) mine[count++] = static_cast<std::int16_t>(j);
        for (std::size_t j = 0U; j < old_pieces.size(); ++j) if (old_pieces[j].actor == actor) old[old_count++] = static_cast<std::int16_t>(j);
        const auto pair = [&](std::size_t a, std::size_t b) {
            auto& piece = pieces[static_cast<std::size_t>(mine[a])];
            auto& other = old_pieces[static_cast<std::size_t>(old[b])];
            if (!is_step(piece.x - other.x, piece.y - other.y)) return false;
            piece.partner = old[b];
            other.partner = mine[a];
            return true;
        };
        if (count == old_count) {
            for (std::size_t j = 0U; j < count; ++j) (void)pair(j, j);
            continue;
        }
        // Otherwise the same picture nearby, and then whatever is left in order.
        for (const bool same : {true, false})
            for (std::size_t j = 0U; j < count; ++j) {
                const auto& piece = pieces[static_cast<std::size_t>(mine[j])];
                if (piece.partner >= 0) continue;
                std::size_t best = old_count;
                int distance = 2 * kFarthest + 1;
                for (std::size_t k = 0U; k < old_count; ++k) {
                    const auto& other = old_pieces[static_cast<std::size_t>(old[k])];
                    const int away = std::abs(piece.x - other.x) + std::abs(piece.y - other.y);
                    if (other.partner < 0 && (!same || other.record == piece.record) && away < distance) {
                        best = k;
                        distance = away;
                    }
                }
                if (best != old_count) (void)pair(j, best);
            }
    }
    // All strips of a piece move together.
    const auto spread = [](const Recorded& recorded, const Pieces& mine, const Pieces& others, float sign, Steps& out) {
        for (std::size_t place = 0U; place < recorded.used(); ++place) {
            const auto& sprite = recorded.sprite(place);
            if (sprite.actor == 0U || sprite.number >= mine.size() || mine[sprite.number].partner < 0) continue;
            const auto& piece = mine[sprite.number];
            const auto& other = others[static_cast<std::size_t>(piece.partner)];
            out[place] = {{sign * static_cast<float>(piece.x - other.x), sign * static_cast<float>(other.y - piece.y)}, other.first_place, false};
        }
    };
    spread(after, pieces, old_pieces, 1.0F, steps);
    spread(before, old_pieces, pieces, -1.0F, onward);
    const auto find_left_out = [left = options_.wide ? video::kWideLeft : 0, right = options_.wide ? video::kWideRight : 0](const Recorded& has, const Pieces& mine, const Recorded& lacks, const Pieces& others, std::vector<LeftOut>& out) {
        for (std::size_t place = 0U; place < has.used(); ++place) {
            const auto& sprite = has.sprite(place);
            if (sprite.actor == 0U || sprite.number >= mine.size() || mine[sprite.number].partner < 0) continue;
            const auto& piece = mine[sprite.number];
            const auto& other = others[static_cast<std::size_t>(piece.partner)];
            if (piece.record != other.record || (piece.x == other.x && piece.y == other.y)) continue;
            // Outside of the picture there?
            const auto& strip = has.picture.places()[place];
            const int x = strip.x - piece.x + other.x, y = strip.y + piece.y - other.y;
            if (x < video::kScreenWidth - 8 + right && x > 8 - 16 - left && y < video::kVblankLine && y + strip.rows * 16 > video::kFirstVisibleLine) continue;
            const auto& there = lacks.picture.places();
            bool found = false;
            for (std::size_t i = 0U; i < lacks.used() && !found; ++i)
                found = lacks.sprite(i).actor == sprite.actor && there[i].rows != 0U && round_trip(there[i].x - x) == 0 && round_trip(there[i].y - y) == 0;
            if (!found) out.push_back({static_cast<std::uint16_t>(place), static_cast<std::uint16_t>(other.first_place)});
        }
    };
    find_left_out(before, old_pieces, after, pieces, only_before);
    find_left_out(after, pieces, before, old_pieces, only_after);

    // Everything else stays in its place in the video chip: the strips of the scroll planes. The game takes a strip that
    // leaves the picture round to the other side or switches it off, and one that arrives appears at once. Both move like
    // their neighbours.
    const auto& old_places = before.picture.places();
    const auto& places = after.picture.places();
    const auto of_plane = [&](std::size_t place) {
        return after.direct ? video::DirectPicture::of_plane(place) : place >= kChipPlaces || (after.log.places[place].actor == 0U && before.log.places[place].actor == 0U);
    };
    constexpr int kNear = 32;
    const auto moved = [&](std::size_t place) {
        return std::pair(round_trip(places[place].x - old_places[place].x), round_trip(places[place].y - old_places[place].y));
    };
    const auto steady = [&](std::size_t place) {
        const auto [x, y] = moved(place);
        return of_plane(place) && places[place].rows != 0U && old_places[place].rows != 0U && std::abs(x) <= kNear && std::abs(y) <= kNear;
    };
    const auto same_plane = [](const auto& a, const auto& b) { return a.y == b.y && a.rows == b.rows && ((a.x - b.x) & 15) == 0; };
    const auto kSprites = after.direct ? video::DirectPicture::kFirstStrip : static_cast<std::size_t>(video::kSpritesPerScreen);
    for (std::size_t place = 1U; place < kSprites; ++place) {
        const bool shown = places[place].rows != 0U, was_shown = old_places[place].rows != 0U;
        if ((!shown && !was_shown) || !of_plane(place)) continue;
        if (steady(place)) {
            const auto [x, y] = moved(place);
            steps[place] = onward[place] = {{static_cast<float>(x), static_cast<float>(y)}, static_cast<std::int16_t>(place), false};
            continue;
        }
        for (std::size_t away = 1U; away < 24U && steps[place].from < 0; ++away)
            for (const auto neighbour : {place - away, place + away}) {
                if (neighbour >= kSprites || !steady(neighbour) || (shown && !same_plane(places[place], places[neighbour])) ||
                    (was_shown && !same_plane(old_places[place], old_places[neighbour]))) continue;
                const auto [x, y] = moved(neighbour);
                steps[place] = onward[place] = {{static_cast<float>(x), static_cast<float>(y)}, static_cast<std::int16_t>(neighbour), true};
                break;
            }
    }
}

int SmoothDisplay::width(int scale) const {
    if (!options_.wide) return video::kScreenWidth * scale;
    return static_cast<int>(std::lround(std::clamp(shape_ * video::kScreenHeight, double{video::kScreenWidth}, double{kWidest}) * scale));
}

SmoothDisplay::View SmoothDisplay::unmoved_view(int scale) const {
    return options_.wide ? recorded_[now_].picture.best_view(video::MovingPicture::Moves{}, width(scale), scale) : video::MovingPicture::original(scale);
}

void SmoothDisplay::prepare(double phase, int scale) {
    scale_ = scale;
    extra_.clear();
    const auto at = static_cast<float>(std::clamp(phase, 0.0, 1.0));
    for (std::size_t place = 0U; place < kPlaces; ++place) {
        const auto& motion = motions_[place];
        // Behind the place it has come to by the rest of the last step, ahead of it by the part of the next one.
        const float rest = 1.0F - std::clamp((at + static_cast<float>(motion.age) + motion.half) / (2.0F * motion.half), 0.0F, 1.0F);
        const float half = half_step(motion.age);
        const float begun = std::clamp((at - 1.0F + half) / (2.0F * half), 0.0F, 1.0F);
        const video::Move move{begun * motion.next.x - rest * motion.last.x, begun * motion.next.y - rest * motion.last.y};
        moves_[place] = move;
        // The strip that has gone round is still leaving on one side, or is arriving on the other already.
        if (motion.came_round && rest > 0.0F)
            extra_.push_back({&recorded_[last_].picture, static_cast<std::uint16_t>(place), static_cast<std::uint16_t>(place), {move.x + motion.last.x, move.y + motion.last.y}});
        if (motion.goes_round && begun > 0.0F)
            extra_.push_back({&recorded_[next_].picture, static_cast<std::uint16_t>(place), static_cast<std::uint16_t>(place), {move.x - motion.next.x, move.y - motion.next.y}});
    }
    for (const auto& strip : gone_) {
        const auto& move = moves_[strip.behind];
        const auto& last = motions_[strip.behind].last;
        extra_.push_back({&recorded_[last_].picture, strip.place, strip.behind, {move.x + last.x, move.y + last.y}});
    }
    for (const auto& strip : coming_) {
        const auto& move = moves_[strip.behind];
        const auto& next = motions_[strip.behind].next;
        extra_.push_back({&recorded_[next_].picture, strip.place, strip.behind, {move.x - next.x, move.y - next.y}});
    }
    view_ = options_.wide ? recorded_[now_].picture.best_view(moves_, width(scale), scale) : video::MovingPicture::original(scale);
}

void SmoothDisplay::draw_unmoved(bool next, View view, int scale, int first, int last, std::span<std::uint32_t> out) const {
    recorded_[next ? next_ : now_].picture.draw(video::MovingPicture::Moves{}, {}, view, scale, first, last, out);
    draw_menu(next, view, scale, first, last, out);
}

void SmoothDisplay::Menu::take(const GameSession& session) {
    open = session.menu_open();
    if (!open) return;
    clear_layer(*layer);
    session.draw_menu(*layer);
}

const hal::FrameBuffer* SmoothDisplay::menu_layer(bool next) const {
    const auto& own = menus_[next ? 1U : 0U];
    return shown_menu_ != nullptr ? shown_menu_ : own.open ? own.layer.get() : nullptr;
}

void SmoothDisplay::draw_menu(bool next, View view, int scale, int first, int last, std::span<std::uint32_t> out) const {
    const auto* const layer = menu_layer(next);
    if (layer != nullptr) draw_layer(*layer, view.wide ? (view.width - video::kScreenWidth * scale) / 2 : -view.left, view.width, scale, first, last, out);
}

void SmoothDisplay::exact_picture(hal::FrameBuffer& frame) const {
    draw_unmoved(false, video::MovingPicture::original(1), 1, 0, video::kScreenHeight, frame.pixels);
    for (auto& pixel : frame.pixels) pixel &= 0xFFFFFFU;
}

void SmoothDisplay::draw(int first, int last, std::span<std::uint32_t> out) const {
    recorded_[now_].picture.draw(moves_, extra_, view_, scale_, first, last, out);
    draw_menu(false, view_, scale_, first, last, out);
}

// It has the same place as the text.
void SmoothDisplay::add_menu(video::Scene& out) const {
    if (const auto* const layer = menu_layer(false); layer != nullptr) put_layer(*layer, out);
}

void SmoothDisplay::read_scene(video::Scene& out) const {
    recorded_[now_].picture.read_scene(moves_, extra_, view_, scale_, out);
    add_menu(out);
}

void SmoothDisplay::read_unmoved_scene(View view, int scale, video::Scene& out) const {
    recorded_[now_].picture.read_scene(video::MovingPicture::Moves{}, {}, view, scale, out);
    add_menu(out);
}

}  // namespace mslug2::runtime
