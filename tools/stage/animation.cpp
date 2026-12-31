#include "support.h"

int stage_animation() {
    // Test complete animation VM opcode decoders & step_player_animation_vm (P1 0x002A4E..0x002DD7)
    {
        // Draw frame opcode 0x04
        std::array<std::uint8_t, 12> draw_bytes{
            0x04U, 0x40U, 0xFEU, 0x03U, 0x00U, 0x12U, 0x34U, 0x56U,
            0x00U, 0x01U, 0x28U, 0x00U,
        };
        PlayerAnimationDrawContext ctx{};
        ctx.word_12 = 0x1240U;
        ctx.flags_14 = 0x00U;
        ctx.flash_palette = 0x7FU;
        ctx.palette_slots = {0x21U, 0x22U, 0x23U, 0x24U};
        ctx.scale_x = 0x0FU;
        ctx.scale_y = 0xFFU;
        ctx.priority = 0x0100U;
        ctx.x = 0x0100U;
        ctx.y = 0x0150U;
        ctx.carry_4d = 0x01U;

        const auto d_def = decode_player_animation_draw_frame(draw_bytes, 0U, ctx);
        draw_bytes[1] = 0x0CU; // slot 0 (0x21) + flip XOR 3
        const auto d_s0 = decode_player_animation_draw_frame(draw_bytes, 0U, ctx);
        draw_bytes[1] = 0x30U; // slot 3 (0x24)
        const auto d_s3 = decode_player_animation_draw_frame(draw_bytes, 0U, ctx);
        ctx.flash_timer = 1U;
        const auto d_flash_on = decode_player_animation_draw_frame(draw_bytes, 0U, ctx);
        ctx.flash_timer = 2U;
        const auto d_flash_even = decode_player_animation_draw_frame(draw_bytes, 0U, ctx);
        ctx.flash_timer = 0xFFU;
        const auto d_flash_neg = decode_player_animation_draw_frame(draw_bytes, 0U, ctx);
        ctx.flash_timer = 0U;
        ctx.flags_14 = 0x08U;
        ctx.frame_parity = 0x01U;
        const auto d_blink = decode_player_animation_draw_frame(draw_bytes, 0U, ctx);
        ctx.flags_14 = 0x00U;
        ctx.pass_count = 1U;
        const auto d_pass1 = decode_player_animation_draw_frame(draw_bytes, 0U, ctx);

        if (!d_def || !d_def->emitted || d_def->palette_and_flags != 0x1240U ||
            d_def->position.x != 0x00FBU || d_def->position.y != 0x0156U ||
            d_def->metasprite_address != 0x00123456U || d_def->next_p2_offset != 8U ||
            d_def->scale_x != 0x0FU || d_def->scale_y != 0xFFU || d_def->priority != 0x0100U ||
            !d_s0 || !d_s0->emitted || d_s0->palette_and_flags != 0x2143U ||
            !d_s3 || !d_s3->emitted || d_s3->palette_and_flags != 0x2440U ||
            !d_flash_on || d_flash_on->palette_and_flags != 0x7F40U ||
            !d_flash_even || d_flash_even->palette_and_flags != 0x2440U ||
            !d_flash_neg || d_flash_neg->palette_and_flags != 0x2440U ||
            !d_blink || d_blink->emitted || d_blink->next_p2_offset != 8U ||
            !d_pass1 || d_pass1->emitted || d_pass1->next_p2_offset != 8U ||
            decode_player_animation_draw_frame(draw_bytes, 8U, ctx) ||
            decode_player_animation_draw_frame(draw_bytes, 6U, ctx)) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Individual opcode decoders: 0x08, 0x0C, 0x14, 0x18/1C/20/34/38/3C, 0x24, 0x28, 0x2C, 0x30
        const std::array<std::uint8_t, 56> ops{
            0x08U, 0x00U, 0x00U, 0x2EU, 0xC9U, 0x36U,                         // 0: 0x08 jump -> 0x002EC936
            0x0CU, 0xFFU, 0xFFU, 0xF8U, 0x00U, 0x2EU, 0xD4U, 0x60U,           // 6: 0x0C branch byte (offset -8, expect nz)
            0x14U, 0x08U, 0x00U, 0x0AU, 0xBCU, 0xDEU, 0x11U, 0x22U,           // 14: 0x14 callback stride=8
            0x18U, 0x75U, 0x42U, 0x00U,                                       // 22: 0x18 write byte
            0x1CU, 0x70U, 0x12U, 0x34U,                                       // 26: 0x1C write word
            0x20U, 0x70U, 0xFEU, 0xFCU, 0x00U, 0x10U,                         // 30: 0x20 write long
            0x24U, 0x90U,                                                     // 36: 0x24 decr byte
            0x2CU, 0x75U, 0x00U, 0x08U, 0x00U, 0x0AU, 0xFFU, 0xF0U,           // 38: 0x2C switch (limit=8, idx0=+10, idx1=-16)
            0x30U, 0x00U, 0x01U, 0x23U,                                       // 46: 0x30 sound 0x0123
            0x3CU, 0x60U, 0x00U, 0x01U, 0x00U, 0x00U,                         // 50: 0x3C write long gated
        };
        const auto j = decode_player_animation_jump(ops, 0U);
        const auto b_taken = decode_player_animation_branch_byte(ops, 6U, 0x002ED46AU, 1U);
        const auto b_fall = decode_player_animation_branch_byte(ops, 6U, 0x002ED46AU, 0U);
        const auto cb_ok = decode_player_animation_callback(ops, 14U);
        const auto w18 = decode_player_animation_field_write(ops, 22U, 1U);
        const auto w1c = decode_player_animation_field_write(ops, 26U, 1U);
        const auto w20 = decode_player_animation_field_write(ops, 30U, 1U);
        const auto w3c_0 = decode_player_animation_field_write(ops, 50U, 0U);
        const auto w3c_1 = decode_player_animation_field_write(ops, 50U, 1U);
        const auto dec0 = decode_player_animation_decrement_byte(ops, 36U, 0U);
        const auto em = step_player_animation_end_marker(3U);
        const auto sw0 = decode_player_animation_switch(ops, 38U, 0U);
        const auto sw1 = decode_player_animation_switch(ops, 38U, 1U);
        const auto sw_def = decode_player_animation_switch(ops, 38U, 2U);
        const auto snd = decode_player_animation_sound(ops, 46U);
        if (!j || *j != 0x002EC936U || decode_player_animation_jump(ops, 6U) ||
            !b_taken || b_taken->field_offset != -8 || !b_taken->expected_nonzero || !b_taken->taken ||
            b_taken->next_address != 0x002ED460U ||
            !b_fall || b_fall->taken || b_fall->next_address != 0x002ED472U ||
            !cb_ok || cb_ok->stride != 8U || cb_ok->callback_address != 0x000ABCDEU ||
            cb_ok->payload_p2_offset != 20U || cb_ok->next_p2_offset != 22U ||
            !w18 || !w18->writes_actor || w18->value != 0x42U || w18->next_p2_offset != 26U ||
            !w1c || !w1c->writes_actor || w1c->value != 0x1234U || w1c->next_p2_offset != 30U ||
            !w20 || !w20->writes_actor || w20->value != 0xFEFC0010U || w20->next_p2_offset != 36U ||
            !w3c_0 || !w3c_0->writes_actor || w3c_0->value != 0x00010000U || w3c_0->next_p2_offset != 56U ||
            !w3c_1 || w3c_1->writes_actor || w3c_1->stores_track_ptr ||
            !dec0 || dec0->field_offset != 0x90U || dec0->new_value != 0xFFU || dec0->next_p2_offset != 38U ||
            em.skip_flag != 0U || em.saved_pass != 3U || !em.carry ||
            !sw0 || sw0->used_default || sw0->displacement != 10 || sw0->next_p2_offset != 48U ||
            !sw1 || sw1->used_default || sw1->displacement != -16 || sw1->next_p2_offset != 22U ||
            !sw_def || !sw_def->used_default || sw_def->displacement != 8 || sw_def->next_p2_offset != 46U ||
            decode_player_animation_switch(ops, 0U, 0U) ||
            !snd || snd->sound_id != 0x0123U || snd->next_p2_offset != 50U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Full multi-opcode VM buffer mapped at P2 offset 0x100000 (CPU 0x200000)
        std::vector<std::uint8_t> synth_p2(0x100100U, 0U);
        const std::size_t base = 0x100000U;
        const auto put_at = [&](std::size_t rel, std::initializer_list<std::uint8_t> bytes) {
            std::copy(bytes.begin(), bytes.end(), synth_p2.begin() + static_cast<std::ptrdiff_t>(base + rel));
        };
        // 0x00: 0x34 byte write [0x75] = 0x01
        put_at(0x00, {0x34, 0x75, 0x01, 0x00});
        // 0x04: 0x38 word write [0x72] = 0x0002
        put_at(0x04, {0x38, 0x72, 0x00, 0x02});
        // 0x08: 0x3C long write [0x60] = 0x00010000
        put_at(0x08, {0x3C, 0x60, 0x00, 0x01, 0x00, 0x00});
        // 0x0E: 0x18 byte write [0x76] = 0x01
        put_at(0x0E, {0x18, 0x76, 0x01, 0x00});
        // 0x12: 0x1C word write [0x78] = 0x1234
        put_at(0x12, {0x1C, 0x78, 0x12, 0x34});
        // 0x16: 0x20 long write [0x70] = 0xFEFC0005
        put_at(0x16, {0x20, 0x70, 0xFE, 0xFC, 0x00, 0x05});
        // 0x1C: 0x24 decr byte [0x76] -> 0x00
        put_at(0x1C, {0x24, 0x76});
        // 0x1E: 0x30 sound 0x0045
        put_at(0x1E, {0x30, 0x00, 0x00, 0x45});
        // 0x22: 0x2C switch on [0x75] (=1) -> disp +8 -> rel 0x2A
        put_at(0x22, {0x2C, 0x75, 0x00, 0x08, 0x00, 0x10, 0x00, 0x08});
        // 0x2A: 0x0C branch if [0x76] == 0 -> jump to 0x200034
        put_at(0x2A, {0x0C, 0x00, 0x00, 0x76, 0x00, 0x20, 0x00, 0x34});
        // 0x34: 0x10 indexed draw on [0x75] (=1), len 16 (2 entries)
        put_at(0x34, {
            0x10, 0x75, 0x00, 0x10,
            0x04, 0x40, 0x00, 0x00, 0x00, 0x11, 0x11, 0x11,
            0x04, 0x40, 0x01, 0xFE, 0x00, 0x22, 0x22, 0x22,
        });
        // 0x48: 0x04 draw frame
        put_at(0x48, {0x04, 0x40, 0x02, 0x01, 0x00, 0x33, 0x33, 0x33});
        // 0x50: 0x08 jump to 0x200058
        put_at(0x50, {0x08, 0x00, 0x00, 0x20, 0x00, 0x58});
        // 0x58: 0x00 delay 1, next 0x28 end marker
        put_at(0x58, {0x00, 0x01, 0x28, 0x00});
        // 0x70: 0x14 callback opcode
        put_at(0x70, {0x14, 0x06, 0x00, 0x01, 0x23, 0x45});
        // 0x78: loop to self for max_steps guard
        put_at(0x78, {0x08, 0x00, 0x00, 0x20, 0x00, 0x78});

        // script_address == 0 leaves flash_timer/pass_count untouched and returns carry
        PlayerAnimationVmState zero_vm{};
        zero_vm.pass_count = 3U;
        zero_vm.flash_timer = 5U;
        const auto zero_res = step_player_animation_vm(synth_p2, zero_vm);
        if (!zero_res || !zero_res->carry || zero_res->state.pass_count != 3U ||
            zero_res->state.flash_timer != 5U || zero_res->opcodes_executed != 0U) {
            return stage_failure(__FILE__, __LINE__);
        }

        PlayerAnimationVmState vm{};
        vm.track.script_address = 0x00200000U;
        vm.track.speed = 0x0100U;
        vm.flash_timer = 2U; // decrements to 1 -> overrides draw palette to flash_palette (0x7F)
        vm.actor_bytes[0x12] = 0x10U;
        vm.actor_bytes[0x15] = 0x7FU;
        vm.actor_bytes[0x3C] = 0x01U;
        vm.actor_bytes[0x3D] = 0x00U;
        vm.actor_bytes[0x40] = 0x01U;
        vm.actor_bytes[0x41] = 0x00U;
        const auto step_res = step_player_animation_vm(synth_p2, vm);
        if (!step_res || !step_res->carry || step_res->state.flash_timer != 1U ||
            step_res->state.track.script_address != 0x00200058U ||
            step_res->state.track.accumulator != 0x0000U ||
            step_res->draws.size() != 2U ||
            step_res->draws[0].metasprite_address != 0x00222222U ||
            step_res->draws[0].position.x != 0x0102U || step_res->draws[0].position.y != 0x00FCU ||
            step_res->draws[0].palette_and_flags != 0x7F00U ||
            step_res->draws[1].metasprite_address != 0x00333333U ||
            step_res->writes.size() != 6U ||
            step_res->sound_requests.size() != 1U || step_res->sound_requests[0] != 0x0045U ||
            step_res->state.actor_bytes[0x76] != 0U ||
            step_res->state.actor_bytes[0x78] != 0x12U || step_res->state.actor_bytes[0x79] != 0x34U) {
            return stage_failure(__FILE__, __LINE__);
        }

        PlayerAnimationVmState cb_vm{};
        cb_vm.track.script_address = 0x00200070U;
        if (step_player_animation_vm(synth_p2, cb_vm)) return stage_failure(__FILE__, __LINE__);
        // With yield_callbacks the step stops past the callback (A0 = script + 6); a resumed step skips the
        // per-frame prologue (no flash decrement).
        cb_vm.yield_callbacks = true;
        cb_vm.flash_timer = 3U;
        const auto yielded = step_player_animation_vm(synth_p2, cb_vm);
        if (!yielded || yielded->callback != 0x00012345U || yielded->callback_payload != 0x00200076U ||
            yielded->state.track.script_address != 0x00200076U || yielded->state.flash_timer != 2U) return stage_failure(__FILE__, __LINE__);
        auto resumed_vm = yielded->state;
        resumed_vm.resume = true;
        const auto resumed = step_player_animation_vm(synth_p2, resumed_vm);
        if (!resumed || resumed->callback != 0U || resumed->state.flash_timer != 2U) return stage_failure(__FILE__, __LINE__);

        // The callbacks that the step runs itself cost what the original's cost: 0x0031E2 two instructions with the RTS (36),
        // 0x04A606 its own three (56), the LEA at 0x002ED6 (8) and the refresh, here on a node that was never refreshed.
        const auto callback_cycles = [&](std::uint32_t callback, bool parent) -> std::uint32_t {
            put_at(0xC0, {0x14, 0x06, static_cast<std::uint8_t>(callback >> 24U), static_cast<std::uint8_t>(callback >> 16U),
                static_cast<std::uint8_t>(callback >> 8U), static_cast<std::uint8_t>(callback), 0x00, 0x01, 0x28, 0x00});
            PlayerAnimationVmState one{};
            one.track.script_address = 0x002000C0U;
            one.motion_snapshot = true;
            one.motion_has_parent = parent;
            one.motion_clock = 5U;
            const auto result = step_player_animation_vm(synth_p2, one);
            return result ? result->cycles : 0U;
        };
        const auto turn = callback_cycles(0x000031E2U, false), lift = callback_cycles(0x0004A606U, false), lift_with_parent = callback_cycles(0x0004A606U, true);
        if (turn == 0U || lift != turn - 36U + 56U + 8U + 112U + 74U + 58U || lift_with_parent != lift + 86U) return stage_failure(__FILE__, __LINE__);

        PlayerAnimationVmState loop_vm{};
        loop_vm.track.script_address = 0x00200078U;
        if (step_player_animation_vm(synth_p2, loop_vm, 8U)) return stage_failure(__FILE__, __LINE__);
    }

    // Test secondary/direct animation selectors, landing/idle entries, composed
    // running/turn/jump frames, outer post-frame prelude, secondary track step,
    // upper reset tick, and upper-body posture synchronization
    {
        std::vector<std::uint8_t> synth_p1(0x093000U, 0U);
        const auto put_p1_16 = [&](std::size_t off, std::uint16_t value) {
            synth_p1[off] = static_cast<std::uint8_t>(value >> 8U);
            synth_p1[off + 1U] = static_cast<std::uint8_t>(value);
        };
        const auto put_p1_32 = [&](std::size_t off, std::uint32_t value) {
            synth_p1[off] = static_cast<std::uint8_t>(value >> 24U);
            synth_p1[off + 1U] = static_cast<std::uint8_t>(value >> 16U);
            synth_p1[off + 2U] = static_cast<std::uint8_t>(value >> 8U);
            synth_p1[off + 3U] = static_cast<std::uint8_t>(value);
        };
        put_p1_16(kPlayerUpperPostureMaskTable + 0U, 0x00FEU); // unused/reserved
        put_p1_16(kPlayerUpperPostureMaskTable + 2U, 0x0002U); // field_8f == 1: compatible with 8e == 1
        put_p1_16(kPlayerUpperPostureMaskTable + 6U, 0x0018U); // field_8f == 3: compatible with 8e == 3, 4
        put_p1_32(kPlayerLandingRecoveryAnimTable, 0x002EE000U);
        put_p1_32(kPlayerIdleAnimTable, 0x002EB1BCU);
        put_p1_32(kPlayerUpperRunAnimTable, 0x002ECE9AU);
        put_p1_32(kPlayerUpperRunAimUpAnimTable, 0x002EB22EU);
        put_p1_32(kPlayerUpperJumpAimUpAnimTable, 0x002EB2A8U);
        put_p1_32(kPlayerUpperJumpAimDownAnimTable, 0x002ED63EU);
        put_p1_32(kPlayerUpperStandJumpAnimTable, 0x002ED18EU);
        put_p1_32(kPlayerUpperRunJumpAnimTable, 0x002ED546U);
        put_p1_32(kPlayerIdleAnimTable + 16U, 0U); // group 1 entry zero -> no group-0 fallback in has_entry

        const auto sec_sel = select_and_init_player_secondary_animation(
            synth_p1, kPlayerUpperRunAnimTable, 0U, 0U);
        const auto has_g0 = player_animation_table_has_entry(
            synth_p1, kPlayerIdleAnimTable, 0U, 0U);
        const auto has_g1 = player_animation_table_has_entry(
            synth_p1, kPlayerIdleAnimTable, 1U, 0U);
        const auto dir_sel = select_and_init_player_direct_animation(
            synth_p1, kPlayerUpperRunJumpAnimTable, 0U);
        if (!sec_sel || sec_sel->script_address != 0x002ECE9AU || sec_sel->speed != 0x0100U ||
            !has_g0 || !*has_g0 || !has_g1 || *has_g1 ||
            player_animation_table_has_entry(synth_p1, kPlayerIdleAnimTable, 0U, 4U) ||
            !dir_sel || dir_sel->script_address != 0x002ED546U || dir_sel->speed != 0x0100U ||
            select_and_init_player_direct_animation(synth_p1, kPlayerUpperRunJumpAnimTable, 4U) ||
            select_and_init_player_direct_animation(synth_p1, 0x092FFEU, 0U)) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Landing entry & idle entry
        const auto land_norm = enter_player_landing(synth_p1, 0U, 0U, 0U, 0x20U, 0U, 0U);
        const auto land_heavy = enter_player_landing(synth_p1, 2U, 1U, 0U, 0x20U, 0U, 0U);
        if (!land_norm || land_norm->field_78 != 0xFFU || land_norm->spawns_heavy_dust ||
            land_norm->recovery.target_address != kPlayerLandingRecoveryHandler ||
            !land_heavy || !land_heavy->spawns_heavy_dust ||
            land_heavy->recovery.target_address != kPlayerRunningStopDecelHandler ||
            enter_player_landing(synth_p1, 0U, 0U, 0U, 0U, 0U, 4U)) {
            return stage_failure(__FILE__, __LINE__);
        }

        const auto idle_norm = enter_player_idle(synth_p1, 0U, 0U, 0x05U, 0U, 0U);
        const auto idle_heavy = enter_player_idle(synth_p1, 2U, 0x20U, 0x05U, 0U, 0U);
        const auto idle_skip = enter_player_idle(synth_p1, 2U, 0x20U, 0x05U, 0U, 0U, true);
        if (!idle_norm || idle_norm->flags_98 != 0x25U || !idle_norm->field_64 ||
            *idle_norm->field_64 != 0x8834U || !idle_norm->field_1e || *idle_norm->field_1e != 0x8834U ||
            !idle_norm->track || idle_norm->track->script_address != 0x002EB1BCU ||
            !idle_norm->field_94 || *idle_norm->field_94 != 0U ||
            idle_norm->target_address != kPlayerIdleTickHandler ||
            !idle_heavy || idle_heavy->target_address != kPlayerHeavyIdleSpecialHandler ||
            idle_heavy->field_64 ||
            !idle_skip || idle_skip->field_64 || idle_skip->flags_98 != 0x05U ||
            !idle_skip->track || idle_skip->target_address != kPlayerIdleTickHandler ||
            enter_player_idle(synth_p1, 0U, 0U, 0U, 0U, 4U)) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Synthetic P2 scripts mapped at P2 0x100000 (CPU 0x200000)
        std::vector<std::uint8_t> synth_p2(0x100100U, 0U);
        const std::size_t base = 0x100000U;
        const auto put_at = [&](std::size_t rel, std::initializer_list<std::uint8_t> bytes) {
            std::copy(bytes.begin(), bytes.end(), synth_p2.begin() + static_cast<std::ptrdiff_t>(base + rel));
        };
        // 0x00: delay 2 -> 0x04 draw -> 0x00 delay 1 -> 0x28 end marker
        put_at(0x00, {0x00, 0x02, 0x00, 0x00});
        // 0x20: running script holding on delay 4
        put_at(0x20, {0x00, 0x04, 0x00, 0x00});
        // 0x30: turn script finishing at 0x28
        put_at(0x30, {0x00, 0x01, 0x28, 0x00});
        // 0x40: secondary 1075 indexed draw + 2800 end marker
        put_at(0x40, {
            0x10, 0x75, 0x00, 0x08,
            0x04, 0x40, 0x01, 0xFF, 0x00, 0x44, 0x44, 0x44,
            0x28, 0x00,
        });
        // 0x50: jump 0x0C branch on [0x76] == 0 -> 0x200060 else 0x200058
        put_at(0x50, {
            0x0C, 0x00, 0x00, 0x76, 0x00, 0x20, 0x00, 0x60,
            0x00, 0x04, 0x00, 0x00, // 0x58
            0x00, 0x00, 0x00, 0x00,
            0x00, 0x02, 0x28, 0x00, // 0x60
        });

        PlayerAnimationVmState run_vm{};
        run_vm.track.script_address = 0x00200020U;
        run_vm.track.speed = 0x0280U;
        const PlayerRunningBranchInput run_cont_in{
            {0x01U, 0x001FU}, 0x40U, 0U, 0U, 0U,
            {0x00080008U, 0U, 0U, 0U, 0xFFU, 0x40U, 0U, 0U, 0U, 0xFFU},
        };
        auto run_jump_in = run_cont_in;
        run_jump_in.input.raw_input = 0x00280028U;
        auto bad_ori = run_cont_in;
        bad_ori.input.orientation = 0x41U;

        const auto rf_cont = step_player_running_frame(synth_p2, run_cont_in, run_vm);
        const auto rf_jump = step_player_running_frame(synth_p2, run_jump_in, run_vm);
        if (!rf_cont || !rf_cont->runs_grounded_collision || !rf_cont->vm ||
            rf_cont->vm->state.track.accumulator != 0x0280U ||
            rf_cont->post_frame_target != kPlayerOuterPostFrameHandler ||
            !rf_jump || rf_jump->runs_grounded_collision || rf_jump->vm ||
            rf_jump->branch.target_address != kPlayerRunningJumpEntryHandler ||
            rf_jump->post_frame_target ||
            step_player_running_frame(synth_p2, bad_ori, run_vm)) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Turn frame: continue hold, continue carry->running, jump interrupt
        PlayerAnimationVmState turn_vm{};
        turn_vm.track.script_address = 0x00200030U;
        turn_vm.track.speed = 0x0100U;
        const PlayerInputFilter turn_cont_inp{0U, 0U, 0U, 0U, 0xFFU, 0x41U, 0U, 0U, 0U, 0xFFU};
        const auto tf_hold = step_player_turn_frame(synth_p2, 0x41U, 0U, turn_cont_inp, run_vm);
        const auto tf_done = step_player_turn_frame(synth_p2, 0x41U, 0U, turn_cont_inp, turn_vm);
        const PlayerInputFilter turn_jump_inp{0x00200020U, 0U, 0U, 0U, 0xFFU, 0x41U, 0U, 0U, 0U, 0xFFU};
        const auto tf_jump = step_player_turn_frame(synth_p2, 0x41U, 0U, turn_jump_inp, turn_vm);
        if (!tf_hold || !tf_hold->runs_grounded_collision || !tf_hold->vm ||
            tf_hold->vm->carry || tf_hold->next_handler != kPlayerTurnTickHandler ||
            tf_hold->post_frame_target != kPlayerOuterPostFrameHandler ||
            !tf_done || !tf_done->vm || !tf_done->vm->carry ||
            tf_done->next_handler != kPlayerRunningEntryHandler ||
            !tf_jump || tf_jump->runs_grounded_collision || tf_jump->vm ||
            tf_jump->next_handler != kPlayerRunningJumpEntryHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Complete jump frame: airborne (apex 0x76 == 0 -> branch to 0x200060) and landing
        PlayerAnimationVmState jmp_vm{};
        jmp_vm.track.script_address = 0x00200050U;
        jmp_vm.track.speed = 0x0100U;
        const PlayerInputFilter jmp_inp{0x00080008U, 0U, 0U, 0U, 0xFFU, 0x00U, 0U, 0U, 0U, 0xFFU};
        const auto jc_air = complete_player_jump_frame(
            synth_p2, jmp_inp, jmp_inp, 0U, 0xFFFE0000U, 0xFFFE0000U, 0x00U, 0x00U, jmp_vm);
        const auto jc_land = complete_player_jump_frame(
            synth_p2, jmp_inp, jmp_inp, 0U, 0x00040000U, 0x00000000U, 0x40U, 0x02U, jmp_vm);
        if (!jc_air || jc_air->motion_end.field_76 != 0U ||
            jc_air->vm.state.track.script_address != 0x00200060U ||
            jc_air->next_handler != kPlayerJumpTickHandler ||
            jc_air->post_frame_target != kPlayerOuterPostFrameHandler ||
            !jc_land || jc_land->motion_end.field_76 != 0xFFU ||
            jc_land->vm.state.track.script_address != 0x00200058U ||
            jc_land->next_handler != kPlayerJumpLandingHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Outer post-frame prelude
        const auto p_s8_gnd = step_player_outer_post_frame_prelude(0x40U, 0x08U, 3U, 0x000951E0U, 0x0FU, 0U, 2U);
        const auto p_s8_air = step_player_outer_post_frame_prelude(0x00U, 0x08U, 0U, 0x0009502AU, 0x00U, 0x05U, 0U);
        const auto p_s4_c0 = step_player_outer_post_frame_prelude(0x40U, 0x04U, 1U, 0x000951E0U, 0x00U, 0U, 0U);
        const auto p_s7_c1 = step_player_outer_post_frame_prelude(0x40U, 0x07U, 1U, 0x000951E0U, 0x00U, 0U, 1U);
        if (!p_s8_gnd.calls_surface8_callback || p_s8_gnd.field_77 != 1U ||
            p_s8_gnd.upper_handler != 0x000951E0U || p_s8_gnd.field_9d != 0xFFU || p_s8_gnd.field_9b != 0U ||
            p_s8_air.calls_surface8_callback || p_s8_air.field_77 != 0U || p_s8_air.field_9d != 0x05U ||
            p_s4_c0.field_9b != 0xFFU || p_s7_c1.field_9b != 0xFFU) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Secondary track step & upper reset tick
        PlayerAnimationVmState sec_vm{};
        sec_vm.track.script_address = 0x00200040U;
        const auto u_carry = tick_player_upper_reset(
            synth_p2, {0x0100U, 0x0150U, 0x00FCU, 0x014EU},
            0xFFFFU, 0x0011U, 0x40U, 0x01U, sec_vm);
        PlayerAnimationVmState hold_vm{};
        hold_vm.track.script_address = 0x00200020U;
        const auto u_hold = tick_player_upper_reset(
            synth_p2, {0x0100U, 0x0150U, 0x00FCU, 0x014EU},
            0xFFFFU, 0x0011U, 0x41U, 0x03U, hold_vm);
        if (!u_carry || !u_carry->secondary.vm.carry || u_carry->field_8f != 0xFFU ||
            u_carry->secondary.vm.draws.size() != 1U ||
            u_carry->secondary.restored_positions.field_3c != 0x0100U ||
            u_carry->secondary.restored_positions.field_40 != 0x0150U ||
            !u_hold || u_hold->secondary.vm.carry || u_hold->field_8f != 0x03U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Upper posture dispatch
        const auto up_none = dispatch_player_upper_posture(synth_p1, 0xFFU, 1U, 0U, 0U, 0U, 0U, 0U, 0x000951E0U);
        const auto up_compat = dispatch_player_upper_posture(synth_p1, 1U, 1U, 0U, 0U, 0U, 0U, 0U, 0x000951E0U);
        const auto up_run = dispatch_player_upper_posture(synth_p1, 1U, 0xFFU, 0xFFU, 2U, 0U, 0U, 0U, 0x000951E0U);
        const auto up_run_alt = dispatch_player_upper_posture(synth_p1, 1U, 0xFFU, 0x01U, 2U, 2U, 0U, 0U, 0x000951E0U);
        const auto up_jmp_dn = dispatch_player_upper_posture(synth_p1, 2U, 1U, 0xFFU, 1U, 0U, 0U, 0U, 0x000951E0U);
        const auto up_jmp_up = dispatch_player_upper_posture(synth_p1, 3U, 1U, 0x01U, 1U, 0U, 0U, 0U, 0x000951E0U);
        const auto up_idle = dispatch_player_upper_posture(synth_p1, 0U, 1U, 0U, 0U, 0U, 0U, 0U, 0x000951E0U);
        if (!up_none || !up_none->compatible_bypass || up_none->target_address != 0x000951E0U ||
            !up_compat || !up_compat->compatible_bypass || up_compat->target_address != 0x000951E0U ||
            !up_run || up_run->compatible_bypass || up_run->field_8f != 1U || up_run->field_90 != 0U ||
            up_run->selected_table != kPlayerUpperRunAnimTable ||
            !up_run->secondary_track || up_run->secondary_track->script_address != 0x002ECE9AU ||
            up_run->target_address != kPlayerUpperRunNormalContinuation ||
            !up_run_alt || up_run_alt->field_90 != 1U ||
            up_run_alt->selected_table != kPlayerUpperRunAimUpAnimTable ||
            up_run_alt->target_address != kPlayerUpperRunAltContinuation ||
            !up_jmp_dn || up_jmp_dn->selected_table != kPlayerUpperJumpAimDownAnimTable ||
            up_jmp_dn->field_8f != 2U || up_jmp_dn->target_address != kPlayerUpperJumpContinuation ||
            !up_jmp_up || up_jmp_up->selected_table != kPlayerUpperJumpAimUpAnimTable ||
            up_jmp_up->field_8f != 5U || up_jmp_up->field_90 != 0U ||
            !up_idle || up_idle->target_address != kPlayerUpperIdleEntryHandler ||
            dispatch_player_upper_posture(synth_p1, 1U, 8U, 0U, 0U, 0U, 0U, 0U, 0x000951E0U)) {
            return stage_failure(__FILE__, __LINE__);
        }
    }

    // Test P2 PRNG, post-frame vehicle exit / gate / palette flash, upper posture
    // entries & idle/aim ticks, and lower ledge-fall / special-terrain walk
    {
        // P2 PRNG (P2 0x1E0050..0x1E0085)
        P2RngState rng{};
        for (std::size_t i = 0; i < 55U; ++i) rng.words[i] = static_cast<std::uint16_t>(0x1001U + i * 0x0103U);
        rng.cursor = 54U;
        const auto w0 = next_p2_rng_word(rng); // cursor wraps 54 -> 0, lag (0+23)=23
        const auto expected_w0 = static_cast<std::uint16_t>(0x1001U + 54U * 0x0103U);
        const auto lag23_after = static_cast<std::uint16_t>((0x1001U + 23U * 0x0103U) ^ expected_w0);
        rng.cursor = 40U;
        const auto w1 = next_p2_rng_word(rng); // cursor -> 41, lag (41+23)%55 = 9
        rng.cursor = 0U;
        const auto wb = next_p2_rng_bounded(rng, 0x0100U); // mulu 0x0100, swap
        P2RngState bad_rng{};
        bad_rng.cursor = 55U;
        if (!w0 || *w0 != expected_w0 || rng.words[23] != lag23_after ||
            !w1 || *w1 != static_cast<std::uint16_t>(0x1001U + 40U * 0x0103U) ||
            !wb || *wb != static_cast<std::uint16_t>((static_cast<std::uint32_t>(0x1001U) * 0x0100U) >> 16U) ||
            next_p2_rng_word(bad_rng) || next_p2_rng_bounded(bad_rng, 10U)) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Scroll lock & vehicle exit check (P1 0x08F13E, 0x0D3D68)
        if (check_player_scroll_lock(0U) || !check_player_scroll_lock(1U)) return stage_failure(__FILE__, __LINE__);
        const auto ve_zero = check_player_vehicle_exit(0U, 0U, 0x05U, 0x10U, 0x10U, 0U);
        const auto ve_carry = check_player_vehicle_exit(1U, 1U, 0x01U, 0x22U, 0x22U, 0U);
        const auto ve_no_c = check_player_vehicle_exit(0U, 1U, 0x00U, 0x22U, 0x22U, 0U);
        const auto ve_mismatch = check_player_vehicle_exit(0U, 1U, 0x01U, 0x21U, 0x22U, 0U);
        const auto ve_locked = check_player_vehicle_exit(0U, 1U, 0x01U, 0x22U, 0x22U, 1U);
        if (ve_zero.state_block_address != 0x0010E882U || ve_zero.pointer_address != 0x0010C314U ||
            ve_zero.byte_a4_1c != 0x02U || !ve_zero.pointer_written || ve_zero.pointer_value != 0x0008ED2CU || ve_zero.carry ||
            ve_carry.state_block_address != 0x0010E8A6U || ve_carry.pointer_address != 0x0010C318U ||
            ve_carry.byte_a4_1c != 0U || ve_carry.pointer_written || !ve_carry.carry ||
            ve_no_c.carry || ve_no_c.word_a4_0 != 0U || ve_no_c.byte_a4_1c != 1U ||
            ve_mismatch.carry || ve_locked.carry) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Post-frame external gate (P1 0x094A98..0x094AC9)
        const auto pg_skip = step_player_post_frame_external_gate(0x80U, 0x01U, true);
        const auto pg_set_new = step_player_post_frame_external_gate(0x00U, 0x01U, true);
        const auto pg_set_old = step_player_post_frame_external_gate(0x00U, 0x81U, true);
        const auto pg_clr_was0 = step_player_post_frame_external_gate(0x00U, 0x01U, false);
        const auto pg_clr_was1 = step_player_post_frame_external_gate(0x00U, 0x81U, false);
        if (pg_skip.checked_external || pg_skip.flags_98 != 0x01U || pg_skip.next_address != kPlayerPostFrameActivationAddress ||
            !pg_set_new.checked_external || pg_set_new.flags_98 != 0x81U || !pg_set_new.handler_written ||
            pg_set_new.handler != kPlayerPostFrameGateEnterHandler || pg_set_new.next_address != kPlayerPostFrameActivationAddress ||
            pg_set_old.handler_written || pg_set_old.flags_98 != 0x81U ||
            pg_clr_was0.flags_98 != 0x01U || pg_clr_was0.next_address != kPlayerPostFrameActivationAddress ||
            pg_clr_was1.flags_98 != 0x01U || pg_clr_was1.next_address != kPlayerPostFrameGateExitTarget) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Synthetic P1 covering 0x0100..0x0101, palettes 0x090E44..0x090E93, and upper tables
        std::vector<std::uint8_t> synth_p1(0x096000U, 0U);
        const auto put_p1_16 = [&](std::size_t off, std::uint16_t value) {
            synth_p1[off] = static_cast<std::uint8_t>(value >> 8U);
            synth_p1[off + 1U] = static_cast<std::uint8_t>(value);
        };
        const auto put_p1_32 = [&](std::size_t off, std::uint32_t value) {
            synth_p1[off] = static_cast<std::uint8_t>(value >> 24U);
            synth_p1[off + 1U] = static_cast<std::uint8_t>(value >> 16U);
            synth_p1[off + 2U] = static_cast<std::uint8_t>(value >> 8U);
            synth_p1[off + 3U] = static_cast<std::uint8_t>(value);
        };
        put_p1_16(0x0100U, 0x0100U); // guard matching slot < 0x0100
        put_p1_16(kPlayerPaletteNormalTable + 0U, 0x0376U);
        put_p1_16(kPlayerPaletteNormalTable + 2U, 0x0377U);
        put_p1_16(kPlayerPaletteFlashTable + 0U, 0x0391U);
        put_p1_16(kPlayerPaletteFlashTable + 2U, 0x0392U);
        put_p1_16(kPlayerUpperPostureMaskTable + 0U, 0x0001U); // 8f=0 compatible with 8e=0 (not 4!)
        put_p1_16(kPlayerUpperPostureMaskTable + 2U, 0x0012U); // 8f=1 compatible with 8e=1 and fidget 4
        synth_p1[kPlayerUpperWeaponIdleThresholdTable + 4U] = 0x10U; // weapon_id=0, d0_low=1, char=0
        synth_p1[kPlayerUpperWeaponIdleThresholdTable + 5U] = 0xFFU; // char=1 sentinel
        put_p1_32(kPlayerStandingJumpAnimTable, 0x002ED18EU);
        put_p1_32(kPlayerSpecialWalkAnimTable, 0x002EB800U);
        put_p1_32(kPlayerUpperIdleHorizAnimTable, 0x002EB100U);
        put_p1_32(kPlayerUpperFidgetAnimTable, 0x002EB110U);
        put_p1_32(kPlayerUpperIdleAimUpAnimTable, 0x002EB120U);
        put_p1_32(kPlayerUpperIdleAimDownAnimTable, 0x002EB130U);
        put_p1_32(kPlayerUpperWeaponIdleAnimTable, 0x002EB140U);
        put_p1_32(kPlayerUpperSpecialIdleDirectTable, 0x002EB150U);
        put_p1_32(kPlayerUpperAltDirectTable, 0x002EB160U);
        put_p1_32(0x091A54U, 0x002EB200U);
        put_p1_32(0x091B14U, 0x002EB210U);
        put_p1_32(0x091B94U, 0x002EB220U);
        put_p1_32(0x091BD4U, 0x002EB230U);
        put_p1_32(0x091C54U, 0x002EB240U);
        put_p1_32(0x091C94U, 0x002EB250U);

        // Palette upload & post-frame flash (P1 0x085FFC, 0x094CBE)
        const auto pal_same = plan_palette_slot_upload(
            synth_p1, 0x02U, 0x0376U, 0x20U, 0x00200000U + (0x0376U << 5U), 0x20U, 0x04U);
        const auto pal_upd = plan_palette_slot_upload(
            synth_p1, 0x02U, 0x0376U, 0x20U, 0x00200000U, 0x20U, 0x04U);
        std::vector<std::uint8_t> small_p1(0x0102U, 0U);
        small_p1[0x0101U] = 0x02U;
        const auto fl_zero = step_player_post_frame_palette_flash(synth_p1, 0U, 0U, 2U, 0U, 0U, 0U);
        const auto fl_w3 = step_player_post_frame_palette_flash(synth_p1, 4U, 0U, 2U, 0U, 0U, 0U);
        const auto fl_w5 = step_player_post_frame_palette_flash(synth_p1, 6U, 0U, 2U, 0U, 0U, 0U);
        const auto fl_f1 = step_player_post_frame_palette_flash(synth_p1, 2U, 1U, 2U, 0U, 0U, 0U);
        const auto fl_n2 = step_player_post_frame_palette_flash(synth_p1, 3U, 0U, 2U, 0U, 0U, 0U);
        if (!pal_same || pal_same->updated || pal_same->flags_0c != 0x04U ||
            !pal_upd || !pal_upd->updated || pal_upd->flags_0c != 0x05U ||
            pal_upd->slot_address != kPaletteSlotTableBase + 0x20U ||
            plan_palette_slot_upload(small_p1, 2U, 0x0376U, 0x20U, 0U, 0U, 0U) ||
            !fl_zero || fl_zero->upload_requested ||
            !fl_w3 || !fl_w3->upload_requested || fl_w3->palette_index != kPlayerFlashWhitePaletteIndex ||
            !fl_w5 || !fl_w5->upload_requested || fl_w5->palette_index != kPlayerFlashWhitePaletteIndex ||
            !fl_f1 || fl_f1->palette_index != 0x0392U || !fl_n2 || fl_n2->palette_index != 0x0376U ||
            step_player_post_frame_palette_flash(synth_p1, 3U, 16U, 2U, 0U, 0U, 0U)) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Upper entries & idle dispatch (P1 0x094F86..0x0951DF)
        const auto u_alt = enter_player_upper_alt_posture(synth_p1, 0x20U, 0U, 5U, 0U, 0U, 0U);
        const auto u_fid = enter_player_upper_fidget(synth_p1, 0x20U, 5U, 0U, 0U, 0U);
        const auto u_spc = enter_player_upper_special_idle(synth_p1, 0x20U, 0U);
        const auto u_spc_tick = dispatch_player_upper_special_idle_step(synth_p1, 0U, 0U, 0U, 0U, 0U, 0U, 0U);
        const auto u_idl_hit = enter_player_upper_idle(synth_p1, 0x40U, 0U, 0U, 0x10U, 0U, 0U, 0U, 0U, 0U);
        const auto u_idl_c1 = enter_player_upper_idle(synth_p1, 0x40U, 0U, 0U, 0x10U, 1U, 0U, 0U, 0U, 0U);
        const auto u_idl_miss = enter_player_upper_idle(synth_p1, 0x40U, 0U, 0U, 0x0FU, 0U, 0U, 0U, 0U, 0U);
        const auto u_idl_sent = enter_player_upper_idle(synth_p1, 0x40U, 0U, 0U, 0xFFU, 0U, 0U, 0U, 0U, 1U);
        const auto u_idl_air = enter_player_upper_idle(synth_p1, 0x00U, 0U, 0U, 0xFFU, 0U, 0U, 0U, 0U, 0U);
        const auto u_idl_ovr = enter_player_upper_idle(synth_p1, 0x40U, 0x10U, 0xFFU, 0U, 2U, 0U, 0U, 0U, 0U);
        if (!u_alt || u_alt->field_8f != 6U || u_alt->secondary_track.script_address != 0x002EB100U ||
            !u_fid || u_fid->field_8f != 4U || (u_fid->flags_98 & 0x20U) != 0U ||
            u_fid->secondary_track.script_address != 0x002EB110U ||
            !u_spc || (u_spc->flags_98 & 0x20U) != 0U || u_spc->upper_handler_7a != kPlayerUpperSpecialIdleTickHandler ||
            !u_spc_tick || !u_spc_tick->compatible_bypass || u_spc_tick->target_address != kPlayerUpperSpecialIdleContinuation ||
            !u_idl_hit || (u_idl_hit->flags_98 & 0x20U) != 0U || u_idl_hit->field_93 != 0U ||
            u_idl_hit->field_8f != 4U || u_idl_hit->selected_table != kPlayerUpperWeaponIdleAnimTable ||
            !u_idl_c1 || u_idl_c1->field_8f != 7U ||
            !u_idl_miss || (u_idl_miss->flags_98 & 0x20U) == 0U || u_idl_miss->selected_table != kPlayerUpperIdleHorizAnimTable ||
            !u_idl_sent || u_idl_sent->selected_table != kPlayerUpperIdleHorizAnimTable ||
            !u_idl_air || u_idl_air->selected_table != kPlayerUpperIdleHorizAnimTable ||
            !u_idl_ovr || u_idl_ovr->selected_table != kPlayerUpperAltDirectTable || u_idl_ovr->field_8f != 4U ||
            (u_idl_ovr->flags_98 & 0x10U) != 0U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Upper idle tick dispatch (P1 0x09510A..0x0951DF)
        const PlayerInputFilter base_up_in{0U, 0U, 0U, 0U, 0xFFU, 0x40U, 0U, 0U, 0U, 0xFFU};
        PlayerUpperIdleTickInput ut{base_up_in, 0x40U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};
        auto ut_gren = ut; ut_gren.input.raw_input = 0x00400040U;
        auto ut_fire = ut; ut_fire.input.raw_input = 0x00100010U;
        auto ut_aim_up = ut; ut_aim_up.input.raw_input = 0x00010001U;
        auto ut_aim_dn = ut; ut_aim_dn.flags_13 = 0U; ut_aim_dn.input.orientation = 0U; ut_aim_dn.input.raw_input = 0x00020002U;
        auto ut_u2d = ut; ut_u2d.field_90 = 1U; ut_u2d.input.raw_input = 0x00020002U;
        auto ut_u2h = ut; ut_u2h.field_90 = 1U; ut_u2h.input.raw_input = 0U;
        auto ut_d2u = ut; ut_d2u.field_90 = 0xFFU; ut_d2u.input.raw_input = 0x00010001U;
        auto ut_d2h = ut; ut_d2h.field_90 = 0xFFU; ut_d2h.input.raw_input = 0U;
        auto ut_sat = ut; ut_sat.field_95 = 0xFFU; ut_sat.rng_word = 0xFFU; ut_sat.field_8f = 1U;
        auto ut_fid_go = ut; ut_fid_go.field_95 = 3U; ut_fid_go.rng_word = 3U; ut_fid_go.field_8f = 0U;
        auto ut_fid_blk = ut_fid_go; ut_fid_blk.field_8f = 1U; // bit 4 is set in mask[1]
        auto ut_cont = ut; ut_cont.field_95 = 2U; // 2 -> 3 (<4, no rng)

        const auto r_gren = step_player_upper_idle_tick(synth_p1, ut_gren);
        const auto r_fire = step_player_upper_idle_tick(synth_p1, ut_fire);
        const auto r_au = step_player_upper_idle_tick(synth_p1, ut_aim_up);
        const auto r_ad = step_player_upper_idle_tick(synth_p1, ut_aim_dn);
        const auto r_u2d = step_player_upper_idle_tick(synth_p1, ut_u2d);
        const auto r_u2h = step_player_upper_idle_tick(synth_p1, ut_u2h);
        const auto r_d2u = step_player_upper_idle_tick(synth_p1, ut_d2u);
        const auto r_d2h = step_player_upper_idle_tick(synth_p1, ut_d2h);
        const auto r_sat = step_player_upper_idle_tick(synth_p1, ut_sat);
        const auto r_fgo = step_player_upper_idle_tick(synth_p1, ut_fid_go);
        const auto r_fblk = step_player_upper_idle_tick(synth_p1, ut_fid_blk);
        const auto r_cont = step_player_upper_idle_tick(synth_p1, ut_cont);
        if (!r_gren || r_gren->target_address != kPlayerUpperGrenadeHandler ||
            !r_fire || r_fire->target_address != kPlayerUpperFireHandler ||
            !r_au || r_au->target_address != kPlayerUpperAimUpEntry ||
            !r_ad || r_ad->target_address != kPlayerUpperAimDownEntry ||
            !r_u2d || r_u2d->target_address != kPlayerUpperAimUpToDownEntry ||
            !r_u2h || r_u2h->target_address != kPlayerUpperAimUpToHorizEntry ||
            !r_d2u || r_d2u->target_address != kPlayerUpperAimDownToUpEntry ||
            !r_d2h || r_d2h->target_address != kPlayerUpperAimDownToHorizEntry ||
            !r_sat || r_sat->field_95 != 0xFFU || !r_sat->rng_consumed ||
            !r_fgo || r_fgo->field_95 != 0U || !r_fgo->rng_consumed ||
            r_fgo->target_address != kPlayerUpperFidgetEntryHandler || r_fgo->posture_dispatch ||
            !r_fblk || r_fblk->field_95 != 0U || r_fblk->target_address != kPlayerUpperIdleEntryHandler ||
            !r_cont || r_cont->field_95 != 3U || r_cont->rng_consumed ||
            r_cont->target_address != kPlayerUpperResetContinuation) {
            return stage_failure(__FILE__, __LINE__);
        }

        // All 6 upper aim transitions & aim tick (P1 0x09583C..0x0958D9)
        const std::array<std::pair<std::uint32_t, std::uint8_t>, 6> aim_cases{{
            {kPlayerUpperAimUpEntry, 0x01U}, {kPlayerUpperAimUpToHorizEntry, 0x00U},
            {kPlayerUpperAimUpToDownEntry, 0xFFU}, {kPlayerUpperAimDownEntry, 0xFFU},
            {kPlayerUpperAimDownToHorizEntry, 0x00U}, {kPlayerUpperAimDownToUpEntry, 0x01U},
        }};
        for (const auto& [addr, exp90] : aim_cases) {
            const auto ae = enter_player_upper_aim_transition(synth_p1, addr, 0U, 0U);
            if (!ae || ae->field_90 != exp90 || ae->field_96 != 1U ||
                ae->upper_handler_7a != kPlayerUpperAimTickHandler) {
                return stage_failure(__FILE__, __LINE__);
            }
        }
        if (enter_player_upper_aim_transition(synth_p1, 0x095840U, 0U, 0U)) return stage_failure(__FILE__, __LINE__);

        std::vector<std::uint8_t> aim_p2(0x100100U, 0U);
        aim_p2[0x100020U] = 0x00U; aim_p2[0x100021U] = 0x04U;
        aim_p2[0x100030U] = 0x00U; aim_p2[0x100031U] = 0x01U; aim_p2[0x100032U] = 0x28U;
        PlayerAnimationVmState aim_hold_vm{}; aim_hold_vm.track.script_address = 0x00200020U;
        PlayerAnimationVmState aim_done_vm{}; aim_done_vm.track.script_address = 0x00200030U;
        const PlayerSecondaryPositions sec_pos{0x0100U, 0x0150U, 0x00FCU, 0x014EU};
        auto aim_gren_in = base_up_in; aim_gren_in.raw_input = 0x00400040U;
        auto aim_fire_in = base_up_in; aim_fire_in.raw_input = 0x00100010U;
        const auto at_g = step_player_upper_aim_tick(aim_p2, aim_gren_in, sec_pos, 0U, 0U, 0x40U, kPlayerUpperAimTickHandler, aim_hold_vm);
        const auto at_f = step_player_upper_aim_tick(aim_p2, aim_fire_in, sec_pos, 0U, 0U, 0x40U, kPlayerUpperAimTickHandler, aim_hold_vm);
        const auto at_h = step_player_upper_aim_tick(aim_p2, base_up_in, sec_pos, 0U, 0U, 0x40U, kPlayerUpperAimTickHandler, aim_hold_vm);
        const auto at_d = step_player_upper_aim_tick(aim_p2, base_up_in, sec_pos, 0U, 0U, 0x40U, kPlayerUpperAimTickHandler, aim_done_vm);
        if (!at_g || at_g->target_address != kPlayerUpperGrenadeHandler || at_g->secondary_step ||
            !at_f || at_f->target_address != kPlayerUpperFireHandler ||
            !at_h || !at_h->secondary_step || at_h->upper_handler_7a != kPlayerUpperAimTickHandler ||
            !at_d || !at_d->secondary_step || !at_d->secondary_step->vm.carry ||
            at_d->upper_handler_7a != kPlayerUpperIdleEntryHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Ledge fall pre-entry & special walk (P1 0x09405E, 0x094140..0x0941B3)
        const auto lf = enter_player_ledge_fall(synth_p1, 0U, 0U);
        const auto sw = enter_player_special_walk(synth_p1, 0U, 0U);
        if (!lf || lf->probe_field_34 != 0xFFF00000U || lf->cleared_field_34 != 0U ||
            lf->fall_entry.continuation != kPlayerJumpTickHandler ||
            !sw || sw->field_60 != 0U || sw->handler != kPlayerSpecialWalkTickHandler ||
            sw->track.script_address != 0x002EB800U) {
            return stage_failure(__FILE__, __LINE__);
        }
        const PlayerInputFilter sw_r{0x00080008U, 0U, 0U, 0U, 0xFFU, 0x40U, 0U, 0x08U, 0U, 0xFFU};
        auto sw_l = sw_r; sw_l.orientation = 0x41U;
        auto sw_air = sw_r; sw_air.orientation = 0x00U;
        auto sw_no_h = sw_r; sw_no_h.raw_input = 0U;
        auto sw_no_98 = sw_r; sw_no_98.flags_98 = 0U;
        auto sw_jmp = sw_r; sw_jmp.raw_input = 0x00280028U;
        auto sw_cr = sw_r; sw_cr.raw_input = 0x000A000AU;

        const auto swf_air = step_player_special_walk_frame(aim_p2, 0x00U, 1U, 0x08U, sw_air, aim_hold_vm);
        const auto swf_ne1 = step_player_special_walk_frame(aim_p2, 0x40U, 0U, 0x08U, sw_r, aim_hold_vm);
        const auto swf_noh = step_player_special_walk_frame(aim_p2, 0x40U, 1U, 0x08U, sw_no_h, aim_hold_vm);
        const auto swf_no8 = step_player_special_walk_frame(aim_p2, 0x40U, 1U, 0x00U, sw_no_98, aim_hold_vm);
        const auto swf_jmp = step_player_special_walk_frame(aim_p2, 0x40U, 1U, 0x08U, sw_jmp, aim_hold_vm);
        const auto swf_cr  = step_player_special_walk_frame(aim_p2, 0x40U, 1U, 0x08U, sw_cr, aim_hold_vm);
        const auto swf_c0  = step_player_special_walk_frame(aim_p2, 0x40U, 1U, 0x08U, sw_r, aim_hold_vm);
        const auto swf_c1  = step_player_special_walk_frame(aim_p2, 0x41U, 1U, 0x08U, sw_l, aim_hold_vm);
        if (!swf_air || swf_air->target_address != kPlayerRunningFallHandler ||
            !swf_ne1 || swf_ne1->target_address != kPlayerRunningEntryHandler ||
            !swf_noh || swf_noh->target_address != kPlayerRunningStopDecelHandler ||
            !swf_no8 || swf_no8->target_address != kPlayerRunningEntryHandler ||
            !swf_jmp || swf_jmp->target_address != kPlayerStandingJumpEntryHandler ||
            !swf_cr || swf_cr->target_address != kPlayerRunningCrouchHandler ||
            !swf_c0 || !swf_c0->runs_grounded_collision || !swf_c0->field_60 || *swf_c0->field_60 != 0xFFFD0000U ||
            swf_c0->post_frame_target != kPlayerOuterPostFrameHandler ||
            !swf_c1 || !swf_c1->field_60 || *swf_c1->field_60 != 0x00030000U) {
            return stage_failure(__FILE__, __LINE__);
        }
    }

    // Test stand-up/idle specials, special melee, and complete crouch state machine
    {
        std::vector<std::uint8_t> synth_p1(0x096000U, 0U);
        const auto put_p1_32 = [&](std::size_t off, std::uint32_t value) {
            synth_p1[off] = static_cast<std::uint8_t>(value >> 24U);
            synth_p1[off + 1U] = static_cast<std::uint8_t>(value >> 16U);
            synth_p1[off + 2U] = static_cast<std::uint8_t>(value >> 8U);
            synth_p1[off + 3U] = static_cast<std::uint8_t>(value);
        };
        const std::array<std::pair<std::uint32_t, std::size_t>, 8> standup_cases{{
            {kPlayerCrouchStandupHandler, 0x0912D4U},
            {kPlayerIdleSpecialAHandler, 0x091554U},
            {kPlayerIdleSpecialBHandler, 0x091594U},
            {kPlayerIdleSpecialCHandler, 0x0915D4U},
            {kPlayerIdleSpecialDHandler, 0x091614U},
            {kPlayerIdleSpecialEHandler, 0x0916D4U},
            {kPlayerHeavyIdleSpecialHandler, 0x091714U},
            {kPlayerIdleSpecialFHandler, 0x091654U},
        }};
        for (std::size_t i = 0; i < standup_cases.size(); ++i) {
            put_p1_32(standup_cases[i].second, 0x002EA000U + static_cast<std::uint32_t>(i * 0x10U));
            const auto r = enter_player_standup_or_idle_special(
                synth_p1, standup_cases[i].first, 0x25U, 0U, 0U);
            if (!r || r->selected_table != standup_cases[i].second ||
                r->track.script_address != 0x002EA000U + static_cast<std::uint32_t>(i * 0x10U) ||
                r->flags_98 != 0x05U || r->handler != kPlayerLandingRecoveryHandler ||
                (standup_cases[i].first == kPlayerCrouchStandupHandler) != (!r->field_50.has_value()) ||
                (standup_cases[i].first == kPlayerHeavyIdleSpecialHandler) != (r->field_84 && *r->field_84 == 0U)) {
                return stage_failure(__FILE__, __LINE__);
            }
        }
        if (enter_player_standup_or_idle_special(synth_p1, 0x0937E0U, 0U, 0U, 0U)) return stage_failure(__FILE__, __LINE__);

        put_p1_32(kPlayerSpecialMeleeAnimTableA, 0x002EA100U);
        put_p1_32(kPlayerSpecialMeleeAnimTableB, 0x002EA110U);
        put_p1_32(kPlayerCrouchEntryAnimTable, 0x002EA120U);
        put_p1_32(0x091FE4U, 0x002EA130U);
        put_p1_32(0x091014U, 0x002EA140U);
        put_p1_32(0x090FD4U, 0x002EA150U);
        put_p1_32(0x090F94U, 0x002EA160U);
        put_p1_32(0x091094U, 0x002EA170U);
        put_p1_32(0x091054U, 0x002EA180U);
        put_p1_32(0x091114U, 0x002EA190U);
        put_p1_32(0x091154U, 0x002EA1A0U);
        put_p1_32(0x091194U, 0x002EA1B0U);
        put_p1_32(0x091254U, 0x002EA1C0U);
        put_p1_32(0x091294U, 0x002EA1D0U);
        put_p1_32(0x0910D4U, 0x002EA1E0U);
        put_p1_32(0x092144U, 0x002EA1F0U);
        for (std::uint32_t w = 0U; w < 5U; ++w) {
            const std::size_t tbl = 0x092200U + w * 0x10U;
            put_p1_32(kPlayerCrouchWeaponTableList + w * 4U, static_cast<std::uint32_t>(tbl));
            put_p1_32(tbl, 0x002EA200U + w * 0x10U);
        }

        // Synthetic P2 scripts at 0x100000 (CPU 0x200000)
        std::vector<std::uint8_t> synth_p2(0x100100U, 0U);
        synth_p2[0x100020U] = 0x00U; synth_p2[0x100021U] = 0x04U; // hold
        synth_p2[0x100030U] = 0x00U; synth_p2[0x100031U] = 0x01U; synth_p2[0x100032U] = 0x28U; // carry
        synth_p2[0x100040U] = 0x34U; synth_p2[0x100041U] = 0x74U; synth_p2[0x100042U] = 0x01U;
        synth_p2[0x100043U] = 0x00U; synth_p2[0x100044U] = 0x00U; synth_p2[0x100045U] = 0x04U; // sets [0x74]=1 & holds
        PlayerAnimationVmState vm_hold{}; vm_hold.track.script_address = 0x00200020U; vm_hold.track.speed = 0x0100U;
        PlayerAnimationVmState vm_done{}; vm_done.track.script_address = 0x00200030U; vm_done.track.speed = 0x0100U;
        PlayerAnimationVmState vm_f74{};  vm_f74.track.script_address = 0x00200040U;  vm_f74.track.speed = 0x0100U;

        // Special melee entry & frame
        const auto me0 = enter_player_special_melee(synth_p1, 0x00U, 0U, 0U);
        const auto me1 = enter_player_special_melee(synth_p1, 0x02U, 0U, 0U);
        if (!me0 || me0->flags_98 != 0x02U || me0->selected_table != kPlayerSpecialMeleeAnimTableA ||
            me0->handler != kPlayerSpecialMeleeTickHandler ||
            !me1 || me1->flags_98 != 0x00U || me1->selected_table != kPlayerSpecialMeleeAnimTableB) {
            return stage_failure(__FILE__, __LINE__);
        }
        const PlayerInputFilter cr_in{0x00020002U, 0U, 0U, 0U, 0xFFU, 0x40U, 0U, 0U, 0U, 0xFFU};
        auto in_jmp = cr_in; in_jmp.raw_input = 0x00220022U;
        auto in_grn = cr_in; in_grn.raw_input = 0x00400040U;
        auto in_fir = cr_in; in_fir.raw_input = 0x00100010U;
        auto in_lft = cr_in; in_lft.raw_input = 0x00040004U;
        auto in_rgt = cr_in; in_rgt.raw_input = 0x00080008U;
        auto in_rev = cr_in; in_rev.raw_input = 0x00060006U;

        const auto mf_jmp = step_player_special_melee_frame(synth_p2, 1U, 0U, in_jmp, vm_hold);
        const auto mf_dn  = step_player_special_melee_frame(synth_p2, 1U, 0U, cr_in, vm_hold);
        const auto mf_gr  = step_player_special_melee_frame(synth_p2, 1U, 0U, in_grn, vm_hold);
        const auto mf_fr  = step_player_special_melee_frame(synth_p2, 1U, 0U, in_fir, vm_hold);
        const auto mf_lf  = step_player_special_melee_frame(synth_p2, 1U, 0U, in_lft, vm_hold);
        const auto mf_rg  = step_player_special_melee_frame(synth_p2, 1U, 0U, in_rgt, vm_hold);
        const auto mf_0r  = step_player_special_melee_frame(synth_p2, 0U, 1U, in_rev, vm_hold);
        const auto mf_0c  = step_player_special_melee_frame(synth_p2, 0U, 0U, cr_in, vm_done);
        if (!mf_jmp || mf_jmp->target_address != kPlayerRunningStopDecelHandler ||
            !mf_dn || mf_dn->target_address != kPlayerRunningCrouchHandler ||
            !mf_gr || mf_gr->target_address != kPlayerRunningStopDecelHandler ||
            !mf_fr || mf_fr->target_address != kPlayerRunningStopDecelHandler ||
            !mf_lf || mf_lf->target_address != kPlayerRunningEntryHandler ||
            !mf_rg || mf_rg->target_address != kPlayerRunningEntryHandler ||
            !mf_0r || !mf_0r->sets_slot_mask_bit0 ||
            mf_0r->slot_mask_word_address != player_slot_mask_address(1U) + 4U ||
            mf_0r->target_address != kPlayerRunningEntryHandler ||
            !mf_0c || !mf_0c->sets_slot_mask_bit0 || !mf_0c->runs_grounded_collision ||
            mf_0c->next_handler != kPlayerRunningStopDecelHandler ||
            mf_0c->post_frame_target != kPlayerOuterPostFrameHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Crouch entry & transition frame
        const auto ce = enter_player_crouch(synth_p1, 0U, 0U);
        if (!ce || ce->field_50 != kPlayerCrouchField50 || ce->handler != kPlayerCrouchTransitionTickHandler) {
            return stage_failure(__FILE__, __LINE__);
        }
        auto in_air = cr_in; in_air.orientation = 0U;
        const auto ct_fall = step_player_crouch_transition_frame(synth_p2, 0U, in_air, vm_hold);
        const auto ct_jmp  = step_player_crouch_transition_frame(synth_p2, 0x40U, in_jmp, vm_hold);
        const auto ct_fir  = step_player_crouch_transition_frame(synth_p2, 0x40U, in_fir, vm_hold);
        const auto ct_grn  = step_player_crouch_transition_frame(synth_p2, 0x40U, in_grn, vm_hold);
        const auto ct_hold = step_player_crouch_transition_frame(synth_p2, 0x40U, cr_in, vm_hold);
        const auto ct_done = step_player_crouch_transition_frame(synth_p2, 0x40U, cr_in, vm_done);
        if (!ct_fall || ct_fall->target_address != kPlayerRunningFallHandler ||
            !ct_jmp || ct_jmp->target_address != kPlayerStandingJumpEntryHandler ||
            !ct_fir || ct_fir->target_address != kPlayerCrouchFireEntry ||
            !ct_grn || ct_grn->target_address != kPlayerCrouchGrenadeEntry ||
            !ct_hold || !ct_hold->runs_grounded_collision || ct_hold->next_handler != kPlayerCrouchTransitionTickHandler ||
            !ct_done || ct_done->next_handler != kPlayerCrouchIdleEntry ||
            step_player_crouch_transition_frame(synth_p2, 0x41U, cr_in, vm_hold)) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Crouch idle entries (all 4) & crouch idle frame
        for (const auto& [addr, tbl] : std::array<std::pair<std::uint32_t, std::size_t>, 4>{{
                 {kPlayerCrouchIdleDirectEntry, 0x091FE4U},
                 {kPlayerCrouchIdlePostGrenadeEntry, 0x091014U},
                 {kPlayerCrouchIdlePostFireEntry, 0x090FD4U},
                 {kPlayerCrouchIdleEntry, 0x090F94U},
             }}) {
            const auto ci = enter_player_crouch_idle(synth_p1, addr, 0U, 0U);
            if (!ci || ci->selected_table != tbl || ci->handler != kPlayerCrouchIdleTickHandler) return stage_failure(__FILE__, __LINE__);
        }
        if (enter_player_crouch_idle(synth_p1, 0x093C30U, 0U, 0U)) return stage_failure(__FILE__, __LINE__);

        auto in_up = cr_in; in_up.raw_input = 0U;
        const auto ci_fall = step_player_crouch_idle_frame(synth_p2, 0U, in_air, vm_hold);
        const auto ci_lf   = step_player_crouch_idle_frame(synth_p2, 0x40U, in_lft, vm_hold);
        const auto ci_rg   = step_player_crouch_idle_frame(synth_p2, 0x40U, in_rgt, vm_hold);
        const auto ci_jmp  = step_player_crouch_idle_frame(synth_p2, 0x40U, in_jmp, vm_hold);
        const auto ci_grn  = step_player_crouch_idle_frame(synth_p2, 0x40U, in_grn, vm_hold);
        const auto ci_fir  = step_player_crouch_idle_frame(synth_p2, 0x40U, in_fir, vm_hold);
        const auto ci_st   = step_player_crouch_idle_frame(synth_p2, 0x40U, in_up, vm_hold);
        const auto ci_dn   = step_player_crouch_idle_frame(synth_p2, 0x40U, cr_in, vm_done);
        if (!ci_fall || ci_fall->target_address != kPlayerLedgeFallPreEntryHandler ||
            !ci_lf || ci_lf->target_address != kPlayerCrouchTurnLeftEntry ||
            !ci_rg || ci_rg->target_address != kPlayerCrouchTurnRightEntry ||
            !ci_jmp || ci_jmp->target_address != kPlayerStandingJumpEntryHandler ||
            !ci_grn || ci_grn->target_address != kPlayerCrouchGrenadeEntry ||
            !ci_fir || ci_fir->target_address != kPlayerCrouchFireEntry ||
            !ci_st || ci_st->target_address != kPlayerCrouchStandupHandler ||
            !ci_dn || ci_dn->next_handler != kPlayerCrouchIdleEntry ||
            !ci_dn->field_60 || *ci_dn->field_60 != 0U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Crouch turn entry & frame
        const auto tn_wl = enter_player_crouch_turn(synth_p1, kPlayerCrouchTurnLeftEntry, 0x41U, 0x50U, 0x50U, 0U, 0U);
        const auto tn_wr = enter_player_crouch_turn(synth_p1, kPlayerCrouchTurnRightEntry, 0x40U, 0x50U, 0x50U, 0U, 0U);
        const auto tn_fl = enter_player_crouch_turn(synth_p1, kPlayerCrouchTurnLeftEntry, 0x40U, 0xFFU, 0xFFU, 0U, 0U);
        const auto tn_fr = enter_player_crouch_turn(synth_p1, kPlayerCrouchTurnRightEntry, 0x41U, 0xFFU, 0xFFU, 0U, 0U);
        const auto tn_fc = enter_player_crouch_turn(synth_p1, kPlayerCrouchTurnForceEntry, 0x40U, 0xFFU, 0xFFU, 0U, 0U);
        if (!tn_wl || tn_wl->target_address != kPlayerCrouchWalkEntryHandler || tn_wl->track ||
            !tn_wr || tn_wr->target_address != kPlayerCrouchWalkEntryHandler ||
            !tn_fl || tn_fl->flags_13 != 0x41U || tn_fl->latched_99 != 0xAFU || tn_fl->gate_9a != 0xAFU ||
            !tn_fr || tn_fr->flags_13 != 0x40U || !tn_fc || tn_fc->flags_13 != 0x41U ||
            enter_player_crouch_turn(synth_p1, 0x093CC0U, 0x40U, 0U, 0U, 0U, 0U)) {
            return stage_failure(__FILE__, __LINE__);
        }
        auto in_buf_fg = cr_in; in_buf_fg.raw_input = 0x00520052U; in_buf_fg.latched_99 = 0x50U;
        auto in_buf_f  = cr_in; in_buf_f.raw_input = 0x00120012U; in_buf_f.latched_99 = 0x10U;
        const auto tf_fall = step_player_crouch_turn_frame(synth_p2, 0U, in_air, vm_hold);
        const auto tf_st   = step_player_crouch_turn_frame(synth_p2, 0x40U, in_up, vm_hold);
        const auto tf_jmp  = step_player_crouch_turn_frame(synth_p2, 0x40U, in_jmp, vm_hold);
        const auto tf_hld  = step_player_crouch_turn_frame(synth_p2, 0x40U, cr_in, vm_hold);
        const auto tf_dn   = step_player_crouch_turn_frame(synth_p2, 0x40U, cr_in, vm_done);
        const auto tf_bf   = step_player_crouch_turn_frame(synth_p2, 0x40U, in_buf_f, vm_done);
        const auto tf_bg   = step_player_crouch_turn_frame(synth_p2, 0x40U, in_buf_fg, vm_done);
        if (!tf_fall || tf_fall->target_address != kPlayerLedgeFallPreEntryHandler ||
            !tf_st || tf_st->target_address != kPlayerCrouchStandupHandler ||
            !tf_jmp || tf_jmp->target_address != kPlayerStandingJumpEntryHandler ||
            !tf_hld || tf_hld->next_handler != kPlayerCrouchTurnTickHandler ||
            !tf_dn || tf_dn->next_handler != kPlayerCrouchIdleEntry ||
            !tf_bf || tf_bf->next_handler != kPlayerCrouchFireEntry ||
            !tf_bg || tf_bg->next_handler != kPlayerCrouchGrenadeEntry) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Crouch walk entry & frame
        const auto cw_r = enter_player_crouch_walk(synth_p1, 0x40U, 0U, 0U);
        const auto cw_l = enter_player_crouch_walk(synth_p1, 0x41U, 0U, 0U);
        if (!cw_r || cw_r->field_60 != 0x00012000U || cw_r->handler != kPlayerCrouchWalkTickHandler ||
            !cw_l || cw_l->field_60 != 0xFFFEE000U) {
            return stage_failure(__FILE__, __LINE__);
        }
        auto cr_rgt = cr_in; cr_rgt.raw_input = 0x000A000AU;
        auto cr_rev = cr_rgt; cr_rev.raw_input = 0x00060006U;
        auto cr_jmp = cr_rgt; cr_jmp.raw_input = 0x002A002AU;
        auto cr_grn = cr_rgt; cr_grn.raw_input = 0x004A004AU;
        auto cr_fir = cr_rgt; cr_fir.raw_input = 0x001A001AU;
        auto cr_up  = cr_rgt; cr_up.raw_input = 0x00080008U;
        if (step_player_crouch_walk_frame(synth_p2, 0U, in_air, vm_hold)->target_address != kPlayerLedgeFallPreEntryHandler ||
            step_player_crouch_walk_frame(synth_p2, 0x40U, cr_rev, vm_hold)->target_address != kPlayerCrouchTurnForceEntry ||
            step_player_crouch_walk_frame(synth_p2, 0x40U, cr_in, vm_hold)->target_address != kPlayerCrouchIdleEntry ||
            step_player_crouch_walk_frame(synth_p2, 0x40U, cr_jmp, vm_hold)->target_address != kPlayerStandingJumpEntryHandler ||
            step_player_crouch_walk_frame(synth_p2, 0x40U, cr_grn, vm_hold)->target_address != kPlayerCrouchGrenadeEntry ||
            step_player_crouch_walk_frame(synth_p2, 0x40U, cr_fir, vm_hold)->target_address != kPlayerCrouchFireEntry ||
            step_player_crouch_walk_frame(synth_p2, 0x40U, cr_up, vm_hold)->target_address != kPlayerCrouchStandupHandler ||
            step_player_crouch_walk_frame(synth_p2, 0x40U, cr_rgt, vm_done)->next_handler != kPlayerCrouchIdleEntry) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Crouch attack entries & frame
        const auto ca_g  = enter_player_crouch_attack(synth_p1, kPlayerCrouchGrenadeEntry, 0U, 0U, 0U, 0U, 0xFFU, 0xFFU, 0U, 0U);
        const auto ca_m0 = enter_player_crouch_attack(synth_p1, kPlayerCrouchFireEntry, 0x01U, 0U, 0U, 0U, 0U, 0U, 0U, 0U);
        const auto ca_m1 = enter_player_crouch_attack(synth_p1, kPlayerCrouchFireEntry, 0x03U, 1U, 0U, 3U, 0U, 0U, 0U, 0U);
        const auto ca_s1 = enter_player_crouch_attack(synth_p1, kPlayerCrouchFireEntry, 0x00U, 0U, 1U, 2U, 0U, 0U, 0U, 0U);
        const auto ca_s1n= enter_player_crouch_attack(synth_p1, kPlayerCrouchFireEntry, 0x00U, 0U, 1U, 0x80U, 0U, 0U, 0U, 0U);
        const auto ca_s2 = enter_player_crouch_attack(synth_p1, kPlayerCrouchFireEntry, 0x00U, 0U, 2U, 3U, 0U, 0U, 0U, 0U);
        const auto ca_w3 = enter_player_crouch_attack(synth_p1, kPlayerCrouchFireEntry, 0x00U, 0U, 0U, 3U, 0U, 0U, 0U, 0U);
        if (!ca_g || ca_g->field_7e_byte != 0U || ca_g->selected_table != 0x091114U ||
            ca_g->latched_99 != 0xAFU || ca_g->gate_9a != 0xAFU ||
            !ca_m0 || ca_m0->flags_98 != 0x03U || ca_m0->selected_table != 0x091154U || ca_m0->field_7e_byte != 0xFFU ||
            !ca_m1 || ca_m1->flags_98 != 0x01U || ca_m1->selected_table != 0x091294U || ca_m1->field_7e_byte != 0x04U ||
            !ca_s1 || ca_s1->field_7e_byte != 0x01U || ca_s1->track.script_address != 0x002EA220U ||
            !ca_s1n || ca_s1n->selected_table != 0x0910D4U || ca_s1n->field_7e_byte != 0xFFU ||
            !ca_s2 || ca_s2->selected_table != 0x092144U || ca_s2->field_7e_byte != 0x01U ||
            !ca_w3 || ca_w3->selected_table != 0x0910D4U || ca_w3->field_7e_byte != 0x04U ||
            enter_player_crouch_attack(synth_p1, 0x093DE0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U)) {
            return stage_failure(__FILE__, __LINE__);
        }
        const auto caf_f   = step_player_crouch_attack_frame(synth_p2, 0U, 0U, in_air, vm_hold);
        const auto caf_s   = step_player_crouch_attack_frame(synth_p2, 0x40U, 0U, in_up, vm_hold);
        const auto caf_j   = step_player_crouch_attack_frame(synth_p2, 0x40U, 0U, in_jmp, vm_hold);
        const auto caf_dg  = step_player_crouch_attack_frame(synth_p2, 0x40U, 0U, cr_in, vm_done);
        const auto caf_df  = step_player_crouch_attack_frame(synth_p2, 0x40U, 1U, cr_in, vm_done);
        const auto caf_74f = step_player_crouch_attack_frame(synth_p2, 0x40U, 4U, in_buf_f, vm_f74);
        const auto caf_74g = step_player_crouch_attack_frame(synth_p2, 0x40U, 4U, in_buf_fg, vm_f74);
        const auto caf_74t = step_player_crouch_attack_frame(synth_p2, 0x40U, 4U, in_rev, vm_f74);
        const auto caf_0t  = step_player_crouch_attack_frame(synth_p2, 0x40U, 0U, in_rev, vm_hold);
        const auto caf_neg = step_player_crouch_attack_frame(synth_p2, 0x40U, 0xFFU, in_rev, vm_hold);
        if (!caf_f || caf_f->target_address != kPlayerLedgeFallPreEntryHandler ||
            !caf_s || caf_s->target_address != kPlayerCrouchStandupHandler ||
            !caf_j || caf_j->target_address != kPlayerStandingJumpEntryHandler ||
            !caf_dg || caf_dg->next_handler != kPlayerCrouchIdlePostGrenadeEntry ||
            !caf_df || caf_df->next_handler != kPlayerCrouchIdlePostFireEntry || caf_df->field_7e_byte != 0U ||
            !caf_74f || caf_74f->next_handler != kPlayerCrouchFireEntry || caf_74f->field_7e_byte != 3U ||
            !caf_74g || caf_74g->next_handler != kPlayerCrouchGrenadeEntry || caf_74g->field_7e_byte != 3U ||
            !caf_74t || caf_74t->next_handler != kPlayerCrouchTurnForceEntry || caf_74t->field_7e_byte != 3U ||
            !caf_0t || caf_0t->next_handler != kPlayerCrouchTurnForceEntry ||
            !caf_neg || caf_neg->next_handler != kPlayerCrouchAttackTickHandler || caf_neg->field_7e_byte != 0xFFU) {
            return stage_failure(__FILE__, __LINE__);
        }
    }

    // Test idle continuation, direct secondary anim init, and upper attack state machine (Slice D)
    {
        if (read_stage_idle_mask(0x0FU, 0x00U) != 0x0003U ||
            read_stage_idle_mask(0x03U, 0x01U) != 0x0040U) {
            return stage_failure(__FILE__, __LINE__);
        }
        if (classify_stage_idle_mode(0U, 99U) != 1U ||
            classify_stage_idle_mode(1U, 0U) != 1U ||
            classify_stage_idle_mode(1U, 1U) != 0U ||
            classify_stage_idle_mode(5U, 7U) != 2U ||
            classify_stage_idle_mode(2U, 0U) != 0U) {
            return stage_failure(__FILE__, __LINE__);
        }

        std::vector<std::uint8_t> synth_p1(0x096000U, 0U);
        const auto put_p1_32 = [&](std::size_t off, std::uint32_t value) {
            synth_p1[off] = static_cast<std::uint8_t>(value >> 24U);
            synth_p1[off + 1U] = static_cast<std::uint8_t>(value >> 16U);
            synth_p1[off + 2U] = static_cast<std::uint8_t>(value >> 8U);
            synth_p1[off + 3U] = static_cast<std::uint8_t>(value);
        };
        put_p1_32(0x091554U, 0x002EB000U); // idle special A
        put_p1_32(0x091594U, 0x002EB010U); // idle special B
        put_p1_32(0x0915D4U, 0x002EB020U); // idle special C
        put_p1_32(0x091614U, 0x002EB030U); // idle special D
        put_p1_32(0x091654U, 0x002EB040U); // idle special F
        put_p1_32(0x091994U, 0x002EB050U); // upper melee A
        put_p1_32(0x0919D4U, 0x002EB060U); // upper melee B
        put_p1_32(0x091A14U, 0x002EB070U); // upper grenade normal
        put_p1_32(0x091D94U, 0x002EB080U); // upper fire horiz
        put_p1_32(0x091DD4U, 0x002EB090U); // upper fire up
        put_p1_32(0x091E14U, 0x002EB0A0U); // upper fire down
        put_p1_32(0x0920E4U, 0x002EB0B0U); // upper grenade special (direct)
        put_p1_32(0x092114U, 0x002EB0C0U); // upper special fire horiz
        put_p1_32(0x092124U, 0x002EB0D0U); // upper special fire up
        put_p1_32(0x092134U, 0x002EB0E0U); // upper special fire down

        const auto dsec = select_and_init_player_direct_secondary_animation(synth_p1, 0x0920E4U, 0U);
        if (!dsec || dsec->script_address != 0x002EB0B0U || dsec->speed != 0x0100U ||
            select_and_init_player_direct_secondary_animation(synth_p1, 0x0920E4U, 4U)) {
            return stage_failure(__FILE__, __LINE__);
        }

        std::vector<std::uint8_t> synth_p2(0x100100U, 0U);
        synth_p2[0x100020U] = 0x00U; synth_p2[0x100021U] = 0x04U; // hold
        synth_p2[0x100030U] = 0x00U; synth_p2[0x100031U] = 0x01U; synth_p2[0x100032U] = 0x28U; // carry
        PlayerAnimationVmState vm_hold{}; vm_hold.track.script_address = 0x00200020U; vm_hold.track.speed = 0x0100U;
        PlayerAnimationVmState vm_done{}; vm_done.track.script_address = 0x00200030U; vm_done.track.speed = 0x0100U;

        // Idle continuation tests
        P2RngState rng_zero{};
        P2RngState rng_high{}; rng_high.words[0] = 0x8000U; rng_high.words[1] = 0x8000U;
        PlayerIdleContinuationInput ic_base{};
        ic_base.flags_13 = 0x40U;
        ic_base.flags_98 = 0x00U;
        ic_base.word_10c31e = 2U; // mode 0
        ic_base.current_handler = kPlayerIdleTickHandler;
        ic_base.rng = rng_zero;

        const auto ic_nomask = step_player_idle_continuation(synth_p1, synth_p2, ic_base, vm_hold);
        const auto ic_nomask_done = step_player_idle_continuation(synth_p1, synth_p2, ic_base, vm_done);
        if (!ic_nomask || !ic_nomask->runs_grounded_collision || ic_nomask->ledge_probe_called ||
            ic_nomask->rng_calls != 0U || ic_nomask->next_handler != kPlayerIdleTickHandler ||
            ic_nomask->post_frame_target != kPlayerOuterPostFrameHandler ||
            !ic_nomask_done || ic_nomask_done->next_handler != kPlayerIdleEntryHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        auto ic_scroll = ic_base;
        ic_scroll.flags_98 = 0x20U;
        ic_scroll.byte_10c31c = 1U;
        ic_scroll.byte_10c323 = 0x04U;
        ic_scroll.field_5b = 0x01U;
        ic_scroll.field_94 = 0xFFU; // saturates to 0xFF, triggers fidget rng -> special B too unless mode=0 & high rng
        ic_scroll.rng = rng_high;
        const auto r_scroll = step_player_idle_continuation(synth_p1, synth_p2, ic_scroll, vm_hold);
        auto ic_scroll_cs2 = ic_scroll; ic_scroll_cs2.character_state = 2U;
        const auto r_scroll_cs2 = step_player_idle_continuation(synth_p1, synth_p2, ic_scroll_cs2, vm_hold);
        if (!r_scroll || r_scroll->next_handler != kPlayerIdleSpecialEHandler || r_scroll->field_94 != 0xFFU ||
            !r_scroll_cs2 || r_scroll_cs2->next_handler != kPlayerIdleTickHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        auto ic_ledge_r = ic_base;
        ic_ledge_r.flags_98 = 0x20U;
        ic_ledge_r.surface_6a = 2U;
        ic_ledge_r.ledge_probe_carry = false;
        ic_ledge_r.rng = rng_high;
        const auto r_ledge_r = step_player_idle_continuation(synth_p1, synth_p2, ic_ledge_r, vm_hold);
        auto ic_ledge_l = ic_ledge_r;
        ic_ledge_l.flags_13 = 0x41U;
        ic_ledge_l.ledge_probe_carry = true;
        const auto r_ledge_l = step_player_idle_continuation(synth_p1, synth_p2, ic_ledge_l, vm_hold);
        if (!r_ledge_r || !r_ledge_r->ledge_probe_called || r_ledge_r->ledge_probe_offset != 16 ||
            r_ledge_r->next_handler != kPlayerIdleSpecialFHandler ||
            !r_ledge_l || !r_ledge_l->ledge_probe_called || r_ledge_l->ledge_probe_offset != -16 ||
            r_ledge_l->next_handler != kPlayerIdleTickHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        auto ic_f90 = ic_base;
        ic_f90.flags_98 = 0x20U;
        ic_f90.field_90 = 1U;
        ic_f90.word_10c31e = 0U;
        ic_f90.rng = rng_zero;
        const auto r_f90 = step_player_idle_continuation(synth_p1, synth_p2, ic_f90, vm_hold);
        if (!r_f90 || r_f90->rng_calls != 0U || r_f90->next_handler != kPlayerIdleTickHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Fidget table B present, second RNG < 0x4000 -> Special B, mode 0
        auto ic_fid_b = ic_base;
        ic_fid_b.flags_98 = 0x20U;
        ic_fid_b.field_94 = 0x0FU; // +1 => 0x10
        ic_fid_b.rng = rng_zero;
        const auto r_fid_b = step_player_idle_continuation(synth_p1, synth_p2, ic_fid_b, vm_hold);
        // Table B present, 1st RNG = 0x0001 (< 0x10), 2nd RNG = 0x4000 (>= 0x4000): NO fallback to Special A!
        auto ic_fid_b_miss = ic_fid_b;
        ic_fid_b_miss.rng.words[0] = 0x0001U;
        ic_fid_b_miss.rng.words[1] = 0x4000U;
        const auto r_fid_b_miss = step_player_idle_continuation(synth_p1, synth_p2, ic_fid_b_miss, vm_hold);
        if (!r_fid_b || r_fid_b->field_94 != 0U || r_fid_b->rng_calls != 2U ||
            r_fid_b->next_handler != kPlayerIdleSpecialBHandler ||
            !r_fid_b_miss || r_fid_b_miss->field_94 != 0U || r_fid_b_miss->rng_calls != 2U ||
            r_fid_b_miss->next_handler != kPlayerIdleTickHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Table B absent -> Special A; plus mode 1 (<0x100 -> C) and mode 2 (<0x100 -> D) and carry override
        put_p1_32(0x091594U, 0U);
        const auto r_fid_a = step_player_idle_continuation(synth_p1, synth_p2, ic_fid_b, vm_hold);
        auto ic_mode1 = ic_base; ic_mode1.flags_98 = 0x20U; ic_mode1.word_10c31e = 0U; ic_mode1.rng = rng_zero;
        const auto r_mode1 = step_player_idle_continuation(synth_p1, synth_p2, ic_mode1, vm_hold);
        auto ic_mode2 = ic_base; ic_mode2.flags_98 = 0x20U; ic_mode2.word_10c31e = 5U; ic_mode2.rng = rng_zero;
        const auto r_mode2 = step_player_idle_continuation(synth_p1, synth_p2, ic_mode2, vm_hold);
        const auto r_mode2_carry = step_player_idle_continuation(synth_p1, synth_p2, ic_mode2, vm_done);
        if (!r_fid_a || r_fid_a->rng_calls != 1U || r_fid_a->next_handler != kPlayerIdleSpecialAHandler ||
            !r_mode1 || r_mode1->rng_calls != 1U || r_mode1->next_handler != kPlayerIdleSpecialCHandler ||
            !r_mode2 || r_mode2->rng_calls != 1U || r_mode2->next_handler != kPlayerIdleSpecialDHandler ||
            !r_mode2_carry || r_mode2_carry->next_handler != kPlayerIdleEntryHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Special grenade check (0x095F88)
        const auto g_cs0 = check_player_grenade_special_throw(0U, 0x04U, 1U, rng_zero);
        const auto g_rng_miss = check_player_grenade_special_throw(3U, 0x04U, 1U, P2RngState{{1U}, 0U});
        const auto g_flag_hit = check_player_grenade_special_throw(3U, 0x04U, 0U, rng_zero);
        const auto g_slot_hit = check_player_grenade_special_throw(3U, 0x00U, 2U, rng_zero);
        const auto g_none = check_player_grenade_special_throw(3U, 0x00U, 0U, rng_zero);
        if (!g_cs0 || g_cs0->carry || g_cs0->rng_consumed ||
            !g_rng_miss || g_rng_miss->carry || !g_rng_miss->rng_consumed ||
            !g_flag_hit || !g_flag_hit->carry || !g_flag_hit->rng_consumed ||
            !g_slot_hit || !g_slot_hit->carry ||
            !g_none || g_none->carry || !g_none->rng_consumed) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Upper melee entry & tick
        const auto um0 = enter_player_upper_melee(synth_p1, 0x20U, 0U, 0U);
        const auto um1 = enter_player_upper_melee(synth_p1, 0x22U, 0U, 0U);
        if (!um0 || um0->flags_98 != 0x02U || um0->selected_table != 0x0919D4U || um0->field_96 != 1U ||
            um0->upper_handler_7a != kPlayerUpperMeleeTickHandler ||
            !um1 || um1->flags_98 != 0x00U || um1->selected_table != 0x091994U) {
            return stage_failure(__FILE__, __LINE__);
        }
        const PlayerSecondaryPositions sec_pos{0x0100U, 0x0080U, 0x0100U, 0x0080U};
        const PlayerInputFilter up_in{0x00000000U, 0U, 0U, 0U, 0xFFU, 0x40U, 0U, 0U, 0U, 0xFFU};
        auto up_grn = up_in; up_grn.raw_input = 0x00400040U;
        auto up_fir = up_in; up_fir.raw_input = 0x00100010U;
        auto up_up  = up_in; up_up.raw_input  = 0x00010001U;
        auto up_dn  = up_in; up_dn.raw_input  = 0x00020002U;
        auto up_ud  = up_in; up_ud.raw_input  = 0x00030003U;
        const auto umt_g = step_player_upper_melee_tick(
            synth_p2, 1U, 1U, 0U, up_grn, sec_pos, 0U, 0U, 0x40U, kPlayerUpperMeleeTickHandler, vm_hold);
        const auto umt_f = step_player_upper_melee_tick(
            synth_p2, 1U, 1U, 0U, up_fir, sec_pos, 0U, 0U, 0x40U, kPlayerUpperMeleeTickHandler, vm_hold);
        const auto umt_0 = step_player_upper_melee_tick(
            synth_p2, 0U, 1U, 1U, up_in, sec_pos, 0U, 0U, 0x40U, kPlayerUpperMeleeTickHandler, vm_hold);
        const auto umt_c = step_player_upper_melee_tick(
            synth_p2, 0U, 1U, 0U, up_in, sec_pos, 0U, 0U, 0x40U, kPlayerUpperMeleeTickHandler, vm_done);
        if (!umt_g || umt_g->target_address != kPlayerUpperGrenadeHandler || (umt_g->filtered_input & 0x40U) != 0U ||
            umt_g->field_96 != 0U || umt_g->secondary_step ||
            !umt_f || umt_f->target_address != kPlayerUpperFireHandler || (umt_f->filtered_input & 0x10U) != 0U ||
            !umt_0 || !umt_0->sets_slot_mask_bit1 || umt_0->slot_mask_word_address != player_slot_mask_address(1U) + 4U ||
            umt_0->target_address != kPlayerUpperMeleeTickHandler || !umt_0->secondary_step ||
            !umt_c || umt_c->target_address != kPlayerUpperAltPostureHandler || umt_c->upper_handler_7a != kPlayerUpperAltPostureHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Upper grenade entry & upper fire entry
        const auto ug_norm = enter_player_upper_grenade(synth_p1, 0x20U, 0x01U, 0U, 0xFFU, 0xFFU, 0x04U, 0x01U, rng_zero, 0U, 0U);
        const auto ug_spec = enter_player_upper_grenade(synth_p1, 0x20U, 0x01U, 3U, 0xFFU, 0xFFU, 0x04U, 0x00U, rng_zero, 0U, 0U);
        if (!ug_norm || ug_norm->special_throw || ug_norm->rng_consumed || ug_norm->field_90 != 0U ||
            ug_norm->selected_table != 0x091A14U || ug_norm->flags_98 != 0U ||
            ug_norm->latched_99 != 0xAFU || ug_norm->gate_9a != 0xAFU ||
            !ug_spec || !ug_spec->special_throw || !ug_spec->rng_consumed || ug_spec->field_90 != 0x01U ||
            ug_spec->selected_table != 0x0920E4U || ug_spec->secondary_track.script_address != 0x002EB0B0U) {
            return stage_failure(__FILE__, __LINE__);
        }

        auto fi_mel = up_in; fi_mel.flags_98 = 0x21U;
        const auto uf_cs3 = enter_player_upper_fire(synth_p1, 3U, 1U, fi_mel, 0U, 0U, 0U, 0U);
        const auto uf_mel = enter_player_upper_fire(synth_p1, 0U, 0U, fi_mel, 0U, 0U, 0U, 0U);
        const auto uf_wpn = enter_player_upper_fire(synth_p1, 1U, 4U, up_in, 0U, 0U, 0U, 0U);
        const auto uf_spc = enter_player_upper_fire(synth_p1, 2U, 3U, up_in, 0U, 0U, 0U, 0U);
        const auto uf_hz  = enter_player_upper_fire(synth_p1, 0U, 0U, up_in, 1U, 1U, 0U, 0U);
        const auto uf_up  = enter_player_upper_fire(synth_p1, 0U, 0U, up_up, 0U, 0U, 0U, 0U);
        const auto uf_dn  = enter_player_upper_fire(synth_p1, 0U, 0U, up_dn, 0U, 0U, 0U, 0U);
        if (!uf_cs3 || uf_cs3->target_address != kPlayerUpperAttackTickHandler || !uf_cs3->selected_table || *uf_cs3->selected_table != 0x091D94U ||
            !uf_mel || uf_mel->target_address != kPlayerUpperMeleeEntryHandler || uf_mel->selected_table ||
            !uf_wpn || uf_wpn->target_address != kPlayerUpperWeaponFireHandler ||
            !uf_spc || uf_spc->target_address != kPlayerUpperSpecialFireEntryHandler ||
            !uf_hz  || uf_hz->field_90 != 0U || uf_hz->field_74 != 0U || !uf_hz->selected_table || *uf_hz->selected_table != 0x091D94U ||
            !uf_up  || uf_up->field_90 != 1U || *uf_up->selected_table != 0x091DD4U ||
            !uf_dn  || uf_dn->field_90 != 0xFFU || *uf_dn->selected_table != 0x091E14U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Upper attack tick (0x095386)
        auto in_fg = up_in; in_fg.raw_input = 0x00500050U; in_fg.latched_99 = 0x50U;
        auto in_f  = up_in; in_f.raw_input  = 0x00100010U; in_f.latched_99  = 0x10U;
        const auto uat_f   = step_player_upper_attack_tick(synth_p2, 1U, 2U, 0U, in_f, sec_pos, 0U, 0U, 0x40U, kPlayerUpperAttackTickHandler, vm_hold);
        const auto uat_fg  = step_player_upper_attack_tick(synth_p2, 1U, 2U, 0U, in_fg, sec_pos, 0U, 0U, 0x40U, kPlayerUpperAttackTickHandler, vm_hold);
        const auto uat_fgc = step_player_upper_attack_tick(synth_p2, 1U, 2U, 0U, in_fg, sec_pos, 0U, 0U, 0x40U, kPlayerUpperAttackTickHandler, vm_done);
        const auto uat_gnd = step_player_upper_attack_tick(synth_p2, 0U, 2U, 1U, up_in, sec_pos, 0U, 0U, 0x40U, kPlayerUpperAttackTickHandler, vm_hold);
        auto up_air = up_in; up_air.orientation = 0U;
        const auto uat_air = step_player_upper_attack_tick(synth_p2, 0U, 2U, 1U, up_air, sec_pos, 0U, 0U, 0x00U, kPlayerUpperAttackTickHandler, vm_hold);
        if (!uat_f || uat_f->upper_handler_7a != kPlayerUpperFireHandler || uat_f->field_96 != 0U ||
            !uat_fg || uat_fg->upper_handler_7a != kPlayerUpperGrenadeHandler ||
            !uat_fgc || uat_fgc->upper_handler_7a != kPlayerUpperAltPostureHandler ||
            !uat_gnd || !uat_gnd->sets_slot_mask_bit1 ||
            !uat_air || uat_air->sets_slot_mask_bit1) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Upper special fire entry & tick (0x0953EE..0x0954E5)
        auto usf_pre = up_ud; usf_pre.latched_99 = 0xFFU; usf_pre.gate_9a = 0xFFU;
        const auto usf_hz = enter_player_upper_special_fire(synth_p1, up_in, 0U);
        const auto usf_up = enter_player_upper_special_fire(synth_p1, up_up, 0U);
        const auto usf_dn = enter_player_upper_special_fire(synth_p1, usf_pre, 0U);
        if (!usf_hz || usf_hz->field_90 != 0U || usf_hz->selected_table != 0x092114U ||
            usf_hz->upper_handler_7a != kPlayerUpperSpecialFireTickHandler ||
            !usf_up || usf_up->field_90 != 1U || usf_up->selected_table != 0x092124U ||
            !usf_dn || usf_dn->field_90 != 0xFFU || usf_dn->selected_table != 0x092134U ||
            usf_dn->latched_99 != 0xAFU || usf_dn->gate_9a != 0xAFU) {
            return stage_failure(__FILE__, __LINE__);
        }
        const auto usft_0   = step_player_upper_special_fire_tick(synth_p1, synth_p2, 0U, 2U, 0U, 0U, in_fg, sec_pos, 0U, 0U, 0x40U, kPlayerUpperSpecialFireTickHandler, vm_hold);
        const auto usft_grn = step_player_upper_special_fire_tick(synth_p1, synth_p2, 1U, 2U, 0U, 0U, in_fg, sec_pos, 0U, 0U, 0x40U, kPlayerUpperSpecialFireTickHandler, vm_hold);
        const auto usft_fir = step_player_upper_special_fire_tick(synth_p1, synth_p2, 1U, 2U, 0U, 0U, in_f, sec_pos, 0U, 0U, 0x40U, kPlayerUpperSpecialFireTickHandler, vm_hold);
        const auto usft_up  = step_player_upper_special_fire_tick(synth_p1, synth_p2, 1U, 2U, 0U, 0U, up_up, sec_pos, 0U, 0U, 0x40U, kPlayerUpperSpecialFireTickHandler, vm_hold);
        const auto usft_dn  = step_player_upper_special_fire_tick(synth_p1, synth_p2, 1U, 2U, 1U, 0U, up_dn, sec_pos, 0U, 0U, 0x40U, kPlayerUpperSpecialFireTickHandler, vm_hold);
        const auto usft_hz  = step_player_upper_special_fire_tick(synth_p1, synth_p2, 1U, 2U, 0xFFU, 0U, up_in, sec_pos, 0U, 0U, 0x40U, kPlayerUpperSpecialFireTickHandler, vm_done);
        if (!usft_0 || usft_0->target_address != kPlayerUpperSpecialFireTickHandler || usft_0->primary_track_reinit ||
            !usft_grn || usft_grn->target_address != kPlayerUpperGrenadeHandler || (usft_grn->latched_99 & 0x40U) != 0U || usft_grn->secondary_step ||
            !usft_fir || usft_fir->target_address != kPlayerUpperFireHandler || (usft_fir->latched_99 & 0x10U) != 0U ||
            !usft_up || usft_up->field_90 != 1U || !usft_up->primary_reinit_table || *usft_up->primary_reinit_table != 0x092124U ||
            usft_up->primary_track_reinit->script_address != 0x002EB0D0U ||
            !usft_dn || usft_dn->field_90 != 0xFFU || *usft_dn->primary_reinit_table != 0x092134U ||
            !usft_hz || usft_hz->field_90 != 0U || *usft_hz->primary_reinit_table != 0x092114U ||
            usft_hz->target_address != kPlayerUpperAltPostureHandler) {
            return stage_failure(__FILE__, __LINE__);
        }
    }

    // Test player transform and upper weapon-fire / laser / HMG / sweep state machines (Slice E)
    {
        std::vector<std::uint8_t> synth_p1(0x096000U, 0U);
        const auto put_p1_32 = [&](std::size_t off, std::uint32_t value) {
            synth_p1[off] = static_cast<std::uint8_t>(value >> 24U);
            synth_p1[off + 1U] = static_cast<std::uint8_t>(value >> 16U);
            synth_p1[off + 2U] = static_cast<std::uint8_t>(value >> 8U);
            synth_p1[off + 3U] = static_cast<std::uint8_t>(value);
        };
        put_p1_32(0x0920F4U, 0x002EC000U); // transform enter
        put_p1_32(0x092104U, 0x002EC010U); // transform exit
        put_p1_32(0x091ED4U, 0x002EC020U); // HMG horiz
        put_p1_32(0x091EE4U, 0x002EC030U); // HMG up
        put_p1_32(0x091EF4U, 0x002EC040U); // HMG down
        put_p1_32(0x091F04U, 0x002EC050U); // HMG sweep horiz->up
        put_p1_32(0x091F14U, 0x002EC060U); // HMG sweep horiz->down
        put_p1_32(0x091F24U, 0x002EC070U); // HMG sweep up->horiz
        put_p1_32(0x091F34U, 0x002EC080U); // HMG sweep down->horiz
        put_p1_32(0x091F54U, 0x002EC090U); // Laser horiz
        put_p1_32(0x091F64U, 0x002EC0A0U); // Laser up
        put_p1_32(0x091F74U, 0x002EC0B0U); // Laser down
        for (std::size_t i = 0U; i < 9U; ++i) {
            const std::size_t tbl = 0x092200U + i * 0x10U;
            put_p1_32(0x0954E6U + i * 4U, static_cast<std::uint32_t>(tbl));
            put_p1_32(tbl, 0x002EC100U + static_cast<std::uint32_t>(i * 0x10U));
        }

        std::vector<std::uint8_t> synth_p2(0x100100U, 0U);
        synth_p2[0x100020U] = 0x00U; synth_p2[0x100021U] = 0x04U; // hold
        synth_p2[0x100030U] = 0x00U; synth_p2[0x100031U] = 0x01U; synth_p2[0x100032U] = 0x28U; // carry
        PlayerAnimationVmState vm_hold{}; vm_hold.track.script_address = 0x00200020U; vm_hold.track.speed = 0x0100U;
        PlayerAnimationVmState vm_done{}; vm_done.track.script_address = 0x00200030U; vm_done.track.speed = 0x0100U;

        // Transform entry & tick
        const auto tr_en = enter_player_transform(synth_p1, kPlayerTransformEnterHandler, 0x20U, 0U);
        const auto tr_ex = enter_player_transform(synth_p1, kPlayerTransformExitHandler, 0x00U, 0U);
        if (!tr_en || tr_en->selected_table != 0x0920F4U || tr_en->track.script_address != 0x002EC000U ||
            tr_en->timer_82 != 0x005AU || tr_en->flags_98 != 0x24U || tr_en->field_60 != 0U ||
            tr_en->handler != kPlayerTransformTickHandler ||
            !tr_ex || tr_ex->selected_table != 0x092104U || tr_ex->flags_98 != 0x04U ||
            enter_player_transform(synth_p1, 0x093740U, 0U, 0U)) {
            return stage_failure(__FILE__, __LINE__);
        }
        const auto tf_gp = step_player_transform_frame(
            synth_p2, {0x40U, 0U, 0U, 0x00080000U, 0U, std::nullopt, 0xFFU, 0U}, vm_hold);
        const auto tf_gn = step_player_transform_frame(
            synth_p2, {0x40U, 0U, 0U, 0xFFF80000U, 0U, std::nullopt, 0xFFU, 0U}, vm_done);
        const auto tf_ab = step_player_transform_frame(
            synth_p2, {0x00U, 0x00200000U, 0x00000000U, 0U, 0x40U, 0x00123456U, 0x02U, 0U}, vm_done);
        if (!tf_gp || !tf_gp->grounded_branch || tf_gp->field_60 != 0x00070000U ||
            tf_gp->next_handler != kPlayerTransformTickHandler ||
            !tf_gn || tf_gn->field_60 != 0xFFF90000U || tf_gn->field_92_written ||
            tf_gn->next_handler != kPlayerIdleEntryHandler ||
            !tf_ab || tf_ab->grounded_branch || tf_ab->field_34 != 0xFFFF5000U ||
            tf_ab->field_30 != 0x001F0000U || tf_ab->field_60 != 0x00123456U ||
            !tf_ab->field_92_written || tf_ab->field_92 != 1U ||
            tf_ab->next_handler != kPlayerIdleEntryHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Upper weapon fire dispatch (0x09550A + 0x0954E6..0x095509)
        const PlayerSecondaryPositions sec_pos{0x0100U, 0x0080U, 0x0100U, 0x0080U};
        const PlayerInputFilter up_in{0x00000000U, 0U, 0U, 0U, 0xFFU, 0x40U, 0U, 0U, 0U, 0xFFU};
        auto up_up  = up_in; up_up.raw_input  = 0x00010001U;
        auto up_dn  = up_in; up_dn.raw_input  = 0x00020002U;
        auto up_grn = up_in; up_grn.raw_input = 0x00400040U;
        auto up_f1  = up_in; up_f1.latched_99 = 0x10U;
        if (enter_player_upper_weapon_fire(synth_p1, 3U, up_in, 0U, 0U, 0U)->target_address != kPlayerUpperHmgFireEntryHandler ||
            enter_player_upper_weapon_fire(synth_p1, 4U, up_in, 0U, 0U, 0U)->target_address != kPlayerUpperLaserFireEntryHandler ||
            enter_player_upper_weapon_fire(synth_p1, 5U, up_in, 0U, 0U, 0U)) {
            return stage_failure(__FILE__, __LINE__);
        }
        auto up_in_l = up_in; up_in_l.latched_99 = 0xFFU;
        for (std::uint8_t w = 0U; w < 3U; ++w) {
            const auto r_h = enter_player_upper_weapon_fire(synth_p1, w, up_in_l, 0x01U, 0x01U, 0U);
            const auto r_u = enter_player_upper_weapon_fire(synth_p1, w, up_up, 0x00U, 0x01U, 0U);
            const auto r_d = enter_player_upper_weapon_fire(synth_p1, w, up_dn, 0x00U, 0x01U, 0U);
            if (!r_h || r_h->field_90 != 0x00U || r_h->field_74 != 0x00U ||
                *r_h->selected_table != 0x092200U + w * 0x10U ||
                r_h->latched_99 != 0xAFU || r_h->gate_9a != 0xAFU ||
                !r_u || r_u->field_90 != 0x01U || *r_u->selected_table != 0x092230U + w * 0x10U ||
                !r_d || r_d->field_90 != 0xFFU || *r_d->selected_table != 0x092260U + w * 0x10U) {
                return stage_failure(__FILE__, __LINE__);
            }
        }

        // Laser entry & tick (0x095576..0x09560F)
        auto in_mel = up_in; in_mel.flags_98 = 0x01U; in_mel.latched_99 = 0x1FU; in_mel.gate_9a = 0x1FU;
        auto up_ud = up_in; up_ud.raw_input = 0x00030003U; up_ud.latched_99 = 0x1FU; up_ud.gate_9a = 0x1FU;
        const auto ls_m = enter_player_upper_laser_fire(synth_p1, in_mel, 0x07U, 0x01U, 0x02U, 0U);
        const auto ls_h = enter_player_upper_laser_fire(synth_p1, up_in, 0U, 0U, 1U, 0U);
        const auto ls_u = enter_player_upper_laser_fire(synth_p1, up_up, 0U, 0U, 1U, 0U);
        const auto ls_d = enter_player_upper_laser_fire(synth_p1, up_ud, 0U, 0U, 1U, 0U);
        if (!ls_m || ls_m->target_address != kPlayerUpperMeleeEntryHandler || ls_m->latched_99 != 0x0FU ||
            !ls_h || ls_h->target_address != kPlayerUpperLaserImmediateStepAddress || *ls_h->selected_table != 0x091F54U ||
            !ls_u || ls_u->field_90 != 1U || *ls_u->selected_table != 0x091F64U ||
            !ls_d || ls_d->field_90 != 0xFFU || *ls_d->selected_table != 0x091F74U || ls_d->latched_99 != 0x0FU) {
            return stage_failure(__FILE__, __LINE__);
        }
        const auto lt_g = step_player_upper_laser_fire_tick(synth_p2, 0U, up_grn, sec_pos, 0U, 0U, 0x40U, kPlayerUpperLaserFireTickHandler, vm_hold);
        const auto lt_0 = step_player_upper_laser_fire_tick(synth_p2, 0U, up_f1, sec_pos, 0U, 0U, 0x40U, kPlayerUpperLaserFireTickHandler, vm_hold);
        const auto lt_1 = step_player_upper_laser_fire_tick(synth_p2, 1U, up_f1, sec_pos, 0U, 0U, 0x40U, kPlayerUpperLaserFireTickHandler, vm_hold);
        const auto lt_c = step_player_upper_laser_fire_tick(synth_p2, 1U, up_in, sec_pos, 0U, 0U, 0x40U, kPlayerUpperLaserFireTickHandler, vm_done);
        if (!lt_g || lt_g->target_address != kPlayerUpperGrenadeHandler || lt_g->secondary_step ||
            !lt_0 || lt_0->target_address != kPlayerUpperLaserFireTickHandler || !lt_0->secondary_step ||
            !lt_1 || lt_1->target_address != kPlayerUpperLaserFireEntryHandler || (lt_1->latched_99 & 0x10U) != 0U ||
            !lt_c || lt_c->target_address != kPlayerUpperAltPostureHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        // HMG entry & tick + sweep entry & tick (0x095610..0x09583B)
        if (enter_player_upper_hmg_fire(synth_p1, in_mel, 0U, 0U, 0U, 0U)->target_address != kPlayerUpperMeleeEntryHandler ||
            enter_player_upper_hmg_fire(synth_p1, up_up, 0U, 0x00U, 0U, 0U)->target_address != kPlayerUpperHmgSweepHorizToUpEntry ||
            enter_player_upper_hmg_fire(synth_p1, up_up, 0U, 0xFFU, 0U, 0U)->target_address != kPlayerUpperHmgSweepDownToHorizEntry ||
            *enter_player_upper_hmg_fire(synth_p1, up_up, 0U, 0x01U, 0U, 0U)->selected_table != 0x091EE4U ||
            enter_player_upper_hmg_fire(synth_p1, up_dn, 0U, 0x00U, 0U, 0U)->target_address != kPlayerUpperHmgSweepHorizToDownEntry ||
            enter_player_upper_hmg_fire(synth_p1, up_dn, 0U, 0x01U, 0U, 0U)->target_address != kPlayerUpperHmgSweepUpToHorizEntry ||
            *enter_player_upper_hmg_fire(synth_p1, up_dn, 0U, 0xFFU, 0U, 0U)->selected_table != 0x091EF4U ||
            enter_player_upper_hmg_fire(synth_p1, up_in, 0U, 0x01U, 0U, 0U)->target_address != kPlayerUpperHmgSweepUpToHorizEntry ||
            enter_player_upper_hmg_fire(synth_p1, up_in, 0U, 0xFFU, 0U, 0U)->target_address != kPlayerUpperHmgSweepDownToHorizEntry ||
            *enter_player_upper_hmg_fire(synth_p1, up_in, 0U, 0x00U, 0U, 0U)->selected_table != 0x091ED4U) {
            return stage_failure(__FILE__, __LINE__);
        }
        const auto ht_sw = step_player_upper_hmg_fire_tick(synth_p2, 0U, 0U, up_up, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgFireTickHandler, vm_hold);
        const auto ht_g  = step_player_upper_hmg_fire_tick(synth_p2, 1U, 0U, up_grn, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgFireTickHandler, vm_hold);
        const auto ht_rf = step_player_upper_hmg_fire_tick(synth_p2, 1U, 0U, up_f1, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgFireTickHandler, vm_hold);
        const auto ht_cf = step_player_upper_hmg_fire_tick(synth_p2, 0U, 0U, up_f1, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgFireTickHandler, vm_done);
        const auto ht_c0 = step_player_upper_hmg_fire_tick(synth_p2, 0U, 0U, up_in, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgFireTickHandler, vm_done);
        if (!ht_sw || ht_sw->target_address != kPlayerUpperHmgSweepHorizToUpEntry ||
            !ht_g || ht_g->target_address != kPlayerUpperGrenadeHandler ||
            !ht_rf || ht_rf->target_address != kPlayerUpperHmgFireEntryHandler || (ht_rf->latched_99 & 0x10U) != 0U ||
            !ht_cf || ht_cf->target_address != kPlayerUpperHmgFireEntryHandler || (ht_cf->latched_99 & 0x10U) != 0U ||
            !ht_c0 || ht_c0->target_address != kPlayerUpperAltPostureHandler) {
            return stage_failure(__FILE__, __LINE__);
        }

        const auto sw0 = enter_player_upper_hmg_sweep(synth_p1, kPlayerUpperHmgSweepHorizToDownEntry, 0xFFU, 0xFFU, 0U);
        const auto sw1 = enter_player_upper_hmg_sweep(synth_p1, kPlayerUpperHmgSweepHorizToUpEntry, 0U, 0U, 0U);
        const auto sw2 = enter_player_upper_hmg_sweep(synth_p1, kPlayerUpperHmgSweepUpToHorizEntry, 0U, 0U, 0U);
        const auto sw3 = enter_player_upper_hmg_sweep(synth_p1, kPlayerUpperHmgSweepDownToHorizEntry, 0U, 0U, 0U);
        if (!sw0 || sw0->field_90 != 0xFFU || sw0->selected_table != 0x091F14U || sw0->latched_99 != 0xEFU ||
            !sw1 || sw1->field_90 != 0x01U || sw1->selected_table != 0x091F04U ||
            !sw2 || sw2->field_90 != 0x00U || sw2->selected_table != 0x091F24U ||
            !sw3 || sw3->field_90 != 0x00U || sw3->selected_table != 0x091F34U ||
            enter_player_upper_hmg_sweep(synth_p1, 0x095720U, 0U, 0U, 0U)) {
            return stage_failure(__FILE__, __LINE__);
        }
        auto up_up_f = up_up; up_up_f.latched_99 = 0x10U;
        auto up_dn_f = up_dn; up_dn_f.latched_99 = 0x10U;
        if (step_player_upper_hmg_sweep_tick(synth_p2, 0U, up_grn, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgSweepTickHandler, vm_hold)->target_address != kPlayerUpperGrenadeHandler ||
            step_player_upper_hmg_sweep_tick(synth_p2, 0U, up_in, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgSweepTickHandler, vm_hold)->target_address != kPlayerUpperHmgSweepTickHandler ||
            step_player_upper_hmg_sweep_tick(synth_p2, 0U, up_in, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgSweepTickHandler, vm_done)->target_address != kPlayerUpperAltPostureHandler ||
            step_player_upper_hmg_sweep_tick(synth_p2, 0x00U, up_up_f, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgSweepTickHandler, vm_done)->target_address != kPlayerUpperHmgSweepHorizToUpEntry ||
            step_player_upper_hmg_sweep_tick(synth_p2, 0xFFU, up_up_f, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgSweepTickHandler, vm_done)->target_address != kPlayerUpperHmgSweepDownToHorizEntry ||
            step_player_upper_hmg_sweep_tick(synth_p2, 0x01U, up_up_f, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgSweepTickHandler, vm_done)->target_address != kPlayerUpperWeaponFireHandler ||
            step_player_upper_hmg_sweep_tick(synth_p2, 0x00U, up_dn_f, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgSweepTickHandler, vm_done)->target_address != kPlayerUpperHmgSweepHorizToDownEntry ||
            step_player_upper_hmg_sweep_tick(synth_p2, 0x01U, up_dn_f, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgSweepTickHandler, vm_done)->target_address != kPlayerUpperHmgSweepUpToHorizEntry ||
            step_player_upper_hmg_sweep_tick(synth_p2, 0xFFU, up_dn_f, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgSweepTickHandler, vm_done)->target_address != kPlayerUpperWeaponFireHandler ||
            step_player_upper_hmg_sweep_tick(synth_p2, 0x01U, up_f1, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgSweepTickHandler, vm_done)->target_address != kPlayerUpperHmgSweepUpToHorizEntry ||
            step_player_upper_hmg_sweep_tick(synth_p2, 0xFFU, up_f1, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgSweepTickHandler, vm_done)->target_address != kPlayerUpperHmgSweepDownToHorizEntry ||
            step_player_upper_hmg_sweep_tick(synth_p2, 0x00U, up_f1, sec_pos, 0U, 0U, 0x40U, kPlayerUpperHmgSweepTickHandler, vm_done)->target_address != kPlayerUpperWeaponFireHandler) {
            return stage_failure(__FILE__, __LINE__);
        }
    }
    return EXIT_SUCCESS;
}
