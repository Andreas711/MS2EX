#pragma once

#include "mslug2/recomp/cartridge.h"
#include "mslug2/recomp/frame_list.h"
#include "mslug2/recomp/motion.h"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <array>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace mslug2::recomp {

struct SpriteAttributeClearWrite {
    std::uint32_t address;
    std::uint32_t value;
    std::uint8_t width;
};

// P1 0x0027F4..0x002837: one of 380 iterations, in original write order.
// Returns no plan for an index outside 0..379; no hardware writes are performed.
std::optional<std::array<SpriteAttributeClearWrite,6>> plan_sprite_attribute_clear_step(std::uint16_t index) noexcept;

// P1 0x002838..0x002845: the caller executes these three calls in order.
std::array<std::uint32_t,3> sprite_attribute_reset_calls() noexcept;
// P1 0x002846..0x002855: apply only after those calls return.
void finish_sprite_attribute_reset_in_work_ram(CartridgeRam& ram) noexcept;

struct AnimationInhibitGuard { bool trap_15; std::uint32_t continuation; };
// P1 0x002A38..0x002A43: a reported trap must be handled before continuing.
AnimationInhibitGuard plan_animation_inhibit_guard(std::uint32_t a5) noexcept;
// P1 0x002A44..0x002A4D: commit only after the guard or a returning trap.
void set_animation_inhibit_in_work_ram(CartridgeRam& ram) noexcept;

struct ParentFlagCopyResult {
    std::uint32_t parent_address, d0, d1;
    std::uint8_t child_flags;
};
// P1 0x002FAA..0x002FC5: parent pointer and both actor bytes must be in work RAM.
std::optional<ParentFlagCopyResult> copy_parent_low_flags_in_work_ram(CartridgeRam& ram,
    std::uint32_t child_address, std::uint32_t d0, std::uint32_t d1) noexcept;

struct ActorMotionInitHandoff {
    std::uint32_t d0, d1, a0, a1, call, post_call_a0_subtract;
};
// P1 0x002FC6..0x002FE3: parent-coordinate words are added modulo 16 bits.
ActorMotionInitHandoff plan_actor_motion_init_with_parent(std::uint32_t d0, std::uint32_t d1,
    std::uint16_t parent_x, std::uint16_t parent_y, std::uint32_t a0) noexcept;
std::optional<ActorMotionInitHandoff> plan_actor_motion_init_with_parent_in_work_ram(const CartridgeRam& ram,
    std::uint32_t parent, std::uint32_t d0, std::uint32_t d1, std::uint32_t a0) noexcept;
// P1 0x002FE4..0x002FF9: direct handoff without coordinate additions.
ActorMotionInitHandoff plan_actor_motion_init_direct(std::uint32_t d0, std::uint32_t d1, std::uint32_t a0) noexcept;
// P1 0x003046..0x003059: A1 is derived from the caller's A5.
ActorMotionInitHandoff plan_actor_motion_init_global_reference(std::uint32_t d0, std::uint32_t d1,
    std::uint32_t a0, std::uint32_t a5) noexcept;

struct ParentMotionTailHandoff { std::uint32_t a1, target; };
// P1 0x003076..0x003083: caller supplies the parent pointer read from A6+0x0C.
ParentMotionTailHandoff plan_parent_motion_tail(std::uint32_t parent) noexcept;
// Read A6+0x0C from an even child in work RAM before planning the tail jump.
std::optional<ParentMotionTailHandoff> plan_parent_motion_tail_in_work_ram(const CartridgeRam& ram,
    std::uint32_t child) noexcept;

struct StageCoordinateResult { std::uint32_t d0, d1, a0; };
// P1 0x003084..0x003093: reference words come from 0x10E77E and 0x10E782.
StageCoordinateResult add_stage_coordinate_reference(std::uint32_t d0, std::uint32_t d1,
    std::uint16_t reference_x, std::uint16_t reference_y) noexcept;
StageCoordinateResult add_stage_coordinate_reference_in_work_ram(const CartridgeRam& ram,
    std::uint32_t d0, std::uint32_t d1) noexcept;

struct StageReferenceRebaseHandoff {
    RebasedMotion motion;
    std::uint32_t parent_address, tail_target;
};
// P1 0x00305A..0x003075: rebase, install A5+0x676A, tail-jump to refresh.
std::optional<StageReferenceRebaseHandoff> rebase_actor_to_stage_reference(RebasedMotion motion,
    std::uint32_t source_address, std::optional<MotionReference> source,
    std::uint32_t a5, std::optional<MotionReference> destination) noexcept;
// Apply the five MOVEM output longs after validating every required RAM reference.
std::optional<StageReferenceRebaseHandoff> rebase_actor_to_stage_reference_in_work_ram(CartridgeRam& ram,
    std::uint32_t actor, std::uint32_t a5) noexcept;
struct StageReferenceRebaseAndRefresh {
    StageReferenceRebaseHandoff rebase;
    MotionNode refreshed;
};
// P1 0x00305A..0x003075 plus the separately fingerprinted refresh tail.
// RAM updates are committed only when both bounded operations succeed.
std::optional<StageReferenceRebaseAndRefresh> rebase_and_refresh_actor_to_stage_in_work_ram(CartridgeRam& ram,
    std::uint32_t actor, std::uint32_t a5) noexcept;

struct StageMapDescriptor {
    std::uint32_t rom_address;
    std::uint32_t auxiliary_address;
    std::uint16_t columns;
    std::uint16_t rows;
    std::size_t p2_offset;
};

struct StagePaletteEntry {
    std::uint16_t slot;
    std::uint16_t palette;
    std::uint16_t extra;
};

struct StageCell {
    std::uint16_t tile_low;
    std::uint8_t palette_slot;
    std::uint8_t attributes;
    std::uint32_t tile_index;
};

struct StageClip {
    std::uint16_t x, y, width, height, ring_x, ring_y;
};

struct StageDrawCell {
    std::uint16_t source_column, source_row;
    std::uint16_t sprite_column, row_slot;
    StageCell cell;
};

struct StageTerrainByte {
    std::size_t p2_offset;
    std::uint16_t grid_offset;
    std::uint8_t value;
};

struct StageWindowOrigin {
    std::int16_t x, y;
};

struct StageLayerSetup {
    std::uint32_t descriptor_address{}, auxiliary_address{};
    std::int16_t x_offset{}, y_offset{};
    std::uint8_t row_bias{};
};

struct PlayerPoseRecord {
    std::uint32_t legs_p2_offset, torso_p2_offset;
    std::uint16_t timing_word;
};

struct PlayerPoseCursor {
    std::size_t offset{};
    std::uint16_t updates_remaining{};
};

struct PlayerAnimationTrack {
    std::uint32_t script_address{};
    std::uint16_t accumulator{}, speed{};
    std::uint8_t object_flag{}, shared_flag{};
};

struct PlayerMovementSetup {
    std::uint16_t animation_speed, field_7e;
    std::uint8_t field_8e;
};

struct PlayerMovementTick {
    std::uint8_t field_84;
    std::uint16_t field_7e;
};

struct PlayerJumpSetup {
    std::uint32_t field_34, continuation;
};

// P1 0x093FDC..0x093FE9; preceding animation and input selection are separate.
PlayerJumpSetup make_player_jump_setup() noexcept;

// P1 0x093FEE..0x093FFD and 0x094002..0x094035: per-tick jump-state
// easing of object fields 0x34 and 0x30. Input is the original filtered D0.
std::uint32_t player_jump_vertical_tick(std::uint32_t field_34) noexcept;
std::uint32_t player_jump_horizontal_tick(std::uint32_t field_30, std::uint32_t input) noexcept;
// P1 0x09403A..0x094043: signed comparison of the high word against -1.
std::uint8_t player_jump_phase_flag(std::uint32_t field_34) noexcept;
inline constexpr std::uint32_t kPlayerJumpTickHandler = 0x00093FEAU;
inline constexpr std::uint32_t kPlayerJumpLandingHandler = 0x0009387EU;
// P1 0x09404A..0x094059: if grounded bit 6 of flags_13 is set, transition the
// actor state handler to 0x0009387E; otherwise retain current_handler.
std::uint32_t player_jump_landing_transition(std::uint32_t current_handler,
                                             std::uint8_t flags_13) noexcept;
// P1 0x092BFA..0x092C0F: apply the post-collision field-0x34 rule. The
// collision routine itself and other object fields are not modeled here.
std::uint32_t player_jump_collision_field(std::uint32_t saved, std::uint32_t after_collision,
                                           std::uint8_t flags_14) noexcept;

struct PlayerJumpMotion {
    std::uint32_t field_30, field_34;
};
struct PlayerJumpMotionEnd {
    std::uint32_t field_34;
    std::uint8_t field_76;
};
// Bounded composition of the jump motion updates around the caller-supplied
// collision result. Input acquisition, collision and animation are separate.
PlayerJumpMotion begin_player_jump_motion(std::uint32_t field_30, std::uint32_t field_34, std::uint32_t input) noexcept;
PlayerJumpMotionEnd finish_player_jump_motion(std::uint32_t eased_field_34, std::uint32_t after_collision,
                                               std::uint8_t flags_14) noexcept;

struct PlayerInputFilter {
    std::uint32_t raw_input;
    std::uint8_t slot_0, slot_2, slot_4, slot_6;
    std::uint8_t orientation, flags_14, flags_98, latched_99, gate_9a;
};

struct PlayerInputResult {
    std::uint32_t value;
    std::uint8_t flags_14, flags_98, latched_99;
};

// P1 0x092B26..0x092BD3: filter a supplied input word pair and update the
// observed player flags. Host input acquisition and slot selection are separate.
PlayerInputResult filter_player_input(PlayerInputFilter input) noexcept;

// P1 0x0941E0..0x0941ED: saturating byte increment and signed word shift.
PlayerMovementTick tick_player_movement(PlayerMovementTick state) noexcept;

inline constexpr std::uint32_t kPlayerRunningFallHandler = 0x00094074U;
inline constexpr std::uint32_t kPlayerRunningTurnHandler = 0x0009409EU;
inline constexpr std::uint32_t kPlayerRunningStopDecelHandler = 0x0009390AU;
inline constexpr std::uint32_t kPlayerRunningStopIdleHandler = 0x000938AEU;
inline constexpr std::uint32_t kPlayerRunningJumpEntryHandler = 0x00093FB0U;
inline constexpr std::uint32_t kPlayerRunningCrouchHandler = 0x00093BBEU;
inline constexpr std::uint32_t kPlayerRunningSpecialHandler = 0x00093B08U;
inline constexpr std::uint32_t kPlayerRunningContinueAddress = 0x00094280U;

struct PlayerRunningBranchInput {
    PlayerMovementTick movement{};
    std::uint8_t flags_13{};
    std::uint8_t character_state{}; // actor +0x91
    std::uint8_t field_96{};        // actor +0x96
    std::uint8_t field_9b{};        // actor +0x9b
    PlayerInputFilter input{};      // input.orientation must match flags_13
};

struct PlayerRunningBranchResult {
    PlayerMovementTick movement{};
    std::uint8_t flags_13{};
    std::uint8_t flags_14{};
    std::uint8_t flags_98{};
    std::uint8_t latched_99{};
    std::optional<std::uint32_t> filtered_input; // nullopt when fall_off_ledge skips BSR 0x092B1C
    std::uint32_t target_address{};
    std::optional<std::uint32_t> field_60;       // set iff target_address == kPlayerRunningContinueAddress
};

// P1 0x0941E0..0x09427F: running-state tick, grounded check, filtered input
// dispatch, optional in-place facing flip, branch target selection, and
// running horizontal velocity calculation (field 0x60). Host P1/P2 buffer
// lookup (0x09F192) is supplied via input; returns nullopt if input.orientation != flags_13.
std::optional<PlayerRunningBranchResult> dispatch_player_running_branch(
    PlayerRunningBranchInput state) noexcept;

inline constexpr std::uint32_t kPlayerUpperResetHandler = 0x00094EF0U;
struct PlayerUpperStateReset {
    std::uint8_t field_96{}, field_8e{}, field_8f{};
    std::uint32_t field_7a{};
};
// P1 0x092A48..0x092A63: pure 4-field upper-body reset used by turn/landing entries.
PlayerUpperStateReset reset_player_upper_state() noexcept;

// P1 0x092A64..0x092A93: select a player animation pointer from a P1 table and
// initialize a track at speed 0x0100 via initialize_player_animation (P1 0x002A0E).
std::optional<PlayerAnimationTrack> select_and_init_player_animation(
    std::span<const std::uint8_t> p1, std::size_t table_offset,
    std::uint8_t group, std::uint16_t character) noexcept;

// P1 0x092A94..0x092AC7: select a secondary player animation pointer from a P1
// table and initialize a track at speed 0x0100 for actor + 0x86.
std::optional<PlayerAnimationTrack> select_and_init_player_secondary_animation(
    std::span<const std::uint8_t> p1, std::size_t table_offset,
    std::uint8_t group, std::uint16_t character) noexcept;

// P1 0x092AC8..0x092AE7: check whether a P1 animation table has a nonzero entry
// at (group, character) without group-0 fallback.
std::optional<bool> player_animation_table_has_entry(
    std::span<const std::uint8_t> p1, std::size_t table_offset,
    std::uint8_t group, std::uint16_t character) noexcept;

// P1 0x092AE8..0x092AFF: initialize primary track (actor + 0x20) at speed 0x0100 directly by character index.
std::optional<PlayerAnimationTrack> select_and_init_player_direct_animation(
    std::span<const std::uint8_t> p1, std::size_t table_offset,
    std::uint16_t character) noexcept;

// P1 0x092B00..0x092B1B: initialize secondary track (actor + 0x86) at speed 0x0100 directly by character index.
std::optional<PlayerAnimationTrack> select_and_init_player_direct_secondary_animation(
    std::span<const std::uint8_t> p1, std::size_t table_offset,
    std::uint16_t character) noexcept;

inline constexpr std::size_t kPlayerRunningJumpAnimTable = 0x091814U;
struct PlayerRunningJumpEntry {
    PlayerAnimationTrack track;
    std::uint8_t field_8e{};
    PlayerJumpSetup jump;
};
// P1 0x093FB0..0x093FC1 followed by make_player_jump_setup (0x093FDC..0x093FE9).
std::optional<PlayerRunningJumpEntry> enter_player_running_jump(
    std::span<const std::uint8_t> p1, std::uint8_t group, std::uint16_t character) noexcept;

inline constexpr std::uint32_t kPlayerDefaultField50 = 0x000F7714U;
inline constexpr std::size_t kPlayerRunningAnimTable = 0x091794U;
inline constexpr std::uint32_t kPlayerRunningTickHandler = 0x000941E0U;
struct PlayerRunningEntry {
    std::uint32_t field_50{};
    std::uint8_t field_75{};
    PlayerAnimationTrack track; // speed overwritten to movement.animation_speed (0x0280)
    PlayerMovementSetup movement;
    std::uint32_t continuation{};
};
// P1 0x0941B4..0x0941DF: running entry field setup, animation selection/init,
// make_player_movement_setup (0x0941C8..0x0941D9), and continuation 0x000941E0.
std::optional<PlayerRunningEntry> enter_player_running(
    std::span<const std::uint8_t> p1, std::uint8_t group, std::uint16_t character) noexcept;

inline constexpr std::size_t kPlayerTurnAnimTableDefault = 0x090ED4U;
inline constexpr std::size_t kPlayerTurnAnimTablePositive = 0x090F14U;
inline constexpr std::uint32_t kPlayerRunningEntryHandler = 0x000941B4U;
inline constexpr std::uint32_t kPlayerTurnField96Eq1Handler = 0x00094140U;
inline constexpr std::uint32_t kPlayerTurnTickHandler = 0x00094100U;
struct PlayerRunningTurnEntry {
    std::uint32_t field_50{};
    std::uint8_t flags_13{};
    std::uint32_t target_address{};
    std::optional<PlayerAnimationTrack> track;
    std::optional<PlayerUpperStateReset> upper_reset;
    std::optional<std::uint32_t> field_60;
};
// P1 0x09409E..0x0940FF: turn/skid entry from running state. Handles field_96 == 1
// (branch to 0x00094140 before flip), BCHG #0 on flags_13, field_96 == 2 (branch to
// 0x000941B4), signed field_90 > 0 animation table selection, animation init,
// reset_player_upper_state, directional field_60, and continuation 0x00094100.
std::optional<PlayerRunningTurnEntry> enter_player_running_turn(
    std::span<const std::uint8_t> p1, std::uint8_t flags_13, std::uint8_t field_96,
    std::uint8_t field_90, std::uint8_t group, std::uint16_t character) noexcept;

inline constexpr std::uint32_t kPlayerTurnContinueAddress = 0x00094126U;
struct PlayerTurnBranchResult {
    std::uint8_t flags_14{};
    std::uint8_t flags_98{};
    std::uint8_t latched_99{};
    std::optional<std::uint32_t> filtered_input;
    std::uint32_t target_address{};
};
// P1 0x094100..0x094125: turn-state grounded check, field_96 != 0 escape to
// running entry, filtered input check (jump/crouch), or fall-through to 0x00094126.
// Returns nullopt if input.orientation != flags_13.
std::optional<PlayerTurnBranchResult> dispatch_player_turn_branch(
    std::uint8_t flags_13, std::uint8_t field_96, PlayerInputFilter input) noexcept;

inline constexpr std::uint32_t kPlayerIdleSetupHandler = 0x0009393CU;
inline constexpr std::uint32_t kPlayerIdleTickHandler = 0x00093966U;
struct PlayerLandingHandoffResult {
    PlayerInputResult input;
    std::uint32_t target_address{};
};
// P1 0x0938FA..0x093909: filter input at landing recovery handler 0x000938FA;
// if low byte & 0x51 != 0, branch to idle setup 0x0009393C; else 0x00093966.
PlayerLandingHandoffResult dispatch_player_landing_idle_handoff(PlayerInputFilter input) noexcept;

inline constexpr std::uint32_t kPlayerStandingJumpEntryHandler = 0x00093FC2U;
inline constexpr std::uint32_t kPlayerIdleContinueAddress = 0x000939B2U;
struct PlayerIdleBranchResult {
    std::uint8_t flags_14{};
    std::uint8_t flags_98{};
    std::uint8_t latched_99{};
    std::optional<std::uint32_t> filtered_input;
    std::uint32_t target_address{};
};
// P1 0x093966..0x0939B1: standing/idle grounded check, input filter, left/right
// to running entry (0x000941B4), jump to standing jump (0x00093FC2), down to
// crouch (0x00093BBE), optional second filter for special (0x00093B08), or
// fall-through to grounded collision (0x000939B2). Returns nullopt if input.orientation != flags_13.
std::optional<PlayerIdleBranchResult> dispatch_player_idle_branch(
    std::uint8_t flags_13, std::uint8_t field_9b, PlayerInputFilter input) noexcept;

struct PlayerAnimationTimingInput {
    std::uint16_t accumulator{};
    std::uint16_t speed{};
    std::uint8_t delay{};       // script[1]
    std::uint8_t next_opcode{}; // script[2]
    std::uint8_t pass_count{};  // A5 + 0xDB06
    std::uint8_t skip_flag{};   // A5 + 0xDB07
    std::uint8_t saved_pass{};  // A5 + 0xDB08
};

struct PlayerAnimationTimingResult {
    std::uint16_t accumulator{};
    std::uint8_t pass_count{};
    std::uint8_t skip_flag{};
    std::uint8_t saved_pass{};
    bool advance_script{};  // true => caller advances script pointer by +2 and stores to track
    bool continue_loop{};   // true => branch back to opcode loop (0x002A80) without finalizing DB07/DB08
    bool carry{};           // true => hit 0x28 end marker (ORI #1, CCR)
};

// P1 0x002AF0..0x002B75: animation opcode 0x00 timing/delay step, composing
// add_player_animation_time (0x002B1A..0x002B31) and consume_player_animation_delay
// (0x002B32..0x002B47), skip-flag pass comparison, 0x28 end-marker carry, and
// multi-pass loop continuation.
PlayerAnimationTimingResult step_player_animation_timing(
    PlayerAnimationTimingInput state) noexcept;
// D0's low byte after that opcode: the passes since the skipped step, or the accumulator's high byte less the frame's length.
// A frame without a length leaves the accumulator's low byte on the first pass, and D0 as it was on the others (no value).
std::optional<std::uint8_t> player_animation_time_left(PlayerAnimationTimingInput state) noexcept;

struct PlayerAnimationAction {
    std::uint8_t opcode{};       // 0x34 (byte) or 0x38 (word)
    std::uint8_t field_offset{}; // actor + field_offset
    std::uint8_t width_bytes{};  // 1 or 2
    std::uint16_t value{};       // low byte for 0x34, big-endian u16 for 0x38
    bool writes_actor{};         // true iff pass_count == 0
    bool stores_track_ptr{};     // true iff pass_count == 0
    std::size_t next_p2_offset{};
};

// P1 0x002D70..0x002D91 (opcode 0x34 byte write) and 0x002D92..0x002DB3 (opcode
// 0x38 big-endian word write). Returns nullopt if opcode is unsupported or truncated.
std::optional<PlayerAnimationAction> decode_player_animation_action(
    std::span<const std::uint8_t> p2, std::size_t p2_offset,
    std::uint8_t pass_count) noexcept;

struct PlayerFramePosition {
    std::uint16_t x, y;
};

struct PlayerAnimationDrawContext {
    std::uint16_t word_12{};                     // (default_palette << 8) | flags_13
    std::uint8_t flags_14{};                     // bit 3: blink gate
    std::uint8_t flash_palette{};                // actor + 0x15
    std::array<std::uint8_t, 4> palette_slots{}; // actor + 0x17..0x1A
    std::uint8_t scale_x{};                      // actor + 0x1C
    std::uint8_t scale_y{};                      // actor + 0x1D
    std::uint16_t priority{};                    // actor + 0x1E
    std::uint16_t x{};                           // actor + 0x3C
    std::uint16_t y{};                           // actor + 0x40
    std::uint8_t carry_4d{};                     // actor + 0x4D
    std::uint8_t flash_timer{};                  // actor + 0x5A
    std::uint8_t frame_parity{};                 // RAM[0x10000F]
    std::uint8_t pass_count{};                   // A5 + 0xDB06
};

struct PlayerAnimationDrawCommand {
    bool emitted{};
    PlayerFramePosition position{};
    std::uint16_t palette_and_flags{}; // D1.w passed to 0x0007A87E
    std::uint8_t scale_x{};            // D2.b
    std::uint8_t scale_y{};            // D3.b
    std::uint16_t priority{};          // D5.w
    std::uint32_t metasprite_address{}; // A0 (4(A1))
    std::size_t next_p2_offset{};      // p2_offset + 8
};

// P1 0x002B7A..0x002C43: opcode 0x04 sprite-frame decode, blink/pass gating,
// position transform, palette slot selection, and hit-flash palette override.
std::optional<PlayerAnimationDrawCommand> decode_player_animation_draw_frame(
    std::span<const std::uint8_t> p2, std::size_t p2_offset,
    const PlayerAnimationDrawContext& ctx) noexcept;

// P1 0x002C44..0x002C4D: opcode 0x08 unconditional 32-bit script jump.
std::optional<std::uint32_t> decode_player_animation_jump(
    std::span<const std::uint8_t> p2, std::size_t p2_offset) noexcept;

struct PlayerAnimationBranchByte {
    std::int16_t field_offset{};
    bool expected_nonzero{};
    bool taken{};
    std::uint32_t next_address{};
};

// P1 0x002C4E..0x002C75: opcode 0x0C conditional branch testing actor byte vs
// nonzero expectation.
std::optional<PlayerAnimationBranchByte> decode_player_animation_branch_byte(
    std::span<const std::uint8_t> p2, std::size_t p2_offset,
    std::uint32_t current_address, std::uint8_t actor_byte) noexcept;

struct PlayerAnimationFieldWrite {
    std::uint8_t opcode{};       // 0x18, 0x1C, 0x20, 0x34, 0x38, 0x3C
    std::uint8_t field_offset{}; // actor + field_offset (0..255)
    std::uint8_t width_bytes{};  // 1, 2, or 4
    std::uint32_t value{};       // byte, big-endian u16, or big-endian u32
    bool writes_actor{};         // always true for 0x18/0x1C/0x20; pass_count == 0 for 0x34/0x38/0x3C
    bool stores_track_ptr{};     // same as writes_actor
    std::size_t next_p2_offset{};
};

// P1 0x002D06..0x002D41 (opcodes 0x18/0x1C/0x20) and 0x002D70..0x002DD7
// (opcodes 0x34/0x38/0x3C). Returns nullopt if opcode is unsupported or truncated.
std::optional<PlayerAnimationFieldWrite> decode_player_animation_field_write(
    std::span<const std::uint8_t> p2, std::size_t p2_offset,
    std::uint8_t pass_count) noexcept;

struct PlayerAnimationDecrementByte {
    std::uint8_t field_offset{};
    std::uint8_t new_value{};
    std::size_t next_p2_offset{};
};

// P1 0x002D42..0x002D53: opcode 0x24 decrement actor byte at field_offset.
std::optional<PlayerAnimationDecrementByte> decode_player_animation_decrement_byte(
    std::span<const std::uint8_t> p2, std::size_t p2_offset,
    std::uint8_t current_value) noexcept;

struct PlayerAnimationEndMarkerResult {
    std::uint8_t skip_flag{};  // cleared to 0
    std::uint8_t saved_pass{}; // set to pass_count
    bool carry{};              // true
};

// P1 0x002B76..0x002B79: opcode 0x28 end-marker handler.
PlayerAnimationEndMarkerResult step_player_animation_end_marker(
    std::uint8_t pass_count) noexcept;

struct PlayerAnimationSwitch {
    std::uint8_t field_offset{};
    std::int16_t displacement{};
    std::size_t next_p2_offset{};
    bool used_default{};
};

// P1 0x002CBC..0x002CE5: opcode 0x2C indexed relative switch table.
std::optional<PlayerAnimationSwitch> decode_player_animation_switch(
    std::span<const std::uint8_t> p2, std::size_t p2_offset,
    std::uint8_t index_value) noexcept;

struct PlayerAnimationSoundAction {
    std::uint16_t sound_id{};
    std::size_t next_p2_offset{};
};

// P1 0x002D54..0x002D6F: opcode 0x30 sound-request command.
std::optional<PlayerAnimationSoundAction> decode_player_animation_sound(
    std::span<const std::uint8_t> p2, std::size_t p2_offset) noexcept;

struct PlayerAnimationCallbackAction {
    std::uint8_t stride{};
    std::uint32_t callback_address{};
    std::size_t payload_p2_offset{};
    std::size_t next_p2_offset{};
};

// P1 0x002CE6..0x002D05: opcode 0x14 callback descriptor command.
std::optional<PlayerAnimationCallbackAction> decode_player_animation_callback(
    std::span<const std::uint8_t> p2, std::size_t p2_offset) noexcept;

struct PlayerAnimationVmState {
    PlayerAnimationTrack track{};
    std::uint8_t pass_count{};
    std::uint8_t skip_flag{};
    std::uint8_t saved_pass{};
    std::uint8_t flash_timer{};
    std::array<std::uint8_t, 256> actor_bytes{};
    std::uint8_t frame_parity{};
    // Read-only snapshot for callbacks that refresh the actor's motion node (+0x28, 0x002ED6): the parent node's
    // world X/Y (+0x14/+0x18) and carry (+0x25), and the frame clock 0x105B0A. Callbacks decline without it.
    bool motion_snapshot{};
    bool motion_has_parent{};
    std::uint32_t parent_world_x{}, parent_world_y{};
    std::uint8_t parent_carry{};
    std::uint8_t motion_clock{};
    // With yield_callbacks an unmodelled opcode 0x14 callback ends the step with `callback` set (the script already
    // past it) so the caller can run it on work RAM and resume (resume skips the per-frame prologue).
    bool yield_callbacks{};
    bool resume{};
    // Where `track` lies in the actor. A script may set its own speed word (track + 6), which the next delay reads.
    std::uint8_t track_offset{};
};

struct PlayerAnimationVmStepResult {
    PlayerAnimationVmState state{};
    bool carry{};
    std::uint32_t callback{};          // nonzero: yielded at this callback
    std::uint32_t callback_payload{};  // its A0 (script + 6)
    FrameList<PlayerAnimationDrawCommand> draws{};
    FrameList<PlayerAnimationFieldWrite> writes{};
    FrameList<std::uint16_t> sound_requests{};
    std::uint32_t opcodes_executed{};
    // The D0/D2 upper words at the end of the step, for the few callers whose next code swaps them. `d0_high` is set
    // once a draw (its X) or a `moveq` operand load replaced D0; until then D0's upper word is the caller's. A path
    // that leaves other values there (callbacks, sounds, switches, scaled draws) sets registers_lost.
    std::optional<std::uint16_t> d0_high{};
    bool registers_lost{};
    std::optional<std::uint8_t> time_left{};   // D0's low byte after the last opcode 0x00; none: whatever was in it before
    std::uint32_t cycles{};     // the 68000's, without the sprites' lists, the sounds and the callback
};

// P1 0x002A4E..0x002DD7: complete bounded player animation VM frame stepper
// (opcodes 0x00..0x3C; opcode 0x14 external callbacks return nullopt).
std::optional<PlayerAnimationVmStepResult> step_player_animation_vm(
    std::span<const std::uint8_t> p2, PlayerAnimationVmState state,
    std::uint32_t max_steps = 64U);

inline constexpr std::size_t kPlayerLandingRecoveryAnimTable = 0x090E94U;
inline constexpr std::uint32_t kPlayerLandingRecoveryHandler = 0x000938FAU;
struct PlayerLandingRecoveryEntry {
    std::uint8_t field_79{};
    std::uint32_t field_50{};
    std::uint8_t field_90{};
    std::uint8_t flags_98{};
    std::optional<std::uint32_t> field_60;
    std::optional<PlayerAnimationTrack> track;
    std::optional<PlayerUpperStateReset> upper_reset;
    std::uint32_t target_address{};
};
// P1 0x0938AE..0x0938F9: landing/stop recovery entry. Branches to 0x0009390A
// when signed field_90 > 0 or field_96 != 0; otherwise clears field_90, selects
// animation from 0x090E94, resets upper state, clears bit 5 of flags_98, zeroes
// field_60, and transitions to 0x000938FA.
std::optional<PlayerLandingRecoveryEntry> enter_player_landing_recovery(
    std::span<const std::uint8_t> p1, std::uint8_t field_90, std::uint8_t field_96,
    std::uint8_t flags_98, std::uint8_t group, std::uint16_t character) noexcept;

// P1 0x094132..0x09413B: if animation tick returned carry set (finished),
// transition actor handler to kPlayerRunningEntryHandler (0x000941B4);
// otherwise retain current_handler.
std::uint32_t player_turn_completion_transition(std::uint32_t current_handler,
                                                bool animation_finished) noexcept;

inline constexpr std::size_t kPlayerStandingJumpAnimTable = 0x0917D4U;
inline constexpr std::uint32_t kPlayerStandingJumpField50 = 0x000F772CU;
struct PlayerStandingJumpEntry {
    std::uint32_t field_30{};
    PlayerAnimationTrack track;
    std::uint32_t field_50{};
    std::uint8_t field_8e{};
    PlayerJumpSetup jump;
};
// P1 0x093FC2..0x093FDB followed by make_player_jump_setup (0x093FDC..0x093FE9).
std::optional<PlayerStandingJumpEntry> enter_player_standing_jump(
    std::span<const std::uint8_t> p1, std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerFallEntry {
    std::uint32_t field_50{};
    std::uint8_t field_78{};
    PlayerAnimationTrack track;
    std::uint8_t field_8e{};
    std::uint8_t field_76{};
    std::uint32_t continuation{};
};
// P1 0x094074..0x094099: fall-off-ledge entry selecting animation from 0x0917D4,
// clearing field_76, and transitioning to kPlayerJumpTickHandler (0x00093FEA).
std::optional<PlayerFallEntry> enter_player_fall(
    std::span<const std::uint8_t> p1, std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerLedgeFallPreEntry {
    std::uint32_t probe_field_34{};   // 0xFFF00000 passed to airborne collision 0x099D74
    std::uint32_t cleared_field_34{}; // 0x00000000 written after collision
    PlayerFallEntry fall_entry{};
};

// P1 0x09405E..0x094073 flowing into enter_player_fall (0x094074..0x094099).
// Caller executes airborne collision (0x00099D74) between probe_field_34 and cleared_field_34.
std::optional<PlayerLedgeFallPreEntry> enter_player_ledge_fall(
    std::span<const std::uint8_t> p1, std::uint8_t group, std::uint16_t character) noexcept;

inline constexpr std::size_t kPlayerSpecialWalkAnimTable = 0x091854U;
inline constexpr std::uint32_t kPlayerSpecialWalkTickHandler = 0x00094152U;
inline constexpr std::uint32_t kPlayerSpecialWalkContinueAddress = 0x000941A4U;

struct PlayerSpecialWalkEntry {
    std::uint32_t field_60{};
    PlayerAnimationTrack track{};
    std::uint32_t handler{};
};

// P1 0x094140..0x094151: special-terrain walk entry clearing field_60, initializing
// animation from 0x091854, and setting handler 0x00094152.
std::optional<PlayerSpecialWalkEntry> enter_player_special_walk(
    std::span<const std::uint8_t> p1, std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerSpecialWalkFrameResult {
    std::optional<std::uint32_t> filtered_input;
    std::uint32_t target_address{};
    std::optional<std::uint32_t> field_60;
    bool runs_grounded_collision{};
    std::optional<PlayerAnimationVmStepResult> vm;
    std::uint32_t post_frame_target{};
};

// P1 0x094152..0x0941B3: special-terrain walk per-frame check, directional
// field_60 update (+0x00030000 when bit 0 of flags_13 is set, 0xFFFD0000 when clear),
// primary animation VM step, and handoff to 0x00094A30. Returns nullopt on
// orientation mismatch or VM failure.
std::optional<PlayerSpecialWalkFrameResult> step_player_special_walk_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13, std::uint8_t field_96,
    std::uint8_t flags_98, PlayerInputFilter input, PlayerAnimationVmState vm_state);

inline constexpr std::uint32_t kPlayerHeavyLandingDustHandler = 0x00096464U;
struct PlayerLandingEntry {
    std::uint8_t field_78{};
    bool spawns_heavy_dust{};
    PlayerLandingRecoveryEntry recovery;
};

// P1 0x09387E..0x0938AD: landing entry setting field_78 = 0xFF, flagging
// heavy-character dust spawn (0x00096464) when character_state == 2, and
// continuing into enter_player_landing_recovery (0x0938AE).
std::optional<PlayerLandingEntry> enter_player_landing(
    std::span<const std::uint8_t> p1, std::uint8_t character_state,
    std::uint8_t field_90, std::uint8_t field_96, std::uint8_t flags_98,
    std::uint8_t group, std::uint16_t character) noexcept;

inline constexpr std::size_t kPlayerIdleAnimTable = 0x091754U;
inline constexpr std::uint32_t kPlayerHeavyIdleSpecialHandler = 0x00093848U;
struct PlayerIdleEntry {
    std::uint8_t flags_98{};
    std::optional<std::uint8_t> field_78;
    std::optional<std::uint8_t> field_79;
    std::optional<std::uint16_t> field_64;
    std::optional<std::uint16_t> field_1e;
    std::optional<std::uint32_t> field_50;
    std::optional<std::uint8_t> field_8e;
    std::optional<PlayerAnimationTrack> track;
    std::optional<std::uint32_t> field_60;
    std::optional<std::uint8_t> field_94;
    std::uint32_t target_address{};
};

// P1 0x09390A..0x093965: standing/idle entry, plus direct 0x09393C entry when
// skip_prelude is true.
std::optional<PlayerIdleEntry> enter_player_idle(
    std::span<const std::uint8_t> p1, std::uint8_t character_state,
    std::uint8_t field_84, std::uint8_t flags_98, std::uint8_t group,
    std::uint16_t character, bool skip_prelude = false) noexcept;

inline constexpr std::uint32_t kPlayerIdleEntryHandler = 0x0009390AU;

// P1 0x08FBD0..0x08FBD9: read RAM[0x10C323] into low byte and shift word right by 2.
std::uint16_t read_stage_idle_mask(std::uint8_t byte_10c323, std::uint8_t d0_high_byte = 0U) noexcept;

// P1 0x08FD3E..0x08FD75: classify stage idle mode from RAM[0x10C31E] and RAM[0x10C320]
// into 0 (none), 1 (mode A/C), or 2 (mode B/D).
std::uint16_t classify_stage_idle_mode(std::uint16_t word_10c31e, std::uint16_t word_10c320) noexcept;

struct P2RngState {
    std::array<std::uint16_t, 55> words{};
    std::uint8_t cursor{};
};

// P2 0x1E0050..0x1E007B: 55-word XOR-lag-23 PRNG word generator.
std::optional<std::uint16_t> next_p2_rng_word(P2RngState& rng) noexcept;

// P2 0x1E007C..0x1E0085: bounded PRNG returning high word of (rng * range).
std::optional<std::uint16_t> next_p2_rng_bounded(P2RngState& rng, std::uint16_t range) noexcept;

struct PlayerIdleContinuationInput {
    std::uint8_t flags_13{}, flags_98{}, character_state{}, field_5b{}, surface_6a{};
    std::uint8_t field_90{}, field_94{}, group{};
    std::uint16_t character{};
    std::uint8_t byte_10c31c{}, byte_10c323{};
    std::uint16_t word_10c31e{}, word_10c320{};
    bool ledge_probe_carry{};
    std::uint32_t current_handler{};
    P2RngState rng{};
};

struct PlayerIdleContinuationResult {
    bool runs_grounded_collision{};
    bool ledge_probe_called{};
    std::int32_t ledge_probe_offset{};
    std::uint8_t field_94{};
    std::uint8_t rng_calls{};
    P2RngState rng{};
    PlayerAnimationVmStepResult vm;
    std::uint32_t next_handler{};
    std::uint32_t post_frame_target{};
};

// P1 0x0939B2..0x093B07: grounded collision handoff, scroll-lock special E,
// surface-2 ledge probe special F, fidget RNG specials A/B, stage-mode specials C/D,
// primary VM step, carry -> 0x0009390A, and handoff to 0x00094A30.
std::optional<PlayerIdleContinuationResult> step_player_idle_continuation(
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
    PlayerIdleContinuationInput state, PlayerAnimationVmState vm_state);

inline constexpr std::uint32_t kPlayerCrouchStandupHandler = 0x000937DCU;
inline constexpr std::uint32_t kPlayerIdleSpecialAHandler = 0x000937ECU;
inline constexpr std::uint32_t kPlayerIdleSpecialBHandler = 0x000937FCU;
inline constexpr std::uint32_t kPlayerIdleSpecialCHandler = 0x0009380CU;
inline constexpr std::uint32_t kPlayerIdleSpecialDHandler = 0x0009381CU;
inline constexpr std::uint32_t kPlayerIdleSpecialEHandler = 0x00093832U;
inline constexpr std::uint32_t kPlayerIdleSpecialFHandler = 0x00093864U;

struct PlayerStandupOrIdleSpecialEntry {
    std::optional<std::uint32_t> field_50;
    std::optional<std::uint8_t> field_84;
    std::size_t selected_table{};
    std::uint8_t field_90{};
    std::uint8_t flags_98{};
    std::uint32_t field_60{};
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint32_t handler{};
};

// P1 0x0937DC..0x09387D flowing into landing/idle recovery tail 0x0938D8..0x0938F9:
// stand-up from crouch (0x0937DC) and 7 idle special entry points.
std::optional<PlayerStandupOrIdleSpecialEntry> enter_player_standup_or_idle_special(
    std::span<const std::uint8_t> p1, std::uint32_t entry_address,
    std::uint8_t flags_98, std::uint8_t group, std::uint16_t character) noexcept;

inline constexpr std::uint32_t kPlayerTransformEnterHandler = 0x00093736U;
inline constexpr std::uint32_t kPlayerTransformExitHandler = 0x0009373EU;
inline constexpr std::uint32_t kPlayerTransformTickHandler = 0x00093764U;

struct PlayerTransformEntry {
    std::size_t selected_table{};
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint16_t timer_82{};
    std::uint8_t flags_98{};
    std::uint32_t field_60{};
    std::uint32_t handler{};
};

// P1 0x093736..0x093763: character transform entry (0x00093736 -> 0x0920F4) and
// exit (0x0009373E -> 0x092104) initializing primary track, resetting upper state,
// arming timer_82 = 0x005A, setting flags_98 bit 2, and setting handler 0x00093764.
std::optional<PlayerTransformEntry> enter_player_transform(
    std::span<const std::uint8_t> p1, std::uint32_t entry_address,
    std::uint8_t flags_98, std::uint16_t character) noexcept;

struct PlayerTransformFrameInput {
    std::uint8_t flags_13{};
    std::uint32_t field_30{}, field_34{}, field_60{};
    std::uint8_t post_collision_flags_13{};
    std::optional<std::uint32_t> post_collision_field_30;
    std::uint8_t weapon_id{};
    std::uint8_t field_92{};
};

struct PlayerTransformFrameResult {
    bool grounded_branch{};
    std::uint32_t field_30{}, field_34{}, field_60{};
    std::uint8_t field_92{};
    bool field_92_written{};
    PlayerAnimationVmStepResult vm;
    std::uint32_t next_handler{};
    std::uint32_t post_frame_target{};
};

// P1 0x093764..0x0937DB: character transform per-frame handler (grounded asr #3
// friction vs airborne asr #5 velocity easing toward 0xFFEA0000 / 0), collision
// handoff, primary VM step, optional field_92 = 1 on carry when weapon_id >= 0,
// and handoff to 0x00094A30.
std::optional<PlayerTransformFrameResult> step_player_transform_frame(
    std::span<const std::uint8_t> p2, PlayerTransformFrameInput state,
    PlayerAnimationVmState vm_state);

inline constexpr std::size_t kPlayerDeathSoundTable = 0x094290U;
inline constexpr std::uint32_t kPlayerDeathEntryHandler = 0x00094298U;
inline constexpr std::uint32_t kPlayerFatDeathEntryHandler = 0x0009433EU;
inline constexpr std::uint32_t kPlayerFatDeathTickHandler = 0x00094350U;
inline constexpr std::uint32_t kPlayerCollapseDeathEntryHandler = 0x00094378U;
inline constexpr std::uint32_t kPlayerCollapseDeathTickHandler = 0x000943BAU;
inline constexpr std::uint32_t kPlayerBurnDeathEntryHandler = 0x000943D4U;
inline constexpr std::uint32_t kPlayerBurnDeathTickHandler = 0x00094466U;
inline constexpr std::uint32_t kPlayerVaporizeDeathEntryHandler = 0x000944AAU;
inline constexpr std::uint32_t kPlayerDissolveDeathAEntryHandler = 0x000944FEU;
inline constexpr std::uint32_t kPlayerDissolveDeathBEntryHandler = 0x00094538U;
inline constexpr std::uint32_t kPlayerWaterDeathEntryHandler = 0x0009458AU;
inline constexpr std::uint32_t kPlayerWaterDeathTickHandler = 0x000945C4U;
inline constexpr std::uint32_t kPlayerPitfallDeathEntryHandler = 0x0009462EU;
inline constexpr std::uint32_t kPlayerGenericDeathEntryHandler = 0x00094682U;
inline constexpr std::uint32_t kPlayerGenericDeathLaunchAddress = 0x000946C0U;
inline constexpr std::uint32_t kPlayerGenericDeathTickHandler = 0x00094706U;
inline constexpr std::uint32_t kPlayerDeathBlinkEntryHandler = 0x00094782U;
inline constexpr std::uint32_t kPlayerDeathBlinkTickHandler = 0x0009478EU;
inline constexpr std::uint32_t kPlayerDeathOffscreenCheckHandler = 0x000947C6U;
inline constexpr std::uint32_t kPlayerDeathDespawnTransitionAddress = 0x000947EAU;
inline constexpr std::uint32_t kPlayerDeathDespawnWaitHandler = 0x000947F0U;
inline constexpr std::uint32_t kObjectDestroyHandler = 0x000023B0U;

struct PlayerDeathDispatchResult {
    std::uint8_t flags_98{}, field_12{};
    std::uint16_t sound_id{}, field_64{}, field_1e{};
    std::uint32_t field_50{}, target_address{};
};

// P1 0x094298..0x09433D using P1 0x094290..0x094297: clear flags_98 bit 7, set
// field_64/field_1e = 0xE0EC, look up character death sound, and dispatch by
// character_state and cause index (field_58).
std::optional<PlayerDeathDispatchResult> dispatch_player_death_entry(
    std::span<const std::uint8_t> p1, std::uint8_t flags_98, std::uint8_t field_17,
    std::uint16_t character, std::uint8_t character_state, std::uint8_t field_58) noexcept;

struct PlayerFatDeathEntry {
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint32_t handler{};
};

// P1 0x09433E..0x09434F: fat-state death entry via direct table 0x092154.
std::optional<PlayerFatDeathEntry> enter_player_fat_death(
    std::span<const std::uint8_t> p1, std::uint16_t character) noexcept;

struct PlayerFatDeathFrameResult {
    std::uint32_t field_30{}, field_34{};
    bool runs_airborne_collision{};
    PlayerAnimationVmStepResult vm;
    std::uint32_t next_target{};
};

// P1 0x094350..0x094377: fat death frame damping field_30/field_34 by asr #5,
// stepping VM, and branching to 0x000947EA (carry) or 0x000947C6.
std::optional<PlayerFatDeathFrameResult> step_player_fat_death_frame(
    std::span<const std::uint8_t> p2, std::uint32_t field_30, std::uint32_t field_34,
    PlayerAnimationVmState vm_state);

struct PlayerCollapseDeathEntry {
    bool calls_08bf88{};
    std::uint8_t flags_13{};
    std::uint32_t target_address{};
    std::optional<PlayerAnimationTrack> track;
    std::optional<PlayerUpperStateReset> upper_reset;
    std::optional<std::uint32_t> field_60;
};

// P1 0x094378..0x0943B9: grounded collapse death entry (or redirect to 0x00094682
// when airborne), selecting 0x091494 and arming 0x000943BA.
std::optional<PlayerCollapseDeathEntry> enter_player_collapse_death(
    std::span<const std::uint8_t> p1, std::uint8_t flags_13, std::uint8_t field_59,
    std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerCollapseDeathFrameResult {
    bool runs_grounded_collision{};
    PlayerAnimationVmStepResult vm;
    std::uint32_t next_handler{}, next_target{};
};

// P1 0x0943BA..0x0943D3: collapse death tick running grounded collision + VM and
// arming blink (0x00094782) on carry before 0x000947C6.
std::optional<PlayerCollapseDeathFrameResult> step_player_collapse_death_frame(
    std::span<const std::uint8_t> p2, PlayerAnimationVmState vm_state);

struct PlayerBurnDeathEntry {
    std::array<std::uint16_t, 3> palette_indices{};
    std::uint8_t field_12{}, flags_13{}, field_76{};
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint32_t field_30{}, field_34{}, handler{};
};

// P1 0x0943D4..0x094465: burn death entry selecting palettes 0x090E54/0x090E5C/0x0051,
// animation 0x091414, knockback velocity (+/-0x00020000, +0x000A9000), and 0x00094466.
std::optional<PlayerBurnDeathEntry> enter_player_burn_death(
    std::span<const std::uint8_t> p1, std::uint8_t field_17, std::uint8_t flags_13,
    std::uint8_t field_59, std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerBurnDeathFrameResult {
    std::uint32_t field_30{}, field_34{};
    bool runs_airborne_collision{};
    PlayerAnimationVmStepResult vm;
    std::uint8_t field_76{};
    std::uint32_t next_handler{}, next_target{};
};

// P1 0x094466..0x0944A9: burn death tick easing velocity via asr #6, stepping VM
// toward blink (0x00094782) on carry, clearing field_76 on landing, -> 0x000947C6.
std::optional<PlayerBurnDeathFrameResult> step_player_burn_death_frame(
    std::span<const std::uint8_t> p2, std::uint32_t field_30, std::uint32_t field_34,
    std::uint8_t field_76, std::uint8_t post_collision_flags_13,
    PlayerAnimationVmState vm_state);

struct PlayerVaporizeDeathEntry {
    bool calls_08bf88{};
    std::uint32_t field_30{}, field_34{};
    std::size_t selected_table{};
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint8_t flags_13{}, field_76{};
    std::uint16_t field_7e{};
    std::uint32_t handler{};
};

// P1 0x0944AA..0x0944FD: vaporize death entry choosing 0x091454 (grounded) or
// 0x0914D4 (airborne) and transitioning to 0x00094706.
std::optional<PlayerVaporizeDeathEntry> enter_player_vaporize_death(
    std::span<const std::uint8_t> p1, std::uint8_t flags_13, std::uint8_t field_59,
    std::uint32_t field_30, std::uint32_t field_34,
    std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerDissolveDeathEntry {
    std::array<std::uint16_t, 2> palette_indices{};
    std::uint8_t field_12{};
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint16_t field_7e{};
    std::uint32_t next_target{};
};

// P1 0x0944FE..0x094589: dissolve death entries (0x000944FE / 0x00094538) setting
// dissolve palettes, selecting 0x0913D4, setting field_7e = 0x0080, -> 0x000946C0.
std::optional<PlayerDissolveDeathEntry> enter_player_dissolve_death(
    std::span<const std::uint8_t> p1, std::uint32_t entry_address,
    std::uint8_t field_17, std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerWaterDeathEntry {
    std::uint16_t palette_index{}, field_7e{};
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint32_t field_34{}, handler{};
};

// P1 0x09458A..0x0945C3: water/drowning death entry loading palette 0x090E6C,
// animation 0x091354, field_7e = 0x001E, and handler 0x000945C4.
std::optional<PlayerWaterDeathEntry> enter_player_water_death(
    std::span<const std::uint8_t> p1, std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerWaterDeathFrameResult {
    std::uint32_t field_30{}, field_34{};
    std::uint16_t field_7e{};
    bool water_probe_called{};
    PlayerAnimationVmStepResult vm;
    bool runs_collision_099d6a{};
    std::uint32_t next_target{};
};

// P1 0x0945C4..0x09462D: drowning tick damping horizontal speed (asr #4), floating
// to water surface during countdown or rising (asr #5 -> 0xFFF00000), -> 0x000023B0
// on grounded bit 6 or 0x000947C6 otherwise.
std::optional<PlayerWaterDeathFrameResult> step_player_water_death_frame(
    std::span<const std::uint8_t> p2, std::uint32_t field_30, std::uint32_t field_34,
    std::uint32_t field_40_fixed, std::uint16_t field_7e, bool water_probe_carry,
    std::uint32_t water_surface_y_fixed, std::uint8_t post_collision_flags_13,
    PlayerAnimationVmState vm_state);

struct PlayerPitfallOrGenericDeathEntry {
    bool is_pitfall_entry{};
    std::optional<std::uint16_t> sound_id, field_64, field_1e;
    std::optional<std::uint8_t> field_12;
    std::uint8_t flags_98{}, field_59{}, flags_13{};
    std::uint32_t target_address{};
    std::optional<std::uint16_t> palette_index, field_7e;
    std::optional<std::size_t> selected_table;
    std::optional<PlayerAnimationTrack> track;
    std::optional<PlayerUpperStateReset> upper_reset;
    std::optional<std::uint32_t> field_30, field_34;
    std::optional<std::uint8_t> field_76;
    bool calls_096150{};
};

// P1 0x09462E..0x094705: pitfall entry (0x0009462E, optional water branch 0x0009458A),
// generic death entry (0x00094682), and shared knockback launch tail (0x000946C0).
std::optional<PlayerPitfallOrGenericDeathEntry> enter_player_pitfall_or_generic_death(
    std::span<const std::uint8_t> p1, std::uint32_t entry_address,
    std::uint8_t flags_98, std::uint8_t field_17, std::uint8_t flags_13,
    std::uint8_t field_59, std::uint16_t actor_x, bool water_probe_carry,
    std::uint16_t word_10c31e, std::uint16_t word_10c320,
    std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerGenericDeathFrameResult {
    bool grounded_branch{};
    std::uint32_t field_30{}, field_34{}, field_60{};
    std::uint16_t field_7e{};
    std::uint8_t field_76{};
    PlayerAnimationVmStepResult vm;
    std::uint32_t next_handler{}, next_target{};
};

// P1 0x094706..0x094781: generic knockback death tick (airborne asr #5 vs grounded
// field_60 = 0), animation speed easing toward field_7e, carry -> 0x00094782,
// post-collision landing reset, -> 0x000947C6.
std::optional<PlayerGenericDeathFrameResult> step_player_generic_death_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13,
    std::uint32_t field_30, std::uint32_t field_34, std::uint32_t field_60,
    std::uint16_t field_7e, std::uint8_t field_76,
    std::uint8_t post_collision_flags_13, PlayerAnimationVmState vm_state);

struct PlayerDeathBlinkEntry {
    std::uint8_t field_7e_byte{};
    std::uint32_t handler{};
};

// P1 0x094782..0x09478D: blink-out entry setting field_7e byte = 0x1E, handler 0x0009478E.
PlayerDeathBlinkEntry enter_player_death_blink() noexcept;

struct PlayerDeathBlinkFrameResult {
    bool underflowed{};
    std::uint8_t field_7e_byte{};
    std::uint32_t field_30{}, field_34{};
    bool runs_airborne_collision{};
    bool stepped_vm{};
    std::optional<PlayerAnimationVmStepResult> vm;
    std::uint32_t next_target{};
};

// P1 0x09478E..0x0947C5: blink-out byte countdown (0x1E -> 0), odd-parity VM step,
// vertical gravity step (+0xFFFFB000), and branch to 0x000947EA or 0x000947C6.
std::optional<PlayerDeathBlinkFrameResult> step_player_death_blink_frame(
    std::span<const std::uint8_t> p2, std::uint8_t field_7e_byte,
    std::uint32_t field_34, PlayerAnimationVmState vm_state);

struct PlayerDeathOffscreenResult {
    bool offscreen{};
    std::uint32_t next_handler{};
    bool falls_into_despawn_wait{};
};

// P1 0x0947C6..0x0947EF: offscreen check (x >= 0x0140 or (y - 0x00C0) >= 0x0200),
// switching handler to 0x000947F0 and falling into step_player_death_despawn_wait.
PlayerDeathOffscreenResult check_player_death_offscreen(
    std::uint16_t actor_x, std::uint16_t actor_y, std::uint32_t current_handler) noexcept;

struct PlayerDeathDespawnWaitResult {
    bool destroys_object{};
    std::uint32_t target_address{};
};

// P1 0x0947F0..0x094803: post-death despawn wait calling 0x08FBF0 and jumping to
// object destroy (0x000023B0) when result byte == 0.
PlayerDeathDespawnWaitResult step_player_death_despawn_wait(
    std::uint8_t helper_08fbf0_result) noexcept;

inline constexpr std::size_t kPlayerSpecialMeleeAnimTableA = 0x0911D4U;
inline constexpr std::size_t kPlayerSpecialMeleeAnimTableB = 0x091214U;
inline constexpr std::uint32_t kPlayerSpecialMeleeTickHandler = 0x00093B42U;
inline constexpr std::uint32_t kPlayerSpecialMeleeContinueAddress = 0x00093B9CU;

struct PlayerSpecialMeleeEntry {
    std::uint32_t field_60{}, field_50{};
    std::uint8_t flags_98{}, field_74{};
    std::size_t selected_table{};
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint32_t handler{};
};

// P1 0x093B08..0x093B41: close-range special melee entry flipping bit 1 of flags_98,
// selecting animation from 0x0911D4/0x091214, clearing field_74, and setting 0x00093B42.
std::optional<PlayerSpecialMeleeEntry> enter_player_special_melee(
    std::span<const std::uint8_t> p1, std::uint8_t flags_98,
    std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerSpecialMeleeFrameResult {
    std::uint32_t filtered_input{};
    bool sets_slot_mask_bit0{};
    std::uint32_t slot_mask_word_address{};
    std::uint32_t target_address{};
    std::optional<std::uint32_t> field_60;
    bool runs_grounded_collision{};
    std::optional<PlayerAnimationVmStepResult> vm;
    std::uint32_t next_handler{};
    std::uint32_t post_frame_target{};
};

// P1 0x093B42..0x093BBD: special melee per-frame handler, field_74 branch checks,
// slot mask bit-0 signaling, primary VM step, and handoff to 0x00094A30.
std::optional<PlayerSpecialMeleeFrameResult> step_player_special_melee_frame(
    std::span<const std::uint8_t> p2, std::uint8_t field_74, std::uint16_t slot_6e,
    PlayerInputFilter input, PlayerAnimationVmState vm_state);

inline constexpr std::uint32_t kPlayerCrouchField50 = 0x000F7720U;
inline constexpr std::size_t kPlayerCrouchEntryAnimTable = 0x090F54U;
inline constexpr std::uint32_t kPlayerCrouchTransitionTickHandler = 0x00093BE0U;
inline constexpr std::uint32_t kPlayerCrouchTransitionContinueAddress = 0x00093C06U;
inline constexpr std::uint32_t kPlayerCrouchIdleDirectEntry = 0x00093C20U;
inline constexpr std::uint32_t kPlayerCrouchIdlePostGrenadeEntry = 0x00093C34U;
inline constexpr std::uint32_t kPlayerCrouchIdlePostFireEntry = 0x00093C3CU;
inline constexpr std::uint32_t kPlayerCrouchIdleEntry = 0x00093C44U;
inline constexpr std::uint32_t kPlayerCrouchIdleTickHandler = 0x00093C56U;
inline constexpr std::uint32_t kPlayerCrouchIdleContinueAddress = 0x00093C94U;
inline constexpr std::uint32_t kPlayerCrouchTurnLeftEntry = 0x00093CB6U;
inline constexpr std::uint32_t kPlayerCrouchTurnRightEntry = 0x00093CC4U;
inline constexpr std::uint32_t kPlayerCrouchTurnForceEntry = 0x00093CCEU;
inline constexpr std::uint32_t kPlayerCrouchTurnTickHandler = 0x00093CFEU;
inline constexpr std::uint32_t kPlayerCrouchTurnContinueAddress = 0x00093D1CU;
inline constexpr std::uint32_t kPlayerCrouchWalkEntryHandler = 0x00093D56U;
inline constexpr std::uint32_t kPlayerCrouchWalkTickHandler = 0x00093D7EU;
inline constexpr std::uint32_t kPlayerCrouchWalkContinueAddress = 0x00093DC0U;
inline constexpr std::uint32_t kPlayerCrouchGrenadeEntry = 0x00093DDAU;
inline constexpr std::uint32_t kPlayerCrouchFireEntry = 0x00093DECU;
inline constexpr std::uint32_t kPlayerCrouchAttackTickHandler = 0x00093F00U;
inline constexpr std::uint32_t kPlayerCrouchAttackContinueAddress = 0x00093F1EU;
inline constexpr std::uint32_t kPlayerLedgeFallPreEntryHandler = 0x0009405EU;
inline constexpr std::size_t kPlayerCrouchWeaponTableList = 0x093E72U;

struct PlayerCrouchEntry {
    std::uint32_t field_60{}, field_50{};
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint32_t handler{};
};

// P1 0x093BBE..0x093BDF: crouch entry from standing/running/turn states.
std::optional<PlayerCrouchEntry> enter_player_crouch(
    std::span<const std::uint8_t> p1, std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerCrouchFrameResult {
    std::optional<std::uint32_t> filtered_input;
    std::uint8_t flags_14{}, flags_98{}, latched_99{};
    std::uint32_t target_address{};
    std::optional<std::uint32_t> field_60;
    bool runs_grounded_collision{};
    std::optional<PlayerAnimationVmStepResult> vm;
    std::uint32_t next_handler{};
    std::uint32_t post_frame_target{};
};

// P1 0x093BE0..0x093C1F: crouch-down transition frame tick.
std::optional<PlayerCrouchFrameResult> step_player_crouch_transition_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13,
    PlayerInputFilter input, PlayerAnimationVmState vm_state);

struct PlayerCrouchIdleEntry {
    std::size_t selected_table{};
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint32_t handler{};
};

// P1 0x093C20..0x093C55: all 4 crouch-idle entry points (0x093C20 direct,
// 0x093C34 post-grenade, 0x093C3C post-fire, 0x093C44 default).
std::optional<PlayerCrouchIdleEntry> enter_player_crouch_idle(
    std::span<const std::uint8_t> p1, std::uint32_t entry_address,
    std::uint8_t group, std::uint16_t character) noexcept;

// P1 0x093C56..0x093CB5: steady crouch-idle frame handler.
std::optional<PlayerCrouchFrameResult> step_player_crouch_idle_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13,
    PlayerInputFilter input, PlayerAnimationVmState vm_state);

struct PlayerCrouchTurnEntry {
    std::uint8_t flags_13{}, latched_99{}, gate_9a{};
    std::uint32_t target_address{};
    std::optional<PlayerAnimationTrack> track;
    std::optional<PlayerUpperStateReset> upper_reset;
};

// P1 0x093CB6..0x093CFD: crouch turn-left (0x093CB6), turn-right (0x093CC4),
// and forced-flip (0x093CCE) entry points.
std::optional<PlayerCrouchTurnEntry> enter_player_crouch_turn(
    std::span<const std::uint8_t> p1, std::uint32_t entry_address,
    std::uint8_t flags_13, std::uint8_t latched_99, std::uint8_t gate_9a,
    std::uint8_t group, std::uint16_t character) noexcept;

// P1 0x093CFE..0x093D55: crouch-turn frame tick with carry attack buffering.
std::optional<PlayerCrouchFrameResult> step_player_crouch_turn_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13,
    PlayerInputFilter input, PlayerAnimationVmState vm_state);

struct PlayerCrouchWalkEntry {
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint32_t field_60{};
    std::uint32_t handler{};
};

// P1 0x093D56..0x093D7D: crouch-walk entry setting +/-0x00012000 horizontal speed.
std::optional<PlayerCrouchWalkEntry> enter_player_crouch_walk(
    std::span<const std::uint8_t> p1, std::uint8_t flags_13,
    std::uint8_t group, std::uint16_t character) noexcept;

// P1 0x093D7E..0x093DD9: crouch-walk per-frame handler.
std::optional<PlayerCrouchFrameResult> step_player_crouch_walk_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13,
    PlayerInputFilter input, PlayerAnimationVmState vm_state);

struct PlayerCrouchAttackEntry {
    std::uint8_t field_7e_byte{}, flags_98{}, latched_99{}, gate_9a{}, field_74{};
    std::size_t selected_table{};
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint32_t handler{};
};

// P1 0x093DDA..0x093EFF using P1 0x093E72..0x093E85: crouch grenade (0x093DDA)
// and crouch fire/melee (0x093DEC) entries.
std::optional<PlayerCrouchAttackEntry> enter_player_crouch_attack(
    std::span<const std::uint8_t> p1, std::uint32_t entry_address,
    std::uint8_t flags_98, std::uint8_t field_9b, std::uint8_t character_state,
    std::uint8_t weapon_id, std::uint8_t latched_99, std::uint8_t gate_9a,
    std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerCrouchAttackFrameResult {
    std::optional<std::uint32_t> filtered_input;
    std::uint8_t flags_14{}, flags_98{}, latched_99{}, field_7e_byte{};
    std::uint32_t target_address{};
    std::optional<std::uint32_t> field_60;
    bool runs_grounded_collision{};
    std::optional<PlayerAnimationVmStepResult> vm;
    std::uint32_t next_handler{};
    std::uint32_t post_frame_target{};
};

// P1 0x093F00..0x093FAF: crouch grenade/fire/melee per-frame tick, carry
// completion, field_74 attack buffering, and field_7e countdown.
std::optional<PlayerCrouchAttackFrameResult> step_player_crouch_attack_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13,
    std::uint8_t field_7e_byte, PlayerInputFilter input,
    PlayerAnimationVmState vm_state);

inline constexpr std::uint32_t kPlayerOuterPostFrameHandler = 0x00094A30U;

struct PlayerRunningFrameResult {
    PlayerRunningBranchResult branch;
    bool runs_grounded_collision{};
    std::optional<PlayerAnimationVmStepResult> vm;
    std::optional<std::uint32_t> post_frame_target;
};

// P1 0x0941E0..0x09428F: running-state tick, branch dispatch, primary animation
// VM step on continue (0x00094280), and handoff to 0x00094A30. Grounded
// collision itself (0x00099EEC) is run by the caller between branch and post.
std::optional<PlayerRunningFrameResult> step_player_running_frame(
    std::span<const std::uint8_t> p2, PlayerRunningBranchInput branch_input,
    PlayerAnimationVmState vm_state);

struct PlayerTurnFrameResult {
    PlayerTurnBranchResult branch;
    bool runs_grounded_collision{};
    std::optional<PlayerAnimationVmStepResult> vm;
    std::uint32_t next_handler{};
    std::optional<std::uint32_t> post_frame_target;
};

// P1 0x094100..0x09413F: turn-state branch dispatch, primary animation VM step
// on continue (0x00094126), turn completion handler update (0x094132), and
// handoff to 0x00094A30. Grounded collision (0x00099EEC) is caller-supplied.
std::optional<PlayerTurnFrameResult> step_player_turn_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13, std::uint8_t field_96,
    PlayerInputFilter input, PlayerAnimationVmState vm_state);

struct PlayerJumpFrameCompleteResult {
    PlayerInputResult input_1;
    std::uint32_t eased_field_34{};
    PlayerInputResult input_2;
    std::uint32_t eased_field_30{};
    PlayerJumpMotionEnd motion_end;
    PlayerAnimationVmStepResult vm;
    std::uint32_t next_handler{};
    std::uint32_t post_frame_target{};
};

// P1 0x093FEA..0x09405D: composed jump-frame input filters, vertical/horizontal
// velocity easing, collision motion-end clamp, primary VM step driven by field_76,
// landing transition check (0x09404A), and handoff to 0x00094A30. Airborne
// collision (0x00099D74) runs between easing and completion via caller inputs.
std::optional<PlayerJumpFrameCompleteResult> complete_player_jump_frame(
    std::span<const std::uint8_t> p2,
    PlayerInputFilter input_1, PlayerInputFilter input_2,
    std::uint32_t field_30, std::uint32_t field_34,
    std::uint32_t collision_field_34, std::uint8_t collision_flags_13,
    std::uint8_t collision_flags_14, PlayerAnimationVmState vm_state);

inline constexpr std::uint32_t kPlayerSurface8Callback = 0x00053606U;
struct PlayerOuterPostFramePreludeResult {
    bool calls_surface8_callback{};
    std::uint8_t field_77{};
    std::uint32_t upper_handler{};
    std::uint8_t field_9d{};
    std::uint8_t field_9b{};
};

// P1 0x094A30..0x094A99: outer post-frame prelude checking surface 8 callback
// (0x00053606), jump flag field_77, upper handler target, field_9d, and
// character-state surface slope flag field_9b.
PlayerOuterPostFramePreludeResult step_player_outer_post_frame_prelude(
    std::uint8_t flags_13, std::uint8_t surface_6a, std::uint8_t field_8e,
    std::uint32_t upper_handler_7a, std::uint8_t field_58,
    std::uint8_t field_9d, std::uint8_t character_state) noexcept;

// P1 0x08F13E..0x08F14B: return true when byte_10c31c is nonzero.
bool check_player_scroll_lock(std::uint8_t byte_10c31c) noexcept;

struct PlayerVehicleExitCheckResult {
    std::uint32_t state_block_address{}; // 0x0010E882 (P1) or 0x0010E8A6 (P2)
    std::uint32_t pointer_address{};     // 0x0010C314 (P1) or 0x0010C318 (P2)
    std::uint16_t word_a4_0{};
    std::uint8_t byte_a4_1c{};
    bool pointer_written{};
    std::uint32_t pointer_value{};       // 0x0008ED2C when pointer_written
    bool carry{};
};

// P1 0x0D3D68..0x0D3DD7: vehicle-exit state check and carry return.
PlayerVehicleExitCheckResult check_player_vehicle_exit(
    std::uint16_t slot_6e, std::uint16_t word_a4_0, std::uint8_t byte_a4_1c,
    std::uint16_t word_a4_12, std::uint16_t global_word_10000e,
    std::uint8_t byte_10c31c) noexcept;

inline constexpr std::uint32_t kPlayerPostFrameActivationAddress = 0x00094ACAU;
inline constexpr std::uint32_t kPlayerPostFrameGateEnterHandler = 0x00094804U;
inline constexpr std::uint32_t kPlayerPostFrameGateExitTarget = 0x00094898U;

struct PlayerPostFrameExternalGateResult {
    bool checked_external{};
    std::uint8_t flags_98{};
    bool handler_written{};
    std::uint32_t handler{};
    std::uint32_t next_address{}; // 0x00094ACA or 0x00094898
};

// P1 0x094A98..0x094AC9: post-frame bit-7 gate driven by flags_14 and caller
// external_carry (from P1 0x0D3D68).
PlayerPostFrameExternalGateResult step_player_post_frame_external_gate(
    std::uint8_t flags_14, std::uint8_t flags_98, bool external_carry) noexcept;

inline constexpr std::uint32_t kPaletteSlotTableBase = 0x0010921AU;
inline constexpr std::size_t kPlayerPaletteNormalTable = 0x090E54U;
inline constexpr std::size_t kPlayerPaletteFlashTable = 0x090E74U;
inline constexpr std::uint16_t kPlayerFlashWhitePaletteIndex = 0x0390U;

struct PaletteSlotUploadResult {
    std::uint32_t slot_address{};
    std::uint32_t source_address{};
    std::uint8_t mode{};
    std::uint8_t flags_0c{};
    bool updated{};
};

// P1 0x085FFC..0x086041: plan palette slot descriptor update guarded against
// P1[0x0100..0x0101].
std::optional<PaletteSlotUploadResult> plan_palette_slot_upload(
    std::span<const std::uint8_t> p1, std::uint8_t slot, std::uint16_t palette_index,
    std::uint8_t mode, std::uint32_t current_source, std::uint8_t current_mode,
    std::uint8_t current_flags_0c) noexcept;

struct PlayerPostFramePaletteFlashResult {
    std::uint8_t field_97{};
    bool upload_requested{};
    std::uint8_t palette_slot{};
    std::uint16_t palette_index{};
    std::uint8_t palette_mode{};
    std::optional<PaletteSlotUploadResult> upload;
};

// P1 0x094CBE..0x094D0B: decrement post-frame flash counter 0x97 and select
// white/flash/normal palette upload via 0x085FFC.
std::optional<PlayerPostFramePaletteFlashResult> step_player_post_frame_palette_flash(
    std::span<const std::uint8_t> p1, std::uint8_t field_97, std::uint16_t field_6c,
    std::uint8_t field_17, std::uint32_t current_source, std::uint8_t current_mode,
    std::uint8_t current_flags_0c) noexcept;

struct PlayerPostFrameCounterResult {
    std::uint16_t counter;
    std::uint8_t field_92;
    bool counter_written, field_92_written;
};

// P1 0x094B02..0x094B29, given the already selected counter word.
PlayerPostFrameCounterResult tick_player_post_frame_counter(
    std::uint16_t counter, std::uint8_t field_91, std::uint8_t field_92) noexcept;

struct PlayerPostFrameActivationResult {
    std::uint8_t activation;
    std::uint16_t marker;
    bool activation_written, marker_written;
};

// P1 0x094ACA..0x094B01, given the selected per-player bytes and word.
PlayerPostFrameActivationResult update_player_post_frame_activation(
    std::uint8_t flags_14, std::uint8_t activation, std::uint16_t marker) noexcept;

struct PlayerPostFrameChecksResult {
    PlayerPostFrameActivationResult activation;
    PlayerPostFrameCounterResult counter;
};

// P1 0x094ACA..0x094B29; selected activation/marker/counter storage must be disjoint.
PlayerPostFrameChecksResult step_player_post_frame_checks(std::uint8_t flags_14,
    std::uint8_t activation, std::uint16_t marker, std::uint16_t counter,
    std::uint8_t field_91, std::uint8_t field_92) noexcept;

struct PlayerPostSpawnDecision {
    std::uint8_t field_92;
    bool field_92_written, spawn_requested;
};

// P1 0x094B2A..0x094B51; the object-spawn call that follows is external.
PlayerPostSpawnDecision decide_player_post_spawn(std::uint8_t field_91,
    std::uint8_t activation, std::uint8_t field_92) noexcept;

struct PlayerPostSpawnPlan {
    std::uint32_t handler, pool, first_callback, second_callback;
    std::uint16_t allocation_word, child_field_offset, child_field_value;
    std::uint32_t second_d0, second_d1;
};

// P1 0x094B52..0x094B7D; plans calls and the child write without invoking them.
PlayerPostSpawnPlan plan_player_post_spawn(std::uint16_t actor_field_6c) noexcept;

struct SpawnChildFlagsResult {
    std::uint32_t d0;
    std::uint8_t child_flags_13;
    bool zero;
};

// P1 0x002F9C..0x002FA9: copy the parent's low two flag bits to the child.
SpawnChildFlagsResult initialize_spawn_child_flags(std::uint32_t d0,
    std::uint8_t parent_flags_13) noexcept;

struct PlayerPostSpawnAllocation {
    ObjectAllocationPlan allocation;
    PlayerPostSpawnPlan followup;
};

// P1 0x094B52..0x094B6D plus the bounded allocator. Commits allocation and
// child-field writes atomically; subsequent initialization calls are external.
std::optional<PlayerPostSpawnAllocation> allocate_player_post_spawn(CartridgeRam& ram,
    std::uint32_t actor, std::uint32_t incoming_d0, std::uint32_t incoming_d7) noexcept;

struct PlayerPostSpawnInitialized {
    PlayerPostSpawnAllocation spawn;
    SpawnChildFlagsResult flags;
};

// P1 0x094B52..0x094B73 plus allocator and first callback; atomic on unsupported inputs.
std::optional<PlayerPostSpawnInitialized> initialize_player_post_spawn(CartridgeRam& ram,
    std::uint32_t actor, std::uint32_t incoming_d0, std::uint32_t incoming_d7) noexcept;

struct PlayerPostSpawnCompleted {
    PlayerPostSpawnInitialized initialized;
    InitializedChildMotion motion;
};

// P1 0x094B52..0x094B7D and the bounded allocator and initialization callbacks.
std::optional<PlayerPostSpawnCompleted> complete_player_post_spawn(CartridgeRam& ram,
    std::uint32_t actor, std::uint32_t incoming_d0, std::uint32_t incoming_d7) noexcept;

struct PlayerPostTransitionSelection {
    std::uint8_t field_91, field_92, old_field_91, table_value;
    bool field_91_written, field_92_written, table_read;
};

// P1 0x094B7E..0x094BB9; table is the 16-byte ROM range at 0x094A20.
std::optional<PlayerPostTransitionSelection> select_player_post_transition(std::uint8_t flags_98,
    std::uint8_t field_91, std::uint8_t field_92, std::span<const std::uint8_t,16> table) noexcept;

struct PlayerPostTransitionTwo {
    std::uint32_t handler;
    bool handled, handler_written;
};

struct PlayerPostTransitionOne {
    std::uint32_t handler, upper_handler;
    std::uint8_t timer_97;
    bool handled, helper_called, handler_written, upper_handler_written, timer_written;
};

// P1 0x094BBA..0x094BFF: helper_result is required only on the external-call branch.
std::optional<PlayerPostTransitionOne> handle_player_post_transition_one(std::uint8_t selected_state,
    std::uint8_t flags_13, std::uint8_t timer_97, std::uint32_t handler, std::uint32_t upper_handler,
    std::optional<std::uint8_t> helper_result) noexcept;

// P1 0x094C40..0x094C65: bounded handler for selected state 2.
PlayerPostTransitionTwo handle_player_post_transition_two(std::uint8_t selected_state,
    std::uint8_t flags_98, std::uint8_t flags_13, std::uint32_t handler) noexcept;

struct PlayerPostTransitionThree {
    std::uint32_t handler, slot_byte_address, slot_word_address;
    std::uint16_t timer_82, slot_word;
    std::uint8_t flags_14, field_58, slot_byte;
    bool handled;
};

// P1 0x094C00..0x094C3F: bounded plan for selected state 3 and slots 0 or 1.
std::optional<PlayerPostTransitionThree> plan_player_post_transition_three(std::uint8_t selected_state,
    std::uint16_t slot, std::uint8_t flags_14, std::uint8_t field_58,
    std::uint16_t timer_82, std::uint32_t handler) noexcept;

struct PlayerPostTransitionOther {
    std::uint32_t handler, upper_handler;
    bool handled, helper_called, handler_written, upper_handler_written;
};

// P1 0x094C66..0x094CBD: states other than 1, 2 and 3; helper result is conditional.
std::optional<PlayerPostTransitionOther> handle_player_post_transition_other(std::uint8_t selected_state,
    std::uint8_t previous_state, std::uint8_t flags_13, std::uint32_t handler, std::uint32_t upper_handler,
    std::optional<std::uint8_t> helper_result) noexcept;

struct PlayerPostTransitionTwoSelection {
    PlayerPostTransitionSelection selection;
    std::optional<PlayerPostTransitionTwo> state_two;
};

// Compose the selector and state-2 handler; other selected states are left for the caller.
std::optional<PlayerPostTransitionTwoSelection> select_and_handle_player_transition_two(std::uint8_t flags_98,
    std::uint8_t flags_13, std::uint8_t field_91, std::uint8_t field_92, std::uint32_t handler,
    std::span<const std::uint8_t,16> table) noexcept;

struct PlayerPostTransitionDispatch {
    PlayerPostTransitionSelection selection;
    std::optional<PlayerPostTransitionOne> one;
    std::optional<PlayerPostTransitionTwo> two;
    std::optional<PlayerPostTransitionThree> three;
    std::optional<PlayerPostTransitionOther> other;
};

// Compose the bounded selector and separately fingerprinted transition branches.
std::optional<PlayerPostTransitionDispatch> plan_player_post_transition_dispatch(std::uint8_t flags_98,
    std::uint8_t flags_13, std::uint8_t field_91, std::uint8_t field_92, std::uint16_t slot,
    std::uint8_t flags_14, std::uint8_t field_58, std::uint16_t timer_82, std::uint8_t timer_97,
    std::uint32_t handler, std::uint32_t upper_handler, std::optional<std::uint8_t> helper_result,
    std::span<const std::uint8_t,16> table) noexcept;

// Apply helper-free bounded transition dispatches to disjoint work-RAM records.
std::optional<PlayerPostTransitionDispatch> dispatch_player_post_transition_in_work_ram(CartridgeRam& ram,
    std::uint32_t actor, std::span<const std::uint8_t,16> table) noexcept;

struct PlayerPostTimerResult {
    std::uint16_t timer_82;
    std::uint8_t flags_14, flags_98, field_12;
    bool timer_written, flags_98_written, field_12_written;
};

// P1 0x094D0C..0x094D5B: bounded timer and actor-byte update.
PlayerPostTimerResult update_player_post_timer(std::uint16_t timer_82, std::uint8_t flags_14,
    std::uint8_t flags_98, std::uint8_t field_12, std::uint8_t field_17, std::uint8_t field_18) noexcept;

// Apply the bounded timer block to one even-aligned actor in work RAM.
std::optional<PlayerPostTimerResult> update_player_post_timer_in_work_ram(CartridgeRam& ram, std::uint32_t actor) noexcept;

struct PlayerPostStatusResult {
    std::uint8_t flags_14, field_58;
    bool field_58_written;
};

struct PlayerSlotStatus {
    std::uint32_t selected_address;
    bool carry;
};

// P1 0x09F192..0x09F1A3 with A5=0x108000; this tests only the slot's low byte.
std::uint32_t player_slot_mask_address(std::uint16_t slot) noexcept;

struct PlayerTransitionMaskResult {
    std::uint32_t d0, mask_address;
    std::uint8_t flags_14, flags_98, field_99;
};

// P1 0x092B1C..0x092BD5 plus slot-address helper; bounded to slots 0 and 1.
std::optional<PlayerTransitionMaskResult> evaluate_player_transition_mask(std::uint16_t slot,
    std::uint8_t slot_0, std::uint8_t slot_2, std::uint8_t slot_4, std::uint8_t slot_6,
    std::uint32_t source_mask, std::uint8_t flags_13, std::uint8_t flags_14,
    std::uint8_t flags_98, std::uint8_t field_99, std::uint8_t field_9a) noexcept;

struct PlayerPostTransitionRamWithMask {
    PlayerPostTransitionDispatch dispatch;
    std::optional<PlayerTransitionMaskResult> mask;
};

// Compose bounded dispatch and the transition mask helper in work RAM.
std::optional<PlayerPostTransitionRamWithMask> dispatch_player_post_transition_with_mask_in_work_ram(CartridgeRam& ram,
    std::uint32_t actor, std::span<const std::uint8_t,16> table) noexcept;

// P1 0x09F1BC..0x09F1E7: read the selected slot longword and set carry if nonzero.
PlayerSlotStatus check_player_slot_status(std::uint16_t slot, std::uint32_t slot_zero,
    std::uint32_t slot_nonzero) noexcept;

// P1 0x094D5C..0x094D97: caller supplies carry from the external slot check.
PlayerPostStatusResult update_player_post_status(std::uint8_t global_status, bool slot_check_carry,
    std::uint8_t flags_14, std::uint8_t field_58) noexcept;

struct PlayerPostStatusWithSlot {
    PlayerSlotStatus slot;
    PlayerPostStatusResult actor;
};

// Compose the post-status update and its separately fingerprinted slot check.
PlayerPostStatusWithSlot resolve_player_post_status(std::uint8_t global_status, std::uint16_t slot,
    std::uint32_t slot_zero, std::uint32_t slot_nonzero, std::uint8_t flags_14, std::uint8_t field_58) noexcept;

// Apply the bounded global-status and slot-check path to disjoint work RAM.
std::optional<PlayerPostStatusWithSlot> resolve_player_post_status_in_work_ram(CartridgeRam& ram, std::uint32_t actor) noexcept;

struct PlayerPostExternalResult {
    std::uint32_t handler;
    std::uint8_t flags_14, field_58, field_92;
    bool handler_written, flags_14_written, field_58_written, field_92_written;
};

// P1 0x094D98..0x094DE5: caller supplies D0's low byte from the external call.
PlayerPostExternalResult apply_player_post_external_result(std::uint8_t external_result,
    std::uint8_t field_91, std::uint8_t flags_14, std::uint8_t field_58,
    std::uint8_t field_92, std::uint32_t handler) noexcept;

struct PlayerPostBoundsResult {
    std::uint32_t handler;
    std::uint8_t flags_14, field_58;
    bool handler_written, flags_14_written, field_58_written;
};

// P1 0x094DE6..0x094E17: signed vertical bound, then the field-0x9D override.
PlayerPostBoundsResult apply_player_post_bounds(std::uint16_t actor_y, std::uint16_t boundary_y,
    std::uint8_t field_9d, std::uint8_t flags_14, std::uint8_t field_58, std::uint32_t handler) noexcept;

struct PlayerPostTailResult {
    std::uint8_t flags_98, field_9a;
};

// P1 0x094E18..0x094E4B: caller supplies D0's low byte from the external call.
PlayerPostTailResult finish_player_post_frame_tail(std::uint8_t flags_98, std::uint8_t external_result) noexcept;

struct PlayerSecondaryPositions {
    std::uint16_t field_3c, field_40, field_44, field_48;
};

struct PlayerSecondaryTrackStepResult {
    PlayerSecondaryPositions offset_positions;
    PlayerSecondaryPositions restored_positions;
    PlayerAnimationVmStepResult vm;
};

// P1 0x094E4C..0x094EA1: apply mirrored secondary track offsets, step the
// secondary animation VM at speed 0x0100, and restore actor positions.
std::optional<PlayerSecondaryTrackStepResult> step_player_secondary_track(
    std::span<const std::uint8_t> p2, PlayerSecondaryPositions positions,
    std::uint16_t x_offset, std::uint16_t y_offset, std::uint8_t flags_13,
    PlayerAnimationVmState vm_state);

struct PlayerUpperResetTickResult {
    PlayerSecondaryTrackStepResult secondary;
    std::uint8_t field_8f{};
};

// P1 0x0951E0..0x0951F1: upper reset/transition tick running
// step_player_secondary_track (0x094E4C) and clearing field_8f to 0xFF on carry.
std::optional<PlayerUpperResetTickResult> tick_player_upper_reset(
    std::span<const std::uint8_t> p2, PlayerSecondaryPositions positions,
    std::uint16_t x_offset, std::uint16_t y_offset, std::uint8_t flags_13,
    std::uint8_t field_8f, PlayerAnimationVmState vm_state);

inline constexpr std::size_t kPlayerUpperPostureMaskTable = 0x090E44U;
inline constexpr std::size_t kPlayerUpperRunAnimTable = 0x091954U;
inline constexpr std::size_t kPlayerUpperRunAimUpAnimTable = 0x091AD4U;
inline constexpr std::size_t kPlayerUpperRunJumpAnimTable = 0x091D14U;
inline constexpr std::size_t kPlayerUpperStandJumpAnimTable = 0x091CD4U;
inline constexpr std::size_t kPlayerUpperJumpAimUpAnimTable = 0x091B54U;
inline constexpr std::size_t kPlayerUpperJumpAimDownAnimTable = 0x091C14U;
inline constexpr std::uint32_t kPlayerUpperIdleEntryHandler = 0x0009502AU;
inline constexpr std::uint32_t kPlayerUpperRunNormalContinuation = 0x0009505CU;
inline constexpr std::uint32_t kPlayerUpperRunAltContinuation = 0x000950D2U;
inline constexpr std::uint32_t kPlayerUpperJumpContinuation = 0x000950FCU;

struct PlayerUpperPostureDispatchResult {
    std::uint8_t field_8f{};
    std::uint8_t field_90{};
    std::uint8_t field_96{};
    std::optional<std::size_t> selected_table;
    std::optional<PlayerAnimationTrack> secondary_track;
    std::uint32_t target_address{};
    bool compatible_bypass{};
};

// P1 0x094EA2..0x094F85 using mask table P1 0x090E44..0x090E53: check upper vs
// lower posture compatibility via BTST and select/init secondary upper animations
// across idle (0), running (1), standing jump (2), and running jump (3).
std::optional<PlayerUpperPostureDispatchResult> dispatch_player_upper_posture(
    std::span<const std::uint8_t> p1,
    std::uint8_t field_8e, std::uint8_t field_8f, std::uint8_t field_90,
    std::uint8_t field_96, std::uint8_t character_state,
    std::uint8_t group, std::uint16_t character,
    std::uint32_t continuation_address) noexcept;

inline constexpr std::size_t kPlayerUpperIdleHorizAnimTable = 0x0918D4U;
inline constexpr std::size_t kPlayerUpperFidgetAnimTable = 0x091914U;
inline constexpr std::size_t kPlayerUpperIdleAimUpAnimTable = 0x091A94U;
inline constexpr std::size_t kPlayerUpperIdleAimDownAnimTable = 0x091C14U;
inline constexpr std::size_t kPlayerUpperWeaponIdleAnimTable = 0x091D54U;
inline constexpr std::size_t kPlayerUpperSpecialIdleDirectTable = 0x091FD4U;
inline constexpr std::size_t kPlayerUpperAltDirectTable = 0x092164U;
inline constexpr std::size_t kPlayerUpperWeaponIdleThresholdTable = 0x094FD0U;
inline constexpr std::uint32_t kPlayerUpperSpecialIdleTickHandler = 0x00095010U;
inline constexpr std::uint32_t kPlayerUpperSpecialIdleContinuation = 0x00095018U;
inline constexpr std::uint32_t kPlayerUpperIdleTickHandler = 0x0009510AU;
inline constexpr std::uint32_t kPlayerUpperResetContinuation = 0x000951E0U;
inline constexpr std::uint32_t kPlayerUpperGrenadeHandler = 0x00095278U;
inline constexpr std::uint32_t kPlayerUpperFireHandler = 0x000952B8U;
inline constexpr std::uint32_t kPlayerUpperFidgetEntryHandler = 0x00094FB6U;
inline constexpr std::uint32_t kPlayerUpperAimUpEntry = 0x0009583CU;
inline constexpr std::uint32_t kPlayerUpperAimUpToHorizEntry = 0x0009584EU;
inline constexpr std::uint32_t kPlayerUpperAimUpToDownEntry = 0x00095860U;
inline constexpr std::uint32_t kPlayerUpperAimDownEntry = 0x00095872U;
inline constexpr std::uint32_t kPlayerUpperAimDownToHorizEntry = 0x00095884U;
inline constexpr std::uint32_t kPlayerUpperAimDownToUpEntry = 0x00095896U;
inline constexpr std::uint32_t kPlayerUpperAimTickHandler = 0x000958B2U;

struct PlayerUpperEntryResult {
    std::uint8_t flags_98{}, field_96{}, field_8f{}, field_93{}, field_95{};
    std::size_t selected_table{};
    PlayerAnimationTrack secondary_track{};
    std::uint32_t upper_handler_7a{};
};

// P1 0x094F86..0x094FB5 flowing through 0x0950D2..0x095109.
std::optional<PlayerUpperEntryResult> enter_player_upper_alt_posture(
    std::span<const std::uint8_t> p1, std::uint8_t flags_98, std::uint8_t field_90,
    std::uint8_t field_93, std::uint8_t character_state,
    std::uint8_t group, std::uint16_t character) noexcept;

// P1 0x094FB6..0x094FCF flowing through 0x0950D2..0x095109.
std::optional<PlayerUpperEntryResult> enter_player_upper_fidget(
    std::span<const std::uint8_t> p1, std::uint8_t flags_98, std::uint8_t field_93,
    std::uint8_t character_state, std::uint8_t group, std::uint16_t character) noexcept;

// P1 0x09502A..0x095109: upper idle entry, weapon-idle threshold lookup
// (P1 0x094FD0..0x094FE7), and character_state == 2 override (0x092164).
std::optional<PlayerUpperEntryResult> enter_player_upper_idle(
    std::span<const std::uint8_t> p1, std::uint8_t flags_13, std::uint8_t flags_98,
    std::uint8_t field_90, std::uint8_t field_93, std::uint8_t character_state,
    std::uint16_t slot_6e, std::uint8_t weapon_id,
    std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerUpperSpecialIdleEntry {
    std::uint8_t flags_98{}, field_90{}, field_8f{}, field_95{};
    PlayerAnimationTrack secondary_track{};
    std::uint32_t upper_handler_7a{};
};

// P1 0x094FE8..0x09500F: special upper idle entry via direct table 0x091FD4.
std::optional<PlayerUpperSpecialIdleEntry> enter_player_upper_special_idle(
    std::span<const std::uint8_t> p1, std::uint8_t flags_98, std::uint16_t character) noexcept;

// P1 0x095010..0x095029: special upper idle tick dispatching compatibility via
// 0x094EA2 with continuation 0x00095018 (caller runs tick_player_upper_reset on continue).
std::optional<PlayerUpperPostureDispatchResult> dispatch_player_upper_special_idle_step(
    std::span<const std::uint8_t> p1, std::uint8_t field_8e, std::uint8_t field_8f,
    std::uint8_t field_90, std::uint8_t field_96, std::uint8_t character_state,
    std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerUpperIdleTickInput {
    PlayerInputFilter input{};
    std::uint8_t flags_13{}, field_8e{}, field_8f{}, field_90{}, field_95{}, field_96{};
    std::uint8_t character_state{}, group{};
    std::uint16_t character{};
    std::uint16_t rng_word{};
};

struct PlayerUpperIdleTickResult {
    std::uint32_t filtered_input{};
    std::uint8_t field_95{};
    bool rng_consumed{};
    std::uint32_t target_address{};
    std::optional<PlayerUpperPostureDispatchResult> posture_dispatch;
};

// P1 0x09510A..0x0951DF: upper-body idle per-frame input filter, grenade/fire/aim
// dispatch, fidget timer + RNG roll, and posture compatibility handoff.
std::optional<PlayerUpperIdleTickResult> step_player_upper_idle_tick(
    std::span<const std::uint8_t> p1, PlayerUpperIdleTickInput state) noexcept;

struct PlayerUpperAimTransitionEntry {
    std::uint8_t field_90{}, field_96{};
    std::size_t table_offset{};
    PlayerAnimationTrack secondary_track{};
    std::uint32_t upper_handler_7a{};
};

// P1 0x09583C..0x0958B1: all 6 upper-body aim transitions selecting secondary
// animation tracks and arming handler 0x000958B2.
std::optional<PlayerUpperAimTransitionEntry> enter_player_upper_aim_transition(
    std::span<const std::uint8_t> p1, std::uint32_t entry_address,
    std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerUpperAimTickResult {
    std::uint32_t filtered_input{};
    std::uint32_t target_address{};
    std::uint32_t upper_handler_7a{};
    std::optional<PlayerSecondaryTrackStepResult> secondary_step;
};

// P1 0x0958B2..0x0958D9: aim-transition per-frame tick filtering grenade/fire,
// stepping the secondary animation track, and returning to 0x0009502A on carry.
std::optional<PlayerUpperAimTickResult> step_player_upper_aim_tick(
    std::span<const std::uint8_t> p2, PlayerInputFilter input,
    PlayerSecondaryPositions positions, std::uint16_t x_offset, std::uint16_t y_offset,
    std::uint8_t flags_13, std::uint32_t current_upper_handler_7a,
    PlayerAnimationVmState vm_state);

inline constexpr std::uint32_t kPlayerUpperAltPostureHandler = 0x00094F86U;
inline constexpr std::uint32_t kPlayerUpperMeleeEntryHandler = 0x000951F2U;
inline constexpr std::uint32_t kPlayerUpperMeleeTickHandler = 0x0009522EU;
inline constexpr std::uint32_t kPlayerUpperAttackTickHandler = 0x00095386U;
inline constexpr std::uint32_t kPlayerUpperSpecialFireEntryHandler = 0x000953EEU;
inline constexpr std::uint32_t kPlayerUpperSpecialFireTickHandler = 0x0009544AU;
inline constexpr std::uint32_t kPlayerUpperWeaponFireHandler = 0x0009550AU;

struct PlayerGrenadeSpecialThrowResult {
    bool carry{};
    bool rng_consumed{};
    P2RngState rng{};
};

// P1 0x095F88..0x095FCB: special grenade throw eligibility (character_state == 3,
// 1-in-8 RNG check, and global flag / slot check).
std::optional<PlayerGrenadeSpecialThrowResult> check_player_grenade_special_throw(
    std::uint8_t character_state, std::uint8_t byte_10f001,
    std::uint8_t slot_byte_10c348, P2RngState rng) noexcept;

struct PlayerUpperMeleeEntry {
    std::uint8_t flags_98{}, field_90{}, field_96{}, field_74{};
    std::size_t selected_table{};
    PlayerAnimationTrack secondary_track{};
    std::uint32_t upper_handler_7a{};
};

// P1 0x0951F2..0x09522D: upper melee entry clearing bit 5 of flags_98,
// toggling bit 1 (0x091994 / 0x0919D4), and arming 0x0009522E.
std::optional<PlayerUpperMeleeEntry> enter_player_upper_melee(
    std::span<const std::uint8_t> p1, std::uint8_t flags_98,
    std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerUpperMeleeTickResult {
    std::uint32_t filtered_input{};
    std::uint8_t flags_14{}, flags_98{}, latched_99{}, field_96{};
    bool sets_slot_mask_bit1{};
    std::uint32_t slot_mask_word_address{};
    std::uint32_t target_address{};
    std::uint32_t upper_handler_7a{};
    std::optional<PlayerSecondaryTrackStepResult> secondary_step;
};

// P1 0x09522E..0x095277: upper melee per-frame tick handling field_74 grenade/fire
// cancellation, slot-mask bit-1 signaling, secondary track step, and carry -> 0x00094F86.
std::optional<PlayerUpperMeleeTickResult> step_player_upper_melee_tick(
    std::span<const std::uint8_t> p2, std::uint8_t field_74, std::uint8_t field_96,
    std::uint16_t slot_6e, PlayerInputFilter input,
    PlayerSecondaryPositions positions, std::uint16_t x_offset, std::uint16_t y_offset,
    std::uint8_t flags_13, std::uint32_t current_upper_handler_7a,
    PlayerAnimationVmState vm_state);

struct PlayerUpperGrenadeEntry {
    std::uint8_t flags_98{}, field_96{}, field_90{}, field_74{}, latched_99{}, gate_9a{};
    bool special_throw{};
    bool rng_consumed{};
    P2RngState rng{};
    std::size_t selected_table{};
    PlayerAnimationTrack secondary_track{};
    std::uint32_t upper_handler_7a{};
};

// P1 0x095278..0x0952B7 (plus shared tail 0x095360..0x095385): upper grenade entry
// via 0x095F88 check, direct table 0x0920E4 (special) or 0x091A14 (normal), and 0x00095386.
std::optional<PlayerUpperGrenadeEntry> enter_player_upper_grenade(
    std::span<const std::uint8_t> p1, std::uint8_t flags_98, std::uint8_t field_90,
    std::uint8_t character_state, std::uint8_t latched_99, std::uint8_t gate_9a,
    std::uint8_t byte_10f001, std::uint8_t slot_byte_10c348, P2RngState rng,
    std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerUpperFireEntry {
    std::uint8_t flags_98{}, field_96{}, field_90{}, field_74{}, flags_14{}, latched_99{}, gate_9a{};
    std::optional<std::uint32_t> filtered_input;
    std::uint32_t target_address{};
    std::optional<std::size_t> selected_table;
    std::optional<PlayerAnimationTrack> secondary_track;
    std::optional<std::uint32_t> upper_handler_7a;
};

// P1 0x0952B8..0x095385: upper fire entry dispatching melee (0x000951F2),
// weapon fire (0x0009550A), special fire (0x000953EE), or standard fire
// (horiz 0x091D94 / up 0x091DD4 / down 0x091E14) and arming 0x00095386.
std::optional<PlayerUpperFireEntry> enter_player_upper_fire(
    std::span<const std::uint8_t> p1, std::uint8_t character_state, std::uint8_t weapon_id,
    PlayerInputFilter input, std::uint8_t field_90, std::uint8_t field_74,
    std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerUpperAttackTickResult {
    std::uint32_t filtered_input{};
    std::uint8_t flags_14{}, flags_98{}, latched_99{}, field_96{};
    bool sets_slot_mask_bit1{};
    std::uint32_t slot_mask_word_address{};
    std::uint32_t upper_handler_7a{};
    PlayerSecondaryTrackStepResult secondary_step;
};

// P1 0x095386..0x0953ED: upper attack tick buffering fire/grenade when field_74 != 0,
// flagging grounded slot mask bit 1 when field_74 == 0, stepping secondary track,
// and overriding with 0x00094F86 on carry.
std::optional<PlayerUpperAttackTickResult> step_player_upper_attack_tick(
    std::span<const std::uint8_t> p2, std::uint8_t field_74, std::uint8_t field_96,
    std::uint16_t slot_6e, PlayerInputFilter input,
    PlayerSecondaryPositions positions, std::uint16_t x_offset, std::uint16_t y_offset,
    std::uint8_t flags_13, std::uint32_t current_upper_handler_7a,
    PlayerAnimationVmState vm_state);

struct PlayerUpperSpecialFireEntry {
    std::uint32_t filtered_input{};
    std::uint8_t flags_14{}, flags_98{}, latched_99{}, gate_9a{}, field_74{}, field_90{};
    std::size_t selected_table{};
    PlayerAnimationTrack secondary_track{};
    std::uint32_t upper_handler_7a{};
};

// P1 0x0953EE..0x095449: special-fire upper entry (0x092114/0x092124/0x092134)
// initializing secondary track via 0x092B00 and arming 0x0009544A.
std::optional<PlayerUpperSpecialFireEntry> enter_player_upper_special_fire(
    std::span<const std::uint8_t> p1, PlayerInputFilter input, std::uint16_t character) noexcept;

struct PlayerUpperSpecialFireTickResult {
    std::uint32_t filtered_input{};
    std::uint8_t flags_14{}, flags_98{}, latched_99{}, field_96{}, field_90{};
    std::uint32_t target_address{};
    std::uint32_t upper_handler_7a{};
    std::optional<std::size_t> primary_reinit_table;
    std::optional<PlayerAnimationTrack> primary_track_reinit;
    std::optional<PlayerSecondaryTrackStepResult> secondary_step;
};

// P1 0x09544A..0x0954E5: special-fire per-frame tick handling grenade/fire early exit,
// aim changes re-initializing primary track via 0x092AE8, secondary track step,
// and carry -> 0x00094F86.
std::optional<PlayerUpperSpecialFireTickResult> step_player_upper_special_fire_tick(
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
    std::uint8_t field_74, std::uint8_t field_96, std::uint8_t field_90,
    std::uint16_t character, PlayerInputFilter input,
    PlayerSecondaryPositions positions, std::uint16_t x_offset, std::uint16_t y_offset,
    std::uint8_t flags_13, std::uint32_t current_upper_handler_7a,
    PlayerAnimationVmState vm_state);

inline constexpr std::size_t kPlayerUpperWeaponAnimTableList = 0x0954E6U;
inline constexpr std::uint32_t kPlayerUpperLaserFireEntryHandler = 0x00095576U;
inline constexpr std::uint32_t kPlayerUpperLaserFireTickHandler = 0x000955DAU;
inline constexpr std::uint32_t kPlayerUpperLaserImmediateStepAddress = 0x000955FCU;
inline constexpr std::uint32_t kPlayerUpperHmgFireEntryHandler = 0x00095610U;
inline constexpr std::uint32_t kPlayerUpperHmgFireTickHandler = 0x0009568EU;
inline constexpr std::uint32_t kPlayerUpperHmgImmediateStepAddress = 0x000956F0U;
inline constexpr std::uint32_t kPlayerUpperHmgSweepHorizToDownEntry = 0x0009571AU;
inline constexpr std::uint32_t kPlayerUpperHmgSweepHorizToUpEntry = 0x00095728U;
inline constexpr std::uint32_t kPlayerUpperHmgSweepUpToHorizEntry = 0x00095736U;
inline constexpr std::uint32_t kPlayerUpperHmgSweepDownToHorizEntry = 0x00095744U;
inline constexpr std::uint32_t kPlayerUpperHmgSweepTickHandler = 0x0009576EU;
inline constexpr std::uint32_t kPlayerUpperHmgSweepImmediateStepAddress = 0x0009577AU;

struct PlayerUpperWeaponFireDispatchResult {
    std::uint8_t flags_14{}, flags_98{}, latched_99{}, gate_9a{}, field_90{}, field_74{};
    std::optional<std::uint32_t> filtered_input;
    std::uint32_t target_address{};
    std::optional<std::size_t> selected_table;
    std::optional<PlayerAnimationTrack> secondary_track;
    std::optional<std::uint32_t> upper_handler_7a;
};

// P1 0x09550A..0x095575 using P1 0x0954E6..0x095509: dispatch weapon_id == 3
// (HMG 0x00095610), weapon_id == 4 (laser 0x00095576), or weapon_id 0..2 direct
// horizontal/up/down secondary tracks into shared tail 0x00095360 -> 0x00095386.
std::optional<PlayerUpperWeaponFireDispatchResult> enter_player_upper_weapon_fire(
    std::span<const std::uint8_t> p1, std::uint8_t weapon_id,
    PlayerInputFilter input, std::uint8_t field_90, std::uint8_t field_74,
    std::uint16_t character) noexcept;

struct PlayerUpperLaserFireEntry {
    std::uint8_t flags_14{}, flags_98{}, latched_99{}, gate_9a{}, field_96{}, field_90{}, field_74{};
    std::optional<std::uint32_t> filtered_input;
    std::uint32_t target_address{};
    std::optional<std::size_t> selected_table;
    std::optional<PlayerAnimationTrack> secondary_track;
    std::optional<std::uint32_t> upper_handler_7a;
};

// P1 0x095576..0x0955D9: laser-weapon upper entry (melee override on flags_98 bit 0,
// direct tables 0x091F54/0x091F64/0x091F74 via 0x092B00, arming 0x000955DA).
std::optional<PlayerUpperLaserFireEntry> enter_player_upper_laser_fire(
    std::span<const std::uint8_t> p1, PlayerInputFilter input,
    std::uint8_t field_96, std::uint8_t field_90, std::uint8_t field_74,
    std::uint16_t character) noexcept;

struct PlayerUpperLaserFireTickResult {
    std::uint32_t filtered_input{};
    std::uint8_t flags_14{}, flags_98{}, latched_99{};
    std::uint32_t target_address{};
    std::uint32_t upper_handler_7a{};
    std::optional<PlayerSecondaryTrackStepResult> secondary_step;
};

// P1 0x0955DA..0x09560F: laser upper fire tick checking grenade cancellation,
// field_74 != 0 latched-fire retrigger (0x00095576), secondary track step, and
// carry -> 0x00094F86.
std::optional<PlayerUpperLaserFireTickResult> step_player_upper_laser_fire_tick(
    std::span<const std::uint8_t> p2, std::uint8_t field_74, PlayerInputFilter input,
    PlayerSecondaryPositions positions, std::uint16_t x_offset, std::uint16_t y_offset,
    std::uint8_t flags_13, std::uint32_t current_upper_handler_7a,
    PlayerAnimationVmState vm_state);

struct PlayerUpperHmgFireEntry {
    std::uint8_t flags_14{}, flags_98{}, latched_99{}, gate_9a{}, field_96{}, field_74{};
    std::optional<std::uint32_t> filtered_input;
    std::uint32_t target_address{};
    std::optional<std::size_t> selected_table;
    std::optional<PlayerAnimationTrack> secondary_track;
    std::optional<std::uint32_t> upper_handler_7a;
};

// P1 0x095610..0x09568D: heavy machine gun upper entry dispatching melee, diagonal
// sweep transitions (0x09571A..0x095744) on aim change, or direct firing tables
// 0x091ED4/0x091EE4/0x091EF4 into 0x0009568E.
std::optional<PlayerUpperHmgFireEntry> enter_player_upper_hmg_fire(
    std::span<const std::uint8_t> p1, PlayerInputFilter input,
    std::uint8_t field_96, std::uint8_t field_90, std::uint8_t field_74,
    std::uint16_t character) noexcept;

struct PlayerUpperHmgFireTickResult {
    std::uint32_t filtered_input{};
    std::uint8_t flags_14{}, flags_98{}, latched_99{};
    std::uint32_t target_address{};
    std::uint32_t upper_handler_7a{};
    std::optional<PlayerSecondaryTrackStepResult> secondary_step;
};

// P1 0x09568E..0x095719: HMG firing tick handling live sweep transitions when
// field_74 == 0, grenade exit, latched fire retrigger when field_74 != 0, secondary
// track step, and carry -> 0x00095610 (latched fire) or 0x00094F86.
std::optional<PlayerUpperHmgFireTickResult> step_player_upper_hmg_fire_tick(
    std::span<const std::uint8_t> p2, std::uint8_t field_74, std::uint8_t field_90,
    PlayerInputFilter input, PlayerSecondaryPositions positions,
    std::uint16_t x_offset, std::uint16_t y_offset, std::uint8_t flags_13,
    std::uint32_t current_upper_handler_7a, PlayerAnimationVmState vm_state);

struct PlayerUpperHmgSweepEntry {
    std::uint8_t field_90{}, latched_99{}, gate_9a{};
    std::size_t selected_table{};
    PlayerAnimationTrack secondary_track{};
    std::uint32_t upper_handler_7a{};
    std::uint32_t target_address{};
};

// P1 0x09571A..0x09576D: 4 HMG diagonal sweep entry points (0x09571A/0x095728/
// 0x095736/0x095744) selecting tables 0x091F14/0x091F04/0x091F24/0x091F34 via 0x092B00.
std::optional<PlayerUpperHmgSweepEntry> enter_player_upper_hmg_sweep(
    std::span<const std::uint8_t> p1, std::uint32_t entry_address,
    std::uint8_t latched_99, std::uint8_t gate_9a, std::uint16_t character) noexcept;

struct PlayerUpperHmgSweepTickResult {
    std::uint32_t filtered_input{};
    std::optional<std::uint32_t> second_filtered_input;
    std::uint8_t flags_14{}, flags_98{}, latched_99{};
    std::uint32_t target_address{};
    std::uint32_t upper_handler_7a{};
    std::optional<PlayerSecondaryTrackStepResult> secondary_step;
};

// P1 0x09576E..0x09583B: HMG sweep tick handling grenade exit, secondary track step,
// and on carry either 0x00094F86 or a second input filter deciding next sweep / 0x0009550A.
std::optional<PlayerUpperHmgSweepTickResult> step_player_upper_hmg_sweep_tick(
    std::span<const std::uint8_t> p2, std::uint8_t field_90, PlayerInputFilter input,
    PlayerSecondaryPositions positions, std::uint16_t x_offset, std::uint16_t y_offset,
    std::uint8_t flags_13, std::uint32_t current_upper_handler_7a,
    PlayerAnimationVmState vm_state);

// --- Slice G: Vehicle ride / exit / eject-arc / leap-exit / drop-exit (P1 0x094804..0x094A1F) ---
inline constexpr std::uint32_t kPlayerVehicleRideEntryHandler = 0x00094804U;
inline constexpr std::uint32_t kPlayerVehicleRideTickHandler = 0x0009482EU;
inline constexpr std::uint32_t kPlayerVehicleExitDispatchHandler = 0x00094898U;
inline constexpr std::uint32_t kPlayerVehicleEjectArcEntryHandler = 0x000948FAU;
inline constexpr std::uint32_t kPlayerVehicleEjectArcTickHandler = 0x0009493AU;
inline constexpr std::uint32_t kPlayerVehicleEjectArcFinishHandler = 0x00094996U;
inline constexpr std::uint32_t kPlayerVehicleEjectArcFinishContinue = 0x00092F4AU;
inline constexpr std::uint32_t kPlayerVehicleEjectSpawnHandler = 0x00096012U;
inline constexpr std::uint32_t kPlayerVehicleLeapExitEntryHandler = 0x000949B4U;
inline constexpr std::uint32_t kPlayerVehicleLeapExitTickHandler = 0x000949D2U;
inline constexpr std::uint32_t kPlayerVehicleDropExitEntryHandler = 0x00094A0CU;

struct PlayerVehicleRideEntry {
    std::uint8_t field_9c{}, field_79{}, field_78{}, flags_13{};
    std::uint32_t field_50{};
    PlayerUpperStateReset upper_reset{};
    std::uint32_t handler{};
};

// P1 0x094804..0x09482D: vehicle-ride entry clearing fields, resetting upper state, and arming 0x09482E.
PlayerVehicleRideEntry enter_player_vehicle_ride(std::uint8_t flags_13) noexcept;

struct PlayerVehicleRideTickResult {
    bool calls_0d3e60{};
    bool calls_0d4320{};
    std::uint8_t flags_98{};
    std::optional<std::uint32_t> slot_mask_word_address;
    std::uint16_t slot_mask_or_value{};
    std::uint32_t target_address{};
};

// P1 0x09482E..0x094897: vehicle-ride frame tick dispatching 0x094A30, eject-arc 0x0948FA, or leap-exit 0x0949B4.
PlayerVehicleRideTickResult step_player_vehicle_ride_frame(
    std::uint16_t slot_6e, std::uint8_t flags_13, std::uint8_t flags_98,
    bool helper_08f14c_carry, std::uint8_t helper_0d4320_state) noexcept;

struct PlayerVehicleExitDispatchResult {
    bool calls_0d3ebc{};
    bool calls_08f14c{};
    std::uint8_t flags_13{}, flags_14{}, flags_98{}, field_58{};
    std::uint32_t target_address{};
};

// P1 0x094898..0x0948F9: vehicle-exit mode dispatcher (modes 0..5 + default).
PlayerVehicleExitDispatchResult dispatch_player_vehicle_exit(
    std::uint8_t flags_13, std::uint8_t flags_14, std::uint8_t flags_98,
    std::uint8_t field_58, std::uint8_t exit_mode_d0, std::uint8_t cause_d1,
    bool helper_08f14c_carry) noexcept;

struct PlayerVehicleEjectArcEntry {
    std::uint16_t field_64{}, field_1e{};
    std::uint8_t palette_slot_arg{};
    std::uint16_t palette_id_arg{};
    PlayerAnimationTrack track{};
    std::uint32_t field_30{}, field_34{}, field_7e_long{};
    std::uint32_t handler{};
};

// P1 0x0948FA..0x094939: vehicle eject-arc entry setting palette args, direct primary anim 0x091FF4, and initial arc velocities.
std::optional<PlayerVehicleEjectArcEntry> enter_player_vehicle_eject_arc(
    std::span<const std::uint8_t> p1, std::uint8_t field_19, std::uint16_t character) noexcept;

struct PlayerVehicleEjectArcTickResult {
    bool calls_0d3dd8{};
    bool runs_airborne_collision{};
    std::uint32_t field_7e_long{};
    std::uint32_t field_34{};
    PlayerAnimationVmStepResult vm;
    std::uint32_t next_handler{};
    std::uint16_t timer_82{};
    std::uint32_t post_frame_target{};
};

// P1 0x09493A..0x094995: vehicle eject-arc tick easing field_7e_long/field_34, stepping VM, checking apex/ground to 0x094996.
std::optional<PlayerVehicleEjectArcTickResult> step_player_vehicle_eject_arc_frame(
    std::span<const std::uint8_t> p2, std::uint32_t field_34, std::uint32_t field_7e_long,
    std::uint8_t post_collision_flags_13, std::uint16_t timer_82,
    std::uint32_t current_handler, PlayerAnimationVmState vm_state);

struct PlayerVehicleEjectArcFinishResult {
    std::uint32_t alloc_handler_arg{};
    std::uint16_t alloc_type_arg{};
    std::uint16_t timer_82{};
    bool timer_82_written{};
    std::uint32_t target_address{};
};

// P1 0x094996..0x0949B3: vehicle eject-arc finish allocating 0x00096012 (type 0x1D) -> 0x094074 (no carry) or timer=0x5A + 0x092F4A.
PlayerVehicleEjectArcFinishResult finish_player_vehicle_eject_arc(
    std::uint16_t timer_82, bool alloc_carry) noexcept;

struct PlayerVehicleLeapExitEntry {
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint32_t field_30{}, field_34{};
    std::uint32_t handler{};
};

// P1 0x0949B4..0x0949D1: vehicle leap-exit entry selecting 0x091694, resetting upper state, and arming 0x0949D2.
std::optional<PlayerVehicleLeapExitEntry> enter_player_vehicle_leap_exit(
    std::span<const std::uint8_t> p1, std::uint8_t group, std::uint16_t character) noexcept;

struct PlayerVehicleLeapExitTickResult {
    std::optional<std::uint32_t> slot_mask_word_address;
    std::uint16_t slot_mask_or_value{};
    bool calls_0d3dd8{};
    std::uint16_t timer_82{};
    std::uint32_t target_address{};
};

// P1 0x0949D2..0x094A0B: vehicle leap-exit tick setting slot mask bits 2/3 when 0x08F14C carries, timer |= 0x1E, and branching to 0x093FEA.
PlayerVehicleLeapExitTickResult step_player_vehicle_leap_exit_frame(
    std::uint16_t slot_6e, std::uint16_t timer_82, bool helper_08f14c_carry) noexcept;

struct PlayerVehicleDropExitEntry {
    std::uint32_t field_30{}, field_34{};
    std::uint32_t target_address{};
};

// P1 0x094A0C..0x094A1F: vehicle drop-exit setting field_30=0, field_34=0x00020000 and branching to 0x094074.
PlayerVehicleDropExitEntry enter_player_vehicle_drop_exit() noexcept;

// --- Slice G: Upper hit sound, HMG jitter/spawner, and Laser muzzle tables/spawner (P1 0x0958DA..0x095BAF) ---
inline constexpr std::uint32_t kPlayerHmgBulletHandler = 0x000048BAU;
inline constexpr std::uint32_t kPlayerHmgBulletPool = 0x001013ECU;
inline constexpr std::uint32_t kPlayerProjectilePlaceTail = 0x0009A2C4U;
inline constexpr std::size_t kPlayerLaserMuzzleCrouchTable = 0x095A9AU;
inline constexpr std::size_t kPlayerLaserMuzzleUpTable = 0x095ABAU;
inline constexpr std::size_t kPlayerLaserMuzzleDownTable = 0x095ADAU;
inline constexpr std::size_t kPlayerLaserMuzzleStraightTable = 0x095AFAU;

struct PlayerUpperHitSoundResult {
    bool preserves_field_3c_40{};
    std::optional<std::uint16_t> sound_id;
};

// P1 0x0958DA..0x09593F: upper-body hit sound dispatch (d0==5 & word[a0+8]==2 -> 0x10FB, else 0x10F9; d0==4 -> 0x1069).
PlayerUpperHitSoundResult dispatch_player_upper_hit_sound(
    std::uint8_t helper_077f98_d0, std::uint16_t target_word_8) noexcept;

// P1 0x095940..0x095953: HMG 3-shot cyclic angle jitter ((field_93 % 3) - 1) * 2 -> -2, 0, +2.
std::int16_t compute_player_hmg_angle_jitter(std::uint8_t shot_counter_93) noexcept;

struct PlayerHmgShotSpawnPlan {
    std::uint16_t initial_angle_word{};
    std::uint16_t ammo_slot_arg{};
    std::uint16_t ammo_weapon_arg{};
    bool spawned{};
    std::uint32_t alloc_handler{};
    std::uint16_t alloc_type{};
    std::uint32_t alloc_pool{};
    std::uint8_t child_field_5b{};
    std::uint8_t shot_counter_93{};
    std::uint8_t bullet_angle_6c{};
    std::uint32_t polar_speed_arg{};
    std::uint16_t polar_angle_arg{};
    std::int16_t offset_x_d2{};
    std::int16_t offset_y_d3{};
    std::uint32_t tail_target{};
};

// P1 0x095954..0x095A99: HMG 20 angle-entry thunks + ammo check (weapon 3) + bullet spawn + mirror + crouch/aim muzzle offset.
std::optional<PlayerHmgShotSpawnPlan> plan_player_hmg_shot_spawn(
    std::uint32_t entry_address, std::uint16_t slot_6e, std::uint8_t flags_13,
    std::uint8_t field_5b, std::uint8_t field_8e, std::uint8_t shot_counter_93,
    std::int16_t secondary_x_70, std::int16_t secondary_y_72,
    bool ammo_consume_carry, std::uint32_t polar_x_16_16, std::uint32_t polar_y_16_16) noexcept;

struct PlayerLaserShotSpawnPlan {
    bool consumes_ammo{};
    std::uint16_t ammo_slot_arg{};
    std::uint16_t ammo_weapon_arg{};
    std::uint16_t setup_00850a_slot{};
    std::int16_t setup_00850a_dir{};
    std::uint16_t setup_00850a_type{};
    std::uint8_t out_field_90{};
    std::size_t selected_table{};
    std::int16_t offset_x_d0{};
    std::int16_t offset_y_d1{};
    std::uint16_t spawn_0084d2_slot{};
    std::int16_t spawn_0084d2_dir{};
};

// P1 0x095B1A..0x095BAF using P1 0x095A9A..0x095B19: laser ammo tick (even index), 0x00850A setup,
// 4-table muzzle offset lookup (crouch/straight/up/down), and 0x0084D2 segment spawn args.
std::optional<PlayerLaserShotSpawnPlan> plan_player_laser_shot_spawn(
    std::span<const std::uint8_t> p1, std::uint16_t frame_index, std::uint16_t slot_6e,
    std::uint8_t field_8e, std::uint8_t field_90,
    std::int16_t secondary_x_70, std::int16_t secondary_y_72) noexcept;

// --- Slice H: Player weapon shot dispatch, shared placement, handgun/HMG/laser/shotgun/rocket/flame/grenade spawners ---
inline constexpr std::uint32_t kPlayerWeaponShotDispatchHandler = 0x00095BB0U;
inline constexpr std::uint32_t kPlayerHmgCrouchShotSpawnHandler = 0x00095BE8U;
inline constexpr std::uint32_t kPlayerLaserAltShotSpawnHandler = 0x00095C30U;
inline constexpr std::size_t kPlayerWeaponMuzzleOffsetTable = 0x095CB2U;
inline constexpr std::size_t kPlayerWeaponMuzzleCrouchRow = 0x095CE2U;
inline constexpr std::uint32_t kPlayerHandgunShotSpawnHandler = 0x00095CF2U;
inline constexpr std::uint32_t kPlayerProjectilePlacementHandler = 0x00095D30U;
inline constexpr std::uint32_t kPlayerRocketShotSpawnHandler = 0x00095DB2U;
inline constexpr std::uint32_t kPlayerShotgunShotSpawnHandler = 0x00095E02U;
inline constexpr std::uint32_t kPlayerFlameShotSpawnHandler = 0x00095E2EU;
inline constexpr std::uint32_t kPlayerGrenadeThrowSpawnHandler = 0x00095E5AU;
inline constexpr std::uint32_t kPlayerSpecialGrenadeThrowSpawnHandler = 0x00095FCEU;

inline constexpr std::uint32_t kPlayerHmgCrouchBulletHandler = 0x00004846U;
inline constexpr std::uint32_t kPlayerHandgunFatBulletHandler = 0x0000480AU;
inline constexpr std::uint32_t kPlayerHandgunNormalBulletHandler = 0x000048F4U;
inline constexpr std::uint32_t kPlayerRocketFatBulletHandler = 0x0004D4E4U;
inline constexpr std::uint32_t kPlayerRocketNormalBulletHandler = 0x0004D29CU;
inline constexpr std::uint32_t kPlayerShotgunBulletHandler = 0x0004D8E4U;
inline constexpr std::uint32_t kPlayerFlameBulletHandler = 0x0004DE32U;
inline constexpr std::uint32_t kPlayerFirebombCrouchHandler = 0x00004D94U;
inline constexpr std::uint32_t kPlayerFirebombStandHandler = 0x00004DCAU;
inline constexpr std::uint32_t kPlayerFirebombFatCrouchHandler = 0x00004D28U;
inline constexpr std::uint32_t kPlayerFirebombFatStandHandler = 0x00004D5EU;
inline constexpr std::uint32_t kPlayerGrenadeCrouchHandler = 0x000088F8U;
inline constexpr std::uint32_t kPlayerGrenadeStandHandler = 0x000088E2U;
inline constexpr std::uint32_t kPlayerSpecialGrenadeHandler = 0x00004CDAU;

struct PlayerWeaponShotDispatchResult {
    std::uint32_t weapon_byte_address{};
    std::uint32_t target_address{};
};

// P1 0x095BB0..0x095BE7: dispatch player weapon shot handler from weapon_id byte at 0x10C346 + slot_6e.
PlayerWeaponShotDispatchResult dispatch_player_weapon_shot(
    std::uint16_t slot_6e, std::uint8_t weapon_id) noexcept;

struct PlayerProjectilePlacementPlan {
    bool calls_002f9c{};
    std::size_t table_offset{};
    std::uint8_t child_angle_6c{};
    std::uint16_t child_slot_6e{};
    std::uint8_t child_field_5b{};
    std::int16_t offset_x_d2{};
    std::int16_t offset_y_d3{};
    std::uint32_t tail_target{};
};

// P1 0x095D30..0x095DB1 using P1 0x095CB2..0x095CF1: shared projectile placement, aim angle (0xC0/0x00/0x40),
// facing-left mirror (neg dx, 0x80 - angle), child field copy, and tail jump to 0x09A2C4.
std::optional<PlayerProjectilePlacementPlan> plan_player_projectile_placement(
    std::span<const std::uint8_t> p1, std::uint16_t slot_6e, std::uint8_t flags_13,
    std::uint8_t field_5b, std::uint8_t field_8e, std::uint8_t field_90,
    std::uint8_t character_state_91, std::int16_t secondary_x_70,
    std::int16_t secondary_y_72) noexcept;

struct PlayerHmgCrouchShotSpawnPlan {
    std::uint16_t ammo_slot_arg{};
    std::uint16_t ammo_weapon_arg{};
    std::uint32_t alloc_handler{};
    std::uint16_t alloc_type{};
    std::uint32_t alloc_pool{};
    std::uint8_t next_shot_counter_93{};
    PlayerProjectilePlacementPlan placement{};
    std::uint8_t final_angle_6c{};
};

// P1 0x095BE8..0x095C2F: HMG crouch/single shot spawner (weapon 3, 0x00004846, increments field_93,
// places via 0x095D30, then applies ((next_field_93 % 3) - 1) * 3 jitter to child angle_6c).
std::optional<PlayerHmgCrouchShotSpawnPlan> plan_player_hmg_crouch_shot_spawn(
    std::span<const std::uint8_t> p1, std::uint16_t slot_6e, std::uint8_t flags_13,
    std::uint8_t field_5b, std::uint8_t field_8e, std::uint8_t field_90,
    std::uint8_t character_state_91, std::uint8_t shot_counter_93,
    std::int16_t secondary_x_70, std::int16_t secondary_y_72) noexcept;

struct PlayerLaserAltShotSpawnPlan {
    std::uint16_t ammo_slot_arg{};
    std::uint16_t ammo_weapon_arg{};
    std::uint16_t setup_00850a_slot{};
    std::int16_t setup_00850a_dir{};
    std::uint16_t setup_00850a_type{};
    std::size_t table_offset{};
    std::int16_t offset_x_d0{};
    std::int16_t offset_y_d1{};
    std::uint16_t spawn_0084d2_slot{};
    std::int16_t spawn_0084d2_dir{};
};

// P1 0x095C30..0x095CB1 using P1 0x095CB2..0x095CF1: alternate/crouch laser shot spawner.
std::optional<PlayerLaserAltShotSpawnPlan> plan_player_laser_alt_shot_spawn(
    std::span<const std::uint8_t> p1, std::uint16_t slot_6e, std::uint8_t field_8e,
    std::uint8_t field_90, std::uint8_t character_state_91,
    std::int16_t secondary_x_70, std::int16_t secondary_y_72) noexcept;

struct PlayerHandgunShotSpawnPlan {
    std::uint32_t alloc_handler{};
    std::uint16_t alloc_type{};
    std::uint32_t alloc_pool{};
    std::uint8_t next_shot_counter_93{};
    PlayerProjectilePlacementPlan placement{};
};

// P1 0x095CF2..0x095D2F: handgun shot spawner (0x0000480A fat vs 0x000048F4 normal) flowing into 0x095D30.
std::optional<PlayerHandgunShotSpawnPlan> plan_player_handgun_shot_spawn(
    std::span<const std::uint8_t> p1, std::uint16_t slot_6e, std::uint8_t flags_13,
    std::uint8_t field_5b, std::uint8_t field_8e, std::uint8_t field_90,
    std::uint8_t character_state_91, std::uint8_t shot_counter_93,
    std::int16_t secondary_x_70, std::int16_t secondary_y_72) noexcept;

struct PlayerAmmoWeaponShotSpawnPlan {
    std::uint16_t ammo_slot_arg{};
    std::uint16_t ammo_weapon_arg{};
    bool spawned{};
    std::uint32_t alloc_handler{};
    std::uint16_t alloc_type{};
    std::uint32_t alloc_pool{};
    std::optional<PlayerProjectilePlacementPlan> placement;
};

// P1 0x095DB2..0x095E01: rocket launcher shot spawner (weapon 1, 0x0004D4E4 fat vs 0x0004D29C normal -> 0x095D30).
std::optional<PlayerAmmoWeaponShotSpawnPlan> plan_player_rocket_shot_spawn(
    std::span<const std::uint8_t> p1, std::uint16_t slot_6e, std::uint8_t flags_13,
    std::uint8_t field_5b, std::uint8_t field_8e, std::uint8_t field_90,
    std::uint8_t character_state_91, std::int16_t secondary_x_70,
    std::int16_t secondary_y_72, bool ammo_consume_carry) noexcept;

// P1 0x095E02..0x095E2D: shotgun shot spawner (weapon 0, 0x0004D8E4 -> 0x095D30).
std::optional<PlayerAmmoWeaponShotSpawnPlan> plan_player_shotgun_shot_spawn(
    std::span<const std::uint8_t> p1, std::uint16_t slot_6e, std::uint8_t flags_13,
    std::uint8_t field_5b, std::uint8_t field_8e, std::uint8_t field_90,
    std::uint8_t character_state_91, std::int16_t secondary_x_70,
    std::int16_t secondary_y_72, bool ammo_consume_carry) noexcept;

// P1 0x095E2E..0x095E59: flame shot spawner (weapon 2, 0x0004DE32 -> 0x095D30).
std::optional<PlayerAmmoWeaponShotSpawnPlan> plan_player_flame_shot_spawn(
    std::span<const std::uint8_t> p1, std::uint16_t slot_6e, std::uint8_t flags_13,
    std::uint8_t field_5b, std::uint8_t field_8e, std::uint8_t field_90,
    std::uint8_t character_state_91, std::int16_t secondary_x_70,
    std::int16_t secondary_y_72, bool ammo_consume_carry) noexcept;

struct PlayerGrenadeThrowSpawnPlan {
    bool infinite_grenades{};
    bool spawned{};
    std::uint8_t out_grenade_count{};
    std::uint32_t alloc_handler{};
    std::uint16_t alloc_type{};
    std::uint32_t alloc_pool{};
    std::uint16_t child_slot_6c{};
    std::optional<std::uint16_t> child_character_6e;
    std::uint8_t child_field_5b{};
    bool calls_002f9c{};
    std::int16_t offset_x_d2{};
    std::int16_t offset_y_d3{};
    std::uint32_t tail_target{};
};

// P1 0x095E5A..0x095F87: player grenade / firebomb throw spawner with 0x10F001 bit-2 infinite check,
// count decrement at 0x10C348 + slot_6e, type select at 0x10C34A + slot_6e, and tail 0x09A2C4.
PlayerGrenadeThrowSpawnPlan plan_player_grenade_throw_spawn(
    std::uint16_t slot_6e, std::uint8_t byte_10f001, std::uint8_t grenade_count,
    std::uint8_t grenade_type, std::uint8_t field_5b, std::uint8_t field_8e,
    std::uint8_t character_state_91, std::int16_t secondary_x_70,
    std::int16_t secondary_y_72) noexcept;

// P1 0x095FCE..0x096011: special grenade/stone throw spawner (0x00004CDA, copies character_id_6c -> child+0x6E)
// branching into the shared grenade placement tail at 0x095F48..0x095F87.
PlayerGrenadeThrowSpawnPlan plan_player_special_grenade_throw_spawn(
    std::uint16_t slot_6e, std::uint16_t character_id_6c, std::uint8_t byte_10f001,
    std::uint8_t grenade_count, std::uint8_t field_5b, std::uint8_t field_8e,
    std::int16_t secondary_x_70, std::int16_t secondary_y_72) noexcept;

// --- Slice I: Weapon ammo/reset utilities (P1 0x0928E2..0x092A47) + Canopy & Fio glasses (P1 0x096012..0x096277) ---
inline constexpr std::uint32_t kPlayerWeaponAmmoConsumeHandler = 0x000928E2U;
inline constexpr std::uint32_t kPlayerWeaponShotSlotReleaseHandler = 0x0009295CU;
inline constexpr std::uint32_t kPlayerResetAllWeaponsStateHandler = 0x00092980U;
inline constexpr std::uint32_t kPlayerWeaponSpawnResetHandler = 0x000929F2U;
inline constexpr std::uint32_t kPlayerWeaponClearToHandgunHandler = 0x00092A28U;

inline constexpr std::uint32_t kPlayerCanopyEntryAHandler = 0x00096012U;
inline constexpr std::uint32_t kPlayerCanopyEntryBHandler = 0x00096026U;
inline constexpr std::uint32_t kPlayerCanopyTickHandler = 0x00096068U;
inline constexpr std::uint32_t kPlayerCanopyDetachEntryHandler = 0x000960D0U;
inline constexpr std::uint32_t kPlayerCanopyDetachTickHandler = 0x000960FAU;
inline constexpr std::uint32_t kPlayerCanopyFoldEntryHandler = 0x00096112U;
inline constexpr std::uint32_t kPlayerCanopyFoldTickHandler = 0x00096128U;
inline constexpr std::uint32_t kPlayerFioGlassesSpawnHandler = 0x00096150U;
inline constexpr std::uint32_t kPlayerFioGlassesEntryHandler = 0x0009618CU;
inline constexpr std::uint32_t kPlayerFioGlassesTickHandler = 0x000961E2U;

struct PlayerWeaponAmmoConsumeResult {
    bool carry{};
    std::uint16_t slot{};
    std::uint16_t out_ammo_word{};
    std::uint8_t out_active_shots{};
};

// P1 0x0928E2..0x09295B: consume weapon ammo (infinite bit 3 at 0x10F001, 0xFFFF sentinel) and active-shot cap.
PlayerWeaponAmmoConsumeResult consume_player_weapon_ammo(
    std::uint16_t slot_6e, std::uint8_t requested_weapon, std::uint8_t equipped_weapon,
    std::uint8_t byte_10f001, std::uint16_t ammo_word,
    std::uint8_t active_shots, std::uint8_t max_shots) noexcept;

struct PlayerWeaponShotSlotReleaseResult {
    std::uint8_t out_active_shots{};
    bool decremented{};
};

// P1 0x09295C..0x09297F: decrement active shot count when slot < 2 (else trap #15 -> nullopt) and weapon matches.
std::optional<PlayerWeaponShotSlotReleaseResult> release_player_weapon_shot_slot(
    std::uint16_t slot_6e, std::uint8_t weapon_id,
    std::uint8_t equipped_weapon, std::uint8_t active_shots) noexcept;

struct PlayerPerActorWeaponResetPlan {
    std::uint32_t actor_address{};
    std::uint8_t field_91{}, field_92{}, field_93{}, flags_98{};
    std::uint32_t grenade_count_address{};
    std::uint8_t grenade_count{};
    std::uint32_t grenade_type_address{};
    std::uint8_t grenade_type{};
    std::uint32_t extra_word_address{};
    std::uint16_t extra_word{};
    std::uint32_t helper_09280e_target{};
    std::uint32_t tail_0d3e1c_target{};
};

struct PlayerResetAllWeaponsStatePlan {
    bool clears_0x10c340_word{};
    bool clears_0x10c342_word{};
    std::optional<PlayerPerActorWeaponResetPlan> p1_reset;
    std::optional<PlayerPerActorWeaponResetPlan> p2_reset;
};

// P1 0x0929B2..0x0929F1: plan the per-actor portion without the preceding global reset.
PlayerPerActorWeaponResetPlan plan_player_per_actor_weapon_reset(std::uint32_t actor, std::uint16_t slot) noexcept;

// Apply only the stores before 0x09280E; both following calls remain external.
std::optional<PlayerPerActorWeaponResetPlan> reset_player_weapons_in_work_ram(CartridgeRam& ram, std::uint32_t actor) noexcept;

// P1 0x092980..0x0929F1: global weapon counter clear + per-active-player reset on 0x101494 / 0x10153C.
PlayerResetAllWeaponsStatePlan plan_player_reset_all_weapons_state(
    bool p1_alive, std::uint16_t p1_slot, bool p2_alive, std::uint16_t p2_slot) noexcept;

struct PlayerWeaponSpawnResetPlan {
    std::uint8_t field_9c{};
    std::uint32_t active_shots_address{};
    std::uint32_t aux_byte_address{};
    bool resets_to_handgun{};
    std::uint32_t weapon_address{};
    std::uint8_t weapon_byte{};
    std::uint32_t ammo_address{};
    std::uint16_t ammo_word{};
};

// P1 0x0929F2..0x092A27: clear field_9c and shot counters; reset weapon/ammo to 0xFF/0xFFFF when character_state_91 == 0.
PlayerWeaponSpawnResetPlan plan_player_weapon_spawn_reset(
    std::uint16_t slot_6e, std::uint8_t character_state_91) noexcept;

struct PlayerInitialSpawnReset {
    PlayerWeaponSpawnResetPlan weapon;
    std::uint8_t flags_13, flags_14;
    std::uint32_t next_call;
};

// P1 0x092C38..0x092C4D and 0x0929F2..0x092A27; stop before calling 0x0023BA.
std::optional<PlayerInitialSpawnReset> reset_player_initial_spawn_in_work_ram(CartridgeRam& ram,
    std::uint32_t actor) noexcept;

// P1 0x092C4E..0x092C5F; the original then falls through to 0x092C60.
std::optional<std::uint32_t> finish_player_initial_entry_in_work_ram(CartridgeRam& ram, std::uint32_t actor) noexcept;

struct PlayerInitialWaitGate {
    bool calls_098c3a, calls_08617c;
    std::optional<std::uint32_t> continuation;
};

// P1 0x092C60..0x092C79; carry is required only when the first helper is called.
std::optional<PlayerInitialWaitGate> plan_player_initial_wait_gate(std::uint8_t global_10c312,
    std::optional<bool> helper_carry) noexcept;

struct PlayerInitialPaletteHandoffs {
    std::uint32_t table_address, call_address;
    std::array<std::uint16_t,3> palette_words;
    std::uint8_t d1_low_byte;
};

// P1 0x092C7A..0x092D17; each character snapshot is read after the preceding call.
std::optional<PlayerInitialPaletteHandoffs> plan_player_initial_palette_handoffs(std::span<const std::uint8_t> p1,
    std::uint8_t state_91, std::array<std::uint16_t,3> character_snapshots) noexcept;

struct PlayerInitialPaletteCopyHandoff {
    std::uint32_t upload_call, next_call, d0;
    std::uint16_t d1_low_word, d2_low_word;
    std::uint8_t field_12;
};

// P1 0x092D18..0x092D37; field_17 is sampled after the upload call.
PlayerInitialPaletteCopyHandoff plan_player_initial_palette_copy(std::uint8_t field_18_before_upload,
    std::uint8_t field_17_after_upload) noexcept;

struct PlayerInitialSetupHandoffs {
    std::array<std::uint32_t,4> calls;
    std::array<std::uint16_t,2> slot_words;
    std::uint8_t flags_14_before_calls, field_9c_after_call;
    std::uint32_t continuation;
};

// P1 0x092D38..0x092D5F; snapshots and return byte are supplied across call boundaries.
PlayerInitialSetupHandoffs plan_player_initial_setup_handoffs(std::uint8_t flags_14,
    std::uint16_t slot_before_849c, std::uint16_t slot_before_8fe56, std::uint8_t result_8fe56) noexcept;

struct PlayerWeaponClearToHandgunPlan {
    std::uint8_t field_93{}, field_92{};
    std::uint32_t weapon_address{};
    std::uint8_t weapon_byte{};
    std::uint32_t ammo_address{};
    std::uint16_t ammo_word{};
};

// P1 0x092A28..0x092A47: clear field_93/field_92 and reset weapon/ammo slot to 0xFF/0xFFFF.
PlayerWeaponClearToHandgunPlan plan_player_weapon_clear_to_handgun(std::uint16_t slot_6e) noexcept;

struct PlayerCanopyEntry {
    PlayerAnimationTrack track{};
    std::uint32_t field_30{}, field_34{};
    bool calls_003076{};
    std::uint16_t palette_id_arg{};
    std::uint8_t palette_flag_arg{};
    std::uint32_t handler{};
};

// P1 0x096012..0x096067: eject canopy entry (0x096012 -> 0x002F1F7A, 0x096026 -> 0x002F2024).
std::optional<PlayerCanopyEntry> enter_player_canopy(std::uint32_t entry_address) noexcept;

struct PlayerCanopyTickResult {
    std::uint32_t target_address{};
    std::optional<std::uint16_t> field_28;
    std::optional<std::uint16_t> field_1e;
    bool calls_002f46{};
    std::optional<PlayerAnimationVmStepResult> self_vm;
    std::optional<PlayerAnimationVmStepResult> parent_vm;
    std::optional<std::uint32_t> invoked_parent_upper_handler;
};

// P1 0x096068..0x0960CF: canopy tick checking parent alive/death, field_5f (2 -> detach, 1 -> fold), and stepping both VMs.
std::optional<PlayerCanopyTickResult> step_player_canopy_frame(
    std::span<const std::uint8_t> p2, bool parent_alive, std::uint8_t parent_flags_14,
    std::uint8_t flags_13, std::uint8_t parent_field_5f, std::uint16_t parent_field_1e,
    std::uint32_t parent_upper_handler_7a, PlayerAnimationVmState self_vm,
    PlayerAnimationVmState parent_vm);

struct PlayerCanopyDetachEntry {
    std::uint8_t flags_14{};
    PlayerAnimationTrack track{};
    bool calls_00305a{};
    std::uint32_t field_34{};
    std::uint32_t handler{};
};

// P1 0x0960D0..0x0960F9: canopy detach entry (flags_14 |= 8, anim 0x002F20CA, 0x00305A, vy = 0, handler 0x0960FA).
PlayerCanopyDetachEntry enter_player_canopy_detach(std::uint8_t flags_14) noexcept;

struct PlayerCanopySimpleTickResult {
    bool calls_002faa{};
    std::optional<std::uint16_t> field_1e;
    bool calls_002f46{};
    PlayerAnimationVmStepResult vm;
    bool destroys_object{};
    std::uint32_t target_address{};
};

// P1 0x0960FA..0x096111: canopy detach tick stepping 0x002F46 + VM -> destroy (0x0023B0) on carry.
std::optional<PlayerCanopySimpleTickResult> step_player_canopy_detach_frame(
    std::span<const std::uint8_t> p2, PlayerAnimationVmState vm_state);

struct PlayerCanopyFoldEntry {
    PlayerAnimationTrack track{};
    std::uint32_t handler{};
};

// P1 0x096112..0x096127: canopy fold entry (anim 0x002F2112, handler 0x096128).
PlayerCanopyFoldEntry enter_player_canopy_fold() noexcept;

// P1 0x096128..0x09614F: canopy fold tick (0x002FAA, field_1e = parent_1e - 1, 0x002F46 + VM -> 0x0023B0 on carry).
std::optional<PlayerCanopySimpleTickResult> step_player_canopy_fold_frame(
    std::span<const std::uint8_t> p2, std::uint16_t parent_field_1e, PlayerAnimationVmState vm_state);

struct PlayerFioGlassesSpawnPlan {
    bool spawned{};
    std::uint32_t alloc_handler{};
    std::uint16_t alloc_type{};
    std::int16_t offset_x{};
    std::int16_t offset_y{};
    bool calls_002ffa{};
    bool calls_002f9c{};
};

// P1 0x096150..0x09618B: Fio (character_id == 3) dropped glasses spawner (0x09618C type 0x2C at +/-8, +32).
PlayerFioGlassesSpawnPlan plan_player_fio_glasses_spawn(
    std::uint16_t character_id_6c, std::uint8_t flags_13) noexcept;

struct PlayerFioGlassesEntry {
    std::uint8_t flags_13{};
    std::uint16_t field_64{}, field_1e{};
    PlayerAnimationTrack track{};
    std::uint16_t palette_id_arg{};
    std::uint8_t palette_flag_arg{};
    std::uint32_t field_30{}, field_34{};
    std::uint32_t handler{};
};

// P1 0x09618C..0x0961E1: Fio glasses entry (anim 0x002F21C8 speed 0, pal 5, vx = parent_vx +/- 0x10000, vy = parent_vy).
PlayerFioGlassesEntry enter_player_fio_glasses(
    std::uint8_t flags_13, std::uint32_t parent_field_30, std::uint32_t parent_field_34) noexcept;

struct PlayerFioGlassesTickResult {
    std::uint32_t field_30{}, field_34{};
    bool runs_airborne_collision_099d6a{};
    PlayerAnimationVmStepResult vm;
    std::uint16_t field_7e{};
    std::uint8_t flags_14{};
    bool destroys_object{};
    std::uint32_t target_address{};
};

// P1 0x0961E2..0x096277: Fio glasses physics tick (drag, gravity, grounded speed easing, VM carry blink/despawn, y < 0x100 despawn).
std::optional<PlayerFioGlassesTickResult> step_player_fio_glasses_frame(
    std::span<const std::uint8_t> p2, std::uint32_t field_30, std::uint32_t field_34,
    std::uint8_t flags_13, std::uint8_t flags_14, std::uint16_t field_7e,
    std::uint16_t post_collision_actor_y_40, PlayerAnimationVmState vm_state);

// --- Slice J: Mummy-state movement, jump, fall, landing & crouch state machine (P1 0x093330..0x093735) ---
inline constexpr std::uint32_t kPlayerMummyStandupHandler = 0x00093248U;
inline constexpr std::uint32_t kPlayerMummyIdleEntryHandler = 0x0009327AU;
inline constexpr std::uint32_t kPlayerMummyWalkTurnHandler = 0x000932EAU;
inline constexpr std::uint32_t kPlayerMummyWalkEntryHandler = 0x00093330U;
inline constexpr std::uint32_t kPlayerMummyWalkTickHandler = 0x0009334AU;
inline constexpr std::uint32_t kPlayerMummyJumpPrepEntryHandler = 0x000933AAU;
inline constexpr std::uint32_t kPlayerMummyJumpPrepTickHandler = 0x000933D2U;
inline constexpr std::uint32_t kPlayerMummyLedgeFallEntryHandler = 0x000933F8U;
inline constexpr std::uint32_t kPlayerMummyFallEntryHandler = 0x0009340EU;
inline constexpr std::uint32_t kPlayerMummyAirborneTickHandler = 0x00093428U;
inline constexpr std::uint32_t kPlayerMummyLandingEntryHandler = 0x0009348EU;
inline constexpr std::uint32_t kPlayerMummyLandingTickHandler = 0x000934A4U;
inline constexpr std::uint32_t kPlayerMummyCrouchEntryHandler = 0x000934DAU;
inline constexpr std::uint32_t kPlayerMummyCrouchTransTickHandler = 0x000934F4U;
inline constexpr std::uint32_t kPlayerMummyCrouchIdleEntryHandler = 0x0009352CU;
inline constexpr std::uint32_t kPlayerMummyCrouchIdleTickHandler = 0x00093546U;
inline constexpr std::uint32_t kPlayerMummyCrouchWalkEntryHandler = 0x0009358EU;
inline constexpr std::uint32_t kPlayerMummyCrouchWalkTickHandler = 0x000935A0U;
inline constexpr std::uint32_t kPlayerMummyCrouchTurnEntryHandler = 0x00093614U;
inline constexpr std::uint32_t kPlayerMummyCrouchTurnTickHandler = 0x00093636U;
inline constexpr std::uint32_t kPlayerMummyCrouchGrenadeEntryHandler = 0x00093676U;
inline constexpr std::uint32_t kPlayerMummyCrouchFireEntryHandler = 0x00093692U;
inline constexpr std::uint32_t kPlayerMummyCrouchAttackTickHandler = 0x000936BEU;

struct PlayerMummyWalkEntry {
    PlayerAnimationTrack track{};
    std::uint8_t field_8e{};
    std::uint32_t handler{};
};

// P1 0x093330..0x093349: mummy walk entry (direct anim 0x092014, speed 0x0080, field_8e = 1, handler 0x09334A).
std::optional<PlayerMummyWalkEntry> enter_player_mummy_walk(
    std::span<const std::uint8_t> p1, std::uint16_t character) noexcept;

struct PlayerMummyGroundedFrameResult {
    std::optional<std::uint32_t> filtered_input;
    std::uint8_t flags_14{}, flags_98{}, latched_99{};
    std::optional<std::uint32_t> field_60;
    std::uint32_t target_address{};
    bool runs_grounded_collision{};
    std::optional<PlayerAnimationVmStepResult> vm;
    std::uint32_t next_handler{};
    std::uint32_t post_frame_target{};
};

// P1 0x09334A..0x0933A9: mummy walk frame tick (+/-0x00018000 speed, branches to fall/turn/idle/jump/crouch, VM carry -> 0x093330).
std::optional<PlayerMummyGroundedFrameResult> step_player_mummy_walk_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13,
    PlayerInputFilter input, PlayerAnimationVmState vm_state);

struct PlayerMummyJumpPrepEntry {
    std::uint8_t field_8e{};
    PlayerAnimationTrack track{};
    std::uint32_t field_30{}, field_60{};
    std::uint16_t field_7e{};
    std::uint32_t handler{};
};

// P1 0x0933AA..0x0933D1: mummy jump-prep entry (field_8e = 3, anim 0x092024, field_30 = field_60, field_60 = 0, field_7e = 3).
std::optional<PlayerMummyJumpPrepEntry> enter_player_mummy_jump_prep(
    std::span<const std::uint8_t> p1, std::uint32_t field_60, std::uint16_t character) noexcept;

struct PlayerMummyJumpPrepFrameResult {
    bool runs_grounded_collision{};
    PlayerAnimationVmStepResult vm;
    std::uint16_t out_field_7e{};
    std::optional<std::uint32_t> field_34;
    std::uint32_t next_handler{};
    std::uint32_t post_frame_target{};
};

// P1 0x0933D2..0x0933F7: mummy jump-prep tick (0x099EEC, VM, subq #1 field_7e -> borrow sets field_34=0x00090000 & 0x093428).
std::optional<PlayerMummyJumpPrepFrameResult> step_player_mummy_jump_prep_frame(
    std::span<const std::uint8_t> p2, std::uint16_t field_7e,
    std::uint32_t current_handler, PlayerAnimationVmState vm_state);

struct PlayerMummyFallEntry {
    bool runs_airborne_collision_099d74{};
    std::optional<std::uint32_t> pre_collision_field_34;
    std::optional<std::uint32_t> post_field_34;
    std::uint8_t field_8e{}, field_74{};
    PlayerAnimationTrack track{};
    std::uint32_t handler{};
};

// P1 0x0933F8..0x093427: mummy ledge-fall (0x0933F8) and fall (0x09340E) entries (anim 0x092034, field_8e=2, field_74=0xFF).
std::optional<PlayerMummyFallEntry> enter_player_mummy_fall(
    std::span<const std::uint8_t> p1, std::uint32_t entry_address, std::uint16_t character) noexcept;

struct PlayerMummyAirborneFrameResult {
    std::uint32_t filtered_input{};
    std::uint8_t flags_14{}, flags_98{}, latched_99{};
    std::uint32_t field_30{}, field_34{};
    bool runs_airborne_wrapper_092bd6{};
    PlayerAnimationVmStepResult vm;
    std::uint32_t next_handler{};
    std::uint32_t post_frame_target{};
};

// P1 0x093428..0x09348D: mummy airborne tick (vy->0xFFF20000 asr 5, vx->0xFFFC2000/0x0003E000 asr 3 else 0 asr 5, 0x092BD6, VM, grounded->0x09348E).
std::optional<PlayerMummyAirborneFrameResult> step_player_mummy_airborne_frame(
    std::span<const std::uint8_t> p2, std::uint32_t field_30, std::uint32_t field_34,
    PlayerInputFilter input, std::uint8_t post_collision_flags_13,
    std::uint32_t current_handler, PlayerAnimationVmState vm_state);

struct PlayerMummySimpleEntry {
    std::optional<PlayerUpperStateReset> upper_reset;
    PlayerAnimationTrack track{};
    std::optional<std::uint32_t> field_60;
    std::uint32_t handler{};
};

// P1 0x09348E..0x0934A3: mummy landing entry (anim 0x092074, field_60 = 0, handler 0x0934A4).
std::optional<PlayerMummySimpleEntry> enter_player_mummy_landing(
    std::span<const std::uint8_t> p1, std::uint16_t character) noexcept;

// P1 0x0934A4..0x0934D9: mummy landing tick (jump->0x0933AA, grenade+down->0x093676, 0x099EEC, VM carry->0x09327A).
std::optional<PlayerMummyGroundedFrameResult> step_player_mummy_landing_frame(
    std::span<const std::uint8_t> p2, PlayerInputFilter input, PlayerAnimationVmState vm_state);

// P1 0x0934DA..0x0934F3: mummy crouch entry (reset upper, anim 0x092084, field_60 = 0, handler 0x0934F4).
std::optional<PlayerMummySimpleEntry> enter_player_mummy_crouch(
    std::span<const std::uint8_t> p1, std::uint16_t character) noexcept;

// P1 0x0934F4..0x09352B: mummy crouch transition tick (fall/standup/fire, 0x099EEC, VM carry->0x09352C).
std::optional<PlayerMummyGroundedFrameResult> step_player_mummy_crouch_trans_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13,
    PlayerInputFilter input, PlayerAnimationVmState vm_state);

// P1 0x09352C..0x093545: mummy crouch-idle entry (reset upper, anim 0x092094, field_60 = 0, handler 0x093546).
std::optional<PlayerMummySimpleEntry> enter_player_mummy_crouch_idle(
    std::span<const std::uint8_t> p1, std::uint16_t character) noexcept;

// P1 0x093546..0x09358D: mummy crouch-idle tick (fall/crouch-walk/standup/jump/grenade/fire, 0x099EEC, VM).
std::optional<PlayerMummyGroundedFrameResult> step_player_mummy_crouch_idle_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13,
    PlayerInputFilter input, PlayerAnimationVmState vm_state);

// P1 0x09358E..0x09359F: mummy crouch-walk entry (reset upper, anim 0x0920A4, handler 0x0935A0).
std::optional<PlayerMummySimpleEntry> enter_player_mummy_crouch_walk(
    std::span<const std::uint8_t> p1, std::uint16_t character) noexcept;

// P1 0x0935A0..0x093613: mummy crouch-walk tick (fall, +/-0x00010000 or idle, turn/standup/jump/grenade/fire, 0x099EEC, VM).
std::optional<PlayerMummyGroundedFrameResult> step_player_mummy_crouch_walk_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13,
    PlayerInputFilter input, PlayerAnimationVmState vm_state);

struct PlayerMummyCrouchTurnEntry {
    std::uint8_t flags_13{};
    std::uint32_t target_address{};
    std::optional<PlayerAnimationTrack> track;
    std::optional<PlayerUpperStateReset> upper_reset;
};

// P1 0x093614..0x093635: mummy crouch-turn entry (flips flags_13 bit 0, field_96 == 2 -> 0x09358E, else anim 0x092064 + upper reset -> 0x093636).
std::optional<PlayerMummyCrouchTurnEntry> enter_player_mummy_crouch_turn(
    std::span<const std::uint8_t> p1, std::uint8_t flags_13,
    std::uint8_t field_96, std::uint16_t character) noexcept;

// P1 0x093636..0x093675: mummy crouch-turn tick (fall/standup/grenade/fire, 0x099EEC, VM carry->0x09352C).
std::optional<PlayerMummyGroundedFrameResult> step_player_mummy_crouch_turn_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13,
    PlayerInputFilter input, PlayerAnimationVmState vm_state);

struct PlayerMummyCrouchAttackEntry {
    PlayerUpperStateReset upper_reset{};
    std::size_t selected_table{};
    PlayerAnimationTrack track{};
    std::uint8_t latched_99{}, gate_9a{}, field_74{};
    std::uint32_t field_60{}, handler{};
};

// P1 0x093676..0x0936BD: mummy crouch grenade (0x093676 -> 0x0920C4, clear 0x40) and fire (0x093692 -> 0x0920B4, clear 0x10) entries.
std::optional<PlayerMummyCrouchAttackEntry> enter_player_mummy_crouch_attack(
    std::span<const std::uint8_t> p1, std::uint32_t entry_address,
    std::uint8_t latched_99, std::uint8_t gate_9a, std::uint16_t character) noexcept;

// P1 0x0936BE..0x093735: mummy crouch-attack tick (ungrounded->0x0933F8, 0x099EEC, VM carry->0x09352C, input + field_74 queueing + unconditional jump check).
std::optional<PlayerMummyGroundedFrameResult> step_player_mummy_crouch_attack_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13,
    PlayerInputFilter input, PlayerAnimationVmState vm_state);

// --- Slice K: Parachute spawn, drop spawn, mummy transform & mummy stand-up/idle/turn (P1 0x092F0C..0x09332F) ---
inline constexpr std::uint32_t kPlayerParachuteEntryHandler = 0x00092F0CU;
inline constexpr std::uint32_t kPlayerParachuteTickHandler = 0x00092F6AU;
inline constexpr std::uint32_t kPlayerParachuteDetachEntryHandler = 0x00093034U;
inline constexpr std::uint32_t kPlayerParachuteDetachTickHandler = 0x00093058U;
inline constexpr std::uint32_t kPlayerDropSpawnWithInitHandler = 0x0009308CU;
inline constexpr std::uint32_t kPlayerDropSpawnEntryHandler = 0x00093092U;
inline constexpr std::uint32_t kPlayerDropSpawnTickHandler = 0x000930DAU;
inline constexpr std::uint32_t kPlayerRestoreNormalPaletteIdleHandler = 0x00093122U;
inline constexpr std::uint32_t kPlayerMummyTransformEntryHandler = 0x0009316AU;
inline constexpr std::uint32_t kPlayerMummyTransformTickHandler = 0x000931BAU;
inline constexpr std::uint32_t kPlayerMummyStandupTickHandler = 0x00093262U;
inline constexpr std::uint32_t kPlayerMummyIdleTickHandler = 0x000932A2U;
inline constexpr std::uint32_t kPlayerMummyWalkTurnTickHandler = 0x00093318U;
inline constexpr std::uint32_t kPlayerOuterPostFrameSkipUpperHandler = 0x00094A5EU;
inline constexpr std::uint32_t kPlayerInvulnEffectHandler = 0x00096658U;
inline constexpr std::uint32_t kPlayerMummyWrapEffectHandler = 0x000963C0U;

struct PlayerParachuteEntry {
    std::uint8_t field_78{}, field_79{}, field_5f{}, field_8e{}, flags_98{};
    std::uint32_t field_30{}, field_34{};
    std::uint16_t field_64{}, field_1e{}, field_82{};
    std::uint32_t spawn_handler{};
    std::uint16_t spawn_type{};
    PlayerAnimationTrack track{};
    std::uint32_t handler{};
};

// P1 0x092F0C..0x092F69: parachute spawn entry (vy=0xFFF80000, canopy spawn 0x096012 type 0x1D, anim 0x091894, handler 0x092F6A).
std::optional<PlayerParachuteEntry> enter_player_parachute(
    std::span<const std::uint8_t> p1, std::uint8_t group_91, std::uint16_t character,
    std::uint8_t flags_98) noexcept;

struct PlayerParachuteTickResult {
    bool calls_0d3dd8{};
    std::uint32_t field_30{}, field_34{};
    std::uint16_t rng_word{};
    std::uint32_t filtered_input{};
    std::uint8_t flags_14{}, flags_98{}, latched_99{};
    bool runs_airborne_collision_099d74{};
    std::optional<std::uint32_t> spawn_handler;
    std::optional<std::uint16_t> spawn_type;
    std::optional<std::uint8_t> field_5f;
    std::optional<std::uint16_t> field_64;
    std::optional<std::uint16_t> field_1e;
    std::optional<std::uint8_t> field_76;
    std::uint32_t target_address{};
};

// P1 0x092F6A..0x093033: parachute descent tick (vy/vx easing w/ P2 PRNG, jump or low-y fire detach -> 0x093034, grounded -> 0x09390A, else field_76 sge + 0x094A5E).
std::optional<PlayerParachuteTickResult> step_player_parachute_frame(
    std::uint32_t field_30, std::uint32_t field_34, std::uint32_t actor_y_40,
    P2RngState& rng, PlayerInputFilter input, std::uint8_t post_collision_flags_13) noexcept;

struct PlayerParachuteDetachEntry {
    std::uint32_t field_50{};
    PlayerAnimationTrack track{};
    std::uint8_t field_8e{}, field_76{};
    std::uint32_t field_30{};
    std::uint32_t handler{};
};

// P1 0x093034..0x093057: parachute detach fall entry (field_50=0x000F7714, anim 0x0917D4, field_8e=2, field_76=0, field_30=0, handler 0x093058).
std::optional<PlayerParachuteDetachEntry> enter_player_parachute_detach(
    std::span<const std::uint8_t> p1, std::uint8_t group_91, std::uint16_t character) noexcept;

struct PlayerParachuteDetachTickResult {
    bool calls_0d3dd8{};
    std::uint32_t field_34{};
    bool runs_airborne_wrapper_092bd6{};
    PlayerAnimationVmStepResult vm;
    std::uint32_t next_handler{};
    std::uint32_t post_frame_target{};
};

// P1 0x093058..0x09308B: parachute detach fall tick (0x0D3DD8, vy->0xFFEA0000 asr 5, 0x092BD6, VM, grounded->0x09387E, 0x094A30).
std::optional<PlayerParachuteDetachTickResult> step_player_parachute_detach_frame(
    std::span<const std::uint8_t> p2, std::uint32_t field_34,
    std::uint8_t post_collision_flags_13, std::uint32_t current_handler,
    PlayerAnimationVmState vm_state);

struct PlayerInitialEntryPrelude {
    std::uint32_t d0, field_50;
    std::uint16_t field_64, field_1e;
    std::uint8_t flags_14, field_5b;
};

// P1 0x092C12..0x092C33: dynamic memory bit selection uses the slot modulo 8.
PlayerInitialEntryPrelude initialize_player_entry_prelude(std::uint32_t d0, std::uint16_t slot,
    std::uint8_t flags_14, std::uint8_t field_5b) noexcept;

// Apply the bounded startup prelude to one even-aligned work-RAM actor.
std::optional<PlayerInitialEntryPrelude> initialize_player_entry_prelude_in_work_ram(CartridgeRam& ram,
    std::uint32_t actor, std::uint32_t d0) noexcept;

struct PlayerInitialPreludeAndReset {
    PlayerInitialEntryPrelude prelude;
    PlayerPerActorWeaponResetPlan reset;
};

// Compose the prelude and per-actor reset stores, stopping at the first external helper.
std::optional<PlayerInitialPreludeAndReset> initialize_player_entry_through_weapon_reset(CartridgeRam& ram,
    std::uint32_t actor, std::uint32_t d0) noexcept;

struct PlayerInitialModeDispatch {
    std::uint32_t handler;
    std::uint16_t field_7e;
    std::uint8_t field_78, field_78_write_count;
    bool field_7e_written;
};

// P1 0x092D60..0x092DD7: D7 and D6 are tested/stored as words.
PlayerInitialModeDispatch dispatch_player_initial_mode(std::uint8_t field_9c, std::uint32_t d7,
    std::uint32_t d6, std::uint8_t field_78, std::uint16_t field_7e) noexcept;

// Apply the bounded initial-mode dispatch to one even-aligned work-RAM actor.
std::optional<PlayerInitialModeDispatch> dispatch_player_initial_mode_in_work_ram(CartridgeRam& ram,
    std::uint32_t actor, std::uint32_t d7, std::uint32_t d6) noexcept;

struct PlayerInitialHeightHandoff {
    std::uint16_t helper_d0_word;
    std::uint32_t refresh_call, helper_call, target;
};

// P1 0x092DD8..0x092DFF: carry is supplied by the external 0x09A06A call.
PlayerInitialHeightHandoff plan_player_initial_height_handoff(std::uint16_t actor_y,
    std::uint16_t boundary_y, std::uint16_t limit, bool helper_carry) noexcept;

struct PlayerInitialDelaySetupHandoffs {
    std::array<std::uint32_t,4> calls;
    std::uint16_t first_d0_word, first_d1_word;
    std::uint16_t second_d0_word, second_d1_word;
    std::uint32_t second_a0, second_a1, continuation;
};

// P1 0x092E00..0x092E35: snapshots are taken after the preceding external calls.
PlayerInitialDelaySetupHandoffs plan_player_initial_delay_setup_handoffs(std::uint32_t actor,
    std::uint16_t slot_after_refresh, std::uint16_t y_after_refresh,
    std::uint16_t boundary_after_refresh, std::uint16_t field_40_after_first_helper) noexcept;

struct PlayerInitialDelayTick {
    std::uint16_t timer_7e;
    bool allocation_called;
    std::optional<std::uint32_t> allocation_handler, allocation_call;
    std::optional<std::uint16_t> allocation_d0_word;
    std::uint32_t continuation;
};

// P1 0x092E58..0x092E6F: the allocation call remains external.
PlayerInitialDelayTick tick_player_initial_delay(std::uint16_t timer_7e) noexcept;

// P1 0x092E36..0x092E57: after the preceding external setup calls.
// Returns the fall-through PC, before executing the first delay tick.
std::optional<std::uint32_t> initialize_player_initial_delay_in_work_ram(CartridgeRam& ram, std::uint32_t actor) noexcept;

// Apply only the bounded timer store; the reported allocator call remains external.
std::optional<PlayerInitialDelayTick> tick_player_initial_delay_in_work_ram(CartridgeRam& ram, std::uint32_t actor) noexcept;

// P1 0x092E36..0x092E6F: initialize and execute the immediate fall-through tick.
std::optional<PlayerInitialDelayTick> initialize_and_tick_player_initial_delay_in_work_ram(CartridgeRam& ram,
    std::uint32_t actor) noexcept;

struct PlayerInitialExtraSpawn {
    std::uint32_t handler, pool, allocation_call, motion_call;
    std::uint32_t motion_d0, motion_d1;
    std::uint16_t allocation_d0_word;
};

struct PlayerInitialDelayExpired {
    std::uint32_t handler, continuation;
    std::uint16_t field_82, field_64, field_1e;
    std::uint8_t field_79, field_78, field_9c;
    bool field_9c_written;
    std::optional<PlayerInitialExtraSpawn> extra_spawn;
};

// P1 0x092E70..0x092EEB; the optional spawn table is P1 0x092EF4..0x092F0B.
std::optional<PlayerInitialDelayExpired> plan_player_initial_delay_expired(std::span<const std::uint8_t> p1,
    std::uint8_t field_91, std::uint8_t field_9c) noexcept;

// Apply the bounded post-allocation fields; any reported extra spawn remains external.
std::optional<PlayerInitialDelayExpired> apply_player_initial_delay_expired_in_work_ram(CartridgeRam& ram,
    std::uint32_t actor, std::span<const std::uint8_t> p1) noexcept;

struct PlayerDropSpawnEntry {
    bool calls_09a062{};
    std::uint8_t field_78{}, field_79{}, field_74{};
    std::uint32_t field_30{}, field_34{}, field_60{};
    std::uint16_t field_64{}, field_1e{};
    PlayerAnimationTrack track{};
    PlayerUpperStateReset upper_reset{};
    std::uint32_t handler{};
};

// P1 0x09308C..0x0930D9: drop spawn entry (0x09308C calls 0x09A062 first; 0x093092 skips it; anim 0x091514, upper reset, handler 0x0930DA).
std::optional<PlayerDropSpawnEntry> enter_player_drop_spawn(
    std::span<const std::uint8_t> p1, std::uint32_t entry_address,
    std::uint8_t group_91, std::uint16_t character) noexcept;

struct PlayerDropSpawnTickResult {
    bool calls_0d3dd8{};
    std::uint16_t field_82{};
    bool runs_grounded_collision{};
    PlayerAnimationVmStepResult vm;
    std::optional<std::uint32_t> spawn_handler;
    std::optional<std::uint16_t> spawn_type;
    std::uint8_t flags_98{};
    std::optional<std::uint16_t> field_64;
    std::optional<std::uint16_t> field_1e;
    std::uint32_t next_handler{};
    std::uint32_t post_frame_target{};
};

// P1 0x0930DA..0x093121: drop spawn tick (0x0D3DD8, field_82=0x78, 0x099EEC, VM carry -> spawn 0x096658, flags_98|=4, 0x8834, 0x093C3C).
std::optional<PlayerDropSpawnTickResult> step_player_drop_spawn_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_98,
    std::uint32_t current_handler, PlayerAnimationVmState vm_state);

struct PlayerRestorePaletteIdleResult {
    std::uint16_t palette_id{};
    std::uint8_t slot_17{}, slot_18{};
    std::uint16_t upload_arg_d1{}, upload_arg_d2{};
    std::uint8_t flags_98{};
    PlayerUpperStateReset upper_reset{};
    std::uint32_t target_address{};
};

// P1 0x093122..0x093169: restore normal palette from 0x090E54[character] to slots 17/18, upload 0x085FFC(slot_18,0,8), flags_98|=4, reset upper, -> 0x09390A.
std::optional<PlayerRestorePaletteIdleResult> plan_player_restore_normal_palette_idle(
    std::span<const std::uint8_t> p1, std::uint16_t character,
    std::uint8_t slot_17, std::uint8_t slot_18, std::uint8_t flags_98) noexcept;

struct PlayerMummyTransformEntry {
    std::uint8_t field_58{}, flags_14{}, flags_98{}, field_5e{};
    std::uint8_t palette_slot_18{};
    std::uint16_t palette_id{};
    PlayerUpperStateReset upper_reset{};
    PlayerAnimationTrack track{};
    std::uint32_t spawn_handler{};
    std::uint16_t spawn_type{};
    std::uint32_t handler{};
};

// P1 0x09316A..0x0931B9: mummy transform entry (palette 0x090E8C[char], anim 0x0912D4, spawn 0x0963C0 -> scc field_5e, handler 0x0931BA).
std::optional<PlayerMummyTransformEntry> enter_player_mummy_transform(
    std::span<const std::uint8_t> p1, std::uint8_t group_91, std::uint16_t character,
    std::uint8_t slot_18, std::uint8_t flags_14, std::uint8_t flags_98,
    bool alloc_0963c0_succeeded) noexcept;

struct PlayerMummyTransformTickResult {
    std::uint16_t field_82{};
    std::uint8_t flags_98{};
    std::uint32_t field_30{}, field_34{};
    bool runs_airborne_collision_099d74{};
    PlayerAnimationVmStepResult vm;
    bool completed{};
    std::optional<std::uint16_t> palette_id;
    std::optional<std::uint8_t> slot_17;
    std::optional<std::uint8_t> slot_18;
    std::optional<PlayerUpperStateReset> upper_reset;
    std::optional<std::uint32_t> spawn_handler;
    std::optional<std::uint16_t> spawn_type;
    std::uint32_t next_handler{};
    std::uint32_t post_frame_target{};
};

// P1 0x0931BA..0x093247: mummy transform tick (field_82|=0xE, flags_98|=4, vx=vy=0, 0x099D74, VM; field_5e!=0 -> palette 0x090E7C, 0x085FFC, field_82=0x5A, spawn 0x096658, -> 0x09327A).
std::optional<PlayerMummyTransformTickResult> step_player_mummy_transform_frame(
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
    std::uint16_t character, std::uint8_t slot_17, std::uint8_t slot_18,
    std::uint16_t field_82, std::uint8_t flags_98,
    std::uint32_t current_handler, PlayerAnimationVmState vm_state);

// P1 0x093248..0x093261: mummy stand-up entry (reset upper, direct anim 0x0920D4, field_60 = 0, handler 0x093262).
std::optional<PlayerMummySimpleEntry> enter_player_mummy_standup(
    std::span<const std::uint8_t> p1, std::uint16_t character) noexcept;

struct PlayerMummyBridgeTickResult {
    std::uint32_t filtered_input{};
    std::uint8_t flags_14{}, flags_98{}, latched_99{};
    std::uint32_t target_address{};
};

// P1 0x093262..0x093279: mummy stand-up bridge tick (fire/grenade -> 0x09327A, else -> 0x0932A2).
PlayerMummyBridgeTickResult step_player_mummy_standup_frame(PlayerInputFilter input) noexcept;

struct PlayerMummyIdleEntry {
    std::uint8_t field_78{}, field_79{}, field_8e{};
    PlayerAnimationTrack track{};
    std::uint32_t field_60{};
    std::uint32_t handler{};
};

// P1 0x09327A..0x0932A1: mummy idle entry (field_78=field_79=0xFF, field_8e=0, direct anim 0x092004, field_60=0, handler 0x0932A2).
std::optional<PlayerMummyIdleEntry> enter_player_mummy_idle(
    std::span<const std::uint8_t> p1, std::uint16_t character) noexcept;

// P1 0x0932A2..0x0932E9: mummy idle tick (ungrounded->0x09340E, left/right->0x093330, jump->0x0933AA, down->0x0934DA, 0x099EEC + VM carry->0x09327A + 0x094A30).
std::optional<PlayerMummyGroundedFrameResult> step_player_mummy_idle_frame(
    std::span<const std::uint8_t> p2, std::uint8_t flags_13,
    PlayerInputFilter input, PlayerAnimationVmState vm_state);

struct PlayerMummyWalkTurnEntry {
    std::uint8_t flags_13{};
    std::uint32_t target_address{};
    std::optional<std::size_t> selected_table;
    std::optional<PlayerAnimationTrack> track;
    std::optional<PlayerUpperStateReset> upper_reset;
};

// P1 0x0932EA..0x093317: mummy walk-turn entry (flips flags_13 bit 0, field_96==2->0x093330, else table field_90?0x092054:0x092044 + upper reset -> 0x093318).
std::optional<PlayerMummyWalkTurnEntry> enter_player_mummy_walk_turn(
    std::span<const std::uint8_t> p1, std::uint8_t flags_13,
    std::uint8_t field_96, std::uint8_t field_90, std::uint16_t character) noexcept;

// P1 0x093318..0x09332F: mummy walk-turn bridge tick (fire/grenade -> 0x093330, else -> 0x09334A).
PlayerMummyBridgeTickResult step_player_mummy_walk_turn_frame(PlayerInputFilter input) noexcept;

// --- Slice L: Stage-transition/slot utilities & player spawn / vehicle-spawn state machine (P1 0x09280E..0x0928E1, 0x092C12..0x092F0B) ---
inline constexpr std::uint32_t kPlayerSpawnFreshInitHandler = 0x00092C12U;
inline constexpr std::uint32_t kPlayerSpawnStageRespawnHandler = 0x00092C38U;
inline constexpr std::uint32_t kPlayerSpawnWaitDispatchHandler = 0x00092C60U;
inline constexpr std::uint32_t kPlayerSpawnFloorProbeHandler = 0x00092DD8U;
inline constexpr std::uint32_t kPlayerVehicleSpawnEntryHandler = 0x00092E00U;
inline constexpr std::uint32_t kPlayerVehicleSpawnTickHandler = 0x00092E58U;
inline constexpr std::size_t kPlayerSpawnVehicleTableOffset = 0x092EF4U;

struct PlayerClearSlotToHandgunPlan {
    std::uint8_t slot{};
    std::uint32_t actor_address{};
    bool active{};
    std::optional<PlayerWeaponClearToHandgunPlan> clear_plan;
};

// P1 0x09280E..0x09283D: clear player slot (d0 & 1) to handgun via 0x092A28 when active (0x0022D4).
PlayerClearSlotToHandgunPlan plan_player_clear_slot_to_handgun(
    std::uint16_t raw_slot, bool actor_active) noexcept;

struct PlayerStageTransitionSlotPlan {
    std::uint32_t actor_address{};
    bool updated{};
    std::uint32_t handler{};
    std::uint8_t flags_14{}, field_78{}, field_79{};
};

struct PlayerStageTransitionResetPlan {
    std::uint32_t floor_y_address{};
    std::uint16_t floor_y_value{};
    PlayerStageTransitionSlotPlan p1{}, p2{};
};

// P1 0x09283E..0x092881: reset 0x10C354=0x0100 and redirect active non-0x092C12 players to 0x092C38 (flags_14|=0x80, field_78=field_79=0).
PlayerStageTransitionResetPlan plan_player_stage_transition_reset(
    bool p1_active, std::uint32_t p1_handler, std::uint8_t p1_flags_14,
    bool p2_active, std::uint32_t p2_handler, std::uint8_t p2_flags_14) noexcept;

// P1 0x092882..0x092897: return true (carry=1) iff actor handler equals 0x00092C38.
bool is_player_stage_respawn_pending(std::uint32_t handler) noexcept;

// P1 0x092898..0x0928A9: clamp negative signed 16-bit spawn floor Y to 0x0100 for 0x10C354.
std::uint16_t normalize_player_spawn_floor_y(std::uint16_t value) noexcept;

// P1 0x0928AA..0x0928B1: return stored spawn floor Y word from 0x10C354.
std::uint16_t read_player_spawn_floor_y(std::uint16_t word_10c354) noexcept;

struct PlayerSlotCounterUpdate {
    std::uint8_t slot{};
    std::uint32_t counter_address{};
    std::uint8_t out_value{};
};

// P1 0x0928B2..0x0928C5: increment byte at 0x10C340 + slot (slot < 2, else nullopt/trap #15).
std::optional<PlayerSlotCounterUpdate> increment_player_slot_counter(
    std::uint16_t slot, std::uint8_t current_value) noexcept;

// P1 0x0928C6..0x0928E1: saturating decrement of byte at 0x10C340 + slot (slot < 2, else nullopt/trap #15).
std::optional<PlayerSlotCounterUpdate> decrement_player_slot_counter(
    std::uint16_t slot, std::uint8_t current_value) noexcept;

struct PlayerSpawnInitEntry {
    bool is_fresh_spawn{};
    std::uint8_t flags_13{}, flags_14{}, field_5b{}, field_78{}, field_79{};
    std::optional<std::uint16_t> field_64;
    std::optional<std::uint16_t> field_1e;
    std::optional<std::uint32_t> field_50;
    bool calls_0929b2{};
    bool calls_0929f2{};
    bool calls_0023ba{};
    std::uint32_t handler{};
};

// P1 0x092C12..0x092C5F: fresh spawn (0x092C12) and stage respawn (0x092C38) init -> 0x092C60.
std::optional<PlayerSpawnInitEntry> enter_player_spawn_init(
    std::uint32_t entry_address, std::uint16_t slot_6e,
    std::uint8_t flags_13, std::uint8_t flags_14, std::uint8_t field_5b) noexcept;

struct PlayerSpawnWaitDispatchResult {
    bool waited{};
    bool calls_08617c{};
    std::optional<std::uint16_t> palette_id;
    std::uint8_t palette_upload_count{};
    std::uint8_t field_12{};
    std::uint8_t flags_14{};
    std::uint8_t field_9c{};
    std::optional<PlayerUpperStateReset> upper_reset;
    std::optional<std::uint8_t> field_78;
    std::optional<std::uint16_t> field_7e;
    std::uint32_t next_handler{};
};

// P1 0x092C60..0x092DD7: spawn wait gate (0x10C312 == 0 && 0x098C3A carry), palette upload (0x090E7C if group 3 else 0x090E54), and mode dispatch (field_9c/d7=1..5/default).
std::optional<PlayerSpawnWaitDispatchResult> step_player_spawn_wait_dispatch(
    std::span<const std::uint8_t> p1, std::uint8_t byte_10c312, bool call_098c3a_carry,
    std::uint8_t group_91, std::uint16_t character, std::uint8_t field_17,
    std::uint8_t flags_14, std::uint8_t returned_field_9c,
    std::uint16_t spawn_mode_d7, std::uint16_t spawn_param_d6) noexcept;

struct PlayerSpawnFloorProbeResult {
    bool calls_002ed6{};
    std::uint16_t probe_y_d0{};
    std::uint32_t target_address{};
};

// P1 0x092DD8..0x092DFF: clamp unsigned (actor_y_40 - word_10c354) to field_7e, probe 0x09A06A -> carry ? 0x09308C : 0x093092.
PlayerSpawnFloorProbeResult step_player_spawn_floor_probe(
    std::uint16_t actor_y_40, std::uint16_t word_10c354, std::uint16_t field_7e,
    bool probe_09a06a_carry) noexcept;

struct PlayerVehicleSpawnEntry {
    bool calls_002ed6{};
    std::uint16_t rel_x_d1{};
    std::uint16_t actor_y_d1{};
    bool calls_09a062{};
    std::uint16_t field_7e{};
    std::uint32_t field_30{}, field_34{};
    std::uint32_t handler{};
};

// P1 0x092E00..0x092E57: vehicle/ground spawn entry (0x09F1E8, 0x002EAA, 0x09A062, field_7e = slot ? 15 : 0, vx=vy=0, -> 0x092E58).
PlayerVehicleSpawnEntry enter_player_vehicle_spawn(
    std::uint16_t slot_6e, std::uint16_t actor_x_3c, std::uint16_t word_10e77e,
    std::uint16_t actor_y_40) noexcept;

struct PlayerVehicleSpawnTickResult {
    std::uint16_t out_field_7e{};
    bool completed{};
    std::optional<std::uint32_t> effect_spawn_handler;
    std::optional<std::uint16_t> effect_spawn_type;
    std::optional<std::uint16_t> field_82;
    std::optional<std::uint8_t> field_78;
    std::optional<std::uint8_t> field_79;
    std::optional<std::uint16_t> field_64;
    std::optional<std::uint16_t> field_1e;
    std::uint8_t out_field_9c{};
    std::optional<std::uint32_t> vehicle_spawn_handler;
    std::optional<std::uint16_t> vehicle_spawn_type;
    std::optional<std::uint32_t> vehicle_spawn_parent_a1;
    bool runs_airborne_collision_099d74{};
    std::uint32_t next_handler{};
};

// P1 0x092E58..0x092EF3 + table 0x092EF4..0x092F0B: countdown field_7e; on borrow spawns 0x096658, switches to mummy/normal idle, and spawns vehicle from 0x092EF4[field_9c].
std::optional<PlayerVehicleSpawnTickResult> step_player_vehicle_spawn_frame(
    std::span<const std::uint8_t> p1, std::uint16_t field_7e,
    std::uint8_t group_91, std::uint8_t field_9c, std::uint32_t current_handler) noexcept;

// --- Slice M: Player pickup, ammo/grenade, food/fat, diet, mummy-cure, invuln & victory API (P1 0x092462..0x09280D) ---
inline constexpr std::size_t kPlayerWeaponShotCapTableOffset = 0x092462U;
inline constexpr std::size_t kPlayerWeaponInitAmmoTableOffset = 0x092468U;
inline constexpr std::size_t kPlayerWeaponAddAmmoTableOffset = 0x092472U;
inline constexpr std::size_t kPlayerWeaponVoiceIdTableOffset = 0x09247CU;
inline constexpr std::uint16_t kPlayerPickupReloadSoundId = 0x1124U;
inline constexpr std::uint32_t kPlayerPickupVehicleJumpTarget = 0x000D4378U;

struct PlayerWeaponPickupPlan {
    bool carry{};
    std::uint8_t slot{};
    std::uint32_t actor_address{};
    bool clears_field_93{};
    std::optional<std::uint8_t> field_92;
    std::optional<std::uint8_t> weapon_byte;
    std::optional<std::uint8_t> shot_cap;
    bool clears_active_shots{};
    std::optional<std::uint16_t> out_ammo_word;
    std::optional<std::uint16_t> voice_sound_id;
};

// P1 0x092486..0x09253D + tables 0x092462..0x092485: special weapon pickup (slot<2, weapon<5 else trap #15; rejects inactive or mummy group_91==3; init vs +add clamped to 999; plays voice sound).
std::optional<PlayerWeaponPickupPlan> plan_player_weapon_pickup(
    std::span<const std::uint8_t> p1, std::uint16_t slot, std::uint16_t weapon_id,
    bool actor_active, std::uint8_t group_91, std::uint8_t prev_weapon,
    std::uint16_t prev_ammo) noexcept;

struct PlayerInvulnSlotUpdate {
    std::uint32_t actor_address{};
    bool updated{};
    std::uint16_t field_82{};
    std::uint8_t flags_14{}, flags_98{};
};

struct PlayerSetAllInvulnPlan {
    std::uint16_t requested_timer{};
    PlayerInvulnSlotUpdate p1{}, p2{};
};

// P1 0x09253E..0x092591: set invulnerability timer (0x09253E forces 0xFFFF; 0x092540 uses caller timer) on active players when timer >= current field_82 (flags_14|=0x40, flags_98&=~4).
PlayerSetAllInvulnPlan plan_player_set_all_invuln_timer(
    bool force_max_09253e, std::uint16_t timer,
    bool p1_active, std::uint16_t p1_field_82, std::uint8_t p1_flags_14, std::uint8_t p1_flags_98,
    bool p2_active, std::uint16_t p2_field_82, std::uint8_t p2_flags_14, std::uint8_t p2_flags_98) noexcept;

struct PlayerVictorySlotUpdate {
    std::uint32_t actor_address{};
    bool updated{};
    std::uint8_t field_9d{}, field_58{};
};

struct PlayerSetAllVictoryPlan {
    PlayerVictorySlotUpdate p1{}, p2{};
};

// P1 0x092592..0x0925CB: set field_9d = 0xFF and field_58 = 6 on active players.
PlayerSetAllVictoryPlan plan_player_set_all_victory_state(
    bool p1_active, bool p2_active) noexcept;

struct PlayerGrenadeTypePickupPlan {
    bool carry{};
    bool vehicle_consumed{};
    bool calls_092676_with_10{};
    std::uint8_t slot{};
    std::uint32_t type_address{};
    bool writes_type{};
    std::uint8_t out_type{};
};

// P1 0x0925CC..0x092629: grenade type pickup (0x0D41A8 vehicle check; accepts type 1 or 2 -> calls 0x092676(10) and updates 0x10C34A+slot if changed).
PlayerGrenadeTypePickupPlan plan_player_grenade_type_pickup(
    std::uint16_t raw_slot, std::uint8_t grenade_type,
    bool vehicle_0d41a8_carry, std::uint8_t current_type) noexcept;

struct PlayerAmmoBoxPickupPlan {
    bool carry{};
    std::uint8_t slot{};
    std::uint32_t ammo_address{};
    std::uint16_t out_ammo_word{};
    std::optional<std::uint16_t> sound_id;
};

// P1 0x09262A..0x092675: ammo box pickup (slot&=1, weapon<5, ammo<999 -> adds amount clamped to 999, sound 0x1124).
PlayerAmmoBoxPickupPlan plan_player_ammo_box_pickup(
    std::uint16_t raw_slot, std::uint8_t current_weapon,
    std::uint16_t current_ammo, std::uint16_t add_amount) noexcept;

struct PlayerGrenadeAmmoPickupPlan {
    bool carry{};
    std::uint32_t actor_address{};
    bool calls_0d41a8{};
    bool writes_grenades{};
    std::uint32_t grenade_address{};
    std::uint8_t out_grenades{};
    std::uint8_t returned_d1{};
    std::optional<std::uint16_t> sound_id;
};

// P1 0x092676..0x0926EB: grenade ammo pickup (active check, 0x0D41A8(amount,0), if d1==0 adds amount to 0x10C348+slot when <99 clamped to 99, plays 0x1124).
PlayerGrenadeAmmoPickupPlan plan_player_grenade_ammo_pickup(
    std::uint8_t slot_byte, bool actor_active, std::uint16_t actor_slot_6e,
    std::uint16_t add_amount, std::uint8_t vehicle_0d41a8_d1,
    std::uint8_t current_grenades, std::uint8_t current_grenade_type) noexcept;

// P1 0x0926EC..0x0926F1: trampoline jumping to 0x000D4378.
std::uint32_t player_pickup_vehicle_jump_target() noexcept;

struct PlayerFoodPickupPlan {
    std::uint8_t slot{};
    std::uint32_t actor_address{};
    std::uint8_t flags_98{};
    bool updates_fatness{};
    std::uint32_t fatness_address{};
    std::uint16_t out_fatness{};
    std::optional<std::uint8_t> field_92;
};

// P1 0x0926F2..0x09273B: food pickup (flags_98|=0x10; when word_10c31e==3 adds 0x0100 to 0x10C350+slot*2 and sets field_92=2 at >=0x0780).
PlayerFoodPickupPlan plan_player_food_pickup(
    std::uint16_t raw_slot, std::uint8_t flags_98, std::uint16_t word_10c31e,
    std::uint16_t current_fatness) noexcept;

struct PlayerForceFatStatePlan {
    bool carry{};
    std::uint32_t actor_address{};
    bool writes_group_91{};
    std::uint8_t out_group_91{};
};

// P1 0x09273C..0x09277D: force fat state (active check; if group_91 != 2 && group_91 != 3 sets group_91 = 2, carry = true).
PlayerForceFatStatePlan plan_player_force_fat_state(
    std::uint8_t slot_byte, bool actor_active, std::uint8_t group_91) noexcept;

struct PlayerDietMedicinePickupPlan {
    bool carry{};
    std::uint8_t slot{};
    std::uint32_t actor_address{};
    bool clears_92_93_and_fatness{};
    std::uint32_t fatness_address{};
};

// P1 0x09277E..0x0927C9: diet medicine pickup (active && group_91==2 -> clears word 0x92 and fatness 0x10C350+slot*2, carry = true).
PlayerDietMedicinePickupPlan plan_player_diet_medicine_pickup(
    std::uint16_t raw_slot, bool actor_active, std::uint8_t group_91) noexcept;

struct PlayerMummyCurePickupPlan {
    bool carry{};
    std::uint32_t actor_address{};
    bool clears_field_92{};
};

// P1 0x0927CA..0x09280D: mummy cure pickup (active && group_91==3 -> clears field_92=0, carry = true).
PlayerMummyCurePickupPlan plan_player_mummy_cure_pickup(
    std::uint8_t slot_byte, bool actor_active, std::uint8_t group_91) noexcept;

// --- Slice N: Player Object Query, HUD, Aim, Melee Eligibility & Grenade Child Helpers (P1 0x092174..0x092461) ---
inline constexpr std::uint32_t kPlayerQueryPrecheckRoutineAddress = 0x0008F14CU;
inline constexpr std::uint32_t kPlayerQueryVehicleStatusRoutineAddress = 0x000D4320U;
inline constexpr std::uint32_t kPlayerGrenadeFatChildRoutineAddress = 0x00004D28U;
inline constexpr std::uint32_t kPlayerGrenadeNormalChildRoutineAddress = 0x00004D94U;
inline constexpr std::uint32_t kPlayerGrenadeChildSpawnAnchorAddress = 0x001013ECU;
inline constexpr std::uint16_t kPlayerGrenadeChildSpawnArg = 0x000EU;
inline constexpr std::uint32_t kPlayerGrenadeChildTailJumpAddress = 0x0009A2C4U;
inline constexpr std::uint32_t kPlayerInfiniteGrenadesAddress = 0x0010F001U;
inline constexpr std::uint8_t kPlayerInfiniteGrenadesBitMask = 0x04U;

struct PlayerVehicleOrAirborneQueryState {
    bool precheck_carry_set = false;   // Carry returned by jsr 0x0008F14C
    std::uint8_t slot_byte = 0U;       // d0.b after 0x0008F14C (0 -> 0x101494, nonzero -> 0x10153C)
    bool actor_active = false;         // Carry returned by jsr 0x000022D4 (1 = active)
    std::uint8_t flags_13 = 0U;        // 0x13(a0): bit 6 = grounded
    std::uint8_t flags_14 = 0U;        // 0x14(a0): bit 7 = disabled/inactive flag
    std::int32_t velocity_y_34 = 0;    // 0x34(a0): tst.l; bpl fail (must be < 0)
    std::uint8_t state_group_91 = 0U;  // 0x91(a0): != 3 required when field_9c == 0
    std::uint8_t field_9c = 0U;        // 0x9C(a0): nonzero returns early with d0 = field_9c, carry = true
};

struct PlayerVehicleOrAirborneQueryResult {
    std::uint32_t actor_address = 0U;  // 0 if precheck_carry_set, else 0x101494 / 0x10153C
    std::int8_t d0_result = -1;        // -1 on fail, field_9c if nonzero, 0 if airborne falling
    bool carry = false;                // true on match (ori #1, ccr), false on fail (moveq #-1, d0)
};

// P1 0x092174..0x0921DD: query whether player is riding/exiting (field_9c != 0) or airborne falling (vy < 0).
PlayerVehicleOrAirborneQueryResult query_player_vehicle_or_airborne_falling(
    const PlayerVehicleOrAirborneQueryState& state) noexcept;

struct PlayerStateGroupQueryResult {
    std::uint32_t actor_address = 0U;  // 0x00101494U if slot_byte == 0 else 0x0010153CU
    std::uint8_t state_group_91 = 0U;
};

// P1 0x0921DE..0x0921F1: return player state group byte 0x91(a0) for slot 0 vs nonzero.
PlayerStateGroupQueryResult read_player_state_group(
    std::uint8_t slot_byte,
    std::uint8_t p1_state_group_91,
    std::uint8_t p2_state_group_91) noexcept;

struct PlayerInvulnBlinkQueryState {
    std::uint16_t slot_word = 0U;      // andi.w #1, d0
    bool actor_active = false;         // jsr 0x000022D4 carry
    std::uint8_t flags_14 = 0U;        // 0x14(a0): bit 7
    std::uint16_t invuln_timer_82 = 0U;// 0x82(a0): tst.w / cmpi.w #0x10 / andi.w #1
    std::uint8_t flags_98 = 0U;        // 0x98(a0): bit 2
};

struct PlayerInvulnBlinkQueryResult {
    std::uint32_t actor_address = 0U;  // 0x00101494U or 0x0010153CU
    std::uint8_t invuln_active_d1 = 0U;// 0xFF if invuln_timer_82 != 0 else 0x00
    std::uint8_t flag_98_bit2_d2 = 0U; // 0xFF if (flags_98 & 4) != 0 else 0x00
    std::uint8_t blink_odd_d3 = 0U;    // 0xFF if invuln_timer_82 >= 0x10 && (invuln_timer_82 & 1) != 0 else 0x00
};

// P1 0x0921F2..0x092249: query player invulnerability/blink flags (d1, d2, d3 = 0x00 or 0xFF).
PlayerInvulnBlinkQueryResult query_player_invuln_blink_flags(
    const PlayerInvulnBlinkQueryState& state) noexcept;

struct PlayerWeaponIdIndexedResult {
    std::uint16_t slot = 0U;           // slot_word & 1
    std::uint32_t ram_address = 0U;    // 0x0010C346U + slot * 2U (exact 68k `add.w d0, d0; move.b 6(a4,d0.w), d7`)
    std::uint8_t weapon_id_d7 = 0U;
};

// P1 0x09224A..0x092259: indexed weapon ID read (preserves SNK `add.w d0, d0` stride-2 quirk into 0x10C346).
PlayerWeaponIdIndexedResult read_player_weapon_id_indexed(
    std::uint16_t slot_word,
    std::uint8_t byte_10c346,
    std::uint8_t byte_10c348) noexcept;

struct PlayerAimAngleState {
    std::uint8_t slot_byte = 0U;       // tst.b d0 -> 0x101494 / 0x10153C
    std::uint8_t flags_13 = 0U;        // bit 0 = facing left
    std::uint8_t field_8e = 0U;        // 0x8E(a0): == 0xFF skips vertical aim
    std::int8_t vertical_aim_90 = 0;   // 0x90(a0): > 0 -> 0x3C, < 0 -> 0xC4, 0 -> 0x00
};

struct PlayerAimAngleResult {
    std::uint32_t actor_address = 0U;
    std::uint8_t angle_d1 = 0U;        // right: 0x00/0x3C/0xC4; left: 0x80/0x44/0xBC
};

// P1 0x09225A..0x0922A5: compute mirrored aim angle in 256-unit circle from field_8e, vertical_aim_90, and facing.
PlayerAimAngleResult compute_player_aim_angle(const PlayerAimAngleState& state) noexcept;

struct PlayerMeleeTargetQueryState {
    std::uint16_t slot_word = 0U;       // andi.w #1, d0
    std::uint8_t expected_facing_d1 = 0U;// tst.b d1; sne d1
    bool actor_active = false;          // jsr 0x000022D4 carry
    std::uint8_t flags_13 = 0U;         // bit 0 = facing, bit 6 = grounded
    std::uint8_t flags_14 = 0U;         // bit 7 = disabled
    std::uint8_t state_group_91 = 0U;   // != 3 and != 2 required
    std::uint16_t slot_mask_word = 0U;  // *(uint16_t*)player_slot_mask_address(slot): must equal 0x0010
};

struct PlayerMeleeTargetQueryResult {
    std::uint32_t actor_address = 0U;
    std::uint32_t mask_address = 0U;    // 0 if failed before 0x09F192, else player_slot_mask_address(slot)
    std::int8_t d0_result = -1;         // 0 if eligible, -1 otherwise
    bool eligible = false;
};

// P1 0x0922A6..0x092323: query whether player is active, facing caller, grounded, non-fat/non-mummy, and only fire bit is set.
PlayerMeleeTargetQueryResult query_player_melee_target_eligible(
    const PlayerMeleeTargetQueryState& state) noexcept;

struct PlayerHudAmmoQueryState {
    std::uint16_t slot_word = 0U;        // passed to 0x0D4320, saved on stack, doubled into 0x10C34C + d1*2
    std::uint8_t vehicle_state_d0 = 0U;  // d0.b returned by jsr 0x000D4320 (0 or 5 -> player ammo)
    std::uint16_t player_ammo_word = 0U; // uint16_t at 0x10C34C + slot_word*2
};

struct PlayerHudAmmoQueryResult {
    bool use_player_ammo = false;
    std::uint32_t ammo_ram_address = 0U; // 0x10C34C + int16_t(slot_word * 2) if use_player_ammo, else 0
    std::uint16_t ammo_d7 = 0xFFFFU;     // player_ammo_word or 0xFFFF (moveq #-1, d7)
};

// P1 0x092324..0x09234B: read HUD weapon ammo word (0x10C34C + slot*2) when not in vehicle, else 0xFFFF.
PlayerHudAmmoQueryResult query_player_hud_ammo(const PlayerHudAmmoQueryState& state) noexcept;

struct PlayerDirectGrenadeInfoResult {
    std::uint16_t slot_d7 = 0U;            // slot_word & 1 (left in d7.w for callers like 0x0923C8)
    std::uint32_t count_ram_address = 0U;  // 0x0010C348U + slot_d7
    std::uint32_t type_ram_address = 0U;   // 0x0010C34AU + slot_d7
    std::uint8_t grenade_count_d0 = 0U;
    std::uint8_t grenade_type_d1 = 0U;
};

// P1 0x0923B0..0x0923C7: directly read player grenade count (0x10C348+slot) and type (0x10C34A+slot).
PlayerDirectGrenadeInfoResult read_player_direct_grenade_info(
    std::uint16_t slot_word,
    std::uint8_t grenade_count,
    std::uint8_t grenade_type) noexcept;

struct PlayerHudGrenadeQueryState {
    std::uint16_t slot_word = 0U;           // andi.w #1, d0
    std::uint8_t vehicle_state_d0 = 0U;     // d0.b from jsr 0x000D4320
    std::uint8_t vehicle_bombs_d1 = 0U;     // d1.b from jsr 0x000D4320
    std::uint8_t vehicle_bomb_type_d2 = 0U; // d2.b from jsr 0x000D4320
    std::uint16_t slot_mask_word = 0U;      // *(uint16_t*)player_slot_mask_address(slot), read only if vehicle_state_d0 == 1
    std::uint8_t flags_13 = 0U;             // 0x13(a0), read only if vehicle_state_d0 == 1 && (slot_mask_word & 2) != 0
    std::uint8_t player_grenade_count = 0U; // byte[0x10C348 + slot]
    std::uint8_t player_grenade_type = 0U;  // byte[0x10C34A + slot]
};

struct PlayerHudGrenadeQueryResult {
    bool use_player_grenades = false;
    bool checked_slot_mask = false;
    std::uint32_t mask_address = 0U;
    std::uint32_t actor_address = 0U;
    std::uint8_t count_d0 = 0U;
    std::uint8_t type_d1 = 0U;
    std::optional<PlayerDirectGrenadeInfoResult> direct_result{};
};

// P1 0x09234C..0x0923AF: choose between player grenades and vehicle bombs for HUD/throw checks.
PlayerHudGrenadeQueryResult query_player_hud_grenade_info(
    const PlayerHudGrenadeQueryState& state) noexcept;

struct PlayerShotCapCheckResult {
    std::uint16_t masked_slot_d0 = 0U;   // slot_word & 1
    std::uint32_t counter_address = 0U;  // 0x0010C340U + int16_t(index_d7) (exact 68k `cmpi.b #2, 0(a4,d7.w)`)
    bool below_cap_carry = false;        // C = 1 (bcs) iff shot_count < 2; C = 0 (bcc) iff shot_count >= 2
    bool equal_cap_zero = false;         // Z = 1 (beq) iff shot_count == 2
};

// P1 0x0923C8..0x0923D7: compare shot count counter byte against cap 2 (d0 &= 1, reads 0x10C340 + d7.w).
PlayerShotCapCheckResult check_player_shot_cap_two(
    std::uint16_t slot_word,
    std::uint16_t index_d7,
    std::uint8_t shot_count_byte) noexcept;

struct PlayerGrenadeChildSpawnState {
    std::uint16_t slot_word = 0U;        // andi.w #1, d0
    std::uint8_t flags_10f001 = 0U;      // bit 2 = infinite grenades (skips zero check & decrement)
    std::uint8_t grenade_count = 0U;     // byte[0x10C348 + slot]
    std::uint8_t state_group_91 = 0U;    // 0x91(player_actor): == 2 -> fat (0x00004D28), else normal (0x00004D94)
    std::uint8_t caller_field_5b = 0U;   // 0x5B(a6) copied to child 0x5B(a0)
};

struct PlayerGrenadeChildSpawnPlan {
    bool spawned = false;
    bool decremented_grenade = false;
    std::uint16_t slot = 0U;
    std::uint32_t grenade_ram_address = 0U; // 0x0010C348U + slot
    std::uint8_t next_grenade_count = 0U;
    std::uint32_t player_actor_address = 0U;
    std::uint32_t child_routine_address = 0U;  // 0x00004D28U or 0x00004D94U
    std::uint16_t child_spawn_arg_d0 = 0U;     // 0x000EU
    std::uint32_t child_spawn_anchor_a1 = 0U;  // 0x001013ECU
    std::uint8_t child_field_5b = 0U;
    std::uint16_t child_field_6c_word = 0U;    // slot
    std::uint8_t tail_d0_byte = 0U;            // 0
    std::uint32_t tail_jump_address = 0U;      // 0x0009A2C4U
};

// P1 0x0923D8..0x092461: check/consume grenade count (unless 0x10F001 bit 2 set) and spawn grenade child actor.
PlayerGrenadeChildSpawnPlan plan_player_consume_and_spawn_grenade_child(
    const PlayerGrenadeChildSpawnState& state) noexcept;

// --- Slice O: Player Object Module FX Actors & Animation Scripts (P1 0x096278..0x0966F3) ---
inline constexpr std::uint32_t kPlayerMummyWrapFxAnimScript = 0x00096278U;
inline constexpr std::uint16_t kPlayerMummyWrapFxPaletteId = 0x00B0U;
inline constexpr std::uint16_t kPlayerMummyWrapFxSoundId = 0x1085U;
inline constexpr std::uint32_t kPlayerMummyWrapFxAlignRoutine = 0x00003076U;
inline constexpr std::uint32_t kPlayerMummyWrapFxTickHandler = 0x000963FEU;
inline constexpr std::uint32_t kPlayerLandingDustFxAnimScript = 0x00096426U;
inline constexpr std::uint16_t kPlayerLandingDustFxPaletteId = 0x002DU;
inline constexpr std::uint32_t kPlayerLandingDustFxTickHandler = 0x00096488U;
inline constexpr std::uint32_t kPlayerDebrisFxAnimTable = 0x000964AEU;
inline constexpr std::uint32_t kPlayerDebrisFxPaletteTable = 0x00090E54U;
inline constexpr std::uint32_t kPlayerDebrisFxTickHandler = 0x00096514U;
inline constexpr std::uint32_t kPlayerDebrisFxCollisionRoutine = 0x00099D6AU;
inline constexpr std::int32_t kPlayerDebrisFxTerminalVy = static_cast<std::int32_t>(0xFFF00000U);
inline constexpr std::uint32_t kPlayerIndicatorArrowP1AnimScript = 0x00096570U;
inline constexpr std::uint32_t kPlayerIndicatorArrowP2AnimScript = 0x000965E4U;
inline constexpr std::uint16_t kPlayerIndicatorArrowP1PaletteId = 0x02A3U;
inline constexpr std::uint16_t kPlayerIndicatorArrowP2PaletteId = 0x02A2U;
inline constexpr std::uint32_t kPlayerIndicatorArrowWaitHandler = 0x000966B6U;
inline constexpr std::uint32_t kPlayerIndicatorArrowTickHandler = 0x000966CCU;
inline constexpr std::uint32_t kPlayerIndicatorArrowHelperRoutine = 0x0008091CU;

struct PlayerMummyWrapFxEntryPlan {
    std::uint16_t palette_id = 0U;          // 0x00B0 (jsr 0x00086098, d1=0)
    std::uint8_t palette_arg_d1 = 0U;       // 0
    std::uint32_t anim_script_a1 = 0U;      // 0x00096278
    std::uint16_t anim_speed_d0 = 0U;       // 0x0100 (jsr 0x00002A0E)
    std::uint8_t field_5e = 0U;             // 0
    std::uint32_t align_routine = 0U;       // 0x00003076 (d0=0, d1=0)
    std::uint16_t sound_id = 0U;            // 0x1085 (jsr 0x00002624)
    std::uint32_t next_handler = 0U;        // 0x000963FE (falls through)
};

// P1 0x0963C0..0x0963FD: initialize mummy-wrap FX child palette, anim 0x096278, sound 0x1085, and fall through to 0x0963FE.
PlayerMummyWrapFxEntryPlan plan_player_mummy_wrap_fx_entry() noexcept;

struct PlayerMummyWrapFxTickState {
    std::uint16_t parent_field_1e = 0U;     // 0x1E(parent) -> 0x1E(a6)
    std::uint8_t self_field_5e = 0U;        // 0x5E(a6) -> 0x5E(parent)
    bool anim_vm_carry = false;             // carry returned by jsr 0x00002A4E
};

struct PlayerMummyWrapFxTickResult {
    std::uint16_t out_self_field_1e = 0U;
    std::uint8_t out_parent_field_5e = 0U;
    bool calls_motion_refresh_2ed6 = true;
    bool despawns = false;                  // true -> jmp 0x000023B0
    std::uint32_t despawn_address = 0U;     // 0x000023B0 if despawns else 0
};

// P1 0x0963FE..0x096425: mirror parent field_1E / field_5E, refresh motion, step VM, and despawn on carry.
PlayerMummyWrapFxTickResult step_player_mummy_wrap_fx_frame(
    const PlayerMummyWrapFxTickState& state) noexcept;

struct PlayerLandingDustFxEntryPlan {
    std::uint32_t anim_script_a1 = 0U;      // 0x00096426
    std::uint16_t anim_speed_d0 = 0U;       // 0x0100 (jsr 0x00002A0E)
    std::uint16_t palette_id = 0U;          // 0x002D (jsr 0x00086098, d1=0)
    std::uint8_t palette_arg_d1 = 0U;       // 0
    std::uint32_t next_handler = 0U;        // 0x00096488 (falls through)
};

// P1 0x096464..0x096487: initialize heavy landing dust FX anim 0x096426 and palette 0x002D.
PlayerLandingDustFxEntryPlan plan_player_landing_dust_fx_entry() noexcept;

struct PlayerLandingDustFxTickResult {
    std::uint16_t out_self_field_1e = 0U;   // uint16_t(parent_field_1e - 1U)
    bool calls_motion_refresh_2ed6 = true;
    bool despawns = false;
    std::uint32_t despawn_address = 0U;     // 0x000023B0 if anim_vm_carry else 0
};

// P1 0x096488..0x0964AD: copy parent field_1E - 1, refresh motion, step VM, and despawn on carry.
PlayerLandingDustFxTickResult step_player_landing_dust_fx_frame(
    std::uint16_t parent_field_1e, bool anim_vm_carry) noexcept;

struct PlayerDebrisFxEntryPlan {
    std::uint32_t anim_script_a1 = 0U;      // big-endian u32 at P1 0x0964AE + field_6c*4
    std::uint16_t anim_speed_d0 = 0U;       // 0x0100
    std::uint16_t palette_id = 0U;          // big-endian u16 at P1 0x090E54 + field_6c*2
    std::uint8_t palette_arg_d1 = 0U;       // 0
    std::int32_t out_velocity_x_30 = 0;     // upper word set to +4 (right) or -4 (left), low word preserved
    std::int32_t out_velocity_y_34 = 0;     // upper word set to +4, low word preserved
    std::uint8_t out_bounce_count_7e = 1U;  // 1
    std::uint32_t next_handler = 0U;        // 0x00096514 (falls through)
};

// P1 0x0964BE..0x096513: initialize bouncing debris/hat FX anim + palette from P1 tables, velocities (+4 or -4, +4), bounce=1.
std::optional<PlayerDebrisFxEntryPlan> plan_player_debris_fx_entry(
    std::span<const std::uint8_t> p1,
    std::uint16_t field_6c_word,
    std::uint8_t flags_13,
    std::int32_t initial_velocity_x_30 = 0,
    std::int32_t initial_velocity_y_34 = 0) noexcept;

struct PlayerDebrisFxTickState {
    std::int32_t velocity_x_30 = 0;            // 0x30(a6) before easing
    std::int32_t velocity_y_34 = 0;            // 0x34(a6) before easing
    std::uint8_t post_collision_flags_13 = 0U; // 0x13(a6) after jsr 0x00099D6A (bit 6 = grounded)
    std::uint8_t bounce_count_7e = 0U;         // 0x7E(a6)
    std::uint16_t post_collision_y_40 = 0U;    // 0x40(a6) after collision & anim VM
};

struct PlayerDebrisFxTickResult {
    std::int32_t eased_velocity_x_30 = 0;   // vx - (vx >> 4)
    std::int32_t pre_collision_vy_34 = 0;   // vy + ((0xFFF00000 - vy) >> 4), saved on stack before 0x099D6A
    std::int32_t out_velocity_y_34 = 0;     // -pre_collision_vy on bounce, pre_collision_vy otherwise
    std::uint8_t out_bounce_count_7e = 0U;  // decremented if grounded
    bool bounced = false;
    bool ran_anim_vm_2a4e = false;
    bool despawns = false;                  // true on grounded bounce borrow OR signed16(y_40 - 0x0100) < 0
    std::uint32_t despawn_address = 0U;     // 0x000023B0 if despawns else 0
};

// P1 0x096514..0x09656F: ease debris velocities, bounce on grounded bit 6 while bounce_count != 0, step VM, despawn if y < 0x0100.
PlayerDebrisFxTickResult step_player_debris_fx_frame(
    const PlayerDebrisFxTickState& state) noexcept;

struct PlayerIndicatorArrowFxEntryPlan {
    std::uint16_t out_field_64 = 0xFFFEU;
    std::uint16_t out_field_1e = 0xFFFEU;
    std::uint16_t palette_id = 0U;          // 0x02A3 (slot==0) or 0x02A2 (slot!=0)
    std::uint8_t palette_arg_d1 = 0U;       // 0
    std::uint32_t anim_script_a1 = 0U;      // 0x00096570 (slot==0) or 0x000965E4 (slot!=0)
    std::uint16_t anim_speed_d0 = 0x0100U;
    std::uint32_t next_handler = 0U;        // 0x000966B6 (falls through)
};

// P1 0x096658..0x0966B5: initialize 1P/2P indicator arrow FX palette and anim script from parent slot 0x6E.
PlayerIndicatorArrowFxEntryPlan plan_player_indicator_arrow_fx_entry(
    std::uint16_t parent_slot_6e) noexcept;

struct PlayerIndicatorArrowFxWaitResult {
    bool parent_grounded = false;
    bool advances_to_tick = false;          // true if (parent_flags_13 & 0x40) != 0 -> installs 0x000966CC & falls through
    std::uint32_t next_handler = 0U;        // 0x000966CC if advances, else 0x000966B6
};

// P1 0x0966B6..0x0966CB: wait until parent grounded bit 6 is set, then advance to 0x000966CC.
PlayerIndicatorArrowFxWaitResult step_player_indicator_arrow_fx_wait_grounded(
    std::uint8_t parent_flags_13) noexcept;

struct PlayerIndicatorArrowFxTickResult {
    std::uint32_t helper_routine = 0U;      // 0x0008091C
    std::uint16_t out_x_3c = 0U;            // copied from parent 0x3C
    std::uint16_t out_y_40 = 0U;            // copied from parent 0x40
    bool despawns = false;                  // true if anim_vm_carry -> jmp 0x000023B0
    std::uint32_t despawn_address = 0U;     // 0x000023B0 if despawns else 0
};

// P1 0x0966CC..0x0966F3: call 0x0008091C, copy parent X/Y, step VM, and despawn on carry.
PlayerIndicatorArrowFxTickResult step_player_indicator_arrow_fx_frame(
    std::uint16_t parent_x_3c, std::uint16_t parent_y_40, bool anim_vm_carry) noexcept;

// --- Slice P: Stage Layer Management, Scrolling, Sprite-Hide & Window Clipping (P1 0x0966F4..0x096C61) ---
inline constexpr std::uint32_t kStageLayerMotionResetRoutine = 0x00002E7CU;
inline constexpr std::uint32_t kStageLayerFullRedrawAddress = 0x00096F36U;
inline constexpr std::uint32_t kStageLayerClipMapAddress = 0x00096C62U;
inline constexpr std::uint32_t kStageLayerLspcPortAddress = 0x003C0000U;
inline constexpr std::uint32_t kStageLayerWatchdogAddress = 0x00300001U;

struct StageLayerHeightRecord {
    std::uint16_t start_col = 0U;   // +0x00(a2)
    std::int8_t top_row = 0;        // +0x02(a2) (ext.w; neg.w; addq #1; add origin_y_32; lsl.b #3)
    std::uint8_t height = 0U;       // +0x03(a2) (>= 0x20 -> 0x0021)
};

struct StageLayerColumnHeightState {
    std::uint32_t height_table_cursor_3c = 0U; // 0xFFFFFFFF -> no-op; 0 -> full height 0x0021; else 1-based record index (1 = records[0])
    std::uint16_t map_width_cols = 0U;         // 0x08(a1)
    std::int16_t origin_y_32 = 0;              // 0x32(a0)
    std::uint8_t flags_80 = 0U;                // bit 3: clear height byte on out-of-bounds col
    std::array<std::uint16_t, 32> column_heights_40{}; // 0x40..0x7F(a0)
};

// P1 0x0966F4..0x09679F: update 32-slot column height ring buffer from column height records (or full/oob fallback).
std::uint32_t update_stage_layer_column_heights(
    StageLayerColumnHeightState& layer,
    std::span<const StageLayerHeightRecord> records,
    std::uint16_t raw_col_d0,
    std::uint16_t count_d2,
    std::uint16_t start_slot_d4) noexcept;

struct StageLayerLspcWrite {
    std::uint16_t vram_address = 0U;
    std::uint16_t data = 0U;
};

struct StageLayerHideSpritesPlan {
    std::uint8_t out_flags_80 = 0U;            // flags_80 & 0xFE
    bool emitted_writes = false;               // false if int16_t(sprite_base_2a) < 0
    std::array<StageLayerLspcWrite, 64> writes{}; // 32 alternating (SCB3=0x0000, SCB2=0x0FFF) pairs
};

// P1 0x09684A..0x096A73: clear flags_80 bit 0 and unrolled LSPC sprite clear across 32 hardware sprite slots.
StageLayerHideSpritesPlan plan_stage_layer_hide_sprites(
    std::uint8_t flags_80, std::int16_t sprite_base_2a) noexcept;

struct StageLayerClearVramStripsPlan {
    bool emitted_writes = false;            // false if int16_t(sprite_base_2a) < 0
    std::uint16_t start_vram_address = 0U;  // uint16_t((sprite_base_2a + 1) << 6)
    std::uint16_t word_count = 0U;          // 2048 (1024 pairs of 0x0000 words)
    bool kicks_watchdog = false;            // writes 0x00300001
};

// P1 0x096B50..0x096B85: clear 1024 SCB1 pairs (2048 words) starting at ((sprite_base + 1) << 6) and kick watchdog.
StageLayerClearVramStripsPlan plan_stage_layer_clear_vram_strips(
    std::int16_t sprite_base_2a) noexcept;

struct StageLayerResetPlan {
    std::int16_t sprite_base_2a = 0;
    std::uint32_t motion_reset_routine = kStageLayerMotionResetRoutine; // jsr 0x00002E7C
    std::uint32_t map_descriptor_2c = 0U;
    std::int16_t scale_x_26 = 0x0100;
    std::int16_t scale_y_28 = 0x0100;
    std::int16_t origin_x_30 = 0;
    std::int16_t origin_y_32 = 0;
    std::int16_t window_x_34 = 0;
    std::int16_t window_y_36 = 0;
    std::int16_t prev_window_x_38 = 0;
    std::int16_t prev_window_y_3a = 0;
    std::uint32_t height_table_3c = 0U;
    std::uint8_t flags_80_before_hide = 0x06U;
    std::uint8_t flags_80_after_hide = 0x06U;  // 0x06 & 0xFE == 0x06
    StageLayerClearVramStripsPlan clear_vram_plan{};
    StageLayerHideSpritesPlan hide_sprites_plan{};
    std::array<std::uint16_t, 32> column_heights_40{}; // all 0
};

// P1 0x0967A0..0x09683F: reset layer motion/scales/origins/heights, invoke strip clear + hide sprites.
StageLayerResetPlan reset_stage_layer_state(std::int16_t sprite_base_2a) noexcept;

// P1 0x096840..0x096841: 2-byte no-op rts stub between reset_stage_layer_state and enable_stage_layer_flag.
constexpr void stage_layer_noop_stub() noexcept {}

// P1 0x096842..0x096849: set flags_80 bit 0 (ori.b #1, 0x80(a0)).
std::uint8_t enable_stage_layer_flag(std::uint8_t flags_80) noexcept;

struct StageLayerOriginShiftResult {
    std::int16_t origin_x_30 = 0;         // signed12(origin_x_30 + delta_x)
    std::int16_t origin_y_32 = 0;         // signed12(origin_y_32 + delta_y)
    std::int16_t window_x_34 = 0;         // copied from prev_window_x_38
    std::int16_t window_y_36 = 0;         // copied from prev_window_y_3a
    std::uint32_t tail_branch_address = kStageLayerFullRedrawAddress; // bra.w 0x00096F36
};

// P1 0x096AAA..0x096AD1: add 12-bit signed origin deltas, restore prev window, and branch to 0x00096F36.
StageLayerOriginShiftResult shift_stage_layer_origin(
    std::int16_t origin_x_30, std::int16_t origin_y_32,
    std::int16_t prev_window_x_38, std::int16_t prev_window_y_3a,
    std::int16_t delta_x_d0, std::int16_t delta_y_d1) noexcept;

struct StageLayerTileCoords {
    std::int16_t col_d4 = 0;              // signed12(raw_x_d0 + origin_x_30)
    std::int16_t row_d5 = 0;              // signed12(-raw_y_d1 + origin_y_32)
};

// P1 0x096AD2..0x096AE9: map tile coords by adding 12-bit signed origin (negating Y).
StageLayerTileCoords compute_stage_layer_tile_coords(
    std::int16_t origin_x_30, std::int16_t origin_y_32,
    std::int16_t raw_x_d0, std::int16_t raw_y_d1) noexcept;

// P1 0x096AEA..0x096B11: compute vx=(int16_t(dx>>8))*scale_x, vy=(int16_t(dy>>8))*scale_y, then advance_motion.
void advance_stage_layer_scroll_velocity(
    MotionNode& node, std::int16_t scale_x_26, std::int16_t scale_y_28,
    std::int32_t delta_x_d0, std::int32_t delta_y_d1,
    std::optional<ParentMotion> parent, std::uint8_t frame_stamp) noexcept;

// P1 0x096B12..0x096B3D: set local_x/local_y, zero velocities and fractional_carry (0x24), then refresh_motion.
void set_stage_layer_position(
    MotionNode& node, std::uint32_t pos_x_d0, std::uint32_t pos_y_d1,
    std::optional<ParentMotion> parent, std::uint8_t frame_stamp) noexcept;

// P1 0x096B86..0x096BCF: mask all 32 column_heights_40 words with 0xFF00 (clear low height byte).
void clear_stage_layer_column_height_bytes(std::array<std::uint16_t, 32>& column_heights_40) noexcept;

struct StageLayerRectVisibilityResult {
    std::uint16_t flags_d7 = 0U;          // hi byte 0xFF if X outside [0, 32), lo byte 0xFF if Y outside [0, 32)
    bool x_out_of_bounds = false;
    bool y_out_of_bounds = false;
};

// P1 0x096BD0..0x096C0F: exact 16-bit 68k bounds check against window_x_34 / window_y_36.
StageLayerRectVisibilityResult check_stage_layer_rect_visible(
    std::int16_t window_x_34, std::int16_t window_y_36,
    std::int16_t width_d2, std::int16_t height_d3,
    std::int16_t dst_x_d4, std::int16_t dst_y_d5) noexcept;

struct StageLayerWindowRectClip {
    bool visible = false;                 // true -> bra.w 0x00096C62 (clip_stage_map), false -> rts
    std::int16_t map_x_d0 = 0;
    std::int16_t map_y_d1 = 0;
    std::int16_t width_d2 = 0;
    std::int16_t height_d3 = 0;
    std::int16_t dst_x_d4 = 0;
    std::int16_t dst_y_d5 = 0;
    std::uint32_t next_address = 0U;      // 0x00096C62 if visible else 0
};

// P1 0x096C10..0x096C61: exact 16-bit 68k window clip feeding clip_stage_map (0x00096C62).
StageLayerWindowRectClip clip_stage_layer_window_rect(
    std::int16_t window_x_34, std::int16_t window_y_36,
    std::int16_t map_x_d0, std::int16_t map_y_d1,
    std::int16_t width_d2, std::int16_t height_d3,
    std::int16_t dst_x_d4, std::int16_t dst_y_d5) noexcept;

// --- Slice Q: Stage Layer Scroll Streamer, Blank-Rect Clear, Pixel Latch & LSPC Emitter (P1 0x096D68..0x09745D) ---
inline constexpr std::size_t kStageLayerStateCopyBytes = 0x1086U;
inline constexpr std::uint16_t kStageLayerLspcScb4BaseOffset = 0x8401U;
inline constexpr std::uint16_t kStageLayerLspcScb3BaseOffset = 0x8201U;
inline constexpr std::uint16_t kStageLayerLspcColumnStep = 0x0800U;
inline constexpr std::uint16_t kStageLayerLspcClipBias = 0x0400U;
inline constexpr std::uint16_t kStageLayerLspcVisibleLimit = 0xA000U;

struct StageMapClearRectVramPlan {
    std::uint16_t watchdog_kick_count = 0U;   // width columns (1 kick per column)
    FrameList<StageLayerLspcWrite> writes;  // 2 writes (addr, 0) & (addr+1, 0) per cell
};

// P1 0x096D68..0x096DCD: clear a clipped width x height rectangle of SCB1 tiles to 0x0000.
StageMapClearRectVramPlan plan_stage_map_clear_rect_vram(
    std::int16_t sprite_base_2a,
    const std::array<std::uint16_t, 32>& column_heights_40,
    std::uint16_t width_d2,
    std::uint16_t height_d3,
    std::uint16_t ring_x_d4,
    std::uint16_t ring_y_d5);

// P1 0x096E38..0x096E3B: bra.w 0x00096E70 after terrain_auxiliary_upload finishes.
constexpr std::uint32_t stage_terrain_upload_exit_target() noexcept { return 0x00096E70U; }

// P1 0x096E70..0x096E7B: ori #1,ccr; rts (0x096E70) vs andi #0xFE,ccr; rts (0x096E76).
constexpr bool stage_map_upload_return_carry(bool succeeded) noexcept { return succeeded; }

struct StageLayerRectCall {
    std::int16_t map_x_d0 = 0;
    std::int16_t map_y_d1 = 0;
    std::uint16_t width_d2 = 0U;
    std::uint16_t height_d3 = 0U;
    std::int16_t dst_x_d4 = 0;
    std::int16_t dst_y_d5 = 0;
    bool updates_column_heights = false;
    bool calls_clip_and_upload = false;
};

struct StageLayerDrawRectAndSyncPlan {
    bool executed = false;                // false if descriptor_2c == 0
    StageLayerRectCall rect{};            // calls 0x0966F4 then 0x096C62
    std::int16_t window_x_34 = 0;         // synced to 0x34 and 0x38 via stage_window_origin
    std::int16_t window_y_36 = 0;         // synced to 0x36 and 0x3A via stage_window_origin
};

// P1 0x096E7C..0x096ECF: compute dst=(d0+origin_x, -d1+origin_y), plan height+upload, and sync window_x/y.
StageLayerDrawRectAndSyncPlan plan_stage_layer_draw_rect_and_sync(
    std::uint32_t descriptor_2c,
    std::int16_t origin_x_30, std::int16_t origin_y_32,
    std::uint32_t world_x_14, std::uint32_t world_y_18,
    std::int16_t map_x_d0, std::int16_t map_y_d1,
    std::uint16_t width_d2, std::uint16_t height_d3) noexcept;

struct StageLayerFullRedrawPlan {
    bool executed = false;                // false if descriptor_2c == 0
    std::int16_t window_x_34 = 0;         // stored to 0x34 and 0x38
    std::int16_t window_y_36 = 0;         // stored to 0x36 and 0x3A
    StageLayerRectCall rect{};            // 32x32 redraw calling 0x0966F4, watchdog, then bra.w 0x096C62
    bool kicks_watchdog = false;
};

// P1 0x096ED0..0x096F35: sync stage_window_origin, plan full 32x32 column-height update, watchdog kick, and clip/upload.
StageLayerFullRedrawPlan plan_stage_layer_full_redraw(
    std::uint32_t descriptor_2c,
    std::int16_t origin_x_30, std::int16_t origin_y_32,
    std::uint32_t world_x_14, std::uint32_t world_y_18) noexcept;

struct StageLayerScrollUpdateState {
    std::uint32_t descriptor_2c = 0U;
    std::uint32_t world_x_14 = 0U;
    std::uint32_t world_y_18 = 0U;
    std::int16_t origin_x_30 = 0;
    std::int16_t origin_y_32 = 0;
    std::int16_t window_x_34 = 0;
    std::int16_t window_y_36 = 0;
    std::int16_t prev_window_x_38 = 0;
    std::int16_t prev_window_y_3a = 0;
    std::uint8_t flags_80 = 0U;           // bit 1: upload horizontal strip; bit 2: process vertical scroll
};

struct StageLayerScrollUpdatePlan {
    bool executed = false;                // false if descriptor_2c == 0
    std::int16_t out_window_x_34 = 0;
    std::int16_t out_prev_window_x_38 = 0;
    std::int16_t out_window_y_36 = 0;
    std::int16_t out_prev_window_y_3a = 0;
    std::optional<StageLayerRectCall> horizontal_strip{};
    std::optional<StageLayerRectCall> vertical_strip{};
};

// P1 0x096F36..0x09701B: stream newly exposed horizontal and/or vertical 16x16 tile strips on camera scroll.
StageLayerScrollUpdatePlan plan_stage_layer_scroll_update(
    const StageLayerScrollUpdateState& state) noexcept;

// P1 0x09701C..0x097037: copy all 0x1086 bytes of a stage layer while preserving dst[0x2A..0x2B].
bool copy_stage_layer_state_preserving_sprite_base(
    std::span<const std::uint8_t> src,
    std::span<std::uint8_t> dst) noexcept;

struct StageLayerLatchedScrollPixels {
    std::int16_t render_x_82 = 0;         // int16_t((world_x >> 16) - (carry_25 & 1))
    std::int16_t render_y_84 = 0;         // int16_t((world_y >> 16) - ((carry_25 >> 1) & 1))
};

// P1 0x097038..0x097057: latch integer scroll pixels applying carry bits 0 and 1 via subx.w.
StageLayerLatchedScrollPixels latch_stage_layer_scroll_pixels(
    std::uint32_t world_x_14, std::uint32_t world_y_18, std::uint8_t carry_25) noexcept;

// P1 0x09AC1E..0x09AC4F: latch the four fixed stage layers in order.
std::array<StageLayerLatchedScrollPixels,4> latch_stage_scroll_layers_in_work_ram(CartridgeRam& ram) noexcept;

struct StageLayerEmitLspcSpritesPlan {
    bool emitted_writes = false;              // false if (flags_80 & 1) == 0 || sprite_base_2a < 0
    std::array<StageLayerLspcWrite, 64> writes{}; // 32 alternating (SCB4 X, SCB3 Y/height) pairs
};

// P1 0x097058..0x09745D: emit 32 unrolled Neo Geo LSPC SCB4/SCB3 sprite-strip register writes.
StageLayerEmitLspcSpritesPlan plan_stage_layer_emit_lspc_sprites(
    std::uint8_t flags_80,
    std::int16_t sprite_base_2a,
    std::int16_t render_x_82,
    std::int16_t render_y_84,
    const std::array<std::uint16_t, 32>& column_heights_40) noexcept;

// P1 0x09AC50..0x09AC81: emit the four fixed stage layers (0x10C538, 0x10D5BE, 0x10E644,
// 0x10E6CA) in ROM order through 0x097058, reading +0x80 flags, +0x2A sprite base, +0x82/+0x84
// latched render position and the 32 column heights at +0x40. Returns which layers emitted;
// each logical SCB4/SCB3 pair goes to lspc_write as (VRAM address, data) in bus order.
std::array<bool, 4> emit_stage_layers_lspc_in_work_ram(
    CartridgeRam& ram, const std::function<void(std::uint16_t,std::uint16_t)>& lspc_write);

// --- Mission raster shimmer on stage layer 0x10D5BE (P1 0x0537D6..0x053B61) ---
inline constexpr std::uint32_t kRasterShimmerInstallAddress = 0x000537D6U;
inline constexpr std::uint32_t kRasterShimmerVblankCallback = 0x000537ECU;
inline constexpr std::uint32_t kRasterShimmerTimerCallback = 0x00053A9EU;
inline constexpr std::uint32_t kRasterShimmerWobbleTableAddress = 0x00053A8EU;  // 16 signed bytes in P1
inline constexpr std::size_t kRasterShimmerColumns = 21U;

// P1 0x0537D6..0x0537EB: install the timer (0x10000A) and VBlank user (0x100006) callbacks.
void install_raster_shimmer_callbacks_in_work_ram(CartridgeRam& ram) noexcept;

struct RasterShimmerVblankResult {
    bool timer_armed = false;  // LSPC timer started for this frame (line budget > 0)
    std::uint16_t line_budget_105be8 = 0U;
};

// P1 0x0537EC..0x053A8D: VBlank user callback. Arms or disarms the LSPC timer from the layer's
// screen Y (0x10D5D6) and the 0x100001 video-mode flag, advances the wobble state at
// 0x105BE2/0x105BE4 (mixing in D2 of the interrupted code, which the host must supply), and
// rebuilds the 21 (SCB3 address, Y/height) word pairs at 0x105BEA from layer 0x10D5BE.
// Hardware word writes (0x3C0006 mode, 0x3C0008/0x3C000A timer reload) go to reg_write in
// ROM order.
RasterShimmerVblankResult run_raster_shimmer_vblank_in_work_ram(
    CartridgeRam& ram, std::uint32_t interrupted_d2,
    const std::function<void(std::uint32_t,std::uint16_t)>& reg_write);

struct RasterShimmerTimerResult {
    bool valid = false;
    bool budget_expired = false;  // timer disabled; the 21 rows are rewritten without offset
    std::int16_t offset = 0;      // wobble offset added to each Y/height word (table byte << 7)
};

// P1 0x053A9E..0x053B61: LSPC timer callback. Subtracts 4 from the line budget at 0x105BE8;
// on borrow clears 0x100013 bit 4 and writes 0x3C0006, else advances the byte phase at
// 0x105BE6 and reads the P1 wobble table. Then writes the 21 stored pairs as long writes to
// 0x3C0000 (address word, then data word plus the offset) through reg_write.
RasterShimmerTimerResult run_raster_shimmer_timer_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    const std::function<void(std::uint32_t,std::uint16_t)>& reg_write);

// --- IRQ handler compositions (P1 0x000EDE..0x000FB9) ---
// Host services for the interrupt handlers. Register writes (0x3C000C ack, 0x3C0004 modulus,
// 0x2FFFF0 P2 bank, 0x3C0000 VRAM address) go to reg_write in ROM order. Each run_* callback
// must perform the named routine against the same work RAM before returning; returning false
// makes the handler result invalid (earlier effects stay applied).
struct IrqHandlerHost {
    std::function<void(std::uint32_t, std::uint16_t)> reg_write;
    std::function<std::uint16_t()> read_lspc_mode;             // VBlank only: word read from 0x3C0006
    std::function<bool(std::uint32_t)> run_callback;           // user callback at the given address
    std::function<bool()> run_game_tick;                       // VBlank only: P1 0x001450
    std::function<bool()> run_system_io;                       // VBlank only: BIOS SYSTEM_IO (0xC0044A)
};

struct IrqHandlerResult {
    bool valid = false;
    bool game_running = false;        // 0x10FD80 bit 7 set; otherwise the BIOS path was taken
    std::uint32_t callback = 0U;      // pointer read from 0x100006 (VBlank) or 0x10000A (timer)
    std::uint16_t saved_vram_address_100010 = 0U;
    std::uint16_t saved_bank_100014 = 0U;
    std::uint8_t pal_flag_100001 = 0U;  // VBlank only
};

// P1 0x000EDE..0x000F53 (vector 0x64; 0x000FAE..0x000FB9, vector 0x6C, enters at 0x000EE6 after
// acknowledging with 6): acknowledge, then either jump to BIOS SYSTEM_INT1 (0x10FD80 bit 7 clear;
// returned as game_running = false) or save the 0x100010/0x100014 mirrors, call the user
// callback [0x100006], the game tick and SYSTEM_IO, write 0x3C0004 = 0, set 0x100001 from bit 3
// of the 0x3C0006 read, then restore 0x100014 (also to 0x2FFFF0) and 0x100010 (also to 0x3C0000).
IrqHandlerResult run_irq_vblank_with_host_in_work_ram(
    CartridgeRam& ram, const IrqHandlerHost& host, std::uint16_t ack_mask = 0x0004U);

// P1 0x000F54..0x000FAD (vector 0x68): LSPC timer interrupt. With 0x10FD80 bit 7 clear it only
// acknowledges (0x3C000C = 2). Otherwise it saves the mirrors, acknowledges, calls [0x10000A],
// writes 0x3C0004 = 0 and restores the mirrors and their registers as the VBlank handler does.
IrqHandlerResult run_irq_timer_with_host_in_work_ram(CartridgeRam& ram, const IrqHandlerHost& host);

// --- Stage layer scroll streaming on work RAM (P1 0x0966F4..0x09679F, 0x096C62..0x096E7B,
// 0x096F36..0x09701B, 0x09B3C6..0x09B3F7) ---
// ROM reads go through the CPU map: P1 below 0x100000, work RAM at 0x100000..0x10FFFF and the
// P2 window 0x200000..0x2FFFFF using the bank in the 0x100014 mirror. Hardware writes go to
// reg_write: LSPC words to 0x3C0000/0x3C0002 and watchdog bytes to 0x300001, in ROM order.
// Path counters for evidence reporting; they do not affect behaviour.
struct StageLayerScrollCoverage {
    std::uint32_t horizontal = 0U, vertical = 0U;              // scroll strips requested
    std::uint32_t height_columns = 0U, height_out_of_map = 0U, height_full = 0U, height_records = 0U,
                  height_tall = 0U, cursor_steps = 0U;
    std::uint32_t rects_drawn = 0U, rects_clipped_out = 0U, rects_trimmed = 0U;
    std::uint32_t tile_columns = 0U, blank_columns = 0U, terrain_columns = 0U, terrain_clear_columns = 0U;
};

struct StageLayerRamContext {
    CartridgeRam& ram;
    std::span<const std::uint8_t> p1;
    std::span<const std::uint8_t> p2;
    std::function<void(std::uint32_t, std::uint16_t)> reg_write;
    StageLayerScrollCoverage* coverage = nullptr;
};

// P1 0x0966F4..0x09679F on the layer at layer_address: D0 raw 12-bit column, D2 count (1..),
// D4 first ring slot. Walks the 4-byte height records from the cursor at +0x3C and stores the
// final cursor. Returns false on an unreadable address or count 0 (the ROM would loop 65,536 times).
bool update_stage_layer_column_heights_in_work_ram(StageLayerRamContext& context,
    std::uint32_t layer_address, std::uint16_t raw_col_d0, std::uint16_t count_d2, std::uint16_t start_slot_d4);

// P1 0x096C62..0x096E7B on the layer at layer_address with descriptor [layer + 0x2C]: clip the
// rectangle, upload SCB1 tile pairs (or zeros for the -1 map sentinel), then upload (or clear)
// auxiliary terrain bytes at layer + 0x86. Returns the ROM's carry (true = drawn), or nullopt
// when a read is outside the modelled map.
std::optional<bool> draw_stage_layer_rect_in_work_ram(StageLayerRamContext& context,
    std::uint32_t layer_address, std::uint16_t raw_x_d0, std::uint16_t raw_y_d1, std::uint16_t width_d2,
    std::uint16_t height_d3, std::uint16_t ring_x_d4, std::uint16_t ring_y_d5);
// The same with an explicit map descriptor in A1 (e.g. the 0x053606 overlay patch map 0x0531F6).
// The 68000's cycles in it, through the RTS: map size, the layer's +0x2A, the map and the terrain bytes (0: none, -1: cleared).
std::uint32_t stage_layer_rect_cycles(std::uint16_t columns, std::uint16_t rows, std::uint16_t base, std::uint32_t map,
    std::uint32_t terrain, std::uint16_t raw_x_d0, std::uint16_t raw_y_d1, std::uint16_t width_d2, std::uint16_t height_d3) noexcept;
std::optional<bool> draw_stage_layer_rect_with_descriptor_in_work_ram(StageLayerRamContext& context,
    std::uint32_t layer_address, std::uint32_t descriptor_a1, std::uint16_t raw_x_d0, std::uint16_t raw_y_d1,
    std::uint16_t width_d2, std::uint16_t height_d3, std::uint16_t ring_x_d4, std::uint16_t ring_y_d5);

// P1 0x096F36..0x09701B: recompute the layer's window from +0x14/+0x18, then stream the newly
// exposed column strip (heights always; tiles when +0x80 bit 1 is set) and, when bit 2 is set,
// the exposed row strip.
bool update_stage_layer_scroll_in_work_ram(StageLayerRamContext& context, std::uint32_t layer_address);

// P1 0x09B3C6..0x09B3F7: run the scroll update for layers 0x10C538, 0x10D5BE, 0x10E644, 0x10E6CA.
bool update_stage_layers_scroll_in_work_ram(StageLayerRamContext& context);

// --- Stage camera on work RAM (P1 0x09AC82..0x09B17F, 0x09B228..0x09B381) ---
// State lives at A5 = 0x108000: +0x6750/+0x6754 layer override deltas, +0x6758..+0x675B per-layer
// override bits, +0x675C/+0x675D auto-scroll flags with +0x675E/+0x6762 auto deltas, +0x676A/+0x676E
// layer-space camera, +0x6772/+0x6776 frame delta, +0x677E/+0x6782 (shaken) and +0x6786/+0x678A
// previous, +0x6790/+0x6794 world position (16.16), +0x6798/+0x679C negated delta, +0x67A0 path
// progress (monotonic), +0x67A4 path length, +0x67A8/+0x67AC path origin, +0x67B0..+0x67B6 bounds
// (left, top, right, bottom; 0x8000 = none), +0x67B8 path mode, +0x67BE progress limit (-1 = none)
// with +0x67C2..+0x67C8 bound overrides, +0x67CA..+0x67D0 effective bounds, +0x67D2 shake.
inline constexpr std::uint32_t kStageCameraAddress = 0x00108000U;

struct StageCameraPathPoint {
    std::uint32_t x_d2 = 0U;
    std::uint32_t y_d3 = 0U;
};

// P1 0x09AFE6..0x09B051: progress along the path for a world position, clamped to [0, length].
std::uint32_t stage_camera_path_progress(const CartridgeRam& ram, std::uint32_t x_d0, std::uint32_t y_d1) noexcept;

// P1 0x09B052..0x09B131: world position at a progress value for path modes 0..7 (4..7 diagonal).
// Modes 8 and above reach `trap #15` in the ROM and are rejected.
std::optional<StageCameraPathPoint> stage_camera_path_point(const CartridgeRam& ram, std::uint32_t progress_d7) noexcept;

// P1 0x09AE3C..0x09AFE5: move the camera by (d0, d1), advance path progress (capped by the
// progress limit, which also swaps in its bound overrides), clamp against the bounds relative to
// the path point in the direction of motion, and publish layer-space positions and deltas.
// Rejects path modes >= 8 without mutating RAM.
bool follow_stage_camera_in_work_ram(CartridgeRam& ram, std::uint32_t d0, std::uint32_t d1) noexcept;

// P1 0x096AEA..0x096B11 on work RAM: +0x08 = int16(d0 asr 8) * +0x26, +0x0C = int16(d1 asr 8) * +0x28
// (muls.w), then advance_motion (P1 0x002F4A). Fails without mutating if the motion step rejects the node.
bool advance_stage_layer_scroll_velocity_in_work_ram(CartridgeRam& ram, std::uint32_t layer_a0,
    std::uint32_t d0, std::uint32_t d1) noexcept;

// P1 0x09B146..0x09B17F: shake = clamp(shake - (2 * shake - (shake asr 4)), +/-0x80000).
void decay_stage_camera_shake_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x09B228..0x09B381 (up to the 0x10F000 checks before the camera script): auto-scroll
// deltas replace (d0, d1) per +0x675C bits, follow, then per layer (0x10C538, 0x10D5BE,
// 0x10E644, 0x10E6CA) velocity from the camera delta or its override scaled by +0x26/+0x28
// (P1 0x096AEA) and advance_motion, then shake decay. Commits only if every step succeeds.
bool tick_stage_camera_layers_in_work_ram(CartridgeRam& ram, std::uint32_t d0, std::uint32_t d1) noexcept;

// P1 0x09AC82..0x09AC9B: limit = d0.w << 16 and bound overrides d1..d4 (0x8000 = keep).
void set_stage_camera_progress_limit_in_work_ram(CartridgeRam& ram, std::uint16_t d0, std::uint16_t d1,
    std::uint16_t d2, std::uint16_t d3, std::uint16_t d4) noexcept;
// P1 0x09AC9C..0x09ACBD: carry set when a limit is set and progress has reached it (unsigned).
bool stage_camera_progress_limit_reached(const CartridgeRam& ram) noexcept;
// P1 0x09ACBE..0x09ACC3: +0x675C = d0.b.
void set_stage_camera_auto_flags_in_work_ram(CartridgeRam& ram, std::uint8_t d0) noexcept;
// P1 0x09ACC4..0x09AD2F: unless +0x675C is set, mark +0x675D and auto-scroll 3 px/frame along the path mode.
void start_stage_camera_auto_scroll_in_work_ram(CartridgeRam& ram) noexcept;
// P1 0x09AD30..0x09AD45: if +0x675D is set, clear it and +0x675C.
void stop_stage_camera_auto_scroll_in_work_ram(CartridgeRam& ram) noexcept;
// P1 0x09AD46..0x09AD87: store d0.b in the layer's override byte; other addresses are ignored.
void set_stage_camera_layer_override_in_work_ram(CartridgeRam& ram, std::uint32_t layer_a0, std::uint8_t d0) noexcept;
// P1 0x09AD88..0x09AD8F: limit = -1.
void clear_stage_camera_progress_limit_in_work_ram(CartridgeRam& ram) noexcept;
// P1 0x09AD90..0x09ADD7 then 0x09ADF0..0x09AE29: zero path/position state, limit = -1, publish origin.
void reset_stage_camera_in_work_ram(CartridgeRam& ram) noexcept;
// P1 0x09ADD8..0x09AE29: world position and path origin = (d0.w << 16, d1.w << 16), then publish.
void set_stage_camera_position_in_work_ram(CartridgeRam& ram, std::uint16_t d0, std::uint16_t d1) noexcept;
// P1 0x09AE2A..0x09AE3B: start a new path segment of length d7 at the current path's point for d7.
bool rebase_stage_camera_path_in_work_ram(CartridgeRam& ram, std::uint32_t d7) noexcept;
// P1 0x09B132..0x09B145: shake = 0x80000 (strong) or 0x40000 (weak).
void start_stage_camera_shake_in_work_ram(CartridgeRam& ram, bool strong) noexcept;

// --- Stage camera script and layer commands on work RAM (P1 0x09B382..0x09B663 and callees) ---

// P1 0x096842..0x096849: set +0x80 bit 0.
void enable_stage_layer_in_work_ram(CartridgeRam& ram, std::uint32_t layer) noexcept;
// P1 0x09684A..0x096A73: clear +0x80 bit 0; unless +0x2A is negative, write 32 pairs of LSPC longs
// (VRAM 0x8201 + base + k, 0x0000) and (0x8001 + base + k, 0x0FFF) as high/low words to 0x3C0000/0x3C0002.
bool hide_stage_layer_sprites_in_work_ram(StageLayerRamContext& context, std::uint32_t layer);
// P1 0x096A74..0x096AA9: +0x2C = map descriptor, origin (+0x30, +0x32) = sext12(d0, d1), +0x3C = height
// records; +0x81 = byte(+0x33) - byte(d1) when the record pointer is -1, else 0.
void setup_stage_layer_in_work_ram(CartridgeRam& ram, std::uint32_t layer, std::uint16_t d0, std::uint16_t d1,
    std::uint32_t descriptor_a1, std::uint32_t records_a2) noexcept;
// P1 0x096B12..0x096B3D: position = (d0, d1), velocity and +0x24 cleared, then refresh_motion.
bool set_stage_layer_position_in_work_ram(CartridgeRam& ram, std::uint32_t layer, std::uint32_t d0, std::uint32_t d1) noexcept;
// P1 0x096ED0..0x096F35: resync the window from the world position, rebuild all 32 column heights,
// kick the watchdog with the low byte of sext12(map x), then draw the 32x32 window (P1 0x096C62).
bool redraw_stage_layer_in_work_ram(StageLayerRamContext& context, std::uint32_t layer);
// P1 0x096E7C..0x096ECF: with a descriptor at +0x2C, draw the map rectangle (d0, d1, d2 x d3) at (d0 + +0x30,
// -d1 + +0x32): the column heights (0x0966F4), the rectangle (0x096C62), then the window (+0x34/+0x38, +0x36/+0x3A)
// from the world position. Without a descriptor nothing happens.
bool draw_stage_layer_rect_and_sync_in_work_ram(StageLayerRamContext& context, std::uint32_t layer, std::uint16_t d0,
    std::uint16_t d1, std::uint16_t d2, std::uint16_t d3);
// P1 0x000D5E..0x000D91 (A5 = 0x108000): LSPC auto-animation. d0 == 0 stops it (0x100013 bit 3 set,
// speed byte 0x100012 = 0); otherwise speed = d0 - 1 and bit 3 is cleared. The mode word at 0x100012 is
// then written to LSPC 0x3C0006.
void set_lspc_auto_animation_speed_in_work_ram(CartridgeRam& ram, std::uint16_t d0,
    const std::function<void(std::uint32_t, std::uint16_t)>& reg_write);
// P1 0x085E56..0x085EC7: load a palette fade list into the 16-byte slots at 0x10921A until a -1 slot:
// watchdog byte = slot, +0 = 0xFFFF, +2 = 0x200000 + (P2 palette index << 5) and +0x0C bit 0 set
// (index -1 stores 0), +6 = 0, +0x0B = the entry's fifth byte.
bool load_palette_fade_list_in_work_ram(StageLayerRamContext& context, std::uint32_t list_a0);

struct StageCameraPlayers;
struct StageCameraScriptHost {
    // Command 0x20: jsr (target) with A0 = command + 8. Return false if the target is not available.
    std::function<bool(std::uint32_t target, std::uint32_t args_a0)> call_function;
    // Command 0x34: jsr 0x08FC02, returning D0..D3 and D7. Empty uses probe_stage_camera_players.
    std::function<std::optional<std::array<std::uint16_t, 5>>()> probe_players;
    // A mod's answer instead of the two players in work RAM (NativeActorHost).
    const StageCameraPlayers* players = nullptr;
};

struct StageCameraScriptResult {
    bool ok = false;
    bool needs_host = false;                 // a command needed a host callback that was not provided
    std::array<std::uint32_t, 17> commands{}; // executions per command (word / 4)
    std::uint32_t waits_held = 0U;           // command 0x24 stopping the script
};

// P1 0x09B382..0x09B3F7: tail of the camera tick after the parallax step. Rejects 0x10F000 bits 3/4
// (P1 0x09B870 is not translated). Interprets commands from +0x6766 (each `bra 0x09B3B8` advances by
// the command's size word), then streams the four layers (P1 0x09B3C6). Commits only on success.
StageCameraScriptResult run_stage_camera_script_in_work_ram(StageLayerRamContext& context,
    const StageCameraScriptHost& host);

// --- Player-follow camera driver on work RAM (P1 0x08F980..0x08FAF9, 0x08FC02..0x08FC85) ---
struct StageCameraPlayerProbe {
    std::uint16_t d0 = 0U, d1 = 0U;   // player 1 focus (or player 2 when player 1 is absent)
    std::uint16_t d2 = 0U, d3 = 0U;   // player 2 focus (or player 1 when player 2 is absent)
    std::uint16_t d7 = 0U;            // 0xFF00: player 1 present, 0x00FF: player 2 present
};
// Only from a mod with more players than the game knows: the corners of the box that holds all of them, and whether they have
// +0x13 bit 6, for which the script's command 0x34 waits.
struct StageCameraPlayers {
    StageCameraPlayerProbe probe{};
    bool settled = false;
};

// P1 0x08FC02..0x08FC85: both foci start at the follow centres (+0x67BA, +0x67BC). For each player
// slot (0x101494, 0x10153C) that is active (handler != 0x214A, P1 0x0022D4) the focus takes
// +0x3C / +0x40 when +0x78 / +0x79 are set, and the slot counts as present unless its handler is the
// respawn wait 0x092C38 (P1 0x092882). An absent player's focus copies the other's.
StageCameraPlayerProbe probe_stage_camera_players(const CartridgeRam& ram) noexcept;

// P1 0x08F980..0x08FAF3: camera delta (16.16) from the player foci. With nobody present the delta is
// zero. Otherwise the foci midpoint is kept inside margins around the follow centres (X: 0x2C / 0x113,
// Y: 0 / 0x1DF from the leading player), snapped to 8 px when 0x10F000 bits 3/4 are set, scaled by
// 0x3000 (muls.w), clamped to +/- the actor's +0x6C speed and eased a quarter of the way from the
// previous camera velocity in the same direction.
std::pair<std::uint32_t, std::uint32_t> stage_camera_follow_delta(const CartridgeRam& ram, std::uint32_t actor_a6,
    const StageCameraPlayers* players = nullptr) noexcept;

// P1 0x08F980..0x08FAF9: follow delta, camera tick (0x09B228) and script tail (0x09B382..0x09B3F7).
// Commits only on success; host-only script commands report needs_host.
StageCameraScriptResult drive_stage_camera_in_work_ram(StageLayerRamContext& context, std::uint32_t actor_a6,
    const StageCameraScriptHost& host);

// --- Player input latch (P1 0x09F0DC..0x09F3BF) and override generators ---
// Latch records at 0x10E7D6 (player 1) and 0x10E7DC (player 2): +0 new presses, +2 held, +4 one-shot mask.
inline constexpr std::uint32_t kPlayerInputLatchAddress = 0x0010E7D6U;
inline constexpr std::uint32_t kPlayerInputOverrideAddress = 0x0010E7E2U;  // two longs, players 1/2
inline constexpr std::uint32_t kPlayerInputTargetAddress = 0x0010E7EAU;    // two words, players 1/2
inline constexpr std::uint32_t kPlayerInputRawAddress = 0x0010651EU;       // player 2 at +6

// P1 0x09F0B4..0x09F0DB: clear both latched-input records and their override callbacks.
void reset_player_input_latches_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x09F0E0..0x09F105 with the table at 0x09F0DC (10 20 40 30): keep the direction nibble and set
// bit 4+i when every bit of table[i] is set in `raw`.
std::uint8_t map_player_input_byte(std::uint8_t raw) noexcept;

// P1 0x09F1A4..0x09F1BB: install (or with 0 clear) the override function of player `d0 & 0xFF` (0 or other).
void set_player_input_override_in_work_ram(CartridgeRam& ram, std::uint8_t d0, std::uint32_t function) noexcept;

// Runs a known input override function (the 13 targets the game installs, including the walk-to-target
// generators 0x09F24A, 0x09F2B0, 0x09F2FC, 0x09F360 and the raw pass-through 0x09F39A) for player slot
// `slot` (A0) and returns D7. nullopt for an unknown target. Some generators change overrides in RAM.
std::optional<std::uint16_t> run_player_input_override_in_work_ram(
    CartridgeRam& ram, std::uint32_t function, std::uint32_t slot) noexcept;

// P1 0x09F106..0x09F191: per player, run the override if one is installed and the slot is active
// (P1 0x0022D4; inactive gives 0), otherwise map the raw byte; then latch held, new presses (only
// button bits edge-detect) and clear the one-shot mask. Commits only on success.
bool latch_player_inputs_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x0906A4..0x0906D5: zero the 9 category counters at 0x10C32E and count actors on the list from
// actor_a6's +0x08 link back to actor_a6 by their +0x67 byte (values >= 9 ignored). nullopt (no change)
// if the walk leaves work RAM or exceeds the pool size.
std::optional<std::uint32_t> count_actor_categories_in_work_ram(CartridgeRam& ram, std::uint32_t actor_a6) noexcept;

// --- Player HUD state tick (P1 0x05D974..0x05DA45) ---
inline constexpr std::uint32_t kPlayerHudFrameCounterAddress = 0x00105C6AU;
inline constexpr std::uint32_t kPlayerHudRecordAddress = 0x00105CC6U;       // 8 bytes per player
inline constexpr std::uint32_t kPlayerHudPoseTableOffset = 0x0005EE68U;     // P1 long pointers to 8-byte records

// P1 0x0D4320..0x0D4377 (D0 only): vehicle kind of player `d0 & 0xFF` (record 0x10E882 / 0x10E8A6). 0 when the
// slot is inactive or the record word is 0; nullopt where the original traps (kind byte +0x21 == 0).
std::optional<std::uint8_t> query_player_vehicle_kind_in_work_ram(const CartridgeRam& ram, std::uint8_t player) noexcept;

// P1 0x05E9A6..0x05E9FB: HUD pose index for `player` dispatched on the vehicle kind (table 0x05E98E): on foot the
// state group (+0x91, P1 0x0921DE) plus 4 when P1 0x0031F2 reports a fresh down press; vehicles 1..5 give
// 8, 0x0A, 0x0C, 0x0D, 0x0E. nullopt for a kind beyond the table or a trap.
std::optional<std::uint16_t> select_player_hud_pose_in_work_ram(const CartridgeRam& ram, std::uint8_t player) noexcept;

// P1 0x05D974..0x05DA45: increment the frame counter, run the two 600-frame flags (0x105C98/0x105C99 with
// counters 0x105C92/0x105C94), then per player copy the pose record (P1 table 0x05EE68) to 0x105CC6/0x105CCE
// when the slot is targetable (P1 0x0032BC), else store 0x80008000 0. Commits only on success.
bool tick_player_hud_state_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom) noexcept;

// --- Mission per-frame routine (P1 0x08F95C..0x08FAF9 with its callees) ---
inline constexpr std::uint32_t kRespawnCheckpointPointerAddress = 0x0010C328U;  // long: 12-byte records
inline constexpr std::uint32_t kRespawnCheckpointEnableAddress = 0x0010C32CU;

// P1 0x08FEFC..0x08FF89: with 0x10F001 bit 1 (debug) submit the checkpoint marker metasprite 0x1576A0
// (P1 0x07A87E) at the current checkpoint; then, when 0x10C32C is set and the pointer at 0x10C328 is
// nonzero, advance it by 12 bytes while camera progress (+0x67A0 word) >= the record word at +0x0C.
// Records are read from P1 (or work RAM). false (no change) for an unreadable record or a rejected submit.
bool run_mission_checkpoint_tick_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom) noexcept;

struct MissionFrameResult {
    bool ok = false;
    bool needs_host = false;           // the camera script reached a host-only command
    bool players_present = false;      // probe D7 != 0: the driver followed and ran the terrain-slot tick
    StageCameraScriptResult camera{};
};

// P1 0x08F95C: the mission actor's per-frame routine, composed natively in ROM order: input latch
// (0x09F106), combat frame tick (0x077BA8), player HUD state (0x05D974), checkpoint tick (0x08FEFC),
// actor category count (0x0906A4), ladder buffer clear (0x0873DA), then the camera driver (0x08F980,
// probe/follow/tick/script) and, only when a player is present, the dynamic terrain slot tick
// (0x0989BC; with nobody present the driver jumps into the camera tick, whose rts returns directly).
// Work RAM and LSPC writes (through context.reg_write) are committed only on success.
MissionFrameResult run_mission_frame_in_work_ram(StageLayerRamContext& context, std::uint32_t actor_a6,
    const StageCameraScriptHost& host);

// --- Actor animation VM on work RAM (P1 0x002A0E..0x002DD7) ---
// The track is the actor's +0x20 script pointer, +0x24 accumulator and +0x26 speed; +0x16 is cleared on
// init. The VM's pass count, skip flag and saved pass live at 0x105B06..0x105B08; the blink parity bit is
// 0x10000F bit 0. Sprite frames go through submit_lspc_metasprite_in_work_ram (P1 0x07A87E) and sound
// opcodes through request_sound (P1 0x002624), whose BIOS byte 0xD00046 the host supplies.
inline constexpr std::uint32_t kAnimationPassCountAddress = 0x00105B06U;

// P1 0x002A0E..0x002A35: start the track at `script` with `speed`.
void init_actor_animation_in_work_ram(CartridgeRam& ram, std::uint32_t actor_a6, std::uint32_t script,
    std::uint16_t speed) noexcept;

// One 16-bit write to an LSPC register (0x3C0000..0x3C000F) made by frame-loop code, in program order. A
// `move.l` to 0x3C0000 is two writes (0x3C0000 high word, 0x3C0002 low word), as the 68000 bus performs it.
struct LspcRegisterWrite {
    std::uint32_t address = 0U;
    std::uint16_t data = 0U;
    friend bool operator==(const LspcRegisterWrite&, const LspcRegisterWrite&) = default;
};

struct ActorAnimationTickResult {
    bool ok = false;      // false: an untranslated opcode 0x14 callback, bad script, or a failed sprite submit
    bool carry = false;   // the 68000 carry: the script ended (or there is no script)
    std::uint32_t draws = 0U, sounds = 0U, callbacks = 0U;
    FrameList<LspcRegisterWrite> lspc_writes{};   // made by translated callbacks (stage-map cell redraws)
    std::uint32_t failed_callback = 0U;   // diagnostics: the opcode 0x14 callback that declined, if any
    // Exit registers, as in PlayerAnimationVmStepResult: D0's upper word when the script replaced it, and whether
    // D0/D2 can still be accounted for at all.
    std::optional<std::uint16_t> d0_high{};
    bool registers_lost = false;
    std::optional<std::uint8_t> time_left{};   // D0's low byte when the step ended at a frame: the time left of it
    bool blocks_walked = false;   // a sprite's block loop ran (0x07A98A and its siblings), which clears D4 above its low byte
};

// P1 0x002A4E..0x002DD7: one frame of the actor's animation script. Commits only on success.
ActorAnimationTickResult tick_actor_animation_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t bios_d00046) noexcept;
// P1 0x002A52 with A0 = A6 + track_offset: the same VM on another track of the actor (script, accumulator at +4,
// speed at +6), e.g. the player's upper body at +0x86. Writes over that track's eight bytes decline.
ActorAnimationTickResult tick_actor_animation_track_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint32_t track_offset,
    std::uint8_t bios_d00046) noexcept;

// --- Mission "GO" prompt actor (P1 0x0BE184..0x0BE2C7) ---
// Spawned at mission start (P1 0x08F35E). Counts frames in +0x6E since the progress word (+0x70 copy)
// last changed. While the camera limit is not reached, no enemies (categories 0..7) remain, 0x10C31C and
// 0x10C322 are clear, a player is targetable and 0xD2 frames have passed, it plays the arrow animation
// chosen by 0x10E7F2 (table 0x0BE164) twice, then waits 0x3C frames more; otherwise it idles on 0x0BDC60.
struct GoPromptActorResult {
    bool ok = false;
    bool prompting = false;  // took the arrow path this frame
    ActorAnimationTickResult animation{};
};
GoPromptActorResult run_go_prompt_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t bios_d00046) noexcept;

// --- Mission event scripts (P1 0x0906D6..0x090E43) ---
// Script actors keep their command pointer at +0x6C, a timer at +0x70, a spawned flag at +0x72 and a repeat
// count at +0x74. Commands are [cmd, length, ...]: 0..3 wait (progress / timer / condition / done), 6..0x11
// run immediately (skip, spawn from the P1 table 0x0900D4, fork sub-script, group, random choice, if, camera
// limit and auto-scroll, follow centres, line positions 0x10C338/0x10C33A, fork with category). Conditions
// (P1 0x090C1A) test category counts (0x10C32E), player positions against those lines, player presence and
// vehicles. Command bytes are read from P1 or work RAM.
inline constexpr std::uint32_t kEventScriptSpawnTableOffset = 0x000900D4U;

struct EventScriptActorResult {
    bool ok = false;                  // false: unknown handler, a trap, an unreadable script or a failed helper
    bool despawned = false;           // jmp 0x0023B0: unlinked and yielded to the frame loop
    std::uint32_t resume_actor_a6 = 0U;  // A6 when control returns to the frame loop at 0x002472
    std::uint32_t spawned = 0U, forks = 0U, random_draws = 0U, immediates = 0U, waits_released = 0U;
};

// P1 0x090C1A..0x090E43: evaluate the condition record at `record` (cmd byte, selector byte, value word).
std::optional<bool> evaluate_event_script_condition_in_work_ram(const CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom, std::uint32_t record) noexcept;

// Runs the script actor `actor_a6` whose handler (+0x00) is 0x0906D6 / 0x0906E0 (main script) or
// 0x090B82 / 0x090B98 (sub-script), as the frame loop would. Commits only on success.
EventScriptActorResult run_event_script_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6) noexcept;

// --- Bullet impact effect (P1 0x004C2E..0x004CC1) ---
// Spawned by projectiles (handler 0x004C2E, allocated under 0x1013EC with the impact script in +0x78).
// The entry allocates palette 0x0202, sets +0x64/+0x1E to 0xE0ED, selects the front LSPC layer (0x08091C),
// starts the +0x78 script, jitters the motion node X/Y words by (random & 15) - 7 each, and falls into the
// tick 0x004C82: refresh motion (0x002ED6), step the animation, and despawn (0x0023B0) when it ends or the
// screen position leaves X < 0x140 / 0x100 <= Y < 0x200.
struct ImpactEffectResult {
    bool ok = false;
    bool despawned = false;
    std::uint32_t resume_actor_a6 = 0U;
    ActorAnimationTickResult animation{};
};
ImpactEffectResult run_impact_effect_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t bios_d00046) noexcept;

// --- Drifting particle actor (P1 0x0D6068..0x0D60CB) ---
// Entry 0x0D6068: clear velocity and +0x60 (0x003642), set +0x64/+0x1E to 0x1001, allocate palette 0x037C,
// start the script 0x0D6442, then fall into the tick 0x0D609E: advance motion (0x002F46), step the
// animation, and despawn when it ends or when the box at 0x0D650A is off screen and moving away (0x0030B2).
struct ParticleActorResult {
    bool ok = false;
    bool despawned = false;
    std::uint32_t resume_actor_a6 = 0U;
    ActorAnimationTickResult animation{};
};
ParticleActorResult run_drifting_particle_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t bios_d00046) noexcept;

// --- Breakable scenery idle state (P1 0x04A140..0x04A175, 0x04A0DA) ---
// The two setup entries set +0x7A to one (0x04A0E2) or zero (0x04A0F6) before the shared setup at 0x04A0FA.
// The idle tick refreshes motion (0x002ED6), registers the +0x50 hurtboxes (0x078186), clears +0x58, switches
// to the break state 0x04A208 when +0x14 bit 7 is set, and to 0x04A0DA (despawn next frame) when the static
// box at 0x04A6E0 is off screen (0x003170). The break state itself is not translated. A debug hitbox overlay
// (debug corner plans) is rejected.
struct SceneryIdleResult {
    bool ok = false;
    bool despawned = false;
    std::uint32_t resume_actor_a6 = 0U;
};
SceneryIdleResult run_breakable_scenery_idle_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6) noexcept;

// --- Native actor handler dispatch ---
// One frame-loop dispatch (`jsr (A0)` at P1 0x002470) of an actor whose handler has a native translation.

// Verification tools only: sees work RAM right before every actor frame, set-up states entered in mid-frame included.
class NativeActorObserver {
public:
    virtual ~NativeActorObserver() = default;
    virtual void before_actor_frame(const CartridgeRam& ram, std::uint32_t actor_a6) = 0;
};

// A mod's way into the game logic: it sees every actor frame, set-up states entered in mid-frame included, before and after the
// state runs. The state's address (docs/reconstruction.md) says what the actor is doing. The accurate game has none.
struct NativeActorCall {
    CartridgeRam& ram;
    std::span<const std::uint8_t> p1_rom, p2_rom;
    std::uint32_t actor_a6 = 0U;
    std::uint32_t handler = 0U;     // the state as the frame began
    std::uint8_t bios_d00046 = 0U;  // for request_sound
};
class NativeActorHook {
public:
    virtual ~NativeActorHook() = default;
    virtual bool before_actor(const NativeActorCall& call) = 0;     // false: the actor does nothing in this frame
    virtual void after_actor(const NativeActorCall& call) = 0;      // not for an actor that has left
};

// A mod that runs the actors itself, for more players than the game knows. It is asked for every actor frame of the pass and calls
// dispatch_native_actor_in_work_ram with the host it is given, in which it is no longer named. The accurate game has none.
struct NativeActorHost;
struct NativeActorDispatchResult;
class NativeActorRunner {
public:
    virtual ~NativeActorRunner() = default;
    virtual NativeActorDispatchResult run_actor(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
        std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, const NativeActorHost& host) = 0;
};

// The memory card in the machine's slot, as the system ROM's CARD (0xC00468) and CARD_ERROR (0xC0046E) calls present it: the
// command at 0x10FDC4, the answer at 0x10FDC6, and between them the file's address, size and number.
class NativeMemoryCard {
public:
    virtual ~NativeMemoryCard() = default;
    virtual void call(CartridgeRam& ram) = 0;
    virtual void handle_error(CartridgeRam& ram) = 0;
};

// Host state outside work RAM that native actor handlers use: the BIOS byte 0xD00046 (sound requests), when known the MVS
// credit bytes in BIOS backup RAM at 0xD00034/0xD00035 (credit HUD), and the memory card.
struct NativeActorHost {
    std::uint8_t bios_d00046 = 0U;
    std::optional<std::array<std::uint8_t, 2>> bios_credits_d00034{};
    std::uint8_t initial_stage = 0U;
    NativeActorObserver* observer = nullptr;
    NativeMemoryCard* card = nullptr;   // none: the slot is empty
    std::uint8_t nested = 0U;       // states of this actor that have run one another in this frame
    NativeActorHook* hook = nullptr;    // a mod's
    NativeActorRunner* runner = nullptr;                    // a mod's
    const StageCameraPlayers* camera_players = nullptr;     // a mod's
};

struct NativeActorDispatchResult {
    bool known = false;             // the handler at +0x00 has a native translation
    bool ok = false;                // the translation ran and committed
    bool system_return = false;     // it ended in `jmp $C00444`: the cartridge gave the machine back to the system ROM
    std::uint32_t resume_actor_a6 = 0U;  // A6 when control is back at 0x002472
    FrameList<LspcRegisterWrite> lspc_writes{};  // LSPC register writes made by the handler
};
// Whether the actor went through P1 0x0023B0, so that nothing of its state is left to run. While it has children the original
// (0x002372) leaves it in the list as a dead entry and resumes at itself; the ROM writes the handler 0x214A to (A6) only there.
bool actor_left(const CartridgeRam& ram, std::uint32_t actor_a6, const NativeActorDispatchResult& result) noexcept;
bool is_native_actor_handler(std::uint32_t handler) noexcept;
NativeActorDispatchResult dispatch_native_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t bios_d00046) noexcept;
// The same on a copy of work RAM that a mod keeps, without another copy for what the actor may take back.
NativeActorDispatchResult dispatch_native_actor_on_copy(CartridgeRam& copy, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, const NativeActorHost& host) noexcept;
NativeActorDispatchResult dispatch_native_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, const NativeActorHost& host) noexcept;
// A state of the earlier missions has two translations: the first was written with them, the second drafted with those of
// the later missions (campaign_*.cpp). The game runs the second and falls back on the first when it declines. These run
// one alone, for comparing the two; `known` is false for a state without a second one.
NativeActorDispatchResult dispatch_first_translation_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, const NativeActorHost& host) noexcept;
NativeActorDispatchResult dispatch_second_translation_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, const NativeActorHost& host) noexcept;
// One of the animation callbacks (script opcode 0x14, with A0 behind its address) or camera script hooks (command 0x20) of
// campaign_*.cpp on its own, for comparing it with the original; `known` is false for any other address.
NativeActorDispatchResult run_actor_callback_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint32_t target, std::uint32_t a0,
    const NativeActorHost& host) noexcept;

// --- Credit display actor (P1 0x08EC88..0x08EC95 + 0x08E986..0x08E9BD) ---
// Each frame, while the object 0x101344 is active, it copies 0x10C313 into +0x70. When the byte is nonzero and was
// nonzero last frame, and Soft-DIP 0x10FD91 bit 1 is set (0x0013B2), it redraws the credit HUD (0x002478) with
// D0 = 0x709D, D2 = 0x737D, D1 = 3: per credit slot, "CREDIT    " / "CREDITS   " (0x0024E0 / 0x0024EB, by
// BCD >= 2) through 0x078E7C, then two compact hex digits (0x078C88) two columns back. Every character is one
// 0x078BD2 call: LSPC 0x3C0000 = VRAM address, 0x3C0002 = tile, 0x3C0000 = 0x8200. A single slot draws at D2;
// two slots (0x100002) draw at D0 and D2. Credits come from 0x100004 (AES, 0x10FD82 clear), 0x10FE00
// (0x10FE80 set) or BIOS backup RAM 0xD00034 (host state).
// Unsupported (nothing written): the object inactive (0x08ECEE teardown), the rising edge of 0x10C313 (0x08E5FC
// "INSERT COIN" draw), escaped strings, and MVS credits without host state.
// --- Player HUD actor, steady state (P1 0x099306..0x099345, 0x099386..0x0994DF, 0x0997A8..0x0997AF,
//     0x099800..0x0999F9) ---
// One actor per player (+0x6C = player, +0x6E = the player actor, +0x74/+0x76 = Fix VRAM bases). While the
// player actor is active and 0x10C51F (HUD enabled) is set with the header already drawn (+0x84 != 0), each frame:
// lives +0x82 (compact decimal 0x078D08, attr 0x103), score 0x10E86E / 0x10E878 (7 BCD nibbles, 0x078C3C, attr 3),
// ammo (0x092324: padded decimal 0x078CA0, or the "infinite" glyphs 0x098F2A in a vehicle), the bomb icon on type
// change (0x098F40 / 0x098F34 / 0x098F4C) and bomb count (0x09234C), each number flashing (attr 0x303) on the frame
// it changes; then the vehicle gauge (0x099800: eased +0x7A toward the health ratio +0x7C, written as 8 tiles
// 0xA5, 6 x 0xA6..0xAE, 0xAF) and the 14-tile bar of 0x105BDA / 0x105BDE (0x099974) when its value changed.
// Fix characters are 0x078BD2 calls (VRAM address, tile, 0x8200); the gauge and bar write 0x3C0000 as longs.
// With 0x10C51F clear it only clears +0x84 and +0x8B. Unsupported (nothing written): another handler, the player
// actor inactive (0x099284), the header draw (+0x84 == 0, 0x098F84), and traps in the vehicle query.
// --- Small effect and debris actors (P1 0x00535E..0x00538D, 0x005404..0x005433, 0x005A48..0x005AA3,
//     0x005E6C..0x005EEB, 0x00603C..0x006041) ---
// 0x00535E / 0x005404 (effect tick): refresh motion (0x002ED6), step the animation (0x002A4E) and despawn
// (0x0023B0) when it ends or when the box at the pointer +0x80 is off screen (0x003170). 0x005404 then attacks
// with the box at the pointer +0x74 (0x077F98, from 0x005432); a hit, kill, score hand-off or debug overlay is
// not translated.
// 0x005A48 (falling debris): terrain-collision entry 0x099D6A; landing (+0x13 bit 6) zeroes the velocities
// (0x003642) and despawns; otherwise +0x34 += +0x7C, then (0x003652 never sets carry) the animation steps and the
// actor despawns when it ends or when the +0x80 box is off screen.
// 0x005E6C (bouncing debris): terrain-collision entry; on a terrain hit (+0x13 bit 7) X velocity /= 4 (asr),
// +0x34 = +0x78 = +0x78 / 2 (asr) and the bounce count +0x90 is decremented, switching to 0x00603C when it is no
// longer positive; otherwise +0x34 += +0x7C. A count different from +0x91 sets +0x14 bit 3. The animation steps
// (its end is ignored) and the box at 0x0065F0 off screen switches to 0x00603C.
// 0x00603C: free the subtree and despawn (0x0023D4).
// 0x0A07DA (flying chunk, P1 0x0A07DA..0x0A084F): add the accelerations +0x7C / +0x80 to the velocities, run the
// terrain-collision entry, despawn on a terrain hit (+0x13 bit 7) or when the box at 0x0A2A2A is off screen, step
// the animation, and when +0x84 - 0x40 borrows allocate a drifting particle 0x0D6068 (0x0022E4, D0 = 0x0E; +0x6C
// copied on success) and place it on the chunk (0x0036A0 with zero offsets; on failure this runs on the scratch
// object 0x1015E4, as in the original).
// Unsupported (nothing written): another handler, a collision-entry rejection, animation-VM rejections.
struct DebrisActorResult {
    bool ok = false;
    bool despawned = false;
    std::uint32_t resume_actor_a6 = 0U;
};
DebrisActorResult run_debris_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t bios_d00046) noexcept;
bool is_debris_actor_handler(std::uint32_t handler) noexcept;

// --- Ambient effect actors (P1 0x0A063C..0x0A0687 + 0x0A069E..0x0A06AB, 0x053D10..0x053E01,
//     0x0CE49E..0x0CE56B) ---
// 0x0A063C (parent-linked effect): when the parent's (+0x0C) byte +0x78 differs from its own, the subtree despawns
// (0x0A0680 -> 0x0023D4). Otherwise, with +0x84 set, +0x2C = (+0x82 << 16) rebased from the default parent
// 0x10E76A into its own parent +0x38 (0x002F5A, Y only); then motion refreshes, the animation steps and its end
// switches to 0x0A0680.
// 0x053D10 / 0x053D5A / 0x053DEA (auto-animated scenery, +0x76 picks the flag 0x105C3F or 0x105C3E): 0x053D10
// clears the flag and starts 0x054384 / 0x054424; 0x053D5A, with the flag clear, sets the animation speed +0x26 =
// 0x200 / the LSPC auto-animation speed (0x000D92), refreshes motion and steps the animation; with the flag set it
// clears it, sets +0x26 = 0x100 and plays 0x0543B2 / 0x054452 under 0x053DEA, which returns to 0x053D10 when it
// ends. A disabled auto-animation (speed 0) is a divide-by-zero trap in the original and is rejected.
// 0x0CE49E / 0x0CE4C4 (decelerating effect): while +0x77 is clear, the +0x74 timer counts down to the fade state
// 0x0CE4C4 (+0x14 bit 3, 4 frames, then despawn). Each axis adds its acceleration (+0x6C to +0x30, +0x70 to +0x34)
// and stops (both cleared) when the velocity's sign shows it reached rest; a resting, unflagged, not-held actor
// enters the fade state at once. Motion advances (0x002F46), the animation steps and, with +0x76 set, its end
// despawns.
struct AmbientEffectActorResult {
    bool ok = false;
    bool despawned = false;
    std::uint32_t resume_actor_a6 = 0U;
};
bool is_ambient_effect_actor_handler(std::uint32_t handler) noexcept;

// Small spawned effects:
// - 0x00487E (P1 0x00487E..0x0048B9, 0x00492C..0x00499B): projectile spawn. Requests sound 0x108C, sets +0x78 =
//   0x7E90, the speed +0x70 = 0x100000, animation 0x003DB8 and palette 0x03D6 (0x086098); then +0x76 = 3, +0x13
//   bit 5 set and bit 0 clear, +0x64/+0x1E = 0xE000, the velocity from the P2 polar helper at angle +0x6C,
//   +0x6D/+0x6E the angle in 16 / 64 sectors (rounded when bit 5 is set), and continues as the body 0x0049DC.
// - 0x004FC2 (P1 0x004FC2..0x00501F): attack with the next box of the list at +0x80 (0x077F98; only the
//   no-hit result is translated), refresh, animate, and despawn at the animation's end or outside X -0x20..0x15F
//   / Y 0x100..0x23F.
// - 0x053C18 / 0x053BDA (P1 0x053BDA..0x053BE5, 0x053C18..0x053C3F): depth follow-up (0x003094), refresh,
//   animate; off screen and moving away (0x0030B2, box 0x05417A) switches to 0x053BDA, which sets +0x14 bit 7
//   and despawns.
// - 0x00B976 (P1 0x00B976..0x00B985, 0x00BE7A..0x00BF09): bouncing object. Friction 0xE00 toward zero (a negative
//   +0x30 always gains it), gravity 0x6000 in total (0x099D62), terrain entry; the first landing halves and
//   reverses +0x34, sets +0x14 bit 3 and +0x5E and adds a random spin to +0x26, the second despawns; animate and
//   cull (0x00BB0E, box 0x00C23A).
// - 0x00AFE6 / 0x00B048 / 0x00B066 (P1 0x00AFE6..0x00B145): bound prisoner. In-place terrain probe (0x099D0E);
//   the wait counts +0x86 down to 0x00B048; release (0x00B164) when the category count of +0x7B (0x09063E) is zero
//   and either +0x91 is clear or +0x5E bit 7 is set. 0x00B066 signals 0x105BCE on +0x5E bit 0 and, once, starts
//   the event script 0x0906D6 with +0x6C = P1 0x0F9C08[+0x72]; same cull as 0x00B976.
struct SmallEffectActorResult {
    bool ok = false;
    bool despawned = false;
    std::uint32_t resume_actor_a6 = 0U;
};
bool is_small_effect_actor_handler(std::uint32_t handler) noexcept;
SmallEffectActorResult run_small_effect_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t bios_d00046) noexcept;

// Enemy fall/death family (P1 0x041C86..0x042213): every state ends in the shared tail 0x041C86, which switches to
// the despawn 0x04209E when +0x3C < -0x60 or the box 0x042A2E is off screen and moving away (0x0030B2).
// - 0x041D12, 0x041D70, 0x041F08, 0x041F48: in-place terrain probe (0x099D0E) and animation; its end → 0x04209E.
// - 0x041E22 / 0x041EAC: terrain entry (0x099D6A), +0x34 += +0x70, animate; landing (+0x13 bit 6) → 0x041E4A /
//   0x041ED4.
// - 0x041E4A: bounce (+0x34 = 0x2AAAA, +0x70 = 0xFFFF1C72, +0x30 = +/-0x20000 by facing), animation 0x04344C /
//   0x0434C6 by +0x94 bit 0, then 0x041EAC. 0x041ED4: animation 0x043462 / 0x0434DC, then 0x041F08.
// - 0x042158: thrown bomb: terrain entry, +0x34 += +0x70 (cleared once falling at Y >= 0x1D0), animate, landing →
//   0x0421D2 (not translated), attack with the box 0x0429FE (no-hit only; D0 != 0 → 0x0420A6), and the colour
//   cycle +0x12 = [+0x17 + (+0x92 & 3)] with +0x92 counting 0..2.
// - 0x0421FC: refresh, animate; end → 0x0420A6. 0x04209E / 0x0420A6: despawn self / subtree.
struct EnemyFallActorResult {
    bool ok = false;
    bool despawned = false;
    std::uint32_t resume_actor_a6 = 0U;
};
bool is_enemy_fall_actor_handler(std::uint32_t handler) noexcept;
EnemyFallActorResult run_enemy_fall_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t bios_d00046) noexcept;

// Freed prisoner (POW) family, P1 0x049936..0x04A40D. Walking uses 0x04A5C4 (grounded 0x099EE2, or 0x099D62 heavy
// gravity, follow-up 0x003094 and a stop on landing); ladders use 0x0874D8 (rebase, 0x099D6A, height left) and the
// crossing test 0x0873F2; most states end with the rescue check 0x04A0AE (box 0x04A6E8 around a targetable player,
// 0x04A4E0, which picks the rightmost of two) and every state with the static cull 0x04A0C4 (box 0x04A6D8 ->
// 0x04A0DA). Rescue requests sound 0x113A and counts the player's rescues (0x04A446: 0x105BDA/0x105BDE words, and
// the 0x105BDD/0x105BE1 bytes for +0x72 == -2). The handover entry is translated; its subsequent
// item state and the spawner 0x049982 are not yet translated.
// P1 0x0484B0..0x0484BB: save the target actor and schedule 0x0484BC. Invalid addresses leave RAM unchanged.
bool begin_pow_item_handover_in_work_ram(CartridgeRam& ram, std::uint32_t actor_a6, std::uint32_t player_a0) noexcept;
struct PowActorResult {
    bool ok = false;
    bool despawned = false;
    std::uint32_t resume_actor_a6 = 0U;
};
bool is_pow_actor_handler(std::uint32_t handler) noexcept;
PowActorResult run_pow_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t bios_d00046) noexcept;
// P1 0x0874D8..0x08755D in original order: follow-up, ladder lookup by id, stage rebase (0x002F5A), slant snap of
// +0x30, collision entry 0x099D6A, then the height left above the post-collision +0x40 (0xFFFF when above the
// top); a missing ladder runs the probe 0x099D0E and returns 0x8000. nullopt leaves RAM untouched.
std::optional<std::uint16_t> climb_actor_ladder_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t ladder_id) noexcept;

// Mission director actor 0x08F6D4 (P1 0x08F6D4..0x08F95B, then the per-frame tail 0x08F95C):
// - 0x10C327 set clears 0x10C326. Outside the in-game mode (0x100088 != 2) only the tail runs.
// - With no continue countdown (+0x78 == 0) and nobody left to play (0x098D2C), P1 0x000AFA must still report a
//   player; otherwise the game-over sequence 0x08F88C follows (declined).
// - The time +0x70 high byte is drawn (0x098DAA: two 2x2 digit blocks from the P1 table 0x098D96 at fix 0x7243 /
//   0x7283, or the 4x2 infinity block 0x5904 for 0xFF) while the HUD is enabled (0x10C51F).
// - While a player is alive (0x08FE7C) or the object 0x1011F4 is gone or flagged (0x098C4A): the mission-clear
//   flag 0x10C31D takes 0x08F71C (declined); otherwise, unless interaction is inhibited (0x10C521), 0x10C322 is
//   set or the timer is off (0x10F003), the time word counts down by 2 (0xFFFF = no limit); reaching 2 or less
//   is the time-up path 0x08F792 (declined).
// - The continue countdown +0x78 drops by 5 per frame, or to the next 0x100 boundary (+0x80) on a start press
//   (raw input bit 5 of a player in state 2) below 0x780; +0x76 keeps the old value. While it runs and nobody
//   has continued, a change of its high byte requests sound 0x10D4, the actor sits at (0xA0, 0x170) with
//   +0x1C from the P2 sine table 0x2E0086, selects the front sprite layer (0x08091C) and animates.
// - The tail is run_mission_frame_in_work_ram; a camera script command that needs the host declines.
inline constexpr std::uint32_t kMissionDirectorActorHandler = 0x0008F6D4U;
inline constexpr std::uint32_t kMissionActorWaitActorHandler = 0x0008F52CU;
// P1 0x08F52C..0x08F533: decrement the unsigned word and return the original branch target.
std::optional<std::uint32_t> tick_mission_actor_wait_in_work_ram(CartridgeRam& ram, std::uint32_t actor_a6) noexcept;
struct MissionDirectorActorResult {
    bool ok = false;
    bool needs_host = false;
    FrameList<LspcRegisterWrite> lspc_writes;
};
MissionDirectorActorResult run_mission_director_actor_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom, std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6,
    std::uint8_t bios_d00046);
// The director's wait states (0x08F3AC, the mission-clear sequence 0x08F4AC..0x08F553), each followed by the mission
// frame; the stage advance 0x08F556 and the next-area hand-off are declined without mutation.
MissionDirectorActorResult run_mission_actor_wait_actor_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom, std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6,
    std::uint8_t bios_d00046 = 0U);

// P2 bank-1 helper (code at 0x2E0000 = P2 file offset 0x1E0000; the angle comes from p2_atan2_byte).
struct P2PolarVector {
    std::uint32_t d0;   // cos(angle) * (magnitude asr 8)
    std::uint32_t d1;   // sin(angle) * (magnitude asr 8)
};
// P2 0x1E0506..0x1E0521 (CPU 0x2E0506): scale the sine table 0x2E0086 (cosine at +0x80 bytes) by D0 asr 8 at angle D1.b.
std::optional<P2PolarVector> p2_polar_vector(std::span<const std::uint8_t> p2_rom, std::uint32_t d0,
    std::uint8_t angle) noexcept;

// Attached parts: actors that follow their parent object (+0x0C) or a linked object (+0x6C).
// - 0x06B60E (P1 0x06B60E..0x06B649, 0x06B6D2..0x06B6ED): refresh motion; parent +0x83 set → despawn
//   (0x0023B0); copy parent +0x1E/+0x7A; when parent +0x74 differs, take it and start animation
//   [+0x70 table][index]; step the animation.
// - 0x0A027E (P1 0x0A027E..0x0A031F): choose pose 0/1/2 from the linked object's +0x72 bit (0 or 11 by +0x7D)
//   and +0x7A bit (0 or 1); on change start animation 0x0A1688/0x0A1694[pose]; refresh, animate; linked
//   +0x98 bit 6 → despawn.
// - 0x0C1B7A: parent +0x8F set → despawn subtree (0x0023D4); else refresh, animate.
// - 0x0C1C50 (P1 0x0C1C50..0x0C1CB3): parent +0x14 bit 7 → despawn; copy +0x82; a new non-negative parent
//   +0x7A restarts animation 0x0C0EC6; refresh, hit-flash step (0x002DD6), animate; end → despawn.
// - 0x0C1CE8: refresh, animate; end → parent +0x5E = 0xFF, despawn.
// - 0x0C17A0/0x0C17C0 and 0x0C18DA: only the idle paths (refresh, animate) and the 0x0C17C0 countdown are
//   translated; the paths that start sounds or call P2 code are declined.
// - 0x0ABE58 (P1 0x0ABE58..0x0ABEC3): parent +0x5F → despawn; copy parent +0x94 and +0x13 bit 0; a +0x94 above 7
//   mirrors to 0x0E - value (and with +0x5E set flips bit 0); refresh, hit-flash step, animate.
// - 0x07013A (P1 0x07013A..0x07016F): animate unless +0x5F is set and parent +0x70 bit 3 is set; parent +0x5E =
//   0xFF switches to 0x070170.
// - 0x070170/0x07017C (P1 0x070170..0x0701ED, box 0x0704C4): speed +0x76 starts at 0 and grows by 0x1FF (clamped
//   to 0x7FFF on overflow); the velocity points away from (0xA0, 0x190) through the P2 angle and polar helpers;
//   motion advances, the animation steps, and leaving the screen (0x0030B2) despawns it.
enum class EnemyDeathReaction { none, set_up, run_body, declined };
// P1 0x08BA52..0x08BAD7: the common enemy death set-up; returns the floor probe 0x09A21E it runs (nullopt: declined).
std::optional<TerrainFloorProbe> enemy_death_setup_in_work_ram(CartridgeRam& r, std::span<const std::uint8_t> p1,
    std::span<const std::uint8_t> p2, std::uint32_t a6) noexcept;
// P1 0x08BAE8..0x08BEB7: one death set-up by its entry address (D1 is what the set-up's floor probe left).
// run_body: 0x08BB54 continues as 0x08BBB8 and the body 0x08BEC8 in the same frame.
EnemyDeathReaction run_enemy_death_setup_in_work_ram(CartridgeRam& r, std::span<const std::uint8_t> p1, std::uint32_t a6,
    std::uint32_t entry, std::uint32_t d1) noexcept;
// P1 0x08B78E (second_table false: by +0x58, separate grounded / airborne tables) or 0x08B8A2 (true: one table,
// +0x58 cleared as a word): with a hit class +0x58, the common set-up and the class's death set-up.
EnemyDeathReaction apply_enemy_death_reaction_in_work_ram(CartridgeRam& r, std::span<const std::uint8_t> p1,
    std::span<const std::uint8_t> p2, std::uint32_t a6, bool second_table) noexcept;
// P1 0x073068..0x0730A3: launch velocity (+0x30, +0x34 longs) covering (dx, dy) in `frames` frames (at least 2) under
// the gravity `accel`, with the original's 16-bit multiplies.
std::array<std::uint32_t, 2> ballistic_launch_velocity(std::uint16_t dx, std::uint16_t dy, std::uint32_t accel,
    std::uint16_t frames) noexcept;
// P1 0x09253E..0x092591: active players get +0x82 = 0xFFFF, +0x14 bit 6 set, +0x98 bit 2 cleared.
void make_players_invulnerable_in_work_ram(CartridgeRam& r) noexcept;
// P1 0x0D4320 (D0 only): the slot's vehicle kind (record 0x10E882 / 0x10E8A6 +0x21) for an active player with a set
// record word, else 0; nullopt where the original traps on a zero kind.
std::optional<std::uint8_t> player_vehicle_kind_in_work_ram(const CartridgeRam& r, std::uint16_t slot) noexcept;
// P1 0x08FB48..0x08FBA1: mission complete (flags 0x10640D / 0x10640F / 0x10C322..0x10C325, the effect root 0x1013EC
// cleared, players invulnerable, input overrides 0x08FBA2). False where the original traps.
bool mission_complete_in_work_ram(CartridgeRam& r, std::uint32_t a6) noexcept;

// P1 0x08D2D8..0x08D319: run-entry setup only; the caller must still execute 0x08D31A in the same frame.
bool setup_rebel_startled_run_in_work_ram(CartridgeRam& ram, std::uint32_t actor_a6) noexcept;
// P1 0x08D34A..0x08D383: run-state distance and terrain-kind decisions only.
bool select_rebel_run_distance_state_in_work_ram(CartridgeRam& ram, std::uint32_t actor_a6) noexcept;
// P1 0x08CD3E..0x08CD79: carry set when the enabled, eligible rebel finds density >= 0x40.
std::optional<bool> rebel_run_density_gate_in_work_ram(const CartridgeRam& ram, std::uint32_t actor_a6) noexcept;
// P1 0x08CD08..0x08CD3D: direction gate, returning the 68000 carry.
std::optional<bool> rebel_run_direction_gate_in_work_ram(const CartridgeRam& ram, std::uint32_t actor_a6) noexcept;
// P1 0x08CDA0..0x08CDE3: crossing query and ladder state handoff; false declines without mutation.
bool rebel_run_ladder_handoff_in_work_ram(CartridgeRam& ram, std::uint32_t actor_a6) noexcept;
// P1 0x08CCCA..0x08CD07: feature gate and optional terrain ledge probe; nullopt declines.
std::optional<bool> rebel_run_ledge_gate_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6) noexcept;
// The same gate, handing out the driver result of its 0x09A11C sweep (untouched when the gate runs no sweep).
std::optional<bool> rebel_run_ledge_gate_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, TerrainCollisionDriverOutcome* last) noexcept;
// P1 0x08D32A..0x08D343: grounded collision flag handoff; returns the resulting low word of D6.
std::optional<std::uint16_t> rebel_run_ground_flag_in_work_ram(CartridgeRam& ram, std::uint32_t actor_a6,
    std::uint16_t flags_d6) noexcept;
// P1 0x08CA8C..0x08CAB9: optional attack check; nullopt means the native combat path declined.
std::optional<bool> rebel_run_attack_gate_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6);
// P1 0x08CAF0..0x08CBC9: select a rebel action, returning D0.w; nullopt means invalid state.
std::optional<std::uint16_t> select_rebel_run_action_in_work_ram(CartridgeRam& ram, std::uint32_t actor_a6) noexcept;
// P1 0x08D34A..0x08D409: post-animation decisions, through the branch to 0x08E19A.
bool run_rebel_run_post_animation_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6);
struct RebelRunTailResult {
    bool valid = false;
    bool despawned = false;
    std::uint32_t resume_actor_a6 = 0U;
};
// P1 0x08C7B2..0x08C7CF: danger repulsion from signed word delta and bounded strength.
std::uint32_t rebel_danger_repulsion_component(std::uint16_t delta, std::uint16_t strength) noexcept;
// P1 0x08E19A..0x08E1CF: combat, steering, cull and target-sense tail.
RebelRunTailResult run_rebel_run_tail_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6);

struct AttachedPartActorResult {
    bool ok = false;
    bool despawned = false;
    std::uint32_t resume_actor_a6 = 0U;
    FrameList<LspcRegisterWrite> lspc_writes{};
};
bool is_attached_part_actor_handler(std::uint32_t handler) noexcept;
AttachedPartActorResult run_attached_part_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t bios_d00046,
    const std::optional<std::array<std::uint8_t, 2>>& bios_credits_d00034 = std::nullopt) noexcept;
AmbientEffectActorResult run_ambient_effect_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t bios_d00046) noexcept;

inline constexpr std::uint32_t kPlayerHudActorHandler = 0x00099306U;
struct PlayerHudActorResult {
    bool ok = false;
    bool drew = false;
    std::uint32_t resume_actor_a6 = 0U;
    FrameList<LspcRegisterWrite> lspc_writes{};
};
PlayerHudActorResult run_player_hud_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6, std::span<const std::uint8_t> p2_rom = {},
    const std::optional<std::array<std::uint8_t, 2>>& bios_credits_d00034 = std::nullopt) noexcept;

// Join prompt for a player slot that is not playing (P1 0x099062..0x09912F, 0x0997A8..0x0997FF): advance the slot's
// join state (0x000B64 with D0 = 0, table 0x000B54) and, while 0x10C51F is set, blink the prompt with the counter
// 0x10C518 + slot (0x098F58: draw when (old & 0x3F) == 0, erase at 0x30). With the slot's 0x10F003 bit set, the
// credit check 0x00252E (0x100004 on AES; the BIOS CREDIT_CHECK 0xC00450 on MVS) picks "PRESS START" or
// "INSERT COIN" in +0x83, and a change restarts both blink counters. Frames that draw or erase the prompt
// (0x078E92 with the tall-glyph renderer 0x0798FE, palette escape "\\ca\\p4": two cells per character; 0x078B4A
// erase of 11 x 2 cells with 0x0320) come back as LSPC writes. A slot whose state becomes 1 (0x099128, joining) and
// MVS without host credits decline. A shared credit covers the first request at 0x10FDB0.
// Two or more cover both requests at 0x10FDB0/1.
// P1 0x094A30..0x094E4B: the player's post-frame on a scratch copy `r`, run after every lower-body state: surface-8
// callback check, +0x77, the upper-body state (+0x7A), +0x9D/+0x9B, the vehicle check 0x0D3D68, the per-slot bytes at
// 0x10C340 and the 0x0964BE spawn, form changes (table 0x094A20), the palette flash +0x97 (0x085FFC), the
// invulnerability timer +0x82, hurtbox registration 0x078186, deaths (0x094298 / 0x09462E) and the body attack list
// 0x0F7750 (0x077F98). False (a path that is not translated) means the caller discards `r`.
// LSPC register writes (the 0x053606 cell redraw) are appended to `lspc` when given.
// With `skip_upper_body` it starts at 0x094A5E instead (the parachute tick's entry): no 0x053606 cell redraw, +0x77
// or upper-body state.
bool run_player_post_frame_in_work_ram(CartridgeRam& r, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
    std::uint32_t a6, std::uint8_t bios_d00046, FrameList<LspcRegisterWrite>* lspc = nullptr,
    bool skip_upper_body = false) noexcept;

// The player (0x101494 / 0x10153C): translated lower-body states, each followed by the post-frame 0x094A30.
// - 0x09482E riding a vehicle: seat position from the slot record 0x10E882 / 0x10E8A6 (0x0D3E60), +0x98 bit 7.
//   With 0x10C322 set the ride's exits (0x0948FA, 0x0949B4) are not translated and decline.
// Upper-body states (+0x7A): 0x094EF0 (none) when +0x8E is not 0..3.
bool is_player_actor_handler(std::uint32_t handler) noexcept;
struct PlayerActorResult {
    bool ok = false;
    bool despawned = false;
    std::uint32_t resume_actor_a6 = 0U;
    FrameList<LspcRegisterWrite> lspc_writes{};
};
PlayerActorResult run_player_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t bios_d00046) noexcept;

inline constexpr std::uint32_t kJoinPromptHudActorHandler = 0x00099062U;
struct JoinPromptHudActorResult {
    bool ok = false;
    bool drew = false;
    bool erased = false;
    std::uint32_t resume_actor_a6 = 0U;
    FrameList<LspcRegisterWrite> lspc_writes{};
};
JoinPromptHudActorResult run_join_prompt_hud_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6, const std::optional<std::array<std::uint8_t, 2>>& bios_credits_d00034) noexcept;

// P1 0x0CBC3E..0x0CBC59: load the default high-score table (0x0CBAE8, ten 10-byte rows) to 0x10F00A.
bool load_default_high_scores_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1) noexcept;

// P1 0x0CC210..0x0CC691: high-score name entry (set-up 0x0CC210 / 0x0CC218, entry 0x0CC27A, closing 0x0CC432, 0x0CC47C).
bool is_name_entry_actor_handler(std::uint32_t handler) noexcept;

inline constexpr std::uint32_t kCreditDisplayActorHandler = 0x0008EC88U;
struct CreditDisplayActorResult {
    bool ok = false;
    bool system_return = false;     // left through SYSTEM_RETURN 0xC00444 (0x08E7B4, 0x08E952, 0x08ECE8)
    bool drew = false;
    std::uint32_t resume_actor_a6 = 0U;
    FrameList<LspcRegisterWrite> lspc_writes{};
};
CreditDisplayActorResult run_credit_display_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6, const NativeActorHost& host, std::span<const std::uint8_t> p2_rom = {}) noexcept;

// P1 0x0CC0F0..0x0CC15B: displayed rank for score-table index 0..9, comparing unsigned score longs.
std::optional<std::uint16_t> score_table_display_rank_in_work_ram(
    const CartridgeRam& ram, std::uint16_t index) noexcept;

// --- Slice R: Core Actor Pool Lifecycle, Frame Loop & MVS/AES Credit HUD (P1 0x0022B4..0x00259B) ---
inline constexpr std::uint32_t kObjectDeadHandlerAddress = 0x0000214AU;
inline constexpr std::uint32_t kObjectCleanupSubroutineA = 0x000021B8U;
inline constexpr std::uint32_t kObjectCleanupSubroutineB = 0x00002150U;
inline constexpr std::uint32_t kObjectListHeadAddress = 0x001010A4U;
inline constexpr std::uint32_t kObjectFreeListHeadAddress = 0x00105ACCU;
inline constexpr std::uint32_t kObjectFreeCountAddress = 0x00105AD0U;
inline constexpr std::uint32_t kObjectFrameStackSaveAddress = 0x00105AD4U;
inline constexpr std::uint32_t kObjectFrameLoopAdvanceAddress = 0x00002472U;
inline constexpr std::uint32_t kCreditAesBaseAddress = 0x00100004U;
inline constexpr std::uint32_t kCreditMvsDefaultBaseAddress = 0x00D00034U;
inline constexpr std::uint32_t kCreditMvsAltBaseAddress = 0x0010FE00U;
inline constexpr std::uint32_t kCreditDualSlotFlagAddress = 0x00100002U;
inline constexpr std::uint32_t kCreditMvsFlagAddress = 0x0010FD82U;
inline constexpr std::uint32_t kCreditMvsAltFlagAddress = 0x0010FE80U;
inline constexpr std::uint32_t kCreditBiosCheckBufferAddress = 0x0010FDB0U;
inline constexpr std::uint32_t kCreditBiosCheckRoutineAddress = 0x00C00450U;
inline constexpr std::uint32_t kCreditSingularStringAddress = 0x000024E0U;
inline constexpr std::uint32_t kCreditPluralStringAddress = 0x000024EBU;
inline constexpr std::uint32_t kCreditDrawStringRoutineAddress = 0x00078E7CU;
inline constexpr std::uint32_t kCreditDrawBcdRoutineAddress = 0x00078C88U;

// P1 0x0022B4..0x0022C1: returns true (C=1) iff next_08(actor)->depth_10 > actor->depth_10 (unsigned 16-bit).
std::optional<bool> object_has_child_in_work_ram(
    const CartridgeRam& ram, std::uint32_t actor_address) noexcept;

// P1 0x0022C2..0x0022D3: returns true (C=1) if parent_0c == 0, else delegates to object_is_active_in_work_ram(parent_0c).
std::optional<bool> object_is_parent_active_in_work_ram(
    const CartridgeRam& ram, std::uint32_t actor_address) noexcept;

// P1 0x0022D4..0x0022E3: returns true (C=1) iff *(u32*)actor != 0x0000214A.
std::optional<bool> object_is_active_in_work_ram(
    const CartridgeRam& ram, std::uint32_t actor_address) noexcept;

// P1 0x002344..0x00234D: delegates directly to allocate_object_in_work_ram under explicit_parent_a1.
std::optional<ObjectAllocationPlan> allocate_object_under_parent_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t d0, std::uint32_t d7,
    std::uint32_t handler, std::uint32_t explicit_parent_a1) noexcept;

struct ObjectUnlinkResult {
    bool valid = false;
    bool kicked_watchdog = false;
    bool deferred_due_to_child = false; // stopped at 0x002376 bcs because next->depth > self->depth
    bool root_cleanup_only = false;     // depth_10 == 0 -> marks dead without unlinking
    std::uint32_t unlinked_count = 0U;  // includes cascaded dead-parent unlinks
    std::uint32_t final_actor_a6 = 0U;  // resulting a6 (prev of last unlinked actor, or original actor)
};

// P1 0x00234E..0x0023AF: mark dead, defer if children exist, else unlink and cascade up dead parents.
ObjectUnlinkResult unlink_and_free_object_in_work_ram(
    CartridgeRam& ram, std::uint32_t actor_address) noexcept;

struct ObjectDespawnYieldPlan {
    ObjectUnlinkResult unlink{};
    std::uint32_t restored_stack_sp = 0U;  // *(u32*)0x105AD4
    std::uint32_t resume_address = kObjectFrameLoopAdvanceAddress; // 0x00002472
};

// P1 0x0023B0..0x0023B9: unlink self and record frame-loop yield to 0x00002472.
ObjectDespawnYieldPlan plan_object_despawn_self_and_yield(
    CartridgeRam& ram, std::uint32_t actor_address) noexcept;

struct ObjectFreeDescendantsResult {
    bool valid = false;
    std::uint32_t freed_descendants = 0U;
    std::uint32_t final_actor_a6 = 0U;     // restored to parent via prev_04
};

// P1 0x0023BA..0x0023D3: free all descendant actors whose depth_10 > actor->depth_10.
ObjectFreeDescendantsResult free_object_descendants_in_work_ram(
    CartridgeRam& ram, std::uint32_t actor_address) noexcept;

struct ObjectDespawnSubtreeYieldPlan {
    ObjectFreeDescendantsResult descendants{};
    ObjectDespawnYieldPlan self_yield{};
};

// P1 0x0023D4..0x0023D7: free all descendants then despawn self and yield.
ObjectDespawnSubtreeYieldPlan plan_object_despawn_subtree_and_yield(
    CartridgeRam& ram, std::uint32_t actor_address) noexcept;

struct ObjectRootOpResult {
    bool valid = false;
    bool trapped = false;                 // trap #15 if depth_10 != 0
    std::uint32_t freed_count = 0U;
};

// P1 0x0023D8..0x0023F5: trap #15 if depth_10 != 0, else mark/unlink target and install new_handler_a1.
ObjectRootOpResult replace_root_object_handler_in_work_ram(
    CartridgeRam& ram, std::uint32_t target_a0, std::uint32_t new_handler_a1) noexcept;

// P1 0x0023F6..0x00240D: trap #15 if depth_10 != 0, else free target root actor.
ObjectRootOpResult free_root_object_in_work_ram(
    CartridgeRam& ram, std::uint32_t target_a0) noexcept;

// P1 0x00240E..0x002433: trap #15 if caller_a6->depth_10 != 0 || target_a0->depth_10 != 0, else free descendants.
ObjectRootOpResult free_root_object_children_in_work_ram(
    CartridgeRam& ram, std::uint32_t caller_a6, std::uint32_t target_a0) noexcept;

// P1 0x002434..0x00245B: trap #15 if caller_a6->depth_10 != 0 || target_a0->depth_10 != 0, else free subtree and self.
ObjectRootOpResult free_root_object_subtree_in_work_ram(
    CartridgeRam& ram, std::uint32_t caller_a6, std::uint32_t target_a0) noexcept;

struct ObjectFrameLoopStep {
    bool valid = false;
    std::uint32_t current_actor_a6 = 0U;
    std::uint32_t handler_address = 0U;   // *(u32*)current_actor_a6
    std::uint32_t next_actor_a6 = 0U;     // Snapshot only; a handler may change this link.
    std::uint32_t saved_stack_sp = 0U;    // written to 0x105AD4 when entering from 0x00245C
};

// P1 0x00245C..0x002477: read handler/next_08 (defaulting to head 0x001010A4 on frame start) and record SP save.
ObjectFrameLoopStep plan_object_frame_loop_step(
    CartridgeRam& ram, std::uint32_t actor_address, std::uint32_t frame_stack_sp,
    bool is_frame_start) noexcept;

// P1 0x00246E..0x002477: after the handler returns (or yields), read its
// resulting A6's next link and prepare the next dispatch from current RAM.
ObjectFrameLoopStep continue_object_frame_loop_in_work_ram(
    CartridgeRam& ram, std::uint32_t returned_actor_a6) noexcept;

struct ObjectFrameHandlerResult {
    std::uint32_t returned_actor_a6 = 0U;
    bool end_frame = false;
};

enum class ObjectFrameRunStop { handler_finished, invalid_actor, missing_handler, dispatch_limit };
struct ObjectFrameRunResult {
    ObjectFrameRunStop stop = ObjectFrameRunStop::dispatch_limit;
    std::size_t handlers_called = 0U;
};

// Host-side bounded composition of P1 0x00245C..0x002477. The callback
// implements the selected native handler and reports its resulting A6 or yield.
ObjectFrameRunResult run_object_frame_in_work_ram(
    CartridgeRam& ram, std::uint32_t frame_stack_sp, std::size_t dispatch_limit,
    const std::function<ObjectFrameHandlerResult(CartridgeRam&, const ObjectFrameLoopStep&)>& handler);

// system_return: the last handler ran, then jumped to SYSTEM_RETURN (0xC00444). The pass does not continue.
enum class NativeActorSegmentStop { boundary, unknown_handler, rejected_handler, invalid_actor, dispatch_limit, system_return };
struct NativeActorSegmentResult {
    NativeActorSegmentStop stop = NativeActorSegmentStop::dispatch_limit;
    std::size_t handlers_called = 0U;
    std::uint32_t returned_actor_a6 = 0U; // Cursor from which to resume the original continuation.
    std::uint32_t next_actor_a6 = 0U;
    std::uint32_t next_handler = 0U;
    FrameList<LspcRegisterWrite> lspc_writes{};
};

struct NativeFrameVideoWrite;

// P1 0x00246E..0x002477: continue after an actor and run native handlers until the caller's boundary.
// With transactional=false, a rejected handler may leave partial changes in RAM. The caller must
// stop or restore a harness-owned snapshot on failure. Successful handlers produce identical results.
// When video_writes_sink is non-null, actor LSPC writes are appended directly there instead of out.lspc_writes.
NativeActorSegmentResult run_native_actor_segment_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1_rom, std::span<const std::uint8_t> p2_rom,
    std::uint32_t returned_actor_a6, std::uint32_t boundary_actor_a6, std::size_t dispatch_limit,
    const NativeActorHost& host, bool transactional = true,
    std::vector<NativeFrameVideoWrite>* video_writes_sink = nullptr);

struct CreditHudSingleDraw {
    std::uint32_t credit_ram_address = 0U;
    std::uint32_t label_string_address = 0U; // 0x000024E0 ("CREDIT    ") if bcd < 2 else 0x000024EB ("CREDITS   ")
    std::uint16_t label_vram_pos_d0 = 0U;
    std::uint16_t digits_vram_pos_d0 = 0U;   // eight FIX columns after label start
    std::uint16_t digits_count_d4 = 2U;
};

struct CreditHudDrawState {
    std::uint8_t mvs_flag_10fd82 = 0U;
    std::uint8_t mvs_alt_flag_10fe80 = 0U;
    std::uint8_t dual_slot_100002 = 0U;
    std::uint16_t p1_vram_pos_d0 = 0U;
    std::uint16_t p2_vram_pos_d2 = 0U;
    std::uint8_t credit_bcd_slot0 = 0U;
    std::uint8_t credit_bcd_slot1 = 0U;
};

struct CreditHudDrawPlan {
    std::uint32_t credit_base_address = 0U;
    std::uint8_t draw_count = 0U;            // 1 if dual_slot == 0, 2 if dual_slot != 0
    std::array<CreditHudSingleDraw, 2> draws{};
};

// P1 0x002478..0x0024DF: plan single or dual CREDIT/CREDITS Fix-layer HUD draws using 0x0024E0/0x0024EB strings.
CreditHudDrawPlan plan_credit_hud_draw(const CreditHudDrawState& state) noexcept;

struct CreditSlotBcdResult {
    std::uint32_t credit_ram_address = 0U;
    std::uint8_t effective_slot = 0U;        // (slot & 1) if dual_slot_100002 != 0 else 0
    std::uint8_t credit_bcd = 0U;
};

// P1 0x0024F6..0x00252D: resolve AES/MVS credit byte address and read packed-BCD count for slot.
CreditSlotBcdResult read_credit_slot_bcd(
    std::uint16_t slot_word,
    std::uint8_t mvs_flag_10fd82,
    std::uint8_t mvs_alt_flag_10fe80,
    std::uint8_t dual_slot_100002,
    std::uint8_t credit_bcd_slot0,
    std::uint8_t credit_bcd_slot1) noexcept;

struct CreditStartCheckState {
    std::uint16_t slot_word = 0U;            // andi.w #1, d0
    std::uint8_t mvs_flag_10fd82 = 0U;
    std::uint8_t dual_slot_100002 = 0U;
    std::uint8_t mode_flag_100088 = 0U;      // 0x100088 == 2 forces slot 0 on MVS when dual_slot == 0
    std::uint8_t bios_result_slot0 = 0U;     // byte[0x10FDB0] after BIOS CREDIT_CHECK (0x00C00450)
    std::uint8_t bios_result_slot1 = 0U;     // byte[0x10FDB1] after BIOS CREDIT_CHECK
    std::uint8_t aes_credit_slot0 = 0U;      // byte[0x100004]
    std::uint8_t aes_credit_slot1 = 0U;      // byte[0x100005]
};

struct CreditStartCheckResult {
    bool called_bios_credit_check = false;   // true on MVS (0x10FD82 != 0)
    std::uint32_t checked_ram_address = 0U;  // 0x10FDB0/1 on MVS, 0x100004/5 on AES
    bool can_start = false;                  // checked byte != 0
};

// P1 0x00252E..0x002583: check MVS BIOS CREDIT_CHECK or AES counter for whether slot can start.
CreditStartCheckResult check_credit_slot_can_start(const CreditStartCheckState& state) noexcept;

// P1 0x002584..0x00259B: build start-eligible mask (bit 0 = P1, bit 1 = P2) from check_credit_slot_can_start.
std::uint8_t build_credit_startable_mask(const CreditStartCheckState& base_state) noexcept;

// --- Slice S: Terrain Collision Helpers, Spawn Floor Search, Projectile Placement, Parent Watcher & P2 Atan2 ---

inline constexpr std::uint32_t kTerrainGroundedUnboundedEntryAddress = 0x00099EE2U;
inline constexpr std::uint32_t kTerrainGroundedCollisionCoreAddress = 0x00099F06U;
inline constexpr std::uint32_t kTerrainDriverEntryAddress = 0x000982E2U;
inline constexpr std::uint32_t kTerrainPointQueryEntryAddress = 0x000987D2U;
inline constexpr std::uint32_t kTerrainSnapFloorCoreAddress = 0x00098822U;
inline constexpr std::uint32_t kTerrainRefreshMotionEntryAddress = 0x00002ED6U;
inline constexpr std::uint32_t kTerrainParentWatcherTickAddress = 0x0009A310U;
inline constexpr std::uint16_t kTerrainParentWatcherMinFreeSlots = 0x000EU;
inline constexpr std::size_t kP2Atan2LogTableOffset = 0x001E0306U;
inline constexpr std::size_t kP2Atan2AngleTableOffset = 0x001E0406U;
inline constexpr std::size_t kP2Atan2TablesSize = 0x00000200U;

struct TerrainProbeConfig {
    std::uint8_t bounds_435c = 0U;
    std::uint8_t bounds_435f = 0U;
    std::uint8_t mode_435b = 0U;
    std::uint32_t ignore_surface_4356 = 0U;
    std::uint8_t oneway_gate_435a = 0U;
};

struct TerrainDriverCallInput {
    std::uint32_t x_28 = 0U;
    std::uint32_t y_2c = 0U;
    std::uint32_t dx = 0U;
    std::uint32_t dy = 0U;
    std::uint32_t surface_38 = 0U;
};

struct TerrainDriverCallResult {
    std::uint32_t x_28 = 0U;
    std::uint32_t y_2c = 0U;
    std::uint32_t surface_38 = 0U;
    std::uint8_t status_d6 = 0U;
    std::uint16_t angle_d7 = 0U;
    std::uint32_t surface_origin_x_14 = 0U;
    std::uint32_t surface_origin_y_18 = 0U;
};

struct TerrainGroundedUnboundedEntryPlan {
    std::uint8_t bounds_435c = 0U;
    std::uint8_t bounds_435f = 0U;
    std::uint32_t next_address = kTerrainGroundedCollisionCoreAddress;
};

// P1 0x099EE2..0x099EEB: disable terrain bounds before jumping into grounded collision core 0x099F06.
TerrainGroundedUnboundedEntryPlan plan_terrain_grounded_unbounded_entry() noexcept;

struct TerrainGroundedRollbackState {
    std::uint32_t saved_x_28 = 0U;
    std::uint32_t saved_y_2c = 0U;
    std::uint32_t saved_surface_38 = 0U;
    std::uint32_t post_x_28 = 0U;
    std::uint32_t post_y_2c = 0U;
    std::uint32_t post_surface_38 = 0U;
    std::uint8_t post_flags_13 = 0U;
    std::uint8_t post_flags_14 = 0U;
    std::uint16_t post_angle_d7 = 0U;
};

struct TerrainGroundedRollbackResult {
    bool rolled_back = false;
    std::uint32_t final_x_28 = 0U;
    std::uint32_t final_y_2c = 0U;
    std::uint32_t final_surface_38 = 0U;
    std::uint8_t final_flags_14 = 0U;
    bool calls_refresh_motion = false;
    std::uint32_t refresh_target = 0U;
};

// P1 0x099FDC..0x09A01B: roll back grounded step onto saved (x, y, surface) when grounded on non-flat surface (d7 != 0x4000).
TerrainGroundedRollbackResult evaluate_terrain_grounded_step_or_rollback(
    const TerrainGroundedRollbackState& state) noexcept;

struct TerrainSnapToFloorResult {
    bool uses_bounded_setup = false;
    TerrainProbeConfig config{};
    std::uint32_t snap_x_28 = 0U;
    std::uint32_t snap_y_2c = 0U;
    std::uint32_t snap_vx_30 = 0U;
    std::uint32_t snap_vy_34 = 0U;
    std::uint32_t snap_surface_38 = 0U;
    std::uint8_t final_flags_13 = 0U;
    bool calls_refresh_motion = true;
};

// P1 0x09A01C..0x09A061 (unbounded) & 0x09A062..0x09A069 (bounded): snap actor onto floor after 0x098822, zero velocity, set grounded bit 6.
TerrainSnapToFloorResult apply_terrain_snap_to_floor(
    bool bounded,
    std::uint8_t flags_13,
    std::uint32_t snapped_x_28,
    std::uint32_t snapped_y_2c,
    std::uint32_t snapped_surface_38) noexcept;

struct TerrainSpawnFloorSearchResult {
    bool found = false;
    std::uint16_t final_x_hi = 0U;
    std::uint32_t probe_count = 0U;
    bool found_on_right_scan = false;
};

// P1 0x09A06A..0x09A11B: horizontal scan (-3 then +3 across screen X 0x001C..0x0123) seeking 7 consecutive floor hits via 0x09A21E.
TerrainSpawnFloorSearchResult find_terrain_spawn_floor_x(
    std::uint16_t start_x_hi,
    std::int16_t probe_dy,
    bool (*probe_floor)(std::uint16_t candidate_x_hi, std::int16_t neg_probe_dy, void* ctx) noexcept,
    std::int16_t (*compute_screen_x)(std::uint16_t candidate_x_hi, void* ctx) noexcept,
    void* ctx,
    std::uint32_t max_iterations = 512U) noexcept;

struct TerrainLedgeProbeResult {
    TerrainProbeConfig config{};
    TerrainDriverCallInput pass1{};
    bool ran_pass2 = false;
    TerrainDriverCallInput pass2{};
    bool hit = false;
};

// P1 0x09A11C..0x09A18D: two-pass ledge floor probe with 0x435B = 0xFF and second vertical drop (-|dx| - 8 px).
TerrainLedgeProbeResult evaluate_terrain_probe_ledge_step(
    std::uint8_t flags_13,
    std::uint32_t x_28,
    std::uint32_t y_2c,
    std::uint32_t surface_38,
    std::int16_t dx_pixels,
    const TerrainDriverCallResult& pass1_result,
    const TerrainDriverCallResult& pass2_result) noexcept;

struct TerrainSegmentProbePlan {
    TerrainProbeConfig config{};
    TerrainDriverCallInput driver_input{};
    std::uint32_t tail_target = kTerrainDriverEntryAddress;
};

// P1 0x09A18E..0x09A1D1: configure unbounded terrain raycast from actor+(start_x, start_y) to +(end_x, end_y).
TerrainSegmentProbePlan plan_terrain_probe_segment_from_offset(
    std::uint8_t flags_13,
    std::uint32_t x_28,
    std::uint32_t y_2c,
    std::uint32_t surface_38,
    std::int16_t start_x,
    std::int16_t start_y,
    std::int16_t end_x,
    std::int16_t end_y) noexcept;

struct TerrainWallProbeResult {
    TerrainProbeConfig config{};
    TerrainDriverCallInput driver_input{};
    bool wall_hit = false;
};

// P1 0x09A1D2..0x09A21D: probe (dx, dy) via 0x0982E2 and return bit 1 (wall hit) of status d6.
TerrainWallProbeResult evaluate_terrain_probe_wall_hit(
    std::uint8_t flags_13,
    std::uint32_t x_28,
    std::uint32_t y_2c,
    std::uint32_t surface_38,
    std::int16_t dx_pixels,
    std::int16_t dy_pixels,
    std::uint8_t driver_status_d6) noexcept;

struct TerrainFloorDistanceResult {
    TerrainProbeConfig config{};
    TerrainDriverCallInput driver_input{};
    std::uint32_t start_world_y = 0U;
    bool hit = false;
    std::int16_t delta_y_pixels = 0;
};

// P1 0x09A21E..0x09A28B: vertical floor probe returning pixel delta from start world Y (with dynamic surface origin).
TerrainFloorDistanceResult evaluate_terrain_probe_floor_distance(
    std::uint8_t flags_13,
    std::uint32_t x_28,
    std::uint32_t y_2c,
    std::uint32_t surface_38,
    std::uint32_t start_surface_origin_y_18,
    std::int16_t dy_pixels,
    const TerrainDriverCallResult& driver_result) noexcept;

struct TerrainPointQueryPlan {
    TerrainProbeConfig config{};
    std::uint32_t query_x = 0U;
    std::uint32_t query_y = 0U;
    std::uint32_t surface_38 = 0U;
    std::uint32_t tail_target = kTerrainPointQueryEntryAddress;
};

// P1 0x09A28C..0x09A2C3: integer-aligned point offset query into 0x0987D2.
TerrainPointQueryPlan plan_terrain_query_point_offset(
    std::uint8_t flags_13,
    std::uint32_t x_28,
    std::uint32_t y_2c,
    std::uint32_t surface_38,
    std::int16_t dx_pixels,
    std::int16_t dy_pixels) noexcept;

struct TerrainPlaceChildResult {
    TerrainProbeConfig config{};
    TerrainDriverCallInput driver_input{};
    std::uint32_t child_x_28 = 0U;
    std::uint32_t child_y_2c = 0U;
    std::uint32_t child_surface_38 = 0U;
    std::uint8_t masked_status_d6 = 0U;
};

// P1 0x09A2C4..0x09A30F: sweep child spawn offset via 0x0982E2, place child (x, y, surface), mask status with 0x15.
TerrainPlaceChildResult apply_terrain_place_child_at_offset(
    std::uint8_t check_oneway_byte,
    std::uint32_t parent_x_28,
    std::uint32_t parent_y_2c,
    std::uint32_t parent_surface_38,
    std::int16_t dx_pixels,
    std::int16_t dy_pixels,
    const TerrainDriverCallResult& driver_result) noexcept;

struct TerrainParentWatcherTickResult {
    bool valid = false;
    bool parent_active = false;
    bool despawns_self = false;
    std::uint32_t despawn_target = 0U;
};

// P1 0x09A310..0x09A321: tick watcher actor that despawns via 0x0023B0 when its parent is inactive.
TerrainParentWatcherTickResult tick_terrain_parent_watcher_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t actor_address) noexcept;

struct TerrainParentWatcherSpawnResult {
    bool allocated = false;
    std::uint32_t child_address = 0U;
    std::uint32_t copied_3c = 0U;
    std::uint32_t copied_40 = 0U;
    bool calls_refresh_motion = true;
};

// P1 0x09A322..0x09A34B: spawn watcher actor (min_free_slots 0x000E, handler 0x09A310) copying parent +0x3C/+0x40 to +0x7A/+0x72.
std::optional<TerrainParentWatcherSpawnResult> spawn_terrain_parent_watcher_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t parent_address,
    std::uint32_t d7 = 0U) noexcept;

struct TerrainDualPassResult {
    TerrainDriverCallInput pass1{};
    std::uint32_t pass1_world_x = 0U;
    std::uint32_t pass1_world_y = 0U;
    TerrainDriverCallInput pass2{};
    std::uint32_t final_world_x = 0U;
    std::uint32_t final_world_y = 0U;
    std::uint16_t final_angle_d7 = 0U;
};

// P1 0x09A34C..0x09A3A7: dual-pass terrain sweep from actor world (+0x3C/+0x40) with surface origin adjustment and angle - 0x4000.
TerrainDualPassResult evaluate_terrain_probe_dual_pass_to_target(
    std::uint32_t world_x_3c,
    std::uint32_t world_y_40,
    std::uint32_t offset_d0,
    std::uint32_t offset_d1,
    std::uint32_t target1_x_d2,
    std::uint32_t target1_y_d3,
    const TerrainDriverCallResult& pass1_result,
    const TerrainDriverCallResult& pass2_result) noexcept;

// P2 0x1E053E..0x1E059F (+ log/atan tables P2 0x1E0306..0x1E0505): fast 8-bit log-atan2 angle (0x00..0xFF).
std::optional<std::uint8_t> p2_atan2_byte(
    std::span<const std::uint8_t> p2_tables_or_rom,
    std::int16_t dx,
    std::int16_t dy) noexcept;
// The 68000 cycles of that, for the same tables and values.
std::uint32_t p2_atan2_cycles(std::span<const std::uint8_t> p2_tables_or_rom, std::int16_t dx, std::int16_t dy) noexcept;

// P1 0x09A3A8..0x09A3C9: convert 16.16 vector (dx_fp, dy_fp) to 16-bit angle word via P2 atan2 (256 * ang8).
std::optional<std::uint16_t> compute_terrain_vector_angle_word(
    std::span<const std::uint8_t> p2_tables_or_rom,
    std::uint32_t dx_fp,
    std::uint32_t dy_fp) noexcept;

// --- Slice T: Motion Node Initializers, Vertical Terrain Shapes, Point Queries, Floor-Snap Core, Dynamic Slots & Inhibit ---

inline constexpr std::uint32_t kMotionNodeRefreshEntryAddress = 0x00002EDAU;
inline constexpr std::uint32_t kMotionNodeByteSize = 0x26U;
inline constexpr std::uint32_t kDynamicTerrainSlotBaseAddress = 0x0010C3B6U;
inline constexpr std::uint32_t kDynamicTerrainSlotStride = 0x0000002CU;
inline constexpr std::uint32_t kDynamicTerrainSlotCount = 8U;
inline constexpr std::uint32_t kDynamicTerrainPrimaryStageAddress = 0x0010E76AU;
inline constexpr std::uint32_t kInteractionInhibitFlagAddress = 0x0010C521U;
inline constexpr std::uint32_t kInteractionResetCallbackAddress = 0x00078168U;
inline constexpr std::uint32_t kPlayer1InteractionFlagAddress = 0x00101278U;
inline constexpr std::uint32_t kPlayer2InteractionFlagAddress = 0x00101320U;

// P1 0x002E7C..0x002EA5: clear 0x26 bytes of a work-RAM motion node (`a0`) cleanly.
bool clear_motion_node_in_work_ram(CartridgeRam& ram, std::uint32_t node_address) noexcept;

struct MotionNodeInitResult {
    bool valid = false;
    std::uint32_t node_address = 0U;
    std::uint32_t local_x = 0U;
    std::uint32_t local_y = 0U;
    std::uint32_t parent_address = 0U;
    std::uint16_t stamp_word_24 = 0U;
    std::uint32_t tail_refresh_target = kMotionNodeRefreshEntryAddress;
};

// P1 0x002EC4..0x002ED5: write parent (+0x10), fixed-point (local_x, local_y) (+0x00..+0x07), stamp=0 (+0x24) and tail to 0x002EDA.
MotionNodeInitResult init_motion_node_fixed_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t node_address,
    std::uint32_t local_x_fp,
    std::uint32_t local_y_fp,
    std::uint32_t parent_address) noexcept;

// P1 0x002EA6..0x002EC3: initialize actor's embedded motion node (`actor + 0x28`) from integer (x_pixels, y_pixels) and tail to 0x002EDA.
MotionNodeInitResult init_actor_motion_node_integer_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_address,
    std::int16_t x_pixels,
    std::int16_t y_pixels,
    std::uint32_t parent_address) noexcept;

// P1 0x002ED6..0x002ED9: resolve actor's embedded motion node (`actor + 0x28`) before falling into 0x002EDA.
std::optional<std::uint32_t> resolve_actor_motion_node_address(std::uint32_t actor_address) noexcept;

// P1 0x0979A0..0x0979A7: vertical shape returning no-surface sentinel 0x80000000.
std::uint32_t evaluate_terrain_vertical_no_surface() noexcept;

// P1 0x0979A8..0x0979D7: vertical conditional flat surface gated by bounds_435c == 0 and direction bit 0x4364.
std::uint32_t evaluate_terrain_vertical_conditional_flat(
    std::uint8_t bounds_435c,
    std::uint8_t dir_4364,
    std::uint32_t local_y) noexcept;

struct TerrainObjectPointSample {
    std::uint32_t object_address = 0U;
    std::uint32_t origin_x_14 = 0U;
    std::uint32_t origin_y_18 = 0U;
    std::uint32_t decoded_cell_d7 = 0U;
};

struct TerrainPointMatchResult {
    bool found = false;
    std::uint32_t final_x = 0U;
    std::uint32_t final_y = 0U;
    std::uint32_t final_surface = 0U;
    std::uint16_t matched_tag_436a = 0U;
    std::uint32_t checked_count = 0U;
};

// P1 0x098770..0x0987D1: find terrain object containing point matching target high tag word d7; restores original coords on miss.
TerrainPointMatchResult find_matching_terrain_surface_at_point(
    std::uint32_t start_x,
    std::uint32_t start_y,
    std::uint32_t start_surface,
    std::uint32_t start_origin_x_14,
    std::uint32_t start_origin_y_18,
    std::uint16_t target_tag_d7,
    std::span<const TerrainObjectPointSample> candidates) noexcept;

struct TerrainPointOccupiedResult {
    bool occupied = false;
    std::uint32_t final_x = 0U;
    std::uint32_t final_y = 0U;
    std::uint32_t final_surface = 0U;
    std::uint32_t final_cell_d7 = 0U;
    std::uint32_t checked_count = 0U;
};

// P1 0x0987D2..0x098821: test point occupancy across candidate terrain objects (returns nonzero low cell word on hit).
TerrainPointOccupiedResult query_terrain_point_occupied(
    std::uint32_t start_x,
    std::uint32_t start_y,
    std::uint32_t start_surface,
    std::uint32_t start_origin_x_14,
    std::uint32_t start_origin_y_18,
    std::span<const TerrainObjectPointSample> candidates) noexcept;

struct TerrainSnapFloorStepEval {
    std::uint32_t filtered_cell_d7 = 0U;
    std::uint32_t vertical_dist_d7 = 0x80000000U;
};

struct TerrainSnapFloorCandidate {
    std::uint32_t object_address = 0U;
    std::uint32_t origin_x_14 = 0U;
    std::uint32_t origin_y_18 = 0U;
};

struct TerrainSnapFloorCoreResult {
    std::uint32_t best_x = 0U;
    std::uint32_t best_y = 0U;
    std::uint32_t best_dist_d7 = 0x80000000U;
    std::uint32_t best_surface = 0U;
    std::uint16_t best_tag_43b0 = 0U;
    bool rebased_to_primary_stage = false;
    std::uint32_t step_eval_count = 0U;
};

// P1 0x098822..0x09894D: multi-step downward floor snap across candidate terrain objects with 0x0010E76A stage rebase.
TerrainSnapFloorCoreResult run_terrain_snap_to_floor_core(
    std::uint32_t start_x,
    std::uint32_t start_y,
    std::uint32_t start_surface,
    std::uint32_t start_origin_x_14,
    std::uint32_t start_origin_y_18,
    std::uint32_t primary_stage_origin_x_14,
    std::uint32_t primary_stage_origin_y_18,
    std::span<const TerrainSnapFloorCandidate> candidates,
    TerrainSnapFloorStepEval (*eval_step)(std::uint32_t object_address, std::uint32_t local_x, std::uint32_t local_y, void* ctx) noexcept,
    void* ctx) noexcept;

struct DynamicTerrainSlotOpResult {
    bool valid = false;
    bool trapped = false;
    bool modified = false;
    std::uint8_t slot_index = 0xFFU;
    std::uint32_t slot_address = 0U;
    bool calls_refresh_motion = false;
    bool calls_init_fixed = false;
};

// P1 0x09894E..0x098955: clear actor's dynamic terrain slot index byte (+0x68) to 0xFF.
bool clear_actor_dynamic_terrain_slot_index_in_work_ram(CartridgeRam& ram, std::uint32_t actor_address) noexcept;

// P1 0x098956..0x098995: release actor's dynamic terrain slot (zero descriptor +0x26, cooldown +0x2A = 2, actor +0x68 = 0xFF),
// then refresh the slot's motion node (0x002EDA).
DynamicTerrainSlotOpResult release_dynamic_terrain_slot_in_work_ram(
    CartridgeRam& ram, std::uint32_t actor_address) noexcept;

// P1 0x098996..0x0989BB: zero descriptors (+0x26) and cooldowns (+0x2A) and clear motion nodes across all 8 slots.
std::uint32_t init_all_dynamic_terrain_slots_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x0989BC..0x0989E1: for all 8 dynamic terrain slots decrement a nonzero cooldown (+0x2A) and run
// refresh_motion (P1 0x002EDA). Returns the number decremented; nullopt (no change) if a refresh rejects.
std::optional<std::uint32_t> tick_all_dynamic_terrain_slots_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x0989E2..0x098A75: attach free dynamic terrain slot (if actor +0x68 == 0xFF) or update slot transform/descriptor,
// both ending in refresh_motion (P1 0x002EC4 / 0x002EDA). 0x0989E2 clears the pixel offsets; 0x0989E6 keeps D0/D1.
// A rejected refresh rolls back and returns an invalid result.
DynamicTerrainSlotOpResult attach_or_update_dynamic_terrain_slot_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_address,
    std::uint32_t descriptor_ptr,
    std::int16_t offset_x_px = 0,
    std::int16_t offset_y_px = 0) noexcept;

// P1 0x098C14..0x098C23: set interaction inhibit flag 0x10C521 = 0xFF and return reset helper target 0x00078168.
std::uint32_t enable_interaction_inhibit_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x098C24..0x098C39: clear interaction inhibit 0x10C521 and player interaction flags 0x101278 / 0x101320.
void disable_interaction_inhibit_in_work_ram(CartridgeRam& ram) noexcept;

// --- Slice U: Cartridge USER Entry, Slot Transitions, LSPC Auto-Anim, AABB Overlap, Sorted Array, IRQs & Fix Clear ---

inline constexpr std::uint32_t kBiosUserFlagAddress = 0x0010FD80U;
inline constexpr std::uint32_t kBiosMvsFlagAddress = 0x0010FD82U;
inline constexpr std::uint32_t kBiosCountryCodeAddress = 0x0010FD83U;
inline constexpr std::uint32_t kBiosSoftDipSourceAddress = 0x0010FD92U;
inline constexpr std::uint32_t kBiosUserRequestAddress = 0x0010FDAEU;
inline constexpr std::uint32_t kBiosUserModeAddress = 0x0010FDAFU;
inline constexpr std::uint32_t kBiosPlayerMod1Address = 0x0010FDB6U;
inline constexpr std::uint32_t kBiosPlayerMod2Address = 0x0010FDB7U;
inline constexpr std::uint32_t kBiosSystemInt1Address = 0x00C00438U;
inline constexpr std::uint32_t kBiosSystemReturnAddress = 0x00C00444U;
inline constexpr std::uint32_t kBiosSystemIoAddress = 0x00C0044AU;
inline constexpr std::uint32_t kCartridgeBootlegWarningAddress = 0x00000BA2U;
inline constexpr std::uint32_t kIrqNopHandlerAddress = 0x00000DACU;
inline constexpr std::uint32_t kIrqVblankGameTickAddress = 0x00001450U;
inline constexpr std::uint32_t kObjectFrameLoopEntryAddress = 0x0000245CU;
inline constexpr std::size_t kPlayerSlotTransitionTableOffset = 0x00000B54U;
inline constexpr std::size_t kPlayerSlotTransitionTableSize = 16U;
inline constexpr std::size_t kFixLayerClearCellCount = 1280U;

// P1 0x000800..0x00083B: resolve dual-credit slot flag 0x100002 (0xFF on AES, 0x10FEF8 != 0, or MVS USA country==1).
std::uint8_t init_dual_credit_slot_flag_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x00083C..0x000847: copy BIOS soft-DIP byte 0x10FD92 -> 0x100000.
std::uint8_t init_soft_dip_copy_byte_in_work_ram(CartridgeRam& ram) noexcept;

enum class CartridgeUserExitKind : std::uint8_t {
    SystemReturnColdBoot,
    SystemReturnInvalidRequest,
    BootlegWarning,
    EnterFrameLoop,
};

struct CartridgeUserEntryResult {
    CartridgeUserExitKind exit_kind = CartridgeUserExitKind::SystemReturnInvalidRequest;
    std::uint32_t exit_target = kBiosSystemReturnAddress;
    std::uint16_t irq_ack_3c000c = 0x0004U;
    std::uint16_t rom_bank_2ffff0 = 1U;
    bool called_init_user_flag = false;
    bool cleared_f000_word = false;
    std::array<std::uint32_t, 6> init_calls{};
    std::uint8_t init_call_count = 0U;
};

// P1 0x000848..0x000A13: Neo Geo USER entry dispatcher (requests 0=cold boot, 1=demo/eye-catcher, 2=title, 3=game start).
CartridgeUserEntryResult run_cartridge_user_entry_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t lspc_mode_word_3c0006,
    std::uint16_t mvs_security_word_d00100 = 0U) noexcept;

struct PlayerSlotTransitionResult {
    bool trapped = false;
    std::uint8_t next_status = 0U;
    std::uint8_t table_index = 0U;
};

// P1 0x000B64..0x000B85 (+ P1 data 0x000B54..0x000B63): apply 4x4 player slot status transition matrix.
std::optional<PlayerSlotTransitionResult> apply_player_slot_transition(
    std::span<const std::uint8_t> table_or_p1_rom,
    std::uint8_t current_status,
    std::uint8_t event_d0) noexcept;

// P1 0x000D5E..0x000D91: configure LSPC auto-animation speed mirror (0x100012/0x100013) and return 0x3C0006 control word.
std::uint16_t set_lspc_auto_anim_speed_in_work_ram(CartridgeRam& ram, std::uint16_t speed_d0) noexcept;

// P1 0x000D92..0x000DAB: read current LSPC auto-animation speed (0 if disabled via bit 3 of 0x100013, else 1..256).
std::uint16_t get_lspc_auto_anim_speed_from_work_ram(const CartridgeRam& ram) noexcept;

// P1 0x000DAC..0x000DC3: clear LSPC IRQ enable bit 4 (0x100013) and point VBlank/HBlank vectors to 0x000DAC RTS stub.
void reset_irq_handlers_to_nop_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x000DC4..0x000DD9: return bit 15 of LSPC mode word 0x3C0006.
bool test_lspc_mode_bit15(std::uint16_t lspc_mode_word_3c0006) noexcept;

// P1 0x000DDA..0x000DE5: copy count_d7 bytes (65536 if count_d7 == 0) from src to dst.
bool copy_memory_bytes(
    std::span<const std::uint8_t> src,
    std::span<std::uint8_t> dst,
    std::uint16_t count_d7) noexcept;

struct AabbBox {
    std::int16_t dx = 0;
    std::int16_t dy = 0;
    std::int16_t width = 0;
    std::int16_t height = 0;
};

// P1 0x000DE6..0x000E63: signed 16-bit wrapping AABB overlap test (strict < on positive diff, >= 0 on negative diff).
bool test_aabb_overlap(
    std::int16_t x1,
    std::int16_t y1,
    const AabbBox& box1,
    std::int16_t x2,
    std::int16_t y2,
    const AabbBox& box2) noexcept;

// P1 0x000E64..0x000EB1: scan fixed-stride array and shift tail up to insert new_item at first match (compare_fn >= 0).
std::optional<std::size_t> insert_sorted_array_element(
    std::span<std::uint8_t> array_bytes,
    std::uint16_t elem_stride,
    std::uint16_t elem_count,
    std::span<const std::uint8_t> new_item,
    std::int8_t (*compare_fn)(std::span<const std::uint8_t> existing_elem, std::span<const std::uint8_t> new_item, void* ctx) noexcept,
    void* ctx) noexcept;

// P1 0x000EB2..0x000ED1: read active player mask from BIOS bytes 0x10FDB6 (bit 0) and 0x10FDB7 (bit 1).
std::uint8_t read_bios_active_player_mask(const CartridgeRam& ram) noexcept;

struct IrqVblankDispatchPlan {
    std::uint16_t irq_ack_3c000c = 0x0004U;
    bool delegates_to_bios_int1 = false;
    std::uint32_t bios_int1_target = 0U;
    std::uint32_t user_callback = 0U;
    std::uint32_t game_tick_target = 0U;
    std::uint32_t bios_io_target = 0U;
    std::uint16_t restored_bank_100014 = 0U;
    std::uint16_t restored_vram_addr_100010 = 0U;
    std::uint8_t lspc_bit3_flag_100001 = 0U;
};

// P1 0x000EDC..0x000F53: VBlank IRQ dispatch (BIOS SYSTEM_INT1 if 0x10FD80 >= 0, else user callback + 0x001450 + SYSTEM_IO).
IrqVblankDispatchPlan plan_irq_vblank_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t lspc_mode_word_3c0006,
    std::uint16_t ack_mask = 0x0004U) noexcept;

// P1 0x000FAE..0x000FB9: Timer IRQ wrapper acknowledging bits 1+2 (0x0006) before entering VBlank handler.
IrqVblankDispatchPlan plan_irq_timer_ack_and_vblank_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t lspc_mode_word_3c0006) noexcept;

struct IrqHblankDispatchPlan {
    std::uint16_t irq_ack_3c000c = 0x0002U;
    bool game_running = false;
    std::uint32_t user_callback = 0U;
    std::uint16_t restored_bank_100014 = 0U;
    std::uint16_t restored_vram_addr_100010 = 0U;
};

// P1 0x000F54..0x000FAD: HBlank IRQ dispatch (early RTE ack 0x0002 if 0x10FD80 >= 0, else invoke callback 0x10000A).
IrqHblankDispatchPlan plan_irq_hblank_in_work_ram(const CartridgeRam& ram) noexcept;

struct FixLayerClearWrite {
    std::uint16_t vram_address = 0U;
    std::uint16_t tile_word = 0U;
};

// P1 0x0CC046..0x0CC0EF: ordered Fix-cell writes for one high-score row.
struct ScoreTableRowDrawPlan {
    std::array<FixLayerClearWrite, 51> writes{};
    std::uint16_t rank = 0U;
};
std::optional<ScoreTableRowDrawPlan> plan_score_table_row_in_work_ram(
    const CartridgeRam& ram, std::span<const std::uint8_t> p1_rom, std::uint16_t index) noexcept;

// P1 0x000FBA..0x000FF5: build 1,280-cell Fix-layer clear plan (0x7000..0x701F=0x0020, 0x7020..0x74DF=0x00FF, 0x74E0..0x74FF=0x0020).
void build_fix_layer_clear_plan(std::span<FixLayerClearWrite, kFixLayerClearCellCount> out_writes) noexcept;

// --- Slice V: Frame Scheduler VBlank Stack, VBlank Game Tick (0x001450), Root Frame Actor & Pause Subsystem ---

inline constexpr std::uint32_t kFrameSchedulerStackFloorAddress = 0x00100092U;
inline constexpr std::uint32_t kFrameSchedulerStackTopAddress = 0x00101092U;
inline constexpr std::uint32_t kFrameSchedulerEntrySize = 0x40U;
inline constexpr std::uint32_t kFrameRootActorTickAddress = 0x000015BAU;
inline constexpr std::uint32_t kFrameRootActorCounterAddress = 0x00101110U;
inline constexpr std::uint32_t kDebugHudFormatStringAddress = 0x000014E6U;
inline constexpr std::size_t kDebugHudFormatAndPointersSize = 186U;
inline constexpr std::uint32_t kPauseHudShowStringAddress = 0x00001758U;
inline constexpr std::uint32_t kPauseHudClearStringAddress = 0x00001768U;
inline constexpr std::size_t kPauseHudStringsSize = 30U;

struct FrameSchedulerEnqueueResult {
    bool enqueued = false;
    std::uint32_t new_stack_ptr_101092 = 0U;
    std::uint32_t callback_address = 0U;
};

// P1 0x001428..0x00144F: defer the caller's caller to the next flushed VBlank. The ROM pushes a
// 0x40-byte entry below the pointer at 0x101092: the continuation (the return address two frames
// up) at +0x3C, the caller's A6 at +0x38 and D0-D7/A0-A5 at +0x00..+0x37, then returns to its
// caller with that continuation frame removed. The host supplies those register values and
// performs the stack-frame removal. A pointer at or below 0x100092 stores nothing (the ROM then
// drops the continuation); a pointer above 0x101092 or odd is rejected as a native precondition.
FrameSchedulerEnqueueResult enqueue_frame_vblank_callback_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t continuation_address,
    std::uint32_t saved_a6 = 0U,
    const std::array<std::uint32_t, 14>& d0_a5 = {}) noexcept;

struct FrameVblankGameTickResult {
    bool reentered_busy = false;
    std::uint8_t subframe_counter_10008a = 0U;
    bool calls_input_tick_0845ae = false;
    bool reached_30hz_cadence = false;
    bool ran_vblank_callbacks = false;
    std::uint32_t drained_callback_count = 0U;
    std::uint8_t vblank_done_flag_10008d = 0U;
    bool calls_dispatch_sound_002704 = false;
};

// P1 0x001450..0x0014E5: VBlank game tick (subframe counter, busy guard, 30 Hz cadence drain, sound queue dispatch).
FrameVblankGameTickResult run_frame_vblank_game_tick_in_work_ram(
    CartridgeRam& ram,
    bool frame_ready_07f9c4 = true) noexcept;

// P1 0x0015A0..0x0015B9: initialize root frame actor, reset counters, enable pause mode 1, init pause state.
bool init_frame_root_actor_in_work_ram(CartridgeRam& ram, std::uint32_t root_actor_address) noexcept;

struct FrameRootTickResult {
    bool valid = false;
    bool trapped_counter_mismatch = false;
    bool enabled_shadow_mode = false;
    bool drew_debug_hud = false;
    std::uint16_t cpu_load_100090 = 0U;
    std::uint8_t last_frame_vblanks_10008b = 0U;
    std::uint8_t pause_mode_10008e = 0U;
    std::uint8_t pause_resume_pulse_10008f = 0U;
    bool dimmed_for_pause = false;
    bool restored_from_pause = false;
    std::uint16_t next_frame_counter_10000e = 0U;
};

struct FrameRootPostPauseResult {
    bool valid = false;
    bool waiting_for_vblank = false;
    bool palette_dim_requested = false;
    bool palette_restore_requested = false;
    bool counter_trap = false;
    bool parity_ticked = false;
};

// P1 0x001680..0x00170D: continue the root actor after the pause call.
FrameRootPostPauseResult continue_frame_root_after_pause_in_work_ram(
    CartridgeRam& ram, std::uint32_t root_actor_address,
    std::uint8_t pause_tick_return_d0) noexcept;

// Also execute the ROM's palette backup/fade or restore calls in their original order.
FrameRootPostPauseResult continue_frame_root_after_pause_with_palette_in_work_ram(
    CartridgeRam& ram, std::uint32_t root_actor_address,
    std::uint8_t pause_tick_return_d0) noexcept;

// P1 0x0016B4..0x0016BD: poll the pause loop's VBlank counter.
std::uint32_t pause_vblank_wait_target(const CartridgeRam& ram) noexcept;

// P1 0x001650..0x001657: consume the frame-ready flag and return the next PC.
std::uint32_t poll_frame_vblank_wait_in_work_ram(CartridgeRam& ram) noexcept;

struct FrameRootWaitEntryResult {
    bool accepted = false;
    std::uint32_t video_address = 0U;
    std::uint16_t video_word = 0U;
    std::uint32_t next_pc = 0U;
};
// P1 0x0015F6..0x00164F: enter the VBlank poll when the debug HUD branch is not taken.
FrameRootWaitEntryResult begin_frame_root_wait_in_work_ram(CartridgeRam& ram) noexcept;

struct PauseVblankResumeResult {
    bool ready = false;
    std::uint8_t elapsed_vblanks = 0U;
    std::uint32_t video_register_long = 0U;
};

struct FrameVblankWaitResult {
    std::uint32_t next_pc = 0x001650U;
    PauseVblankResumeResult vblank{};
};

// P1 0x001650..0x00166D: one poll, followed by the counter handoff when ready.
FrameVblankWaitResult poll_and_finish_frame_vblank_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x001658..0x00166D after the wait is satisfied. Video I/O remains caller-managed.
PauseVblankResumeResult resume_pause_after_vblank_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x0015BA..0x00170F: root frame loop actor tick (debug HUD, CPU load, VBlank sync, pause transition, counter lockstep).
FrameRootTickResult step_frame_root_actor_tick_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t root_actor_address,
    std::uint16_t lspc_mode_word_3c0006,
    std::uint8_t pause_tick_return_d0) noexcept;

// P1 0x001710..0x001719: return elapsed VBlanks across current frame (0x10008B + 0x10008A).
std::uint8_t get_frame_elapsed_vblanks_from_work_ram(const CartridgeRam& ram) noexcept;

// P1 0x00171A..0x001727: reset 0x10000E and 0x101110 frame counters to 0.
void reset_frame_counters_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x001728..0x001745: clear pause active/inhibit/menu flags and copy 0x10FE80 -> 0x101099 pause-allowed byte.
void init_pause_state_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x001746..0x00174F: inhibit pause via 0x101098 = 0xFF.
void enable_pause_inhibit_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x001750..0x001757: clear pause inhibit via 0x101098 = 0x00.
void disable_pause_inhibit_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x001776..0x0017F7: poll P1/P2 Start/Select pause trigger bits (returns bit 0 = P1, bit 1 = P2).
std::uint16_t poll_pause_start_select_buttons_from_work_ram(const CartridgeRam& ram) noexcept;

struct PauseTickResult {
    std::uint16_t return_mode_d0 = 1U;
    bool entered_pause = false;
    bool exited_pause = false;
    bool opened_debug_menu = false;
    bool single_step_frame = false;
    std::uint32_t hud_string_address = 0U;
    bool restored_input_edges = false;
};

// P1 0x0017F8..0x0019E3: pause state machine (running -> pause entry, paused blink/step/unpause, the developers' menu). It only
// pauses while 0x101099 is set, the system ROM's developer byte 0x10FE80, which is 0 on every machine that was sold.
// `debug_menu_tick_result_07a428` is D0 of the menu's tick 0x07A428: 0 while the menu is open.
PauseTickResult step_pause_check_and_tick_in_work_ram(
    CartridgeRam& ram,
    std::uint8_t debug_menu_tick_result_07a428 = 0U) noexcept;

// --- Slice W: Core Actor Pool Lifecycle, Z80 Sound Controls, Hit-Flash & Parity ---
inline constexpr std::uint32_t kWorkRamBaseAddress = 0x00100000U;
inline constexpr std::uint32_t kObjectRootActorInitTableOffset = 0x000020C6U;
inline constexpr std::uint32_t kObjectRootActorInitTableSize = 132U;
inline constexpr std::uint32_t kObjectDummySlotAddress = 0x001015E4U;
inline constexpr std::uint32_t kObjectFreePoolStartAddress = 0x0010168CU;
inline constexpr std::uint32_t kObjectFreePoolEndAddress = 0x00105ACCU;
inline constexpr std::uint32_t kObjectPoolSlotStride = 0x000000A8U;
inline constexpr std::uint16_t kObjectFreePoolCapacity = 0x0068U;
inline constexpr std::uint32_t kObjectPoolFreeHeadAddress = 0x00105ACCU;
inline constexpr std::uint32_t kObjectPoolFreeCountAddress = 0x00105AD0U;
inline constexpr std::uint32_t kObjectZombieCountAddress = 0x00105AD2U;
inline constexpr std::uint32_t kSoundMuteFlagAddress = 0x00105AFFU;
inline constexpr std::uint32_t kGlobalParityByteAddress = 0x00105B0AU;

struct ObjectCleanupCallbacks {
    std::uint32_t first_callee = 0x0008617CU;
    std::uint32_t second_callee = 0x0008E57EU;
};

struct ObjectPoolInitResult {
    bool valid = false;
    std::uint16_t root_actor_count = 0U;
    std::uint16_t free_slot_count = 0U;
    std::uint32_t free_list_head = 0U;
    std::uint32_t dummy_slot_address = 0U;
};

struct SoundPrefixRequestResult {
    QueueResult prefix_0c_result = QueueResult::invalid_index;
    SoundRequestResult request_result = SoundRequestResult::invalid_index;
};

struct SoundFadeEnqueueResult {
    std::uint8_t clamped_fade_in_step = 0U;
    std::uint8_t clamped_fade_out_step = 0U;
    QueueResult cmd_07_result = QueueResult::invalid_index;
    QueueResult arg_in_result = QueueResult::invalid_index;
    QueueResult cmd_08_result = QueueResult::invalid_index;
    QueueResult arg_out_result = QueueResult::invalid_index;
};

struct SoundSingleArgEnqueueResult {
    std::uint8_t command = 0U;
    std::uint8_t clamped_step = 0U;
    QueueResult cmd_result = QueueResult::invalid_index;
    QueueResult arg_result = QueueResult::invalid_index;
};

struct SoundBgmCmd09Result {
    bool active = false;
    std::uint8_t clamped_d1_step = 0U;
    QueueResult cmd_09_result = QueueResult::invalid_index;
    QueueResult arg1_result = QueueResult::invalid_index;
    QueueResult zero_result = QueueResult::invalid_index;
    QueueResult arg0_result = QueueResult::invalid_index;
};

struct ActorHitFlashStepResult {
    bool valid = false;
    bool active = false;
    bool carry_flash_tint = false;
    std::uint8_t child_flash_value = 0U;
};

struct ActorHitFlashBeginResult {
    bool valid = false;
    std::uint32_t external_callee = 0U;
    std::uint16_t hook_d0 = 0U;
    std::uint16_t hook_d1 = 0U;
    std::uint8_t saved_base_palette_0x12 = 0U;
    std::uint8_t copied_backup_palette_0x15 = 0U;
};

struct ActorHitFlashTintPlan {
    bool valid = false;
    bool dispatched = false;
    std::uint32_t external_callee = 0U;
    std::uint8_t slot_palette_d0 = 0U;
    std::uint16_t source_palette_d1 = 0U;
    std::uint8_t tint_level_d2 = 0U;
};

struct ActorHitFlashDecrementResult {
    bool valid = false;
    bool decremented = false;
    std::uint8_t remaining_flash = 0U;
};

// P1 0x00214A..0x00214F: dead-slot handler increments 0x105AD2.w and returns.
std::uint16_t tick_object_dead_handler_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x090630..0x09063D: reset actor group (+0x66 = 0) and sub-slot byte (+0x67 = 0xFF).
bool reset_actor_group_and_slot_bytes_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a0) noexcept;

// P1 0x08E566..0x08E57D: clear +0x60 and call combat reset (0x077B1C), group/slot reset (0x090630), and terrain slot clear (0x09894E).
bool reset_actor_subsystem_fields_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a0) noexcept;

// P1 0x08E57E..0x08E593: release dynamic terrain slot (0x098956), set +0x69 = 0xFF, and reset group/slot bytes (0x090630).
bool cleanup_actor_subsystem_fields_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x002150..0x0021B7: clear palette slot count (0x086090), motion node (0x002E6E), subsystem fields (0x08E566), and reset 0x13..0xA7.
bool reset_object_slot_fields_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t slot_address) noexcept;

// P1 0x0021B8..0x0021C5: return external cleanup callback addresses 0x0008617C and 0x0008E57E.
ObjectCleanupCallbacks get_object_cleanup_callbacks() noexcept;

// P1 0x0021C6..0x0022B3 (using P1 0x0020C6..0x002149): initialize root actors, 104 free slots, and dummy slot.
ObjectPoolInitResult init_all_object_pools_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x0026B6..0x0026C3: enqueue 0x0C then dispatch 16-bit request via request_sound.
SoundPrefixRequestResult request_sound_with_prefix_0c(
    CartridgeRam& ram,
    std::uint16_t request,
    std::uint8_t bios_d00046) noexcept;

// P1 0x0026C4..0x0026C9: enqueue command 0x01.
QueueResult enqueue_sound_cmd_01(CartridgeRam& ram) noexcept;

// P1 0x0026CA..0x0026D3: write 0xFF to sound mute flag 0x105AFF.
std::uint8_t enable_sound_mute_flag_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x0026D4..0x0026DB: write 0x00 to sound mute flag 0x105AFF.
std::uint8_t disable_sound_mute_flag_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x00274C..0x00274F: tail-jump to initialize_sound_queue (0x00259C).
void reset_sound_queue_entry(CartridgeRam& ram) noexcept;

// P1 0x002750..0x002755: enqueue command 0x06.
QueueResult enqueue_sound_cmd_06(CartridgeRam& ram) noexcept;

// P1 0x002756..0x00275B: enqueue command 0x05.
QueueResult enqueue_sound_cmd_05(CartridgeRam& ram) noexcept;

// P1 0x00275C..0x00278F: enqueue [0x07, sat_add_0x20(in), 0x08, clamp_min_0x20(out)].
SoundFadeEnqueueResult enqueue_sound_fade_in_out(
    CartridgeRam& ram,
    std::uint8_t fade_in_step,
    std::uint8_t fade_out_step) noexcept;

// P1 0x002790..0x0027B1: enqueue [0x0A or 0x0B, sat_add_0x20(step)].
SoundSingleArgEnqueueResult enqueue_sound_cmd_0a_or_0b(
    CartridgeRam& ram,
    bool select_cmd_0b,
    std::uint8_t step) noexcept;

// P1 0x0027B2..0x0027F3: when 0x10FD8D != 0 or 0x100088 == 1, enqueue [0x09, sat_add_0x20(d1), 0x00, d0].
SoundBgmCmd09Result enqueue_sound_bgm_cmd_09(
    CartridgeRam& ram,
    std::uint8_t d0_track_or_mode,
    std::uint8_t d1_fade_step) noexcept;

// P1 0x002DD6..0x002DFF: copy parent(0x0C(slot))->0x5A into slot->0x5A (with +1 when bit7 clear) and return carry (bit 0).
ActorHitFlashStepResult step_actor_hit_flash_from_parent_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t slot_address) noexcept;

// P1 0x002E00..0x002E1D: record external 0x00086098 call, copy 0x12->0x15, clear 0x5A, preserve 0x12.
ActorHitFlashBeginResult begin_actor_hit_flash_with_palette_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t slot_address,
    std::uint16_t palette_id) noexcept;

// P1 0x002E1E..0x002E2B: copy 0x12(slot) to 0x15(slot) and clear 0x5A(slot).
bool reset_actor_hit_flash_palette_copy_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t slot_address) noexcept;

// P1 0x002E2C..0x002E4D: plan external 0x00085FFC tint call when 0x5A(slot) != 0.
ActorHitFlashTintPlan plan_actor_hit_flash_palette_tint_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t slot_address,
    std::uint16_t flash_palette_id_d0,
    std::uint16_t normal_palette_id_d1) noexcept;

// P1 0x002E4E..0x002E5D: decrement non-zero hit-flash timer 0x5A(slot).
ActorHitFlashDecrementResult decrement_actor_hit_flash_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t slot_address) noexcept;

// P1 0x002E5E..0x002E6D: alternate global parity byte 0x105B0A between 1 and 2 via (old & 1) + 1.
std::uint8_t tick_global_parity_toggle_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x002E6E..0x002E7B: clear actor motion node at slot_address + 0x28 via clear_motion_node_in_work_ram.
bool clear_actor_motion_node_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t slot_address) noexcept;

// --- Slice X: Bootleg Warning Halt, LSPC Sprite Config Pool, Offscreen Culling & Flip Toggles ---
inline constexpr std::uint32_t kBootlegWarningPaletteOffset = 0x00000BF2U;
inline constexpr std::uint32_t kBootlegWarningPaletteSize = 32U;
inline constexpr std::uint32_t kBootlegWarningTextOffset = 0x00000C12U;
inline constexpr std::uint32_t kBootlegWarningTextSize = 332U;
inline constexpr std::uint16_t kLspcSpriteSlotCount = 0x017CU;
inline constexpr std::uint32_t kLspcSpritePoolLowCursorAddress = 0x00105B00U;
inline constexpr std::uint32_t kLspcSpritePoolHighCursorAddress = 0x00105B02U;
inline constexpr std::uint32_t kLspcSpritePoolDirectionFlagAddress = 0x00105B04U;
inline constexpr std::int16_t kOffscreenScreenWidthPx = 0x0140;
inline constexpr std::int16_t kOffscreenScreenTopPx = 0x0100;
inline constexpr std::int16_t kOffscreenScreenBottomPx = 0x0200;

struct BootlegWarningHaltPlan {
    bool valid = false;
    std::uint8_t user_mode_10fdaf = 0U;
    std::array<std::uint16_t, 16> palette_words_400000{};
    std::uint32_t fix_clear_callee = 0x00000FBAU;
    std::uint32_t text_draw_callee = 0x00078E7CU;
    std::uint16_t first_fix_vram_d0 = 0x7065U;
    std::uint8_t first_palette_d1 = 1U;
    std::uint16_t second_fix_vram_d0 = 0x7066U;
    std::uint8_t second_palette_d1 = 2U;
    std::uint32_t text_p1_address = kBootlegWarningTextOffset;
    bool halts_forever = true;
};

struct LspcSpritePoolRangeResult {
    std::uint16_t shortfall_d0 = 0U;
    std::uint16_t start_slot_d1 = 0U;
    std::uint16_t end_slot_d2 = 0U;
};

struct LspcSpriteConfigEntryAction {
    bool valid = false;
    bool trapped = false;
    std::uint16_t opcode = 0U;
    std::uint32_t next_offset = 0U;
    std::uint32_t external_callee = 0U;
    std::uint16_t d0 = 0U;
    std::uint16_t d1 = 0U;
    std::uint16_t d2 = 0U;
    std::uint32_t a0_descriptor = 0U;
};

struct LspcSpriteConfigRunResult {
    bool valid = false;
    bool trapped = false;
    std::array<std::uint32_t, 3> reset_calls{};
    FrameList<LspcSpriteConfigEntryAction> actions{};
    std::uint16_t remaining_count_d0 = 0U;
    std::uint16_t remaining_start_d1 = 0U;
    std::uint16_t remaining_end_d2 = 0U;
    std::uint32_t final_callee = 0x0007A84AU;
    // Layers in the order the script assigned them: up to the opcode 0 in order, after it backwards.
    std::array<std::uint32_t, 4> layers{};
    std::uint8_t layer_count = 0U;
};

struct LspcClearVramAndResetResult {
    std::uint32_t scb1_word_count = 0x8000U;
    std::uint16_t scb1_fill_value = 0U;
    LspcSpriteConfigRunResult config_run{};
};

struct ActorOffscreenCullBox {
    std::int16_t offset_x = 0;
    std::int16_t offset_y = 0;
    std::int16_t width_x = 0;
    std::int16_t height_y = 0;
};

struct ActorOffscreenCheckResult {
    bool valid = false;
    bool offscreen_carry = false;
};

struct ActorFlipToggleResult {
    bool valid = false;
    std::uint8_t flags_13 = 0U;
};

// P1 0x000BA2..0x000BF1 (using P1 0x000BF2..0x000C11 & 0x000C12..0x000D5D): bootleg check halt plan.
BootlegWarningHaltPlan enter_bootleg_warning_halt_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x002856..0x0028F1: execute a single LSPC sprite-config entry (opcode 1 sprite block or opcode 2 layer).
LspcSpriteConfigEntryAction apply_lspc_sprite_config_entry_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> script_bytes,
    std::uint32_t entry_offset) noexcept;

// P1 0x0028F2..0x00298B: reset LSPC pool, run 2-pass sprite-config script, and claim remaining middle slots.
LspcSpriteConfigRunResult run_lspc_sprite_config_script_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> script_bytes,
    bool null_script = false,
    bool collect_actions = true) noexcept;

// The display writes of a run of 0x0028F2: 0x0027F4 (all 380 sprites off), then 0x0967A0 for each layer in the
// script's order. Every scene change needs them, or strips of the previous scene stay in video memory.
bool emit_scene_sprite_reset(
    CartridgeRam& ram,
    const LspcSpriteConfigRunResult& config,
    FrameList<LspcRegisterWrite>& writes) noexcept;

// P1 0x0028F2 as a scene calls it: the script run and its display writes. False on a trap or a bad script.
bool reset_scene_sprites_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> script_bytes,
    FrameList<LspcRegisterWrite>& writes) noexcept;

// P1 0x00298C..0x0029B5: plan SCB1 32K-word VRAM clear and run null-script LSPC pool reset.
LspcClearVramAndResetResult clear_lspc_vram_and_reset_sprite_pool_in_work_ram(
    CartridgeRam& ram) noexcept;

// P1 0x0029B6..0x0029FB: allocate a sprite range from low (0x5B04==0) or high (0x5B04!=0) pool cursor.
LspcSpritePoolRangeResult alloc_lspc_sprite_pool_range_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t count) noexcept;

// P1 0x0029FC..0x002A0D: claim all remaining slots between 0x105B00.w and 0x105B02.w.
LspcSpritePoolRangeResult claim_remaining_lspc_sprite_pool_in_work_ram(
    CartridgeRam& ram) noexcept;

// P1 0x0030B2..0x00316F: test actor offscreen bounds against 320x224 viewport (16-bit wrapping) gated by moving-away velocity.
ActorOffscreenCheckResult check_actor_offscreen_moving_away_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t slot_address,
    ActorOffscreenCullBox box) noexcept;

// P1 0x003170..0x0031E1: test actor offscreen bounds against 320x224 viewport (static position only).
ActorOffscreenCheckResult check_actor_offscreen_static_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t slot_address,
    ActorOffscreenCullBox box) noexcept;

// P1 0x0031E2..0x0031E9: toggle H-flip bit (bit 0) at slot + 0x13.
ActorFlipToggleResult toggle_actor_hflip_bit_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t slot_address) noexcept;

// P1 0x0031EA..0x0031F1: toggle V-flip bit (bit 1) at slot + 0x13.
ActorFlipToggleResult toggle_actor_vflip_bit_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t slot_address) noexcept;

// --- Slice Y: Soft-DIP Controls, Player Slot/State Queries & Target Selection ---
inline constexpr std::uint32_t kSoftDipConfigEnglishOffset = 0x00000FF6U;
inline constexpr std::uint32_t kSoftDipConfigEnglishSize = 502U;
inline constexpr std::uint32_t kSoftDipConfigJapaneseOffset = 0x000011ECU;
inline constexpr std::uint32_t kSoftDipConfigJapaneseSize = 454U;
inline constexpr std::uint32_t kSoftDipPlayTimeTableOffset = 0x000013E2U;
inline constexpr std::uint32_t kSoftDipPlayTimeTableSize = 8U;
inline constexpr std::uint32_t kSoftDipCreditLevelAddress = 0x0010FD91U;
inline constexpr std::uint32_t kSoftDipPlayTimeSettingAddress = 0x0010FD8CU;
inline constexpr std::uint32_t kPlayer1ActorSlotAddress = 0x00101494U;
inline constexpr std::uint32_t kPlayer2ActorSlotAddress = 0x0010153CU;

struct PlayerSlotQueryResult {
    std::uint32_t actor_address = 0U;
    std::uint16_t slot_index_d0 = 0U;
    bool active_carry = false;
};

struct PlayerTargetMaskResult {
    std::uint16_t mask_d0 = 0U;
    bool none_carry = true;
};

struct ActorRelativeBox {
    std::int16_t rel_x = 0;
    std::int16_t rel_y = 0;
    std::int16_t width_x = 0;
    std::int16_t height_y = 0;
};

struct ActorRelativeBoxCheckResult {
    bool valid = false;
    bool outside_carry = false;
};

struct PlayerTargetSelectionResult {
    bool valid = false;
    std::uint32_t target_actor_address = kPlayer1ActorSlotAddress;
    bool none_carry = true;
    std::uint16_t mask_d0 = 0U;
    bool rng_consumed = false;
};

// P1 0x0013B2..0x0013C9: test bit 1 of Soft-DIP byte 0x10FD91.
bool test_soft_dip_credit_level_bit1_in_work_ram(const CartridgeRam& ram) noexcept;

// P1 0x0013CA..0x0013E1: test bit 0 of Soft-DIP byte 0x10FD91.
bool test_soft_dip_credit_level_bit0_in_work_ram(const CartridgeRam& ram) noexcept;

// P1 0x0013EA..0x0013F9 (using P1 0x0013E2..0x0013E9): look up play time seconds from 0x10FD8C & 7.
std::optional<std::uint8_t> read_soft_dip_play_time_seconds_in_work_ram(
    const CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x08FD06..0x08FD37: update the mission timer unless the soft-DIP time is unlimited.
bool apply_mission_timer_grant_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x0031F2..0x003237: test if player slot (0=P1, !=0=P2) is active, bit 6 of +0x13 set, and status bit 1 set.
PlayerSlotQueryResult query_player_slot_playable_by_index_in_work_ram(
    const CartridgeRam& ram,
    std::uint8_t slot_index,
    std::uint16_t status_word_09f192) noexcept;

// P1 0x003238..0x003281: test if actor address is P1/P2 active with bit 6 of +0x13 set and status bit 1 set.
PlayerSlotQueryResult query_player_actor_playable_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t actor_address,
    std::uint16_t status_word_09f192) noexcept;

// P1 0x003282..0x00329F: test if player slot is targetable and bit 6 of +0x13 is clear.
PlayerSlotQueryResult query_player_slot_alive_unhidden_in_work_ram(
    const CartridgeRam& ram,
    std::uint8_t slot_index) noexcept;

// P1 0x0032A0..0x0032A7: test if player actor address is targetable and bit 6 of +0x13 is clear.
PlayerSlotQueryResult query_player_actor_alive_unhidden_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t actor_address) noexcept;

// P1 0x0032A8..0x00330B: test if player slot is active and bit 7 of +0x14 is clear.
PlayerSlotQueryResult query_player_slot_targetable_in_work_ram(
    const CartridgeRam& ram,
    std::uint8_t slot_index) noexcept;

// P1 0x0032BC..0x00330B (mid-entry): test if actor address is P1/P2 active with bit 7 of +0x14 clear.
PlayerSlotQueryResult query_player_actor_targetable_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t actor_address) noexcept;

// P1 0x00330C..0x00335F: test if player slot is raw-active (not dead handler 0x0000214A).
PlayerSlotQueryResult query_player_slot_active_raw_in_work_ram(
    const CartridgeRam& ram,
    std::uint8_t slot_index) noexcept;

// P1 0x00331A..0x00335F (mid-entry): test if actor address is P1/P2 and raw-active.
PlayerSlotQueryResult query_player_actor_active_raw_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t actor_address) noexcept;

// P1 0x003360..0x0033A1: build bitmask (bit0=P1, bit1=P2) of targetable players; none_carry when mask == 0.
PlayerTargetMaskResult build_player_targetable_mask_in_work_ram(
    const CartridgeRam& ram) noexcept;

// P1 0x0033A2..0x003401: test whether target is outside self's H/V-flip-mirrored relative box (outside_carry=true if outside).
ActorRelativeBoxCheckResult test_actor_target_in_relative_box_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t self_slot_address,
    std::uint32_t target_slot_address,
    ActorRelativeBox box) noexcept;

// P1 0x003402..0x003463: select nearest targetable player by horizontal pixel distance (P1 wins ties).
PlayerTargetSelectionResult select_nearest_targetable_player_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t self_slot_address) noexcept;

// P1 0x003464..0x0034AF: filter targetable players by relative box, then select nearest player.
PlayerTargetSelectionResult select_nearest_player_in_box_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t self_slot_address,
    ActorRelativeBox box) noexcept;

// P1 0x0034B0..0x0034EF: select targetable player randomly using P2 RNG parity when both are targetable.
PlayerTargetSelectionResult select_random_targetable_player_in_work_ram(
    const CartridgeRam& ram,
    P2RngState& rng) noexcept;

// --- Slice Z: AI Front/Box/Angle/Distance Helpers & Surface Queries ---
inline constexpr std::int16_t kDefaultTargetHitboxCenterX = 0x00A0;
inline constexpr std::int16_t kDefaultTargetHitboxCenterY = 0x0180;
inline constexpr std::uint32_t kSoftDipDemoSoundFlagAddress = 0x0010FD8FU;

struct ActorHitboxCenterResult {
    bool valid = false;
    std::int16_t x_pixels = kDefaultTargetHitboxCenterX;
    std::int16_t y_pixels = kDefaultTargetHitboxCenterY;
};

struct ActorAngleResult {
    bool valid = false;
    std::uint8_t angle_byte = 0U;
};

struct ActorBoolQueryResult {
    bool valid = false;
    bool carry = false;
};

struct ActorChildInheritMotionResult {
    bool valid = false;
    std::int16_t applied_offset_x = 0;
    std::int16_t applied_offset_y = 0;
    std::uint8_t child_flags_13 = 0U;
};

// P1 0x0034F0..0x003523: test whether target X lies strictly in front of self along H-facing (0x13 bit 0).
ActorBoolQueryResult is_actor_target_in_front_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t self_slot_address,
    std::uint32_t target_slot_address) noexcept;

// P1 0x003524..0x003559: return true iff every targetable player (P1/P2) is in front of self.
ActorBoolQueryResult are_all_targetable_players_in_front_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t self_slot_address) noexcept;

// P1 0x00355A..0x003593: return true iff no targetable player (P1/P2) is in front of self.
ActorBoolQueryResult is_no_targetable_player_in_front_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t self_slot_address) noexcept;

// P1 0x003594..0x0035AF: compute P2 atan2 byte (0..255) from self origin to target origin.
ActorAngleResult compute_actor_angle_to_target_origin_in_work_ram(
    const CartridgeRam& ram,
    std::span<const std::uint8_t> p2_tables_or_rom,
    std::uint32_t self_slot_address,
    std::uint32_t target_slot_address) noexcept;

// P1 0x0035B0..0x0035C5: compute P2 atan2 byte from self origin to target hitbox center.
ActorAngleResult compute_actor_angle_to_target_hitbox_center_in_work_ram(
    const CartridgeRam& ram,
    std::span<const std::uint8_t> p2_tables_or_rom,
    std::uint32_t self_slot_address,
    std::uint32_t target_slot_address,
    std::optional<ActorRelativeBox> target_hitbox = std::nullopt) noexcept;

// P1 0x0035C6..0x003625: resolve target hitbox center (or 160,384 when target==0), mirrored by self +0x13 bits 0..1.
ActorHitboxCenterResult compute_actor_target_hitbox_center_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t self_slot_address,
    std::uint32_t target_slot_address,
    std::optional<ActorRelativeBox> target_hitbox = std::nullopt) noexcept;

// P1 0x003626..0x003641: compute P2 atan2 byte from self origin to (target + offset_x, offset_y).
ActorAngleResult compute_actor_angle_to_target_offset_in_work_ram(
    const CartridgeRam& ram,
    std::span<const std::uint8_t> p2_tables_or_rom,
    std::uint32_t self_slot_address,
    std::uint32_t target_slot_address,
    std::int16_t offset_x_pixels,
    std::int16_t offset_y_pixels) noexcept;

// P1 0x003642..0x003651: zero actor vx (+0x30.l), vy (+0x34.l), and field +0x60.l.
bool zero_actor_velocities_and_accel_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t slot_address) noexcept;

// P1 0x003652..0x003657: clear carry no-op returning false.
bool actor_clear_carry_noop() noexcept;

// P1 0x003658..0x00369F: return true iff actor terrain surface byte +0x58 is slope 0x09..0x0E.
ActorBoolQueryResult is_actor_terrain_surface_slope_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t slot_address) noexcept;

// P1 0x0036A0..0x0036C1: inherit visual/flip flags (0x0036C2), mirror offsets by child bits 0..1, and init child motion (0x002FFA).
ActorChildInheritMotionResult spawn_child_inherit_and_offset_motion_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t self_slot_address,
    std::uint32_t child_slot_address,
    std::int16_t offset_x_pixels,
    std::int16_t offset_y_pixels) noexcept;

// P1 0x0036C2..0x003703: copy +0x1E.w and +0x64.w from self to child and OR self +0x13 bits 0..2 into child +0x13.
bool inherit_actor_visual_and_flip_flags_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t self_slot_address,
    std::uint32_t child_slot_address) noexcept;

// P1 0x003704..0x00371B: return true iff actor surface type byte +0x6A == 3.
ActorBoolQueryResult is_actor_surface_type_3_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t slot_address) noexcept;

// P1 0x00371C..0x00373D: fast 16-bit octagonal distance max(|dx|,|dy|) + min(|dx|,|dy|)/2.
std::int16_t compute_octagonal_approx_distance(
    std::int16_t x1,
    std::int16_t y1,
    std::int16_t x2,
    std::int16_t y2) noexcept;

// P1 0x00373E..0x003755: return true iff Soft-DIP demo sound flag byte 0x10FD8F is non-zero.
bool is_soft_dip_demo_sound_flag_set_in_work_ram(const CartridgeRam& ram) noexcept;

// P1 0x003756..0x003793: return true iff every targetable player (P1/P2) is inside self's relative box.
ActorBoolQueryResult are_all_targetable_players_in_box_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t self_slot_address,
    ActorRelativeBox box) noexcept;

// P1 0x003794..0x0037D1: return true iff any targetable player (P1/P2) is inside self's relative box.
ActorBoolQueryResult is_any_targetable_player_in_box_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t self_slot_address,
    ActorRelativeBox box) noexcept;

// P1 0x0037D2..0x0037ED: return true iff specified player slot is targetable and inside self's relative box.
ActorBoolQueryResult is_player_slot_targetable_and_in_box_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t self_slot_address,
    std::uint8_t slot_index,
    ActorRelativeBox box) noexcept;

// --- Slice AA: Developer Debug Pause Menu (P1 0x0019E2..0x0020C5) ---
inline constexpr std::uint32_t kDebugRootMenuTableOffset = 0x00001A54U;
inline constexpr std::uint32_t kDebugStageSelectMenuTableOffset = 0x00001C5CU;
inline constexpr std::uint32_t kDebugTestStageMenuTableOffset = 0x00001E4CU;
inline constexpr std::uint32_t kDebugDipMenuTableOffset = 0x00001FD4U;
inline constexpr std::uint32_t kDebugDipBitMapOffset = 0x0000203CU;
inline constexpr std::uint32_t kDebugDipBitMapSize = 12U;
inline constexpr std::uint32_t kDebugDipOnStringAddress = 0x00001FC8U;
inline constexpr std::uint32_t kDebugDipOffStringAddress = 0x00001FCCU;
inline constexpr std::uint32_t kDebugStageSelectFormatStringAddress = 0x00001C4CU;
inline constexpr std::uint32_t kDebugStageSelectArgPtrsAddress = 0x00001C54U;
inline constexpr std::uint32_t kDebugPauseExitWordAddress = 0x0010109EU;
inline constexpr std::uint32_t kDebugStageSelectStageByteAddress = 0x001010A0U;
inline constexpr std::uint32_t kDebugStageSelectAreaByteAddress = 0x001010A1U;
inline constexpr std::uint32_t kDebugGameRootActorAddress = 0x0010114CU;
inline constexpr std::uint32_t kDebugDipFlagsWordAddress = 0x0010F000U;

struct DebugMenuCharRemapResult {
    std::uint8_t color_d1 = 0U;
    std::uint32_t tail_callee = 0x000798FEU;
};

struct DebugMenuPollCloseResult {
    bool closing = false;
    std::uint16_t polled_buttons = 0U;
    std::uint32_t tail_callee = 0U;
};

struct DebugMenuItemAction {
    bool valid = true;
    std::uint32_t tail_callee = 0x0007A206U;
    std::uint32_t submenu_table_a0 = 0U;
    bool calls_07a1b4 = false;
    bool set_exit_flag_10109e = false;
    std::uint32_t replaced_root_handler = 0U;
    std::uint32_t external_setup_callee = 0U;
    std::uint8_t setup_d0 = 0U;
    std::uint8_t setup_d1 = 0U;
    std::uint16_t fix_vram_d0 = 0U;
    std::uint32_t string_a0 = 0U;
    std::uint8_t stage_display_1based = 0U;
    std::uint8_t area_display_1based = 0U;
    bool dip_bit_set = false;
};

// P1 0x0019E2..0x0019E3: empty RTS no-op callback.
void debug_menu_rts_noop() noexcept;

// P1 0x0019E4..0x0019F5: remap debug menu draw color d1 == 3 -> 0x6B before tail-jumping to 0x000798FE.
DebugMenuCharRemapResult remap_debug_menu_draw_char_color(std::uint8_t color_d1) noexcept;

// P1 0x001A94..0x001ABF: exit debug menu if 0x10109E == 1 or Start/Select bit 1/3 is pressed.
DebugMenuPollCloseResult poll_debug_menu_close_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x001AC0..0x001AD1: close debug pause item (event 3 -> 0x0007A3B4).
DebugMenuItemAction handle_debug_menu_close_pause_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t event_d0) noexcept;

// P1 0x001AD2..0x001AED: open Stage Select submenu (0x00001C5C) on confirm event 3.
DebugMenuItemAction handle_debug_menu_open_stage_select_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t event_d0) noexcept;

// P1 0x001AEE..0x001B09: open Test Stage submenu (0x00001E4C) on confirm event 3.
DebugMenuItemAction handle_debug_menu_open_test_stage_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t event_d0) noexcept;

// P1 0x001B0A..0x001B23: open Set Debug DIP submenu (0x00001FD4) on confirm event 3.
DebugMenuItemAction handle_debug_menu_open_debug_dip_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t event_d0) noexcept;

// P1 0x001B24..0x001B3F: set exit flag on cancel event 4 (-> 0x0007A3B4), else return to menu tick (0x0007A206).
DebugMenuItemAction handle_debug_menu_cancel_or_default_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t event_d0) noexcept;

// P1 0x001B40..0x001B69: switch game root handler to Sound Test (0x0008E9EE) on event 3.
DebugMenuItemAction handle_debug_menu_launch_sound_test_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t event_d0) noexcept;

// P1 0x001B6A..0x001B93: switch game root handler to Color Bar (0x0008EA5C) on event 3.
DebugMenuItemAction handle_debug_menu_launch_color_bar_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t event_d0) noexcept;

// P1 0x001CAC..0x001D9F: handle Stage Select events (1=prev, 2=next, 3=warp, 5=draw %2x:%2x).
DebugMenuItemAction handle_debug_stage_select_item_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t event_d0,
    std::uint8_t area_count_for_stage_08f0e4 = 4U,
    std::uint16_t cursor_col_07a1b4 = 0U,
    std::uint8_t cursor_row_07a1b4 = 0U) noexcept;

// P1 0x001E9A..0x001ED7: warp to Test Stage (d2 + 7) via 0x0008F042 + root 0x0008E9BE on event 3.
DebugMenuItemAction handle_debug_test_stage_item_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t event_d0,
    std::uint8_t item_index_d2) noexcept;

// P1 0x002048..0x0020C5 (using P1 0x00203C..0x002047): toggle/draw Debug DIP bits in 0x10F000.w.
DebugMenuItemAction handle_debug_dip_item_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint16_t event_d0,
    std::uint8_t item_index_d2,
    std::uint16_t cursor_col_07a1b4 = 0U,
    std::uint8_t cursor_row_07a1b4 = 0U) noexcept;

// --- Debug Player Coords HUD & Palette Manager / Dynamic Slot Allocator (Slice AB) ---
inline constexpr std::uint32_t kDebugPlayerCoordLabelsRomAddress = 0x000038AAU;
inline constexpr std::uint32_t kDebugDrawFixHelperAddress = 0x00078C3CU;
inline constexpr std::uint16_t kDebugPlayer1CoordXVram = 0x7291U;
inline constexpr std::uint16_t kDebugPlayer1CoordYVram = 0x7331U;
inline constexpr std::uint16_t kDebugPlayer1LabelVram = 0x7231U;
inline constexpr std::uint16_t kDebugPlayer2CoordXVram = 0x7292U;
inline constexpr std::uint16_t kDebugPlayer2CoordYVram = 0x7332U;
inline constexpr std::uint16_t kDebugPlayer2LabelVram = 0x7232U;

inline constexpr std::uint32_t kPaletteSlotTableWorkRamAddress = 0x0010921AU;
inline constexpr std::uint16_t kPaletteSlotCount = 256U;
inline constexpr std::uint16_t kPaletteSlotStride = 0x10U;
inline constexpr std::uint16_t kPaletteSlotHashStep = 0x01F0U;
inline constexpr std::uint16_t kPaletteSlotOffsetMask = 0x0FF0U;
inline constexpr std::uint32_t kPaletteRomBankedBaseAddress = 0x00200000U;
inline constexpr std::uint16_t kPaletteMasterMaxCount = 0x0800U;
inline constexpr std::uint8_t kActorMaxPaletteSlots = 4U;

inline constexpr std::uint32_t kPaletteFadeStateWorkRamAddress = 0x0010C21AU;
inline constexpr std::uint32_t kPaletteFadeBackupWorkRamAddress = 0x0010C22EU;
inline constexpr std::size_t kPaletteFadeStateByteSize = 20U;
inline constexpr std::uint32_t kPaletteFadeRemainingStepsAddress = 0x0010C22DU;
inline constexpr std::uint32_t kPaletteBackdropColorWorkRamAddress = 0x0010C242U;
inline constexpr std::uint32_t kPaletteBackdropPendingWorkRamAddress = 0x0010C244U;
inline constexpr std::uint32_t kPaletteControlFlagWorkRamAddress = 0x0010C246U;

struct DebugPlayerCoordHudEntry {
    bool active = false;
    std::uint32_t actor_address = 0U;
    std::uint32_t x_source_address = 0U;
    std::uint32_t y_source_address = 0U;
    std::uint16_t x_value = 0U;
    std::uint16_t y_value = 0U;
    std::uint16_t x_vram_d0 = 0U;
    std::uint16_t y_vram_d0 = 0U;
    std::uint16_t label_vram_d0 = 0U;
    std::uint32_t label_rom_address = 0U;
    std::uint16_t palette_d1 = 3U;
};

struct DebugPlayerCoordsHudPlan {
    bool valid = false;
    std::uint8_t draw_call_count = 0U;
    std::uint32_t draw_helper_callee = kDebugDrawFixHelperAddress;
    DebugPlayerCoordHudEntry players[2]{};
};

struct PaletteStaticTableLoadResult {
    bool valid = false;
    std::uint16_t entries_loaded = 0U;
    std::uint32_t next_rom_address = 0U;
};

struct PaletteRgbFadeStartResult {
    bool immediate_snap = false;
    std::int16_t target_r = 0;
    std::int16_t target_g = 0;
    std::int16_t target_b = 0;
    std::int16_t delta_r = 0;
    std::int16_t delta_g = 0;
    std::int16_t delta_b = 0;
    std::uint8_t remaining_steps = 0U;
};

struct PaletteSlotUpdateResult {
    bool valid = false;
    bool dirty_set = false;
    std::uint8_t slot_index = 0U;
    std::uint32_t slot_address = 0U;
    std::uint32_t rom_address = 0U;
};

struct ActorPaletteSlotAllocationResult {
    bool valid = false;
    bool trapped = false;
    bool allocated = false;
    bool reused_existing = false;
    bool table_full = false;
    std::uint8_t slot_index = 0U;
    std::uint16_t slot_offset = 0U;
    std::uint32_t palette_rom_address = 0U;
    std::uint8_t actor_slot_count = 0U;
    std::uint16_t refcount = 0U;
};

struct ActorPaletteSlotReleaseResult {
    bool valid = false;
    std::uint8_t slots_checked = 0U;
    std::uint8_t decremented_slots = 0U;
};

// P1 0x0038AA..0x0038AD: "1P2P" 4-byte ASCII debug player coordinate labels.
std::optional<std::array<char, 4>> read_debug_player_coord_labels(
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x0037F4..0x0038A9: query P1/P2 actors via 0x0032A8 and plan 0x00078C3C Fix hex HUD draws.
std::optional<DebugPlayerCoordsHudPlan> plan_debug_draw_player_coords_hud_in_work_ram(
    const CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x085E2E..0x085E43: translate 15-bit backdrop word via P2 0x114000 LUT into 0x10C242.w and set 0x10C244.w = 0x2000.
std::optional<std::uint16_t> set_palette_backdrop_fill_color_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p2_rom,
    std::uint16_t raw_color) noexcept;

// P1 0x085E44..0x085E49: read pending backdrop color word from 0x10C244.w.
std::uint16_t read_palette_backdrop_fill_pending_in_work_ram(
    const CartridgeRam& ram) noexcept;

// P1 0x085E4A..0x085E4F: write palette control flag byte at 0x10C246.b.
void write_palette_control_flag_in_work_ram(
    CartridgeRam& ram,
    std::uint8_t value) noexcept;

// P1 0x085E50..0x085E55: read palette control flag byte from 0x10C246.b.
std::uint8_t read_palette_control_flag_in_work_ram(
    const CartridgeRam& ram) noexcept;

// P1 0x085E56..0x085EC7: load pinned (0xFFFF) 6-byte static palette entries until slot == 0xFFFF.
std::optional<PaletteStaticTableLoadResult> load_static_palette_table_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t table_rom_address) noexcept;

// P1 0x085EC8..0x085EFF: clear all 0xFFFF pinned slots in the 256-slot table (sets +0x0B = 2).
std::uint16_t free_pinned_palette_slots_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x085F00..0x085F17: copy 20-byte RGB fade state 0x10C21A..0x10C22D -> backup 0x10C22E..0x10C241.
void backup_palette_rgb_fade_state_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x085F18..0x085F4D: restore backup fade state; returns true if backup steps == 0 (1-step snap back).
bool restore_palette_rgb_fade_state_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x085F4E..0x085FEB: clamp RGB targets to [-31, 31] << 8 and compute per-step 8.8 signed fade deltas.
PaletteRgbFadeStartResult start_palette_rgb_fade_in_work_ram(
    CartridgeRam& ram,
    std::int16_t target_r,
    std::int16_t target_g,
    std::int16_t target_b,
    std::uint16_t steps) noexcept;

// P1 0x085FEC..0x085FFB: return true when remaining RGB fade step count at 0x10C22D.b is nonzero.
bool is_palette_rgb_fade_active_in_work_ram(const CartridgeRam& ram) noexcept;

// P1 0x085FFC..0x086041: update slot tint ROM pointer (+0x06) and blend weight (+0x0A), marking dirty bit 0 if changed.
PaletteSlotUpdateResult set_palette_slot_tint_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t slot_index,
    std::uint16_t palette_id,
    std::uint8_t blend_weight) noexcept;

// P1 0x086042..0x08608F: update slot base ROM pointer (+0x02), clear tint (+0x06), and mark dirty bit 0 if changed.
PaletteSlotUpdateResult set_palette_slot_base_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t slot_index,
    std::uint16_t palette_id) noexcept;

// P1 0x086090..0x086097: zero actor's allocated palette slot count (+0x1B).
bool clear_actor_palette_slot_count_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_address) noexcept;

// P1 0x086098..0x08617B: hash-probe and allocate/share a palette slot for an actor (max 4 slots, id < 0x0800).
ActorPaletteSlotAllocationResult allocate_actor_palette_slot_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_address,
    std::uint16_t palette_id,
    std::uint8_t flags) noexcept;

// P1 0x08617C..0x0861B5: decrement refcounts for actor's allocated palette slots and clear +0x1B.
ActorPaletteSlotReleaseResult release_actor_palette_slots_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_address) noexcept;

// --- Fix-Layer Stacked Menu UI Engine & LSPC Sprite Buffer / Layer Config (Slice AC) ---
inline constexpr std::uint32_t kMenuStackFloorAddress = 0x00106564U;
inline constexpr std::uint32_t kMenuStackBaseAddress = 0x00106644U;
inline constexpr std::uint32_t kMenuWindowByteSize = 0x0EU;
inline constexpr std::uint32_t kMenuTopWindowPtrAddress = 0x00106644U;
inline constexpr std::uint32_t kMenuActiveWindowPtrAddress = 0x00106648U;
inline constexpr std::uint32_t kMenuCharDrawCallbackAddress = 0x0010664CU;
inline constexpr std::uint32_t kMenuDefaultCharDrawCallback = 0x00078BD2U;
inline constexpr std::uint32_t kMenuSystemFlagAddress = 0x00106650U;
inline constexpr std::uint32_t kMenuAnimCounterAddress = 0x00106654U;
inline constexpr std::uint32_t kMenuAnimStateAddress = 0x00106655U;
inline constexpr std::uint32_t kMenuDimBorderRedrawCallee = 0x00079E9EU;
inline constexpr std::uint32_t kMenuDimItemsRedrawCallee = 0x0007A004U;

inline constexpr std::uint32_t kLspcSpriteReverseOrderFlagAddress = 0x00106657U;
inline constexpr std::uint32_t kLspcSpriteRenderListBaseAddress = 0x00106658U;
inline constexpr std::uint32_t kLspcSpriteLayer0DescAddress = 0x00109204U;
inline constexpr std::uint32_t kLspcSpriteLayer1DescAddress = 0x0010920EU;

struct MenuItemCallbackDispatchResult {
    bool valid = false;
    bool dispatched = false;
    std::uint32_t item_address = 0U;
    std::uint32_t handler_address = 0U;
};

struct MenuFixRectClearPlan {
    std::uint32_t window_address = 0U;
    std::uint16_t start_vram = 0U;
    std::uint8_t width = 0U;
    std::uint8_t height = 0U;
    FrameList<FixLayerClearWrite> writes{};
};

struct MenuWindowOrigin {
    std::uint8_t col = 0U;
    std::uint8_t row = 0U;
};

struct MenuCursorPositionResult {
    bool valid = false;
    std::uint8_t col_d0 = 0U;
    std::uint8_t row_d1 = 0U;
    std::uint8_t cursor_d2 = 0U;
    std::uint32_t item_label_ptr_a0 = 0U;
};

struct MenuFixClipGuardResult {
    bool occluded_skip = false;
    std::uint32_t callback_address = 0U;
};

struct MenuPushWindowResult {
    bool pushed = false;
    bool overflow = false;
    bool dimmed_previous_window = false;
    std::uint32_t window_address = 0U;
    std::uint32_t previous_window_address = 0U;
    std::uint8_t item_count = 0U;
    std::uint8_t width = 0U;
    std::uint8_t height = 0U;
    std::uint8_t anim_state = 0U;
    std::uint8_t anim_counter = 0U;
};

struct MenuCursorStepResult {
    bool valid = false;
    bool dispatched = false;
    std::uint8_t cursor_index = 0U;
    std::uint32_t item_address = 0U;
    std::uint32_t handler_address = 0U;
    std::uint16_t dispatch_event_d0 = 0U;
};

// P1 0x079E7A..0x079E8D: compute ROM address of window's currently selected 8-byte item entry.
std::optional<std::uint32_t> resolve_menu_selected_item_entry_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t window_address) noexcept;

// P1 0x079E8E..0x079E9D: read 4-byte item handler at item[+4] and report dispatch if nonzero.
MenuItemCallbackDispatchResult plan_menu_item_callback_dispatch(
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t item_address) noexcept;

// P1 0x07A150..0x07A1A1: plan column-major Fix VRAM clear (0x00FF) across active window (width x height).
std::optional<MenuFixRectClearPlan> plan_menu_clear_window_fix_rect_in_work_ram(
    const CartridgeRam& ram);

// P1 0x07A1A2..0x07A1B3: read active menu window (col, row) origin bytes (+6, +7).
std::optional<MenuWindowOrigin> get_menu_window_origin_in_work_ram(
    const CartridgeRam& ram) noexcept;

// P1 0x07A1B4..0x07A1E1: compute active cursor Fix coords (col+3, row+1+cursor), cursor index, and item label ptr.
MenuCursorPositionResult get_menu_cursor_pos_and_item_ptr_in_work_ram(
    const CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x07A1E2..0x07A1FB: return Fix palette word 0x0000 if active == top window, else dimmed 0x0F00.
std::uint16_t get_menu_active_palette_word_in_work_ram(
    const CartridgeRam& ram) noexcept;

// P1 0x07A1FC..0x07A205: write active menu window's input mask byte (+0x0B).
bool set_menu_input_mask_in_work_ram(
    CartridgeRam& ram,
    std::uint8_t input_mask) noexcept;

// P1 0x07A206..0x07A215: close top menu window when cancel event_d0 == 4.
bool handle_menu_default_cancel_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t event_d0) noexcept;

// P1 0x07A216..0x07A21F: write active menu window's cancel item index byte (+0x0C).
bool set_menu_cancel_item_index_in_work_ram(
    CartridgeRam& ram,
    std::uint8_t cancel_item_index) noexcept;

// P1 0x07A220..0x07A22F: check occlusion by upper windows and plan Fix char draw callback (0x10664C).
MenuFixClipGuardResult plan_menu_clip_fix_vram_write_guard_in_work_ram(
    const CartridgeRam& ram,
    std::uint16_t fix_vram_d0) noexcept;

// P1 0x07A230..0x07A283: test whether Fix VRAM cell lies in col/row OR-band of any window above active window.
bool is_menu_fix_vram_cell_occluded_in_work_ram(
    const CartridgeRam& ram,
    std::uint16_t fix_vram_d0) noexcept;

// P1 0x07A284..0x07A289: install custom Fix character draw callback pointer at 0x10664C.l.
void set_menu_char_draw_callback_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t callback_address) noexcept;

// P1 0x07A28A..0x07A2A1 (+ fall-through 0x07A2A2..0x07A3B3): reset menu stack state and push root window.
MenuPushWindowResult reset_and_push_menu_window_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t table_rom_address,
    std::uint8_t col,
    std::uint8_t row) noexcept;

// P1 0x07A2A2..0x07A3B3: allocate 14-byte menu window on stack, auto-size from ROM strings, and trigger open anim.
MenuPushWindowResult push_menu_window_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t table_rom_address,
    std::uint8_t col,
    std::uint8_t row) noexcept;

// P1 0x07A3B4..0x07A3C5: trigger close animation (0x106655 = 2, 0x106654 = top window height).
bool close_top_menu_window_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x07A3C6..0x07A411: advance cursor forward/backward past null-handler items until finding valid callback.
MenuCursorStepResult step_menu_cursor_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x07A412..0x07A427: jump cursor to target_index (clamped to item_count) or step if null handler.
MenuCursorStepResult set_menu_cursor_index_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint8_t target_index) noexcept;

// P1 0x07A802..0x07A849: clear LSPC sprite render list counters and layer 0/1 range descriptors.
void reset_lspc_sprite_buffers_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x07A84A..0x07A87D: set sprite start/end indices and draw head word for layer 0 (0x109204) or 1 (0x10920E).
void set_lspc_sprite_layer_range_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t layer_index,
    std::uint16_t start_sprite,
    std::uint16_t end_sprite) noexcept;

// P1 0x0967A0..0x09683F: apply layer reset directly in Work RAM at layer_a0 (including 0x002E7C motion zero).
bool init_stage_map_layer_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t layer_a0,
    std::uint16_t start_sprite_d0) noexcept;

// P1 0x096B3E..0x096B4F: zero 4,096-byte (0x400 longwords) tile cache at layer_a0 + 0x86 in Work RAM.
bool clear_stage_map_layer_cache_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t layer_a0) noexcept;

// P1 0x09ABCC..0x09AC1D: reset all four stage layers (0x10C538/0x10D5BE/0x10E644/0x10E6CA) and clear front two caches.
void reset_all_stage_map_layers_in_work_ram(CartridgeRam& ram) noexcept;

// --- Menu Cursor Arrow, Full Menu UI Frame Tick, Palette Fade LUT & U32 Quicksort (Slice AD) ---
inline constexpr std::uint32_t kMenuCursorSavedVramAddress = 0x00106652U;
inline constexpr std::uint32_t kMenuP1InputEdgeAddress = 0x0010652EU;
inline constexpr std::uint32_t kMenuP2InputEdgeAddress = 0x00106534U;
inline constexpr std::uint32_t kMenuFixDrawCharCallee = 0x00078BD2U;
inline constexpr std::uint32_t kMenuFixDrawBlockCallee = 0x00078B98U;
inline constexpr std::uint32_t kMenuDrawPartialBoxCallee = 0x00079EA6U;
inline constexpr std::size_t kLspcPaletteFadeRampLutOffset = 0x0007A652U;
inline constexpr std::size_t kLspcPaletteFadeRampLutSize = 256U;

struct MenuCursorErasePlan {
    bool erased = false;
    std::uint16_t saved_vram_d0 = 0U;
    std::uint16_t attr_d1 = 0U;
    std::uint8_t char_d2 = 0U;
    std::uint32_t char_draw_callee = 0U;
    std::uint8_t draw_calls = 0U;
};

struct MenuCursorDrawPlan {
    bool valid = false;
    std::uint16_t vram_d0 = 0U;
    std::uint16_t tile_attr_d1 = 0U;
    std::uint16_t width_d2 = 0U;
    std::uint16_t height_d3 = 0U;
    std::uint32_t block_draw_callee = 0U;
};

struct MenuFrameTickResult {
    std::uint16_t return_d0 = 0U;
    bool active = false;
    bool trapped = false;
    std::uint8_t handled_state = 0xFFU;
    MenuCursorErasePlan cursor_erase{};
    MenuCursorDrawPlan cursor_draw{};
    bool tick_callback_planned = false;
    std::uint32_t tick_callback_address = 0U;
    bool pending_event_dispatched = false;
    std::uint8_t pending_event_d0 = 0xFFU;
    std::uint32_t pending_event_handler = 0U;
    std::uint8_t merged_input_bits = 0U;
    bool cursor_stepped = false;
    bool item_event_dispatched = false;
    std::uint16_t item_event_d0 = 0U;
    std::uint32_t item_event_handler = 0U;
    bool anim_box_draw_planned = false;
    std::uint8_t anim_box_height_d7 = 0U;
    std::uint8_t close_blank_width = 0U;
    bool full_open_redraw_planned = false;
    bool closed_and_popped = false;
    std::uint8_t remaining_windows_redrawn = 0U;
};

// P1 0x079E1A..0x079E41: if cursor arrow is visible (0x106650 != 0), clear flag and plan 2-space erase at 0x106652.
MenuCursorErasePlan plan_menu_erase_cursor_arrow_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x079E42..0x079E79: mark cursor visible (0x106650 = 0xFF), save cursor VRAM at 0x106652, and plan 2x1 draw.
MenuCursorDrawPlan plan_menu_draw_cursor_arrow_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x07A428..0x07A651: advance top menu window (state 0=interactive, 1=open anim, 2=close anim); returns 0xFFFF if empty.
MenuFrameTickResult tick_menu_frame_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x07A652..0x07A751: look up faded 4-bit color nibble [level 0..15][channel 0..15] from LSPC fade ramp LUT.
std::optional<std::uint8_t> lookup_lspc_palette_fade_ramp_lut(
    std::span<const std::uint8_t> p1_rom,
    std::uint8_t level_0_to_15,
    std::uint8_t channel_0_to_15) noexcept;

// P1 0x07A752..0x07A801: in-place unsigned 32-bit midpoint-partition quicksort with sorted-run tracking.
// Returns what it leaves in D2 (the last partition's pivot) and D5 (the smallest value of the last upper part): the root's
// wait keeps both until the next frame, and the VBlank handler reads them.
struct QuicksortRegisters {
    std::uint32_t d2 = 0U;
    std::uint32_t d5 = 0U;
    std::uint32_t cycles = 0U;      // of the 68000, through the RTS
};
QuicksortRegisters sort_u32_range_quicksort(std::span<std::uint32_t> values) noexcept;

// Work-RAM adapter for P1 0x07A752..0x07A801 on big-endian 32-bit elements in [start_address, end_address).
bool sort_u32_range_quicksort_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t start_address,
    std::uint32_t end_address,
    QuicksortRegisters* registers = nullptr) noexcept;

// --- Fix-Layer Tile Block, ASCII Char, Space-Padded/Compact Hex Formatters & Menu Window Renderers (Slice AE) ---
inline constexpr std::size_t kFixHexDigitsAsciiTableOffset = 0x00078C8EU;
inline constexpr std::size_t kFixHexDigitsAsciiTableSize = 18U;
inline constexpr std::uint32_t kFixDrawStringCallee = 0x00078E92U;
inline constexpr std::uint32_t kFixStrlenCallee = 0x00078E62U;
inline constexpr std::uint16_t kFixLspcResetAddrWord = 0x8200U;
inline constexpr std::uint16_t kFixVramTrapLimit = 0x7500U;

struct FixTileBlockPlan {
    bool trapped = false;
    std::uint16_t final_vram_d0 = 0U;
    std::uint16_t final_tile_d1 = 0U;
    FrameList<FixLayerClearWrite> writes{};
};

struct FixCharWritePlan {
    std::uint16_t vram_address = 0U;
    std::uint16_t tile_word = 0U;
    std::uint16_t next_vram_d0 = 0U;
};

struct FixHexFormatPlan {
    std::uint16_t next_vram_d0 = 0U;
    std::uint32_t next_source_offset = 0U;
    FrameText text{};
    FrameList<FixLayerClearWrite> writes{};
};

struct MenuWindowBorderDrawPlan {
    bool valid = false;
    std::uint32_t window_address = 0U;
    std::uint16_t palette_high = 0U;
    std::uint16_t start_vram = 0U;
    std::uint8_t width = 0U;
    std::uint8_t drawn_height = 0U;
    FrameList<FixLayerClearWrite> writes{};
};

struct MenuStringDrawCall {
    std::uint16_t vram_d0 = 0U;
    std::uint16_t attr_d1 = 0U;
    std::uint32_t string_rom_a0 = 0U;
};

struct MenuItemDrawEvent {
    std::uint8_t item_index = 0U;
    std::uint32_t item_address = 0U;
    std::uint32_t handler_address = 0U;
    std::uint16_t event_d0 = 0U;
};

struct MenuWindowItemsDrawPlan {
    bool valid = false;
    std::uint32_t window_address = 0U;
    std::optional<MenuStringDrawCall> title_draw{};
    FrameList<MenuStringDrawCall> item_draws{};
    FrameList<FixLayerClearWrite> divider_writes{};
    FrameList<MenuItemDrawEvent> item_events{};
};

// P1 0x078C8E..0x078C9F: read the 17-character Fix hex digit + space ASCII LUT ("0123456789ABCDEF ").
std::optional<std::array<char, 17>> read_fix_hex_digits_ascii_table(
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x078B98..0x078BD1: plan column-major Fix tile block writes (trapping if VRAM reaches 0x7500).
FixTileBlockPlan plan_fix_draw_tile_block(
    std::uint16_t vram_d0,
    std::uint16_t tile_attr_d1,
    std::uint16_t width_d2,
    std::uint16_t height_d3);

// P1 0x078BD2..0x078BF1: encode palette attribute + ASCII character into Fix VRAM word and advance column +0x20.
FixCharWritePlan plan_fix_draw_char_ascii(
    std::uint16_t vram_d0,
    std::uint16_t palette_attr_d1,
    std::uint8_t ascii_d2) noexcept;

// P1 0x078BF2..0x078C3B: format digit_count_d4 hex nibbles with leading-zero blanking via caller draw callback.
std::optional<FixHexFormatPlan> plan_fix_draw_hex_digits_space_padded(
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> source_bytes,
    std::uint16_t vram_d0,
    std::uint16_t palette_attr_d1,
    std::uint8_t nonzero_flag_d3,
    std::uint16_t digit_count_d4);

// P1 0x078C3C..0x078C41: default entry to 0x078BF2 using fix_draw_char_ascii (0x078BD2).
std::optional<FixHexFormatPlan> plan_fix_draw_hex_digits_space_padded_default(
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> source_bytes,
    std::uint16_t vram_d0,
    std::uint16_t palette_attr_d1,
    std::uint8_t nonzero_flag_d3,
    std::uint16_t digit_count_d4);

// P1 0x078C42..0x078C87: format digit_count_d4 hex nibbles suppressing leading zeroes without padding spaces.
std::optional<FixHexFormatPlan> plan_fix_draw_hex_digits_compact(
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> source_bytes,
    std::uint16_t vram_d0,
    std::uint16_t palette_attr_d1,
    std::uint16_t digit_count_d4);

// P1 0x078C88..0x078C8D: default entry to 0x078C42 using fix_draw_char_ascii (0x078BD2).
std::optional<FixHexFormatPlan> plan_fix_draw_hex_digits_compact_default(
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> source_bytes,
    std::uint16_t vram_d0,
    std::uint16_t palette_attr_d1,
    std::uint16_t digit_count_d4);

// P1 0x079E9E..0x079EA5: plan full 9-slice Fix window box using active window height (+9).
MenuWindowBorderDrawPlan plan_menu_draw_window_border_in_work_ram(
    const CartridgeRam& ram);

// P1 0x079EA6..0x07A003: plan 9-slice Fix box of height box_height_d7 clipped against overlapping windows.
MenuWindowBorderDrawPlan plan_menu_draw_partial_box_in_work_ram(
    const CartridgeRam& ram,
    std::uint8_t box_height_d7);

// P1 0x07A004..0x07A14F: plan centered menu title, items/dividers, and event-5 callbacks for active window.
MenuWindowItemsDrawPlan plan_menu_draw_window_items_in_work_ram(
    const CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom);

// --- Fix-Layer Decimal Formatters, Escape-Sequence String Engine & Streaming Printf (Slice AF) ---
inline constexpr std::size_t kFixDecPowersOf10TableOffset = 0x00078CFCU;
inline constexpr std::size_t kFixDecPowersOf10TableSize = 12U;
inline constexpr std::size_t kFixPrintfHexDigitsTableOffset = 0x00078DAEU;
inline constexpr std::size_t kFixPrintfHexDigitsTableSize = 18U;
inline constexpr std::uint32_t kFixPrintfDefaultContextAddress = 0x00106546U;
inline constexpr std::size_t kFixPrintfContextByteSize = 0x18U;

struct FixDecimalParseResult {
    bool valid = false;
    std::uint16_t value_d7 = 0U;
    std::size_t next_offset = 0U;
};

struct FixEscapedCharState {
    std::size_t offset = 0U;
    std::uint16_t vram_d0 = 0U;
    std::uint16_t line_start_d3 = 0U;
    std::uint16_t attr_d1 = 0U;
};

struct FixEscapedCharResult {
    bool valid = false;
    bool trapped = false;
    std::uint8_t ch_d2 = 0U;
    FixEscapedCharState state{};
};

struct FixStringFormatPlan {
    bool valid = false;
    bool trapped = false;
    std::uint16_t next_vram_d0 = 0U;
    std::uint16_t final_line_start_d3 = 0U;
    std::uint16_t final_attr_d1 = 0U;
    FrameText text{};
    FrameList<FixLayerClearWrite> writes{};
    std::size_t end_offset{};   // of the terminator
};

struct FixPrintfStepResult {
    bool done_carry = false;
    bool trapped = false;
    bool emitted = false;
    std::uint8_t emitted_char = 0U;
    FixLayerClearWrite write{};
};

// P1 0x078CFC..0x078D07: read the 6 big-endian 16-bit powers of 10 ([0, 1, 10, 100, 1000, 10000]).
std::optional<std::array<std::uint16_t, 6>> read_fix_dec_u16_powers_of_10_table(
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x078DAE..0x078DBF: read the 17-character Fix printf hex digit + space ASCII LUT ("0123456789ABCDEF ").
std::optional<std::array<char, 17>> read_fix_printf_hex_digits_ascii_table(
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x078CA0..0x078CFB: format uint16_t decimal value into digit_count_d4 space-padded Fix tiles.
std::optional<FixHexFormatPlan> plan_fix_draw_u16_dec_space_padded(
    std::span<const std::uint8_t> p1_rom,
    std::uint16_t value_d7,
    std::uint16_t vram_d0,
    std::uint16_t palette_attr_d1,
    std::uint8_t nonzero_flag_d3,
    std::uint16_t digit_count_d4);

// P1 0x078D08..0x078D63: format uint16_t decimal value into compact Fix tiles (suppressing leading zeroes).
std::optional<FixHexFormatPlan> plan_fix_draw_u16_dec_compact(
    std::span<const std::uint8_t> p1_rom,
    std::uint16_t value_d7,
    std::uint16_t vram_d0,
    std::uint16_t palette_attr_d1,
    std::uint8_t nonzero_flag_d3,
    std::uint16_t digit_count_d4);

// P1 0x078D64..0x078DAD: extract one 1-based hex character (or space) from source_bytes for printf %x/%0Nx.
std::optional<std::uint8_t> extract_fix_hex_digit_char(
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> source_bytes,
    std::uint16_t total_digits_d7,
    std::uint16_t one_based_pos_d4,
    std::uint8_t zero_pad_flag_d3) noexcept;

// P1 0x078DC0..0x078DEF: parse unsigned ASCII decimal digits into 16-bit integer (returns 0xFFFF if non-digit).
FixDecimalParseResult parse_fix_unsigned_decimal_u16(
    std::span<const std::uint8_t> bytes,
    std::size_t start_offset) noexcept;

// P1 0x078DF0..0x078E61: decode next character, processing \\p, \\c, \\n, and \\l cursor/attribute escapes.
FixEscapedCharResult read_fix_escaped_char(
    std::span<const std::uint8_t> bytes,
    FixEscapedCharState state) noexcept;

// P1 0x078E62..0x078E7B: count rendered visible characters in an escaped Fix string up to NUL.
std::optional<std::uint16_t> compute_fix_escaped_strlen(
    std::span<const std::uint8_t> bytes,
    std::size_t start_offset) noexcept;

// P1 0x078E7C..0x078E91: format escaped NUL-terminated Fix string using default char encoder (0x078BD2).
FixStringFormatPlan plan_fix_draw_escaped_string_default(
    std::span<const std::uint8_t> bytes,
    std::size_t start_offset,
    std::uint16_t vram_d0,
    std::uint16_t attr_d1);

// P1 0x078E92..0x078EA5: format escaped NUL-terminated Fix string via custom/callback char entry.
FixStringFormatPlan plan_fix_draw_escaped_string_with_callback(
    std::span<const std::uint8_t> bytes,
    std::size_t start_offset,
    std::uint16_t vram_d0,
    std::uint16_t attr_d1);

// P1 0x078EA6..0x078EC9: draw exactly min_width_d2 columns from escaped Fix string, right-padding with spaces.
FixStringFormatPlan plan_fix_draw_escaped_string_padded(
    std::span<const std::uint8_t> bytes,
    std::size_t start_offset,
    std::uint16_t vram_d0,
    std::uint16_t attr_d1,
    std::uint16_t min_width_d2);

// P1 0x078ECA..0x078EE7: initialize 24-byte streaming printf state block in Work RAM.
bool init_fix_printf_context_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t ctx_address,
    std::uint16_t vram_d0,
    std::uint16_t attr_d1,
    std::uint32_t fmt_address_a0,
    std::uint32_t char_callback_a1,
    std::uint32_t arg_ptr_array_a2) noexcept;

// P1 0x078EE8..0x078FE9: emit one character from Fix printf context (%% / %[0]Nx / %Ns), setting done_carry on NUL.
FixPrintfStepResult step_fix_printf_char_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t ctx_address) noexcept;

// P1 0x078FEA..0x078FF9: initialize default printf context at 0x106546 and drain until completion.
FixStringFormatPlan run_fix_printf_default_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint16_t vram_d0,
    std::uint16_t attr_d1,
    std::uint32_t fmt_address_a0,
    std::uint32_t char_callback_a1,
    std::uint32_t arg_ptr_array_a2);

// --- Neo Geo Palette System Init, 4 LUT Converters, Frame Fade & VBlank Flush (Slice AG) ---
inline constexpr std::uint32_t kPaletteShadowBufferWorkRamAddress = 0x0010A21AU;
inline constexpr std::uint16_t kPaletteShadowSlotStride = 0x20U;
inline constexpr std::uint32_t kPaletteDirtyFlushFlagWorkRamAddress = 0x0010C247U;
inline constexpr std::size_t kPaletteRamWordCount = 4096U;

struct NeoGeoPaletteBanks {
    std::array<std::uint16_t, kPaletteRamWordCount> bank0{};
    std::array<std::uint16_t, kPaletteRamWordCount> bank1{};
    std::uint8_t active_bank = 0U;
};

struct PaletteFrameUpdateResult {
    bool fade_stepped = false;
    bool fade_snapped = false;
    bool fade_channels_changed = false;
    bool skipped_pending_flush = false;
    bool fade_nonzero = false;
    std::uint16_t fade_marked_slots = 0U;
    std::uint16_t converted_slots = 0U;
    std::uint16_t direct_lut_calls = 0U;
    std::uint16_t fade_lut_calls = 0U;
    std::uint16_t blend_lut_calls = 0U;
    std::uint16_t blend_fade_lut_calls = 0U;
    std::uint16_t watchdog_kicks = 0U;
    std::uint8_t remaining_steps = 0U;
    std::uint32_t cycles = 0U;      // the 68000 cycles the original's pass takes on these palettes, without interrupts
};

struct PaletteVblankFlushResult {
    bool backdrop_fill_executed = false;
    bool dirty_flush_executed = false;
    std::uint16_t flushed_slots = 0U;
    std::uint16_t backdrop_pending_after = 0U;
    std::uint8_t active_bank = 0U;
    std::uint8_t watchdog_kicks = 1U;
    std::optional<std::uint8_t> d5_low{};   // D5 after a copy: colour 11 of the last palette, or the fill colour
};

// P1 0x080960..0x0809D5: reset all 256 palette slot descriptors, shadow word 0 headers, and fade globals.
void init_palette_system_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x0809D6..0x080A5D: translate colors 1..15 through the P2 0x114000 signed LUT (leaves dst_words[0] untouched).
bool convert_palette_slot_lut(
    std::span<const std::uint8_t> p2_rom,
    std::span<const std::uint16_t, 16> src_words,
    std::span<std::uint16_t, 16> dst_words, std::uint32_t* cycles = nullptr) noexcept;

// P1 0x080A5E..0x08100F: apply clamped signed RGB channel offsets to colors 1..15 and translate via P2 0x114000 LUT.
bool convert_palette_slot_fade_lut(
    std::span<const std::uint8_t> p2_rom,
    std::span<const std::uint16_t, 16> src_words,
    std::uint8_t fade_r,
    std::uint8_t fade_g,
    std::uint8_t fade_b,
    std::span<std::uint16_t, 16> dst_words, std::uint32_t* cycles = nullptr) noexcept;

// P1 0x081010..0x081849: blend colors 1..15 from base toward tint by blend_weight (0..31) and translate via P2 0x114000 LUT.
bool convert_palette_slot_blend_lut(
    std::span<const std::uint8_t> p2_rom,
    std::span<const std::uint16_t, 16> base_words,
    std::span<const std::uint16_t, 16> tint_words,
    std::uint8_t blend_weight,
    std::span<std::uint16_t, 16> dst_words, std::uint32_t* cycles = nullptr) noexcept;

// P1 0x08184A..0x082461: blend colors 1..15 toward tint, apply clamped RGB fade offsets, and translate via P2 0x114000 LUT.
bool convert_palette_slot_blend_fade_lut(
    std::span<const std::uint8_t> p2_rom,
    std::span<const std::uint16_t, 16> base_words,
    std::span<const std::uint16_t, 16> tint_words,
    std::uint16_t blend_weight,
    std::uint8_t fade_r,
    std::uint8_t fade_g,
    std::uint8_t fade_b,
    std::span<std::uint16_t, 16> dst_words, std::uint32_t* cycles = nullptr) noexcept;

// P1 0x082462..0x0845AD: advance active RGB fade, mark non-exempt slots dirty, and convert dirty slots into shadow RAM.
std::optional<PaletteFrameUpdateResult> update_palette_frame_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p2_rom) noexcept;

struct FrameRootDisplayStartResult {
    bool completed = false;
    PaletteFrameUpdateResult palette{};
};

// P1 0x0015BA..0x0015D1: palette update followed by 16-bit and 32-bit video writes.
FrameRootDisplayStartResult begin_frame_root_display_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p2_rom,
    const std::function<void(std::uint32_t,std::uint32_t,std::uint8_t)>& video_write);

struct FrameRootSceneStartResult {
    bool completed = false;
    bool shadow_write = false;
};

// P1 0x0015D2..0x0015E9: optional shadow-register write, then call 0x09AC1E.
FrameRootSceneStartResult begin_frame_root_scene_in_work_ram(
    CartridgeRam& ram, std::uint8_t d0_low,
    const std::function<void(std::uint32_t,std::uint32_t,std::uint8_t)>& video_write,
    const std::function<void()>& scene_update);

struct FrameRootLatchedSceneResult {
    FrameRootSceneStartResult scene{};
    std::array<StageLayerLatchedScrollPixels,4> layers{};
};

// Composes P1 0x0015D2..0x0015E9 with its four-layer 0x09AC1E callee.
FrameRootLatchedSceneResult begin_frame_root_latched_scene_in_work_ram(
    CartridgeRam& ram, std::uint8_t d0_low,
    const std::function<void(std::uint32_t,std::uint32_t,std::uint8_t)>& video_write);

struct PauseWaitStartResult {
    bool palette_called = false;
    bool palette_completed = false;
    PaletteFrameUpdateResult palette{};
    std::uint32_t next_address = 0U;
};

// P1 0x0016AE..0x0016BD: update palette once, then evaluate the pause wait.
PauseWaitStartResult begin_pause_vblank_wait_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p2_rom) noexcept;

// P1 0x0845AE..0x085E2D: VBlank palette RAM flush (256 dirty shadow slots -> bank0 or backdrop fill -> bank1) + bank select.
PaletteVblankFlushResult flush_palette_vblank_in_work_ram(
    CartridgeRam& ram,
    NeoGeoPaletteBanks& banks) noexcept;

// --- 8-Way LSPC MetaSprite Submitter (Slice AH) ---
inline constexpr std::uint32_t kLspcP2BankWordWorkRamAddress = 0x00100014U;
inline constexpr std::uint32_t kLspcActiveRenderBufferFlagAddress = 0x00106656U;
inline constexpr std::uint32_t kLspcRenderBuffer0BaseAddress = 0x00106658U;
inline constexpr std::uint32_t kLspcRenderBuffer1BaseAddress = 0x00107C2EU;
inline constexpr std::uint16_t kLspcRenderBufferDataLimit = 0x11D0U;
inline constexpr std::uint32_t kLspcRenderBufferCursorOffset = 0x11D0U;
inline constexpr std::uint32_t kLspcRenderBufferSortArrayOffset = 0x11D2U;
inline constexpr std::uint32_t kLspcRenderBufferSortCountOffset = 0x15D2U;
inline constexpr std::uint16_t kLspcRenderBufferSortLimit = 0x0400U;
inline constexpr std::uint32_t kLspcScaleFracAccumAddress = 0x00109218U;
inline constexpr std::uint32_t kLspcScaleFracStepAddress = 0x00109219U;

struct LspcMetaSpriteSubmitResult {
    bool valid = false;
    bool null_pointer = false;
    bool buffer_full_early = false;
    bool sort_list_full_early = false;
    bool buffer_overflow_mid_sprite = false;
    bool committed = false;
    std::uint8_t variant = 0U;
    std::uint8_t bank_selected = 0U;
    std::uint32_t render_buffer_address = 0U;
    std::uint32_t mapped_metasprite_address = 0U;
    std::uint16_t columns_emitted = 0U;
    std::uint16_t buffer_bytes_after = 0U;
    std::uint16_t sort_bytes_after = 0U;
    std::uint32_t sort_key_entry = 0U;
};

// P1 0x07A87E..0x07EC2B: bank-switch P2, record sort key, and emit unscaled/scaled/flipped LSPC sprite columns.
LspcMetaSpriteSubmitResult submit_lspc_metasprite_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom,
    std::uint32_t metasprite_address_a0,
    std::int16_t origin_x,
    std::int16_t origin_y,
    std::uint16_t palette_and_flags_d1,
    std::uint16_t h_shrink_d2,
    std::uint16_t v_shrink_d3,
    std::uint16_t sort_key_d5) noexcept;

// --- Double-Buffered LSPC Sprite Sort, SCB1 Staging, VBlank Upload & Actor Layer Wrappers (Slice AI) ---
inline constexpr std::uint32_t kLspcRenderBufferReadyFlagOffset = 0x15D4U;

struct LspcVramWrite {
    std::uint16_t address = 0U;
    std::uint16_t value = 0U;
};

// Host presentation adapter for already-reconstructed logical VRAM writes.
// The sink receives each address/value pair in order; it must not mutate the input span.
bool submit_lspc_vram_writes(std::span<const LspcVramWrite> writes,
    const std::function<void(std::uint16_t,std::uint16_t)>& sink);

struct LspcStageSpritesResult {
    bool valid = false;
    bool sorted = false;
    bool reverse_order = false;
    bool aborted_on_already_staged = false;
    bool waiting_on_other_buffer = false;
    bool flipped_buffer = false;
    std::uint32_t staged_buffer_address = 0U;
    std::uint32_t next_buffer_address = 0U;
    std::uint16_t columns_staged = 0U;
    std::uint8_t d5_low_byte_out = 0U;
    std::optional<std::uint32_t> d2_out{};      // absent when there was nothing to sort (D2 is unchanged)
    std::optional<std::uint32_t> returned_d0{}; // absent while the original waits on the other buffer
    std::uint32_t d0_after_wait = 0U;           // what it will be then
    FrameList<LspcVramWrite> vram_writes{};
};

struct LspcVblankFlushSpritesResult {
    bool valid = false;
    bool carry_flushed = false;
    bool reverse_order = false;
    std::uint32_t flushed_buffer_address = 0U;
    std::uint16_t columns_uploaded = 0U;
    std::uint16_t scb1_uploaded_columns = 0U;
    std::uint16_t trailing_scb3_cleared = 0U;
    std::uint8_t d5_low_byte_out = 0U;
    FrameList<LspcVramWrite> vram_writes{};
};

// P1 0x07EC2C..0x07F9C3: quicksort active sprite list, pre-stage SCB1 columns below prev_cursor, mark buffer ready, and flip.
LspcStageSpritesResult sort_and_stage_lspc_sprites_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p2_rom,
    std::uint8_t d5_low_byte = 0U);

struct FrameRootSceneStageResult {
    FrameRootLatchedSceneResult scene{};
    LspcStageSpritesResult sprites{};
};

// P1 0x0015D2..0x0015EF: shadow/scroll-latch path followed by sprite staging.
FrameRootSceneStageResult stage_frame_root_scene_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p2_rom, std::uint8_t d0_low,
    std::uint8_t d5_low_byte,
    const std::function<void(std::uint32_t,std::uint32_t,std::uint8_t)>& video_write);

// P1 0x0015F0..0x0015F5: send the original stage callee's D0 low byte to 0x3A0001.
// P1 0x07F980..0x07F9C2: the staged sprite list and the one being filled change places. False, with nothing changed, while the
// other list has not been shown: the original waits for the VBlank interrupt at 0x07F994.
bool swap_lspc_sprite_lists_in_work_ram(CartridgeRam& ram) noexcept;
bool finish_frame_root_sprite_handoff(std::uint8_t d0_low,
    const std::function<void(std::uint32_t,std::uint32_t,std::uint8_t)>& video_write);

struct FrameRootSceneVideoResult {
    FrameRootSceneStageResult staged{};
    bool sprite_writes_submitted = false;
    bool handoff_written = false;
};

// P1 0x0015D2..0x0015F5: stage the scene, submit its logical VRAM writes,
// and issue the handoff when staging has returned rather than waiting.
FrameRootSceneVideoResult stage_frame_root_scene_with_video_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p2_rom, std::uint8_t d0_low,
    std::uint8_t d5_low_byte,
    const std::function<void(std::uint32_t,std::uint32_t,std::uint8_t)>& video_write);

// Same as stage_frame_root_scene_with_video_in_work_ram, but streams VRAM writes directly to `video_write`
// without populating result.staged.sprites.vram_writes.
FrameRootSceneVideoResult stage_frame_root_scene_direct_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p2_rom, std::uint8_t d0_low,
    std::uint8_t d5_low_byte,
    const std::function<void(std::uint32_t,std::uint32_t,std::uint8_t)>& video_write);

struct FrameRootRenderResult {
    FrameRootDisplayStartResult display{};
    FrameRootSceneVideoResult scene{};
};

// P1 0x0015BA..0x0015F5: display prologue followed by scene staging/handoff.
FrameRootRenderResult render_frame_root_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p2_rom,
    std::uint8_t d0_after_palette, std::uint8_t d5_after_scene,
    const std::function<void(std::uint32_t,std::uint32_t,std::uint8_t)>& video_write);

struct FrameRootRenderPaletteVblankResult {
    FrameRootRenderResult render{};
    bool palette_vblank_applied = false;
    PaletteVblankFlushResult palette_vblank{};
};

// Host-coordinated variant: apply a caller-signalled palette VBlank after the
// palette/display prologue and before scene staging; it does not schedule interrupts.
FrameRootRenderPaletteVblankResult render_frame_root_with_palette_vblank_in_work_ram(
    CartridgeRam& ram, NeoGeoPaletteBanks& banks, std::span<const std::uint8_t> p2_rom,
    std::uint8_t d0_after_palette, std::uint8_t d5_after_scene,
    const std::function<void(std::uint32_t,std::uint32_t,std::uint8_t)>& video_write);

struct FrameRootRenderRegisterIndependentResult {
    bool accepted = false;
    FrameRootRenderPaletteVblankResult frame{};
};

// Bounded root render without captured D0/D5: shadow off and sort list contains more than one entry.
// A non-null palette bank signals the separately reconstructed VBlank flush.
FrameRootRenderRegisterIndependentResult render_frame_root_without_register_handoffs_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p2_rom, NeoGeoPaletteBanks* palette_vblank,
    const std::function<void(std::uint32_t,std::uint32_t,std::uint8_t)>& video_write);

struct NativeFrameVideoWrite {
    std::uint32_t address = 0U;
    std::uint32_t value = 0U;
    std::uint8_t width = 0U;
};
struct NativeActorsToRootResult {
    NativeActorSegmentResult actors{};
    FrameRootRenderRegisterIndependentResult root{};
    std::vector<NativeFrameVideoWrite> video_writes{};
};
// Finish the actor segment at the root, then stage the bounded root render. The host submits the returned writes.
NativeActorsToRootResult run_native_actors_to_root_render_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1_rom, std::span<const std::uint8_t> p2_rom,
    std::uint32_t returned_actor_a6, std::size_t dispatch_limit, const NativeActorHost& host,
    NeoGeoPaletteBanks* palette_vblank);

struct NativeActorsToRootWaitResult {
    NativeActorsToRootResult render{};
    FrameRootWaitEntryResult wait{};
};
// Continue a completed root render into the no-debug VBlank wait entry.
NativeActorsToRootWaitResult run_native_actors_to_root_wait_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1_rom, std::span<const std::uint8_t> p2_rom,
    std::uint32_t returned_actor_a6, std::size_t dispatch_limit, const NativeActorHost& host,
    NeoGeoPaletteBanks* palette_vblank);

// P1 0x07F9C4..0x0808DF: VBlank upload SCB4/2/3 (+ remaining SCB1) for staged buffer, clear trailing SCB3, and toggle reverse order.
LspcVblankFlushSpritesResult flush_lspc_sprites_vblank_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p2_rom,
    std::uint8_t d5_low_byte = 0U);

// One 0x40-byte deferred continuation popped by the VBlank tick drain (P1 0x00148E..0x0014CA).
// The entry holds D0-D7/A0-A5 at +0x00..+0x37, the saved A6 at +0x38 and the continuation PC at +0x3C.
struct FrameVblankCallbackEntry {
    std::uint32_t entry_address = 0U;
    std::array<std::uint32_t, 14> d0_a5{};
    std::uint32_t saved_a6 = 0U;
    std::uint32_t continuation_address = 0U;
};

struct FrameVblankGameTickHostResult {
    bool valid = false;
    bool counter_incremented = false;   // false when 0x10008A was 0xFF: no store and no watchdog write
    bool reentered_busy = false;        // 0x10008C bit 7 already set: return after the bset
    PaletteVblankFlushResult palette{};
    bool sprite_flush_called = false;   // only when 0x10008A >= 2 after the palette flush
    LspcVblankFlushSpritesResult sprites{};
    std::array<bool, 4> layers_emitted{};
    std::uint32_t callbacks_run = 0U;
    bool frame_ready_set = false;       // 0x10008D = 0xFF after a flushed frame and drained queue
    SoundDispatch sound{};
    std::uint16_t watchdog_kicks = 0U;  // byte writes to 0x300001 by this span and its callees
};

// P1 0x001450..0x0014E5 composed with its separately fingerprinted callees in ROM order:
// palette VBlank flush (0x0845AE), sprite VBlank flush (0x07F9C4), four stage-layer
// SCB4/SCB3 emits (0x09AC50 -> 0x097058), the deferred-continuation drain and sound
// dispatch (0x002704). Logical LSPC writes go to lspc_write in bus order; palette RAM
// writes are applied to banks. Each queued continuation is handed to run_callback after
// the queue pointer has been advanced; the host must execute it before returning. A
// non-empty queue without run_callback, an out-of-range queue pointer, an entry whose saved A5
// is not 0x108000 (the ROM stores the pointer through (-$6F6E,A5) with A5 restored from the
// entry), a missing lspc_write or a rejected sound read returns invalid before any mutation.
FrameVblankGameTickHostResult run_frame_vblank_game_tick_with_hardware_in_work_ram(
    CartridgeRam& ram, NeoGeoPaletteBanks& banks, std::span<const std::uint8_t> p2_rom,
    std::uint8_t d5_low_byte, std::uint8_t sound_status,
    const std::function<void(std::uint16_t,std::uint16_t)>& lspc_write,
    const std::function<void(const FrameVblankCallbackEntry&)>& run_callback = {});

// P1 0x0808E0..0x08091B: submit actor metasprite relative to (+0x3C, +0x40) with +0x4D subx alignment bits -> 0x07A87E.
LspcMetaSpriteSubmitResult submit_actor_metasprite_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom,
    std::uint32_t actor_address_a6,
    std::uint32_t metasprite_address_a0,
    std::int16_t offset_x,
    std::int16_t offset_y) noexcept;

// P1 0x08091C..0x08093D: select front LSPC sprite layer bit (+0x13 bit 2) by comparing 0x109204.w < 0x10920E.w.
bool select_actor_front_lspc_layer_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_address_a6) noexcept;

// P1 0x08093E..0x08095F: select back LSPC sprite layer bit (+0x13 bit 2) by comparing 0x109204.w < 0x10920E.w.
bool select_actor_back_lspc_layer_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_address_a6) noexcept;

// --- Multi-Bank Japanese/Accent Fix Font Renderer & Static Palette Init (Slice AJ: P1 0x078FFA..0x079E19) ---
inline constexpr std::size_t kFixStaticPaletteTableOffset = 0x078FFCU;
inline constexpr std::size_t kFixStaticPaletteTableSize = 96U;
inline constexpr std::size_t kFixSjisKanjiTileTableOffset = 0x07907AU;
inline constexpr std::size_t kFixSjisKanjiTileTableSize = 132U;
inline constexpr std::size_t kFixBankKatakanaLutOffset = 0x0790FEU;
inline constexpr std::size_t kFixBankKanjiLutOffset = 0x0792FEU;
inline constexpr std::size_t kFixBankHiraganaLowerLutOffset = 0x0794FEU;
inline constexpr std::size_t kFixBankKatakanaLowerLutOffset = 0x0796FEU;
inline constexpr std::size_t kFixBankLutSize = 512U;
inline constexpr std::size_t kFixAccentVowelDigraphTablesOffset = 0x079CFCU;
inline constexpr std::size_t kFixAccentVowelDigraphTablesSize = 276U;
inline constexpr std::uint32_t kFixDrawExtendedCharCallee = 0x000798FEU;

struct FixStaticPaletteInitResult {
    bool valid = false;
    std::uint16_t entries_loaded = 0U;
    PaletteSlotUpdateResult tint_slot15{};
};

struct FixExtendedCharDrawPlan {
    bool valid = false;
    bool delegated_ascii = false;
    bool dakuten_combined = false;
    bool handakuten_combined = false;
    std::uint8_t resolved_char = 0U;
    std::size_t next_string_offset = 0U;
    std::uint16_t next_vram_d0 = 0U;
    std::uint16_t effective_palette_d1 = 0U;
    FrameList<FixLayerClearWrite> writes{};
};

// P1 0x07905C..0x079079 (+ data 0x078FFC..0x07905B): load static Fix palettes and tint slot 15 (pal 1, weight 12).
FixStaticPaletteInitResult init_fix_static_palettes_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x07907A..0x0790FD: search 4-byte (tile, sjis) table for a 16-bit Shift-JIS code (fallback 0x082A).
std::optional<std::uint16_t> lookup_fix_sjis_kanji_tile(
    std::span<const std::uint8_t> p1_rom,
    std::uint16_t sjis_code) noexcept;

// P1 0x0798FE..0x079CFB: multi-bank Japanese/accent/ASCII character renderer with combining marks & digraph tables.
FixExtendedCharDrawPlan plan_fix_draw_extended_char(
    std::span<const std::uint8_t> p1_rom,
    std::uint16_t vram_d0,
    std::uint16_t pal_d1,
    std::uint8_t first_char_d2,
    std::span<const std::uint8_t> tail_bytes);

// P1 0x079E10..0x079E19: render an escaped Fix string through 0x000798FE multi-bank extended character handler.
std::optional<FixStringFormatPlan> plan_fix_draw_japanese_string(
    std::span<const std::uint8_t> p1_rom,
    std::uint16_t vram_d0,
    std::uint16_t attr_d1,
    std::span<const std::uint8_t> encoded_bytes);

// Slice AK (P1 0x0786AC..0x078B97 + 0x000200..0x0007FF):
// Neo Geo hardware input polling, rising-edge & auto-repeat state, attract demo recorder/RLE replayer,
// and watchdog-kicking Fix VRAM rectangle fill with 0x7500 trap guard.
inline constexpr std::size_t kInputDemoStreamPointerTableOffset = 0x078B3EU;
inline constexpr std::size_t kInputDemoStreamPointerTableSize = 12U;
inline constexpr std::uint16_t kInputDemoStreamCount = 3U;
inline constexpr std::size_t kAttractDemoInputStreamsOffset = 0x000200U;
inline constexpr std::size_t kAttractDemoInputStreamsSize = 0x0600U;
inline constexpr std::size_t kInputDemoStreamSize = 0x0200U;

inline constexpr std::uint32_t kInputActiveP1Address = 0x10651CU;
inline constexpr std::uint32_t kInputActiveP2Address = 0x106522U;
inline constexpr std::uint32_t kInputStatusBAddress = 0x106528U;
inline constexpr std::uint32_t kInputStatusBEdgeAddress = 0x106529U;
inline constexpr std::uint32_t kInputRawP1Address = 0x10652AU;
inline constexpr std::uint32_t kInputRawP2Address = 0x106530U;
inline constexpr std::uint32_t kInputDemoHeldWordAddress = 0x106536U;
inline constexpr std::uint32_t kInputDemoStreamPtrAddress = 0x106538U;
inline constexpr std::uint32_t kInputDemoHeaderOffsetAddress = 0x10653CU;
inline constexpr std::uint32_t kInputDemoStreamOffsetAddress = 0x10653EU;
inline constexpr std::uint32_t kInputDemoFrameCounterAddress = 0x106540U;
inline constexpr std::uint32_t kInputRepeatTimingAddress = 0x106542U;
inline constexpr std::uint32_t kInputRepeatInitialDelayAddress = 0x106542U;
inline constexpr std::uint32_t kInputRepeatIntervalAddress = 0x106543U;
inline constexpr std::uint32_t kInputDemoModeAddress = 0x106544U;
inline constexpr std::uint32_t kBiosP1StartSelectAddress = 0x10FD94U;
inline constexpr std::uint32_t kBiosP2StartSelectAddress = 0x10FD9AU;

inline constexpr std::uint16_t kInputDefaultRepeatTiming = 0x1002U;
inline constexpr std::uint16_t kFixFillRectTrapLimitAddress = 0x7500U;

struct HardwareInputPorts {
    std::uint8_t reg_p1cnt_300000 = 0xFFU;
    std::uint8_t reg_p2cnt_340000 = 0xFFU;
    std::uint8_t reg_status_b_380000 = 0xFFU;
};

struct FixRectFillPlan {
    bool trapped = false;
    bool watchdog_kicked = false;
    std::uint8_t watchdog_value = 0U;
    std::uint16_t next_vram_d0 = 0U;
    bool reset_vram_mod = false;
    std::uint16_t final_vram_mod = 0U;
    bool wrote_tail_8200 = false;
    FrameList<FixLayerClearWrite> writes{};
};

// P1 0x0786AC..0x0786E3: initialize demo state (disabled), default auto-repeat timing, and all input buffers.
bool init_input_system_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x0786E4..0x0786EB: set default auto-repeat initial delay (0x10) and repeat interval (0x02).
void reset_input_repeat_timing_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x0786EC..0x0786F3: set custom auto-repeat timing word (high=initial delay, low=interval).
void set_input_repeat_timing_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t timing_word) noexcept;

// P1 0x0786F4..0x078709: return true when attract demo input playback/recording mode == 1.
bool is_input_demo_active_in_work_ram(const CartridgeRam& ram) noexcept;

// P1 0x07870A..0x078771: initialize attract demo mode (0..2) and optionally pre-fill dev record buffer with 0xFF.
bool init_input_demo_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint16_t demo_index,
    std::uint16_t dev_record_flag = 0U,
    std::span<std::uint8_t> mutable_demo_buffer = {}) noexcept;

// P1 0x078A38..0x078AC5: delta/RLE encode hardware P1/P2 transitions into the 512-byte demo buffer.
bool record_input_demo_frame_in_work_ram(
    CartridgeRam& ram,
    std::span<std::uint8_t> demo_buffer,
    std::uint8_t reg_p1cnt_300000,
    std::uint8_t reg_p2cnt_340000) noexcept;

// P1 0x078AC6..0x078B3D: decode next frame of delta/RLE attract demo stream into 0x106536 held word.
bool replay_input_demo_frame_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> demo_buffer_override = {}) noexcept;

// P1 0x078772..0x078A37: sample Neo Geo input registers, update raw edge/repeat state, and update live or demo active state.
bool poll_inputs_frame_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    const HardwareInputPorts& ports,
    std::uint16_t dev_record_flag = 0U,
    std::span<std::uint8_t> mutable_demo_buffer = {},
    std::span<const std::uint8_t> demo_buffer_override = {}) noexcept;

struct FrameInputPreludeResult {
    bool input_completed = false;
    std::uint8_t committed_players = 0U;
    PauseTickResult pause{};
};

// P1 0x00166E..0x00167F: commit player starts, poll input, then tick pause.
FrameInputPreludeResult run_frame_input_prelude_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    const HardwareInputPorts& ports, std::uint8_t debug_menu_tick_result = 0U,
    std::uint16_t dev_record_flag = 0U, std::span<std::uint8_t> mutable_demo_buffer = {},
    std::span<const std::uint8_t> demo_buffer_override = {}) noexcept;

struct FrameInputRootResult {
    bool valid_actor = false;
    FrameInputPreludeResult prelude{};
    FrameRootPostPauseResult root{};
};

// P1 0x00166E..0x00170D: compose the input/pause prelude with its root continuation.
FrameInputRootResult run_frame_input_and_root_in_work_ram(
    CartridgeRam& ram, std::uint32_t root_actor_address, std::span<const std::uint8_t> p1_rom,
    const HardwareInputPorts& ports, std::uint8_t debug_menu_tick_result = 0U,
    std::uint16_t dev_record_flag = 0U, std::span<std::uint8_t> mutable_demo_buffer = {},
    std::span<const std::uint8_t> demo_buffer_override = {}) noexcept;

// As above, with the root's palette backup/fade/restore calls executed in work RAM.
FrameInputRootResult run_frame_input_and_root_with_palette_in_work_ram(
    CartridgeRam& ram, std::uint32_t root_actor_address, std::span<const std::uint8_t> p1_rom,
    const HardwareInputPorts& ports, std::uint8_t debug_menu_tick_result = 0U,
    std::uint16_t dev_record_flag = 0U, std::span<std::uint8_t> mutable_demo_buffer = {},
    std::span<const std::uint8_t> demo_buffer_override = {}) noexcept;

struct FrameInputWaitResult {
    FrameInputRootResult frame{};
    std::optional<PauseWaitStartResult> wait{};
};

// P1 0x00166E..0x00170D: when the frame enters pause, also perform its
// one-time palette update before returning the first VBlank wait decision.
FrameInputWaitResult run_frame_input_root_and_start_wait_in_work_ram(
    CartridgeRam& ram, std::uint32_t root_actor_address, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, const HardwareInputPorts& ports,
    std::uint8_t debug_menu_tick_result = 0U, std::uint16_t dev_record_flag = 0U,
    std::span<std::uint8_t> mutable_demo_buffer = {}, std::span<const std::uint8_t> demo_buffer_override = {}) noexcept;

struct PauseResumeFrameResult {
    bool resumed = false;
    PauseVblankResumeResult vblank{};
    FrameInputRootResult frame{};
};

struct FrameVblankInputResult {
    bool valid = false;
    FrameVblankWaitResult wait{};
    FrameInputRootResult frame{};
};

// P1 0x001650..0x00170D: poll, submit the ready video write, then run input/root.
FrameVblankInputResult poll_frame_vblank_and_run_input_in_work_ram(
    CartridgeRam& ram, std::uint32_t root_actor_address, std::span<const std::uint8_t> p1_rom,
    const HardwareInputPorts& ports, const std::function<void(std::uint32_t,std::uint32_t)>& video_write,
    std::uint8_t debug_menu_tick_result = 0U, std::uint16_t dev_record_flag = 0U,
    std::span<std::uint8_t> mutable_demo_buffer = {}, std::span<const std::uint8_t> demo_buffer_override = {});

struct FrameVblankInputWaitResult {
    FrameVblankInputResult input{};
    std::optional<PauseWaitStartResult> pause_wait{};
};

// Also initiate the pause palette/wait when the resulting frame enters pause.
FrameVblankInputWaitResult poll_frame_vblank_and_start_pause_wait_in_work_ram(
    CartridgeRam& ram, std::uint32_t root_actor_address, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, const HardwareInputPorts& ports,
    const std::function<void(std::uint32_t,std::uint32_t)>& video_write,
    std::uint8_t debug_menu_tick_result = 0U, std::uint16_t dev_record_flag = 0U,
    std::span<std::uint8_t> mutable_demo_buffer = {}, std::span<const std::uint8_t> demo_buffer_override = {});

// P1 0x001658..0x00170D: resume after the VBlank wait, issue the video write,
// then execute the input-to-root path. The host supplies the synchronous write.
PauseResumeFrameResult resume_pause_and_run_frame_in_work_ram(
    CartridgeRam& ram, std::uint32_t root_actor_address, std::span<const std::uint8_t> p1_rom,
    const HardwareInputPorts& ports, const std::function<void(std::uint32_t,std::uint32_t)>& video_write,
    std::uint8_t debug_menu_tick_result = 0U, std::uint16_t dev_record_flag = 0U,
    std::span<std::uint8_t> mutable_demo_buffer = {}, std::span<const std::uint8_t> demo_buffer_override = {});

struct PauseResumeWaitResult {
    PauseResumeFrameResult resume{};
    std::optional<PauseWaitStartResult> wait{};
};

// Complete one resumed loop; if still paused, return the next VBlank wait decision.
PauseResumeWaitResult resume_pause_and_continue_wait_in_work_ram(
    CartridgeRam& ram, std::uint32_t root_actor_address, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, const HardwareInputPorts& ports,
    const std::function<void(std::uint32_t,std::uint32_t)>& video_write,
    std::uint8_t debug_menu_tick_result = 0U, std::uint16_t dev_record_flag = 0U,
    std::span<std::uint8_t> mutable_demo_buffer = {}, std::span<const std::uint8_t> demo_buffer_override = {});

// P1 0x078B4A..0x078B97: kick watchdog and plan column-major Fix VRAM rectangle fill guarded by >= 0x7500 trap.
FixRectFillPlan plan_fix_fill_rect(
    std::uint16_t vram_d0,
    std::uint16_t tile_word_d1,
    std::uint16_t width_d2,
    std::uint16_t height_d3);

// Slice AL (P1 0x0861B6..0x08665D):
// AES/Console Main Menu, Option Submenu (Players / Difficulty / Language / Exit), and menu actor init/tick.
inline constexpr std::size_t kAesMainMenuStringsAndDescOffset = 0x0861F4U;
inline constexpr std::size_t kAesMainMenuStringsAndDescSize = 82U;
inline constexpr std::uint32_t kAesMainMenuDescriptorAddress = 0x0008621EU;
inline constexpr std::size_t kAesOptionMenuStringsAndDescOffset = 0x0862D4U;
inline constexpr std::size_t kAesOptionMenuStringsAndDescSize = 264U;
inline constexpr std::uint32_t kAesOptionMenuDescriptorAddress = 0x00086394U;
inline constexpr std::size_t kAesOptionDifficultyTablesOffset = 0x086484U;
inline constexpr std::size_t kAesOptionDifficultyTablesSize = 24U;
inline constexpr std::size_t kAesOptionDifficultyMapOffset = 0x086494U;
inline constexpr std::size_t kAesOptionLanguagePtrTableOffset = 0x086558U;
inline constexpr std::size_t kAesOptionLanguagePtrTableSize = 16U;

inline constexpr std::uint32_t kAesMainMenuSpawnTableAddress = 0x000866CCU;
inline constexpr std::uint32_t kAesMainMenuSceneScriptAddress = 0x00086730U;
inline constexpr std::uint32_t kAesMainMenuActorTableCallee = 0x000028F2U;
inline constexpr std::uint32_t kAesMainMenuSceneScriptCallee = 0x0009B180U;
inline constexpr std::uint32_t kAesMainMenuRepushHandlerAddress = 0x0008662AU;
inline constexpr std::uint32_t kAesMainMenuTickHandlerAddress = 0x0008664AU;

inline constexpr std::uint32_t kBiosPlayerMode1Address = 0x10FDB6U;
inline constexpr std::uint32_t kBiosPlayerMode2Address = 0x10FDB7U;
inline constexpr std::uint32_t kSoftDipPlayersAddress = 0x10FD88U;
inline constexpr std::uint32_t kSoftDipDifficultyAddress = 0x10FD8BU;
inline constexpr std::uint32_t kSoftDipLanguageAddress = 0x10FD92U;

inline constexpr std::uint16_t kAesMenuCloseSfxId = 0x10E2U;
inline constexpr std::uint16_t kAesMenuOpenSfxId = 0x10E3U;
inline constexpr std::uint16_t kAesMenuMoveSfxId = 0x10FCU;
inline constexpr std::uint16_t kAesMenuStartSfxId = 0x1124U;

struct AesMenuActionResult {
    bool valid = false;
    bool closed_menu = false;
    bool pushed_menu = false;
    bool updated_parent = false;
    std::uint8_t parent_choice_5e = 0U;
    std::uint8_t sound_requests = 0U;
    std::uint16_t last_sound_id = 0U;
    MenuPushWindowResult push_result{};
};

struct AesOptionDifficultyStepResult {
    bool valid = false;
    std::uint8_t raw_difficulty = 0U;
    std::uint8_t label_index = 0U;
    std::uint32_t label_rom_address = 0U;
};

struct AesOptionItemResult {
    bool valid = false;
    bool redrawn = false;
    bool closed_menu = false;
    std::uint8_t updated_value = 0U;
    std::uint8_t sound_requests = 0U;
    std::uint16_t last_sound_id = 0U;
    std::uint16_t draw_vram = 0U;
    std::uint16_t draw_attr = 0U;
    std::uint32_t label_rom_address = 0U;
    FrameText drawn_text{};
    FrameList<FixLayerClearWrite> writes{};
};

struct AesMainMenuActorInitResult {
    bool valid = false;
    std::uint32_t actor_table_callee = 0U;
    std::uint32_t actor_table_address = 0U;
    std::uint32_t scene_script_callee = 0U;
    std::uint32_t scene_script_address = 0U;
    PaletteRgbFadeStartResult fade{};
    MenuPushWindowResult root_menu{};
    std::uint32_t char_draw_callback = 0U;
    std::uint32_t next_handler_address = 0U;
};

struct AesMainMenuActorTickResult {
    bool valid = false;
    bool repush_scheduled = false;
    MenuFrameTickResult menu_tick{};
    std::uint32_t next_handler_address = 0U;
};

// P1 0x0861B6..0x0861C5: play close SFX (0x10E2) and trigger top menu close animation.
bool close_aes_menu_with_sfx_in_work_ram(
    CartridgeRam& ram,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x0861C6..0x0861D7: push menu window and play open SFX (0x10E3).
MenuPushWindowResult push_aes_menu_with_sfx_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t desc_rom_address,
    std::uint8_t col,
    std::uint8_t row,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x0861D8..0x0861F3: play cursor move SFX (0x10FC) when menu event D0 == 0.
bool play_aes_menu_cursor_sfx_if_move_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t event_d0,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x086246..0x08627F: compute P1/P2 active/continue mask from BIOS_PLAYER_MOD1/2 and update menu mask.
std::optional<std::uint8_t> update_aes_menu_active_player_mask_in_work_ram(
    CartridgeRam& ram) noexcept;

// P1 0x086280..0x0862A1: handle Main Menu "GAME START" (play start SFX 0x1124 and write parent[+0x5E] = 1).
AesMenuActionResult handle_aes_main_menu_game_start_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::uint16_t event_d0,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x0862A2..0x0862B9: handle Main Menu "HOW TO PLAY" (write parent[+0x5E] = 2).
AesMenuActionResult handle_aes_main_menu_how_to_play_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::uint16_t event_d0,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x0862BA..0x0862D3: handle Main Menu "OPTION" (push Option submenu at col=7, row=4 with open SFX).
AesMenuActionResult handle_aes_main_menu_option_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint16_t event_d0,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x086476..0x086483: close Option submenu on cancel event (D0 == 4).
bool handle_aes_option_cancel_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t event_d0,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x08649C..0x0864C7 (+ table 0x086484..0x08649B): step difficulty Soft-DIP (0/2/3/5) mod 8 and map label ptr.
AesOptionDifficultyStepResult step_aes_option_difficulty_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::int16_t step_delta) noexcept;

// P1 0x0864C8..0x0864ED: resolve current difficulty label pointer, advancing past -1 slots if needed.
AesOptionDifficultyStepResult resolve_aes_option_difficulty_label_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x0863DC..0x086475: handle Option "PLAYERS" item (1..5 wrap and 2-digit Fix redraw).
AesOptionItemResult handle_aes_option_players_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint16_t event_d0,
    std::uint8_t bios_d00046 = 0U);

// P1 0x0864EE..0x086557: handle Option "DIFFICULTY" item (step, map, and Fix string redraw).
AesOptionItemResult handle_aes_option_difficulty_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint16_t event_d0,
    std::uint8_t bios_d00046 = 0U);

// P1 0x086568..0x0865F3 (+ table 0x086558..0x086567): handle Option "LANGUAGE" item (0..3 wrap + 0x00083C copy).
AesOptionItemResult handle_aes_option_language_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint16_t event_d0,
    std::uint8_t bios_d00046 = 0U);

// P1 0x0865F4..0x086607: handle Option "EXIT" item (event 3 closes menu with SFX, else cancel handler).
AesMenuActionResult handle_aes_option_exit_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t event_d0,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x086608..0x086649: initialize AES Main Menu actor, palette fade (-8,-8,-8 in 8 steps), and root menu.
AesMainMenuActorInitResult init_aes_main_menu_actor_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6) noexcept;

// P1 0x08664A..0x08665D: tick active menu stack and re-arm 0x08662A if menu closed (return_d0 != 0).
AesMainMenuActorTickResult tick_aes_main_menu_actor_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6) noexcept;

// Slice AM (P1 0x08665E..0x086E1D):
// AES Memory Card Load/Save menus, 30-byte save buffer checksum, Stage Select (Mission 1..6), & scene launchers.
inline constexpr std::size_t kAesMainMenuSceneTablesOffset = 0x08665EU;
inline constexpr std::size_t kAesMainMenuSceneTablesSize = 438U;
inline constexpr std::size_t kAesCardStageStringsAndLoadDescOffset = 0x086814U;
inline constexpr std::size_t kAesCardStageStringsAndLoadDescSize = 204U;
inline constexpr std::uint32_t kAesCardLoadMenuDescAddress = 0x000868B0U;
inline constexpr std::size_t kAesCardLoadResultDescsOffset = 0x086A12U;
inline constexpr std::size_t kAesCardLoadResultDescsSize = 48U;
inline constexpr std::uint32_t kAesCardLoadNgDescAddress = 0x00086A12U;
inline constexpr std::uint32_t kAesCardLoadOkDescAddress = 0x00086A2AU;
inline constexpr std::size_t kAesStageSelectMenuDescOffset = 0x086A8AU;
inline constexpr std::size_t kAesStageSelectMenuDescSize = 80U;
inline constexpr std::uint32_t kAesStageSelectMenuDescAddress = 0x00086A8AU;
inline constexpr std::size_t kAesCardSaveMenuDescOffset = 0x086B7CU;
inline constexpr std::size_t kAesCardSaveMenuDescSize = 48U;
inline constexpr std::uint32_t kAesCardSaveMenuDescAddress = 0x00086B7CU;
inline constexpr std::size_t kAesCardSaveResultDescsOffset = 0x086C6CU;
inline constexpr std::size_t kAesCardSaveResultDescsSize = 48U;
inline constexpr std::uint32_t kAesCardSaveOkDescAddress = 0x00086C6CU;
inline constexpr std::uint32_t kAesCardNoSaveDescAddress = 0x00086C84U;
inline constexpr std::size_t kAesCardSaveHeaderStringOffset = 0x086CDEU;
inline constexpr std::size_t kAesCardSaveHeaderStringSize = 22U;

inline constexpr std::uint32_t kAesCardSubActorInitAddress = 0x00086C9CU;
inline constexpr std::uint32_t kAesCardSubActorTickAddress = 0x00086CC6U;
inline constexpr std::uint32_t kAesCardBootSpawnTableAddress = 0x00086E8CU;
inline constexpr std::uint32_t kAesCardBootSceneScriptAddress = 0x00086EF0U;
inline constexpr std::uint32_t kAesStageSelectCommitCallee = 0x0008F042U;
inline constexpr std::uint32_t kBiosCardCallee = 0x00C00468U;
inline constexpr std::uint32_t kBiosCardErrorCallee = 0x00C0046EU;

inline constexpr std::uint32_t kBiosCardModeAddress = 0x10FDC2U;
inline constexpr std::uint32_t kBiosCardCommandAddress = 0x10FDC4U;
inline constexpr std::uint32_t kBiosCardAnswerAddress = 0x10FDC6U;
inline constexpr std::uint32_t kBiosCardStartPtrAddress = 0x10FDC8U;
inline constexpr std::uint32_t kBiosCardSizeAddress = 0x10FDCCU;
inline constexpr std::uint32_t kBiosCardFcbAddress = 0x10FDCEU;
inline constexpr std::uint32_t kBiosCardSubAddress = 0x10FDD0U;

inline constexpr std::uint32_t kAesCardSaveBufferAddress = 0x10C248U;
inline constexpr std::uint32_t kAesCardLoadedFlagAddress = 0x10C25CU;
inline constexpr std::uint32_t kAesCardUnlockedStageAddress = 0x10C25DU;
inline constexpr std::uint32_t kAesCardChecksumAddress = 0x10C266U;
inline constexpr std::uint16_t kAesCardSaveFcbId = 0x0241U;
inline constexpr std::uint16_t kAesCardSaveByteSize = 0x0020U;
inline constexpr std::size_t kAesCardChecksumPayloadBytes = 0x1EU;
inline constexpr std::uint16_t kAesCardChecksumAddend = 0x3C5BU;

struct AesCardMenuTickResult {
    bool valid = false;
    bool timeout_triggered = false;
    bool closed_menu = false;
    std::uint16_t remaining_timeout = 0U;
    std::uint8_t applied_mask = 0U;
};

struct AesCardIoActionResult {
    bool valid = false;
    bool bios_card_called = false;
    bool bios_card_error_called = false;
    bool bios_card_delete_called = false;
    bool checksum_matched = false;
    bool restored_defaults = false;
    bool pushed_menu = false;
    bool closed_menu = false;
    bool cursor_stepped = false;
    std::uint16_t computed_checksum = 0U;
    std::uint16_t return_d0 = 0U;
    std::uint32_t pushed_desc_address = 0U;
    MenuPushWindowResult push_result{};
};

struct AesStageSelectItemResult {
    bool valid = false;
    bool cursor_jumped = false;
    bool cursor_stepped_past_locked = false;
    bool played_move_sfx = false;
    bool dimmed_locked_draw = false;
    bool selected_stage = false;
    bool closed_menu = false;
    std::uint8_t selected_stage_index = 0U;
    std::uint32_t stage_commit_callee = 0U;
    std::uint16_t dim_vram = 0U;
    std::uint16_t dim_attr = 0U;
    FrameText dimmed_text{};
    FrameList<FixLayerClearWrite> writes{};
};

struct AesCardSubActorResult {
    bool valid = false;
    bool notified_parent = false;
    MenuPushWindowResult root_menu{};
    MenuFrameTickResult menu_tick{};
    std::uint32_t next_handler_address = 0U;
};

struct AesCardSceneInitResult {
    bool valid = false;
    bool bios_card_called = false;
    bool exited_immediately = false;
    bool spawned_menu_actor = false;
    std::uint32_t actor_table_callee = 0U;
    std::uint32_t actor_table_address = 0U;
    std::uint32_t scene_script_callee = 0U;
    std::uint32_t scene_script_address = 0U;
    PaletteRgbFadeStartResult fade{};
    std::uint32_t spawned_child_address = 0U;
    std::uint32_t child_desc_address = 0U;
};

// P1 0x0868E0..0x08693D: decrement card menu timeout, close on flag[+0x76], and update P1/P2 input mask.
AesCardMenuTickResult tick_aes_card_menu_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x08693E..0x086967: handle Memory Card "NO" item (event 6 sets timeout 0x1E, event 3 sets +0x76 and closes).
AesCardIoActionResult handle_aes_card_item_no_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::uint16_t event_d0,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x086968..0x086A11: handle "DATA LOAD ? -> YES" (BIOS card read, checksum validation, defaults/result dialog).
AesCardIoActionResult handle_aes_card_load_yes_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6,
    std::uint16_t event_d0,
    std::optional<std::uint8_t> simulated_card_answer = std::nullopt,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x086A42..0x086A89: push Stage Select menu if unlocked_stage != 0 on event 3/4, else close card dialog.
AesCardIoActionResult handle_aes_stage_select_trigger_or_no_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6,
    std::uint16_t event_d0,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x086ADA..0x086B7B: handle Stage Select mission row (cursor clamp, skip/dim locked missions, commit stage).
AesStageSelectItemResult handle_aes_stage_select_item_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6,
    std::uint16_t event_d0,
    std::uint8_t bios_d00046 = 0U);

// P1 0x086BAC..0x086C6B: handle "DATA SAVE ? -> YES" (checksum update, BIOS delete/save, OK/NO SAVE dialog).
AesCardIoActionResult handle_aes_card_save_yes_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6,
    std::uint16_t event_d0,
    std::optional<std::uint8_t> simulated_card_answer = std::nullopt,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x086C9C..0x086CC5: initialize Memory Card menu sub-actor from +0x6C/+0x70/+0x72 and push root window.
AesCardSubActorResult init_aes_card_sub_actor_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6) noexcept;

// P1 0x086CC6..0x086CDD: tick Memory Card menu sub-actor and write parent[+0x5E] = 0xFF when menu finishes.
AesCardSubActorResult tick_aes_card_sub_actor_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6) noexcept;

// P1 0x086CF4..0x086D15: compute 16-bit signed-add/rotate-not-plus-0x3C5B checksum over 0x10C248..0x10C265.
std::uint16_t compute_aes_card_checksum_in_work_ram(
    const CartridgeRam& ram) noexcept;

// P1 0x086D16..0x086D3F: populate "METAL SLUG 2        " default save buffer and write checksum at 0x10C266.
std::optional<std::uint16_t> init_aes_card_default_save_buffer_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom) noexcept;

// P1 0x086D40..0x086DC1: boot-time Memory Card check (0x086D40) spawning DATA LOAD ? sub-actor if card data exists.
AesCardSceneInitResult init_aes_card_boot_load_scene_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6,
    std::optional<std::uint8_t> simulated_card_answer = std::nullopt,
    std::optional<std::uint16_t> simulated_card_sub = std::nullopt) noexcept;

// P1 0x086DC2..0x086E1D: post-game Memory Card check (0x086DC2) spawning DATA SAVE ? sub-actor unless card error 0x80.
AesCardSceneInitResult init_aes_card_post_game_save_scene_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::optional<std::uint8_t> simulated_card_answer = std::nullopt) noexcept;

// Slice AN (P1 0x086E1E..0x087301):
// AES Card Player Stats Reset/Accumulate/Read, MVS US Caution Screen Actor, and MVS Backup SRAM Save.
inline constexpr std::size_t kAesCardBootSceneTablesOffset = 0x086E1EU;
inline constexpr std::size_t kAesCardBootSceneTablesSize = 438U;
inline constexpr std::size_t kMvsCautionFixBlockTableOffset = 0x0870D2U;
inline constexpr std::size_t kMvsCautionFixBlockTableSize = 38U;
inline constexpr std::uint32_t kMvsCautionActorInitAddress = 0x000870F8U;
inline constexpr std::uint32_t kMvsCautionActorDrawAddress = 0x00087126U;
inline constexpr std::uint32_t kMvsCautionActorWaitAddress = 0x000871E4U;
inline constexpr std::uint32_t kMvsCautionActorFadeOutInitAddress = 0x000871F4U;
inline constexpr std::uint32_t kMvsCautionActorFadeOutTickAddress = 0x0008720EU;
inline constexpr std::uint32_t kMvsCautionClearFixCallee = 0x0008E598U;
inline constexpr std::uint32_t kMvsCautionDestroyCallee = 0x000023B0U;
inline constexpr std::uint32_t kMvsCautionPaletteTableRomAddress = 0x00079054U;
inline constexpr std::uint32_t kBiosMvsSaveHeaderCopySourceAddress = 0x0010FD84U;
inline constexpr std::uint32_t kAesCardPlayerResetBitsAddress = 0x0010C25CU;
inline constexpr std::uint32_t kAesCardUnlockedStageByteAddress = 0x0010C25DU;
inline constexpr std::uint32_t kAesCardPlayer1StageSumAddress = 0x0010C25EU;
inline constexpr std::uint32_t kAesCardPlayer1AltSumAddress = 0x0010C262U;
inline constexpr std::uint32_t kAesCardPlayer1StageTempCounterAddress = 0x0010C268U;
inline constexpr std::uint32_t kAesCardCurrentStageWordAddress = 0x0010C31EU;
inline constexpr std::uint32_t kAesCardPlayer1AltIncrementAddress = 0x00105BDAU;
inline constexpr std::uint32_t kAesCardPlayer2AltIncrementAddress = 0x00105BDEU;
inline constexpr std::uint16_t kAesCardStatClampMax = 1000U;
inline constexpr std::uint32_t kMvsBackupSramBaseAddress = 0x00D00000U;
inline constexpr std::size_t kMvsBackupSramMinSize = 0x10000U;
inline constexpr std::size_t kMvsBackupSramBusyFlagOffset = 0x0100U;
inline constexpr std::size_t kMvsBackupSramSlotIndexOffset = 0x0108U;
inline constexpr std::size_t kMvsBackupSramSlotTableOffset = 0x0124U;
inline constexpr std::size_t kMvsBackupSramHeaderTableOffset = 0x0220U;
inline constexpr std::size_t kMvsBackupSramDataBaseOffset = 0x0320U;
inline constexpr std::size_t kRomBackupRamSourcePtrOffset = 0x010EU;
inline constexpr std::size_t kRomBackupRamSizeWordOffset = 0x0112U;
inline constexpr std::uint32_t kMvsBackupSramBusyWaitIterations = 0x00030D41U;

struct AesCardPlayerStats {
    std::uint16_t stage_sum_d1 = 0U;
    std::uint16_t alt_sum_d2 = 0U;
};

struct MvsCautionGateResult {
    bool valid = false;
    bool spawned = false;
    std::uint32_t spawned_child_address = 0U;
    std::uint8_t actor_flag_5e = 0U;
};

struct MvsCautionActorStepResult {
    bool valid = false;
    std::uint32_t next_handler = 0U;
    std::uint16_t timer_6c = 0U;
    std::uint32_t clear_fix_callee = 0U;
    std::uint32_t destroy_callee = 0U;
    std::uint16_t freed_palette_slots = 0U;
    std::uint16_t loaded_palette_entries = 0U;
    PaletteRgbFadeStartResult fade{};
    FrameList<FixRectFillPlan> border_fills;
    FrameList<FixTileBlockPlan> text_blocks;
    bool fell_through_to_wait = false;
    bool fell_through_to_fade_out = false;
    bool exited = false;
};

struct MvsBackupSramCopyResult {
    bool valid = false;
    std::uint8_t slot_index = 0U;
    std::uint32_t slot_entry_a2_address = 0U;
    std::uint16_t slot_word = 0U;
    std::uint32_t src_work_ram_address = 0U;
    std::uint32_t dst_sram_address = 0U;
    std::uint32_t bytes_copied = 0U;
    std::uint32_t watchdog_kicks = 0U;
    bool unlocked_sram = false;
};

struct MvsBackupSramSaveAllResult {
    bool valid = false;
    bool mvs_active = false;
    MvsBackupSramCopyResult first_copy{};
    MvsBackupSramCopyResult second_copy{};
    std::uint32_t header_dst_sram_address = 0U;
    std::uint8_t cleared_slot_entries = 0U;
    std::uint32_t busy_wait_iterations = 0U;
    bool locked_sram = false;
    std::uint16_t final_flag_d00100 = 0U;
};

// P1 0x086FD4..0x086FFD: reset per-player card stats and clear bit (p&1)*2 of 0x10C25C (and alt_sum if previously clear).
void reset_aes_card_player_stats_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t player_index_d0) noexcept;

// P1 0x086FFE..0x08700D: increment per-player stage counter at 0x10C268 + (player&1)*2.
std::uint16_t increment_aes_card_player_stage_counter_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t player_index_d0) noexcept;

// P1 0x08700E..0x08708D: commit stage clear unlock max and accumulate per-player sums clamped to 1000 (0x03E8).
void commit_aes_card_stage_clear_stats_in_work_ram(
    CartridgeRam& ram) noexcept;

// P1 0x08708E..0x0870A1: read per-player (stage_sum, alt_sum) words from 0x10C25E/0x10C262.
AesCardPlayerStats read_aes_card_player_stats_in_work_ram(
    const CartridgeRam& ram,
    std::uint16_t player_index_d0) noexcept;

// P1 0x0870A2..0x0870D1: gate US MVS caution scene actor (0x10FD82 != 0 && 0x10FD83 == 1), setting actor+0x5E via scc.
MvsCautionGateResult gate_mvs_caution_scene_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x0870F8..0x087125: initialize US MVS caution actor (clear fix plan, free pinned pals, load 0x079054, black fade).
MvsCautionActorStepResult init_mvs_caution_actor_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6) noexcept;

// P1 0x087126..0x0871E3: plan 8 caution box borders + 6 P1 0x0870D2 text blocks, start fade-in, fall through to wait.
MvsCautionActorStepResult draw_and_fade_in_mvs_caution_actor_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6);

// P1 0x0871E4..0x0871F3: decrement wait timer +0x6C and fall through into fade-out init on underflow.
MvsCautionActorStepResult tick_mvs_caution_wait_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x0871F4..0x08720D: start 15-step fade to black, set +0x6C = 0x14, fall through to fade-out tick.
MvsCautionActorStepResult init_mvs_caution_fade_out_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x08720E..0x08723B: decrement fade-out timer +0x6C; on underflow wake parent[+0x5E]=0xFF, clear fix, fade 0, destroy.
MvsCautionActorStepResult tick_mvs_caution_fade_out_and_exit_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x0872EE..0x0872F7: clear MVS backup SRAM flag word at $D00100.
bool clear_mvs_backup_sram_flag(
    std::span<std::uint8_t> backup_sram) noexcept;

// P1 0x0872F8..0x087301: set MVS backup SRAM flag word at $D00100 = 1.
bool set_mvs_backup_sram_flag(
    std::span<std::uint8_t> backup_sram) noexcept;

// P1 0x0872A8..0x0872ED: copy ROM 0x10E..0x113 work RAM backup block into MVS SRAM $D00320 + ror.w #4(slot_word).
MvsBackupSramCopyResult copy_mvs_backup_sram_slot_block(
    const CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<std::uint8_t> backup_sram) noexcept;

// P1 0x08723C..0x0872A7: full MVS backup SRAM save (clear $D00100, save block, copy header, clear 0xFFFF tail slots, wait, set $D00100=1, re-save, lock).
MvsBackupSramSaveAllResult save_all_mvs_backup_sram(
    const CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<std::uint8_t> backup_sram) noexcept;

// Slice AO (P1 0x087302..0x087AE9):
// Double-Buffered Slanted Ladder Tables / Climb Tracking / Actor, and Vehicle Pitch Hitbox / State / Physics Helpers.
inline constexpr std::uint32_t kLadderBuffer0Address = 0x0010C26CU;
inline constexpr std::uint32_t kLadderBuffer1Address = 0x0010C2BEU;
inline constexpr std::uint16_t kLadderTableMaxBytes = 0x0050U;
inline constexpr std::uint16_t kLadderEntryByteSize = 10U;
inline constexpr std::uint32_t kLadderTableCountOffset = 0x0050U;
inline constexpr std::uint32_t kLadderFrameParityAddress = 0x0010000FU;
inline constexpr std::uint32_t kLadderIdCounterAddress = 0x0010C310U;
inline constexpr std::uint32_t kLadderStageRefBaseAddress = 0x0010E76AU;
inline constexpr std::uint32_t kLadderStageCurXAddress = 0x0010E77EU;
inline constexpr std::uint32_t kLadderStageCurYAddress = 0x0010E782U;
inline constexpr std::uint32_t kLadderStagePrevXAddress = 0x0010E786U;
inline constexpr std::uint32_t kLadderActorAttachedInitAddress = 0x00087588U;
inline constexpr std::uint32_t kLadderActorStandaloneInitAddress = 0x00087592U;
inline constexpr std::uint32_t kLadderActorTickAddress = 0x000875B2U;
inline constexpr std::uint32_t kLadderCollisionMissingCallee = 0x00099D0EU;
inline constexpr std::uint32_t kLadderCollisionClimbCallee = 0x00099D6AU;
inline constexpr std::uint32_t kLadderActorMarkFlagCallee = 0x00090670U;
inline constexpr std::size_t kVehiclePitchHitboxAndPtrTablesOffset = 0x08761CU;
inline constexpr std::size_t kVehiclePitchHitboxAndPtrTablesSize = 816U;
inline constexpr std::uint32_t kVehiclePitchPtrTableGroundLowAddress = 0x00087880U;
inline constexpr std::uint32_t kVehiclePitchPtrTableGroundHighAddress = 0x000878C4U;
inline constexpr std::uint32_t kVehiclePitchPtrTableAirborneAddress = 0x00087908U;
inline constexpr std::uint32_t kVehicleAnimVmTailCallee = 0x00002A4EU;
inline constexpr std::uint32_t kVehicleAirborneGravityTargetY = 0xFFDC7200U;
inline constexpr std::uint32_t kVehiclePitchPhysicsAGroundCallee = 0x0009A474U;
inline constexpr std::uint32_t kVehiclePitchPhysicsAAirCallee = 0x0009A446U;
inline constexpr std::uint32_t kVehiclePitchPhysicsBGroundCallee = 0x0009A488U;
inline constexpr std::uint32_t kVehiclePitchPhysicsBAirCallee = 0x0009A45AU;

struct LadderTableAppendResult {
    bool valid = false;
    bool appended = false;
    std::uint32_t entry_address = 0U;
    std::uint16_t new_byte_count = 0U;
    std::uint32_t stage_x = 0U;
    std::uint32_t stage_y = 0U;
};

struct LadderNearestResult {
    bool valid = false;
    bool found = false;
    std::uint32_t min_dist_d5 = 0xFFFFFFFFU;
    std::uint32_t nearest_x_d6 = 0xFFFFFFFFU;
    std::uint32_t entry_address_a1 = 0U;
};

struct LadderQueryResult {
    bool valid = false;
    bool matched = false;
    std::int32_t id_or_neg_d0 = -1;
    std::uint8_t half_d1 = 0U;
    std::uint32_t entry_address_a1 = 0U;
    std::uint32_t min_dist_d5 = 0xFFFFFFFFU;
    std::uint32_t nearest_x_d6 = 0xFFFFFFFFU;
};

struct LadderClimbTrackResult {
    bool valid = false;
    bool found = false;
    std::uint32_t entry_address = 0U;
    std::uint32_t collision_callee = 0U;
    std::uint32_t computed_snap_dx_d2 = 0U;
    std::uint16_t remaining_height_d0 = 0x8000U;
};

struct LadderSpawnResult {
    bool valid = false;
    bool spawned = false;
    std::uint32_t child_address = 0U;
    std::uint16_t height_6c = 0U;
};

struct LadderActorStepResult {
    bool valid = false;
    bool despawned = false;
    std::uint32_t despawn_callee = 0U;
    std::uint32_t next_handler = 0U;
    std::uint8_t assigned_id_6e = 0U;
    std::uint32_t write_table_address = 0U;
    bool appended = false;
    std::uint32_t resume_actor_a6 = 0U;   // after a despawn: the yield's next actor
};

struct VehiclePitchStateUpdateResult {
    bool valid = false;
    std::uint32_t selected_table_a0 = 0U;
    std::uint32_t hitbox_ptr_50 = 0U;
    std::uint8_t moving_flag_76 = 0U;
    std::uint8_t pitch_index_72 = 0U;
    std::uint8_t tilt_bucket_73 = 0U;
    std::uint8_t cardinal_flag_74 = 0U;
    std::uint32_t tail_callee = kVehicleAnimVmTailCallee;
};

struct VehiclePitchPhysicsStepResult {
    bool valid = false;
    bool grounded = false;
    std::uint32_t context_a0 = 0U;
    std::uint32_t physics_callee = 0U;
    std::uint32_t velocity_x_30 = 0U;
    std::uint32_t velocity_y_34 = 0U;
    std::uint16_t pitch_82 = 0U;
};

// P1 0x087302..0x08734D: append stage-relative 10-byte slanted ladder entry to table (max 0x50 bytes = 8 entries).
LadderTableAppendResult append_ladder_table_entry_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t table_a0,
    std::uint32_t actor_a6,
    std::uint8_t height_d7,
    std::uint8_t id_d6) noexcept;

// P1 0x08734E..0x08739F: find nearest slanted ladder entry in table along vertical Y band (x - ((y - entry.y) >> 3)).
LadderNearestResult find_nearest_ladder_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t table_a0,
    std::uint32_t stage_x_d0,
    std::uint32_t stage_y_d1) noexcept;

// P1 0x0873A0..0x0873C7: linear search of 10-byte ladder table entries matching byte[+9] == id_d0.
std::uint32_t find_ladder_by_id_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t table_a0,
    std::uint8_t id_d0) noexcept;

// P1 0x0873C8..0x0873D9: clear byte-count words (+0x50) of both ladder double-buffers (0x10C26C, 0x10C2BE).
void clear_all_ladder_tables_in_work_ram(
    CartridgeRam& ram) noexcept;

// P1 0x0873DA..0x0873F1: clear current frame write ladder buffer (+0x50 = 0) selected by bit 0 of 0x10000F.
std::uint32_t clear_ladder_write_buffer_in_work_ram(
    CartridgeRam& ram) noexcept;

// P1 0x0873F2..0x08747D: test whether actor crossed nearest active ladder since previous frame (returns ID & half 1/2).
LadderQueryResult check_actor_ladder_crossing_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x08747E..0x0874D7: find nearest active ladder for actor when low16(min_dist_d5) >= 0 (returns ID & half 1/2).
LadderQueryResult check_actor_ladder_nearest_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x0874D8..0x08755D: run 0x003094 followup, lookup ladder by ID, rebase/snap vx to slant, handoff 0x099D6A/0x099D0E.
LadderClimbTrackResult track_actor_ladder_climb_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::uint8_t ladder_id_d0) noexcept;

// P1 0x08755E..0x087587: spawn attached ladder child actor (0x087588, priority 0x1D), store +0x6C height, init motion at +0x28.
LadderSpawnResult spawn_attached_ladder_actor_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::int16_t offset_x_d0,
    std::int16_t offset_y_d1,
    std::uint16_t height_d2) noexcept;

// P1 0x087588..0x0875B1: initialize attached (0x087588) or standalone (0x087592) ladder actor and fall through to tick.
LadderActorStepResult init_ladder_actor_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    bool attached) noexcept;

// P1 0x0875B2..0x08761B: tick ladder actor (refresh motion, check offscreen/parent despawn 0x0023B0, append to write table).
LadderActorStepResult tick_ladder_actor_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x08794C..0x08795D: store table[actor+0x72] u32 pointer into actor+0x6E.
std::optional<std::uint32_t> select_vehicle_ptr_by_pitch_index_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6,
    std::uint32_t table_rom_a0) noexcept;

// P1 0x08795E..0x08796F: store table[actor+0x73] u32 pointer into actor+0x6E.
std::optional<std::uint32_t> select_vehicle_ptr_by_tilt_bucket_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6,
    std::uint32_t table_rom_a0) noexcept;

// P1 0x087970..0x087A71: update vehicle hitbox table (+0x50), moving flag (+0x76), pitch (+0x72/+0x73/+0x74), tail 0x002A4E.
VehiclePitchStateUpdateResult update_vehicle_pitch_state_and_anim_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6) noexcept;

// P1 0x087A72..0x087AAD: step airborne gravity/velocity (if bit 6 of +0x13 clear) and dispatch 0x09A474/0x09A446 -> +0x82.
VehiclePitchPhysicsStepResult step_vehicle_pitch_physics_a_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::optional<std::uint16_t> simulated_pitch_d0 = std::nullopt) noexcept;

// P1 0x087AAE..0x087AE9: step airborne gravity/velocity (if bit 6 of +0x13 clear) and dispatch 0x09A488/0x09A45A -> +0x82.
VehiclePitchPhysicsStepResult step_vehicle_pitch_physics_b_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::optional<std::uint16_t> simulated_pitch_d0 = std::nullopt) noexcept;

// P1 0x09A446..0x09ABAD: the vehicle's terrain physics on work RAM. `record_a0` is the attached record made by 0x09A322
// (wheels +0x72 and +0x7A, their surfaces +0x82/+0x84 and contacts +0x90/+0x91, hull angle +0x6C and turn +0x6E).
// `grounded` picks 0x09A474/0x09A488 (drive with +0x60) over 0x09A446/0x09A45A (fall with +0x30/+0x34); `bounded` the
// entries with player bounds and the interaction scan 0x07844E. Returns the hull angle (D0). nullopt where the
// original would fail as well (see motion.h, place_child_by_terrain_sweep_in_work_ram).
std::optional<std::uint16_t> run_vehicle_terrain_physics_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint32_t a6, std::uint32_t record_a0,
    bool grounded, bool bounded) noexcept;
// P1 0x087A72 (bounded) / 0x087AAE: gravity in the air, then the physics above; stores the hull angle in +0x82.
bool step_vehicle_terrain_physics_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1,
    std::span<const std::uint8_t> p2, std::uint32_t a6, bool bounded) noexcept;

// Slice AP (P1 0x07810E..0x07844D + P1 0x0785CA..0x0786AB):
// Combat Smart-Bomb / Freeze / Hurtbox Pool Registration, Debug Hitbox Overlay, Interaction Registry, and Spatial Density Grid.
inline constexpr std::uint32_t kCombatPoolToggleAddress = 0x00105CD8U;
inline constexpr std::uint32_t kCombatPool0BaseAddress = 0x00105CDAU;
inline constexpr std::uint32_t kCombatPool1BaseAddress = 0x00106030U;
inline constexpr std::uint32_t kCombatPoolByteSize = 0x0356U;
inline constexpr std::uint32_t kCombatPoolCursorOffset = 0x0300U;
inline constexpr std::uint32_t kCombatPoolList0HeadOffset = 0x0302U;
inline constexpr std::uint32_t kCombatPoolList1HeadOffset = 0x0304U;
inline constexpr std::uint32_t kCombatPoolMask0Offset = 0x0306U;
inline constexpr std::uint32_t kCombatPoolMask1Offset = 0x032EU;
inline constexpr std::uint32_t kCombatInteractionRegistryBaseAddress = 0x00106386U;
inline constexpr std::uint8_t kCombatInteractionRegistrySlotCount = 16U;
inline constexpr std::uint32_t kCombatSmartBombActiveFlagAddress = 0x0010640CU;
inline constexpr std::uint32_t kCombatSmartBombRequestFlagAddress = 0x0010640DU;
inline constexpr std::uint32_t kCombatFreezeActiveFlagAddress = 0x0010640EU;
inline constexpr std::uint32_t kCombatFreezeRequestFlagAddress = 0x0010640FU;
inline constexpr std::uint32_t kSpatialDensityGridBaseAddress = 0x00106410U;
inline constexpr std::uint32_t kCombatMaskScratchRowMaskAddress = 0x00106514U;
inline constexpr std::uint32_t kCombatMaskScratchColByteOffAddress = 0x00106516U;
inline constexpr std::uint32_t kCombatMaskScratchColSpanAddress = 0x00106518U;
inline constexpr std::uint32_t kCombatDebugDipByte0Address = 0x0010F000U;
inline constexpr std::uint32_t kCombatDebugDipByte1Address = 0x0010F001U;
inline constexpr std::uint32_t kCombatP1InputEdgeByteAddress = 0x0010651FU;
inline constexpr std::uint32_t kCombatP2InputEdgeByteAddress = 0x00106525U;
inline constexpr std::uint32_t kCombatDebugCornerMeta0Address = 0x0015D2E8U;
inline constexpr std::uint32_t kCombatDebugCornerMeta1Address = 0x0015D31AU;
inline constexpr std::uint32_t kCombatDebugCornerMeta2Address = 0x0015D34CU;
inline constexpr std::uint32_t kCombatDebugCornerSubmitCallee = 0x0007A87EU;

struct CombatDebugCornerSpriteCall {
    std::uint32_t metasprite_a0 = 0U;
    std::uint32_t packed_xy_d0 = 0U;
    std::uint32_t attr_d1 = 0U;
    std::uint32_t callee = kCombatDebugCornerSubmitCallee;
};

struct CombatDebugHitboxCornersPlan {
    bool valid = false;
    std::array<CombatDebugCornerSpriteCall, 2> calls{};
};

struct CombatHurtboxRegisterResult {
    bool valid = false;
    bool trapped = false;
    bool killed_by_smart_bomb = false;
    bool hit_flag_carry = false;
    // D0's low word when the box list ends (0x078304 then replaces its low byte with +0x58); none: D0 as it came in.
    // Some callers go on with that word.
    std::optional<std::uint16_t> exit_d0{};
    std::uint32_t pool_base_address = 0U;
    std::uint16_t boxes_processed = 0U;
    std::uint16_t slots_allocated = 0U;
    FrameList<CombatDebugHitboxCornersPlan> debug_corner_plans;
};

struct InteractionRegistryRegisterResult {
    bool valid = false;
    bool trapped = false;
    bool cleared = false;
    bool registered = false;
    std::uint8_t slot_index_69 = 0xFFU;
    std::uint32_t slot_address = 0U;
};

struct SpatialDensitySplatResult {
    bool valid = false;
    bool splatted = false;
    std::uint32_t center_cell_address = 0U;
    std::uint16_t center_value = 0U;
};

// P1 0x07810E..0x07815F: smart-bomb / debug DIP kill check (unless desc_type_byte == 1), clearing +0x4E & setting +0x14 bit 7, +0x58 = 6.
bool check_combat_smart_bomb_kill_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::uint8_t desc_type_byte) noexcept;

// P1 0x078160..0x078167: write 0xFF to combat smart-bomb request flag at 0x10640D.
void request_combat_smart_bomb_in_work_ram(
    CartridgeRam& ram) noexcept;

// P1 0x078168..0x07816F: write 0xFF to combat freeze request flag at 0x10640F.
void request_combat_freeze_in_work_ram(
    CartridgeRam& ram) noexcept;

// P1 0x078170..0x07817D: return true (C=1) when combat freeze active flag at 0x10640E is nonzero.
bool is_combat_freeze_active_in_work_ram(
    const CartridgeRam& ram) noexcept;

// P1 0x07817E..0x078185: set bit 7 of actor+0x5B.
bool mark_combat_actor_hit_flag_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x07831C..0x07832F: OR scratch row mask (0x106514) across (0x106518 + 1) words starting at bitmask_a1 + 0x106516.
bool or_combat_spatial_bitmask_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t bitmask_a1) noexcept;

// P1 0x078330..0x0783F3: plan two debug hitbox corner metasprite calls (style 0=attack, 1=hurtbox, 2=push) via 0x07A87E.
CombatDebugHitboxCornersPlan plan_combat_debug_hitbox_corners_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::int16_t box_x,
    std::int16_t box_y,
    std::int16_t box_w,
    std::int16_t box_h,
    std::uint8_t style_index) noexcept;

// P1 0x078186..0x07831B: register actor+0x50 hurtbox descriptor into active double-buffered combat pool, bitmasks, and debug corner overlay.
CombatHurtboxRegisterResult register_combat_actor_hurtboxes_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6);

// P1 0x0783F4..0x07844D: allocate or update 16-slot interaction registry entry at 0x106386 (or clear +0x69=0xFF if descriptor==0).
InteractionRegistryRegisterResult register_interaction_registry_actor_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::uint32_t descriptor_a0) noexcept;

// P1 0x0785CA..0x078677: splat actor position into 16x8 16-bit spatial density grid at 0x106410 using clipped 3x3 kernel (0x100/0xC0/0x80).
SpatialDensitySplatResult splat_actor_into_spatial_density_grid_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x078678..0x0786AB: sample 16-bit spatial density grid cell for screen-space (x_d0, y_d1) or 0 if out of range.
std::uint16_t sample_spatial_density_grid_in_work_ram(
    const CartridgeRam& ram,
    std::uint16_t x_d0,
    std::uint16_t y_d1) noexcept;

// Slice AQ (P1 0x077AA4..0x07810D):
// Combat System Init, Frame Tick / Pool Pruning, Spatial Density Decay, Spatial Bitmask Query, and Attack Dispatch / Damage Engine.
inline constexpr std::size_t kCombatDamageCompatibilityMatrixOffset = 0x00077AA4U;
inline constexpr std::size_t kCombatDamageCompatibilityMatrixSize = 120U;
inline constexpr std::size_t kCombatDamageCompatibilityRowStride = 20U;
inline constexpr std::uint32_t kCombatMaxHpTargetPtrAddress = 0x00106406U;
inline constexpr std::uint32_t kCombatMaxHpTargetValueAddress = 0x0010640AU;
inline constexpr std::uint32_t kSpatialDensityGridEndAddress = 0x00106510U;
inline constexpr std::uint32_t kSpatialDensityDecayCursorAddress = 0x00106510U;
inline constexpr std::uint32_t kCombatHitMaxClassAddress = 0x0010651AU;
inline constexpr std::uint32_t kCombatScoreAwardTableBaseAddress = 0x000F76ECU;
inline constexpr std::uint32_t kCombatScoreAwardCallee = 0x000CBA18U;

struct CombatFrameTickResult {
    bool valid = false;
    std::uint32_t next_density_cursor = 0U;
    std::uint32_t cleared_write_pool = 0U;
    std::uint32_t pruned_read_pool = 0U;
    std::uint16_t read_pool_pruned_slots = 0U;
    std::uint16_t registry_pruned_slots = 0U;
};

struct CombatScoreAwardHandoff {
    std::uint32_t target_actor_a2 = 0U;
    std::uint32_t score_entry_a0 = 0U;
    std::uint8_t attacker_owner_d0 = 0U;
    std::uint32_t callee = kCombatScoreAwardCallee;
};

struct CombatAttackHitResult {
    bool valid = false;
    bool reached_damage = false;    // got past the early returns (the damage path may call 0x2E053E, which changes D2/D3)
    // Low bytes 0x2E053E leaves in D2 / D3 when the damage path takes the hit direction (0x077F04): D2.b = 0x80 for a
    // negative dx, D3.b = 0xFF when exactly one of dx / dy is negative; their upper bytes are untouched.
    std::optional<std::array<std::uint8_t, 2>> atan_d2_d3_low;
    bool killed = false;
    std::int8_t outcome_d7 = 0;
    std::uint16_t applied_damage_d5 = 0U;
    std::uint32_t target_actor = 0U;
    std::optional<CombatScoreAwardHandoff> score_handoff;
};

struct CombatAttackDispatchResult {
    bool valid = false;
    bool clipped_out = false;
    bool trapped = false;
    std::uint16_t max_hit_class_d0 = 0U;
    std::uint32_t max_hp_target_a0 = 0U;
    std::uint16_t hits_count = 0U;
    std::uint16_t kills_count = 0U;
    std::uint16_t density_splats = 0U;
    std::optional<CombatDebugHitboxCornersPlan> debug_corner_plan;
    FrameList<CombatScoreAwardHandoff> score_handoffs;
    // D2/D3 as 0x077F98 leaves them (later code such as the water query 0x098770 reads them): the box words loaded
    // by movem.w, the span arithmetic of 0x077F98 / 0x077CC0 and the paired column scan. Unknown after a hit that
    // reached the damage path.
    std::optional<std::uint32_t> exit_d2;
    std::optional<std::uint32_t> exit_d3;
    // All of D0 after a call that hit nothing: the box's left edge was loaded with movem.w, and its sign stays in the upper word
    // unless the edge is cut at the left of the screen. The rocket 0x04D334 goes on calculating with it, though its own box
    // 0x04D170 starts at 0, which leaves zero.
    std::uint32_t miss_d0 = 0U;
};

// P1 0x0CBA62..0x0CBAA5: add the 4-byte BCD value to the score of each player in mask D0 (bit 0: 0x10E86E, bit 1:
// 0x10E878); a carry out saturates the score to 999999xx.
void add_player_score_bcd_in_work_ram(CartridgeRam& ram, std::array<std::uint8_t, 4> value, std::uint16_t mask_d0) noexcept;

// P1 0x092486..0x09253D: give player D0 the weapon D1 (0..4). nullopt for a trap (D0 >= 2, D1 >= 5) or a failed
// sound request; false (carry clear) when the player is inactive or +0x91 = 3; true once granted.
std::optional<bool> grant_player_weapon_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::uint16_t player_d0, std::uint16_t weapon_d1, std::uint8_t bios_d00046) noexcept;

// P1 0x05D182..0x05D51D: an item descriptor's pickup callback (+0x10) for collector D0 (0, 1, or 2 for +0x78):
// the weapon crates 0x05D182..0x05D19A (0x092486) and food / points 0x05D368 (0x0926F2), with the score popup
// 0x05D402 (0x05EA52), score add 0x05D3BC (0x0CBA62), 0x05D3E6 and the pickup timestamp 0x05D3A0.
bool run_item_pickup_callback_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6, std::uint32_t callback, std::uint16_t collector_d0, std::uint8_t bios_d00046) noexcept;

// P1 0x0CBA18..0x0CBA61: award the 4-digit BCD score at entry_a0 (P1, normally 0xF76EC + 2 * attack type) to the
// players in owner bits 0/1 (scores 0x10E86E / 0x10E878, 8 BCD digits); a carry out saturates to 999999xx.
bool apply_combat_score_award_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::uint32_t entry_a0, std::uint8_t owner_d0) noexcept;
// Apply every score handoff a combat dispatch recorded, in order.
bool apply_combat_score_handoffs_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    const CombatAttackDispatchResult& combat) noexcept;

// P1 0x077B1C..0x077B45: reset actor combat fields (+0x4E/+0x50/+0x54/+0x58/+0x5C/+0x5B/+0x5A=0xFF/+0x69=0xFF).
bool reset_combat_actor_fields_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a0) noexcept;

// P1 0x077B46..0x077BA7: initialize combat flags, 16-slot registry, both hurtbox pools, and 256-byte spatial density grid.
void init_combat_system_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x077BA8..0x077CBF: decay 16 spatial density words, latch smart-bomb/freeze flags, swap pools, and prune stale slots.
CombatFrameTickResult tick_combat_system_frame_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x077CC0..0x077D93: test actor-relative box against 20-word screen-space spatial bitmask at bitmask_a2.
bool test_combat_box_against_spatial_bitmask_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::int16_t box_x,
    std::int16_t box_y,
    std::int16_t box_w,
    std::int16_t box_h,
    std::uint32_t bitmask_a2) noexcept;

// P1 0x077D94..0x077F97: test hurtbox overlap, compatibility matrix, damage multiplier, hit direction, HP/kill & score handoff.
CombatAttackHitResult apply_combat_attack_to_hurtbox_slot_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_atan_tables_or_rom,
    std::uint32_t attacker_a6,
    std::uint32_t attack_box_rom_a0,
    std::uint32_t sub_desc_rom_a3,
    std::uint32_t pool_slot_a2) noexcept;

// P1 0x077F98..0x07810D: debug box overlay, screen clip, bitmask pre-filter, list walk, and spatial density splat on list-1 kill.
CombatAttackDispatchResult dispatch_combat_actor_attack_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_atan_tables_or_rom,
    std::uint32_t attacker_a6,
    std::uint32_t attack_box_rom_a0);

// Slice AR (P1 0x077172..0x077AA3 + P2 0x1E0000..0x1E0085):
// Title Screen Logo Slam / Zoom / Sparkle Scene and P2 55-word XOR-lag-23 PRNG Work-RAM Engine.
inline constexpr std::uint32_t kP2RngTableBaseAddress = 0x00100016U;
inline constexpr std::uint32_t kP2RngCursorPtrAddress = 0x00100084U;
inline constexpr std::uint32_t kP2RngSeedCounterAddress = 0x0010F006U;
inline constexpr std::uint16_t kP2RngWordCount = 55U;
inline constexpr std::uint32_t kP2RngTableByteSize = 0x006EU;

inline constexpr std::size_t kTitleLogoInitSpriteConfigOffset = 0x00077172U;
inline constexpr std::size_t kTitleLogoPostFlashSpriteConfigOffset = 0x0007717AU;
inline constexpr std::uint32_t kTitleLogoSceneScriptAddress = 0x00077232U;
inline constexpr std::uint32_t kTitleLogoSceneScriptCallee = 0x0009B180U;
inline constexpr std::uint32_t kTitleLogoLetterFlyAnimScript = 0x000772D6U;
inline constexpr std::uint32_t kTitleLogoLetterLandedAnimScript = 0x0007732CU;
inline constexpr std::uint32_t kTitleLogoLetterGlowDrawTable = 0x00077384U;   // inside the landed script
inline constexpr std::size_t kTitleLogoLetterTargetPosTableOffset = 0x0007742CU;
inline constexpr std::size_t kTitleLogoLetterTimingTableOffset = 0x00077454U;
inline constexpr std::uint32_t kTitleLogoHoldAnimScript = 0x00077662U;
inline constexpr std::uint32_t kTitleLogoSceneInitHandler = 0x0007766CU;
inline constexpr std::uint32_t kTitleLogoSceneSpawnTickHandler = 0x00077698U;
inline constexpr std::uint32_t kTitleLogoSceneWaitLettersHandler = 0x000776E4U;
inline constexpr std::uint32_t kTitleLogoSceneFlashSetupHandler = 0x00077704U;
inline constexpr std::uint32_t kTitleLogoSceneHoldInitHandler = 0x00077736U;
inline constexpr std::uint32_t kTitleLogoSceneHoldTickHandler = 0x0007777AU;
inline constexpr std::uint32_t kTitleLogoLetterInitHandler = 0x0007779AU;
inline constexpr std::uint32_t kTitleLogoLetterFlyTickHandler = 0x000777E0U;
inline constexpr std::uint32_t kTitleLogoLetterLandedTickHandler = 0x0007792AU;
inline constexpr std::uint32_t kTitleLogoBackdropInitHandler = 0x00077932U;
inline constexpr std::uint32_t kTitleLogoBackdropTickHandler = 0x00077952U;
inline constexpr std::uint32_t kTitleLogoBackdropMetaSpriteAddress = 0x0014FCC4U;
inline constexpr std::size_t kTitleLogoSparkleAnimPtrTableOffset = 0x0007796CU;
inline constexpr std::uint32_t kTitleLogoSparkleInitHandler = 0x00077978U;
inline constexpr std::uint32_t kTitleLogoSparkleTickHandler = 0x00077A3AU;
inline constexpr std::uint32_t kTitleLogoAnimVmCallee = 0x00002A4EU;
inline constexpr std::uint32_t kTitleLogoAnimInhibitFlagAddress = 0x00105B07U;
inline constexpr std::uint8_t kTitleLogoLetterCount = 10U;
inline constexpr std::uint16_t kTitleLogoSparkleBurstCount = 32U;
inline constexpr std::uint16_t kTitleLogoLetterSlamSfx = 0x10E1U;
inline constexpr std::uint16_t kTitleLogoFinalLetterSlamSfx = 0x10E5U;

struct TitleLogoSceneWaitResult {
    bool valid = false;
    bool flash_started = false;
    std::uint32_t next_handler = 0U;
    std::optional<PaletteRgbFadeStartResult> fade_result;
};

struct TitleLogoSceneSpawnTickResult {
    bool valid = false;
    bool spawned_letter = false;
    std::uint8_t spawned_letter_index = 0U;
    std::uint32_t spawned_letter_actor = 0U;
    std::uint16_t letter_flight_frames = 0U;
    std::uint16_t next_spawn_delay = 0U;
    std::uint32_t next_handler = 0U;
    TitleLogoSceneWaitResult wait_result{};
};

struct TitleLogoSceneInitResult {
    bool valid = false;
    std::uint16_t rng_seed_used = 0U;
    LspcSpriteConfigRunResult sprite_config{};
    TitleLogoSceneSpawnTickResult first_tick{};
};

struct TitleLogoSceneFlashSetupResult {
    bool valid = false;
    ObjectFreeDescendantsResult freed_descendants{};
    LspcSpriteConfigRunResult sprite_config{};
    std::uint32_t scene_script_callee = 0U;
    std::uint32_t scene_script_a0 = 0U;
    std::uint32_t spawned_backdrop_actor = 0U;
    std::uint32_t next_handler = 0U;
};

struct TitleLogoSceneHoldTickResult {
    bool valid = false;
    bool anim_vm_called = false;
    std::uint32_t anim_vm_callee = kTitleLogoAnimVmCallee;
    bool finished = false;
    std::uint32_t notified_parent = 0U;
    std::optional<ObjectDespawnYieldPlan> despawn_yield;
};

struct TitleLogoSceneHoldInitResult {
    bool valid = false;
    ActorPaletteSlotAllocationResult palette_alloc{};
    PaletteRgbFadeStartResult fade_in{};
    TitleLogoSceneHoldTickResult first_tick{};
};

struct TitleLogoLetterInitResult {
    bool valid = false;
    ActorPaletteSlotAllocationResult palette_alloc_0{};
    ActorPaletteSlotAllocationResult palette_alloc_1{};
    PaletteSlotUpdateResult tint_update{};
    std::uint32_t next_handler = 0U;
};

struct TitleLogoLetterFlyTickResult {
    bool valid = false;
    bool landed = false;
    bool anim_vm_called = false;
    std::uint32_t anim_vm_callee = 0U;
    std::uint16_t elapsed_72 = 0U;
    std::uint16_t duration_70 = 0U;
    std::uint8_t tint_weight = 0U;
    std::uint8_t shrink_1c = 0U;
    std::uint16_t pos_x_3c = 0U;
    std::uint16_t pos_y_40 = 0U;
    std::uint16_t z_priority_1e = 0U;
    std::uint16_t sound_request = 0U;
    std::optional<SoundRequestResult> sound_result;
    std::uint16_t sparkles_spawned = 0U;
    FrameList<std::uint32_t> spawned_sparkle_actors;
    bool notified_parent = false;
    std::uint32_t next_handler = 0U;
};

struct TitleLogoLetterLandedTickResult {
    bool valid = false;
    std::uint32_t anim_vm_callee = kTitleLogoAnimVmCallee;
};

struct TitleLogoBackdropTickResult {
    bool valid = false;
    LspcMetaSpriteSubmitResult submit{};
};

struct TitleLogoBackdropInitResult {
    bool valid = false;
    ActorPaletteSlotAllocationResult palette_alloc{};
    std::uint32_t next_handler = 0U;
    TitleLogoBackdropTickResult first_tick{};
};

struct TitleLogoSparkleTickResult {
    bool valid = false;
    std::uint8_t sub_particles_stepped = 0U;
    std::uint8_t anim_vm_calls = 0U;
    bool anim_finished_flag_set = false;
    std::optional<ObjectDespawnYieldPlan> despawn_yield;
};

struct TitleLogoSparkleInitResult {
    bool valid = false;
    std::uint32_t selected_anim_script = 0U;
    ActorPaletteSlotAllocationResult palette_alloc{};
    std::uint16_t anim_speed_26 = 0U;
    std::uint8_t flip_flags_13 = 0U;
    std::uint16_t z_priority_1e = 0U;
    std::uint32_t next_handler = 0U;
    TitleLogoSparkleTickResult first_tick{};
};

// P2 0x1E0000..0x1E004F: seed 55-word XOR-lag-23 PRNG table at 0x100016 and cursor at 0x100084 (using 0x10F006 if seed != 0).
std::uint16_t seed_p2_rng_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t seed_d0) noexcept;

// P2 0x1E0050..0x1E007B: step 55-word XOR-lag-23 PRNG cursor in Work RAM and return next 16-bit word.
std::optional<std::uint16_t> next_p2_rng_word_in_work_ram(CartridgeRam& ram) noexcept;

// The N flag 0x2E0050 returns with. Its last instruction folds the drawn word into the table, so a `bpl` straight
// after the call tests the word it stored, not the one in D0. Call it before the next draw.
bool p2_rng_stored_word_is_negative(const CartridgeRam& ram) noexcept;

// P2 0x1E007C..0x1E0085: draw bounded Work-RAM PRNG integer in [0, range_d0).
std::optional<std::uint16_t> next_p2_rng_bounded_in_work_ram(
    CartridgeRam& ram,
    std::uint16_t range_d0) noexcept;

// P1 0x05D8FA..0x05D973: reset the specified combat counters and initialize their random selector.
std::optional<std::uint16_t> reset_combat_counters_in_work_ram(CartridgeRam& ram) noexcept;

// P1 0x0776E4..0x077703: wait for +0x5E nonzero, trigger white RGB fade (31,31,31,0), and transition to flash setup 0x077704.
TitleLogoSceneWaitResult tick_title_logo_scene_wait_letters_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x077698..0x0776E3: countdown +0x6C spawn timer, spawn letter actors 0..9 from P1 0x077454 table, and fall into wait.
TitleLogoSceneSpawnTickResult tick_title_logo_scene_spawn_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6) noexcept;

// P1 0x07766C..0x077697: seed P2 RNG, run LSPC sprite config 0x077172, init title logo scene actor, and run first spawn tick.
TitleLogoSceneInitResult init_title_logo_scene_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6) noexcept;

// P1 0x077704..0x077735: free letter descendants, run LSPC config 0x07717A, dispatch 0x09B180, spawn backdrop 0x077932.
TitleLogoSceneFlashSetupResult setup_title_logo_scene_flash_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6) noexcept;

// P1 0x07777A..0x077799: tick 120-frame hold countdown, notify parent +0x5E=0xFF and despawn self via 0x0023B0.
TitleLogoSceneHoldTickResult tick_title_logo_scene_hold_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x077736..0x077779: init hold anim 0x077662, palette 0x00DE, pos (0x120,0x130), fade-in (0,0,0,16), timer 120.
TitleLogoSceneHoldInitResult init_title_logo_scene_hold_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x07779A..0x0777DF: allocate palettes 0x0134/0x0145, init white flash tint 0x0159 w=0x20, anim 0x0772D6, handler 0x0777E0.
TitleLogoLetterInitResult init_title_logo_letter_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x0777E0..0x077929: interpolate flying letter tint/shrink/perspective/Z, play slam SFX & spawn 32 sparkles on landing.
TitleLogoLetterFlyTickResult tick_title_logo_letter_fly_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6,
    std::uint8_t bios_d00046 = 0U);

// P1 0x07792A..0x077931: landed title letter animation VM handoff (0x00002A4E).
TitleLogoLetterLandedTickResult tick_title_logo_letter_landed_in_work_ram(
    const CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x077952..0x07796B: pin title logo backdrop at (0x00A0, 0x0160) and submit metasprite 0x0014FCC4.
TitleLogoBackdropTickResult tick_title_logo_backdrop_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom,
    std::uint32_t actor_a6) noexcept;

// P1 0x077932..0x077951: allocate palette 0x00DF, set layer bit 2 (+0x13), clear Z, and run first backdrop tick.
TitleLogoBackdropInitResult init_title_logo_backdrop_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom,
    std::uint32_t actor_a6) noexcept;

// P1 0x077A3A..0x077AA3: advance 3 sparkle sub-particles (+0x6C/+0x7C/+0x8C) and despawn when bit 7 of +0x14 is set.
TitleLogoSparkleTickResult tick_title_logo_sparkle_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    bool simulated_anim_finished_carry = false) noexcept;

// P1 0x077978..0x077A39: RNG-select sparkle script, palette 0x0134, speed, flip, 3 burst sub-particles, Z, and first tick.
TitleLogoSparkleInitResult init_title_logo_sparkle_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6,
    bool simulated_first_anim_finished_carry = false) noexcept;

// Slice AS (P1 0x076A1E..0x077171 + P1 0x08FD76..0x08FE43):
// Stage water palette selector and water wake / splash actors.
inline constexpr std::uint32_t kStageWaterModeWordAddress = 0x0010C31EU;
inline constexpr std::uint32_t kStageWaterVariantWordAddress = 0x0010C320U;
inline constexpr std::uint32_t kStageWaterScrollWordAddress = 0x0010E7A0U;
inline constexpr std::uint32_t kWaterWakeInitHandler = 0x00076E88U;
inline constexpr std::uint32_t kWaterWakeIdleHandler = 0x00076EAEU;
inline constexpr std::uint32_t kWaterWakeEnterTickHandler = 0x00076FC2U;
inline constexpr std::uint32_t kWaterWakeLoopInitHandler = 0x00076FFCU;
inline constexpr std::uint32_t kWaterWakeLoopTickHandler = 0x00077042U;
inline constexpr std::uint32_t kWaterWakeExitInitHandler = 0x00077080U;
inline constexpr std::uint32_t kWaterWakeExitTickHandler = 0x000770A0U;
inline constexpr std::uint32_t kWaterSplashInitHandler = 0x000770E8U;
inline constexpr std::uint32_t kWaterSplashTickHandler = 0x00077140U;
inline constexpr std::uint32_t kWaterSplashExplicitParent = 0x001013ECU;
inline constexpr std::uint32_t kWaterWakeMovingLoopAnimScript = 0x00076AD6U;
inline constexpr std::size_t kWaterWakeEnterAnimPtrTableOffset = 0x00076ED6U;
inline constexpr std::size_t kWaterWakeLoopAnimPtrTableOffset = 0x00076FECU;
inline constexpr std::size_t kWaterWakeExitAnimPtrTableOffset = 0x00077070U;
inline constexpr std::size_t kWaterSplashAnimPtrTableOffset = 0x000770D8U;
inline constexpr std::uint16_t kWaterObjectPriority = 0x002CU;
inline constexpr std::uint16_t kWaterSurfaceTag = 0x0005U;
inline constexpr std::uint32_t kWaterAnimVmCallee = 0x00002A4EU;
inline constexpr std::uint32_t kWaterSurfaceQueryCallee = 0x00098770U;

struct StageWaterPaletteSelection {
    bool carry = false;          // C=1 when the stage has water palettes
    std::uint16_t palette_d0 = 0U;
    std::uint16_t palette_d1 = 0U;
};

// Caller-supplied model of P1 0x098770 (D0/D1 = point, A0 = surface hint, D7 = tag).
// Returns the routine's carry and its D0/D1/A0 outputs.
struct WaterSurfaceProbeResult {
    bool carry = false;
    std::uint32_t d0 = 0U;
    std::uint32_t d1 = 0U;
    std::uint32_t a0 = 0U;
};
using WaterSurfaceQuery = std::function<WaterSurfaceProbeResult(
    std::uint32_t d0, std::uint32_t d1, std::uint32_t a0, std::uint16_t d7)>;

struct WaterSurfaceColumnResult {
    bool valid = false;
    bool carry = false;
    std::uint32_t d0 = 0U;
    std::uint32_t d1 = 0U;
    std::uint32_t a0 = 0U;
    std::uint16_t query_calls = 0U;
};

struct WaterSpawnResult {
    bool valid = false;
    bool carry = false;          // routine's returned C (palette available / surface found)
    bool spawned = false;        // allocator carry
    std::uint32_t child_address = 0U;
    std::uint16_t query_calls = 0U;
};

struct WaterActorStepResult {
    bool valid = false;
    std::uint32_t next_handler = 0U;
    bool surface_found = false;
    bool on_surface_6e = false;
    bool anim_vm_called = false;
    std::uint32_t anim_vm_callee = kWaterAnimVmCallee;
    std::uint16_t query_calls = 0U;
    std::optional<ActorPaletteSlotAllocationResult> palette_alloc;
    bool despawned = false;
    std::optional<ObjectDespawnYieldPlan> despawn_yield;
};

// P1 0x09A01C..0x09A061 with the floor search 0x098822..0x09894D: snap the actor onto the highest floor found by
// scanning each terrain candidate (built-ins 0x0981F2, then dynamic records swept by D3 = 0xFF000000) downward in
// 8-px steps (up to 0x20) from its position; +0x28/+0x2C/+0x38 take the best surface (rebased to 0x10E76A when its
// distance's high word is 4), the velocity is zeroed, motion refreshed and +0x13 bit 6 set. The scratch it shares
// (0x10C356..0x10C366, 0x10C36A, 0x10C37E, 0x10C38A..0x10C399, 0x10C3B0, 0x10C516) is written as the original
// leaves it. False on a declined lookup.
bool snap_actor_to_floor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom, std::uint32_t actor_a6) noexcept;

// --- Terrain tag query over work RAM (P1 0x098770..0x0987D1) ---
// Walks the built-in terrain list (P1 0x0981F2), converts the point (D0/D1 in A0's frame) into each linked grid
// object's frame, decodes the cell (0x0974BC, committing flag bit 3 to 0x10C366 for special cells) and returns
// carry with the local point and object when the cell's group equals the tag. Stores the tag at 0x10C36A, the
// iterator cursor at 0x10C37E and the dynamic index at 0x10C516. When the built-ins miss, the dynamic records
// (0x098A7E) are selected by a sweep that includes the caller's D2/D3. A caller that knows them exactly passes them
// (d2_d3); otherwise only records the sweep's start decides are resolved, and the query returns nullopt (writing
// nothing) when a record's selection depends on the registers. A selected record's cell comes from its descriptor (0x098BC6).
std::optional<WaterSurfaceProbeResult> query_terrain_surface_tag_in_work_ram(CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom, std::uint32_t actor_a6, std::uint32_t d0, std::uint32_t d1,
    std::uint32_t a0, std::uint16_t tag,
    std::optional<std::array<std::uint32_t, 2>> d2_d3 = std::nullopt) noexcept;

// P1 0x09A28C..0x09A2C3 with 0x0987D2: does any terrain cell lie (dx, dy) whole pixels from the actor's +0x28/+0x2C in
// its +0x38 frame? D2/D3 as above. nullopt (RAM unchanged) when the answer depends on unknown registers.
std::optional<bool> query_terrain_at_offset_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::uint32_t actor_a6, std::uint16_t dx, std::uint16_t dy,
    std::optional<std::array<std::uint32_t, 2>> d2_d3 = std::nullopt) noexcept;

// --- Projectile body actor (P1 0x0049DC..0x004A59, 0x004A5A..0x004B01, 0x004BE2..0x004C01) ---
// 0x0049DC: terrain-collision entry 0x099D6A, attack box from the table at P1 0x00499C indexed by +0x6D & 0xF
// through combat dispatch 0x077F98. 0x004BE2: the same with box 0x0039AE, returning to 0x0049DC when nothing
// was hit. Common tail 0x004A00: while +0x77 is clear, the water splash 0x076E24 (size 0) sets +0x77 when a
// tag-5 surface is found; a terrain hit (+0x13 bit 7) despawns in water, otherwise turns the actor into the
// impact effect (0x004A5A: jitter from the P2 RNG, animation 0x004024 / 0x003FBE, handler 0x004C82). Otherwise
// the animation steps and the actor despawns off screen (X >= 0x140 or Y outside 0x100..0x1FF).
// Unsupported (nullopt-equivalent, RAM unchanged): a hit from 0x0049DC (0x004B02 path), any hit, kill or score
// hand-off, the debug box overlay, solver paths the collision entry rejects and water queries that reach dynamic
// terrain records.
struct ProjectileBodyResult {
    bool ok = false;
    bool despawned = false;
    bool impacted = false;        // became the impact effect 0x004C82
    bool splashed = false;        // +0x77 set by a water surface
    bool hit = false;             // took the hit path 0x004B02 (impact left behind, or a ricochet)
    std::uint32_t resume_actor_a6 = 0U;
};
inline constexpr std::uint32_t kProjectileAttackBoxTableAddress = 0x0000499CU;
ProjectileBodyResult run_projectile_body_actor_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, std::uint8_t bios_d00046) noexcept;

// P1 0x08FD76..0x08FE43: select (D0, D1) water palettes from 0x10C31E/0x10C320/0x10E7A0; C=0 -> (0x210, 0x20C).
StageWaterPaletteSelection select_stage_water_palettes_in_work_ram(const CartridgeRam& ram) noexcept;

// P1 0x076D7E..0x076DB9: entries for size 0..3; if water palettes exist, allocate wake 0x076E88 (D0=0x2C) and store size at +0x6C.
WaterSpawnResult spawn_water_wake_for_size_in_work_ram(
    CartridgeRam& ram, std::uint32_t actor_a6, std::uint16_t size) noexcept;

// P1 0x076DBA..0x076E23: probe actor (+0x3C, +0x40 - 1px) column in 8px steps for tag-5 water surface; C=1 -> D1 = top - 1.
WaterSurfaceColumnResult probe_water_surface_column_in_work_ram(
    const CartridgeRam& ram, std::uint32_t actor_a6, const WaterSurfaceQuery& query);

// P1 0x076E24..0x076E87: entries for size 0..3; on surface hit allocate splash 0x0770E8 under 0x1013EC at the surface point.
WaterSpawnResult spawn_water_splash_for_size_in_work_ram(
    CartridgeRam& ram, std::uint32_t actor_a6, std::uint16_t size, const WaterSurfaceQuery& query);

// P1 0x076E88..0x076EAD: wake init (+0x64/+0x1E = 0x1001, front layer, water palette) then falls into idle poll.
WaterActorStepResult init_water_wake_actor_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1_rom, std::uint32_t actor_a6,
    const WaterSurfaceQuery& query);

// P1 0x076EAE..0x076ED5: probe parent foot point; hit -> enter surface (0x076EE6), else frame tail 0x0770BA.
WaterActorStepResult tick_water_wake_idle_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1_rom, std::uint32_t actor_a6,
    const WaterSurfaceQuery& query);

// P1 0x076EE6..0x076F41: latch surface (+0x28/+0x2C/+0x38), enter anim 0x076ED6[size], +0x1C=0xFF, handler 0x076FC2, tail.
WaterActorStepResult enter_water_wake_surface_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1_rom, std::uint32_t actor_a6,
    WaterSurfaceProbeResult hit, const WaterSurfaceQuery& query);

// P1 0x076F42..0x076FC1: follow parent along surface (+0x6E = on-surface), refresh motion, depth shrink +0x1C, copy +0x1E.
WaterActorStepResult track_water_wake_parent_in_work_ram(
    CartridgeRam& ram, std::uint32_t actor_a6, const WaterSurfaceQuery& query);

// P1 0x076FC2..0x076FEB: track parent, anim VM; finished -> loop init (on surface) or idle; tail.
WaterActorStepResult tick_water_wake_enter_in_work_ram(
    CartridgeRam& ram, std::uint32_t actor_a6, const WaterSurfaceQuery& query,
    bool simulated_anim_finished_carry = false);

// P1 0x076FFC..0x077041: loop anim 0x076FEC[size] (0x076AD6 when size 3 and parent moving), then falls into loop tick.
WaterActorStepResult init_water_wake_loop_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1_rom, std::uint32_t actor_a6,
    const WaterSurfaceQuery& query);

// P1 0x077042..0x07706F: track parent, anim VM, RNG anim speed 0x40..0xBF; off surface -> exit init; tail.
WaterActorStepResult tick_water_wake_loop_in_work_ram(
    CartridgeRam& ram, std::uint32_t actor_a6, const WaterSurfaceQuery& query);

// P1 0x077080..0x07709F: exit anim 0x077070[size] then falls into exit tick.
WaterActorStepResult init_water_wake_exit_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1_rom, std::uint32_t actor_a6,
    const WaterSurfaceQuery& query, bool simulated_anim_finished_carry = false);

// P1 0x0770A0..0x0770B9: refresh motion, anim VM (finished -> idle handler), then always runs idle poll.
WaterActorStepResult tick_water_wake_exit_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1_rom, std::uint32_t actor_a6,
    const WaterSurfaceQuery& query, bool simulated_anim_finished_carry = false);

// P1 0x0770BA..0x0770D7: copy parent low flags, front layer, despawn via 0x0023B0 when parent inactive.
WaterActorStepResult finish_water_wake_frame_in_work_ram(
    CartridgeRam& ram, std::uint32_t actor_a6) noexcept;

// P1 0x0770E8..0x07713F: splash init (front layer, second water palette, anim 0x0770D8[size], speed, zero velocity) then tick.
WaterActorStepResult init_water_splash_actor_in_work_ram(
    CartridgeRam& ram, std::span<const std::uint8_t> p1_rom, std::uint32_t actor_a6,
    const WaterSurfaceQuery& query, bool simulated_anim_finished_carry = false);

// P1 0x077140..0x077171: refresh motion, re-probe surface (miss -> despawn), latch it, anim VM (finished -> despawn).
WaterActorStepResult tick_water_splash_actor_in_work_ram(
    CartridgeRam& ram, std::uint32_t actor_a6, const WaterSurfaceQuery& query,
    bool simulated_anim_finished_carry = false);

// Slice AT (P1 0x076214..0x076A1D):
// Rolling Bomb A/B & Hovering Water-Sensitive Missile Ordnance Actors.
inline constexpr std::uint32_t kOrdnanceExplicitParent = 0x001013ECU;
inline constexpr std::uint16_t kOrdnanceObjectPriority = 0x001DU;
inline constexpr std::uint32_t kOrdnanceHpTableAddress = 0x000F996AU;
inline constexpr std::uint32_t kOrdnanceHpLookupCallee = 0x000207EAU;
inline constexpr std::uint32_t kOrdnanceTerrainCollisionCallee = 0x00099D6AU;
inline constexpr std::uint32_t kOrdnanceFloorProbeCallee = 0x0009A21EU;
inline constexpr std::uint32_t kOrdnanceExplosionSmallCallee = 0x0000507EU;
inline constexpr std::uint32_t kOrdnanceExplosionAltCallee = 0x00005138U;
inline constexpr std::size_t kOrdnanceOffscreenCullBoxOffset = 0x00075E2AU;
inline constexpr std::size_t kRollingBombBContactAttackBoxOffset = 0x00076220U;
inline constexpr std::size_t kRollingBombBBlastAttackBoxOffset = 0x00076230U;
inline constexpr std::size_t kRollingBombAContactAttackBoxOffset = 0x00076240U;
inline constexpr std::uint32_t kRollingBombBAnimScript = 0x00076250U;
inline constexpr std::uint32_t kRollingBombAAnimScript = 0x000762A6U;
inline constexpr std::uint32_t kRollingBombAInitHandler = 0x000763B8U;
inline constexpr std::uint32_t kRollingBombATickHandler = 0x00076462U;
inline constexpr std::uint32_t kRollingBombADetonateHandler = 0x0007658AU;
inline constexpr std::uint32_t kRollingBombBInitHandler = 0x000765DAU;
inline constexpr std::uint32_t kRollingBombBTickHandler = 0x00076644U;
inline constexpr std::uint32_t kRollingBombBDetonateHandler = 0x00076704U;
inline constexpr std::size_t kHoverMissileAttackBoxOffset = 0x00076730U;
inline constexpr std::uint32_t kHoverMissileHurtboxOffset = 0x00076740U;
inline constexpr std::uint32_t kHoverMissileAnimScript = 0x0007674CU;
inline constexpr std::uint32_t kHoverMissileInitHandler = 0x0007686EU;
inline constexpr std::uint32_t kHoverMissileTickHandler = 0x000768DEU;
inline constexpr std::uint32_t kHoverMissileDetonateHandler = 0x000769D8U;
inline constexpr std::uint16_t kRollingBombADetonateSfx = 0x1085U;
inline constexpr std::uint16_t kOrdnanceStandardDetonateSfx = 0x1022U;

struct OrdnanceSpawnResult {
    bool valid = false;
    bool spawned = false;
    std::uint32_t child_address = 0U;
    std::int16_t offset_x = 0;
    std::int16_t offset_y = 0;
    std::uint8_t child_flags_13 = 0U;
};

struct OrdnanceTickResult {
    bool valid = false;
    std::uint32_t next_handler = 0U;
    bool terrain_collision_called = false;
    std::uint32_t terrain_collision_callee = kOrdnanceTerrainCollisionCallee;
    bool anim_vm_called = false;
    std::uint32_t anim_vm_callee = kWaterAnimVmCallee;
    bool triggered_detonate = false;
    bool hit_water = false;
    bool bounced_from_hit = false;
    bool despawned = false;
    std::uint8_t hover_tilt_6c = 0U;
    std::optional<CombatAttackDispatchResult> attack_result;
    std::optional<CombatHurtboxRegisterResult> hurtbox_result;
    std::optional<WaterSpawnResult> water_splash_result;
    std::optional<ActorPaletteSlotReleaseResult> palette_release;
    std::optional<ObjectDespawnYieldPlan> despawn_yield;
};

struct OrdnanceInitResult {
    bool valid = false;
    std::uint32_t hp_lookup_callee = 0U;
    std::uint32_t hp_table_a0 = 0U;
    std::uint16_t assigned_hp_4e = 0U;
    FrameList<ActorPaletteSlotAllocationResult> palette_allocs;
    OrdnanceTickResult first_tick{};
};

struct OrdnanceDetonateResult {
    bool valid = false;
    std::uint16_t sound_request = 0U;
    std::optional<SoundRequestResult> sound_result;
    std::optional<CombatAttackDispatchResult> blast_attack_result;
    ActorPaletteSlotReleaseResult palette_release{};
    std::uint32_t explosion_tail_callee = 0U;
};

// P1 0x07637E..0x0763B7: spawn Rolling Bomb A under 0x1013EC at (+/-8, 0x1C), copy low flags +0x13 and +0x66.
OrdnanceSpawnResult spawn_rolling_bomb_a_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x076462..0x076589: tick Rolling Bomb A palette cycling, shrink growth, terrain spin/vx coupling, attack & cull.
OrdnanceTickResult tick_rolling_bomb_a_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_atan_tables_or_rom,
    std::uint32_t actor_a6);

// P1 0x0763B8..0x076461: init Rolling Bomb A palettes (0x17A/0x181/0x182), HP (0x207EA), anim 0x762A6, shrink 0x40, tick.
OrdnanceInitResult init_rolling_bomb_a_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_atan_tables_or_rom,
    std::uint32_t actor_a6,
    std::uint16_t resolved_hp_d0 = 1U);

// P1 0x07658A..0x0765AB: play SFX 0x1085, release palettes, Z=0x1001, tail to 0x00005138 explosion handler.
OrdnanceDetonateResult detonate_rolling_bomb_a_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x0765AC..0x0765D9: spawn Rolling Bomb B under 0x1013EC at (0, 0x14), copy low flags +0x13 and +0x66.
OrdnanceSpawnResult spawn_rolling_bomb_b_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x076644..0x076703: tick Rolling Bomb B upward buoyancy easing, spin/vx coupling, attack 0x76220 & cull.
OrdnanceTickResult tick_rolling_bomb_b_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_atan_tables_or_rom,
    std::uint32_t actor_a6);

// P1 0x0765DA..0x076643: init Rolling Bomb B palette 0x20E, HP (0x207EA), anim 0x76250, vx/spin, and first tick.
OrdnanceInitResult init_rolling_bomb_b_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_atan_tables_or_rom,
    std::uint32_t actor_a6,
    std::uint16_t resolved_hp_d0 = 1U);

// P1 0x076704..0x07672F: dispatch blast attack 0x76230, SFX 0x1022, release palettes, Z=0x1001, tail to 0x0000507E.
OrdnanceDetonateResult detonate_rolling_bomb_b_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_atan_tables_or_rom,
    std::uint32_t actor_a6,
    std::uint8_t bios_d00046 = 0U);

// P1 0x076846..0x07686D: spawn Hover Missile under 0x1013EC at (0, 0x2C), copy low flags +0x13.
OrdnanceSpawnResult spawn_hover_missile_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x0768DE..0x0769D7: tick Hover Missile PD altitude hover, water splash abort, terrain/attack/hurtbox bounce & cull.
OrdnanceTickResult tick_hover_missile_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_atan_tables_or_rom,
    std::uint32_t actor_a6,
    const WaterSurfaceQuery& water_query,
    std::optional<std::int16_t> floor_probe_delta_d0 = std::nullopt);

// P1 0x07686E..0x0768DD: init Hover Missile flags/Z/palette 0x20E/anim 0x7674C/hurtbox 0x76740/target_vx, and first tick.
OrdnanceInitResult init_hover_missile_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_atan_tables_or_rom,
    std::uint32_t actor_a6,
    const WaterSurfaceQuery& water_query,
    std::optional<std::int16_t> floor_probe_delta_d0 = std::nullopt);

// P1 0x0769D8..0x0769F9: play SFX 0x1022, release palettes, Z=0x1001, tail to 0x0000507E.
OrdnanceDetonateResult detonate_hover_missile_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::uint8_t bios_d00046 = 0U) noexcept;

// Slice AU (P1 0x075A4A..0x076213):
// Targeted Arcing Grenade / Molotov (`0x075DA0..0x076017`) and Timed Landmine (`0x076018..0x076213`).
inline constexpr std::size_t kArcGrenadeAndLandmineAnimScriptsOffset = 0x075A4AU;
inline constexpr std::size_t kArcGrenadeAndLandmineAnimScriptsSize = 854U;
inline constexpr std::size_t kArcGrenadeCullAndTargetBoxesOffset = 0x075E2AU;
inline constexpr std::size_t kArcGrenadeCullAndTargetBoxesSize = 16U;

inline constexpr std::uint32_t kArcGrenadeAnimScript = 0x00075A4AU;
inline constexpr std::uint32_t kLandmineFallAnimScript = 0x00075AF0U;
inline constexpr std::uint32_t kLandmineArmedAnimScript = 0x00075AFCU;
inline constexpr std::uint32_t kLandminePreblastAnimScript = 0x00075CF2U;
inline constexpr std::uint32_t kLandmineBlastAnimScript = 0x00075D3AU;

inline constexpr std::uint32_t kArcGrenadeInitHandler = 0x00075E3AU;
inline constexpr std::uint32_t kArcGrenadeTickHandler = 0x00075F4CU;
inline constexpr std::uint32_t kArcGrenadeDetonateGroundHandler = 0x00075FDCU;
inline constexpr std::uint32_t kArcGrenadeDetonateHitOrFreezeHandler = 0x00075FF6U;
inline constexpr std::uint32_t kArcGrenadeExplosionTailCallee = 0x00005274U;
inline constexpr std::uint16_t kArcGrenadeGroundDetonateSfx = 0x1027U;
inline constexpr std::size_t kArcGrenadeAttackBoxOffset = 0x000769FAU;
inline constexpr std::size_t kLandmineBlastAttackBoxOffset = 0x00076A0AU;

inline constexpr std::uint32_t kLandmineSpawnCallback = 0x00076018U;  // animation opcode 0x14
inline constexpr std::uint32_t kLandmineInitHandler = 0x0007603EU;
inline constexpr std::uint32_t kLandmineFallTickHandler = 0x000760A6U;
inline constexpr std::uint32_t kLandmineArmedInitHandler = 0x00076110U;
inline constexpr std::uint32_t kLandmineArmedTickHandler = 0x00076144U;
inline constexpr std::uint32_t kLandminePreblastInitHandler = 0x0007618AU;
inline constexpr std::uint32_t kLandminePreblastTickHandler = 0x000761A0U;
inline constexpr std::uint32_t kLandmineBlastTickHandler = 0x000761FCU;
inline constexpr std::uint16_t kLandmineArmedFuseCount = 0x0078U;
inline constexpr std::uint16_t kLandmineBlastPaletteId = 0x036BU;

struct ArcGrenadeTickResult {
    bool valid = false;
    std::uint32_t next_handler = 0U;
    bool terrain_collision_called = false;
    std::uint32_t terrain_collision_callee = kOrdnanceTerrainCollisionCallee;
    bool anim_vm_called = false;
    std::uint32_t anim_vm_callee = kWaterAnimVmCallee;
    bool triggered_ground_detonate = false;
    bool triggered_hit_detonate = false;
    bool triggered_freeze_detonate = false;
    bool despawned = false;
    std::uint8_t active_palette_12 = 0U;
    std::optional<CombatAttackDispatchResult> attack_result;
    std::optional<ObjectDespawnYieldPlan> despawn_yield;
};

struct ArcGrenadeInitResult {
    bool valid = false;
    FrameList<ActorPaletteSlotAllocationResult> palette_allocs;
    bool flipped_facing_for_type = false;
    PlayerTargetSelectionResult target_selection{};
    std::uint16_t arc_vy_param_d1 = 0U;
    std::uint16_t arc_vx_param_d0 = 0U;
    std::int32_t initial_vx = 0;
    std::int32_t initial_vy = 0;
    ArcGrenadeTickResult first_tick{};
};

struct LandmineTickResult {
    bool valid = false;
    std::uint32_t next_handler = 0U;
    bool motion_refreshed = false;
    bool terrain_collision_called = false;
    std::uint32_t terrain_collision_callee = 0U;
    bool anim_vm_called = false;
    std::uint32_t anim_vm_callee = kWaterAnimVmCallee;
    bool transitioned_to_armed = false;
    bool fuse_decremented = false;
    bool triggered_preblast = false;
    bool triggered_blast = false;
    bool blinked_palette = false;
    bool despawned = false;
    std::uint16_t remaining_fuse_6c = 0U;
    std::uint8_t active_palette_12 = 0U;
    std::optional<SoundRequestResult> sound_result;
    std::optional<CombatAttackDispatchResult> blast_attack_result;
    std::optional<ActorPaletteSlotReleaseResult> palette_release;
    std::optional<ActorPaletteSlotAllocationResult> blast_palette_alloc;
    std::optional<ObjectDespawnYieldPlan> despawn_yield;
};

struct LandmineInitResult {
    bool valid = false;
    FrameList<ActorPaletteSlotAllocationResult> palette_allocs;
    LandmineTickResult first_tick{};
};

// P1 0x075DA0..0x075DCD: spawn Targeted Arcing Grenade type 0 (oy=0x20, +0x6C=0) under 0x1013EC.
OrdnanceSpawnResult spawn_arc_grenade_type0_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x075DCE..0x075DFB: spawn Targeted Arcing Grenade type 1 (oy=0x18, +0x6C=1) under 0x1013EC.
OrdnanceSpawnResult spawn_arc_grenade_type1_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x075DFC..0x075E29: spawn Targeted Arcing Grenade type 2 (oy=0x20, +0x6C=2) under 0x1013EC.
OrdnanceSpawnResult spawn_arc_grenade_type2_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x075F4C..0x075F65: 32-bit wrapping X drag and Y buoyancy, before terrain and animation.
std::array<std::uint32_t, 2> advance_arc_grenade_velocity(std::uint32_t vx, std::uint32_t vy) noexcept;

// P1 0x075F4C..0x075FDB: tick Arc Grenade drag/buoyancy, terrain hit, attack/freeze triggers, 3-palette cycle & cull.
ArcGrenadeTickResult tick_arc_grenade_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_atan_tables_or_rom,
    std::uint32_t actor_a6);

// P1 0x075E3A..0x075F4B: init Arc Grenade palettes (0x35D/0x364/0x365), Z=0xE0EF, anim 0x75A4A, target arc & tick.
ArcGrenadeInitResult init_arc_grenade_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_atan_tables_or_rom,
    std::uint32_t actor_a6);

// P1 0x075FDC..0x075FF5 (+ shared tail 0x07600C..0x076017): Z=0x1001, SFX 0x1027, release palettes, tail 0x005274.
OrdnanceDetonateResult detonate_arc_grenade_ground_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x075FF6..0x076017: Z=0x8820, SFX 0x0000, release palettes, tail 0x005274.
OrdnanceDetonateResult detonate_arc_grenade_hit_or_freeze_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    std::uint8_t bios_d00046 = 0U) noexcept;

// P1 0x076018..0x07603D: spawn Timed Landmine under 0x1013EC at (0, 0), copying low flags +0x13.
OrdnanceSpawnResult spawn_landmine_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x0760A6..0x07610F: tick falling Landmine, transition on +0x13 bit 6 to armed init, gravity/blink/cull.
LandmineTickResult tick_landmine_fall_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x07603E..0x0760A5: init Landmine flags/Z/anim 0x75AF0/palettes 0x212+0x213/pos+vx toss, and first fall tick.
LandmineInitResult init_landmine_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6) noexcept;

// P1 0x076144..0x076189: tick armed Landmine collision, decrement +0x6C on anim_vm_carry -> preblast, blink & cull.
LandmineTickResult tick_landmine_armed_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    bool anim_vm_carry = false) noexcept;

// P1 0x076110..0x076143: enter armed Landmine (anim 0x75AFC, zero vx/vy/+0x60, fuse +0x6C=0x78) and tick once.
LandmineTickResult init_landmine_armed_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    bool anim_vm_carry = false) noexcept;

// P1 0x0761FC..0x076213: tick exploding Landmine motion refresh and anim VM, despawning on completion.
LandmineTickResult tick_landmine_blast_in_work_ram(
    CartridgeRam& ram,
    std::uint32_t actor_a6,
    bool anim_vm_carry = false) noexcept;

// P1 0x0761A0..0x0761FB: tick Landmine pre-blast flash, blinking until anim carry triggers SFX/attack/blast state.
LandmineTickResult tick_landmine_preblast_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_atan_tables_or_rom,
    std::uint32_t actor_a6,
    bool anim_vm_carry = false,
    bool blast_anim_vm_carry = false,
    std::uint8_t bios_d00046 = 0U);

// P1 0x07618A..0x07619F: enter Landmine pre-blast flash (anim 0x75CF2, handler 0x761A0) and tick once.
LandmineTickResult init_landmine_preblast_in_work_ram(
    CartridgeRam& ram,
    std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_atan_tables_or_rom,
    std::uint32_t actor_a6,
    bool anim_vm_carry = false,
    bool blast_anim_vm_carry = false,
    std::uint8_t bios_d00046 = 0U);

struct PlayerMovementRecord {
    std::uint16_t field_72;
    std::uint8_t field_75;
    std::uint8_t attributes;
    std::int8_t x_offset, y_offset;
    std::uint32_t sprite_p2_offset;
    std::uint16_t timing_word;
};

struct PlayerMovementCursor {
    std::size_t record_offset{};
    std::uint16_t accumulator{};
};

struct PlayerMovementUpdate {
    std::size_t record_offset;
    PlayerMovementRecord record;
};

// Advance the bounded observed movement sequence by one update. Supports its
// 0x0800 loop pointer and fractional clock, not general animation commands.
// Unsupported data leaves the cursor unchanged.
std::optional<PlayerMovementUpdate> advance_player_movement(
    std::span<const std::uint8_t> p2, PlayerMovementCursor& cursor, std::uint16_t speed) noexcept;

struct PlayerIndexedFrame {
    std::size_t entry_offset, next_offset;
    std::uint32_t sprite_p2_offset;
    std::uint8_t attributes;
    std::int8_t x_offset, y_offset;
};

// P1 0x002BA2..0x002BEC's frame-position calculation. Low attribute bits
// supply the least significant offset bits; flags 0 and 1 mirror each axis.
// The carry byte subtracts one from X and/or Y according to its low two bits.
PlayerFramePosition player_frame_position(std::uint16_t x, std::uint16_t y,
    std::uint8_t attributes, std::int8_t x_offset, std::int8_t y_offset,
    std::uint8_t flags, std::uint8_t carry) noexcept;

// P1 0x002C76..0x002CB7's observed 0x10/field-0x75 table shape. Out-of-range
// indices select the final entry. Unsupported or truncated data is rejected.
std::optional<PlayerIndexedFrame> select_player_secondary_frame(
    std::span<const std::uint8_t> p2, std::size_t command_offset, std::uint8_t index) noexcept;

// P1 0x094E4C..0x094E7D: temporary position words used while drawing the
// secondary track. The caller retains the unadjusted values for restoration.
PlayerSecondaryPositions offset_player_secondary(PlayerSecondaryPositions positions,
    std::uint16_t x_offset, std::uint16_t y_offset, std::uint8_t flags) noexcept;

// P1 0x094E8C..0x094EA1: subtract mirrored secondary offsets popped from the stack.
PlayerSecondaryPositions restore_player_secondary(PlayerSecondaryPositions positions,
    std::uint16_t x_offset, std::uint16_t y_offset, std::uint8_t flags) noexcept;

// Read the observed movement record containing two object-field writes, one
// frame reference, and its timing word. This does not execute its commands.
std::optional<PlayerMovementRecord> read_player_movement_record(
    std::span<const std::uint8_t> p2, std::size_t offset) noexcept;

// P1 0x0941C8..0x0941D9's data writes when entering the observed movement
// state. State dispatch and the preceding sequence selection are separate.
PlayerMovementSetup make_player_movement_setup() noexcept;

// P1 0x09425A..0x09427F: choose the observed running horizontal velocity as
// a raw wrapping 16.16 word. Input handling and position integration are separate.
std::uint32_t player_running_velocity(std::uint8_t character_state, std::uint8_t flags) noexcept;

// P1 0x0982E8..0x09832F clamps each signed 16.16 collision delta to
// [-0x01000000, 0x00FFFFFF]. Input and output are raw 32-bit words.
std::uint32_t clamp_player_collision_delta(std::uint32_t delta) noexcept;

// P1 0x002A0E..0x002A35's supported setup effects. The original's A5
// precondition is a caller responsibility in the native API.
void initialize_player_animation(PlayerAnimationTrack& track, std::uint32_t script_address,
                                 std::uint16_t speed) noexcept;

// P1 0x092A64..0x092A85: select a character/state pointer from a ROM table;
// a zero entry falls back to the first group for that character. Inputs are
// bounded to the observed table shape and malformed reads are rejected.
std::optional<std::uint32_t> select_player_animation(std::span<const std::uint8_t> p1,
    std::size_t table_offset, std::uint8_t group, std::uint16_t character) noexcept;

// Read one observed pair of 0x0440 player-frame records and its following
// word. The caller controls progression and assigns meaning to timing_word.
std::optional<PlayerPoseRecord> read_player_pose_record(
    std::span<const std::uint8_t> p2, std::size_t offset) noexcept;

// Advance the observed straight-line sequence by one game update. A zero
// timing word, a nonzero high command byte, or a different record is
// unsupported and leaves state intact.
std::optional<PlayerPoseRecord> advance_player_pose(
    std::span<const std::uint8_t> p2, PlayerPoseCursor& cursor) noexcept;

// P1 0x002B1A..0x002B31's fixed-point increment. The original clamps speed
// to 0x0800 and wraps the 16-bit accumulator; its surrounding gates are not
// part of this operation.
std::uint16_t add_player_animation_time(std::uint16_t accumulator, std::uint16_t speed) noexcept;

// P1 0x002B32..0x002B47: subtract a nonzero delay from the accumulator's
// high byte when enough whole units are available. Otherwise no write occurs.
std::optional<std::uint16_t> consume_player_animation_delay(
    std::uint16_t accumulator, std::uint8_t delay) noexcept;

// Observed 12-byte P1 descriptors contain two big-endian addresses and two
// dimensions. The CPU-visible P2 address is translated into a P2 file offset.
std::optional<StageMapDescriptor> parse_stage_map(std::span<const std::uint8_t> p1,
                                                  std::size_t offset, std::size_t p2_size) noexcept;

// Read big-endian three-word entries through the 0xFFFF slot terminator.
std::optional<FrameList<StagePaletteEntry>> parse_stage_palettes(std::span<const std::uint8_t> p1,
                                                                   std::size_t offset);

// Read one of the verified 0x600 master palettes and apply the original
// signed-word ROM lookup. Returns raw palette words, not display RGB.
std::optional<std::array<std::uint16_t, 16>> decode_stage_palette(
    std::span<const std::uint8_t> p2, std::uint16_t palette_id) noexcept;

// Column-major 4-byte P2 cells. Preserve all attribute bits for later tracing;
// tile_index includes the two high tile bits stored in the attribute byte.
std::optional<StageCell> read_stage_cell(std::span<const std::uint8_t> p2, const StageMapDescriptor& map,
                                         std::size_t column, std::size_t row) noexcept;

// P1 0x096C62..0x096CC7. Coordinates are 12-bit signed words; dimensions
// are limited to 1..2047 so the 16-bit arithmetic does not overflow.
// Empty/out-of-bounds and unsupported inputs both return nullopt.
std::optional<StageClip> clip_stage_rect(std::uint16_t raw_x, std::uint16_t raw_y,
    std::uint16_t width, std::uint16_t height, std::uint16_t ring_x, std::uint16_t ring_y,
    std::uint16_t map_columns, std::uint16_t map_rows) noexcept;

// P1 0x096CCC..0x096D67's ordinary map path, represented as native draw
// cells rather than writes to hardware. column_offsets holds the 64-byte
// original per-column table; only even entries are used. Unsupported or
// out-of-bounds input produces no plan, rather than partial output.
std::optional<FrameList<StageDrawCell>> plan_stage_cells(std::span<const std::uint8_t> p2,
    const StageMapDescriptor& map, const StageClip& clip, std::uint16_t sprite_base,
    std::span<const std::uint8_t> column_offsets, std::uint8_t row_bias);

// P1 0x096DCE..0x096E37: plan the non-null, non-sentinel auxiliary
// terrain upload. Offsets are relative to the terrain object, not RAM addresses.
std::optional<FrameList<StageTerrainByte>> plan_stage_terrain(
    std::span<const std::uint8_t> p2, const StageMapDescriptor& map, const StageClip& clip);

// P1 0x096E3C..0x096E6F: the auxiliary -1 sentinel clears the same grid
// cells. Returned offsets are relative to the terrain object and receive zero.
std::optional<FrameList<std::uint16_t>> plan_stage_terrain_clear(
    const StageMapDescriptor& map, const StageClip& clip);

// Apply a validated upload to the 4,096-byte terrain grid. Invalid plans are
// rejected before any bytes are changed.
bool apply_stage_terrain_plan(std::span<std::uint8_t> grid, std::span<const StageTerrainByte> plan) noexcept;
// P1 0x096B3E..0x096B4F clears the full 4,096-byte terrain grid.
bool clear_stage_terrain_grid(std::span<std::uint8_t> grid) noexcept;

// P1 0x09B6FE..0x09B733: calculate one permitted terrain overlay byte.
// No result means the overwrite mask blocked the edit or replacement >= 16.
std::optional<std::uint8_t> overlay_terrain_cell(std::uint8_t old_value, std::uint8_t replacement,
                                                  std::uint8_t special, std::uint32_t overwrite_mask) noexcept;
// P1 0x09B6EA..0x09B6FD: map signed/wrapping grid coordinates to an
// object-relative offset. Clipping against the current window is separate.
std::uint16_t terrain_overlay_offset(std::uint16_t x, std::uint16_t y) noexcept;

struct TerrainOverlayWindow {
    std::uint16_t x, y, left, top;
    std::uint8_t width, height;
};

struct TerrainOverlayByte {
    std::uint16_t grid_offset;
    std::uint8_t before, after;
};

// P1 0x09B688..0x09B6C5: initialize a terrain overlay rectangle from
// signed object coordinates and four metadata bytes. Zero-sized rectangles
// are rejected rather than reproducing the original loop underflow.
std::optional<TerrainOverlayWindow> prepare_terrain_overlay(std::uint16_t actor_x, std::uint16_t actor_y,
    std::uint16_t terrain_x, std::uint16_t terrain_y, std::span<const std::uint8_t> metadata) noexcept;

// P1 0x09B6C6..0x09B74F: plan a bounded rectangle of terrain edits,
// including window clipping and the overwrite mask. The input grid is unchanged.
std::optional<FrameList<TerrainOverlayByte>> plan_terrain_overlay(std::span<const std::uint8_t> grid,
    const TerrainOverlayWindow& window, std::span<const std::uint8_t> metadata);
// Apply an overlay plan only if all offsets and expected prior bytes match.
// The grid remains unchanged on failure.
bool apply_terrain_overlay_plan(std::span<std::uint8_t> grid, std::span<const TerrainOverlayByte> plan) noexcept;

// P1 0x096EDC..0x096F0B: derive the initial map window from two raw
// 32-bit fixed-point position words. Subtraction wraps at 32 bits.
StageWindowOrigin stage_window_origin(std::uint32_t x_position, std::uint32_t y_position) noexcept;

// P1 0x096A74..0x096AA9. The old y offset is needed only when the auxiliary
// address is the original -1 sentinel. The two coordinates are 12-bit signed.
void setup_stage_layer(StageLayerSetup& layer, std::uint32_t descriptor_address,
    std::uint32_t auxiliary_address, std::uint16_t raw_x, std::uint16_t raw_y) noexcept;

} // namespace mslug2::recomp
