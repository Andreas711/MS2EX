// P1 actors first reached by the second attract demo (table 0x08E822 entry 1: stage 7, area 2, two players): the rebel
// variant 0x0BE5EC, the gunner 0x039FA2, the shield soldier 0x03D648, the six-panel wall 0x0C94A6, the obstacle
// 0x05BE74 and four small effects; then the animation callbacks they use (run_demo_animation_callback) and the functions
// the stage 7 camera script calls (run_demo_stage_hook). Included by stage_data.cpp to share the cartridge's actor
// helpers. Every state the demo runs is translated with its complete decision code. States those decisions can name but
// the demo never enters are written as the next handler, as the original does, and are not native yet: the frame that
// reaches one declines.
namespace {
bool is_demo_actor(std::uint32_t pc) noexcept {
    switch (pc) {
    case 0xBE5EC: case 0xBE614: case 0xBE6BC: case 0xBE6D0: case 0xBE716: case 0xBE72C:   // rebel variant
    case 0xBE752: case 0xBE768: case 0xBE784: case 0xBE79E: case 0xBE7DA: case 0xBE7F0:
    case 0x659A0: case 0x659DA:                                                           // one-shot effect
    case 0x6BFBE: case 0x6BFEE:                                                           // standing platform
    case 0x5E6E6: case 0x5E71A:                                                           // rising, blinking effect
    case 0xC9212: case 0xC9242: case 0xC925A: case 0xC9268: case 0xC9290: case 0xC92A2:   // prop dropped by the wall
    case 0xC94A6: case 0xC9526:                                                           // six-panel wall
    case 0x5BE74: case 0x5BEFE: case 0x5BF3A: case 0x5BF8C: case 0x5C0F6: case 0x5C14A:   // obstacle
    case 0x5C186: case 0x5C1D2: case 0x5C1E8: case 0x5C21C:                               // its attached part
    case 0x39FA2: case 0x39FB6: case 0x39FCA: case 0x3A110: case 0x3A122: case 0x3A14A:   // gunner
    case 0x3A242: case 0x3A258: case 0x3A81E: case 0x3A8E2: case 0x3A908: case 0x3A982:
    case 0x3A9B8: case 0x3A9D4: case 0x3AA30: case 0x3AA7E: case 0x3AAE0: case 0x3AB1C:
    case 0x3AB68: case 0x3B5A6: case 0x3B5D0: case 0x3B708:
    case 0x3B9C8: case 0x3BA44:                                                           // its shot
    case 0x3D648: case 0x3D656: case 0x3D69E: case 0x3D6C4: case 0x3DD70: case 0x3DDBA:   // shield soldier
    case 0x3DDF6: case 0x3DE1C: case 0x3EBF4: case 0x3EBFC:
    case 0x3EC04: case 0x3EC76: case 0x3ED52: case 0x3EDA4: case 0x3EDCE: case 0x3EDFC:   // the shield
    case 0x3EE12: case 0x3EE24:
        return true;
    default: return false;
    }
}

// One actor frame. A helper that declines clears `ok`; the caller runs the whole frame in a transaction, so what the
// frame does after that is discarded.
struct DemoActor {
    CartridgeRam& r;
    std::span<const std::uint8_t> p1, p2;
    std::uint32_t a;
    const NativeActorHost& host;
    NativeActorDispatchResult& out;
    bool ok = true;

    std::uint8_t& at(std::uint32_t address) { return r.bytes[address - 0x100000U]; }
    std::uint8_t& byte(std::uint32_t off) { return at(a + off); }
    bool bit(std::uint32_t off, unsigned n) { return (byte(off) >> n & 1U) != 0U; }
    void bit(std::uint32_t off, unsigned n, bool on) {
        byte(off) = static_cast<std::uint8_t>(on ? byte(off) | (1U << n) : byte(off) & ~(1U << n));
    }
    std::uint16_t word(std::uint32_t off) const { return ram_read_u16(r, a + off); }
    std::int16_t sword(std::uint32_t off) const { return static_cast<std::int16_t>(word(off)); }
    void word(std::uint32_t off, unsigned value) { ram_write_u16(r, a + off, static_cast<std::uint16_t>(value)); }
    std::uint32_t lng(std::uint32_t off) const { return ram_read_u32(r, a + off); }
    void lng(std::uint32_t off, std::uint32_t value) { ram_write_u32(r, a + off, value); }
    void set(std::uint32_t handler) { lng(0, handler); }
    template <class T> T need(const std::optional<T>& value) {
        if (!value) ok = false;
        return value.value_or(T{});
    }
    std::uint16_t rom16(std::uint32_t address) { return need(read_p1_or_ram_u16(r, p1, address)); }
    std::uint32_t rom32(std::uint32_t address) { return need(read_p1_or_ram_u32(r, p1, address)); }
    std::uint16_t rng() { return need(next_p2_rng_word_in_work_ram(r)); }
    std::uint16_t difficulty(std::uint32_t table) { return need(difficulty_table_word_in_work_ram(r, p1, table, a)); }
    // An object pointer held in the field `off`; the actor itself when it does not point at a whole record.
    std::uint32_t object(std::uint32_t off) {
        const auto address = lng(off);
        if (address >= 0x100000U && address <= 0x10FF00U && (address & 1U) == 0U) return address;
        ok = false;
        return a;
    }

    // Display and motion.
    void anim(std::uint32_t script) { init_actor_animation_in_work_ram(r, a, script, 0x100U); }
    bool tick() {   // 0x002A4E: true at the script's end
        const auto step = tick_actor_animation_in_work_ram(r, p1, p2, a, host.bios_d00046);
        if (!step.ok) ok = false;
        out.lspc_writes.insert(out.lspc_writes.end(), step.lspc_writes.begin(), step.lspc_writes.end());
        return step.carry;
    }
    void refresh() { ok &= refresh_motion_in_work_ram(r, a + 0x28U).has_value(); }
    void stand() { ok &= run_terrain_probe_entry_in_work_ram(r, p1, p2, a).has_value(); }   // 0x099D0E
    std::optional<TerrainCollisionEntryResult> collide() {                                    // 0x099D6A
        auto result = run_terrain_collision_entry_in_work_ram(r, p1, p2, a);
        if (!result) ok = false;
        return result;
    }
    void fall() { lng(0x34U, lng(0x34U) - 0x5000U); collide(); }                              // 0x099D62
    bool grounded() { return bit(0x13U, 6U); }
    void still() { lng(0x30U, 0U); lng(0x34U, 0U); }
    void stop() { ok &= zero_actor_velocities_and_accel_in_work_ram(r, a); }                  // 0x003642
    void depth(std::uint16_t value) { word(0x64U, value); word(0x1EU, value); }
    void follow_up() {   // 0x003094
        if (const auto value = player_collision_followup(word(0x64U), word(0x40U))) word(0x1EU, *value);
    }
    void palette(std::uint16_t id) {
        const auto slot = allocate_actor_palette_slot_in_work_ram(r, a, id, 0U);
        ok &= slot.valid && !slot.trapped;
    }
    void flash_palette(std::uint16_t id) {   // 0x002E00: allocate a second palette, keep the first one showing
        const auto shown = byte(0x12U);
        palette(id);
        byte(0x15U) = byte(0x12U);
        byte(0x5AU) = 0U;
        byte(0x12U) = shown;
    }
    void attach_to_parent() {   // 0x003076 at (0, 0)
        ok &= init_actor_motion_node_integer_in_work_ram(r, a, 0, 0, object(0x0CU) + 0x28U).valid;
        refresh();
    }
    bool offscreen(std::uint32_t box, bool moving_away = true) {   // 0x0030B2 / 0x003170
        const auto part = [&](unsigned k) { return static_cast<std::int16_t>(rom16(box + k * 2U)); };
        const ActorOffscreenCullBox cull{part(0U), part(1U), part(2U), part(3U)};
        const auto check = moving_away ? check_actor_offscreen_moving_away_in_work_ram(r, a, cull)
                                       : check_actor_offscreen_static_in_work_ram(r, a, cull);
        ok &= check.valid;
        r.cycles += offscreen_check_cycles(r, a, cull, moving_away);
        return check.offscreen_carry;
    }
    void terrain_slot(std::uint32_t descriptor) {   // 0x0989E2
        const auto slot = attach_or_update_dynamic_terrain_slot_in_work_ram(r, a, descriptor);
        ok &= slot.valid && !slot.trapped;
    }
    void free_terrain_slot() {   // 0x098956
        const auto slot = release_dynamic_terrain_slot_in_work_ram(r, a);
        ok &= slot.valid && !slot.trapped;
    }
    void registry(std::uint32_t descriptor) {   // 0x0783F4
        const auto entry = register_interaction_registry_actor_in_work_ram(r, a, descriptor);
        ok &= entry.valid && !entry.trapped;
    }

    // Life cycle.
    void leave() {   // 0x0023B0
        const auto plan = plan_object_despawn_self_and_yield(r, a);
        ok &= plan.unlink.valid;
        out.resume_actor_a6 = plan.unlink.final_actor_a6;
    }
    void leave_with_children() {   // 0x0023D4
        const auto plan = plan_object_despawn_subtree_and_yield(r, a);
        ok &= plan.descendants.valid && plan.self_yield.unlink.valid;
        out.resume_actor_a6 = plan.self_yield.unlink.final_actor_a6;
    }
    // `movea.l (A6),A0 : jmp (A0)`: the handler now at +0x00 runs in this frame. False when it left the object list.
    bool run_handler() {
        // A state that leads back to itself for ever, where the original hangs until its watchdog resets it, is declined.
        if (!ok || host.nested >= 32U) { ok = false; return false; }
        auto inner = host;
        ++inner.nested;
        auto next = dispatch_native_actor_in_work_ram(r, p1, p2, a, inner);
        if (!next.ok) { ok = false; return false; }
        out.lspc_writes.insert(out.lspc_writes.end(), next.lspc_writes.begin(), next.lspc_writes.end());
        out.resume_actor_a6 = next.resume_actor_a6;
        return !actor_left(r, a, next);
    }
    struct Child { std::uint32_t a0; bool made; };
    Child spawn(std::uint32_t handler, std::uint32_t d0 = 0x1DU, std::uint32_t parent = 0U) {   // 0x0022E4 / 0x002344
        const auto child = allocate_object_in_work_ram(r, d0, 0U, handler, parent == 0U ? a : parent);
        if (!child || child->a0 < 0x100000U || child->a0 > 0x10FF00U) { ok = false; return {a, false}; }
        return {child->a0, child->carry};
    }
    std::uint32_t spawn_at(std::uint32_t handler, std::int16_t dx, std::int16_t dy, std::uint32_t d0 = 0x1DU) {
        const auto child = spawn(handler, d0);   // on success 0x0036A0
        if (child.made) ok &= spawn_child_inherit_and_offset_motion_in_work_ram(r, a, child.a0, dx, dy).valid;
        return child.a0;
    }
    void place(std::uint32_t child, std::uint16_t dx, std::uint16_t dy) {   // 0x002FFA
        ok &= initialize_child_motion_in_work_ram(r, a, child, dx, dy).has_value();
    }
    std::uint32_t emitter(std::uint32_t record, std::uint16_t with_depth = 0U) {   // 0x006140
        const auto child = spawn_at(0x5EECU, 0, 0);
        if (bit(0x13U, 2U)) at(child + 0x13U) |= 4U;
        ram_write_u32(r, child + 0x84U, record);
        if (with_depth != 0U) {
            ram_write_u16(r, child + 0x64U, with_depth);
            ram_write_u16(r, child + 0x1EU, with_depth);
        }
        return child;
    }
    void debris() { for (int k = 0; k < 16; ++k) spawn_at(0x5AA4U, 0, 0x18, 0x2CU); }   // 0x0062AA
    // 0x05E520 (D0 = 0x1D) / 0x05E568 (0x2C) with D4 = 0
    std::uint32_t item(std::uint16_t dx, std::uint16_t dy, std::uint16_t kind, std::uint16_t value, std::uint32_t d0 = 0x1DU) {
        if (kind >= 0x4AU) return 0x1015E4U;
        const auto drop = spawn(0x5DC6EU, d0, 0x1013ECU).a0;
        at(drop + 0x8BU) = 0U;
        ram_write_u16(r, drop + 0x6EU, value);
        ram_write_u16(r, drop + 0x6CU, kind);
        ram_write_u16(r, drop + 0x70U, 0U);
        at(drop + 0x7DU) = 0U;
        place(drop, dx, dy);
        return drop;
    }

    // Combat and sound.
    void sound(std::uint16_t id) { ok &= request_sound(r, id, host.bios_d00046) != SoundRequestResult::invalid_index; }
    bool hurt() {   // 0x078186
        const auto result = register_combat_actor_hurtboxes_in_work_ram(r, p1, a);
        ok &= result.valid && !result.trapped && result.debug_corner_plans.empty();
        return result.hit_flag_carry;
    }
    std::uint16_t attack(std::uint32_t box) {   // 0x077F98
        const auto hit = dispatch_combat_actor_attack_in_work_ram(r, p1, p2, a, box);
        ok &= hit.valid && !hit.trapped && !hit.debug_corner_plan && apply_combat_score_handoffs_in_work_ram(r, p1, hit);
        return hit.max_hit_class_d0;
    }
    // 0x08B78E. False when the frame is over (its 0x08BB54 set-up runs 0x08BBB8 and the body 0x08BEC8 inline).
    bool react() {
        const auto reaction = apply_enemy_death_reaction_in_work_ram(r, p1, p2, a, false);
        if (reaction == EnemyDeathReaction::declined) ok = false;
        return ok && (reaction != EnemyDeathReaction::run_body || run_handler());
    }
    // `jsr 0x08B78E` then `jmp (A0)` with A0 = (A6). Without a hit class the original would jump to itself for ever.
    void react_and_run() {
        const auto before = lng(0U);
        if (!react()) return;
        if (lng(0U) == before) ok = false;
        else run_handler();
    }

    // Players.
    struct Pick { std::uint32_t a0; bool none; };
    Pick nearest() {   // 0x003400
        const auto pick = select_nearest_targetable_player_in_work_ram(r, a);
        ok &= pick.valid;
        return {pick.target_actor_address, pick.none_carry};
    }
    ActorRelativeBox box(std::uint32_t address) {
        const auto part = [&](unsigned k) { return static_cast<std::int16_t>(rom16(address + k * 2U)); };
        return {part(0U), part(1U), part(2U), part(3U)};
    }
    Pick nearest_in(std::uint32_t address) {   // 0x003462
        const auto pick = select_nearest_player_in_box_in_work_ram(r, a, box(address));
        ok &= pick.valid;
        return {pick.target_actor_address, pick.none_carry};
    }
    std::uint32_t random_target() {   // 0x0034B0
        const auto mask = build_player_targetable_mask_in_work_ram(r).mask_d0;
        const unsigned who = mask >= 3U ? (rng() & 1U) + 1U : mask;
        return who == 2U ? 0x10153CU : 0x101494U;
    }
    bool targetable(std::uint32_t player) { return query_player_actor_targetable_in_work_ram(r, player).active_carry; }
    bool facing_away(std::uint32_t player) {   // 0x0034F0's carry
        const auto query = is_actor_target_in_front_in_work_ram(r, a, player);
        ok &= query.valid;
        return query.carry;
    }
    std::int16_t above(std::uint32_t player) { return static_cast<std::int16_t>(ram_read_u16(r, player + 0x40U) - word(0x40U)); }
    std::int16_t distance(std::uint32_t player) {
        const auto d = static_cast<std::int16_t>(word(0x3CU) - ram_read_u16(r, player + 0x3CU));
        return static_cast<std::int16_t>(d >= 0 ? d : -d);
    }
    bool in_play() {   // 0x03BCEA / 0x03F7FA: X 0x18..0x128 and someone to shoot at
        return sword(0x3CU) >= 0x18 && sword(0x3CU) <= 0x128 && !nearest().none;
    }

    // --- Rebel variant 0x0BE5EC..0x0BE881 (cull box 0x0BE30C). +0x90: 0 watches for a stab, 1 throws. +0x74 / +0x78 are
    // its walk and throw scripts, +0x7C the player ahead, +0x88 the throw countdown (reload +0x70), +0x8A the frames
    // until it moves on to the handler +0x80, +0x8E "reached its post", +0x8F / +0x84 the throw's strength.
    void rebel_ground() { grounded() ? stand() : fall(); }   // 0x0BE4D6
    bool rebel_close() {                                     // 0x0BE4EC
        const auto pick = nearest();
        if (pick.none || static_cast<std::uint16_t>(above(pick.a0)) >= 0x40U) return false;
        return static_cast<std::uint16_t>(ram_read_u16(r, pick.a0 + 0x3CU) - word(0x3CU) + 0x20U) < 0x40U;
    }
    std::uint32_t rebel_player_ahead() {   // 0x0BE59E: the first targetable player for whom 0x0034F0 leaves no carry, or 0
        for (const std::uint32_t player : {0x101494U, 0x10153CU})
            if (targetable(player) && !facing_away(player)) return player;
        return 0U;
    }
    void rebel_tail() {   // 0x0BE51E, 0x0BE4C0
        if (hurt() && !react()) return;
        if (offscreen(0xBE30CU)) leave();
    }
    void rebel_countdown() {   // 0x0BE812
        if (byte(0x8EU) == 0U) {
            if (static_cast<std::int16_t>(0x140U - (word(0x6CU) << 3U) - word(0x3CU)) >= 0) byte(0x8EU) = 1U;
            return;
        }
        if (word(0x88U) != 0U) word(0x88U, word(0x88U) - 1U);
        if (word(0x8AU) != 0U) word(0x8AU, word(0x8AU) - 1U);
    }
    void rebel_watch() {   // 0x0BE530
        if ((at(0x10000FU) & 0x1FU) == 0U) {
            const auto player = rebel_player_ahead();
            if (player == 0U) byte(0x13U) ^= 1U;
            lng(0x7CU, player);
            if (player != 0U) byte(0x8FU) = -above(player) >= 0x40 ? 0x10U : 6U;
        }
        if (rebel_close()) set(0xBE7DAU);
        if (sample_spatial_density_grid_in_work_ram(r, word(0x3CU), word(0x40U)) != 0U) set(0x8E1F2U);
    }
    void rebel(std::uint32_t pc) {
        if (pc == 0xBE5ECU || pc == 0xBE614U) {
            const bool thrower = pc == 0xBE614U;
            byte(0x90U) = thrower ? 1U : 0U;
            lng(0x74U, thrower ? 0xBE314U : 0x73E0EU);
            lng(0x78U, thrower ? 0xBE35CU : 0x74120U);
            byte(0x8DU) = thrower ? 0U : 1U;
            lng(0x80U, thrower ? 0x8E21AU : 0x8E1F2U);
            palette(0x20EU);
            ok &= spawn_water_wake_for_size_in_work_ram(r, a, 2U).valid;
            byte(0x8EU) = 0U;
            byte(0x8FU) = 6U;
            const std::uint32_t wait = word(0x6EU);
            word(0x88U, wait == 0U ? 0xFFFFU : (difficulty(0xF9866U) * wait) >> 8U);
            const auto reload = static_cast<std::uint16_t>((static_cast<std::uint32_t>(difficulty(0xF97E4U)) * word(0x70U)) >> 8U);
            word(0x70U, reload < 0x100U ? reload : 0xFFU);
            word(0x8AU, word(0x72U) == 0U ? 0xFFFFU : word(0x72U));
            depth(0x8820U);
            pc = 0xBE6BCU;
        }
        if (pc == 0xBE6BCU) {
            anim(lng(0x74U));
            set(pc = 0xBE6D0U);
        }
        switch (pc) {
        case 0xBE6D0U:
            rebel_countdown();
            rebel_ground();
            tick();
            if (byte(0x90U) == 0U) {
                rebel_watch();
                if (!grounded()) set(0xBE716U);
            } else {   // 0x0BE5B0
                const auto player = rebel_player_ahead();
                lng(0x78U, player != 0U ? 0xBE35CU : 0x74FD8U);
                byte(0x8FU) = player != 0U ? 7U : 8U;
                lng(0x7CU, player);
            }
            // 0x0BE856, 0x0BE5DE
            if (word(0x88U) == 0U && static_cast<std::uint16_t>(word(0x3CU) - 0x30U) < 0xF0U && lng(0x7CU) != 0U) {
                word(0x88U, word(0x70U));
                set(0xBE784U);
            }
            if (word(0x8AU) == 0U) set(lng(0x80U));
            break;
        case 0xBE716U:   // nothing underfoot
            anim(0xBE3DEU);
            set(0xBE72CU);
            [[fallthrough]];
        case 0xBE72CU:
            rebel_ground();
            if (tick() && grounded()) set(0xBE752U);
            break;
        case 0xBE752U:   // landed
            anim(0xBE456U);
            set(0xBE768U);
            [[fallthrough]];
        case 0xBE768U:
            rebel_ground();
            if (tick()) set(0xBE6BCU);
            break;
        case 0xBE784U:   // throw
            byte(0x84U) = byte(0x8FU);
            anim(lng(0x78U));
            set(0xBE79EU);
            [[fallthrough]];
        case 0xBE79EU: {
            rebel_countdown();
            rebel_ground();
            // 0x0BE7B6 loads +0x90 into D0's low byte and then tests the whole word: its high byte is the frame count
            // 0x002A4E left there, the script clock +0x24 after this frame's step. Only the normal speed is accounted for.
            if (word(0x26U) != 0x100U) ok = false;
            const bool no_clock = static_cast<std::uint16_t>(word(0x24U) + 0x100U) < 0x100U;
            if (tick()) set(0xBE6BCU);
            if (no_clock && byte(0x90U) == 0U && rebel_close()) set(0xBE7DAU);
            break;
        }
        case 0xBE7DAU:   // stab while the player stays close
            anim(0xBE4A0U);
            set(0xBE7F0U);
            [[fallthrough]];
        case 0xBE7F0U:
            rebel_ground();
            tick();
            if (!rebel_close()) set(0xBE6BCU);
            break;
        default: ok = false; return;
        }
        rebel_tail();
    }

    // --- Effects ---
    void small_effect(std::uint32_t pc) {
        switch (pc) {
        case 0x659A0U:   // 0x0659A0..0x0659F1: palette by +0x6C, script 0x06574A to its end
            palette(rom16(0x65214U + static_cast<std::uint32_t>(static_cast<std::int16_t>(word(0x6CU) * 2U))));
            anim(0x6574AU);
            depth(0xE0EDU);
            set(0x659DAU);
            [[fallthrough]];
        case 0x659DAU:
            refresh();
            if (tick()) leave();
            break;
        case 0x6BFBEU:   // 0x06BFBE..0x06C019: a platform with terrain slot 0x06BF86, until it leaves the box 0x06BF7E
            anim(0x6BF72U);
            depth(0U);
            palette(0x574U);
            set(0x6BFEEU);
            [[fallthrough]];
        case 0x6BFEEU:
            stand();
            tick();
            if (offscreen(0x6BF7EU)) return leave();
            terrain_slot(0x6BF86U);
            break;
        case 0x5E6E6U:   // 0x05E6E6..0x05E77D: falls slowly for 15 frames, then blinks (+0x14 bit 3) for 15 more
            anim(0x62F6CU);
            palette(0x124U);
            still();
            word(0x6CU, 0U);
            word(0x6EU, 0U);
            set(0x5E71AU);
            [[fallthrough]];
        case 0x5E71AU:
            lng(0x34U, lng(0x34U) - 0x6AAU);
            ok &= advance_motion_in_work_ram(r, a + 0x28U).has_value();
            tick();
            word(0x6CU, word(0x6CU) + 1U);
            if (word(0x6CU) > 0xFU) {
                word(0x6CU, 0xFU);
                bit(0x14U, 3U, true);
            }
            if (bit(0x14U, 3U)) {
                word(0x6EU, word(0x6EU) + 1U);
                if (word(0x6EU) > 0xFU) return leave();
            }
            if (offscreen(0x5EFFEU)) leave();
            break;
        default: ok = false; break;
        }
    }

    // 0x0C9212..0x0C92DF: scenery held up by the wall; when 0x10E84C is set (its last panel is gone) it drops, lands,
    // squashes for two frames and breaks into sixteen debris pieces.
    void dropped_prop(std::uint32_t pc) {
        if (pc == 0xC9212U) {
            anim(0xCB9A8U);
            depth(0U);
            palette(0x54EU);
            set(pc = 0xC9242U);
        }
        if (pc == 0xC925AU) {
            still();
            set(pc = 0xC9268U);
        }
        if (pc == 0xC9290U) {
            word(0x34U, 2U);
            byte(0x1DU) = 0xC0U;
            set(pc = 0xC92A2U);
        }
        if (pc == 0xC9242U) {
            if (ram_read_u16(r, 0x10E84CU) != 0U) set(0xC925AU);
            refresh();
        } else if (pc == 0xC9268U) {
            lng(0x34U, lng(0x34U) - 0x5000U);
            collide();
            if (grounded()) set(0xC9290U);
            tick();
        } else {
            refresh();
            word(0x34U, word(0x34U) - 1U);
            const bool broken = word(0x34U) == 0U;
            if (broken) debris();
            tick();
            if (broken) return leave();
        }
        if (offscreen(0xCB6A0U)) leave();
    }

    // --- Six-panel wall 0x0C94A6..0x0C9675. Record 0x0CA7FC + kind * 0x22: hit points, hurtbox, +0x72, +0x74, emitter
    // record, two callbacks, persist flag, cull box, off-screen callback, sound. Panel flags 0x10E82C[kind].
    void draw_map(std::uint32_t descriptor, std::int16_t width, std::int16_t height, std::int16_t x, std::int16_t y) {
        constexpr std::uint32_t layer = 0x10C538U;   // 0x0C9D0C: map cell (0, 0) on the sprite layer, 0x096C10
        const auto clip = clip_stage_layer_window_rect(static_cast<std::int16_t>(ram_read_u16(r, layer + 0x34U)),
            static_cast<std::int16_t>(ram_read_u16(r, layer + 0x36U)), 0, 0, width, height, x, y);
        if (!clip.visible) return;
        StageLayerRamContext context{r, p1, p2, [&](std::uint32_t address, std::uint16_t value) {
            if (address >= 0x3C0000U && address < 0x3C0010U) out.lspc_writes.push_back({address, value});
        }, nullptr};
        ok &= draw_stage_layer_rect_with_descriptor_in_work_ram(context, layer, descriptor,
            static_cast<std::uint16_t>(clip.map_x_d0), static_cast<std::uint16_t>(clip.map_y_d1),
            static_cast<std::uint16_t>(clip.width_d2), static_cast<std::uint16_t>(clip.height_d3),
            static_cast<std::uint16_t>(clip.dst_x_d4), static_cast<std::uint16_t>(clip.dst_y_d5)).has_value();
    }
    // 0x0C974C / 0x0C9792 / 0x0C9806 / 0x0C987C / 0x0C98F2 / 0x0C9968: redraw the seams to both neighbours, then the
    // panel. Each panel k owns four maps from 0x0CACA6 + k * 0x30: broken panel, then the seam to k + 1 with the left
    // side, the right side or both sides broken.
    void break_panel(unsigned kind) {
        struct Area { std::int16_t width, height, x, y; };
        static constexpr Area panels[6] = {{6, 8, 0x24, 0xB}, {4, 8, 0x2D, 0xB}, {2, 8, 0x33, 0xB},
                                           {7, 8, 0x38, 0xB}, {8, 0xC, 0x42, 0xF}, {7, 0xC, 0x4D, 0xF}};
        static constexpr Area seams[5] = {{3, 8, 0x2A, 0xB}, {2, 8, 0x31, 0xB}, {3, 8, 0x35, 0xB},
                                          {3, 0xC, 0x3F, 0xF}, {3, 0xC, 0x4A, 0xF}};
        const auto draw = [&](std::uint32_t map, const Area& area) { draw_map(map, area.width, area.height, area.x, area.y); };
        const auto broken = [&](unsigned k) { return at(0x10E82CU + k) != 0U; };
        const auto maps = [](unsigned k) { return 0xCACA6U + k * 0x30U; };
        if (kind == 5U) ram_write_u16(r, 0x10E84CU, 0xFFFFU);
        at(0x10E82CU + kind) = 0xFFU;
        if (kind > 0U) draw(maps(kind - 1U) + (broken(kind - 1U) ? 0x24U : 0x18U), seams[kind - 1U]);
        if (kind < 5U) draw(maps(kind) + (broken(kind + 1U) ? 0x24U : 0x0CU), seams[kind]);
        draw(maps(kind), panels[kind]);
    }
    void panel_rocks(unsigned kind) {   // 0x0C96EA -> 0x0CA70C: +2 + 1 falling pieces 0x0CA68C at (+0, +2)
        const auto table = 0xCB85AU + kind * 8U;
        const auto dx = rom16(table), dy = rom16(table + 2U), last = rom16(table + 4U), look = rom16(table + 6U);
        for (unsigned k = 0U; k <= last && ok; ++k) {
            const auto rock = spawn(0xCA68CU, 0x2CU, 0x1013ECU).a0;
            place(rock, dx, dy);
            ram_write_u16(r, rock + 0x34U, static_cast<std::uint16_t>((rng() & 0xFU) + 1U));
            const auto drift = rng();
            ram_write_u16(r, rock + 0x32U, drift);
            ram_write_u16(r, rock + 0x30U, static_cast<std::uint16_t>(drift & 7U));
            if ((rng() & 1U) != 0U) ram_write_u32(r, rock + 0x30U, 0U - ram_read_u32(r, rock + 0x30U));
            ram_write_u16(r, rock + 0x6CU, static_cast<std::uint16_t>((rng() & 3U) + look));
            ram_write_u32(r, rock + 0x6EU, 0xCA63CU);
            ram_write_u32(r, rock + 0x72U, 0xCA66CU);
        }
    }
    void item_shower(std::uint32_t list) {   // 0x0CA5BA: eight items 0x05E4C6 thrown at random
        for (unsigned k = 0U; k < 8U && ok; ++k, list += 0x12U) {
            const auto dy = static_cast<std::uint16_t>((rng() & 0x1FU) + rom16(list + 0xCU));
            const auto dx = static_cast<std::uint16_t>((rng() & 0x1FU) + rom16(list + 0xAU));
            const auto drop = item(dx, dy, rom16(list), rom16(list + 0xEU));
            ram_write_u16(r, drop + 0x70U, rom16(list + 0x10U));
            const auto roll = rng();
            const auto speed = static_cast<std::uint32_t>(roll) * 2U;
            ram_write_u32(r, drop + 0x30U, rom32(list + 2U) + ((roll & 1U) != 0U ? speed : 0U - speed));
            ram_write_u32(r, drop + 0x34U, rom32(list + 6U) + static_cast<std::uint32_t>(rng()) * 2U);
        }
    }
    void wall(std::uint32_t pc) {
        const unsigned kind = word(0x6CU);
        if (kind > 5U) { ok = false; return; }   // the callbacks of kinds 6..31 are not translated
        if (pc == 0xC94A6U) {
            const auto record = 0xCA7FCU + kind * 0x22U;
            lng(0x6EU, record);
            lng(0x50U, rom32(record + 2U));
            word(0x72U, rom16(record + 6U));
            word(0x74U, rom16(record + 8U));
            const auto hurtbox = lng(0x50U);   // the blast box at +0x76: the hurtbox grown by 0x10 on every side
            word(0x76U, rom16(hurtbox + 2U) - 0x10U);
            word(0x78U, rom16(hurtbox + 4U) - 0x10U);
            word(0x7AU, rom16(hurtbox + 6U) + 0x20U);
            word(0x7CU, rom16(hurtbox + 8U) + 0x20U);
            word(0x7EU, 1U);
            word(0x80U, 1U);
            word(0x82U, 1U);
            word(0x84U, 0xFFFFU);
            word(0x4EU, rom16(record));
            set(0xC9526U);
        }
        const auto record = lng(0x6EU);
        refresh();
        if (at(0x10E82CU + kind) < 2U && hurt()) {
            byte(0x58U) = 0U;
            if (bit(0x14U, 7U) && sword(0x4EU) <= 0) {
                attack(a + 0x76U);
                sound(rom16(record + 0x20U));
                break_panel(kind);
                emitter(rom32(record + 0xAU), 0x1001U);
                panel_rocks(kind);
                item_shower(rom32(0xF9D06U + kind * 8U + ((rng() & 1U) != 0U ? 0U : 4U)));
                return leave();   // the persist flag +0x16 is 0 for these kinds
            }
        }
        if (offscreen(rom32(record + 0x18U))) {
            word(0x72U, word(0x72U) + 0x20U);
            leave();   // no off-screen callback +0x1C for these kinds
        }
    }

    // --- Obstacle 0x05BE74..0x05C185. It stands until the camera word 0x10E7A0 reaches +0x6C, then takes damage in
    // stages: +0x6E the stage, +0x70 the full hit points, +0x72 the stage's threshold. +0x78 tells its part to start.
    void obstacle(std::uint32_t pc) {
        if (pc == 0x5BE74U) {
            palette(0xB5U);
            flash_palette(0x318U);
            lng(0x50U, 0x5C320U);
            depth(0x8848U);
            word(0x4EU, difficulty(0xF828CU));
            anim(0x5C5EEU);
            word(0x6EU, 0U);
            word(0x70U, word(0x4EU));
            byte(0x76U) = byte(0x78U) = 0U;
            ok &= snap_actor_to_floor_in_work_ram(r, p1, a);
            lng(0x60U, 0U);
            spawn(0x5C186U);
            registry(0x5C25CU);
            set(pc = 0x5BEFEU);
        }
        if (pc == 0x5BEFEU) {
            stand();
            follow_up();
            word(0x4EU, word(0x70U));
            tick();
            if (static_cast<std::int16_t>(ram_read_u16(r, 0x10E7A0U)) >= sword(0x6CU)) {
                byte(0x78U) = 0xFFU;
                set(0x5BF3AU);
            }
            return terrain_slot(0x5C3AEU);
        }
        if (pc == 0x5BF3AU) {
            const auto stage = sword(0x6EU);
            word(0x72U, (static_cast<std::uint32_t>(rom16(0xF8278U + static_cast<std::uint32_t>(stage * 2))) * word(0x70U)) >> 8U);
            if (const auto script = rom32(0x5C58AU + static_cast<std::uint32_t>(stage * 4)); script != 0U) {
                anim(script);
                word(0x6EU, word(0x6EU) + 1U);
            }
            if (bit(0x14U, 7U)) return obstacle_destroyed();
            set(pc = 0x5BF8CU);
        }
        if (pc == 0x5BF8CU) {
            stand();
            follow_up();
            hurt();
            byte(0x58U) = 0U;
            if (tick() && sword(0x4EU) <= sword(0x72U)) {
                sound(0x102CU);
                set(0x5BF3AU);
                const auto effects = rom16(0x5C28EU + (word(0x6EU) & ~1U)) >> ((word(0x6EU) & 1U) != 0U ? 0U : 8U);
                if ((effects & 1U) != 0U) emitter(0x5C29AU, 0x1001U);
                if ((effects & 2U) != 0U) emitter(0x5C2ACU, 0xE0EDU);
            }
            if (offscreen(0x5C582U)) return leave();
            terrain_slot(0x5C458U);
            if (bit(0x14U, 7U) || byte(0x76U) != 0U) obstacle_destroyed();
            return;
        }
        if (pc == 0x5C0F6U) {   // wreck
            sound(0x102FU);
            depth(0x8848U);
            byte(0x67U) = 0xFFU;
            word(0x6EU, 9U);
            if (const auto script = rom32(0x5C58AU + 0x24U); script != 0U) {
                anim(script);
                word(0x6EU, word(0x6EU) + 1U);
            }
            registry(0U);
            set(0x5C14AU);
        }
        stand();
        follow_up();
        tick();
        terrain_slot(0x5C32CU);
        if (offscreen(0x5C582U)) {
            free_terrain_slot();
            leave();
        }
    }
    void obstacle_destroyed() {   // 0x05C056: up to four items at the set bits of a random pattern, the blast 0x05C310
        word(0x74U, 0xFFD0U);
        const auto pattern = rng() & 0x1FU;
        byte(0x77U) = static_cast<std::uint8_t>(rom16(0x5C26AU + (pattern & ~1U)) >> ((pattern & 1U) != 0U ? 0U : 8U));
        const auto kinds = rom32(0xF8218U + (rng() & 7U) * 4U);
        for (unsigned k = 0U; k < 4U && ok; ++k) {
            const auto kind = rom16(kinds + k * 2U);
            if ((kind & 0x8000U) != 0U) continue;
            if (byte(0x77U) == 0U) { ok = false; return; }   // the original would search for ever
            bool found = false;
            while (!found) {
                found = (byte(0x77U) & 1U) != 0U;
                byte(0x77U) >>= 1U;
                word(0x74U, word(0x74U) + 0x10U);
            }
            item(word(0x74U), 0x50U, kind, 0U);
        }
        attack(0x5C310U);
        emitter(0x5C2BEU);
        set(0x5C0F6U);
    }
    void obstacle_part(std::uint32_t pc) {   // 0x05C186..0x05C25B: follows the parent's stage +0x6E
        if (pc == 0x5C186U) {
            attach_to_parent();
            palette(0xB5U);
            flash_palette(0x318U);
            depth(0U);
            anim(0x5C5E2U);
            word(0x6EU, 0U);
            lng(0x60U, 0U);
            set(pc = 0x5C1D2U);
        }
        const auto parent = object(0x0CU);
        if (pc == 0x5C1E8U) {
            word(0x6EU, ram_read_u16(r, parent + 0x6EU));
            const auto index = static_cast<std::int16_t>((word(0x6EU) - 1U) * 4U);
            if (const auto script = rom32(0x5C5B6U + static_cast<std::uint32_t>(index)); script != 0U) anim(script);
            set(pc = 0x5C21CU);
        }
        if (pc == 0x5C1D2U ? at(parent + 0x78U) != 0U : ram_read_u16(r, parent + 0x6EU) != word(0x6EU)) set(0x5C1E8U);
        refresh();
        follow_up();
        ok &= step_actor_hit_flash_from_parent_in_work_ram(r, a).valid;
        tick();
        if (!need(object_is_parent_active_in_work_ram(r, a))) leave();
    }

    // --- Gunner 0x039FA2..0x03BABD. +0x6C the target, +0x7A the reload, +0x81 shots left, +0x82 / +0x83 its ranges,
    // +0x86 the aim step, +0x87 the shot's direction, +0x88 the angle, +0x89 / +0x8A the angle's rounding and mask,
    // +0x8D frames without ground, +0x8F frames held off by a wall. +0x91: 0 travel direction, 1 aims low, 3 may kneel,
    // 4 moves, 7 set up.
    bool gunner_height_differs(std::uint32_t player) { return above(player) > 0x30 || above(player) < -0x10; }   // 0x03C18A
    bool gunner_in_reach() {                                                                                    // 0x03BED2
        const auto test = test_actor_target_in_relative_box_in_work_ram(r, a, object(0x6CU),
            box(rom32(0xF6F98U + (byte(0x83U) & 3U) * 4U)));
        ok &= test.valid;
        return !test.outside_carry;
    }
    std::uint8_t gunner_angle() {
        const auto angle = compute_actor_angle_to_target_origin_in_work_ram(r, p2, a, object(0x6CU));
        ok &= angle.valid;
        return angle.angle_byte;
    }
    bool gunner_angle_fits() {   // 0x03BE88
        const auto angle = gunner_angle();
        return static_cast<std::uint8_t>((angle + byte(0x89U)) & byte(0x8AU)) == angle;
    }
    bool gunner_has_shot() {   // 0x03BE5A
        if (nearest().none) return true;
        if (!gunner_in_reach()) return false;
        return !gunner_height_differs(object(0x6CU)) || gunner_angle_fits();
    }
    unsigned gunner_vehicle_plan() {   // 0x03BCA6
        if (gunner_has_shot()) return 0U;
        if (byte(0x8AU) == 0xC0U || !gunner_in_reach()) return 1U;
        return (rng() & 1U) != 0U ? 2U : 1U;
    }
    bool gunner_closer_than(unsigned column) {   // the common part of 0x03BEF6 and 0x03BF3C
        const auto pick = nearest_in(0x3C396U);
        if (pick.none || gunner_height_differs(pick.a0)) return false;
        return distance(pick.a0) < static_cast<std::int16_t>(rom16(0xF6FC8U + (byte(0x82U) & 3U) * 8U + column * 2U));
    }
    bool gunner_at_edge() {   // 0x03C0F2
        return (sword(0x3CU) <= 0x20 && bit(0x91U, 0U)) || (sword(0x3CU) >= 0x120 && !bit(0x91U, 0U));
    }
    bool gunner_should_turn() {   // 0x03BFC0
        byte(0x8CU) = static_cast<std::uint8_t>(byte(0x8CU) + 1U);
        if (static_cast<std::int8_t>(byte(0x8CU)) < 0x1E) return false;
        byte(0x8CU) = 0x1EU;
        if (nearest().none || !nearest_in(0x3C386U).none) return false;
        return !nearest_in(0x3C38EU).none || facing_away(object(0x6CU));
    }
    bool gunner_fires() {   // 0x03BD10
        if (!in_play()) return false;
        if (static_cast<std::int8_t>(byte(0x8BU)) <= 5) {
            if (sword(0x7AU) > 0) return false;
            word(0x7AU, 0U);
            if (!gunner_in_reach()) return false;
        }
        return !bit(0x91U, 4U) || !gunner_height_differs(object(0x6CU)) || gunner_angle_fits();
    }
    void gunner_ground() {   // 0x03BC3A
        stand();
        if (grounded()) return;
        if (sword(0x34U) >= 0) lng(0x34U, 0xFFFF0000U);
        fall();
        if (grounded()) still();
    }
    void gunner_tail() {   // 0x03BC4A, then 0x03B542..0x03B5A5
        if (grounded()) byte(0x8DU) = 0U;
        else {
            byte(0x8DU) = static_cast<std::uint8_t>(byte(0x8DU) + 1U);
            if (static_cast<std::int8_t>(byte(0x8DU)) >= 6) set(0x3A796U);
        }
        gunner_end();
    }
    void gunner_end() {
        if (!targetable(lng(0x6CU))) lng(0x6CU, random_target());
        word(0x7AU, word(0x7AU) - 1U);
        if (sword(0x7AU) < 0) word(0x7AU, 0U);
        if (bit(0x14U, 0U)) byte(0x8FU) = 0x1EU;
        if (ram_read_u16(r, 0x10C31EU) == 5U && ram_read_u16(r, 0x10C320U) == 0U && sword(0x28U) > 0x820 && sword(0x28U) < 0x880)
            set(0x3B1C0U);
        hurt();
        if (bit(0x14U, 7U)) set(0x3B5A6U);
        else byte(0x58U) = 0U;
        if (offscreen(0x3C3A6U)) set(0x3B708U);
    }
    void gunner_fire() {   // 0x03C20E: muzzle flash 0x03B944 and the shot 0x03B9C8, at the direction's muzzle position
        const auto muzzle = (bit(0x13U, 0U) ? 0x3C4CEU : 0x3C48EU) + (byte(0x87U) & 0xFU) * 4U;
        const auto dx = rom16(muzzle), dy = rom16(muzzle + 2U);
        lng(0x70U, muzzle);
        const auto flash = spawn(0x3B944U).a0;
        ok &= inherit_actor_visual_and_flip_flags_in_work_ram(r, a, flash);
        place(flash, dx, dy);
        const auto shot = spawn(0x3B9C8U).a0;
        word(0x2CU, word(0x2CU) + 0xFU);
        word(0x40U, word(0x40U) + 0xFU);
        const auto sweep = place_child_by_terrain_sweep_in_work_ram(r, p1, p2, a, shot, 0xFFU,
            static_cast<std::int16_t>(dx), static_cast<std::int16_t>(dy - 0xFU));
        word(0x2CU, word(0x2CU) - 0xFU);
        word(0x40U, word(0x40U) - 0xFU);
        if (!sweep) { ok = false; return; }
        if (sweep->status_d6 != 0U) ram_write_u32(r, shot, 0x3B718U);
        at(shot + 0x87U) = byte(0x87U);
        ok &= inherit_actor_visual_and_flip_flags_in_work_ram(r, a, shot);
        place(shot, dx, dy);
    }
    void gunner(std::uint32_t pc) {
        if (pc == 0x39FA2U || pc == 0x39FB6U || pc == 0x39FCAU) {
            if (!bit(0x91U, 7U)) {   // 0x03BB14
                if (word(0x6CU) != 0U) bit(0x91U, 4U, true);
                bit(0x91U, 7U, true);
                byte(0x83U) = byte(0x6FU);
                byte(0x82U) = byte(0x71U);
            }
            for (std::uint32_t off = 0x6CU; off <= 0x76U; off += 2U) word(off, 0U);
            lng(0x6CU, nearest().a0);
            byte(0x8AU) = pc == 0x39FA2U ? 0xC0U : pc == 0x39FB6U ? 0xE0U : 0xF0U;
            byte(0x89U) = pc == 0x39FA2U ? 0x20U : pc == 0x39FB6U ? 0x10U : 0x08U;
            ok &= snap_actor_to_floor_in_work_ram(r, p1, a);   // 0x03A062
            bit(0x91U, 3U, false);
            if (sword(0x3CU) <= 0xA0) byte(0x13U) ^= 1U;       // 0x03BABE
            stop();                                            // 0x03BACE
            depth(0x8820U);
            palette(0x238U);
            word(0x4EU, 1U);
            lng(0x50U, 0x3C326U);
            word(0x7AU, difficulty(0xF6EC0U));
            ok &= spawn_water_wake_for_size_in_work_ram(r, a, 2U).valid;
            lng(0x6CU, nearest().a0);
            stop();
            collide();
            const auto surface = is_actor_surface_type_3_in_work_ram(r, a);
            ok &= surface.valid;
            pc = surface.carry ? 0x3A242U : 0x3A122U;
            if (!surface.carry && bit(0x91U, 4U)) { ok = false; return; }   // 0x03A276 (moving gunner) is not translated
        }
        if (pc == 0x3A110U) {
            lng(0x50U, 0x3C326U);
            lng(0x6CU, random_target());
            pc = 0x3A122U;
        }
        switch (pc) {
        case 0x3A122U:   // stand and watch
            still();
            bit(0x91U, 0U, bit(0x13U, 0U));   // 0x03C126 stores the facing inverted; the bchg flips it back
            anim(0x3C54EU);
            set(0x3A14AU);
            [[fallthrough]];
        case 0x3A14AU:
            gunner_ground();
            tick();
            if (bit(0x91U, 4U) && byte(0x8FU) == 0U) {
                const auto player = query_player_actor_targetable_in_work_ram(r, lng(0x6CU));
                if (player.active_carry) {
                    if (need(query_player_vehicle_kind_in_work_ram(r, static_cast<std::uint8_t>(player.slot_index_d0))) != 4U) {
                        const auto plan = gunner_vehicle_plan();
                        if (plan == 1U) set(0x3A2FEU);
                        else if (plan == 2U) set(0x3A3AAU);
                    }
                    if (!gunner_in_reach() && distance(object(0x6CU)) > 0xC0) set(0x3A276U);          // 0x03BEAE
                    if (bit(0x91U, 3U) && !nearest_in(0x3C39EU).none) set(0x3A594U);                   // 0x03C064
                    if (gunner_should_turn()) set(0x3A722U);
                    if (!gunner_at_edge() && gunner_closer_than(0U)) set(0x3A44EU);                    // 0x03BEF6
                    if (gunner_closer_than(1U)) set(0x3A600U);                                         // 0x03BF3C
                } else {
                    lng(0x6CU, random_target());
                }
            } else {
                if (bit(0x91U, 4U)) byte(0x8FU) = static_cast<std::uint8_t>(byte(0x8FU) - 1U);
                if (gunner_should_turn()) set(0x3A722U);
            }
            if (gunner_fires()) set(0x3A81EU);
            break;
        case 0x3A242U:   // on a surface of type 3: wait to leave it
            anim(0x3C54EU);
            set(0x3A258U);
            [[fallthrough]];
        case 0x3A258U: {
            gunner_ground();
            const auto surface = is_actor_surface_type_3_in_work_ram(r, a);
            ok &= surface.valid;
            if (!surface.carry) set(0x3A122U);
            tick();
            return gunner_end();
        }
        case 0x3A81EU: {   // take aim: pick the direction +0x87 and the high or low stance
            const auto target = object(0x6CU);
            if (bit(0x91U, 3U) && word(0x40U) == ram_read_u16(r, target + 0x40U)) { ok = false; return; }   // may kneel (0x03AB8E)
            byte(0x8BU) = 0U;
            lng(0x30U, 0U);
            byte(0x88U) = static_cast<std::uint8_t>(gunner_angle() + byte(0x89U));
            auto mask = byte(0x8AU);
            if (!gunner_height_differs(target)) {
                byte(0x88U) = sword(0x3CU) > static_cast<std::int16_t>(ram_read_u16(r, target + 0x3CU)) ? 0x80U : 0U;
                mask = 0x80U;
            }
            byte(0x88U) = byte(0x87U) = static_cast<std::uint8_t>((byte(0x88U) & mask) >> 4U);
            const bool low = byte(0x88U) > 8U;
            bit(0x91U, 1U, low);
            anim(low ? 0x3CAF8U : 0x3CAD8U);
            set(0x3A8E2U);
            [[fallthrough]];
        }
        case 0x3A8E2U:
            gunner_ground();
            if (tick()) set(0x3A908U);
            break;
        case 0x3A908U:   // swing the gun to the direction: +0x88 becomes the number of steps
            still();
            if (!bit(0x91U, 1U)) {
                anim(0x3CB58U);
                if (!bit(0x13U, 0U)) byte(0x88U) = static_cast<std::uint8_t>(8U - byte(0x88U));
            } else {
                anim(0x3CBECU);
                byte(0x88U) = static_cast<std::uint8_t>(byte(0x88U) - 9U);
                if (bit(0x13U, 0U)) byte(0x88U) = static_cast<std::uint8_t>(6U - byte(0x88U));
            }
            byte(0x88U) = static_cast<std::uint8_t>(byte(0x88U) * 2U);
            byte(0x86U) = 0U;
            set(0x3A982U);
            [[fallthrough]];
        case 0x3A982U:
            gunner_ground();
            tick();
            if ((byte(0x88U) & 0x1FU) == byte(0x86U)) set(0x3A9B8U);
            byte(0x86U) = static_cast<std::uint8_t>(byte(0x86U) + 1U);
            break;
        case 0x3A9B8U:
            still();
            byte(0x86U) = static_cast<std::uint8_t>(byte(0x86U) - 1U);
            byte(0x81U) = static_cast<std::uint8_t>(difficulty(0xF6F44U));
            [[fallthrough]];
        case 0x3A9D4U:   // one shot
            anim(rom32((bit(0x13U, 0U) ? 0x3C406U : 0x3C3C6U) + (byte(0x87U) & 0xFU) * 4U));
            gunner_fire();
            word(0x7AU, difficulty(0xF6F02U));
            set(0x3AA30U);
            [[fallthrough]];
        case 0x3AA30U:
            gunner_ground();
            if ((tick() || static_cast<std::int8_t>(byte(0x81U)) > 1) && sword(0x7AU) <= 0) {
                byte(0x81U) = static_cast<std::uint8_t>(byte(0x81U) - 1U);
                set(static_cast<std::int8_t>(byte(0x81U)) > 0 ? 0x3A9D4U : 0x3AA7EU);
            }
            break;
        case 0x3AA7EU: {   // lower the gun, turning round when it swung past the middle
            still();
            const bool low = bit(0x91U, 1U);
            anim(low ? 0x3CBECU : 0x3CB58U);
            if (static_cast<std::int8_t>(byte(0x86U)) >= (low ? 6 : 8)) {
                byte(0x86U) = static_cast<std::uint8_t>((low ? 0xCU : 0x10U) - byte(0x86U));
                byte(0x13U) ^= 1U;
            }
            set(0x3AAE0U);
            [[fallthrough]];
        }
        case 0x3AAE0U:
            gunner_ground();
            tick();
            if (byte(0x86U) == 0U) set(0x3AB1CU);
            if ((at(0x10000FU) & 1U) == 0U) byte(0x86U) = static_cast<std::uint8_t>(byte(0x86U) - 1U);
            break;
        case 0x3AB1CU:
            still();
            word(0x7AU, difficulty(0xF6EC0U));
            anim(bit(0x91U, 1U) ? 0x3CB38U : 0x3CB18U);
            set(0x3AB68U);
            [[fallthrough]];
        case 0x3AB68U:
            gunner_ground();
            if (tick()) set(0x3A110U);
            break;
        case 0x3B5A6U:   // killed: the gun 0x03B730 flies off, then the common death reaction and its first frame
            spawn_at(0x3B730U, 0, 0x18);
            set(0x3B5D0U);
            [[fallthrough]];
        case 0x3B5D0U:
            return react_and_run();
        case 0x3B708U:
            return leave();
        default: ok = false; return;
        }
        gunner_tail();
    }

    // 0x03B9C8..0x03BABD: the gunner's shot. Terrain and hits turn it into the burst 0x03B718; water swallows it.
    void gunner_shot(std::uint32_t pc) {
        if (pc == 0x3B9C8U) {
            const auto speed = static_cast<std::int16_t>(difficulty(0xF6F56U));
            const auto part = [&](std::uint32_t table) {   // P2 sine table, 16 directions
                const auto at_p2 = p2_bank1_offset(table + (byte(0x87U) & 0xFU) * 0x20U);
                const auto value = static_cast<std::int16_t>((p2[at_p2] << 8U) | p2[at_p2 + 1U]);
                return static_cast<std::uint32_t>(static_cast<std::int32_t>(value) * speed);
            };
            lng(0x30U, part(0x2E0106U));
            lng(0x34U, part(0x2E0086U));
            word(0x78U, 0x96U);
            palette(0x37BU);
            depth(0xE0EFU);
            byte(0x13U) |= 0x20U;
            sound(0x1064U);
            anim(0x3D482U);
            set(0x3BA44U);
        }
        const auto moved = collide();
        if (!ok) return;
        if (byte(0x90U) == 0U) {
            bool failed = false;
            const WaterSurfaceQuery query = [&](std::uint32_t x, std::uint32_t y, std::uint32_t parent, std::uint16_t tag) {
                const auto surface = query_terrain_surface_tag_in_work_ram(r, p1, a, x, y, parent, tag,
                    std::array{moved->collision.dx, moved->collision.dy});
                if (!surface) failed = true;
                return surface.value_or(WaterSurfaceProbeResult{false, x, y, parent});
            };
            const auto splash = spawn_water_splash_for_size_in_work_ram(r, a, 0U, query);
            ok &= splash.valid && !failed;
            byte(0x90U) = splash.carry ? 0xFFU : 0U;
        }
        if (bit(0x13U, 7U)) {
            if (byte(0x90U) != 0U) return leave();
            set(0x3B718U);
            run_handler();
            return;
        }
        tick();
        word(0x78U, word(0x78U) - 1U);
        if (sword(0x78U) <= 0) set(0x3B718U);
        if (attack(0x3C36EU) != 0U) set(0x3B718U);
        if (offscreen(0x3C3B6U, false)) set(0x3B710U);
    }

    // --- Shield soldier 0x03D648..0x03DE3B. +0x70 its shield, +0x78 the pause before an attack, +0x7A its reach,
    // +0x7E / +0x80 the item it carries, +0x84 the hit class, +0x86 frames without ground, +0x87 frames before a turn,
    // +0x8E: 0 walks, 1 shield hit, 2 may reach other heights, 3 the upper of the two reaches, 5 attack type, 6 carries
    // an item, 7 dropped it.
    std::uint32_t shield() { return object(0x70U); }
    bool soldier_other_level(std::uint32_t player) {   // 0x03F518
        return bit(0x8EU, 2U) && (above(player) > 0x40 || above(player) < -0x30);
    }
    bool soldier_at_edge() {   // 0x03F546
        return (sword(0x3CU) <= 0x20 && bit(0x13U, 0U)) || (sword(0x3CU) >= 0x120 && !bit(0x13U, 0U));
    }
    bool soldier_leaves_view() {   // 0x03F960
        if (sword(0x3CU) < 0x128 && sword(0x3CU) > 0x18) return false;
        byte(0x8AU) = static_cast<std::uint8_t>(byte(0x8AU) + 1U);
        if (static_cast<std::int8_t>(byte(0x8AU)) < 0x1E) return false;
        byte(0x88U) = 6U;
        return true;
    }
    bool soldier_backs_off() {   // 0x03F64C
        if (soldier_at_edge()) return false;
        const auto pick = nearest();
        return !pick.none && !soldier_other_level(pick.a0) && static_cast<std::int16_t>(distance(pick.a0) + 8) <= sword(0x7AU);
    }
    bool soldier_advances() {   // 0x03F60E
        const auto pick = nearest();
        if (pick.none) return false;
        if (soldier_other_level(pick.a0)) return distance(pick.a0) > 4;
        return static_cast<std::int16_t>(distance(pick.a0) - 0x10) > sword(0x7AU);
    }
    bool soldier_turns() {   // 0x03F680
        byte(0x87U) = static_cast<std::uint8_t>(byte(0x87U) + 1U);
        if (static_cast<std::int8_t>(byte(0x87U)) < 0xF) return false;
        byte(0x87U) = 0xFU;
        constexpr std::uint32_t one = 0x101494U, two = 0x10153CU;
        const bool second = targetable(two);
        if (!targetable(one)) return second && facing_away(two);
        lng(0x74U, one);
        if (!second) return facing_away(one);
        const bool behind_two = facing_away(two);
        lng(0x74U, two);
        if (facing_away(one) == behind_two) return behind_two;
        // One on each side. 0x03F71A loads A1 from A0 over player 2's address, so both comparisons use player 1:
        // it turns only for a player 1 who is behind, more than 0x20 pixels away and at least 0x30 below it.
        if (above(one) > -0x30) return false;
        const auto dx = static_cast<std::int16_t>(ram_read_u16(r, one + 0x3CU) - word(0x3CU));
        return (dx >= 0 ? dx : -dx) > 0x20 && facing_away(one);
    }
    bool soldier_reach() {   // 0x03F88E
        if (!bit(0x8EU, 2U)) return false;
        for (const bool upper : {true, false}) {
            if (nearest_in(upper ? 0x3FE32U : 0x3FE3AU).none) continue;
            bit(0x8EU, 3U, upper);
            return true;
        }
        return false;
    }
    bool soldier_attacks(bool type) {   // 0x03F820 (box 0x03FE22) / 0x03F92A (box 0x03FE2A)
        if (!in_play() || bit(0x8EU, 5U) != type || sword(0x78U) > 0) return false;
        const auto pick = nearest_in(type ? 0x3FE2AU : 0x3FE22U);
        return !pick.none && (type || static_cast<std::int16_t>(distance(pick.a0) - 0x10) <= sword(0x7AU));
    }
    bool soldier_falls() {   // 0x03F7C2
        if (grounded()) { byte(0x86U) = 0U; return false; }
        byte(0x86U) = static_cast<std::uint8_t>(byte(0x86U) + 1U);
        if (static_cast<std::int8_t>(byte(0x86U)) <= 6) return false;
        byte(0x86U) = 6U;
        return true;
    }
    bool soldier_hit() {   // 0x03F43A
        if (hurt()) { byte(0x84U) = byte(0x58U); return true; }
        if (!bit(0x8EU, 1U)) return false;
        byte(0x5AU) = at(shield() + 0x5AU);
        return true;
    }
    bool soldier_gone() {   // 0x03FAF2
        return sword(0x3CU) < -0x40 || sword(0x3CU) > 0x1C0 || offscreen(0x3FE4AU);
    }
    void soldier_palettes() {
        palette(bit(0x8EU, 6U) ? 0x3C7U : 0x238U);
        flash_palette(bit(0x8EU, 6U) ? 0x171U : 0x38CU);
    }
    void soldier(std::uint32_t pc) {
        if (pc == 0x3D648U || pc == 0x3D656U) {
            byte(0x8EU) = 0U;   // 0x03F1F2
            const auto type = sword(0x6CU) < 2 ? word(0x6CU) : rng();
            bit(0x8EU, 5U, (type & 1U) != 0U);
            word(0x7CU, word(0x6EU));
            if (word(0x6EU) != 0U) bit(0x8EU, 0U, true);
            if (word(0x70U) != 0xFFFFU) {
                word(0x7EU, word(0x70U));
                word(0x80U, word(0x72U));
                bit(0x8EU, 6U, true);
            }
            for (std::uint32_t off = 0x6CU; off <= 0x72U; off += 2U) word(off, 0U);
            if (pc == 0x3D648U) bit(0x8EU, 2U, true);
            ok &= snap_actor_to_floor_in_work_ram(r, p1, a);   // 0x03F264
            stop();
            collide();
            if (sword(0x3CU) < 0x100) byte(0x13U) |= 1U;
            soldier_palettes();
            depth(0x8820U);
            byte(0x8CU) = 0U;
            word(0x4EU, 1U);
            lng(0x50U, bit(0x8EU, 4U) ? 0x3FCB8U : 0x3FCACU);
            const auto carried = spawn_at(0x3EC04U, 0, 0, 0x0EU);
            at(carried + 0x8EU) = byte(0x8EU);
            lng(0x70U, carried);
            word(0x78U, difficulty(0xF742CU));
            ok &= spawn_water_wake_for_size_in_work_ram(r, a, 2U).valid;
            word(0x7AU, difficulty(0xF7316U));
            if (bit(0x8EU, 5U)) word(0x7AU, 0x34U);
            stop();
            collide();
            const auto surface = is_actor_surface_type_3_in_work_ram(r, a);
            // 0x03D7A2 (surface type 3) and 0x03D86E (walking soldier) are not translated.
            ok &= surface.valid && !surface.carry && !bit(0x8EU, 0U);
            pc = 0x3D69EU;
        }
        if (pc == 0x3D69EU) {   // stand behind the shield
            byte(0x8AU) = 0U;
            stop();
            word(0x26U, 0x100U);
            anim(0x3FEC2U);
            set(0x3D6C4U);
        }
        if (!ok) return;
        bit(0x8EU, 1U, byte(0x8CU) == 0U && (at(shield() + 0x8EU) & 2U) != 0U);                               // 0x03F474
        if (!bit(0x8EU, 4U)) registry(ram_read_u32(r, shield() + 0x50U) != 0U ? 0x3FE14U : 0U);               // 0x03F4A2
        collide();                                                                                           // 0x03F384
        lng(0x34U, grounded() ? 0U : lng(0x34U) - 0x5000U);
        lng(0x30U, 0U);
        tick();
        if (bit(0x8EU, 0U)) {
            if (static_cast<std::int8_t>(byte(0x89U)) > 0) {
                byte(0x89U) = static_cast<std::uint8_t>(byte(0x89U) - 1U);
            } else {
                if (soldier_leaves_view()) set(0x3D86EU);
                if (soldier_backs_off()) set(0x3D964U);
                if (soldier_advances()) set(0x3D86EU);
            }
        }
        if (soldier_turns()) set(0x3D7D6U);
        if (soldier_reach()) set(0x3DE3CU);
        if (soldier_attacks(false)) set(0x3D9DEU);
        if (soldier_attacks(true)) set(0x3DB16U);
        if (soldier_falls()) set(0x3D82AU);
        word(0x78U, word(0x78U) - 1U);
        if (soldier_hit()) {
            if (bit(0x14U, 7U)) {   // 0x03DD58
                registry(0U);
                free_terrain_slot();
                return set(0x3DD70U);
            }
            byte(0x58U) = 0U;
            const auto slope = is_actor_terrain_surface_slope_in_work_ram(r, a);
            ok &= slope.valid;
            set(slope.carry ? 0x3DC58U : 0x3DC38U);
        }
        if (soldier_gone()) set(0x3EBF4U);
    }
    void soldier_end(std::uint32_t pc) {
        switch (pc) {
        case 0x3DD70U:   // killed
            if (!bit(0x8EU, 6U)) {
                byte(0x5AU) = 0xFFU;
                byte(0x58U) = byte(0x84U);
                if (bit(0x8EU, 4U) && byte(0x58U) != 0U) byte(0x71U) = 0xFFU;   // 0x08B88E
                return react_and_run();
            }
            if (!bit(0x8EU, 7U)) {   // 0x03FC3C: drop the item
                item(0U, 4U, word(0x7EU), word(0x80U));
                bit(0x8EU, 7U, true);
            }
            ok &= release_actor_palette_slots_in_work_ram(r, a).valid;   // 0x03F4D2
            palette(at(0x10FD8FU) != 0U ? 0x39FU : 0x3A3U);
            [[fallthrough]];
        case 0x3DDBAU:
            spawn_at(0x3DE1CU, 0, 0x18);
            anim(0x40B74U);
            set(0x3DDF6U);
            break;
        case 0x3DE1CU:
            palette(0x20DU);
            anim(0x40B7AU);
            set(0x3DDF6U);
            break;
        case 0x3DDF6U: break;
        case 0x3EBF4U: return leave();
        case 0x3EBFCU: return leave_with_children();
        default: ok = false; return;
        }
        refresh();
        if (tick()) set(0x3EBF4U);
        if (soldier_gone()) set(0x3EBF4U);
    }

    // 0x03EC04..0x03EE47: the shield, on its bearer until one of them is destroyed; then it flies off, bounces once
    // and blinks out. +0x6C is its gravity.
    bool shield_flight() {   // 0x03F322
        collide();
        lng(0x34U, lng(0x34U) + lng(0x6CU));
        return grounded();
    }
    void shield_actor(std::uint32_t pc) {
        if (pc == 0x3EC04U) {
            soldier_palettes();
            word(0x4EU, difficulty(0xF7242U));
            lng(0x50U, bit(0x8EU, 4U) ? 0x3FCD0U : 0x3FCC4U);   // 0x03FA72
            attach_to_parent();
            anim(0x40A22U);
            set(pc = 0x3EC76U);
        }
        if (pc == 0x3EC76U) {
            const auto bearer = object(0x0CU);
            if (at(bearer + 0x8BU) != byte(0x8BU)) {
                byte(0x8BU) = at(bearer + 0x8BU);
                anim(rom32(0x3FE86U + (byte(0x8BU) & 0xFU) * 4U));
            }
            refresh();
            byte(0x8EU) = at(bearer + 0x8EU);
            word(0x26U, ram_read_u16(r, bearer + 0x26U));
            bit(0x13U, 0U, (at(bearer + 0x13U) & 1U) != 0U);
            tick();
            if ((at(bearer + 0x14U) & 0x80U) != 0U) {
                lng(0x50U, 0U);
                set(0x3ED52U);
            } else {
                const bool hit = hurt();
                if (hit) byte(0x58U) = 0U;
                bit(0x8EU, 1U, hit);
                if (bit(0x14U, 7U)) {
                    ram_write_u32(r, bearer, 0x3DCCEU);
                    ok &= rebase_and_refresh_actor_to_stage_in_work_ram(r, a, 0x108000U).has_value();
                    lng(0x50U, 0U);
                    set(0x3ED52U);
                }
            }
            if (!need(object_is_parent_active_in_work_ram(r, a))) set(0x3EBFCU);
            return;
        }
        if (pc == 0x3ED52U) {
            byte(0x58U) = 0U;
            byte(0x5AU) = 0xFFU;
            lng(0x50U, 0U);
            word(0x26U, 0x100U);
            word(0x28U, word(0x28U) - 8U);
            word(0x2CU, word(0x2CU) + 0x12U);
        }
        if (pc == 0x3ED52U || pc == 0x3EDCEU) {
            const bool first = pc == 0x3ED52U;
            lng(0x34U, first ? 0x7AE14U : 0x99999U);
            lng(0x6CU, first ? 0xFFFF62B7U : 0xFFFE147BU);
            lng(0x30U, first ? 0x3D70AU : 0x33333U);
            anim(0x409C0U);
            set(pc = first ? 0x3EDA4U : 0x3EDFCU);
        }
        if (pc == 0x3EE12U) {
            byte(0x14U) |= 8U;
            word(0x78U, 0x1EU);
            set(pc = 0x3EE24U);
        }
        if (pc == 0x3EDA4U) {
            if (shield_flight()) set(0x3EDCEU);
            tick();
        } else if (pc == 0x3EDFCU) {
            if (shield_flight()) set(0x3EE12U);
            tick();
        } else {
            refresh();
            tick();
            word(0x78U, word(0x78U) - 1U);
            if (sword(0x78U) <= 0) set(0x3EBFCU);
        }
        if (offscreen(0x3FE52U, false)) set(0x3EBFCU);   // 0x03EDB8
    }

    void run(std::uint32_t pc) {
        if (pc >= 0xBE5ECU && pc <= 0xBE7F0U) rebel(pc);
        else if (pc >= 0xC9212U && pc <= 0xC92A2U) dropped_prop(pc);
        else if (pc == 0xC94A6U || pc == 0xC9526U) wall(pc);
        else if (pc >= 0x5BE74U && pc <= 0x5C14AU) obstacle(pc);
        else if (pc >= 0x5C186U && pc <= 0x5C21CU) obstacle_part(pc);
        else if (pc == 0x3B9C8U || pc == 0x3BA44U) gunner_shot(pc);
        else if (pc >= 0x39FA2U && pc <= 0x3B708U) gunner(pc);
        else if (pc >= 0x3D648U && pc <= 0x3D6C4U) soldier(pc);
        else if (pc >= 0x3DD70U && pc <= 0x3EBFCU) soldier_end(pc);
        else if (pc >= 0x3EC04U && pc <= 0x3EE24U) shield_actor(pc);
        else small_effect(pc);
    }
};

// Animation callbacks (command 0x14) of the hut 0x065864, the item kinds 0x40..0x42 and the actors above.
std::optional<bool> run_demo_animation_callback(CartridgeRam& ram, std::span<const std::uint8_t> p1,
    std::span<const std::uint8_t> p2, std::uint32_t a6, std::uint32_t callback) noexcept {
    const bool hurtbox = callback >= 0x3F992U && callback <= 0x3FAD2U && (callback - 0x3F992U) % 0x20U == 0U;
    const bool toss = callback >= 0x62E40U && callback <= 0x62F06U && (callback - 0x62E40U) % 0x4EU % 0xEU == 0U &&
                      (callback - 0x62E40U) % 0x4EU < 0x38U;
    if (!hurtbox && !toss) {
        switch (callback) {
        case 0x3C1FA: case 0x3C314: case 0x5D17C: case 0x62D90: case 0x62DA6: case 0x62DBA: case 0x62DD8: case 0x62DF0:
        case 0x62E0A: case 0x62E1A: case 0x62E2A: case 0x65376: case 0x654DA: case 0x6563C: case 0x656A4: break;
        default: return std::nullopt;
        }
    }
    if (p1.size() != 0x100000U || p2.size() != 0x200000U) return false;
    const NativeActorHost host{};
    NativeActorDispatchResult out{};
    DemoActor actor{ram, p1, p2, a6, host, out};
    const auto facing = [&] { return actor.bit(0x13U, 0U); };
    if (hurtbox) {   // soldier and shield: the hurtbox +0x50 for the pose, the second one while +0x8E bit 4 is set
        actor.lng(0x50U, actor.rom32(callback + (actor.bit(0x8EU, 4U) ? 0x18U : 0xCU)));
        return actor.ok;
    }
    if (toss) {   // 0x062F1A: an item thrown forward at the entry's speed, +0x72 = the thrower's stage 0..2
        const auto stage = (callback - 0x62E40U) / 0x4EU;
        const auto speed = actor.rom32(callback + 6U);
        const bool gem = stage < 2U && (actor.rng() & 1U) != 0U;
        const auto child = actor.item(facing() ? 0xFFEFU : 0x11U, 7U, gem ? 0x3DU : 0x3FU, 0xFFFFU);
        ram_write_u16(ram, child + 0x70U, facing() ? 1U : 0U);
        ram_write_u32(ram, child + 0x30U, facing() ? 0U - speed : speed);
        ram_write_u16(ram, child + 0x72U, static_cast<std::uint16_t>(stage));
        return actor.ok;
    }
    switch (callback) {
    case 0x3C1FA: actor.byte(0x87U) = facing() ? 0U : 8U; actor.gunner_fire(); break;   // aims level, then runs on into 0x03C20E
    case 0x3C314: actor.word(0x7AU, actor.difficulty(0xF6F02U)); break;
    case 0x5D17C: actor.byte(0x76U) = 0xFFU; break;                      // the obstacle's last panel is gone
    case 0x62D90:
        if (actor.bit(0x14U, 0U)) {
            actor.lng(0x60U, 0U - actor.lng(0x60U));
            actor.byte(0x13U) ^= 1U;
        }
        break;
    case 0x62DA6: case 0x62DBA: {   // the item's step counter
        auto& step = actor.byte(0x7CU);
        if (++step >= p1[callback + 7U]) step = 0U;
        if (callback == 0x62DBAU) actor.byte(0x7BU) = step == 0xCU ? 0xFFU : 0U;
        break;
    }
    case 0x62DD8: actor.lng(0x60U, facing() ? 0x14000U : 0xFFFEC000U); break;
    case 0x62DF0:   // 0x05E77E: one frame in four, a puff 8 pixels ahead and above
        if ((actor.rng() & 3U) == 0U)
            actor.place(actor.spawn(0x5E6E6U, 0x1DU, 0x1013ECU).a0, facing() ? 0xFFF8U : 8U, 8U);
        break;
    case 0x62E0A: actor.byte(0x7BU) = (actor.rng() & 1U) == 0U ? 0xFFU : 0U; break;
    case 0x62E1A: case 0x62E2A: actor.byte(0x7BU) = (actor.rng() & 3U) == 0U ? 0xFFU : 0U; break;
    case 0x656A4: {   // the hut throws out one of its +0x6E items, chosen from the eight kinds at +0x74, from (+0x70, +0x72)
        if (actor.word(0x6EU) == 0U || (actor.rng() & 3U) != 0U) break;
        const auto kind = actor.rom16(actor.lng(0x74U) + (actor.rng() & 7U) * 2U);
        const auto child = actor.item(actor.word(0x70U), actor.word(0x72U), kind, 0U, 0x2CU);
        ram_write_u16(ram, child + 0x70U, 0U);
        const auto roll = actor.rng();
        ram_write_u16(ram, child + 0x32U, roll);
        ram_write_u16(ram, child + 0x30U, roll & 3U);
        if ((actor.rng() & 1U) != 0U) ram_write_u32(ram, child + 0x30U, 0U - ram_read_u32(ram, child + 0x30U));
        ram_write_u16(ram, child + 0x34U, static_cast<std::uint16_t>((actor.rng() & 3U) + 5U));
        actor.word(0x6EU, actor.word(0x6EU) - 1U);
        const auto effect = actor.spawn(0x659A0U, 0x2CU, 0x1013ECU).a0;
        actor.place(effect, actor.word(0x70U), actor.word(0x72U));
        ram_write_u16(ram, effect + 0x6CU, actor.word(0x6CU));
        break;
    }
    default: {   // 0x065376, 0x0654DA, 0x06563C: the hut's frame counter
        auto& step = actor.byte(0x7AU);
        ++step;
        if (static_cast<std::int8_t>(step) >= static_cast<std::int8_t>(p1[callback + 7U])) step = 0U;
        break;
    }
    }
    return actor.ok;
}

// Functions the stage 7 script (0x0CB1D0...) calls with its command 0x20 as the camera moves on: 0x0C9EEA..0x0C9FA9 place
// the wall D7 (the entry's moveq) at 0x0C9FEE[D7], 0x0C9D4C the prop 0x0C9212 at (0x500, 0xE0), both on the stage.
std::optional<bool> run_demo_stage_hook(CartridgeRam& ram, std::span<const std::uint8_t> p1, std::uint32_t target) noexcept {
    const bool wall = target >= 0xC9EEAU && target <= 0xC9FA4U && (target - 0xC9EEAU) % 6U == 0U;
    if (!wall && target != 0xC9D4CU) return std::nullopt;
    if (p1.size() != 0x100000U) return false;
    const auto child = allocate_object_in_work_ram(ram, wall ? 0xEU : 0x1DU, 0U, wall ? 0xC94A6U : 0xC9212U, 0x1013ECU);
    if (!child || child->a0 < 0x100000U || child->a0 > 0x10FF00U) return false;
    std::uint32_t x = 0x500U, y = 0xE0U;
    if (wall) {
        const std::uint32_t kind = p1[target + 1U];
        ram_write_u16(ram, child->a0 + 0x6CU, static_cast<std::uint16_t>(kind));
        x = rom_read_be_u16(p1, 0xC9FEEU + kind * 4U);
        y = rom_read_be_u16(p1, 0xC9FF0U + kind * 4U);
    }
    ram_write_u32(ram, child->a0 + 0x28U, x << 16U);
    ram_write_u32(ram, child->a0 + 0x2CU, y << 16U);
    ram_write_u32(ram, child->a0 + 0x38U, 0x10E76AU);
    return true;
}

bool run_demo_actor(CartridgeRam& ram, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
                    std::uint32_t a, std::uint32_t pc, const NativeActorHost& host, NativeActorDispatchResult& out) {
    if (p1.size() != 0x100000U || p2.size() != 0x200000U) return false;
    ScopedRamTransaction tx(ram);
    DemoActor actor{tx.ram(), p1, p2, a, host, out};
    actor.run(pc);
    if (!actor.ok) return false;
    tx.commit();
    return true;
}
}  // namespace
