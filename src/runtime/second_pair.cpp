#include "mslug2/runtime/second_pair.h"

#include "mslug2/recomp/cartridge.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <utility>

namespace mslug2::runtime {

namespace {

using recomp::CartridgeRam;

constexpr std::uint32_t kRam = 0x100000U, kFirstActor = 0x1010A4U, kActorBytes = 0xA8U, kFixedActors = 8U;
constexpr std::uint32_t kGone = 0x0000214AU;        // the state of a free place in the object list
constexpr std::uint32_t kHidden = 0x00092C38U;      // the state of a player between two missions
constexpr std::uint32_t kEnters = 0x00092C12U, kDirects = 0x00098FE6U, kDirectsEnd = 0x00099800U, kChoice = 0x00099B3AU,
    kOver = 0x00099746U;
constexpr std::uint32_t kDirector = 0x101344U;      // of the mission
constexpr std::uint32_t kFreeHead = 0x105ACCU, kFreeCount = 0x105AD0U;
// Fields of an actor: the list, the depth in it, position, player, health.
constexpr std::uint32_t kPrevious = 0x04U, kNext = 0x08U, kParent = 0x0CU, kDepth = 0x10U, kPlainFields = 0x12U, kGround = 0x13U,
    kX = 0x28U, kY = 0x2CU, kScreenX = 0x3CU, kScreenY = 0x40U, kDamage = 0x58U, kNumber = 0x6CU, kPlayersActor = 0x6EU;
constexpr std::uint32_t kArrow = 0x00096658U, kArrowWaits = 0x000966B6U, kArrowShows = 0x000966CCU;
constexpr std::uint32_t kFixLayer = 0x7000U, kFixLayerEnd = 0x7500U;    // in VRAM: 40 columns of 32 rows, of which 2 to 29 are visible
// The rows of the display at the top and that of the prisoners, and where the second pair's are instead.
constexpr std::uint32_t kTop = 2U, kPrisoners = 28U;
constexpr std::size_t display_row(std::size_t line) { return line == SecondPair::kDisplayRows - 1U ? kPrisoners - 1U : line + kTop + 4U; }
constexpr std::uint16_t kBlank = 0x0320U;
constexpr int kNoLabel = -0x8000;
// "RECAPTURED PRISONER": one actor, which waits for one more for each of two players.
constexpr std::uint32_t kTally = 0x00051FCCU, kTallyEnd = 0x00052F44U, kTallyBegins = 0x00052744U, kTallyCounts = 0x00052850U,
    kTallyLeaves = 0x000528E2U;
constexpr std::size_t kUserMode = 0xFDAFU, kGameMode = 0x0088U, kStates = 0xFDB6U, kMayJoin = 0xF003U, kIsArcade = 0xFD82U, kDisplayOn = 0xC51FU;
// The directors and the actors of players 1 and 2.
constexpr std::array<std::uint32_t, 4> kFirstPair{0x1011F4U, 0x10129CU, 0x101494U, 0x10153CU};

// The variables that belong to one player each, always for both players side by side.
struct Range { std::uint32_t address; std::size_t size; };
constexpr std::array<Range, 18> kVariables{{
    {0x10651CU, 12U},   // the controls as the frame root reads them
    {0x10E7D6U, 12U},   // the controls as the actors read them
    {0x10E7E2U, 14U},   // who steers instead of the player (0x05D974's functions), where to, and which way to face
    {0x10C340U, 20U},   // shots under way, weapon, grenades, ammunition
    {0x10C314U, 8U},    // what the display shows of a vehicle in place of weapon and grenades
    {0x10C324U, 2U},    // the vehicle taken along into the next area
    {0x10E882U, 72U},   // the vehicle
    {0x105CC6U, 16U},   // the box in which a player can be hit
    {0x10E86CU, 22U},   // whether a name is being entered; score, soldier, mission
    {0x105BDAU, 8U},    // prisoners rescued
    {0x105B0EU, 16U},   // the last steps
    {0x10C25EU, 8U},    // sums for the memory card
    {0x10C268U, 4U},    // continues
    {0x105C92U, 4U},
    {0x105C98U, 2U},
    {0x105C3EU, 2U},
    {0x10C518U, 2U},    // blinking words
    {kRam + kStates, 2U},   // the system ROM's: 0 out, 1 plays, 2 may continue, 3 game over
}};
constexpr std::size_t offset_of(std::uint32_t address) {
    std::size_t at = 0U;
    for (const auto& range : kVariables) {
        if (address >= range.address && address < range.address + range.size) return at + (address - range.address);
        at += range.size;
    }
    return SecondPair::kVariableBytes;
}
constexpr std::size_t used_bytes() {
    std::size_t sum = 0U;
    for (const auto& range : kVariables) sum += range.size;
    return sum;
}
static_assert(used_bytes() <= SecondPair::kVariableBytes);
constexpr std::size_t kTheirStates = offset_of(kRam + kStates), kTheirPads = offset_of(0x10651CU);

std::uint32_t word(const CartridgeRam& r, std::uint32_t a) {
    a &= 0xFFFFU;
    return static_cast<std::uint32_t>(r.bytes[a] << 8U | r.bytes[a + 1U]);
}
std::uint32_t long_word(const CartridgeRam& r, std::uint32_t a) { return word(r, a) << 16U | word(r, a + 2U); }
void set_word(CartridgeRam& r, std::uint32_t a, std::uint32_t v) {
    a &= 0xFFFFU;
    r.bytes[a] = static_cast<std::uint8_t>(v >> 8U);
    r.bytes[a + 1U] = static_cast<std::uint8_t>(v);
}
void set_long(CartridgeRam& r, std::uint32_t a, std::uint32_t v) {
    set_word(r, a, v >> 16U);
    set_word(r, a + 2U, v & 0xFFFFU);
}
int position(const CartridgeRam& r, std::uint32_t a) { return static_cast<std::int16_t>(word(r, a)); }
bool is_actor(std::uint32_t a) {
    return a >= kFirstActor && a < kFirstActor + SecondPair::kActors * kActorBytes && (a - kFirstActor) % kActorBytes == 0U;
}
std::size_t slot_of(std::uint32_t a) { return (a - kFirstActor) / kActorBytes; }
bool directs(std::uint32_t state) { return state >= kDirects && state < kDirectsEnd; }
// A soldier who has entered the mission, dead or alive.
bool in_play(const CartridgeRam& r, std::uint32_t player) {
    const auto state = long_word(r, player);
    return state >= 0x90000U && state < 0xA0000U;
}

}  // namespace

// Compared before and after an actor of nobody has run.
struct SecondPair::Watch {
    std::array<std::uint32_t, 4> states{};
    std::array<std::uint32_t, 2> safe{};                    // +0x82: how long a player cannot be hit
    std::array<std::uint8_t, 2> damage{}, falls{}, drawn{}; // +0x58, +0x9D; the directors' +0x84
    std::array<std::uint8_t, 14> steered{};
    bool operator==(const Watch&) const = default;
};

std::uint32_t SecondPair::partner(std::uint32_t address) const {
    for (std::size_t n = 0U; n < kFirstPair.size(); ++n) {
        if (address - kFirstPair[n] < kActorBytes) return address - kFirstPair[n] + state_.places[n];
        if (address - state_.places[n] < kActorBytes) return address - state_.places[n] + kFirstPair[n];
    }
    return address;
}

// The actors and the variables change places, and every address of one of these actors with them: in the object list, in other
// actors and in the tables of the core. All of them are long words at even addresses.
void SecondPair::change_places(CartridgeRam& ram, std::span<std::uint8_t, kVariableBytes> variables) const {
    for (std::size_t n = 0U; n < kFirstPair.size(); ++n) {
        const auto at = ram.bytes.begin() + (kFirstPair[n] & 0xFFFFU);
        std::swap_ranges(at, at + kActorBytes, ram.bytes.begin() + (state_.places[n] & 0xFFFFU));
    }
    std::size_t at = 0U;
    for (const auto& range : kVariables) {
        const auto first = ram.bytes.begin() + (range.address & 0xFFFFU);
        std::swap_ranges(first, first + static_cast<std::ptrdiff_t>(range.size), variables.begin() + static_cast<std::ptrdiff_t>(at));
        at += range.size;
    }
    const auto rename = [this](std::uint8_t* const bytes, std::size_t size) {
        // Eight bytes at once: only where one of the four words is 0x0010 may such an address begin.
        constexpr std::array<std::uint8_t, 8> pattern{0U, 0x10U, 0U, 0x10U, 0U, 0x10U, 0U, 0x10U};
        std::uint64_t wanted = 0U;
        std::memcpy(&wanted, pattern.data(), sizeof wanted);
        for (std::size_t block = 0U; block + 8U <= size; block += 8U) {
            std::uint64_t now = 0U;
            std::memcpy(&now, bytes + block, sizeof now);
            now ^= wanted;
            if (((now - 0x0001000100010001ULL) & ~now & 0x8000800080008000ULL) == 0U) continue;
            for (std::size_t i = block; i < block + 8U && i + 4U <= size; i += 2U) {
                if (bytes[i] != 0U || bytes[i + 1U] != 0x10U) continue;
                const auto address = kRam | static_cast<std::uint32_t>(bytes[i + 2U] << 8U | bytes[i + 3U]);
                const auto other = partner(address);
                if (other == address) continue;
                bytes[i + 2U] = static_cast<std::uint8_t>(other >> 8U);
                bytes[i + 3U] = static_cast<std::uint8_t>(other);
                i += 2U;
            }
        }
    };
    rename(ram.bytes.data(), 0xF000U);
    rename(variables.data(), variables.size());
}

std::uint8_t SecondPair::variable(std::uint32_t address) const {
    const auto at = offset_of(address);
    return at < state_.variables.size() ? state_.variables[at] : std::uint8_t{0U};
}

SecondPair::Watch SecondPair::watch(const CartridgeRam& ram, Owner pair) const {
    const bool second = pair == Owner::second;
    const auto& actors = second ? state_.places : kFirstPair;
    Watch out{};
    for (std::size_t n = 0U; n < 4U; ++n) out.states[n] = long_word(ram, actors[n]);
    for (std::size_t n = 0U; n < 2U; ++n) {
        const auto player = actors[2U + n] & 0xFFFFU;
        out.safe[n] = word(ram, player + 0x82U);
        out.damage[n] = ram.bytes[player + kDamage];
        out.falls[n] = ram.bytes[player + 0x9DU];
        out.drawn[n] = ram.bytes[(actors[n] & 0xFFFFU) + 0x84U];
    }
    constexpr std::uint32_t steered = 0x10E7E2U;
    if (second) std::copy_n(state_.variables.begin() + offset_of(steered), out.steered.size(), out.steered.begin());
    else std::copy_n(ram.bytes.begin() + (steered & 0xFFFFU), out.steered.size(), out.steered.begin());
    return out;
}

void SecondPair::reset(const ModRules* rules) {
    state_ = {};
    if (rules != nullptr) state_.rules = rules->state();
}

bool SecondPair::still_here(const CartridgeRam& ram) const {
    if (!state_.here || ram.bytes[kGameMode] != 2U) return false;
    for (std::size_t n = 0U; n < 2U; ++n) {
        const auto director = state_.places[n];
        if (long_word(ram, director) == kGone || word(ram, director + kDepth) != 0U || word(ram, director + kNumber) != n ||
            long_word(ram, director + kPlayersActor) != state_.places[2U + n]) return false;
    }
    return true;
}

// The pair takes its place in the object list as soon as the directors of players 1 and 2 have theirs, at the beginning of a game.
bool SecondPair::settle(CartridgeRam& ram) {
    state_.here = false;
    if (ram.bytes[kUserMode] != 2U || ram.bytes[kGameMode] != 2U) return false;
    if (!directs(long_word(ram, kFirstPair[0])) || !directs(long_word(ram, kFirstPair[1]))) return false;
    if (word(ram, kFreeCount) < 48U) return false;
    std::array<std::uint32_t, 4> places{};
    auto free = long_word(ram, kFreeHead);
    for (auto& place : places) {
        if (!is_actor(free) || long_word(ram, free) != kGone) return false;
        place = free;
        free = long_word(ram, free + kNext);
    }
    // After the actors of players 1 and 2, whose list is one of fixed actors with what hangs on them.
    const auto after = [&ram](std::uint32_t fixed) {
        auto next = long_word(ram, fixed + kNext);
        for (std::size_t n = 0U; n < kActors && is_actor(next) && word(ram, next + kDepth) != 0U; ++n) next = long_word(ram, next + kNext);
        return next;
    };
    const std::array<std::uint32_t, 2> before{after(kFirstPair[1]), after(kFirstPair[3])};
    if (!is_actor(before[0]) || !is_actor(before[1])) return false;
    set_long(ram, kFreeHead, free);
    set_word(ram, kFreeCount, word(ram, kFreeCount) - 4U);
    for (std::size_t n = 0U; n < places.size(); ++n) {
        const auto place = places[n];
        std::fill_n(ram.bytes.begin() + (place & 0xFFFFU), kActorBytes, std::uint8_t{0U});
        const auto next = before[n / 2U], previous = long_word(ram, next + kPrevious);
        set_long(ram, place + kPrevious, previous);
        set_long(ram, place + kNext, next);
        set_long(ram, previous + kNext, place);
        set_long(ram, next + kPrevious, place);
        set_long(ram, place + kParent, long_word(ram, kFirstPair[n] + kParent));
        set_long(ram, place, kGone);
        (void)recomp::reset_object_slot_fields_in_work_ram(ram, place);
    }
    state_.places = places;
    state_.owners.fill(Owner::nobody);
    state_.leanings.fill(Owner::first);
    state_.variables.fill(0U);
    state_.display.fill(0U);
    state_.tally = Owner::nobody;
    for (std::size_t n = 0U; n < 2U; ++n) {
        set_long(ram, places[n], kDirects);
        set_word(ram, places[n] + kNumber, static_cast<std::uint32_t>(n));
        set_long(ram, places[n] + kPlayersActor, places[2U + n]);
        if ((state_.waiting >> n & 1U) != 0U) state_.variables[kTheirStates + n] = 1U;
    }
    // Whatever hangs on the first pair already is theirs.
    auto owner = Owner::nobody;
    std::uint32_t a = kFirstActor;
    for (std::size_t n = 0U; n < kActors + 8U; ++n) {
        if (word(ram, a + kDepth) == 0U) {
            owner = std::ranges::find(kFirstPair, a) != kFirstPair.end() ? Owner::first
                : std::ranges::find(places, a) != places.end() ? Owner::second : Owner::nobody;
        }
        state_.owners[slot_of(a)] = owner;
        a = long_word(ram, a + kNext);
        if (!is_actor(a) || a == kFirstActor) break;
    }
    state_.waiting = 0U;
    state_.here = true;
    return true;
}

void SecondPair::press_start(CartridgeRam& ram, BiosCoins& coins, const hal::PadState& input) {
    auto& b = ram.bytes;
    const auto held = static_cast<std::uint8_t>(((input.start_select & hal::kStart3) != 0U ? 1U : 0U) |
                                                ((input.start_select & hal::kStart4) != 0U ? 2U : 0U));
    const auto pressed = static_cast<std::uint8_t>(held & ~state_.start_held);
    state_.start_held = held;
    if (b[kUserMode] != 2U) {
        state_.waiting = 0U;
        return;
    }
    for (std::size_t n = 0U; n < 2U; ++n) {
        if ((pressed >> n & 1U) == 0U || (state_.waiting >> n & 1U) != 0U) continue;
        auto& now = state_.variables[kTheirStates + n];
        // As PLAYER_START (P1 0x000172): only who is out or may continue, only while the mission lets anybody join, for one credit.
        if (state_.here && now != 0U && now != 2U) continue;
        if (state_.here && (b[kMayJoin] >> n & 1U) == 0U) continue;
        auto& credit = b[kIsArcade] != 0U ? coins.credits[0] : b[4U];
        if (credit == 0U) continue;
        credit = static_cast<std::uint8_t>((credit & 0x0FU) == 0U ? credit - 7U : credit - 1U);
        if (state_.here) now = 1U;
        else state_.waiting = static_cast<std::uint8_t>(state_.waiting | 1U << n);
    }
}

void SecondPair::begin_frame(CartridgeRam& ram, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
                             const hal::PadState& input, ModRules* rules, std::uint8_t bios_d00046) {
    rules_ = rules;
    ++state_.frames;
    if (state_.here && !still_here(ram)) state_.here = false;
    if (!state_.here && !settle(ram)) return;
    // As the frame root reads the controls of players 1 and 2 (update_pad_state_6bytes).
    for (std::size_t n = 0U; n < 2U; ++n) {
        auto* const pad = &state_.variables[kTheirPads + n * 6U];
        const auto was = pad[2], now = hal::without_opposites(input.more_pads[n]);
        pad[1] = was;
        pad[2] = now;
        pad[3] = static_cast<std::uint8_t>(now & ~was);
        if (pad[3] != 0U) {
            pad[4] = pad[3];
            pad[5] = ram.bytes[recomp::kInputRepeatInitialDelayAddress & 0xFFFFU];
        } else if (--pad[5] == 0U) {
            pad[4] = now;
            pad[5] = ram.bytes[recomp::kInputRepeatIntervalAddress & 0xFFFFU];
        } else {
            pad[4] = 0U;
        }
    }
    if (rules_ == nullptr || !plays(ram, Owner::second)) return;
    change_places(ram, state_.variables);
    rules_->exchange(state_.rules);
    rules_->run_frame(ram, p1, p2, bios_d00046);
    rules_->exchange(state_.rules);
    change_places(ram, state_.variables);
}

bool SecondPair::plays(const CartridgeRam& ram, Owner pair) const {
    const auto& actors = pair == Owner::second ? state_.places : kFirstPair;
    return in_play(ram, actors[2]) || in_play(ram, actors[3]);
}

// The pair in whose place the mission's own actors run: they decide whether the game is over and need somebody to look at.
SecondPair::Owner SecondPair::leading(const CartridgeRam& ram) const {
    if (plays(ram, Owner::first)) return Owner::first;
    if (plays(ram, Owner::second)) return Owner::second;
    const auto may_go_on = [&ram](std::uint8_t one, std::uint8_t two, std::uint32_t director1, std::uint32_t director2) {
        const auto waits = [&ram](std::uint32_t director) {
            const auto stage = ram.bytes[(director & 0xFFFFU) + 0x86U];
            return stage != 0U && stage != 3U;
        };
        return one == 1U || one == 2U || two == 1U || two == 2U || waits(director1) || waits(director2);
    };
    if (may_go_on(ram.bytes[kStates], ram.bytes[kStates + 1U], kFirstPair[0], kFirstPair[1])) return Owner::first;
    if (may_go_on(state_.variables[kTheirStates], state_.variables[kTheirStates + 1U], state_.places[0], state_.places[1]))
        return Owner::second;
    return Owner::first;
}

// Whose vehicle an actor is, or a part of: each player's vehicle block begins with the low half of its address.
SecondPair::Owner SecondPair::vehicle_of(const CartridgeRam& ram, std::uint32_t actor) const {
    constexpr std::array<std::uint32_t, 2> blocks{0x10E882U, 0x10E8A6U};
    for (int n = 0; n < 8 && is_actor(actor); ++n, actor = long_word(ram, actor + kParent)) {
        const auto low = actor & 0xFFFFU;
        for (const auto block : blocks) {
            if (word(ram, block) == low) return Owner::first;
            const auto* const theirs = &state_.variables[offset_of(block)];
            if (static_cast<std::uint32_t>(theirs[0] << 8U | theirs[1]) == low) return Owner::second;
        }
    }
    return Owner::nobody;
}

// The pair with the nearer soldier. An actor changes its mind only if the difference is clear, or it would turn to and fro.
SecondPair::Owner SecondPair::nearer(const CartridgeRam& ram, std::uint32_t actor, std::size_t slot) {
    const auto distance = [&](const std::array<std::uint32_t, 4>& actors) {
        int best = 0x7FFF;
        for (std::size_t n = 2U; n < 4U; ++n) {
            if (!in_play(ram, actors[n])) continue;
            best = std::min(best, std::max(std::abs(position(ram, actors[n] + kX) - position(ram, actor + kX)),
                                           std::abs(position(ram, actors[n] + kY) - position(ram, actor + kY))));
        }
        return best;
    };
    const auto first = distance(kFirstPair), second = distance(state_.places);
    auto& leaning = state_.leanings[slot];
    if (leaning == Owner::nobody) leaning = first <= second ? Owner::first : Owner::second;
    constexpr int kClear = 12;
    if (leaning == Owner::first ? second + kClear < first : first + kClear < second)
        leaning = leaning == Owner::first ? Owner::second : Owner::first;
    return leaning;
}

// What the camera follows and its script waits for: the box around everybody, as probe_stage_camera_players finds it for two.
// False if the second pair is not in it: then the original looks for itself.
bool SecondPair::see_players(const CartridgeRam& ram, recomp::StageCameraPlayers& out) const {
    const auto centre_x = position(ram, 0x10E7BAU), centre_y = position(ram, 0x10E7BCU);
    int left = 0x7FFF, right = -0x8000, low = 0x7FFF, high = -0x8000, seen = 0;
    bool settled = true;
    for (const auto* actors : {&kFirstPair, &state_.places}) {
        for (std::size_t n = 2U; n < 4U; ++n) {
            const auto player = (*actors)[n];
            const auto state = long_word(ram, player);
            if (state == kGone || state == kHidden) continue;
            const auto x = ram.bytes[(player & 0xFFFFU) + 0x78U] != 0U ? position(ram, player + kScreenX) : centre_x;
            const auto y = ram.bytes[(player & 0xFFFFU) + 0x79U] != 0U ? position(ram, player + kScreenY) : centre_y;
            left = std::min(left, x);
            right = std::max(right, x);
            low = std::min(low, y);
            high = std::max(high, y);
            settled = settled && (ram.bytes[(player & 0xFFFFU) + kGround] & 0x40U) != 0U;
            if (actors == &state_.places) ++seen;
        }
    }
    if (seen == 0) return false;
    out.probe = {static_cast<std::uint16_t>(left), static_cast<std::uint16_t>(low), static_cast<std::uint16_t>(right),
                 static_cast<std::uint16_t>(high), 0xFFFFU};
    out.settled = settled;
    return true;
}

// Runs the actor again as it was before (before_), with the other pair in place, and takes over what became of that pair.
void SecondPair::repeat_for(CartridgeRam& ram, Owner other, std::span<const std::uint8_t> p1_rom, std::span<const std::uint8_t> p2_rom,
                            std::uint32_t actor, const recomp::NativeActorHost& host) {
    const bool second = other == Owner::second;
    auto variables = state_.variables;      // the second pair's do not change while the first one is in place, and the other way round
    copy_ = before_;
    copy_.sprites = nullptr;
    copy_.picture = nullptr;
    if (second) change_places(copy_, variables);
    auto quiet = host;
    quiet.observer = nullptr;
    quiet.hook = nullptr;
    quiet.camera_players = nullptr;
    const auto result = recomp::dispatch_native_actor_on_copy(copy_, p1_rom, p2_rom, actor, quiet);
    if (second) change_places(copy_, variables);
    if (!result.known || !result.ok) return;
    const auto& actors = second ? state_.places : kFirstPair;
    for (const auto place : actors) {
        const auto was = long_word(ram, place), now = long_word(copy_, place);
        // Begun anew: that also gives back what the actor held.
        if (now != was && (now == kGone || now == kEnters || now == kDirects))
            (void)recomp::replace_root_object_handler_in_work_ram(ram, place, now);
        const auto to = ram.bytes.begin() + (place & 0xFFFFU), from = copy_.bytes.begin() + (place & 0xFFFFU);
        std::copy_n(from, 4U, to);
        std::copy_n(from + kPlainFields, kActorBytes - kPlainFields, to + kPlainFields);
    }
    if (second) {
        state_.variables = variables;
        return;
    }
    for (const auto& range : kVariables)
        std::copy_n(copy_.bytes.begin() + (range.address & 0xFFFFU), range.size, ram.bytes.begin() + (range.address & 0xFFFFU));
}

// The lines of the second pair's directors go below those of the first: at the top four rows down, the prisoners one row up. Where
// they write "1UP" and "2UP" it becomes "3UP" and "4UP". All text of the game goes out as an address and one tile at a time.
void SecondPair::move_display(recomp::NativeActorDispatchResult& result) {
    constexpr std::uint32_t kOne = kFixLayer + 3U * 32U + 5U, kTwo = kFixLayer + 31U * 32U + 5U;
    auto& writes = result.lspc_writes;
    std::size_t kept = 0U;
    for (std::size_t n = 0U; n < writes.size(); ++n) {
        auto address = writes[n];
        if (address.address != 0x3C0000U || address.data < kFixLayer || address.data >= kFixLayerEnd || n + 1U == writes.size() ||
            writes[n + 1U].address != 0x3C0002U) {
            writes[kept++] = address;
            continue;
        }
        auto tile = writes[++n];
        const auto at = static_cast<std::uint32_t>(address.data), row = at & 0x1FU;
        if ((at == kOne && (tile.data & 0xFFU) == '1') || (at == kTwo && (tile.data & 0xFFU) == '2'))
            tile.data = static_cast<std::uint16_t>(tile.data + 2U);
        const auto line = row == kPrisoners ? kDisplayRows - 1U : row - kTop;
        if (row >= kTop && line < kDisplayRows && (row == kPrisoners || line != kDisplayRows - 1U)) {
            state_.display[(at - kFixLayer) / 32U * kDisplayRows + line] = tile.data;
            if (state_.tally != Owner::nobody) continue;    // the tally stands there
            address.data = static_cast<std::uint16_t>(at - row + display_row(line));
        }
        writes[kept++] = address;
        writes[kept++] = tile;
    }
    writes.resize(kept);
}

void SecondPair::show_display(recomp::NativeActorDispatchResult& result, bool shown) const {
    for (std::uint32_t n = 0U; n < kDisplayCells; ++n) {
        if (state_.display[n] == 0U) continue;
        const auto at = kFixLayer + n / kDisplayRows * 32U + display_row(n % kDisplayRows);
        result.lspc_writes.push_back({0x3C0000U, static_cast<std::uint16_t>(at)});
        result.lspc_writes.push_back({0x3C0002U, shown ? state_.display[n] : kBlank});
    }
}

// The cartridge has arrows with P1 and P2 over a soldier who has just come, but none for more. The new ones get "3UP" and "4UP" in
// the letters of the display instead, for as long as the arrow would be there.
void SecondPair::label(recomp::NativeActorDispatchResult& result, unsigned which, int x, int y) {
    auto& now = state_.labels[which];
    std::uint32_t place = 0U;
    if (x != kNoLabel) {
        const auto column = std::clamp((x + 4) / 8 - 1, 1, 36), row = std::clamp((0x1F0 - y) / 8 + 2 - 7, 11, 26);
        place = kFixLayer + static_cast<std::uint32_t>(column) * 32U + static_cast<std::uint32_t>(row);
    }
    const auto write = [&result](std::uint32_t at, std::uint32_t tile) {
        result.lspc_writes.push_back({0x3C0000U, static_cast<std::uint16_t>(at)});
        result.lspc_writes.push_back({0x3C0002U, static_cast<std::uint16_t>(tile)});
    };
    constexpr std::uint32_t kLetters = 0x1300U;
    if (now != 0U && now != place) for (std::uint32_t n = 0U; n < 3U; ++n) write(now + n * 32U, kBlank);
    if (place != 0U) {
        write(place, kLetters | ('3' + which));
        write(place + 32U, kLetters | 'U');
        write(place + 64U, kLetters | 'P');
        state_.labelled[which] = state_.frames;
    }
    now = static_cast<std::uint16_t>(place);
}

recomp::NativeActorDispatchResult SecondPair::run_actor(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, const recomp::NativeActorHost& host) {
    if (!state_.here || !is_actor(actor_a6)) return recomp::dispatch_native_actor_in_work_ram(ram, p1_rom, p2_rom, actor_a6, host);
    const auto slot = slot_of(actor_a6);
    const auto owner = state_.owners[slot];
    // An actor of nobody: the mission's own, a vehicle with somebody in it, or the nearer pair's for now.
    auto pair = owner;
    auto state = long_word(ram, actor_a6);
    const bool tally = owner == Owner::nobody && state >= kTally && state < kTallyEnd;
    const bool begins = tally && state == kTallyBegins && state_.tally == Owner::nobody;
    if (begins) {
        state_.tally = plays(ram, Owner::first) || !plays(ram, Owner::second) ? Owner::first : Owner::second;
    } else if (tally && state == kTallyLeaves && word(ram, actor_a6 + 0x7CU) == 0U && state_.tally == Owner::first && plays(ram, Owner::second)) {
        // Players 1 and 2 have theirs. Before the mission hears of it, once more for 3 and 4.
        state_.tally = Owner::second;
        state = kTallyBegins;
        set_long(ram, actor_a6, state);
        set_word(ram, actor_a6 + 0x5EU, 0U);
        for (std::uint32_t field = 0x7CU; field < 0x86U; field += 2U) set_word(ram, actor_a6 + field, 0U);
    }
    if (pair == Owner::nobody) {
        if (tally) pair = state_.tally == Owner::second ? Owner::second : Owner::first;
        else if (slot < kFixedActors) pair = leading(ram);
        else if (pair = vehicle_of(ram, actor_a6); pair == Owner::nobody)
            pair = plays(ram, Owner::second) ? nearer(ram, actor_a6, slot) : Owner::first;
    }
    std::array<bool, kActors> was_there{};
    for (std::size_t n = kFixedActors; n < kActors; ++n)
        was_there[n] = long_word(ram, kFirstActor + static_cast<std::uint32_t>(n) * kActorBytes) != kGone;
    auto its = host;
    recomp::StageCameraPlayers players{};
    if (actor_a6 == kDirector && see_players(ram, players)) its.camera_players = &players;
    Watch before{};
    if (owner == Owner::nobody) {
        before_ = ram;
        before = watch(ram, pair);
    }

    // After GAME OVER a director waits for somebody to play, and looks only for the two players it knows (P1 0x099746).
    const auto* const others = pair == Owner::second ? &ram.bytes[kStates] : &state_.variables[kTheirStates];
    const bool company = owner != Owner::nobody && state == kOver && (others[0] == 1U || others[1] == 1U);
    const auto its_partner = kStates + (word(ram, actor_a6 + kNumber) == 0U ? 1U : 0U);
    std::uint8_t kept = 0U;

    recomp::NativeActorDispatchResult result{};
    if (pair == Owner::second) {
        // Whoever looks on knows the actors by their own places.
        struct Renamed final : recomp::NativeActorObserver {
            void before_actor_frame(const CartridgeRam& now, std::uint32_t actor) override { to->before_actor_frame(now, pair->partner(actor)); }
            const SecondPair* pair = nullptr;
            NativeActorObserver* to = nullptr;
        } renamed;
        renamed.pair = this;
        renamed.to = host.observer;
        if (host.observer != nullptr) its.observer = &renamed;
        const bool own_rules = rules_ != nullptr && owner == Owner::second;
        change_places(ram, state_.variables);
        // An arrow follows its soldier: out of sight he takes it along.
        const auto its_soldier = long_word(ram, partner(actor_a6) + kParent);
        const bool arrow = owner == Owner::second && (state == kArrow || state == kArrowWaits || state == kArrowShows) &&
            (its_soldier == kFirstPair[2] || its_soldier == kFirstPair[3]);
        const auto soldier_y = arrow ? word(ram, its_soldier + kScreenY) : 0U;
        if (arrow) set_word(ram, its_soldier + kScreenY, 0U);
        // The soldiers to choose from set their place and are drawn at once: not before they have moved down to their part of the display.
        const bool choice = owner == Owner::second && state == kChoice;
        const auto display_on = ram.bytes[kDisplayOn];
        if (choice) ram.bytes[kDisplayOn] = 0U;
        if (own_rules) rules_->exchange(state_.rules);
        if (company) kept = std::exchange(ram.bytes[its_partner], std::uint8_t{1U});
        result = recomp::dispatch_native_actor_in_work_ram(ram, p1_rom, p2_rom, partner(actor_a6), its);
        if (company) ram.bytes[its_partner] = kept;
        if (own_rules) rules_->exchange(state_.rules);
        if (arrow) set_word(ram, its_soldier + kScreenY, soldier_y);
        if (choice) ram.bytes[kDisplayOn] = display_on;
        const auto arrow_x = arrow && long_word(ram, partner(actor_a6)) == kArrowShows ? position(ram, its_soldier + kScreenX) : kNoLabel;
        change_places(ram, state_.variables);
        result.resume_actor_a6 = partner(result.resume_actor_a6);
        if (owner == Owner::second) move_display(result);
        if (tally) {    // "1P" and "2P" over the two halves
            std::uint32_t at = 0U;
            for (auto& write : result.lspc_writes) {
                if (write.address == 0x3C0000U) at = write.data;
                constexpr std::uint32_t kLeft = kFixLayer + 10U * 32U + 9U, kRight = kFixLayer + 27U * 32U + 9U;
                const auto from = at < kRight ? at - kLeft : at - kRight;      // two by two tiles
                const auto digit = at < kRight ? 0x5862U : 0x5864U;
                if (write.address == 0x3C0002U && (from & ~0x21U) == 0U && (write.data & 0xFFEEU) == digit)
                    write.data = static_cast<std::uint16_t>(write.data + 4U);
            }
        }
        if (arrow) label(result, its_soldier == kFirstPair[2] ? 0U : 1U, arrow_x, static_cast<std::int16_t>(soldier_y));
        for (unsigned n = 0U; n < 2U; ++n)      // the arrow may have gone with its soldier
            if (actor_a6 == state_.places[n] && state_.labels[n] != 0U && state_.frames - state_.labelled[n] > 1U) label(result, n, kNoLabel, 0);
        if (choice && long_word(ram, actor_a6) != kGone) set_word(ram, actor_a6 + kScreenY, word(ram, actor_a6 + kScreenY) - 32U);
    } else {
        if (company) kept = std::exchange(ram.bytes[its_partner], std::uint8_t{1U});
        result = recomp::dispatch_native_actor_in_work_ram(ram, p1_rom, p2_rom, actor_a6, its);
        if (company) ram.bytes[its_partner] = kept;
    }
    if (!result.ok || result.system_return) return result;
    if (begins) {
        show_display(result, false);
    } else if (tally && (state == kTallyCounts || state == kTallyLeaves) && long_word(ram, actor_a6) == kGone) {
        state_.tally = Owner::nobody;
        show_display(result, true);
    }

    for (std::size_t n = kFixedActors; n < kActors; ++n) {
        const auto place = kFirstActor + static_cast<std::uint32_t>(n) * kActorBytes;
        const bool is_there = long_word(ram, place) != kGone;
        if (is_there == was_there[n] || std::ranges::find(state_.places, place) != state_.places.end()) continue;
        state_.owners[n] = is_there ? owner : Owner::nobody;
        state_.leanings[n] = is_there ? pair : Owner::nobody;
    }
    if (owner == Owner::nobody) {
        const auto other = pair == Owner::first ? Owner::second : Owner::first;
        if ((actor_a6 == kDirector && plays(ram, other)) || watch(ram, pair) != before)
            repeat_for(ram, other, p1_rom, p2_rom, actor_a6, host);
    }
    return result;
}

}  // namespace mslug2::runtime
