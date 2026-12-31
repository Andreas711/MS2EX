#pragma once

// Whole-frame native step (docs/runtime-plan.md, milestone M1).
//
// A frame starts and ends with the root frame actor (handler P1 0x0015BA, at the object-list head
// 0x1010A4) waiting for VBlank at P1 0x001650. One step runs, in the original order:
//   1. the VBlank interrupts that arrive during the wait (P1 0x000EDE..0x000F53: user callback, game tick
//      0x001450, BIOS SYSTEM_IO, and the timer interrupts nested in each phase), until the wait is over
//      (0x001650..0x00166D);
//   2. the root actor's input, pause and counter tail (0x00166E..0x00170D);
//   3. every other actor in list order, back to the root, its render and its next wait entry. A VBlank
//      interrupt that arrived while an actor ran is applied right after that actor (the original game's
//      logic often takes two or more VBlanks per frame: 30 Hz by design, slower under load); one that arrived
//      during the root's render (A6 = the root, or the LSPC pointer 0x3C0000 in its sprite staging) is applied
//      before the render's palette/display prologue when it interrupted the palette update (0x082462..0x0845AD,
//      which sets the palette-ready flag 0x10C247 at its end), otherwise between that prologue and scene staging;
//   4. the remaining timer (raster) interrupts of the frame, whose raster state actor code does not read.
//
// External inputs (the BIOS's work-RAM writes, input ports, the sound reply byte, the LSPC mode word) come
// from the host. The lockstep check supplies them from a MAME trace; the runtime will supply them from
// the HAL. The lists that the routines build on the way keep their memory (frame_list.h).

#include "mslug2/recomp/stage_data.h"

#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <vector>

namespace mslug2::recomp {

inline constexpr std::uint32_t kFrameRootActorAddress = 0x001010A4U;

struct NativeVblankIrqInputs {
    bool during_wait = true;            // arrived while the root waited; otherwise at actor `interrupted_a6`
    std::uint32_t interrupted_a6 = 0U;
    std::uint32_t interrupted_pc = 0U;  // decides where in the root's render a render-time interrupt lands
    bool before_actor = false;          // arrived in the scheduler loop before `interrupted_a6` was dispatched
                                        // (PC 0x002468..0x002471 or 0x002476); otherwise during or after it
    std::size_t actor_dispatch_ordinal = 0U; // 1-based position in this actor pass; 0 means unavailable
    std::uint32_t d2 = 0U;              // interrupted D2 (raster shimmer VBlank callback argument)
    std::uint8_t d5_low = 0U;           // interrupted D5 low byte (game tick)
    std::uint8_t sound_status = 0U;     // byte the game tick reads from 0x320000
    std::uint16_t lspc_mode = 0U;       // word read from 0x3C0006 at P1 0x000F28
    std::array<std::uint8_t, 3> nested_timers{};  // timer interrupts after the callback, the tick, SYSTEM_IO
    std::function<bool(CartridgeRam&)> system_io; // BIOS SYSTEM_IO: applies its work-RAM writes
};

struct NativeFrameInputs {
    std::vector<NativeVblankIrqInputs> irqs{};  // in arrival order
    HardwareInputPorts ports{};
    NativeActorHost actor_host{};
    std::uint16_t late_timers = 0U;     // timer interrupts outside the VBlank interrupt
    std::size_t dispatch_limit = 512U;
    bool stop_before_render = false;    // after the actors; render_native_frame_in_work_ram does the rest
};

enum class NativeFrameStage { none, precondition, irq, wait, root, actors, render, timers };

struct NativeFrameResult {
    bool ok = false;
    NativeFrameStage failed_stage = NativeFrameStage::none;
    NativeActorSegmentStop actor_stop = NativeActorSegmentStop::boundary;
    std::uint32_t stop_actor_a6 = 0U;   // actor that stopped the pass (unknown or rejected handler, system return)
    std::uint32_t stop_handler = 0U;
    std::size_t handlers_called = 0U;
    std::vector<NativeFrameVideoWrite> video_writes{};  // register writes in order (4-byte writes split)
    // D2 (absent when unchanged) and the low byte of D5 while the root waits: the next NativeVblankIrqInputs.
    std::optional<std::uint32_t> wait_d2{};
    std::uint8_t wait_d5_low = 0U;
    // Set when the frame ended in the wait at P1 0x07F994 instead: the previous sprite list has not been shown yet. The
    // VBlank interrupt that shows it ends that wait, then finish_native_list_wait_in_work_ram(D0) enters the root's.
    std::optional<std::uint8_t> list_wait_d0{};
    // For a host that models the original's speed: the 68000 cycles of the render's palette update, and those of the rest.
    std::uint32_t palette_cycles = 0U, staging_cycles = 0U;
};

// One VBlank interrupt (P1 0x000EDE..0x000F53) with native callees; appends its register writes to `video_writes`.
// `during_wait`, `interrupted_a6` and `before_actor` are not read. A host that shows a picture per VBlank runs the
// interrupts of the root's wait one by one with this, then the frame with no wait interrupts once 0x10008D bit 7 is set.
// `sound_command` receives the byte that the interrupt writes to the sound port 0x320000, if it writes one.
bool run_native_vblank_irq_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, NeoGeoPaletteBanks& banks, const NativeVblankIrqInputs& in,
    std::vector<NativeFrameVideoWrite>& video_writes, std::optional<std::uint8_t>* sound_command = nullptr);

// One LSPC timer interrupt (P1 0x000F54..0x000FAD): the raster shimmer callback or the RTS callback.
bool run_native_timer_irq_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::vector<NativeFrameVideoWrite>& video_writes);

// The rest of a frame that ran with `stop_before_render`: the root's render, up to its wait. Only the fields that belong to
// it are set in the result.
NativeFrameResult render_native_frame_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, NeoGeoPaletteBanks& banks, std::vector<NativeFrameVideoWrite>& video_writes);

// The end of a frame after the wait at P1 0x07F994 (NativeFrameResult::list_wait_d0), up to the root's wait. False, with
// nothing changed, while the previous sprite list has not been shown.
bool finish_native_list_wait_in_work_ram(CartridgeRam& ram, std::uint8_t d0_low, std::vector<NativeFrameVideoWrite>& video_writes);

// Runs one frame on `ram`. On failure `ram` holds the partial frame; callers that need the original keep a copy.
NativeFrameResult run_native_frame_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, NeoGeoPaletteBanks& banks, const NativeFrameInputs& inputs);

// Same as above, appending register writes directly to `video_writes_out` (leaving result.video_writes empty).
NativeFrameResult run_native_frame_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, NeoGeoPaletteBanks& banks, const NativeFrameInputs& inputs,
    std::vector<NativeFrameVideoWrite>& video_writes_out);

}  // namespace mslug2::recomp
