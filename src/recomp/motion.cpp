#include "mslug2/recomp/diagnostics.h"
#include "terrain.h"
#include "mslug2/recomp/motion.h"
#include "mslug2/recomp/stage_data.h"
#include <bit>
#include <utility>
#include <vector>
#include <algorithm>
#include <array>
#include <span>
#include <memory>

namespace mslug2::recomp {

#if defined(MSLUG_DEV_DIAGNOSTICS)
namespace {
// Diagnostic trail of the solver's declines (source lines, in order), read by recomp_probe. A static store per
// decline; nothing else depends on it.
thread_local std::array<int, 16> g_decline_lines{};
thread_local std::size_t g_decline_count = 0U;
inline std::nullopt_t decline_at(int line, const char* reason = "Terrain operation rejected an input or nested result",
                                 std::source_location site = std::source_location::current()) noexcept {
    diagnostics::note("terrain", reason, site);
    if (g_decline_count < g_decline_lines.size()) g_decline_lines[g_decline_count] = line;
    ++g_decline_count;
    return std::nullopt;
}
}  // namespace

void reset_terrain_decline_trail() noexcept { g_decline_count = 0U; }
std::span<const int> terrain_decline_trail() noexcept {
    return std::span<const int>(g_decline_lines.data(), std::min<std::size_t>(g_decline_count, g_decline_lines.size()));
}

#else
void reset_terrain_decline_trail() noexcept {}
std::span<const int> terrain_decline_trail() noexcept { return {}; }
#define decline_at(...) std::nullopt
#endif

std::optional<GroundedProjection> project_grounded_speed(std::uint32_t speed,
    std::uint16_t orientation, std::span<const std::uint8_t> table) noexcept {
    const auto index = static_cast<std::size_t>(orientation >> 8) * 2;
    if (index + 0x82 > table.size()) return decline_at(__LINE__, "Ground projection table lacks the requested coefficients");
    const auto signed_word = [](std::uint16_t word) { return std::bit_cast<std::int16_t>(word); };
    const auto coefficient = [&](std::size_t offset) {
        return signed_word(static_cast<std::uint16_t>((static_cast<std::uint16_t>(table[offset]) << 8) | table[offset + 1]));
    };
    // ASR.L #8 followed by MULS.W uses the low 16 bits of the shifted speed.
    const auto factor = signed_word(static_cast<std::uint16_t>(speed >> 8));
    const auto horizontal = static_cast<std::int32_t>(factor) * coefficient(index);
    const auto vertical = static_cast<std::int32_t>(factor) * coefficient(index + 0x80);
    return GroundedProjection{static_cast<std::uint32_t>(vertical), static_cast<std::uint32_t>(horizontal)};
}

std::array<std::uint8_t, 2> disable_terrain_bounds() noexcept { return {0, 0}; }

std::optional<TerrainBoundsSetup> setup_terrain_bounds(std::uint32_t actor,
    std::optional<std::uint8_t> classification, const std::array<TerrainBoundsSource, 3>& sources) noexcept {
    std::size_t index = 0;
    if (actor == 0x10153cU) index = 1;
    else if (actor != 0x101494U) {
        if (!classification) return decline_at(__LINE__);
        index = (*classification & 0x80U) != 0 ? 2 : *classification != 0 ? 1 : 0;
    }
    return TerrainBoundsSetup{0, 0xff, sources[index]};
}

std::uint8_t classify_terrain_actor(std::uint32_t actor, std::uint16_t first, std::uint16_t second) noexcept {
    const auto actor_word = static_cast<std::uint16_t>(actor);
    return actor_word == first ? 0 : actor_word == second ? 1 : 0xff;
}

TerrainBoundsSetup setup_terrain_bounds_for_actor(std::uint32_t actor, std::uint16_t first,
    std::uint16_t second, const std::array<TerrainBoundsSource, 3>& sources) noexcept {
    return *setup_terrain_bounds(actor, classify_terrain_actor(actor, first, second), sources);
}
namespace {
constexpr std::uint64_t kTerrainAddressLimit = 0x100000000ULL;

bool valid_terrain_ranges(std::span<const TerrainDataRange> ranges) noexcept {
    for (std::size_t i = 0; i < ranges.size(); ++i) {
        const auto begin = static_cast<std::uint64_t>(ranges[i].address);
        if (ranges[i].bytes.size() > kTerrainAddressLimit - begin) return false;
        const auto end = begin + ranges[i].bytes.size();
        if (ranges[i].bytes.empty()) continue;
        for (std::size_t j = 0; j < i; ++j) {
            if (ranges[j].bytes.empty()) continue;
            const auto other_begin = static_cast<std::uint64_t>(ranges[j].address);
            const auto other_end = other_begin + ranges[j].bytes.size();
            if (begin < other_end && other_begin < end) return false;
        }
    }
    return true;
}

bool read_terrain_bytes(std::span<const TerrainDataRange> ranges, std::uint64_t address,
                        std::span<std::uint8_t> output) noexcept {
    if (address > kTerrainAddressLimit || output.size() > kTerrainAddressLimit - address) return false;
    for (std::size_t i = 0; i < output.size(); ++i) {
        const auto current = address + i;
        bool found = false;
        for (const auto& range : ranges) {
            const auto begin = static_cast<std::uint64_t>(range.address);
            if (current >= begin && current - begin < range.bytes.size()) {
                output[i] = range.bytes[static_cast<std::size_t>(current - begin)];
                found = true;
                break;
            }
        }
        if (!found) return false;
    }
    return true;
}

std::optional<std::uint32_t> read_terrain_word32(std::span<const TerrainDataRange> ranges,
                                                std::uint64_t address) noexcept {
    std::array<std::uint8_t, 4> bytes{};
    if (!read_terrain_bytes(ranges, address, bytes)) return decline_at(__LINE__);
    return (static_cast<std::uint32_t>(bytes[0]) << 24) | (static_cast<std::uint32_t>(bytes[1]) << 16) |
        (static_cast<std::uint32_t>(bytes[2]) << 8) | bytes[3];
}
} // namespace

TerrainSweepBounds terrain_sweep_bounds(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::optional<MotionReference> reference) noexcept {
    auto end_x = x + dx;
    auto end_y = y + dy;
    if (reference) {
        x += reference->previous_x;
        y += reference->previous_y;
        end_x += reference->current_x;
        end_y += reference->current_y;
    }
    if ((end_x ^ 0x80000000U) < (x ^ 0x80000000U)) std::swap(x, end_x);
    if ((end_y ^ 0x80000000U) < (y ^ 0x80000000U)) std::swap(y, end_y);
    return {x, y, end_x, end_y};
}

bool terrain_candidate_overlaps(TerrainSweepBounds sweep, MotionReference object,
    std::array<std::uint8_t, 4> descriptor) noexcept {
    const auto signed_less = [](std::uint32_t a, std::uint32_t b) {
        return (a ^ 0x80000000U) < (b ^ 0x80000000U);
    };
    const auto offset = [](std::uint8_t value) {
        const auto signed_value = value < 0x80U ? static_cast<int>(value) : static_cast<int>(value) - 0x100;
        return static_cast<std::uint32_t>(signed_value * 0x80000);
    };
    auto min_x = object.current_x + offset(descriptor[0]);
    auto min_y = object.current_y + offset(descriptor[1]);
    auto max_x = object.previous_x + offset(descriptor[0]);
    auto max_y = object.previous_y + offset(descriptor[1]);
    if (signed_less(max_x, min_x)) std::swap(min_x, max_x);
    if (signed_less(max_y, min_y)) std::swap(min_y, max_y);
    if (signed_less(sweep.max_x, min_x) || signed_less(sweep.max_y, min_y)) return false;
    max_x += static_cast<std::uint32_t>(descriptor[2]) << 19;
    const auto rows = static_cast<std::uint8_t>(static_cast<unsigned>(descriptor[3]) + 1U);
    max_y += static_cast<std::uint32_t>(rows) << 19;
    return signed_less(sweep.min_x, max_x) && signed_less(sweep.min_y, max_y);
}

TerrainCandidateSelection select_terrain_candidate(std::uint16_t start_index, std::uint8_t actor_slot,
    std::uint32_t actor_reference, TerrainSweepBounds sweep,
    const std::array<TerrainCandidate, 8>& candidates) noexcept {
    for (auto index = start_index; index < candidates.size(); ++index) {
        const auto& candidate = candidates[index];
        if (index == actor_slot || !candidate.descriptor) continue;
        bool related = false;
        for (const auto ancestor : candidate.ancestors) {
            if (ancestor == 0) break;
            if (ancestor == actor_reference) { related = true; break; }
        }
        if (!related && terrain_candidate_overlaps(sweep, candidate.motion, *candidate.descriptor)) {
            return {static_cast<std::uint8_t>(index), static_cast<std::uint16_t>(index + 1U)};
        }
    }
    return {std::nullopt, static_cast<std::uint16_t>(start_index < candidates.size() ? candidates.size() : start_index)};
}

std::optional<TerrainCandidateHeader> read_terrain_candidate_header(std::span<const std::uint8_t> record) noexcept {
    if (record.size() < 0x2a) return decline_at(__LINE__);
    const auto read32 = [&](std::size_t offset) {
        return (static_cast<std::uint32_t>(record[offset]) << 24) |
            (static_cast<std::uint32_t>(record[offset+1]) << 16) |
            (static_cast<std::uint32_t>(record[offset+2]) << 8) | record[offset+3];
    };
    return TerrainCandidateHeader{read32(0x10), read32(0x26),
        {read32(0x14), read32(0x18), read32(0x1c), read32(0x20)}};
}

std::optional<TerrainCandidate> resolve_terrain_candidate(
    std::span<const TerrainDataRange> ranges, std::uint32_t record_address) noexcept {
    if (!valid_terrain_ranges(ranges)) return decline_at(__LINE__);
    std::array<std::uint8_t, 0x2a> record{};
    if (!read_terrain_bytes(ranges, record_address, record)) return decline_at(__LINE__);
    const auto header = read_terrain_candidate_header(record);
    if (!header) return decline_at(__LINE__);
    TerrainCandidate result{};
    result.motion = header->motion;
    if (header->metadata == 0) return result;
    std::array<std::uint8_t, 4> descriptor{};
    if (!read_terrain_bytes(ranges, header->metadata, descriptor)) return decline_at(__LINE__);
    result.descriptor = descriptor;
    auto parent = header->parent;
    for (std::size_t i = 0; i < result.ancestors.size() && parent != 0; ++i) {
        result.ancestors[i] = parent;
        if (i + 1 == result.ancestors.size()) break;
        const auto next = read_terrain_word32(ranges, static_cast<std::uint64_t>(parent) + 0x10U);
        if (!next) return decline_at(__LINE__);
        parent = *next;
    }
    return result;
}

std::optional<BuiltinTerrainLink> resolve_builtin_terrain_link(
    std::span<const TerrainDataRange> ranges, std::uint32_t object_address) noexcept {
    if (!valid_terrain_ranges(ranges)) return decline_at(__LINE__);
    const auto metadata = read_terrain_word32(ranges, static_cast<std::uint64_t>(object_address) + 0x2cU);
    if (!metadata) return decline_at(__LINE__);
    if (*metadata == 0) return BuiltinTerrainLink{0, 0};
    const auto target = read_terrain_word32(ranges, static_cast<std::uint64_t>(*metadata) + 4U);
    if (!target) return decline_at(__LINE__);
    return BuiltinTerrainLink{*metadata, *target};
}

TerrainIteratorState initialize_terrain_iterator() noexcept {
    return {kBuiltinTerrainListAddress, 0};
}

std::optional<BuiltinTerrainNext> next_builtin_terrain_object(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    std::uint32_t cursor) noexcept {
    if (table.size() < 12 || cursor < kBuiltinTerrainListAddress ||
        cursor > kBuiltinTerrainListAddress + 8 || ((cursor - kBuiltinTerrainListAddress) & 3U) != 0 ||
        table[8] != 0 || table[9] != 0 || table[10] != 0 || table[11] != 0) return decline_at(__LINE__);
    for (auto offset = cursor - kBuiltinTerrainListAddress; offset < 12; offset += 4) {
        const auto object = (static_cast<std::uint32_t>(table[offset]) << 24) |
            (static_cast<std::uint32_t>(table[offset+1]) << 16) |
            (static_cast<std::uint32_t>(table[offset+2]) << 8) | table[offset+3];
        if (object == 0) return BuiltinTerrainNext{0, 0, 0, kBuiltinTerrainListAddress + offset, true};
        const auto link = resolve_builtin_terrain_link(ranges, object);
        if (!link) return decline_at(__LINE__);
        if (link->metadata != 0 && link->target != 0)
            return BuiltinTerrainNext{object, link->metadata, link->target, kBuiltinTerrainListAddress + offset + 4, false};
    }
    return decline_at(__LINE__);
}

std::optional<TerrainCandidateSelection> select_terrain_candidate_from_ranges(
    std::span<const TerrainDataRange> ranges, std::uint32_t first_record_address,
    std::uint16_t start_index, std::uint8_t actor_slot, std::uint32_t actor_reference,
    TerrainSweepBounds sweep) noexcept {
    if (start_index >= 8) return TerrainCandidateSelection{std::nullopt, start_index};
    for (auto index = start_index; index < 8; ++index) {
        if (index == actor_slot) continue;
        const auto address = static_cast<std::uint64_t>(first_record_address) + static_cast<std::uint64_t>(index) * 0x2cU;
        if (address > 0xffffffffULL) return decline_at(__LINE__);
        const auto candidate = resolve_terrain_candidate(ranges, static_cast<std::uint32_t>(address));
        if (!candidate) return decline_at(__LINE__);
        std::array<TerrainCandidate, 8> one{};
        one[index] = *candidate;
        const auto selection = select_terrain_candidate(index, actor_slot, actor_reference, sweep, one);
        if (selection.slot) return selection;
    }
    return TerrainCandidateSelection{std::nullopt, 8};
}

std::optional<TerrainIteratorNext> next_terrain_object_from_ranges(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    std::uint32_t cursor, std::uint32_t first_dynamic_record, std::uint16_t dynamic_index,
    std::uint8_t actor_slot, std::uint32_t actor_reference, TerrainSweepBounds sweep) noexcept {
    const auto builtin = next_builtin_terrain_object(table, ranges, cursor);
    if (!builtin) return decline_at(__LINE__);
    if (!builtin->dynamic_fallback)
        return TerrainIteratorNext{builtin->object, builtin->next_cursor, dynamic_index, false};
    const auto dynamic = select_terrain_candidate_from_ranges(ranges, first_dynamic_record, dynamic_index,
                                                              actor_slot, actor_reference, sweep);
    if (!dynamic) return decline_at(__LINE__);
    const auto object = dynamic->slot
        ? static_cast<std::uint32_t>(static_cast<std::uint64_t>(first_dynamic_record) + *dynamic->slot * 0x2cU) : 0U;
    return TerrainIteratorNext{object, builtin->next_cursor, dynamic->next_index, true};
}
TerrainRetryState initialize_terrain_retry() noexcept {
    return {0, 0x80000000U, 0x80000000U, 0xff};
}

TerrainPostLoopResult terrain_post_loop(std::uint32_t saved_x, std::uint32_t saved_y,
    std::uint32_t solved_x, std::uint32_t solved_y, std::uint16_t shape, std::uint16_t flags) noexcept {
    if (shape == 0x3cU) flags |= 0x0200U;
    return {saved_x, saved_y, solved_x - saved_x, solved_y - saved_y, flags};
}

TerrainRetryDecision decide_terrain_retry(std::uint32_t actual_dx, std::uint32_t actual_dy,
    std::uint32_t requested_dx, std::uint32_t requested_dy, std::uint32_t object,
    std::uint32_t previous_object, std::uint32_t bound_flags, std::uint16_t flags,
    std::uint8_t first_pass) noexcept {
    if (actual_dx != requested_dx || actual_dy != requested_dy) {
        flags |= 2U;
        return {0, flags, 0, (bound_flags >> 16) == 0xffffU || (bound_flags & 0xffffU) == 0xffffU};
    }
    if (previous_object == 0) previous_object = object;
    return {previous_object, flags, first_pass, false};
}

PlayerCollisionStart adjust_player_collision_start(std::uint16_t check_word, std::uint8_t flags_14,
    PlayerCollisionStart state) noexcept {
    if ((check_word & 0x8000U) == 0 || (flags_14 & 0x80U) != 0) return state;
    const bool reverse = (state.flags_13 & 0x08U) != 0;
    state.flags_13 &= 0xe7U;
    state.field_34 = 0x00060000U;
    if (reverse) {
        const auto negated = 0U - state.field_30;
        const auto half = (negated >> 1) | (negated & 0x80000000U);
        const auto target = (negated & 0x80000000U) ? 0xfffc0000U : 0x00040000U;
        state.field_30 = target + half;
    }
    return state;
}

PlayerCollisionPreparation prepare_player_collision(std::uint32_t delta_x, std::uint8_t flags_13) noexcept {
    const auto field_435a = static_cast<std::uint8_t>((flags_13 & 0x20U) ? 0 : 0xff);
    if ((flags_13 & 0x08U) && !(delta_x & 0x80000000U)) delta_x = 0;
    if ((flags_13 & 0x10U) && (delta_x & 0x80000000U)) delta_x = 0;
    return {delta_x, 0, static_cast<std::uint8_t>(flags_13 & 0xe7U), field_435a, 0};
}

std::optional<GroundedCollisionPreparation> prepare_grounded_collision(
    std::uint32_t surface_distance, std::uint16_t surface_shape,
    std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::span<const std::uint8_t> mask_table,
    std::optional<GroundedProjection> projection) noexcept {
    const auto field_435a=static_cast<std::uint8_t>((flags_13&0x20U) ? 0 : 0xff);
    std::uint32_t dx=speed, dy=0, mask=0;
    if (surface_distance==0xffffffffU) {
        if (!projection) return decline_at(__LINE__);
        if ((flags_14&0x10U)!=0) mask=0xfffffffeU;
        else if ((flags_14&0x20U)==0) {
            if ((surface_shape&0x8001U)!=0 || surface_shape>mask_table.size() ||
                mask_table.size()-surface_shape<4) return decline_at(__LINE__);
            const auto i=static_cast<std::size_t>(surface_shape);
            mask=(static_cast<std::uint32_t>(mask_table[i])<<24) |
                 (static_cast<std::uint32_t>(mask_table[i+1])<<16) |
                 (static_cast<std::uint32_t>(mask_table[i+2])<<8) | mask_table[i+3];
        }
        dx=projection->horizontal; dy=0U-projection->vertical;
    }
    if ((flags_13&0x08U) && !(dx&0x80000000U)) { dx=0; dy=0; }
    if ((flags_13&0x10U) && (dx&0x80000000U)) { dx=0; dy=0; }
    return GroundedCollisionPreparation{dx,dy,mask,static_cast<std::uint8_t>(flags_13&0xe7U),field_435a,0xff};
}

std::optional<GroundedCollisionPreparation> prepare_grounded_collision_from_surface(
    std::uint32_t surface_distance, std::uint16_t surface_shape, std::uint16_t orientation,
    std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table) noexcept {
    std::optional<GroundedProjection> projection;
    if (surface_distance == 0xffffffffU) {
        projection = project_grounded_speed(speed, orientation, projection_table);
        if (!projection) return decline_at(__LINE__);
    }
    return prepare_grounded_collision(surface_distance, surface_shape, speed, flags_13, flags_14,
        mask_table, projection);
}

std::uint16_t adjust_grounded_collision_phase(std::uint32_t collision_result,
    std::uint16_t x_word, std::uint16_t phase_word) noexcept {
    if ((collision_result >> 16) != 6) return phase_word;
    const auto adjustment = static_cast<std::uint16_t>((x_word & 7U) >> 1);
    // BMI tests the subtraction's N flag, including 16-bit wrapping.
    const auto negative = (static_cast<std::uint16_t>(collision_result - 0x4000U) & 0x8000U) != 0;
    return static_cast<std::uint16_t>(negative ? phase_word + adjustment : phase_word - adjustment);
}

PlayerCollisionEntry prepare_player_collision_entry(std::uint16_t check_word, std::uint8_t flags_14,
    PlayerCollisionStart state) noexcept {
    const auto adjusted = adjust_player_collision_start(check_word, flags_14, state);
    return {adjusted, prepare_player_collision(adjusted.field_30, adjusted.flags_13)};
}

std::optional<TerrainShapeFilter> filter_terrain_shape(std::uint16_t shape,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t flags) noexcept {
    if ((shape & 3U) || shape > 0x44) return decline_at(__LINE__);
    const auto less = [](std::uint32_t a, std::uint32_t b) { return (a ^ 0x80000000U) < (b ^ 0x80000000U); };
    const auto n = shape / 4U;
    bool clear = false;
    if (n >= 1 && n <= 4) clear = !less(dy << 2, dx);
    else if (n == 5) clear = !less(dy, dx);
    else if (n >= 6 && n <= 9) clear = !less(dx, 0U - (dy << 2));
    else if (n == 10) clear = !less(dy, 0U - dx);
    else if (n == 11 || n == 12) clear = !less(dy, 0);
    else if (n == 13) clear = !less(0, dy);
    else if (n == 16) clear = !less(0, dx);
    else if (n == 17) clear = !less(dx, 0);
    return TerrainShapeFilter{static_cast<std::uint16_t>(clear ? 0 : shape),
                              static_cast<std::uint16_t>(flags | (clear ? 0x100 : 0))};
}

std::optional<TerrainShapeFilter> contact_terrain_x_at_surface(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint16_t flags) noexcept {
    if (!dx) return decline_at(__LINE__);
    const auto calculated = terrain_horizontal_shape(shape, x, y);
    if (!calculated || *calculated == 0x80000000U || ((*calculated ^ dx) & 0x80000000U)) return decline_at(__LINE__);
    auto distance = *calculated;
    if (distance & 0x80000000U) ++distance;
    if (distance != 0) return decline_at(__LINE__);
    const auto filtered = filter_terrain_shape(shape, dx, dy, flags);
    if (!filtered || filtered->shape != 0) return decline_at(__LINE__);
    return filtered;
}

std::optional<TerrainShapeFilter> contact_terrain_y_at_surface(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint16_t flags) noexcept {
    if (!dy || shape < 0x04 || shape > 0x24 || (shape & 3U)) return (decline_at(-0x1000 - static_cast<int>(shape)), decline_at(__LINE__));
    const auto calculated = terrain_vertical_shape(shape, x, y);
    if (!calculated || ((*calculated ^ dy) & 0x80000000U)) return decline_at(__LINE__);
    auto distance = *calculated;
    if (distance & 0x80000000U) ++distance;
    if (distance != 0) return decline_at(__LINE__);
    const auto filtered = filter_terrain_shape(shape, dx, dy, flags);
    if (!filtered || filtered->shape != 0) return decline_at(__LINE__);
    return filtered;
}

TerrainStep split_terrain_step(std::uint32_t delta) noexcept {
    auto step = delta;
    if (delta < 0x80000000U && delta > 0x00080000U) step = 0x00080000U;
    if (delta >= 0x80000000U && delta < 0xfff80000U) step = 0xfff80000U;
    return {step, delta - step};
}

std::optional<OpenTerrainAdvance> advance_open_terrain_x(
    std::uint32_t position, std::uint32_t delta, std::uint16_t shape) noexcept {
    if (shape != 0) return decline_at(__LINE__);
    const auto step = split_terrain_step(delta);
    const auto local_end = (position & 0x7ffffU) + step.step;
    if (local_end >= 0x80000U) return decline_at(__LINE__);
    return OpenTerrainAdvance{position + step.step, step.remainder,
        static_cast<std::uint8_t>((delta & 0x80000000U) ? 0xff : 0)};
}

std::optional<OpenTerrainAdvance> advance_shaped_terrain_x_same_cell(
    std::uint32_t x, std::uint32_t y, std::uint32_t dx, std::uint16_t shape) noexcept {
    if (!dx) return decline_at(__LINE__);
    const auto calculated = terrain_horizontal_shape(shape, x, y);
    if (!calculated || (*calculated != 0x80000000U && ((*calculated ^ dx) & 0x80000000U) == 0))
        return decline_at(__LINE__);
    const auto step = split_terrain_step(dx);
    if (((x & 0x7ffffU) + step.step) >= 0x80000U) return decline_at(__LINE__);
    return OpenTerrainAdvance{x + step.step, step.remainder,
        static_cast<std::uint8_t>((dx & 0x80000000U) ? 0xff : 0)};
}

std::optional<OpenTerrainAdvance> advance_shaped_terrain_x_short_same_cell(
    std::uint32_t x, std::uint32_t y, std::uint32_t dx, std::uint16_t shape) noexcept {
    if (!dx || shape < 0x04 || shape > 0x24 || (shape & 3U)) return (decline_at(-0x1000 - static_cast<int>(shape)), decline_at(__LINE__));
    const auto calculated = terrain_horizontal_shape(shape,x,y);
    if (!calculated || *calculated == 0x80000000U || ((*calculated ^ dx) & 0x80000000U)) return decline_at(__LINE__);
    auto distance = *calculated;
    if (distance & 0x80000000U) ++distance;
    if (!distance || (((distance - dx) ^ distance) & 0x80000000U) ||
        ((x & 0x7ffffU) + dx) >= 0x80000U) return decline_at(__LINE__);
    return OpenTerrainAdvance{x+dx,0,static_cast<std::uint8_t>((dx & 0x80000000U) ? 0xff : 0)};
}

std::optional<TerrainVerticalContact> contact_terrain_y_same_cell(
    std::uint32_t x, std::uint32_t y, std::uint32_t dx, std::uint32_t dy,
    std::uint16_t shape, std::uint16_t flags) noexcept {
    if (!dy || shape < 0x04 || shape > 0x24 || (shape & 3U)) return (decline_at(-0x1000 - static_cast<int>(shape)), decline_at(__LINE__));
    const auto calculated = terrain_vertical_shape(shape, x, y);
    if (!calculated || ((*calculated ^ dy) & 0x80000000U)) return decline_at(__LINE__);
    auto distance = *calculated;
    if (distance & 0x80000000U) ++distance;
    if (!distance || !(((distance - dy) ^ distance) & 0x80000000U) ||
        ((y & 0x7ffffU) + distance) >= 0x80000U) return decline_at(__LINE__);
    const auto remaining = dy - distance;
    const auto filtered = filter_terrain_shape(shape, dx, remaining, flags);
    if (!filtered || filtered->shape != 0) return decline_at(__LINE__);
    return TerrainVerticalContact{y + distance, remaining, filtered->shape, filtered->flags,
        static_cast<std::uint8_t>((dy & 0x80000000U) ? 0xff : 0)};
}

std::optional<TerrainHorizontalContact> contact_terrain_x_same_cell(
    std::uint32_t x, std::uint32_t y, std::uint32_t dx, std::uint32_t dy,
    std::uint16_t shape, std::uint16_t flags) noexcept {
    if (!dx || shape < 0x04 || shape > 0x24 || (shape & 3U)) return (decline_at(-0x1000 - static_cast<int>(shape)), decline_at(__LINE__));
    const auto calculated = terrain_horizontal_shape(shape,x,y);
    if (!calculated || *calculated == 0x80000000U || ((*calculated ^ dx) & 0x80000000U)) return decline_at(__LINE__);
    auto distance = *calculated;
    if (distance & 0x80000000U) ++distance;
    if (!distance || !(((distance - dx) ^ distance) & 0x80000000U) ||
        ((x & 0x7ffffU) + distance) >= 0x80000U) return decline_at(__LINE__);
    const auto remaining = dx - distance;
    const auto filtered = filter_terrain_shape(shape,remaining,dy,flags);
    if (!filtered || filtered->shape != 0) return decline_at(__LINE__);
    return TerrainHorizontalContact{x+distance,remaining,shape,filtered->flags,
        static_cast<std::uint8_t>((dx & 0x80000000U) ? 0xff : 0)};
}

std::optional<OpenTerrainAdvance> advance_shaped_terrain_y_same_cell(
    std::uint32_t x, std::uint32_t y, std::uint32_t dy, std::uint16_t shape) noexcept {
    if (!dy || shape < 0x04 || shape > 0x34 || (shape & 3U)) return (decline_at(-0x1000 - static_cast<int>(shape)), decline_at(__LINE__));
    const auto calculated = terrain_vertical_shape(shape, x, y);
    if (!calculated || ((*calculated ^ dy) & 0x80000000U)) return decline_at(__LINE__);
    auto distance = *calculated;
    if (distance & 0x80000000U) ++distance;
    if (!distance || (((distance - dy) ^ distance) & 0x80000000U) ||
        ((y & 0x7ffffU) + dy) >= 0x80000U) return decline_at(__LINE__);
    return OpenTerrainAdvance{y + dy, 0,
        static_cast<std::uint8_t>((dy & 0x80000000U) ? 0xff : 0)};
}

std::optional<OpenTerrainAdvance> advance_shaped_terrain_y_away_same_cell(
    std::uint32_t x, std::uint32_t y, std::uint32_t dy, std::uint16_t shape) noexcept {
    if (!dy || shape < 0x04 || shape > 0x24 || (shape & 3U)) return (decline_at(-0x1000 - static_cast<int>(shape)), decline_at(__LINE__));
    const auto distance = terrain_vertical_shape(shape,x,y);
    if (!distance || (*distance != 0x80000000U && ((*distance ^ dy) & 0x80000000U) == 0)) return decline_at(__LINE__);
    const auto step = split_terrain_step(dy);
    if (((y & 0x7ffffU) + step.step) >= 0x80000U) return decline_at(__LINE__);
    return OpenTerrainAdvance{y+step.step,step.remainder,static_cast<std::uint8_t>((dy & 0x80000000U) ? 0xff : 0)};
}

std::optional<TerrainAxisOutcome> solve_terrain_x_bounded(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint16_t flags) noexcept {
    if (dx == 0) return TerrainAxisOutcome{x, 0, 0, shape, flags, 0};
    if (const auto open = advance_open_terrain_x(x, dx, shape))
        return TerrainAxisOutcome{open->position, open->remaining, 0, shape, flags, open->negative_direction};
    if (const auto shaped = advance_shaped_terrain_x_same_cell(x, y, dx, shape))
        return TerrainAxisOutcome{shaped->position, shaped->remaining, 0, shape, flags, shaped->negative_direction};
    if (const auto contact = contact_terrain_x_at_surface(x, y, dx, dy, shape, flags))
        return TerrainAxisOutcome{x, dx, 0xffffffffU, contact->shape, contact->flags,
                                  static_cast<std::uint8_t>((dx & 0x80000000U) ? 0xff : 0)};
    if (const auto contact = contact_terrain_x_same_cell(x,y,dx,dy,shape,flags))
        return TerrainAxisOutcome{contact->position,contact->remaining,0xffffffffU,contact->shape,
                                  contact->flags,contact->negative_direction};
    if (const auto short_step = advance_shaped_terrain_x_short_same_cell(x,y,dx,shape))
        return TerrainAxisOutcome{short_step->position,short_step->remaining,0,shape,flags,short_step->negative_direction};
    return decline_at(__LINE__);
}

std::optional<TerrainAxisOutcome> solve_terrain_y_bounded(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint16_t flags) noexcept {
    if (dy == 0) return TerrainAxisOutcome{y, 0, 0, shape, flags, 0};
    if (shape == 0) {
        const auto step = split_terrain_step(dy);
        if (((y & 0x7ffffU) + step.step) < 0x80000U)
            return TerrainAxisOutcome{y + step.step, step.remainder, 0, shape, flags,
                                      static_cast<std::uint8_t>((dy & 0x80000000U) ? 0xff : 0)};
    }
    if (const auto away = advance_shaped_terrain_y_away_same_cell(x,y,dy,shape))
        return TerrainAxisOutcome{away->position,away->remaining,0,shape,flags,away->negative_direction};
    if (const auto surface = contact_terrain_y_at_surface(x, y, dx, dy, shape, flags))
        return TerrainAxisOutcome{y, dy, 0xffffffffU, surface->shape, surface->flags,
                                  static_cast<std::uint8_t>((dy & 0x80000000U) ? 0xff : 0)};
    if (const auto contact = contact_terrain_y_same_cell(x, y, dx, dy, shape, flags))
        return TerrainAxisOutcome{contact->position, contact->remaining, 0xffffffffU,
                                  shape, contact->flags, contact->negative_direction};
    if (const auto short_step = advance_shaped_terrain_y_same_cell(x, y, dy, shape))
        return TerrainAxisOutcome{short_step->position, short_step->remaining, 0, shape, flags,
                                  short_step->negative_direction};
    return decline_at(__LINE__);
}

std::optional<TerrainAxisOutcome> advance_terrain_x_across_empty(std::uint32_t x, std::uint32_t dx,
    std::uint16_t shape, std::uint32_t destination_value, std::uint16_t destination_flags,
    std::uint8_t marker_4368) noexcept {
    if (!dx || shape != 0 || destination_value != 0 || marker_4368 == 1) return decline_at(__LINE__);
    const auto step = split_terrain_step(dx);
    if (((x & 0x7ffffU) + step.step) < 0x80000U) return decline_at(__LINE__);
    return TerrainAxisOutcome{x + step.step, step.remainder, 0, 0, destination_flags,
                              static_cast<std::uint8_t>((dx & 0x80000000U) ? 0xff : 0)};
}

std::optional<TerrainAxisOutcome> advance_terrain_x_across_cell(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint32_t destination_value,
    std::uint16_t destination_flags, std::uint8_t marker_4368) noexcept {
    if (!dx || marker_4368 == 1) return decline_at(__LINE__);
    if (shape != 0) {
        const auto current = terrain_horizontal_shape(shape, x, y);
        if (!current || (*current != 0x80000000U && ((*current ^ dx) & 0x80000000U) == 0))
            return decline_at(__LINE__);
    }
    const auto step = split_terrain_step(dx);
    if (((x & 0x7ffffU) + step.step) < 0x80000U) return decline_at(__LINE__);
    const auto new_x = x + step.step;
    const auto direction = static_cast<std::uint8_t>((dx & 0x80000000U) ? 0xff : 0);
    const auto dest_shape = static_cast<std::uint16_t>(destination_value & 0xffffU);
    if (dest_shape == 0x0038U || dest_shape == 0x003cU) return decline_at(__LINE__);
    if (dest_shape == 0)
        return TerrainAxisOutcome{new_x, step.remainder, 0, 0, destination_flags, direction};
    const auto dest_calc = terrain_horizontal_shape(dest_shape, new_x, y);
    if (!dest_calc) return decline_at(__LINE__);
    if (*dest_calc == 0x80000000U)
        return TerrainAxisOutcome{new_x, step.remainder, 0x80000000U, dest_shape, destination_flags, direction};
    auto distance = *dest_calc;
    if ((distance & 0x80000000U) == 0) ++distance;
    const auto dist_negative = static_cast<std::uint8_t>((distance & 0x80000000U) ? 0xff : 0);
    const auto updated_direction = static_cast<std::uint8_t>(direction ^ dist_negative);
    if (updated_direction == 0)
        return TerrainAxisOutcome{new_x, step.remainder, distance, dest_shape, destination_flags, 0};
    const auto filtered = filter_terrain_shape(dest_shape, step.remainder - distance, dy, destination_flags);
    if (!filtered || filtered->shape != 0) return decline_at(__LINE__);
    return TerrainAxisOutcome{new_x, step.remainder, 0xffffffffU, 0, filtered->flags, updated_direction};
}

std::optional<TerrainVelocityProjection> project_terrain_velocity(
    std::uint16_t shape, std::uint32_t dx, std::uint32_t dy,
    std::uint16_t flags, std::uint16_t group, std::uint32_t bound_flags,
    bool vertical_entry) noexcept {
    if ((shape & 3U) != 0 || shape > 0x44U) return decline_at(__LINE__);
    if (vertical_entry && shape == 0x003cU) {
        if (static_cast<std::int32_t>(dy) > 0)
            return TerrainVelocityProjection{dx, 0, static_cast<std::uint16_t>(flags | 0x0010U), bound_flags | 0x0000ff00U};
        if (static_cast<std::int32_t>(dy) < 0)
            return TerrainVelocityProjection{dx, 0, static_cast<std::uint16_t>(flags | 0x0040U), bound_flags | 0x000000ffU};
        return TerrainVelocityProjection{dx, dy, flags, bound_flags};
    }
    if ((dx | dy) == 0) return TerrainVelocityProjection{0, 0, flags, bound_flags};
    if ((bound_flags & 0xffffU) == 0xffffU || (bound_flags >> 16) == 0xffffU)
        return TerrainVelocityProjection{0, 0, flags, bound_flags};
    auto d6 = (bound_flags << 16) | (bound_flags >> 16);
    if (group == 4) d6 = (d6 & 0xffff0000U) | 0xffffU;
    const auto asr4 = [](std::uint32_t v) { return static_cast<std::uint32_t>(static_cast<std::int32_t>(v) >> 4); };
    if (shape == 0 || shape == 0x38U)
        return TerrainVelocityProjection{dx, dy, flags, bound_flags};
    if (shape <= 0x10U) {
        flags |= 0x0040U;
        if (d6 != 0) {
            const std::uint16_t d5 = ((dx - (dy << 2)) & 0x80000000U) ? 0xff00U : 0x00ffU;
            d6 = (d6 & 0xffff0000U) | ((d6 & 0xffffU) & d5);
            if ((d6 & 0xffffU) != 0) {
                if ((d6 & 0xffffU) == 0x00ffU) dx += 3U;
                dx &= 0xfffffffcU;
                dy = static_cast<std::uint32_t>(static_cast<std::int32_t>(dx) >> 2);
            }
            d6 = (d6 << 16) | (d6 >> 16);
            d6 = (d6 & 0xffff0000U) | ((d6 & 0xffffU) & static_cast<std::uint16_t>(~d5));
            if ((d6 & 0xffffU) != 0) dx = dy << 2;
            if (d6 != 0) return TerrainVelocityProjection{dx, dy, flags, bound_flags};
        }
        if ((dy << 2) - dx == 0) return TerrainVelocityProjection{dx, dy, flags, bound_flags};
        dx = asr4((dx << 2) + dy);
        dy = asr4(dx); dx -= dy;
        dy = asr4(dy); dx += dy;
        dy = asr4(dy); dx -= dy;
        dy = asr4(dy); dx += dy;
        if (dx == 0xffffffffU) dx = 0;
        dy = dx;
        dx <<= 2;
        return TerrainVelocityProjection{dx, dy, flags, bound_flags};
    }
    if (shape == 0x14U) {
        flags |= 0x0040U;
        if (d6 != 0) {
            const std::uint16_t d5 = ((dy - dx) & 0x80000000U) ? 0x00ffU : 0xff00U;
            d6 = (d6 & 0xffff0000U) | ((d6 & 0xffffU) & d5);
            if ((d6 & 0xffffU) != 0) dy = dx;
            d6 = (d6 << 16) | (d6 >> 16);
            d6 = (d6 & 0xffff0000U) | ((d6 & 0xffffU) & static_cast<std::uint16_t>(~d5));
            if ((d6 & 0xffffU) != 0) dx = dy;
            if (d6 != 0) return TerrainVelocityProjection{dx, dy, flags, bound_flags};
        }
        dx += dy;
        if (dx == 0xffffffffU) dx = 0;
        dx = static_cast<std::uint32_t>(static_cast<std::int32_t>(dx) >> 1);
        dy = dx;
        return TerrainVelocityProjection{dx, dy, flags, bound_flags};
    }
    if (shape <= 0x24U) {
        flags |= 0x0040U;
        if (d6 != 0) {
            const auto d4_word = (dy & 0xffff0000U) | ((dy << 2) & 0xffffU);
            const std::uint16_t d5 = ((d4_word + dx) & 0x80000000U) ? 0xff00U : 0x00ffU;
            d6 = (d6 & 0xffff0000U) | ((d6 & 0xffffU) & d5);
            if ((d6 & 0xffffU) != 0) {
                if ((d6 & 0xffffU) == 0x00ffU) dx += 3U;
                dx &= 0xfffffffcU;
                dy = static_cast<std::uint32_t>(static_cast<std::int32_t>(0U - dx) >> 2);
            }
            d6 = (d6 << 16) | (d6 >> 16);
            d6 = (d6 & 0xffff0000U) | ((d6 & 0xffffU) & d5);
            if ((d6 & 0xffffU) != 0) dx = (0U - dy) << 2;
            if (d6 != 0) return TerrainVelocityProjection{dx, dy, flags, bound_flags};
        }
        if ((dy << 2) + dx == 0) return TerrainVelocityProjection{dx, dy, flags, bound_flags};
        dy = asr4(dy - (dx << 2));
        dx = asr4(dy); dy -= dx;
        dx = asr4(dx); dy += dx;
        dx = asr4(dx); dy -= dx;
        dx = asr4(dx); dy += dx;
        if (dy == 0xffffffffU) dy = 0;
        dx = (0U - dy) << 2;
        return TerrainVelocityProjection{dx, dy, flags, bound_flags};
    }
    if (shape == 0x28U) {
        flags |= 0x0040U;
        if (d6 != 0) {
            const std::uint16_t d5 = ((dx + dy) & 0x80000000U) ? 0xff00U : 0x00ffU;
            d6 = (d6 & 0xffff0000U) | ((d6 & 0xffffU) & d5);
            if ((d6 & 0xffffU) != 0) dy = 0U - dx;
            d6 = (d6 << 16) | (d6 >> 16);
            d6 = (d6 & 0xffff0000U) | ((d6 & 0xffffU) & d5);
            if ((d6 & 0xffffU) != 0) dx = 0U - dy;
            if (d6 != 0) return TerrainVelocityProjection{dx, dy, flags, bound_flags};
        }
        dy -= dx;
        if (dy == 0xffffffffU) dy = 0;
        dy = static_cast<std::uint32_t>(static_cast<std::int32_t>(dy) >> 1);
        dx = 0U - dy;
        return TerrainVelocityProjection{dx, dy, flags, bound_flags};
    }
    if (shape == 0x2cU || shape == 0x30U)
        return TerrainVelocityProjection{dx, 0, static_cast<std::uint16_t>(flags | 0x0040U), bound_flags | 0x000000ffU};
    if (shape == 0x34U)
        return TerrainVelocityProjection{dx, 0, static_cast<std::uint16_t>(flags | 0x0010U), bound_flags | 0x0000ff00U};
    if (static_cast<std::int32_t>(dx) > 0) bound_flags |= 0xff000000U;
    else if (static_cast<std::int32_t>(dx) < 0) bound_flags |= 0x00ff0000U;
    return TerrainVelocityProjection{0, dy, static_cast<std::uint16_t>(flags | 0x0004U), bound_flags};
}

std::optional<TerrainStepOutcome> advance_terrain_x_across_cell(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint32_t destination_value,
    std::uint16_t destination_flags, std::uint8_t marker_4368, std::uint32_t bound_flags,
    std::uint32_t backup_value, std::uint16_t backup_flags, bool has_backup_decode) noexcept {
    if (const auto base = advance_terrain_x_across_cell(x, y, dx, dy, shape, destination_value, destination_flags, marker_4368))
        return TerrainStepOutcome{base->position, y, base->remaining, dy, base->result, base->shape,
                                  base->flags, bound_flags, base->negative_direction};
    if (!dx || marker_4368 == 1) return decline_at(__LINE__);
    if (shape != 0) {
        const auto current = terrain_horizontal_shape(shape, x, y);
        if (!current || (*current != 0x80000000U && ((*current ^ dx) & 0x80000000U) == 0))
            return decline_at(__LINE__);
    }
    const auto step = split_terrain_step(dx);
    if (((x & 0x7ffffU) + step.step) < 0x80000U) return decline_at(__LINE__);
    const auto new_x = x + step.step;
    const auto direction = static_cast<std::uint8_t>((dx & 0x80000000U) ? 0xff : 0);
    const auto dest_shape = static_cast<std::uint16_t>(destination_value & 0xffffU);
    const auto dest_group = static_cast<std::uint16_t>(destination_value >> 16);
    if (dest_shape == 0 || dest_shape == 0x0038U || dest_shape == 0x003cU) return decline_at(__LINE__);
    const auto dest_calc = terrain_horizontal_shape(dest_shape, new_x, y);
    if (!dest_calc || *dest_calc == 0x80000000U) return decline_at(__LINE__);
    auto distance = *dest_calc;
    if ((distance & 0x80000000U) == 0) ++distance;
    const auto dist_negative = static_cast<std::uint8_t>((distance & 0x80000000U) ? 0xff : 0);
    const auto updated_direction = static_cast<std::uint8_t>(direction ^ dist_negative);
    if (updated_direction == 0) return decline_at(__LINE__);
    const auto remaining_dx = step.remainder - distance;
    const auto filtered = filter_terrain_shape(dest_shape, remaining_dx, dy, destination_flags);
    if (!filtered || filtered->shape == 0) return decline_at(__LINE__);
    const auto projected = project_terrain_velocity(filtered->shape, remaining_dx, dy, filtered->flags, dest_group, bound_flags, false);
    if (!projected) return decline_at(__LINE__);
    const auto backed_up_x = new_x + distance;
    if (((new_x & 0x7ffffU) + distance) < 0x80000U)
        return TerrainStepOutcome{backed_up_x, y, projected->dx, projected->dy, 0xffffffffU, dest_shape,
                                  projected->flags, projected->bound_flags, updated_direction};
    if (!has_backup_decode) return decline_at(__LINE__);
    const auto backup_shape = static_cast<std::uint16_t>(backup_value & 0xffffU);
    if (backup_shape == 0x0038U) return decline_at(__LINE__);
    return TerrainStepOutcome{backed_up_x, y, projected->dx, projected->dy, 0xffffffffU, backup_shape,
                              backup_flags, projected->bound_flags, updated_direction};
}

std::optional<TerrainStepOutcome> advance_terrain_y_across_cell(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint32_t destination_value,
    std::uint16_t destination_flags, std::uint32_t bound_flags,
    std::uint32_t backup_value, std::uint16_t backup_flags, bool has_backup_decode) noexcept {
    if (!dy) return decline_at(__LINE__);
    if (shape != 0) {
        const auto current = terrain_vertical_shape(shape, x, y);
        if (!current || (*current != 0x80000000U && ((*current ^ dy) & 0x80000000U) == 0))
            return decline_at(__LINE__);
    }
    const auto step = split_terrain_step(dy);
    if (((y & 0x7ffffU) + step.step) < 0x80000U) return decline_at(__LINE__);
    const auto new_y = y + step.step;
    const auto direction = static_cast<std::uint8_t>((dy & 0x80000000U) ? 0xff : 0);
    const auto dest_shape = static_cast<std::uint16_t>(destination_value & 0xffffU);
    const auto dest_group = static_cast<std::uint16_t>(destination_value >> 16);
    if (dest_shape == 0x0038U || dest_shape == 0x003cU) return decline_at(__LINE__);
    if (dest_shape == 0)
        return TerrainStepOutcome{x, new_y, dx, step.remainder, 0, 0, destination_flags, bound_flags, direction};
    const auto dest_calc = terrain_vertical_shape(dest_shape, x, new_y);
    if (!dest_calc) return decline_at(__LINE__);
    if (*dest_calc == 0x80000000U)
        return TerrainStepOutcome{x, new_y, dx, step.remainder, 0x80000000U, dest_shape, destination_flags, bound_flags, direction};
    auto distance = *dest_calc;
    if ((distance & 0x80000000U) == 0) ++distance;
    const auto dist_negative = static_cast<std::uint8_t>((distance & 0x80000000U) ? 0xff : 0);
    const auto updated_direction = static_cast<std::uint8_t>(direction ^ dist_negative);
    if (updated_direction == 0)
        return TerrainStepOutcome{x, new_y, dx, step.remainder, distance, dest_shape, destination_flags, bound_flags, 0};
    const auto remaining_dy = step.remainder - distance;
    const auto filtered = filter_terrain_shape(dest_shape, dx, remaining_dy, destination_flags);
    if (!filtered) return decline_at(__LINE__);
    if (filtered->shape == 0)
        return TerrainStepOutcome{x, new_y, dx, step.remainder, 0xffffffffU, 0, filtered->flags, bound_flags, updated_direction};
    const auto projected = project_terrain_velocity(filtered->shape, dx, remaining_dy, filtered->flags, dest_group, bound_flags, true);
    if (!projected) return decline_at(__LINE__);
    const auto backed_up_y = new_y + distance;
    if (((new_y & 0x7ffffU) + distance) < 0x80000U)
        return TerrainStepOutcome{x, backed_up_y, projected->dx, projected->dy, 0xffffffffU, dest_shape,
                                  projected->flags, projected->bound_flags, updated_direction};
    if (!has_backup_decode) return decline_at(__LINE__);
    const auto backup_shape = static_cast<std::uint16_t>(backup_value & 0xffffU);
    if (backup_shape == 0x0038U) return decline_at(__LINE__);
    return TerrainStepOutcome{x, backed_up_y, projected->dx, projected->dy, 0xffffffffU, backup_shape,
                              backup_flags, projected->bound_flags, updated_direction};
}

std::optional<TerrainStepOutcome> solve_terrain_x_step(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint16_t flags,
    std::uint16_t group, std::uint32_t bound_flags,
    std::uint32_t destination_value, std::uint16_t destination_flags,
    bool has_destination_decode, std::uint8_t marker_4368,
    std::uint32_t backup_value, std::uint16_t backup_flags,
    bool has_backup_decode) noexcept {
    if (const auto same_cell = solve_terrain_x_bounded(x, y, dx, dy, shape, flags))
        return TerrainStepOutcome{same_cell->position, y, same_cell->remaining, dy, same_cell->result,
                                  same_cell->shape, same_cell->flags, bound_flags, same_cell->negative_direction};
    if (!dx) return decline_at(__LINE__);
    const auto direction = static_cast<std::uint8_t>((dx & 0x80000000U) ? 0xff : 0);
    if (shape >= 0x04U && shape <= 0x24U && (shape & 3U) == 0) {
        const auto calculated = terrain_horizontal_shape(shape, x, y);
        if (calculated && *calculated != 0x80000000U && ((*calculated ^ dx) & 0x80000000U) == 0) {
            auto distance = *calculated;
            if (distance & 0x80000000U) ++distance;
            if (distance == 0) {
                const auto filtered = filter_terrain_shape(shape, dx, dy, flags);
                if (!filtered || filtered->shape == 0) return decline_at(__LINE__);
                const auto projected = project_terrain_velocity(filtered->shape, dx, dy, filtered->flags, group, bound_flags, false);
                if (!projected) return decline_at(__LINE__);
                return TerrainStepOutcome{x, y, projected->dx, projected->dy, 0xffffffffU, filtered->shape,
                                          projected->flags, projected->bound_flags, direction};
            }
            if ((((distance - dx) ^ distance) & 0x80000000U) != 0 && ((x & 0x7ffffU) + distance) < 0x80000U) {
                const auto remaining_dx = dx - distance;
                const auto filtered = filter_terrain_shape(shape, remaining_dx, dy, flags);
                if (!filtered || filtered->shape == 0) return decline_at(__LINE__);
                const auto projected = project_terrain_velocity(filtered->shape, remaining_dx, dy,
                    filtered->flags, group, bound_flags, false);
                if (!projected) return decline_at(__LINE__);
                return TerrainStepOutcome{x + distance, y, projected->dx, projected->dy, 0xffffffffU, shape,
                                          projected->flags, projected->bound_flags, direction};
            }
        }
    }
    if (!has_destination_decode) return decline_at(__LINE__);
    return advance_terrain_x_across_cell(x, y, dx, dy, shape, destination_value, destination_flags,
        marker_4368, bound_flags, backup_value, backup_flags, has_backup_decode);
}

std::optional<TerrainStepOutcome> solve_terrain_y_step(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint16_t flags,
    std::uint16_t group, std::uint32_t bound_flags,
    std::uint32_t destination_value, std::uint16_t destination_flags,
    bool has_destination_decode, std::uint32_t backup_value,
    std::uint16_t backup_flags, bool has_backup_decode) noexcept {
    if (const auto same_cell = solve_terrain_y_bounded(x, y, dx, dy, shape, flags))
        return TerrainStepOutcome{x, same_cell->position, dx, same_cell->remaining, same_cell->result,
                                  same_cell->shape, same_cell->flags, bound_flags, same_cell->negative_direction};
    if (!dy) return decline_at(__LINE__);
    const auto direction = static_cast<std::uint8_t>((dy & 0x80000000U) ? 0xff : 0);
    if (shape >= 0x04U && shape <= 0x24U && (shape & 3U) == 0) {
        const auto calculated = terrain_vertical_shape(shape, x, y);
        if (calculated && ((*calculated ^ dy) & 0x80000000U) == 0) {
            auto distance = *calculated;
            if (distance & 0x80000000U) ++distance;
            if (distance == 0) {
                const auto filtered = filter_terrain_shape(shape, dx, dy, flags);
                if (!filtered || filtered->shape == 0) return decline_at(__LINE__);
                const auto projected = project_terrain_velocity(filtered->shape, dx, dy, filtered->flags, group, bound_flags, true);
                if (!projected) return decline_at(__LINE__);
                return TerrainStepOutcome{x, y, projected->dx, projected->dy, 0xffffffffU, filtered->shape,
                                          projected->flags, projected->bound_flags, direction};
            }
            if ((((distance - dy) ^ distance) & 0x80000000U) != 0 && ((y & 0x7ffffU) + distance) < 0x80000U) {
                const auto remaining_dy = dy - distance;
                const auto filtered = filter_terrain_shape(shape, dx, remaining_dy, flags);
                if (!filtered || filtered->shape == 0) return decline_at(__LINE__);
                const auto projected = project_terrain_velocity(filtered->shape, dx, remaining_dy, filtered->flags, group, bound_flags, true);
                if (!projected) return decline_at(__LINE__);
                return TerrainStepOutcome{x, y + distance, projected->dx, projected->dy, 0xffffffffU, shape,
                                          projected->flags, projected->bound_flags, direction};
            }
        }
    }
    if (!has_destination_decode) return decline_at(__LINE__);
    return advance_terrain_y_across_cell(x, y, dx, dy, shape, destination_value, destination_flags,
        bound_flags, backup_value, backup_flags, has_backup_decode);
}

std::optional<std::uint8_t> resolve_terrain_group(
    std::uint8_t raw, std::optional<std::span<const std::uint8_t>> table) noexcept {
    const auto index = static_cast<std::uint8_t>(raw >> 5);
    if (!table) return index;
    if (table->size() < 8) return decline_at(__LINE__);
    return (*table)[index];
}

std::optional<std::uint32_t> terrain_vertical_shape(std::uint16_t index,
                                                     std::uint32_t x, std::uint32_t y) noexcept {
    if ((index & 3U) != 0 || index < 4 || index > 0x34) return (decline_at(-0x1000 - static_cast<int>(index)), decline_at(__LINE__));
    const auto shape = index / 4U;
    const auto local_x = x & 0x7ffffU;
    const auto local_y = y & 0x7ffffU;
    if (shape <= 4) return (local_x >> 2) + (shape - 1U) * 0x20000U - local_y;
    if (shape == 5) return local_x - local_y;
    if (shape <= 9) return 0x7ffffU - (shape - 6U) * 0x20000U - (local_x >> 2) - local_y;
    if (shape == 10) return 0x7ffffU - local_x - local_y;
    if (shape == 11) return (~y) & 0x7ffffU;
    return ~local_y;
}

std::optional<std::uint32_t> terrain_horizontal_shape(std::uint16_t index,
                                                       std::uint32_t x, std::uint32_t y) noexcept {
    // Jump table 0x09760A: 0x00 and 0x2C..0x38 are the no-intersection sentinel (0x0977BA); 0x28 is the falling
    // diagonal 0x0977A4. The walls 0x3C/0x40/0x44 read the solver's scratch flags 0x10C35C and 0x10C364 and are
    // not handled by this context-free entry.
    if (index==0x00 || index==0x2c || index==0x30 || index==0x34 || index==0x38) return 0x80000000U;
    const auto local_x = x & 0x7ffffU;
    const auto local_y = y & 0x7ffffU;
    if (index==0x28) return (~y & 0x7ffffU) - local_x;
    if ((index & 3U) != 0 || index < 4 || index > 0x24) return (decline_at(-0x1000 - static_cast<int>(index)), decline_at(__LINE__));
    const auto shape = index / 4U;
    if (shape <= 4) {
        const auto offset = local_y - (shape - 1U) * 0x20000U;
        if (offset >= 0x20000U) return 0x80000000U;
        return (offset << 2) + ~local_x;
    }
    if (shape == 5) return local_y + ~local_x;
    const auto lower = (9U - shape) * 0x20000U;
    const auto offset = local_y - lower;
    if (offset >= 0x20000U) return 0x80000000U;
    return ((0x20000U - offset) << 2) + ~local_x;
}

TerrainCellDecode decode_terrain_cell(std::uint8_t raw, std::uint8_t group,
                                      std::uint8_t field_435f, std::uint8_t field_435a,
                                      std::uint16_t flags) noexcept {
    auto shape = static_cast<std::uint16_t>(raw & 0x0fU);
    bool special = (raw & 0x10U) != 0;
    if (group == 1 && field_435f != 0) {
        shape = 0;
        special = false;
    }
    if (special) {
        flags |= 0x0008U;
        if (field_435a == 0) shape = 0;
    }
    return {(static_cast<std::uint32_t>(group) << 16) | (shape * 4U), flags,
            static_cast<std::uint8_t>(special ? 0xff : 0)};
}

namespace {
struct DynamicTerrainCellPlan { bool in_bounds; std::uint16_t index; std::uint8_t special, group; };
std::optional<DynamicTerrainCellPlan> plan_dynamic_terrain_cell(
    std::span<const std::uint8_t> descriptor, std::uint16_t x_px, std::uint16_t y_px) noexcept {
    if (descriptor.size() < 10) return decline_at(__LINE__);
    const auto signed_word = [](std::uint16_t value) { return value < 0x8000U ? static_cast<int>(value) : static_cast<int>(value)-0x10000; };
    const auto signed_byte = [](std::uint8_t value) { return value < 0x80U ? static_cast<int>(value) : static_cast<int>(value)-0x100; };
    const auto shift3 = [](int value) { return value >= 0 ? value / 8 : -((-value + 7) / 8); };
    const auto column = static_cast<std::uint16_t>(shift3(signed_word(x_px)) - signed_byte(descriptor[0]));
    const auto width = descriptor[2];
    if (column >= width) return DynamicTerrainCellPlan{false,0,width,0};
    const auto row = static_cast<std::uint16_t>(~static_cast<std::uint16_t>(
        shift3(signed_word(y_px)) - signed_byte(descriptor[1]) - descriptor[3]));
    if (row >= descriptor[3]) return DynamicTerrainCellPlan{false,0,width,0};
    const auto index = static_cast<std::uint16_t>(column + static_cast<unsigned>(row) * width);
    if ((index & 0x8000U) != 0) return decline_at(__LINE__);
    return DynamicTerrainCellPlan{true,index,descriptor[4],descriptor[5]};
}
} // namespace

std::optional<DynamicTerrainRaw> read_dynamic_terrain_cell(
    std::span<const std::uint8_t> descriptor, std::uint16_t x_px, std::uint16_t y_px) noexcept {
    const auto plan = plan_dynamic_terrain_cell(descriptor,x_px,y_px);
    if (!plan) return decline_at(__LINE__);
    if (!plan->in_bounds) return DynamicTerrainRaw{0,plan->special,false};
    if (static_cast<std::size_t>(plan->index) + 10U >= descriptor.size()) return decline_at(__LINE__);
    return DynamicTerrainRaw{(static_cast<std::uint32_t>(plan->group) << 16) | descriptor[10U+plan->index],plan->special,true};
}

std::optional<DynamicTerrainRaw> read_dynamic_terrain_cell_from_ranges(
    std::span<const TerrainDataRange> ranges, std::uint32_t object, std::uint16_t x_px, std::uint16_t y_px) noexcept {
    if (!valid_terrain_ranges(ranges)) return decline_at(__LINE__);
    const auto descriptor = read_terrain_word32(ranges,static_cast<std::uint64_t>(object)+0x26U);
    if (!descriptor || *descriptor == 0) return decline_at(__LINE__);
    std::array<std::uint8_t, 10> header{};
    if (!read_terrain_bytes(ranges,*descriptor,header)) return decline_at(__LINE__);
    const auto plan = plan_dynamic_terrain_cell(header,x_px,y_px);
    if (!plan) return decline_at(__LINE__);
    if (!plan->in_bounds) return DynamicTerrainRaw{0,plan->special,false};
    std::array<std::uint8_t, 1> tile{};
    if (!read_terrain_bytes(ranges,static_cast<std::uint64_t>(*descriptor)+10U+plan->index,tile)) return decline_at(__LINE__);
    return DynamicTerrainRaw{(static_cast<std::uint32_t>(plan->group) << 16) | tile[0],plan->special,true};
}

std::optional<TerrainCellDecode> decode_dynamic_terrain_cell(DynamicTerrainRaw raw,
    std::uint8_t field_435f, std::uint8_t field_435a, std::uint16_t flags) noexcept {
    const auto group = static_cast<std::uint16_t>(raw.packed_cell >> 16);
    auto tile = static_cast<std::uint16_t>(raw.packed_cell);
    bool special = raw.special != 0;
    if (group == 1U && field_435f != 0U) { tile = 0; special = false; }
    if (special) {
        flags |= 0x0008U;
        if (field_435a == 0U) tile = 0;
    }
    if (tile >= 0x12U) return decline_at(__LINE__);
    return TerrainCellDecode{(static_cast<std::uint32_t>(group) << 16) | (tile * 4U),flags,
        static_cast<std::uint8_t>(special ? 0xff : 0)};
}

std::uint16_t terrain_grid_offset(std::uint16_t x, std::uint16_t y) noexcept {
    const auto column = static_cast<unsigned>(x & 0x01f8U) << 3;
    const auto row = (static_cast<unsigned>(static_cast<std::uint16_t>(~y)) & 0x01f8U) >> 3;
    return static_cast<std::uint16_t>(0x86U + (column | row));
}

std::optional<TerrainCellDecode> lookup_terrain_grid_cell(
    std::uint32_t object_ptr, std::uint16_t x_px, std::uint16_t y_px,
    std::uint8_t field_435f, std::uint8_t field_435a, std::uint16_t flags,
    std::span<const std::uint8_t, 4096> grid,
    std::optional<std::span<const std::uint8_t>> group_table) noexcept {
    if (object_ptr == 0U) return TerrainCellDecode{0U, flags, 0U};
    if (object_ptr != kPrimaryTerrainGridObjectAddress &&
        object_ptr != kSecondaryTerrainGridObjectAddress) {
        return decline_at(__LINE__);
    }
    const auto offset = terrain_grid_offset(x_px, y_px);
    const auto raw = grid[static_cast<std::size_t>(offset - 0x86U)];
    const auto group = resolve_terrain_group(raw, group_table);
    if (!group) return decline_at(__LINE__);
    return decode_terrain_cell(raw, *group, field_435f, field_435a, flags);
}

std::optional<std::uint16_t> terrain_surface_orientation(std::uint16_t shape) noexcept {
    if ((shape & 3U) != 0 || shape > 0x44U) return decline_at(__LINE__);
    static constexpr std::uint16_t kOrientations[18] = {
        0x4000U, 0x4a00U, 0x4a00U, 0x4a00U, 0x4a00U, 0x6000U,
        0x3600U, 0x3600U, 0x3600U, 0x3600U, 0x2000U, 0x4000U,
        0x4000U, 0xc000U, 0x4000U, 0x4000U, 0x0000U, 0x8000U,
    };
    return kOrientations[shape / 4U];
}

TerrainSurfaceScanInitial initialize_terrain_surface_scan() noexcept {
    return {{0x80000000U, 0, 0x4000U, 0}, 0, 0xfff80000U, 0xff};
}

std::optional<TerrainSurfaceBest> select_terrain_surface(TerrainSurfaceBest best,
    std::uint32_t candidate_distance, std::uint32_t candidate_object, std::uint32_t candidate_cell) noexcept {
    if (candidate_distance == 0x80000000U || candidate_distance < best.distance) return best;
    const auto shape = static_cast<std::uint16_t>(candidate_cell);
    const auto orientation = terrain_surface_orientation(shape);
    if (!orientation) return decline_at(__LINE__);
    return TerrainSurfaceBest{candidate_distance, candidate_object,
        (candidate_cell & 0xffff0000U) | *orientation, shape};
}

std::optional<TerrainSurfaceCandidate> choose_terrain_surface_sample(TerrainSurfaceSample first,
    std::optional<TerrainSurfaceSample> second) noexcept {
    constexpr std::uint32_t sentinel = 0x80000000U;
    if (first.distance > sentinel) return TerrainSurfaceCandidate{true, false, first};
    if (!second) return decline_at(__LINE__);
    if (static_cast<std::uint16_t>(first.cell) == 0x3cU &&
        static_cast<std::uint16_t>(second->cell) == 0x3cU)
        return TerrainSurfaceCandidate{false, true, *second};
    auto sample = *second;
    if (sample.distance != sentinel) sample.distance -= 0x00080000U;
    return TerrainSurfaceCandidate{true, true, sample};
}

std::optional<TerrainSurfaceBest> apply_terrain_surface_sample(TerrainSurfaceBest best, std::uint32_t object,
    TerrainSurfaceSample first, std::optional<TerrainSurfaceSample> second) noexcept {
    const auto candidate = choose_terrain_surface_sample(first, second);
    if (!candidate) return decline_at(__LINE__);
    if (!candidate->reaches_comparison) return best;
    return select_terrain_surface(best, candidate->sample.distance, object, candidate->sample.cell);
}

TerrainMarkerTransition transition_terrain_marker(std::uint32_t cell, std::uint8_t marker,
    std::uint32_t mask, std::uint16_t flags) noexcept {
    auto shape=static_cast<std::uint16_t>(cell);
    if (shape==0x0038U) {
        marker=1; shape=0;
    } else if (marker==1) {
        marker=2;
        if (mask!=0) {
            const auto index=static_cast<std::uint16_t>(shape >> 2);
            if ((mask & (std::uint32_t{1} << (index & 31U)))!=0) {
                shape=0; flags=static_cast<std::uint16_t>(flags | 0x0020U);
            } else {
                shape=static_cast<std::uint16_t>(index << 2);
            }
        }
    }
    return {(cell & 0xffff0000U) | shape,flags,marker};
}

TerrainMarkerTransition transition_terrain_vertical_marker(std::uint32_t cell, std::uint16_t flags) noexcept {
    if (static_cast<std::uint16_t>(cell)==0x0038U) return {cell & 0xffff0000U,flags,1};
    return {cell,flags,0};
}

template <typename Lookup>
static std::optional<TerrainSurfaceProbeOutcome> probe_terrain_surface_with_lookup(TerrainSurfaceBest prior, std::uint32_t object,
    std::uint32_t x, std::uint32_t y, std::uint16_t flags, Lookup lookup) noexcept {
    const auto eval = [](std::uint16_t shape, std::uint32_t px, std::uint32_t py) -> std::optional<std::uint32_t> {
        if (shape == 0U || shape == 0x38U || shape == 0x40U || shape == 0x44U) return 0x80000000U;
        if (shape == 0x3cU) return (~py) & 0x7ffffU;
        return terrain_vertical_shape(shape, px, py);
    };
    const auto first_cell = lookup(static_cast<std::uint16_t>(x >> 16),static_cast<std::uint16_t>(y >> 16),flags);
    if (!first_cell) return decline_at(__LINE__);
    const auto first_filtered = filter_terrain_shape(static_cast<std::uint16_t>(first_cell->value), 0, 0xfff80000U, first_cell->flags);
    if (!first_filtered) return decline_at(__LINE__);
    flags = first_filtered->flags;
    const auto first_distance = eval(first_filtered->shape, x, y);
    if (!first_distance) return decline_at(__LINE__);
    const TerrainSurfaceSample first{(first_cell->value & 0xffff0000U) | first_filtered->shape, *first_distance};
    std::optional<TerrainSurfaceSample> second;
    if (*first_distance <= 0x80000000U) {
        const auto below_y = y - 0x00080000U;
        const auto second_cell = lookup(static_cast<std::uint16_t>(x >> 16),static_cast<std::uint16_t>(below_y >> 16),flags);
        if (!second_cell) return decline_at(__LINE__);
        const auto second_filtered = filter_terrain_shape(static_cast<std::uint16_t>(second_cell->value), 0, 0xfff80000U, second_cell->flags);
        if (!second_filtered) return decline_at(__LINE__);
        flags = second_filtered->flags;
        std::uint32_t distance = 0x80000000U;
        if (first_filtered->shape != 0x3cU || second_filtered->shape != 0x3cU) {
            const auto computed = eval(second_filtered->shape, x, below_y);
            if (!computed) return decline_at(__LINE__);
            distance = *computed;
        }
        second = TerrainSurfaceSample{(second_cell->value & 0xffff0000U) | second_filtered->shape, distance};
    }
    const auto best = apply_terrain_surface_sample(prior, object, first, second);
    if (!best) return decline_at(__LINE__);
    return TerrainSurfaceProbeOutcome{*best, flags};
}

static std::optional<TerrainSurfaceProbeOutcome> probe_terrain_surface_object(TerrainSurfaceBest prior, std::uint32_t object,
    std::uint32_t x, std::uint32_t y, std::uint16_t flags, std::uint8_t field_435f, std::uint8_t field_435a,
    std::span<const std::uint8_t, 4096> grid, std::optional<std::span<const std::uint8_t>> group_table) noexcept {
    if (object != kPrimaryTerrainGridObjectAddress && object != kSecondaryTerrainGridObjectAddress) return decline_at(__LINE__);
    return probe_terrain_surface_with_lookup(prior,object,x,y,flags,[&](std::uint16_t px,std::uint16_t py,std::uint16_t state) {
        return lookup_terrain_grid_cell(object,px,py,field_435f,field_435a,state,grid,group_table);
    });
}

std::optional<TerrainSurfaceProbeOutcome> probe_dynamic_terrain_surface(
    TerrainSurfaceBest prior, std::uint32_t object, std::uint32_t x, std::uint32_t y,
    std::uint16_t flags, std::uint8_t field_435f, std::uint8_t field_435a,
    std::span<const TerrainDataRange> ranges) noexcept {
    if (object == 0 || object == kPrimaryTerrainGridObjectAddress || object == kSecondaryTerrainGridObjectAddress) return decline_at(__LINE__);
    return probe_terrain_surface_with_lookup(prior,object,x,y,flags,[&](std::uint16_t px,std::uint16_t py,std::uint16_t state) -> std::optional<TerrainCellDecode> {
        const auto raw = read_dynamic_terrain_cell_from_ranges(ranges,object,px,py);
        return raw ? decode_dynamic_terrain_cell(*raw,field_435f,field_435a,state) : std::nullopt;
    });
}

std::optional<TerrainSurfaceProbeOutcome> probe_single_terrain_surface(std::uint32_t object,
    std::uint32_t x, std::uint32_t y, std::uint16_t flags, std::uint8_t field_435f, std::uint8_t field_435a,
    std::span<const std::uint8_t, 4096> grid, std::optional<std::span<const std::uint8_t>> group_table) noexcept {
    return probe_terrain_surface_object(initialize_terrain_surface_scan().best, object, x, y, flags,
        field_435f, field_435a, grid, group_table);
}

std::optional<GroundedSingleSurfacePreparation> prepare_grounded_single_surface(
    std::uint32_t object, std::uint32_t x, std::uint32_t y, std::uint16_t terrain_flags,
    std::uint8_t field_435f, std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::span<const std::uint8_t, 4096> grid, std::optional<std::span<const std::uint8_t>> group_table,
    std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table) noexcept {
    const auto field_435a = static_cast<std::uint8_t>((flags_13 & 0x20U) ? 0 : 0xff);
    const auto surface = probe_single_terrain_surface(object, x, y, terrain_flags, field_435f, field_435a, grid, group_table);
    if (!surface) return decline_at(__LINE__);
    const auto preparation = prepare_grounded_collision_from_surface(surface->best.distance, surface->best.shape,
        static_cast<std::uint16_t>(surface->best.cell), speed, flags_13, flags_14, mask_table, projection_table);
    if (!preparation) return decline_at(__LINE__);
    return GroundedSingleSurfacePreparation{*surface, *preparation};
}

std::optional<TerrainSurfaceProbeOutcome> probe_builtin_terrain_surfaces(
    std::span<const TerrainSurfaceObjectInput> objects, std::uint16_t flags,
    std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table) noexcept {
    if (objects.size() > 2) return decline_at(__LINE__);
    auto outcome = TerrainSurfaceProbeOutcome{initialize_terrain_surface_scan().best, flags};
    std::uint32_t previous = 0;
    for (const auto& object : objects) {
        if ((object.object != kPrimaryTerrainGridObjectAddress && object.object != kSecondaryTerrainGridObjectAddress) ||
            (previous != 0 && object.object <= previous)) return decline_at(__LINE__);
        const auto next = probe_terrain_surface_object(outcome.best, object.object, object.x, object.y, outcome.flags,
            field_435f, field_435a, object.grid, group_table);
        if (!next) return decline_at(__LINE__);
        outcome = *next;
        previous = object.object;
    }
    return outcome;
}

TerrainSurfacePosition rebase_terrain_surface_position(TerrainSurfacePosition position,
    std::optional<MotionReference> source, MotionReference destination) noexcept {
    if (source) { position.x += source->current_x; position.y += source->current_y; }
    position.x -= destination.current_x; position.y -= destination.current_y;
    return position;
}

std::optional<TerrainSurfaceProbeOutcome> probe_builtin_terrain_surfaces_world(
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> objects, std::uint16_t flags,
    std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table) noexcept {
    if (objects.size() > 2) return decline_at(__LINE__);
    auto outcome = TerrainSurfaceProbeOutcome{initialize_terrain_surface_scan().best, flags};
    std::uint32_t previous = 0;
    for (const auto& object : objects) {
        if ((object.object != kPrimaryTerrainGridObjectAddress && object.object != kSecondaryTerrainGridObjectAddress) ||
            (previous != 0 && object.object <= previous)) return decline_at(__LINE__);
        position = rebase_terrain_surface_position(position, source, object.reference);
        source = object.reference;
        const auto next = probe_terrain_surface_object(outcome.best, object.object, position.x, position.y,
            outcome.flags, field_435f, field_435a, object.grid, group_table);
        if (!next) return decline_at(__LINE__);
        outcome = *next;
        previous = object.object;
    }
    return outcome;
}

std::optional<DiscoveredSurfaceProbeOutcome> probe_discovered_builtin_surfaces(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> available, bool dynamic_selection_empty,
    std::uint16_t flags, std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table) noexcept {
    if (!dynamic_selection_empty || available.size() > 2) return decline_at(__LINE__);
    for (std::size_t i = 0; i < available.size(); ++i) {
        if (available[i].object != kPrimaryTerrainGridObjectAddress && available[i].object != kSecondaryTerrainGridObjectAddress) return decline_at(__LINE__);
        for (std::size_t j = 0; j < i; ++j) if (available[i].object == available[j].object) return decline_at(__LINE__);
    }
    DiscoveredSurfaceProbeOutcome result{{initialize_terrain_surface_scan().best,flags},{},0,0,position,source};
    auto cursor = initialize_terrain_iterator().cursor;
    for (;;) {
        const auto next = next_builtin_terrain_object(table,ranges,cursor);
        if (!next) return decline_at(__LINE__);
        if (next->dynamic_fallback) {
            result.fallback_cursor = next->next_cursor; result.last_position = position; result.last_reference = source;
            return result;
        }
        if (result.object_count >= result.objects.size() ||
            (result.object_count != 0 && next->object <= result.objects[result.object_count-1])) return decline_at(__LINE__);
        const TerrainSurfaceWorldObject* selected = nullptr;
        for (const auto& object : available) if (object.object == next->object) selected = &object;
        if (!selected) return decline_at(__LINE__);
        position = rebase_terrain_surface_position(position,source,selected->reference);
        source = selected->reference;
        const auto outcome = probe_terrain_surface_object(result.probe.best, selected->object, position.x, position.y,
            result.probe.flags, field_435f, field_435a, selected->grid, group_table);
        if (!outcome) return decline_at(__LINE__);
        result.probe = *outcome;
        result.objects[result.object_count++] = selected->object;
        cursor = next->next_cursor;
    }
}

std::optional<CheckedSurfaceProbeOutcome> probe_checked_terrain_surfaces(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> available, std::uint32_t first_dynamic_record,
    std::uint8_t actor_slot, std::uint32_t actor_reference, std::uint16_t flags,
    std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table) noexcept {
    const auto discovered = probe_discovered_builtin_surfaces(table,ranges,position,source,available,true,
        flags,field_435f,field_435a,group_table);
    if (!discovered) return decline_at(__LINE__);
    const auto sweep = terrain_sweep_bounds(discovered->last_position.x,discovered->last_position.y,
        0,0xfff80000U,discovered->last_reference);
    const auto next = next_terrain_object_from_ranges(table,ranges,discovered->fallback_cursor,
        first_dynamic_record,0,actor_slot,actor_reference,sweep);
    if (!next || !next->dynamic_fallback || next->object != 0) return decline_at(__LINE__);
    return CheckedSurfaceProbeOutcome{*discovered,next->next_dynamic_index,sweep};
}

std::optional<SelectedDynamicSurfaceOutcome> probe_selected_dynamic_surfaces(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> available, std::uint32_t first_dynamic_record,
    std::uint8_t actor_slot, std::uint32_t actor_reference, std::uint16_t flags,
    std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table) noexcept {
    auto discovered = probe_discovered_builtin_surfaces(table, ranges, position, source, available,
        true, flags, field_435f, field_435a, group_table);
    if (!discovered) return decline_at(__LINE__);
    auto sweep = terrain_sweep_bounds(discovered->last_position.x, discovered->last_position.y,
        0, 0xfff80000U, discovered->last_reference);
    const auto selected = next_terrain_object_from_ranges(table, ranges, discovered->fallback_cursor,
        first_dynamic_record, 0, actor_slot, actor_reference, sweep);
    if (!selected || !selected->dynamic_fallback || selected->object == 0) return decline_at(__LINE__);
    const auto candidate = resolve_terrain_candidate(ranges, selected->object);
    if (!candidate || !candidate->descriptor) return decline_at(__LINE__);
    position = rebase_terrain_surface_position(discovered->last_position, discovered->last_reference, candidate->motion);
    const auto probe = probe_dynamic_terrain_surface(discovered->probe.best, selected->object,
        position.x, position.y, discovered->probe.flags, field_435f, field_435a, ranges);
    if (!probe) return decline_at(__LINE__);
    sweep = terrain_sweep_bounds(position.x, position.y, 0, 0xfff80000U, candidate->motion);
    const auto end = next_terrain_object_from_ranges(table, ranges, selected->next_cursor,
        first_dynamic_record, selected->next_dynamic_index, actor_slot, actor_reference, sweep);
    if (!end || !end->dynamic_fallback || end->object != 0) return decline_at(__LINE__);
    discovered->probe = *probe;
    discovered->last_position = position;
    discovered->last_reference = candidate->motion;
    return SelectedDynamicSurfaceOutcome{*discovered, selected->object, end->next_dynamic_index};
}

std::optional<MultiDynamicSurfaceOutcome> probe_multi_dynamic_surfaces(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> available, std::uint32_t first_dynamic_record,
    std::uint8_t actor_slot, std::uint32_t actor_reference, std::uint16_t flags,
    std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table) noexcept {
    if (first_dynamic_record == 0) return decline_at(__LINE__);
    auto discovered = probe_discovered_builtin_surfaces(table, ranges, position, source, available,
        true, flags, field_435f, field_435a, group_table);
    if (!discovered) return decline_at(__LINE__);
    MultiDynamicSurfaceOutcome result{*discovered, {}, 0, 0};
    auto cursor = discovered->fallback_cursor;
    auto index = std::uint16_t{0};
    for (;;) {
        const auto sweep = terrain_sweep_bounds(result.discovered.last_position.x, result.discovered.last_position.y,
            0, 0xfff80000U, result.discovered.last_reference);
        const auto next = next_terrain_object_from_ranges(table, ranges, cursor,
            first_dynamic_record, index, actor_slot, actor_reference, sweep);
        if (!next || !next->dynamic_fallback) return decline_at(__LINE__);
        if (next->object == 0) {
            result.next_dynamic_index = next->next_dynamic_index;
            return result;
        }
        if (result.dynamic_count >= result.dynamic_objects.size() || next->next_dynamic_index <= index)
            return decline_at(__LINE__);
        const auto candidate = resolve_terrain_candidate(ranges, next->object);
        if (!candidate || !candidate->descriptor) return decline_at(__LINE__);
        position = rebase_terrain_surface_position(result.discovered.last_position,
            result.discovered.last_reference, candidate->motion);
        const auto probe = probe_dynamic_terrain_surface(result.discovered.probe.best, next->object,
            position.x, position.y, result.discovered.probe.flags, field_435f, field_435a, ranges);
        if (!probe) return decline_at(__LINE__);
        result.dynamic_objects[result.dynamic_count++] = next->object;
        result.discovered.probe = *probe;
        result.discovered.last_position = position;
        result.discovered.last_reference = candidate->motion;
        cursor = next->next_cursor;
        index = next->next_dynamic_index;
    }
}

// P1 0x097606 / 0x09782A including the walls, whose distance reads the solver's scratch: 0x10C35C (set: no
// intersection) and the direction flag 0x10C364.
static std::optional<std::uint32_t> horizontal_shape_in_solver(std::uint16_t index, std::uint32_t x, std::uint32_t y,
    std::uint8_t field_435c, std::uint8_t negative) noexcept {
    if (index == 0x3cU || index == 0x40U || index == 0x44U) {
        if (field_435c != 0U) return 0x80000000U;                                        // 0x0977C2 / DE / FA
        if (index == 0x40U || (index == 0x3cU && negative == 0U)) return ~(x & 0x7ffffU);
        return (~x) & 0x7ffffU;
    }
    return terrain_horizontal_shape(index, x, y);
}

static std::optional<std::uint32_t> vertical_shape_in_solver(std::uint16_t index, std::uint32_t x, std::uint32_t y,
    std::uint8_t field_435c, std::uint8_t negative) noexcept {
    if (index == 0x00U || index == 0x38U || index == 0x40U || index == 0x44U) return 0x80000000U;   // 0x0979A0
    if (index == 0x3cU) {                                                                        // 0x0979A8
        if (field_435c != 0U) return 0x80000000U;
        return negative == 0U ? ~(y & 0x7ffffU) : ((~y) & 0x7ffffU);
    }
    return terrain_vertical_shape(index, x, y);
}

std::optional<std::uint32_t> terrain_vertical_shape_with_walls(std::uint16_t index, std::uint32_t x, std::uint32_t y,
    std::uint8_t field_435c, std::uint8_t negative) noexcept {
    return vertical_shape_in_solver(index, x, y, field_435c, negative);
}

// P1 0x098156..0x0981F1 with the axis steps 0x097C92..0x097F3F (X) and 0x097F40..0x098155 (Y), translated as
// written. D0..D3 are x, y, dx, dy; the scratch the steps share is the current cell 0x10C36A (group:shape), the
// marker 0x10C368, the collision flags 0x10C366, the direction flag 0x10C364, the boundary bytes 0x10C376 and
// the accumulator 0x10C37A. `lookup` is 0x0974BC on the loop's object.
template <typename Lookup>
static std::optional<TerrainCollisionLoopOutcome> solve_terrain_collision_with_lookup(
    TerrainCollisionLoopInput input, Lookup lookup) noexcept {
    std::uint32_t x = input.x, y = input.y, dx = input.dx, dy = input.dy;
    std::uint16_t flags = input.flags;
    std::uint32_t bound_flags = input.bound_flags;
    std::uint8_t negative = input.initial_negative_direction;
    std::uint8_t marker = 0U;
    std::uint32_t cell = 0U;
    const auto shape_of = [&]() { return static_cast<std::uint16_t>(cell); };
    const auto group_of = [&]() { return static_cast<std::uint16_t>(cell >> 16); };
    const auto sign = [](std::uint32_t v) { return (v & 0x80000000U) != 0U; };

    // Cell lookup with the marker handling of the X steps (0x097D0C..0x097D55) or the Y steps (0x097FBA..).
    const auto lookup_x = [&]() -> std::optional<std::uint32_t> {
        const auto d = lookup(static_cast<std::uint16_t>(x >> 16), static_cast<std::uint16_t>(y >> 16), flags);
        if (!d) return std::nullopt;
        flags = d->flags;
        auto v = d->value;
        if (static_cast<std::uint16_t>(v) == 0x38U) {
            marker = 1U;
            v &= 0xffff0000U;
        } else if (marker == 1U) {
            marker = 2U;
            if (input.marker_mask != 0U) {
                const auto bit = (static_cast<std::uint16_t>(v) >> 2U) & 31U;
                if ((input.marker_mask >> bit) & 1U) {
                    v &= 0xffff0000U;
                    flags |= 0x0020U;
                }
            }
        }
        cell = v;
        return v;
    };
    const auto lookup_y = [&]() -> std::optional<std::uint32_t> {
        const auto d = lookup(static_cast<std::uint16_t>(x >> 16), static_cast<std::uint16_t>(y >> 16), flags);
        if (!d) return std::nullopt;
        flags = d->flags;
        auto v = d->value;
        if (static_cast<std::uint16_t>(v) == 0x38U) {
            marker = 1U;
            v &= 0xffff0000U;
        } else {
            marker = 0U;
        }
        cell = v;
        return v;
    };
    // Move along an axis by `delta`; a move that leaves the 8-px cell looks the new cell up.
    const auto move = [&](std::uint32_t& position, std::uint32_t delta, bool horizontal)
        -> std::optional<std::optional<std::uint32_t>> {
        const auto inside = (position & 0x7ffffU) + delta;
        position += delta;
        if (static_cast<std::uint16_t>(inside >> 16) < 8U) return std::optional<std::uint32_t>{};
        const auto v = horizontal ? lookup_x() : lookup_y();
        if (!v) return std::nullopt;
        return std::optional<std::uint32_t>{*v};
    };
    const auto filter = [&](std::uint16_t shape) -> std::optional<std::uint16_t> {
        const auto f = filter_terrain_shape(shape, dx, dy, flags);
        if (!f) return std::nullopt;
        flags = f->flags;
        return f->shape;
    };
    const auto project = [&](std::uint16_t shape, bool vertical) {
        const auto p = project_terrain_velocity(shape, dx, dy, flags, group_of(), bound_flags, vertical);
        if (!p) return false;
        dx = p->dx; dy = p->dy; flags = p->flags; bound_flags = p->bound_flags;
        return true;
    };

    // One axis step. Returns D7 (the caller only tests its low byte).
    const auto step = [&](bool horizontal) -> std::optional<std::uint32_t> {
        auto& position = horizontal ? x : y;
        auto& delta = horizontal ? dx : dy;
        const auto distance_of = [&](std::uint16_t shape) {
            return horizontal ? horizontal_shape_in_solver(shape, x, y, input.field_435c, negative)
                              : vertical_shape_in_solver(shape, x, y, input.field_435c, negative);
        };
        negative = sign(delta) ? 0xffU : 0U;
        if (delta == 0U) return 0U;
        if (const auto shape = shape_of(); shape != 0U) {
            const auto d = distance_of(shape);
            if (!d) return std::nullopt;
            if (*d != 0x80000000U && !sign(*d ^ delta)) {
                auto distance = *d;
                if (sign(distance)) ++distance;
                if (distance == 0U) {                       // at the surface: keep the filtered shape
                    const auto f = filter(shape);
                    if (!f) return std::nullopt;
                    cell = (cell & 0xffff0000U) | *f;
                    if (*f != 0U && !project(*f, !horizontal)) return std::nullopt;
                    return 0xffffffffU;
                }
                if (sign((distance - delta) ^ distance)) {  // reaches the surface within this move
                    if (!move(position, distance, horizontal)) return std::nullopt;
                    delta -= distance;
                    const auto f = filter(shape);
                    if (!f) return std::nullopt;
                    if (*f != 0U && !project(*f, !horizontal)) return std::nullopt;
                    return 0xffffffffU;
                }
                if (!move(position, delta, horizontal)) return std::nullopt;   // the whole move stays short of it
                delta = 0U;
                return 0U;
            }
        }
        // Open cell, no intersection, or moving away: at most one cell (0x80000) per step.
        const auto full = delta;
        if (static_cast<std::int32_t>(delta) > 0x80000) delta = 0x80000U;
        else if (static_cast<std::int32_t>(delta) < -0x80000) delta = 0xfff80000U;
        const auto remainder = full - delta;
        const auto old_shape = shape_of();
        const auto moved = move(position, delta, horizontal);
        if (!moved) return std::nullopt;
        const std::uint32_t d7 = moved->value_or(0U);
        delta = remainder;
        const auto new_shape = static_cast<std::uint16_t>(d7);
        if (old_shape == 0x3cU && new_shape == 0x3cU) return 0U;
        if (new_shape == 0U) return d7;
        const auto d = distance_of(new_shape);
        if (!d) return std::nullopt;
        if (*d == 0x80000000U) return 0x80000000U;
        auto distance = *d;
        if (!sign(distance)) ++distance;
        negative = static_cast<std::uint8_t>(negative ^ (sign(distance) ? 0xffU : 0U));
        if (negative == 0U) return distance;
        delta -= distance;                                  // entered the shape: back out by `distance`
        const auto f = filter(shape_of());
        if (!f) return std::nullopt;
        if (*f == 0U) {
            delta += distance;
            return 0xffffffffU;
        }
        if (!project(*f, !horizontal)) return std::nullopt;
        if (!move(position, distance, horizontal)) return std::nullopt;
        return 0xffffffffU;
    };

    // 0x098156: the starting cell.
    {
        const auto d = lookup(static_cast<std::uint16_t>(x >> 16), static_cast<std::uint16_t>(y >> 16), flags);
        if (!d) return decline_at(__LINE__);
        flags = d->flags;
        cell = d->value;
        if (shape_of() == 0x38U) marker = 1U;
        if (shape_of() == 0x3cU) flags |= 0x0200U;
    }
    std::uint32_t accumulator = 0U;
    std::uint32_t steps = 0U;
    const auto magnitude = [](std::uint32_t v) { return (v & 0x80000000U) ? 0U - v : v; };
    while ((dx | dy) != 0U) {
        if (++steps > 0x10000U) return decline_at(__LINE__);    // no limit in the original; 32,768 pixels take 8,192 steps
        if ((accumulator & 0x80000000U) == 0U) {
            const auto r = step(true);
            if (!r) return decline_at(__LINE__);
            if ((*r & 0xffU) != 0U) accumulator = 0U;
            if (dx == 0U) accumulator = 0U;
            accumulator -= magnitude(dy);
        } else {
            const auto r = step(false);
            if (!r) return decline_at(__LINE__);
            if ((*r & 0xffU) != 0U) accumulator = 0U;
            if (dy == 0U) accumulator = 0U;
            accumulator += magnitude(dx);
        }
    }
    return TerrainCollisionLoopOutcome{x, y, dx, dy, accumulator, group_of(), shape_of(), flags, bound_flags, marker,
        negative, steps};
}

std::optional<TerrainCollisionLoopOutcome> solve_terrain_collision(
    TerrainCollisionLoopInput input, std::span<const std::uint8_t,4096> grid,
    std::optional<std::span<const std::uint8_t>> group_table) noexcept {
    return solve_terrain_collision_with_lookup(input,[&](std::uint16_t x,std::uint16_t y,std::uint16_t flags) {
        return lookup_terrain_grid_cell(input.object_ptr,x,y,input.field_435f,input.field_435a,flags,grid,group_table);
    });
}

std::optional<TerrainCollisionLoopOutcome> solve_dynamic_terrain_collision(
    TerrainCollisionLoopInput input, std::span<const TerrainDataRange> ranges) noexcept {
    if (input.object_ptr == 0 || input.object_ptr == kPrimaryTerrainGridObjectAddress ||
        input.object_ptr == kSecondaryTerrainGridObjectAddress) return decline_at(__LINE__);
    return solve_terrain_collision_with_lookup(input,[&](std::uint16_t x,std::uint16_t y,std::uint16_t flags)
        -> std::optional<TerrainCellDecode> {
        const auto raw = read_dynamic_terrain_cell_from_ranges(ranges,input.object_ptr,x,y);
        return raw ? decode_dynamic_terrain_cell(*raw,input.field_435f,input.field_435a,flags) : std::nullopt;
    });
}

template <typename Lookup>
static std::optional<TerrainGroundSnapProbe> probe_ground_with_lookup(
    std::uint32_t object_ptr, std::uint32_t x, std::uint32_t y,
    std::uint16_t flags, std::uint8_t field_435c, Lookup lookup) noexcept {
    std::uint32_t best_distance = 0x80000000U;
    std::uint32_t best_cell = 0x00004000U;
    std::uint16_t best_shape = 0U;
    std::uint16_t group = 0U;
    constexpr std::uint8_t kNegativeDirection = 0xffU;
    if (object_ptr == 0U) {
        return TerrainGroundSnapProbe{best_distance, best_cell, best_shape, group, flags, kNegativeDirection};
    }
    // 0x098596: with flag 0x20 (a terrain marker blanked the cell, 0x097D3C) the first cell counts as empty without a
    // lookup; the cell 8 pixels below is still tested.
    const bool blanked = (flags & 0x0020U) != 0U;

    const auto eval_vertical = [field_435c](std::uint16_t s, std::uint32_t px, std::uint32_t py) -> std::optional<std::uint32_t> {
        if (s == 0U || s == 0x0038U || s == 0x0040U || s == 0x0044U) return 0x80000000U;
        if (s == 0x003cU) return field_435c != 0U ? 0x80000000U : (~py) & 0x7ffffU;
        return terrain_vertical_shape(s, px, py);
    };

    std::uint16_t shape1 = 0U, shape = 0U;
    if (!blanked) {
        const auto cell1 = lookup(static_cast<std::uint16_t>(x >> 16), static_cast<std::uint16_t>(y >> 16), flags);
        if (!cell1) return decline_at(__LINE__);
        group = static_cast<std::uint16_t>(cell1->value >> 16);
        shape1 = static_cast<std::uint16_t>(cell1->value & 0xffffU);
        flags = cell1->flags;
        const auto filtered1 = filter_terrain_shape(shape1, 0U, 0xfff80000U, flags);
        if (!filtered1) return decline_at(__LINE__);
        shape = filtered1->shape;
        flags = filtered1->flags;
    }

    const auto dist1 = eval_vertical(shape, x, y);
    if (!dist1) return decline_at(__LINE__);
    auto dist = *dist1;

    if (dist <= 0x80000000U) {
        const auto y_below = y - 0x00080000U;
        const auto cell2 = lookup(static_cast<std::uint16_t>(x >> 16), static_cast<std::uint16_t>(y_below >> 16), flags);
        if (!cell2) return decline_at(__LINE__);
        group = static_cast<std::uint16_t>(cell2->value >> 16);
        const auto shape2 = static_cast<std::uint16_t>(cell2->value & 0xffffU);
        flags = cell2->flags;

        if (shape1 == 0x003cU && shape2 == 0x003cU) {
            shape = shape2;
            dist = 0x80000000U;
        } else {
            const auto filtered2 = filter_terrain_shape(shape2, 0U, 0xfff80000U, flags);
            if (!filtered2) return decline_at(__LINE__);
            shape = filtered2->shape;
            flags = filtered2->flags;
            const auto dist2 = eval_vertical(shape, x, y_below);
            if (!dist2) return decline_at(__LINE__);
            dist = *dist2;
            if (dist != 0x80000000U) dist -= 0x00080000U;
        }
    }

    if (dist > 0x80000000U && dist > best_distance) {
        best_distance = dist;
        best_shape = shape;
        const auto orient = terrain_surface_orientation(shape);
        if (!orient) return decline_at(__LINE__);
        best_cell = (static_cast<std::uint32_t>(group) << 16) | *orient;
    }

    return TerrainGroundSnapProbe{best_distance, best_cell, best_shape, group, flags, kNegativeDirection};
}

std::optional<TerrainGroundSnapProbe> probe_terrain_ground_snap(
    std::uint32_t object_ptr, std::uint32_t x, std::uint32_t y,
    std::uint16_t flags, std::uint8_t field_435f, std::uint8_t field_435a,
    std::span<const std::uint8_t, 4096> grid,
    std::optional<std::span<const std::uint8_t>> group_table, std::uint8_t field_435c) noexcept {
    return probe_ground_with_lookup(object_ptr,x,y,flags,field_435c,[&](std::uint16_t px,std::uint16_t py,std::uint16_t state) {
        return lookup_terrain_grid_cell(object_ptr,px,py,field_435f,field_435a,state,grid,group_table);
    });
}

std::optional<TerrainSurfaceProbeOutcome> probe_dynamic_ground_surface(
    TerrainSurfaceBest prior, std::uint32_t object, std::uint32_t x, std::uint32_t y,
    std::uint16_t flags, std::uint8_t field_435f, std::uint8_t field_435a,
    std::span<const TerrainDataRange> ranges, std::uint8_t field_435c) noexcept {
    if (object == 0 || object == kPrimaryTerrainGridObjectAddress || object == kSecondaryTerrainGridObjectAddress) return decline_at(__LINE__);
    const auto candidate = probe_ground_with_lookup(object,x,y,flags,field_435c,
        [&](std::uint16_t px,std::uint16_t py,std::uint16_t state) -> std::optional<TerrainCellDecode> {
            const auto raw = read_dynamic_terrain_cell_from_ranges(ranges,object,px,py);
            return raw ? decode_dynamic_terrain_cell(*raw,field_435f,field_435a,state) : std::nullopt;
        });
    if (!candidate) return decline_at(__LINE__);
    if (candidate->best_distance > prior.distance)
        prior = {candidate->best_distance,object,candidate->best_cell,candidate->best_shape};
    return TerrainSurfaceProbeOutcome{prior,candidate->flags};
}

std::optional<TerrainSurfaceProbeOutcome> probe_builtin_ground_surfaces_world(
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> objects, bool dynamic_selection_empty,
    std::uint16_t flags, std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table, std::uint8_t field_435c) noexcept {
    if (!dynamic_selection_empty || objects.size() > 2) return decline_at(__LINE__);
    auto result = TerrainSurfaceProbeOutcome{initialize_terrain_surface_scan().best, flags};
    std::uint32_t previous = 0;
    for (const auto& object : objects) {
        if ((object.object != kPrimaryTerrainGridObjectAddress && object.object != kSecondaryTerrainGridObjectAddress) ||
            (previous != 0 && object.object <= previous)) return decline_at(__LINE__);
        position = rebase_terrain_surface_position(position, source, object.reference);
        source = object.reference;
        const auto candidate = probe_terrain_ground_snap(object.object, position.x, position.y,
            result.flags, field_435f, field_435a, object.grid, group_table, field_435c);
        if (!candidate) return decline_at(__LINE__);
        result.flags = candidate->flags;
        if (candidate->best_distance > result.best.distance) {
            result.best = {candidate->best_distance, object.object, candidate->best_cell, candidate->best_shape};
        }
        previous = object.object;
    }
    return result;
}

std::optional<MultiDynamicSurfaceOutcome> probe_discovered_ground_surfaces(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> available, std::uint32_t first_dynamic_record,
    std::uint8_t actor_slot, std::uint32_t actor_reference, std::uint16_t flags,
    std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table, std::uint8_t field_435c) noexcept {
    if (first_dynamic_record == 0 || available.size() > 2) return decline_at(__LINE__);
    for (std::size_t i = 0; i < available.size(); ++i) {
        if (available[i].object != kPrimaryTerrainGridObjectAddress && available[i].object != kSecondaryTerrainGridObjectAddress) return decline_at(__LINE__);
        for (std::size_t j = 0; j < i; ++j) if (available[i].object == available[j].object) return decline_at(__LINE__);
    }
    MultiDynamicSurfaceOutcome result{{{initialize_terrain_surface_scan().best,flags},{},0,0,position,source},{},0,0};
    auto cursor = initialize_terrain_iterator().cursor;
    for (;;) {
        const auto next = next_builtin_terrain_object(table,ranges,cursor);
        if (!next) return decline_at(__LINE__);
        if (next->dynamic_fallback) { result.discovered.fallback_cursor = next->next_cursor; cursor = next->next_cursor; break; }
        if (result.discovered.object_count >= result.discovered.objects.size() ||
            (result.discovered.object_count && next->object <= result.discovered.objects[result.discovered.object_count-1])) return decline_at(__LINE__);
        const TerrainSurfaceWorldObject* selected = nullptr;
        for (const auto& object : available) if (object.object == next->object) selected = &object;
        if (!selected) return decline_at(__LINE__);
        position = rebase_terrain_surface_position(position,source,selected->reference);
        source = selected->reference;
        const auto candidate = probe_terrain_ground_snap(selected->object,position.x,position.y,
            result.discovered.probe.flags,field_435f,field_435a,selected->grid,group_table,field_435c);
        if (!candidate) return decline_at(__LINE__);
        result.discovered.probe.flags = candidate->flags;
        if (candidate->best_distance > result.discovered.probe.best.distance)
            result.discovered.probe.best = {candidate->best_distance,selected->object,candidate->best_cell,candidate->best_shape};
        result.discovered.objects[result.discovered.object_count++] = selected->object;
        cursor = next->next_cursor;
    }
    auto index = std::uint16_t{0};
    for (;;) {
        const auto sweep = terrain_sweep_bounds(position.x,position.y,0,0xfff80000U,source);
        const auto next = next_terrain_object_from_ranges(table,ranges,cursor,first_dynamic_record,index,actor_slot,actor_reference,sweep);
        if (!next || !next->dynamic_fallback) return decline_at(__LINE__);
        if (next->object == 0) {
            result.next_dynamic_index = next->next_dynamic_index;
            result.discovered.last_position = position; result.discovered.last_reference = source;
            return result;
        }
        if (result.dynamic_count >= result.dynamic_objects.size() || next->next_dynamic_index <= index) return decline_at(__LINE__);
        const auto candidate = resolve_terrain_candidate(ranges,next->object);
        if (!candidate || !candidate->descriptor) return decline_at(__LINE__);
        position = rebase_terrain_surface_position(position,source,candidate->motion);
        source = candidate->motion;
        const auto probe = probe_dynamic_ground_surface(result.discovered.probe.best,next->object,position.x,position.y,
            result.discovered.probe.flags,field_435f,field_435a,ranges,field_435c);
        if (!probe) return decline_at(__LINE__);
        result.discovered.probe = *probe;
        result.dynamic_objects[result.dynamic_count++] = next->object;
        cursor = next->next_cursor; index = next->next_dynamic_index;
    }
}

TerrainGroundSnapCommit commit_terrain_ground_snap(
    std::uint32_t initial_x, std::uint32_t initial_y,
    std::uint32_t actual_dx, std::uint32_t actual_dy,
    std::uint32_t dy, std::uint8_t field_435b,
    const TerrainGroundSnapProbe& probe) noexcept {
    const auto x = initial_x + actual_dx;
    auto y = initial_y + actual_dy;
    auto flags = probe.flags;
    bool snapped = false;

    if (probe.best_distance == 0xffffffffU) {
        flags |= 0x0001U;
    } else if (probe.best_distance != 0x80000000U) {
        if (field_435b != 0U || ((flags & 0x0004U) != 0U && (dy & 0x80000000U) != 0U)) {
            y += probe.best_distance + 1U;
            flags |= 0x0001U;
            snapped = true;
        }
    }

    const auto out_dx = x - initial_x;
    const auto out_dy = y - initial_y;
    return TerrainGroundSnapCommit{
        x, y, out_dx, out_dy, probe.best_cell, flags, static_cast<std::uint8_t>(flags & 0xffU), snapped};
}

std::optional<TerrainCollisionDriverOutcome> drive_terrain_collision(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject> objects) noexcept {
    if (objects.size() > 1 || ((input.bounds.enabled != 0) != (input.field_435f != 0))) return decline_at(__LINE__);
    if (!objects.empty() && objects.front().object_ptr != kPrimaryTerrainGridObjectAddress &&
        objects.front().object_ptr != kSecondaryTerrainGridObjectAddress) return decline_at(__LINE__);
    RebasedMotion motion{input.x, input.y, clamp_player_collision_delta(input.dx), clamp_player_collision_delta(input.dy)};
    motion = rebase_motion(motion, input.parent_ptr ? std::optional{input.parent_reference} : std::nullopt, std::nullopt, false);
    const auto initial_x = motion.x, initial_y = motion.y;
    auto bounded = bound_motion(motion.x, motion.y, {motion.delta_x, motion.delta_y, 0}, input.bounds);
    motion.delta_x = bounded.delta_x; motion.delta_y = bounded.delta_y;
    auto bound_flags = bounded.flags;
    if (objects.empty()) {
        TerrainCollisionDriverOutcome result{};
        result.x = motion.x + motion.delta_x - input.default_parent_reference.current_x;
        result.y = motion.y + motion.delta_y - input.default_parent_reference.current_y;
        result.dx = result.x - (initial_x - input.default_parent_reference.previous_x);
        result.dy = result.y - (initial_y - input.default_parent_reference.previous_y);
        result.parent_ptr = kDefaultTerrainParentAddress;
        result.surface = 0x00004000U;
        result.bound_flags = bound_flags;
        return result;
    }
    const auto& object = objects.front();
    std::uint16_t flags = 0;
    auto retry = initialize_terrain_retry();
    std::uint32_t current_parent = 0;
    std::optional<MotionReference> current_reference;
    TerrainCollisionDriverOutcome result{};
    for (;;) {
        motion = rebase_motion(motion, current_reference, object.reference, current_parent == object.object_ptr);
        current_parent = object.object_ptr;
        current_reference = object.reference;
        if (retry.previous_object == current_parent) break;
        if (result.pass_count == result.passes.size()) return decline_at(__LINE__);
        const auto before = motion;
        TerrainCollisionLoopInput loop_input{object.object_ptr,motion.x,motion.y,motion.delta_x,motion.delta_y,
                                             flags,bound_flags,input.field_435f,input.field_435a};
        loop_input.reject_mask_marker=input.reject_mask_marker;
        loop_input.enable_open_marker_transition=input.enable_open_marker_transition;
        loop_input.marker_mask=input.marker_mask;
        loop_input.field_435c=input.field_435c;
        const auto solved = solve_terrain_collision(loop_input,object.grid,object.group_table);
        if (!solved) return decline_at(__LINE__);
        result.passes[result.pass_count++] = {object.object_ptr,before.x,before.y,before.delta_x,before.delta_y,
                                               flags,bound_flags,solved->x,solved->y,solved->flags};
        bound_flags = solved->bound_flags;
        const auto post = terrain_post_loop(before.x,before.y,solved->x,solved->y,solved->shape,solved->flags);
        motion = {post.x,post.y,post.delta_x,post.delta_y};
        const auto decision = decide_terrain_retry(post.delta_x,post.delta_y,before.delta_x,before.delta_y,
            object.object_ptr,retry.previous_object,bound_flags,post.flags,retry.first_pass);
        retry.previous_object = decision.previous_object;
        retry.first_pass = decision.first_pass;
        flags = decision.flags;
        if (decision.stop_at_bounds) { flags |= 0x0080U; break; }
        if (retry.first_pass != 0) break;
        motion = rebase_motion(motion, current_reference, std::nullopt, false);
        current_parent = 0;
        current_reference.reset();
        bounded = bound_motion(motion.x,motion.y,{motion.delta_x,motion.delta_y,bound_flags},input.bounds);
        motion.delta_x = bounded.delta_x; motion.delta_y = bounded.delta_y;
        bound_flags = bounded.flags;
        if ((bound_flags >> 16) == 0xffffU || (bound_flags & 0xffffU) == 0xffffU ||
            (motion.delta_x == retry.previous_dx && motion.delta_y == retry.previous_dy)) {
            flags |= 0x0080U;
            break;
        }
        retry.previous_dx = motion.delta_x; retry.previous_dy = motion.delta_y; retry.first_pass = 0xff;
    }

    auto final_world_x = motion.x + motion.delta_x;
    auto final_world_y = motion.y + motion.delta_y;
    if (current_reference) {
        final_world_x += current_reference->current_x;
        final_world_y += current_reference->current_y;
    }
    const auto probe = probe_terrain_ground_snap(object.object_ptr, final_world_x - object.reference.current_x,
        final_world_y - object.reference.current_y, flags,input.field_435f,input.field_435a,object.grid,object.group_table,
        input.field_435c);
    if (!probe) return decline_at(__LINE__);
    flags = probe->flags;
    auto next_parent = kDefaultTerrainParentAddress;
    auto next_reference = input.default_parent_reference;
    bool snapped = false;
    if (probe->best_distance == 0xffffffffU) {
        flags |= 0x0001U;
        if ((probe->best_cell >> 16) != 4U) { next_parent = object.object_ptr; next_reference = object.reference; }
    } else if (probe->best_distance != 0x80000000U &&
               (input.field_435b != 0 || ((flags & 0x0004U) != 0 && (motion.delta_y & 0x80000000U) != 0))) {
        final_world_y += probe->best_distance + 1U;
        flags |= 0x0001U;
        snapped = true;
        if ((probe->best_cell >> 16) != 4U) { next_parent = object.object_ptr; next_reference = object.reference; }
    }
    const auto start_x = initial_x - next_reference.previous_x;
    const auto start_y = initial_y - next_reference.previous_y;
    result.x = final_world_x - next_reference.current_x;
    result.y = final_world_y - next_reference.current_y;
    result.dx = result.x - start_x;
    result.dy = result.y - start_y;
    result.parent_ptr = next_parent;
    result.surface = probe->best_cell;
    result.flags = flags;
    result.bound_flags = bound_flags;
    result.status = static_cast<std::uint8_t>(flags);
    result.snapped = snapped;
    return result;
}

std::optional<GroundedSingleObjectCollision> drive_grounded_single_object(
    TerrainCollisionDriverInput input, const TerrainCollisionObject& object,
    std::uint32_t scan_x, std::uint32_t scan_y, std::uint16_t scan_flags,
    std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table) noexcept {
    const auto grounded=prepare_grounded_single_surface(object.object_ptr,scan_x,scan_y,scan_flags,
        input.field_435f,speed,flags_13,flags_14,object.grid,object.group_table,mask_table,projection_table);
    if (!grounded) return decline_at(__LINE__);
    input.dx=grounded->preparation.delta_x; input.dy=grounded->preparation.delta_y;
    input.field_435a=grounded->preparation.field_435a; input.field_435b=grounded->preparation.field_435b;
    input.reject_mask_marker=grounded->preparation.field_4356!=0;
    input.enable_open_marker_transition=true;
    input.marker_mask=grounded->preparation.field_4356;
    const auto collision=drive_terrain_collision(input,std::span<const TerrainCollisionObject>{&object,1});
    if (!collision) return decline_at(__LINE__);
    return GroundedSingleObjectCollision{*grounded,*collision};
}

std::optional<GroundedSingleObjectStatus> drive_grounded_single_object_and_status(
    TerrainCollisionDriverInput input, const TerrainCollisionObject& object,
    std::uint32_t scan_x, std::uint32_t scan_y, std::uint16_t scan_flags,
    std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14, std::uint8_t field_58,
    std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table) noexcept {
    const auto movement=drive_grounded_single_object(input,object,scan_x,scan_y,scan_flags,speed,
        flags_13,flags_14,mask_table,projection_table);
    if (!movement) return decline_at(__LINE__);
    const auto status=apply_player_collision_status({movement->grounded.preparation.flags_13,flags_14,field_58},
                                                     movement->collision.status);
    return GroundedSingleObjectStatus{*movement,status};
}

std::optional<TerrainCollisionDriverOutcome> drive_two_builtin_terrain_collision(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject, 2> objects) noexcept {
    if (objects[0].object_ptr != kPrimaryTerrainGridObjectAddress || objects[1].object_ptr != kSecondaryTerrainGridObjectAddress ||
        ((input.bounds.enabled != 0) != (input.field_435f != 0))) return decline_at(__LINE__);
    RebasedMotion motion{input.x,input.y,clamp_player_collision_delta(input.dx),clamp_player_collision_delta(input.dy)};
    motion = rebase_motion(motion,input.parent_ptr ? std::optional{input.parent_reference} : std::nullopt,std::nullopt,false);
    const auto initial_x = motion.x, initial_y = motion.y;
    auto bounded = bound_motion(motion.x,motion.y,{motion.delta_x,motion.delta_y,0},input.bounds);
    motion.delta_x = bounded.delta_x; motion.delta_y = bounded.delta_y;
    auto bound_flags = bounded.flags;
    auto retry = initialize_terrain_retry();
    std::uint16_t flags = 0;
    std::uint32_t current_parent = 0;
    std::optional<MotionReference> current_reference;
    TerrainCollisionDriverOutcome result{};
    std::size_t index = 0;
    for (;;) {
        if (index == objects.size() && retry.first_pass != 0) index = 0;            // 0x098402: once more, same frame
        if (index == objects.size()) {
            motion = rebase_motion(motion,current_reference,std::nullopt,false);
            current_parent = 0; current_reference.reset();
            bounded = bound_motion(motion.x,motion.y,{motion.delta_x,motion.delta_y,bound_flags},input.bounds);
            motion.delta_x = bounded.delta_x; motion.delta_y = bounded.delta_y; bound_flags = bounded.flags;
            if ((bound_flags >> 16) == 0xffffU || (bound_flags & 0xffffU) == 0xffffU ||
                (motion.delta_x == retry.previous_dx && motion.delta_y == retry.previous_dy)) {
                flags |= 0x0080U; break;
            }
            retry.previous_dx = motion.delta_x; retry.previous_dy = motion.delta_y; retry.first_pass = 0xff;
            index = 0;
        }
        const auto& object = objects[index++];
        motion = rebase_motion(motion,current_reference,object.reference,current_parent == object.object_ptr);
        current_parent = object.object_ptr; current_reference = object.reference;
        if (retry.previous_object == current_parent) break;
        if (result.pass_count == result.passes.size()) return decline_at(__LINE__);
        const auto before = motion;
        TerrainCollisionLoopInput loop{object.object_ptr,motion.x,motion.y,motion.delta_x,motion.delta_y,
            flags,bound_flags,input.field_435f,input.field_435a};
        loop.reject_mask_marker=input.reject_mask_marker; loop.enable_open_marker_transition=input.enable_open_marker_transition;
        loop.marker_mask=input.marker_mask;
        loop.field_435c=input.field_435c;
        const auto solved = solve_terrain_collision(loop,object.grid,object.group_table);
        if (!solved) return decline_at(__LINE__);
        result.passes[result.pass_count++] = {object.object_ptr,before.x,before.y,before.delta_x,before.delta_y,
            flags,bound_flags,solved->x,solved->y,solved->flags};
        bound_flags = solved->bound_flags;
        const auto post = terrain_post_loop(before.x,before.y,solved->x,solved->y,solved->shape,solved->flags);
        motion = {post.x,post.y,post.delta_x,post.delta_y};
        const auto decision = decide_terrain_retry(post.delta_x,post.delta_y,before.delta_x,before.delta_y,
            object.object_ptr,retry.previous_object,bound_flags,post.flags,retry.first_pass);
        retry.previous_object = decision.previous_object; retry.first_pass = decision.first_pass; flags = decision.flags;
        if (decision.stop_at_bounds) { flags |= 0x0080U; break; }
    }
    const std::array<TerrainSurfaceWorldObject,2> ground_objects{{
        {objects[0].object_ptr,objects[0].reference,objects[0].grid},
        {objects[1].object_ptr,objects[1].reference,objects[1].grid}}};
    // P1 uses one shared group table. Reject distinct tables instead of guessing.
    if (objects[0].group_table.has_value() != objects[1].group_table.has_value()) return decline_at(__LINE__);
    if (objects[0].group_table && !std::equal(objects[0].group_table->begin(),objects[0].group_table->end(),
        objects[1].group_table->begin(),objects[1].group_table->end())) return decline_at(__LINE__);
    const auto ground = probe_builtin_ground_surfaces_world({motion.x+motion.delta_x,motion.y+motion.delta_y},current_reference,
        ground_objects,true,flags,input.field_435f,input.field_435a,objects[0].group_table,input.field_435c);
    if (!ground) return decline_at(__LINE__);
    flags = ground->flags;
    auto world_x = motion.x + motion.delta_x, world_y = motion.y + motion.delta_y;
    if (current_reference) { world_x += current_reference->current_x; world_y += current_reference->current_y; }
    auto next_parent = kDefaultTerrainParentAddress;
    auto next_reference = input.default_parent_reference;
    bool snapped = false;
    const auto distance = ground->best.distance;
    if (distance == 0xffffffffU || (distance != 0x80000000U &&
        (input.field_435b != 0 || ((flags & 0x0004U) != 0 && (motion.delta_y & 0x80000000U) != 0)))) {
        if (distance != 0xffffffffU) { world_y += distance + 1U; snapped = true; }
        flags |= 0x0001U;
        if ((ground->best.cell >> 16) != 4U) {
            for (const auto& object : objects) if (object.object_ptr == ground->best.object) {
                next_parent = object.object_ptr; next_reference = object.reference;
            }
            if (next_parent == kDefaultTerrainParentAddress) return decline_at(__LINE__);
        }
    }
    result.x = world_x - next_reference.current_x; result.y = world_y - next_reference.current_y;
    result.dx = result.x - (initial_x - next_reference.previous_x);
    result.dy = result.y - (initial_y - next_reference.previous_y);
    result.parent_ptr = next_parent; result.surface = ground->best.cell; result.flags = flags;
    result.bound_flags = bound_flags; result.status = static_cast<std::uint8_t>(flags); result.snapped = snapped;
    return result;
}

std::optional<TerrainCollisionDriverOutcome> drive_discovered_terrain_collision(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject, 2> builtins,
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference) noexcept {
    if (first_dynamic_record == 0 || builtins[0].object_ptr != kPrimaryTerrainGridObjectAddress ||
        builtins[1].object_ptr != kSecondaryTerrainGridObjectAddress ||
        ((input.bounds.enabled != 0) != (input.field_435f != 0)) ||
        builtins[0].group_table.has_value() != builtins[1].group_table.has_value()) return decline_at(__LINE__);
    if (builtins[0].group_table && !std::equal(builtins[0].group_table->begin(),builtins[0].group_table->end(),
        builtins[1].group_table->begin(),builtins[1].group_table->end())) return decline_at(__LINE__);
    RebasedMotion motion{input.x,input.y,clamp_player_collision_delta(input.dx),clamp_player_collision_delta(input.dy)};
    motion = rebase_motion(motion,input.parent_ptr ? std::optional{input.parent_reference} : std::nullopt,std::nullopt,false);
    const auto initial_x=motion.x, initial_y=motion.y;
    auto bounded=bound_motion(motion.x,motion.y,{motion.delta_x,motion.delta_y,0},input.bounds);
    motion.delta_x=bounded.delta_x; motion.delta_y=bounded.delta_y;
    auto bound_flags=bounded.flags;
    auto retry=initialize_terrain_retry();
    std::uint16_t flags=0, dynamic_index=0;
    auto cursor=initialize_terrain_iterator().cursor;
    std::uint32_t current_parent=0;
    std::optional<MotionReference> current_reference;
    TerrainCollisionDriverOutcome result{};
    bool restarted=false;
    for (std::size_t rounds=0;;++rounds) {
        // The original has no limit; it only comes back to a list that never repeats an object from broken records.
        if (rounds==1024U) return decline_at(__LINE__);
        const auto sweep=terrain_sweep_bounds(motion.x,motion.y,motion.delta_x,motion.delta_y,current_reference);
        const auto next=next_terrain_object_from_ranges(table,ranges,cursor,first_dynamic_record,dynamic_index,
                                                        actor_slot,actor_reference,sweep);
        if (!next) return decline_at(__LINE__);
        cursor=next->next_cursor; dynamic_index=next->next_dynamic_index;
        if (next->object == 0 && !restarted) {
            if (rounds == 0) break;                                                 // 0x098372: nothing in the sweep
            const auto reset=initialize_terrain_iterator(); cursor=reset.cursor; dynamic_index=reset.dynamic_index;
            restarted=true;
            // 0x0983FE: after a round without a change the list starts again in the frame of its last object. The
            // loop ends at the object that began the unchanged run, and D0..D3 stay in that object's frame: the
            // ground snap below tests the sign of D3 there.
            if (retry.first_pass != 0) continue;
            motion=rebase_motion(motion,current_reference,std::nullopt,false);
            current_parent=0; current_reference.reset();
            bounded=bound_motion(motion.x,motion.y,{motion.delta_x,motion.delta_y,bound_flags},input.bounds);
            motion.delta_x=bounded.delta_x; motion.delta_y=bounded.delta_y; bound_flags=bounded.flags;
            if ((bound_flags>>16)==0xffffU || (bound_flags&0xffffU)==0xffffU ||
                (motion.delta_x==retry.previous_dx && motion.delta_y==retry.previous_dy)) {
                flags|=0x0080U; break;
            }
            retry.previous_dx=motion.delta_x; retry.previous_dy=motion.delta_y; retry.first_pass=0xff;
            continue;
        }
        restarted=false;
        if (next->object == 0) {                                                    // 0x098458 does not test A1
            motion=rebase_motion(motion,current_reference,std::nullopt,false);
            current_parent=0; current_reference.reset();
            if (retry.previous_object == 0) break;
            return decline_at(__LINE__);            // the original would restart an empty list for ever
        }
        std::optional<MotionReference> selected_reference;
        const TerrainCollisionObject* builtin=nullptr;
        if (next->dynamic_fallback) {
            const auto candidate=resolve_terrain_candidate(ranges,next->object);
            if (!candidate || !candidate->descriptor) return decline_at(__LINE__);
            selected_reference=candidate->motion;
        } else {
            for (const auto& item:builtins) if (item.object_ptr==next->object) builtin=&item;
            if (!builtin) return decline_at(__LINE__);
            selected_reference=builtin->reference;
        }
        motion=rebase_motion(motion,current_reference,selected_reference,current_parent==next->object);
        current_parent=next->object; current_reference=selected_reference;
        if (retry.previous_object==current_parent) break;
        const auto before=motion;
        TerrainCollisionLoopInput loop{next->object,motion.x,motion.y,motion.delta_x,motion.delta_y,
            flags,bound_flags,input.field_435f,input.field_435a};
        loop.reject_mask_marker=input.reject_mask_marker; loop.enable_open_marker_transition=input.enable_open_marker_transition;
        loop.marker_mask=input.marker_mask;
        loop.field_435c=input.field_435c;
        const auto solved=builtin ? solve_terrain_collision(loop,builtin->grid,builtin->group_table) :
                                    solve_dynamic_terrain_collision(loop,ranges);
        if (!solved) return decline_at(__LINE__);
        if (result.pass_count<result.passes.size())
            result.passes[result.pass_count++]={next->object,before.x,before.y,before.delta_x,before.delta_y,
                flags,bound_flags,solved->x,solved->y,solved->flags};
        bound_flags=solved->bound_flags;
        const auto post=terrain_post_loop(before.x,before.y,solved->x,solved->y,solved->shape,solved->flags);
        motion={post.x,post.y,post.delta_x,post.delta_y};
        const auto decision=decide_terrain_retry(post.delta_x,post.delta_y,before.delta_x,before.delta_y,
            next->object,retry.previous_object,bound_flags,post.flags,retry.first_pass);
        retry.previous_object=decision.previous_object; retry.first_pass=decision.first_pass; flags=decision.flags;
        if (decision.stop_at_bounds) { flags|=0x0080U; break; }
    }
    const std::array<TerrainSurfaceWorldObject,2> ground_objects{{
        {builtins[0].object_ptr,builtins[0].reference,builtins[0].grid},
        {builtins[1].object_ptr,builtins[1].reference,builtins[1].grid}}};
    const auto ground=probe_discovered_ground_surfaces(table,ranges,{motion.x+motion.delta_x,motion.y+motion.delta_y},
        current_reference,ground_objects,first_dynamic_record,actor_slot,actor_reference,flags,
        input.field_435f,input.field_435a,builtins[0].group_table,input.field_435c);
    if (!ground) return decline_at(__LINE__);
    flags=ground->discovered.probe.flags;
    auto world_x=motion.x+motion.delta_x, world_y=motion.y+motion.delta_y;
    if (current_reference) { world_x+=current_reference->current_x; world_y+=current_reference->current_y; }
    auto next_parent=kDefaultTerrainParentAddress;
    auto next_reference=input.default_parent_reference;
    bool snapped=false;
    const auto best=ground->discovered.probe.best;
    if (best.distance==0xffffffffU || (best.distance!=0x80000000U &&
        (input.field_435b!=0 || ((flags&0x0004U)!=0 && (motion.delta_y&0x80000000U)!=0)))) {
        if (best.distance!=0xffffffffU) { world_y+=best.distance+1U; snapped=true; }
        flags|=0x0001U;
        if ((best.cell>>16)!=4U) {
            bool found=false;
            for (const auto& item:builtins) if (item.object_ptr==best.object) {
                next_parent=item.object_ptr; next_reference=item.reference; found=true;
            }
            if (!found) {
                const auto candidate=resolve_terrain_candidate(ranges,best.object);
                if (!candidate || !candidate->descriptor) return decline_at(__LINE__);
                next_parent=best.object; next_reference=candidate->motion;
            }
        }
    }
    result.x=world_x-next_reference.current_x; result.y=world_y-next_reference.current_y;
    result.dx=result.x-(initial_x-next_reference.previous_x); result.dy=result.y-(initial_y-next_reference.previous_y);
    result.parent_ptr=next_parent; result.surface=best.cell; result.flags=flags; result.bound_flags=bound_flags;
    result.status=static_cast<std::uint8_t>(flags); result.snapped=snapped;
    return result;
}

std::optional<TerrainCollisionDriverOutcome> drive_checked_terrain_collision(
    TerrainCollisionDriverInput input, std::span<const std::uint8_t> table,
    std::span<const TerrainDataRange> ranges, std::uint32_t first_dynamic_record,
    std::span<const TerrainCollisionObject> available) noexcept {
    if (first_dynamic_record == 0 || !valid_terrain_ranges(ranges) || available.size() > 2) return decline_at(__LINE__);
    for (std::size_t i = 0; i < available.size(); ++i) {
        if (available[i].object_ptr != kPrimaryTerrainGridObjectAddress &&
            available[i].object_ptr != kSecondaryTerrainGridObjectAddress) return decline_at(__LINE__);
        for (std::size_t j = 0; j < i; ++j)
            if (available[i].object_ptr == available[j].object_ptr) return decline_at(__LINE__);
    }
    for (std::uint64_t slot = 0; slot < 8; ++slot) {
        const auto metadata = read_terrain_word32(ranges, static_cast<std::uint64_t>(first_dynamic_record) + slot*0x2cU + 0x26U);
        if (!metadata || *metadata != 0) return decline_at(__LINE__);
    }
    auto cursor = initialize_terrain_iterator().cursor;
    const TerrainCollisionObject* selected = nullptr;
    for (;;) {
        const auto next = next_builtin_terrain_object(table, ranges, cursor);
        if (!next) return decline_at(__LINE__);
        if (next->dynamic_fallback) break;
        if (selected) return decline_at(__LINE__);
        for (const auto& object : available) if (object.object_ptr == next->object) selected = &object;
        if (!selected) return decline_at(__LINE__);
        cursor = next->next_cursor;
    }
    return drive_terrain_collision(input, selected ? std::span<const TerrainCollisionObject>{selected, 1} :
        std::span<const TerrainCollisionObject>{});
}

std::optional<GroundedDiscoveredStatus> drive_discovered_grounded_status(
    TerrainCollisionDriverInput input, const TerrainCollisionObject& available,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint16_t scan_flags, std::uint32_t speed, std::uint8_t flags_13,
    std::uint8_t flags_14, std::uint8_t field_58, std::span<const std::uint8_t> mask_table,
    std::span<const std::uint8_t> projection_table) noexcept {
    const auto field_435a=static_cast<std::uint8_t>((flags_13 & 0x20U) ? 0 : 0xff);
    const std::array<TerrainSurfaceWorldObject,1> surfaces{{{available.object_ptr,available.reference,available.grid}}};
    const auto source=input.parent_ptr ? std::optional{input.parent_reference} : std::nullopt;
    const auto surface=probe_checked_terrain_surfaces(builtin_table,ranges,{input.x,input.y},source,surfaces,
        first_dynamic_record,actor_slot,actor_reference,scan_flags,input.field_435f,field_435a,available.group_table);
    if (!surface) return decline_at(__LINE__);
    const auto& best=surface->discovered.probe.best;
    const auto preparation=prepare_grounded_collision_from_surface(best.distance,best.shape,
        static_cast<std::uint16_t>(best.cell),speed,flags_13,flags_14,mask_table,projection_table);
    if (!preparation) return decline_at(__LINE__);
    input.dx=preparation->delta_x; input.dy=preparation->delta_y;
    input.field_435a=preparation->field_435a; input.field_435b=preparation->field_435b;
    input.reject_mask_marker=preparation->field_4356!=0; input.enable_open_marker_transition=true;
    input.marker_mask=preparation->field_4356;
    const auto collision=drive_checked_terrain_collision(input,builtin_table,ranges,first_dynamic_record,
        std::span<const TerrainCollisionObject>{&available,1});
    if (!collision) return decline_at(__LINE__);
    return GroundedDiscoveredStatus{*surface,*preparation,*collision,
        apply_player_collision_status({preparation->flags_13,flags_14,field_58},collision->status)};
}

std::optional<GroundedMultiStatus> drive_multi_grounded_status(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject,2> builtins,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint16_t scan_flags, std::uint32_t speed, std::uint8_t flags_13,
    std::uint8_t flags_14, std::uint8_t field_58, std::span<const std::uint8_t> mask_table,
    std::span<const std::uint8_t> projection_table) noexcept {
    if (builtins[0].object_ptr!=kPrimaryTerrainGridObjectAddress || builtins[1].object_ptr!=kSecondaryTerrainGridObjectAddress ||
        builtins[0].group_table.has_value()!=builtins[1].group_table.has_value()) return decline_at(__LINE__);
    if (builtins[0].group_table && !std::equal(builtins[0].group_table->begin(),builtins[0].group_table->end(),
        builtins[1].group_table->begin(),builtins[1].group_table->end())) return decline_at(__LINE__);
    const auto field_435a=static_cast<std::uint8_t>((flags_13&0x20U)?0:0xff);
    const std::array<TerrainSurfaceWorldObject,2> surfaces{{
        {builtins[0].object_ptr,builtins[0].reference,builtins[0].grid},
        {builtins[1].object_ptr,builtins[1].reference,builtins[1].grid}}};
    const auto source=input.parent_ptr ? std::optional{input.parent_reference} : std::nullopt;
    const auto surface=probe_multi_dynamic_surfaces(builtin_table,ranges,{input.x,input.y},source,surfaces,
        first_dynamic_record,actor_slot,actor_reference,scan_flags,input.field_435f,field_435a,builtins[0].group_table);
    if (!surface) return decline_at(__LINE__);
    const auto& best=surface->discovered.probe.best;
    const auto preparation=prepare_grounded_collision_from_surface(best.distance,best.shape,
        static_cast<std::uint16_t>(best.cell),speed,flags_13,flags_14,mask_table,projection_table);
    if (!preparation) return decline_at(__LINE__);
    input.dx=preparation->delta_x; input.dy=preparation->delta_y;
    input.field_435a=preparation->field_435a; input.field_435b=preparation->field_435b;
    input.reject_mask_marker=preparation->field_4356!=0; input.enable_open_marker_transition=true;
    input.marker_mask=preparation->field_4356;
    const auto collision=drive_discovered_terrain_collision(input,builtins,builtin_table,ranges,
        first_dynamic_record,actor_slot,actor_reference);
    if (!collision) return decline_at(__LINE__);
    return GroundedMultiStatus{*surface,*preparation,*collision,
        apply_player_collision_status({preparation->flags_13,flags_14,field_58},collision->status)};
}

std::uint32_t terrain_collision_accumulator(std::uint32_t accumulator, std::uint32_t delta_x,
                                            std::uint32_t delta_y, std::uint8_t solver_result) noexcept {
    const bool y_solver = (accumulator & 0x80000000U) != 0;
    if (solver_result != 0 || (y_solver ? delta_y : delta_x) == 0) accumulator = 0;
    const auto value = y_solver ? delta_x : delta_y;
    const auto magnitude = (value & 0x80000000U) ? 0U - value : value;
    return y_solver ? accumulator + magnitude : accumulator - magnitude;
}

PlayerCollisionStatus apply_player_collision_status(PlayerCollisionStatus current, std::uint8_t status) noexcept {
    current.flags_13 &= 0x3F;
    current.flags_14 &= 0xF8;
    if (status & 0x80) { current.flags_14 |= 0x80; current.field_58 = 0x0F; }
    if (status & 0x01) current.flags_13 |= 0x40;
    if (status & 0x02) current.flags_13 |= 0x80;
    if (status & 0x04) current.flags_14 |= 0x01;
    if (status & 0x08) current.flags_14 |= 0x04;
    if (status & 0x10) current.flags_14 |= 0x02;
    return current;
}
BoundedMotion bound_motion(std::uint32_t x, std::uint32_t y, BoundedMotion motion,
                           MotionBounds bounds) noexcept {
    if (bounds.enabled == 0 || bounds.disable_all != 0) return motion;
    const auto signed_less = [](std::uint32_t a, std::uint32_t b) { return (a ^ 0x80000000U) < (b ^ 0x80000000U); };
    const auto limit = [&](std::uint32_t position, std::uint32_t& delta, std::uint16_t minimum,
                           std::uint16_t size, std::uint32_t positive_flag, std::uint32_t negative_flag) {
        if (delta == 0) return;
        if ((delta & 0x80000000U) == 0) {
            const auto end = static_cast<std::uint16_t>(static_cast<unsigned>(minimum) + size);
            const auto available = ((static_cast<std::uint32_t>(end) << 16) - 1U) - position;
            if (signed_less(available, delta)) { delta = available; motion.flags |= positive_flag; }
        } else {
            const auto available = (static_cast<std::uint32_t>(minimum) << 16) - position;
            if (signed_less(delta, available)) { delta = available; motion.flags |= negative_flag; }
        }
    };
    limit(x, motion.delta_x, bounds.x, bounds.width, 0xFF000000U, 0x00FF0000U);
    if (bounds.disable_y == 0) limit(y, motion.delta_y, bounds.y, bounds.height, 0x0000FF00U, 0x000000FFU);
    return motion;
}
RebasedMotion rebase_motion(RebasedMotion motion, std::optional<MotionReference> source,
    std::optional<MotionReference> destination, bool same_reference) noexcept {
    if (same_reference) return motion;
    motion.delta_x += motion.x;
    motion.delta_y += motion.y;
    if (source) {
        motion.x += source->previous_x; motion.y += source->previous_y;
        motion.delta_x += source->current_x; motion.delta_y += source->current_y;
    }
    if (destination) {
        motion.x -= destination->previous_x; motion.y -= destination->previous_y;
        motion.delta_x -= destination->current_x; motion.delta_y -= destination->current_y;
    }
    motion.delta_x -= motion.x;
    motion.delta_y -= motion.y;
    return motion;
}

PlayerCollisionHandoff finish_player_collision(MotionNode& node, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint32_t surface, std::uint8_t flags_13) noexcept {
    const auto surface_word = static_cast<std::uint16_t>(surface >> 8);
    refresh_motion(node, parent, frame_stamp);
    return {surface_word, (flags_13 & 0x40U) != 0};
}

std::optional<GroundedSingleObjectHandoff> drive_grounded_single_object_and_handoff(
    TerrainCollisionDriverInput input, const TerrainCollisionObject& object,
    std::uint32_t scan_x, std::uint32_t scan_y, std::uint16_t scan_flags,
    std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14, std::uint8_t field_58,
    std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp) noexcept {
    const auto grounded=drive_grounded_single_object_and_status(input,object,scan_x,scan_y,scan_flags,
        speed,flags_13,flags_14,field_58,mask_table,projection_table);
    if (!grounded) return decline_at(__LINE__);
    const auto& collision=grounded->movement.collision;
    if (parent_address!=collision.parent_ptr || (parent_address!=0)!=parent.has_value()) return decline_at(__LINE__);
    node.local_x=collision.x; node.local_y=collision.y;
    node.velocity_x=collision.dx; node.velocity_y=collision.dy;
    const auto handoff=finish_player_collision(node,parent,frame_stamp,collision.surface,grounded->status.flags_13);
    return GroundedSingleObjectHandoff{*grounded,node,handoff};
}

std::optional<std::uint16_t> player_collision_followup(std::uint16_t field_64, std::uint16_t field_40) noexcept {
    if ((field_64 & 0xf000U) != 0x8000U) return decline_at(__LINE__);
    return static_cast<std::uint16_t>(field_64 - field_40);
}

std::optional<GroundedSingleObjectPostCollision> drive_grounded_single_object_post_collision(
    TerrainCollisionDriverInput input, const TerrainCollisionObject& object,
    std::uint32_t scan_x, std::uint32_t scan_y, std::uint16_t scan_flags,
    std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14, std::uint8_t field_58,
    std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint16_t field_64, std::uint16_t field_40, std::uint16_t field_1e) noexcept {
    const auto grounded=drive_grounded_single_object_and_handoff(input,object,scan_x,scan_y,scan_flags,
        speed,flags_13,flags_14,field_58,mask_table,projection_table,node,parent_address,parent,frame_stamp);
    if (!grounded) return decline_at(__LINE__);
    const auto updated=grounded->handoff.needs_followup ? player_collision_followup(field_64,field_40) : std::nullopt;
    const auto phase=adjust_grounded_collision_phase(grounded->grounded.movement.collision.surface,
        static_cast<std::uint16_t>(grounded->node.local_x >> 16),field_40);
    return GroundedSingleObjectPostCollision{*grounded,updated.value_or(field_1e),phase,updated.has_value()};
}

std::optional<GroundedDiscoveredPostCollision> drive_discovered_grounded_post_collision(
    TerrainCollisionDriverInput input, const TerrainCollisionObject& available,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint16_t scan_flags, std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::uint8_t field_58, std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint16_t field_64, std::uint16_t field_40, std::uint16_t field_1e) noexcept {
    const auto grounded=drive_discovered_grounded_status(input,available,builtin_table,ranges,first_dynamic_record,
        actor_slot,actor_reference,scan_flags,speed,flags_13,flags_14,field_58,mask_table,projection_table);
    if (!grounded || parent_address!=grounded->collision.parent_ptr || (parent_address!=0)!=parent.has_value()) return decline_at(__LINE__);
    node.local_x=grounded->collision.x; node.local_y=grounded->collision.y;
    node.velocity_x=grounded->collision.dx; node.velocity_y=grounded->collision.dy;
    const auto handoff=finish_player_collision(node,parent,frame_stamp,grounded->collision.surface,grounded->status.flags_13);
    const auto updated=handoff.needs_followup ? player_collision_followup(field_64,field_40) : std::nullopt;
    const auto phase=adjust_grounded_collision_phase(grounded->collision.surface,
        static_cast<std::uint16_t>(node.local_x >> 16),field_40);
    return GroundedDiscoveredPostCollision{*grounded,node,handoff,updated.value_or(field_1e),phase,updated.has_value()};
}

std::optional<GroundedMultiPostCollision> drive_multi_grounded_post_collision(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject,2> builtins,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint16_t scan_flags, std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::uint8_t field_58, std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint16_t field_64, std::uint16_t field_40, std::uint16_t field_1e) noexcept {
    const auto grounded=drive_multi_grounded_status(input,builtins,builtin_table,ranges,first_dynamic_record,
        actor_slot,actor_reference,scan_flags,speed,flags_13,flags_14,field_58,mask_table,projection_table);
    if (!grounded || parent_address!=grounded->collision.parent_ptr || (parent_address!=0)!=parent.has_value()) return decline_at(__LINE__);
    node.local_x=grounded->collision.x; node.local_y=grounded->collision.y;
    node.velocity_x=grounded->collision.dx; node.velocity_y=grounded->collision.dy;
    const auto handoff=finish_player_collision(node,parent,frame_stamp,grounded->collision.surface,grounded->status.flags_13);
    const auto updated=handoff.needs_followup ? player_collision_followup(field_64,field_40) : std::nullopt;
    const auto phase=adjust_grounded_collision_phase(grounded->collision.surface,
        static_cast<std::uint16_t>(node.local_x >> 16),field_40);
    return GroundedMultiPostCollision{*grounded,node,handoff,updated.value_or(field_1e),phase,updated.has_value()};
}

std::optional<GroundedBoundedEntryPost> drive_grounded_bounded_entry_post(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject,2> builtins,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint32_t actor, std::optional<std::uint8_t> classification,
    const std::array<TerrainBoundsSource,3>& bounds_sources, std::uint32_t saved_field_30,
    std::uint16_t scan_flags, std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::uint8_t field_58, std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint16_t field_64, std::uint16_t field_40, std::uint16_t field_1e) noexcept {
    const auto bounds=setup_terrain_bounds(actor,classification,bounds_sources);
    if (!bounds) return decline_at(__LINE__);
    const auto& w=bounds->selected.words;
    input.bounds.x=w[0]; input.bounds.y=w[1]; input.bounds.width=w[2]; input.bounds.height=w[3];
    input.bounds.enabled=bounds->field_435f; input.field_435f=bounds->field_435f;
    const auto grounded=drive_multi_grounded_post_collision(input,builtins,builtin_table,ranges,first_dynamic_record,
        actor_slot,actor_reference,scan_flags,speed,flags_13,flags_14,field_58,mask_table,projection_table,
        node,parent_address,parent,frame_stamp,field_64,field_40,field_1e);
    if (!grounded) return decline_at(__LINE__);
    return GroundedBoundedEntryPost{*grounded,*bounds,speed,saved_field_30};
}

std::optional<InteractionRegisters> scan_inactive_interactions(
    std::uint8_t inhibit, std::span<const InteractionSlot,16> slots,
    InteractionRegisters registers) noexcept {
    if (inhibit != 0) {
        registers.d7 &= 0xffff0000U;
        return registers;
    }
    for (std::size_t i=0; i<slots.size(); ++i) {
        if (slots[i].object != 0 && slots[i].object_slot == i) return decline_at(__LINE__);
    }
    registers.d6=16;
    registers.d7=0;
    registers.a0=slots.back().object;
    registers.a4=0x106406;
    return registers;
}

InteractionVerticalResult interaction_vertical_check(std::uint32_t velocity_y,
    std::uint32_t parent_delta, std::uint32_t actor_y, std::uint32_t object_y_a,
    std::uint32_t object_y_b, std::uint16_t offset_a, std::uint16_t offset_b) noexcept {
    const auto signed_word=[](std::uint32_t x) { return std::bit_cast<std::int16_t>(static_cast<std::uint16_t>(x)); };
    const auto signed_long=[](std::uint32_t x) { return std::bit_cast<std::int32_t>(x); };
    auto d1=velocity_y+parent_delta+actor_y;
    auto d5=actor_y;
    if (signed_word(d5)<=signed_word(d1)) std::swap(d1,d5);
    auto d4=object_y_a, d3=object_y_b;
    if (signed_word(d4)<=signed_word(d3)) std::swap(d4,d3);
    auto d2=static_cast<std::uint32_t>(offset_a)<<16;
    d4+=d2; d3+=d2;
    if (signed_long(d5)<signed_long(d3)) return {d1,d2,d3,d4,d5,0};
    d3=0;
    d2=(static_cast<std::uint32_t>(offset_b)<<16)|offset_a;
    d4+=d2;
    return {d1,d2,d3,d4,d5,static_cast<std::uint8_t>(signed_long(d1)>=signed_long(d4) ? 1 : 2)};
}

InteractionHorizontalEntry interaction_horizontal_entry(std::uint32_t velocity_x,
    std::uint32_t actor_x, std::uint32_t object_x, std::uint32_t object_reference_x,
    std::uint8_t object_flags, std::uint16_t origin, std::uint16_t width) noexcept {
    auto d0=velocity_x;
    auto d4=object_x-object_reference_x;
    auto d5=actor_x-object_x;
    if ((object_flags&1U)!=0) { d0=0U-d0; d4=0U-d4; d5=0U-d5; }
    const auto d3=d4-d0;
    d0+=d5;
    d0=(d0<<16)|(d0>>16);
    d5=(d5<<16)|(d5>>16);
    d0=(d0&0xffff0000U)|static_cast<std::uint16_t>(static_cast<std::uint16_t>(d0)-origin);
    return {d0,d3,d4,d5,static_cast<std::uint16_t>(d0)>=width};
}

std::optional<InteractionHorizontalFlags> interaction_horizontal_flags(
    InteractionHorizontalEntry entry, std::uint16_t midpoint, std::uint16_t origin,
    std::uint16_t width, std::uint8_t actor_flags, std::uint8_t object_flags) noexcept {
    if (entry.rejected) return decline_at(__LINE__);
    const auto signed_word=[](std::uint16_t x) { return std::bit_cast<std::int16_t>(x); };
    const auto signed_long=[](std::uint32_t x) { return std::bit_cast<std::int32_t>(x); };
    const bool left=signed_word(static_cast<std::uint16_t>(entry.d0))<signed_word(midpoint);
    const auto relative=signed_long(entry.d3);
    if (left ? relative<=0 : relative>=0) { actor_flags|=0x18; object_flags|=0x18; }
    const auto d5=(entry.d5&0xffff0000U)|static_cast<std::uint16_t>(static_cast<std::uint16_t>(entry.d5)-origin);
    const auto d5word=static_cast<std::uint16_t>(d5);
    if (d5word<width) {
        const bool object_left=signed_word(d5word)<signed_word(midpoint);
        const auto motion=signed_long(entry.d4);
        if (object_left ? motion<=0 : motion>=0) object_flags|=0x18;
    }
    return InteractionHorizontalFlags{d5,actor_flags,object_flags};
}

InteractionDescriptorResult interaction_descriptor_check(std::uint16_t type,
    std::uint32_t actor_y, std::uint32_t object_y, std::uint16_t origin,
    std::uint16_t extent, std::uint32_t d0, std::uint32_t d7) noexcept {
    if (type!=1) return {d0,d7};
    d0=actor_y-object_y;
    d0=(d0<<16)|(d0>>16);
    d0=(d0&0xffff0000U)|static_cast<std::uint16_t>(static_cast<std::uint16_t>(d0)-origin);
    if (static_cast<std::uint16_t>(d0)>=extent) d7=0xffffffffU;
    return {d0,d7};
}

InteractionCandidateResult resolve_interaction_candidate(InteractionCandidateInput input) noexcept {
    const auto vertical=interaction_vertical_check(input.velocity_y,input.parent_delta_y,input.actor_y,
        input.object_y,input.object_y_other,input.y_origin,input.y_extent);
    const auto x_velocity=input.velocity_x+input.parent_delta_x;
    if (vertical.path!=2) return {x_velocity,vertical.d1,vertical.d2,vertical.d3,vertical.d4,vertical.d5,
        input.d7,input.actor_flags,input.object_flags,vertical.path};
    const auto horizontal=interaction_horizontal_entry(x_velocity,input.actor_x,input.object_x,
        input.object_reference_x,input.object_flags,input.x_origin,input.width);
    if (horizontal.rejected) return {horizontal.d0,vertical.d1,vertical.d2,horizontal.d3,horizontal.d4,horizontal.d5,
        input.d7,input.actor_flags,input.object_flags,2};
    const auto flags=*interaction_horizontal_flags(horizontal,input.midpoint,input.x_origin,input.width,
        input.actor_flags,input.object_flags);
    const auto descriptor=interaction_descriptor_check(input.type,input.actor_y_other,input.object_y_other,
        input.y_origin,input.y_extent,horizontal.d0,input.d7);
    return {descriptor.d0,vertical.d1,vertical.d2,horizontal.d3,horizontal.d4,flags.d5,
        descriptor.d7,flags.actor_flags,flags.object_flags,3};
}

std::optional<InteractionRegistryResult> scan_interaction_registry(std::uint8_t inhibit,
    std::uint32_t actor, std::span<const InteractionRegistrySlot,16> slots,
    InteractionRegistryRegisters registers) noexcept {
    InteractionRegistryResult result{registers,{}};
    for (std::size_t i=0;i<slots.size();++i) result.object_flags[i]=slots[i].object_flags;
    if (inhibit!=0) { result.registers.d7&=0xffff0000U; return result; }
    if (actor==0) return decline_at(__LINE__);
    const auto overlaps=[](std::uint32_t a,std::uint32_t b) {
        const auto x=static_cast<std::uint64_t>(a), y=static_cast<std::uint64_t>(b);
        return x<y+0x6a && y<x+0x6a;
    };
    for (std::size_t i=0;i<slots.size();++i) {
        if (slots[i].object==0) continue;
        if (overlaps(actor,slots[i].object)) return decline_at(__LINE__);
        for (std::size_t j=0;j<i;++j)
            if (slots[j].object!=0 && overlaps(slots[i].object,slots[j].object)) return decline_at(__LINE__);
    }
    std::optional<InteractionCandidateInput> actor_snapshot;
    result.registers.d7=0;
    for (std::size_t i=0;i<slots.size();++i) {
        const auto& slot=slots[i];
        if (slot.object==0 || slot.object_slot!=i) continue;
        if (!slot.candidate) return decline_at(__LINE__);
        auto input=*slot.candidate;
        if (actor_snapshot) {
            const auto& a=*actor_snapshot;
            if (input.velocity_x!=a.velocity_x || input.velocity_y!=a.velocity_y ||
                input.parent_delta_x!=a.parent_delta_x || input.parent_delta_y!=a.parent_delta_y ||
                input.actor_x!=a.actor_x || input.actor_y!=a.actor_y || input.actor_y_other!=a.actor_y_other) return decline_at(__LINE__);
        } else actor_snapshot=input;
        input.d7=result.registers.d7; input.actor_flags=result.registers.actor_flags; input.object_flags=slot.object_flags;
        const auto candidate=resolve_interaction_candidate(input);
        auto& r=result.registers;
        r.d0=candidate.d0; r.d1=candidate.d1; r.d2=candidate.d2; r.d3=candidate.d3;
        r.d4=candidate.d4; r.d5=candidate.d5; r.d7=candidate.d7; r.actor_flags=candidate.actor_flags;
        result.object_flags[i]=candidate.object_flags;
    }
    result.registers.d6=16; result.registers.a0=slots.back().object; result.registers.a4=0x106406;
    return result;
}

std::optional<InteractionRegistrySnapshot> read_interaction_registry_snapshot(
    std::span<const TerrainDataRange> ranges, std::uint32_t actor,
    std::optional<std::uint32_t> velocity_override) noexcept {
    if (actor==0 || !valid_terrain_ranges(ranges)) return decline_at(__LINE__);
    const auto byte=[&](std::uint64_t address) -> std::optional<std::uint8_t> {
        std::array<std::uint8_t,1> b{}; if (!read_terrain_bytes(ranges,address,b)) return decline_at(__LINE__); return b[0];
    };
    const auto word=[&](std::uint64_t address) -> std::optional<std::uint16_t> {
        std::array<std::uint8_t,2> b{}; if (!read_terrain_bytes(ranges,address,b)) return decline_at(__LINE__);
        return static_cast<std::uint16_t>((static_cast<std::uint16_t>(b[0])<<8)|b[1]);
    };
    const auto longword=[&](std::uint64_t address) { return read_terrain_word32(ranges,address); };
    const auto inhibit=byte(0x10c521), flags=byte(static_cast<std::uint64_t>(actor)+0x13);
    const auto vx=velocity_override ? velocity_override : longword(static_cast<std::uint64_t>(actor)+0x30);
    const auto vy=longword(static_cast<std::uint64_t>(actor)+0x34), parent=longword(static_cast<std::uint64_t>(actor)+0x38);
    const auto ax=longword(static_cast<std::uint64_t>(actor)+0x3c), ay=longword(static_cast<std::uint64_t>(actor)+0x40);
    const auto ay_other=longword(static_cast<std::uint64_t>(actor)+0x48);
    if (!inhibit || !flags || !vx || !vy || !parent || !ax || !ay || !ay_other) return decline_at(__LINE__);
    std::uint32_t parent_x=0,parent_y=0;
    if (*parent!=0) {
        const auto x=longword(static_cast<std::uint64_t>(*parent)+0x14), y=longword(static_cast<std::uint64_t>(*parent)+0x18);
        const auto px=longword(static_cast<std::uint64_t>(*parent)+0x1c), py=longword(static_cast<std::uint64_t>(*parent)+0x20);
        if (!x || !y || !px || !py) return decline_at(__LINE__);
        parent_x=*x-*px; parent_y=*y-*py;
    }
    InteractionRegistrySnapshot snapshot{actor,*inhibit,*flags,{},{}};
    for (std::size_t i=0;i<snapshot.slots.size();++i) {
        const auto slot_address=0x106386ULL+i*8;
        const auto object=longword(slot_address);
        if (!object) return decline_at(__LINE__);
        auto& slot=snapshot.slots[i]; slot.object=*object;
        if (*object==0) continue;
        const auto object_slot=byte(static_cast<std::uint64_t>(*object)+0x69), object_flags=byte(static_cast<std::uint64_t>(*object)+0x13);
        if (!object_slot || !object_flags) return decline_at(__LINE__);
        slot.object_slot=*object_slot; slot.object_flags=*object_flags;
        if (*object_slot!=i) continue;
        const auto descriptor=longword(slot_address+4);
        const auto ox=longword(static_cast<std::uint64_t>(*object)+0x3c), oy=longword(static_cast<std::uint64_t>(*object)+0x40);
        const auto ox_ref=longword(static_cast<std::uint64_t>(*object)+0x44), oy_other=longword(static_cast<std::uint64_t>(*object)+0x48);
        if (!descriptor || !ox || !oy || !ox_ref || !oy_other) return decline_at(__LINE__);
        snapshot.descriptors[i]=*descriptor;
        const auto type=word(*descriptor), mid=word(static_cast<std::uint64_t>(*descriptor)+2), x_origin=word(static_cast<std::uint64_t>(*descriptor)+4);
        const auto y_origin=word(static_cast<std::uint64_t>(*descriptor)+6), width=word(static_cast<std::uint64_t>(*descriptor)+8), y_extent=word(static_cast<std::uint64_t>(*descriptor)+10);
        if (!type || !mid || !x_origin || !y_origin || !width || !y_extent) return decline_at(__LINE__);
        slot.candidate=InteractionCandidateInput{*vx,*vy,parent_x,parent_y,*ax,*ay,*ay_other,*ox,*ox_ref,*oy,*oy_other,0,
            *type,*mid,*x_origin,*y_origin,*width,*y_extent,*flags,*object_flags};
    }
    return snapshot;
}

bool apply_interaction_registry_flags(const InteractionRegistrySnapshot& snapshot,
    const InteractionRegistryResult& result, std::uint32_t ram_address, std::span<std::uint8_t> ram) noexcept {
    if (ram.size()>0x100000000ULL-ram_address) return false;
    InteractionRegistryRegisters initial{}; initial.actor_flags=snapshot.actor_flags;
    const auto expected=scan_interaction_registry(snapshot.inhibit,snapshot.actor,snapshot.slots,initial);
    if (!expected || expected->registers.actor_flags!=result.registers.actor_flags || expected->object_flags!=result.object_flags) return false;
    if (snapshot.inhibit!=0) return true;
    const auto offset=[&](std::uint64_t address) -> std::optional<std::size_t> {
        if (address<ram_address || address-ram_address>=ram.size()) return decline_at(__LINE__);
        return static_cast<std::size_t>(address-ram_address);
    };
    const auto actor_offset=offset(static_cast<std::uint64_t>(snapshot.actor)+0x13);
    if (!actor_offset || ram[*actor_offset]!=snapshot.actor_flags) return false;
    const auto inhibit_offset=offset(0x10c521);
    if (!inhibit_offset || ram[*inhibit_offset]!=snapshot.inhibit) return false;
    std::array<std::optional<std::size_t>,16> destinations{};
    for (std::size_t i=0;i<snapshot.slots.size();++i) {
        const auto& slot=snapshot.slots[i];
        const auto address=0x106386ULL+i*8;
        std::uint32_t object=0;
        for (std::size_t j=0;j<4;++j) {
            const auto at=offset(address+j); if (!at) return false;
            object=(object<<8)|ram[*at];
        }
        if (object!=slot.object) return false;
        if (object!=0) {
            const auto at=offset(static_cast<std::uint64_t>(object)+0x69);
            if (!at || ram[*at]!=slot.object_slot) return false;
        }
        if (slot.object==0 || slot.object_slot!=i) continue;
        std::uint32_t descriptor=0;
        for (std::size_t j=4;j<8;++j) {
            const auto at=offset(address+j); if (!at) return false;
            descriptor=(descriptor<<8)|ram[*at];
        }
        if (descriptor!=snapshot.descriptors[i]) return false;
        destinations[i]=offset(static_cast<std::uint64_t>(slot.object)+0x13);
        if (!destinations[i] || ram[*destinations[i]]!=slot.object_flags) return false;
    }
    ram[*actor_offset]=result.registers.actor_flags;
    for (std::size_t i=0;i<destinations.size();++i) if (destinations[i]) ram[*destinations[i]]=result.object_flags[i];
    return true;
}

std::optional<GroundedInteractionEntryPost> drive_grounded_interaction_entry_post(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject,2> builtins,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint32_t actor, std::optional<std::uint8_t> classification,
    const std::array<TerrainBoundsSource,3>& bounds_sources, std::uint32_t saved_field_30,
    std::uint16_t scan_flags, std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::uint8_t field_58, std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint16_t field_64, std::uint16_t field_40, std::uint16_t field_1e,
    std::uint8_t interaction_inhibit, std::span<const InteractionRegistrySlot,16> slots,
    InteractionRegistryRegisters registers) noexcept {
    if (registers.actor_flags!=flags_13) return decline_at(__LINE__);
    if (interaction_inhibit==0) {
        for (std::size_t i=0;i<slots.size();++i)
            if (slots[i].object!=0 && slots[i].object_slot==i && slots[i].candidate && slots[i].candidate->velocity_x!=speed)
                return decline_at(__LINE__);
    }
    const auto interaction=scan_interaction_registry(interaction_inhibit,actor,slots,registers);
    if (!interaction) return decline_at(__LINE__);
    const auto entry=drive_grounded_bounded_entry_post(input,builtins,builtin_table,ranges,first_dynamic_record,
        actor_slot,actor_reference,actor,classification,bounds_sources,saved_field_30,scan_flags,speed,
        interaction->registers.actor_flags,flags_14,field_58,mask_table,projection_table,node,parent_address,
        parent,frame_stamp,field_64,field_40,field_1e);
    if (!entry) return decline_at(__LINE__);
    return GroundedInteractionEntryPost{*interaction,*entry};
}

std::optional<GroundedMemoryInteractionEntryPost> plan_grounded_interaction_entry_from_memory(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject,2> builtins,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> terrain_ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint32_t actor, std::optional<std::uint8_t> classification,
    const std::array<TerrainBoundsSource,3>& bounds_sources, std::uint32_t saved_field_30,
    std::uint16_t scan_flags, std::uint32_t speed, std::uint8_t flags_14, std::uint8_t field_58,
    std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint16_t field_64, std::uint16_t field_40, std::uint16_t field_1e,
    std::span<const TerrainDataRange> interaction_ranges, InteractionRegistryRegisters registers) noexcept {
    const auto snapshot=read_interaction_registry_snapshot(interaction_ranges,actor,speed);
    if (!snapshot) return decline_at(__LINE__);
    const auto actual_saved=read_terrain_word32(interaction_ranges,static_cast<std::uint64_t>(actor)+0x30);
    const auto actual_speed=read_terrain_word32(interaction_ranges,static_cast<std::uint64_t>(actor)+0x60);
    if (!actual_saved || !actual_speed || *actual_saved!=saved_field_30 || *actual_speed!=speed) return decline_at(__LINE__);
    registers.actor_flags=snapshot->actor_flags;
    const auto result=drive_grounded_interaction_entry_post(input,builtins,builtin_table,terrain_ranges,
        first_dynamic_record,actor_slot,actor_reference,actor,classification,bounds_sources,saved_field_30,
        scan_flags,speed,snapshot->actor_flags,flags_14,field_58,mask_table,projection_table,node,parent_address,
        parent,frame_stamp,field_64,field_40,field_1e,snapshot->inhibit,snapshot->slots,registers);
    if (!result) return decline_at(__LINE__);
    return GroundedMemoryInteractionEntryPost{*snapshot,*result};
}

bool apply_grounded_interaction_entry_to_memory(
    const GroundedMemoryInteractionEntryPost& planned,
    std::uint32_t ram_address, std::span<std::uint8_t> ram) noexcept {
    if (ram.size() > 0x100000000ULL - ram_address) return false;
    const auto& snapshot = planned.snapshot;
    const auto& interaction = planned.result.interaction;
    const auto& entry = planned.result.entry;
    const auto& grounded = entry.grounded;
    const auto& status = grounded.grounded.status;
    const auto& collision = grounded.grounded.collision;
    const auto& node = grounded.node;
    const auto& handoff = grounded.handoff;
    if (snapshot.actor == 0U) return false;
    if (node.local_x != collision.x || node.local_y != collision.y ||
        node.velocity_x != collision.dx || node.velocity_y != collision.dy) {
        return false;
    }

    InteractionRegistryRegisters initial{};
    initial.actor_flags = snapshot.actor_flags;
    const auto expected = scan_interaction_registry(snapshot.inhibit, snapshot.actor, snapshot.slots, initial);
    if (!expected ||
        expected->registers.actor_flags != interaction.registers.actor_flags ||
        expected->object_flags != interaction.object_flags) {
        return false;
    }

    const auto offset = [&](std::uint64_t address, std::size_t length) -> std::optional<std::size_t> {
        if (address < ram_address || address - ram_address > ram.size() ||
            length > ram.size() - (address - ram_address)) {
            return decline_at(__LINE__);
        }
        return static_cast<std::size_t>(address - ram_address);
    };
    const auto read_be32 = [&](std::size_t at) noexcept -> std::uint32_t {
        return (static_cast<std::uint32_t>(ram[at]) << 24) |
               (static_cast<std::uint32_t>(ram[at + 1]) << 16) |
               (static_cast<std::uint32_t>(ram[at + 2]) << 8) |
               static_cast<std::uint32_t>(ram[at + 3]);
    };
    const auto write_be16 = [&](std::size_t at, std::uint16_t value) noexcept {
        ram[at] = static_cast<std::uint8_t>(value >> 8);
        ram[at + 1] = static_cast<std::uint8_t>(value);
    };
    const auto write_be32 = [&](std::size_t at, std::uint32_t value) noexcept {
        ram[at] = static_cast<std::uint8_t>(value >> 24);
        ram[at + 1] = static_cast<std::uint8_t>(value >> 16);
        ram[at + 2] = static_cast<std::uint8_t>(value >> 8);
        ram[at + 3] = static_cast<std::uint8_t>(value);
    };

    const auto actor_base = offset(snapshot.actor, 0x6c);
    const auto inhibit_offset = offset(0x10c521ULL, 1);
    if (!actor_base || !inhibit_offset || ram[*inhibit_offset] != snapshot.inhibit) return false;
    if (ram[*actor_base + 0x13] != snapshot.actor_flags ||
        read_be32(*actor_base + 0x30) != entry.restored_field_30 ||
        read_be32(*actor_base + 0x60) != entry.callback_field_30) {
        return false;
    }

    std::array<std::optional<std::size_t>, 16> destinations{};
    if (snapshot.inhibit == 0U) {
        for (std::size_t i = 0; i < snapshot.slots.size(); ++i) {
            const auto& slot = snapshot.slots[i];
            const auto slot_addr = offset(0x106386ULL + i * 8U, 8);
            if (!slot_addr) return false;
            const auto object = read_be32(*slot_addr);
            if (object != slot.object) return false;
            if (object != 0U) {
                const auto obj_slot_at = offset(static_cast<std::uint64_t>(object) + 0x69U, 1);
                if (!obj_slot_at || ram[*obj_slot_at] != slot.object_slot) return false;
            }
            if (slot.object == 0U || slot.object_slot != i) continue;
            if (read_be32(*slot_addr + 4) != snapshot.descriptors[i]) return false;
            const auto dest = offset(static_cast<std::uint64_t>(slot.object) + 0x13U, 1);
            if (!dest || (*dest >= *actor_base && *dest < *actor_base + 0x6c) || ram[*dest] != slot.object_flags) {
                return false;
            }
            destinations[i] = dest;
        }
    }

    for (std::size_t i = 0; i < destinations.size(); ++i) {
        if (destinations[i]) ram[*destinations[i]] = interaction.object_flags[i];
    }
    ram[*actor_base + 0x13] = status.flags_13;
    ram[*actor_base + 0x14] = status.flags_14;
    if (grounded.followup_wrote) write_be16(*actor_base + 0x1e, grounded.field_1e);
    write_be32(*actor_base + 0x28, node.local_x);
    write_be32(*actor_base + 0x2c, node.local_y);
    write_be32(*actor_base + 0x30, node.velocity_x);
    write_be32(*actor_base + 0x34, node.velocity_y);
    write_be32(*actor_base + 0x38, collision.parent_ptr);
    write_be32(*actor_base + 0x3c, node.world_x);
    write_be32(*actor_base + 0x40, (static_cast<std::uint32_t>(grounded.field_40) << 16) | (node.world_y & 0xffffU));
    write_be32(*actor_base + 0x44, node.previous_x);
    write_be32(*actor_base + 0x48, node.previous_y);
    ram[*actor_base + 0x4c] = node.stamp;
    ram[*actor_base + 0x4d] = node.fractional_carry;
    if ((collision.status & 0x80U) != 0U) ram[*actor_base + 0x58] = status.field_58;
    write_be16(*actor_base + 0x6a, handoff.surface_word);
    return true;
}

std::optional<AirborneInteractionEntryPost> drive_airborne_interaction_entry_post(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject, 2> builtins,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint32_t actor, std::optional<std::uint8_t> classification,
    const std::array<TerrainBoundsSource, 3>& bounds_sources,
    std::uint8_t flags_13, std::uint8_t flags_14, std::uint8_t field_58,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint16_t field_64, std::uint16_t field_1e,
    std::uint8_t interaction_inhibit, std::span<const InteractionRegistrySlot, 16> slots,
    InteractionRegistryRegisters registers) noexcept {
    if (registers.actor_flags != flags_13) return decline_at(__LINE__);
    if (interaction_inhibit == 0U) {
        for (std::size_t i = 0; i < slots.size(); ++i) {
            if (slots[i].object != 0U && slots[i].object_slot == i && slots[i].candidate &&
                (slots[i].candidate->velocity_x != input.dx || slots[i].candidate->velocity_y != input.dy)) {
                return decline_at(__LINE__);
            }
        }
    }
    const auto bounds = setup_terrain_bounds(actor, classification, bounds_sources);
    if (!bounds) return decline_at(__LINE__);
    const auto& w = bounds->selected.words;
    input.bounds.x = w[0];
    input.bounds.y = w[1];
    input.bounds.width = w[2];
    input.bounds.height = w[3];
    input.bounds.enabled = bounds->field_435f;
    input.field_435f = bounds->field_435f;

    const auto interaction = scan_interaction_registry(interaction_inhibit, actor, slots, registers);
    if (!interaction) return decline_at(__LINE__);

    const auto entry = prepare_player_collision_entry(
        static_cast<std::uint16_t>(interaction->registers.d7),
        flags_14, {input.dx, input.dy, interaction->registers.actor_flags});
    input.dx = entry.prepared.delta_x;
    input.dy = entry.adjusted.field_34;
    input.field_435a = entry.prepared.field_435a;
    input.field_435b = entry.prepared.field_435b;
    input.reject_mask_marker = false;
    input.enable_open_marker_transition = true;
    input.marker_mask = entry.prepared.field_4356;

    const auto collision = drive_discovered_terrain_collision(
        input, builtins, builtin_table, ranges, first_dynamic_record, actor_slot, actor_reference);
    if (!collision || parent_address != collision->parent_ptr ||
        (parent_address != 0U) != parent.has_value()) {
        return decline_at(__LINE__);
    }

    const auto status = apply_player_collision_status(
        {entry.prepared.flags_13, flags_14, field_58}, collision->status);
    node.local_x = collision->x;
    node.local_y = collision->y;
    node.velocity_x = collision->dx;
    node.velocity_y = collision->dy;
    const auto handoff = finish_player_collision(node, parent, frame_stamp, collision->surface, status.flags_13);
    const auto updated = handoff.needs_followup
        ? player_collision_followup(field_64, static_cast<std::uint16_t>(node.world_y >> 16))
        : std::nullopt;
    return AirborneInteractionEntryPost{
        *bounds, *interaction, entry, *collision, status, node, handoff,
        updated.value_or(field_1e), updated.has_value()};
}

std::optional<AirborneCollisionWrapperResult> drive_airborne_collision_wrapper(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject, 2> builtins,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint32_t actor, std::optional<std::uint8_t> classification,
    const std::array<TerrainBoundsSource, 3>& bounds_sources,
    std::uint8_t flags_13, std::uint8_t flags_14, std::uint8_t field_58,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint16_t field_64, std::uint16_t field_1e,
    std::uint8_t interaction_inhibit, std::span<const InteractionRegistrySlot, 16> slots,
    InteractionRegistryRegisters registers,
    std::uint16_t filtered_input_word, std::uint8_t flags_98) noexcept {
    if (registers.actor_flags != flags_13) return decline_at(__LINE__);
    if (((filtered_input_word & 0x0050U) != 0U) && ((flags_98 & 0x08U) != 0U)) {
        flags_13 ^= 0x01U;
        registers.actor_flags = flags_13;
    }
    const auto saved_field_34 = input.dy;
    const auto post = drive_airborne_interaction_entry_post(
        input, builtins, builtin_table, ranges, first_dynamic_record, actor_slot, actor_reference,
        actor, classification, bounds_sources, flags_13, flags_14, field_58, node, parent_address,
        parent, frame_stamp, field_64, field_1e, interaction_inhibit, slots, registers);
    if (!post) return decline_at(__LINE__);
    const auto final_field_34 = player_jump_collision_field(
        saved_field_34, post->collision.dy, post->status.flags_14);
    return AirborneCollisionWrapperResult{flags_13, saved_field_34, *post, final_field_34};
}

std::optional<PlayerJumpFrameResult> drive_player_jump_frame(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject, 2> builtins,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint32_t actor, std::optional<std::uint8_t> classification,
    const std::array<TerrainBoundsSource, 3>& bounds_sources,
    std::uint8_t flags_13, std::uint8_t flags_14, std::uint8_t field_58,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint16_t field_64, std::uint16_t field_1e,
    std::uint8_t interaction_inhibit, std::span<const InteractionRegistrySlot, 16> slots,
    InteractionRegistryRegisters registers,
    std::uint32_t filtered_input, std::uint8_t flags_98, std::uint32_t current_handler) noexcept {
    const auto eased_dy = player_jump_vertical_tick(input.dy);
    const auto eased_dx = player_jump_horizontal_tick(input.dx, filtered_input);
    input.dx = eased_dx;
    input.dy = eased_dy;
    const auto wrapper = drive_airborne_collision_wrapper(
        input, builtins, builtin_table, ranges, first_dynamic_record, actor_slot, actor_reference,
        actor, classification, bounds_sources, flags_13, flags_14, field_58, node, parent_address,
        parent, frame_stamp, field_64, field_1e, interaction_inhibit, slots, registers,
        static_cast<std::uint16_t>(filtered_input), flags_98);
    if (!wrapper) return decline_at(__LINE__);
    const auto field_76 = player_jump_phase_flag(wrapper->final_field_34);
    const auto next_handler = player_jump_landing_transition(
        current_handler, wrapper->post.status.flags_13);
    return PlayerJumpFrameResult{eased_dx, eased_dy, *wrapper, field_76, next_handler};
}

void refresh_motion(MotionNode& node, std::optional<ParentMotion> parent, std::uint8_t frame_stamp) noexcept {
    const auto old_x = node.world_x;
    const auto old_y = node.world_y;
    node.world_x = node.local_x;
    node.world_y = node.local_y;
    node.fractional_carry = 0;
    if (parent) {
        const auto carry_x = ((node.local_x & 0xFFFFU) + (parent->world_x & 0xFFFFU)) > 0xFFFFU;
        const auto carry_y = ((node.local_y & 0xFFFFU) + (parent->world_y & 0xFFFFU)) > 0xFFFFU;
        node.world_x += parent->world_x;
        node.world_y += parent->world_y;
        node.fractional_carry = static_cast<std::uint8_t>((carry_y ? 2 : 0) | (carry_x ? 1 : 0) | parent->fractional_carry);
    }
    if (node.stamp == 0) {
        node.stamp = frame_stamp;
        node.previous_x = node.world_x;
        node.previous_y = node.world_y;
    } else if (node.stamp != frame_stamp) {
        node.stamp = frame_stamp;
        node.previous_x = old_x;
        node.previous_y = old_y;
    }
}

std::uint32_t motion_refresh_cycles(const MotionNode& node, bool has_parent, std::uint8_t frame_stamp) noexcept {
    return 112U + (has_parent ? 86U : 0U) + 74U + (node.stamp == 0U ? 58U : node.stamp == frame_stamp ? 30U : 72U);
}

std::optional<MotionNode> refresh_motion_in_work_ram(CartridgeRam& ram, std::uint32_t node_address) noexcept {
    const auto valid=[](std::uint32_t address) {
        return address>=0x100000U && (address&1U)==0 && address<=0x10ffdaU;
    };
    constexpr std::uint32_t clock=0x105b0aU;
    if (!valid(node_address) || (node_address<=clock && clock<node_address+0x26U)) return decline_at(__LINE__);
    const auto read32=[&](std::uint32_t address) {
        const auto i=static_cast<std::size_t>(address-0x100000U);
        return (static_cast<std::uint32_t>(ram.bytes[i])<<24) |
            (static_cast<std::uint32_t>(ram.bytes[i+1])<<16) |
            (static_cast<std::uint32_t>(ram.bytes[i+2])<<8) | ram.bytes[i+3];
    };
    const auto parent_address=read32(node_address+0x10U);
    if (parent_address && !valid(parent_address)) return decline_at(__LINE__);
    MotionNode node{read32(node_address),read32(node_address+4),read32(node_address+8),read32(node_address+0xc),
        read32(node_address+0x14),read32(node_address+0x18),read32(node_address+0x1c),read32(node_address+0x20),
        ram.bytes[node_address-0x100000U+0x24],ram.bytes[node_address-0x100000U+0x25]};
    std::optional<ParentMotion> parent;
    if (parent_address) parent=ParentMotion{read32(parent_address+0x14),read32(parent_address+0x18),
        ram.bytes[parent_address-0x100000U+0x25]};
    const auto now=ram.bytes[clock-0x100000U];
    ram.cycles += motion_refresh_cycles(node, parent.has_value(), now);
    refresh_motion(node,parent,now);
    const auto write32=[&](std::uint32_t address,std::uint32_t value) {
        const auto i=static_cast<std::size_t>(address-0x100000U);
        for (unsigned n=0;n<4;++n) ram.bytes[i+n]=static_cast<std::uint8_t>(value>>(24U-8U*n));
    };
    write32(node_address+0x14,node.world_x); write32(node_address+0x18,node.world_y);
    write32(node_address+0x1c,node.previous_x); write32(node_address+0x20,node.previous_y);
    ram.bytes[node_address-0x100000U+0x24]=node.stamp;
    ram.bytes[node_address-0x100000U+0x25]=node.fractional_carry;
    return node;
}

InitializedChildMotion initialize_child_motion(MotionNode child, std::uint32_t d0, std::uint32_t d1,
    MotionReference actor, MotionReference reference, std::uint8_t reference_carry,
    std::uint8_t frame_stamp) noexcept {
    const std::uint32_t offset_x=d0<<16;
    const std::uint32_t offset_y=d1<<16;
    child.local_x=offset_x+actor.current_x-reference.current_x;
    child.local_y=offset_y+actor.current_y-reference.current_y;
    child.velocity_x=child.local_x-(offset_x+actor.previous_x-reference.previous_x);
    child.velocity_y=child.local_y-(offset_y+actor.previous_y-reference.previous_y);
    refresh_motion(child,ParentMotion{reference.current_x,reference.current_y,reference_carry},frame_stamp);
    return {child,0x10e76aU};
}

std::optional<InitializedChildMotion> initialize_child_motion_in_work_ram(CartridgeRam& ram,
    std::uint32_t actor, std::uint32_t child, std::uint32_t d0, std::uint32_t d1) noexcept {
    if (actor<0x100000U || child<0x100000U || (actor&1U) || (child&1U) ||
        actor>0x10ffb4U || child>0x10ffb2U) return decline_at(__LINE__);
    const auto overlap=[](std::uint32_t a,std::uint32_t an,std::uint32_t b,std::uint32_t bn) {
        return a<b+bn && b<a+an;
    };
    constexpr std::uint32_t ref=0x10e76aU, clock=0x105b0aU;
    if (overlap(actor+0x3c,0x10,child+0x28,0x26) ||
        overlap(actor+0x3c,0x10,ref+0x14,0x12) || overlap(child+0x28,0x26,ref+0x14,0x12) ||
        overlap(actor+0x3c,0x10,clock,1) || overlap(child+0x28,0x26,clock,1)) return decline_at(__LINE__);
    const auto byte=[&](std::uint32_t address) { return ram.bytes[address-0x100000U]; };
    const auto read32=[&](std::uint32_t address) {
        return (static_cast<std::uint32_t>(byte(address))<<24) | (static_cast<std::uint32_t>(byte(address+1))<<16) |
            (static_cast<std::uint32_t>(byte(address+2))<<8) | byte(address+3);
    };
    const auto write32=[&](std::uint32_t address,std::uint32_t value) {
        for (unsigned i=0;i<4;++i) ram.bytes[address-0x100000U+i]=static_cast<std::uint8_t>(value>>(24-8*i));
    };
    MotionNode node{};
    node.world_x=read32(child+0x3c); node.world_y=read32(child+0x40);
    node.previous_x=read32(child+0x44); node.previous_y=read32(child+0x48); node.stamp=byte(child+0x4c);
    const MotionReference actor_motion{read32(actor+0x3c),read32(actor+0x40),read32(actor+0x44),read32(actor+0x48)};
    const MotionReference reference{read32(ref+0x14),read32(ref+0x18),read32(ref+0x1c),read32(ref+0x20)};
    const auto result=initialize_child_motion(node,d0,d1,actor_motion,reference,byte(ref+0x25),byte(clock));
    write32(child+0x28,result.node.local_x); write32(child+0x2c,result.node.local_y);
    write32(child+0x30,result.node.velocity_x); write32(child+0x34,result.node.velocity_y);
    write32(child+0x38,result.parent_address); write32(child+0x3c,result.node.world_x); write32(child+0x40,result.node.world_y);
    write32(child+0x44,result.node.previous_x); write32(child+0x48,result.node.previous_y);
    ram.bytes[child-0x100000U+0x4c]=result.node.stamp;
    ram.bytes[child-0x100000U+0x4d]=result.node.fractional_carry;
    return result;
}

void advance_motion(MotionNode& node, std::optional<ParentMotion> parent, std::uint8_t frame_stamp) noexcept {
    node.local_x += node.velocity_x;
    node.local_y += node.velocity_y;
    refresh_motion(node, parent, frame_stamp);
}

std::optional<MotionNode> advance_motion_in_work_ram(CartridgeRam& ram, std::uint32_t node_address) noexcept {
    const auto valid=[](std::uint32_t address) {
        return address>=0x100000U && (address&1U)==0U && address<=0x10ffdaU;
    };
    constexpr std::uint32_t clock=0x105b0aU;
    if (!valid(node_address) || (node_address<=clock && clock<node_address+0x26U)) return decline_at(__LINE__);
    const auto read32=[&](std::uint32_t address) {
        const auto i=static_cast<std::size_t>(address-0x100000U);
        return (static_cast<std::uint32_t>(ram.bytes[i])<<24) |
            (static_cast<std::uint32_t>(ram.bytes[i+1])<<16) |
            (static_cast<std::uint32_t>(ram.bytes[i+2])<<8) | ram.bytes[i+3];
    };
    const auto parent_address=read32(node_address+0x10U);
    if (parent_address && !valid(parent_address)) return decline_at(__LINE__);
    const auto write32=[&](std::uint32_t address,std::uint32_t value) {
        const auto i=static_cast<std::size_t>(address-0x100000U);
        for (unsigned n=0;n<4;++n) ram.bytes[i+n]=static_cast<std::uint8_t>(value>>(24U-8U*n));
    };
    write32(node_address,read32(node_address)+read32(node_address+8U));
    write32(node_address+4U,read32(node_address+4U)+read32(node_address+0xcU));
    const auto refreshed=refresh_motion_in_work_ram(ram,node_address);
    if (!refreshed) return decline_at(__LINE__);
    return refreshed;
}

// --- Entries of the terrain code (terrain.cpp) on work RAM ---

namespace {
using detail::Terrain;

TerrainCollisionDriverOutcome outcome_of(Terrain& t) {
    TerrainCollisionDriverOutcome out{};
    out.x=t.d0; out.y=t.d1; out.dx=t.d2; out.dy=t.d3;
    out.parent_ptr=t.a0; out.surface=t.d7; out.flags=static_cast<std::uint16_t>(t.d6);
    out.bound_flags=t.L(0x10c376U);
    return out;
}

std::optional<TerrainCollisionEntryResult> run_terrain_entry(CartridgeRam& ram, std::span<const std::uint8_t> p1,
    std::span<const std::uint8_t> p2, std::uint32_t a6, void (Terrain::*entry)()) noexcept {
    Terrain t(ram,p1,p2,a6);
    if (!t.ok) return decline_at(__LINE__);
    (t.*entry)();
    TerrainCollisionEntryResult out{};
    out.collision=outcome_of(t);
    out.status={t.B(a6+0x13U),t.B(a6+0x14U),t.B(a6+0x58U)};
    out.node={t.L(a6+0x28U),t.L(a6+0x2cU),t.L(a6+0x30U),t.L(a6+0x34U),t.L(a6+0x3cU),t.L(a6+0x40U),t.L(a6+0x44U),
        t.L(a6+0x48U),t.B(a6+0x4cU),t.B(a6+0x4dU)};
    if (!t.ok) return decline_at(__LINE__);
    return out;
}
}  // namespace

std::optional<TerrainChildPlacement> place_child_by_terrain_sweep_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6, std::uint32_t child,
    std::uint8_t d0_byte, std::int16_t dx_pixels, std::int16_t dy_pixels) noexcept {
    if (child<0x100000U || (child&1U) || child>0x10ff94U) return decline_at(__LINE__);
    Terrain t(ram,p1,p2,a6);
    if (!t.ok) return decline_at(__LINE__);
    t.place_child(child,d0_byte,static_cast<std::uint16_t>(dx_pixels),static_cast<std::uint16_t>(dy_pixels));
    if (!t.ok) return decline_at(__LINE__);
    return TerrainChildPlacement{t.d0,t.d1,t.a1,static_cast<std::uint8_t>(t.d6)};
}

std::optional<bool> probe_terrain_ledge_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1,
    std::span<const std::uint8_t> p2, std::uint32_t a6, std::int16_t dx_pixels,
    TerrainCollisionDriverOutcome* last_out) noexcept {
    Terrain t(ram,p1,p2,a6);
    if (!t.ok) return decline_at(__LINE__);
    const bool found=t.ledge(static_cast<std::uint16_t>(dx_pixels));
    if (last_out) *last_out=outcome_of(t);
    if (!t.ok) return decline_at(__LINE__);
    return found;
}

std::optional<TerrainFloorProbe> probe_terrain_floor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1,
    std::span<const std::uint8_t> p2, std::uint32_t a6, std::uint16_t dy_pixels) noexcept {
    Terrain t(ram,p1,p2,a6);
    if (!t.ok) return decline_at(__LINE__);
    const bool hit=t.floor_below(dy_pixels);
    if (!t.ok) return decline_at(__LINE__);
    return TerrainFloorProbe{static_cast<std::uint16_t>(t.d6),hit,
        hit ? static_cast<std::int16_t>(static_cast<std::uint16_t>(t.d0)) : std::int16_t{0},t.d1,t.d2,t.d3};
}

std::optional<std::uint16_t> probe_terrain_segment_from_offset_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
    std::uint32_t a6, std::int16_t start_x, std::int16_t start_y,
    std::int16_t end_x, std::int16_t end_y) noexcept {
    Terrain t(ram,p1,p2,a6);
    if (!t.ok) return decline_at(__LINE__);
    t.between(static_cast<std::uint16_t>(start_x),static_cast<std::uint16_t>(start_y),
        static_cast<std::uint16_t>(end_x),static_cast<std::uint16_t>(end_y));
    if (!t.ok) return decline_at(__LINE__);
    return static_cast<std::uint16_t>(t.d6);
}

std::optional<TerrainCollisionEntryResult> run_terrain_collision_entry_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6) noexcept {
    return run_terrain_entry(ram,p1,p2,a6,&Terrain::collide);
}

std::optional<TerrainCollisionEntryResult> run_platform_drop_collision_entry_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6) noexcept {
    return run_terrain_entry(ram,p1,p2,a6,&Terrain::drop);
}

std::optional<TerrainCollisionEntryResult> run_grounded_collision_entry_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6) noexcept {
    return run_terrain_entry(ram,p1,p2,a6,&Terrain::slide);
}

std::optional<TerrainCollisionEntryResult> run_bounded_airborne_collision_entry_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6) noexcept {
    return run_terrain_entry(ram,p1,p2,a6,&Terrain::collide_on_screen);
}

std::optional<TerrainCollisionEntryResult> run_bounded_grounded_collision_entry_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6) noexcept {
    return run_terrain_entry(ram,p1,p2,a6,&Terrain::slide_on_screen);
}

std::optional<TerrainCollisionEntryResult> run_terrain_probe_entry_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6) noexcept {
    return run_terrain_entry(ram,p1,p2,a6,&Terrain::stand);
}

} // namespace mslug2::recomp
