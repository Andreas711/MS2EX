#include "support.h"

int stage_scheduler() {
    // Slice V: Frame Scheduler VBlank Stack, VBlank Game Tick (0x001450), Root Frame Actor & Pause Subsystem
    {
        const auto put32 = [](CartridgeRam& r, std::uint32_t addr, std::uint32_t val) {
            const auto off = static_cast<std::size_t>(addr - 0x00100000U);
            r.bytes[off] = static_cast<std::uint8_t>(val >> 24U);
            r.bytes[off + 1U] = static_cast<std::uint8_t>(val >> 16U);
            r.bytes[off + 2U] = static_cast<std::uint8_t>(val >> 8U);
            r.bytes[off + 3U] = static_cast<std::uint8_t>(val);
        };
        const auto get16 = [](const CartridgeRam& r, std::uint32_t addr) -> std::uint16_t {
            const auto off = static_cast<std::size_t>(addr - 0x00100000U);
            return static_cast<std::uint16_t>((static_cast<std::uint16_t>(r.bytes[off]) << 8U) |
                                              r.bytes[off + 1U]);
        };
        const auto get32 = [](const CartridgeRam& r, std::uint32_t addr) -> std::uint32_t {
            const auto off = static_cast<std::size_t>(addr - 0x00100000U);
            return (static_cast<std::uint32_t>(r.bytes[off]) << 24U) |
                   (static_cast<std::uint32_t>(r.bytes[off + 1U]) << 16U) |
                   (static_cast<std::uint32_t>(r.bytes[off + 2U]) << 8U) |
                   static_cast<std::uint32_t>(r.bytes[off + 3U]);
        };

        // 1. 0x001428 & 0x001450: VBlank callback scheduler stack + 30Hz game tick + busy guard
        auto v_ram_storage = std::make_unique<CartridgeRam>();
        auto& v_ram = *v_ram_storage;
        put32(v_ram, kFrameSchedulerStackTopAddress, kFrameSchedulerStackTopAddress);
        const auto eq1 = enqueue_frame_vblank_callback_in_work_ram(v_ram, 0xAABBCCDDU, 0x00012345U);
        const auto eq2 = enqueue_frame_vblank_callback_in_work_ram(v_ram, 0x11223344U, 0x00067890U,
            std::array<std::uint32_t, 14>{0xD0D0D0D0U, 1U, 2U, 3U, 4U, 5U, 6U, 7U, 8U, 9U, 10U, 11U, 12U, 0xA5A5A5A5U});
        // Entry 1 was saved without registers; give it the game's A5 so the host drain accepts it.
        put32(v_ram, kFrameSchedulerStackTopAddress - 0x40U + 13U * 4U, 0x00108000U);
        if (!eq1.enqueued || eq1.new_stack_ptr_101092 != kFrameSchedulerStackTopAddress - 0x40U ||
            !eq2.enqueued || eq2.new_stack_ptr_101092 != kFrameSchedulerStackTopAddress - 0x80U ||
            get32(v_ram, kFrameSchedulerStackTopAddress - 0x08U) != 0x00012345U ||
            get32(v_ram, kFrameSchedulerStackTopAddress - 0x04U) != 0xAABBCCDDU) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Floor saturation rejects
        auto full_ram_storage = std::make_unique<CartridgeRam>();
        auto& full_ram = *full_ram_storage;
        put32(full_ram, kFrameSchedulerStackTopAddress, kFrameSchedulerStackFloorAddress);
        if (enqueue_frame_vblank_callback_in_work_ram(full_ram, 0x00010000U).enqueued) {
            return stage_failure(__FILE__, __LINE__);
        }
        // ROM layout: continuation at +0x3C, saved A6 at +0x38, D0..A5 at +0x00..+0x37.
        if (get32(v_ram, kFrameSchedulerStackTopAddress - 0x44U) != 0x11223344U ||
            get32(v_ram, kFrameSchedulerStackTopAddress - 0x48U) != 0x00067890U ||
            get32(v_ram, kFrameSchedulerStackTopAddress - 0x80U) != 0xD0D0D0D0U ||
            get32(v_ram, kFrameSchedulerStackTopAddress - 0x4CU) != 0xA5A5A5A5U) {
            return stage_failure(__FILE__, __LINE__);
        }
        {
            // Old model: the frame-ready flag is not set before the two-VBlank cadence.
            auto early_storage = std::make_unique<CartridgeRam>(v_ram);
            auto& early = *early_storage;
            early.bytes[0x008AU] = 0U;
            early.bytes[0x008DU] = 0U;
            const auto r = run_frame_vblank_game_tick_in_work_ram(early, true);
            if (r.reached_30hz_cadence || r.vblank_done_flag_10008d != 0U || early.bytes[0x008DU] != 0U ||
                early.bytes[0x008AU] != 1U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Host composition (P1 0x001450..0x0014E5).
            NeoGeoPaletteBanks tick_banks{};
            std::size_t tick_lspc = 0U;
            const auto sink = [&](std::uint16_t, std::uint16_t) { ++tick_lspc; };
            std::vector<FrameVblankCallbackEntry> seen;
            std::vector<std::uint32_t> pointer_at_call;
            auto host_storage = std::make_unique<CartridgeRam>(v_ram);
            auto& host = *host_storage;
            host.bytes[0x008AU] = 0U;
            host.bytes[0x008CU] = 0U;
            host.bytes[0x008DU] = 0U;
            auto unchanged_storage = std::make_unique<CartridgeRam>(host);
            const auto& unchanged = *unchanged_storage;
            // Non-empty queue without a continuation runner, or no LSPC sink: rejected before mutation.
            if (run_frame_vblank_game_tick_with_hardware_in_work_ram(host, tick_banks, {}, 0U, 0U, sink).valid ||
                run_frame_vblank_game_tick_with_hardware_in_work_ram(host, tick_banks, {}, 0U, 0U, {}).valid ||
                host.bytes != unchanged.bytes) {
                return stage_failure(__FILE__, __LINE__);
            }
            // An entry whose saved A5 is not 0x108000 would make the ROM store the pointer elsewhere.
            if (run_frame_vblank_game_tick_with_hardware_in_work_ram(host, tick_banks, {}, 0U, 0U, sink,
                    [](const FrameVblankCallbackEntry&) {}).valid || host.bytes != unchanged.bytes) {
                return stage_failure(__FILE__, __LINE__);
            }
            put32(host, kFrameSchedulerStackTopAddress - 0x80U + 13U * 4U, 0x00108000U);
            const auto runner = [&](const FrameVblankCallbackEntry& entry) {
                seen.push_back(entry);
                pointer_at_call.push_back(get32(host, kFrameSchedulerStackTopAddress));
            };
            // First VBlank: counter 0 -> 1, palette flush, no sprite flush, no drain, no ready flag.
            const auto first = run_frame_vblank_game_tick_with_hardware_in_work_ram(
                host, tick_banks, {}, 0U, 0x5AU, sink, runner);
            if (!first.valid || !first.counter_incremented || first.sprite_flush_called || first.callbacks_run != 0U ||
                first.frame_ready_set || first.watchdog_kicks != 2U || host.bytes[0x008AU] != 1U ||
                host.bytes[0x008DU] != 0U || host.bytes[0x008CU] != 0U || host.bytes[0x5AFDU] != 0x5AU ||
                get32(host, kFrameSchedulerStackTopAddress) != kFrameSchedulerStackTopAddress - 0x80U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Second VBlank with nothing staged: the sprite flush returns carry clear, so still no drain.
            const auto unstaged = run_frame_vblank_game_tick_with_hardware_in_work_ram(
                host, tick_banks, {}, 0U, 0U, sink, runner);
            if (!unstaged.valid || !unstaged.sprite_flush_called || unstaged.sprites.carry_flushed ||
                unstaged.callbacks_run != 0U || host.bytes[0x008DU] != 0U || host.bytes[0x008AU] != 2U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Staged buffer: flush, drain both continuations newest first, set ready, dispatch coin sound.
            const auto staged = (host.bytes[kLspcActiveRenderBufferFlagAddress - 0x100000U] & 0x80U) != 0U ?
                kLspcRenderBuffer0BaseAddress : kLspcRenderBuffer1BaseAddress;
            host.bytes[staged - 0x100000U + kLspcRenderBufferReadyFlagOffset] = 1U;
            host.bytes[0xF002U] = 0x80U;
            const auto flushed = run_frame_vblank_game_tick_with_hardware_in_work_ram(
                host, tick_banks, {}, 0U, 0U, sink, runner);
            if (!flushed.valid || !flushed.sprites.carry_flushed || flushed.callbacks_run != 2U ||
                !flushed.frame_ready_set || host.bytes[0x008DU] != 0xFFU || seen.size() != 2U ||
                seen[0].continuation_address != 0x11223344U || seen[0].saved_a6 != 0x00067890U ||
                seen[0].d0_a5[0] != 0xD0D0D0D0U || seen[0].d0_a5[13] != 0x00108000U ||
                seen[0].entry_address != kFrameSchedulerStackTopAddress - 0x80U ||
                seen[1].continuation_address != 0xAABBCCDDU || seen[1].saved_a6 != 0x00012345U ||
                pointer_at_call != std::vector<std::uint32_t>{kFrameSchedulerStackTopAddress - 0x40U,
                                                              kFrameSchedulerStackTopAddress} ||
                flushed.watchdog_kicks != 4U || flushed.layers_emitted != std::array<bool, 4>{} ||
                !flushed.sound.valid || flushed.sound.command != std::optional<std::uint8_t>{0x0FU} ||
                host.bytes[0xF002U] != 0U || host.bytes[0x008CU] != 0U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // P1 0x09AC50: only layers with +0x80 bit 0 and a non-negative +0x2A base emit 64 writes.
            auto layers_storage = std::make_unique<CartridgeRam>();
            auto& layers = *layers_storage;
            layers.bytes[0xD5BEU + 0x80U] = 1U;
            layers.bytes[0xD5BEU + 0x2BU] = 0x10U;
            layers.bytes[0xE6CAU + 0x80U] = 1U;
            layers.bytes[0xE6CAU + 0x2AU] = 0x80U;
            std::vector<std::pair<std::uint16_t, std::uint16_t>> layer_writes;
            const auto emitted = emit_stage_layers_lspc_in_work_ram(
                layers, [&](std::uint16_t a, std::uint16_t v) { layer_writes.emplace_back(a, v); });
            if (emitted != std::array<bool, 4>{false, true, false, false} || layer_writes.size() != 64U ||
                layer_writes.front().first != 0x8411U || layer_writes[1].first != 0x8211U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Busy guard: counter still advances, then nothing else runs.
            host.bytes[0x008CU] = 0x80U;
            const auto busy = run_frame_vblank_game_tick_with_hardware_in_work_ram(
                host, tick_banks, {}, 0U, 0U, sink, runner);
            if (!busy.valid || !busy.reentered_busy || busy.sprite_flush_called || host.bytes[0x008AU] != 4U ||
                host.bytes[0x008CU] != 0x80U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Saturated counter: no store and no watchdog write.
            host.bytes[0x008AU] = 0xFFU;
            const auto saturated = run_frame_vblank_game_tick_with_hardware_in_work_ram(
                host, tick_banks, {}, 0U, 0U, sink, runner);
            if (!saturated.valid || saturated.counter_incremented || saturated.watchdog_kicks != 0U ||
                host.bytes[0x008AU] != 0xFFU) {
                return stage_failure(__FILE__, __LINE__);
            }
        }
        // Raster shimmer callbacks (P1 0x0537D6..0x053B61).
        {
            auto rs_storage = std::make_unique<CartridgeRam>();
            auto& rs = *rs_storage;
            const auto w16 = [&](std::uint32_t addr, std::uint16_t value) {
                rs.bytes[addr - 0x00100000U] = static_cast<std::uint8_t>(value >> 8U);
                rs.bytes[addr - 0x00100000U + 1U] = static_cast<std::uint8_t>(value);
            };
            const auto r16 = [&](std::uint32_t addr) {
                return static_cast<std::uint16_t>((rs.bytes[addr - 0x00100000U] << 8U) | rs.bytes[addr - 0x00100000U + 1U]);
            };
            install_raster_shimmer_callbacks_in_work_ram(rs);
            if (r16(0x00100006U) != 0x0005U || r16(0x00100008U) != 0x37ECU ||
                r16(0x0010000AU) != 0x0005U || r16(0x0010000CU) != 0x3A9EU) {
                return stage_failure(__FILE__, __LINE__);
            }
            using Write = std::pair<std::uint32_t, std::uint16_t>;
            std::vector<Write> writes;
            const auto sink = [&](std::uint32_t a, std::uint16_t v) { writes.emplace_back(a, v); };
            // Armed: budget 0x216 - 0x10 - 0x50 = 0x1B6; wobble from D2 = 3 and state 1/1.
            w16(0x00100012U, 0x1200U);
            w16(0x0010D5D6U, 0x0010U);
            w16(0x00105BE2U, 0x0001U);
            w16(0x00105BE4U, 0x0001U);
            w16(0x0010D5E8U, 0x0100U);
            w16(0x0010D5D2U, 0x0028U);  // first column -((0x28 + 8) >> 4) & 0x1F = 29
            w16(0x0010D5FEU + 29U * 2U, 0x0011U);
            w16(0x0010D5FEU + 30U * 2U, 0x0022U);
            w16(0x0010D5FEU + 31U * 2U, 0x0033U);
            w16(0x0010D5FEU, 0x0044U);
            const auto armed = run_raster_shimmer_vblank_in_work_ram(rs, 0x00000003U, sink);
            if (!armed.timer_armed || armed.line_budget_105be8 != 0x01B6U || r16(0x00105BE8U) != 0x01B6U ||
                writes != std::vector<Write>{{0x003C0006U, 0x12A0U}, {0x003C0008U, 0U}, {0x003C000AU, 0x0600U},
                                             {0x003C0006U, 0x12B0U}} ||
                r16(0x00105BE2U) != 0xE006U || r16(0x00105BE4U) != 0x000AU || r16(0x00105BE6U) != 0x000AU ||
                r16(0x00105BEAU) != 0x831EU || r16(0x00105BECU) != 0x0811U ||
                r16(0x00105BEEU) != 0x831FU || r16(0x00105BF0U) != 0x0822U ||
                r16(0x00105BF6U) != 0x8301U || r16(0x00105BF8U) != 0x0844U ||
                r16(0x00105BEAU + 20U * 4U) != 0x8312U || r16(0x00105BEAU + 21U * 4U) != 0U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Its cycles beyond an RTS: 1,744 when it arms the timer, and two for each place of the rotations by 1 and by 0x8002.
            if (rs.cycles != 1744U + 2U * (1U + 2U)) return stage_failure(__FILE__, __LINE__);
            // Budget 0 disarms (signed > 0 test); the 0x100001 flag selects base 0x238 instead.
            writes.clear();
            w16(0x0010D5D6U, 0x01C6U);
            const auto disarmed = run_raster_shimmer_vblank_in_work_ram(rs, 0U, sink);
            if (disarmed.timer_armed || r16(0x00105BE8U) != 0x01B6U ||
                writes != std::vector<Write>{{0x003C0006U, 0x12A0U}} || (rs.bytes[0x0013U] & 0x10U) != 0U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // 1,636 when it does not, with rotations by 10 and by 0x1B3.
            if (rs.cycles != 1750U + 1636U + 2U * (10U + 0x33U)) return stage_failure(__FILE__, __LINE__);
            writes.clear();
            rs.bytes[0x0001U] = 0xFFU;
            if (!run_raster_shimmer_vblank_in_work_ram(rs, 0U, sink).timer_armed || r16(0x00105BE8U) != 0x0022U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Timer: phase byte at 0x105BE6 indexes the 16-byte P1 wobble table; offset = entry << 7.
            std::vector<std::uint8_t> p1(kRasterShimmerWobbleTableAddress + 16U, 0U);
            const std::array<std::uint8_t, 16> wobble{0, 0, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
            std::copy(wobble.begin(), wobble.end(), p1.begin() + kRasterShimmerWobbleTableAddress);
            if (run_raster_shimmer_timer_in_work_ram(rs, p1, {}).valid ||
                run_raster_shimmer_timer_in_work_ram(rs, std::span(p1).first(p1.size() - 1U), sink).valid) {
                return stage_failure(__FILE__, __LINE__);
            }
            writes.clear();
            w16(0x00105BE8U, 0x0010U);
            rs.bytes[0x5BE6U] = 0x02U;
            const auto up = run_raster_shimmer_timer_in_work_ram(rs, p1, sink);
            if (!up.valid || up.budget_expired || up.offset != 0x80 || r16(0x00105BE8U) != 0x000CU ||
                rs.bytes[0x5BE6U] != 0x03U || writes.size() != 42U ||
                writes[0] != Write{0x003C0000U, r16(0x00105BEAU)} ||
                writes[1] != Write{0x003C0002U, static_cast<std::uint16_t>(r16(0x00105BECU) + 0x80U)}) {
                return stage_failure(__FILE__, __LINE__);
            }
            writes.clear();
            rs.bytes[0x5BE6U] = 0x1AU;  // phase 0x1B -> entry 11 = -1
            if (run_raster_shimmer_timer_in_work_ram(rs, p1, sink).offset != -0x80 ||
                writes[1].second != static_cast<std::uint16_t>(r16(0x00105BECU) - 0x80U)) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Fewer than four lines left: borrow, disable the timer bit, no offset.
            writes.clear();
            w16(0x00105BE8U, 0x0002U);
            rs.bytes[0x0013U] |= 0x10U;
            const auto expired = run_raster_shimmer_timer_in_work_ram(rs, p1, sink);
            if (!expired.valid || !expired.budget_expired || expired.offset != 0 || r16(0x00105BE8U) != 0xFFFEU ||
                (rs.bytes[0x0013U] & 0x10U) != 0U || rs.bytes[0x5BE6U] != 0x1BU || writes.size() != 43U ||
                writes[0] != Write{0x003C0006U, r16(0x00100012U)} ||
                writes[2] != Write{0x003C0002U, r16(0x00105BECU)}) {
                return stage_failure(__FILE__, __LINE__);
            }
        }
        // IRQ handler compositions (P1 0x000EDE..0x000FB9).
        {
            auto irq_storage = std::make_unique<CartridgeRam>();
            auto& irq = *irq_storage;
            using Write = std::pair<std::uint32_t, std::uint16_t>;
            std::vector<Write> writes;
            std::vector<std::string> calls;
            std::uint16_t mode = 0x0008U;
            bool fail_tick = false;
            IrqHandlerHost host{};
            host.reg_write = [&](std::uint32_t a, std::uint16_t v) { writes.emplace_back(a, v); };
            host.read_lspc_mode = [&] { calls.emplace_back("mode"); return mode; };
            host.run_callback = [&](std::uint32_t cb) {
                calls.emplace_back("cb" + std::to_string(cb));
                irq.bytes[0x0010U] = 0x99U;  // callees may move the mirrors; the handler restores them
                irq.bytes[0x0015U] = 0x00U;
                return true;
            };
            host.run_game_tick = [&] { calls.emplace_back("tick"); return !fail_tick; };
            host.run_system_io = [&] { calls.emplace_back("io"); return true; };
            // Missing services are rejected before any write.
            IrqHandlerHost partial = host;
            partial.run_system_io = {};
            if (run_irq_vblank_with_host_in_work_ram(irq, partial).valid || !writes.empty()) return stage_failure(__FILE__, __LINE__);
            // BIOS still owns the machine (0x10FD80 bit 7 clear): acknowledge, then SYSTEM_INT1.
            const auto bios = run_irq_vblank_with_host_in_work_ram(irq, host);
            if (!bios.valid || bios.game_running || writes != std::vector<Write>{{0x003C000CU, 0x0004U}} ||
                !calls.empty()) {
                return stage_failure(__FILE__, __LINE__);
            }
            writes.clear();
            const auto bios_timer = run_irq_timer_with_host_in_work_ram(irq, host);
            if (!bios_timer.valid || bios_timer.game_running || writes != std::vector<Write>{{0x003C000CU, 0x0002U}} ||
                !calls.empty()) {
                return stage_failure(__FILE__, __LINE__);
            }
            irq.bytes[0xFD80U] = 0x80U;
            irq.bytes[0x0010U] = 0x12U; irq.bytes[0x0011U] = 0x34U;
            irq.bytes[0x0014U] = 0x00U; irq.bytes[0x0015U] = 0x01U;
            irq.bytes[0x0008U] = 0x0DU; irq.bytes[0x0009U] = 0xACU;  // [0x100006] = 0x00000DAC
            irq.bytes[0x000CU] = 0x3AU; irq.bytes[0x000DU] = 0x9EU;  // [0x10000A] = 0x00003A9E
            writes.clear();
            const auto vblank = run_irq_vblank_with_host_in_work_ram(irq, host);
            if (!vblank.valid || !vblank.game_running || vblank.callback != 0x0DACU || vblank.pal_flag_100001 != 0xFFU ||
                irq.bytes[0x0001U] != 0xFFU || irq.bytes[0x0010U] != 0x12U || irq.bytes[0x0015U] != 0x01U ||
                calls != std::vector<std::string>{"cb3500", "tick", "io", "mode"} ||
                writes != std::vector<Write>{{0x003C000CU, 0x0004U}, {0x003C0004U, 0U}, {0x002FFFF0U, 0x0001U},
                                             {0x003C0000U, 0x1234U}}) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Vector 0x6C acknowledges with 6; bit 3 clear in the 0x3C0006 read clears 0x100001.
            writes.clear(); calls.clear(); mode = 0x0000U;
            if (!run_irq_vblank_with_host_in_work_ram(irq, host, 0x0006U).valid || irq.bytes[0x0001U] != 0U ||
                writes.front() != Write{0x003C000CU, 0x0006U}) {
                return stage_failure(__FILE__, __LINE__);
            }
            // A failing callee leaves the epilogue unrun.
            writes.clear(); calls.clear(); fail_tick = true;
            if (run_irq_vblank_with_host_in_work_ram(irq, host).valid || writes.size() != 1U ||
                calls != std::vector<std::string>{"cb3500", "tick"} || irq.bytes[0x0010U] != 0x99U) {
                return stage_failure(__FILE__, __LINE__);
            }
            irq.bytes[0x0010U] = 0x12U; irq.bytes[0x0015U] = 0x01U;
            writes.clear(); calls.clear();
            const auto timer = run_irq_timer_with_host_in_work_ram(irq, host);
            if (!timer.valid || !timer.game_running || timer.callback != 0x3A9EU ||
                calls != std::vector<std::string>{"cb15006"} || irq.bytes[0x0010U] != 0x12U ||
                writes != std::vector<Write>{{0x003C000CU, 0x0002U}, {0x003C0004U, 0U}, {0x002FFFF0U, 0x0001U},
                                             {0x003C0000U, 0x1234U}}) {
                return stage_failure(__FILE__, __LINE__);
            }
        }
        // Stage layer scroll streaming on work RAM (P1 0x0966F4.., 0x096C62..0x096E7B, 0x096F36.., 0x09B3C6..).
        {
            auto sl_storage = std::make_unique<CartridgeRam>();
            auto& sl = *sl_storage;
            std::vector<std::uint8_t> sp1(0x1000U, 0U), sp2(0x101000U, 0U);
            const auto p1w16 = [&](std::size_t o, std::uint16_t v) { sp1[o] = static_cast<std::uint8_t>(v >> 8U); sp1[o + 1U] = static_cast<std::uint8_t>(v); };
            const auto p1w32 = [&](std::size_t o, std::uint32_t v) { p1w16(o, static_cast<std::uint16_t>(v >> 16U)); p1w16(o + 2U, static_cast<std::uint16_t>(v)); };
            const auto w16 = [&](std::uint32_t a, std::uint16_t v) { sl.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U); sl.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v); };
            const auto w32 = [&](std::uint32_t a, std::uint32_t v) { w16(a, static_cast<std::uint16_t>(v >> 16U)); w16(a + 2U, static_cast<std::uint16_t>(v)); };
            const auto r16 = [&](std::uint32_t a) { return static_cast<std::uint16_t>((sl.bytes[a - 0x100000U] << 8U) | sl.bytes[a - 0x100000U + 1U]); };
            const auto r32 = [&](std::uint32_t a) { return (static_cast<std::uint32_t>(r16(a)) << 16U) | r16(a + 2U); };
            // Descriptor at P1 0x100: map 0x200000, terrain 0x200800 (P2 bank 1), 8 columns x 4 rows.
            p1w32(0x100U, 0x00200000U); p1w32(0x104U, 0x00200800U); p1w16(0x108U, 8U); p1w16(0x10AU, 4U);
            // Height records at P1 0x200: [0, top 2, 5], [3, top -2, 0x20], [0xFFFF sentinel].
            p1w16(0x200U, 0U); sp1[0x202U] = 0x02U; sp1[0x203U] = 0x05U;
            p1w16(0x204U, 3U); sp1[0x206U] = 0xFEU; sp1[0x207U] = 0x20U;
            p1w16(0x208U, 0xFFFFU);
            for (std::uint32_t x = 0; x < 8U; ++x) for (std::uint32_t y = 0; y < 4U; ++y) {
                const auto cell = 0x100000U + (x * 4U + y) * 4U;
                sp2[cell] = 0x10U; sp2[cell + 1U] = static_cast<std::uint8_t>(x * 16U + y);
                sp2[cell + 2U] = 0x01U; sp2[cell + 3U] = static_cast<std::uint8_t>(y);
                for (std::uint32_t k = 0; k < 4U; ++k) sp2[0x100800U + (x * 4U + y) * 4U + k] = static_cast<std::uint8_t>(x * 16U + y * 4U + k);
            }
            constexpr std::uint32_t L = 0x0010C538U;
            w16(0x00100014U, 1U);
            w32(L + 0x2CU, 0x100U); w32(L + 0x3CU, 0x200U); w16(L + 0x2AU, 0x0010U);
            sl.bytes[L + 0x80U - 0x100000U] = 0x06U;
            using Write = std::pair<std::uint32_t, std::uint16_t>;
            std::vector<Write> hw;
            StageLayerScrollCoverage cover{};
            StageLayerRamContext ctx{sl, sp1, sp2, [&](std::uint32_t a, std::uint16_t v) { hw.emplace_back(a, v); }, &cover};
            // Heights: record 0 gives ((-2) + 1 + origin 0) << 3 = 0xF8 over height 5; record 1 is tall.
            if (!update_stage_layer_column_heights_in_work_ram(ctx, L, 0U, 5U, 0U) || r16(L + 0x40U) != 0xF805U ||
                r16(L + 0x44U) != 0xF805U || r16(L + 0x46U) != 0x0021U || r16(L + 0x48U) != 0x0021U || r32(L + 0x3CU) != 0x204U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Column 8 is outside the map: untouched unless +0x80 bit 3 is set, which clears the height byte.
            w16(L + 0x50U, 0x1234U);
            if (!update_stage_layer_column_heights_in_work_ram(ctx, L, 8U, 1U, 8U) || r16(L + 0x50U) != 0x1234U) return stage_failure(__FILE__, __LINE__);
            sl.bytes[L + 0x80U - 0x100000U] |= 0x08U;
            if (!update_stage_layer_column_heights_in_work_ram(ctx, L, 8U, 1U, 8U) || r16(L + 0x50U) != 0x1200U) return stage_failure(__FILE__, __LINE__);
            sl.bytes[L + 0x80U - 0x100000U] &= static_cast<std::uint8_t>(~0x08U);
            // The cursor walks back to record 0 for column 1; slot 33 wraps to slot 1.
            if (!update_stage_layer_column_heights_in_work_ram(ctx, L, 1U, 1U, 33U) || r32(L + 0x3CU) != 0x200U ||
                r16(L + 0x42U) != 0xF805U || cover.cursor_steps != 2U || cover.height_out_of_map != 2U) {
                return stage_failure(__FILE__, __LINE__);
            }
            if (update_stage_layer_column_heights_in_work_ram(ctx, L, 0U, 0U, 0U)) return stage_failure(__FILE__, __LINE__);  // count 0
            w32(L + 0x3CU, 0U);
            if (!update_stage_layer_column_heights_in_work_ram(ctx, L, 6U, 1U, 6U) || r16(L + 0x4CU) != 0x0021U) return stage_failure(__FILE__, __LINE__);
            w32(L + 0x3CU, 0xFFFFFFFFU);
            w16(L + 0x4CU, 0x5555U);
            if (!update_stage_layer_column_heights_in_work_ram(ctx, L, 6U, 1U, 6U) || r16(L + 0x4CU) != 0x5555U ||
                r32(L + 0x3CU) != 0xFFFFFFFFU) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Rectangle (0,0) 2x2 at ring (0,0): SCB1 row offset ((0xF8 asr 3) + 0) * 2 + 0x3E = 0x3C.
            hw.clear();
            const auto drawn = draw_stage_layer_rect_in_work_ram(ctx, L, 0U, 0U, 2U, 2U, 0U, 0U);
            const std::vector<Write> expected{
                {0x00300001U, 0x22U},
                {0x003C0000U, 0x047CU}, {0x003C0002U, 0x1000U}, {0x003C0000U, 0x047DU}, {0x003C0002U, 0x0100U},
                {0x003C0000U, 0x047EU}, {0x003C0002U, 0x1001U}, {0x003C0000U, 0x047FU}, {0x003C0002U, 0x0101U},
                {0x00300001U, 0x22U},
                {0x003C0000U, 0x04BCU}, {0x003C0002U, 0x1010U}, {0x003C0000U, 0x04BDU}, {0x003C0002U, 0x0100U},
                {0x003C0000U, 0x04BEU}, {0x003C0002U, 0x1011U}, {0x003C0000U, 0x04BFU}, {0x003C0002U, 0x0101U},
                {0x00300001U, 0x00U}, {0x00300001U, 0x00U}};
            const auto t0 = L + 0x86U;
            if (!drawn || !*drawn || hw != expected || sl.bytes[t0 + 0x3EU - 0x100000U] != 0x00U ||
                sl.bytes[t0 + 0x7EU - 0x100000U] != 0x01U || sl.bytes[t0 + 0x3FU - 0x100000U] != 0x02U ||
                sl.bytes[t0 + 0x7FU - 0x100000U] != 0x03U || sl.bytes[t0 + 0x41U - 0x100000U] != 0x07U ||
                sl.bytes[t0 + 0x80U + 0x3EU - 0x100000U] != 0x10U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Clipping: column 8 and a fully negative strip draw nothing; x = -1 trims one column.
            hw.clear();
            const auto out1 = draw_stage_layer_rect_in_work_ram(ctx, L, 8U, 0U, 2U, 2U, 0U, 0U);
            const auto out2 = draw_stage_layer_rect_in_work_ram(ctx, L, 0xFFEU, 0U, 2U, 2U, 0U, 0U);
            if (!out1 || *out1 || !out2 || *out2 || !hw.empty()) return stage_failure(__FILE__, __LINE__);
            const auto trimmed = draw_stage_layer_rect_in_work_ram(ctx, L, 0xFFFU, 0U, 3U, 1U, 0U, 0U);
            if (!trimmed || !*trimmed || hw.size() != 12U || hw[1] != Write{0x003C0000U, 0x04BCU}) return stage_failure(__FILE__, __LINE__);
            // The 68000's cycles: the rectangle 0x0A2920 of Mission 1's boss, 3,672 in MAME, and one that is clipped away at once.
            if (stage_layer_rect_cycles(0x20U, 0x10U, 0x88U, 0x00224200U, 0U, 1U, 8U, 5U, 4U) != 3672U ||
                stage_layer_rect_cycles(0x20U, 0x10U, 0x88U, 0x00224200U, 0U, 0x20U, 8U, 5U, 4U) != 114U) return stage_failure(__FILE__, __LINE__);
            // An explicit descriptor (0x053606 passes 0x0531F6) draws from it whatever the layer's +0x2C holds.
            {
                std::vector<Write> via_layer;
                via_layer.swap(hw);
                w32(L + 0x2CU, 0U);
                const auto direct = draw_stage_layer_rect_with_descriptor_in_work_ram(ctx, L, 0x100U, 0xFFFU, 0U, 3U, 1U, 0U, 0U);
                w32(L + 0x2CU, 0x100U);
                if (!direct || !*direct || hw != via_layer) return stage_failure(__FILE__, __LINE__);
            }
            // -1 sentinels: SCB1 zeros with row offset (0xF8 asr 2) + 0x3E, terrain cleared.
            p1w32(0x100U, 0xFFFFFFFFU); p1w32(0x104U, 0xFFFFFFFFU);
            hw.clear();
            const auto blank = draw_stage_layer_rect_in_work_ram(ctx, L, 0U, 0U, 1U, 1U, 0U, 0U);
            if (!blank || !*blank || hw != std::vector<Write>{{0x00300001U, 0x22U}, {0x003C0000U, 0x047CU}, {0x003C0002U, 0U},
                                                             {0x003C0000U, 0x047DU}, {0x003C0002U, 0U}, {0x00300001U, 0U}} ||
                r16(t0 + 0x3EU) != 0U || r16(t0 + 0x7EU) != 0U || cover.blank_columns != 1U || cover.terrain_clear_columns != 1U) {
                return stage_failure(__FILE__, __LINE__);
            }
            p1w32(0x100U, 0x00200000U); p1w32(0x104U, 0U);
            // Scroll: the window row moves from 0 to 1 (vertical strip, 32 wide, trimmed to the map).
            w32(L + 0x14U, 0xFFC00000U); w32(L + 0x18U, 0x00700000U); w16(L + 0x32U, 0x22U); w32(L + 0x3CU, 0x200U);
            hw.clear();
            const auto before_vertical = cover.vertical;
            if (!update_stage_layer_scroll_in_work_ram(ctx, L) || r16(L + 0x36U) != 1U || r16(L + 0x3AU) != 0U ||
                r16(L + 0x34U) != 0U || cover.vertical != before_vertical + 1U || hw.size() != 8U * 5U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // No descriptor: nothing happens; missing sink is rejected.
            w32(0x0010D5BEU + 0x2CU, 0U); w32(0x0010E644U + 0x2CU, 0U); w32(0x0010E6CAU + 0x2CU, 0U);
            hw.clear();
            if (!update_stage_layers_scroll_in_work_ram(ctx) || !hw.empty()) return stage_failure(__FILE__, __LINE__);
            StageLayerRamContext no_sink{sl, sp1, sp2, {}};
            if (update_stage_layer_scroll_in_work_ram(no_sink, L)) return stage_failure(__FILE__, __LINE__);
        }
        // Stage camera on work RAM (P1 0x09AC82..0x09B17F, 0x09B228..0x09B381).
        {
            auto cr = std::make_unique<CartridgeRam>();
            auto& c = *cr;
            const auto w16 = [&](std::uint32_t a, std::uint16_t v) { c.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U); c.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v); };
            const auto w32 = [&](std::uint32_t a, std::uint32_t v) { w16(a, static_cast<std::uint16_t>(v >> 16U)); w16(a + 2U, static_cast<std::uint16_t>(v)); };
            const auto r16 = [&](std::uint32_t a) { return static_cast<std::uint16_t>((c.bytes[a - 0x100000U] << 8U) | c.bytes[a - 0x100000U + 1U]); };
            const auto r32 = [&](std::uint32_t a) { return (static_cast<std::uint32_t>(r16(a)) << 16U) | r16(a + 2U); };
            const auto at = [](std::uint32_t offset) { return kStageCameraAddress + offset; };
            const auto no_bounds = [&] { for (std::uint32_t o = 0x67B0U; o <= 0x67B6U; o += 2U) w16(at(o), 0x8000U); };
            w32(at(0x67A0U), 0x12345678U); w16(at(0x67B8U), 7U); w32(at(0x6772U), 1U);
            reset_stage_camera_in_work_ram(c);
            if (r32(at(0x67A0U)) != 0U || r16(at(0x67B8U)) != 0U || r32(at(0x67BEU)) != 0xFFFFFFFFU || r32(at(0x676AU)) != 0U ||
                r32(at(0x676EU)) != 0x01000000U || r32(at(0x678AU)) != 0x01000000U || r32(at(0x6772U)) != 0U) {
                return stage_failure(__FILE__, __LINE__);
            }
            set_stage_camera_position_in_work_ram(c, 0x0010U, 0x0020U);
            if (r32(at(0x6790U)) != 0x100000U || r32(at(0x67ACU)) != 0x200000U || r32(at(0x676AU)) != 0xFFF00000U ||
                r32(at(0x676EU)) != 0x00E00000U || r32(at(0x6786U)) != 0xFFF00000U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Path progress and points: length 0x50000, origin (0x100000, 0x200000).
            w32(at(0x67A4U), 0x50000U);
            if (stage_camera_path_progress(c, 0x120000U, 0U) != 0x50000U || stage_camera_path_progress(c, 0x0E0000U, 0U) != 0x30000U ||
                stage_camera_path_progress(c, 0U, 0U) != 0U) {
                return stage_failure(__FILE__, __LINE__);
            }
            w16(at(0x67B8U), 1U);
            if (stage_camera_path_progress(c, 0x120000U, 0U) != 0x30000U) return stage_failure(__FILE__, __LINE__);
            w16(at(0x67B8U), 3U);
            if (stage_camera_path_progress(c, 0U, 0x220000U) != 0x30000U) return stage_failure(__FILE__, __LINE__);
            const std::array<std::pair<std::uint32_t, std::uint32_t>, 8> points{{
                {0x0E0000U, 0x200000U}, {0x120000U, 0x200000U}, {0x100000U, 0x1E0000U}, {0x100000U, 0x220000U},
                {0x0E0000U, 0x1F8000U}, {0x0E0000U, 0x1E0000U}, {0x0E0000U, 0x208000U}, {0x0E0000U, 0x220000U}}};
            for (std::uint16_t mode = 0; mode < 8U; ++mode) {
                w16(at(0x67B8U), mode);
                const auto point = stage_camera_path_point(c, 0x30000U);
                if (!point || point->x_d2 != points[mode].first || point->y_d3 != points[mode].second) return stage_failure(__FILE__, __LINE__);
            }
            w16(at(0x67B8U), 8U);
            const auto frozen = std::make_unique<CartridgeRam>(c);
            if (stage_camera_path_point(c, 0x30000U) || follow_stage_camera_in_work_ram(c, 0x10000U, 0U) ||
                tick_stage_camera_layers_in_work_ram(c, 0x10000U, 0U) || rebase_stage_camera_path_in_work_ram(c, 0x30000U) ||
                c.bytes != frozen->bytes) {
                return stage_failure(__FILE__, __LINE__);
            }
            w16(at(0x67B8U), 0U);
            if (!rebase_stage_camera_path_in_work_ram(c, 0x30000U) || r32(at(0x67A4U)) != 0x30000U || r32(at(0x67A8U)) != 0x0E0000U ||
                r32(at(0x67ACU)) != 0x200000U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Follow without bounds: (0x10, 0x20) + 1.5 px.
            reset_stage_camera_in_work_ram(c);
            set_stage_camera_position_in_work_ram(c, 0x0010U, 0x0020U);
            no_bounds();
            if (!follow_stage_camera_in_work_ram(c, 0x18000U, 0U) || r32(at(0x6790U)) != 0x118000U || r32(at(0x676AU)) != 0xFFEE8000U ||
                r32(at(0x6772U)) != 0xFFFE8000U || r32(at(0x6798U)) != 0x18000U || r32(at(0x6776U)) != 0U ||
                r32(at(0x6782U)) != 0x00E00000U || r32(at(0x6786U)) != 0xFFF00000U || r16(at(0x67CEU)) != 0x8000U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Right bound 8 px past the path point clamps a large move; left bound -8 px clamps the return.
            w16(at(0x67B4U), 0x0008U);
            if (!follow_stage_camera_in_work_ram(c, 0x80000U, 0U) || r32(at(0x6790U)) != 0x180000U) return stage_failure(__FILE__, __LINE__);
            w16(at(0x67B0U), 0xFFF8U);
            if (!follow_stage_camera_in_work_ram(c, 0xFFE00000U, 0U) || r32(at(0x6790U)) != 0x080000U) return stage_failure(__FILE__, __LINE__);
            // Progress limit with a right-bound override; the camera keeps its old position past the line.
            no_bounds();
            w32(at(0x67A4U), 0x40000U); w32(at(0x67A8U), 0x100000U); w32(at(0x6790U), 0x100000U); w32(at(0x67A0U), 0U);
            set_stage_camera_progress_limit_in_work_ram(c, 0x0001U, 0x8000U, 0x8000U, 0x0002U, 0x8000U);
            if (stage_camera_progress_limit_reached(c) || !follow_stage_camera_in_work_ram(c, 0x1000U, 0U) ||
                r32(at(0x67A0U)) != 0x10000U || r16(at(0x67CAU)) != 0x8000U || r16(at(0x67CEU)) != 0x0002U ||
                r32(at(0x6790U)) != 0x100000U || !stage_camera_progress_limit_reached(c)) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Progress never decreases.
            clear_stage_camera_progress_limit_in_work_ram(c);
            w32(at(0x67A0U), 0x30000U); w32(at(0x6790U), 0x0E0000U);
            if (stage_camera_progress_limit_reached(c) || !follow_stage_camera_in_work_ram(c, 0U, 0U) ||
                r32(at(0x67A0U)) != 0x30000U || r32(at(0x6790U)) != 0x0E0000U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Shake decays with alternating sign and clamps to +/-8 px.
            const std::array<std::pair<std::uint32_t, std::uint32_t>, 4> shakes{{
                {0x80000U, 0xFFF88000U}, {0xFFF88000U, 0x70800U}, {0x100000U, 0xFFF80000U}, {0xFFF00000U, 0x80000U}}};
            for (const auto& [from, to] : shakes) {
                w32(at(0x67D2U), from);
                decay_stage_camera_shake_in_work_ram(c);
                if (r32(at(0x67D2U)) != to) return stage_failure(__FILE__, __LINE__);
            }
            start_stage_camera_shake_in_work_ram(c, true);
            if (r32(at(0x67D2U)) != 0x80000U) return stage_failure(__FILE__, __LINE__);
            start_stage_camera_shake_in_work_ram(c, false);
            if (r32(at(0x67D2U)) != 0x40000U) return stage_failure(__FILE__, __LINE__);
            // Auto-scroll per path mode.
            const std::array<std::tuple<std::uint16_t, std::uint32_t, std::uint32_t, std::uint8_t>, 4> autos{{
                {1U, 0x675EU, 0xFFFD0000U, 1U}, {2U, 0x6762U, 0x00030000U, 2U}, {3U, 0x6762U, 0xFFFD0000U, 2U}, {5U, 0x675EU, 0x00030000U, 1U}}};
            for (const auto& [mode, field, value, flags] : autos) {
                w16(at(0x67B8U), mode); w32(at(field), 0U);
                start_stage_camera_auto_scroll_in_work_ram(c);
                if (r32(at(field)) != value || c.bytes[at(0x675CU) - 0x100000U] != flags || c.bytes[at(0x675DU) - 0x100000U] != 0xFFU) {
                    return stage_failure(__FILE__, __LINE__);
                }
                w32(at(field), 0U);
                start_stage_camera_auto_scroll_in_work_ram(c);  // already scrolling: unchanged
                if (r32(at(field)) != 0U) return stage_failure(__FILE__, __LINE__);
                stop_stage_camera_auto_scroll_in_work_ram(c);
                if (c.bytes[at(0x675CU) - 0x100000U] != 0U || c.bytes[at(0x675DU) - 0x100000U] != 0U) return stage_failure(__FILE__, __LINE__);
            }
            set_stage_camera_auto_flags_in_work_ram(c, 3U);
            stop_stage_camera_auto_scroll_in_work_ram(c);  // not started by 0x09ACC4: flags stay
            if (c.bytes[at(0x675CU) - 0x100000U] != 3U) return stage_failure(__FILE__, __LINE__);
            set_stage_camera_layer_override_in_work_ram(c, 0x10E644U, 0x02U);
            set_stage_camera_layer_override_in_work_ram(c, 0x123456U, 0x7FU);
            if (r32(at(0x6758U)) != 0x00000200U) return stage_failure(__FILE__, __LINE__);
            // Tick: auto-scroll x 2 px replaces d0; layer 1 uses the x override; shake 4 px biases y.
            reset_stage_camera_in_work_ram(c);
            set_stage_camera_position_in_work_ram(c, 0x0010U, 0x0020U);
            no_bounds();
            set_stage_camera_auto_flags_in_work_ram(c, 1U);
            w32(at(0x675EU), 0x20000U); w32(at(0x6758U), 0x00000000U); c.bytes[at(0x6759U) - 0x100000U] = 1U;
            w32(at(0x6750U), 0x12300U); w32(at(0x67D2U), 0x40000U);
            w16(0x10C538U + 0x26U, 0x0100U); w16(0x10C538U + 0x28U, 0x0080U);
            w16(0x10D5BEU + 0x26U, 0x0002U); w16(0x10D5BEU + 0x28U, 0x0000U);
            if (!tick_stage_camera_layers_in_work_ram(c, 0x5555U, 0U) || r32(at(0x6790U)) != 0x120000U ||
                r32(0x10C538U + 0x08U) != 0xFFFE0000U || r32(0x10C538U + 0x0CU) != 0x20000U ||
                r32(0x10D5BEU + 0x08U) != 0x246U || r32(0x10D5BEU + 0x0CU) != 0U || r32(at(0x6782U)) != 0x00E40000U ||
                r32(at(0x67D2U)) != 0xFFFC4000U) {
                return stage_failure(__FILE__, __LINE__);
            }
        }
        // Camera script interpreter and layer commands on work RAM (P1 0x09B382..0x09B663 and callees).
        {
            auto cr = std::make_unique<CartridgeRam>();
            auto& c = *cr;
            std::vector<std::uint8_t> sp1(0x1000U, 0U), sp2(0x101000U, 0U);
            const auto p16 = [&](std::size_t o, std::uint16_t v) { sp1[o] = static_cast<std::uint8_t>(v >> 8U); sp1[o + 1U] = static_cast<std::uint8_t>(v); };
            const auto p32 = [&](std::size_t o, std::uint32_t v) { p16(o, static_cast<std::uint16_t>(v >> 16U)); p16(o + 2U, static_cast<std::uint16_t>(v)); };
            const auto w16 = [&](std::uint32_t a, std::uint16_t v) { c.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U); c.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v); };
            const auto w32 = [&](std::uint32_t a, std::uint32_t v) { w16(a, static_cast<std::uint16_t>(v >> 16U)); w16(a + 2U, static_cast<std::uint16_t>(v)); };
            const auto r16 = [&](std::uint32_t a) { return static_cast<std::uint16_t>((c.bytes[a - 0x100000U] << 8U) | c.bytes[a - 0x100000U + 1U]); };
            const auto r32 = [&](std::uint32_t a) { return (static_cast<std::uint32_t>(r16(a)) << 16U) | r16(a + 2U); };
            const auto at = [](std::uint32_t offset) { return kStageCameraAddress + offset; };
            using Write = std::pair<std::uint32_t, std::uint16_t>;
            std::vector<Write> hw;
            StageLayerRamContext ctx{c, sp1, sp2, [&](std::uint32_t a, std::uint16_t v) { hw.emplace_back(a, v); }};
            // Script at P1 0x400.
            p16(0x400U, 0x04U); p16(0x402U, 6U); p16(0x404U, 0U);
            p16(0x406U, 0x28U); p16(0x408U, 12U); p16(0x40AU, 0xFFF0U); p16(0x40CU, 0x8000U); p16(0x40EU, 0x0010U); p16(0x410U, 0x8000U);
            p16(0x412U, 0x2CU); p16(0x414U, 8U); p32(0x416U, 0x00A00180U);
            p16(0x41AU, 0x38U); p16(0x41CU, 8U); p32(0x41EU, 0x01020003U);
            p16(0x422U, 0x3CU); p16(0x424U, 6U); sp1[0x426U] = 0U;
            p16(0x428U, 0x10U); p16(0x42AU, 14U); p32(0x42CU, 0x10C538U); p16(0x430U, 0x0100U); p16(0x432U, 0x0080U); sp1[0x434U] = 3U; sp1[0x435U] = 1U;
            p16(0x436U, 0x18U); p16(0x438U, 8U); p32(0x43AU, 0x10C538U);
            p16(0x43EU, 0x1CU); p16(0x440U, 8U); p32(0x442U, 0x10D5BEU);
            p16(0x446U, 0x30U); p16(0x448U, 6U); p16(0x44AU, 0U);
            p16(0x44CU, 0x20U); p16(0x44EU, 8U); p32(0x450U, kRasterShimmerInstallAddress);
            p16(0x454U, 0x24U); p16(0x456U, 6U); p16(0x458U, 0x0001U);
            p16(0x45AU, 0x24U); p16(0x45CU, 6U); p16(0x45EU, 0x0005U);
            w32(at(0x6766U), 0x400U); w32(at(0x67A0U), 0x20000U); w16(0x10D5BEU + 0x2AU, 0x0040U);
            auto result = run_stage_camera_script_in_work_ram(ctx, {});
            if (!result.ok || result.needs_host || result.waits_held != 1U || result.commands[0x24U / 4U] != 2U ||
                result.commands[0x1CU / 4U] != 1U || r32(at(0x6766U)) != 0x45AU || r16(at(0x67B0U)) != 0xFFF0U ||
                r16(at(0x67B4U)) != 0x0010U || r32(at(0x67BAU)) != 0x00A00180U || r32(at(0x6758U)) != 0x01020003U ||
                r16(0x10C538U + 0x26U) != 0x0100U || r16(0x10C538U + 0x28U) != 0x0080U || c.bytes[0x10C538U + 0x80U - 0x100000U] != 0x0FU ||
                r32(at(0x67A4U)) != 0x50000U || r32(at(0x67A8U)) != 0x50000U || c.bytes[0x12U] != 0U || c.bytes[0x13U] != 0x08U ||
                r32(0x10000AU) != kRasterShimmerTimerCallback || r32(0x100006U) != kRasterShimmerVblankCallback || hw.size() != 129U ||
                hw[0] != Write{0x3C0000U, 0x8241U} || hw[1] != Write{0x3C0002U, 0U} || hw[2] != Write{0x3C0000U, 0x8041U} ||
                hw[3] != Write{0x3C0002U, 0x0FFFU} || hw[124] != Write{0x3C0000U, 0x8260U} || hw[128] != Write{0x3C0006U, 0x0008U}) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Held again: idempotent rebase, no hardware writes.
            hw.clear();
            result = run_stage_camera_script_in_work_ram(ctx, {});
            if (!result.ok || result.waits_held != 1U || r32(at(0x6766U)) != 0x45AU || r32(at(0x67A8U)) != 0x50000U || !hw.empty()) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Releasing the wait reaches command 0x40, which rebases and stops without advancing.
            p16(0x460U, 0x40U); p16(0x462U, 0U); p16(0x464U, 0x0002U);
            w32(at(0x67A0U), 0x60000U);
            result = run_stage_camera_script_in_work_ram(ctx, {});
            if (!result.ok || result.waits_held != 0U || r32(at(0x6766U)) != 0x460U || r32(at(0x67A4U)) != 0x20000U ||
                r32(at(0x67A8U)) != 0x20000U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Unknown function pointer: needs a host; everything is rolled back.
            p16(0x500U, 0x3CU); p16(0x502U, 6U); sp1[0x504U] = 0x03U;
            p16(0x506U, 0x20U); p16(0x508U, 8U); p32(0x50AU, 0x00001234U);
            p16(0x50EU, 0x40U); p16(0x510U, 0U); p16(0x512U, 0U);
            w32(at(0x6766U), 0x500U);
            auto snapshot = std::make_unique<CartridgeRam>(c);
            result = run_stage_camera_script_in_work_ram(ctx, {});
            if (result.ok || !result.needs_host || c.bytes != snapshot->bytes) return stage_failure(__FILE__, __LINE__);
            std::uint32_t called = 0U, args = 0U;
            StageCameraScriptHost host{[&](std::uint32_t target, std::uint32_t a0) { called = target; args = a0; return true; }, {}};
            result = run_stage_camera_script_in_work_ram(ctx, host);
            if (!result.ok || called != 0x1234U || args != 0x50EU || c.bytes[at(0x675CU) - 0x100000U] != 3U || r32(at(0x6766U)) != 0x50EU) {
                return stage_failure(__FILE__, __LINE__);
            }
            // 0x10F000 bits 3/4 need the untranslated 0x09B870; an invalid command is rejected.
            c.bytes[0xF000U] = 0x08U;
            snapshot = std::make_unique<CartridgeRam>(c);
            if (run_stage_camera_script_in_work_ram(ctx, {}).ok || c.bytes != snapshot->bytes) return stage_failure(__FILE__, __LINE__);
            c.bytes[0xF000U] = 0U;
            p16(0x520U, 0x44U); p16(0x522U, 6U);
            w32(at(0x6766U), 0x520U);
            if (run_stage_camera_script_in_work_ram(ctx, {}).ok) return stage_failure(__FILE__, __LINE__);
            // Command 0x34: player 1 inside the region and active continues; otherwise the script holds.
            p16(0x530U, 0x34U); p16(0x532U, 0x10U); p32(0x534U, 0x101000U); p16(0x538U, 0x10U); p16(0x53AU, 0x20U); p16(0x53CU, 0x40U); p16(0x53EU, 0x30U);
            p16(0x540U, 0x40U); p16(0x542U, 0U); p16(0x544U, 0U);
            w16(0x101014U, 0x0100U); w16(0x101018U, 0x0080U);
            std::array<std::uint16_t, 5> probe{0x0120U, 0x00B0U, 0U, 0U, 0x8000U};
            StageCameraScriptHost players{{}, [&]() { return std::optional{probe}; }};
            w32(at(0x6766U), 0x530U);
            if (!run_stage_camera_script_in_work_ram(ctx, players).ok || r32(at(0x6766U)) != 0x530U) return stage_failure(__FILE__, __LINE__);  // inactive
            c.bytes[0x101494U + 0x13U - 0x100000U] = 0x40U;
            if (!run_stage_camera_script_in_work_ram(ctx, players).ok || r32(at(0x6766U)) != 0x540U) return stage_failure(__FILE__, __LINE__);
            w32(at(0x6766U), 0x530U);
            probe = {0x0150U, 0x00B0U, 0U, 0U, 0x8000U};  // x - 0x110 = 0x40: outside
            if (!run_stage_camera_script_in_work_ram(ctx, players).ok || r32(at(0x6766U)) != 0x530U) return stage_failure(__FILE__, __LINE__);
            probe = {0x0120U, 0x00B0U, 0U, 0U, 0U};
            if (!run_stage_camera_script_in_work_ram(ctx, players).ok || r32(at(0x6766U)) != 0x530U) return stage_failure(__FILE__, __LINE__);
            // Without a host the native probe (P1 0x08FC02) is used: player 1 slot is not active here.
            w32(0x101494U, 0x0000214AU); w32(0x10153CU, 0x0000214AU);
            if (!run_stage_camera_script_in_work_ram(ctx, {}).ok || r32(at(0x6766U)) != 0x530U) return stage_failure(__FILE__, __LINE__);
            w32(0x101494U, 0x00012345U); c.bytes[0x101494U + 0x78U - 0x100000U] = 1U; c.bytes[0x101494U + 0x79U - 0x100000U] = 1U;
            w16(0x101494U + 0x3CU, 0x0120U); w16(0x101494U + 0x40U, 0x00B0U);
            if (!run_stage_camera_script_in_work_ram(ctx, {}).ok || r32(at(0x6766U)) != 0x540U) return stage_failure(__FILE__, __LINE__);
            w32(0x101494U, 0x0000214AU);
            // Command 0x0C: a terrain-carrying descriptor on layer 0x10E644 traps; otherwise setup.
            p32(0x600U, 0U); p32(0x604U, 0x00000700U);  // descriptor with terrain
            p32(0x610U, 0U); p32(0x614U, 0U);           // descriptor without terrain
            p16(0x550U, 0x0CU); p16(0x552U, 20U); p32(0x554U, 0x10E644U); p16(0x558U, 0x1FFFU); p16(0x55AU, 0x0005U);
            p32(0x55CU, 0x600U); p32(0x560U, 0xFFFFFFFFU);
            p16(0x564U, 0x40U); p16(0x566U, 0U); p16(0x568U, 0U);
            w32(at(0x6766U), 0x550U);
            if (run_stage_camera_script_in_work_ram(ctx, {}).ok) return stage_failure(__FILE__, __LINE__);
            p32(0x55CU, 0x610U);
            c.bytes[0x10E644U + 0x33U - 0x100000U] = 0x09U;
            if (!run_stage_camera_script_in_work_ram(ctx, {}).ok || r32(0x10E644U + 0x2CU) != 0x610U || r16(0x10E644U + 0x30U) != 0xFFFFU ||
                r16(0x10E644U + 0x32U) != 0x0005U || c.bytes[0x10E644U + 0x81U - 0x100000U] != 0x04U || r32(0x10E644U + 0x3CU) != 0xFFFFFFFFU) {
                return stage_failure(__FILE__, __LINE__);
            }
            w32(0x10E644U + 0x2CU, 0U);
            setup_stage_layer_in_work_ram(c, 0x10E644U, 1U, 2U, 0U, 0x700U);
            if (c.bytes[0x10E644U + 0x81U - 0x100000U] != 0U || r32(0x10E644U + 0x3CU) != 0x700U) return stage_failure(__FILE__, __LINE__);
            // Command 0x08: camera position, then every layer positioned at the layer-space camera.
            p16(0x570U, 0x08U); p16(0x572U, 8U); p16(0x574U, 0x0010U); p16(0x576U, 0x0020U);
            p16(0x578U, 0x40U); p16(0x57AU, 0U); p16(0x57CU, 0U);
            w32(at(0x6766U), 0x570U);
            if (!run_stage_camera_script_in_work_ram(ctx, {}).ok || r32(at(0x6790U)) != 0x100000U || r32(0x10C538U) != 0xFFF00000U ||
                r32(0x10E6CAU + 4U) != 0x00E00000U || r32(0x10D5BEU + 8U) != 0U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Command 0x00: palette fade list; the watchdog gets each slot number.
            p16(0x700U, 2U); p16(0x702U, 0x0010U); sp1[0x704U] = 0x33U;
            p16(0x706U, 3U); p16(0x708U, 0xFFFFU); sp1[0x70AU] = 0x44U;
            p16(0x70CU, 0xFFFFU);
            p16(0x580U, 0x00U); p16(0x582U, 8U); p32(0x584U, 0x700U);
            p16(0x588U, 0x40U); p16(0x58AU, 0U); p16(0x58CU, 0U);
            w32(at(0x6766U), 0x580U); w32(0x10924AU + 2U, 0x12345678U);
            hw.clear();
            if (!run_stage_camera_script_in_work_ram(ctx, {}).ok || hw != std::vector<Write>{{0x300001U, 2U}, {0x300001U, 3U}} ||
                r16(0x10923AU) != 0xFFFFU || r32(0x10923CU) != 0x200200U || c.bytes[0x109245U - 0x100000U] != 0x33U ||
                (c.bytes[0x109246U - 0x100000U] & 1U) != 1U || r32(0x10924CU) != 0U || c.bytes[0x109255U - 0x100000U] != 0x44U ||
                (c.bytes[0x109256U - 0x100000U] & 1U) != 0U) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Timer stop with a count, enable, hide with a negative base, redraw without a map.
            hw.clear();
            c.bytes[0x13U] = 0x0FU;
            set_lspc_auto_animation_speed_in_work_ram(c, 5U, ctx.reg_write);
            enable_stage_layer_in_work_ram(c, 0x10E6CAU);
            w16(0x10E6CAU + 0x2AU, 0xFFFFU);
            if (c.bytes[0x12U] != 4U || c.bytes[0x13U] != 0x07U || hw != std::vector<Write>{{0x3C0006U, 0x0407U}} ||
                (c.bytes[0x10E6CAU + 0x80U - 0x100000U] & 1U) != 1U || !hide_stage_layer_sprites_in_work_ram(ctx, 0x10E6CAU) ||
                (c.bytes[0x10E6CAU + 0x80U - 0x100000U] & 1U) != 0U || hw.size() != 1U || !redraw_stage_layer_in_work_ram(ctx, 0x10E6CAU)) {
                return stage_failure(__FILE__, __LINE__);
            }
        }
        // Player-follow camera driver (P1 0x08F980..0x08FAF3, 0x08FC02..0x08FC85).
        {
            auto cr = std::make_unique<CartridgeRam>();
            auto& c = *cr;
            const auto w16 = [&](std::uint32_t a, std::uint16_t v) { c.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U); c.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v); };
            const auto w32 = [&](std::uint32_t a, std::uint32_t v) { w16(a, static_cast<std::uint16_t>(v >> 16U)); w16(a + 2U, static_cast<std::uint16_t>(v)); };
            const auto at = [](std::uint32_t offset) { return kStageCameraAddress + offset; };
            constexpr std::uint32_t p1 = 0x101494U, p2 = 0x10153CU, actor = 0x102000U;
            w16(at(0x67BAU), 0x00A0U); w16(at(0x67BCU), 0x0180U);
            w32(p1, 0x0000214AU); w32(p2, 0x0000214AU);
            auto probe = probe_stage_camera_players(c);
            if (probe.d7 != 0U || probe.d0 != 0xA0U || probe.d3 != 0x180U || stage_camera_follow_delta(c, actor) != std::pair{0U, 0U}) {
                return stage_failure(__FILE__, __LINE__);
            }
            // Respawn-pending player 1 still moves its focus but is not present; player 2 copies it.
            w32(p1, 0x00092C38U); c.bytes[p1 + 0x78U - 0x100000U] = 1U; w16(p1 + 0x3CU, 0x0100U);
            probe = probe_stage_camera_players(c);
            if (probe.d7 != 0U || probe.d0 != 0x100U || probe.d2 != 0x100U || probe.d1 != 0x180U) return stage_failure(__FILE__, __LINE__);
            w32(p1, 0x00012345U);
            probe = probe_stage_camera_players(c);
            if (probe.d7 != 0xFF00U || probe.d2 != 0x100U || probe.d3 != 0x180U) return stage_failure(__FILE__, __LINE__);
            w32(p2, 0x00012345U); c.bytes[p2 + 0x79U - 0x100000U] = 1U; w16(p2 + 0x40U, 0x0190U);
            probe = probe_stage_camera_players(c);
            if (probe.d7 != 0xFFFFU || probe.d0 != 0x100U || probe.d2 != 0xA0U || probe.d3 != 0x190U) return stage_failure(__FILE__, __LINE__);
            w32(p2, 0x0000214AU);
            probe = probe_stage_camera_players(c);
            if (probe.d7 != 0xFF00U) return stage_failure(__FILE__, __LINE__);
            // Player 1 ahead of centre: 0x60 px * 0x3000 clamps to the actor's 0x40000 and eases from +1 px.
            w32(actor + 0x6CU, 0x40000U); w32(at(0x6772U), 0xFFFF0000U); w32(at(0x6776U), 0U);
            if (stage_camera_follow_delta(c, actor) != std::pair{0x1C000U, 0U}) return stage_failure(__FILE__, __LINE__);
            c.bytes[0xF000U] = 0x08U; w16(p1 + 0x3CU, 0x0107U);  // debug snap to 8 px
            if (stage_camera_follow_delta(c, actor) != std::pair{0x1C000U, 0U}) return stage_failure(__FILE__, __LINE__);
            c.bytes[0xF000U] = 0U;
            // Behind centre: trailing margin 0x113 is not reached, so the full -0x80 px applies; the
            // opposite-direction previous velocity eases from zero.
            w16(p1 + 0x3CU, 0x0020U);
            if (stage_camera_follow_delta(c, actor) != std::pair{0xFFFF0000U, 0U}) return stage_failure(__FILE__, __LINE__);
            // Ahead of centre but inside the leading margin: no movement.
            w16(at(0x67BAU), 0x0000U); w16(p1 + 0x3CU, 0x0010U);
            if (stage_camera_follow_delta(c, actor) != std::pair{0U, 0U}) return stage_failure(__FILE__, __LINE__);
            // Vertical: the focus 0x20 px below centre moves by at most that much.
            w16(at(0x67BAU), 0x0010U); c.bytes[p1 + 0x79U - 0x100000U] = 1U; w16(p1 + 0x40U, 0x01A0U);
            w32(actor + 0x6CU, 0x7FFFFFFFU); w32(at(0x6776U), 0U);
            if (stage_camera_follow_delta(c, actor) != std::pair{0U, 0x18000U}) return stage_failure(__FILE__, __LINE__);
        }
        // Player input latch (P1 0x09F0DC..0x09F3BF) and actor category count (0x0906A4).
        {
            auto ram_ptr = std::make_unique<CartridgeRam>();
            auto& r = *ram_ptr;
            const auto w16 = [&](std::uint32_t a, std::uint16_t v) { r.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U); r.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v); };
            const auto w32 = [&](std::uint32_t a, std::uint32_t v) { w16(a, static_cast<std::uint16_t>(v >> 16U)); w16(a + 2U, static_cast<std::uint16_t>(v)); };
            const auto g16 = [&](std::uint32_t a) { return static_cast<std::uint16_t>((r.bytes[a - 0x100000U] << 8U) | r.bytes[a - 0x100000U + 1U]); };
            if (map_player_input_byte(0x00U) != 0x00U || map_player_input_byte(0x1AU) != 0x1AU ||
                map_player_input_byte(0x3FU) != 0xBFU || map_player_input_byte(0xC5U) != 0x45U) return stage_failure(__FILE__, __LINE__);
            constexpr std::uint32_t p1 = 0x00101494U, p2 = 0x0010153CU;
            w32(p1, 0x00012345U); w32(p2, 0x0000214AU);
            // Raw path: first frame A (0x10) and right (0x08) are both new; second frame only the
            // direction stays "new" because direction bits never edge-detect.
            r.bytes[kPlayerInputRawAddress - 0x100000U] = 0x18U;
            if (!latch_player_inputs_in_work_ram(r) || g16(0x10E7D6U) != 0x18U || g16(0x10E7D8U) != 0x18U) return stage_failure(__FILE__, __LINE__);
            if (!latch_player_inputs_in_work_ram(r) || g16(0x10E7D6U) != 0x08U) return stage_failure(__FILE__, __LINE__);
            // One-shot mask removes A from this frame only.
            w16(0x10E7DAU, 0x0010U);
            if (!latch_player_inputs_in_work_ram(r) || g16(0x10E7D8U) != 0x08U || g16(0x10E7DAU) != 0U) return stage_failure(__FILE__, __LINE__);
            if (!latch_player_inputs_in_work_ram(r) || g16(0x10E7D6U) != 0x18U) return stage_failure(__FILE__, __LINE__);
            // Override on an inactive player 2 gives no input; an unknown override fails without change.
            r.bytes[kPlayerInputRawAddress - 0x100000U + 6U] = 0x10U;
            set_player_input_override_in_work_ram(r, 1U, 0x0009F39AU);
            if (!latch_player_inputs_in_work_ram(r) || g16(0x10E7DEU) != 0U) return stage_failure(__FILE__, __LINE__);
            set_player_input_override_in_work_ram(r, 0U, 0x00012340U);
            auto unchanged_storage = std::make_unique<CartridgeRam>(r);
            const auto& unchanged = *unchanged_storage;
            if (latch_player_inputs_in_work_ram(r) || r.bytes != unchanged.bytes) return stage_failure(__FILE__, __LINE__);
            // Walk-to-target generators: player 1 at screen X 0x60, target 0x40 -> walk left (bit 2).
            w16(0x0010E77EU, 0x0100U); w16(0x0010E786U, 0x0100U);
            w16(p1 + 0x3CU, 0x0160U); w16(p1 + 0x44U, 0x0161U); w16(p1 + 0x6EU, 0U); w16(kPlayerInputTargetAddress, 0x0040U);
            r.bytes[p1 + 0x13U - 0x100000U] = 0x40U;
            if (run_player_input_override_in_work_ram(r, 0x0009F2B0U, p1) != 0x04U ||
                run_player_input_override_in_work_ram(r, 0x0009F24AU, p1) != 0x04U ||
                run_player_input_override_in_work_ram(r, 0x0009F2FCU, p1) != 0x04U) return stage_failure(__FILE__, __LINE__);
            r.bytes[p1 + 0x13U - 0x100000U] = 0x00U;  // without +0x13 bit 6 these two give nothing
            if (run_player_input_override_in_work_ram(r, 0x0009F2B0U, p1) != 0U ||
                run_player_input_override_in_work_ram(r, 0x0009F24AU, p1) != 0U ||
                run_player_input_override_in_work_ram(r, 0x0008FBA2U, p1) != map_player_input_byte(0x18U)) return stage_failure(__FILE__, __LINE__);
            // Crossing the target (now 8 px left of it): 0x9F24A clears the override and negates, so
            // it still reports left.
            r.bytes[p1 + 0x13U - 0x100000U] = 0x40U;
            w16(p1 + 0x3CU, 0x0138U); w16(p1 + 0x44U, 0x0141U);
            set_player_input_override_in_work_ram(r, 0U, 0x0009F24AU);
            if (run_player_input_override_in_work_ram(r, 0x0009F24AU, p1) != 0x04U ||
                g16(kPlayerInputOverrideAddress) != 0U || g16(kPlayerInputOverrideAddress + 2U) != 0U) return stage_failure(__FILE__, __LINE__);
            // 0x9F2FC arriving hands over to 0x9F360, which turns toward the requested facing.
            w16(p1 + 0x3CU, 0x0140U);
            if (run_player_input_override_in_work_ram(r, 0x0009F2FCU, p1) != 0U ||
                g16(kPlayerInputOverrideAddress + 2U) != 0xF360U) return stage_failure(__FILE__, __LINE__);
            r.bytes[0xE7EEU] = 0xFFU;
            if (run_player_input_override_in_work_ram(r, 0x0009F360U, p1) != 0x04U) return stage_failure(__FILE__, __LINE__);
            r.bytes[p1 + 0x13U - 0x100000U] |= 0x01U;
            if (run_player_input_override_in_work_ram(r, 0x0009F360U, p1) != 0U) return stage_failure(__FILE__, __LINE__);
            r.bytes[0xE7F6U] = 0x30U;
            if (run_player_input_override_in_work_ram(r, 0x000C5280U, p1) != 0xB0U ||
                run_player_input_override_in_work_ram(r, 0x000BFD72U, p1) != 0U) return stage_failure(__FILE__, __LINE__);
            // Category count over a three-actor ring A -> B -> C -> A starting at A's +0x08 link.
            constexpr std::uint32_t a = 0x00101000U, b = 0x00101100U, c2 = 0x00101200U;
            w32(a + 8U, b); w32(b + 8U, c2); w32(c2 + 8U, a);
            r.bytes[b + 0x67U - 0x100000U] = 2U; r.bytes[c2 + 0x67U - 0x100000U] = 9U;
            r.bytes[0xC32EU + 2U] = 7U; r.bytes[0xC32EU + 5U] = 7U;
            if (count_actor_categories_in_work_ram(r, a) != 2U || r.bytes[0xC32EU + 2U] != 1U || r.bytes[0xC32EU + 5U] != 0U) return stage_failure(__FILE__, __LINE__);
            w32(c2 + 8U, 0x00200000U);
            if (count_actor_categories_in_work_ram(r, a).has_value()) return stage_failure(__FILE__, __LINE__);
        }
        // Player HUD state tick (P1 0x05D974) with vehicle kind (0x0D4320) and pose selection (0x05E9A6).
        {
            auto ram_ptr = std::make_unique<CartridgeRam>();
            auto& r = *ram_ptr;
            const auto w16 = [&](std::uint32_t a, std::uint16_t v) { r.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U); r.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v); };
            const auto w32 = [&](std::uint32_t a, std::uint32_t v) { w16(a, static_cast<std::uint16_t>(v >> 16U)); w16(a + 2U, static_cast<std::uint16_t>(v)); };
            const auto g32 = [&](std::uint32_t a) { std::uint32_t v = 0U; for (int k = 0; k < 4; ++k) v = (v << 8U) | r.bytes[a - 0x100000U + k]; return v; };
            std::vector<std::uint8_t> rom(0x00060000U, 0U);
            for (std::uint32_t i = 0U; i < 15U; ++i) {  // table entry i -> record at 0x5F000 + i*8 holding (i, i, ...)
                const std::uint32_t rec = 0x0005F000U + i * 8U;
                for (int k = 0; k < 4; ++k) rom[kPlayerHudPoseTableOffset + i * 4U + k] = static_cast<std::uint8_t>(rec >> (24 - 8 * k));
                for (std::uint32_t k = 0U; k < 8U; ++k) rom[rec + k] = static_cast<std::uint8_t>(i * 16U + k);
            }
            constexpr std::uint32_t p1 = 0x00101494U, p2 = 0x0010153CU;
            w32(p1, 0x00012345U); w32(p2, 0x0000214AU);
            r.bytes[p1 + 0x91U - 0x100000U] = 2U;
            r.bytes[0x105C98U - 0x100000U] = 0xFFU; w16(0x105C92U, 600U);
            r.bytes[0x105C99U - 0x100000U] = 0xFFU; w16(0x105C94U, 10U);
            w32(kPlayerHudFrameCounterAddress, 0xFFFFFFFFU);
            if (!tick_player_hud_state_in_work_ram(r, rom) || g32(kPlayerHudFrameCounterAddress) != 0U ||
                r.bytes[0x105C98U - 0x100000U] != 0U || r.bytes[0x105C99U - 0x100000U] != 0xFFU ||
                g32(kPlayerHudRecordAddress) != 0x20212223U || g32(kPlayerHudRecordAddress + 8U) != 0x80008000U ||
                g32(kPlayerHudRecordAddress + 12U) != 0U) return stage_failure(__FILE__, __LINE__);
            // A fresh down press while +0x13 bit 6 is set adds 4 to the on-foot pose.
            w16(kPlayerInputLatchAddress, 0x0002U); r.bytes[p1 + 0x13U - 0x100000U] = 0x40U;
            if (select_player_hud_pose_in_work_ram(r, 0U) != 6U) return stage_failure(__FILE__, __LINE__);
            // Vehicles: kind 3 gives pose 0x0C; kind 0 in a live record traps; kind 6 is beyond the table.
            w16(0x0010E882U, 1U); r.bytes[0x0010E882U + 0x21U - 0x100000U] = 3U;
            if (query_player_vehicle_kind_in_work_ram(r, 0U) != 3U || select_player_hud_pose_in_work_ram(r, 0U) != 0x0CU) return stage_failure(__FILE__, __LINE__);
            r.bytes[0x0010E882U + 0x21U - 0x100000U] = 6U;
            auto unchanged_storage = std::make_unique<CartridgeRam>(r);
            const auto& unchanged = *unchanged_storage;
            if (tick_player_hud_state_in_work_ram(r, rom) || r.bytes != unchanged.bytes) return stage_failure(__FILE__, __LINE__);
            r.bytes[0x0010E882U + 0x21U - 0x100000U] = 0U;
            if (query_player_vehicle_kind_in_work_ram(r, 0U).has_value()) return stage_failure(__FILE__, __LINE__);
            // A player without bit 7 of +0x14 clear is not targetable and gets the empty record.
            w16(0x0010E882U, 0U); r.bytes[p1 + 0x14U - 0x100000U] = 0x80U;
            if (!tick_player_hud_state_in_work_ram(r, rom) || g32(kPlayerHudRecordAddress) != 0x80008000U) return stage_failure(__FILE__, __LINE__);
        }
        // Mission checkpoint tick (P1 0x08FEFC) and the composed mission frame (0x08F95C).
        {
            auto ram_ptr = std::make_unique<CartridgeRam>();
            auto& r = *ram_ptr;
            const auto w16 = [&](std::uint32_t a, std::uint16_t v) { r.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U); r.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v); };
            const auto w32 = [&](std::uint32_t a, std::uint32_t v) { w16(a, static_cast<std::uint16_t>(v >> 16U)); w16(a + 2U, static_cast<std::uint16_t>(v)); };
            const auto g32 = [&](std::uint32_t a) { std::uint32_t v = 0U; for (int k = 0; k < 4; ++k) v = (v << 8U) | r.bytes[a - 0x100000U + k]; return v; };
            std::vector<std::uint8_t> rom(0x00060000U, 0U), p2(0x10U, 0U);
            // Records at P1 0x50000 with thresholds (+0x0C of each record = the next record's start) 0x100, 0x200, 0x300.
            for (std::uint32_t i = 0U; i < 3U; ++i) { rom[0x50000U + i * 12U + 12U] = static_cast<std::uint8_t>(i + 1U); }
            w32(kRespawnCheckpointPointerAddress, 0x00050000U);
            w16(0x0010E7A0U, 0x0250U);
            if (!run_mission_checkpoint_tick_in_work_ram(r, rom, p2) || g32(kRespawnCheckpointPointerAddress) != 0x00050000U) return stage_failure(__FILE__, __LINE__);
            r.bytes[kRespawnCheckpointEnableAddress - 0x100000U] = 0xFFU;
            if (!run_mission_checkpoint_tick_in_work_ram(r, rom, p2) || g32(kRespawnCheckpointPointerAddress) != 0x00050018U) return stage_failure(__FILE__, __LINE__);
            w32(kRespawnCheckpointPointerAddress, 0x0005FFF8U);  // threshold read beyond P1 is rejected
            auto before_storage = std::make_unique<CartridgeRam>(r);
            const auto& before = *before_storage;
            if (run_mission_checkpoint_tick_in_work_ram(r, rom, p2) || r.bytes != before.bytes) return stage_failure(__FILE__, __LINE__);
            // A failing step (input override at an unknown function) rejects the whole frame without change.
            w32(0x00101494U, 0x00012345U);
            w32(kPlayerInputOverrideAddress, 0x00012340U);
            auto frame_before_storage = std::make_unique<CartridgeRam>(r);
            const auto& frame_before = *frame_before_storage;
            std::vector<std::pair<std::uint32_t, std::uint16_t>> frame_writes;
            StageLayerRamContext context{r, rom, p2, [&](std::uint32_t a, std::uint16_t v) { frame_writes.emplace_back(a, v); }};
            if (run_mission_frame_in_work_ram(context, 0x00101000U, StageCameraScriptHost{}).ok ||
                r.bytes != frame_before.bytes || !frame_writes.empty()) return stage_failure(__FILE__, __LINE__);
            // Mission director 0x08F6D4: the time-up path (time word 2 while a player lives) and a failing tail are
            // declined without change.
            {
                std::vector<std::uint8_t> big_p1(0x100000U, 0U), big_p2(0x200000U, 0U);
                w32(0x00101000U, kMissionDirectorActorHandler);
                r.bytes[0x0088U] = 2U; r.bytes[0xFDB6U] = 2U; r.bytes[0xF003U] = 1U;   // in game, waiting player, timer on
                w16(0x00101070U, 0x0002U);
                auto director_before_storage = std::make_unique<CartridgeRam>(r);
                const auto& director_before = *director_before_storage;
                if (run_mission_director_actor_in_work_ram(r, big_p1, big_p2, 0x00101000U, 0U).ok ||
                    r.bytes != director_before.bytes) return stage_failure(__FILE__, __LINE__);
                w16(0x00101070U, 0x0100U); r.bytes[0xC327U] = 1U; r.bytes[0xC326U] = 7U;
                auto tail_before_storage = std::make_unique<CartridgeRam>(r);
                const auto& tail_before = *tail_before_storage;
                if (run_mission_director_actor_in_work_ram(r, big_p1, big_p2, 0x00101000U, 0U).ok ||
                    r.bytes != tail_before.bytes) return stage_failure(__FILE__, __LINE__);
                if (!is_native_actor_handler(kMissionDirectorActorHandler)) return stage_failure(__FILE__, __LINE__);
            }
        }
        // Actor animation VM on work RAM (P1 0x002A0E / 0x002A4E) and the GO prompt actor (P1 0x0BE184..0x0BE2C7).
        {
            auto ram_ptr = std::make_unique<CartridgeRam>();
            auto& r = *ram_ptr;
            const auto w16 = [&](std::uint32_t a, std::uint16_t v) { r.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U); r.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v); };
            const auto w32 = [&](std::uint32_t a, std::uint32_t v) { w16(a, static_cast<std::uint16_t>(v >> 16U)); w16(a + 2U, static_cast<std::uint16_t>(v)); };
            const auto g16 = [&](std::uint32_t a) { return static_cast<std::uint16_t>((r.bytes[a - 0x100000U] << 8U) | r.bytes[a - 0x100000U + 1U]); };
            const auto g32 = [&](std::uint32_t a) { return (static_cast<std::uint32_t>(g16(a)) << 16U) | g16(a + 2U); };
            std::vector<std::uint8_t> p1(0x100000U, 0U), p2(0x200000U, 0U);
            // P1 script at 0x50000: sound 0x0041, end. A second script jumps into P2 (crosses windows).
            const std::array<std::uint8_t, 6> script{0x30, 0x00, 0x00, 0x41, 0x28, 0x00};
            std::copy(script.begin(), script.end(), p1.begin() + 0x50000);
            const std::array<std::uint8_t, 6> jump{0x08, 0x00, 0x00, 0x20, 0x00, 0x00};
            std::copy(jump.begin(), jump.end(), p1.begin() + 0x50010);
            constexpr std::uint32_t a6 = 0x00101800U;
            r.bytes[a6 + 0x16U - 0x100000U] = 0x55U; r.bytes[0x5B07U] = 0x77U;
            init_actor_animation_in_work_ram(r, a6, 0x00050000U, 0x0100U);
            if (r.bytes[a6 + 0x16U - 0x100000U] != 0U || g32(a6 + 0x20U) != 0x00050000U || g16(a6 + 0x24U) != 0U ||
                g16(a6 + 0x26U) != 0x0100U || r.bytes[0x5B07U] != 0U) return stage_failure(__FILE__, __LINE__);
            auto tick = tick_actor_animation_in_work_ram(r, p1, p2, a6, 0U);
            if (!tick.ok || !tick.carry || tick.sounds != 1U || tick.draws != 0U || g32(a6 + 0x20U) != 0x00050004U) return stage_failure(__FILE__, __LINE__);
            // End-only segment commits the track without any fallible side effects.
            tick = tick_actor_animation_in_work_ram(r, p1, p2, a6, 0U);
            if (!tick.ok || !tick.carry || tick.sounds || tick.draws || g32(a6 + 0x20U) != 0x00050004U)
                return stage_failure(__FILE__, __LINE__);
            w32(a6 + 0x20U, 0U);
            auto before_none_storage = std::make_unique<CartridgeRam>(r);
            const auto& before_none = *before_none_storage;
            tick = tick_actor_animation_in_work_ram(r, p1, p2, a6, 0U);
            if (!tick.ok || !tick.carry || r.bytes != before_none.bytes) return stage_failure(__FILE__, __LINE__);
            w32(a6 + 0x20U, 0x00050010U);
            auto before_cross_storage = std::make_unique<CartridgeRam>(r);
            const auto& before_cross = *before_cross_storage;
            if (tick_actor_animation_in_work_ram(r, p1, p2, a6, 0U).ok || r.bytes != before_cross.bytes) return stage_failure(__FILE__, __LINE__);

            // GO prompt: entry, then the idle path resets the counter when progress moves.
            w32(kObjectFrameStackSaveAddress, 0x0010F300U);
            w32(a6, 0x000BE184U); w32(a6 + 0x0CU, 0U);
            auto go = run_go_prompt_actor_in_work_ram(r, p1, p2, a6, 0U);
            if (!go.ok || go.prompting || g32(a6) != 0x000BE1E6U || g16(a6 + 0x6EU) != 1U ||
                g16(a6 + 0x1EU) != 0xFFFFU || g32(a6 + 0x20U) != 0x000BDC60U) return stage_failure(__FILE__, __LINE__);
            w16(0x0010E7A0U, 0x0010U);
            go = run_go_prompt_actor_in_work_ram(r, p1, p2, a6, 0U);
            if (!go.ok || g16(a6 + 0x6EU) != 0U || g16(a6 + 0x70U) != 0x0010U) return stage_failure(__FILE__, __LINE__);
            // A targetable player, no enemies and 0xD2 quiet frames: the arrow (table 0x0BE164) plays twice.
            w32(0x00101494U, 0x00093000U);
            p1[0xBE164] = 0x00; p1[0xBE165] = 0x05; p1[0xBE166] = 0x00; p1[0xBE167] = 0x00;
            set_stage_camera_progress_limit_in_work_ram(r, 0x7FFFU, 0x8000U, 0x8000U, 0x8000U, 0x8000U);
            if (stage_camera_progress_limit_reached(r)) return stage_failure(__FILE__, __LINE__);
            w16(a6 + 0x6EU, 0x00D1U);
            go = run_go_prompt_actor_in_work_ram(r, p1, p2, a6, 0U);
            if (!go.ok || !go.prompting || !go.animation.carry || r.bytes[a6 + 0x73U - 0x100000U] != 1U ||
                r.bytes[a6 + 0x72U - 0x100000U] != 0U) return stage_failure(__FILE__, __LINE__);
            go = run_go_prompt_actor_in_work_ram(r, p1, p2, a6, 0U);
            if (!go.ok || !go.prompting || g16(a6 + 0x6EU) != 0x0096U || r.bytes[a6 + 0x73U - 0x100000U] != 0U) return stage_failure(__FILE__, __LINE__);
            // An enemy left (category 3) takes the idle path.
            r.bytes[0xC32EU + 3U] = 1U; w16(a6 + 0x6EU, 0x0100U);
            go = run_go_prompt_actor_in_work_ram(r, p1, p2, a6, 0U);
            if (!go.ok || go.prompting) return stage_failure(__FILE__, __LINE__);
            if (!is_native_actor_handler(0x000BE1E6U) || !is_native_actor_handler(0x000049DCU) ||
                is_native_actor_handler(0x00004B02U)) return stage_failure(__FILE__, __LINE__);
            // Impact effect (P1 0x004C2E / 0x004C82): entry jitters the node and starts +0x78 (a script holding
            // on a 5-tick frame), and the effect stays while on screen.
            constexpr std::uint32_t fx = 0x00101900U;
            p1[0x50020] = 0x00; p1[0x50021] = 0x05;
            seed_p2_rng_in_work_ram(r, 0x4321U);
            w32(fx, 0x00004C2EU); w32(fx + 0x78U, 0x00050020U);
            w16(fx + 0x28U, 0x0050U); w16(fx + 0x2CU, 0x0180U);
            w32(fx + 0x38U, 0U);
            auto fx_r = run_impact_effect_actor_in_work_ram(r, p1, p2, fx, 0U);
            const auto jx = static_cast<std::int16_t>(g16(fx + 0x28U) - 0x0050U), jy = static_cast<std::int16_t>(g16(fx + 0x2CU) - 0x0180U);
            if (!fx_r.ok || fx_r.despawned || fx_r.animation.carry || fx_r.resume_actor_a6 != fx || g32(fx) != 0x00004C82U ||
                g16(fx + 0x64U) != 0xE0EDU || g32(fx + 0x20U) != 0x00050020U || jx < -7 || jx > 8 || jy < -7 || jy > 8)
                return stage_failure(__FILE__, __LINE__);
            if (!is_native_actor_handler(0x00004C82U)) return stage_failure(__FILE__, __LINE__);
            // Drifting particle (P1 0x0D6068 / 0x0D609E): entry clears velocity, then the tick advances motion.
            constexpr std::uint32_t pt = 0x00101A00U;
            const std::array<std::uint8_t, 8> cull{0xFF, 0xE0, 0xFF, 0xF0, 0x00, 0x40, 0x00, 0x30};
            std::copy(cull.begin(), cull.end(), p1.begin() + 0xD650A);
            w32(pt, 0x000D6068U); w32(pt + 0x30U, 0x12345678U);
            w16(pt + 0x28U, 0x00A0U); w16(pt + 0x2CU, 0x0080U); w32(pt + 0x38U, 0U);
            auto pt_r = run_drifting_particle_actor_in_work_ram(r, p1, p2, pt, 0U);
            if (!pt_r.ok || pt_r.despawned || g32(pt) != 0x000D609EU || g32(pt + 0x30U) != 0U || g16(pt + 0x1EU) != 0x1001U ||
                g32(pt + 0x20U) != 0x000D6442U || g16(pt + 0x28U) != 0x00A0U) return stage_failure(__FILE__, __LINE__);
            w32(pt + 0x30U, 0x00020000U);
            pt_r = run_drifting_particle_actor_in_work_ram(r, p1, p2, pt, 0U);
            if (!pt_r.ok || pt_r.despawned || g16(pt + 0x28U) != 0x00A2U) return stage_failure(__FILE__, __LINE__);
            // Breakable scenery idle (P1 0x04A140): no hurtbox descriptor, on screen -> stays; hit bit -> 0x04A208.
            constexpr std::uint32_t sc = 0x00101B00U;
            const std::array<std::uint8_t, 8> sc_box{0xFE, 0x00, 0xFF, 0x00, 0x04, 0x00, 0x02, 0x00};
            std::copy(sc_box.begin(), sc_box.end(), p1.begin() + 0x4A6E0);
            w32(sc, 0x0004A140U); w32(sc + 0x50U, 0U); w32(sc + 0x38U, 0U);
            w16(sc + 0x28U, 0x00A0U); w16(sc + 0x2CU, 0x0080U); r.bytes[sc + 0x58U - 0x100000U] = 7U;
            auto sc_r = run_breakable_scenery_idle_in_work_ram(r, p1, sc);
            if (!sc_r.ok || g32(sc) != 0x0004A140U || r.bytes[sc + 0x58U - 0x100000U] != 0U) return stage_failure(__FILE__, __LINE__);
            r.bytes[sc + 0x14U - 0x100000U] |= 0x80U;
            sc_r = run_breakable_scenery_idle_in_work_ram(r, p1, sc);
            if (!sc_r.ok || g32(sc) != 0x0004A208U) return stage_failure(__FILE__, __LINE__);
            sc_r = run_breakable_scenery_idle_in_work_ram(r, p1, sc);
            if (!sc_r.ok || g32(sc) != 0x0004A0DAU) return stage_failure(__FILE__, __LINE__);  // +0x6E == 0 finishes at 0x04A0DA
            if (!is_native_actor_handler(0x0000214AU) || !is_native_actor_handler(0x0004A140U) ||
                !is_native_actor_handler(0x0004A208U) || !is_native_actor_handler(0x0004A214U)) return stage_failure(__FILE__, __LINE__);
            // Terrain-collision entry P1 0x099D6A with no active terrain object: free motion into the default
            // parent 0x10E76A, bounds disabled, 0x10C364 left at 0xFF; +0x13 bit 3 drops rightward velocity.
            constexpr std::uint32_t tc = 0x00101C00U;
            w32(tc + 0x28U, 0x00500000U); w32(tc + 0x2CU, 0x01800000U);
            w32(tc + 0x30U, 0x00010000U); w32(tc + 0x34U, 0x00020000U); w32(tc + 0x38U, 0U);
            r.bytes[tc + 0x13U - 0x100000U] = 0U; r.bytes[0xC35FU] = 0xFFU; r.bytes[0xC35CU] = 0xFFU;
            auto te = run_terrain_collision_entry_in_work_ram(r, p1, p2, tc);
            if (!te || g32(tc + 0x28U) != 0x00510000U || g32(tc + 0x2CU) != 0x01820000U || g32(tc + 0x30U) != 0x00010000U ||
                g32(tc + 0x38U) != kDefaultTerrainParentAddress || g32(tc + 0x3CU) != 0x00510000U ||
                g32(tc + 0x40U) != 0x01820000U || g16(tc + 0x6AU) != 0x0040U || r.bytes[0xC35FU] != 0U ||
                r.bytes[0xC35CU] != 0U || r.bytes[0xC364U] != 0xFFU || r.bytes[0xC35AU] != 0xFFU) return stage_failure(__FILE__, __LINE__);
            r.bytes[tc + 0x13U - 0x100000U] = 0x08U;
            te = run_terrain_collision_entry_in_work_ram(r, p1, p2, tc);
            if (!te || g32(tc + 0x28U) != 0x00510000U || g32(tc + 0x30U) != 0U || g32(tc + 0x2CU) != 0x01840000U ||
                (r.bytes[tc + 0x13U - 0x100000U] & 0x08U) != 0U) return stage_failure(__FILE__, __LINE__);
            if (run_terrain_collision_entry_in_work_ram(r, p1, p2, 0x0010C380U)) return stage_failure(__FILE__, __LINE__);  // aliases scratch
            // Terrain tag query P1 0x098770: a tag-5 cell in the primary grid is found in the object's frame; a miss
            // restores the point. A dynamic record that only the caller's unknown D2/D3 could select is passed over when
            // its cell has another tag, and rejected without change when it has the wanted one.
            const std::array<std::uint8_t, 8> builtin_list{0x00, 0x10, 0xC5, 0x38, 0x00, 0x10, 0xD5, 0xBE};
            std::copy(builtin_list.begin(), builtin_list.end(), p1.begin() + kBuiltinTerrainListAddress);
            w32(kPrimaryTerrainGridObjectAddress + 0x2CU, 0x00052000U); p1[0x52007] = 1U;
            r.bytes[kPrimaryTerrainGridObjectAddress + terrain_grid_offset(0x0050U, 0x0180U) - 0x100000U] = 0xA0U;
            const auto hit = query_terrain_surface_tag_in_work_ram(r, p1, tc, 0x00500000U, 0x01800000U, 0U, 5U);
            if (!hit || !hit->carry || hit->a0 != kPrimaryTerrainGridObjectAddress || hit->d0 != 0x00500000U ||
                g16(0x0010C36AU) != 5U || g32(0x0010C37EU) != 0x000981F6U) return stage_failure(__FILE__, __LINE__);
            const auto miss = query_terrain_surface_tag_in_work_ram(r, p1, tc, 0x00500000U, 0x01800000U, 0U, 4U);
            if (!miss || miss->carry || miss->d1 != 0x01800000U || miss->a0 != 0U || g16(0x0010C516U) != 8U) return stage_failure(__FILE__, __LINE__);
            w32(0x0010C3B6U + 0x2CU + 0x26U, 0x00052000U);
            const auto dyn_miss = query_terrain_surface_tag_in_work_ram(r, p1, tc, 0x00500000U, 0x01800000U, 0U, 4U);
            if (!dyn_miss || dyn_miss->carry) return stage_failure(__FILE__, __LINE__);
            p1[0x52100U] = 0x0AU; p1[0x52101U] = 0x30U; p1[0x52102U] = 1U; p1[0x52103U] = 1U; p1[0x52104U] = 4U;
            w32(0x0010C3B6U + 0x2CU + 0x26U, 0x00052100U);
            w32(kPrimaryTerrainGridObjectAddress + 0x1CU, 0x00200000U);
            const auto other = query_terrain_surface_tag_in_work_ram(r, p1, tc, 0x00500000U, 0x01800000U, 0U, 4U);
            if (!other || other->carry || g16(0x0010C516U) != 8U) return stage_failure(__FILE__, __LINE__);
            p1[0x52105U] = 4U;
            auto before_dyn_storage = std::make_unique<CartridgeRam>(r);
            const auto& before_dyn = *before_dyn_storage;
            if (query_terrain_surface_tag_in_work_ram(r, p1, tc, 0x00500000U, 0x01800000U, 0U, 4U) ||
                r.bytes != before_dyn.bytes) return stage_failure(__FILE__, __LINE__);
            w32(kPrimaryTerrainGridObjectAddress + 0x1CU, 0U);
            std::fill_n(p1.begin() + 0x52100U, 11, std::uint8_t{0});
            w32(0x0010C3B6U + 0x2CU + 0x26U, 0U);
            w32(kPrimaryTerrainGridObjectAddress + 0x2CU, 0U);
            // Projectile body P1 0x0049DC: box from the table at 0x00499C, no hit, no water, stays on screen.
            // 0x004BE2 (box 0x0039AE) returns to 0x0049DC when nothing was hit.
            constexpr std::uint32_t pj = 0x00101D00U;
            p1[0x499C] = 0x00; p1[0x499D] = 0x05; p1[0x499E] = 0x10; p1[0x499F] = 0x00;
            p1[0x51004] = 0x00; p1[0x51005] = 0x10; p1[0x51006] = 0x00; p1[0x51007] = 0x10;
            p1[0x5100A] = 0xFF; p1[0x5100B] = 0xFF;
            p1[0x39B2] = 0x00; p1[0x39B3] = 0x10; p1[0x39B6] = 0x00; p1[0x39B7] = 0x10; p1[0x39B8] = 0xFF; p1[0x39B9] = 0xFF;
            w32(pj, 0x000049DCU); w32(pj + 0x20U, 0U); r.bytes[pj + 0x6DU - 0x100000U] = 0U;
            w32(pj + 0x28U, 0x00500000U); w32(pj + 0x2CU, 0x01800000U);
            w32(pj + 0x30U, 0x00010000U); w32(pj + 0x34U, 0U); w32(pj + 0x38U, 0U);
            auto pj_r = run_projectile_body_actor_in_work_ram(r, p1, p2, pj, 0U);
            if (!pj_r.ok || pj_r.despawned || pj_r.impacted || pj_r.splashed || pj_r.resume_actor_a6 != pj ||
                g32(pj) != 0x000049DCU || g32(pj + 0x28U) != 0x00510000U || r.bytes[pj + 0x77U - 0x100000U] != 0U)
                return stage_failure(__FILE__, __LINE__);
            w32(pj, 0x00004BE2U);
            pj_r = run_projectile_body_actor_in_work_ram(r, p1, p2, pj, 0U);
            if (!pj_r.ok || g32(pj) != 0x000049DCU || g32(pj + 0x28U) != 0x00520000U) return stage_failure(__FILE__, __LINE__);
            w32(pj, 0x00004B02U);
            auto before_pj_storage = std::make_unique<CartridgeRam>(r);
            const auto& before_pj = *before_pj_storage;
            if (run_projectile_body_actor_in_work_ram(r, p1, p2, pj, 0U).ok || r.bytes != before_pj.bytes) return stage_failure(__FILE__, __LINE__);
            // Debris (P1 0x005A48 / 0x005E6C): free fall through empty terrain adds +0x7C to the Y velocity; a bounce
            // count different from +0x91 sets +0x14 bit 3; another handler is rejected without change.
            {
                constexpr std::uint32_t db = 0x00101C80U;
                p1[0x52100] = 0xFF; p1[0x52101] = 0xF0; p1[0x52102] = 0xFF; p1[0x52103] = 0xF0;
                p1[0x52105] = 0x20; p1[0x52107] = 0x20;
                std::copy_n(p1.begin() + 0x52100, 8, p1.begin() + 0x65F0);
                const auto reset = [&](std::uint32_t handler) {
                    w32(db, handler); w32(db + 0x20U, 0U); w32(db + 0x38U, 0U);
                    w32(db + 0x28U, 0x00500000U); w32(db + 0x2CU, 0x01800000U);
                    w32(db + 0x30U, 0x00010000U); w32(db + 0x34U, 0U); w32(db + 0x7CU, 0x00004000U);
                    w32(db + 0x80U, 0x00052100U); r.bytes[db + 0x13U - 0x100000U] = 0U; r.bytes[db + 0x14U - 0x100000U] = 0U;
                    init_actor_animation_in_work_ram(r, db, 0x00050020U, 0x0100U);   // holds on a 5-tick frame
                };
                reset(0x00005A48U);
                auto db_r = run_debris_actor_in_work_ram(r, p1, p2, db, 0U);
                if (!db_r.ok || g32(db + 0x34U) != 0x00004000U || g32(db + 0x28U) != 0x00510000U) return stage_failure(__FILE__, __LINE__);
                reset(0x00005E6CU); r.bytes[db + 0x90U - 0x100000U] = 3U; r.bytes[db + 0x91U - 0x100000U] = 3U;
                db_r = run_debris_actor_in_work_ram(r, p1, p2, db, 0U);
                if (!db_r.ok || g32(db + 0x34U) != 0x00004000U || (r.bytes[db + 0x14U - 0x100000U] & 0x08U) != 0U) return stage_failure(__FILE__, __LINE__);
                r.bytes[db + 0x91U - 0x100000U] = 2U;
                db_r = run_debris_actor_in_work_ram(r, p1, p2, db, 0U);
                if (!db_r.ok || (r.bytes[db + 0x14U - 0x100000U] & 0x08U) == 0U) return stage_failure(__FILE__, __LINE__);
                // Flying chunk (0x0A07DA): accelerations add to the velocities; a borrow of +0x84 - 0x40 spawns a
                // particle, which with no free slots is set up on the scratch object 0x1015E4 (as the original does).
                std::copy_n(p1.begin() + 0x52100, 8, p1.begin() + 0x0A2A2A);
                reset(0x000A07DAU); w32(db + 0x80U, 0x00002000U); r.bytes[db + 0x84U - 0x100000U] = 0x20U;
                w16(0x00105AD0U, 0U);
                db_r = run_debris_actor_in_work_ram(r, p1, p2, db, 0U);
                if (!db_r.ok || db_r.despawned || g32(db + 0x30U) != 0x00014000U || g32(db + 0x34U) != 0x00002000U ||
                    r.bytes[db + 0x84U - 0x100000U] != 0xE0U || g32(db) != 0x000A07DAU) return stage_failure(__FILE__, __LINE__);
                w32(db, 0x00005A49U);
                auto before_db_storage = std::make_unique<CartridgeRam>(r);
                const auto& before_db = *before_db_storage;
                if (run_debris_actor_in_work_ram(r, p1, p2, db, 0U).ok || r.bytes != before_db.bytes) return stage_failure(__FILE__, __LINE__);
                if (!is_native_actor_handler(0x0000535EU) || !is_native_actor_handler(0x0000603CU) ||
                    is_native_actor_handler(0x00005432U)) return stage_failure(__FILE__, __LINE__);
            }
            // Ambient effects: 0x053D5A sets +0x26 = 0x200 / auto-animation speed and rejects a disabled speed (trap);
            // a set flag switches to the burst 0x053DEA. 0x0CE49E: accelerations decelerate and stop each axis; at
            // rest it enters the fade 0x0CE4C4, which despawns after 4 frames. 0x0A063C rebases +0x82 into +0x2C.
            {
                constexpr std::uint32_t ae = 0x00101C80U;
                const auto setup = [&](std::uint32_t handler) {
                    w32(ae, handler); w32(ae + 0x38U, 0U);
                    w32(ae + 0x28U, 0x00500000U); w32(ae + 0x2CU, 0x01800000U);
                    w32(ae + 0x30U, 0U); w32(ae + 0x34U, 0U);
                    r.bytes[ae + 0x13U - 0x100000U] = 0U; r.bytes[ae + 0x14U - 0x100000U] = 0U;
                    init_actor_animation_in_work_ram(r, ae, 0x00050020U, 0x0100U);
                };
                setup(0x00053D5AU); r.bytes[ae + 0x76U - 0x100000U] = 0U; r.bytes[0x5C3FU] = 0U;
                r.bytes[0x0013U] = 0U; r.bytes[0x0012U] = 3U;              // auto-animation speed 4
                auto ae_r = run_ambient_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ae_r.ok || g16(ae + 0x26U) != 0x0080U || g32(ae) != 0x00053D5AU) return stage_failure(__FILE__, __LINE__);
                r.bytes[0x0013U] = 0x08U;
                auto before_ae_storage = std::make_unique<CartridgeRam>(r);
                const auto& before_ae = *before_ae_storage;
                if (run_ambient_effect_actor_in_work_ram(r, p1, p2, ae, 0U).ok || r.bytes != before_ae.bytes) return stage_failure(__FILE__, __LINE__);
                r.bytes[0x5C3FU] = 0xFFU;
                ae_r = run_ambient_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ae_r.ok || r.bytes[0x5C3FU] != 0U || g16(ae + 0x26U) != 0x0100U || g32(ae) != 0x00053DEAU) return stage_failure(__FILE__, __LINE__);
                setup(0x000CE49EU); r.bytes[ae + 0x77U - 0x100000U] = 0xFFU; r.bytes[ae + 0x76U - 0x100000U] = 0U;
                w32(ae + 0x30U, 0x00020000U); w32(ae + 0x6CU, 0xFFFF0000U); w32(ae + 0x70U, 0U);
                ae_r = run_ambient_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ae_r.ok || g32(ae + 0x30U) != 0x00010000U || g32(ae + 0x28U) != 0x00510000U) return stage_failure(__FILE__, __LINE__);
                // 1 - 1 = 0 is not below zero, so the axis keeps its acceleration; the next frame (-1) stops it.
                ae_r = run_ambient_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ae_r.ok || g32(ae + 0x30U) != 0U || g32(ae + 0x6CU) != 0xFFFF0000U) return stage_failure(__FILE__, __LINE__);
                ae_r = run_ambient_effect_actor_in_work_ram(r, p1, p2, ae, 0U);   // held (+0x77): no fade
                if (!ae_r.ok || g32(ae + 0x30U) != 0U || g32(ae + 0x6CU) != 0U || g32(ae) != 0x000CE49EU) return stage_failure(__FILE__, __LINE__);
                r.bytes[ae + 0x77U - 0x100000U] = 0U; w16(ae + 0x74U, 0x0010U);
                ae_r = run_ambient_effect_actor_in_work_ram(r, p1, p2, ae, 0U);   // at rest, not held: fade
                if (!ae_r.ok || g32(ae) != 0x000CE4C4U || g16(ae + 0x74U) != 4U ||
                    (r.bytes[ae + 0x14U - 0x100000U] & 0x08U) == 0U) return stage_failure(__FILE__, __LINE__);
                setup(0x000A063CU); w32(ae + 0x0CU, 0x00101B00U); r.bytes[0x1B78U] = 5U; r.bytes[ae + 0x78U - 0x100000U] = 5U;
                r.bytes[ae + 0x84U - 0x100000U] = 0xFFU; w16(ae + 0x82U, 0x0123U);
                w32(kDefaultTerrainParentAddress + 0x20U, 0x00100000U);
                ae_r = run_ambient_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ae_r.ok || g32(ae + 0x2CU) != 0x01330000U || g32(ae) != 0x000A063CU) return stage_failure(__FILE__, __LINE__);
                w32(kDefaultTerrainParentAddress + 0x20U, 0U);
                if (!is_native_actor_handler(0x000CE4C4U) || is_native_actor_handler(0x000CE4C2U)) return stage_failure(__FILE__, __LINE__);
                // Attached parts: 0x06B60E follows parent +0x74 into animation [+0x70][index]; 0x0A027E picks pose 1
                // from the linked +0x72 bit 0; 0x0C17A0 declines when its countdown reaches the launch path.
                const auto p1_long = [&](std::uint32_t address, std::uint32_t value) {
                    for (std::uint32_t k = 0U; k < 4U; ++k) p1[address + k] = static_cast<std::uint8_t>(value >> (24U - 8U * k));
                };
                for (std::uint32_t k = 0U; k < 6U; ++k) p1_long(0x000A1688U + k * 4U, 0x00050020U);
                setup(0x0006B60EU); w32(ae + 0x0CU, 0x00101B00U); r.bytes[0x1B83U] = 0U;
                w16(0x00101B74U, 1U); w16(ae + 0x74U, 0U); w16(0x00101B1EU, 0x1234U); w32(ae + 0x70U, 0x000A1688U);
                ae_r = run_ambient_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (ae_r.ok) return stage_failure(__FILE__, __LINE__);                                     // not an ambient handler
                auto ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || ap_r.despawned || g16(ae + 0x74U) != 1U || g16(ae + 0x1EU) != 0x1234U) return stage_failure(__FILE__, __LINE__);
                setup(0x000A027EU); w32(ae + 0x6CU, 0x00101B00U); r.bytes[ae + 0x7DU - 0x100000U] = 0U;
                r.bytes[ae + 0x7CU - 0x100000U] = 0U; w16(0x00101B72U, 0x0001U); r.bytes[0x1B7AU] = 0U; r.bytes[0x1B98U] = 0U;
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || r.bytes[ae + 0x7CU - 0x100000U] != 1U) return stage_failure(__FILE__, __LINE__);
                setup(0x000C17A0U); w32(ae + 0x0CU, 0x00101B00U); r.bytes[0x1B91U] = 1U; r.bytes[ae + 0x8AU - 0x100000U] = 2U;
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || g32(ae) != 0x000C17C0U || r.bytes[ae + 0x8AU - 0x100000U] != 1U) return stage_failure(__FILE__, __LINE__);
                {
                    auto tr = r;
                    std::array<std::uint8_t, 16> old_script{};
                    std::copy_n(p1.begin() + 0xC1334U, old_script.size(), old_script.begin());
                    std::copy_n(p1.begin() + 0x50020U, old_script.size(), p1.begin() + 0xC1334U);
                    const auto launch_r = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    std::copy(old_script.begin(), old_script.end(), p1.begin() + 0xC1334U);
                    const auto lr16 = [&](std::uint32_t addr) {
                        const auto off = addr - 0x00100000U;
                        return static_cast<std::uint16_t>((static_cast<std::uint16_t>(tr.bytes[off]) << 8U) | tr.bytes[off + 1U]);
                    };
                    const auto lr32 = [&](std::uint32_t addr) {
                        const auto off = addr - 0x00100000U;
                        return (static_cast<std::uint32_t>(tr.bytes[off]) << 24U) |
                               (static_cast<std::uint32_t>(tr.bytes[off + 1U]) << 16U) |
                               (static_cast<std::uint32_t>(tr.bytes[off + 2U]) << 8U) | tr.bytes[off + 3U];
                    };
                    if (!launch_r.ok || lr32(ae) != 0x000C182AU ||
                        tr.bytes[ae + 0x1CU - 0x100000U] != 0x4DU || tr.bytes[ae + 0x1DU - 0x100000U] != 0x4DU ||
                        lr32(ae + 0x34U) != 0x0007B000U || lr16(ae + 0x64U) != 0xFFF1U || lr16(ae + 0x1EU) != 0xFFF1U) {
                        return stage_failure(__FILE__, __LINE__);
                    }
                }
                r.bytes[0x1B91U] = 0U;
                setup(0x000ABE58U); w32(ae + 0x0CU, 0x00101B00U); r.bytes[0x1B5FU] = 0U; r.bytes[0x1B94U] = 9U;
                r.bytes[0x1B13U] = 1U; r.bytes[ae + 0x5EU - 0x100000U] = 1U; r.bytes[0x1B5AU] = 0U;
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);   // 9 mirrors to 5, bit 0 flipped back
                if (!ap_r.ok || r.bytes[ae + 0x94U - 0x100000U] != 5U || (r.bytes[ae + 0x13U - 0x100000U] & 1U) != 0U)
                    return stage_failure(__FILE__, __LINE__);
                setup(0x0007013AU); w32(ae + 0x0CU, 0x00101B00U); r.bytes[ae + 0x5FU - 0x100000U] = 0U; r.bytes[0x1B5EU] = 0xFFU;
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || g32(ae) != 0x00070170U || !is_native_actor_handler(0x0007017CU)) return stage_failure(__FILE__, __LINE__);
                r.bytes[0x1B5EU] = 0U; r.bytes[0x1B13U] = 0U; r.bytes[0x1B94U] = 0U;
                // Ambush controller 0x059910: phase 0 counts +0x78 down into phase 1 while it has live children.
                setup(0x00059910U); r.bytes[ae + 0x7BU - 0x100000U] = 1U; r.bytes[ae + 0x7AU - 0x100000U] = 0U;
                w16(ae + 0x78U, 1U);
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || ap_r.despawned || r.bytes[ae + 0x7AU - 0x100000U] != 1U || g16(ae + 0x78U) != 0U ||
                    g32(ae) != 0x00059910U) return stage_failure(__FILE__, __LINE__);
                r.bytes[ae + 0x7BU - 0x100000U] = 0U; r.bytes[ae + 0x7AU - 0x100000U] = 0U;
                {
                    auto tr = r;
                    tr.bytes[ae - 0x100000U] = 0x00U; tr.bytes[ae + 1U - 0x100000U] = 0x05U;
                    tr.bytes[ae + 2U - 0x100000U] = 0x98U; tr.bytes[ae + 3U - 0x100000U] = 0x44U;
                    tr.bytes[ae + 0x6EU - 0x100000U] = 0U; tr.bytes[ae + 0x6FU - 0x100000U] = 0x40U;
                    tr.bytes[ae + 0x70U - 0x100000U] = 0U; tr.bytes[ae + 0x71U - 0x100000U] = 0x20U;
                    tr.bytes[0x5AD0U] = 0U; tr.bytes[0x5AD1U] = 0U;
                    const auto amb = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    if (!amb.ok || tr.bytes[ae + 0x67U - 0x100000U] != 0xFFU ||
                        tr.bytes[ae + 0x7BU - 0x100000U] != 2U || tr.bytes[ae + 0x7CU - 0x100000U] != 0U ||
                        tr.bytes[ae + 2U - 0x100000U] != 0x98U || tr.bytes[ae + 3U - 0x100000U] != 0xF8U) {
                        return stage_failure(__FILE__, __LINE__);
                    }
                }
                {
                    auto tr = r;
                    refresh_motion_in_work_ram(tr, ae + 0x28U);
                    tr.bytes[ae - 0x100000U] = 0x00U; tr.bytes[ae + 1U - 0x100000U] = 0x05U;
                    tr.bytes[ae + 2U - 0x100000U] = 0x9AU; tr.bytes[ae + 3U - 0x100000U] = 0x26U;
                    tr.bytes[ae + 0x0CU - 0x100000U] = 0x00U; tr.bytes[ae + 0x0DU - 0x100000U] = 0x10U;
                    tr.bytes[ae + 0x0EU - 0x100000U] = 0x1BU; tr.bytes[ae + 0x0FU - 0x100000U] = 0x00U;
                    tr.bytes[ae + 0x6EU - 0x100000U] = 0xFFU; tr.bytes[ae + 0x6FU - 0x100000U] = 0xFFU;
                    tr.bytes[ae + 0x74U - 0x100000U] = 0x00U; tr.bytes[ae + 0x75U - 0x100000U] = 0x05U;
                    tr.bytes[ae + 0x76U - 0x100000U] = 0x96U; tr.bytes[ae + 0x77U - 0x100000U] = 0xF2U;
                    tr.bytes[0x1B7CU] = 0U;
                    const auto saved_rec = std::vector<std::uint8_t>(p1.begin() + 0x0596F2U, p1.begin() + 0x0596FEU);
                    const auto saved_box = std::vector<std::uint8_t>(p1.begin() + 0x05981CU, p1.begin() + 0x059824U);
                    p1_long(0x000596F2U + 4U, 0x00050020U);
                    p1[0x000596F2U + 10U] = 0U; p1[0x000596F2U + 11U] = 0U;
                    p1_long(0x0005981CU, 0xFFD0FFF0U); p1_long(0x00059820U, 0x00600040U);
                    const auto pop = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    std::copy(saved_rec.begin(), saved_rec.end(), p1.begin() + 0x0596F2U);
                    std::copy(saved_box.begin(), saved_box.end(), p1.begin() + 0x05981CU);
                    if (!pop.ok || tr.bytes[ae + 2U - 0x100000U] != 0x9AU || tr.bytes[ae + 3U - 0x100000U] != 0x3EU) {
                        return stage_failure(__FILE__, __LINE__);
                    }
                }
                // Debris arc 0x05E296: step 2 of the table 0x05EFA4 adds gravity 0x3000 and advances without animating;
                // a step outside 0..2 and 0xFF declines with RAM unchanged.
                p1[0x05EFA4U] = 2U;
                setup(0x0005E296U); w32(ae + 0x0CU, 0x00101B00U); w16(ae + 0x78U, 0U); r.bytes[ae + 0x83U - 0x100000U] = 0U;
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || g32(ae + 0x34U) != 0x00003000U || g32(ae + 0x2CU) != 0x01803000U || g16(ae + 0x78U) != 1U ||
                    r.bytes[ae + 0x83U - 0x100000U] != 1U || g32(ae) != 0x0005E296U) return stage_failure(__FILE__, __LINE__);
                p1[0x05EFA5U] = 7U;
                auto before_arc_storage = std::make_unique<CartridgeRam>(r);
                const auto& before_arc = *before_arc_storage;
                if (run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U).ok || r.bytes != before_arc.bytes) return stage_failure(__FILE__, __LINE__);
                p1[0x05EFA4U] = 0U; p1[0x05EFA5U] = 0U;
                {
                    // 0x06ACFC -> 0x06AD62 (spawns 0x0738F8), 0x0738F8 -> 0x073972, 0x059E1A despawn, 0x059F54 -> 0x059FCE, 0x05A03C -> 0x05A062.
                    auto tr = r;
                    const auto tw16 = [&](std::uint32_t a, std::uint16_t v) {
                        tr.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U);
                        tr.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v);
                    };
                    const auto tw32 = [&](std::uint32_t a, std::uint32_t v) {
                        tw16(a, static_cast<std::uint16_t>(v >> 16U));
                        tw16(a + 2U, static_cast<std::uint16_t>(v));
                    };
                    const auto tg32 = [&](std::uint32_t a) {
                        const auto off = a - 0x100000U;
                        return (static_cast<std::uint32_t>(tr.bytes[off]) << 24U) |
                               (static_cast<std::uint32_t>(tr.bytes[off + 1U]) << 16U) |
                               (static_cast<std::uint32_t>(tr.bytes[off + 2U]) << 8U) | tr.bytes[off + 3U];
                    };
                    tw32(ae, 0x0006ACFCU);
                    tw16(0x00105AD0U, 0x0020U);
                    tw32(0x00105ACCU, 0x00101D80U);
                    tw32(ae + 8U, 0x00101E80U);
                    const auto sv = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    if (!sv.ok || tg32(ae) != 0x0006AD62U || tg32(0x00101D80U) != 0x000738F8U ||
                        tg32(0x00101D80U + 0x6CU) != ae + 0x76U) return stage_failure(__FILE__, __LINE__);
                    const auto saved_738d8 = std::vector<std::uint8_t>(p1.begin() + 0x0738D8U, p1.begin() + 0x0738F8U);
                    p1[0x0738D8U] = 0x60U; p1[0x0738D9U] = 0x00U;
                    p1[0x0738F0U] = 0x03U; p1[0x0738F1U] = 0xD6U;
                    const auto smk = run_attached_part_actor_in_work_ram(tr, p1, p2, 0x00101D80U, 0U);
                    std::copy(saved_738d8.begin(), saved_738d8.end(), p1.begin() + 0x0738D8U);
                    if (!smk.ok || tg32(0x00101D80U) != 0x00073972U || tr.bytes[0x1D80U + 0x71U] != 2U ||
                        tr.bytes[0x1D80U + 0x73U] != 5U) return stage_failure(__FILE__, __LINE__);
                    tw32(ae, 0x00059F54U); tw16(ae + 0x30U, 0xFFFDU); tw16(ae + 0x34U, 0xFFFCU);
                    const auto saved_eb2 = std::vector<std::uint8_t>(p1.begin() + 0x059EB2U, p1.begin() + 0x059EC4U);
                    p1[0x059EB2U + 6U] = 0x01U; p1[0x059EB2U + 7U] = 0x23U;
                    const auto pc_r = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    std::copy(saved_eb2.begin(), saved_eb2.end(), p1.begin() + 0x059EB2U);
                    if (!pc_r.ok || tg32(ae) != 0x00059FCEU || (tr.bytes[ae + 0x13U - 0x100000U] & 1U) == 0U ||
                        tg32(ae + 0x20U) != 0x00059BE6U) return stage_failure(__FILE__, __LINE__);
                    tw32(ae, 0x0005A03CU); tr.bytes[ae + 0x7BU - 0x100000U] = 0U;
                    tw32(ae + 0x0CU, 0x00101B00U); tw16(0x00101B70U, 1U);
                    const auto ld_r = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    if (!ld_r.ok || tg32(ae + 0x30U) != 0U || tg32(ae + 0x34U) != 0U) return stage_failure(__FILE__, __LINE__);
                }
                {
                    // 0x09A18E terrain segment probe, 0x053E26/0x054026/0x0540C4/0x0540EA breakable armoured prop,
                    // 0x08C310/0x08C496 charging rebel setup, 0x08CE16/0x08E010/0x08E03A/0x08E0E2/0x08E112 sunbathe + 0x08B736,
                    // and 0x06711C patrol grenadier branch setup.
                    auto tr = r;
                    const auto tw16 = [&](std::uint32_t a, std::uint16_t v) {
                        tr.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U);
                        tr.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v);
                    };
                    const auto tw32 = [&](std::uint32_t a, std::uint32_t v) {
                        tw16(a, static_cast<std::uint16_t>(v >> 16U));
                        tw16(a + 2U, static_cast<std::uint16_t>(v));
                    };
                    const auto tg16 = [&](std::uint32_t a) {
                        const auto off = a - 0x100000U;
                        return static_cast<std::uint16_t>((static_cast<std::uint16_t>(tr.bytes[off]) << 8U) | tr.bytes[off + 1U]);
                    };
                    const auto tg32 = [&](std::uint32_t a) {
                        const auto off = a - 0x100000U;
                        return (static_cast<std::uint32_t>(tr.bytes[off]) << 24U) |
                               (static_cast<std::uint32_t>(tr.bytes[off + 1U]) << 16U) |
                               (static_cast<std::uint32_t>(tr.bytes[off + 2U]) << 8U) | tr.bytes[off + 3U];
                    };
                    init_palette_system_in_work_ram(tr);
                    init_combat_system_in_work_ram(tr);
                    initialize_sound_queue(tr);
                    std::fill(tr.bytes.begin() + (ae - 0x100000U), tr.bytes.begin() + (ae - 0x100000U) + 0xA8U, std::uint8_t{0});
                    std::fill(tr.bytes.begin() + 0x1D80U, tr.bytes.begin() + 0x2080U, std::uint8_t{0});
                    tr.bytes[ae + 0x68U - 0x100000U] = 0xFFU;
                    tr.bytes[ae + 0x69U - 0x100000U] = 0xFFU;
                    tw32(kP2RngCursorPtrAddress, kP2RngTableBaseAddress);
                    tw32(0x00101494U, 0x0000214AU);
                    tw32(0x0010153CU, 0x0000214AU);
                    tw32(ae + 0x28U, 0x00500000U); tw32(ae + 0x2CU, 0x01800000U);
                    tw32(ae + 0x38U, kPrimaryTerrainGridObjectAddress);
                    tr.bytes[0xC35FU] = 0xFFU; tr.bytes[0xC35CU] = 0xFFU;
                    const auto seg_r = probe_terrain_segment_from_offset_in_work_ram(tr, p1, p2, ae, 0, 0x0020, 0x0024, 0x0034);
                    if (!seg_r || tr.bytes[0xC35FU] != 0U || tr.bytes[0xC35CU] != 0U || tg16(0x0010C366U) != *seg_r)
                        return stage_failure(__FILE__, __LINE__);

                    // Temporarily populate required synthetic P1 scripts, boxes, hurtboxes, dynamic terrain descriptor, and difficulty tables.
                    struct SavedSpan { std::uint32_t off; std::vector<std::uint8_t> bytes; };
                    std::vector<SavedSpan> saved;
                    const auto save_span = [&](std::uint32_t off, std::size_t len) {
                        saved.push_back({off, std::vector<std::uint8_t>(p1.begin() + off, p1.begin() + off + len)});
                    };
                    for (const std::uint32_t off : {0x0F973CU, 0x0F7CF4U, 0x0F97E4U, 0x0F9866U, 0x0F98E8U})
                        save_span(off, 20U);
                    for (const std::uint32_t off : {0x0541B8U, 0x065AACU, 0x065AC8U, 0x065AD4U, 0x065AE2U, 0x08C666U,
                                                    0x054324U, 0x08C1D6U, 0x065CACU, 0x065CDAU,
                                                    0x0541A2U, 0x08C03CU, 0x08E170U, 0x065B2CU, 0x05429AU, 0x08DFF8U, 0x074614U})
                        save_span(off, 16U);
                    save_span(0x05422AU, 0x70U);
                    const auto write_hold_script = [&](std::uint32_t off) { p1[off] = 0x00U; p1[off + 1U] = 0x05U; };
                    const auto write_wide_cull = [&](std::uint32_t off) {
                        const std::uint8_t b[8] = {0xFEU, 0x00U, 0xFFU, 0x00U, 0x04U, 0x00U, 0x02U, 0x00U};
                        for (std::uint32_t k = 0U; k < 8U; ++k) p1[off + k] = b[k];
                    };
                    const auto write_empty_hurtbox = [&](std::uint32_t off) {
                        p1[off + 0U] = 0x01U; p1[off + 1U] = 0x02U; p1[off + 2U] = 0x80U; p1[off + 3U] = 0x00U;
                    };
                    const auto write_diff = [&](std::uint32_t off, std::uint16_t v) {
                        p1[off + 0U] = 0x00U; p1[off + 1U] = 0x01U;
                        for (std::uint32_t k = 0U; k < 8U; ++k) {
                            p1[off + 2U + k * 2U] = static_cast<std::uint8_t>(v >> 8U);
                            p1[off + 3U + k * 2U] = static_cast<std::uint8_t>(v);
                        }
                    };
                    for (const std::uint32_t s : {0x054324U, 0x08C1D6U, 0x065CACU, 0x065CDAU}) write_hold_script(s);
                    for (const std::uint32_t c : {0x0541A2U, 0x08C03CU, 0x08E170U, 0x065B2CU}) write_wide_cull(c);
                    for (const std::uint32_t h : {0x0541B8U, 0x065AACU, 0x065AC8U}) write_empty_hurtbox(h);
                    {
                        const std::uint8_t atk8c[16] = {0xFF, 0xE0, 0x00, 0x04, 0x00, 0x10, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xFF, 0xFF};
                        for (std::uint32_t k = 0U; k < 16U; ++k) p1[0x08C666U + k] = atk8c[k];
                    }
                    for (const std::uint32_t reg : {0x065AD4U, 0x065AE2U}) {
                        const std::uint8_t rdesc[14] = {0x00, 0x01, 0x00, 0x28, 0xFF, 0xD8, 0xFF, 0xF8, 0x00, 0x50, 0x00, 0x30, 0x00, 0x00};
                        for (std::uint32_t k = 0U; k < 14U; ++k) p1[reg + k] = rdesc[k];
                    }
                    p1[0x05429AU + 0U] = 0U; p1[0x05429AU + 1U] = 0U;
                    p1[0x05429AU + 2U] = 1U; p1[0x05429AU + 3U] = 1U;
                    p1[0x05429AU + 4U] = 0U; p1[0x05429AU + 5U] = 3U;
                    p1_long(0x05429AU + 6U, 0xFFFFFFFFU);
                    p1[0x05429AU + 10U] = 0U;

                    // 0x053E26 -> 0x053EC6 + children 0x054026 / 0x0540C4; then 0x0540C4 -> 0x0540EA -> 0x053BDA.
                    write_diff(0x0F973CU, 0x0040U);
                    for (const std::uint32_t meta : {0x0005422AU, 0x00054244U, 0x0005425EU, 0x0005427CU}) {
                        p1[meta + 0U] = 0U; p1[meta + 1U] = 0U; p1[meta + 2U] = 1U; p1[meta + 3U] = 1U;
                        p1[meta + 4U] = 0U; p1[meta + 5U] = 0U;
                        p1_long(meta + 6U, 0xFFFFFFFFU);
                        p1[meta + 10U] = (meta == 0x0005422AU || meta == 0x0005425EU) ? 0x0BU : 0x00U;
                    }
                    auto tr1 = tr;
                    const auto w1_16 = [&](std::uint32_t a, std::uint16_t v) {
                        tr1.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U);
                        tr1.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v);
                    };
                    const auto w1_32 = [&](std::uint32_t a, std::uint32_t v) {
                        w1_16(a, static_cast<std::uint16_t>(v >> 16U));
                        w1_16(a + 2U, static_cast<std::uint16_t>(v));
                    };
                    const auto g1_16 = [&](std::uint32_t a) {
                        const auto off = a - 0x100000U;
                        return static_cast<std::uint16_t>((static_cast<std::uint16_t>(tr1.bytes[off]) << 8U) | tr1.bytes[off + 1U]);
                    };
                    const auto g1_32 = [&](std::uint32_t a) {
                        const auto off = a - 0x100000U;
                        return (static_cast<std::uint32_t>(tr1.bytes[off]) << 24U) |
                               (static_cast<std::uint32_t>(tr1.bytes[off + 1U]) << 16U) |
                               (static_cast<std::uint32_t>(tr1.bytes[off + 2U]) << 8U) | tr1.bytes[off + 3U];
                    };
                    w1_32(ae, 0x00053E26U);
                    w1_16(0x00105AD0U, 0x0020U);
                    w1_32(0x00105ACCU, 0x00101D80U);
                    w1_32(0x00101D80U + 0x08U, 0x00101E80U);
                    w1_32(0x00101E80U + 0x08U, 0x00101F00U);
                    w1_32(ae + 0x08U, 0x00101F80U);
                    w1_32(ae + 0x0CU, 0x00101B00U);
                    const auto bp_r = run_attached_part_actor_in_work_ram(tr1, p1, p2, ae, 0U);
                    const bool bp_ok = bp_r.ok && g1_32(ae) == 0x00053EC6U && g1_16(ae + 0x4EU) == 0x0040U &&
                        g1_16(ae + 0x74U) == 0x0020U && g1_32(ae + 0x50U) == 0x000541B8U &&
                        g1_32(0x00101D80U) == 0x00054026U && g1_32(0x00101E80U) == 0x000540C4U;
                    const auto plat_init_r = run_attached_part_actor_in_work_ram(tr1, p1, p2, 0x00101E80U, 0U);
                    bool plat_ok = bp_ok && plat_init_r.ok && g1_32(0x00101E80U) == 0x000540EAU;
                    if (plat_ok) {
                        tr1.bytes[ae + 0x14U - 0x100000U] |= 0x80U;
                        const auto plat_r = run_attached_part_actor_in_work_ram(tr1, p1, p2, 0x00101E80U, 0U);
                        plat_ok = plat_r.ok && g1_32(0x00101E80U) == 0x00053BDAU;
                    }

                    // 0x08C310 -> 0x08C496 -> 0x08C4B0 and 0x08CE16 -> 0x08E010 -> 0x08E03A / 0x08E0E2 (+0x08B736) -> 0x08E112.
                    write_diff(0x0F97E4U, 0x0100U);
                    write_diff(0x0F9866U, 0x0100U);
                    write_diff(0x0F98E8U, 0x0080U);
                    for (std::uint32_t k = 0U; k < 4U; ++k) p1_long(0x0008DFF8U + k * 4U, 0x00050020U);
                    p1[0x074614U] = 0x14U; p1[0x074615U] = 0x06U;
                    p1_long(0x074616U, 0x0008B736U);
                    p1[0x07461AU] = 0x00U; p1[0x07461BU] = 0x05U;

                    auto tr2 = tr;
                    const auto w2_16 = [&](std::uint32_t a, std::uint16_t v) {
                        tr2.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U);
                        tr2.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v);
                    };
                    const auto w2_32 = [&](std::uint32_t a, std::uint32_t v) {
                        w2_16(a, static_cast<std::uint16_t>(v >> 16U));
                        w2_16(a + 2U, static_cast<std::uint16_t>(v));
                    };
                    const auto g2_32 = [&](std::uint32_t a) {
                        const auto off = a - 0x100000U;
                        return (static_cast<std::uint32_t>(tr2.bytes[off]) << 24U) |
                               (static_cast<std::uint32_t>(tr2.bytes[off + 1U]) << 16U) |
                               (static_cast<std::uint32_t>(tr2.bytes[off + 2U]) << 8U) | tr2.bytes[off + 3U];
                    };
                    w2_32(ae, 0x0008C310U);
                    w2_32(ae + 0x50U, 0U);
                    w2_16(ae + 0x6CU, 0U);
                    w2_16(ae + 0x6EU, 0x0010U);
                    w2_16(ae + 0x74U, 2U);
                    const auto cr1 = run_attached_part_actor_in_work_ram(tr2, p1, p2, ae, 0U);
                    const bool cr1_ok = cr1.ok && tr2.bytes[ae + 0x7AU - 0x100000U] == 0xFFU && g2_32(ae) == 0x0008C496U;
                    tr2.bytes[ae + 0x13U - 0x100000U] |= 0x40U;
                    const auto cr2 = run_attached_part_actor_in_work_ram(tr2, p1, p2, ae, 0U);
                    const bool cr_ok = cr1_ok && cr2.ok && g2_32(ae) == 0x0008C4B0U && g2_32(ae + 0x60U) == 0U;

                    auto tr3 = tr;
                    const auto w3_16 = [&](std::uint32_t a, std::uint16_t v) {
                        tr3.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U);
                        tr3.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v);
                    };
                    const auto w3_32 = [&](std::uint32_t a, std::uint32_t v) {
                        w3_16(a, static_cast<std::uint16_t>(v >> 16U));
                        w3_16(a + 2U, static_cast<std::uint16_t>(v));
                    };
                    const auto g3_32 = [&](std::uint32_t a) {
                        const auto off = a - 0x100000U;
                        return (static_cast<std::uint32_t>(tr3.bytes[off]) << 24U) |
                               (static_cast<std::uint32_t>(tr3.bytes[off + 1U]) << 16U) |
                               (static_cast<std::uint32_t>(tr3.bytes[off + 2U]) << 8U) | tr3.bytes[off + 3U];
                    };
                    p1[0x08CE1DU] = 2U;   // the entry's own immediate
                    w3_32(ae, 0x0008CE16U);
                    w3_32(ae + 0x50U, 0U);
                    w3_16(ae + 0x74U, 3U);
                    tr3.bytes[ae + 0x13U - 0x100000U] = 0x41U;
                    const auto sb1 = run_attached_part_actor_in_work_ram(tr3, p1, p2, ae, 0U);
                    const bool sb1_ok = sb1.ok && g3_32(ae) == 0x0008E010U &&
                        tr3.bytes[ae + 0x7FU - 0x100000U] == 2U && (tr3.bytes[ae + 0x13U - 0x100000U] & 1U) == 0U;
                    const auto sb2 = run_attached_part_actor_in_work_ram(tr3, p1, p2, ae, 0U);
                    const bool sb2_ok = sb2.ok && g3_32(ae) == 0x0008E03AU;
                    w3_32(ae, 0x0008E0E2U);
                    const auto sb3 = run_attached_part_actor_in_work_ram(tr3, p1, p2, ae, 0U);
                    const bool sb3_ok = sb3.ok && g3_32(ae) == 0x0008E112U;

                    // 0x06711C patrol grenadier branch setup -> 0x06722C.
                    write_diff(0x0F7CF4U, 0x0028U);
                    auto tr4 = tr;
                    const auto w4_16 = [&](std::uint32_t a, std::uint16_t v) {
                        tr4.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U);
                        tr4.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v);
                    };
                    const auto w4_32 = [&](std::uint32_t a, std::uint32_t v) {
                        w4_16(a, static_cast<std::uint16_t>(v >> 16U));
                        w4_16(a + 2U, static_cast<std::uint16_t>(v));
                    };
                    const auto g4_16 = [&](std::uint32_t a) {
                        const auto off = a - 0x100000U;
                        return static_cast<std::uint16_t>((static_cast<std::uint16_t>(tr4.bytes[off]) << 8U) | tr4.bytes[off + 1U]);
                    };
                    const auto g4_32 = [&](std::uint32_t a) {
                        const auto off = a - 0x100000U;
                        return (static_cast<std::uint32_t>(tr4.bytes[off]) << 24U) |
                               (static_cast<std::uint32_t>(tr4.bytes[off + 1U]) << 16U) |
                               (static_cast<std::uint32_t>(tr4.bytes[off + 2U]) << 8U) | tr4.bytes[off + 3U];
                    };
                    w4_32(ae, 0x0006711CU);
                    tr4.bytes[ae + 0x69U - 0x100000U] = 0xFFU;
                    w4_16(ae + 0x6CU, 0U);
                    const auto gr = run_attached_part_actor_in_work_ram(tr4, p1, p2, ae, 0U);
                    const bool gr_ok = gr.ok && g4_16(ae + 0x72U) == 3U && g4_16(ae + 0x4EU) == 0x0028U &&
                        g4_32(ae + 0x50U) == 0x00065AACU &&
                        (g4_32(ae) == 0x000672F0U || g4_32(ae) == 0x000675B2U || g4_32(ae) == 0x0006729CU);

                    for (auto it = saved.rbegin(); it != saved.rend(); ++it) {
                        std::copy(it->bytes.begin(), it->bytes.end(), p1.begin() + it->off);
                    }
                    if (!bp_ok || !plat_ok || !cr_ok || !sb1_ok || !sb2_ok || !sb3_ok || !gr_ok) return stage_failure(__FILE__, __LINE__);
                }
                for (const std::uint32_t h : {0x0006ADA2U, 0x0006AEB2U, 0x0006B0A8U, 0x0006B190U, 0x00048674U, 0x0007009AU,
                                              0x000ACCB4U, 0x000ACD18U, 0x000715B4U, 0x00071758U, 0x00059844U, 0x000598F8U,
                                              0x00059910U, 0x0005995AU, 0x000599E0U, 0x00059A26U, 0x00053692U, 0x00059CF2U,
                                              0x0006ACFCU, 0x0006AD62U, 0x000738F8U, 0x0006BABEU, 0x00059E1AU, 0x00059ECCU,
                                              0x00059F44U, 0x00059F54U, 0x0005A03CU,
                                              0x00053E26U, 0x00054026U, 0x000540C4U, 0x0006711CU,
                                              0x0008C310U, 0x0008C39CU, 0x0008C442U, 0x0008C496U,
                                              0x0008CE16U, 0x0008E010U, 0x0008E03AU, 0x0008E0E2U, 0x0008E112U})
                    if (!is_attached_part_actor_handler(h) || !is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                for (const std::uint32_t h : {0x0006AE5AU, 0x0006B594U, 0x0008C566U, 0x00053FB2U})
                    if (!is_attached_part_actor_handler(h) || !is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                for (const std::uint32_t h : {0x00073C70U, 0x000D04F0U})
                    if (!is_small_effect_actor_handler(h) || !is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                if (!is_player_actor_handler(0x00094804U) || is_attached_part_actor_handler(0x0006B278U) ||
                    !is_small_effect_actor_handler(0x0000B19AU)) return stage_failure(__FILE__, __LINE__);
                // 0x09F652 (jmp 0x078160) sets the byte 0x10640D.
                setup(0x0009F652U); r.bytes[0x640DU] = 0U;
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || r.bytes[0x640DU] != 0xFFU || g32(ae) != 0x0009F652U) return stage_failure(__FILE__, __LINE__);
                r.bytes[0x640DU] = 0U;
                // Arena trigger 0x0C15F6: waits until the camera 0x10E7A0 reaches the lock point 0x10E7BE, then sets
                // the scroll mode 0x10E75C = 2 and moves to 0x0C1616 with +0x8A = 0x13 (the first count taken).
                {
                    const auto lock = g32(0x0010E7BEU), camera = g32(0x0010E7A0U);
                    const auto mode = r.bytes[0xE75CU];
                    setup(0x000C15F6U); w32(0x0010E7BEU, 0x00000200U); w32(0x0010E7A0U, 0x00000100U); r.bytes[0xE75CU] = 0U;
                    ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                    if (!ap_r.ok || g32(ae) != 0x000C15F6U || r.bytes[0xE75CU] != 0U) return stage_failure(__FILE__, __LINE__);
                    w32(0x0010E7A0U, 0x00000200U);
                    ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                    if (!ap_r.ok || g32(ae) != 0x000C1616U || r.bytes[0xE75CU] != 2U || r.bytes[ae + 0x8AU - 0x100000U] != 0x13U)
                        return stage_failure(__FILE__, __LINE__);
                    w32(0x0010E7BEU, lock); w32(0x0010E7A0U, camera); r.bytes[0xE75CU] = mode;
                }
                for (const std::uint32_t h : {0x000AC960U, 0x000ACA08U, 0x000ACA6CU, 0x000ACABCU, 0x000ACC2AU, 0x000AD1F0U,
                                              0x000AC0F8U, 0x00005F40U, 0x000711A4U, 0x000711E6U, 0x00071212U, 0x000C2122U,
                                              0x000C220EU, 0x00004E54U, 0x000690ACU, 0x00069274U, 0x0008BE8CU, 0x0008BEC8U,
                                              0x0006BB00U, 0x00010C3CU, 0x000108BAU, 0x00010712U, 0x000C568EU, 0x000C15F6U,
                                              0x0009F652U, 0x0005ED56U, 0x00059AEAU, 0x00046036U, 0x000105C2U, 0x000C1944U,
                                              0x0006C34CU, 0x00068F94U, 0x0009F46CU, 0x00069170U, 0x00045E5CU, 0x00045F40U})
                    if (!is_attached_part_actor_handler(h) || !is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                // Screen flash 0x0C1D2A: every 4 frames it lights 0x10C246; a lit frame turns it off and counts +0x8D.
                {
                    const auto saved_flag = r.bytes[0xC246U];
                    setup(0x000C1D2AU);
                    r.bytes[ae + 0x8EU - 0x100000U] = 0U; r.bytes[ae + 0x8CU - 0x100000U] = 1U; r.bytes[ae + 0x8DU - 0x100000U] = 2U;
                    ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                    if (!ap_r.ok || r.bytes[0xC246U] != 1U || r.bytes[ae + 0x8EU - 0x100000U] != 1U ||
                        r.bytes[ae + 0x8CU - 0x100000U] != 4U) return stage_failure(__FILE__, __LINE__);
                    ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                    if (!ap_r.ok || r.bytes[0xC246U] != 0U || r.bytes[ae + 0x8DU - 0x100000U] != 1U ||
                        r.bytes[ae + 0x8CU - 0x100000U] != 3U) return stage_failure(__FILE__, __LINE__);
                    r.bytes[0xC246U] = saved_flag;
                }
                // Stage-mode counter 0x06FF1C climbs by 2 into 0x06FF32 at 0x26; the wait 0x06FE6A moves on at +0x5F = 0x0E
                // (mode byte 0x10C31F not 5); the big letter's delay 0x07001C counts +0x70.
                setup(0x0006FF1CU); w16(ae + 0x70U, 0x24U);
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || g16(ae + 0x70U) != 0x26U || g32(ae) != 0x0006FF32U) return stage_failure(__FILE__, __LINE__);
                {
                    const auto saved_mode = r.bytes[0xC31FU];
                    r.bytes[0xC31FU] = 0U;
                    setup(0x0006FE6AU); r.bytes[ae + 0x5FU - 0x100000U] = 0x0EU;
                    ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                    if (!ap_r.ok || g32(ae) != 0x0006FF16U) return stage_failure(__FILE__, __LINE__);
                    r.bytes[0xC31FU] = saved_mode;
                }
                setup(0x0007001CU); w16(ae + 0x70U, 1U);
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || g16(ae + 0x70U) != 0U) return stage_failure(__FILE__, __LINE__);
                // Going negative (0x070026) launches the big letter: palette 0x3BE, +0x13 bit 0, then the flight 0x07009A
                // (0x07011A once it has landed).
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || (g32(ae) != 0x0007009AU && g32(ae) != 0x0007011AU) ||
                    (r.bytes[ae + 0x13U - 0x100000U] & 0x01U) == 0U) return stage_failure(__FILE__, __LINE__);
                for (const std::uint32_t h : {0x0006FE94U, 0x0006FF16U, 0x0006FF32U, 0x0006FF62U, 0x0006FFF6U})
                    if (!is_attached_part_actor_handler(h) || !is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                for (const std::uint32_t h : {0x000A01E0U, 0x0008C4B0U, 0x0008C58AU, 0x00010958U, 0x0000A342U, 0x00048652U,
                                              0x00052BDEU, 0x000528E2U, 0x00052768U, 0x0005E1F0U, 0x0000AF16U, 0x000A0A10U,
                                              0x000A0A2AU, 0x0005A062U, 0x0003B710U, 0x0009F75EU, 0x0008BDDEU})
                    if (!is_attached_part_actor_handler(h) || !is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                for (const std::uint32_t h : {0x000991BAU, 0x0008E972U, 0x00005AA4U, 0x0001E050U, 0x00094706U, 0x00094782U,
                                              0x0008F3ACU, 0x0008F4B8U})
                    if (!is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                if (!is_native_actor_handler(0x00076EAEU) || is_native_actor_handler(0x00087CA6U)) return stage_failure(__FILE__, __LINE__);
                // Bonus popup hold 0x05E1F0: +0x82 counts down into 0x05E208 while +0x83 counts up.
                setup(0x0005E1F0U); r.bytes[ae + 0x82U - 0x100000U] = 1U; r.bytes[ae + 0x83U - 0x100000U] = 5U;
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || g32(ae) != 0x0005E1F0U || r.bytes[ae + 0x82U - 0x100000U] != 0U ||
                    r.bytes[ae + 0x83U - 0x100000U] != 6U) return stage_failure(__FILE__, __LINE__);
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || g32(ae) != 0x0005E208U || r.bytes[ae + 0x82U - 0x100000U] != 0xFFU) return stage_failure(__FILE__, __LINE__);
                // Tally delay 0x052768 counts +0x7C; its borrow (0x052772) draws the title and, with no targetable player,
                // clears both POW counts and goes straight to the end (0x0528B8 into 0x0528E2: +0x7C = 0x0F, counted
                // once); the hold 0x0528E2 counts too.
                setup(0x00052768U); w16(ae + 0x7CU, 1U);
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || g16(ae + 0x7CU) != 0U) return stage_failure(__FILE__, __LINE__);
                {
                    const auto saved_first = g32(0x00101494U), saved_second = g32(0x0010153CU);
                    const auto saved_counts = g32(0x00105BDAU);
                    w32(0x00101494U, 0x0000214AU); w32(0x0010153CU, 0x0000214AU); w16(0x00105BDAU, 3U);
                    ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                    if (!ap_r.ok || g32(ae) != 0x000528E2U || g16(ae + 0x7CU) != 0x000EU || g16(0x00105BDAU) != 0U ||
                        ap_r.lspc_writes.empty()) return stage_failure(__FILE__, __LINE__);
                    w32(0x00101494U, saved_first); w32(0x0010153CU, saved_second); w32(0x00105BDAU, saved_counts);
                }
                // Tally set-up 0x052744: sound commands 0x0A / 0x80, the fade toward -8 (0x10C220 = 0xF800), +0x7C = 0x0F,
                // then the delay 0x052768 counts it once.
                for (const std::uint32_t h : {0x00052744U, 0x00052906U, 0x00052B1CU, 0x00052BB6U, 0x00052C36U, 0x00052C9AU,
                                              0x00052D68U, 0x00052D8CU, 0x00052DA4U, 0x00052E52U, 0x00052E7CU, 0x00052E98U})
                    if (!is_attached_part_actor_handler(h) || !is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                {
                    const auto saved_fade = g32(0x0010C220U);
                    const auto write_index = g16(0x00105AFAU);
                    setup(0x00052744U);
                    ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                    if (!ap_r.ok || g32(ae) != 0x00052768U || g16(ae + 0x7CU) != 0x000EU || g16(0x0010C220U) != 0xF800U)
                        return stage_failure(__FILE__, __LINE__);
                    const auto at = [&](std::uint16_t k) { return r.bytes[0x5AD8U + ((write_index + k) & 0x1FU)]; };
                    if (g16(0x00105AFAU) != ((write_index + 2U) & 0x1FU) || at(0U) != 0x0AU || at(1U) != 0x80U) return stage_failure(__FILE__, __LINE__);
                    w32(0x0010C220U, saved_fade);
                }
                // The banner's 0x052F26 sets 0x052F2C and falls into it (animate, +0x1C shrinks by 0x18).
                setup(0x00052F26U); r.bytes[ae + 0x1CU - 0x100000U] = 0x30U;
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || g32(ae) != 0x00052F2CU || r.bytes[ae + 0x1CU - 0x100000U] != 0x18U) return stage_failure(__FILE__, __LINE__);
                setup(0x000528E2U); w16(ae + 0x7CU, 2U);
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || ap_r.despawned || g16(ae + 0x7CU) != 1U || g32(ae) != 0x000528E2U) return stage_failure(__FILE__, __LINE__);
                // Bonus tally counter 0x052BDE: at the timer's end with +0x8D bit 2 it steps +0x70's BCD digit, adds 100000
                // to player 1's score by ABCD (a carry out saturates the top three bytes), redraws six tall digits (two LSPC
                // writes per cell) and moves to 0x052C36; the parent's +0x5E is bumped.
                {
                    const auto saved_score = g32(0x0010E86EU);
                    for (int pass = 0; pass < 2; ++pass) {
                        setup(0x00052BDEU); w32(ae + 0x0CU, 0x00101B00U); r.bytes[0x1B5FU] = 0U; r.bytes[0x1B5EU] = 3U;
                        w16(ae + 0x7CU, 1U); r.bytes[ae + 0x8DU - 0x100000U] = 0x0CU; w16(ae + 0x7EU, 0U);
                        w32(ae + 0x70U, 0x00900000U);
                        w32(0x0010E86EU, pass == 0 ? 0x00999500U : 0x99999900U);
                        ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                        if (!ap_r.ok || g32(ae) != 0x00052C36U || g32(ae + 0x70U) != 0x01000000U ||
                            g32(ae + 0x74U) != 0x00100000U || r.bytes[0x1B5EU] != 4U ||
                            g32(0x0010E86EU) != (pass == 0 ? 0x01099500U : 0x99999900U) ||
                            ap_r.lspc_writes.empty() || (ap_r.lspc_writes.size() % 2U) != 0U) return stage_failure(__FILE__, __LINE__);
                    }
                    w32(0x0010E86EU, saved_score);
                }
                for (const std::uint32_t h : {0x000A0A84U, 0x000A0D3AU, 0x0005E252U, 0x000ACC6EU, 0x00004D94U, 0x00004DCAU,
                                              0x0005DF0CU, 0x000D3620U, 0x00048830U, 0x0008BE98U, 0x0008BEB0U, 0x0005ECE2U,
                                              0x00045DA8U, 0x000C1A48U, 0x000C20DAU, 0x00059A80U})
                    if (!is_attached_part_actor_handler(h) || !is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                for (const std::uint32_t h : {0x000A0E16U, 0x00048984U, 0x00005C10U, 0x000421D2U, 0x0001E0C2U, 0x0001E282U,
                                              0x0001E2BAU, 0x0001E2EAU})
                    if (!is_native_actor_handler(h) || is_attached_part_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                // Flash timer 0x0D3620: with +0x6E set, +0x6F toggles into 0x10C246 while +0x6C counts down.
                {
                    const auto saved_flag = r.bytes[0xC246U];
                    setup(0x000D3620U); w16(ae + 0x6CU, 2U);
                    r.bytes[ae + 0x6EU - 0x100000U] = 1U; r.bytes[ae + 0x6FU - 0x100000U] = 0U;
                    ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                    if (!ap_r.ok || g16(ae + 0x6CU) != 1U || r.bytes[ae + 0x6FU - 0x100000U] != 0xFFU ||
                        r.bytes[0xC246U] != 0xFFU) return stage_failure(__FILE__, __LINE__);
                    ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                    if (!ap_r.ok || g16(ae + 0x6CU) != 0U || r.bytes[ae + 0x6FU - 0x100000U] != 0U ||
                        r.bytes[0xC246U] != 0U) return stage_failure(__FILE__, __LINE__);
                    r.bytes[0xC246U] = saved_flag;
                }
                // Tumbling body hit 0x08BE98 restarts the script 0x08AAA0 and waits for 0x08BEC8 next frame.
                setup(0x0008BE98U);
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || g32(ae) != 0x0008BEC8U) return stage_failure(__FILE__, __LINE__);
                // Whole-frame step: refuses to start unless the root frame actor (0x0015BA) heads the object list.
                {
                    auto blank = std::make_unique<CartridgeRam>();
                    auto banks = std::make_unique<NeoGeoPaletteBanks>();
                    const auto frame = run_native_frame_in_work_ram(*blank, p1, p2, *banks, NativeFrameInputs{});
                    if (frame.ok || frame.failed_stage != NativeFrameStage::precondition) return stage_failure(__FILE__, __LINE__);
                }
                // Player spawn gate 0x092C60: returns at once (RAM unchanged) while 0x10C312 is set; a slot above 1
                // declines.
                {
                    const auto saved_312 = r.bytes[0xC312U], saved_521 = r.bytes[0xC521U];
                    setup(0x00092C60U);
                    w16(ae + 0x6EU, 0U);
                    r.bytes[0xC312U] = 1U;
                    const auto before_gate = std::make_unique<CartridgeRam>(r);
                    const auto gate = run_player_actor_in_work_ram(r, p1, p2, ae, 0U);
                    if (!gate.ok || r.bytes != before_gate->bytes || !is_player_actor_handler(0x00092C60U)) return stage_failure(__FILE__, __LINE__);
                    w16(ae + 0x6EU, 2U);
                    if (run_player_actor_in_work_ram(r, p1, p2, ae, 0U).ok) return stage_failure(__FILE__, __LINE__);
                    w16(ae + 0x6EU, 0U);
                    r.bytes[0xC312U] = saved_312; r.bytes[0xC521U] = saved_521;
                }
                // Live rebel soldier states and their spawn entries 0x040CE0..0x040D22 run in the attached-part runner
                // (0x041F62 does not), and the ledge probe 0x09A11C rejects an unaligned or out-of-range actor without
                // touching RAM.
                for (const std::uint32_t h : {0x00040DEEU, 0x00040E4AU, 0x00041048U, 0x0004121AU, 0x0004143AU, 0x0004151CU,
                                              0x000415FEU, 0x00041668U, 0x00041836U, 0x00041914U, 0x00041B8CU, 0x00041D8AU,
                                              0x00040CE0U, 0x00040CEEU, 0x00040CFCU, 0x00040D10U, 0x00040D22U})
                    if (!is_attached_part_actor_handler(h) || !is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                if (is_attached_part_actor_handler(0x00041F62U)) return stage_failure(__FILE__, __LINE__);
                // Batch 16 entries: item set-up and pickup, score digits, death reaction, collapse and gore, rebel set-ups,
                // critter, emitter, dropped gear, effect set-ups, POW set-ups and ropes, standing rebel.
                for (const std::uint32_t h : {0x0005DC6EU, 0x0005DC76U, 0x0005DEE8U, 0x0005EA52U, 0x000713F8U, 0x0007172EU,
                                              0x0000B50EU, 0x0000B51CU, 0x0000B5C8U, 0x0000B8CCU, 0x0000B986U, 0x0000B9D4U,
                                              0x0008BFD8U, 0x00071198U, 0x000711BEU, 0x00071230U, 0x0007136EU, 0x000713A4U,
                                              0x0001E14CU, 0x00005EECU, 0x000964BEU, 0x0000507EU, 0x000052F2U, 0x0000B164U,
                                              0x0000B4A4U, 0x000498F2U, 0x00049908U, 0x0004A334U, 0x0006C2AEU, 0x0006C302U})
                    if (!is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                // Batch 19 entries: centipede set-ups, effect / flash / prisoner / bonus set-ups, the enemy death states
                // and the player's dying wait.
                for (const std::uint32_t h : {0x000ABF78U, 0x000AC884U, 0x000AC008U, 0x000AC01CU, 0x000AC030U, 0x000AC1DCU,
                                              0x00008452U, 0x0006B64AU, 0x000C1B9AU, 0x0000AF00U, 0x0000AF36U, 0x0005E7F4U,
                                              0x0005DF48U, 0x0005E14AU, 0x0008B87AU, 0x0008B91EU, 0x0008BD66U, 0x0008BBB8U,
                                              0x000947F0U})
                    if (!is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                {
                    // The death reaction does nothing without a hit class (+0x58 clear); the floor probe 0x09A21E and the
                    // death set-up reject an actor outside work RAM.
                    auto death = std::make_unique<CartridgeRam>();
                    if (apply_enemy_death_reaction_in_work_ram(*death, p1, p2, 0x00102000U, false) != EnemyDeathReaction::none)
                        return stage_failure(__FILE__, __LINE__);
                    if (apply_enemy_death_reaction_in_work_ram(*death, p1, p2, 0x000FFF00U, true) != EnemyDeathReaction::declined)
                        return stage_failure(__FILE__, __LINE__);
                    if (probe_terrain_floor_in_work_ram(*death, p1, p2, 0x000FFF00U, 0xFFFFU)) return stage_failure(__FILE__, __LINE__);
                    if (run_enemy_death_setup_in_work_ram(*death, p1, 0x00102000U, 0x00012345U, 0U) != EnemyDeathReaction::declined)
                        return stage_failure(__FILE__, __LINE__);
                }
                // Batch 20: the boss defeat, mission-clear and leap-off states.
                for (const std::uint32_t h : {0x000A08A2U, 0x000A08DEU, 0x0009F74EU, 0x0009FF44U, 0x000D360CU, 0x0009F4EEU,
                                              0x0009F512U, 0x0009F574U, 0x0009F58EU, 0x0009F5A0U, 0x0009F5CCU, 0x000A0762U,
                                              0x0003B730U, 0x0008F4ACU, 0x000949B4U, 0x000937ECU, 0x0009380CU})
                    if (!is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                {
                    // 0x073068: q = 0x10000 / 0x20 = 0x800; vx = 0x20 * q; vy = -0x10 * q + (0x20 * 0x3000) / 2.
                    const auto v = ballistic_launch_velocity(0x0020U, 0xFFF0U, 0xFFFFD000U, 0x0020U);
                    if (v[0] != 0x00010000U || v[1] != 0x00028000U) return stage_failure(__FILE__, __LINE__);
                    // At least two frames: q = 0x8000 (as a signed word -0x8000), and the drop is 2 * 0x3000 / 2.
                    const auto w = ballistic_launch_velocity(0x0001U, 0x0000U, 0x00003000U, 0x0001U);
                    if (w[0] != 0xFFFF8000U || w[1] != 0xFFFFD000U) return stage_failure(__FILE__, __LINE__);
                    // 0x0D4320 / 0x09253E: an inactive player is kind 0 and keeps its fields; an active one with a set
                    // record word reports +0x21 (0 would trap) and becomes invulnerable.
                    auto v_ram = std::make_unique<CartridgeRam>();
                    auto& vr = *v_ram;
                    const auto put32 = [&](std::uint32_t a, std::uint32_t v) {
                        for (std::uint32_t k = 0U; k < 4U; ++k) vr.bytes[a - 0x100000U + k] = static_cast<std::uint8_t>(v >> (24U - 8U * k));
                    };
                    const auto put16 = [&](std::uint32_t a, std::uint16_t v) {
                        vr.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U); vr.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v);
                    };
                    const auto get16 = [&](std::uint32_t a) {
                        return static_cast<std::uint16_t>((vr.bytes[a - 0x100000U] << 8U) | vr.bytes[a - 0x100000U + 1U]);
                    };
                    put32(0x00101494U, 0x0000214AU);
                    put32(0x0010153CU, 0x00093966U);
                    put16(0x0010E8A6U, 1U);
                    if (player_vehicle_kind_in_work_ram(vr, 0U) != std::optional<std::uint8_t>{0U}) return stage_failure(__FILE__, __LINE__);
                    if (player_vehicle_kind_in_work_ram(vr, 1U).has_value()) return stage_failure(__FILE__, __LINE__);
                    vr.bytes[0xE8A6U + 0x21U] = 3U;
                    if (player_vehicle_kind_in_work_ram(vr, 1U) != std::optional<std::uint8_t>{3U}) return stage_failure(__FILE__, __LINE__);
                    vr.bytes[0x153CU + 0x98U] = 0x04U;
                    make_players_invulnerable_in_work_ram(vr);
                    if (get16(0x0010153CU + 0x82U) != 0xFFFFU || vr.bytes[0x153CU + 0x14U] != 0x40U ||
                        vr.bytes[0x153CU + 0x98U] != 0U || get16(0x00101494U + 0x82U) != 0U) return stage_failure(__FILE__, __LINE__);
                    // 0x08FB48 traps (false) when the effect root 0x1013EC has a nonzero depth.
                    put16(0x001013ECU + 0x10U, 1U);
                    if (mission_complete_in_work_ram(vr, 0x00103000U)) return stage_failure(__FILE__, __LINE__);
                    // 0x096E7C does nothing without a descriptor at +0x2C.
                    const auto before_layer = vr.bytes;
                    StageLayerRamContext ctx{vr, p1, p2, [](std::uint32_t, std::uint16_t) {}, nullptr};
                    if (!draw_stage_layer_rect_and_sync_in_work_ram(ctx, 0x0010C538U, 0U, 0U, 0x13U, 0x0AU) ||
                        vr.bytes != before_layer) return stage_failure(__FILE__, __LINE__);
                }
                {
                    // 0x0CBA62: four ABCD steps into the P1 score; a carry out writes 99 99 99 over the first three bytes.
                    auto score = std::make_unique<CartridgeRam>();
                    score->bytes[0xE86EU] = 0x00U; score->bytes[0xE86FU] = 0x00U; score->bytes[0xE870U] = 0x09U; score->bytes[0xE871U] = 0x50U;
                    add_player_score_bcd_in_work_ram(*score, {0x00U, 0x00U, 0x03U, 0x00U}, 1U);
                    if (score->bytes[0xE870U] != 0x12U || score->bytes[0xE871U] != 0x50U || score->bytes[0xE86FU] != 0U) return stage_failure(__FILE__, __LINE__);
                    for (std::uint32_t k = 0U; k < 4U; ++k) score->bytes[0xE86EU + k] = 0x99U;
                    add_player_score_bcd_in_work_ram(*score, {0x00U, 0x00U, 0x00U, 0x01U}, 1U);
                    if (score->bytes[0xE86EU] != 0x99U || score->bytes[0xE86FU] != 0x99U || score->bytes[0xE870U] != 0x99U ||
                        score->bytes[0xE871U] != 0x00U) return stage_failure(__FILE__, __LINE__);
                    if (score->bytes[0xE878U] != 0U) return stage_failure(__FILE__, __LINE__);   // P2's score untouched with mask 1
                    // 0x092486: D0 >= 2 or D1 >= 5 trap; an inactive player refuses (carry clear).
                    if (grant_player_weapon_in_work_ram(*score, p1, 2U, 0U, 0U) ||
                        grant_player_weapon_in_work_ram(*score, p1, 0U, 5U, 0U)) return stage_failure(__FILE__, __LINE__);
                    for (std::uint32_t k = 0U; k < 4U; ++k)
                        score->bytes[0x1494U + k] = static_cast<std::uint8_t>(kObjectDeadHandlerAddress >> (24U - 8U * k));
                    const auto refused = grant_player_weapon_in_work_ram(*score, p1, 0U, 3U, 0U);
                    if (!refused || *refused) return stage_failure(__FILE__, __LINE__);
                }
                // 0x09782A walls: 0x3C reads the direction flag unless 0x10C35C is set; 0x00 / 0x38 / 0x40 / 0x44 have none.
                {
                    const auto down = terrain_vertical_shape_with_walls(0x3CU, 0U, 0x00123456U, 0U, 0xFFU);
                    const auto up = terrain_vertical_shape_with_walls(0x3CU, 0U, 0x00123456U, 0U, 0U);
                    if (!down || *down != ((~0x00123456U) & 0x7FFFFU) || !up || *up != ~(0x00123456U & 0x7FFFFU)) return stage_failure(__FILE__, __LINE__);
                    for (const std::uint16_t none : {0x00U, 0x38U, 0x40U, 0x44U})
                        if (terrain_vertical_shape_with_walls(none, 0U, 0U, 0U, 0U) != 0x80000000U) return stage_failure(__FILE__, __LINE__);
                    if (terrain_vertical_shape_with_walls(0x3CU, 0U, 0U, 1U, 0U) != 0x80000000U) return stage_failure(__FILE__, __LINE__);
                    // The floor snap 0x09A01C rejects an actor outside work RAM.
                    auto empty = std::make_unique<CartridgeRam>();
                    if (snap_actor_to_floor_in_work_ram(*empty, p1, 0x000FFF00U)) return stage_failure(__FILE__, __LINE__);
                }
                {
                    const auto before_probe = std::make_unique<CartridgeRam>(r);
                    if (probe_terrain_ledge_in_work_ram(r, p1, p2, 0x00101C81U, 4) ||
                        probe_terrain_ledge_in_work_ram(r, p1, p2, 0x000FFFF0U, 4) || r.bytes != before_probe->bytes)
                        return stage_failure(__FILE__, __LINE__);
                }
                for (const std::uint32_t h : {0x000106A4U, 0x00010A54U, 0x000AC8D4U, 0x000ABFECU, 0x0001E346U})
                    if (!is_small_effect_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                // Select join prompt 0x0105C2: "PRESS START" draws 33 LSPC words via 0x078BD2 and increments +0x6C.
                {
                    auto tr = r;
                    const auto saved_p1_feca = std::vector<std::uint8_t>(p1.begin() + 0x00FECAU, p1.begin() + 0x00FF10U);
                    const std::array<std::uint8_t, 15> press_start{
                        0x5CU, 0x70U, 0x00U, 'P', 'R', 'E', 'S', 'S', ' ', 'S', 'T', 'A', 'R', 'T', 0x00U};
                    std::copy(press_start.begin(), press_start.end(), p1.begin() + 0x00FEEEU);
                    tr.bytes[ae + 0x00U - 0x100000U] = 0x00U;
                    tr.bytes[ae + 0x01U - 0x100000U] = 0x01U;
                    tr.bytes[ae + 0x02U - 0x100000U] = 0x05U;
                    tr.bytes[ae + 0x03U - 0x100000U] = 0xC2U;
                    tr.bytes[ae + 0x6EU - 0x100000U] = 0x73U; tr.bytes[ae + 0x6FU - 0x100000U] = 0x1BU;
                    tr.bytes[ae + 0x70U - 0x100000U] = 0x00U; tr.bytes[ae + 0x71U - 0x100000U] = 0x00U;
                    tr.bytes[ae + 0x6CU - 0x100000U] = 0x00U; tr.bytes[ae + 0x6DU - 0x100000U] = 0x04U;
                    tr.bytes[0x11F4U] = 0U; tr.bytes[0x11F5U] = 0U; tr.bytes[0x11F6U] = 0x21U; tr.bytes[0x11F7U] = 0x4AU;
                    tr.bytes[0xC521U] = 0U; tr.bytes[0xFD82U] = 0U; tr.bytes[0x0004U] = 1U;
                    const auto jp = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    std::copy(saved_p1_feca.begin(), saved_p1_feca.end(), p1.begin() + 0x00FECAU);
                    if (!jp.ok || jp.lspc_writes.size() != 33U || jp.lspc_writes[0].address != 0x003C0000U ||
                        jp.lspc_writes[0].data != 0x731BU || jp.lspc_writes[2].data != 0x8200U ||
                        tr.bytes[ae + 0x6DU - 0x100000U] != 5U) return stage_failure(__FILE__, __LINE__);
                }
                // Structure rising part 0x0C1944 (delta < 0x20): advances +0x2C, updates +0x84 and 0x10E762 camera delta.
                {
                    setup(0x000C1944U);
                    auto tr = r;
                    tr.bytes[ae + 0x2CU - 0x100000U] = 0x00U; tr.bytes[ae + 0x2DU - 0x100000U] = 0x50U;
                    tr.bytes[ae + 0x86U - 0x100000U] = 0x00U; tr.bytes[ae + 0x87U - 0x100000U] = 0x40U;
                    tr.bytes[ae + 0x6EU - 0x100000U] = 0x00U; tr.bytes[ae + 0x6FU - 0x100000U] = 0x00U;
                    tr.bytes[ae + 0x84U - 0x100000U] = 0x00U; tr.bytes[ae + 0x85U - 0x100000U] = 0x01U;
                    tr.bytes[ae + 0x34U - 0x100000U] = 0x00U; tr.bytes[ae + 0x35U - 0x100000U] = 0x02U;
                    tr.bytes[ae + 0x36U - 0x100000U] = 0x00U; tr.bytes[ae + 0x37U - 0x100000U] = 0x00U;
                    const auto sr = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    if (!sr.ok || tr.bytes[ae + 0x2DU - 0x100000U] != 0x52U ||
                        tr.bytes[ae + 0x85U - 0x100000U] != 9U || tr.bytes[0xE763U] != 0x08U) return stage_failure(__FILE__, __LINE__);
                }
                // Boss hull entry 0x09F46C (above 0x90): writes LSPC auto-anim speed 0x3C0006 into 0x100012 and lspc_writes.
                {
                    setup(0x0009F46CU);
                    auto tr = r;
                    std::fill_n(tr.bytes.begin() + (ae - 0x100000U + 0x4EU), 0x50U, 0U);
                    tr.bytes[ae + 0x80U - 0x100000U] = 0x00U; tr.bytes[ae + 0x81U - 0x100000U] = 0xA0U;
                    tr.bytes[ae + 0x4EU - 0x100000U] = 0x00U; tr.bytes[ae + 0x4FU - 0x100000U] = 0x50U;
                    tr.bytes[ae + 0x70U - 0x100000U] = 0x00U; tr.bytes[ae + 0x71U - 0x100000U] = 0x50U;
                    const auto bh = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    if (!bh.ok || bh.lspc_writes.size() != 1U || bh.lspc_writes[0].address != 0x003C0006U ||
                        tr.bytes[ae + 0x03U - 0x100000U] != 0x6CU) return stage_failure(__FILE__, __LINE__);
                }
                // Platform parent-flash part 0x069170: depth follow-up 0x003094 + parent flash step 0x002DD6 (+0x5A: 3->4->3).
                {
                    setup(0x00069170U);
                    auto tr = r;
                    tr.bytes[ae + 0x0CU - 0x100000U] = 0x00U; tr.bytes[ae + 0x0DU - 0x100000U] = 0x10U;
                    tr.bytes[ae + 0x0EU - 0x100000U] = 0x1BU; tr.bytes[ae + 0x0FU - 0x100000U] = 0x00U;
                    tr.bytes[0x1B00U] = 0U; tr.bytes[0x1B01U] = 0x08U; tr.bytes[0x1B02U] = 0U; tr.bytes[0x1B03U] = 0U;
                    tr.bytes[0x1B5AU] = 3U;
                    tr.bytes[ae + 0x64U - 0x100000U] = 0x82U; tr.bytes[ae + 0x65U - 0x100000U] = 0x00U;
                    const auto pf = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    if (!pf.ok || tr.bytes[ae + 0x1EU - 0x100000U] != 0x80U ||
                        tr.bytes[ae + 0x1FU - 0x100000U] != 0x80U || tr.bytes[ae + 0x5AU - 0x100000U] != 3U) {
                        return stage_failure(__FILE__, __LINE__);
                    }
                }
                // Emitter flyer hover 0x01E346: timer 1 -> 0 hands off to 0x01E050 with Z = 0x8838.
                {
                    setup(0x0001E346U);
                    auto tr = r;
                    const auto saved_box = std::vector<std::uint8_t>(p1.begin() + 0x01FABAU, p1.begin() + 0x01FABAU + 8U);
                    std::fill_n(p1.begin() + 0x01FABAU, 4U, 0U);
                    p1[0x01FABAU + 4U] = 0x7FU; p1[0x01FABAU + 5U] = 0xFFU;
                    p1[0x01FABAU + 6U] = 0x7FU; p1[0x01FABAU + 7U] = 0xFFU;
                    tr.bytes[ae + 0x72U - 0x100000U] = 0x00U; tr.bytes[ae + 0x73U - 0x100000U] = 0x01U;
                    tr.bytes[ae + 0x7EU - 0x100000U] = 0x00U; tr.bytes[ae + 0x7FU - 0x100000U] = 0x20U;
                    const auto fly = run_small_effect_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    std::copy(saved_box.begin(), saved_box.end(), p1.begin() + 0x01FABAU);
                    if (!fly.ok || fly.despawned || tr.bytes[ae + 0x02U - 0x100000U] != 0xE0U ||
                        tr.bytes[ae + 0x03U - 0x100000U] != 0x50U || tr.bytes[ae + 0x64U - 0x100000U] != 0x88U ||
                        tr.bytes[ae + 0x65U - 0x100000U] != 0x38U || tr.bytes[ae + 0x32U - 0x100000U] != 0x20U) {
                        return stage_failure(__FILE__, __LINE__);
                    }
                }
                // Small effects: 0x004FC2 with an empty attack list only refreshes and animates on screen; 0x053C18
                // takes the depth follow-up (+0x1E = +0x64 - +0x40 for 0x8xxx) and stays while on screen.
                setup(0x00004FC2U); w32(ae + 0x80U, 0x000F0000U);
                auto se_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!se_r.ok || se_r.despawned || g32(ae + 0x80U) != 0x000F0000U || g32(ae) != 0x00004FC2U) return stage_failure(__FILE__, __LINE__);
                setup(0x00053C18U); w16(ae + 0x64U, 0x8200U);
                se_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!se_r.ok || g16(ae + 0x1EU) != 0x8080U || g32(ae) != 0x00053C18U) return stage_failure(__FILE__, __LINE__);
                for (const std::uint32_t h : {0x0000487EU, 0x00053BDAU, 0x000875B2U, 0x0009A310U})
                    if (!is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                // Bouncing object 0x00B976 in the air: friction 0xE00 toward zero (a negative +0x30 always gains it),
                // gravity 0x6000 in total, no landing.
                setup(0x0000B976U); w32(ae + 0x30U, 0x00010000U); r.bytes[ae + 0x5EU - 0x100000U] = 0U;
                se_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!se_r.ok || se_r.despawned || g32(ae + 0x30U) != 0x0000F200U || g32(ae + 0x34U) != 0xFFFFA000U ||
                    g32(ae) != 0x0000B976U) return stage_failure(__FILE__, __LINE__);
                setup(0x0000B976U); w32(ae + 0x30U, 0xFFFFFF00U);
                se_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!se_r.ok || g32(ae + 0x30U) != 0x00000D00U) return stage_failure(__FILE__, __LINE__);
                // Bound prisoner wait 0x00AFE6: the timer reaching zero switches to 0x00B048 while its category
                // still has actors; category 9 and above counts as empty and releases (0x00B164).
                setup(0x0000AFE6U); w16(ae + 0x86U, 1U); r.bytes[ae + 0x91U - 0x100000U] = 0U;
                r.bytes[ae + 0x7BU - 0x100000U] = 2U; r.bytes[0xC330U] = 1U;
                se_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!se_r.ok || g16(ae + 0x86U) != 0U || g32(ae) != 0x0000B048U) return stage_failure(__FILE__, __LINE__);
                setup(0x0000AFE6U); w16(ae + 0x86U, 5U); r.bytes[ae + 0x7BU - 0x100000U] = 9U;
                se_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!se_r.ok || g16(ae + 0x86U) != 4U || g32(ae) != 0x0000B164U) return stage_failure(__FILE__, __LINE__);
                r.bytes[0xC330U] = 0U;
                // Emitter 0x01EFBC: +0x7A reloads to 0x20 at zero and otherwise counts down.
                setup(0x0001EFBCU); w16(ae + 0x7AU, 0U);
                se_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!se_r.ok || g16(ae + 0x7AU) != 0x0020U || g32(ae) != 0x0001EFBCU) return stage_failure(__FILE__, __LINE__);
                se_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!se_r.ok || g16(ae + 0x7AU) != 0x001FU) return stage_failure(__FILE__, __LINE__);
                // Structure idle 0x0C1646: a clear +0x5E starts the countdown 0x0C1668 (+0x14 bit 7, +0x8A = 0x1E - 1);
                // borrows step cleanly through 0x0C1668 -> 0x0C16B0 -> 0x0C16F8 -> 0x0C1700 -> 0x0C1744.
                setup(0x000C1646U); r.bytes[ae + 0x5EU - 0x100000U] = 0U;
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || g32(ae) != 0x000C1668U || r.bytes[ae + 0x8AU - 0x100000U] != 0x1DU ||
                    (r.bytes[ae + 0x14U - 0x100000U] & 0x80U) == 0U) return stage_failure(__FILE__, __LINE__);
                {
                    auto tr = r;
                    const auto tr32 = [&](std::uint32_t addr) {
                        const auto off = addr - 0x00100000U;
                        return (static_cast<std::uint32_t>(tr.bytes[off]) << 24U) |
                               (static_cast<std::uint32_t>(tr.bytes[off + 1U]) << 16U) |
                               (static_cast<std::uint32_t>(tr.bytes[off + 2U]) << 8U) | tr.bytes[off + 3U];
                    };
                    const auto tw32 = [&](std::uint32_t addr, std::uint32_t v) {
                        const auto off = addr - 0x00100000U;
                        tr.bytes[off] = static_cast<std::uint8_t>(v >> 24U);
                        tr.bytes[off + 1U] = static_cast<std::uint8_t>(v >> 16U);
                        tr.bytes[off + 2U] = static_cast<std::uint8_t>(v >> 8U);
                        tr.bytes[off + 3U] = static_cast<std::uint8_t>(v);
                    };
                    tr.bytes[0x5AFAU] = 0U; tr.bytes[0x5AFBU] = 0U;
                    tr.bytes[0x5AD0U] = 0U; tr.bytes[0x5AD1U] = 0U;
                    tr.bytes[ae + 0x8AU - 0x100000U] = 0U;
                    auto br = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    if (!br.ok || tr32(ae) != 0x000C16B0U || tr.bytes[0xC521U] != 0xFFU || tr.bytes[0x640FU] != 0xFFU ||
                        tr32(0x0010E7E2U) != 0x000C1752U || tr32(0x0010E7E6U) != 0x000C1752U ||
                        tr.bytes[ae + 0x8AU - 0x100000U] != 0x31U) return stage_failure(__FILE__, __LINE__);
                    tr.bytes[ae + 0x8AU - 0x100000U] = 0U;
                    br = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    if (!br.ok || tr32(ae) != 0x000C16F8U || tr32(0x0010E7D2U) != 0x00080000U ||
                        tr.bytes[0x640DU] != 0xFFU || tr.bytes[ae + 0x91U - 0x100000U] != 0xFFU ||
                        tr.bytes[ae + 0x8AU - 0x100000U] != 0x31U) return stage_failure(__FILE__, __LINE__);
                    tr.bytes[ae + 0x8AU - 0x100000U] = 0U;
                    br = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    if (!br.ok || tr.bytes[ae + 0x8FU - 0x100000U] != 1U || tr32(ae) != 0x000C1700U) {
                        return stage_failure(__FILE__, __LINE__);
                    }
                    tr.bytes[0x5AD0U] = 0U; tr.bytes[0x5AD1U] = 1U;
                    tw32(0x00105ACCU, 0x00101D80U);
                    tw32(0x0010114CU + 8U, 0x00101E80U);
                    br = run_attached_part_actor_in_work_ram(tr, p1, p2, ae, 0U);
                    if (!br.ok || tr.bytes[0xC246U] != 1U || tr.bytes[ae + 0x67U - 0x100000U] != 0xFFU ||
                        tr.bytes[0xE75CU] != 0U || tr32(0x0010E7E2U) != 0U || tr32(0x0010E7E6U) != 0U ||
                        tr.bytes[0xC521U] != 0U || tr32(ae) != 0x000C1744U ||
                        tr.bytes[ae + 0x8AU - 0x100000U] != 0x63U || tr32(0x00101D80U) != 0x0005368AU) {
                        return stage_failure(__FILE__, __LINE__);
                    }
                    auto fl = r;
                    fl.bytes[0x5AFAU] = 0U; fl.bytes[0x5AFBU] = 0U;
                    fl.bytes[ae - 0x100000U] = 0U; fl.bytes[ae + 1U - 0x100000U] = 0x0CU;
                    fl.bytes[ae + 2U - 0x100000U] = 0x1DU; fl.bytes[ae + 3U - 0x100000U] = 0x0AU;
                    if (!run_attached_part_actor_in_work_ram(fl, p1, p2, ae, 0U).ok ||
                        fl.bytes[ae + 0x8CU - 0x100000U] != 3U || fl.bytes[ae + 0x8DU - 0x100000U] != 0x0BU ||
                        fl.bytes[ae + 2U - 0x100000U] != 0x1DU || fl.bytes[ae + 3U - 0x100000U] != 0x2AU) {
                        return stage_failure(__FILE__, __LINE__);
                    }
                    auto sw = r;
                    sw.bytes[ae - 0x100000U] = 0U; sw.bytes[ae + 1U - 0x100000U] = 0x05U;
                    sw.bytes[ae + 2U - 0x100000U] = 0x36U; sw.bytes[ae + 3U - 0x100000U] = 0x8AU;
                    if (!run_attached_part_actor_in_work_ram(sw, p1, p2, ae, 0U).ok ||
                        sw.bytes[ae + 2U - 0x100000U] != 0x36U || sw.bytes[ae + 3U - 0x100000U] != 0x92U) {
                        return stage_failure(__FILE__, __LINE__);
                    }
                }
                setup(0x000C162EU); r.bytes[ae + 0x5EU - 0x100000U] = 1U; r.bytes[ae + 0x90U - 0x100000U] = 7U;
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || g32(ae) != 0x000C1646U) return stage_failure(__FILE__, __LINE__);
                r.bytes[ae + 0x5EU - 0x100000U] = 0U; r.bytes[ae + 0x90U - 0x100000U] = 0U;
                // Linked chain 0x0A0074: the link's +0x98 bit 3 switches to 0x0A0092; 0x0A0174 switches to 0x0A0192
                // when +0x7C borrows; 0x0A0122's borrow (spawn 0x0A0E74) declines.
                setup(0x000A0074U); w32(ae + 0x6CU, 0x00101B00U); r.bytes[0x1B98U] = 0x08U; r.bytes[0x1B14U] = 0U;
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || ap_r.despawned || g32(ae) != 0x000A0092U) return stage_failure(__FILE__, __LINE__);
                setup(0x000A0174U); w32(ae + 0x6CU, 0x00101B00U); w16(ae + 0x7CU, 0U);
                ap_r = run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ap_r.ok || g32(ae) != 0x000A0192U || g16(ae + 0x7CU) != 0xFFFFU) return stage_failure(__FILE__, __LINE__);
                setup(0x000A0122U); w32(ae + 0x6CU, 0x00101B00U); w16(ae + 0x7CU, 0U);
                auto before_lc_storage = std::make_unique<CartridgeRam>(r);
                const auto& before_lc = *before_lc_storage;
                if (run_attached_part_actor_in_work_ram(r, p1, p2, ae, 0U).ok || r.bytes != before_lc.bytes) return stage_failure(__FILE__, __LINE__);
                r.bytes[0x1B98U] = 0U;
                // Enemy fall family: 0x0421FC refreshes and animates; the shared tail 0x041C86 switches to the despawn
                // 0x04209E once +0x3C is left of -0x60.
                setup(0x000421FCU);
                auto ef_r = run_enemy_fall_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ef_r.ok || g32(ae) != 0x000421FCU) return stage_failure(__FILE__, __LINE__);
                setup(0x000421FCU); w32(ae + 0x28U, 0xFF900000U);
                ef_r = run_enemy_fall_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ef_r.ok || ef_r.despawned || g32(ae) != 0x0004209EU) return stage_failure(__FILE__, __LINE__);
                for (const std::uint32_t h : {0x00041D12U, 0x00042158U, 0x0000B976U})
                    if (!is_native_actor_handler(h)) return stage_failure(__FILE__, __LINE__);
                // Animation opcode 0x14 call-out to 0x042886 sets +0x14 bit 3 and commits the pointer past it; an
                // unknown callback declines without writing.
                {
                    const std::uint8_t callout[6] = {0x14U, 0x06U, 0x00U, 0x04U, 0x28U, 0x86U};
                    for (std::uint32_t k = 0U; k < 6U; ++k) p1[0x5001AU + k] = callout[k];
                }
                setup(0x000421FCU); init_actor_animation_in_work_ram(r, ae, 0x0005001AU, 0x0100U);
                ef_r = run_enemy_fall_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ef_r.ok || (r.bytes[ae + 0x14U - 0x100000U] & 0x08U) == 0U || g32(ae + 0x20U) != 0x00050020U ||
                    g32(ae) != 0x000421FCU) return stage_failure(__FILE__, __LINE__);
                p1[0x5001CU] = 0x00U; p1[0x5001DU] = 0x08U; p1[0x5001EU] = 0x09U; p1[0x5001FU] = 0x1CU;
                w16(0x00109204U, 0x0040U); w16(0x0010920EU, 0x0080U);
                setup(0x000421FCU); init_actor_animation_in_work_ram(r, ae, 0x0005001AU, 0x0100U);
                ef_r = run_enemy_fall_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ef_r.ok || (r.bytes[ae + 0x13U - 0x100000U] & 0x04U) == 0U || g32(ae + 0x20U) != 0x00050020U) {
                    return stage_failure(__FILE__, __LINE__);
                }
                w16(0x00109204U, 0x0100U);
                setup(0x000421FCU); init_actor_animation_in_work_ram(r, ae, 0x0005001AU, 0x0100U);
                r.bytes[ae + 0x13U - 0x100000U] |= 0x04U;
                ef_r = run_enemy_fall_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!ef_r.ok || (r.bytes[ae + 0x13U - 0x100000U] & 0x04U) != 0U) return stage_failure(__FILE__, __LINE__);
                w16(0x00109204U, 0U); w16(0x0010920EU, 0U);
                p1[0x5001FU] = 0x88U;                                                  // 0x042888: not whitelisted
                setup(0x000421FCU); init_actor_animation_in_work_ram(r, ae, 0x0005001AU, 0x0100U);
                auto before_vm_storage = std::make_unique<CartridgeRam>(r);
                const auto& before_vm = *before_vm_storage;
                if (run_enemy_fall_actor_in_work_ram(r, p1, p2, ae, 0U).ok || r.bytes != before_vm.bytes) return stage_failure(__FILE__, __LINE__);
                for (std::uint32_t k = 0U; k < 6U; ++k) p1[0x5001AU + k] = 0U;
                // P2 polar helper (0x2E0506): sine/cosine words scaled by D0 asr 8.
                p2[0x1E0086U + 2U * 3U] = 0x01U; p2[0x1E0087U + 2U * 3U] = 0x00U;          // sin[3] = 0x100
                p2[0x1E0106U + 2U * 3U] = 0xFFU; p2[0x1E0107U + 2U * 3U] = 0x00U;          // cos[3] = -0x100
                const auto polar = p2_polar_vector(p2, 0x00020000U, 3U);              // magnitude 0x200
                if (!polar || polar->d0 != 0xFFFE0000U || polar->d1 != 0x00020000U) return stage_failure(__FILE__, __LINE__);
                std::fill_n(p2.begin() + 0x1E0086, 0x280, std::uint8_t{0});
                if (!is_native_actor_handler(0x000C17C0U) || is_native_actor_handler(0x000C17C2U)) return stage_failure(__FILE__, __LINE__);
                // Trivial handlers: 0x052904 is a bare rts; 0x0A091E advances the motion (+0x28 += +0x30), animates and
                // stays while the script holds.
                p1[0x50020] = 0x00; p1[0x50021] = 0x05;
                setup(0x00052904U);
                auto before_idle_storage = std::make_unique<CartridgeRam>(r);
                const auto& before_idle = *before_idle_storage;
                auto tr_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!tr_r.ok || tr_r.despawned || r.bytes != before_idle.bytes) return stage_failure(__FILE__, __LINE__);
                setup(0x000A091EU); w32(ae + 0x30U, 0x00020000U);
                tr_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!tr_r.ok || tr_r.despawned || g32(ae + 0x28U) != 0x00520000U || g32(ae) != 0x000A091EU) return stage_failure(__FILE__, __LINE__);
                w32(ae + 0x30U, 0U);
                // Freed prisoner rope piece 0x04A31C refreshes and animates (no cull) and switches to 0x04A0DA when its
                // script ends (end marker 0x28). The leaving prisoner 0x049E62 counts +0x76 down and switches to 0x04A0DA
                // at zero, after the static cull 0x04A0C4 (box 0x04A6D8) found it on screen.
                setup(0x0004A31CU); w32(ae + 0x28U, 0x04000000U);
                auto pow_r = run_pow_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!pow_r.ok || pow_r.despawned || g32(ae) != 0x0004A31CU) return stage_failure(__FILE__, __LINE__);
                p1[0x50030] = 0x28U; p1[0x50031] = 0x00U;
                setup(0x0004A31CU); init_actor_animation_in_work_ram(r, ae, 0x00050030U, 0x0100U);
                pow_r = run_pow_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!pow_r.ok || g32(ae) != 0x0004A0DAU) return stage_failure(__FILE__, __LINE__);
                p1[0x50030] = 0U;
                {
                    const std::uint8_t cull_box[8] = {0xFFU, 0xD8U, 0xFFU, 0x60U, 0x00U, 0x50U, 0x00U, 0xC0U};
                    for (std::uint32_t k = 0U; k < 8U; ++k) p1[0x4A6D8U + k] = cull_box[k];
                }
                setup(0x00049E62U); w16(ae + 0x76U, 2U);
                pow_r = run_pow_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!pow_r.ok || g16(ae + 0x76U) != 1U || g32(ae) != 0x00049E62U) return stage_failure(__FILE__, __LINE__);
                pow_r = run_pow_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!pow_r.ok || g16(ae + 0x76U) != 0U || g32(ae) != 0x0004A0DAU) return stage_failure(__FILE__, __LINE__);
                std::fill_n(p1.begin() + 0x4A6D8, 8, std::uint8_t{0});
                // Fading piece 0x0C182A: +0x1C fades by 5 and saturates at 0xFF (copied to +0x1D), gravity 0x5000;
                // with +0x1D at 0xFF it despawns. Timer 0x09F5B6 counts +0x94 down and hands over to 0x09F5CC.
                setup(0x000C182AU); r.bytes[ae + 0x1CU - 0x100000U] = 0xFDU; r.bytes[ae + 0x1DU - 0x100000U] = 0xFDU;
                auto sm_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!sm_r.ok || r.bytes[ae + 0x1CU - 0x100000U] != 0xFFU || r.bytes[ae + 0x1DU - 0x100000U] != 0xFFU ||
                    g32(ae + 0x34U) != 0xFFFFB000U || g32(ae + 0x2CU) != 0x017FB000U) return stage_failure(__FILE__, __LINE__);
                sm_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!sm_r.ok || !sm_r.despawned) return stage_failure(__FILE__, __LINE__);
                setup(0x0009F5B6U); w16(ae + 0x94U, 0U);
                sm_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!sm_r.ok || g16(ae + 0x94U) != 0xFFFFU || g32(ae) != 0x0009F5CCU) return stage_failure(__FILE__, __LINE__);
                setup(0x0006FF88U); w16(ae + 0x70U, 2U);
                sm_r = run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U);
                if (!sm_r.ok || g16(ae + 0x70U) != 1U || g32(ae) != 0x0006FF88U) return stage_failure(__FILE__, __LINE__);
                setup(0x0006FF88U); w16(ae + 0x70U, 0U); w32(ae + 0x0CU, 0U);
                auto before_cd_storage = std::make_unique<CartridgeRam>(r);
                const auto& before_cd = *before_cd_storage;
                if (run_small_effect_actor_in_work_ram(r, p1, p2, ae, 0U).ok || r.bytes != before_cd.bytes) return stage_failure(__FILE__, __LINE__);
                if (!is_native_actor_handler(0x00049B62U) || !is_native_actor_handler(0x0004A3F6U) ||
                    !is_native_actor_handler(0x0004A334U) || is_native_actor_handler(0x00049982U)) return stage_failure(__FILE__, __LINE__);
            }
            // Score award 0x0CBA18: BCD entry 0x0150 added to player 2's score (owner bit 1) with carries, a carry out
            // of the top byte saturates to 999999xx, and entries outside the 20-entry table 0x0F76EC are refused.
            {
                p1[0xF76ECU] = 0x01U; p1[0xF76EDU] = 0x50U;
                r.bytes[0xE878U] = 0x00U; r.bytes[0xE879U] = 0x00U; r.bytes[0xE87AU] = 0x99U; r.bytes[0xE87BU] = 0x60U;
                if (!apply_combat_score_award_in_work_ram(r, p1, 0x000F76ECU, 0x02U) || r.bytes[0xE878U] != 0x00U ||
                    r.bytes[0xE879U] != 0x01U || r.bytes[0xE87AU] != 0x01U || r.bytes[0xE87BU] != 0x10U) return stage_failure(__FILE__, __LINE__);
                p1[0xF76ECU] = 0x00U; p1[0xF76EDU] = 0x01U;
                for (std::uint32_t k = 0U; k < 4U; ++k) r.bytes[0xE86EU + k] = 0x99U;
                if (!apply_combat_score_award_in_work_ram(r, p1, 0x000F76ECU, 0x01U) || r.bytes[0xE86EU] != 0x99U ||
                    r.bytes[0xE86FU] != 0x99U || r.bytes[0xE870U] != 0x99U || r.bytes[0xE871U] != 0x00U) return stage_failure(__FILE__, __LINE__);
                if (apply_combat_score_award_in_work_ram(r, p1, 0x000F7714U, 0x01U)) return stage_failure(__FILE__, __LINE__);
                p1[0xF76EDU] = 0U;
                for (std::uint32_t k = 0U; k < 0x12U; ++k) r.bytes[0xE86EU + k] = 0U;
            }
            // Player runner: translated lower-body states are recognised; an untranslated one (0x093DD8) and a
            // bad slot decline with RAM unchanged.
            {
                if (!is_player_actor_handler(0x000941E0U) || !is_player_actor_handler(0x00093FEAU) ||
                    !is_player_actor_handler(0x0009482EU) || !is_player_actor_handler(0x00093BBEU) ||
                    !is_player_actor_handler(0x00093DDAU) || is_player_actor_handler(0x00093DD8U)) return stage_failure(__FILE__, __LINE__);
                std::vector<std::uint8_t> pl_p2(0x200000U, 0U);
                constexpr std::uint32_t pl = 0x00101494U;
                w32(pl, 0x00093DD8U);
                auto before_pl = r;
                if (run_player_actor_in_work_ram(r, p1, pl_p2, pl, 0U).ok || r.bytes != before_pl.bytes) return stage_failure(__FILE__, __LINE__);
                w32(pl, 0x00093966U); w16(pl + 0x6EU, 2U);
                before_pl = r;
                if (run_player_actor_in_work_ram(r, p1, pl_p2, pl, 0U).ok || r.bytes != before_pl.bytes) return stage_failure(__FILE__, __LINE__);
                std::fill_n(r.bytes.begin() + (pl - 0x100000U), 0x100, std::uint8_t{0});
            }
            // Join prompt HUD (P1 0x099062): slot 1 at +0x72 = 0x72C3 draws at 0x7343. AES (0x10FD82 = 0) reads the
            // credit at 0x100004; with a credit and blink phase 0 it draws "PRESS START" two cells per character
            // ('P' = 0x50 -> 0x4AA0 / 0x4AB0); phase 0x30 erases 11 x 2 cells; a joining slot (state 1) declines.
            {
                constexpr std::uint32_t jp = 0x00101F00U;
                const std::array<std::uint8_t, 16> join{0x00, 0x01, 0x00, 0x00, 0x01, 0x01, 0x02, 0x03,
                                                        0x00, 0x01, 0x02, 0x03, 0x00, 0x03, 0x03, 0x03};
                std::copy(join.begin(), join.end(), p1.begin() + 0x000B54);
                const std::string_view press = "\\ca\\p\x04PRESS START";
                std::copy(press.begin(), press.end(), p1.begin() + 0x098E80); p1[0x098E80 + press.size()] = 0U;
                w32(jp, kJoinPromptHudActorHandler); w16(jp + 0x6CU, 1U); w16(jp + 0x72U, 0x72C3U);
                r.bytes[0xFDB7U] = 0U; r.bytes[0xC51FU] = 0xFFU; r.bytes[0xF003U] = 0x03U; r.bytes[0xFD82U] = 0U;
                r.bytes[0x0002U] = 0U; r.bytes[0x0004U] = 0x01U; r.bytes[jp + 0x83U - 0x100000U] = 0xFFU;
                r.bytes[0xC519U] = 0x40U;
                auto jp_r = run_join_prompt_hud_actor_in_work_ram(r, p1, jp, std::nullopt);
                if (!jp_r.ok || !jp_r.drew || jp_r.lspc_writes.size() != 11U * 4U || r.bytes[0xC519U] != 0x41U ||
                    jp_r.lspc_writes[0] != LspcRegisterWrite{0x003C0000U, 0x7343U} ||
                    jp_r.lspc_writes[1] != LspcRegisterWrite{0x003C0002U, 0x4AA0U} ||
                    jp_r.lspc_writes[2] != LspcRegisterWrite{0x003C0000U, 0x7344U} ||
                    jp_r.lspc_writes[3] != LspcRegisterWrite{0x003C0002U, 0x4AB0U} ||
                    r.bytes[jp + 0x84U - 0x100000U] != 0xFFU || r.bytes[jp + 0x8BU - 0x100000U] != 0U) return stage_failure(__FILE__, __LINE__);
                r.bytes[0xC519U] = 0x30U;
                jp_r = run_join_prompt_hud_actor_in_work_ram(r, p1, jp, std::nullopt);
                if (!jp_r.ok || !jp_r.erased || jp_r.lspc_writes.size() != 11U * 2U * 2U + 3U ||
                    jp_r.lspc_writes[1] != LspcRegisterWrite{0x003C0002U, 0x0320U} ||
                    jp_r.lspc_writes.back() != LspcRegisterWrite{0x003C0002U, 0x0000U}) return stage_failure(__FILE__, __LINE__);
                r.bytes[0xFDB7U] = 1U;
                auto before_jp_storage = std::make_unique<CartridgeRam>(r);
                const auto& before_jp = *before_jp_storage;
                if (run_join_prompt_hud_actor_in_work_ram(r, p1, jp, std::nullopt).ok || r.bytes != before_jp.bytes)
                    return stage_failure(__FILE__, __LINE__);
                r.bytes[0xFDB7U] = 0U; r.bytes[0xC51FU] = 0U; r.bytes[0xF003U] = 0U; r.bytes[0x0004U] = 0U;
                std::fill_n(r.bytes.begin() + (jp - 0x100000U), 0x100, std::uint8_t{0});
            }
            // Credit display actor (P1 0x08EC88 / 0x08E986): with 0x101344 active and 0x10C313 steady, Soft-DIP bit 1
            // redraws "CREDITS   " + "12" at 0x737D (single slot, AES credits at 0x100004), three LSPC writes per
            // character; MVS credits need the host's BIOS bytes; the rising edge (0x08E5FC) is rejected.
            constexpr std::uint32_t cr = 0x00101E00U;
            const std::string_view plural = "CREDITS   ";
            std::copy(plural.begin(), plural.end(), p1.begin() + kCreditPluralStringAddress); p1[kCreditPluralStringAddress + 10U] = 0U;
            const std::string_view digits = "0123456789ABCDEF ";
            std::copy(digits.begin(), digits.end(), p1.begin() + 0x078C8E);
            w32(cr, kCreditDisplayActorHandler); w32(0x00101344U, 0x00012345U);
            r.bytes[0xC313U] = 0xFFU; r.bytes[cr + 0x70U - 0x100000U] = 0xFFU; r.bytes[0xFD91U] = 0x02U;
            r.bytes[0xFD82U] = 0U; r.bytes[0x0002U] = 0U; r.bytes[0x0004U] = 0x12U;
            auto cr_r = run_credit_display_actor_in_work_ram(r, p1, cr, NativeActorHost{});
            if (!cr_r.ok || !cr_r.drew || cr_r.resume_actor_a6 != cr || cr_r.lspc_writes.size() != 12U * 3U ||
                cr_r.lspc_writes[0] != LspcRegisterWrite{0x003C0000U, 0x737DU} ||
                cr_r.lspc_writes[1] != LspcRegisterWrite{0x003C0002U, 0x0343U} ||
                cr_r.lspc_writes[2] != LspcRegisterWrite{0x003C0000U, 0x8200U} ||
                cr_r.lspc_writes[30] != LspcRegisterWrite{0x003C0000U, 0x747DU} ||
                cr_r.lspc_writes[31] != LspcRegisterWrite{0x003C0002U, 0x0331U} ||
                cr_r.lspc_writes[34] != LspcRegisterWrite{0x003C0002U, 0x0332U}) return stage_failure(__FILE__, __LINE__);
            r.bytes[0xFD82U] = 0x80U;
            if (run_credit_display_actor_in_work_ram(r, p1, cr, NativeActorHost{}).ok) return stage_failure(__FILE__, __LINE__);
            cr_r = run_credit_display_actor_in_work_ram(r, p1, cr,
                NativeActorHost{0U, std::array<std::uint8_t, 2>{0x05U, 0U}});
            if (!cr_r.ok || cr_r.lspc_writes.size() != 11U * 3U || cr_r.lspc_writes[31] != LspcRegisterWrite{0x003C0002U, 0x0335U})
                return stage_failure(__FILE__, __LINE__);
            r.bytes[cr + 0x70U - 0x100000U] = 0U;
            auto before_cr_storage = std::make_unique<CartridgeRam>(r);
            const auto& before_cr = *before_cr_storage;
            if (run_credit_display_actor_in_work_ram(r, p1, cr, NativeActorHost{}).ok || r.bytes != before_cr.bytes) return stage_failure(__FILE__, __LINE__);
            r.bytes[0xC313U] = 0U;
            cr_r = run_credit_display_actor_in_work_ram(r, p1, cr, NativeActorHost{});
            if (!cr_r.ok || cr_r.drew || !cr_r.lspc_writes.empty() || r.bytes[cr + 0x70U - 0x100000U] != 0U) return stage_failure(__FILE__, __LINE__);
            if (!is_native_actor_handler(kCreditDisplayActorHandler)) return stage_failure(__FILE__, __LINE__);
            // Player HUD actor (P1 0x099306): steady frame for player 0 draws lives (1 char), score (7), ammo (3) and
            // bombs (2); a changed ammo count flashes (attr 0x303); a changed bar value (0x105BDA) writes 14 longs;
            // the HUD disabled only clears +0x84; the header draw (+0x84 == 0) is rejected.
            {
                constexpr std::uint32_t hud = 0x00101F00U;
                const std::array<std::uint8_t, 12> powers{0, 0, 0, 1, 0, 10, 0, 100, 0x03, 0xE8, 0x27, 0x10};
                std::copy(powers.begin(), powers.end(), p1.begin() + 0x078CFC);
                w32(hud, kPlayerHudActorHandler); w32(hud + 0x6EU, 0x00101494U); w32(0x00101494U, 0x00012345U);
                w16(hud + 0x6CU, 0U); w16(hud + 0x74U, 0x7000U); w16(hud + 0x76U, 0x7400U);
                r.bytes[hud + 0x82U - 0x100000U] = 3U; r.bytes[hud + 0x84U - 0x100000U] = 0xFFU;
                r.bytes[0xC51FU] = 0xFFU; w16(0x0010E882U, 0U);
                w32(0x0010E86EU, 0x00012345U);
                w16(0x0010C34CU, 150U); w16(hud + 0x78U, 150U);
                r.bytes[0xC348U] = 10U; r.bytes[0xC34AU] = 0U; r.bytes[hud + 0x88U - 0x100000U] = 10U;
                r.bytes[hud + 0x87U - 0x100000U] = 0x04U;
                w16(0x00105BDAU, 3U); r.bytes[hud + 0x89U - 0x100000U] = 3U; w16(hud + 0x7AU, 0U);
                auto hud_r = run_player_hud_actor_in_work_ram(r, p1, hud);
                if (!hud_r.ok || !hud_r.drew || hud_r.resume_actor_a6 != hud || hud_r.lspc_writes.size() != 13U * 3U ||
                    hud_r.lspc_writes[0] != LspcRegisterWrite{0x003C0000U, 0x70A2U} ||
                    hud_r.lspc_writes[1] != LspcRegisterWrite{0x003C0002U, 0x1333U}) return stage_failure(__FILE__, __LINE__);
                w16(0x0010C34CU, 149U);
                hud_r = run_player_hud_actor_in_work_ram(r, p1, hud);
                // Bit 0 of +0x87 is shared: the unchanged bomb count clears it again in the same frame.
                if (!hud_r.ok || g16(hud + 0x78U) != 149U || (r.bytes[hud + 0x87U - 0x100000U] & 1U) != 0U ||
                    hud_r.lspc_writes[8U * 3U + 1U].data >> 8U != 0x33U) return stage_failure(__FILE__, __LINE__);
                w16(0x00105BDAU, 5U);
                hud_r = run_player_hud_actor_in_work_ram(r, p1, hud);
                if (!hud_r.ok || hud_r.lspc_writes.size() != 13U * 3U + 28U || r.bytes[hud + 0x89U - 0x100000U] != 5U ||
                    hud_r.lspc_writes[39] != LspcRegisterWrite{0x003C0000U, 0x707CU} ||
                    hud_r.lspc_writes[40] != LspcRegisterWrite{0x003C0002U, 0x0310U} ||
                    hud_r.lspc_writes[49] != LspcRegisterWrite{0x003C0000U, 0x711CU} ||
                    hud_r.lspc_writes[50] != LspcRegisterWrite{0x003C0002U, 0x0320U}) return stage_failure(__FILE__, __LINE__);
                r.bytes[0xC51FU] = 0U;
                hud_r = run_player_hud_actor_in_work_ram(r, p1, hud);
                if (!hud_r.ok || hud_r.drew || r.bytes[hud + 0x84U - 0x100000U] != 0U) return stage_failure(__FILE__, __LINE__);
                r.bytes[0xC51FU] = 0xFFU;
                w16(hud + 0x72U, 0x7000U);
                hud_r = run_player_hud_actor_in_work_ram(r, p1, hud);
                if (!hud_r.ok || !hud_r.drew || (r.bytes[hud + 0x87U - 0x100000U] & 0x04U) == 0U ||
                    r.bytes[hud + 0x84U - 0x100000U] != 0xFFU || g16(hud + 0x7AU) != 0U ||
                    hud_r.lspc_writes.size() < 2U ||
                    hud_r.lspc_writes[0] != LspcRegisterWrite{0x003C0000U, 0x7000U} ||
                    hud_r.lspc_writes[1] != LspcRegisterWrite{0x003C0002U, 0x0320U}) return stage_failure(__FILE__, __LINE__);
                r.bytes[hud + 0x84U - 0x100000U] = 0U; w16(hud + 0x72U, 0x7500U);
                auto before_hud_storage = std::make_unique<CartridgeRam>(r);
                const auto& before_hud = *before_hud_storage;
                if (run_player_hud_actor_in_work_ram(r, p1, hud).ok || r.bytes != before_hud.bytes) return stage_failure(__FILE__, __LINE__);
                if (!is_native_actor_handler(kPlayerHudActorHandler)) return stage_failure(__FILE__, __LINE__);
                // Continue countdown (P1 0x09954E): +0x8B = 0 stops the mission clock (0x098C4A); a player who cannot join
                // (0x10F003 bit clear, 0x0997B0) sets it to 0xFF.
                r.bytes[0xC51FU] = 0U; r.bytes[0xFDB6U] = 2U; r.bytes[0xFD82U] = 0U; r.bytes[0x0002U] = 0U;
                w16(0x00101344U + 0x78U, 0x0800U); r.bytes[hud + 0x8AU - 0x100000U] = 0xFFU;
                for (const std::uint8_t joinable : {0x01U, 0x00U}) {
                    w32(hud, 0x0009954EU);
                    r.bytes[0xF003U] = joinable; r.bytes[hud + 0x8BU - 0x100000U] = 0x55U;
                    hud_r = run_player_hud_actor_in_work_ram(r, p1, hud);
                    if (!hud_r.ok || g16(hud) != 0x0009U || g16(hud + 2U) != 0x954EU || r.bytes[0xFDB6U] != 2U ||
                        r.bytes[hud + 0x8BU - 0x100000U] != (joinable != 0U ? 0x00U : 0xFFU)) return stage_failure(__FILE__, __LINE__);
                }
            }
        }
        // Mission event scripts (P1 0x0906D6..0x090E43): waits, immediates and conditions on a synthetic script.
        {
            auto ram_ptr = std::make_unique<CartridgeRam>();
            auto& r = *ram_ptr;
            const auto w16 = [&](std::uint32_t a, std::uint16_t v) { r.bytes[a - 0x100000U] = static_cast<std::uint8_t>(v >> 8U); r.bytes[a - 0x100000U + 1U] = static_cast<std::uint8_t>(v); };
            const auto w32 = [&](std::uint32_t a, std::uint32_t v) { w16(a, static_cast<std::uint16_t>(v >> 16U)); w16(a + 2U, static_cast<std::uint16_t>(v)); };
            const auto g16 = [&](std::uint32_t a) { return static_cast<std::uint16_t>((r.bytes[a - 0x100000U] << 8U) | r.bytes[a - 0x100000U + 1U]); };
            const auto g32 = [&](std::uint32_t a) { return (static_cast<std::uint32_t>(g16(a)) << 16U) | g16(a + 2U); };
            std::vector<std::uint8_t> rom(0x00060000U, 0U);
            // Script at 0x50000: [1 timer 2 frames] [0x0F centres 0x40, 0x8000] [0x10 lines 0x80, 0x20]
            // [0x0B if count[2] == 1 -> 0x0F centres 0x55/0x10] [0x0A random { 0x06 } end 4] [2 wait cond 0x11] [3 done]
            const std::vector<std::uint8_t> script{
                0x01, 0x04, 0x00, 0x02,
                0x0F, 0x06, 0x00, 0x40, 0x80, 0x00,
                0x10, 0x06, 0x00, 0x80, 0x00, 0x20,
                0x0B, 0x06, 0x02, 0x00, 0x00, 0x01,
                0x0F, 0x06, 0x00, 0x55, 0x00, 0x10,
                0x0A, 0x02, 0x06, 0x02, 0x04, 0x02,
                0x02, 0x06, 0x11, 0x00, 0x00, 0x00,
                0x03, 0x02};
            std::copy(script.begin(), script.end(), rom.begin() + 0x50000);
            constexpr std::uint32_t a6 = 0x00101800U;
            w32(a6, 0x000906D6U); w32(a6 + 0x6CU, 0x00050000U); w16(a6 + 0x70U, 0x1234U);
            w32(kObjectFrameStackSaveAddress, 0x0010F300U);
            w32(0x00101494U, 0x0000214AU); w32(0x0010153CU, 0x0000214AU);  // no players present
            r.bytes[0xC32EU + 2U] = 1U;
            seed_p2_rng_in_work_ram(r, 0x1234U);
            // Frame 1: init clears the timer and loads 2; frame 2: 1 left; frame 3: released, immediates run,
            // the random choice stores SP, and the condition wait (no players) releases into "done".
            auto res = run_event_script_actor_in_work_ram(r, rom, a6);
            if (!res.ok || g32(a6) != 0x000906E0U || g16(a6 + 0x70U) != 2U || g32(a6 + 0x6CU) != 0x00050000U) return stage_failure(__FILE__, __LINE__);
            res = run_event_script_actor_in_work_ram(r, rom, a6);
            if (!res.ok || g16(a6 + 0x70U) != 1U) return stage_failure(__FILE__, __LINE__);
            res = run_event_script_actor_in_work_ram(r, rom, a6);
            if (!res.ok || res.waits_released != 2U || res.random_draws != 1U || res.resume_actor_a6 != a6 ||
                g16(0x0010E7BAU) != 0x0055U || g16(0x0010E7BCU) != 0x0110U ||
                g16(0x0010C338U) != 0x0080U || g16(0x0010C33AU) != 0x0120U ||
                g32(0x0010C33CU) != 0x0010F300U - 12U ||
                g32(a6 + 0x6CU) != 0x00050028U || (r.bytes[a6 + 0x14U - 0x100000U] & 0x80U) == 0U) return stage_failure(__FILE__, __LINE__);
            // Conditions: count compare selectors, sum of categories, presence.
            std::copy_n(std::array<std::uint8_t, 4>{0x02, 0x01, 0x00, 0x00}.begin(), 4, rom.begin() + 0x51000);  // count[2] > 0
            std::copy_n(std::array<std::uint8_t, 4>{0x09, 0x02, 0x00, 0x05}.begin(), 4, rom.begin() + 0x51004);  // sum < 5
            std::copy_n(std::array<std::uint8_t, 4>{0x02, 0x04, 0x00, 0x00}.begin(), 4, rom.begin() + 0x51008);  // bad selector
            std::copy_n(std::array<std::uint8_t, 4>{0x12, 0x00, 0x00, 0x00}.begin(), 4, rom.begin() + 0x5100C);  // one player
            if (evaluate_event_script_condition_in_work_ram(r, rom, 0x51000U) != true ||
                evaluate_event_script_condition_in_work_ram(r, rom, 0x51004U) != true ||
                evaluate_event_script_condition_in_work_ram(r, rom, 0x51008U).has_value() ||
                evaluate_event_script_condition_in_work_ram(r, rom, 0x5100CU) != false) return stage_failure(__FILE__, __LINE__);
            // An unknown handler, or a wait command 4 (a trap), is rejected without change.
            w32(a6, 0x000906E0U); w32(a6 + 0x6CU, 0x00051010U); rom[0x51010U] = 0x04U;
            auto unchanged_storage = std::make_unique<CartridgeRam>(r);
            const auto& unchanged = *unchanged_storage;
            if (run_event_script_actor_in_work_ram(r, rom, a6).ok || r.bytes != unchanged.bytes) return stage_failure(__FILE__, __LINE__);
        }
        // Busy guard re-entry
        v_ram.bytes[0x008CU] = 0x80U;
        const auto vt_busy = run_frame_vblank_game_tick_in_work_ram(v_ram, true);
        if (!vt_busy.reentered_busy || vt_busy.subframe_counter_10008a != 1U || vt_busy.reached_30hz_cadence) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Normal tick reaches 2 -> drains 2 callbacks and resets SP + clears 0x8C, sets 0x8D=0xFF
        v_ram.bytes[0x008CU] = 0x00U;
        const auto vt_run = run_frame_vblank_game_tick_in_work_ram(v_ram, true);
        if (vt_run.reentered_busy || vt_run.subframe_counter_10008a != 2U ||
            !vt_run.reached_30hz_cadence || !vt_run.ran_vblank_callbacks ||
            vt_run.drained_callback_count != 2U || vt_run.vblank_done_flag_10008d != 0xFFU ||
            !vt_run.calls_dispatch_sound_002704 || v_ram.bytes[0x008CU] != 0U ||
            get32(v_ram, kFrameSchedulerStackTopAddress) != kFrameSchedulerStackTopAddress) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 2. 0x0015A0..0x001727: root actor init, tick (debug HUD, pause dim/restore, lockstep trap), elapsed/reset
        constexpr std::uint32_t kRoot = 0x001010A4U;
        v_ram.bytes[0xFE80U] = 1U;
        v_ram.bytes[0xF000U] = 0x01U;
        v_ram.bytes[0x008AU] = 2U;
        if (!init_frame_root_actor_in_work_ram(v_ram, kRoot) ||
            get32(v_ram, kRoot) != kFrameRootActorTickAddress ||
            v_ram.bytes[0x008EU] != 1U || v_ram.bytes[0x1099U] != 1U) {
            return stage_failure(__FILE__, __LINE__);
        }
        {
            auto tail_storage = std::make_unique<CartridgeRam>();
            auto& tail = *tail_storage;
            auto display_storage = std::make_unique<CartridgeRam>();
            auto& display = *display_storage;
            display.bytes[0xc247U]=1U;
            std::array<std::array<std::uint32_t,3>,2> writes{};
            unsigned write_count=0U;
            const auto display_start=begin_frame_root_display_in_work_ram(display,{},
                [&](std::uint32_t address,std::uint32_t value,std::uint8_t width) {
                    if (write_count<writes.size()) writes[write_count++]={address,value,width};
                });
            if (!display_start.completed || !display_start.palette.skipped_pending_flush || write_count!=2U ||
                writes[0]!=std::array<std::uint32_t,3>{0x3c0004U,0U,2U} ||
                writes[1]!=std::array<std::uint32_t,3>{0x3c0000U,0x82000000U,4U}) return stage_failure(__FILE__, __LINE__);
            unsigned scene_order=0U;
            display.bytes[0xf000U]=4U;
            const auto scene_start=begin_frame_root_scene_in_work_ram(display,0xa5U,
                [&](std::uint32_t address,std::uint32_t value,std::uint8_t width) {
                    if (address==0x3a0011U && value==0xa5U && width==1U && scene_order==0U) scene_order=1U;
                },[&] { if(scene_order==1U) scene_order=2U; });
            if(!scene_start.completed || !scene_start.shadow_write || scene_order!=2U) return stage_failure(__FILE__, __LINE__);
            display.bytes[0xf000U]=0U; scene_order=0U;
            const auto no_shadow=begin_frame_root_scene_in_work_ram(display,0U,{},[&] {scene_order=1U;});
            if(!no_shadow.completed || no_shadow.shadow_write || scene_order!=1U) return stage_failure(__FILE__, __LINE__);
            display.bytes[0xf000U]=4U;
            display.bytes[0xc54dU]=0x2aU;
            bool before_latch=false;
            const auto latched_scene=begin_frame_root_latched_scene_in_work_ram(display,0x55U,
                [&](std::uint32_t address,std::uint32_t value,std::uint8_t width) {
                    before_latch=address==0x3a0011U && value==0x55U && width==1U && display.bytes[0xc5bbU]==0U;
                });
            if(!latched_scene.scene.completed || !latched_scene.scene.shadow_write || !before_latch ||
                display.bytes[0xc5bbU]!=0x2aU || latched_scene.layers[0].render_x_82!=0x2a) return stage_failure(__FILE__, __LINE__);
            auto staged_scene_storage = std::make_unique<CartridgeRam>();
            auto& staged_scene = *staged_scene_storage;
            staged_scene.bytes[0xc54dU]=0x2aU;
            const auto scene_stage=stage_frame_root_scene_in_work_ram(staged_scene,{},0U,0U,{});
            if(!scene_stage.scene.scene.completed || !scene_stage.sprites.valid ||
                scene_stage.scene.layers[0].render_x_82!=0x2a || staged_scene.bytes[0xc5bbU]!=0x2aU ||
                !scene_stage.sprites.flipped_buffer || scene_stage.sprites.returned_d0!=0x10782cU) return stage_failure(__FILE__, __LINE__);
            const std::array<LspcVramWrite,3> planned{{{0x1000U,0x1234U},{0x1001U,0xabcdU},{0x1000U,0x5678U}}};
            std::array<LspcVramWrite,3> submitted{};
            std::size_t submitted_count=0U;
            if (!submit_lspc_vram_writes(planned,[&](std::uint16_t address,std::uint16_t value) {
                    if(submitted_count<submitted.size()) submitted[submitted_count++]={address,value};
                }) || submitted_count!=planned.size()) return stage_failure(__FILE__, __LINE__);
            for(std::size_t i=0;i<planned.size();++i)
                if(submitted[i].address!=planned[i].address || submitted[i].value!=planned[i].value) return stage_failure(__FILE__, __LINE__);
            if(submit_lspc_vram_writes(planned,{})) return stage_failure(__FILE__, __LINE__);
            bool handoff_written=false;
            if(!finish_frame_root_sprite_handoff(0xa5U,[&](std::uint32_t address,std::uint32_t value,std::uint8_t width) {
                handoff_written=address==0x3a0001U && value==0xa5U && width==1U;
            }) || !handoff_written || finish_frame_root_sprite_handoff(0U,{})) return stage_failure(__FILE__, __LINE__);
            auto rendered_storage = std::make_unique<CartridgeRam>();
            auto& rendered = *rendered_storage;
            std::vector<std::array<std::uint32_t,3>> render_writes;
            const auto rendered_scene=stage_frame_root_scene_with_video_in_work_ram(rendered,{},0U,0U,
                [&](std::uint32_t address,std::uint32_t value,std::uint8_t width) {render_writes.push_back({address,value,width});});
            if(!rendered_scene.sprite_writes_submitted || !rendered_scene.handoff_written || render_writes.size()!=1U ||
                render_writes[0]!=std::array<std::uint32_t,3>{0x3a0001U,0x2cU,1U}) return stage_failure(__FILE__, __LINE__);
            auto render_wait_storage = std::make_unique<CartridgeRam>();
            auto& render_wait = *render_wait_storage;
            render_wait.bytes[0x7c2eU+0x15d4U]=0xffU;
            const auto waiting_scene=stage_frame_root_scene_with_video_in_work_ram(render_wait,{},0U,0U,
                [](std::uint32_t,std::uint32_t,std::uint8_t){});
            if(!waiting_scene.staged.sprites.waiting_on_other_buffer || !waiting_scene.sprite_writes_submitted ||
                waiting_scene.handoff_written) return stage_failure(__FILE__, __LINE__);
            auto render_frame_storage = std::make_unique<CartridgeRam>();
            auto& render_frame = *render_frame_storage;
            render_frame.bytes[0xc247U]=1U;
            std::vector<std::array<std::uint32_t,3>> frame_writes;
            const auto frame_render=render_frame_root_in_work_ram(render_frame,{},0U,0U,
                [&](std::uint32_t address,std::uint32_t value,std::uint8_t width) {frame_writes.push_back({address,value,width});});
            if(!frame_render.display.completed || !frame_render.scene.handoff_written || frame_writes.size()!=3U ||
                frame_writes[0]!=std::array<std::uint32_t,3>{0x3c0004U,0U,2U} ||
                frame_writes[1]!=std::array<std::uint32_t,3>{0x3c0000U,0x82000000U,4U} ||
                frame_writes[2]!=std::array<std::uint32_t,3>{0x3a0001U,0x2cU,1U}) return stage_failure(__FILE__, __LINE__);
            auto render_with_vblank_storage = std::make_unique<CartridgeRam>();
            auto& render_with_vblank = *render_with_vblank_storage;
            NeoGeoPaletteBanks palette_banks{};
            render_with_vblank.bytes[0xc247U]=1U;
            render_with_vblank.bytes[0xa23aU]=0x80U;
            render_with_vblank.bytes[0xa23cU]=0x12U;
            render_with_vblank.bytes[0xa23dU]=0x34U;
            const auto render_flush=render_frame_root_with_palette_vblank_in_work_ram(
                render_with_vblank,palette_banks,{},0U,0U,[](std::uint32_t,std::uint32_t,std::uint8_t){});
            if(!render_flush.render.display.completed || !render_flush.palette_vblank_applied ||
                !render_flush.palette_vblank.dirty_flush_executed || !render_flush.render.scene.handoff_written ||
                render_with_vblank.bytes[0xc247U]!=0U || render_with_vblank.bytes[0xa23aU]!=0U ||
                palette_banks.bank0[17]!=0x1234U) return stage_failure(__FILE__, __LINE__);
            tail.bytes[0x008eU] = 1U;
            tail.bytes[0x5b0aU] = 1U;
            const auto normal = continue_frame_root_after_pause_in_work_ram(tail, kRoot, 1U);
            if (!normal.valid || !normal.parity_ticked || normal.waiting_for_vblank ||
                get16(tail, kRoot + 0x6cU) != 1U || get16(tail, 0x10000eU) != 1U ||
                tail.bytes[0x5b0aU] != 2U) { std::cerr << "root normal failed\n"; return stage_failure(__FILE__, __LINE__); }
            const auto paused = continue_frame_root_after_pause_in_work_ram(tail, kRoot, 0U);
            if (!paused.waiting_for_vblank || !paused.palette_dim_requested || paused.parity_ticked ||
                tail.bytes[kRoot - 0x100000U + 0x6eU] != 0xffU || get16(tail, 0x10000eU) != 1U)
                { std::cerr << "root pause failed\n"; return stage_failure(__FILE__, __LINE__); }
            tail.bytes[0x008aU] = 0U;
            tail.bytes[0x008dU] = 0x35U;
            if (poll_frame_vblank_wait_in_work_ram(tail) != 0x1650U || tail.bytes[0x008dU] != 0x35U)
                return stage_failure(__FILE__, __LINE__);
            tail.bytes[0x008dU] = 0xb5U;
            if (poll_frame_vblank_wait_in_work_ram(tail) != 0x1658U || tail.bytes[0x008dU] != 0x35U ||
                poll_frame_vblank_wait_in_work_ram(tail) != 0x1650U)
                return stage_failure(__FILE__, __LINE__);
            tail.bytes[0x008aU] = 3U;
            tail.bytes[0x008bU] = 0x77U;
            const auto frame_waiting = poll_and_finish_frame_vblank_in_work_ram(tail);
            if (frame_waiting.next_pc != 0x1650U || frame_waiting.vblank.ready ||
                tail.bytes[0x008aU] != 3U || tail.bytes[0x008bU] != 0x77U) return stage_failure(__FILE__, __LINE__);
            tail.bytes[0x008dU] = 0xb5U;
            const auto frame_ready = poll_and_finish_frame_vblank_in_work_ram(tail);
            if (frame_ready.next_pc != 0x166eU || !frame_ready.vblank.ready ||
                frame_ready.vblank.elapsed_vblanks != 3U || frame_ready.vblank.video_register_long != 0x82000000U ||
                tail.bytes[0x008dU] != 0x35U || tail.bytes[0x008aU] != 0U || tail.bytes[0x008bU] != 3U)
                return stage_failure(__FILE__, __LINE__);
            tail.bytes[0x008aU] = 0U;
            if (pause_vblank_wait_target(tail) != 0x16b4U) return stage_failure(__FILE__, __LINE__);
            tail.bytes[0x008aU] = 1U;
            if (pause_vblank_wait_target(tail) != 0x16b4U) return stage_failure(__FILE__, __LINE__);
            tail.bytes[0x008bU] = 0x77U;
            if (resume_pause_after_vblank_in_work_ram(tail).ready || tail.bytes[0x008bU] != 0x77U ||
                tail.bytes[0x008aU] != 1U) return stage_failure(__FILE__, __LINE__);
            tail.bytes[0x008aU] = 2U;
            if (pause_vblank_wait_target(tail) != 0x1658U) return stage_failure(__FILE__, __LINE__);
            const auto wait_resume=resume_pause_after_vblank_in_work_ram(tail);
            if (!wait_resume.ready || wait_resume.elapsed_vblanks != 2U || wait_resume.video_register_long != 0x82000000U ||
                tail.bytes[0x008aU] != 0U || tail.bytes[0x008bU] != 2U) return stage_failure(__FILE__, __LINE__);
            tail.bytes[0x008aU] = 0xffU;
            if (pause_vblank_wait_target(tail) != 0x1658U) return stage_failure(__FILE__, __LINE__);
            const auto resumed = continue_frame_root_after_pause_in_work_ram(tail, kRoot, 1U);
            if (!resumed.palette_restore_requested || !resumed.parity_ticked ||
                tail.bytes[0x008fU] != 0xffU || tail.bytes[0x5b0aU] != 1U ||
                get16(tail, 0x10000eU) != 2U) { std::cerr << "root resume failed\n"; return stage_failure(__FILE__, __LINE__); }
            tail.bytes[0x000fU] = 9U;
            const auto trapped = continue_frame_root_after_pause_in_work_ram(tail, kRoot, 1U);
            if (!trapped.counter_trap || trapped.parity_ticked || get16(tail, 0x10000eU) != 9U)
                { std::cerr << "root trap failed\n"; return stage_failure(__FILE__, __LINE__); }
            auto palette_tail_storage = std::make_unique<CartridgeRam>();
            auto& palette_tail = *palette_tail_storage;
            palette_tail.bytes[0x008eU] = 1U;
            for (unsigned n=0;n<20U;++n) palette_tail.bytes[0xc21aU+n]=static_cast<std::uint8_t>(n+1U);
            const auto before_palette = palette_tail.bytes;
            const auto palette_pause = continue_frame_root_after_pause_with_palette_in_work_ram(palette_tail, kRoot, 0U);
            if (!palette_pause.waiting_for_vblank || !palette_pause.palette_dim_requested ||
                palette_tail.bytes[0xc22dU] != 4U ||
                get16(palette_tail, 0x10c220U) != 0xf000U) return stage_failure(__FILE__, __LINE__);
            for (unsigned n=0;n<20U;++n)
                if (palette_tail.bytes[0xc22eU+n] != before_palette[0xc21aU+n]) return stage_failure(__FILE__, __LINE__);
            palette_tail.bytes[0xc247U]=1U;
            palette_tail.bytes[0x008aU]=1U;
            const auto wait_start=begin_pause_vblank_wait_in_work_ram(palette_tail,{});
            if (!wait_start.palette_completed || !wait_start.palette.fade_stepped ||
                !wait_start.palette.skipped_pending_flush || wait_start.next_address!=0x16b4U ||
                palette_tail.bytes[0xc22dU]!=3U) return stage_failure(__FILE__, __LINE__);
            const auto palette_resume = continue_frame_root_after_pause_with_palette_in_work_ram(palette_tail, kRoot, 1U);
            if (!palette_resume.palette_restore_requested || !palette_resume.parity_ticked) return stage_failure(__FILE__, __LINE__);
            for (unsigned n=0;n<20U;++n)
                if (palette_tail.bytes[0xc21aU+n] != before_palette[0xc21aU+n]) return stage_failure(__FILE__, __LINE__);
        }
        // Normal tick with debug HUD active: lspc line 0x108 -> 0x108 - 0x100 = 0x0008; hi byte overwritten by 0x02 vblank -> 0x0208
        const auto rt_ok = step_frame_root_actor_tick_in_work_ram(v_ram, kRoot, static_cast<std::uint16_t>(0x0108U << 7U), 1U);
        if (!rt_ok.valid || rt_ok.trapped_counter_mismatch || !rt_ok.drew_debug_hud ||
            rt_ok.cpu_load_100090 != 0x0208U || rt_ok.last_frame_vblanks_10008b != 2U ||
            rt_ok.next_frame_counter_10000e != 1U || get16(v_ram, kRoot + 0x6CU) != 1U ||
            get_frame_elapsed_vblanks_from_work_ram(v_ram) != 2U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Pause entry (1 -> 0 dims and does NOT advance frame counter)
        const auto rt_dim = step_frame_root_actor_tick_in_work_ram(v_ram, kRoot, 0U, 0U);
        if (!rt_dim.dimmed_for_pause || rt_dim.pause_mode_10008e != 0U ||
            v_ram.bytes[static_cast<std::size_t>(kRoot - 0x00100000U) + 0x6EU] != 0xFFU ||
            rt_dim.next_frame_counter_10000e != 1U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Unpause (0 -> 1 restores and pulses 0x10008F = 0xFF, increments counter to 2)
        const auto rt_res = step_frame_root_actor_tick_in_work_ram(v_ram, kRoot, 0U, 1U);
        if (!rt_res.restored_from_pause || rt_res.pause_resume_pulse_10008f != 0xFFU ||
            rt_res.next_frame_counter_10000e != 2U || get16(v_ram, kRoot + 0x6CU) != 2U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Reset counters + counter mismatch trap
        reset_frame_counters_in_work_ram(v_ram);
        if (get16(v_ram, 0x0010000EU) != 0U || get16(v_ram, kRoot + 0x6CU) != 0U) {
            return stage_failure(__FILE__, __LINE__);
        }
        v_ram.bytes[0x000FU] = 5U;
        if (!step_frame_root_actor_tick_in_work_ram(v_ram, kRoot, 0U, 1U).trapped_counter_mismatch) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 3. 0x001728..0x0019E1: Pause init, inhibit, poll, full state machine
        auto p_ram_storage = std::make_unique<CartridgeRam>();
        auto& p_ram = *p_ram_storage;
        p_ram.bytes[0xFE80U] = 0U; // standard release mode
        init_pause_state_in_work_ram(p_ram);
        enable_pause_inhibit_in_work_ram(p_ram);
        p_ram.bytes[0x0088U] = 2U;
        p_ram.bytes[0xFD82U] = 0U;
        p_ram.bytes[0xFDB6U] = 1U;
        p_ram.bytes[0x651EU] = 0x10U;
        p_ram.bytes[0x6529U] = 0x02U; // P1 pause
        if (poll_pause_start_select_buttons_from_work_ram(p_ram) != 0x0002U ||
            step_pause_check_and_tick_in_work_ram(p_ram).return_mode_d0 != 1U) {
            return stage_failure(__FILE__, __LINE__); // inhibited!
        }
        disable_pause_inhibit_in_work_ram(p_ram);
        const auto p_enter = step_pause_check_and_tick_in_work_ram(p_ram);
        if (!p_enter.entered_pause || p_enter.return_mode_d0 != 0U ||
            p_ram.bytes[0x1096U] != 0xFFU || p_ram.bytes[0x10A2U] != 0x10U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // First paused tick with Start released wraps 0xFF -> 0x00 -> shows "PAUSE" string 0x001758
        p_ram.bytes[0x6529U] = 0x00U;
        const auto p_blink0 = step_pause_check_and_tick_in_work_ram(p_ram);
        if (p_blink0.return_mode_d0 != 0U || p_blink0.hud_string_address != kPauseHudShowStringAddress) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Phase 0x17 -> 0x18 draws clear string 0x001768
        p_ram.bytes[0x109CU] = 0x17U;
        const auto p_blink18 = step_pause_check_and_tick_in_work_ram(p_ram);
        if (p_blink18.return_mode_d0 != 0U || p_blink18.hud_string_address != kPauseHudClearStringAddress) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Standard release unpause restores newly pressed edge bits (0x30 ^ 0x10 & 0x30 = 0x20)
        p_ram.bytes[0x6529U] = 0x02U;
        p_ram.bytes[0x651EU] = 0x30U;
        p_ram.bytes[0x651FU] = 0x01U;
        const auto p_exit = step_pause_check_and_tick_in_work_ram(p_ram);
        if (!p_exit.exited_pause || p_exit.return_mode_d0 != 1U ||
            p_exit.hud_string_address != kPauseHudClearStringAddress ||
            p_ram.bytes[0x1096U] != 0U || p_ram.bytes[0x651FU] != 0x21U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Developer mode: Start while paused opens the menu, whose first tick follows at once. It stays open while its tick
        // returns 0. Once closed, 1 in 0x10109E ends the pause too.
        p_ram.bytes[0x1096U] = 0xFFU;
        p_ram.bytes[0x1099U] = 1U;
        p_ram.bytes[0x0088U] = 2U;
        p_ram.bytes[0x652DU] = 0x80U; // P1 bit 1
        const auto p_dbg_open = step_pause_check_and_tick_in_work_ram(p_ram);
        if (!p_dbg_open.opened_debug_menu || p_dbg_open.return_mode_d0 != 0U ||
            p_ram.bytes[0x1097U] != 0xFFU) {
            return stage_failure(__FILE__, __LINE__);
        }
        p_ram.bytes[0x109FU] = 0x01U;
        const auto p_dbg_stay = step_pause_check_and_tick_in_work_ram(p_ram, 0U);
        if (p_dbg_stay.exited_pause || p_dbg_stay.return_mode_d0 != 0U || p_ram.bytes[0x1097U] != 0xFFU) {
            return stage_failure(__FILE__, __LINE__);
        }
        p_ram.bytes[0x109FU] = 0x02U;
        const auto p_dbg_close = step_pause_check_and_tick_in_work_ram(p_ram, 0xFFU);
        if (p_dbg_close.exited_pause || p_dbg_close.return_mode_d0 != 0U || p_ram.bytes[0x1097U] != 0U ||
            p_ram.bytes[0x1096U] != 0xFFU) {
            return stage_failure(__FILE__, __LINE__);
        }
        p_ram.bytes[0x1097U] = 0xFFU;
        p_ram.bytes[0x109FU] = 0x01U;
        const auto p_dbg_exit = step_pause_check_and_tick_in_work_ram(p_ram, 0xFFU);
        if (!p_dbg_exit.exited_pause || p_dbg_exit.return_mode_d0 != 1U || p_ram.bytes[0x1097U] != 0U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Debug single-step (bit 0 = 0x0001 -> ret 2)
        p_ram.bytes[0x1096U] = 0xFFU;
        p_ram.bytes[0x109AU] = 0U;
        p_ram.bytes[0x652DU] = 0x00U;
        p_ram.bytes[0x6529U] = 0x01U;
        const auto p_step = step_pause_check_and_tick_in_work_ram(p_ram);
        if (!p_step.single_step_frame || p_step.return_mode_d0 != 2U || p_ram.bytes[0x109BU] != 0x0FU) {
            return stage_failure(__FILE__, __LINE__);
        }
    }
    // M2 rollback tests: stack/read-before-write/bounds-checked in-place transactions.
    {
        const auto put16 = [](CartridgeRam& ram, std::uint32_t a, std::uint16_t v) {
            ram.bytes[a - 0x00100000U] = static_cast<std::uint8_t>(v >> 8U);
            ram.bytes[a - 0x00100000U + 1U] = static_cast<std::uint8_t>(v);
        };
        const auto put32 = [&](CartridgeRam& ram, std::uint32_t a, std::uint32_t v) {
            put16(ram, a, static_cast<std::uint16_t>(v >> 16U));
            put16(ram, a + 2U, static_cast<std::uint16_t>(v));
        };

        // 1. tick_all_dynamic_terrain_slots_in_work_ram rolls back slot 0 cooldown when slot 1 fails.
        {
            auto ram_ptr = std::make_unique<CartridgeRam>();
            auto& r = *ram_ptr;
            put16(r, kDynamicTerrainSlotBaseAddress + 0x2AU, 5U);
            put32(r, kDynamicTerrainSlotBaseAddress + kDynamicTerrainSlotStride + 0x10U, 0x0010FFFFU);
            auto before = std::make_unique<CartridgeRam>(r);
            if (tick_all_dynamic_terrain_slots_in_work_ram(r).has_value() || r.bytes != before->bytes) {
                return stage_failure(__FILE__, __LINE__);
            }
        }

        // 2. attach_or_update_dynamic_terrain_slot_in_work_ram rolls back +0x68 and slot bytes on bad parent.
        {
            auto ram_ptr = std::make_unique<CartridgeRam>();
            auto& r = *ram_ptr;
            constexpr std::uint32_t actor = 0x00103000U;
            r.bytes[actor + 0x68U - 0x00100000U] = 0xFFU;
            put32(r, actor + 0x38U, 0x0010FFFFU);
            auto before = std::make_unique<CartridgeRam>(r);
            const auto res = attach_or_update_dynamic_terrain_slot_in_work_ram(r, actor, 0x00012340U, 0, 0);
            if (res.valid || r.bytes != before->bytes) {
                return stage_failure(__FILE__, __LINE__);
            }
        }

        // 3. tick_player_hud_state_in_work_ram rolls back frame and combo counters on invalid vehicle kind 0.
        {
            auto ram_ptr = std::make_unique<CartridgeRam>();
            auto& r = *ram_ptr;
            std::vector<std::uint8_t> p1(0x100000U, 0U);
            constexpr std::uint32_t p1_slot = 0x00101494U;
            put32(r, p1_slot, 0x00093000U);  // active (not dead handler)
            r.bytes[p1_slot + 0x14U - 0x00100000U] = 0x00U;
            put32(r, kPlayerHudFrameCounterAddress, 0x00001234U);
            r.bytes[0x00105C98U - 0x00100000U] = 1U;
            put16(r, 0x00105C92U, 7U);
            put16(r, 0x0010E882U, 1U);  // vehicle record active
            r.bytes[0x0010E882U + 0x21U - 0x00100000U] = 0U;  // invalid kind 0 -> trap #15
            auto before = std::make_unique<CartridgeRam>(r);
            if (tick_player_hud_state_in_work_ram(r, p1) || r.bytes != before->bytes) {
                return stage_failure(__FILE__, __LINE__);
            }
        }

        // 4. run_mission_checkpoint_tick_in_work_ram leaves RAM unchanged on out-of-bounds pointer.
        {
            auto ram_ptr = std::make_unique<CartridgeRam>();
            auto& r = *ram_ptr;
            std::vector<std::uint8_t> p1(0x100000U, 0U), p2(0x200000U, 0U);
            r.bytes[0xF001U] = 0U;  // debug bit clear (fast path)
            r.bytes[kRespawnCheckpointEnableAddress - 0x00100000U] = 1U;
            put32(r, kRespawnCheckpointPointerAddress, 0x00110000U);
            auto before = std::make_unique<CartridgeRam>(r);
            if (run_mission_checkpoint_tick_in_work_ram(r, p1, p2) || r.bytes != before->bytes) {
                return stage_failure(__FILE__, __LINE__);
            }
        }

        // 5. run_join_prompt_hud_actor_in_work_ram rolls back all mutated bytes when BIOS credits are missing.
        {
            auto ram_ptr = std::make_unique<CartridgeRam>();
            auto& r = *ram_ptr;
            std::vector<std::uint8_t> p1(0x100000U, 0U);
            constexpr std::uint32_t actor = 0x00103000U;
            put32(r, actor, kJoinPromptHudActorHandler);
            put16(r, actor + 0x6CU, 0U);
            r.bytes[0xFD82U] = 1U;  // MVS mode
            r.bytes[0xC51FU] = 1U;  // shown
            r.bytes[0xF003U] = 1U;  // slot 0 allowed to join
            r.bytes[actor + 0x83U - 0x00100000U] = 0x11U;
            r.bytes[actor + 0x84U - 0x00100000U] = 0x22U;
            r.bytes[actor + 0x8BU - 0x00100000U] = 0x33U;
            r.bytes[0xC518U] = 0x44U;
            r.bytes[0xC519U] = 0x55U;
            r.bytes[0xFDB0U] = 0x66U;
            r.bytes[0xFDB6U] = 0x00U;
            auto before = std::make_unique<CartridgeRam>(r);
            const auto res = run_join_prompt_hud_actor_in_work_ram(r, p1, actor, std::nullopt);
            if (res.ok || r.bytes != before->bytes) {
                return stage_failure(__FILE__, __LINE__);
            }
        }

        // 6. tick_actor_animation_track_in_work_ram runs valid metasprite in-place and rolls back OOB metasprite.
        {
            auto ram_ptr = std::make_unique<CartridgeRam>();
            auto& r = *ram_ptr;
            std::vector<std::uint8_t> p1(0x100000U, 0U), p2(0x200000U, 0U);
            constexpr std::uint32_t actor = 0x00101800U;
            // Valid metasprite at P2 bank 1 offset 0x000100 (0x00200100): 1 rect, 1x1 tile.
            p2[0x000100U] = 1U;
            p2[0x000101U] = 0U;
            p2[0x000106U] = 1U;
            p2[0x000107U] = 1U;
            // Script A (valid draw at 0x00200100, then end):
            const std::array<std::uint8_t, 10> ok_script{
                0x04U, 0x00U, 0x00U, 0x00U, 0x00U, 0x20U, 0x01U, 0x00U, 0x28U, 0x00U};
            std::copy(ok_script.begin(), ok_script.end(), p1.begin() + 0x50100);
            // Script B (OOB draw at 0x00400000, beyond 2 MiB P2 ROM, then end):
            const std::array<std::uint8_t, 10> bad_script{
                0x04U, 0x00U, 0x00U, 0x00U, 0x00U, 0x40U, 0x00U, 0x00U, 0x28U, 0x00U};
            std::copy(bad_script.begin(), bad_script.end(), p1.begin() + 0x50200);
            init_actor_animation_in_work_ram(r, actor, 0x00050100U, 0x0100U);
            const auto ok_tick = tick_actor_animation_in_work_ram(r, p1, p2, actor, 0U);
            if (!ok_tick.ok || ok_tick.draws != 1U) {
                return stage_failure(__FILE__, __LINE__);
            }
            init_actor_animation_in_work_ram(r, actor, 0x00050200U, 0x0100U);
            auto before = std::make_unique<CartridgeRam>(r);
            const auto bad_tick = tick_actor_animation_in_work_ram(r, p1, p2, actor, 0U);
            if (bad_tick.ok || r.bytes != before->bytes) {
                return stage_failure(__FILE__, __LINE__);
            }
        }
    }
    return EXIT_SUCCESS;
}
