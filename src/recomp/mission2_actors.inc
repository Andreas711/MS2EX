// P1 actor states of Mission 2 (stage word 0x10C31E = 1) that no earlier recording needed, with the weapons and items it
// hands out. Included by stage_data.cpp after mission1_actors.inc, whose Mission1Actor supplies the shared routines.
namespace {
bool is_mission2_actor(std::uint32_t pc) noexcept {
    switch (pc) {
    case 0x7059E: case 0x70602:                                                 // the falling crate breaks
    case 0x54850: case 0x54896: case 0x548E2: case 0x54924:                     // way out of the first area
    case 0x72D8C: case 0x72D9A: case 0x72DA4: case 0x72DB2:                     // fix-layer wipe between areas
    case 0x4D8E4: case 0x4D962: case 0x4D9AE: case 0x4D9BC:                     // shotgun blast
    case 0x4DE32: case 0x4DED4: case 0x4DF6E: case 0x4DF88:                     // flame shot
    case 0x4E016: case 0x4E04E: case 0x4E11C:                                   // its trail
    case 0x5DAFC: case 0x5DB06: case 0x5DB10: case 0x5DB1A: case 0x5DB9A: case 0x5DC3E:   // item containers
    case 0x148CC: case 0x148D6: case 0x14980: case 0x14996: case 0x14A62: case 0x14ABA: case 0x14AF8: case 0x14B20:   // civilian
    case 0x14B44: case 0x14BC0: case 0x14BD6: case 0x14C4C: case 0x14C62: case 0x14C84: case 0x14CA0: case 0x14CC2:
    case 0x14CD8: case 0x14CF4: case 0x14D2A: case 0x14D3C: case 0x14D72:
    case 0x14B66: case 0x14B9E: case 0x14D84: case 0x14DB6: case 0x14DD4: case 0x14E04:   // its wrapping and effects
    case 0xB5784: case 0xB578E: case 0xB5798: case 0xB57AA: case 0xB57D0:                 // mummy
    case 0xB59F4: case 0xB5A10: case 0xB5A46: case 0xB5A86: case 0xB5A90: case 0xB5AAA: case 0xB5B40: case 0xB5C40:
    case 0xB5C6E: case 0xB5D56: case 0xB5D98: case 0xB5DB4: case 0xB5E12: case 0xB5E2E: case 0xB5E94: case 0xB5F7C: case 0xB5FAA:
    case 0xB6082: case 0xB60E2: case 0xB612E: case 0xB616E: case 0xB61AE:                 // its breath and pieces
    case 0xB624E: case 0xB6286: case 0xB62A2: case 0xB62F2:                               // dust
    case 0xB630E: case 0xB63A6: case 0xB6476:                                             // mummy chasing a civilian
    case 0xB6562: case 0xB65DE: case 0xB6662: case 0xB66A2: case 0xB66C8: case 0xB66FC:   // sarcophagus
    case 0x763B8: case 0x76462: case 0x7658A:                                             // rolling ball
    case 0x54D28: case 0x54D4E: case 0x54D94: case 0x54DB6: case 0x54E00: case 0x54E20: case 0x54E56: case 0x54E76: case 0x54EA2:
    case 0x6CDE4: case 0x6CDEE: case 0x6CE36: case 0x6CE5C: case 0x6CF06: case 0x6CF18: case 0x6CF76: case 0x6CFF2:   // bats
    case 0x6D058: case 0x6D09E: case 0x6D13C: case 0x6D1A8: case 0x6D214: case 0x6D27A: case 0x6D2F6: case 0x6D358: case 0x6D376:
    case 0x6D87A: case 0x6D922: case 0x6DA2E: case 0x6DA76: case 0x6DA90: case 0x6DAC6: case 0x6DB1E:                 // a carrier
    case 0xBE2C8:                                                                         // event parameter
    case 0x48172: case 0x481C4: case 0x4820A: case 0x48220: case 0x48238: case 0x4824E: case 0x4826A: case 0x48280: case 0x482B4:
    case 0x4900E: case 0x49094: case 0x490CE: case 0x49102: case 0x49158: case 0x4916E: case 0x491A2: case 0x491BA:   // runner
    case 0x491CE: case 0x4921C: case 0x49236: case 0x49272: case 0x492CE:
    case 0x64A94: case 0x64B00: case 0x64B52: case 0x64B78:                               // bystander
    case 0x963C0: case 0x963FE: case 0x96464: case 0x96488:                               // the player's effects
    case 0x71DCA: case 0x71E0C: case 0x71F20: case 0x71F56:                               // sand
    case 0x71F96: case 0x71FD0: case 0x71FE0: case 0x72032: case 0x7203C: case 0x72056: case 0x72070: case 0x72090:   // rocks
    case 0x720D6: case 0x7211C: case 0x72128: case 0x7222E: case 0x721F6: case 0x72200: case 0x7221A: case 0x7223A:
    case 0x72156: case 0x7217A: case 0x72192: case 0x721D2:
    case 0x722D2: case 0x72342: case 0x72350: case 0x7235E: case 0x723A2: case 0x723C6: case 0x723D0: case 0x72416: case 0x72452:
    case 0x7247A: case 0xC8176: case 0xC81C2: case 0xC8242:                               // statue, shaft
    case 0x20958: case 0x20A58: case 0x20ABA: case 0x20AE4: case 0x20B04: case 0x20B46: case 0x20BBA: case 0x20C10:   // boss
    case 0x20C90: case 0x20CDE: case 0x20DAE: case 0x20E10: case 0x20E3A: case 0x20E5A: case 0x20EA4: case 0x20F48:
    case 0x20F88: case 0x20FAA: case 0x20FBA: case 0x21004: case 0x21046: case 0x21086: case 0x210AE: case 0x21106:
    case 0x2113A: case 0x21158: case 0x21176: case 0x211CE: case 0x211FC: case 0x21244: case 0x2124A:
    case 0x2132C: case 0x213AC: case 0x213BE: case 0x213EE: case 0x21400: case 0x2145E: case 0x21478: case 0x214AC:
    case 0x214C6: case 0x21504: case 0x21524: case 0x21546: case 0x21576:
    case 0x215E0: case 0x21642: case 0x2168A: case 0x21692: case 0x21786: case 0x217B6:
    case 0x217CE: case 0x2185A: case 0x218D4: case 0x218EC: case 0x21940: case 0x21986: case 0x21998:                 // its orbs
    case 0x21B2C: case 0x21B44: case 0x21B98: case 0x21BDE: case 0x21BF0: case 0x21C7E: case 0x21CA0:
    case 0x9DBF0: case 0x9DD26: case 0x9DD68: case 0x9DE3A: case 0x9DE68: case 0x9DEAC: case 0x9DED0: case 0x9DF34:   // the Slugnoid
    case 0x9DF56: case 0x9DFE8: case 0x9E010: case 0x9E0EA: case 0x9E0EE: case 0x9E136: case 0x9E1EA: case 0x9E238:
    case 0x9E2B8: case 0x9E2CC: case 0x9E2D8: case 0x9E37E: case 0x9E458: case 0x9E496: case 0x9E55E: case 0x9E5FE:
    case 0x9E660: case 0x9E676: case 0x9E6E6: case 0x9E708: case 0x9E74E: case 0x9E784: case 0x9E7B6: case 0x9E804:
    case 0x9E8B2: case 0x9E92C: case 0x9E954: case 0x9E986: case 0x9E9B0:
    case 0x9EAD0: case 0x9EB1E: case 0x9EC06: case 0x9EC2A: case 0x9EC42: case 0x9EC92: case 0x9EDBC: case 0x9EDE8:   // its parts
    case 0x9EE10: case 0x9EE40: case 0x9EEBE: case 0x9EEDE: case 0xD2DE6:
        return true;
    default: return false;
    }
}

// 0x08FEBA: the area may be left while a player is alive (0x08FE7C), or while the object 0x1011F4 is gone or has +0x8B
// set (0x098C4A).
bool area_exit_open(const CartridgeRam& r) noexcept {
    const auto active = [&](std::uint32_t object) { return ram_read_u32(r, object) != 0x214AU; };
    for (const std::uint32_t player : {0x101494U, 0x10153CU})
        if (active(player) && (r.bytes[player + 0x14U - 0x100000U] & 0x80U) == 0U) return true;
    return !active(0x1011F4U) || r.bytes[0x11F4U + 0x8BU] != 0U;
}

struct Mission2Actor : Mission1Actor {
    static std::uint32_t extend(std::uint16_t value) {   // ext.l
        return static_cast<std::uint32_t>(static_cast<std::int32_t>(static_cast<std::int16_t>(value)));
    }
    void flips(std::uint32_t child) { at(child + 0x13U) = byte(0x13U) & 3U; }                       // 0x002F9C
    void front_layer() { ok &= select_actor_front_lspc_layer_in_work_ram(r, a); }                   // 0x08091C
    void screen_flash(std::uint8_t value) { at(0x10C246U) = value; }                                // 0x085E4A
    std::uint8_t heading(std::uint16_t x, std::uint16_t y) {                                        // P2 0x2E053E
        return need(p2_atan2_byte(p2, static_cast<std::int16_t>(x), static_cast<std::int16_t>(y)));
    }
    void flash_actor(std::uint16_t kind, std::uint8_t value) {                                      // 0x0D3650
        const auto flash = spawn(0xD360CU, 0x1DU, 0x1013ECU).a0;
        at(flash + 0x6EU) = value;
        ram_write_u16(r, flash + 0x6CU, kind);
    }
    // 0x096C10: redraw a rectangle of a map layer from the descriptor, cut to the layer's 32-column ring.
    void redraw(std::uint32_t layer, std::uint32_t descriptor, std::int16_t width, std::int16_t height, std::int16_t x,
                std::int16_t y, std::int16_t map_x = 0, std::int16_t map_y = 0) {
        const auto clip = clip_stage_layer_window_rect(static_cast<std::int16_t>(ram_read_u16(r, layer + 0x34U)),
            static_cast<std::int16_t>(ram_read_u16(r, layer + 0x36U)), map_x, map_y, width, height, x, y);
        if (!clip.visible) return;
        StageLayerRamContext context{r, p1, p2, [&](std::uint32_t address, std::uint16_t value) {
            if (address >= 0x3C0000U && address < 0x3C0010U) out.lspc_writes.push_back({address, value});
        }, nullptr};
        ok &= draw_stage_layer_rect_with_descriptor_in_work_ram(context, layer, descriptor,
            static_cast<std::uint16_t>(clip.map_x_d0), static_cast<std::uint16_t>(clip.map_y_d1),
            static_cast<std::uint16_t>(clip.width_d2), static_cast<std::uint16_t>(clip.height_d3),
            static_cast<std::uint16_t>(clip.dst_x_d4), static_cast<std::uint16_t>(clip.dst_y_d5)).has_value();
    }

    // --- Falling crate 0x0704CC: broken (0x07059E). Three emitters, and for eight frames the box +0x70 strikes. With
    // +0x6C = 1 it is the wall at the end of the first area: the screen flashes and the way out opens.
    void crate_breaks(std::uint32_t pc) {
        if (pc == 0x7059EU) {
            sound(0x1021U);
            lng(0x70U, 0x7065CU);
            if (word(0x6EU) == 0U) free_terrain_slot();
            emitter(0x7068CU);
            emitter(0x7069EU);
            emitter(0x706B0U);
            if (word(0x6CU) > 1U) { ok = false; return; }   // two entries at 0x070684
            if (word(0x6CU) == 1U) {
                flash_actor(1U, 0U);
                lng(0x70U, 0x7066CU);
                open_way_out();
            }
            word(0x74U, 8U);
            set(0x70602U);
        }
        attack(lng(0x70U));
        word(0x74U, word(0x74U) - 1U);
        if (sword(0x74U) < 0) leave();
    }
    void open_way_out() {   // 0x054782: the wall's map patches, the doorway sprite and the trigger behind it
        redraw(0x10C538U, 0x54598U, 7, 7, 0x21, 0xA);
        redraw(0x10C538U, 0x545A4U, 7, 4, 0x21, 3);
        redraw(0x10E644U, 0x545B0U, 7, 4, 0x21, 3);
        const auto doorway = spawn(0x548E2U).a0;
        ram_write_u32(r, doorway + 0x28U, 0x02600000U);
        ram_write_u32(r, doorway + 0x2CU, 0x00800000U);
        ram_write_u32(r, doorway + 0x38U, 0x10E76AU);
        const auto trigger = spawn(0x54850U).a0;
        ram_write_u32(r, trigger + 0x38U, 0x10E76AU);
        ram_write_u32(r, trigger + 0x28U, 0x02800000U);
        ram_write_u32(r, trigger + 0x2CU, 0x00380000U);
        ram_write_u32(r, trigger + 0x6CU, 0x54848U);
        ram_write_u16(r, trigger + 0x70U, 0x2A0U);
    }
    // 0x054850: while somebody lives, the players become invulnerable and walk to X +0x70 on their own; once everybody is
    // in the box +0x6C the area is over (0x08FB18).
    void way_out(std::uint32_t pc) {
        if (pc == 0x54850U) {
            if (!area_exit_open(r)) return;
            make_players_invulnerable_in_work_ram(r);
            at(0x10C521U) = 0xFFU;   // 0x098C14
            at(0x10640FU) = 0xFFU;
            at(0x10C35DU) = 0xFFU;
            walk_to(0U, word(0x70U));
            walk_to(1U, word(0x70U));
            set(0x54896U);
        }
        refresh();
        const auto inside = are_all_targetable_players_in_box_in_work_ram(r, a, box(lng(0x6CU)));
        ok &= inside.valid;
        if (inside.carry) area_over();
    }
    void walk_to(std::uint32_t slot, std::uint16_t x) {   // 0x09F204
        ram_write_u16(r, 0x10E7EAU + slot * 2U, x);
        ram_write_u32(r, 0x10E7E2U + slot * 4U, 0x9F2B0U);
    }
    void area_over() {   // 0x08FB18
        at(0x10C31DU) = 0xFFU;
        if (at(0x10C322U) != 0U) return;
        at(0x10C324U) = need(player_vehicle_kind_in_work_ram(r, 0U));
        at(0x10C325U) = need(player_vehicle_kind_in_work_ram(r, 1U));
    }
    void doorway(std::uint32_t pc) {   // 0x0548E2: until the camera reaches X 0x200
        if (pc == 0x548E2U) {
            anim(0x5494CU);
            palette(0x461U);
            depth(0xFFF1U);
            bit(0x13U, 0U, false);
            front_layer();
            word(0x6CU, 0x200U);
            set(0x54924U);
        }
        refresh();
        tick();
        if (ram_read_u16(r, 0x10E7A0U) >= word(0x6CU)) leave();
    }
    // 0x072D8C / 0x072DA4: three fix columns a frame from the word table 0x072FEC (cover) or 0x07302A (uncover), each word
    // filling rows 1..0x1E of one column up to the 0xFFFF mark. +0x70 is the front's column; at 0x46 it reports to its
    // parent (+0x5E = 1) and leaves.
    void wipe(std::uint32_t pc) {
        if (pc == 0x72D8CU || pc == 0x72DA4U) {
            word(0x70U, 0xFFE2U);
            set(pc == 0x72D8CU ? 0x72D9AU : 0x72DB2U);
            return;
        }
        const auto front = static_cast<std::int16_t>(word(0x70U) + 3U);
        if (front >= 0x46) {
            at(object(0x0CU) + 0x5EU) = 1U;
            leave();
            return;
        }
        word(0x70U, static_cast<std::uint16_t>(front));
        std::uint32_t source = pc == 0x72D9AU ? 0x72FECU : 0x7302AU;
        if (front <= 0) source += static_cast<std::uint32_t>(1 - front) * 2U;
        for (std::uint32_t column = front > 0 ? static_cast<std::uint32_t>(front) : 1U; ok; ++column, source += 2U) {
            const auto tile = rom16(source);
            if (column >= 0x27U || tile == 0xFFFFU) break;
            for (std::uint32_t row = 1U; row < 0x1FU; ++row) {
                out.lspc_writes.push_back({0x3C0000U, static_cast<std::uint16_t>(0x7000U + column * 0x20U + row)});
                out.lspc_writes.push_back({0x3C0002U, tile});
            }
        }
    }

    // --- Weapon 0, the shotgun: the blast 0x04D8E4. +0x6C is its angle: 0 / 0x80 level, else up or down. One strike.
    void blast(std::uint32_t pc) {
        const bool level = (byte(0x6CU) & 0x7FU) == 0U;
        if (pc == 0x4D8E4U) {
            sound(0x10F6U);
            depth(0x1110U);
            palette(0x39BU);
            if (ram_read_u16(r, 0x10C31EU) == 5U && ram_read_u16(r, 0x10C320U) == 0U) front_layer();
            anim(level ? 0x4D7ACU : 0x4D830U);
            set(0x4D962U);
            return;
        }
        if (pc == 0x4D962U) {
            refresh();
            if (!level && bit(0x6CU, 7U)) byte(0x13U) ^= 2U;
            attack(level ? 0x4D8B4U : bit(0x6CU, 7U) ? 0x4D8D4U : 0x4D8C4U);
            screen_flash(0xFFU);
            set(0x4D9AEU);
        } else if (pc == 0x4D9AEU) {
            screen_flash(0U);
            set(0x4D9BCU);
        }
        for (const std::uint32_t speed : {0x30U, 0x34U}) lng(speed, lng(speed) - asr(lng(speed), 3U));
        advance();
        if (tick()) {
            slot_release(0U);
            leave();
        }
    }
    // --- Weapon 2, the flame shot 0x04DE32: it slows down, sinks and licks along whatever it touches, dropping a trail
    // every few frames; after 0x0C frames (or off screen, box 0x04DE2A) it lives on for its trail only.
    void flame(std::uint32_t pc) {
        if (pc == 0x4DE32U) {
            sound(0x10F3U);
            depth(0x1110U);
            bit(0x13U, 5U, true);
            palette(0x384U);
            anim(0x4D9F6U);
            if ((byte(0x6CU) & 0x7FU) == 0U) {
                lng(0x34U, 0U);
                lng(0x30U, lng(0x30U) + (bit(0x13U, 0U) ? 0xFFF40000U : 0xC0000U));
            } else {
                if (bit(0x6CU, 7U)) bit(0x13U, 1U, true);
                lng(0x34U, bit(0x6CU, 7U) ? 0xFFF40000U : 0xC0000U);
            }
            lng(0x34U, lng(0x34U) - 0x80000U);
            byte(0x72U) = 0U;
            byte(0x73U) = 0U;
            word(0x70U, 0x0CU);
            refresh();
            set(0x4DED4U);
            return;
        }
        const auto jitter = [&](std::uint32_t field, unsigned shift) { lng(field, lng(field) + (extend(rng()) << shift)); };
        if (pc == 0x4DED4U) {
            const auto vx = lng(0x30U);
            lng(0x30U, vx - asr(vx, 4U));
            const auto minus = (vx & 0x80000000U) != 0U ? vx : 0U - vx;   // -|vx|
            lng(0x34U, lng(0x34U) + asr(asr(minus, 1U) + 0x100000U - lng(0x34U), 4U));
            collide();
            if ((attack(0x4DE0AU) & 0xFFU) != 0U || bit(0x13U, 7U)) {
                jitter(0x30U, 2U);
                jitter(0x34U, 2U);
            }
            if (offscreen(0x4DE2AU, false)) set(0x4DF6EU);
            word(0x70U, word(0x70U) - 1U);
            if (word(0x70U) == 0xFFFFU) set(0x4DF6EU);
            tick();
            const bool puff = byte(0x72U) < 0xA0U;
            byte(0x72U) = static_cast<std::uint8_t>(byte(0x72U) - 0xA0U);
            if (puff) flame_puff();
            return;
        }
        if (pc == 0x4DF6EU) {
            bit(0x14U, 7U, true);
            slot_release(2U);
            set(0x4DF88U);
        }
        if (grounded()) jitter(0x30U, 1U);
        lng(0x30U, lng(0x30U) - asr(lng(0x30U), 4U));
        lng(0x34U, lng(0x34U) - asr(lng(0x34U), 4U));
        collide();
        if (word(0x10U) >= ram_read_u16(r, object(0x08U) + 0x10U)) leave();   // 0x0022B4: no children left
    }
    void flame_puff() {   // 0x04DFCC
        const bool first = !bit(0x73U, 7U);
        bit(0x73U, 7U, true);
        const auto puff = first ? spawn(0x4E016U, 0x0EU).a0 : spawn(0x4E04EU, 0x2CU).a0;
        ram_write_u16(r, puff + 0x6CU, word(0x6CU));
        ram_write_u16(r, puff + 0x70U, word(0x70U));
        place(puff, 0U, 0U);
        flips(puff);
    }
    // 0x04E016 / 0x04E04E, 0x04E11C: a puff hangs on the list neighbour at +0x04 (the puff before it, or the flame), 0x10
    // pixels behind it along its own heading.
    void flame_trail(std::uint32_t pc) {
        if (pc == 0x4E016U || pc == 0x4E04EU) {
            const bool first = pc == 0x4E016U;
            if (!first && (rng() & 0x8000U) != 0U) byte(0x13U) ^= 1U;
            const bool upright = bit(0x6CU, 6U);
            init_actor_animation_in_work_ram(r, a, first ? (upright ? 0x4DC08U : 0x4DA10U) : (upright ? 0x4DD04U : 0x4DB02U), 0x300U);
            palette(0x384U);
            depth(0x1110U);
            P2PolarVector behind{};
            if ((word(0x30U) | word(0x34U)) != 0U) {
                behind = polar(0x100000U, heading(word(0x30U), word(0x34U)));
                behind.d0 = 0U - behind.d0;
                behind.d1 = 0U - behind.d1;
            }
            lng(0x74U, behind.d0);
            lng(0x78U, behind.d1);
            lng(0x30U, asr(lng(0x30U), 1U));
            lng(0x34U, asr(lng(0x34U), 1U));
            lng(0x30U, lng(0x30U) + (extend(rng()) << 1U));
            lng(0x34U, lng(0x34U) + (extend(rng()) << 1U));
            refresh();
            set(0x4E11CU);
            return;
        }
        const auto ahead = object(0x04U);
        lng(0x30U, lng(0x30U) + asr(asr(ram_read_u32(r, ahead + 0x3CU) + lng(0x74U) - lng(0x3CU), 4U) - lng(0x30U), 4U));
        lng(0x34U, lng(0x34U) + asr(asr(ram_read_u32(r, ahead + 0x40U) + lng(0x78U) - lng(0x40U), 4U) - lng(0x34U), 4U));
        advance();
        word(0x70U, word(0x70U) + 1U);
        if ((word(0x70U) & 3U) == 0U) attack(0x4DE1AU);
        if (offscreen(0x4DE2AU, false) || tick()) {
            leave();
            return;
        }
        const std::uint16_t speed = (at(object(0x0CU) + 0x14U) & 0x80U) != 0U ? 0x180U : 0x80U;   // faster once the flame is out
        word(0x26U, word(0x26U) + static_cast<unsigned>(static_cast<std::int16_t>(speed - word(0x26U)) >> 3));
    }

    // --- Item containers 0x05DAFC / 0x05DB06 / 0x05DB10 / 0x05DB1A, kinds 3..0 (+0x88): kinds 2 and 3 stand still, 0 and 1
    // may slide and fall. Shot open, the script drops the item +0x6C (0x0601F6) and ends the container.
    void container(std::uint32_t pc) {
        if (pc < 0x5DB9AU) {
            word(0x88U, pc == 0x5DAFCU ? 3U : pc == 0x5DB06U ? 2U : pc == 0x5DB10U ? 1U : 0U);
            anim(rom32(0x5F1BAU + word(0x88U) * 4U));
            palette(rom16(0x5EF90U + word(0x88U) * 2U));
            word(0x4EU, 0x0AU);
            depth(0x8820U);
            lng(0x50U, 0x5F00EU);
            if (sword(0x88U) < 2) snap_to_floor();
            word(0x86U, 0x22U);
            terrain_slot(0x5F01AU);
            lng(0x60U, 0U);
            set(pc = 0x5DB9AU);
        }
        const bool fixed = sword(0x88U) >= 2;
        if (pc == 0x5DB9AU) {
            hurt();
            byte(0x58U) = 0U;
            if (!bit(0x14U, 7U)) {
                if (fixed) {
                    stand();
                    follow_up();
                } else {
                    slide_or_fall();
                }
                tick();
                terrain_slot(0x5F01AU);
                if (offscreen(0x5F006U)) leave();
                return;
            }
            anim(rom32(0x5F1CAU + word(0x88U) * 4U));
            free_terrain_slot();
            if (word(0x88U) == 1U || word(0x88U) == 3U) byte(0x67U) = 0xFFU;   // 0x090670
            set(0x5DC3EU);
        }
        if (fixed) {
            follow_up();
            stand();
        } else {
            slide_or_fall();
        }
        if (tick()) leave();
    }

    // --- Shared by the enemies of the second area.
    bool gone(std::uint32_t box) {   // off screen: +0x5E = 0xFF and out of the list
        if (!offscreen(box)) return false;
        byte(0x5EU) = 0xFFU;
        leave();
        return true;
    }
    std::uint16_t random(std::uint16_t range) { return need(next_p2_rng_bounded_in_work_ram(r, range)); }   // P2 0x2E007C
    std::uint32_t scroll_x() { return ram_read_u16(r, 0x10E7A0U); }

    // --- Civilians 0x0148CC (leaves once the scroll reaches +0x6E) and 0x0148D6 (+0x7B = 1: waits for a player in the
    // box 0x014F22, hands over the item +0x72 for +0x74 frames and leaves), and 0x0149F6, one a mummy chases (0x0B630E):
    // caught (hit class 0x10) it turns into a mummy itself.
    bool near_player() { return !nearest_in(0x14F22U).none; }                       // 0x014E56
    bool civilian_gone() { return gone(0x14F1AU); }                                 // 0x014E22
    bool scroll_reached() { return word(0x6EU) != 0U && sword(0x6EU) <= static_cast<std::int16_t>(scroll_x()); }
    void civilian_starts(std::uint32_t script, std::uint32_t next) { anim(script); set(next); }
    void civilian(std::uint32_t pc) {
        switch (pc) {
        case 0x148D6U: case 0x148CCU:
            byte(0x7BU) = pc == 0x148D6U ? 1U : 0U;
            if (pc == 0x148D6U) {
                word(0x74U, word(0x72U));
                word(0x72U, word(0x70U));
                word(0x70U, word(0x6EU));
            }
            release_palettes();
            depth(0x8820U);
            palette(0x1FU);
            byte(0x5FU) = 0U;
            if (word(0x6CU) != 0U) bit(0x13U, 0U, true);
            snap_to_floor();
            pc = rng() & 3U;
            civilian_starts(pc == 0U ? 0x14F36U : pc == 1U ? 0x14F78U : 0x14FB4U, 0x14996U);
            return;
        case 0x14980U:
            civilian_starts(0x14F36U, 0x14996U);
            [[fallthrough]];
        case 0x14996U:
            stand();
            follow_up();
            tick();
            if (byte(0x7BU) == 1U) {
                if (near_player()) set(0x14C4CU);
            } else if (scroll_reached()) {
                set(0x14D3CU);
            }
            break;
        case 0x14A62U:   // chased
            slide();
            tick();
            if (byte(0x7AU) == 1U) set(0x14CC2U);
            if (hurt()) {
                if (byte(0x58U) == 0x10U) {
                    byte(0x67U) = byte(0x79U);
                    set(0x14ABAU);
                } else {
                    word(0x4EU, 1U);
                }
                bit(0x14U, 7U, false);
                byte(0x58U) = 0U;
            }
            break;
        case 0x14ABAU:   // caught: wrapped up (0x014B66) until that script reports +0x7A = 3
            lng(0x50U, 0U);
            word(0x4EU, 1U);
            bit(0x14U, 7U, false);
            byte(0x58U) = 0U;
            place(spawn(0x14B66U).a0, 0U, 0U);
            byte(0x7AU) = 2U;
            set(0x14AF8U);
            [[fallthrough]];
        case 0x14AF8U:
            stand();
            follow_up();
            tick();
            if (byte(0x7AU) == 3U) set(0x14B20U);
            break;
        case 0x14B20U:
            palette(0x3FDU);
            civilian_starts(0x15372U, 0x14B44U);
            [[fallthrough]];
        case 0x14B44U:
            stand();
            follow_up();
            if (tick()) becomes_mummy();
            break;
        case 0x14BC0U:   // looks about
            civilian_starts(0x1527AU, 0x14BD6U);
            [[fallthrough]];
        case 0x14BD6U:
            stand();
            follow_up();
            if (byte(0x7BU) == 1U) {
                if (byte(0x5FU) == 0U && near_player()) set(0x14C4CU);
            } else if (byte(0x7BU) == 0U && scroll_reached()) {
                set(0x14D3CU);
            }
            if (tick()) set(byte(0x5FU) == 0U ? 0x14980U : 0x14D3CU);
            break;
        case 0x14C4CU: case 0x14C84U:   // finds something, then hands it over
            if (pc == 0x14C84U) byte(0x5FU) = 0xFFU;
            civilian_starts(pc == 0x14C4CU ? 0x1509AU : 0x150D8U, pc == 0x14C4CU ? 0x14C62U : 0x14CA0U);
            pc = lng(0U);
            [[fallthrough]];
        case 0x14C62U: case 0x14CA0U:
            stand();
            follow_up();
            if (tick()) set(pc == 0x14C62U ? 0x14C84U : 0x14BC0U);
            break;
        case 0x14CC2U:
            civilian_starts(0x15000U, 0x14CD8U);
            [[fallthrough]];
        case 0x14CD8U:
            stand();
            if (tick()) set(0x14CF4U);
            break;
        case 0x14CF4U: {   // turns and runs
            byte(0x13U) ^= 1U;
            const auto speed = extend(word(0x70U)) << 8U;
            lng(0x60U, bit(0x13U, 0U) ? speed : 0U - speed);
            civilian_starts(0x15016U, 0x14D2AU);
            slide();
            tick();
            break;
        }
        case 0x14D3CU:   // walks off at the signed speed +0x70
            lng(0x60U, extend(word(0x70U)) << 8U);
            bit(0x13U, 0U, sword(0x70U) >= 0);
            civilian_starts(0x15058U, 0x14D72U);
            [[fallthrough]];
        case 0x14D2AU: case 0x14D72U:
            slide();
            tick();
            break;
        default: ok = false; return;
        }
        civilian_gone();
    }
    void civilian_effect(std::uint32_t pc) {
        if (pc == 0x14B66U) {   // the wrapping
            release_palettes();
            depth(0xDFECU);
            palette(0xB0U);
            anim(0x1537EU);
            set(0x14B9EU);
            return;
        }
        if (pc == 0x14D84U) {
            depth(0x8820U);
            palette(0x204U);
            anim(0x7E90U);
            set(0x14DB6U);
            return;
        }
        if (pc == 0x14DD4U) {
            depth(0x1001U);
            palette(0xADU);
            anim(0x78DEU);
            set(0x14E04U);
        }
        refresh();
        follow_up();
        if (tick()) leave();
        else if (pc == 0x14B9EU) civilian_gone();
    }

    // --- Mummies 0x0B5784..0x0B616D. +0x95: 0 wraps with its breath, 1 throws a rolling ball (0x07637E). +0x6C: 0 follows
    // the player, 1 stands and attacks every +0x90 frames, 2 patrols +0x70 pixels first; bit 7 comes out of a wrapping.
    // +0x88 is its start X, +0x84 its speed, +0x8E its reach, +0x93 the pause between two puffs of dust when shot.
    bool mummy_gone() { return gone(0xB6DACU); }                                     // 0x0B6718
    void mummy_palettes() {
        const bool thrower = byte(0x95U) != 0U;
        palette(thrower ? 0x17EU : 0x3FCU);
        palette(thrower ? 0x17FU : 0x3FDU);
        palette(thrower ? 0x187U : 0xF2U);
        flash_palette(thrower ? 0x180U : 0xACU);
    }
    void mummy_speed() { lng(0x84U, static_cast<std::uint32_t>(difficulty(0xF8ABEU)) << 8U); }
    void mummy_reach(std::uint16_t most) { word(0x8EU, static_cast<std::uint16_t>(most - random(0x18U))); }
    void mummy_wait() { word(0x90U, difficulty(byte(0x95U) == 0U ? 0xF8B00U : 0xF8B42U)); }
    void becomes_mummy() {   // 0x0B6CA8
        release_palettes();
        byte(0x5FU) = 0U;
        byte(0x5EU) = 0U;
        word(0x6CU, 0U);
        byte(0x95U) = 0U;
        mummy_palettes();
        mummy_reach(0x38U);
        word(0x4EU, difficulty(0xF8A7CU));
        mummy_speed();
        set(0xB5AAAU);
    }
    void mummy_wakes(std::uint32_t pc) {
        if (pc == 0xB5784U || pc == 0xB5798U || pc == 0xB57AAU) {
            if (pc != 0xB57AAU) {   // waits where it is for a player within +0x6E pixels across and +0x76 up
                byte(0x95U) = pc == 0xB5784U ? 1U : 0U;
                snap_to_floor();
                set(0xB57AAU);
            }
            stand();
            const auto player = nearest().a0;
            lng(0x80U, player);
            const auto within = [&](std::uint32_t field, std::uint16_t range) {   // 0x0B68A0 / 0x0B68FA
                const auto self = sword(field), other = static_cast<std::int16_t>(ram_read_u16(r, player + field));
                const auto end = static_cast<std::int16_t>(word(field) + range);
                return range == 0U || ((range & 0x8000U) == 0U ? self <= other && end >= other : self >= other && end <= other);
            };
            if (!within(0x3CU, word(0x6EU)) || !within(0x40U, word(0x76U))) {
                gone(0xB6DB4U);
                return;
            }
        } else {   // comes up +0x6E pixels beside the player, on screen
            byte(0x95U) = pc == 0xB578EU ? 1U : 0U;
            stand();
            const auto player = nearest().a0;
            lng(0x80U, player);
            ok &= place_child_by_terrain_sweep_in_work_ram(r, p1, p2, player, a, 0U, sword(0x6EU), 4).has_value();
            refresh();
            if (sword(0x3CU) < -0x20) word(0x28U, word(0x28U) + 0xFFE0U - word(0x3CU));
            if (sword(0x3CU) > 0x160) word(0x28U, word(0x28U) + 0x160U - word(0x3CU));
            snap_to_floor();
        }
        release_palettes();
        depth(0x8820U);
        mummy_palettes();
        word(0x4EU, difficulty(0xF89F8U));
        mummy_speed();
        lng(0x60U, 0U);
        for (const std::uint32_t field : {0x5FU, 0x5EU, 0x7BU, 0x94U, 0x93U}) byte(field) = 0U;
        mummy_reach(byte(0x95U) == 0U ? 0x38U : 0x58U);
        word(0x88U, word(0x28U));
        if (sword(0x3CU) <= 0 || sword(0x3CU) >= 0x160) {   // off screen it is already up
            set(0xB5AAAU);
            return;
        }
        if ((word(0x6CU) & 0x80U) == 0U) {
            registry(0xB6E92U);
            anim(0xB6F8CU);
            set(0xB59F4U);
        } else {
            place(spawn(0x14B66U).a0, 0U, 0U);
            byte(0x7AU) = 0U;
            word(0x6CU, word(0x6CU) & 0xFF7FU);
            set(0xB5A86U);
        }
        word(0x90U, 0U);
        if (word(0x6CU) == 1U) mummy_wait();
    }
    struct Side { std::uint16_t left; bool none; };
    Side mummy_side() {   // 0x0B67A4: 1 when the player (or a patrol's first leg) is to the left
        if (word(0x6CU) == 2U) return {static_cast<std::uint16_t>(word(0x70U) >> 15U), false};
        const auto pick = nearest();
        return {static_cast<std::uint16_t>(static_cast<std::int16_t>(ram_read_u16(r, pick.a0 + 0x3CU)) < sword(0x3CU) ? 1U : 0U), pick.none};
    }
    bool mummy_facing_away() {   // 0x0B680E
        if (word(0x6CU) == 2U) return false;
        const auto pick = nearest();
        if (pick.none) return false;
        lng(0x80U, pick.a0);
        const bool left = static_cast<std::int16_t>(ram_read_u16(r, pick.a0 + 0x3CU)) < sword(0x3CU);
        return left == bit(0x13U, 0U);
    }
    void mummy_patrols() {   // 0x0B685C: at the end of its leg +0x70 it stays
        if (word(0x6CU) != 2U) return;
        const auto moved = static_cast<std::int16_t>(word(0x28U) - word(0x88U));
        if (sword(0x70U) >= 0 ? moved >= sword(0x70U) : moved <= sword(0x70U)) word(0x6CU, 1U);
    }
    bool mummy_in_reach() {   // the player in front, at most +0x8E pixels away
        const auto pick = nearest();
        if (pick.none) return false;
        lng(0x80U, pick.a0);
        const auto gap = static_cast<std::int16_t>(word(0x3CU) - ram_read_u16(r, pick.a0 + 0x3CU));
        if (gap >= 0) return !bit(0x13U, 0U) && gap <= sword(0x8EU);
        return bit(0x13U, 0U) && static_cast<std::int16_t>(-gap) <= sword(0x8EU);
    }
    bool mummy_attacks() {   // 0x0B695C (its call 0x0B6D7A compares the parent's X with itself and so never acts)
        if (nearest().none) return false;
        if (word(0x6CU) != 1U) return mummy_in_reach();
        if (word(0x90U) == 0U) return true;
        word(0x90U, word(0x90U) - 1U);
        return false;
    }
    bool mummy_at_ledge() {   // 0x0B6A78: nothing to walk on 16 pixels ahead; a patrol ends there
        if (need(probe_terrain_ledge_in_work_ram(r, p1, p2, a, bit(0x13U, 0U) ? 0x10 : -0x10))) return false;
        if (word(0x6CU) == 2U) word(0x6CU, 1U);
        return true;
    }
    void mummy_chooses() {   // 0x0B6A52: it does not attack within 16 pixels of the left edge or beyond X 0x127
        set(sword(0x3CU) <= 0x10 || sword(0x3CU) >= 0x128 ? 0xB5F7CU : 0xB5E2EU);
    }
    void mummy_puff(std::uint16_t up) {
        const auto puff = spawn(0xB62A2U, 0x2CU, 0x1013ECU).a0;
        const auto y = static_cast<std::uint16_t>((rng() & 7U) + up);
        place(puff, static_cast<std::uint16_t>((rng() & 7U) - 3U), y);
    }
    void mummy_struck(bool idle = false) {
        if (!idle && byte(0x93U) != 0U) byte(0x93U) = static_cast<std::uint8_t>(byte(0x93U) - 1U);
        if (!hurt()) return;
        if (bit(0x14U, 7U)) {
            if (byte(0x58U) == 0x0AU || byte(0x58U) == 0x0BU) {   // 0x0B6AB0
                set(0xB5DB4U);
            } else {
                if (byte(0x58U) == 7U) {
                    byte(0x12U) = byte(0x19U);
                    byte(0x5AU) = 0xFFU;
                }
                set(0xB5D56U);
            }
        }
        byte(0x58U) = 0U;
        if (!idle) {
            if (byte(0x93U) != 0U) return;
            byte(0x93U) = 0x18U;
        }
        mummy_puff(idle ? 8U : 0x10U);
    }
    void mummy_state(std::uint32_t script, std::uint32_t next) {
        lng(0x50U, 0xB6DDCU);
        registry(0xB6E84U);
        anim(script);
        lng(0x60U, 0U);
        set(next);
    }
    void mummy(std::uint32_t pc) {
        if (pc == 0xB5A10U) {   // up on its feet
            registry(0xB6E84U);
            anim(0xB702AU);
            if (mummy_side().left == 0U) bit(0x13U, 0U, true);
            lng(0x60U, 0U);
            set(pc = 0xB5A46U);
        }
        if (pc == 0xB5A86U) {
            lng(0x60U, 0U);
            set(pc = 0xB5A90U);
        }
        if (pc == 0xB5AAAU) {   // walks, unless it has to turn or stays where it is
            anim(0xB708EU);
            lng(0x50U, 0xB6DDCU);
            registry(0xB6E84U);
            const auto side = mummy_side();
            if (side.none) {
                pc = 0xB5F7CU;
            } else {
                lng(0x80U, nearest().a0);
                if (word(0x6CU) != 2U && (side.left == 0U) != bit(0x13U, 0U)) {
                    pc = 0xB5C40U;
                } else if (word(0x6CU) == 1U) {
                    pc = 0xB5F7CU;
                } else {
                    lng(0x60U, bit(0x13U, 0U) ? lng(0x84U) : 0U - lng(0x84U));
                    set(pc = 0xB5B40U);
                }
            }
        }
        if (pc == 0xB5C40U) mummy_state(0xB7370U, pc = 0xB5C6EU);   // turns
        if (pc == 0xB5E2EU) {                                       // attacks (callback 0x0B6754)
            mummy_state(0xB714EU, pc = 0xB5E94U);
            if (word(0x6CU) == 1U) mummy_wait();
        }
        if (pc == 0xB5F7CU) mummy_state(0xB7046U, pc = 0xB5FAAU);   // stands
        if (pc == 0xB5D56U || pc == 0xB5DB4U) {                     // crumbles / bursts
            const bool bursts = pc == 0xB5DB4U;
            lng(0x50U, 0U);
            registry(0U);
            anim(bursts ? 0xB757CU : 0xB73A6U);
            byte(0x5FU) = 0xFFU;
            byte(0x67U) = 0xFFU;
            if (bursts) {
                byte(0x5AU) = 0xFFU;
                bit(0x13U, 0U, bit(0x59U, 7U));
                mummy_item();
                for (int k = 0; k < 7; ++k) {   // 0x0B6AD6
                    const auto piece = spawn(k < 2 ? 0xB612EU : 0xB616EU, 0x2CU, 0x1013ECU).a0;
                    place(piece, 0U, 0U);
                    if (bit(0x13U, 0U)) at(piece + 0x13U) |= 1U;
                }
            } else {
                sound(0x1143U);
            }
            lng(0x60U, 0U);
            set(pc = bursts ? 0xB5E12U : 0xB5D98U);
        }
        slide_or_fall();
        if (pc == 0xB5A90U) {
            if (byte(0x7AU) != 0U) set(0xB5A10U);
            mummy_gone();
            return;
        }
        const bool ended = tick();
        switch (pc) {
        case 0xB59F4U:
            if (ended) set(0xB5A10U);
            break;
        case 0xB5A46U:
            if (ended) {
                if (mummy_attacks()) mummy_chooses();
                else set(0xB5AAAU);
            }
            break;
        case 0xB5B40U:
            if (nearest().none) {
                set(0xB5F7CU);
            } else {
                if (mummy_at_ledge()) set(0xB5F7CU);
                if (mummy_attacks()) mummy_chooses();
                if (mummy_facing_away()) set(0xB5C40U);
            }
            mummy_patrols();
            mummy_struck();
            break;
        case 0xB5C6EU: case 0xB5E94U:
            if (ended) {
                if (mummy_attacks()) mummy_chooses();
                else set(0xB5AAAU);
                if (mummy_facing_away()) set(0xB5C40U);
            }
            mummy_struck();
            break;
        case 0xB5FAAU:
            if (!nearest().none) {
                if (!mummy_at_ledge()) set(0xB5AAAU);
                if (mummy_attacks()) {
                    mummy_chooses();
                    if (lng(0U) == 0xB5F7CU) set(0xB5FAAU);
                }
                if (mummy_facing_away()) set(0xB5C40U);
            }
            mummy_struck(true);
            break;
        case 0xB5D98U: case 0xB5E12U:
            if (ended) {
                leave();
                return;
            }
            break;
        default: ok = false; return;
        }
        mummy_gone();
    }
    void mummy_item() {   // 0x0B6D3A
        if (word(0x72U) != 0xFFFFU) item(0U, 8U, word(0x72U), word(0x74U));
    }
    void mummy_breath(std::uint32_t pc) {   // 0x0B6082: the script picks the box 0..7 (+0x5E) of 0x0B6DBC
        if (pc == 0xB6082U) {
            release_palettes();
            depth(0xE0EFU);
            palette(0x3FBU);
            anim(0xB72A6U);
            attach_to_parent();
            byte(0x5EU) = 0xFFU;
            if ((at(object(0x0CU) + 0x13U) & 1U) != 0U) bit(0x13U, 0U, true);
            set(0xB60E2U);
            return;
        }
        stand();
        if (tick()) {
            leave();
            return;
        }
        if (byte(0x5EU) != 0xFFU) attack(rom32(0xB6DBCU + byte(0x5EU) * 4U));
        if (at(object(0x0CU) + 0x5FU) != 0U) leave();
    }
    void mummy_piece(std::uint32_t pc) {
        if (pc == 0xB612EU || pc == 0xB616EU) {
            release_palettes();
            depth(0x8820U);
            palette(0x3FDU);
            anim(pc == 0xB612EU ? 0xB75FCU : 0xB76B6U);
            // 0x0B6C28. The long mask 0x1FFFF finds bit 16 of D0 set: 0x086098 leaves its high word 0xFFFF.
            const auto turn = rng() & 0x3FU;
            byte(0x92U) = static_cast<std::uint8_t>(bit(0x13U, 0U) ? turn + 0x50U : turn - 0xFU);
            lng(0x84U, 0x90000U + rng());
            const auto way = polar(lng(0x84U), byte(0x92U));
            lng(0x30U, way.d0);
            lng(0x34U, way.d1);
            const auto spin = rng();
            if ((spin & 1U) == 0U) byte(0x13U) ^= 1U;
            word(0x26U, (spin & 0x7FU) + 0xC0U);
            word(0x8CU, (rng() & 0x7FU) + 0x120U);
            byte(0x5EU) = 0U;
            set(0xB61AEU);
            return;
        }
        const auto vx = static_cast<std::int32_t>(lng(0x30U));
        if (vx < 0) lng(0x30U, lng(0x30U) + 0x1000U);
        else if (vx >= 0x1000) lng(0x30U, lng(0x30U) - 0x1000U);
        lng(0x34U, lng(0x34U) - 0x1000U);
        fall();
        tick();
        if (grounded()) {   // bounces once
            if (byte(0x5EU) != 0U) {
                leave();
                return;
            }
            bit(0x13U, 6U, false);
            byte(0x5EU) = 0xFFU;
            lng(0x34U, 0U - lng(0x34U));
            word(0x26U, word(0x8CU));
            place(spawn(0xB624EU, 0x2CU, 0x1013ECU).a0, 0U, 0U);
        }
        mummy_gone();
    }
    void mummy_dust(std::uint32_t pc) {   // 0x0B624E where a piece lands, 0x0B62A2 where the mummy is shot
        if (pc == 0xB624EU) {
            release_palettes();
            depth(0xE0EDU);
            palette(0x204U);
            anim(0x6C82U);
            set(0xB6286U);
            return;
        }
        if (pc == 0xB62A2U) {
            release_palettes();
            palette(0x16AU);
            anim(0x74CEU);
            const auto roll = static_cast<std::uint16_t>(rng() & 0x7FU);
            lng(0x30U, extend((roll & 1U) != 0U ? static_cast<std::uint16_t>(0U - roll) : roll) << 8U);
            lng(0x34U, lng(0x34U) - (lng(0x30U) & 0x7FFFU));
            set(0xB62F2U);
        }
        if (pc == 0xB6286U) stand();
        else advance();
        if (tick()) leave();
        else mummy_gone();
    }
    void mummy_chase(std::uint32_t pc) {
        if (pc == 0xB630EU) {   // this actor becomes the civilian running from the mummy 0x0B63A6
            mummy_speed();
            const auto hunter = spawn(0xB63A6U).a0;
            at(hunter + 0x67U) = byte(0x67U);
            ram_write_u32(r, hunter + 0x84U, lng(0x84U));
            ram_write_u32(r, hunter + 0x80U, a);
            ram_write_u16(r, hunter + 0x6CU, word(0x6CU));
            ram_write_u16(r, hunter + 0x6EU, word(0x70U));
            word(0x70U, word(0x6EU));
            ram_write_u16(r, hunter + 0x72U, word(0x72U));
            word(0x72U, 0xFFFFU);
            ram_write_u16(r, hunter + 0x74U, word(0x74U));
            place(hunter, word(0x6CU) == 0U ? 0x20U : 0xFFE0U, 0U);
            lng(0x60U, lng(0x84U));
            word(0x78U, byte(0x67U));
            byte(0x67U) = 0xFFU;
            release_palettes();   // 0x0149F6
            lng(0x50U, 0x14F2AU);
            depth(0x8820U);
            palette(0x1FU);
            snap_to_floor();
            byte(0x5FU) = 0U;
            if (word(0x6CU) == 0U) {
                bit(0x13U, 0U, true);
                lng(0x60U, 0U - lng(0x60U));
            }
            anim(0x15330U);
            byte(0x7BU) = 2U;
            word(0x4EU, 1U);
            byte(0x7AU) = 0U;
            set(0x14A62U);
            return;
        }
        if (pc == 0xB63A6U) {
            anim(0xB708EU);
            lng(0x50U, 0xB6DDCU);
            registry(0xB6E84U);
            release_palettes();
            byte(0x95U) = 0U;
            mummy_palettes();
            snap_to_floor();
            byte(0x5FU) = 0U;
            byte(0x5EU) = 0U;
            byte(0x7BU) = 0xFFU;
            mummy_reach(0x38U);
            word(0x4EU, difficulty(0xF8A3AU));
            lng(0x60U, lng(0x84U));
            if (word(0x6CU) != 0U) bit(0x13U, 0U, true);
            else lng(0x60U, 0U - lng(0x60U));
            stand();
            word(0x88U, word(0x28U));
            set(0xB6476U);
            return;
        }
        slide();
        tick();
        const auto stops = [&](std::uint32_t next) {
            word(0x6CU, 0U);
            lng(0x80U, nearest().a0);
            set(next);
        };
        if (mummy_at_ledge()) stops(0xB5F7CU);
        const auto run = static_cast<std::int16_t>(word(0x88U) - word(0x28U));
        if (static_cast<std::int16_t>(run >= 0 ? run : -run) >= sword(0x6EU) || mummy_in_reach()) stops(0xB5E2EU);   // 0x0B69DE
        mummy_struck();
        mummy_gone();
    }
    void mummy_nest(std::uint32_t pc) {   // 0x0B6562 a sarcophagus: a wall with a front half 0x0B6662 until shot open
        switch (pc) {
        case 0xB6562U:
            depth(0xE06CU);
            release_palettes();
            palette(0xF5U);
            flash_palette(0xF6U);
            lng(0x50U, 0xB6DE8U);
            word(0x4EU, difficulty(0xF8B84U));
            snap_to_floor();
            byte(0x5EU) = 0U;
            anim(0xB7704U);
            place(spawn(0xB6662U).a0, 0U, 0U);
            set(0xB65DEU);
            [[fallthrough]];
        case 0xB65DEU:
            stand();
            tick();
            terrain_slot(0xB6EA0U);
            if (hurt()) {
                if (bit(0x14U, 7U)) {
                    free_terrain_slot();
                    byte(0x5EU) = 0xFFU;
                    emitter(0xB6F28U);
                    emitter(0xB6F3AU);
                    place(spawn(0x5096U, 0x2CU).a0, 0U, 0x20U);
                    sound(0x1035U);
                    set(0xB66C8U);
                }
                byte(0x58U) = 0U;
            }
            mummy_gone();
            break;
        case 0xB6662U:
            depth(0U);
            release_palettes();
            palette(0xF5U);
            flash_palette(0xF6U);
            anim(0xB76F8U);
            set(0xB66A2U);
            [[fallthrough]];
        case 0xB66A2U:
            stand();
            step_actor_hit_flash_from_parent_in_work_ram(r, a);   // 0x002DD6
            tick();
            if (at(object(0x0CU) + 0x5EU) != 0U) leave();
            break;
        case 0xB66C8U:
            depth(0U);
            anim(0xB7710U);
            byte(0x67U) = 0xFFU;
            attack(0xB6E74U);
            set(0xB66FCU);
            [[fallthrough]];
        case 0xB66FCU:
            stand();
            if (tick()) leave();
            else mummy_gone();
            break;
        default: ok = false; break;
        }
    }
    void rolling_ball(std::uint32_t pc) {   // 0x0763B8: thrown by the other mummy; it grows, falls and rolls
        if (pc == 0x763B8U) {
            palette(0x17AU);
            palette(0x181U);
            palette(0x182U);
            bit(0x14U, 4U, true);
            word(0x4EU, difficulty(0xF996AU));
            depth(0xE0EFU);
            anim(0x762A6U);
            byte(0x1CU) = 0x40U;
            byte(0x1DU) = 0x40U;
            lng(0x30U, bit(0x13U, 0U) ? 0x800U : 0xFFFFF800U);
            lng(0x6CU, bit(0x13U, 0U) ? 0x28000U : 0xFFFD8000U);
            lng(0x34U, 0xFFFF0000U);
            word(0x70U, 0U);
            set(pc = 0x76462U);
        }
        if (pc == 0x76462U) {
            word(0x70U, word(0x70U) + 1U);
            if (word(0x70U) >= 3U) word(0x70U, 0U);
            byte(0x12U) = byte(0x17U + word(0x70U));
            const auto grow = [&](std::uint32_t field, unsigned most) {
                byte(field) = static_cast<std::uint8_t>(std::min<unsigned>(byte(field) + 8U, most));
            };
            grow(0x1CU, 0xFFU);
            grow(0x1DU, 0xBFU);
            if (!grounded()) lng(0x34U, 0xFFFE0000U);
            lng(0x30U, lng(0x30U) - asr(lng(0x30U), 6U));
            if (grounded()) {
                ease(0x30U, lng(0x6CU), 3U);
                ease(0x6CU, lng(0x30U), 6U);
            }
            collide();
            const auto spin = lng(0x6CU);
            word(0x26U, asr((spin & 0x80000000U) != 0U ? 0U - spin : spin, 8U));
            tick();
            const bool turned = ((byte(0x30U) ^ (bit(0x13U, 0U) ? 0U : 0xFFU)) & 0x80U) != 0U;
            const bool blocked = bit(0x14U, 0U);
            const bool struck = (attack(0x76240U) & 0xFFU) != 0U;
            if (turned || blocked || struck || bit(0x14U, 7U)) set(0x7658AU);
            if (offscreen(0x75E2AU, false)) leave();
            return;
        }
        sound(0x1085U);   // 0x07658A: bursts as the common explosion 0x005138
        release_palettes();
        depth(0x1001U);
        set(0x5138U);
        run_handler();
    }
    void scenery(std::uint32_t pc) {   // 0x054D28 (four kinds with a terrain overlay), 0x054DB6 (nine kinds a player disturbs)
        switch (pc) {
        case 0x54D28U:
            snap_to_floor();
            depth(0U);
            palette(0x474U);
            set(0x54D4EU);
            [[fallthrough]];
        case 0x54D4EU:
            word(0x6CU, word(0x6CU) & 3U);
            ok &= apply_terrain_overlay_in_work_ram(r, p1, a, rom32(0x54EBAU + word(0x6CU) * 4U));
            anim(rom32(0x54F12U + word(0x6CU) * 4U));
            set(0x54D94U);
            [[fallthrough]];
        case 0x54D94U:
            refresh();
            tick();
            break;
        case 0x54DB6U:
            palette(word(0x6EU) == 0U ? 0x4B8U : 0x4C3U);
            depth(0U);
            word(0x6CU, (word(0x6CU) & 0xFU) < 9U ? word(0x6CU) & 0xFU : 0U);
            [[fallthrough]];
        case 0x54E00U:
            anim(rom32(0x54F22U + word(0x6CU) * 4U));
            set(0x54E20U);
            [[fallthrough]];
        case 0x54E20U:
            refresh();
            tick();
            if (!nearest_in(0x54EB2U).none) set(0x54E56U);
            break;
        case 0x54E56U:
            anim(rom32(0x54F46U + word(0x6CU) * 4U));
            set(0x54E76U);
            [[fallthrough]];
        case 0x54E76U:
            refresh();
            if (tick()) set(0x54E00U);
            break;
        default:
            leave_with_children();
            return;
        }
        if (offscreen(0x54EAAU)) set(0x54EA2U);
    }

    // --- Bats. +0x94: 0 one of a passing swarm (0x06CDE4), 1 of a colony hunting a player (0x06CF06), 2 flying between
    // three points, 4 a carrier (0x06D87A). +0x6C not 0 makes types 0..2 something to collect (+0x95, 0x06CD56).
    // Type 3 (0x06CE6A) does not occur here.
    int touching_player() {   // 0x05DA84 with the box 0x05EFF6: -1, or the player's slot
        std::array<bool, 2> touch{};
        const auto part = [&](std::uint32_t address, unsigned k) { return static_cast<std::int16_t>(rom16(address + k * 2U)); };
        const AabbBox own{part(0x5EFF6U, 0U), part(0x5EFF6U, 1U), part(0x5EFF6U, 2U), part(0x5EFF6U, 3U)};
        for (std::uint32_t k = 0U; k < 2U; ++k) {
            const std::uint32_t player = k == 0U ? 0x101494U : 0x10153CU, area = 0x105CC6U + k * 8U;
            touch[k] = test_aabb_overlap(sword(0x3CU), sword(0x40U), own,
                static_cast<std::int16_t>(ram_read_u16(r, player + 0x3CU)),
                static_cast<std::int16_t>(ram_read_u16(r, player + 0x40U)),
                AabbBox{part(area, 0U), part(area, 1U), part(area, 2U), part(area, 3U)});
        }
        if (touch[0] && touch[1]) return static_cast<int>(rng() & 1U);
        return touch[0] ? 0 : touch[1] ? 1 : -1;
    }
    void award(std::uint32_t value_address, std::uint32_t slot, bool listed = true) {   // 0x05E5B0; not listed: 0x05E63A
        sound(0x1121U);
        const auto value = rom32(value_address);
        if (listed) ram_write_u32(r, 0x105C7AU + slot * 4U, value);
        const auto digits = spawn(0x5EA52U, 0x0EU, 0x1013ECU).a0;
        at(digits + 0x70U) = static_cast<std::uint8_t>(slot);
        ram_write_u32(r, digits + 0x6CU, value);
        place(digits, 0U, 0U);
        add_player_score_bcd_in_work_ram(r, {static_cast<std::uint8_t>(value >> 24U), static_cast<std::uint8_t>(value >> 16U),
            static_cast<std::uint8_t>(value >> 8U), static_cast<std::uint8_t>(value)}, static_cast<std::uint16_t>(slot + 1U));
    }
    enum class Beat { on, script_end, left };
    Beat bat_beat() {   // 0x06D63E
        if (byte(0x95U) != 0U) {
            const auto who = touching_player();
            if (who >= 0) {
                award(0x6CD56U, static_cast<std::uint32_t>(who));
                leave_with_children();
                return Beat::left;
            }
        }
        return tick() ? Beat::script_end : Beat::on;
    }
    bool bat_gone() {   // 0x06D3AA
        if (!offscreen(0x6CCD2U)) return false;
        leave_with_children();
        return true;
    }
    bool bat_shot() {   // 0x06CD6E
        if (hurt()) {
            byte(0x9DU) = byte(0x58U);
            byte(0x58U) = 0U;
        }
        return bit(0x14U, 7U);
    }
    void bat_flap() {   // 0x06CD98
        const auto pose = rng() & 3U;
        anim(pose == 0U ? 0x6C5C0U : pose == 1U ? 0x6C5A2U : 0x6C584U);
    }
    void bat_setup(std::uint8_t type) {   // 0x06D45A
        byte(0x94U) = type;
        palette(word(0x6CU) != 0U ? 0xB7U : 0x94U);
        byte(0x95U) = word(0x6CU) != 0U ? 1U : 0U;
        if (type == 1U) {
            word(0x86U, word(0x70U));
            word(0x8EU, word(0x72U));
        } else if (type == 2U) {
            word(0x8EU, word(0x6EU));
            word(0x6CU, word(0x28U));
            word(0x6EU, word(0x2CU));
        }
        depth(0xE0EDU);
        lng(0x50U, type == 0U ? 0x6CCF6U : 0x6CCEAU);
        word(0x4EU, difficulty(0xF7880U));
        byte(0x9BU) = 0U;
        byte(0x96U) = 0U;
        byte(0x9DU) = 0U;
        word(0x90U, 0x7FFFU);
    }
    void bat_parameters(std::uint32_t child) {   // 0x06D540
        for (std::uint32_t field = 0x6CU; field <= 0x76U; field += 2U) ram_write_u16(r, child + field, word(field));
    }
    void bat_swarm() {   // 0x06CDE4: +0x6E bats, each with a different one of the five climbs 0x06CD5A
        const auto count = word(0x6EU);
        if (count == 0U || count > 5U) { ok = false; return; }
        for (std::uint32_t k = 0U, taken = 0U; k < count && ok; ++k) {
            const auto bat = spawn_at(0x6CDEEU, 0, 0);
            bat_parameters(bat);
            std::uint16_t climb = 0U;
            do climb = random(5U); while (ok && (taken >> climb & 1U) != 0U);
            taken |= 1U << climb;
            ram_write_u16(r, bat + 0x84U, climb);
        }
        leave();
    }
    void bat_passing(std::uint32_t pc) {
        if (pc == 0x6CDEEU) {
            bat_setup(0U);
            lng(0x7CU, rom32(0x6CD5AU + word(0x84U) * 4U));
            bat_flap();
            lng(0x30U, extend(static_cast<std::uint16_t>(random(0x1E1U) + word(0x70U) - 0xF0U)) << 8U);
            if ((lng(0x30U) & 0x80000000U) == 0U) bit(0x13U, 0U, true);
            set(0x6CE36U);
        }
        lng(0x34U, lng(0x7CU));
        lng(0x7CU, lng(0x7CU) + 0x1400U);
        if (bat_shot()) {
            bat_dies();
            return;
        }
        advance();
        if (!bat_gone()) bat_beat();
    }
    void bat_wait() { word(0x8AU, random(0xDCU) + 0x50U); }   // 0x06D396
    void bat_colony(std::uint32_t pc) {
        if (pc == 0x6CF06U) {   // +0x6E bats in a 17 pixel square
            const auto count = word(0x6EU);
            if (count == 0U || count > 0x20U) { ok = false; return; }
            for (std::uint32_t k = 0U; k < count && ok; ++k) {
                const auto y = static_cast<std::int16_t>(random(0x11U) - 8U);
                const auto x = static_cast<std::int16_t>(random(0x11U) - 8U);
                const auto bat = spawn(0x6D058U).a0;
                ok &= spawn_child_inherit_and_offset_motion_in_work_ram(r, a, bat, x, y).valid;
                bat_parameters(bat);
                ram_write_u16(r, bat + 0x88U, static_cast<std::uint16_t>(random(0x101U) + 0x100U));
            }
            byte(0x9CU) = 0U;
            word(0x92U, random(0x50U) + 0x28U);
            set(0x6CF18U);
        }
        if (word(0x10U) >= ram_read_u16(r, object(0x08U) + 0x10U)) {   // 0x0022B4: none left
            leave();
            return;
        }
        still();   // 0x06D00A: the colony's centre follows the nearest player +0x80 at 2 pixels a frame
        lng(0x80U, 0U);
        const auto pick = nearest();
        if (!pick.none) {
            lng(0x80U, pick.a0);
            const auto way = polar(0x20000U, bat_heading(pick.a0));
            lng(0x30U, way.d0);
            lng(0x34U, way.d1);
        }
        advance();
        word(0x92U, sword(0x92U) - 1 >= 0 ? word(0x92U) - 1U : 0U);
        if (word(0x92U) == 0U && byte(0x9CU) != 0U) {
            spawn_at(0x6CF76U, 0, 0);
            word(0x92U, random(0x50U) + 0x28U);
        }
        byte(0x9CU) = 0U;
    }
    std::uint8_t bat_heading(std::uint32_t player) {   // 0x06D822: toward 0x20 above the player
        return heading(static_cast<std::uint16_t>(ram_read_u16(r, player + 0x3CU) - word(0x3CU)),
                       static_cast<std::uint16_t>(ram_read_u16(r, player + 0x40U) + 0x20U - word(0x40U)));
    }
    void bat_bite(std::uint32_t pc) {   // 0x06CF76: drops from a player the colony has reached
        if (pc == 0x6CF76U) {
            palette(at(0x10FD8FU) == 0U ? 0x3BAU : 0x37AU);   // 0x00373E
            const bool right = (rng() & 0x80U) != 0U;
            bit(0x13U, 0U, right);
            const auto player = ram_read_u32(r, object(0x0CU) + 0x80U);
            if (player != 0x101494U && player != 0x10153CU) { ok = false; return; }
            lng(0x28U, ram_read_u32(r, player + 0x28U));
            lng(0x2CU, ram_read_u32(r, player + 0x2CU));
            word(0x28U, word(0x28U) + (right ? 0xFFF4U : 0xCU));
            word(0x2CU, word(0x2CU) + 0x10U);
            anim(0x6C970U);
            set(0x6CFF2U);
        }
        refresh();
        if (tick()) leave();
    }
    void bat_hitbox(std::uint32_t pc) {   // 0x06D358: a colony bat's second hurtbox; struck, the bat scatters
        if (pc == 0x6D358U) {
            attach_to_parent();
            lng(0x50U, 0x6CD1AU);
            word(0x4EU, 0x7000U);
            set(0x6D376U);
        }
        refresh();
        if (hurt()) {
            at(object(0x0CU) + 0x5EU) = 1U;
            byte(0x58U) = 0U;
        }
    }
    void bat(std::uint32_t pc) {
        bool perch = false, fly = false;
        if (pc == 0x6CE5CU) {
            bat_setup(2U);
            perch = true;
        } else if (pc == 0x6D058U) {
            bat_setup(1U);
            spawn(0x6D358U);
            (word(0x86U) != 0U ? fly : perch) = true;
        } else if (pc == 0x6D13CU) {   // on the wing
            if (byte(0x94U) == 1U) {
                bat_hunts();
                bat_reaches();
            }
            if (byte(0x94U) == 2U) {
                const auto [x, y] = bat_goal();
                const auto near = [](std::uint16_t d) { return static_cast<std::uint16_t>((d & 0x8000U) != 0U ? 0U - d : d) <= 3U; };
                if (near(static_cast<std::uint16_t>(x - word(0x28U))) && near(static_cast<std::uint16_t>(y - word(0x2CU)))) {
                    perch = true;
                } else {   // 0x06D6B8: 0x18 off the straight line
                    const auto aim = heading(static_cast<std::uint16_t>(x - word(0x28U)), static_cast<std::uint16_t>(y - word(0x2CU)));
                    const bool down = ((aim + 0x40U) & 0x80U) != 0U;
                    const auto way = polar(0x10000U, static_cast<std::uint8_t>(down ? aim + 0x18U : aim - 0x18U));
                    lng(0x30U, way.d0);
                    lng(0x34U, way.d1);
                }
            }
            if (!perch) {
                advance();
                if (bat_beat() == Beat::left || bat_gone()) return;
                if (bat_shot()) {
                    bat_dies();
                    return;
                }
                if (byte(0x5EU) == 0U) return;
                const auto way = polar(0x38000U, static_cast<std::uint8_t>(rng() & 0x7FU));   // 0x06D3C0
                lng(0x78U, way.d0);
                lng(0x7CU, way.d1);
                bit(0x13U, 0U, (lng(0x78U) & 0x80000000U) == 0U);
                word(0x8CU, 7U);
                set(0x6D1A8U);
                return;
            }
        } else if (pc == 0x6D1A8U) {   // scattered
            lng(0x30U, lng(0x78U));
            lng(0x34U, lng(0x7CU));
            advance();
            if (bat_beat() == Beat::left) return;
            if (bat_shot()) {
                bat_dies();
                return;
            }
            if (bat_gone()) return;
            word(0x8CU, word(0x8CU) - 1U);
            if (sword(0x8CU) >= 0) return;
            fly = true;
        }
        if (perch) {
            bit(0x13U, 0U, false);
            lng(0x60U, 0U);
            anim(0x6C786U);
            bat_wait();
            set(pc = 0x6D09EU);
        }
        if (pc == 0x6D09EU) {
            stand();
            const auto beat = bat_beat();
            if (beat == Beat::left) return;
            if (beat == Beat::script_end) anim(0x6C786U);
            word(0x8AU, word(0x8AU) - 1U);
            if (sword(0x8AU) < 0) {
                bat_wait();
                anim((rng() & 1U) != 0U ? 0x6C860U : 0x6C7DCU);
            }
            if (bat_gone()) return;
            if (bat_shot()) {
                bat_dies();
                return;
            }
            word(0x90U, word(0x90U) - 1U);
            if (sword(0x90U) >= 0) {
                if (scroll_x() < word(0x8EU)) return;
                word(0x8EU, 0xFFFFU);
            }
            fly = true;
        }
        if (!fly) { ok = false; return; }
        bat_flap();   // 0x06D128
        byte(0x5EU) = 0U;
        if (byte(0x94U) == 2U) {   // 0x06D5F2: another of its points, for 0x3C..0x78 frames once there
            std::uint8_t next = 0U;
            do next = static_cast<std::uint8_t>(random(3U)); while (ok && next == byte(0x96U));
            byte(0x96U) = next;
            bit(0x13U, 0U, static_cast<std::int16_t>(bat_goal().first - word(0x28U)) >= 0);
            word(0x90U, random(0x3DU) + 0x3CU);
        }
        set(0x6D13CU);
    }
    std::pair<std::uint16_t, std::uint16_t> bat_goal() {   // 0x06D710
        const auto point = 0x6CU + (byte(0x96U) & 3U) * 4U;
        return {word(point), word(point + 2U)};
    }
    void bat_hunts() {   // 0x06D66E: at speed +0x88 toward the colony's player
        still();
        const auto player = ram_read_u32(r, object(0x0CU) + 0x80U);
        if (player == 0U) return;
        const auto way = polar(extend(word(0x88U)) << 8U, bat_heading(object_at(player)));
        lng(0x30U, way.d0);
        lng(0x34U, way.d1);
        bit(0x13U, 0U, (way.d0 & 0x80000000U) == 0U);
    }
    std::uint32_t object_at(std::uint32_t address) {
        if (address >= 0x100000U && address <= 0x10FF00U && (address & 1U) == 0U) return address;
        ok = false;
        return a;
    }
    void bat_reaches() {   // 0x06D75C: within 10 pixels across and 0x32 above: it flutters and reports to the colony
        const auto colony = object(0x0CU);
        const auto link = ram_read_u32(r, colony + 0x80U);
        if (link == 0U) return;
        const auto player = object_at(link);
        const auto across = static_cast<std::uint16_t>(ram_read_u16(r, player + 0x3CU) - word(0x3CU));
        if (static_cast<std::uint16_t>((across & 0x8000U) != 0U ? 0U - across : across) > 0xAU) return;
        if (static_cast<std::uint16_t>(word(0x40U) - ram_read_u16(r, player + 0x40U)) > 0x32U) return;
        const auto way = polar(0x40000U, static_cast<std::uint8_t>(rng()));   // 0x06D5D0
        lng(0x30U, lng(0x30U) + way.d0);
        lng(0x34U, lng(0x34U) + way.d1);
        if (at(colony + 0x9CU) == 0U) at(colony + 0x9CU) = 1U;
    }
    void bat_dies() {   // 0x06D1D4; hit class 7 has scripts of its own
        sound(0x10F0U);
        anim(byte(0x9DU) == 7U ? 0x6C6BAU : 0x6C5DAU);
        set(0x6D214U);
    }
    void bat_falls(std::uint32_t pc) {
        const bool burnt = byte(0x9DU) == 7U;
        if (pc == 0x6D214U) {
            refresh();
            if (!tick()) {
                bat_gone();
                return;
            }
            anim(burnt ? 0x6C6F8U : 0x6C62CU);
            still();
            set(0x6D27AU);
            return;
        }
        if (pc == 0x6D27AU) {
            if (!grounded()) {
                fall();
                tick();
                bat_gone();
                return;
            }
            byte(0x99U) = 0xFFU;   // on the ground: one in three hops about
            if ((random(3U) & 0xFFU) == 0U) {
                byte(0x99U) = 8U;
                byte(0x9AU) = 0U;
            }
            init_actor_animation_in_work_ram(r, a, burnt ? 0x6C73AU : 0x6C66EU, bit(0x99U, 7U) ? 0x100U : 0x200U);
            set(0x6D2F6U);
            return;
        }
        if (grounded()) {
            still();   // 0x06D7AA
            if (!bit(0x99U, 7U)) {
                auto step = static_cast<std::uint16_t>(random(7U) - 3U);
                if (static_cast<std::uint8_t>(byte(0x99U) + step) > 0x10U) step = 0U;
                byte(0x99U) = static_cast<std::uint8_t>(byte(0x99U) + step);
                lng(0x30U, static_cast<std::uint32_t>(step) << 16U);
                step = static_cast<std::uint16_t>(random(3U) - 1U);
                if (static_cast<std::uint8_t>(byte(0x9AU) + step) > 1U) step = 0U;
                byte(0x9AU) = static_cast<std::uint8_t>(byte(0x9AU) + step);
                lng(0x34U, static_cast<std::uint32_t>(step) << 16U);
            }
            collide();
        } else {
            if (static_cast<std::int32_t>(lng(0x34U)) > 0) lng(0x34U, 0U);
            lng(0x30U, 0U);
            fall();
        }
        tick();
        byte(0x9BU) = static_cast<std::uint8_t>(byte(0x9BU) + 1U);
        if (byte(0x9BU) >= 0x50U) {
            leave_with_children();
            return;
        }
        if (byte(0x9BU) == 0x28U) bit(0x14U, 3U, true);
        bat_gone();
    }
    void carrier_drops() {   // 0x06D846
        if (byte(0x74U) == 0U) spawn_at(0x6DA90U, 0, -0x14);
        byte(0x74U) = 0xFFU;
    }
    void carrier(std::uint32_t pc) {   // 0x06D87A: a bat that keeps above the player, +0x6C + 0x100 up, and drops its load
        if (pc == 0x6D87AU) {
            byte(0x94U) = 4U;
            byte(0x74U) = 0U;
            word(0x72U, 0U);
            byte(0x75U) = 0U;
            byte(0x76U) = 0U;
            palette(0x142U);
            palette(0x143U);
            anim(0x6C9C2U);
            depth(0xE0EDU);
            word(0x4EU, difficulty(0xF7880U));
            lng(0x50U, 0x6CD02U);
            stop();
            refresh();
            tick();
            lng(0x6EU, extend(difficulty(0xF78A2U)) << 8U);
            lng(0x30U, sword(0x3CU) > 0xA0 ? 0U - lng(0x6EU) : lng(0x6EU));
            set(0x6D922U);
            return;
        }
        if (pc == 0x6D922U) {
            if (static_cast<std::uint16_t>(word(0x3CU) - 0x28U) < 0xF0U) byte(0x76U) = 0xFFU;
            if (word(0x72U) != 0U) word(0x72U, word(0x72U) - 1U);
            if (bat_shot()) {
                pc = 0x6DA46U;
            } else {
                const auto pick = nearest();
                if (!pick.none) {
                    auto gap = static_cast<std::uint16_t>(word(0x3CU) - ram_read_u16(r, pick.a0 + 0x3CU));
                    if ((lng(0x30U) & 0x80000000U) == 0U) {
                        if (static_cast<std::int16_t>(gap) >= 0x30) {
                            lng(0x30U, 0U - lng(0x6EU));
                            gap = static_cast<std::uint16_t>(lng(0x30U));   // D0 is the speed from here on
                        }
                    } else if (static_cast<std::int16_t>(gap) <= -0x30) {
                        lng(0x30U, lng(0x6EU));
                    }
                    if ((gap & 0x8000U) != 0U) gap = static_cast<std::uint16_t>(0U - gap);
                    if (word(0x72U) == 0U && gap <= 4U) {
                        if (byte(0x76U) != 0U && byte(0x75U) != 0U) {
                            pc = 0x6DA08U;
                        } else {
                            word(0x72U, difficulty(0xF78D4U) >> 1U);
                            byte(0x75U) = 0xFFU;
                        }
                    }
                }
            }
            if (pc == 0x6D922U) {
                lng(0x34U, 0U);
                const auto off = static_cast<std::uint16_t>(word(0x40U) - 0x100U - word(0x6CU));
                if (static_cast<std::uint16_t>((off & 0x8000U) != 0U ? 0U - off : off) > 4U)
                    lng(0x34U, (off & 0x8000U) != 0U ? 0x18000U : 0xFFFE8000U);
                advance();
                tick();
                bat_gone();
                return;
            }
        }
        if (pc == 0x6DA08U) {
            byte(0x12U) = byte(0x17U);
            anim(0x6CAA0U);
            byte(0x67U) = 0xFFU;
            carrier_drops();
            set(pc = 0x6DA2EU);
        }
        if (pc == 0x6DA2EU) {
            if (bat_shot()) {
                pc = 0x6DA46U;
            } else {
                advance();
                tick();
                bat_gone();
                return;
            }
        }
        if (pc == 0x6DA46U) {
            byte(0x12U) = byte(0x17U);
            carrier_drops();
            anim(0x6CB1EU);
            byte(0x67U) = 0xFFU;
            sound(0x10F0U);
            set(0x6DA76U);
        }
        refresh();
        if (tick()) leave();
        else bat_gone();
    }
    void carrier_load(std::uint32_t pc) {   // 0x06DA90: it splashes where it lands or strikes
        if (pc == 0x6DA90U) {
            palette(0x143U);
            depth(0x8820U);
            stop();
            anim(0x6CBC0U);
            set(pc = 0x6DAC6U);
        }
        if (pc == 0x6DAC6U) {
            fall();
            if (!grounded() && attack(0x6CD46U) == 0U) {
                tick();
                bat_gone();
                return;
            }
            release_palettes();
            palette(0x4BBU);
            anim(0x6CBF2U);
            byte(0x5FU) = 0xFFU;
            set(0x6DB1EU);
        }
        if (byte(0x5FU) != 0U) attack(0x6CD36U);
        refresh();
        if (tick()) leave();
    }

    // --- Shared by the third area.
    void ground_move() { ok &= run_bounded_grounded_collision_entry_in_work_ram(r, p1, p2, a).has_value(); }   // 0x099EEC
    void air_move() { ok &= run_bounded_airborne_collision_entry_in_work_ram(r, p1, p2, a).has_value(); }      // 0x099D74
    void inherit(std::uint32_t child, std::int16_t dx, std::int16_t dy) {   // 0x0036A0 without a look at the spawn's carry
        ok &= spawn_child_inherit_and_offset_motion_in_work_ram(r, a, child, dx, dy).valid;
    }
    void shake() { ram_write_u32(r, 0x10E7D2U, 0x80000U); }                      // 0x09B132
    void stop_sound(std::uint16_t id) { enqueue_sound(r, 0x0CU); sound(id); }     // 0x0026B6
    void place_on_stage(std::int16_t x, std::int16_t y) {                         // 0x002EA6 under 0x10E76A
        ok &= init_actor_motion_node_integer_in_work_ram(r, a, x, y, 0x10E76AU).valid;
        refresh();
    }
    bool beside(std::uint32_t player, std::uint32_t box_address) {   // 0x0032A8 and 0x0033A2: alive and inside the box
        if (!targetable(player)) return false;
        const auto test = test_actor_target_in_relative_box_in_work_ram(r, a, player, box(box_address));
        ok &= test.valid;
        return !test.outside_carry;
    }
    void one_shot(std::uint32_t next) {   // refresh, animate, leave at the script's end
        if (lng(0U) != next) set(next);
        refresh();
        if (tick()) leave();
    }

    // --- What the player leaves: 0x0963C0 the bandages closing round them (+0x5E tells the player when), 0x096464 dust under
    // the fat form.
    void player_effect(std::uint32_t pc) {
        if (pc == 0x963C0U) {
            palette(0xB0U);
            anim(0x96278U);
            byte(0x5EU) = 0U;
            attach_to_parent();
            sound(0x1085U);
            set(0x963FEU);
        } else if (pc == 0x96464U) {
            anim(0x96426U);
            palette(0x2DU);
            set(0x96488U);
        }
        const bool wrap = lng(0U) == 0x963FEU;
        const auto player = object(0x0CU);
        word(0x1EU, ram_read_u16(r, player + 0x1EU) - (wrap ? 0U : 1U));
        if (wrap) at(player + 0x5EU) = byte(0x5EU);
        refresh();
        if (tick()) leave();
    }

    // --- 0x048172: something buried (+0x6C picks the score, +0x6E not 0 faces left, +0x70 its health): shot once it
    // opens, and a player who touches it then is paid.
    void buried(std::uint32_t pc) {
        const auto cull = [&] { if (offscreen(0x48326U)) set(0x482B4U); };
        const auto struck = [&] {   // 0x0481D0
            if (hurt()) set(0x4820AU);
            byte(0x58U) = 0U;
            if (bit(0x14U, 7U)) set(0x4826AU);
            cull();
        };
        switch (pc) {
        case 0x48172U:
            snap_to_floor();
            if (word(0x6EU) == 0U) bit(0x13U, 0U, true);
            lng(0x50U, 0x48336U);
            word(0x4EU, word(0x70U));
            palette(0x104U);
            depth(0x1001U);
            anim(0x4835AU);
            set(0x481C4U);
            [[fallthrough]];
        case 0x481C4U:
            refresh();
            tick();
            struck();
            break;
        case 0x4820AU:
            anim(0x48366U);
            set(0x48220U);
            [[fallthrough]];
        case 0x48220U:
            refresh();
            if (tick()) set(0x48238U);
            struck();
            break;
        case 0x48238U:
            anim(0x483B8U);
            set(0x4824EU);
            [[fallthrough]];
        case 0x4824EU:
            refresh();
            tick();
            for (const std::uint32_t slot : {1U, 0U}) {   // 0x0482BC
                word(0x72U, slot);
                if (!beside(slot == 0U ? 0x101494U : 0x10153CU, 0x4832EU)) continue;
                award(word(0x6CU) == 0U ? 0x48352U : 0x48356U, slot, false);
                set(0x4826AU);
                break;
            }
            cull();
            break;
        case 0x4826AU:
            anim(0x483E2U);
            set(0x48280U);
            [[fallthrough]];
        case 0x48280U:
            refresh();
            if (!tick()) {
                cull();
                break;
            }
            attack(0x48342U);
            release_palettes();
            sound(0x1022U);
            set(0x5126U);
            run_handler();
            break;
        default: leave(); break;
        }
    }

    // --- 0x04900E: the runner with a sack. +0x6E his loot table (0x0F7820), +0x70 how many he still tosses, +0x74 the
    // way he has left to run, +0x7A the items' time. Shot he tosses one, and flees from a player who comes near.
    void runner_moves() {   // 0x0492D6
        stand();
        if (grounded()) {
            slide();
            return;
        }
        fall();
        if (grounded()) still();
    }
    std::uint32_t runner_tosses() {   // 0x049436
        const auto pick = rng() & 7U;
        const auto kind = need(read_p1_or_ram_u8(r, p1, rom32(0xF7820U + word(0x6EU) * 4U) + pick)) & 0x7FU;
        const auto drop = item(bit(0x13U, 0U) ? 0xCU : 0xFFF4U, word(0x7CU), static_cast<std::uint16_t>(kind), word(0x7AU));
        at(drop + 0x1CU) = 0x18U;
        at(drop + 0x1DU) = 0x18U;
        return drop;
    }
    void runner_throws() {   // 0x0493C0
        const auto drop = runner_tosses();
        const auto speed = (word(0x70U) & 7U) << 15U;
        ram_write_u32(r, drop + 0x34U, 0x30000U + speed);
        ram_write_u32(r, drop + 0x30U, bit(0x13U, 0U) ? speed : 0U - speed);
    }
    bool runner_alarmed() {   // 0x049360
        if (bit(0x14U, 0U)) return true;
        for (std::uint32_t slot = 0U; slot < 2U; ++slot) {
            if (!beside(slot == 0U ? 0x101494U : 0x10153CU, 0x494A2U)) continue;
            const auto count = 0x105BDAU + slot * 4U;   // 0x04A48A
            ram_write_u16(r, count, static_cast<std::uint16_t>(ram_read_u16(r, count) + 1U));
            at(count + 2U) = static_cast<std::uint8_t>(at(count + 2U) + 1U);
            return true;
        }
        return false;
    }
    void runner_turns() { if (bit(0x13U, 0U)) lng(0x60U, 0U - lng(0x60U)); }   // 0x04934A
    void runner(std::uint32_t pc) {
        const auto common = [&] {   // the end of 0x049094 and 0x049102
            if (runner_alarmed()) set(0x4916EU);
            if (lng(0x74U) == 0U) set(0x491CEU);
        };
        if (pc == 0x4900EU) {
            bit(0x13U, 0U, word(0x6CU) != 0U);
            lng(0x74U, static_cast<std::uint32_t>(word(0x72U)) << 16U);
            snap_to_floor();
            lng(0x50U, 0x49486U);
            depth(0x8820U);
            palette(0x9BU);
            word(0x7AU, difficulty(0xF780EU));
            lng(0x60U, 0U);
            anim(0x494EAU);
            set(pc = 0x49094U);
        } else if (pc == 0x490CEU) {
            word(0x78U, difficulty(0xF77FCU));
            anim(rom32(0x494AAU + (byte(0x7EU) & 0x1FU) * 4U));
            set(pc = 0x49102U);
        } else if (pc == 0x49158U || pc == 0x4916EU) {
            const auto pick = pc == 0x49158U ? nearest() : Pick{0U, false};
            if (!pick.none) {
                const bool left = pc == 0x49158U ? static_cast<std::int16_t>(ram_read_u16(r, pick.a0 + 0x3CU)) > sword(0x3CU)
                                                 : sword(0x3CU) > 0xA0;
                bit(0x13U, 0U, !left);
            }
            lng(0x60U, 0U);
            anim(0x497C6U);
            set(pc = 0x491A2U);
        } else if (pc == 0x491BAU || pc == 0x491CEU) {
            if (pc == 0x491CEU) {
                word(0x7CU, 0x20U);
                word(0x70U, 1U);
                runner_throws();
            }
            anim(pc == 0x491BAU ? 0x4983CU : 0x4985AU);
            bit(0x13U, 0U, static_cast<std::int16_t>(ram_read_u16(r, nearest().a0 + 0x3CU)) <= sword(0x3CU));
            stop();
            set(pc = 0x4921CU);
        } else if (pc == 0x49236U) {
            const auto speed = extend(difficulty(0xF77EAU)) << 8U;
            lng(0x60U, bit(0x13U, 0U) ? speed : 0U - speed);
            word(0x78U, 0x1EU);
            anim(0x49892U);
            set(pc = 0x49272U);
        } else if (pc == 0x492CEU) {
            leave();
            return;
        }
        if (pc == 0x4921CU) collide();
        else runner_moves();
        const bool ended = tick();
        switch (pc) {
        case 0x49094U:
            if (hurt()) set(0x490CEU);
            common();
            break;
        case 0x49102U:
            word(0x78U, word(0x78U) - 1U);
            if (sword(0x78U) <= 0) {
                word(0x78U, difficulty(0xF77FCU));
                word(0x7CU, 8U);   // 0x049412
                if (sword(0x70U) <= 0) {
                    set(0x49158U);
                } else {
                    runner_tosses();
                    word(0x70U, word(0x70U) - 1U);
                }
            }
            common();
            break;
        case 0x491A2U: if (ended) set(0x491BAU); break;
        case 0x4921CU: if (ended) set(0x49236U); break;
        case 0x49272U:
            if (bit(0x14U, 0U)) {
                bit(0x14U, 3U, true);
                word(0x78U, word(0x78U) - 1U);
                if (sword(0x78U) <= 0) set(0x492CEU);
            }
            break;
        default: ok = false; return;
        }
        if (offscreen(0x4949AU, false)) set(0x492CEU);
        if (offscreen(0x49492U)) set(0x492CEU);
    }

    // --- 0x064A94: a man who cannot be hurt, only wrapped up by a mummy.
    void bystander(std::uint32_t pc) {
        switch (pc) {
        case 0x64A94U:
            byte(0x76U) = byte(0x67U);
            byte(0x67U) = 0xFFU;
            word(0x72U, word(0x6CU));
            word(0x74U, word(0x6EU));
            word(0x6CU, 0U);
            word(0x6EU, 0U);
            word(0x70U, 0U);
            palette(0x105U);
            depth(0x8820U);
            anim(0x648FEU);
            lng(0x50U, 0x64A88U);
            lng(0x60U, 0U);
            word(0x4EU, 0x64U);
            snap_to_floor();
            set(0x64B00U);
            [[fallthrough]];
        case 0x64B00U:
            slide_or_fall();
            if (hurt()) {
                if (byte(0x58U) == 0x10U) {
                    byte(0x67U) = byte(0x76U);
                    set(0x64B52U);
                }
                byte(0x58U) = 0U;
                word(0x4EU, 0x64U);
                bit(0x14U, 7U, false);
            }
            break;
        case 0x64B52U:
            place(spawn(0x14B66U).a0, 0U, 0U);
            byte(0x7AU) = 2U;
            set(0x64B78U);
            [[fallthrough]];
        case 0x64B78U:
            slide_or_fall();
            tick();
            if (byte(0x7AU) == 3U) becomes_mummy();
            break;
        default: ok = false; return;
        }
        tick();
        if (offscreen(0x64A80U)) leave();
    }

    // --- 0x071DCA: sand pouring in along the shaft until the scroll reaches +0x6E, every +0x72 frames two streams or, each
    // +0x78 times, one. The bits of +0x6C pick each stream's look.
    void sandfall() {
        if (lng(0U) == 0x71DCAU) {
            depth(0xE0EFU);
            bit(0x13U, 0U, false);
            word(0x72U, difficulty(0xF974EU));
            word(0x74U, word(0x72U));
            word(0x78U, difficulty(0xF9790U));
            word(0x7AU, 0U);
            set(0x71E0CU);
        }
        if (scroll_x() >= word(0x6EU)) {
            leave_with_children();
            return;
        }
        word(0x74U, word(0x74U) - 1U);
        if (sword(0x74U) >= 0) return;
        word(0x74U, word(0x72U));
        refresh();
        if (offscreen(0x72822U, false)) return;
        const auto stream = [&](std::int16_t dx, std::int16_t dy, unsigned look) {
            ram_write_u16(r, spawn_at(0x71F20U, dx, dy) + 0x70U, static_cast<std::uint16_t>(word(0x6CU) >> look & 1U));
        };
        const auto single = word(0x78U);
        if (single != 0U) word(0x7AU, word(0x7AU) + 1U);
        if (single != 0U && word(0x7AU) == single) {
            word(0x7AU, 0U);
            stream(0, 0, 1U);
        } else {
            stream(-0x14, -5, 2U);
            stream(0x14, 5, 0U);
        }
        sound(0x10EEU);
    }
    void sand_stream(std::uint32_t pc) {
        if (pc == 0x71F20U) {
            anim(rom32(0x72488U + word(0x70U) * 4U));
            palette(0x4BBU);
            word(0x76U, 0xFFFFU);
            set(0x71F56U);
        }
        refresh();
        if (tick()) leave();
        else if (sword(0x76U) >= 0) attack(rom32(rom32(0x727C2U + word(0x70U) * 4U) + word(0x76U) * 4U));
    }

    // --- 0x071F96: rocks from above. The first (0x072032) lands and breaks the floor open; from then on one (0x0721F6)
    // falls through every +0x6C frames.
    void rockfall(std::uint32_t pc) {
        if (pc == 0x71F96U) {
            word(0x6CU, difficulty(0xF97D2U));
            word(0x6EU, word(0x6CU));
            byte(0x72U) = 0U;
            inherit(spawn(0x72032U, 0U).a0, 0, 0);
            set(pc = 0x71FD0U);
        }
        if (pc == 0x71FD0U) {
            if (byte(0x72U) == 0U) return;
            set(0x71FE0U);
        }
        const auto left = word(0x6EU);
        word(0x6EU, left - 1U);
        if (left != 0U) return;
        stand();
        word(0x6EU, word(0x6CU));
        if (offscreen(0x7282AU, false)) leave();
        else spawn_at(0x721F6U, 0, 0);
    }
    void rock(std::uint32_t pc) {
        const auto after = [&](std::uint32_t next) {   // counts +0x70 down; true below 0
            stand();
            tick();
            const auto left = word(0x70U);
            word(0x70U, left - 1U);
            if (left == 0U) set(next);
            return left == 0U;
        };
        bool falling = false;
        if (pc == 0x72032U || pc == 0x721F6U) {   // 0x072252
            depth(0x1001U);
            palette(0x4BAU);
            anim(0x7264CU);
            bit(0x13U, 0U, false);
            lng(0x30U, 0U);
            lng(0x34U, 0xFFFFA000U);
            bit(0x14U, 6U, true);
            word(0x4EU, 0x7FFFU);
            byte(0x73U) = 0U;
            set(pc = pc == 0x72032U ? 0x7203CU : 0x72200U);
        } else if (pc == 0x72056U) {
            anim(0x726F2U);
            byte(0x73U) = 0xFFU;
            set(pc = 0x72070U);
        } else if (pc == 0x72090U) {
            sound(0x1035U);
            shake();
            spawn_at(0x72156U, 0, 0, 0x2CU);
            word(0x70U, 1U);
            word(0x26U, 0U);
            byte(0x73U) = 0U;
            set(pc = 0x720D6U);
        } else if (pc == 0x7211CU) {
            word(0x70U, 2U);
            set(pc = 0x72128U);
        } else if (pc == 0x7221AU || pc == 0x7222EU) {
            if (pc == 0x7221AU) {
                anim(0x726F2U);
                byte(0x73U) = 0xFFU;
            }
            stop();
            set(pc = 0x7223AU);
        }
        switch (pc) {
        case 0x7203CU: case 0x72200U:
            advance();
            if (tick()) set(pc == 0x7203CU ? 0x72056U : 0x7221AU);
            falling = pc == 0x72200U;
            break;
        case 0x72070U:
            fall();
            tick();
            if (bit(0x13U, 7U)) set(0x72090U);
            break;
        case 0x720D6U:
            if (after(0x7211CU)) {
                emitter(0x7283AU);
                emitter(0x7284CU);
                spawn(0x72192U);
            }
            break;
        case 0x72128U:
            if (after(0x7222EU)) {
                at(object(0x0CU) + 0x72U) = 1U;
                redraw(0x10C538U, 0xC7A72U, 6, 3, 0x1A, 0x25, 1, 1);   // 0x0C8006: the hole in the floor
                redraw(0x10C538U, 0xC7A72U, 7, 1, 0x19, 0x22, 0, 4);
                redraw(0x10C538U, 0xC7A72U, 6, 2, 0x1A, 0x21, 1, 5);
                redraw(0x10C538U, 0xC7A72U, 5, 2, 0x1B, 0x1F, 2, 7);
                redraw(0x10C538U, 0xC7A72U, 4, 1, 0x1B, 0x1D, 2, 9);
            }
            break;
        case 0x7223AU:
            lng(0x34U, lng(0x34U) - 0x5000U);
            advance();
            tick();
            falling = true;
            break;
        default: ok = false; return;
        }
        if (falling && offscreen(0x7282AU)) {
            leave();
            return;
        }
        if (byte(0x73U) != 0U) attack(0x72806U);
        hurt();
    }
    void rock_effect(std::uint32_t pc) {
        if (pc == 0x72156U || pc == 0x7217AU) {   // dust
            if (pc == 0x72156U) {
                palette(0x204U);
                anim(0x6CFCU);
                set(0x7217AU);
            }
            stand();
            if (tick()) leave();
            return;
        }
        if (pc == 0x72192U) {   // light through the hole
            palette(0x456U);
            anim(0x727B6U);
            ok &= init_actor_motion_node_integer_in_work_ram(r, a, 0x10, -0x58, object(0x0CU) + 0x28U).valid;
            refresh();
            word(0x1EU, ram_read_u16(r, object(0x0CU) + 0x1EU) - 1U);
            set(0x721D2U);
        }
        refresh();
        tick();
        if (offscreen(0x72832U)) leave();
    }

    // --- 0x0722D2: the statue that rises once 0x105CD6 is set (0x07247A) and opens the way to the last area.
    void statue(std::uint32_t pc) {
        if (pc == 0x72416U || pc == 0x72452U) {   // its front half
            if (pc == 0x72416U) {
                depth(0U);
                palette(0x44BU);
                bit(0x13U, 2U, true);
                bit(0x13U, 0U, false);
                anim(0x727AAU);
                set(0x72452U);
            }
            refresh();
            tick();
            return;
        }
        if (pc == 0x722D2U) {
            place_on_stage(sword(0x28U), sword(0x2CU));
            spawn_at(0x72416U, 0, 0);
            depth(0U);
            palette(0x445U);
            bit(0x13U, 0U, false);
            anim(0x7279EU);
            at(0x105CD6U) = 0U;
            set(pc = 0x72342U);
        }
        if (pc == 0x72342U || pc == 0x72350U) {
            if (pc == 0x72342U && at(0x105CD6U) != 0U) set(0x7235EU);
            refresh();
            tick();
            return;
        }
        if (pc == 0x7235EU) {
            redraw(0x10C538U, 0x549C6U, 8, 0xA, 0xA2, 0x2F);   // 0x054C90
            sound(0x103BU);
            const auto exit = spawn(0x54850U).a0;
            ram_write_u32(r, exit + 0x38U, 0x10E76AU);
            ram_write_u32(r, exit + 0x28U, 0x0AA00000U);
            ram_write_u32(r, exit + 0x2CU, 0x02800000U);
            ram_write_u32(r, exit + 0x6CU, 0x54C88U);
            ram_write_u16(r, exit + 0x70U, 0xAC0U);
            spawn_at(0x72156U, -8, -0x40, 0x2CU);
            word(0x6CU, word(0x2CU));
            lng(0x30U, 0U);
            lng(0x34U, 0x40000U);
            set(pc = 0x723A2U);
        }
        if (pc == 0x723A2U) {
            advance();
            tick();
            if (static_cast<std::int16_t>(word(0x2CU) - word(0x6CU)) >= 0x50) set(0x723C6U);
            return;
        }
        if (pc == 0x723C6U) {
            byte(0x6EU) = 0U;
            set(0x723D0U);
        }
        const auto count = static_cast<std::uint16_t>(word(0x6EU) + 1U);   // one jolt
        word(0x6EU, count);
        if (count < 0x19U) set(0x72350U);
        const auto y = lng(0x2CU);
        lng(0x2CU, y + (extend(p2_word(0x1E0086U + ((static_cast<std::uint32_t>(count) << 7U) & 0xFFU))) << 8U));
        refresh();
        tick();
        lng(0x2CU, y);
    }
    std::uint16_t p2_word(std::uint32_t off) {   // the original sees offsets 0x100000.. at 0x200000.., bank 1
        if (off + 2U > p2.size()) { ok = false; return 0U; }
        return static_cast<std::uint16_t>(p2[off] << 8U | p2[off + 1U]);
    }

    // --- The shaft: 0x0C8176 a light until the scroll reaches +0x6C, 0x0C8242 the wall drawn ahead of the camera, three
    // rows of blocks at a time, each a pattern from the lists 0x0F0F4A, 0x0224E6 and 0x0224F6 (0x0208A8).
    void shaft_light(std::uint32_t pc) {
        if (pc == 0xC8176U) {
            depth(0U);
            palette(0x46CU);
            anim(rom32(0xC81EAU + word(0x6EU) * 4U));
            set(0xC81C2U);
        }
        refresh();
        tick();
        if (scroll_x() >= word(0x6CU)) leave();
    }
    std::uint8_t shaft_pattern() {   // 0x0208A8
        for (int guard = 0; guard < 4; ++guard) {
            const auto list = ram_read_u32(r, 0x105BD2U);
            const auto pattern = list == 0U ? std::uint8_t{0xFFU} : need(read_p1_or_ram_u8(r, p1, list));
            const auto round = static_cast<std::int16_t>(ram_read_u16(r, 0x105BD6U));
            if (list != 0U && pattern != 0xFFU) {
                ram_write_u32(r, 0x105BD2U, list + 1U);
                if (round >= 1) ram_write_u16(r, 0x105BD6U, static_cast<std::uint16_t>(std::min<int>(round + 1, 0x100)));
                at(0x105BD9U) = pattern;
                at(0x105BD8U) = 1U;
                return pattern;
            }
            const auto pick = (rng() & 3U) * 4U;
            if (round < 0) ram_write_u16(r, 0x105BD6U, 1U);
            ram_write_u32(r, 0x105BD2U, rom32((round == 0 ? 0x224F6U : 0x224E6U) + pick));
        }
        ok = false;
        return 0U;
    }
    void shaft_wall() {
        for (int guard = 0; guard < 64 && ok; ++guard) {
            const auto row = ram_read_u16(r, 0x10E810U);
            if (static_cast<std::int16_t>((ram_read_u16(r, 0x10E794U) >> 4U) - 0x53U - row) < 0) return;
            const auto pattern = shaft_pattern();
            const auto kind = pattern < 0xDU ? pattern : 0xBU;   // 0x0C80F6
            ram_write_u16(r, 0x10E810U, static_cast<std::uint16_t>(row + 3U));
            redraw(0x10C538U, 0xC7A5AU, 0x18, 3, 0x10, static_cast<std::int16_t>(row + 0x66U), 0x10,
                   static_cast<std::int16_t>(kind * 3U));
        }
        ok = false;
    }

    // --- 0x020958, the machine that follows the players up the shaft. Its seventeen or so parts 0x0215E0 are respawned with
    // every pose (+0x86 counts the poses). +0x82 (0..3) is how far they stand apart, +0x7E..+0x80 the clock of that; +0x8A
    // the palette they blink with. +0x8D: bit 3 the shaft scrolls, 4 it holds back, 5 it will rise, 6 the wall pattern has
    // been told to change, 7 at half its health. +0x72 counts each state down.
    static bool minus_or_zero(std::uint8_t v) { return static_cast<std::int8_t>(v) <= 0; }
    void hold_at(std::uint16_t y) {   // refresh, move to screen Y `y`, refresh
        refresh();
        word(0x2CU, word(0x2CU) + y - word(0x40U));
        refresh();
    }
    void hold_here() { hold_at(word(0x40U)); }   // stay on the screen while the shaft scrolls
    void spread_clock() {   // 0x021EB0
        byte(0x7EU) = 1U;
        byte(0x7FU) = 1U;
        byte(0x80U) = 0U;
    }
    bool spread_beat() {
        byte(0x7EU) = static_cast<std::uint8_t>(byte(0x7EU) - 1U);
        if (!minus_or_zero(byte(0x7EU))) return false;
        byte(0x7EU) = byte(0x7FU);
        return true;
    }
    bool spread_opens() {   // 0x021EC2: true once it is open
        if (!spread_beat()) return false;
        byte(0x82U) = static_cast<std::uint8_t>(byte(0x82U) + 1U);
        if (static_cast<std::int8_t>(byte(0x82U)) < 4) return false;
        byte(0x82U) = 3U;
        return true;
    }
    bool spread_shuts() {   // 0x021EF8
        if (!spread_beat()) return false;
        byte(0x82U) = static_cast<std::uint8_t>(byte(0x82U) - 1U);
        if (!minus_or_zero(byte(0x82U))) return false;
        byte(0x82U) = 0U;
        return true;
    }
    bool spread_cycle() {   // 0x021F2C: the list 0x021F8E; true at its end
        if (byte(0x80U) == 0U) byte(0x80U) = 1U;
        if (!spread_beat()) return false;
        for (int guard = 0; guard < 0x40; ++guard) {
            const auto step = byte(0x80U);
            byte(0x80U) = static_cast<std::uint8_t>(step + 1U);
            const auto value = p1[0x21F8EU + (step & 0x1FU)];
            if ((value & 0x80U) == 0U) {
                byte(0x82U) = value;
                return false;
            }
            if (value == 0xFFU) {
                byte(0x80U) = 0U;
                return true;
            }
            emitter(0x22506U);   // 0x022216
        }
        ok = false;
        return false;
    }
    void pose(std::uint32_t list) {   // 0x02209A
        byte(0x86U) = static_cast<std::uint8_t>(byte(0x86U) + 1U);
        for (int guard = 0; guard < 0x40; ++guard, ++list) {
            const std::uint32_t kind = p1[list];
            if (kind == 0xFFU) return;
            const auto record = 0x222DCU + kind * 8U;
            const auto part = spawn_at(0x215E0U, 0, 0, p1[record + 7U] == 0U ? 0x1DU : 0xEU);
            at(part + 0x85U) = static_cast<std::uint8_t>(kind);
            at(part + 0x86U) = byte(0x86U);
            ram_write_u16(r, part + 0x78U, rom16(record));
            ram_write_u16(r, part + 0x7AU, rom16(record + 2U));
            for (std::uint32_t k = 0U; k < 3U; ++k) at(part + 0x87U + k) = p1[record + 4U + k];
        }
        ok = false;
    }
    void blink(unsigned frame_bit) {   // 0x021CA8 / 0x021CD4
        const bool second = (ram_read_u16(r, 0x10000EU) >> frame_bit & 1U) != 0U;
        byte(0x8AU) = second ? 2U : 1U;
        byte(0x12U) = byte(second ? 0x19U : 0x18U);
    }
    void untouched() {
        bit(0x14U, 7U, false);
        byte(0x5AU) = 0U;
    }
    std::uint16_t boss_choice() {   // 0x021F9E: the next of 0 wait, 1 orbs, 2 rise, 3 beam
        const bool weak = bit(0x8DU, 7U);
        if (bit(0x8DU, 6U)) {
            if (static_cast<std::int16_t>(ram_read_u16(r, 0x105BD6U)) > 6) {
                bit(0x8DU, 6U, false);
                ram_write_u16(r, 0x105BD6U, 0U);   // 0x020948
                return 3U;
            }
        } else if (static_cast<std::int8_t>(byte(0x8BU)) >= 0x3C) {
            byte(0x8BU) = 0x3CU;
        } else {
            const auto choice = static_cast<std::uint16_t>(difficulty(weak ? 0xF0EBAU : 0xF0E86U) & 3U);
            bit(0x8DU, 5U, true);
            if (choice != 3U) return choice;
            if (ram_read_u16(r, 0x105BD6U) == 0U) ram_write_u16(r, 0x105BD6U, 0xFFFFU);   // 0x020934
            bit(0x8DU, 6U, true);
            return 0U;
        }
        const auto choice = difficulty(weak ? 0xF0ED4U : 0xF0EA0U);
        if (choice == 2U) bit(0x8DU, 5U, false);
        return choice;
    }
    void orb(std::int16_t dx, std::int16_t dy, std::uint32_t handler, int angle = -1) {   // 0x02214E, 0x02217C, 0x0221E2
        const auto child = spawn_at(handler, dx, dy);
        at(child + 0x8DU) = byte(0x8DU);
        if (angle >= 0) at(child + 0x83U) = static_cast<std::uint8_t>(angle);
    }
    void boss_climb_sound() {   // 0x02223C
        if (static_cast<std::int16_t>(scroll_x() - word(0x76U)) <= 0x30) return;
        sound(0x103CU);
        word(0x76U, word(0x76U) + 0x30U);
    }
    void boss(std::uint32_t pc) {
        const auto counted = [&](std::uint32_t next) {
            word(0x72U, word(0x72U) - 1U);
            const bool over = sword(0x72U) <= 0;
            if (over && next != 0U) set(next);
            return over;
        };
        const auto rises = [&](std::uint32_t next) {   // until the time, the height +0x74 or screen Y 0x160 is reached
            counted(next);
            if (sword(0x40U) >= sword(0x74U)) set(next);
            if (sword(0x40U) >= 0x160) set(next);
        };
        const auto shut = [&](std::uint32_t next) {
            lng(0x34U, 0U);
            stop();
            spread_clock();
            word(0x72U, 6U);
            anim(0x2258EU);
            set(next);
        };
        const auto shutting = [&](std::uint32_t next) {
            word(0x72U, word(0x72U) - 1U);
            if (spread_shuts() && sword(0x72U) <= 0) set(next);
        };
        const auto falls_back = [&](std::uint32_t next) {
            stop();
            spread_clock();
            bit(0x8DU, 4U, true);
            anim(0x2258EU);
            hold_here();
            set(next);
        };
        const auto opening = [&] {
            if (sword(0x40U) <= 0xF0) {
                bit(0x8DU, 4U, false);
                hold_at(0xF0U);
            }
            if (spread_opens() && sword(0x40U) <= 0xF0) set(0x20BBAU);
        };
        bool strike = true;   // 0x021274 rather than 0x02127E
        if (pc == 0x20958U) {
            depth(0x8838U);
            const auto tune = spawn(0xD7AA8U, 0U);   // 0x0D7A80
            if (tune.made) ram_write_u16(r, tune.a0 + 0x70U, 0x27U);
            word(0x76U, scroll_x());
            snap_to_floor();
            stop();
            collide();
            word(0x2CU, word(0x2CU) + 0x60U - word(0x40U));
            refresh();
            byte(0x81U) = 0U;
            byte(0x82U) = 3U;
            lng(0x50U, 0x22264U);
            word(0x4EU, difficulty(0xF0A6EU));
            word(0x7CU, word(0x4EU) >> 1U);
            palette(0x57U);
            palette(0x5BU);
            palette(0xB2U);
            byte(0x12U) = byte(0x17U);
            flash_palette(0x59U);
            lng(0x6CU, rom32(0x224F6U));
            word(0x72U, 0x38U);
            word(0x74U, 0x140U);
            lng(0x34U, 0x80000U);
            pose(0x2249CU);
            anim(0x226AAU);
            sound(0x1020U);
            hold_here();
            set(pc = 0x20A58U);
        }
        if (pc == 0x20C10U) {   // waits, then chooses
            word(0x72U, word(0x72U) - 1U);
            if (spread_cycle() && sword(0x72U) <= 0) {
                pc = rom32(0x20BAAU + (boss_choice() & 3U) * 4U);
            } else {
                hold_at(0xF0U);
                attack(0x2228CU);
                strike = false;
            }
        }
        const bool weak = bit(0x8DU, 7U);
        switch (pc) {
        case 0x20C10U: break;
        case 0x20A58U:
            advance();
            if (sword(0x40U) < 0x60) hold_at(0x60U);
            rises(0x20ABAU);
            strike = false;
            break;
        case 0x20ABAU: shut(0x20AE4U); [[fallthrough]];
        case 0x20AE4U:
            shutting(0x20B04U);
            strike = false;
            break;
        case 0x20B04U: falls_back(0x20B46U); [[fallthrough]];
        case 0x20B46U:
            refresh();
            opening();
            strike = false;
            break;
        case 0x20BBAU:
            pose(0x2249CU);
            word(0x72U, difficulty(weak ? 0xF0F00U : 0xF0EEEU));
            byte(0x8AU) = 0U;
            byte(0x12U) = byte(0x17U);
            spread_clock();
            anim(0x2258EU);
            set(0x20C10U);
            run_handler();   // 0x020C10 follows in the same frame
            return;
        case 0x20C4CU:
            pose(0x2249CU);
            spread_clock();
            word(0x72U, weak ? 0xFU : 0x1EU);
            hold_at(0xF0U);
            set(0x20C90U);
            [[fallthrough]];
        case 0x20C90U:   // trembles before it rises
            if ((rng() & 1U) == 0U) {
                const auto step = sword(0x40U) >= 0xD0 ? 0xFFFEU : 2U;
                word(0x2CU, word(0x2CU) + step);
                word(0x40U, word(0x40U) + step);
            }
            counted(0x20CDEU);
            attack(0x2228CU);
            strike = false;
            break;
        case 0x20CDEU: {
            const bool high = bit(0x8DU, 5U);
            word(0x72U, difficulty(high ? 0xF0B8AU : 0xF0C22U));
            word(0x74U, difficulty(high ? 0xF0B16U : 0xF0BAEU));
            lng(0x34U, extend(difficulty(high ? 0xF0B58U : 0xF0BF0U)) << 8U);
            pose(0x2249CU);
            anim(weak ? 0x226AAU : 0x2264AU);
            sound(0x1020U);
            hold_here();
            set(0x20DAEU);
            [[fallthrough]];
        }
        case 0x20DAEU:
            advance();
            if (sword(0x40U) < 0xF0) hold_at(0xF0U);
            rises(0x20E10U);
            break;
        case 0x20E10U: shut(0x20E3AU); [[fallthrough]];
        case 0x20E3AU: shutting(0x20E5AU); break;
        case 0x20E5AU:
            falls_back(0x20EA4U);
            lng(0x34U, 0xFFFC8000U);
            [[fallthrough]];
        case 0x20EA4U:
            advance();
            if (sword(0x40U) <= 0xF0) lng(0x34U, 0U);
            opening();
            break;
        case 0x20EF6U:   // the beam: loads, fires, cools
            pose(0x224A4U);
            word(0x72U, difficulty(weak ? 0xF0AE2U : 0xF0AB0U));
            anim(0x225BAU);
            sound(0x1099U);
            set(0x20F48U);
            [[fallthrough]];
        case 0x20F48U:
            hold_at(0xF0U);
            counted(0x20F88U);
            blink(1U);
            untouched();
            break;
        case 0x20F88U: case 0x20FAAU: case 0x20FBAU:
            if (pc == 0x20F88U) {
                screen_flash(1U);
                pose(0x224B6U);
                word(0x72U, 2U);
                set(0x20FAAU);
            } else if (pc == 0x20FAAU) {
                screen_flash(0U);
                set(0x20FBAU);
            }
            hold_at(0xF0U);
            counted(0x21004U);
            blink(0U);
            attack(0x2229CU);
            untouched();
            strike = false;
            break;
        case 0x21004U:
            sound(0x109CU);
            spawn_at(0x21692U, 0, -0x20);
            shake();
            word(0x72U, 0x1EU);
            set(0x21046U);
            [[fallthrough]];
        case 0x21046U:
            hold_at(0xF0U);
            counted(0x21086U);
            blink(0U);
            untouched();
            strike = false;
            break;
        case 0x21086U:
            pose(0x224CEU);
            word(0x72U, weak ? 0xFU : 0x1EU);
            set(0x210AEU);
            [[fallthrough]];
        case 0x210AEU:
            hold_at(0xF0U);
            counted(0x20BBAU);
            blink(1U);
            untouched();
            break;
        case 0x210EEU:
            spread_clock();
            pose(0x2249CU);
            word(0x72U, 0xFU);
            set(0x21106U);
            [[fallthrough]];
        case 0x21106U:
            hold_at(0xF0U);
            counted(0x2113AU);
            spread_cycle();
            break;
        case 0x2113AU: case 0x21158U: case 0x211CEU: {   // +0x81 orbs: one at a time, or two from its sides
            if (pc == 0x2113AU) {
                const bool sides = (rng() & 1U) != 0U;
                byte(0x81U) = static_cast<std::uint8_t>(difficulty(sides ? 0xF0E02U : 0xF0CB8U));
                pc = sides ? 0x211CEU : 0x21158U;
            }
            const bool sides = pc == 0x211CEU;
            word(0x72U, difficulty(sides ? 0xF0E44U : 0xF0CFAU));
            byte(0x81U) = static_cast<std::uint8_t>(byte(0x81U) - (sides ? 2U : 1U));
            if (!sides) {
                orb(0, 0x10, 0x217CEU);
            } else if (bit(0x81U, 7U)) {
                orb(0x30, 0x10, 0x2185AU, 0x20);
            } else {
                orb(-0x40, 0x10, 0x2185AU, 0x60);
                orb(0x28, 0x10, 0x2185AU, 0x20);
            }
            set(pc = sides ? 0x211FCU : 0x21176U);
            [[fallthrough]];
        }
        case 0x21176U: case 0x211FCU:
            hold_at(0xF0U);
            if (counted(0U)) set(minus_or_zero(byte(0x81U)) ? 0x21244U : pc == 0x21176U ? 0x21158U : 0x211CEU);
            spread_cycle();
            break;
        case 0x21244U: set(0x2124AU); [[fallthrough]];
        case 0x2124AU:
            hold_at(0xF0U);
            if (spread_cycle()) set(0x20BBAU);
            break;
        default: ok = false; return;
        }
        if (strike) attack(0x2227CU);
        tick();
        if (sword(0x4EU) < sword(0x7CU)) bit(0x8DU, 7U, true);
        ram_write_u16(r, 0x10E7BCU, bit(0x8DU, 4U) ? 0x110U : 0x1A0U);
        ram_write_u32(r, 0x1013B0U, 0xA0000U);   // 0x08FE44
        const bool scrolls = ram_read_u32(r, 0x10E79CU) != 0U;
        bit(0x8DU, 3U, scrolls);
        byte(0x8BU) = scrolls ? static_cast<std::uint8_t>(byte(0x8BU) + 1U) : std::uint8_t{0U};
        hurt();
        byte(0x58U) = 0U;
        if (static_cast<std::int16_t>(scroll_x()) > 0x7E00) bit(0x14U, 7U, true);
        if (bit(0x14U, 7U)) set(0x2132CU);
        boss_climb_sound();
        byte(0x8CU) = byte(0x5BU);
        byte(0x5BU) = 0U;
    }
    void boss_dies(std::uint32_t pc) {
        switch (pc) {
        case 0x2132CU:
            sound(0x1033U);
            stop_sound(0x1099U);
            stop_sound(0x109CU);
            bit(0x8DU, 4U, false);
            ram_write_u16(r, 0x10E7BCU, 0x1A0U);
            byte(0x5BU) = byte(0x8CU);
            ok &= mission_complete_in_work_ram(r, a);
            lng(0x50U, 0U);
            pose(0x224E2U);
            byte(0x8AU) = 0U;
            byte(0x12U) = byte(0x17U);
            hold_here();
            screen_flash(1U);
            word(0x72U, 2U);
            set(0x213ACU);
            [[fallthrough]];
        case 0x213ACU:
            word(0x72U, word(0x72U) - 1U);
            if (word(0x72U) == 0U) set(0x213BEU);
            break;
        case 0x213BEU:
            hold_here();
            screen_flash(0U);
            spread_clock();
            set(0x213EEU);
            [[fallthrough]];
        case 0x213EEU:
            if (spread_opens()) set(0x21400U);
            break;
        case 0x21400U:
            screen_flash(0U);
            anim(0x2270AU);
            lng(0x34U, 0xFFFF0000U);
            hold_here();
            emitter(0x2257CU);
            emitter(0x2256AU);
            debris();
            set(0x2145EU);
            [[fallthrough]];
        case 0x2145EU:
            advance();
            if (sword(0x40U) < 0xA0) set(0x21478U);
            break;
        case 0x21478U:   // one last leap
            sound(0x1020U);
            lng(0x34U, 0x80000U);
            hold_here();
            set(0x214ACU);
            [[fallthrough]];
        case 0x214ACU:
            advance();
            if (sword(0x40U) > 0x160) set(0x214C6U);
            break;
        case 0x214C6U: case 0x21504U: case 0x21524U: case 0x21546U:
            if (pc == 0x214C6U) {
                sound(0x1032U);
                screen_flash(1U);
                lng(0x34U, 0U);
                hold_here();
                set(0x21504U);
            } else if (pc == 0x21504U) {
                screen_flash(0U);
                emitter(0x2256AU);
                debris();
                set(0x21524U);
            }
            if (pc != 0x21546U) {
                lng(0x34U, lng(0x34U) - 0x1000U);
                if (static_cast<std::int32_t>(lng(0x34U)) < -0x20000) {
                    lng(0x34U, 0xFFFE0000U);
                    set(0x21546U);
                }
            }
            advance();
            if (sword(0x40U) < 0x60) {
                area_over();
                byte(0x86U) = static_cast<std::uint8_t>(byte(0x86U) + 1U);
                set(0x21576U);
            }
            break;
        case 0x21576U:
            anim(0x23108U);
            refresh();
            tick();
            leave();
            return;
        default: ok = false; return;
        }
        tick();
        boss_climb_sound();
    }
    void boss_part(std::uint32_t pc) {
        if (pc == 0x2168AU) {
            leave_with_children();
            return;
        }
        if (pc == 0x215E0U) {
            const std::uint32_t kind = byte(0x85U);
            anim(rom32(0x223DCU + kind * 4U));
            static constexpr std::array<std::array<std::uint16_t, 3>, 4> colours{{
                {0x58U, 0x5CU, 0xB3U}, {0x5FU, 0U, 0U}, {0x5DU, 0x5EU, 0U}, {0x61U, 0x60U, 0U}}};
            const auto routine = rom32(0x2247CU + (p1[0x2245CU + (kind & 0x1FU)] & 7U) * 4U);
            switch (routine) {
            case 0x21DB8U: case 0x21E30U: case 0x21E40U: case 0x21E64U:
                for (const auto id : colours[routine == 0x21DB8U ? 0U : routine == 0x21E30U ? 1U : routine == 0x21E40U ? 2U : 3U])
                    if (id != 0U) palette(id);
                break;
            case 0x21DF4U:
                palette(0xB3U);
                palette(0x5CU);
                palette(0xB3U);
                break;
            default: ok = false; return;
            }
            if (routine != 0x21E30U) byte(0x12U) = byte(0x17U);
            if (routine == 0x21DB8U || routine == 0x21DF4U) flash_palette(0x5AU);
            if (static_cast<std::int8_t>(byte(0x85U)) <= 1) {
                byte(0x85U) = 0U;
                bit(0x13U, 2U, true);
            }
            attach_to_parent();
            set(0x21642U);
        }
        const auto body = object(0x0CU);
        if (at(body + 0x86U) != byte(0x86U)) {
            leave_with_children();
            return;
        }
        const auto small = [](std::uint8_t v) { return static_cast<int>(static_cast<std::int8_t>(v)); };   // 0x021D00
        word(0x1EU, static_cast<std::uint32_t>(small(byte(0x89U)) + ram_read_u16(r, body + 0x1EU)));
        const int apart = at(body + 0x82U) & 3U;
        word(0x28U, static_cast<std::uint32_t>(small(byte(0x87U)) * apart + word(0x78U)));
        word(0x2CU, static_cast<std::uint32_t>(small(byte(0x88U)) * apart + word(0x7AU)));
        if (bit(0x8AU, 0U)) byte(0x12U) = byte(0x17U + (at(body + 0x8AU) & 3U));
        if (bit(0x8AU, 1U)) byte(0x12U) = byte((ram_read_u16(r, 0x10000EU) & 2U) != 0U ? 0x18U : 0x17U);
        if (byte(0x85U) == 0U) {
            step_actor_hit_flash_from_parent_in_work_ram(r, a);   // 0x002DD6
            depth(0U);
        }
        for (const std::uint32_t scale : {0x1CU, 0x1DU})
            if (byte(scale) != 0xFFU) byte(scale) = static_cast<std::uint8_t>(byte(scale) + 8U);
        refresh();
        if (tick()) set(0x2168AU);
    }
    void beam_smoke(std::uint32_t pc) {
        if (pc == 0x21692U) {   // goes up the shaft and leaves smoke on both sides
            word(0x2CU, word(0x2CU) + 0x28U);
            refresh();
            byte(0x13U) ^= 1U;
            spawn_at(0x21786U, 0, 0);
            const std::int16_t side = (ram_read_u16(r, 0x10000EU) & 1U) == 0U ? -0x28 : -0x20;
            spawn_at(0x21786U, side, 0);
            byte(0x13U) ^= 1U;
            spawn_at(0x21786U, side, 0);
            if (sword(0x40U) > 0x220) leave();
            return;
        }
        if (pc == 0x21786U) {
            palette(0xB1U);
            depth(0x1001U);
            anim(0x68B0U);
            set(0x217B6U);
        }
        refresh();
        if (tick()) set(0x2168AU);
    }
    // Orbs that home in: 0x0217CE straight away, 0x02185A after +0x72 frames on their first course +0x83. A player in a
    // vehicle (0x02205A) gets the kind that cannot be shot.
    bool someone_rides() {   // 0x02205A
        for (std::uint32_t slot = 0U; slot < 2U; ++slot)
            if (targetable(slot == 0U ? 0x101494U : 0x10153CU) &&
                need(player_vehicle_kind_in_work_ram(r, static_cast<std::uint16_t>(slot))) != 0U) return true;
        return false;
    }
    std::uint8_t orb_aim() {
        const auto player = random_target();
        auto x = ram_read_u16(r, player + 0x3CU), y = ram_read_u16(r, player + 0x40U);
        if (!bit(0x8DU, 7U)) {
            y = static_cast<std::uint16_t>(y + 0x10U);   // 0x003626 with (0, 0x10)
        } else if (const auto part = ram_read_u32(r, player + 0x50U); part != 0U) {   // 0x0035C8: the middle of its hurtbox
            auto dx = static_cast<std::int16_t>((static_cast<std::int16_t>(rom16(part + 6U)) >> 1) + rom16(part + 2U));
            auto dy = static_cast<std::int16_t>((static_cast<std::int16_t>(rom16(part + 8U)) >> 1) + rom16(part + 4U));
            if (bit(0x13U, 0U)) dx = static_cast<std::int16_t>(-dx);
            if (bit(0x13U, 1U)) dy = static_cast<std::int16_t>(-dy);
            x = static_cast<std::uint16_t>(x + dx);
            y = static_cast<std::uint16_t>(y + dy);
        }
        return heading(static_cast<std::uint16_t>(x - word(0x3CU)), static_cast<std::uint16_t>(y - word(0x40U)));
    }
    void orb_course() {   // 0x021E88
        const auto speed = static_cast<std::int32_t>(sword(0x60U));
        const auto angle = byte(0x83U) * 2U;
        lng(0x30U, static_cast<std::uint32_t>(speed * static_cast<std::int16_t>(p2_word(0x1E0106U + angle))));
        lng(0x34U, static_cast<std::uint32_t>(speed * static_cast<std::int16_t>(p2_word(0x1E0086U + angle))));
    }
    void orb_flies(std::uint32_t pc) {
        if (pc == 0x21C7EU) {
            sound(0x1022U);
            depth(0x1001U);
            release_palettes();
            set(0x507EU);
            run_handler();
            return;
        }
        if (pc == 0x21CA0U) {
            leave_with_children();
            return;
        }
        // The hard kind's states are 0x021B2C, 0x021B44, 0x021B98, 0x021BDE and 0x021BF0.
        const bool launch = pc == 0x217CEU || pc == 0x2185AU;
        const bool hard = launch ? someone_rides() : pc >= 0x21A12U;
        const auto dress = [&] {
            if (hard) {
                palette(0x11EU);
                palette(0x11FU);
                palette(0x120U);
                byte(0x12U) = byte(0x17U);
            } else {
                palette(0x223U);
            }
            depth(0xE0EFU);
            bit(0x13U, 5U, true);
        };
        const std::uint32_t script = hard ? 0x22E9AU : 0x22EF0U;
        if (pc == 0x217CEU) {
            refresh();
            byte(0x83U) = orb_aim();
            dress();
            anim(script);
            word(0x60U, difficulty(0xF0DC0U));
            if (!hard) word(0x4EU, difficulty(0xF0D7EU));
            pc = 0x21986U;
        } else if (pc == 0x2185AU) {
            word(0x72U, difficulty(0xF0D3CU));
            word(0x60U, difficulty(0xF0C76U));
            if (!hard) word(0x4EU, difficulty(0xF0C34U));
            dress();
            orb_course();
            anim(script);
            set(hard ? 0x21B2CU : 0x218D4U);
            pc = 0x218D4U;
        } else if (hard) {
            pc = pc == 0x21B2CU ? 0x218D4U : pc == 0x21B44U ? 0x218ECU : pc == 0x21B98U ? 0x21940U : pc == 0x21BDEU ? 0x21986U : 0x21998U;
        }
        const auto next = [&](std::uint32_t soft_state, std::uint32_t hard_state) { set(hard ? hard_state : soft_state); };
        const auto counted = [&] {
            word(0x72U, word(0x72U) - 1U);
            return sword(0x72U) <= 0;
        };
        if (pc == 0x218D4U) {
            if (counted()) next(0x218ECU, 0x21B44U);
        } else if (pc == 0x218ECU || pc == 0x21940U) {   // turns 8 frames toward the player, by 8 a frame
            if (pc == 0x218ECU) {
                byte(0x84U) = orb_aim() & 0xF8U;
                byte(0x83U) &= 0xF8U;
                if (!bit(0x30U, 7U)) byte(0x84U) |= 1U;
                word(0x72U, 8U);
                next(0x21940U, 0x21B98U);
            }
            const auto want = byte(0x84U);
            if (byte(0x83U) != (want & 0xFEU)) byte(0x83U) = static_cast<std::uint8_t>(byte(0x83U) + ((want & 1U) != 0U ? 8U : 0xF8U));
            orb_course();
            if (counted()) next(0x21986U, 0x21BDEU);
        } else if (pc == 0x21986U) {
            orb_course();
            next(0x21998U, 0x21BF0U);
        }
        refresh();
        advance();
        byte(0x82U) = static_cast<std::uint8_t>(static_cast<std::uint8_t>(byte(0x83U) + 4U) >> 3U);
        tick();
        if (hard) {
            byte(0x8AU) = static_cast<std::uint8_t>(byte(0x8AU) + 1U);
            if (static_cast<std::int8_t>(byte(0x8AU)) >= 3) byte(0x8AU) = 0U;
            byte(0x12U) = byte(0x17U + (byte(0x8AU) & 3U));
        } else if (hurt()) {
            byte(0x58U) = 0U;
        }
        if (attack(0x222ACU) != 0U) set(0x21C7EU);
        if (bit(0x14U, 7U)) set(0x21C7EU);
        if (at(0x10C322U) != 0U) set(0x21C7EU);
        if (offscreen(0x222CCU)) set(0x21CA0U);
    }

    // --- 0x09DBF0: the Slugnoid, a vehicle (kind 3) with two guns 0x0738F8 and ten shells. +0x6C the rider's slot (as placed,
    // +0x8E: its kind), +0x6E the rider's character, +0x70 the script table and +0x74 the offset in it, +0x76 "standing",
    // +0x77 the rider has let go, +0x7C / +0x7D which guns are left, +0x80 "may be left", +0x81 the pad, +0x82 the pose in
    // the air, +0x86 / +0x87 reload and shells, +0x88 the burning palettes, +0x8A frames unhurt, +0x8D hovering.
    std::uint32_t vehicle_record(std::uint32_t slot) { return (slot & 0xFFU) == 0U ? 0x10E882U : 0x10E8A6U; }
    int boarding_player(std::uint32_t box_address) {   // 0x0D3F20: the slot of the player who gets in, or -1
        if (at(0x10C31CU) != 0U) return -1;
        std::array<bool, 2> can{};
        for (unsigned slot = 0U; slot < 2U; ++slot) can[slot] = need(vehicle_boarding_candidate(r, p1, a, box_address, slot));
        if (!can[0] || !can[1]) return can[0] ? 0 : can[1] ? 1 : -1;
        const auto away = [&](std::uint32_t player) {
            const auto d = static_cast<std::uint16_t>(ram_read_u16(r, player + 0x28U) - word(0x28U));
            return static_cast<std::uint16_t>((d & 0x8000U) != 0U ? 0U - d : d);
        };
        const auto first = away(0x101494U), second = away(0x10153CU);
        if (first == second) return static_cast<int>(rng() & 1U);
        return second < first ? 1 : 0;
    }
    std::optional<std::uint16_t> hold_rider(std::uint32_t slot) {   // 0x0D4070 with (0, 0)
        return claim_vehicle_rider_in_work_ram(r, a, (slot & 0xFFU) != 0U ? 1U : 0U, 0U, 0U);
    }
    void release_rider(std::uint32_t slot, std::uint8_t reason) {   // 0x0D410C
        const auto record = vehicle_record(slot);
        if (ram_read_u16(r, record) != static_cast<std::uint16_t>(a)) return;
        ram_write_u16(r, record, 0U);
        at(record + 0x1CU) = 2U;
        at(record + 0x1DU) = reason;
        if (byte(0x58U) != 0U) at(record + 0x1EU) = byte(0x58U);
    }
    bool vehicle_struck(std::uint32_t slot) {   // 0x0D4294: +0x4E mirrors the armour in the rider's record
        const auto record = vehicle_record(slot);
        if (hurt()) {
            if (byte(0x58U) == 0x0DU) {
                ram_write_u16(r, record + 0x18U, word(0x4EU));
            } else {
                bit(0x14U, 7U, false);
                if (!bit(0x14U, 6U)) {
                    const auto armour = ram_read_u16(r, record + 0x18U);
                    if (armour <= 0x10U) bit(0x14U, 7U, true);
                    ram_write_u16(r, record + 0x18U, static_cast<std::uint16_t>(armour <= 0x10U ? 0U : armour - 0x10U));
                }
            }
        }
        if (!bit(0x14U, 7U)) {
            ram_write_u16(r, record + 0x18U, static_cast<std::uint16_t>(ram_read_u16(r, record + 0x18U) + ram_read_u16(r, record + 0x16U)));
            ram_write_u16(r, record + 0x16U, 0U);
        }
        word(0x4EU, ram_read_u16(r, record + 0x18U));
        return byte(0x58U) != 0U;
    }
    std::uint32_t pad(std::uint32_t slot) { return (slot & 0xFFU) == 0U ? 0x10E7D6U : 0x10E7DCU; }   // 0x09F192
    bool pad_bit(unsigned n) { return bit(0x81U, n); }
    void read_pad() { byte(0x81U) = static_cast<std::uint8_t>(ram_read_u16(r, pad(word(0x6CU)))); }
    void slugnoid_script(std::uint16_t offset) {   // 0x09D9A2
        word(0x74U, offset);
        anim(rom32(lng(0x70U) + offset));
    }
    void slugnoid_look(std::uint16_t offset, std::uint8_t which) { anim(rom32(rom32(lng(0x70U) + offset) + which)); }
    void halt() {
        still();
        lng(0x60U, 0U);
    }
    bool below_floor() {   // 0x09DBDA
        refresh();
        return ((word(0x40U) - ram_read_u16(r, 0x10C354U)) & 0x8000U) != 0U;
    }
    void slugnoid_effect(std::uint32_t handler, std::uint32_t script, bool attached) {
        const auto child = attached ? spawn_at(handler, 0, 0, 0x2CU) : spawn(handler, 0x2CU, 0x1013ECU).a0;
        ram_write_u32(r, child + 0x70U, script);
        if (!attached) place(child, 0U, 0U);
        if (handler == 0x9EE10U) ram_write_u16(r, child + 0x74U, word(0x74U));
    }
    void slugnoid_dust() { slugnoid_effect(0x9EEBEU, 0x9C6E2U, false); }
    void slugnoid_shoots() {   // 0x09D9DA
        if (byte(0x86U) != 0U || byte(0x87U) == 0U) return;
        if ((at(0x10F001U) & 4U) == 0U) {   // 0x0D4256
            auto& shells = at(vehicle_record(word(0x6CU)) + 0x1FU);
            if (shells == 0U) return;
            shells = static_cast<std::uint8_t>(shells - 1U);
        }
        byte(0x87U) = static_cast<std::uint8_t>(byte(0x87U) - 1U);
        byte(0x86U) = 0xFU;
        inherit(spawn(0x9EC06U, 0x2CU).a0, 0, sword(0x7EU));
        const auto shell = spawn(0x9EC42U, 0xEU).a0;
        ram_write_u16(r, shell + 0x6CU, 0xC000U);
        inherit(shell, 0, 0);
        at(shell + 0x5BU) = byte(0x5BU);
        sound(0x1084U);
    }
    void slugnoid_leans() {   // 0x09DA58: the pose +0x82 (0..0x10) a step toward the way it flies
        const auto vx = static_cast<std::int32_t>(lng(0x30U)), vy = static_cast<std::int32_t>(lng(0x34U));
        int want = 8;
        const int side = vx < 0 ? 7 : vx > 0 ? 9 : 8;
        if (byte(0x8DU) != 0U) {
            want = pad_bit(2U) ? 0 : pad_bit(3U) ? 0x10 : side;
        } else if (vy < 0) {
            want = side;
        } else {
            const auto up = static_cast<std::uint32_t>(vy > 0x38000 ? vy : 0x38000);
            const auto angle = heading(static_cast<std::uint16_t>((0U - lng(0x30U)) << 4U >> 16U), static_cast<std::uint16_t>(up << 4U >> 16U));
            want = static_cast<std::int8_t>(static_cast<std::uint8_t>((angle >> 2U) - 8U));
            if (want != 8 || vx != 0) ++want;
            want = std::clamp(want, 0, 0x10);
        }
        const int pose_now = static_cast<std::int8_t>(byte(0x82U));
        byte(0x82U) = static_cast<std::uint8_t>(pose_now + (want < pose_now ? -1 : want > pose_now ? 1 : 0));
    }
    void slugnoid_hovers() {   // 0x09DB84: only the kind +0x8E = 1; jump again at the top of the leap for six frames in the air
        if (byte(0x8EU) != 1U) return;
        if (byte(0x8DU) != 0U) {
            byte(0x8DU) = static_cast<std::uint8_t>(byte(0x8DU) - 1U);
            lng(0x34U, 0U);
        }
        if ((ram_read_u16(r, pad(word(0x6CU)) + 2U) & 0x20U) != 0U && static_cast<std::int32_t>(lng(0x34U)) <= 0) byte(0x8DU) = 6U;
    }
    void slugnoid_sinks(std::uint32_t gravity) { lng(0x34U, lng(0x34U) - (asr(lng(0x34U), 5U) + gravity)); }
    void slugnoid_drops(bool floorless) {   // falls while in the air, else stands; `floorless`: 0x099D74 / 0x099EEC
        if (!grounded()) {
            lng(0x30U, 0U);
            lng(0x34U, lng(0x34U) - 0x5000U);
            if (floorless) air_move();
            else collide();
        } else {
            lng(0x60U, 0U);
            if (floorless) ground_move();
            else slide();
        }
    }
    bool slugnoid_burns(std::uint16_t first, std::uint16_t end) {   // 0x09EFCC / 0x09F040: true when it has burnt out
        const auto count = word(0x88U);
        if (count >= end) { ok = false; return false; }
        if (count >= first) {
            const auto id = rom16(0x9EF76U + (count - first) * 2U);
            if (id == 0U) return true;
            release_palettes();
            palette(id);
        }
        word(0x88U, count + 1U);
        return false;
    }
    void slugnoid_loses_gun() {   // 0x09EA7C: the one on the side it was hit from, or else the other
        sound(0x1089U);
        const bool back = bit(0x59U, 7U);
        const auto left = [&](bool second) { return byte(second ? 0x7DU : 0x7CU) != 0U; };
        const bool second = left(!back) ? !back : back;
        byte(second ? 0x7DU : 0x7CU) = 0U;
        word(second ? 0x7AU : 0x78U, 0x8000U);
    }
    void slugnoid_ride_end() {   // 0x09E9B8, the end of every ridden frame
        if (byte(0x86U) != 0U) byte(0x86U) = static_cast<std::uint8_t>(byte(0x86U) - 1U);
        if (!bit(0x14U, 7U) && byte(0x8AU) != 0U) {
            byte(0x8AU) = static_cast<std::uint8_t>(byte(0x8AU) - 1U);
            if (byte(0x8AU) == 0U) {
                byte(0x58U) = 0U;
                bit(0x14U, 6U, false);
            }
        }
        if (!bit(0x14U, 6U) && vehicle_struck(word(0x6CU))) {
            slugnoid_loses_gun();
            bit(0x14U, 6U, true);
            set(grounded() ? 0x9E6E6U : 0x9E660U);
            byte(0x8AU) = 0x42U;
        }
        if (bit(0x14U, 7U) && grounded()) set(0x9E74EU);
        if (byte(0x77U) == 0U && !hold_rider(word(0x6CU))) set(0x9DEACU);
        if (below_floor()) set(0x9E92CU);
    }
    void slugnoid_waits() {   // 0x09DDB8: nobody on it
        if (offscreen(0x9D982U)) {
            leave();
            return;
        }
        if (bit(0x14U, 7U)) {
            if (slugnoid_burns(0x28U, 0x53U)) set(0x9E8B2U);
            return;
        }
        if (below_floor()) return;
        const auto who = boarding_player(0x9D98AU);
        if (who < 0) return;
        word(0x6CU, static_cast<std::uint32_t>(who));
        if (const auto rider = hold_rider(static_cast<std::uint32_t>(who))) {
            word(0x6EU, *rider);
            configure_vehicle_board_in_work_ram(r, a, static_cast<unsigned>(who), 3U, byte(0x87U), 3U, 0x30U);
            set(0x9DE3AU);
        }
    }
    void slugnoid_let_go() {   // the rider is gone: 0x09E7D6 / 0x09E96E
        byte(0x77U) = 1U;
        byte(0x76U) = 1U;
        slugnoid_script(0x3CU);
    }
    void slugnoid(std::uint32_t pc) {
        const auto enter = [&](std::uint16_t script, std::uint32_t next, bool may_leave = true) {
            byte(0x77U) = 0U;
            byte(0x80U) = may_leave ? 1U : 0U;
            slugnoid_script(script);
            set(next);
            pc = next;
        };
        const auto orders = [&](bool crouch, std::uint32_t crouched, bool jump, bool walk) {   // the pad, in the original's order
            if (walk && (pad_bit(3U) || pad_bit(2U))) set(0x9DFE8U);
            if (crouch && pad_bit(1U)) set(crouched);
            if (jump && pad_bit(5U)) set(0x9E2D8U);
        };
        bool ended = false;
        switch (pc) {
        case 0x9DBF0U: {
            byte(0x8EU) = byte(0x6DU);
            depth(0x8810U);
            lng(0x50U, 0x9D976U);
            snap_to_floor();
            word(0x4EU, 0x30U);
            lng(0x78U, 0x1321EC21U);
            for (std::uint32_t k = 0U; k < 2U; ++k) {
                const auto gun = spawn(0x738F8U, 0xEU).a0;
                ram_write_u32(r, gun + 0x6CU, a + 0x78U + k * 2U);
                at(gun + 0x70U) = static_cast<std::uint8_t>(byte(0x8EU) == 1U ? 0U : 3U - k);
                at(gun + 0x71U) = 4U;
                at(gun + 0x72U) = static_cast<std::uint8_t>(k * 2U);
                byte(0x7CU + k) = static_cast<std::uint8_t>(k + 1U);
            }
            byte(0x87U) = 0xAU;
            word(0x88U, 0U);
            spawn(0x9EAD0U);
            byte(0x76U) = 1U;
            set(0x9DD26U);
            return;
        }
        case 0x9DD26U:
            release_palettes();
            palette(2U);
            lng(0x70U, 0x9B98EU);
            slugnoid_script(0U);
            bit(0x14U, 7U, false);
            if (!below_floor()) {
                const auto arrow = spawn(0x6BABEU).a0;   // 0x06BBBA
                ram_write_u16(r, arrow + 0x6CU, 0U);
                ram_write_u16(r, arrow + 0x6EU, 0x28U);
            }
            set(0x9DD68U);
            [[fallthrough]];
        case 0x9DD68U:
            if (below_floor()) {
                lng(0x30U, 0U);
                lng(0x34U, lng(0x34U) - 0x5000U);
                advance();
            } else {
                slugnoid_drops(false);
            }
            tick();
            slugnoid_waits();
            return;
        case 0x9DE3AU:   // somebody gets on
            byte(0x76U) = 0U;
            halt();
            enter(0x18U, 0x9DE68U, false);
            sound(0x1092U);
            [[fallthrough]];
        case 0x9DE68U:
            slugnoid_drops(true);
            follow_up();
            if (tick()) set(0x9DF34U);
            break;
        case 0x9DEACU:   // and off
            byte(0x77U) = 1U;
            byte(0x76U) = 1U;
            halt();
            slugnoid_script(0x1CU);
            set(0x9DED0U);
            [[fallthrough]];
        case 0x9DED0U:
            if (below_floor()) {
                lng(0x30U, 0U);
                lng(0x34U, lng(0x34U) - 0x5000U);
                advance();
            } else {
                slugnoid_drops(true);
            }
            follow_up();
            if (tick()) set(0x9DD26U);
            slugnoid_waits();
            return;
        case 0x9DF34U:   // stands
            halt();
            enter(4U, 0x9DF56U);
            [[fallthrough]];
        case 0x9DF56U:
            read_pad();
            ground_move();
            follow_up();
            tick();
            if (!grounded()) set(0x9E2B8U);
            orders(true, 0x9E0EAU, true, true);
            if (pad_bit(7U)) {
                slugnoid_leaps();
                return;
            }
            if (pad_bit(6U)) slugnoid_shoots();
            break;
        case 0x9DFE8U:   // walks
            byte(0x82U) = 1U;
            halt();
            enter(0x30U, 0x9E010U);
            [[fallthrough]];
        case 0x9E010U: {
            read_pad();
            const bool right = pad_bit(3U), left = !right && pad_bit(2U);
            if (right || left) byte(0x82U) = right ? 1U : 0U;
            else set(0x9DF34U);
            lng(0x60U, right ? 0x10000U : left ? 0xFFFF0000U : 0U);
            ground_move();
            follow_up();
            if (tick()) {
                slugnoid_script(0x30U);
                if (!right && !left) set(0x9DF34U);
            }
            if (!grounded()) set(0x9E2B8U);
            orders(true, 0x9E0EAU, true, false);
            if (pad_bit(6U)) slugnoid_shoots();
            if (pad_bit(7U)) {
                slugnoid_leaps();
                return;
            }
            break;
        }
        case 0x9E0EAU: case 0x9E0EEU:   // crouches
            if (pc == 0x9E0EAU) byte(0x84U) = 0U;
            byte(0x77U) = 0U;
            halt();
            slugnoid_script(0x20U);
            slugnoid_look(0x20U, byte(0x84U));
            set(0x9E136U);
            [[fallthrough]];
        case 0x9E136U:
            byte(0x80U) = 1U;
            read_pad();
            ground_move();
            follow_up();
            if (!grounded()) {
                set(0x9E2B8U);
                byte(0x80U) = 0U;
            }
            ended = tick();
            if (ended && byte(0x80U) != 0U && (byte(0x81U) & 0x22U) == 0x22U) {   // 0x09D9BA: the rider gets off
                byte(0x77U) = 1U;
                set(0x9DEACU);
                release_rider(word(0x6CU), 1U);
                byte(0x76U) = 1U;
            } else {
                if (!pad_bit(1U)) set(0x9E1EAU);
                if (pad_bit(5U)) set(0x9E2D8U);
                if (pad_bit(6U)) slugnoid_shoots();
            }
            if (pad_bit(7U)) {
                slugnoid_leaps();
                return;
            }
            break;
        case 0x9E1EAU:   // gets up
            halt();
            enter(0x24U, 0x9E238U);
            slugnoid_look(0x24U, byte(0x84U));
            [[fallthrough]];
        case 0x9E238U:
            read_pad();
            ground_move();
            follow_up();
            if (tick()) set(0x9DF34U);
            if (!grounded()) set(0x9E2B8U);
            orders(true, 0x9E0EEU, true, false);
            if (pad_bit(6U)) slugnoid_shoots();
            if (pad_bit(7U)) {
                slugnoid_leaps();
                return;
            }
            break;
        case 0x9E2B8U: case 0x9E2CCU: case 0x9E2D8U:   // drops, or jumps
            if (pc == 0x9E2B8U) {
                slugnoid_script(0xCU);
                lng(0x30U, lng(0x60U));
                byte(0x77U) = 0U;
            } else {
                lng(0x34U, 0xC8918U);
                if (pc == 0x9E2D8U) slugnoid_dust();
                byte(0x77U) = 0U;
                slugnoid_effect(0x9EDBCU, 0x9C4EEU, true);
                lng(0x30U, lng(0x60U));
                slugnoid_script(0x2CU);
                word(0x82U, 0x800U);
                slugnoid_effect(0x9EE10U, 0x9C634U, true);
                byte(0x8DU) = 0U;
                sound(0x1090U);
            }
            set(0x9E37EU);
            [[fallthrough]];
        case 0x9E37EU: {
            read_pad();
            auto speed = static_cast<std::int32_t>(lng(0x30U));
            if (pad_bit(3U)) speed = std::min<std::int32_t>(speed + 0xAAAA, 0x38000);
            else if (pad_bit(2U)) speed = std::max<std::int32_t>(speed - 0xAAAA, -0x38000);
            lng(0x30U, static_cast<std::uint32_t>(speed));
            slugnoid_leans();
            slugnoid_hovers();
            slugnoid_sinks(0xBC14U);
            air_move();
            if (grounded()) {
                set(0x9E458U);
                halt();
                read_pad();
            }
            tick();
            if (word(0x74U) == 0xCU && pad_bit(5U)) set(0x9E2CCU);
            if (pad_bit(6U)) slugnoid_shoots();
            break;
        }
        case 0x9E458U:   // lands
            enter(0x28U, 0x9E496U);
            slugnoid_dust();
            [[fallthrough]];
        case 0x9E496U:
            read_pad();
            lng(0x60U, pad_bit(3U) ? 0x10000U : pad_bit(2U) ? 0xFFFF0000U : 0U);
            if (!need(probe_terrain_ledge_in_work_ram(r, p1, p2, a, static_cast<std::int16_t>(word(0x60U) << 4U)))) lng(0x60U, 0U);
            ground_move();
            follow_up();
            if (tick()) set(0x9DF34U);
            if (!grounded()) set(0x9E2B8U);
            if (byte(0x8CU) != 0U && pad_bit(5U)) set(0x9E2D8U);
            if (pad_bit(6U)) slugnoid_shoots();
            if (pad_bit(7U)) {
                slugnoid_leaps();
                return;
            }
            break;
        case 0x9E55EU: case 0x9E5FEU:   // the last charge: up and down on whatever is there
            if (pc == 0x9E55EU) {
                byte(0x76U) = 1U;
                word(0x88U, 0U);
                lng(0x34U, 0x16D23EU);
                slugnoid_dust();
                slugnoid_effect(0x9EDBCU, 0x9C4EEU, true);
                lng(0x30U, 0U);
                slugnoid_script(4U);
                word(0x82U, 0x800U);
                slugnoid_effect(0x9EE10U, 0x9C634U, true);
                byte(0x8DU) = 0U;
                set(0x9E5FEU);
            }
            slugnoid_sinks(0x17829U);
            advance();
            if (slugnoid_burns(3U, 0x2EU)) set(0x9E804U);
            tick();
            if (const auto met = attack(0x9B95EU); met == 2U || met == 3U) set(0x9E804U);
            if (sword(0x40U) <= 0x120) set(0x9E804U);
            return;
        case 0x9E660U:   // hit in the air
            enter(0x14U, 0x9E676U);
            [[fallthrough]];
        case 0x9E676U:
            slugnoid_sinks(0xBC14U);
            air_move();
            if (grounded()) set(0x9E6E6U);
            if (tick()) set(grounded() ? 0x9E458U : 0x9E2B8U);
            if (grounded()) halt();
            break;
        case 0x9E6E6U:   // hit on the ground
            halt();
            enter(0x10U, 0x9E708U);
            [[fallthrough]];
        case 0x9E708U:
            read_pad();
            ground_move();
            follow_up();
            if (tick()) set(0x9DF34U);
            if (!grounded()) {
                byte(0x8AU) = 0x42U;
                set(0x9E2B8U);
            }
            break;
        case 0x9E74EU: {   // its armour is gone: burns until it blows up; jump gets the rider off
            halt();
            enter(0x38U, 0x9E784U);
            sound(0x10E9U);
            const auto arrow = spawn(0x6BB42U).a0;   // 0x06BBD8
            ram_write_u16(r, arrow + 0x6CU, 0U);
            ram_write_u16(r, arrow + 0x6EU, 0x40U);
            [[fallthrough]];
        }
        case 0x9E784U: case 0x9E7B6U:
            if (pc == 0x9E784U) {
                read_pad();
                if (pad_bit(5U)) {
                    slugnoid_let_go();
                    set(0x9E7B6U);
                }
            }
            refresh();
            if (byte(0x77U) == 0U && !hold_rider(word(0x6CU))) {
                slugnoid_let_go();
                set(0x9E7B6U);
            }
            if (slugnoid_burns(0x28U, 0x53U)) set(0x9E8B2U);
            tick();
            return;
        case 0x9E804U: case 0x9E8B2U:   // blows up
            if (pc == 0x9E804U) {
                debris();
                flash_actor(1U, 0U);
                constexpr std::array<std::array<std::uint32_t, 3>, 4> chunks{{{0xFFF30000U, 0x280000U, 0xAU},
                    {0xB0000U, 0x250000U, 7U}, {0xA0000U, 0x10000U, 7U}, {0x80000U, 0xFFFC0000U, 5U}}};
                for (const auto& [vx, vy, life] : chunks) {   // 0x0D2F2A
                    const auto chunk = spawn(0xD2EFCU, 0x2CU, 0x1013ECU).a0;
                    place(chunk, 0U, 0U);
                    ram_write_u32(r, chunk + 0x30U, vx);
                    ram_write_u32(r, chunk + 0x34U, vy);
                    ram_write_u16(r, chunk + 0x4EU, static_cast<std::uint16_t>(life));
                }
                place(spawn(0xD2DE6U, 0x2CU, 0x1013ECU).a0, 0U, 0x10U);
                attack(0x9B96EU);
            } else {
                attack(0x9B97EU);
                place(spawn(0x5096U, 0x2CU, 0x1013ECU).a0, 0U, 0U);
            }
            sound(0x1034U);
            slugnoid_script(0x40U);
            set(0x9E9B0U);
            refresh();
            tick();
            if (byte(0x76U) == 0U && byte(0x77U) == 0U) {
                hold_rider(word(0x6CU));
                release_rider(word(0x6CU), 0U);
            }
            return;
        case 0x9E92CU: case 0x9E954U: case 0x9E986U:   // falls off the map
            if (pc == 0x9E92CU) {
                lng(0x30U, 0U);
                if (!bit(0x34U, 7U)) lng(0x34U, 0U);
                lng(0x60U, 0U);
                enter(0x38U, 0x9E954U, false);
            }
            if (pc == 0x9E954U && byte(0x77U) == 0U && !hold_rider(word(0x6CU))) {
                slugnoid_let_go();
                set(0x9E986U);
            }
            lng(0x34U, lng(0x34U) - 0x5000U);
            advance();
            tick();
            if (offscreen(0x9D982U)) set(0x9E8B2U);
            return;
        case 0x9E9B0U: leave(); return;
        default: ok = false; return;
        }
        slugnoid_ride_end();
    }
    void slugnoid_leaps() {   // 0x09E54E: button 7, the last charge
        byte(0x77U) = 1U;
        set(0x9E55EU);
        slugnoid_ride_end();
    }
    void slugnoid_rider(std::uint32_t pc) {   // 0x09EAD0: the rider drawn with it, in step with its scripts
        const auto slugnoid_at = [&](std::uint32_t off) { return ram_read_u16(r, object(0x0CU) + off); };
        const auto dress = [&] {
            const std::uint32_t who = slugnoid_at(0x6EU);
            palette(rom16(0x69BC4U + who * 2U));
            lng(0x70U, rom32(0x9C726U + who * 4U));
        };
        if (pc == 0x9EAD0U) {
            attach_to_parent();
            dress();
            slugnoid_script(slugnoid_at(0x74U));
            word(0x6EU, slugnoid_at(0x6EU));
            set(0x9EB1EU);
        }
        refresh();
        word(0x1EU, slugnoid_at(0x1EU));
        if (slugnoid_at(0x74U) != word(0x74U)) {
            if (slugnoid_at(0x6EU) != word(0x6EU)) {
                release_palettes();
                dress();
                word(0x6EU, slugnoid_at(0x6EU));
            }
            slugnoid_script(slugnoid_at(0x74U));
            byte(0x85U) = at(object(0x0CU) + 0x85U);
            if (word(0x74U) == 0x20U || word(0x74U) == 0x24U) slugnoid_look(word(0x74U), byte(0x85U));
        }
        byte(0x82U) = at(object(0x0CU) + 0x82U);
        if (at(object(0x0CU) + 0x76U) == 0U) tick();
        if (word(0x74U) == 0x40U) leave();
    }
    void slugnoid_part(std::uint32_t pc) {
        const auto follow = [&] { word(0x1EU, ram_read_u16(r, object(0x0CU) + 0x1EU) - 1U); };
        switch (pc) {
        case 0x9EC06U:   // muzzle smoke
            palette(3U);
            anim(0x9C37CU);
            [[fallthrough]];
        case 0x9EC2AU: one_shot(0x9EC2AU); break;
        case 0x9EC42U: {   // the shell
            bit(0x13U, 5U, true);
            depth(0xE000U);
            anim(0x88C42U);
            palette(0x258U);
            lng(0x30U, polar(0x100000U, byte(0x6CU)).d0);
            lng(0x34U, 0U);
            set(0x9EC92U);
            break;
        }
        case 0x9EC92U:
            byte(0x77U) = byte(0x6CU) >> 3U;
            fall();
            if (grounded() || bit(0x14U, 0U)) {
                set(0x898F0U);
            } else if (const auto met = attack(0x9B94EU); met == 2U || met == 3U) {
                set(0x898F0U);
            } else if (bit(0x14U, 1U)) {
                bit(0x13U, 1U, true);
                set(0x898F0U);
            }
            tick();
            if (static_cast<std::uint16_t>(word(0x3CU) + 0x10U) >= 0x160U || ((word(0x40U) - 0x100U) & 0x8000U) != 0U) leave();
            break;
        case 0x9EDBCU: case 0x9EDE8U:   // jump flames
            if (pc == 0x9EDBCU) {
                palette(0x204U);
                attach_to_parent();
                anim(lng(0x70U));
                set(0x9EDE8U);
            }
            refresh();
            follow();
            if (tick()) leave();
            break;
        case 0x9EE10U: case 0x9EE40U:
            if (pc == 0x9EE10U) {
                palette(0x204U);
                byte(0x8DU) = 0U;
                attach_to_parent();
                anim(lng(0x70U));
                set(0x9EE40U);
            }
            refresh();
            if (at(object(0x0CU) + 0x8DU) != 6U) {
                byte(0x8DU) = 0U;
            } else {
                anim(byte(0x8DU) == 0U ? 0x9C5D8U : 0x9C5E2U);
                byte(0x8DU) = byte(0x8DU) == 0U ? 1U : 0U;
            }
            follow();
            tick();
            if (ram_read_u16(r, object(0x0CU) + 0x74U) != word(0x74U)) set(0x9EDE8U);
            break;
        case 0x9EEBEU:   // dust (callback 0x09B92E)
            depth(0x1001U);
            anim(lng(0x70U));
            [[fallthrough]];
        case 0x9EEDEU: one_shot(0x9EEDEU); break;
        case 0xD2DE6U:   // the blast that ends it, 0x0D2DC8
            depth(0xE0EDU);
            palette(0x204U);
            anim(0x68B0U);
            set(0xD2DCEU);
            run_handler();
            break;
        default: ok = false; break;
        }
    }

    void run(std::uint32_t pc) {
        if (pc == 0x7059EU || pc == 0x70602U) crate_breaks(pc);
        else if (pc == 0x54850U || pc == 0x54896U) way_out(pc);
        else if (pc == 0x548E2U || pc == 0x54924U) doorway(pc);
        else if (pc >= 0x72D8CU && pc <= 0x72DB2U) wipe(pc);
        else if (pc >= 0x4D8E4U && pc <= 0x4D9BCU) blast(pc);
        else if (pc >= 0x4DE32U && pc <= 0x4DF88U) flame(pc);
        else if (pc >= 0x4E016U && pc <= 0x4E11CU) flame_trail(pc);
        else if (pc >= 0x5DAFCU && pc <= 0x5DC3EU) container(pc);
        else if (pc >= 0x148CCU && pc <= 0x14D72U) (pc == 0x14B66U || pc == 0x14B9EU ? civilian_effect(pc) : civilian(pc));
        else if (pc >= 0x14D84U && pc <= 0x14E04U) civilian_effect(pc);
        else if (pc >= 0xB5784U && pc <= 0xB57D0U) mummy_wakes(pc);
        else if (pc >= 0xB59F4U && pc <= 0xB5FAAU) mummy(pc);
        else if (pc == 0xB6082U || pc == 0xB60E2U) mummy_breath(pc);
        else if (pc >= 0xB612EU && pc <= 0xB61AEU) mummy_piece(pc);
        else if (pc >= 0xB624EU && pc <= 0xB62F2U) mummy_dust(pc);
        else if (pc >= 0xB630EU && pc <= 0xB6476U) mummy_chase(pc);
        else if (pc >= 0xB6562U && pc <= 0xB66FCU) mummy_nest(pc);
        else if (pc >= 0x763B8U && pc <= 0x7658AU) rolling_ball(pc);
        else if (pc >= 0x54D28U && pc <= 0x54EA2U) scenery(pc);
        else if (pc == 0x6CDE4U) bat_swarm();
        else if (pc == 0x6CDEEU || pc == 0x6CE36U) bat_passing(pc);
        else if (pc == 0x6CF06U || pc == 0x6CF18U) bat_colony(pc);
        else if (pc == 0x6CF76U || pc == 0x6CFF2U) bat_bite(pc);
        else if (pc == 0x6D358U || pc == 0x6D376U) bat_hitbox(pc);
        else if (pc >= 0x6D214U && pc <= 0x6D2F6U) bat_falls(pc);
        else if (pc >= 0x6CE5CU && pc <= 0x6D1A8U) bat(pc);
        else if (pc >= 0x6D87AU && pc <= 0x6DA76U) carrier(pc);
        else if (pc >= 0x6DA90U && pc <= 0x6DB1EU) carrier_load(pc);
        else if (pc >= 0x20958U && pc <= 0x2124AU) boss(pc);
        else if (pc >= 0x2132CU && pc <= 0x21576U) boss_dies(pc);
        else if (pc >= 0x215E0U && pc <= 0x2168AU) boss_part(pc);
        else if (pc == 0x21692U || pc == 0x21786U || pc == 0x217B6U) beam_smoke(pc);
        else if (pc >= 0x217CEU && pc <= 0x21CA0U) orb_flies(pc);
        else if (pc >= 0x48172U && pc <= 0x482B4U) buried(pc);
        else if (pc >= 0x963C0U && pc <= 0x96488U) player_effect(pc);
        else if (pc >= 0x4900EU && pc <= 0x492CEU) runner(pc);
        else if (pc >= 0x64A94U && pc <= 0x64B78U) bystander(pc);
        else if (pc == 0x71DCAU || pc == 0x71E0CU) sandfall();
        else if (pc == 0x71F20U || pc == 0x71F56U) sand_stream(pc);
        else if (pc >= 0x71F96U && pc <= 0x71FE0U) rockfall(pc);
        else if (pc == 0x72156U || pc == 0x7217AU || pc == 0x72192U || pc == 0x721D2U) rock_effect(pc);
        else if (pc >= 0x72032U && pc <= 0x7223AU) rock(pc);
        else if (pc >= 0x722D2U && pc <= 0x72452U) statue(pc);
        else if (pc == 0x7247AU) {   // the statue's signal
            at(0x105CD6U) = 1U;
            leave();
        } else if (pc == 0xC8176U || pc == 0xC81C2U) shaft_light(pc);
        else if (pc == 0xC8242U) shaft_wall();
        else if (pc >= 0x9DBF0U && pc <= 0x9E9B0U) slugnoid(pc);
        else if (pc == 0x9EAD0U || pc == 0x9EB1EU) slugnoid_rider(pc);
        else if ((pc >= 0x9EC06U && pc <= 0x9EEDEU) || pc == 0xD2DE6U) slugnoid_part(pc);
        else if (pc == 0xBE2C8U) {   // 0x10E7F2 = the event's parameter & 7
            at(0x10E7F2U) = byte(0x6DU) & 7U;
            leave();
        } else ok = false;
    }
};

bool run_mission2_actor(CartridgeRam& ram, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
                        std::uint32_t a, std::uint32_t pc, const NativeActorHost& host, NativeActorDispatchResult& out) {
    if (p1.size() != 0x100000U || p2.size() != 0x200000U) return false;
    ScopedRamTransaction tx(ram);
    Mission2Actor actor{{{tx.ram(), p1, p2, a, host, out}}};
    actor.run(pc);
    if (!actor.ok) return false;
    tx.commit();
    return true;
}

// Animation script callbacks (opcode 0x14) of the scripts above. No value: the address is not one of them.
std::optional<bool> run_mission2_animation_callback(CartridgeRam& ram, std::span<const std::uint8_t> p1,
    std::span<const std::uint8_t> p2, std::uint32_t a6, std::uint32_t callback) noexcept {
    switch (callback) {
    case 0x601F6: case 0x14E40: case 0x14E74: case 0x14EA0: case 0x14F0E: case 0xB6754: case 0xB6794: case 0xB679C:
    case 0xB6954: case 0xB6D3A: case 0xB6D5E: case 0x21D9C: case 0x22222: case 0x4930A: case 0x4934A: case 0x493F0:
    case 0x4A5F8: case 0x64A70: case 0x9B92E: break;
    default: return std::nullopt;
    }
    if (p1.size() != 0x100000U || p2.size() != 0x200000U) return false;
    const NativeActorHost host{};
    NativeActorDispatchResult out{};
    Mission2Actor actor{{{ram, p1, p2, a6, host, out}}};
    const auto effect = [&](std::uint32_t handler) { actor.place(actor.spawn(handler).a0, actor.bit(0x13U, 0U) ? 0x18U : 0xFFE8U, 0U); };
    switch (callback) {
    case 0x14E40: if ((actor.rng() & 3U) == 0U) actor.set(0x14BC0U); break;
    case 0x14E74: effect(0x14D84U); break;
    case 0x14EA0: {   // the civilian's present: the item +0x72 for +0x74 frames, tossed up small
        const auto drop = actor.item(actor.bit(0x13U, 0U) ? 0x18U : 0xFFE8U, 0U, actor.word(0x72U), actor.word(0x74U));
        actor.at(drop + 0x1CU) = 4U;
        actor.at(drop + 0x1DU) = 4U;
        ram_write_u32(ram, drop + 0x34U, 0x90000U);
        effect(0x14DD4U);
        break;
    }
    case 0x21D9C: actor.word(0x26U, std::max<int>(actor.rng() & 0x1E0U, 0x40)); break;
    case 0x22222: actor.emitter(0x22518U); break;
    case 0x4930A:   // the runner's stride
        if (!actor.grounded()) break;
        actor.runner_turns();
        actor.slide();
        actor.lng(0x74U, actor.lng(0x74U) - (actor.bit(0x60U, 7U) ? 0U - actor.lng(0x60U) : actor.lng(0x60U)));
        if (actor.bit(0x74U, 7U)) actor.lng(0x74U, 0U);
        actor.halt();
        break;
    case 0x4934A: actor.runner_turns(); break;
    case 0x493F0:
        if (actor.sword(0x70U) <= 0) break;
        actor.word(0x7CU, 8U);
        actor.word(0x70U, 1U);
        actor.runner_throws();
        actor.word(0x70U, 0U);
        break;
    case 0x4A5F8:
        actor.word(0x2CU, actor.word(0x2CU) + 0x24U);
        actor.refresh();
        break;
    case 0x64A70: actor.byte(0x78U) = (actor.rng() & 3U) == 0U ? 0xFFU : 0U; break;
    case 0x9B92E: actor.palette(0x2DU); break;
    case 0x14F0E: actor.at(actor.object(0x0CU) + 0x7AU) = 3U; break;
    case 0xB6754:   // the mummy breathes or throws
        actor.sound(0x1144U);
        if (actor.byte(0x95U) == 0U) actor.spawn(0xB6082U);
        else actor.ok &= spawn_rolling_bomb_a_in_work_ram(ram, a6).valid;
        break;
    case 0xB6794: actor.byte(0x12U) = actor.byte(0x17U); break;
    case 0xB679C: actor.byte(0x12U) = actor.byte(0x18U); break;
    case 0xB6954: actor.byte(0x13U) ^= 1U; break;
    case 0xB6D3A: actor.mummy_item(); break;
    case 0xB6D5E:   // the mummy lets its civilian go
        if (actor.byte(0x7BU) != 0U && actor.at(actor.object(0x0CU) + 0x7AU) == 0U) actor.at(actor.object(0x0CU) + 0x7AU) = 1U;
        break;
    default: {   // 0x0601F6: the container's item
        const auto drop = actor.spawn(0x5DC6EU, 0x1DU, 0x1013ECU).a0;
        for (const std::uint32_t field : {0x6CU, 0x6EU, 0x70U}) ram_write_u16(ram, drop + field, actor.word(field));
        actor.place(drop, 0U, 0U);
        break;
    }
    }
    return actor.ok;
}

// Functions the camera scripts of Mission 2 call with their command 0x20; `args` is the script address behind the
// function's own. No value: not one of them.
std::optional<bool> run_mission2_stage_hook(StageLayerRamContext& context, std::uint32_t target, std::uint32_t args) {
    switch (target) {
    case 0x54CFC: case 0x54C66: case 0xC80DA: case 0xC8140: case 0xC822A: case 0xC8278: break;
    default: return std::nullopt;
    }
    if (context.p1.size() != 0x100000U || context.p2.size() != 0x200000U) return false;
    auto& ram = context.ram;
    const NativeActorHost host{};
    NativeActorDispatchResult out{};
    Mission2Actor director{{{ram, context.p1, context.p2, 0x101344U, host, out}}};
    const auto put = [&](std::uint32_t handler, std::uint32_t x, std::uint32_t y) {
        const auto child = director.spawn(handler).a0;
        ram_write_u32(ram, child + 0x28U, x << 16U);
        ram_write_u32(ram, child + 0x2CU, y << 16U);
        return child;
    };
    switch (target) {
    case 0x54CFC: director.redraw(0x10D5BEU, 0x549A2U, 0xA, 4, 0x36, 3, 0x36, 0x2F); break;
    case 0x54C66: put(0x722D2U, 0xA70U, 0x2C0U); break;
    case 0xC80DA: ram_write_u16(ram, 0x10E810U, 0U); break;
    case 0xC8140: {
        const auto light = put(0xC8176U, 0xA8U, 0x500U);
        ram_write_u32(ram, light + 0x38U, 0x10E76AU);
        ram_write_u16(ram, light + 0x6CU, 0xD00U);
        ram_write_u16(ram, light + 0x6EU, 1U);
        break;
    }
    case 0xC822A:
        director.spawn(0xC8242U);
        ram_write_u32(ram, 0x105BD2U, 0xF0F4AU);   // 0x020894
        ram_write_u16(ram, 0x105BD6U, 0U);
        break;
    default: {   // 0x0C8278, 0x08FE44: the scroll speed 0x1013B0; 0x0A0000 for a negative one
        const auto speed = director.rom32(args);
        ram_write_u32(ram, 0x1013B0U, (speed & 0x80000000U) != 0U ? 0xA0000U : speed);
        break;
    }
    }
    for (const auto& write : out.lspc_writes) context.reg_write(write.address, write.data);
    return director.ok;
}
}  // namespace
