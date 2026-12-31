// P1 MVS HOW TO PLAY. Included by stage_data.cpp to share the cartridge's
// actor, camera, FIX and scripted input helpers without exporting a second API.
namespace {
bool is_tutorial_actor(std::uint32_t pc) {
    switch (pc) {
    case 0xC537A: case 0xC5382: case 0xC5418: case 0xC5480:
    case 0xC54A4: case 0xC54C6: case 0xC54E8: case 0xC550A: case 0xC553E:
    case 0xC554C: case 0xC558C: case 0xC55CC: case 0xC560C: case 0xC568E:
    case 0xC56EE: case 0xC5718: case 0xC5774: case 0xC5780:
    case 0x87BE8: case 0x87C6E: case 0x87CA4:
    case 0x87D34: case 0x87D54: case 0x87D92: case 0x88394: case 0x883BA:
    case 0x87DB6: case 0x87DDE: case 0x88496: case 0x8854E: case 0x88576:
    case 0x6BB42: case 0x6BB74: case 0x885EE: case 0x88802: case 0x88A76:
    case 0x88B2A: case 0x88BF2: case 0x88C22: case 0xD2EFC: case 0xD2DCE:
    case 0x88198: case 0x897A2: case 0x89814: case 0x898F0: case 0x89934:
    case 0x8A21A: case 0x8A25C: case 0xC5828: case 0xC5874:
    case 0x8A374: case 0x8A418:
        return true;
    default: return false;
    }
}

bool spawn_instruction_tank(CartridgeRam& r, std::uint32_t parent) {
    // $0C51FC
    const auto tank = allocate_object_in_work_ram(r, 0, 0, 0x87BE8, parent);
    if (!tank || !tank->carry) return false;
    ram_write_u16(r, tank->a0 + 0x6C, 0xFFFF);
    ram_write_u32(r, tank->a0 + 0x28, 0xA00000);
    ram_write_u32(r, tank->a0 + 0x2C, 0x1FF0000);
    return true;
}

bool setup_tutorial(CartridgeRam& r, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
                    std::uint32_t a, FrameList<LspcRegisterWrite>& writes) {
    // $0C528C. This scene has a fixed camera and a single player, no event stream.
    auto& b = r.bytes;
    if (!replace_root_object_handler_in_work_ram(r, 0x101494, 0x92C12).valid) return false;
    ram_write_u32(r, 0x101500, 0);
    b[0xC312] = 0xFF;
    b[0xC35D] = b[0xC35E] = 0;
    if (!free_object_descendants_in_work_ram(r, a).valid) return false;
    reset_players_09283e(r);
    reset_player_input_latches_in_work_ram(r);
    reset_irq_handlers_to_nop_in_work_ram(r);
    reset_frame_counters_in_work_ram(r);
    free_pinned_palette_slots_in_work_ram(r);
    if (!init_fix_static_palettes_in_work_ram(r, p1).valid ||
        !load_static_palette_table_in_work_ram(r, p1, 0x7902E)) return false;
    if (!reset_scene_sprites_in_work_ram(r, p1.subspan(0xC4732), writes) || !start_scene_camera(r, p1, p2, 0xC47B4, writes)) return false;
    ram_write_u32(r, 0x10C360, 0);
    ram_write_u32(r, 0x10C328, 0xC4724);
    b[0xC32C] = 0;
    init_combat_system_in_work_ram(r);
    if (!reset_combat_counters_in_work_ram(r)) return false;
    clear_all_ladder_tables_in_work_ram(r);
    ram_write_u32(r, 0x10C314, 0x8ED2C);
    ram_write_u32(r, 0x10C318, 0x8ED2C);
    reset_player_loadouts_092980(r);
    start_palette_rgb_fade_in_work_ram(r, 0, 0, 0, 1);
    if (!spawn_instruction_tank(r, a)) return false;
    set_player_input_override_in_work_ram(r, 0, 0xC5280);
    b[0xC312] = 0;
    return true;
}

bool run_tutorial_actor(CartridgeRam& r, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
                        std::uint32_t a, std::uint32_t pc, const NativeActorHost& host, NativeActorDispatchResult& out) {
    if (p1.size() != 0x100000 || p2.size() != 0x200000) return false;
    auto& b = r.bytes;
    const auto byte = [&](unsigned off) -> std::uint8_t& { return b[a - 0x100000 + off]; };
    const auto set = [&](std::uint32_t next) { ram_write_u32(r, a, next); };
    const auto parent = ram_read_u32(r, a + 12);
    if (parent < 0x1010A4 || parent > 0x105900 || (parent & 1)) return false;
    const auto palette = [&](std::uint16_t id, std::uint8_t flags = 0) {
        const auto slot = allocate_actor_palette_slot_in_work_ram(r, a, id, flags);
        return slot.valid && !slot.trapped;
    };
    const auto anim = [&](std::uint32_t script) { init_actor_animation_in_work_ram(r, a, script, 0x100); };
    const auto draw = [&]() {
        return refresh_motion_in_work_ram(r, a + 0x28) &&
               tick_actor_animation_in_work_ram(r, p1, p2, a, host.bios_d00046).ok;
    };
    const auto attack = [&](std::uint32_t box) -> std::optional<unsigned> {
        const auto hit = dispatch_combat_actor_attack_in_work_ram(r, p1, p2, a, box);
        if (!hit.valid || hit.trapped || hit.debug_corner_plan ||
            !apply_combat_score_handoffs_in_work_ram(r, p1, hit)) return std::nullopt;
        return hit.max_hit_class_d0;
    };
    const auto despawn = [&]() {
        const auto plan = plan_object_despawn_self_and_yield(r, a);
        out.resume_actor_a6 = plan.unlink.final_actor_a6;
        return plan.unlink.valid;
    };
    const auto release = [&](std::uint8_t reason) {
        if (ram_read_u16(r, 0x10E882) == static_cast<std::uint16_t>(a)) {
            ram_write_u16(r, 0x10E882, 0);
            b[0xE89E] = 2;
            b[0xE89F] = reason;
            if (byte(0x58)) b[0xE8A0] = byte(0x58);
        }
    };
    const auto finish = [&]() {
        enqueue_sound_cmd_05(r);
        enqueue_sound_cmd_06(r);
        b[parent - 0x100000 + 0x5E] = 0xFF;
        return despawn();
    };
    switch (pc) {
    case 0xC537A:
        set(0xC5382);
        return true;
    case 0xC5382:
        if (!setup_tutorial(r, p1, p2, a, out.lspc_writes)) return false;
        enqueue_sound_cmd_06(r);
        if (request_sound(r, 0x2E, host.bios_d00046) == SoundRequestResult::invalid_index) return false;
        byte(0x70) = 1;
        byte(0x71) = b[0xE7F6] = b[0xE7F7] = 0;
        ram_write_u32(r, a + 0x6C, 0xC4866);
        for (const auto child : {0xC56EEU, 0xC554CU, 0xC558CU, 0xC55CCU, 0xC560CU, 0xC5774U}) {
            const auto slot = allocate_object_in_work_ram(r, 0, 0, child, a);
            if (!slot || !slot->carry) return false;
        }
        set(0xC5418);
        [[fallthrough]];
    case 0xC5418: {
        // $08FC86 reads the real player's button edges before the scripted input is latched.
        if ((b[0xFDB6] && (b[0x651F] & 0xF0)) || (b[0xFDB7] && (b[0x6525] & 0xF0))) return finish();
        // $0C5224: duration, message, held pad, newly pressed buttons.
        b[0xE7F7] = 0;
        if (byte(0x70) == 0xFF) {
            start_palette_rgb_fade_in_work_ram(r, -31, -31, -31, 16);
            enqueue_sound_cmd_0a_or_0b(r, false, 0x80);
            byte(0x70) = 19; // $0C5480 decrements on entry
            set(0xC5480);
            return true;
        }
        if (--byte(0x70) == 0) {
            const auto cursor = ram_read_u32(r, a + 0x6C);
            if (cursor < 0xC4866 || cursor > 0xC4952 || ((cursor - 0xC4866) & 3)) return false;
            if (cursor == 0xC4952 && p1[cursor] != 0xFF) return false;
            byte(0x70) = p1[cursor];
            if (byte(0x70) == 0xFF) {
                byte(0x71) = b[0xE7F6] = 0;
            } else {
                byte(0x71) = p1[cursor+1];
                b[0xE7F6] = p1[cursor+2];
                b[0xE7F7] = p1[cursor+3];
                ram_write_u32(r, a + 0x6C, cursor + 4);
            }
        }
        if (!latch_player_inputs_in_work_ram(r) || !tick_combat_system_frame_in_work_ram(r).valid ||
            !tick_player_hud_state_in_work_ram(r, p1) || !tick_all_dynamic_terrain_slots_in_work_ram(r) ||
            !run_mission_checkpoint_tick_in_work_ram(r, p1, p2) || !count_actor_categories_in_work_ram(r, a)) return false;
        clear_ladder_write_buffer_in_work_ram(r);
        return true;
    }
    case 0xC5480: return --byte(0x70) != 0 || finish();

    // $0C54A4..$0C56EC: button legends are separate sprites attached to the moving keys.
    case 0xC54A4: case 0xC54C6: case 0xC54E8: case 0xC550A:
        if (!palette(rom_read_be_u16(p1, pc + 2)) ||
            !init_actor_motion_node_integer_in_work_ram(r, a, 0, 0, parent + 0x28).valid ||
            !refresh_motion_in_work_ram(r, a + 0x28) || !select_actor_front_lspc_layer_in_work_ram(r, a)) return false;
        anim(rom_read_be_u32(p1, pc + 16));
        set(0xC553E);
        [[fallthrough]];
    case 0xC553E: return draw();
    case 0xC554C: case 0xC558C: case 0xC55CC: case 0xC560C: {
        if (pc == 0xC560C) {
            const auto block = plan_fix_draw_tile_block(0x73D7, 0x8C60, 4, 4);
            if (block.trapped) return false;
            for (const auto& cell : block.writes) {
                out.lspc_writes.push_back({0x3C0000, cell.vram_address});
                out.lspc_writes.push_back({0x3C0002, cell.tile_word});
            }
            out.lspc_writes.push_back({0x3C0000, 0x8200});
            pc = 0xC5622;
        }
        if (!palette(rom_read_be_u16(p1, pc + 2))) return false;
        ram_write_u32(r, a + 0x28, static_cast<std::uint32_t>(rom_read_be_u16(p1, pc + 16)) << 16);
        const auto legend = allocate_object_in_work_ram(r, 0x1D, 0, rom_read_be_u32(p1, pc + 22), a);
        if (!legend || !legend->carry || !spawn_child_inherit_and_offset_motion_in_work_ram(r, a, legend->a0, 0, 0).valid ||
            !select_actor_front_lspc_layer_in_work_ram(r, a)) return false;
        byte(0x72) = p1[pc + 0x39];
        ram_write_u32(r, a + 0x2C, 0x12B0000);
        byte(0x71) = 0;
        anim(0xC45E0);
        set(0xC568E);
        [[fallthrough]];
    }
    case 0xC568E:
        if (b[0xE7F7] & byte(0x72)) {
            byte(0x71) = 0xFF;
            anim(0xC45EA);
        } else if (!(b[0xE7F6] & byte(0x72)) && byte(0x71) == 0xFF) {
            byte(0x71) = 0;
            anim(0xC4608);
        }
        return draw();
    case 0xC56EE:
        if (!select_actor_front_lspc_layer_in_work_ram(r, a) || !palette(0x2B1)) return false;
        ram_write_u32(r, a + 0x28, 0x400000);
        ram_write_u32(r, a + 0x2C, 0x12B0000);
        set(0xC5718);
        [[fallthrough]];
    case 0xC5718:
        anim(rom_read_be_u32(p1, 0xC46E4 + 4 * (b[0xE7F6] & 15)));
        return draw();
    case 0xC5774:
        byte(0x71) = 0;
        set(0xC5780);
        [[fallthrough]];
    case 0xC5780: {
        const auto id = b[parent - 0x100000 + 0x71];
        if (byte(0x71) == id) return true;
        if (id >= 18 || b[0] != 1) return false;
        byte(0x71) = id;
        const auto addr = rom_read_be_u32(p1, 0xC4D12 + id * 4U);
        // $078FEA keeps the printer state at $106546; the message ends at its zero byte.
        if (addr >= p1.size() ||
            !init_fix_printf_context_in_work_ram(r, kFixPrintfDefaultContextAddress, 0x70A6, 0x84B, addr, 0xC57CA, 0)) return false;
        if (p1[addr] == 0xFF) {
            if (addr + 2 >= p1.size()) return false;
            const auto command = p1[addr + 1] & 3U;
            if (command >= 3 || p1[addr + 2] != 0) return false;   // $0C57EC would print on
            ram_write_u32(r, kFixPrintfDefaultContextAddress + 6, addr + 2);
            switch (rom_read_be_u32(p1, 0xC57BE + 4U * command)) {
            case 0xC5800: return emit_fix_rect_writes(0x70A5, 0x840, 31, 6, out.lspc_writes);
            case 0xC5816: {
                const auto round = allocate_object_in_work_ram(r, 0, 0, 0xC5828, a);
                return round && round->carry;
            }
            case 0xC51FC: return spawn_instruction_tank(r, a);
            }
            return false;
        }
        const auto text = plan_fix_draw_japanese_string(p1, 0x70A6, 0x84B, p1.subspan(addr));
        if (!text || !text->valid || text->trapped) return false;
        if (text->end_offset != 0) {
            ram_write_u16(r, kFixPrintfDefaultContextAddress, text->next_vram_d0);
            ram_write_u16(r, kFixPrintfDefaultContextAddress + 2, text->final_line_start_d3);
            ram_write_u16(r, kFixPrintfDefaultContextAddress + 4, text->final_attr_d1);
            ram_write_u32(r, kFixPrintfDefaultContextAddress + 6, addr + static_cast<std::uint32_t>(text->end_offset));
        }
        for (const auto& cell : text->writes) {
            out.lspc_writes.push_back({0x3C0000, cell.vram_address});
            out.lspc_writes.push_back({0x3C0002, cell.tile_word});
        }
        out.lspc_writes.push_back({0x3C0000, 0x8200});
        return true;
    }
    case 0x6BB42:
        if (!init_actor_motion_node_integer_in_work_ram(r, a, ram_read_u16(r, a + 0x6C),
                ram_read_u16(r, a + 0x6E), parent + 0x28).valid ||
            !refresh_motion_in_work_ram(r, a + 0x28) || !palette(0x3B0)) return false;
        anim(0x6B9EC);
        set(0x6BB74);
        [[fallthrough]];
    case 0x6BB74:
        ram_write_u16(r, a + 0x1E, ram_read_u16(r, parent + 0x1E) - 3);
        if (!draw()) return false;
        return (ram_read_u16(r, 0x10E882) == static_cast<std::uint16_t>(parent) &&
                b[0xE89E] && ram_read_u32(r, parent) != 0x214A) || despawn();
    case 0x88B2A: {
        request_sound(r, 0x1034, host.bios_d00046);
        if (!attack(0x88A28)) return false;
        byte(0x58) = 7;
        release(0);
        const auto flash = allocate_object_in_work_ram(r, 0x1D, 0, 0xD360C, 0x1013EC);
        if (!flash || !flash->carry) return false;
        ram_write_u16(r, flash->a0 + 0x6C, 1);
        b[flash->a0 - 0x100000 + 0x6E] = 0;
        // $088B5C..$088BCB: four calls to $0D2F2A with immediate velocities and chain lengths.
        for (unsigned i = 0; i < 4; ++i) {
            const auto part = allocate_object_in_work_ram(r, 0x2C, 0, 0xD2EFC, 0x1013EC);
            if (!part || !initialize_child_motion_in_work_ram(r, a, part->a0, 0, 0)) return false;
            const auto params = 0x88B64 + 28 * i;
            ram_write_u32(r, part->a0 + 0x30, rom_read_be_u32(p1, params));
            ram_write_u32(r, part->a0 + 0x34, rom_read_be_u32(p1, params + 8));
            ram_write_u16(r, part->a0 + 0x4E, rom_read_be_u16(p1, params + 16));
        }
        const auto blast = allocate_object_in_work_ram(r, 0x2C, 0, 0x88BF2, 0x1013EC);
        return blast && initialize_child_motion_in_work_ram(r, a, blast->a0, 0, 16) && despawn();
    }
    case 0x88BF2: case 0xD2EFC:
        if (!palette(pc == 0x88BF2 ? 0x363 : 0x204)) return false;
        ram_write_u16(r, a + 0x64, 0x1001);
        ram_write_u16(r, a + 0x1E, 0x1001);
        anim(pc == 0x88BF2 ? 0x68B0 : 0xD2E12);
        pc = pc == 0x88BF2 ? 0x88C22 : 0xD2DCE;
        set(pc);
        [[fallthrough]];
    case 0x88C22: case 0xD2DCE: {
        if (pc == 0x88C22) {
            ram_write_u32(r, a + 0x30, 0);
            ram_write_u32(r, a + 0x34, 0);
            if (!run_terrain_collision_entry_in_work_ram(r, p1, p2, a)) return false;
        } else if (!refresh_motion_in_work_ram(r, a + 0x28)) return false;
        const auto tick = tick_actor_animation_in_work_ram(r, p1, p2, a, host.bios_d00046);
        return tick.ok && (!tick.carry || despawn());
    }
    case 0xC5828:
        if (!palette(0x379)) return false;
        ram_write_u16(r, a + 0x64, 0xE0EF);
        ram_write_u16(r, a + 0x1E, 0xE0EF);
        ram_write_u32(r, a + 0x28, 0x1400000);
        ram_write_u32(r, a + 0x2C, 0x1800000);
        ram_write_u32(r, a + 0x30, 0xFFF80000);
        ram_write_u32(r, a + 0x34, 0);
        anim(0xC45B2);
        set(0xC5874);
        [[fallthrough]];
    case 0xC5874: {
        if (!advance_motion_in_work_ram(r, a + 0x28)) return false;
        const auto hit = attack(0xC45A2);
        if (!hit) return false;
        if (!*hit) return tick_actor_animation_in_work_ram(r, p1, p2, a, host.bios_d00046).ok;
        const auto spark = allocate_object_in_work_ram(r, 0x2C, 0, 0x507E, a);
        if (!spark || (spark->carry && !spawn_child_inherit_and_offset_motion_in_work_ram(r, a, spark->a0, 0, 0).valid)) return false;
        return despawn();
    }
    case 0x8A21A:
        if (!palette(0x208) || !(b[parent - 0x100000 + 0x13] & 0x40)) return false;
        byte(0x72) = b[parent - 0x100000 + 0x72];
        byte(0x74) = b[parent - 0x100000 + 0x74];
        anim(0x89BCE);
        set(0x8A25C);
        [[fallthrough]];
    case 0x8A25C: {
        if (!refresh_motion_in_work_ram(r, a + 0x28)) return false;
        const auto dx = static_cast<std::int16_t>(ram_read_u16(r, a + 0x30));
        const auto dy = static_cast<std::int16_t>(ram_read_u16(r, a + 0x34));
        auto y = ram_read_u16(r, a + 0x40);
        if (byte(0x1D) != 0xFF) y -= (((byte(0x1D) + 1) * dy) >> 8) - dy;
        ram_write_u16(r, a + 0x3C, ram_read_u16(r, a + 0x3C) + dx - static_cast<std::int8_t>(byte(0x84)));
        ram_write_u16(r, a + 0x40, y + dy - static_cast<std::int8_t>(byte(0x85)));
        const auto tick = tick_actor_animation_in_work_ram(r, p1, p2, a, host.bios_d00046);
        if (!tick.ok) return false;
        if (tick.carry) return despawn();
        byte(0x1D) -= (byte(0x1D) - 255) >> 3;
        return true;
    }
    case 0x897A2: {
        request_sound(r, 0x1084, host.bios_d00046);
        byte(0x13) |= 0x20;
        ram_write_u16(r, a + 0x64, 0xE000);
        ram_write_u16(r, a + 0x1E, 0xE000);
        init_actor_animation_in_work_ram(r, a, 0x88C42, 0);
        const auto v = p2_polar_vector(p2, 0x120000, byte(0x6C));
        if (!v || !palette(0x258)) return false;
        const auto vx = ram_read_u32(r, parent + 0x30);
        const auto slope = static_cast<std::int16_t>(ram_read_u16(r, a + 0x6C)) * 32;
        ram_write_u32(r, a + 0x30, v->d0 + vx + slope);
        ram_write_u32(r, a + 0x34, v->d1 - vx + slope);
        set(0x89814);
        return true;
    }
    case 0x89814: {
        const auto vx = ram_read_u32(r, a + 0x30), vy = ram_read_u32(r, a + 0x34);
        const auto drag = static_cast<std::int32_t>(vx) >> 3;
        ram_write_u32(r, a + 0x30, vx - drag);
        ram_write_u32(r, a + 0x34, vy - (static_cast<std::int32_t>(vy + 0x19EB85) >> 3) + 2 * std::abs(drag));
        byte(0x77) = byte(0x6C) >> 3;
        if (!run_terrain_collision_entry_in_work_ram(r, p1, p2, a)) return false;
        bool impact = (byte(0x13) & 0x40) || (byte(0x14) & 1);
        if (!impact) {
            const auto hit = attack(0x89772);
            if (!hit) return false;
            impact = *hit == 2 || *hit == 3;
            if (!impact && (byte(0x14) & 2)) {
                byte(0x13) |= 2;
                impact = true;
            }
        }
        if (impact) set(0x898F0);
        if (!tick_actor_animation_in_work_ram(r, p1, p2, a, host.bios_d00046).ok) return false;
        const auto angle = ram_read_u16(r, a + 0x6C), speed = ram_read_u16(r, a + 0x26);
        if (byte(0x34) & 0x80) ram_write_u16(r, a + 0x6C, angle - (static_cast<std::int16_t>(angle + 0x4000) >> 2));
        ram_write_u16(r, a + 0x26, speed - (static_cast<std::int16_t>(speed - 0x100) >> 3));
        if (static_cast<std::uint16_t>(ram_read_u16(r, a + 0x3C) + 16) >= 0x160 ||
            static_cast<std::int16_t>(ram_read_u16(r, a + 0x40) - 0x100) < 0) return despawn();
        return true;
    }
    case 0x898F0:
        request_sound(r, 0x10F2, host.bios_d00046);
        if (!attack(0x89782) || !palette(0x378)) return false;
        ram_write_u16(r, a + 0x64, 0x1001);
        ram_write_u16(r, a + 0x1E, 0x1001);
        anim(0x89680);
        set(0x89934);
        [[fallthrough]];
    case 0x89934: {
        if (!refresh_motion_in_work_ram(r, a + 0x28)) return false;
        const auto tick = tick_actor_animation_in_work_ram(r, p1, p2, a, host.bios_d00046);
        return tick.ok && (!tick.carry || despawn());
    }
    case 0x8A374: {
        const auto id = ram_read_u16(r, parent + 0x80);
        if (id >= 4 || !palette(rom_read_be_u16(p1, 0x8A36C + 2 * id)) ||
            !init_actor_motion_node_integer_in_work_ram(r, a, 0, 0, parent + 0x28).valid ||
            !refresh_motion_in_work_ram(r, a + 0x28)) return false;   // 0x002EA6 ends in 0x002EDA
        anim(rom_read_be_u32(p1, 0x8A33C + 4 * id));
        set(0x8A418);
        [[fallthrough]];
    }
    case 0x8A418: {
        const auto angle = b[parent - 0x100000 + 0x72];
        if (angle > 16) return false;
        ram_write_u16(r, a + 0x28, rom_read_be_u16(p1, 0x8A2F8 + angle * 4));
        ram_write_u16(r, a + 0x2C, rom_read_be_u16(p1, 0x8A2FA + angle * 4));
        if (!refresh_motion_in_work_ram(r, a + 0x28)) return false;
        const auto tick = tick_actor_animation_in_work_ram(r, p1, p2, a, host.bios_d00046);
        if (!tick.ok || !tick.carry) return tick.ok;
        b[parent - 0x100000 + 0x5E] = 0xFF;
        return despawn();
    }
    case 0x87BE8: {
        if (ram_read_u32(r, 0x10114C) != 0x8EBF6 || ram_read_u16(r, a + 0x6C) != 0xFFFF || !palette(0x3D3, 1) || !palette(0x39D, 1) || !palette(0x203, 1)) return false;
        ram_write_u16(r, a + 0x64, 0x8810);
        ram_write_u16(r, a + 0x1E, 0x8810);
        ram_write_u16(r, a + 0x82, 0);
        if (!refresh_motion_in_work_ram(r, a + 0x28)) return false;
        const auto watcher = spawn_terrain_parent_watcher_in_work_ram(r, a);
        if (!watcher || !watcher->allocated) return false;
        ram_write_u32(r, a + 0x88, watcher->child_address);
        ram_write_u16(r, a + 0x4E, 0x30);
        byte(0x7A) = 3;
        byte(0x79) = 10;
        const auto gun = allocate_object_in_work_ram(r, 0xE, 0, 0x738F8, a);
        if (!gun || !gun->carry) return false;
        ram_write_u32(r, gun->a0 + 0x6C, a + 0x84);
        set(0x87C6E);
        return true;
    }
    case 0x87C6E: {
        byte(0x12) = byte(0x19);
        ram_write_u32(r, a + 0x8C, 0);
        anim(0x2E05C2);
        ram_write_u32(r, a + 0x60, 0);
        const auto arrow = allocate_object_in_work_ram(r, 0x1D, 0, 0x6BABE, a);
        if (!arrow || !arrow->carry) return false;
        ram_write_u32(r, arrow->a0 + 0x6C, 0x20);
        pc = 0x87CA4;
        set(pc);
        [[fallthrough]];
    }
    case 0x885EE: case 0x88802: case 0x88A76:
    case 0x87CA4: case 0x87D34: case 0x87D54: case 0x87D92: case 0x88394: case 0x883BA:
    case 0x87DB6: case 0x87DDE: case 0x88496: case 0x8854E: case 0x88576: case 0x88198: {
        if (byte(0x72) > 16) return false;
        const auto input = ram_read_u16(r, 0x10E7D6);
        const auto enter = [&](std::uint32_t next) { pc = next; set(next); };
        const auto drive = [&](std::uint32_t speed) { ram_write_u32(r, a + 0x60, speed); };
        const std::uint32_t steered = input & 8 ? 0x2A000U : input & 4 ? 0xFFFD6000U : 0U;
        // $087AEA: the cannon. False when a needed object is missing; `fired` is the original's carry.
        bool fired = false;
        const auto fire = [&]() {
            fired = false;
            if (ram_read_u16(r, a + 0x86) || !b[0xE8A1]) return true;
            const auto mount = ram_read_u32(r, a + 0x6E);
            if (mount > p1.size() - 6 || byte(0x7A) == 4) return false;
            --b[0xE8A1];
            ram_write_u16(r, a + 0x86, 24);
            const auto dx = static_cast<std::int8_t>(p1[mount + 4]), dy = static_cast<std::int8_t>(p1[mount + 5]);
            const auto flash = allocate_object_in_work_ram(r, 0xE, 0, 0x8A21A, a);
            if (!flash || !flash->carry || !initialize_child_motion_in_work_ram(r, a, flash->a0, 0, 0)) return false;
            ram_write_u16(r, flash->a0 + 0x30, dx);
            ram_write_u16(r, flash->a0 + 0x34, dy);
            ram_write_u16(r, flash->a0 + 0x1E, ram_read_u16(r, a + 0x1E));
            const auto shell = allocate_object_in_work_ram(r, 0xE, 0, 0x897A2, a);
            if (!shell || !shell->carry) return false;
            b[shell->a0 - 0x100000 + 0x5B] = byte(0x5B);
            ram_write_u16(r, shell->a0 + 0x6C, ram_read_u16(r, a + 0x82));
            fired = true;
            return place_child_by_terrain_sweep_in_work_ram(r, p1, p2, a, shell->a0, 0xFF, dx, dy).has_value();
        };
        if (pc == 0x87CA4) {
            byte(0x58) = 0;
            ram_write_u16(r, a + 0x7C, 8);
        }
        if (pc == 0x87D34) {
            ram_write_u16(r, a + 0x86, 0);
            const auto rider = allocate_object_in_work_ram(r, 0, 0, 0x8A374, a);
            if (!rider) return false;
            byte(0x5E) = rider->carry ? 0 : 0xFF;
            enter(0x87D54);
        }
        if (pc == 0x87D54 && byte(0x5E)) {
            anim(0x2E06A0);
            enter(0x87D92);
        }
        if (pc == 0x87D54 || pc == 0x87D92) {
            byte(0x7C) = pc == 0x87D54 ? 5 : 15;
            drive(0);
        }
        if (pc == 0x88394) {
            request_sound(r, 0x1092, host.bios_d00046);
            byte(0x78) = byte(0x74);
            anim(0x2E1108);
            enter(0x883BA);
        }
        if (pc == 0x87DB6) {
            if (byte(0x75) >= 7) return false;   // $088320
            ram_write_u32(r, a + 0x8C, 0);
            anim(0x2E2BB2);
            enter(0x87DDE);
        }
        if (pc == 0x8854E) {
            request_sound(r, 0x1091, host.bios_d00046);
            anim(0x2E7F86);
            drive(0);
            enter(0x88576);
        }
        if (pc == 0x885EE) {
            if (ram_read_u16(r, a + 0x4E)) return false;
            request_sound(r, 0x1089, host.bios_d00046);
            request_sound(r, 0x10E9, host.bios_d00046);
            anim(0x2E2BB2);
            ram_write_u32(r, a + 0x8C, 0x88766);
            const auto arrow = allocate_object_in_work_ram(r, 0x1D, 0, 0x6BB42, a);
            if (!arrow || !arrow->carry) return false;
            ram_write_u32(r, arrow->a0 + 0x6C, 0x38);
            ram_write_u16(r, a + 0x86, 0x60);
            enter(0x88802);
        }
        if (pc == 0x87DDE || pc == 0x883BA || pc == 0x88576 || pc == 0x88198) {
            const auto shoot = [&]() {   // $088170
                byte(0x75) = 0;
                byte(0x78) = byte(0x74);
                byte(0x77) = 0xFF;
                anim(0x2E8A32);
                enter(0x88198);
            };
            const auto state = pc;
            if (!(byte(0x13) & 0x40)) {   // $088472: the ground is gone
                anim(byte(0x75) ? 0x2E1108 : 0x2E2BB2);
                enter(0x88496);
            } else {
                if (state == 0x883BA && byte(0x74) != byte(0x78)) {
                    byte(0x78) = byte(0x74);
                    anim(0x2E1108);
                }
                // Driving from rest ($087E40, $087E90, $087E6E, $087EBE) and crouching ($088254) are not translated.
                const bool free = state == 0x883BA || state == 0x88576 || (state == 0x88198 && byte(0x77));
                if ((input & 2) || (!free && (input & 12))) return false;
                drive(state == 0x88576 && !steered ? 1 : free ? steered : 0);
                if ((input & 0x80) && state != 0x88576) {   // $088A38
                    request_sound(r, 0x10E9, host.bios_d00046);
                    ram_write_u32(r, a + 0x8C, 0x88766);
                    anim(0x2E4DA6);
                    release(1);
                    drive(0);
                    enter(0x88A76);
                } else if (input & 0x20) {   // $088456
                    request_sound(r, 0x1090, host.bios_d00046);
                    ram_write_u32(r, a + 0x34, 0);
                    anim(0x2E7A5E);
                    enter(0x88496);
                } else if (input & 0x40) {
                    if (state == 0x883BA) shoot();
                    else if (!fire()) return false;
                    else if (fired && state != 0x88576) shoot();
                }
            }
        }
        if (pc == 0x88802 || pc == 0x88A76) {
            auto seq = ram_read_u32(r, a + 0x8C);
            if (seq < 0x88766 || seq > 0x887BA || (seq & 1)) return false;
            if (rom_read_be_u16(p1, seq) == 0xFFFF) seq += 2 + static_cast<std::int16_t>(rom_read_be_u16(p1, seq + 2));
            if (seq < 0x88766 || seq >= 0x887BA) return false;
            byte(0x12) = byte(0x18);
            if (!set_palette_slot_base_in_work_ram(r, byte(0x12), rom_read_be_u16(p1, seq)).valid) return false;
            ram_write_u32(r, a + 0x8C, seq + 2);
            if (pc == 0x88802) {
                byte(0x7C) = 0xFF;
                drive(0);
                if (!(byte(0x7E) & 0x80)) {
                    if (input & 0x20) release(1);
                    if (!claim_vehicle_rider_in_work_ram(r, a, 0, 0, 0)) byte(0x7E) = 0xFF;
                }
            } else {
                const auto speed = ram_read_u32(r, a + 0x60);
                const auto next = speed + (static_cast<std::int32_t>(0xC0000U - speed) >> 5);
                drive(next);
            }
        }
        if (pc == 0x88496) {
            const auto record = ram_read_u32(r, a + 0x88);
            if (record < 0x100000 || record > 0x10FF64 || (record & 1) || byte(0x73) > 4) return false;
            ram_write_u16(r, record + 0x8E, rom_read_be_u16(p1, 0x87BC6 + 2 * byte(0x73)));   // $09ABAE
            b[record - 0x100000 + 0x90] = b[record - 0x100000 + 0x91] = b[record - 0x100000 + 0x92] = 0;
            ram_write_u16(r, record + 0x88, 0);
            const auto vy = ram_read_u32(r, a + 0x34), vx = ram_read_u32(r, a + 0x30);
            ram_write_u32(r, a + 0x34, vy + (static_cast<std::int32_t>(0xFFDC7200U - vy) >> 6));
            const std::uint32_t target = input & 8 ? 0x2C000U : input & 4 ? 0xFFFD4000U : 0U;
            ram_write_u32(r, a + 0x30, vx + (static_cast<std::int32_t>(target - vx) >> (input & 12 ? 3 : 6)));
            if ((input & 0x40) && !fire()) return false;
            const auto hull = run_vehicle_terrain_physics_in_work_ram(r, p1, p2, a, record, false, true);
            if (!hull) return false;
            ram_write_u16(r, a + 0x82, *hull);
        } else {
            const bool unbounded = pc == 0x87CA4 || pc == 0x88A76 || (pc == 0x88802 && (byte(0x7E) & 0x80));
            if (!step_vehicle_terrain_physics_in_work_ram(r, p1, p2, a, !unbounded)) return false;
        }
        if (!update_vehicle_pitch_state_and_anim_in_work_ram(r, p1, a).valid) return false;
        const auto tick = tick_actor_animation_in_work_ram(r, p1, p2, a, host.bios_d00046);
        if (!tick.ok) return false;
        if (pc == 0x87CA4) {
            const auto boards = vehicle_boarding_candidate(r, p1, a, 0x87BE0, 0);
            if (!boards) return false;
            if (*boards) {
                ram_write_u16(r, a + 0x7E, 0);
                if (const auto id = claim_vehicle_rider_in_work_ram(r, a, 0, 0, 0)) {
                    ram_write_u16(r, a + 0x80, *id);
                    configure_vehicle_board_in_work_ram(r, a, 0, 1, byte(0x79), byte(0x7A), 0x30);
                    set(0x87D34);
                }
            }
        } else if (pc == 0x88802) {
            const auto count = ram_read_u16(r, a + 0x86);
            ram_write_u16(r, a + 0x86, count - 1);
            if (!count) set(0x88B2A);
        } else if (pc == 0x88A76) {
            bool crash = (byte(0x14) & 1) || static_cast<std::int16_t>(ram_read_u16(r, a + 0x3C)) > 0x120;
            if (!crash) {
                const auto hit = attack(0x889F8);
                if (!hit) return false;
                crash = *hit == 2 || *hit == 3;
            }
            if (crash) {
                if (!attack(0x88A08)) return false;
                set(0x88B2A);
            }
        } else {
            if (tick.carry) {
                if (pc == 0x87D92) set(0x88394);
                if (pc == 0x883BA || pc == 0x88576 || pc == 0x88198) set(0x87DB6);
                if (pc == 0x88496) anim(0x2E2BB2);
            } else if (pc == 0x88198 && byte(0x78) && !byte(0x74)) {
                set(0x87DB6);
            }
            if (pc == 0x88496 && (byte(0x13) & 0x40) && (byte(0x34) & 0x80)) set(0x8854E);
            // $08889E: refresh ownership and the boarding flash once per logic update.
            const auto cooldown = ram_read_u16(r, a + 0x86);
            if (cooldown) ram_write_u16(r, a + 0x86, cooldown - 1);
            if (byte(0x14) & 0x40) {
                byte(0x14) &= 0x3F;
                byte(0x58) = 0;
            }
            byte(0x12) = byte(0x19);
            if (byte(0x7C)) {
                if (--byte(0x7C) & 1) byte(0x12) = byte(0x17);
                byte(0x14) |= 0x40;
            }
            if (b[0xF000] & 0x80) byte(0x14) |= 0x40;
            if (!claim_vehicle_rider_in_work_ram(r, a, 0, 0, 0)) set(0x87C6E);
            else if (b[0xE8A3] == 1) {
                byte(0x79) = b[0xE8A1];
                byte(0x7A) = b[0xE8A2];
            }
            // The tutorial's incoming shell delivers class $0D, copying lethal damage to the rider record.
            const auto hurt = register_combat_actor_hurtboxes_in_work_ram(r, p1, a);
            if (!hurt.valid || hurt.trapped || !hurt.debug_corner_plans.empty()) return false;
            if (hurt.hit_flag_carry) {
                if (byte(0x58) != 0x0D) return false;
                ram_write_u16(r, 0x10E89A, ram_read_u16(r, a + 0x4E));
            }
            if ((byte(0x58) || (byte(0x14) & 0x80)) && !(byte(0x14) & 0x40)) {
                byte(0x14) |= 0x40;
                set(0x885EE);
            }
        }
        const auto mount = ram_read_u32(r, a + 0x6E);
        if (mount > p1.size() - 2) return false;
        ram_write_u16(r, a + 0x84, rom_read_be_u16(p1, mount));
        return true;
    }
    default: return false;
    }
}
} // namespace
