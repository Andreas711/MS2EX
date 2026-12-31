#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace mslug2::recomp {

struct InteractionSlot {
    std::uint32_t object{};
    std::uint8_t object_slot{}; // byte at object + 0x69, when object is nonzero
};

struct InteractionRegisters {
    std::uint32_t d6{}, d7{}, a0{}, a4{};
};

// Bounded P1 0x07844E..0x078477 and 0x0785BA..0x0785C9 path.
// Returns nullopt if any object is eligible and its interaction is unimplemented.
std::optional<InteractionRegisters> scan_inactive_interactions(
    std::uint8_t inhibit, std::span<const InteractionSlot,16> slots,
    InteractionRegisters registers) noexcept;

struct InteractionVerticalResult {
    std::uint32_t d1, d2, d3, d4, d5;
    // 0: first separation, 1: second separation, 2: continue to horizontal test.
    std::uint8_t path;
};

// P1 0x078480..0x0784DF vertical component for an already eligible object.
// parent_delta is zero when the actor has no parent, otherwise parent +0x18
// minus parent +0x20. All arithmetic is 68000-width wrapping arithmetic.
InteractionVerticalResult interaction_vertical_check(std::uint32_t velocity_y,
    std::uint32_t parent_delta, std::uint32_t actor_y, std::uint32_t object_y_a,
    std::uint32_t object_y_b, std::uint16_t offset_a, std::uint16_t offset_b) noexcept;

struct InteractionHorizontalEntry {
    std::uint32_t d0, d3, d4, d5;
    bool rejected;
};

// P1 0x0784E0..0x078515, after the eligible object's vertical check.
InteractionHorizontalEntry interaction_horizontal_entry(std::uint32_t velocity_x,
    std::uint32_t actor_x, std::uint32_t object_x, std::uint32_t object_reference_x,
    std::uint8_t object_flags, std::uint16_t origin, std::uint16_t width) noexcept;

struct InteractionHorizontalFlags {
    std::uint32_t d5;
    std::uint8_t actor_flags, object_flags;
};

// P1 0x078516..0x078599. Requires a non-rejected horizontal entry.
// The later descriptor-type and vertical check is not included.
std::optional<InteractionHorizontalFlags> interaction_horizontal_flags(
    InteractionHorizontalEntry entry, std::uint16_t midpoint, std::uint16_t origin,
    std::uint16_t width, std::uint8_t actor_flags, std::uint8_t object_flags) noexcept;

struct InteractionDescriptorResult { std::uint32_t d0, d7; };

// P1 0x07859A..0x0785B9, after the horizontal flag block.
InteractionDescriptorResult interaction_descriptor_check(std::uint16_t type,
    std::uint32_t actor_y, std::uint32_t object_y, std::uint16_t origin,
    std::uint16_t extent, std::uint32_t d0, std::uint32_t d7) noexcept;

struct InteractionCandidateInput {
    std::uint32_t velocity_x, velocity_y, parent_delta_x, parent_delta_y;
    std::uint32_t actor_x, actor_y, actor_y_other, object_x, object_reference_x, object_y, object_y_other, d7;
    std::uint16_t type, midpoint, x_origin, y_origin, width, y_extent;
    std::uint8_t actor_flags, object_flags;
};
struct InteractionCandidateResult {
    std::uint32_t d0, d1, d2, d3, d4, d5, d7;
    std::uint8_t actor_flags, object_flags, path;
};

// Eligible-object P1 0x078478..0x0785B9; caller supplies stable snapshots
// and distinct actor/object flag storage.
// Path 0/1: vertical rejection; 2: horizontal rejection; 3: completed.
InteractionCandidateResult resolve_interaction_candidate(InteractionCandidateInput input) noexcept;

struct InteractionRegistrySlot {
    std::uint32_t object{};
    std::uint8_t object_slot{}, object_flags{};
    std::optional<InteractionCandidateInput> candidate;
};
struct InteractionRegistryRegisters {
    std::uint32_t d0{}, d1{}, d2{}, d3{}, d4{}, d5{}, d6{}, d7{}, a0{}, a4{};
    std::uint8_t actor_flags{};
};
struct InteractionRegistryResult {
    InteractionRegistryRegisters registers;
    std::array<std::uint8_t,16> object_flags;
};

// Bounded P1 0x07844E..0x0785C9 scan. Returns nullopt for missing eligible
// snapshots, overlapping actor/object records, or inconsistent actor inputs.
std::optional<InteractionRegistryResult> scan_interaction_registry(std::uint8_t inhibit,
    std::uint32_t actor, std::span<const InteractionRegistrySlot,16> slots,
    InteractionRegistryRegisters registers) noexcept;

struct MotionNode {
    std::uint32_t local_x{}, local_y{}, velocity_x{}, velocity_y{};
    std::uint32_t world_x{}, world_y{}, previous_x{}, previous_y{};
    std::uint8_t stamp{}, fractional_carry{};
};

struct ParentMotion {
    std::uint32_t world_x{}, world_y{};
    std::uint8_t fractional_carry{};
};

struct MotionReference {
    std::uint32_t current_x, current_y, previous_x, previous_y;
};

struct InitializedChildMotion {
    MotionNode node;
    std::uint32_t parent_address;
};
struct CartridgeRam;

// P1 0x002FFA..0x003045 and refresh_motion: initialize child motion using
// disjoint actor and reference snapshots; coordinate arithmetic wraps at 32 bits.
InitializedChildMotion initialize_child_motion(MotionNode child, std::uint32_t d0, std::uint32_t d1,
    MotionReference actor, MotionReference reference, std::uint8_t reference_carry,
    std::uint8_t frame_stamp) noexcept;

// Apply the bounded callback to disjoint actor, child, reference and clock storage.
std::optional<InitializedChildMotion> initialize_child_motion_in_work_ram(CartridgeRam& ram,
    std::uint32_t actor, std::uint32_t child, std::uint32_t d0, std::uint32_t d1) noexcept;

struct RebasedMotion {
    std::uint32_t x, y, delta_x, delta_y;
};

struct TerrainSweepBounds {
    std::uint32_t min_x, min_y, max_x, max_y;
};

// P1 0x098AA4..0x098ACF: form signed-ordered swept endpoints. A non-null
// reference contributes its previous position to the start and current
// position to the end; arithmetic wraps exactly as 32-bit 68000 addition.
TerrainSweepBounds terrain_sweep_bounds(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::optional<MotionReference> reference) noexcept;

// P1 0x098B36..0x098B9B: test one already-eligible terrain object's
// four-byte signed-offset/unsigned-size descriptor against the swept bounds.
bool terrain_candidate_overlaps(TerrainSweepBounds sweep, MotionReference object,
    std::array<std::uint8_t, 4> descriptor) noexcept;

struct TerrainCandidate {
    MotionReference motion{};
    std::array<std::uint32_t, 4> ancestors{};
    std::optional<std::array<std::uint8_t, 4>> descriptor;
};

struct TerrainCandidateHeader {
    std::uint32_t parent, metadata;
    MotionReference motion;
};

// P1 0x098AE2..0x098B5D uses these big-endian fields from an object record.
// At least 0x2a bytes are required; pointers are returned without dereferencing.
std::optional<TerrainCandidateHeader> read_terrain_candidate_header(std::span<const std::uint8_t> record) noexcept;

struct TerrainDataRange {
    std::uint32_t address;
    std::span<const std::uint8_t> bytes;
};

struct InteractionRegistrySnapshot {
    std::uint32_t actor;
    std::uint8_t inhibit, actor_flags;
    std::array<InteractionRegistrySlot,16> slots;
    std::array<std::uint32_t,16> descriptors;
};

// Read the bounded P1 0x07844E..0x0785C9 scan inputs from non-overlapping
// address ranges. The optional override supplies the temporary actor +0x30.
std::optional<InteractionRegistrySnapshot> read_interaction_registry_snapshot(
    std::span<const TerrainDataRange> ranges, std::uint32_t actor,
    std::optional<std::uint32_t> velocity_override = std::nullopt) noexcept;

// Validate the scan result, registry pointers, eligible descriptor pointers,
// slot IDs and destination flag bytes before any write. Other snapshot inputs
// must remain stable until this operation completes.
bool apply_interaction_registry_flags(const InteractionRegistrySnapshot& snapshot,
    const InteractionRegistryResult& result, std::uint32_t ram_address,
    std::span<std::uint8_t> ram) noexcept;

// Resolve the fields used by P1 0x098AE2..0x098B5D through caller-supplied,
// non-overlapping byte ranges. Invalid, ambiguous or wrapping reads fail.
// For a present descriptor, every dereferenced link and all four descriptor
// bytes must be available even if a later selector filter would skip it.
std::optional<TerrainCandidate> resolve_terrain_candidate(
    std::span<const TerrainDataRange> ranges, std::uint32_t record_address) noexcept;

struct BuiltinTerrainLink {
    std::uint32_t metadata, target;
};

// P1 0x098220..0x098233: read an object's +0x2c pointer and, when nonzero,
// its +4 target. A zero field is an inactive object; nullopt is an invalid read.
std::optional<BuiltinTerrainLink> resolve_builtin_terrain_link(
    std::span<const TerrainDataRange> ranges, std::uint32_t object_address) noexcept;

inline constexpr std::uint32_t kBuiltinTerrainListAddress = 0x000981f2U;
struct TerrainIteratorState {
    std::uint32_t cursor;
    std::uint16_t dynamic_index;
};

// P1 0x0981FE..0x09820B and 0x098A76..0x098A7D reset the shared list
// cursor and dynamic index. Other shared collision state is unaffected.
TerrainIteratorState initialize_terrain_iterator() noexcept;

struct BuiltinTerrainNext {
    std::uint32_t object, metadata, target, next_cursor;
    bool dynamic_fallback;
};

// P1 0x09820C..0x09823B reads the three-longword P1 list and skips inactive
// objects. The table must contain a zero terminator; dynamic selection itself
// is outside this contract. Nullopt means malformed input or an invalid read.
std::optional<BuiltinTerrainNext> next_builtin_terrain_object(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    std::uint32_t cursor) noexcept;

struct TerrainCandidateSelection {
    std::optional<std::uint8_t> slot;
    std::uint16_t next_index;
};

// P1 0x098A7E..0x098BC5, expressed over eight predecoded slots. The caller
// resolves and validates each metadata pointer and up to four parent links;
// a zero link terminates that chain. The next index is preserved when >= 8.
TerrainCandidateSelection select_terrain_candidate(std::uint16_t start_index, std::uint8_t actor_slot,
    std::uint32_t actor_reference, TerrainSweepBounds sweep,
    const std::array<TerrainCandidate, 8>& candidates) noexcept;

// Bounded composition of P1 0x098A7E..0x098BC5 over caller-supplied ranges.
// Slots use the original 0x2c-byte stride. Nullopt means required data could
// not be resolved; the selector does not read later slots after a match.
std::optional<TerrainCandidateSelection> select_terrain_candidate_from_ranges(
    std::span<const TerrainDataRange> ranges, std::uint32_t first_record_address,
    std::uint16_t start_index, std::uint8_t actor_slot, std::uint32_t actor_reference,
    TerrainSweepBounds sweep) noexcept;

struct TerrainIteratorNext {
    std::uint32_t object, next_cursor;
    std::uint16_t next_dynamic_index;
    bool dynamic_fallback;
};

// P1 0x09820C..0x09823B and 0x098A7E..0x098BC5: use the built-in list first,
// then the bounded dynamic selector. The caller supplies the table, cursor,
// dynamic slot base and readable ranges; unresolved data returns nullopt.
std::optional<TerrainIteratorNext> next_terrain_object_from_ranges(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    std::uint32_t cursor, std::uint32_t first_dynamic_record, std::uint16_t dynamic_index,
    std::uint8_t actor_slot, std::uint32_t actor_reference, TerrainSweepBounds sweep) noexcept;

struct MotionBounds {
    std::uint16_t x, y, width, height;
    std::uint8_t enabled, disable_all, disable_y;
};

struct TerrainBoundsSource {
    std::uint32_t address;
    std::array<std::uint16_t, 4> words;
};
struct TerrainBoundsSetup {
    std::uint8_t field_435c, field_435f;
    TerrainBoundsSource selected;
};
// P1 0x09745E..0x09746B: clear the two collision configuration bytes.
std::array<std::uint8_t, 2> disable_terrain_bounds() noexcept;
// P1 0x09746C..0x0974BB. For non-player actors the caller supplies the
// low-byte result of the original external classifier at 0x0D43DE.
std::optional<TerrainBoundsSetup> setup_terrain_bounds(std::uint32_t actor,
    std::optional<std::uint8_t> classification, const std::array<TerrainBoundsSource, 3>& sources) noexcept;
// P1 0x0D43DE..0x0D43FB: compare the actor's low word against two registry words.
std::uint8_t classify_terrain_actor(std::uint32_t actor, std::uint16_t first, std::uint16_t second) noexcept;
// P1 0x097478..0x09749B and the separately reconstructed classifier/setup.
TerrainBoundsSetup setup_terrain_bounds_for_actor(std::uint32_t actor, std::uint16_t first,
    std::uint16_t second, const std::array<TerrainBoundsSource, 3>& sources) noexcept;

struct BoundedMotion {
    std::uint32_t delta_x, delta_y, flags;
};

struct TerrainStep {
    std::uint32_t step, remainder;
};

// P1 0x097DDE..0x097E07 and 0x098040..0x098067: split a signed
// 16.16 delta into a maximum eight-pixel step and a wrapping remainder.
TerrainStep split_terrain_step(std::uint32_t delta) noexcept;

struct OpenTerrainAdvance {
    std::uint32_t position, remaining;
    std::uint8_t negative_direction;
};

// Bounded path of P1 0x097C92..0x097F3F: empty current shape, and an
// X step that remains inside the same 8-pixel cell. Other paths are rejected.
// Result D7 is zero; unrelated registers and condition codes are not modeled.
std::optional<OpenTerrainAdvance> advance_open_terrain_x(
    std::uint32_t position, std::uint32_t delta, std::uint16_t shape) noexcept;

// Bounded path of P1 0x097C92..0x097F3F: supported horizontal shape 0x04..0x24
// whose surface calculation returns 0x80000000 or an opposite-sign distance,
// followed by a split X step that remains inside the same 8-pixel cell.
std::optional<OpenTerrainAdvance> advance_shaped_terrain_x_same_cell(
    std::uint32_t x, std::uint32_t y, std::uint32_t dx, std::uint16_t shape) noexcept;

// P1 0x097D70..0x097DDD: a same-direction slope distance at or beyond the
// remaining X movement, with the resulting position still in the same cell.
std::optional<OpenTerrainAdvance> advance_shaped_terrain_x_short_same_cell(
    std::uint32_t x, std::uint32_t y, std::uint32_t dx, std::uint16_t shape) noexcept;

struct TerrainVerticalContact {
    std::uint32_t position, remaining;
    std::uint16_t shape, flags;
    std::uint8_t negative_direction;
};

struct TerrainHorizontalContact {
    std::uint32_t position, remaining;
    std::uint16_t shape, flags;
    std::uint8_t negative_direction;
};
// Bounded P1 0x097CE4..0x097D6F same-cell surface contact with a
// cleared direction-filter result; the stored shape remains unchanged.
// Cross-cell and retained-filter paths are external.
std::optional<TerrainHorizontalContact> contact_terrain_x_same_cell(
    std::uint32_t x, std::uint32_t y, std::uint32_t dx, std::uint32_t dy,
    std::uint16_t shape, std::uint16_t flags) noexcept;

// Bounded path of P1 0x097F40..0x09803F: slope indices 0x04..0x24,
// contact within the current cell, followed by a cleared shape filter.
// Returns D1, D3, shape, collision flags and direction; D7 is 0xffffffff.
std::optional<TerrainVerticalContact> contact_terrain_y_same_cell(
    std::uint32_t x, std::uint32_t y, std::uint32_t dx, std::uint32_t dy,
    std::uint16_t shape, std::uint16_t flags) noexcept;

// Bounded P1 0x097F40..0x09803F path: supported slope 0x04..0x24 with a
// same-direction vertical surface distance beyond dy, and a step that remains
// inside the same 8-pixel cell. Returns updated Y, zero remaining delta, and
// direction; D7 is zero.
std::optional<OpenTerrainAdvance> advance_shaped_terrain_y_same_cell(
    std::uint32_t x, std::uint32_t y, std::uint32_t dy, std::uint16_t shape) noexcept;

// P1 0x097F58..0x097F6D and 0x098040..0x098155: slope distance points
// away from Y movement (or is the sentinel); the split step stays in-cell.
std::optional<OpenTerrainAdvance> advance_shaped_terrain_y_away_same_cell(
    std::uint32_t x, std::uint32_t y, std::uint32_t dy, std::uint16_t shape) noexcept;

struct TerrainAxisOutcome {
    std::uint32_t position, remaining, result;
    std::uint16_t shape, flags;
    std::uint8_t negative_direction;
};

// Compose only the translated per-axis paths. A missing result means the
// original would take an unimplemented path; callers must not guess a result.
std::optional<TerrainAxisOutcome> solve_terrain_x_bounded(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint16_t flags) noexcept;
std::optional<TerrainAxisOutcome> solve_terrain_y_bounded(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint16_t flags) noexcept;

// Bounded P1 0x097E24..0x097E8F path for a step from an empty cell across
// a boundary into a decoded destination value of zero. The caller supplies
// the destination decoder's D7 and flags, and the pre-lookup field 0x4368.
// Other destination values and the marker-1 branch remain unsupported.
std::optional<TerrainAxisOutcome> advance_terrain_x_across_empty(std::uint32_t x, std::uint32_t dx,
    std::uint16_t shape, std::uint32_t destination_value, std::uint16_t destination_flags,
    std::uint8_t marker_4368) noexcept;

// Bounded P1 0x097CA0..0x097ECA path for a step from an empty or non-contact
// shaped cell across a boundary into an empty cell or a supported destination
// shape (0x04..0x24) that either has no intersection, lies behind the entry
// direction, or is cleared by the direction filter.
std::optional<TerrainAxisOutcome> advance_terrain_x_across_cell(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint32_t destination_value,
    std::uint16_t destination_flags, std::uint8_t marker_4368) noexcept;

struct TerrainVelocityProjection {
    std::uint32_t dx, dy;
    std::uint16_t flags;
    std::uint32_t bound_flags;
};

// P1 0x097A26..0x097C91: update remaining deltas, collision flags (0x4366),
// and boundary clamp bytes (0x4376..0x4379) when a terrain shape is retained.
// vertical_entry selects the 0x097C82 wrapper used by the Y solver.
std::optional<TerrainVelocityProjection> project_terrain_velocity(
    std::uint16_t shape, std::uint32_t dx, std::uint32_t dy,
    std::uint16_t flags, std::uint16_t group, std::uint32_t bound_flags,
    bool vertical_entry = false) noexcept;

struct TerrainStepOutcome {
    std::uint32_t x, y, dx, dy, result;
    std::uint16_t shape, flags;
    std::uint32_t bound_flags;
    std::uint8_t negative_direction;
};

// Extended P1 0x097CA0..0x097F3F horizontal crossing path including the
// retained-shape velocity projection, backup (new_x + distance), and optional
// previous-cell re-decode at 0x097ECC..0x097F3D.
std::optional<TerrainStepOutcome> advance_terrain_x_across_cell(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint32_t destination_value,
    std::uint16_t destination_flags, std::uint8_t marker_4368, std::uint32_t bound_flags,
    std::uint32_t backup_value = 0, std::uint16_t backup_flags = 0,
    bool has_backup_decode = false) noexcept;

// Bounded P1 0x097F58..0x097F6D and 0x098040..0x098155 vertical cell-crossing
// path from an empty or non-contact shaped cell across a boundary into an
// empty or supported destination cell (0x04..0x34), including retained-shape
// velocity projection, backup (new_y + distance), and optional previous-cell
// re-decode at 0x098108..0x098153.
std::optional<TerrainStepOutcome> advance_terrain_y_across_cell(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint32_t destination_value,
    std::uint16_t destination_flags, std::uint32_t bound_flags = 0,
    std::uint32_t backup_value = 0, std::uint16_t backup_flags = 0,
    bool has_backup_decode = false) noexcept;

// Compose same-cell and cell-crossing per-axis solver paths, including
// retained-shape velocity projection (0x097A26 / 0x097C82).
std::optional<TerrainStepOutcome> solve_terrain_x_step(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint16_t flags,
    std::uint16_t group = 0, std::uint32_t bound_flags = 0,
    std::uint32_t destination_value = 0, std::uint16_t destination_flags = 0,
    bool has_destination_decode = false, std::uint8_t marker_4368 = 0,
    std::uint32_t backup_value = 0, std::uint16_t backup_flags = 0,
    bool has_backup_decode = false) noexcept;
std::optional<TerrainStepOutcome> solve_terrain_y_step(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint16_t flags,
    std::uint16_t group = 0, std::uint32_t bound_flags = 0,
    std::uint32_t destination_value = 0, std::uint16_t destination_flags = 0,
    bool has_destination_decode = false, std::uint32_t backup_value = 0,
    std::uint16_t backup_flags = 0, bool has_backup_decode = false) noexcept;

struct PlayerCollisionStatus {
    std::uint8_t flags_13, flags_14, field_58;
};

struct TerrainRetryState {
    std::uint32_t previous_object, previous_dx, previous_dy;
    std::uint8_t first_pass;
};

// P1 0x098350..0x098369: initialize retry tracking after the initial bounds
// call. The surrounding collision traversal and subsequent retries are separate.
TerrainRetryState initialize_terrain_retry() noexcept;

struct TerrainPostLoopResult {
    std::uint32_t x, y, delta_x, delta_y;
    std::uint16_t flags;
};

// P1 0x098394..0x0983B1 restores the saved origin, computes actual movement
// from the solver's returned position, and marks terrain shape 0x3c.
TerrainPostLoopResult terrain_post_loop(std::uint32_t saved_x, std::uint32_t saved_y,
    std::uint32_t solved_x, std::uint32_t solved_y, std::uint16_t shape, std::uint16_t flags) noexcept;

struct TerrainRetryDecision {
    std::uint32_t previous_object;
    std::uint16_t flags;
    std::uint8_t first_pass;
    bool stop_at_bounds;
};

// P1 0x0983B2..0x0983F1 updates retry bookkeeping after one terrain loop.
// The caller handles the subsequent stop or object traversal branch.
TerrainRetryDecision decide_terrain_retry(std::uint32_t actual_dx, std::uint32_t actual_dy,
    std::uint32_t requested_dx, std::uint32_t requested_dy, std::uint32_t object,
    std::uint32_t previous_object, std::uint32_t bound_flags, std::uint16_t flags,
    std::uint8_t first_pass) noexcept;

struct PlayerCollisionPreparation {
    std::uint32_t delta_x, field_4356;
    std::uint8_t flags_13, field_435a, field_435b;
};

struct PlayerCollisionStart {
    std::uint32_t field_30, field_34;
    std::uint8_t flags_13;
};

// P1 0x099D80..0x099DC1: apply the pre-collision state adjustment based on
// the low word returned by the preceding check and the player's flag bytes.
// The preceding checks and later collision call are outside this contract.
PlayerCollisionStart adjust_player_collision_start(std::uint16_t check_word, std::uint8_t flags_14,
    PlayerCollisionStart state) noexcept;

// P1 0x099DC2..0x099E03 prepares the player collision call. It clears
// one-shot horizontal restrictions and resets shared collision fields;
// the preceding state adjustment and collision solver are separate.
PlayerCollisionPreparation prepare_player_collision(std::uint32_t delta_x, std::uint8_t flags_13) noexcept;

struct GroundedProjection { std::uint32_t vertical, horizontal; };
// P2 0x1E0522..0x1E053D; table starts at P2 0x1E0086.
std::optional<GroundedProjection> project_grounded_speed(std::uint32_t speed,
    std::uint16_t orientation, std::span<const std::uint8_t> table) noexcept;
struct GroundedCollisionPreparation {
    std::uint32_t delta_x, delta_y, field_4356;
    std::uint8_t flags_13, field_435a, field_435b;
};
// P1 0x099F06..0x099FAB. The caller supplies the preceding surface result,
// the P1 0x099E9A table, and the external 0x2E0522 projection when required.
std::optional<GroundedCollisionPreparation> prepare_grounded_collision(
    std::uint32_t surface_distance, std::uint16_t surface_shape,
    std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::span<const std::uint8_t> mask_table,
    std::optional<GroundedProjection> projection) noexcept;

// Compose P1 0x099F06..0x099FAB with its P2 0x1E0522 projection call.
// Surface scanning and the subsequent collision driver remain external.
std::optional<GroundedCollisionPreparation> prepare_grounded_collision_from_surface(
    std::uint32_t surface_distance, std::uint16_t surface_shape, std::uint16_t orientation,
    std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table) noexcept;

// P1 0x099FB0..0x099FDB: bounded post-collision word adjustment.
std::uint16_t adjust_grounded_collision_phase(std::uint32_t collision_result,
    std::uint16_t x_word, std::uint16_t phase_word) noexcept;

struct PlayerCollisionEntry {
    PlayerCollisionStart adjusted;
    PlayerCollisionPreparation prepared;
};

// P1 0x099D80..0x099E03: combine the bounded start adjustment and collision
// preparation. Input is the previous check's low word; collision is not run.
PlayerCollisionEntry prepare_player_collision_entry(std::uint16_t check_word, std::uint8_t flags_14,
    PlayerCollisionStart state) noexcept;

struct TerrainCellDecode {
    std::uint32_t value;
    std::uint16_t flags;
    std::uint8_t special;
};
struct DynamicTerrainRaw {
    std::uint32_t packed_cell;
    std::uint8_t special;
    bool in_bounds;
};
// P1 0x098BC6..0x098C0F. Descriptor begins at the dynamic object's +0x26
// pointer; bytes at offset 10 onward are the row-major cells. Negative signed
// indexed offsets and missing bytes are rejected, rather than host-read.
std::optional<DynamicTerrainRaw> read_dynamic_terrain_cell(
    std::span<const std::uint8_t> descriptor, std::uint16_t x_px, std::uint16_t y_px) noexcept;
// Resolve object +0x26 and the descriptor through non-overlapping addressed
// ranges. Missing, wrapping or negative-indexed reads are rejected.
std::optional<DynamicTerrainRaw> read_dynamic_terrain_cell_from_ranges(
    std::span<const TerrainDataRange> ranges, std::uint32_t object, std::uint16_t x_px, std::uint16_t y_px) noexcept;
// P1 0x0974BC..0x097569, dynamic branch plus shared decode. A trapped tile
// index returns nullopt; the caller owns descriptor resolution and CPU state.
std::optional<TerrainCellDecode> decode_dynamic_terrain_cell(DynamicTerrainRaw raw,
    std::uint8_t field_435f, std::uint8_t field_435a, std::uint16_t flags) noexcept;

struct TerrainShapeFilter {
    std::uint16_t shape, flags;
};

// P1 0x09756E..0x097605 filters a shape using signed, wrapping 32-bit
// deltas. Unsupported or unaligned dispatcher indices are rejected.
std::optional<TerrainShapeFilter> filter_terrain_shape(std::uint16_t shape,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t flags) noexcept;

// Bounded P1 0x097C92..0x097CE3 path: the current supported shape is at
// horizontal contact and its direction filter clears it. Position and deltas
// remain unchanged, and D7 returns 0xffffffff. Other cases are rejected.
std::optional<TerrainShapeFilter> contact_terrain_x_at_surface(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint16_t flags) noexcept;

// Bounded P1 0x097F40..0x097F91 path: the current supported slope 0x04..0x24
// is at vertical contact and its direction filter clears it. Position and
// deltas remain unchanged, and D7 returns 0xffffffff. Other cases are rejected.
std::optional<TerrainShapeFilter> contact_terrain_y_at_surface(std::uint32_t x, std::uint32_t y,
    std::uint32_t dx, std::uint32_t dy, std::uint16_t shape, std::uint16_t flags) noexcept;

// P1 0x097502..0x097517. No table means the three-bit group is unchanged;
// a supplied table must contain at least eight bytes.
std::optional<std::uint8_t> resolve_terrain_group(
    std::uint8_t raw, std::optional<std::span<const std::uint8_t>> table) noexcept;

// P1 0x097500..0x097567, for the two built-in terrain objects only.
// group is the resolved high-three-bit value, after optional ROM/RAM remapping.
// The returned value is D7, flags is field 0x4366, and special is D6's low byte.
TerrainCellDecode decode_terrain_cell(std::uint8_t raw, std::uint8_t group,
                                      std::uint8_t field_435f, std::uint8_t field_435a,
                                      std::uint16_t flags) noexcept;

// P1 0x097606..0x0977C1: D7 output for horizontal shape indices 0x00..0x38
// (0x00 and 0x2C..0x38 return the no-intersection sentinel, 0x28 is the
// falling diagonal), in 16.16 coordinates. The walls 0x3C/0x40/0x44
// (0x0977C2..0x097829) depend on scratch flags and are rejected here.
// 0x80000000 is the original no-intersection sentinel. D6 and condition codes
// are not modeled; the observed caller overwrites D6 after this calculation.
std::optional<std::uint32_t> terrain_horizontal_shape(std::uint16_t index,
                                                       std::uint32_t x, std::uint32_t y) noexcept;

// P1 0x09782A..0x09799F: D7 output for vertical shape indices 0x04..0x34.
// D6 and condition codes are omitted; other indices are unsupported.
std::optional<std::uint32_t> terrain_vertical_shape(std::uint16_t index,
                                                     std::uint32_t x, std::uint32_t y) noexcept;

// P1 0x09782A..0x0979D7 including the walls, whose distance reads the collision scratch: 0x10C35C (set: no
// intersection) and the direction flag 0x10C364. 0x00 / 0x38 / 0x40 / 0x44 return the sentinel 0x80000000.
std::optional<std::uint32_t> terrain_vertical_shape_with_walls(std::uint16_t index, std::uint32_t x, std::uint32_t y,
    std::uint8_t field_435c, std::uint8_t negative) noexcept;

// P1 0x0974E2..0x0974FB: byte offset within either built-in terrain object.
// Input is the low word of each coordinate register at this call site.
std::uint16_t terrain_grid_offset(std::uint16_t x, std::uint16_t y) noexcept;

inline constexpr std::uint32_t kPrimaryTerrainGridObjectAddress = 0x0010C538U;
inline constexpr std::uint32_t kSecondaryTerrainGridObjectAddress = 0x0010D5BEU;

// P1 0x0974BC..0x097569: dispatch terrain cell lookup for null or the two
// 4,096-byte stage terrain grid objects (0x10C538 / 0x10D5BE). Non-grid objects
// (0x098BC6) are rejected.
std::optional<TerrainCellDecode> lookup_terrain_grid_cell(
    std::uint32_t object_ptr, std::uint16_t x_px, std::uint16_t y_px,
    std::uint8_t field_435f, std::uint8_t field_435a, std::uint16_t flags,
    std::span<const std::uint8_t, 4096> grid,
    std::optional<std::span<const std::uint8_t>> group_table = std::nullopt) noexcept;

// P1 0x0979D8..0x097A25: look up the 16-bit surface orientation word for a
// terrain shape index 0x00..0x44 (step 4).
std::optional<std::uint16_t> terrain_surface_orientation(std::uint16_t shape) noexcept;

struct TerrainSurfaceBest {
    std::uint32_t distance, object, cell;
    std::uint16_t shape;
};
struct TerrainSurfaceScanInitial {
    TerrainSurfaceBest best;
    std::uint32_t dx, dy;
    std::uint8_t negative_direction;
};
// P1 0x098664..0x09868B: initial state before iterator initialization.
TerrainSurfaceScanInitial initialize_terrain_surface_scan() noexcept;
struct TerrainSurfaceSample { std::uint32_t cell, distance; };
struct TerrainSurfaceCandidate { bool reaches_comparison, used_second; TerrainSurfaceSample sample; };
// P1 0x0986CE..0x098727, with lookup/filter/distance calculations supplied by
// the caller. A missing required second sample returns nullopt.
std::optional<TerrainSurfaceCandidate> choose_terrain_surface_sample(TerrainSurfaceSample first,
    std::optional<TerrainSurfaceSample> second) noexcept;
// P1 0x098728..0x098755. Input cell packs group in the high word and shape
// in the low word. Missing shape-table entries return nullopt on selection.
std::optional<TerrainSurfaceBest> select_terrain_surface(TerrainSurfaceBest best,
    std::uint32_t candidate_distance, std::uint32_t candidate_object, std::uint32_t candidate_cell) noexcept;
// P1 0x0986CE..0x098755: compose the already-evaluated sample decision and
// best-result update for one object; lookup, filtering and iteration remain external.
std::optional<TerrainSurfaceBest> apply_terrain_surface_sample(TerrainSurfaceBest best, std::uint32_t object,
    TerrainSurfaceSample first, std::optional<TerrainSurfaceSample> second) noexcept;
struct TerrainSurfaceProbeOutcome { TerrainSurfaceBest best; std::uint16_t flags; };
// P1 0x098664..0x09876F: one selected dynamic object with caller-supplied
// current best and object-local coordinates; discovery is external.
std::optional<TerrainSurfaceProbeOutcome> probe_dynamic_terrain_surface(
    TerrainSurfaceBest prior, std::uint32_t object, std::uint32_t x, std::uint32_t y,
    std::uint16_t flags, std::uint8_t field_435f, std::uint8_t field_435a,
    std::span<const TerrainDataRange> ranges) noexcept;
struct TerrainSurfaceObjectInput {
    std::uint32_t object, x, y;
    std::span<const std::uint8_t, 4096> grid;
};
struct TerrainSurfacePosition { std::uint32_t x, y; };
struct TerrainSurfaceWorldObject {
    std::uint32_t object;
    MotionReference reference;
    std::span<const std::uint8_t, 4096> grid;
};
// P1 0x09869C..0x0986B5: convert between the current coordinates of two
// reference frames, wrapping 32-bit fixed-point values.
TerrainSurfacePosition rebase_terrain_surface_position(TerrainSurfacePosition position,
    std::optional<MotionReference> source, MotionReference destination) noexcept;
// P1 0x098664..0x09876F: bounded one-built-in-object path. The caller supplies
// object-local coordinates and must establish no other selected objects.
std::optional<TerrainSurfaceProbeOutcome> probe_single_terrain_surface(std::uint32_t object,
    std::uint32_t x, std::uint32_t y, std::uint16_t flags, std::uint8_t field_435f, std::uint8_t field_435a,
    std::span<const std::uint8_t, 4096> grid, std::optional<std::span<const std::uint8_t>> group_table = std::nullopt) noexcept;

struct GroundedSingleSurfacePreparation {
    TerrainSurfaceProbeOutcome surface;
    GroundedCollisionPreparation preparation;
};
// Bounded P1 0x099F06..0x099FAB composition with surface scan 0x098664..
// 0x09876F and P2 projection. The caller must establish a single selected
// built-in object and supply its local coordinates and stable terrain grid.
std::optional<GroundedSingleSurfacePreparation> prepare_grounded_single_surface(
    std::uint32_t object, std::uint32_t x, std::uint32_t y, std::uint16_t terrain_flags,
    std::uint8_t field_435f, std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::span<const std::uint8_t, 4096> grid, std::optional<std::span<const std::uint8_t>> group_table,
    std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table) noexcept;
// P1 0x098664..0x09876F: zero, one or both built-in objects in original list
// order. Each input is already in that object's local frame. Dynamic object
// selection, reference-frame conversion and iterator side effects are external.
std::optional<TerrainSurfaceProbeOutcome> probe_builtin_terrain_surfaces(
    std::span<const TerrainSurfaceObjectInput> objects, std::uint16_t flags,
    std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table = std::nullopt) noexcept;
// P1 0x098664..0x09876F: built-in scan with caller-supplied reference frames;
// object discovery and absence of selected dynamic objects remain external.
std::optional<TerrainSurfaceProbeOutcome> probe_builtin_terrain_surfaces_world(
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> objects, std::uint16_t flags,
    std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table = std::nullopt) noexcept;
struct DiscoveredSurfaceProbeOutcome {
    TerrainSurfaceProbeOutcome probe;
    std::array<std::uint32_t, 2> objects;
    std::uint8_t object_count;
    std::uint32_t fallback_cursor;
    TerrainSurfacePosition last_position;
    std::optional<MotionReference> last_reference;
};
// P1 0x098664..0x09876F with P1 0x0981FE..0x09823B: discover built-in
// objects from the ROM list and caller-provided memory ranges, then scan them
// in their current reference frames. The caller must establish empty dynamic
// selection; false explicitly rejects an unestablished precondition.
std::optional<DiscoveredSurfaceProbeOutcome> probe_discovered_builtin_surfaces(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> available, bool dynamic_selection_empty,
    std::uint16_t flags, std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table = std::nullopt) noexcept;
struct CheckedSurfaceProbeOutcome {
    DiscoveredSurfaceProbeOutcome discovered;
    std::uint16_t next_dynamic_index;
    TerrainSweepBounds sweep;
};
// P1 0x098664..0x09876F with 0x0981FE..0x09823B and 0x098A7E..0x098BC5:
// scan built-ins then verify dynamic fallback from explicit addressed ranges.
// A selected dynamic object remains unsupported and returns nullopt.
std::optional<CheckedSurfaceProbeOutcome> probe_checked_terrain_surfaces(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> available, std::uint32_t first_dynamic_record,
    std::uint8_t actor_slot, std::uint32_t actor_reference, std::uint16_t flags,
    std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table = std::nullopt) noexcept;

struct SelectedDynamicSurfaceOutcome {
    DiscoveredSurfaceProbeOutcome discovered;
    std::uint32_t dynamic_object;
    std::uint16_t next_dynamic_index;
};
// Bounded P1 surface scan and iterator composition: exactly one selected
// dynamic object, followed by an exhausted selector. Ranges are stable.
std::optional<SelectedDynamicSurfaceOutcome> probe_selected_dynamic_surfaces(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> available, std::uint32_t first_dynamic_record,
    std::uint8_t actor_slot, std::uint32_t actor_reference, std::uint16_t flags,
    std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table = std::nullopt) noexcept;

struct MultiDynamicSurfaceOutcome {
    DiscoveredSurfaceProbeOutcome discovered;
    std::array<std::uint32_t, 8> dynamic_objects;
    std::uint8_t dynamic_count;
    std::uint16_t next_dynamic_index;
};
// P1 0x098664..0x09876F and its iterator: scan the finite dynamic list in
// order after built-ins, with stable caller-supplied ranges and references.
std::optional<MultiDynamicSurfaceOutcome> probe_multi_dynamic_surfaces(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> available, std::uint32_t first_dynamic_record,
    std::uint8_t actor_slot, std::uint32_t actor_reference, std::uint16_t flags,
    std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table = std::nullopt) noexcept;

struct TerrainCollisionLoopInput {
    std::uint32_t object_ptr{kPrimaryTerrainGridObjectAddress};
    std::uint32_t x{}, y{}, dx{}, dy{};
    std::uint16_t flags{};
    std::uint32_t bound_flags{};
    std::uint8_t field_435f{}, field_435a{};
    std::uint8_t initial_negative_direction{}; // 0x4364 is unchanged if no axis step runs
    std::uint8_t field_435c{};                 // 0x10C35C (cleared by 0x09745E in every terrain entry)
    bool reject_mask_marker{}; // nonzero mask: reject the unimplemented 0x38 marker path
    bool enable_open_marker_transition{};
    std::uint32_t marker_mask{};
};

struct TerrainMarkerTransition {
    std::uint32_t cell;
    std::uint16_t flags;
    std::uint8_t marker;
};
// P1 0x097D10..0x097D51: update the decoded cell, marker and collision flags
// after a horizontal grid lookup. D4 and condition codes are not represented.
TerrainMarkerTransition transition_terrain_marker(std::uint32_t cell, std::uint8_t marker,
    std::uint32_t mask, std::uint16_t flags) noexcept;
// P1 0x098016..0x098031: vertical lookup updates marker independently of mask.
TerrainMarkerTransition transition_terrain_vertical_marker(std::uint32_t cell, std::uint16_t flags) noexcept;

struct TerrainCollisionLoopOutcome {
    std::uint32_t x{}, y{}, dx{}, dy{}, accumulator{};
    std::uint16_t group{}, shape{}, flags{};
    std::uint32_t bound_flags{};
    std::uint8_t marker_4368{}, negative_direction{};
    std::uint32_t steps{};
};

// P1 0x098156..0x0981F1: decode the initial cell at (x, y) and run the
// alternating X/Y per-axis step solvers until remaining deltas are zero.
std::optional<TerrainCollisionLoopOutcome> solve_terrain_collision(
    TerrainCollisionLoopInput input,
    std::span<const std::uint8_t, 4096> grid,
    std::optional<std::span<const std::uint8_t>> group_table = std::nullopt) noexcept;

// P1 0x098156..0x0981F1 for an already selected dynamic object. Descriptor
// bytes must remain stable in the supplied addressed ranges for the loop.
std::optional<TerrainCollisionLoopOutcome> solve_dynamic_terrain_collision(
    TerrainCollisionLoopInput input, std::span<const TerrainDataRange> ranges) noexcept;

struct TerrainGroundSnapProbe {
    std::uint32_t best_distance{};
    std::uint32_t best_cell{};
    std::uint16_t best_shape{}, group{}, flags{};
    std::uint8_t negative_direction{};
};

// P1 0x098544..0x098663: probe the current cell and the cell 8 pixels below
// along a -8.0 pixel vertical vector to find a snap-eligible ground surface.
// `field_435c` is 0x10C35C: when set, the shape 0x3C gives no distance here either (0x0979A8).
std::optional<TerrainGroundSnapProbe> probe_terrain_ground_snap(
    std::uint32_t object_ptr, std::uint32_t x, std::uint32_t y,
    std::uint16_t flags, std::uint8_t field_435f, std::uint8_t field_435a,
    std::span<const std::uint8_t, 4096> grid,
    std::optional<std::span<const std::uint8_t>> group_table = std::nullopt,
    std::uint8_t field_435c = 0U) noexcept;

// P1 0x098544..0x098663: one selected dynamic object's bounded ground probe,
// using caller-supplied local coordinates, current best and memory ranges.
std::optional<TerrainSurfaceProbeOutcome> probe_dynamic_ground_surface(
    TerrainSurfaceBest prior, std::uint32_t object, std::uint32_t x, std::uint32_t y,
    std::uint16_t flags, std::uint8_t field_435f, std::uint8_t field_435a,
    std::span<const TerrainDataRange> ranges, std::uint8_t field_435c = 0U) noexcept;

// P1 0x098544..0x098663: ordered built-in ground probes in current reference
// frames. The caller must establish empty dynamic selection and stable grids.
std::optional<TerrainSurfaceProbeOutcome> probe_builtin_ground_surfaces_world(
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> objects, bool dynamic_selection_empty,
    std::uint16_t flags, std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table = std::nullopt,
    std::uint8_t field_435c = 0U) noexcept;

// P1 0x098544..0x098663 with the bounded ROM-list and dynamic iterators.
// Ranges and frame/grid snapshots must remain stable for the complete scan.
std::optional<MultiDynamicSurfaceOutcome> probe_discovered_ground_surfaces(
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    TerrainSurfacePosition position, std::optional<MotionReference> source,
    std::span<const TerrainSurfaceWorldObject> available, std::uint32_t first_dynamic_record,
    std::uint8_t actor_slot, std::uint32_t actor_reference, std::uint16_t flags,
    std::uint8_t field_435f, std::uint8_t field_435a,
    std::optional<std::span<const std::uint8_t>> group_table = std::nullopt,
    std::uint8_t field_435c = 0U) noexcept;

struct TerrainGroundSnapCommit {
    std::uint32_t x{}, y{}, actual_dx{}, actual_dy{}, surface_cell{};
    std::uint16_t flags{};
    std::uint8_t status{};
    bool snapped{};
};

// P1 0x09845C..0x098543: finalize post-collision coordinates, apply ground
// snap when eligible, and commit the low collision status byte.
TerrainGroundSnapCommit commit_terrain_ground_snap(
    std::uint32_t initial_x, std::uint32_t initial_y,
    std::uint32_t actual_dx, std::uint32_t actual_dy,
    std::uint32_t dy, std::uint8_t field_435b,
    const TerrainGroundSnapProbe& probe) noexcept;

inline constexpr std::uint32_t kDefaultTerrainParentAddress = 0x0010E76AU;
inline constexpr std::size_t kMaxTerrainCollisionPasses = 16;

// One active entry of the 0x0981F2 terrain object list. The caller must omit
// objects whose 0x2C pointer, or that pointer's +4 field, is null (0x098220..
// 0x098232). reference holds the object's +0x14..+0x20 frame fields.
struct TerrainCollisionObject {
    std::uint32_t object_ptr;
    MotionReference reference;
    std::span<const std::uint8_t, 4096> grid;
    std::optional<std::span<const std::uint8_t>> group_table;
};

struct TerrainCollisionDriverInput {
    std::uint32_t x{}, y{}, dx{}, dy{};      // D0..D3 in the parent frame at 0x0982E2
    std::uint32_t parent_ptr{};              // A0 (0 means world)
    MotionReference parent_reference{};      // A0 +0x14..+0x20 when parent_ptr != 0
    MotionReference default_parent_reference{}; // 0x10E76A +0x14..+0x20
    MotionBounds bounds{};                   // 0x435F/0x435D/0x435E/0x436E..0x4374
    std::uint8_t field_435f{}, field_435a{}, field_435b{};
    bool reject_mask_marker{};
    bool enable_open_marker_transition{};
    std::uint32_t marker_mask{};
    std::uint8_t field_435c{};               // 0x10C35C: set only by the platform-drop entry 0x099D50
};

struct TerrainCollisionPassRecord {
    std::uint32_t object_ptr{}, x{}, y{}, dx{}, dy{};
    std::uint16_t flags{};
    std::uint32_t bound_flags{};
    std::uint32_t out_x{}, out_y{};
    std::uint16_t out_flags{};
};

struct TerrainCollisionDriverOutcome {
    std::uint32_t x{}, y{}, dx{}, dy{};      // returned D0..D3 in the new parent frame
    std::uint32_t parent_ptr{};              // returned A0
    std::uint32_t surface{};                 // returned D7 (0x43B0)
    std::uint16_t flags{};                   // returned D6 (0x4366)
    std::uint32_t bound_flags{};             // 0x4376..0x4379
    std::uint8_t status{};
    bool snapped{};
    std::array<TerrainCollisionPassRecord, kMaxTerrainCollisionPasses> passes{};
    std::size_t pass_count{};
};

// P1 0x0982E2..0x098543, with separately reconstructed iterator and probe
// routines. Bounded contract: zero or one active built-in grid object and no
// dynamic object; the caller must establish those conditions. Unsupported
// solver paths or more than 16 passes return nullopt. Caller supplies all
// reference frames, bounds and the grid snapshot for this invocation.
std::optional<TerrainCollisionDriverOutcome> drive_terrain_collision(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject> objects) noexcept;

struct GroundedSingleObjectCollision {
    GroundedSingleSurfacePreparation grounded;
    TerrainCollisionDriverOutcome collision;
};
// One selected built-in object throughout both scans. Supports a bounded
// open-cell marker transition; other marker-dependent paths are rejected.
std::optional<GroundedSingleObjectCollision> drive_grounded_single_object(
    TerrainCollisionDriverInput input, const TerrainCollisionObject& object,
    std::uint32_t scan_x, std::uint32_t scan_y, std::uint16_t scan_flags,
    std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table) noexcept;

struct GroundedSingleObjectStatus {
    GroundedSingleObjectCollision movement;
    PlayerCollisionStatus status;
};
// Compose the bounded grounded path with P1 0x099E04..0x099E73. The caller
// supplies the previous field 0x58; follow-up and motion refresh are external.
std::optional<GroundedSingleObjectStatus> drive_grounded_single_object_and_status(
    TerrainCollisionDriverInput input, const TerrainCollisionObject& object,
    std::uint32_t scan_x, std::uint32_t scan_y, std::uint16_t scan_flags,
    std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14, std::uint8_t field_58,
    std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table) noexcept;

// P1 0x0982E2..0x098543: two ordered built-in grid objects. The caller must
// establish both are active and no dynamic object is selected on any pass.
std::optional<TerrainCollisionDriverOutcome> drive_two_builtin_terrain_collision(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject, 2> objects) noexcept;

// P1 0x0982E2..0x098543 with ROM-list and dynamic selector composition.
// Caller supplies two built-in snapshots, stable ranges and actor identity.
// The rounds have no limit here; `passes` records the first 16. The loop ends
// at the object that began the unchanged run (0x098386), and the ground snap
// tests the sign of D3 in that object's frame.
std::optional<TerrainCollisionDriverOutcome> drive_discovered_terrain_collision(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject, 2> builtins,
    std::span<const std::uint8_t> table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference) noexcept;

// Bounded composition of the ROM list traversal and collision driver. All
// eight dynamic metadata pointers must be readable and null; zero or one
// discovered built-in object must have a matching caller-provided snapshot.
std::optional<TerrainCollisionDriverOutcome> drive_checked_terrain_collision(
    TerrainCollisionDriverInput input, std::span<const std::uint8_t> table,
    std::span<const TerrainDataRange> ranges, std::uint32_t first_dynamic_record,
    std::span<const TerrainCollisionObject> available) noexcept;

struct GroundedDiscoveredStatus {
    CheckedSurfaceProbeOutcome surface;
    GroundedCollisionPreparation preparation;
    TerrainCollisionDriverOutcome collision;
    PlayerCollisionStatus status;
};
// Bounded discovery/scan/grounded collision/status composition. The supplied
// single object snapshot and addressed ranges must remain stable throughout.
std::optional<GroundedDiscoveredStatus> drive_discovered_grounded_status(
    TerrainCollisionDriverInput input, const TerrainCollisionObject& available,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint16_t scan_flags, std::uint32_t speed, std::uint8_t flags_13,
    std::uint8_t flags_14, std::uint8_t field_58, std::span<const std::uint8_t> mask_table,
    std::span<const std::uint8_t> projection_table) noexcept;

struct GroundedMultiStatus {
    MultiDynamicSurfaceOutcome surface;
    GroundedCollisionPreparation preparation;
    TerrainCollisionDriverOutcome collision;
    PlayerCollisionStatus status;
};
// Stable snapshots of both built-ins and addressed dynamic records are required.
std::optional<GroundedMultiStatus> drive_multi_grounded_status(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject,2> builtins,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint16_t scan_flags, std::uint32_t speed, std::uint8_t flags_13,
    std::uint8_t flags_14, std::uint8_t field_58, std::span<const std::uint8_t> mask_table,
    std::span<const std::uint8_t> projection_table) noexcept;

// P1 0x09819A..0x0981ED accounting after the selected terrain solver returns.
// The sign of accumulator selects the solver (nonnegative: X, negative: Y).
// Deltas and result are the solver's outputs; the solver itself is not modeled.
std::uint32_t terrain_collision_accumulator(std::uint32_t accumulator, std::uint32_t delta_x,
                                            std::uint32_t delta_y, std::uint8_t solver_result) noexcept;

// P1 0x099E10..0x099E73: commit the collision solver's status bits to the
// player object. The solver itself remains separate.
PlayerCollisionStatus apply_player_collision_status(PlayerCollisionStatus current, std::uint8_t status) noexcept;

// P1 0x09823C..0x0982DF: limit deltas against the original rectangle and set
// its four boundary bytes. Inputs and arithmetic use raw 16.16 words.
BoundedMotion bound_motion(std::uint32_t x, std::uint32_t y, BoundedMotion motion,
                           MotionBounds bounds) noexcept;

// P1 0x002F5A..0x002F99: convert a position and delta between two parent
// coordinate frames. same_reference represents original pointer identity;
// arithmetic wraps at 32 bits.
RebasedMotion rebase_motion(RebasedMotion motion, std::optional<MotionReference> source,
    std::optional<MotionReference> destination, bool same_reference) noexcept;

// P1 0x002EDA..0x002F45. All position arithmetic wraps at 32 bits.
void refresh_motion(MotionNode& node, std::optional<ParentMotion> parent, std::uint8_t frame_stamp) noexcept;
// The 68000's cycles in 0x002EDA, through the RTS, for the node as it was before.
std::uint32_t motion_refresh_cycles(const MotionNode& node, bool has_parent, std::uint8_t frame_stamp) noexcept;

// Apply P1 0x002EDA..0x002F45 to an even 0x26-byte work-RAM motion node.
// The node must not overlap the global frame-stamp byte; invalid spans do not mutate RAM.
std::optional<MotionNode> refresh_motion_in_work_ram(CartridgeRam& ram, std::uint32_t node_address) noexcept;

struct PlayerCollisionHandoff {
    std::uint16_t surface_word;
    bool needs_followup;
};

// P1 0x099E74..0x099E93: store the surface, refresh the node and report
// whether the caller must invoke the still-separate 0x003094 routine.
PlayerCollisionHandoff finish_player_collision(MotionNode& node, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint32_t surface, std::uint8_t flags_13) noexcept;

struct GroundedSingleObjectHandoff {
    GroundedSingleObjectStatus grounded;
    MotionNode node;
    PlayerCollisionHandoff handoff;
};
// P1 0x099E04..0x099E93, composed with the bounded grounded collision path.
// The parent address and data must describe the parent returned by collision.
std::optional<GroundedSingleObjectHandoff> drive_grounded_single_object_and_handoff(
    TerrainCollisionDriverInput input, const TerrainCollisionObject& object,
    std::uint32_t scan_x, std::uint32_t scan_y, std::uint16_t scan_flags,
    std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14, std::uint8_t field_58,
    std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp) noexcept;

// P1 0x003094..0x0030B1: optional word write to actor offset 0x1e.
std::optional<std::uint16_t> player_collision_followup(std::uint16_t field_64, std::uint16_t field_40) noexcept;

struct GroundedSingleObjectPostCollision {
    GroundedSingleObjectHandoff grounded;
    std::uint16_t field_1e, field_40;
    bool followup_wrote;
};
// Bounded P1 0x099E04..0x099E99 and 0x099FB0..0x099FDB composition.
// Actor fields not named here and the surrounding frame driver are external.
std::optional<GroundedSingleObjectPostCollision> drive_grounded_single_object_post_collision(
    TerrainCollisionDriverInput input, const TerrainCollisionObject& object,
    std::uint32_t scan_x, std::uint32_t scan_y, std::uint16_t scan_flags,
    std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14, std::uint8_t field_58,
    std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint16_t field_64, std::uint16_t field_40, std::uint16_t field_1e) noexcept;

struct GroundedDiscoveredPostCollision {
    GroundedDiscoveredStatus grounded;
    MotionNode node;
    PlayerCollisionHandoff handoff;
    std::uint16_t field_1e, field_40;
    bool followup_wrote;
};
// Extends checked discovery through the bounded P1 collision handoff and
// post-collision fields. Parent data must match the discovered driver result.
std::optional<GroundedDiscoveredPostCollision> drive_discovered_grounded_post_collision(
    TerrainCollisionDriverInput input, const TerrainCollisionObject& available,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint16_t scan_flags, std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::uint8_t field_58, std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint16_t field_64, std::uint16_t field_40, std::uint16_t field_1e) noexcept;

struct GroundedMultiPostCollision {
    GroundedMultiStatus grounded;
    MotionNode node;
    PlayerCollisionHandoff handoff;
    std::uint16_t field_1e, field_40;
    bool followup_wrote;
};
// Bounded multi-object discovery through post-collision fields. Caller
// supplies stable snapshots and parent data for the collision result.
std::optional<GroundedMultiPostCollision> drive_multi_grounded_post_collision(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject,2> builtins,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint16_t scan_flags, std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::uint8_t field_58, std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint16_t field_64, std::uint16_t field_40, std::uint16_t field_1e) noexcept;

struct GroundedBoundedEntryPost {
    GroundedMultiPostCollision grounded;
    TerrainBoundsSetup bounds;
    std::uint32_t callback_field_30, restored_field_30;
};
// P1 0x099EEC..0x099F05 plus the bounded grounded path. Inputs must already
// include the effects of the separately invoked 0x07844E callback.
std::optional<GroundedBoundedEntryPost> drive_grounded_bounded_entry_post(
    TerrainCollisionDriverInput input, std::span<const TerrainCollisionObject,2> builtins,
    std::span<const std::uint8_t> builtin_table, std::span<const TerrainDataRange> ranges,
    std::uint32_t first_dynamic_record, std::uint8_t actor_slot, std::uint32_t actor_reference,
    std::uint32_t actor, std::optional<std::uint8_t> classification,
    const std::array<TerrainBoundsSource,3>& bounds_sources, std::uint32_t saved_field_30,
    std::uint16_t scan_flags, std::uint32_t speed, std::uint8_t flags_13, std::uint8_t flags_14,
    std::uint8_t field_58, std::span<const std::uint8_t> mask_table, std::span<const std::uint8_t> projection_table,
    MotionNode node, std::uint32_t parent_address, std::optional<ParentMotion> parent,
    std::uint8_t frame_stamp, std::uint16_t field_64, std::uint16_t field_40, std::uint16_t field_1e) noexcept;

struct GroundedInteractionEntryPost {
    InteractionRegistryResult interaction;
    GroundedBoundedEntryPost entry;
};
// Composes the bounded interaction scan with P1 0x099EEC..0x099F05 and
// the grounded path. Caller applies returned interaction object flags.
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
    InteractionRegistryRegisters registers) noexcept;

struct GroundedMemoryInteractionEntryPost {
    InteractionRegistrySnapshot snapshot;
    GroundedInteractionEntryPost result;
};
// Plans the bounded grounded entry from supplied memory snapshots; no writes.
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
    std::span<const TerrainDataRange> interaction_ranges, InteractionRegistryRegisters registers) noexcept;

// Atomically commit planned interaction object flags and final grounded actor
// fields (+0x13, +0x14, +0x1E when written, +0x28..+0x4D, +0x58 when status
// bit 7 is set, +0x6A) into big-endian work RAM. Validates pre-commit RAM
// against the snapshot and re-checks the interaction scan before writing any
// byte. Shared terrain scratch RAM (0x10C356..0x10C3B4) is outside scope.
bool apply_grounded_interaction_entry_to_memory(
    const GroundedMemoryInteractionEntryPost& planned,
    std::uint32_t ram_address, std::span<std::uint8_t> ram) noexcept;

struct AirborneInteractionEntryPost {
    TerrainBoundsSetup bounds;
    InteractionRegistryResult interaction;
    PlayerCollisionEntry entry;
    TerrainCollisionDriverOutcome collision;
    PlayerCollisionStatus status;
    MotionNode node;
    PlayerCollisionHandoff handoff;
    std::uint16_t field_1e{};
    bool followup_wrote{};
};
// P1 0x099D74..0x099E99: compose terrain bounds setup, bounded interaction
// registry scan, collision start adjustment & preparation, multi-object
// discovered terrain collision, status commit, motion refresh, surface handoff
// and conditional follow-up. Caller applies returned interaction object flags.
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
    InteractionRegistryRegisters registers) noexcept;

struct AirborneCollisionWrapperResult {
    std::uint8_t flags_13_before_collision{};
    std::uint32_t saved_field_34{};
    AirborneInteractionEntryPost post;
    std::uint32_t final_field_34{};
};

// P1 0x092BD6..0x092C11: optional mid-air facing toggle (D0 & 0x0050 and bit 3 of
// flags_98), save field 0x34, invoke P1 0x099D74 (airborne interaction + terrain
// collision + handoff), and apply P1 0x092BFA..0x092C0F post-collision field-0x34 rule.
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
    std::uint16_t filtered_input_word, std::uint8_t flags_98) noexcept;

struct PlayerJumpFrameResult {
    std::uint32_t eased_dx{};
    std::uint32_t eased_dy{};
    AirborneCollisionWrapperResult collision_wrapper;
    std::uint8_t field_76{};
    std::uint32_t next_handler{};
};

// Composes P1 0x093FEE..0x093FFD (vertical tick), 0x094002..0x094043 (horizontal tick,
// BSR 0x092BD6 airborne collision wrapper, phase flag), and 0x09404A..0x094059
// (landing transition). Input acquisition (0x092B1C), animation tick (0x002A4E), and
// common frame epilogue (0x094A30) remain external caller responsibilities.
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
    std::uint32_t filtered_input, std::uint8_t flags_98, std::uint32_t current_handler) noexcept;

struct TerrainCollisionEntryResult {
    TerrainCollisionDriverOutcome collision;    // what 0x0982E2 returned in D0..D3, A0, D6 and D7
    PlayerCollisionStatus status;               // +0x13, +0x14 and +0x58 afterwards
    MotionNode node;                            // +0x28..+0x4D afterwards
};

struct TerrainChildPlacement {
    std::uint32_t x{}, y{};                  // D0/D1 in the returned frame, stored at the child's +0x28/+0x2C
    std::uint32_t parent_ptr{};              // returned A0, stored at the child's +0x38
    std::uint8_t status_d6{};                // D6.b & 0x15
};

// P1 0x09A2C4..0x09A30F on work RAM: bounds off (0x09745E clears 0x10C35F/0x10C35C), 0x10C35B = 0,
// 0x10C356 = 0, 0x10C35A = 0xFF when D0.b is 0, then sweep (dx, dy) pixels from the actor's +0x28/+0x2C in its
// +0x38 frame through the terrain driver 0x0982E2 and place the child there (+0x28/+0x2C/+0x38).
//
// This and the functions below run recomp::detail::Terrain (src/recomp/terrain.h). They return nullopt only where the original
// would fail as well: an address outside the machine's memory, its TRAP, or a search without an end. RAM may have changed by then.
std::optional<TerrainChildPlacement> place_child_by_terrain_sweep_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6, std::uint32_t child,
    std::uint8_t d0_byte, std::int16_t dx_pixels, std::int16_t dy_pixels) noexcept;

// P1 0x09A11C..0x09A18D on work RAM: the ledge probe. Bounds off (0x09745E clears 0x10C35F/0x10C35C),
// 0x10C35B = 0xFF, 0x10C356 = 0, 0x10C35A = 0xFF while +0x13 bit 5 is clear; then the terrain driver 0x0982E2 sweeps
// dx pixels from +0x28/+0x2C in the +0x38 frame and, unless that hits (D6 bit 0), sweeps from where it stopped
// straight down by |dx| + 8 pixels. True (carry) when either sweep hits. The driver's 0x10C366 / 0x10C376 /
// 0x10C3B0 results are left in the scratch block as the original leaves them. `last`, when given, receives the driver
// result of the sweep that ran last (the D0..D3 the original returns with).
std::optional<bool> probe_terrain_ledge_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1,
    std::span<const std::uint8_t> p2, std::uint32_t a6, std::int16_t dx_pixels,
    TerrainCollisionDriverOutcome* last = nullptr) noexcept;

struct TerrainFloorProbe {
    std::uint16_t flags_d6{};     // the driver's D6 (bit 0: a surface was hit)
    bool hit{};                   // carry
    std::int16_t delta_pixels{};  // D0 on a hit: the surface's world Y minus the start's, in pixels
    std::uint32_t d1{};           // exit D1: that difference swapped on a hit, else the driver's Y
    std::uint32_t d2{}, d3{};     // the way that was covered, as the driver leaves it
};
// P1 0x09A21E..0x09A28B on work RAM: the vertical floor probe. Bounds off (0x09745E), 0x10C35B = 0, 0x10C356 = 0,
// 0x10C35A = 0xFF while +0x13 bit 5 is clear; the terrain driver 0x0982E2 sweeps D0 pixels (D3 = D0 << 16) down from
// +0x28/+0x2C in the +0x38 frame. The driver's 0x10C366 / 0x10C376 / 0x10C3B0 results stay in the scratch block.
std::optional<TerrainFloorProbe> probe_terrain_floor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1,
    std::span<const std::uint8_t> p2, std::uint32_t a6, std::uint16_t dy_pixels) noexcept;

// P1 0x09A18E..0x09A1D1 on work RAM: terrain segment raycast from actor+(start_x, start_y) to +(end_x, end_y),
// writing scratch 0x10C356..0x10C35F/0x10C366/0x10C376/0x10C3B0 and returning D6 flags.
std::optional<std::uint16_t> probe_terrain_segment_from_offset_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
    std::uint32_t a6, std::int16_t start_x, std::int16_t start_y,
    std::int16_t end_x, std::int16_t end_y) noexcept;

inline constexpr std::uint32_t kTerrainCollisionEntryAddress = 0x00099D6AU;

// P1 0x099D6A..0x099D73 (0x09745E clears 0x10C35F/0x10C35C, then branches past the interaction scan)
// and 0x099DC2..0x099E99: configure 0x10C356/0x10C35A/0x10C35B, load the actor's motion node
// (+0x28..+0x38), drop blocked horizontal velocity (+0x13 bits 3/4), run the 0x0982E2 terrain
// collision driver over the built-in grids and dynamic records read from work RAM, commit status
// to +0x13/+0x14/+0x58, store the surface word at +0x6A, refresh the node (0x002ED6) and apply the
// 0x003094 follow-up when +0x13 bit 6 is set. Every input is read from work RAM, P1 (object list,
// group table) or P2. Writes: the actor fields above and the whole terrain scratch block, as the original leaves it.
std::optional<TerrainCollisionEntryResult> run_terrain_collision_entry_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6) noexcept;

// P1 0x099D50..0x099D61: the entry above with 0x10C35C = 0xFF after 0x09745E, so the wall shapes 0x3C/0x40/0x44
// report no intersection (0x0977C2, 0x0977DE, 0x0977FA, 0x0979A8). Used to slide through thin platforms.
std::optional<TerrainCollisionEntryResult> run_platform_drop_collision_entry_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6) noexcept;

// P1 0x099D0E..0x099D4F: the same collision with zero motion (D2 = D3 = 0) and +0x13 bits 3/4 left alone; the
// scratch configuration matches 0x099D6A (0x10C35B = 0, 0x10C356 = 0, 0x10C35A = +0x13 bit 5 clear ? 0xFF : 0),
// and +0x30/+0x34 are restored after the status commit. Used by walking actors to settle on the ground.
// P1 0x099D74..0x099E99 (player airborne) and 0x099EEC..0x099FDB (player grounded) on work RAM: the matching entries
// above with bounds on (0x09746C: 0x10C35C = 0, 0x10C35F = 0xFF, eight bound bytes from the slot pointer
// 0x10C314 / 0x10C318 to 0x10C36E) and the interaction scan 0x07844E (object flags +0x13; grounded with +0x30
// temporarily +0x60). Airborne, the scan's D7 drives the 0x099D80 adjustment. The player objects 0x101494 / 0x10153C
// use the slot pointers; other actors classify through 0x0D43DE (low word against the vehicle ids 0x10E882 / 0x10E8A6,
// else the P1 bounds 0x08ED2C).
std::optional<TerrainCollisionEntryResult> run_bounded_airborne_collision_entry_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6) noexcept;
std::optional<TerrainCollisionEntryResult> run_bounded_grounded_collision_entry_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6) noexcept;
std::optional<TerrainCollisionEntryResult> run_terrain_probe_entry_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6) noexcept;

// P1 0x099EE2..0x099FDB: grounded collision on work RAM. Bounds off (0x09745E), 0x10C356 = 0, 0x10C35B = 0xFF,
// 0x10C35A from +0x13 bit 5; the surface scan 0x098664 from +0x28/+0x2C (initial flags 0x10C366) feeds
// prepare_grounded_collision (mask table P1 0x099E9A, P2 0x1E0522 projection of +0x60); +0x13 bits 3/4 drop
// blocked motion; then the shared driver 0x099E04 (status, +0x6A, refresh 0x002ED6, follow-up 0x003094) and
// the 0x099FB0 phase adjustment of +0x40. Unsupported scan, solver or dynamic paths return nullopt untouched.
std::optional<TerrainCollisionEntryResult> run_grounded_collision_entry_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6) noexcept;

// P1 0x002F4A..0x002F59 followed by refresh_motion.
void advance_motion(MotionNode& node, std::optional<ParentMotion> parent, std::uint8_t frame_stamp) noexcept;

// P1 0x002F4A..0x002F59 followed by refresh_motion; commit only if both steps succeed.
std::optional<MotionNode> advance_motion_in_work_ram(CartridgeRam& ram, std::uint32_t node_address) noexcept;

// Diagnostics: motion.cpp source lines of the declines since the last reset, in order (at most 16 kept).
void reset_terrain_decline_trail() noexcept;
std::span<const int> terrain_decline_trail() noexcept;

} // namespace mslug2::recomp
