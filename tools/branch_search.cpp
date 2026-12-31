// The native half of tools/check_branches.py. A case is one routine of the original on one work RAM image:
//   ID PC A6 A0 IMAGE [OFFSET=BYTE]... [rN=LONG]...   (hexadecimal but for ID; A0 is - for an actor's state; r0..r7 are D0..D7)
//
//   branch_run run P1 P2 CASES                 runs the cases and prints what changed, as tools/reference_branches.lua does
//   branch_search search P1 P2 CASES SECONDS PART PARTS
//                                              looks for changes to the images that take new branches; prints new cases
//   branch_search random P1 P2 CASES COUNT PART PARTS SEED
//                                              prints COUNT changed cases for every routine, whichever branches they take
//
// The search needs the build with MSLUG_SEARCH: the compiler counts every edge and reports every comparison, and work RAM
// remembers which bytes were read (CMakeLists.txt makes that version of cartridge.h). It knows nothing about the game: it changes
// the bytes that the routine read, first so that a comparison it saw comes out the other way, then bit by bit, then at random.
#include "../src/recomp/campaign_actor.h"
#include "../src/recomp/terrain.h"
#include "mslug2/recomp/stage_data.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

using namespace mslug2::recomp;

namespace {

struct Case {
    std::uint32_t pc = 0U, a6 = 0U, a0 = 0U;
    bool state = true;      // otherwise an animation callback or a stage hook
    std::size_t image = 0U;
    std::vector<std::pair<std::uint16_t, std::uint8_t>> changes{};
    std::array<std::uint32_t, 8> d{};
};

std::vector<std::uint8_t> p1, p2;
std::vector<std::string> image_names;
std::vector<std::vector<std::uint8_t>> images;

std::vector<std::uint8_t> read_file(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

std::vector<std::pair<std::string, Case>> read_cases(const char* path) {
    std::vector<std::pair<std::string, Case>> cases;
    std::map<std::string, std::size_t> known;
    std::ifstream in(path);
    for (std::string line; std::getline(in, line);) {
        std::istringstream fields(line);
        std::string id, image, change;
        Case c;
        std::string a0;
        if (!(fields >> id >> std::hex >> c.pc >> c.a6 >> a0 >> image)) continue;
        c.state = a0 == "-";
        if (!c.state) c.a0 = static_cast<std::uint32_t>(std::stoul(a0, nullptr, 16));
        const auto [found, added] = known.try_emplace(image, images.size());
        if (added) {
            images.push_back(read_file(image));
            image_names.push_back(image);
            if (images.back().size() != 0x10000U) {
                std::cerr << "not a work RAM image: " << image << '\n';
                std::exit(EXIT_FAILURE);
            }
            std::fill_n(images.back().begin() + 0xF100, 0x200, std::uint8_t{0U});   // the runner's stack page
        }
        c.image = found->second;
        while (fields >> change) {
            const auto equals = change.find('=');
            if (change[0] == 'r') {
                c.d[change[1] & 7] = static_cast<std::uint32_t>(std::stoul(change.substr(equals + 1U), nullptr, 16));
                continue;
            }
            c.changes.emplace_back(static_cast<std::uint16_t>(std::stoul(change, nullptr, 16)),
                                   static_cast<std::uint8_t>(std::stoul(change.substr(equals + 1U), nullptr, 16)));
        }
        cases.emplace_back(id, std::move(c));
    }
    return cases;
}

void load(CartridgeRam& ram, const Case& c) {
    std::copy(images[c.image].begin(), images[c.image].end(), ram.bytes.begin());
    ram.cycles = 0U;
    for (const auto& [at, value] : c.changes) *(ram.bytes.begin() + at) = value;
    if (!c.state) return;
    auto* const handler = ram.bytes.data() + (c.a6 & 0xFFFFU);      // a state runs because the actor names it
    for (unsigned i = 0U; i < 4U; ++i) handler[i] = static_cast<std::uint8_t>(c.pc >> (24U - 8U * i));
}

// Routines that many states share and that count the 68000's cycles: run by themselves, the count is that of the whole case.
bool run_shared(CartridgeRam& ram, const Case& c, NativeActorDispatchResult& result) {
    if (c.pc == 0x002A4EU || c.pc == 0x002A52U) {
        const auto tick = tick_actor_animation_track_in_work_ram(ram, p1, p2, c.a6, c.pc == 0x002A4EU ? 0x20U : 0x86U, 0U);
        result.known = true;
        result.ok = tick.ok;
        if (tick.sounds + tick.callbacks != 0U) ram.cycles = 0U;    // those do not count theirs
        result.resume_actor_a6 = c.a6;
        return true;
    }
    if (c.pc == 0x077F98U || c.pc == 0x078186U) {
        result.known = true;
        result.resume_actor_a6 = c.a6;
        if (c.pc == 0x078186U) {
            const auto registered = register_combat_actor_hurtboxes_in_work_ram(ram, p1, c.a6);
            result.ok = registered.valid && !registered.trapped;
        } else {
            const auto hit = dispatch_combat_actor_attack_in_work_ram(ram, p1, p2, c.a6, c.a0);
            result.ok = hit.valid && !hit.trapped && apply_combat_score_handoffs_in_work_ram(ram, p1, hit);
        }
        return true;
    }
    if (c.pc == 0x086098U || c.pc == 0x08617CU) {
        const auto taken = c.pc == 0x086098U ? allocate_actor_palette_slot_in_work_ram(ram, c.a6, static_cast<std::uint16_t>(c.d[0]),
            static_cast<std::uint8_t>(c.d[1])) : ActorPaletteSlotAllocationResult{};
        result.known = true;
        result.ok = c.pc == 0x086098U ? taken.valid && !taken.trapped : release_actor_palette_slots_in_work_ram(ram, c.a6).valid;
        result.resume_actor_a6 = c.a6;
        return true;
    }
    if (c.pc == 0x0022E4U || c.pc == 0x00234EU || c.pc == 0x0023BAU || c.pc == 0x002EDAU) {
        result.known = true;
        result.resume_actor_a6 = c.a6;
        if (c.pc == 0x0022E4U) result.ok = allocate_object_in_work_ram(ram, c.d[0], c.d[7], c.a0, c.a6).has_value();
        else if (c.pc == 0x002EDAU) result.ok = refresh_motion_in_work_ram(ram, c.a0).has_value();
        else if (c.pc == 0x00234EU) {
            const auto freed = unlink_and_free_object_in_work_ram(ram, c.a6);
            result.ok = freed.valid;
            result.resume_actor_a6 = freed.final_actor_a6;
        } else {
            const auto freed = free_object_descendants_in_work_ram(ram, c.a6);
            result.ok = freed.valid;
            result.resume_actor_a6 = freed.final_actor_a6;
        }
        return true;
    }
    if (c.pc == 0x07EC2CU || c.pc == 0x07F9C4U || c.pc == 0x0845AEU || c.pc == 0x09AC50U) {     // what the root and the VBlank interrupt send to the video chip
        const auto vram = [&](std::uint16_t address, std::uint16_t value) {
            result.lspc_writes.push_back({0x3C0000U, address});
            result.lspc_writes.push_back({0x3C0002U, value});
        };
        const auto submit = [&](const auto& sprites) {
            for (const auto& write : sprites.vram_writes) vram(write.address, write.value);
            return sprites.valid;
        };
        result.known = result.ok = true;
        result.resume_actor_a6 = c.a6;
        if (c.pc == 0x07EC2CU) result.ok = submit(sort_and_stage_lspc_sprites_in_work_ram(ram, p2, static_cast<std::uint8_t>(c.d[5])));
        else if (c.pc == 0x07F9C4U) result.ok = submit(flush_lspc_sprites_vblank_in_work_ram(ram, p2, static_cast<std::uint8_t>(c.d[5])));
        else if (c.pc == 0x09AC50U) (void)emit_stage_layers_lspc_in_work_ram(ram, vram);
        else {
            // The colours that it sends: those that come out alike whatever the video chip held.
            const auto banks = std::make_unique<NeoGeoPaletteBanks>(), other = std::make_unique<NeoGeoPaletteBanks>();
            const auto again = std::make_unique<CartridgeRam>(ram);
            other->bank0.fill(0xFFFFU);
            other->bank1.fill(0xFFFFU);
            (void)flush_palette_vblank_in_work_ram(*again, *other);
            (void)flush_palette_vblank_in_work_ram(ram, *banks);
            for (std::uint32_t at = 0U; at < 2U * kPaletteRamWordCount; ++at) {
                const auto word = [&](const NeoGeoPaletteBanks& from) {
                    return at < kPaletteRamWordCount ? from.bank0[at] : from.bank1[at - kPaletteRamWordCount];
                };
                if (word(*banks) == word(*other)) result.lspc_writes.push_back({0x400000U + 2U * at, word(*banks)});
            }
            result.lspc_writes.push_back({0x3A000FU, banks->active_bank});
        }
        return true;
    }
    if (c.pc == 0x077BA8U || c.pc == 0x0906A4U || c.pc == 0x05D974U) {
        result.known = true;
        result.ok = c.pc == 0x05D974U ? tick_player_hud_state_in_work_ram(ram, p1) : c.pc == 0x077BA8U ? tick_combat_system_frame_in_work_ram(ram).valid : count_actor_categories_in_work_ram(ram, c.a6).has_value();
        result.resume_actor_a6 = c.a6;
        return true;
    }
    {
        CampaignActor actor{ram, p1, p2, c.a6, {}, result};
        const auto low = [&](int n) { return static_cast<std::uint16_t>(c.d[n]); };
        result.known = true;
        result.resume_actor_a6 = c.a6;
        switch (c.pc) {
        case 0x0022D4U: actor.f_0022D4(c.a0); break;
        case 0x010DECU: {
            const auto path = actor.lng(0x98U);
            actor.f_010DEC();
            constexpr std::array<std::uint32_t, 10> kSize{2U, 4U, 6U, 4U, 0U, 8U, 6U, 4U, 6U, 4U};
            for (std::uint32_t at = path, steps = 0U; at != actor.lng(0x98U) && steps < 100U; ++steps) {
                const auto command = actor.r8(at);
                if (command >= 8U) {                    // a call or a sound on the way: those do not count theirs
                    ram.cycles = 0U;
                    break;
                }
                at = command == 4U ? actor.r32(at + 2U) : at + kSize[command];
            }
            break;
        }
        case 0x0A12BAU: actor.f_0A12BA(low(0)); break;
        case 0x0030B2U: actor.offscreen(c.a0); break;
        case 0x003170U: actor.offscreen(c.a0, false); break;
        case 0x0032A8U: actor.f_0032A8(static_cast<std::uint8_t>(c.d[0])); break;
        case 0x003400U: actor.f_003400(); break;
        case 0x003462U: actor.f_003462(0U, 0U, c.a0); break;
        case 0x078678U: actor.f_078678(low(0), low(1)); break;
        case 0x08C6B6U: actor.f_08C6B6(); break;
        case 0x08C848U: actor.f_08C848(low(0), low(2), low(3)); break;
        case 0x08FC02U: actor.f_08FC02(0U); break;
        case 0x092882U: actor.f_092882(c.a0); break;
        case 0x09F1BCU: actor.f_09F1BC(low(0)); break;
        default: result.known = false;
        }
        result.ok = result.known && actor.ok;
        if (result.known) return true;
    }
    if (c.pc == 0x096F36U) {
        StageLayerRamContext context{ram, p1, p2, [&](std::uint32_t address, std::uint16_t data) { result.lspc_writes.push_back({address, data}); }};
        result.known = true;
        result.ok = update_stage_layer_scroll_in_work_ram(context, c.a0);
        result.resume_actor_a6 = c.a6;
        return true;
    }
    const auto word = [&](int n) { return static_cast<std::uint16_t>(c.d[n]); };
    detail::Terrain t(ram, p1, p2, c.a6);
    switch (c.pc) {
    case 0x099D0EU: t.stand(); break;
    case 0x099D50U: t.drop(); break;
    case 0x099D6AU: t.collide(); break;
    case 0x099D74U: t.collide_on_screen(); break;
    case 0x099EE2U: t.slide(); break;
    case 0x099EECU: t.slide_on_screen(); break;
    case 0x09A01CU: t.snap(false); break;
    case 0x09A062U: t.snap(true); break;
    case 0x09A06AU: t.floor_beside(word(0)); break;
    case 0x09A11CU: t.ledge(word(0)); break;
    case 0x09A18EU: t.between(word(0), word(1), word(2), word(3)); break;
    case 0x09A1D2U: t.wall_beside(word(0), word(1)); break;
    case 0x09A21EU: t.floor_below(word(0)); break;
    case 0x09A28CU: t.d2 = c.d[2]; t.d3 = c.d[3]; t.occupied_at(word(0), word(1)); break;
    case 0x09A2C4U: t.place_child(c.a0, static_cast<std::uint8_t>(c.d[0]), word(2), word(3)); break;
    case 0x09A446U: t.vehicle(c.a0, false, true); break;
    case 0x09A45AU: t.vehicle(c.a0, false, false); break;
    case 0x09A474U: t.vehicle(c.a0, true, true); break;
    case 0x09A488U: t.vehicle(c.a0, true, false); break;
    default: return false;
    }
    result.known = true;
    result.ok = t.ok;
    result.resume_actor_a6 = c.a6;
    return true;
}

NativeActorDispatchResult dispatch(CartridgeRam& ram, const Case& c) {
    if (NativeActorDispatchResult result{}; !c.state && run_shared(ram, c, result)) return result;
    NativeActorHost host{};
    host.bios_credits_d00034 = std::array<std::uint8_t, 2>{3U, 5U};
    return !c.state ? run_actor_callback_in_work_ram(ram, p1, p2, c.a6, c.pc, c.a0, host)
                      : dispatch_native_actor_in_work_ram(ram, p1, p2, c.a6, host);
}

int run(const char* path) {
    const auto cases = read_cases(path);
    auto ram = std::make_unique<CartridgeRam>(), before = std::make_unique<CartridgeRam>();
    std::string text;
    char buffer[32];
    for (const auto& [id, c] : cases) {
        load(*ram, c);
        *before = *ram;
        const auto result = dispatch(*ram, c);
        text = id + (!result.known ? " 2 " : !result.ok ? " 1 " : " 0 ");
        std::snprintf(buffer, sizeof buffer, "%x %u changed", result.resume_actor_a6, ram->cycles);
        text += buffer;
        for (std::size_t at = 0U; at < 0x10000U; ++at) {
            const auto now = *(ram->bytes.begin() + at);
            if (now == *(before->bytes.begin() + at) || (at >= 0xF100U && at < 0xF300U)) continue;
            std::snprintf(buffer, sizeof buffer, " %zx=%x", at, now);
            text += buffer;
        }
        text += " vram";
        std::uint32_t address = 0U, step = 1U;
        for (const auto& write : result.lspc_writes) {
            if (write.address == 0x3C0000U) address = write.data;
            else if (write.address == 0x3C0004U) step = write.data;
            else if (write.address >= 0x400000U || write.address == 0x3A000FU) {
                std::snprintf(buffer, sizeof buffer, " c%x=%x", write.address, write.data);
                text += buffer;
            }
            else if (write.address == 0x3C0002U) {
                std::snprintf(buffer, sizeof buffer, " %x=%x", address, write.data);
                text += buffer;
                address = (address + step) & 0xFFFFU;
            }
        }
        std::cout << text << '\n';
    }
    return EXIT_SUCCESS;
}

}  // namespace

#if defined(MSLUG_SEARCH)
#include <intrin.h>
#include <malloc.h>
#include <windows.h>

namespace mslug2::recomp::traced {
bool used[0x10000];
std::uint16_t order[0x10000];
std::size_t count = 0U;
void stray(std::size_t at);
std::uint8_t* touch(std::uint8_t* bytes, std::size_t at) {
    if (at >= 0x100000U) stray(at);     // not even one of the mirrors of work RAM up to 0x1FFFFF
    at &= 0xFFFFU;
    if (!used[at]) {
        used[at] = true;
        order[count++] = static_cast<std::uint16_t>(at);
    }
    return bytes + at;
}
static void clear() {
    while (count > 0U) used[order[--count]] = false;
}
}  // namespace mslug2::recomp::traced

namespace {

constexpr DWORD kTooLong = 0xE0001234U, kStray = 0xE0001235U;
constexpr std::size_t kSites = std::size_t{1} << 20U;

std::uint8_t* counters = nullptr;
std::size_t counter_count = 0U;
bool watching = false;
std::uint32_t steps = 0U;
std::uintptr_t stack_top = 0U;
std::uint32_t running = 0U;

struct Comparison {
    std::uint64_t a, b;
    std::uint8_t size;
    bool operator<(const Comparison& other) const { return std::tie(a, b, size) < std::tie(other.a, other.b, other.size); }
    bool operator==(const Comparison& other) const = default;
};
std::vector<Comparison> comparisons;
std::vector<std::uint8_t> known_edges, known_outcomes(kSites * 3U);     // an outcome: a comparison came out <, = or >
std::vector<std::uint32_t> outcomes;

// "each": what one state or callback did says nothing about the next. A step counts as known for the routine that did it, so that
// the shared parts (an actor that could not be created, a player who is gone) are tried from every place that uses them.
bool each = false;
constexpr bool keep_pointers = true;    // what looks like a pointer into work RAM stays one, or becomes 0
std::size_t my_part = 0U, all_parts = 1U;
std::map<std::uint32_t, std::vector<std::uint8_t>> known_by_routine;
bool mine(const Case& c) { return !each || (c.pc >> 1U) % all_parts == my_part; }

}  // namespace

namespace {

const Case* current = nullptr;

// One line for the first case of every routine in which translated code reaches outside the machine's memory.
void report_outside(const char* what, std::uint64_t where) {
    static std::vector<std::uint32_t> known;
    if (current == nullptr || std::find(known.begin(), known.end(), running) != known.end()) return;
    known.push_back(running);
    std::fprintf(stderr, "%s %llx in routine %x: %x %x ", what, static_cast<unsigned long long>(where), running, current->pc, current->a6);
    if (current->state) std::fprintf(stderr, "- ");
    else std::fprintf(stderr, "%x ", current->a0);
    std::fprintf(stderr, "%s", image_names[current->image].c_str());
    if (current->changes.size() > 60U) std::fprintf(stderr, " (%zu changes)", current->changes.size());
    else for (const auto& [at, value] : current->changes) std::fprintf(stderr, " %x=%x", at, value);
    std::fprintf(stderr, "\n");
    std::fflush(stderr);
}

}  // namespace

// Translated code that uses a pointer as one into work RAM without having looked at it: the original would have read the ROM.
void mslug2::recomp::traced::stray(std::size_t at) {
    if (!watching) return;
    report_outside("stray", (at + 0x100000U) & 0xFFFFFFFFU);
    RaiseException(kStray, 0U, 0U, nullptr);
}

namespace {

void compared(void* site, std::uint64_t a, std::uint64_t b, std::uint8_t size) {
    if (!watching) return;
    // Endless loops, and routines that call themselves without end.
    if (++steps > 400000U || stack_top - reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress()) > 0x400000U)
        RaiseException(kTooLong, 0U, 0U, nullptr);
    if (comparisons.size() < 6000U) comparisons.push_back({a, b, size});
    const auto address = reinterpret_cast<std::uintptr_t>(site);
    const auto slot = static_cast<std::uint32_t>((address ^ address >> 20U) % kSites) * 3U + (a < b ? 0U : a == b ? 1U : 2U);
    if (!known_outcomes[slot] && outcomes.size() < 4096U) outcomes.push_back(slot);
}

// Whether play could hold these numbers. The code must agree with the original for numbers it can meet; with speeds of thousands
// of pixels or pointers into nowhere both sides fail, each in its own way. The common part of an actor is meant here, and the
// places of the scenery layers.
bool plausible(const CartridgeRam& ram, const Case& c) {
    const auto* const bytes = ram.bytes.data();
    const auto word = [&](std::size_t at) { return static_cast<std::int16_t>(bytes[at] << 8U | bytes[at + 1U]); };
    const auto beyond = [&](std::size_t at, int limit) { return static_cast<std::uint16_t>(word(at & ~std::size_t{1U})) > limit; };
    const auto number = [&](std::size_t at) {
        return static_cast<std::uint32_t>(bytes[at]) << 24U | bytes[at + 1U] << 16U | bytes[at + 2U] << 8U | bytes[at + 3U];
    };
    constexpr std::size_t first_actor = 0x114CU, last_actor = 0x5A00U, actor_size = 0xA8U;
    for (const auto& [changed, value] : c.changes) {
        const std::size_t at = changed;
        for (std::size_t from = at < 3U ? 0U : (at - 2U) & ~std::size_t{1U}; keep_pointers && from <= at; from += 2U) {
            if (images[c.image][from] == 0U && images[c.image][from + 1U] == 0x10U && number(from) >> 16U != 0x10U && number(from) != 0U) return false;
        }
        if (at >= 0xC360U && at < 0xC364U) return false;                                    // the terrain table
        if (at == 0x14U || at == 0x15U) return false;                                       // the P2 bank
        if (at >= 0x6386U && at < 0x6406U) return false;                                    // players in reach: actors
        if (at >= 0x5ACCU && at < 0x5AD0U) return false;                                    // the list of free actors
        if ((at == 0x5AD0U || at == 0x5AD1U) && word(0x5AD0U) > (images[c.image][0x5AD0U] << 8U | images[c.image][0x5AD1U])) return false;  // their count
        if ((at == 0x5FDAU || at == 0x5FDBU || at == 0x6330U || at == 0x6331U) && (beyond(at, 0x300) || word(at & ~std::size_t{1U}) % 4 != 0)) return false;   // hurt boxes
        if (at >= 0x5AF8U && at < 0x5AFCU && beyond(at, 0x1F)) return false;      // places in the sound ring
        if (at >= 0xE77EU && at < 0xE786U && at % 4U >= 2U && (word(at & ~std::size_t{1U}) < -0x100 || word(at & ~std::size_t{1U}) > 0x4000)) return false;    // camera
        if (at == 0x7C2AU || at == 0x7C2BU || at == 0x9200U || at == 0x9201U || at == 0x7828U || at == 0x7829U || at == 0x8DFEU || at == 0x8DFFU) {
            const bool places = (at & ~std::size_t{1U}) == 0x7828U || (at & ~std::size_t{1U}) == 0x8DFEU;
            if (beyond(at, places ? 0x11CF : 0x3FF) || word(at & ~std::size_t{1U}) % 4 != 0) return false;  // full lists leave the wrong P2 bank
        }
        if ((at >= 0xC538U && at < 0xC580U) || (at >= 0xD5BEU && at < 0xD606U)) {           // two of the layers
            const auto place = at - (at < 0xD000U ? 0xC538U : 0xD5BEU);
            if (place >= 0x2CU && place < 0x30U) return false;
            if (place < 0x28U && place % 4U < 2U && (word(at & ~std::size_t{1U}) < -0x40 || word(at & ~std::size_t{1U}) > 0x2000)) return false;
        }
        if (at < first_actor || at >= last_actor) continue;
        const auto field = (at - first_actor) % actor_size, actor = at - field;
        const auto whole = number(actor + (field & ~std::size_t{3U}));
        const bool other_actor = whole >= 0x100000U + first_actor && whole < 0x100000U + last_actor
                              && (whole - 0x100000U - first_actor) % actor_size == 0U;
        if (field >= 0x04U && field < 0x0CU) return false;                                  // neighbours in the list
        if (field >= 0x0CU && field < 0x10U && !other_actor) return false;                  // parent
        if (field >= 0x38U && field < 0x3CU && whole != 0U && !other_actor) return false;   // the frame it moves with
        if (((field >= 0x20U && field < 0x24U) || (field >= 0x50U && field < 0x58U)) && whole != 0U) return false;     // tables
        if ((field >= 0x28U && field < 0x30U) || (field >= 0x3CU && field < 0x44U)) {
            const auto place = word(actor + (field & ~std::size_t{3U}));
            if (place < -0x300 || place > 0x700) return false;
        }
        if (field >= 0x30U && field < 0x38U) {
            const auto speed = word(actor + (field & ~std::size_t{3U}));
            if (speed < -0x40 || speed > 0x40) return false;
        }
    }
    return true;
}

struct Outcome {
    bool ok = false, news = false;
};

bool guarded(CartridgeRam& ram, const Case& c, bool& ok) {
    static bool overflowed;
    __try {
        const auto run_it = [&] { ok = dispatch(ram, c).ok; };
        current = &c;
        run_it();
        return true;
    } __except (overflowed = GetExceptionCode() == EXCEPTION_STACK_OVERFLOW, EXCEPTION_EXECUTE_HANDLER) {
        if (overflowed) _resetstkoflw();
        return false;
    }
}

// `keep`: what this run was the first to do counts as known from now on.
Outcome attempt_loaded(CartridgeRam& ram, const Case& c);
Outcome attempt(CartridgeRam& ram, const Case& c) {
    load(ram, c);
    return plausible(ram, c) ? attempt_loaded(ram, c) : Outcome{};
}
Outcome attempt_loaded(CartridgeRam& ram, const Case& c) {
    std::fill_n(counters, counter_count, std::uint8_t{0U});
    comparisons.clear();
    outcomes.clear();
    traced::clear();
    steps = 0U;
    stack_top = reinterpret_cast<std::uintptr_t>(_AddressOfReturnAddress());
    running = c.pc;
    bool ok = false;
    watching = true;
    const bool returned = guarded(ram, c, ok);
    watching = false;
    Outcome out{returned && ok, false};
    if (!out.ok || !mine(c)) return out;
    auto& known = each ? known_by_routine[c.pc] : known_edges;
    if (known.empty()) known.assign(counter_count, 0U);
    const auto words = counter_count / 8U;
    const auto* const now = reinterpret_cast<const std::uint64_t*>(counters);
    for (std::size_t word = 0U; word < words; ++word) {
        if (now[word] == 0U) continue;
        for (std::size_t at = word * 8U; at < word * 8U + 8U; ++at) {
            if (counters[at] != 0U && !known[at]) known[at] = 1U, out.news = true;
        }
    }
    for (const auto slot : outcomes) {
        if (!known_outcomes[slot]) known_outcomes[slot] = 1U, out.news = true;
    }
    return out;
}

// Not the stack page, nor what belongs to the system ROM but for what the game reads there: the machine and its country, the operator's
// settings, the mode of play (0x10FD80..0x10FDB7) and the developers' byte 0x10FE80.
bool may_change(std::size_t at) { return at < 0xF100U || (at >= 0xFD80U && at < 0xFDB8U) || at == 0xFE80U || at == 0xFEF8U; }

void set(Case& c, std::size_t at, std::uint8_t value) {
    if (!may_change(at) || (c.state && at - (c.a6 & 0xFFFFU) < 4U)) return;      // the actor's handler is the case's PC
    for (auto& [known, old] : c.changes) {
        if (known == at) {
            old = value;
            return;
        }
    }
    c.changes.emplace_back(static_cast<std::uint16_t>(at), value);
}

void set_number(Case& c, std::size_t at, std::uint64_t value, unsigned bytes) {
    for (unsigned i = 0U; i < bytes; ++i) set(c, at + i, static_cast<std::uint8_t>(value >> (8U * (bytes - 1U - i))));
}

struct Change {
    std::uint16_t at;
    std::uint8_t bytes;
    std::uint32_t value;
};

LONG CALLBACK report_exception(EXCEPTION_POINTERS* info) {
    static int reported = 0;
    const auto& record = *info->ExceptionRecord;
    if (watching && record.ExceptionCode == EXCEPTION_ACCESS_VIOLATION) {
        report_outside("access violation at", reinterpret_cast<std::uint64_t>(record.ExceptionAddress) -
                                                  reinterpret_cast<std::uint64_t>(GetModuleHandleW(nullptr)));
    }
    if ((!watching || record.ExceptionCode == EXCEPTION_STACK_OVERFLOW) && reported++ < 4) {
        std::fprintf(stderr, "exception %lx at %llx (%s), stack %llx, routine %x\n", record.ExceptionCode,
                     reinterpret_cast<unsigned long long>(record.ExceptionAddress) - reinterpret_cast<unsigned long long>(GetModuleHandleW(nullptr)),
                     watching ? "in a routine" : "in the search", static_cast<unsigned long long>(stack_top - info->ContextRecord->Rsp), running);
        std::fflush(stderr);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

int search(const char* path, double seconds, std::size_t part, std::size_t parts, unsigned per_routine, unsigned seed) {
    AddVectoredExceptionHandler(1, report_exception);
    const auto start = std::chrono::steady_clock::now();
    const auto elapsed = [&] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(); };
    std::vector<Case> queue;
    my_part = part;
    all_parts = parts;
    auto ram = std::make_unique<CartridgeRam>();
    {   // What the cases do by themselves is known. Those named x... are at a branch that is still missing: start from them.
        const auto all = read_cases(path);
        const bool aimed = std::any_of(all.begin(), all.end(), [](const auto& c) { return c.first[0] == 'x'; });
        std::size_t wanted = 0U;
        for (const auto& [id, c] : all) {
            if (!mine(c)) continue;
            (void)attempt(*ram, c);
            if (each || ((!aimed || id[0] == 'x') && wanted++ % parts == part)) queue.push_back(c);
        }
    }
    std::mt19937 random(static_cast<unsigned>(part + 1U) + seed * 1000U);
    std::uint64_t attempts = 0U;
    std::size_t kept = 0U;
    const auto keep = [&](const Case& c) {
        queue.push_back(c);
        ++kept;
        std::printf("s%zu_%zu %x %x ", part, kept, c.pc, c.a6);
        if (c.state) std::printf("-");
        else std::printf("%x", c.a0);
        std::printf(" %s", image_names[c.image].c_str());
        for (const auto& [at, value] : c.changes) std::printf(" %x=%x", at, value);
        std::printf("\n");
        std::fflush(stdout);
    };
    const auto bases = queue.size();
    // The changes worth trying after a run: those that turn one of its comparisons round, then single bits and extremes.
    std::vector<Change> turns;
    const auto collect = [&] {
        turns.clear();
        std::sort(comparisons.begin(), comparisons.end());
        comparisons.erase(std::unique(comparisons.begin(), comparisons.end()), comparisons.end());
        const auto byte = [&](std::size_t at) { return *(ram->bytes.begin() + at); };
        const auto value_at = [&](std::size_t at, unsigned bytes) {
            std::uint32_t value = 0U;
            for (unsigned i = 0U; i < bytes; ++i) value = value << 8U | byte(at + i);
            return value;
        };
        std::map<std::uint32_t, std::vector<std::uint16_t>> by_value[3];
        for (std::size_t i = 0U; i < traced::count; ++i) {
            const auto at = traced::order[i];
            if (!may_change(at)) continue;
            by_value[0][byte(at)].push_back(at);
            if (at % 2U == 0U && at < 0xFFF0U) {
                by_value[1][value_at(at, 2U)].push_back(at);
                by_value[2][value_at(at, 4U)].push_back(at);
            }
        }
        for (const auto& c : comparisons) {
            for (const auto& [from, to] : {std::pair{c.a, c.b}, std::pair{c.b, c.a}}) {
                for (unsigned kind = 0U; kind < 3U; ++kind) {
                    const unsigned bytes = 1U << kind;
                    const auto mask = kind == 2U ? 0xFFFFFFFFU : (1U << (8U * bytes)) - 1U;
                    const auto wide = static_cast<std::uint32_t>(from);
                    const auto narrow = wide & mask;
                    // The comparison may be wider than the field: zero or sign extended.
                    if (wide != narrow && wide != (narrow | ~mask)) continue;
                    const auto found = by_value[kind].find(narrow);
                    if (found == by_value[kind].end() || found->second.size() > 12U) continue;
                    for (const auto at : found->second) {
                        for (const int by : {0, 1, -1})
                            turns.push_back({at, static_cast<std::uint8_t>(bytes), (static_cast<std::uint32_t>(to) + static_cast<std::uint32_t>(by)) & mask});
                    }
                }
            }
        }
    };
    std::vector<std::uint16_t> read;
    double limit = seconds;
    const auto change_some = [&](Case& c, unsigned n, const std::vector<Change>& wanted, const std::vector<std::uint16_t>& offsets) {
        for (; n > 0U; --n) {
            if (!wanted.empty() && random() % 3U != 0U) {
                const auto& change = wanted[random() % wanted.size()];
                set_number(c, change.at, change.value, change.bytes);
            } else {
                const auto at = offsets[random() % offsets.size()];
                set(c, at, static_cast<std::uint8_t>(random() % 3U == 0U ? random() % 8U : random()));
            }
        }
    };
    const auto explore = [&](const Case& from, unsigned rounds, bool every_bit) {
        if (!attempt(*ram, from).ok) return;
        ++attempts;
        load(*ram, from);       // the values as they were read, not as the run left them
        collect();
        read.assign(traced::order, traced::order + traced::count);
        auto wanted = turns;
        auto offsets = read;
        if (each) {     // there may be no time for all of them
            std::shuffle(wanted.begin(), wanted.end(), random);
            std::shuffle(offsets.begin(), offsets.end(), random);
        }
        const auto check = [&](const Case& c) {
            ++attempts;
            if (attempt(*ram, c).news) keep(c);
        };
        for (std::size_t i = 0U; i < wanted.size() && i < 3000U && elapsed() < limit; ++i) {
            Case c = from;
            set_number(c, wanted[i].at, wanted[i].value, wanted[i].bytes);
            check(c);
        }
        if (every_bit) {
            for (std::size_t i = 0U; i < offsets.size() && i < 500U && elapsed() < limit; ++i) {
                if (!may_change(offsets[i])) continue;
                const auto old = images[from.image][offsets[i]];
                for (const unsigned value : {old ^ 1U, old ^ 2U, old ^ 4U, old ^ 8U, old ^ 16U, old ^ 32U, old ^ 64U, old ^ 128U, 0U, 1U, 0x7FU, 0xFFU}) {
                    Case c = from;
                    set(c, offsets[i], static_cast<std::uint8_t>(value));
                    check(c);
                }
            }
        }
        if (offsets.empty()) return;
        for (unsigned i = 0U; i < rounds && elapsed() < limit; ++i) {
            Case c = from;
            change_some(c, 1U + random() % 4U, wanted, offsets);
            check(c);
        }
    };
    // Let the actor live on by itself: animations end, timers run out. Its lists of sprites are emptied before every step.
    auto before = std::make_unique<CartridgeRam>();
    const auto live_on = [&](Case c, unsigned limit) {
        if (!c.state) return;
        load(*before, c);
        for (unsigned i = 0U; i < limit; ++i) {
            const auto& image = images[c.image];
            auto* const bytes = before->bytes.data();
            std::copy(image.begin() + 0x6658, image.begin() + 0x9204, bytes + 0x6658);
            std::copy(image.begin() + 0xF000, image.end(), bytes + 0xF000);
            const auto actor = c.a6 & 0xFFFFU;
            c.pc = static_cast<std::uint32_t>(bytes[actor]) << 24U | bytes[actor + 1U] << 16U | bytes[actor + 2U] << 8U | bytes[actor + 3U];
            if (c.pc == 0x214AU || c.pc == 0U) return;          // it has left the list
            *ram = *before;
            ++attempts;
            const auto out = attempt_loaded(*ram, c);
            if (!out.ok) return;
            if (out.news) {
                c.changes.clear();
                for (std::size_t at = 0U; at < 0xF000U; ++at)
                    if (bytes[at] != image[at]) c.changes.emplace_back(static_cast<std::uint16_t>(at), bytes[at]);
                if (c.changes.size() < 3000U) keep(c);
            }
            *before = *ram;
        }
    };
    std::size_t next = 0U, laps = 0U;
    if (per_routine > 0U) {
        std::map<std::uint32_t, std::vector<Case>> starts;
        for (const auto& c : queue) starts[c.pc].push_back(c);
        for (const auto& [pc, cases] : starts) {
            for (unsigned made = 0U, tries = 0U; made < per_routine && tries < per_routine * 20U;) {
                const auto& from = cases[random() % cases.size()];
                if (!attempt(*ram, from).ok) {
                    ++tries;
                    continue;
                }
                load(*ram, from);
                collect();
                read.assign(traced::order, traced::order + traced::count);
                if (read.empty()) break;
                for (unsigned i = 0U; i < 8U && made < per_routine; ++i, ++tries) {
                    Case c = from;
                    change_some(c, 1U + random() % (random() % 2U == 0U ? 4U : 16U), turns, read);
                    ++attempts;
                    if (attempt(*ram, c).ok) keep(c), ++made;
                }
            }
        }
        std::fprintf(stderr, "part %zu: %zu routines, %llu attempts, %zu cases\n", part, starts.size(), static_cast<unsigned long long>(attempts), kept);
        return EXIT_SUCCESS;
    }
    if (each) {     // the same time for every routine, and all of it for what this one can do
        std::map<std::uint32_t, std::vector<Case>> starts;
        for (const auto& c : queue) starts[c.pc].push_back(c);
        std::size_t left = starts.size();
        for (auto& [pc, cases] : starts) {
            limit = elapsed() + (seconds - elapsed()) / static_cast<double>(left--);
            std::shuffle(cases.begin(), cases.end(), random);
            queue.clear();
            bool first = true;
            for (std::size_t i = 0U; elapsed() < limit; ++i) {
                if (i >= cases.size() + queue.size()) i = 0U;
                const Case c = i < cases.size() ? cases[i] : queue[i - cases.size()];
                if (c.pc != pc) continue;
                explore(c, 200U, first);
                if (i % 4U == 0U && elapsed() < limit) live_on(c, 60U);
                first = false;
            }
        }
        std::size_t known = 0U;
        for (const auto& [pc, edges] : known_by_routine) known += static_cast<std::size_t>(std::count(edges.begin(), edges.end(), std::uint8_t{1U}));
        std::fprintf(stderr, "part %zu: %zu routines, %llu attempts, %zu cases kept, %zu edges counted by routine\n", part, starts.size(),
                     static_cast<unsigned long long>(attempts), kept, known);
        return EXIT_SUCCESS;
    }
    while (elapsed() < seconds) {
        if (next >= queue.size()) {
            next = 0U;
            ++laps;
        }
        const Case c = queue[next++];
        live_on(c, 400U);
        explore(c, laps == 0U ? 100U : 400U, laps == 0U);
        const auto wanted = turns;
        for (unsigned i = 0U; i < 12U && !wanted.empty(); ++i) {
            Case other = c;
            const auto& change = wanted[random() % wanted.size()];
            set_number(other, change.at, change.value, change.bytes);
            live_on(other, 80U);
        }
    }
    const auto edges = std::count(known_edges.begin(), known_edges.end(), std::uint8_t{1U});
    std::fprintf(stderr, "part %zu: %zu images, %llu attempts, %zu cases kept, %td of %zu native edges, %zu laps\n", part, bases,
                 static_cast<unsigned long long>(attempts), kept, edges, counter_count, laps);
    return EXIT_SUCCESS;
}

}  // namespace

extern "C" {
// Exported, because the library that knows where the counters are looks this name up when the program starts.
__declspec(dllexport) void __sanitizer_cov_8bit_counters_init(std::uint8_t* begin, std::uint8_t* end) {
    counters = begin;
    counter_count = static_cast<std::size_t>(end - begin) & ~std::size_t{7U};
}
__declspec(dllexport) void __sanitizer_cov_pcs_init(const std::uintptr_t*, const std::uintptr_t*) {}
void __sanitizer_cov_trace_cmp1(std::uint8_t a, std::uint8_t b) { compared(_ReturnAddress(), a, b, 1U); }
void __sanitizer_cov_trace_cmp2(std::uint16_t a, std::uint16_t b) { compared(_ReturnAddress(), a, b, 2U); }
void __sanitizer_cov_trace_cmp4(std::uint32_t a, std::uint32_t b) { compared(_ReturnAddress(), a, b, 4U); }
void __sanitizer_cov_trace_cmp8(std::uint64_t a, std::uint64_t b) { compared(_ReturnAddress(), a, b, 8U); }
void __sanitizer_cov_trace_const_cmp1(std::uint8_t a, std::uint8_t b) { compared(_ReturnAddress(), a, b, 1U); }
void __sanitizer_cov_trace_const_cmp2(std::uint16_t a, std::uint16_t b) { compared(_ReturnAddress(), a, b, 2U); }
void __sanitizer_cov_trace_const_cmp4(std::uint32_t a, std::uint32_t b) { compared(_ReturnAddress(), a, b, 4U); }
void __sanitizer_cov_trace_const_cmp8(std::uint64_t a, std::uint64_t b) { compared(_ReturnAddress(), a, b, 8U); }
void __sanitizer_cov_trace_switch(std::uint64_t value, std::uint64_t* values) {
    for (std::uint64_t i = 0U; i < values[0] && i < 40U; ++i) compared(reinterpret_cast<std::uint8_t*>(_ReturnAddress()) + i, values[2U + i], value, 4U);
}
}
#endif

int main(int argc, char** argv) {
    if (argc < 5) return EXIT_FAILURE;
    std::ios::sync_with_stdio(false);
    p1 = read_file(argv[2]);
    p2 = read_file(argv[3]);
    if (p1.size() != 0x100000U || p2.size() != 0x200000U) return EXIT_FAILURE;
    if (std::string(argv[1]) == "run") return run(argv[4]);
#if defined(MSLUG_SEARCH)
    each = argc == 9 && std::string(argv[8]) == "each";
    const auto number = [&](int at) { return static_cast<unsigned>(std::strtoul(argv[at], nullptr, 10)); };
    if (std::string(argv[1]) == "search" && argc >= 8) return search(argv[4], std::atof(argv[5]), number(6), number(7), 0U, 0U);
    if (std::string(argv[1]) == "random" && argc == 9) {
        each = true;
        return search(argv[4], 1e9, number(6), number(7), number(5), number(8));
    }
#endif
    return EXIT_FAILURE;
}
