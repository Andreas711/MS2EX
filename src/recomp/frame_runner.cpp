#include "mslug2/recomp/frame_runner.h"
#include "mslug2/recomp/diagnostics.h"

namespace mslug2::recomp {

namespace {

// P1 0x000DAC is a bare RTS used as the "no callback" user callback / timer callback.
constexpr std::uint32_t kRtsCallback = 0x00000DACU;

std::uint32_t read_u32(const CartridgeRam& ram, std::uint32_t address) {
    const auto at = address - 0x00100000U;
    return (static_cast<std::uint32_t>(ram.bytes[at]) << 24U) | (static_cast<std::uint32_t>(ram.bytes[at + 1U]) << 16U) |
        (static_cast<std::uint32_t>(ram.bytes[at + 2U]) << 8U) | ram.bytes[at + 3U];
}

}  // namespace

bool run_native_timer_irq_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::vector<NativeFrameVideoWrite>& video_writes) {
    struct TimerCtx {
        CartridgeRam& ram;
        std::span<const std::uint8_t> p1_rom;
        std::vector<NativeFrameVideoWrite>& video_writes;
        void reg_write(std::uint32_t address, std::uint16_t value) {
            video_writes.push_back({address, value, 2U});
        }
    } ctx{ram, p1_rom, video_writes};
    const auto reg_write = [&ctx](std::uint32_t address, std::uint16_t value) {
        ctx.reg_write(address, value);
    };
    const IrqHandlerHost host{reg_write, {}, [&ctx](std::uint32_t callback) {
        if (callback == kRtsCallback) return true;
        if (callback != kRasterShimmerTimerCallback) {
            MSLUG_DETAIL("timer_callback", "Timer callback has no native implementation", callback);
            return false;
        }
        return run_raster_shimmer_timer_in_work_ram(
            ctx.ram, ctx.p1_rom, [&ctx](std::uint32_t a, std::uint16_t v) { ctx.reg_write(a, v); }).valid;
    }, {}, {}};
    return run_irq_timer_with_host_in_work_ram(ram, host).valid;
}

bool run_native_vblank_irq_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, NeoGeoPaletteBanks& banks, const NativeVblankIrqInputs& in,
    std::vector<NativeFrameVideoWrite>& video_writes, std::optional<std::uint8_t>* sound_command) {
    struct VblankCtx {
        CartridgeRam& ram;
        std::span<const std::uint8_t> p1_rom;
        std::span<const std::uint8_t> p2_rom;
        NeoGeoPaletteBanks& banks;
        const NativeVblankIrqInputs& in;
        std::vector<NativeFrameVideoWrite>& video_writes;
        std::optional<std::uint8_t>* sound_command;
        bool tick_ok = true;
        void reg_write(std::uint32_t address, std::uint16_t value) {
            video_writes.push_back({address, value, 2U});
        }
        bool run_timers(unsigned count) {
            for (unsigned t = 0U; t < count; ++t) {
                if (!run_native_timer_irq_in_work_ram(ram, p1_rom, video_writes)) return false;
            }
            return true;
        }
    } ctx{ram, p1_rom, p2_rom, banks, in, video_writes, sound_command};
    IrqHandlerHost host{};
    host.reg_write = [&ctx](std::uint32_t address, std::uint16_t value) { ctx.reg_write(address, value); };
    host.read_lspc_mode = [&ctx] { return ctx.in.lspc_mode; };
    host.run_callback = [&ctx](std::uint32_t callback) {
        if (callback == kRasterShimmerVblankCallback) {
            run_raster_shimmer_vblank_in_work_ram(
                ctx.ram, ctx.in.d2, [&ctx](std::uint32_t a, std::uint16_t v) { ctx.reg_write(a, v); });
        } else if (callback != kRtsCallback) {
            MSLUG_DETAIL("vblank_callback", "VBlank callback has no native implementation", callback);
            return false;
        }
        return ctx.run_timers(ctx.in.nested_timers[0]);
    };
    host.run_game_tick = [&ctx] {
        const auto lspc_write = [&ctx](std::uint16_t vram, std::uint16_t value) {
            ctx.video_writes.push_back({0x003C0000U, vram, 2U});
            ctx.video_writes.push_back({0x003C0002U, value, 2U});
        };
        const auto continuation = [&ctx](const FrameVblankCallbackEntry& entry) {
            // P1 0x001428 queues what a routine leaves for VBlank: either nothing (an RTS) or 0x096C62, the drawing of a
            // rectangle on a stage layer with the registers of the queued entry (0x0180A8, a boss tearing the scenery).
            const auto pc = entry.continuation_address;
            if (pc + 1U < ctx.p1_rom.size() && ctx.p1_rom[pc] == 0x4EU && ctx.p1_rom[pc + 1U] == 0x75U) return;
            if (pc != 0x00096C62U) {
                ctx.tick_ok = false;
                return;
            }
            StageLayerRamContext context{ctx.ram, ctx.p1_rom, ctx.p2_rom, [&ctx](std::uint32_t address, std::uint16_t value) {
                if (address >= 0x003C0000U && address < 0x003C0010U) ctx.video_writes.push_back({address, value, 2U});
            }, nullptr};
            const auto word = [&entry](std::size_t k) { return static_cast<std::uint16_t>(entry.d0_a5[k]); };
            if (!draw_stage_layer_rect_with_descriptor_in_work_ram(context, entry.d0_a5[8], entry.d0_a5[9],
                    word(0U), word(1U), word(2U), word(3U), word(4U), word(5U))) ctx.tick_ok = false;
        };
        const auto tick = run_frame_vblank_game_tick_with_hardware_in_work_ram(ctx.ram, ctx.banks, ctx.p2_rom,
            ctx.in.d5_low, ctx.in.sound_status, lspc_write, continuation);
        if (ctx.sound_command) *ctx.sound_command = tick.sound.command;
        return tick.valid && ctx.tick_ok && ctx.run_timers(ctx.in.nested_timers[1]);
    };
    host.run_system_io = [&ctx] {
        if (!ctx.in.system_io || !ctx.in.system_io(ctx.ram)) {
            MSLUG_NOTE("system_io", "VBlank requires a successful BIOS input poll");
            return false;
        }
        return ctx.run_timers(ctx.in.nested_timers[2]);
    };
    const auto irq = run_irq_vblank_with_host_in_work_ram(ram, host);
    return irq.valid && irq.game_running && ctx.tick_ok;
}

namespace {
bool enter_frame_root_wait(CartridgeRam& ram, std::vector<NativeFrameVideoWrite>& video_writes) {
    const auto wait = begin_frame_root_wait_in_work_ram(ram);
    if (!wait.accepted || wait.next_pc != 0x00001650U) return false;
    video_writes.push_back({wait.video_address, wait.video_word, 2U});
    return true;
}

// The end of a frame, the root's render (0x0015BA..0x00164F). `render_irqs`: the interrupts that arrived during it.
bool render_frame_root(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom, std::span<const std::uint8_t> p2_rom,
    NeoGeoPaletteBanks& banks, std::span<const NativeVblankIrqInputs* const> render_irqs, NativeFrameResult& out,
    std::vector<NativeFrameVideoWrite>& video_writes) {
    const auto fail = [&out](NativeFrameStage stage) {
        MSLUG_NOTE("frame", "Frame step failed before handoff");
        out.ok = false;
        out.failed_stage = stage;
        return false;
    };
    const auto run_vblank = [&](const NativeVblankIrqInputs& in) {
        return run_native_vblank_irq_in_work_ram(ram, p1_rom, p2_rom, banks, in, video_writes);
    };
    // The root's render (0x0015BA..0x00164F): palette update and display prologue, scene staging, wait entry, with
    // the render-time interrupts placed by where they arrived.
    const auto render_write = [&video_writes](std::uint32_t address, std::uint32_t value, std::uint8_t width) {
        video_writes.push_back({address, value, width});
    };
    // Debug HUD (0x10F000 bit 2) is not translated.
    if ((ram.bytes[0xF000U] & 0x04U) != 0U) return fail(NativeFrameStage::render);
    // The palette update 0x082462..0x0845AD and the conversions it calls (0x0809D6..0x082461) set the ready flag
    // 0x10C247 only at their end, so an interrupt inside them flushes nothing of this frame's palettes.
    // An interrupt in the scheduler loop with A6 = the root (0x002468..0x002477) or at the root's first instruction
    // arrived before its render began, so it also precedes the palette update.
    const auto in_palette_update = [](const NativeVblankIrqInputs* irq) {
        const auto pc = irq->interrupted_pc;
        return (pc >= 0x000809D6U && pc < 0x000845AEU) || (pc >= 0x00002468U && pc < 0x00002478U) || pc == 0x000015BAU;
    };
    // After the hand-off spin (0x07F99A..0x07F9C3: buffer toggle, bank switch and its acknowledge) the interrupt sees
    // the staged buffer ready, so it runs after the scene staging.
    // So does one in the root after the staging call returned (0x0015F0..0x00164F: the debug overlay and the wait entry).
    const auto after_handoff = [](const NativeVblankIrqInputs* irq) {
        const auto pc = irq->interrupted_pc;
        return (pc >= 0x0007F99AU && pc < 0x0007F9C4U) || (pc >= 0x000015F0U && pc < 0x00001650U);
    };
    for (const auto* irq : render_irqs) {
        if (in_palette_update(irq) && !run_vblank(*irq)) return fail(NativeFrameStage::irq);
    }
    const auto display = begin_frame_root_display_in_work_ram(ram, p2_rom, render_write);
    if (!display.completed) return fail(NativeFrameStage::render);
    out.palette_cycles = display.palette.cycles;
    for (const auto* irq : render_irqs) {
        if (!in_palette_update(irq) && !after_handoff(irq) && !run_vblank(*irq)) return fail(NativeFrameStage::irq);
    }
    // The root's own instructions from 0x0015C8 to 0x001648 and those of 0x09AC1E, which has no branches.
    constexpr std::uint32_t kStagingRootCycles = 746U;
    const auto before = ram.cycles;
    const auto scene = stage_frame_root_scene_direct_in_work_ram(ram, p2_rom, 0U, 0U, render_write);
    if (!scene.staged.sprites.valid) return fail(NativeFrameStage::render);
    out.staging_cycles = kStagingRootCycles + ram.cycles - before;
    out.wait_d2 = scene.staged.sprites.d2_out;
    out.wait_d5_low = scene.staged.sprites.d5_low_byte_out;
    if (!scene.handoff_written) {
        out.list_wait_d0 = static_cast<std::uint8_t>(scene.staged.sprites.d0_after_wait);
    } else {
        for (const auto* irq : render_irqs) {
            if (after_handoff(irq) && !run_vblank(*irq)) return fail(NativeFrameStage::irq);
        }
        if (!enter_frame_root_wait(ram, video_writes)) return fail(NativeFrameStage::render);
    }
    return true;
}

void run_native_frame_impl(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, NeoGeoPaletteBanks& banks, const NativeFrameInputs& inputs,
    NativeFrameResult& out, std::vector<NativeFrameVideoWrite>& video_writes) {
    MSLUG_RESET_TRAIL();
    const auto fail = [&](NativeFrameStage stage
#if defined(MSLUG_DEV_DIAGNOSTICS)
                          , std::source_location site = std::source_location::current()
#endif
                          ) {
#if defined(MSLUG_DEV_DIAGNOSTICS)
        diagnostics::note("frame", stage == NativeFrameStage::precondition ? "Missing ROM data or invalid frame root" :
                          stage == NativeFrameStage::actors ? "Actor segment failed to reach frame boundary" :
                          "Frame step failed before handoff", site);
#endif
        out.ok = false;
        out.failed_stage = stage;
    };
    if (p1_rom.size() < 0x100000U || p2_rom.size() < 0x200000U) { fail(NativeFrameStage::precondition); return; }
    if (read_u32(ram, kFrameRootActorAddress) == 0x0000159EU) {
        // P1 0x00159E..0x0015B9: root actor first-frame init (0x001728 + set handler 0x0015BA).
        const auto at = kFrameRootActorAddress - 0x00100000U;
        ram.bytes[at + 0x6CU] = 0U;
        ram.bytes[at + 0x6DU] = 0U;
        ram.bytes[0x000EU] = 0U;
        ram.bytes[0x000FU] = 0U;
        ram.bytes[0x008EU] = 1U;
        ram.bytes[0x1098U] = 0U;
        ram.bytes[0x1097U] = 0U;
        ram.bytes[0x1096U] = 0U;
        ram.bytes[0x1099U] = ram.bytes[0xFE80U];
        ram.bytes[at + 0U] = 0x00U;
        ram.bytes[at + 1U] = 0x00U;
        ram.bytes[at + 2U] = 0x15U;
        ram.bytes[at + 3U] = 0xBAU;
    }
    if (read_u32(ram, kFrameRootActorAddress) != kFrameRootActorTickAddress) { fail(NativeFrameStage::precondition); return; }

    const auto run_timers = [&](unsigned count) {
        for (unsigned t = 0U; t < count; ++t) {
            if (!run_native_timer_irq_in_work_ram(ram, p1_rom, video_writes)) return false;
        }
        return true;
    };
    const auto run_vblank = [&](const NativeVblankIrqInputs& in) {
        return run_native_vblank_irq_in_work_ram(ram, p1_rom, p2_rom, banks, in, video_writes);
    };

    // 1. The wait: interrupts that arrive during it, until it is over. A VBlank that arrived after the previous
    // frame's scene hand-off may already have set the flag, and the poll then ends the wait at once. A slow VBlank
    // that overruns into the next frame can also deliver a second wait interrupt at PC=0x001656 on RTE before the
    // wait loop executes `bclr #7, 0x10008D` at 0x001650, so every wait interrupt runs before the wait exits.
    std::size_t next = 0U;
    while (next < inputs.irqs.size() && inputs.irqs[next].during_wait) {
        if (!run_vblank(inputs.irqs[next])) { fail(NativeFrameStage::irq); return; }
        ++next;
    }
    // A wait interrupt may also have been run before this call (run_native_vblank_irq_in_work_ram): the poll sees its flag.
    if (poll_and_finish_frame_vblank_in_work_ram(ram).next_pc != 0x0000166EU) { fail(NativeFrameStage::wait); return; }

    // 2. Root input, pause and counters.
    const auto root = run_frame_input_and_root_with_palette_in_work_ram(ram, kFrameRootActorAddress, p1_rom, inputs.ports);
    if (!root.valid_actor || !root.root.valid || root.root.waiting_for_vblank || root.root.counter_trap ||
        root.prelude.pause.entered_pause || root.prelude.pause.opened_debug_menu) {
        fail(NativeFrameStage::root);
        return;
    }

    // 3. The actor pass, with the interrupts that arrived during it applied after the interrupted actor.
    std::uint32_t cursor = kFrameRootActorAddress;
    const auto note_stop = [&](const NativeActorSegmentResult& segment) {
        out.actor_stop = segment.stop;
        out.stop_actor_a6 = segment.next_actor_a6;
        out.stop_handler = segment.next_handler;
    };
    FrameList<const NativeVblankIrqInputs*> render_irqs;
    std::uint32_t last_actor_a6 = 0U;
    std::uint32_t last_actor_ordinal = 0U;
    for (; next < inputs.irqs.size(); ++next) {
        const auto& irq = inputs.irqs[next];
        if (irq.during_wait) { fail(NativeFrameStage::wait); return; }
        const auto target = irq.interrupted_a6;
        // The root's render (after the pass) runs with A6 = the root or, in its sprite staging, an LSPC register
        // pointer (0x3C0000): those interrupts come after every other actor.
        const bool in_render = target == kFrameRootActorAddress || target < 0x00100000U || target >= 0x00110000U ||
            (target & 1U) != 0U;
        if (in_render) {
            render_irqs.push_back(&irq);
            continue;
        }
        if (!render_irqs.empty()) { fail(NativeFrameStage::actors); return; }   // an actor ran after the render began
        if (!irq.before_actor && target == last_actor_a6 &&
            (irq.actor_dispatch_ordinal == 0U || irq.actor_dispatch_ordinal == last_actor_ordinal)) {
            if (!run_vblank(irq)) { fail(NativeFrameStage::irq); return; }
            continue;
        }
        if (irq.actor_dispatch_ordinal != 0U && irq.actor_dispatch_ordinal <= out.handlers_called) {
            fail(NativeFrameStage::actors);
            return;
        }
        const auto prior_limit = irq.actor_dispatch_ordinal == 0U ? inputs.dispatch_limit :
            irq.actor_dispatch_ordinal - out.handlers_called - 1U;
        auto before = run_native_actor_segment_in_work_ram(ram, p1_rom, p2_rom, cursor,
            irq.actor_dispatch_ordinal == 0U ? target : kFrameRootActorAddress, prior_limit, inputs.actor_host, false,
            &video_writes);
        out.handlers_called += before.handlers_called;
        const bool reached_target = irq.actor_dispatch_ordinal == 0U ? before.stop == NativeActorSegmentStop::boundary :
            before.stop == NativeActorSegmentStop::dispatch_limit && before.next_actor_a6 == target;
        if (!reached_target) {
            note_stop(before);
            fail(NativeFrameStage::actors);
            return;
        }
        cursor = before.returned_actor_a6;
        if (!irq.before_actor) {
            auto self = run_native_actor_segment_in_work_ram(ram, p1_rom, p2_rom, cursor,
                kFrameRootActorAddress, 1U, inputs.actor_host, false, &video_writes);
            out.handlers_called += self.handlers_called;
            if (self.handlers_called != 1U) {
                note_stop(self);
                fail(NativeFrameStage::actors);
                return;
            }
            cursor = self.returned_actor_a6;
            last_actor_a6 = target;
            last_actor_ordinal = irq.actor_dispatch_ordinal;
        } else {
            last_actor_a6 = 0U;
            last_actor_ordinal = 0U;
        }
        if (!run_vblank(irq)) { fail(NativeFrameStage::irq); return; }
    }
    auto rest = run_native_actor_segment_in_work_ram(ram, p1_rom, p2_rom, cursor, kFrameRootActorAddress,
        inputs.dispatch_limit, inputs.actor_host, false, &video_writes);
    out.handlers_called += rest.handlers_called;
    if (rest.stop != NativeActorSegmentStop::boundary) {
        note_stop(rest);
        fail(NativeFrameStage::actors);
        return;
    }

    if (inputs.stop_before_render) { out.ok = true; return; }
    if (!render_frame_root(ram, p1_rom, p2_rom, banks, render_irqs, out, video_writes)) return;

    // 4. Raster interrupts that arrived while the actors ran.
    if (!run_timers(inputs.late_timers)) { fail(NativeFrameStage::timers); return; }
    out.ok = true;
}
}  // namespace

NativeFrameResult render_native_frame_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, NeoGeoPaletteBanks& banks, std::vector<NativeFrameVideoWrite>& video_writes) {
    NativeFrameResult out{};
    out.ok = render_frame_root(ram, p1_rom, p2_rom, banks, {}, out, video_writes);
    return out;
}

bool finish_native_list_wait_in_work_ram(CartridgeRam& ram, std::uint8_t d0_low, std::vector<NativeFrameVideoWrite>& video_writes) {
    if (!swap_lspc_sprite_lists_in_work_ram(ram)) return false;
    video_writes.push_back({0x003A0001U, d0_low, 1U});
    return enter_frame_root_wait(ram, video_writes);
}

NativeFrameResult run_native_frame_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, NeoGeoPaletteBanks& banks, const NativeFrameInputs& inputs) {
    NativeFrameResult out{};
    run_native_frame_impl(ram, p1_rom, p2_rom, banks, inputs, out, out.video_writes);
    return out;
}

NativeFrameResult run_native_frame_in_work_ram(CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
    std::span<const std::uint8_t> p2_rom, NeoGeoPaletteBanks& banks, const NativeFrameInputs& inputs,
    std::vector<NativeFrameVideoWrite>& video_writes_out) {
    NativeFrameResult out{};
    run_native_frame_impl(ram, p1_rom, p2_rom, banks, inputs, out, video_writes_out);
    return out;
}

}  // namespace mslug2::recomp
