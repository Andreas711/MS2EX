// The shared original routines of CampaignActor (campaign_actor.h), on the helpers of the earlier missions' actors.

namespace {
// Runs `work` on the same actor through the earlier missions' struct and takes over its verdict.
template <class Work> auto on_base(CampaignActor& c, Work work) {
    Mission2Actor m{{{c.r, c.p1, c.p2, c.a, c.host, c.out}}};
    if constexpr (std::is_void_v<decltype(work(m))>) {
        work(m);
        c.ok &= m.ok;
    } else {
        const auto result = work(m);
        c.ok &= m.ok;
        return result;
    }
}
StageLayerRamContext layer_context(CampaignActor& c) {
    return {c.r, c.p1, c.p2, [&c](std::uint32_t address, std::uint16_t value) {
        if (address >= 0x3C0000U && address < 0x3C0010U) c.out.lspc_writes.push_back({address, value});
    }, nullptr};
}
// D2 / D3 for a terrain query, or nothing when an unknown register is among them.
std::optional<std::array<std::uint32_t, 2>> known_pair(std::uint32_t d2, std::uint32_t d3) {
    if (d2 == CampaignActor::kFromElsewhere || d3 == CampaignActor::kFromElsewhere) return std::nullopt;
    return std::array<std::uint32_t, 2>{d2, d3};
}
}  // namespace

// --- Animation, motion and display ---
void CampaignActor::anim(u32 script, u16 speed) { init_actor_animation_in_work_ram(r, a, script, speed); }
bool CampaignActor::tick() {
    const auto step = tick_actor_animation_in_work_ram(r, p1, p2, a, host.bios_d00046);
    out.lspc_writes.insert(out.lspc_writes.end(), step.lspc_writes.begin(), step.lspc_writes.end());
    ok &= step.ok;
    drew = step.blocks_walked;
    time_left = step.time_left;
    return step.carry;
}
bool CampaignActor::tick_track(u32 track) {
    if (track < a || track >= a + 0xF8U) { fail("a track outside the actor", track); return false; }
    const auto step = tick_actor_animation_track_in_work_ram(r, p1, p2, a, track - a, host.bios_d00046);
    out.lspc_writes.insert(out.lspc_writes.end(), step.lspc_writes.begin(), step.lspc_writes.end());
    ok &= step.ok;
    return step.carry;
}
void CampaignActor::refresh() { static_cast<void>(refresh_node(a + 0x28U)); }
CampaignActor::Point CampaignActor::refresh_node(u32 node) {
    if (node < 0x100000U || node > 0x10FF00U || (node & 1U) != 0U) { fail("a service declined"); return {}; }
    was_x = ram_read_u32(r, node + 0x14U);
    was_y = ram_read_u32(r, node + 0x18U);
    ok &= refresh_motion_in_work_ram(r, node).has_value();
    return {ram_read_u32(r, node + 0x14U), ram_read_u32(r, node + 0x18U)};
}
void CampaignActor::advance() {
    was_x = lng(0x3CU);
    was_y = lng(0x40U);
    ok &= advance_motion_in_work_ram(r, a + 0x28U).has_value();
}
void CampaignActor::stop() { on_base(*this, [](auto& m) { m.stop(); }); }
bool CampaignActor::offscreen(u32 box, bool moving_away) {
    return on_base(*this, [=](auto& m) { return m.offscreen(box, moving_away); });
}
void CampaignActor::palette(u16 id, u8 flags) {
    const auto slot = allocate_actor_palette_slot_in_work_ram(r, a, id, flags);
    ok &= slot.valid && !slot.trapped;
}
void CampaignActor::release_palettes() { on_base(*this, [](auto& m) { m.release_palettes(); }); }
void CampaignActor::flash_palette(u16 id) { on_base(*this, [=](auto& m) { m.flash_palette(id); }); }
void CampaignActor::fade_palette_slot(u8 slot, u16 id, u8 mode) {
    const u32 record = 0x10921AU + slot * 16U;
    const auto change = plan_palette_slot_upload(p1, slot, id, mode, ram_read_u32(r, record + 6U),
        r8(record + 0x0AU), r8(record + 0x0CU));
    if (!change) { fail("a service declined"); return; }
    if (!change->updated) return;
    ram_write_u32(r, record + 6U, change->source_address);
    w8(record + 0x0AU, change->mode);
    w8(record + 0x0CU, change->flags_0c);
}
void CampaignActor::set_palette_slot(u8 slot, u16 id) {
    if (slot >= r16(0x100U)) { fail("a service declined"); return; }
    const u32 record = 0x10921AU + slot * 16U, source = 0x200000U + id * 32U;
    if (ram_read_u32(r, record + 2U) == source && ram_read_u32(r, record + 6U) == 0U) return;
    ram_write_u32(r, record + 2U, source);
    ram_write_u32(r, record + 6U, 0U);
    w8(record + 0x0CU, r8(record + 0x0CU) | 1U);
}
void CampaignActor::front_layer() { on_base(*this, [](auto& m) { m.front_layer(); }); }
void CampaignActor::back_layer() { ok &= select_actor_back_lspc_layer_in_work_ram(r, a); }
bool CampaignActor::follow_path() { return need(run_path_script_in_work_ram(r, p1, p2, a, host.bios_d00046)); }

// --- The object list ---
CampaignActor::Child CampaignActor::spawn(u32 handler, u16 room) { return spawn(handler, room, a); }
CampaignActor::Child CampaignActor::spawn(u32 handler, u16 room, u32 parent) {
    const auto child = on_base(*this, [=](auto& m) { return m.spawn(handler, room, parent); });
    return {child.a0, child.made};
}
void CampaignActor::restart(u32 object, u32 handler) {   // only an object of the first level: it keeps its place and slot
    if (r16(object + 0x10U) != 0U) { fail("trap"); return; }
    ok &= unlink_and_free_object_in_work_ram(r, object).valid;
    w32(object, handler);
}
void CampaignActor::free_children() { ok &= free_object_descendants_in_work_ram(r, a).valid; }
void CampaignActor::inherit(u32 child, u16 dx, u16 dy) {
    on_base(*this, [=](auto& m) { m.inherit(child, static_cast<s16>(dx), static_cast<s16>(dy)); });
}
void CampaignActor::place(u32 child, u16 dx, u16 dy) {
    was_x = r32(child + 0x3CU);
    was_y = r32(child + 0x40U);
    on_base(*this, [=](auto& m) { m.place(child, dx, dy); });
}
u32 CampaignActor::emitter(u32 record) { return on_base(*this, [=](auto& m) { return m.emitter(record); }); }
// P1 0x0CA724: pieces of 0x0CA68C under the effect root, thrown up and to either side.
void CampaignActor::debris_shower(u16 dx, u16 dy, u16 count, u16 first_kind, u16 up_mask, u16 up_least, u16 side_mask,
                                  u16 side_least, u16 kind_mask) {
    for (u32 k = 0U; k < (count == 0U ? 0x10000U : count) && ok; ++k) {
        const auto piece = spawn(0xCA68CU, 0x2CU, 0x1013ECU).a0;
        place(piece, dx, dy);
        w16(piece + 0x34U, (rng() & up_mask) + up_least);
        const auto roll = rng();
        w16(piece + 0x32U, roll);
        w16(piece + 0x30U, (roll & side_mask) + side_least);
        if ((rng() & 1U) != 0U) w32(piece + 0x30U, 0U - r32(piece + 0x30U));
        w16(piece + 0x6CU, (rng() & kind_mask) + first_kind);
        w32(piece + 0x6EU, 0xCA63CU);
        w32(piece + 0x72U, 0xCA66CU);
    }
}
void CampaignActor::leave() {
    on_base(*this, [](auto& m) { m.leave(); });
    gone = true;
}
void CampaignActor::leave_with_children() {
    on_base(*this, [](auto& m) { m.leave_with_children(); });
    gone = true;
}
void CampaignActor::run_state() {
    if (!on_base(*this, [](auto& m) { return m.run_handler(); })) gone = true;
}
void CampaignActor::enter(u32 handler) {
    const auto named = lng(0U);
    set(handler);
    run_state();
    if (!gone && lng(0U) == handler) set(named);
}

// --- Terrain ---
namespace {
u32 surface_of(CampaignActor& c, const std::optional<TerrainCollisionEntryResult>& moved) {
    if (!moved) { c.fail("a service declined"); return 0U; }
    c.flags = static_cast<std::uint16_t>(moved->collision.flags);
    return moved->collision.surface;
}
}  // namespace
void CampaignActor::stand() {
    was_x = lng(0x3CU);
    was_y = lng(0x40U);
    on_base(*this, [](auto& m) { m.stand(); });
}
u32 CampaignActor::collide_surface() {
    was_x = lng(0x3CU);
    was_y = lng(0x40U);
    return surface_of(*this, run_terrain_collision_entry_in_work_ram(r, p1, p2, a));
}
u32 CampaignActor::fall_surface() {
    lng(0x34U, lng(0x34U) - 0x5000U);
    return collide_surface();
}
u32 CampaignActor::air_move_surface() {
    was_x = lng(0x3CU);
    was_y = lng(0x40U);
    return surface_of(*this, run_bounded_airborne_collision_entry_in_work_ram(r, p1, p2, a));
}
u32 CampaignActor::slide_surface() {
    was_x = lng(0x3CU);
    was_y = lng(0x40U);
    return surface_of(*this, run_grounded_collision_entry_in_work_ram(r, p1, p2, a));
}
u32 CampaignActor::ground_move_surface() {
    was_x = lng(0x3CU);
    was_y = lng(0x40U);
    return surface_of(*this, run_bounded_grounded_collision_entry_in_work_ram(r, p1, p2, a));
}
void CampaignActor::snap_to_floor(bool bounded) {
    if (bounded) ok &= snap_actor_to_floor_impl(r, p1, a, true);
    else on_base(*this, [](auto& m) { m.snap_to_floor(); });
}
bool CampaignActor::floor_beside(u16 reach) { return need(find_floor_beside_in_work_ram(r, p1, p2, a, reach)); }
u32 CampaignActor::drop_surface() {     // falls through thin platforms
    was_x = lng(0x3CU);
    was_y = lng(0x40U);
    return surface_of(*this, run_platform_drop_collision_entry_in_work_ram(r, p1, p2, a));
}
u32 CampaignActor::reference_x() {
    const auto reference = lng(0x38U);
    return reference != 0U ? r32(reference + 0x14U) : kFromElsewhere;
}
u32 CampaignActor::ground_offset(u32 surface) {   // surface kind 6 has steps of half a pixel (0x099FB0)
    if ((surface >> 16) == 6U) return (surface << 16) | ((word(0x28U) & 7U) >> 1);
    return (surface << 16) | (surface >> 16);
}
CampaignActor::Floor CampaignActor::floor_below(u16 dy) {
    const auto frame = lng(0x38U);
    const auto start = lng(0x2CU) + (frame == 0U ? 0U : r32(frame + 0x18U));
    const auto probe = probe_terrain_floor_in_work_ram(r, p1, p2, a, dy);
    if (!probe) { fail("a service declined"); return {}; }
    const auto surface = ram_read_u32(r, 0x10C3B0U);
    if (!probe->hit) return {start, surface, false, true, probe->d2, probe->d3, probe->flags_d6};
    return {(start & 0xFFFF0000U) | static_cast<u16>(probe->delta_pixels), surface, true, probe->delta_pixels == 0,
            probe->d2, probe->d3, probe->flags_d6};
}
u8 CampaignActor::sweep_child(u32 child, u8 d0, u16 dx, u16 dy) {
    return need(place_child_by_terrain_sweep_in_work_ram(r, p1, p2, a, child, d0, static_cast<s16>(dx),
        static_cast<s16>(dy))).status_d6;
}
u16 CampaignActor::terrain_between(u16 x, u16 y, u16 to_x, u16 to_y) {
    return need(probe_terrain_segment_from_offset_in_work_ram(r, p1, p2, a, static_cast<s16>(x), static_cast<s16>(y),
        static_cast<s16>(to_x), static_cast<s16>(to_y)));
}
bool CampaignActor::wall_beside(u16 dx, u16 dy) {
    return (need(probe_terrain_segment_from_offset_in_work_ram(r, p1, p2, a, 0, 0, static_cast<s16>(dx),
        static_cast<s16>(dy))) & 2U) != 0U;
}
bool CampaignActor::surface_at(u16 dx, u16 dy, u32 d2, u32 d3) {
    return need(query_terrain_at_offset_in_work_ram(r, p1, a, dx, dy, known_pair(d2, d3)));
}
bool CampaignActor::ledge_ahead(u16 dx) { return need(probe_terrain_ledge_in_work_ram(r, p1, p2, a, static_cast<s16>(dx))); }
u16 CampaignActor::vehicle_terrain(u32 record, bool grounded, bool bounded) {
    return need(run_vehicle_terrain_physics_in_work_ram(r, p1, p2, a, record, grounded, bounded));
}
void CampaignActor::terrain_slot(u32 descriptor, u16 dx, u16 dy) {
    const auto slot = attach_or_update_dynamic_terrain_slot_in_work_ram(r, a, descriptor, static_cast<s16>(dx),
        static_cast<s16>(dy));
    ok &= slot.valid && !slot.trapped;
}
void CampaignActor::free_terrain_slot() { on_base(*this, [](auto& m) { m.free_terrain_slot(); }); }
CampaignActor::Tag CampaignActor::surface_tag(u32 x, u32 y, u32 reference, u16 tag, u32 d2, u32 d3) {
    const auto found = need(query_terrain_surface_tag_in_work_ram(r, p1, a, x, y, reference, tag, known_pair(d2, d3)));
    return {found.d0, found.d1, found.a0, found.carry};
}
void CampaignActor::water_wake(u16 size) { on_base(*this, [=](auto& m) { m.water_wake(size); }); }

// --- Combat, players and sound ---
bool CampaignActor::hurt() {
    const auto boxes = register_combat_actor_hurtboxes_in_work_ram(r, p1, a);
    ok &= boxes.valid && !boxes.trapped && boxes.debug_corner_plans.empty();
    hurt_word = boxes.exit_d0;
    return boxes.hit_flag_carry;
}
CampaignActor::Strike CampaignActor::strike(u32 box) {
    const auto hit = dispatch_combat_actor_attack_in_work_ram(r, p1, p2, a, box);
    ok &= hit.valid && !hit.trapped && !hit.debug_corner_plan && apply_combat_score_handoffs_in_work_ram(r, p1, hit);
    if (hit.clipped_out) return {0U, 0U, hit.exit_d2, hit.exit_d3, 0U};
    return {hit.max_hit_class_d0, hit.max_hp_target_a0, hit.exit_d2, hit.exit_d3, hit.miss_d0};
}
void CampaignActor::registry(u32 descriptor) { on_base(*this, [=](auto& m) { m.registry(descriptor); }); }
void CampaignActor::react(bool second_table) {
    const auto reaction = apply_enemy_death_reaction_in_work_ram(r, p1, p2, a, second_table);
    if (reaction == EnemyDeathReaction::declined) fail("a service declined");
    if (reaction == EnemyDeathReaction::run_body) run_state();
}
int CampaignActor::boarding_player(u32 box) { return on_base(*this, [=](auto& m) { return m.boarding_player(box); }); }
void CampaignActor::bcd_add(u32 value, u32 score_end) {
    bool x = false;
    for (u32 k = 1U; k <= 4U; ++k) {
        const u32 source = r8(value + 4U - k), sum = r8(score_end - k);
        u32 result = (source & 0x0FU) + (sum & 0x0FU) + (x ? 1U : 0U);
        if (result > 9U) result += 6U;
        result += (source & 0xF0U) + (sum & 0xF0U);
        x = result > 0x99U;
        if (x) result -= 0xA0U;
        w8(score_end - k, result);
    }
    if (!x) return;
    w16(score_end - 4U, 0x9999U);
    w8(score_end - 2U, 0x99U);
}
void CampaignActor::mission_complete() { ok &= mission_complete_in_work_ram(r, a); }
void CampaignActor::sound(u16 id) { on_base(*this, [=](auto& m) { m.sound(id); }); }
void CampaignActor::stop_sound(u16 id) { on_base(*this, [=](auto& m) { m.stop_sound(id); }); }
u8 CampaignActor::credits(u16 slot) {
    const auto held = need(credit_bytes_in_work_ram(r, host.bios_credits_d00034));
    return read_credit_slot_bcd(slot, r8(0x10FD82U), r8(0x10FE80U), r8(0x100002U), held[0], held[1]).credit_bcd;
}
bool CampaignActor::can_start(u16 slot) { return (need(credit_mask_in_work_ram(r, host.bios_credits_d00034)) >> (slot & 1U) & 1U) != 0U; }
void CampaignActor::drop_last_life_item(u16 slot) { ok &= drop_last_life_item_in_work_ram(r, p1, p2, a, slot); }
void CampaignActor::checkpoint_tick() { ok &= run_mission_checkpoint_tick_in_work_ram(r, p1, p2); }
void CampaignActor::draw_at(u32 sprite, u32 offset) {   // the sprite, offset from the actor by the two words of `offset`
    ok &= submit_actor_metasprite_in_work_ram(r, p1, p2, a, sprite, static_cast<s16>(offset >> 16), static_cast<s16>(offset)).valid;
}
void CampaignActor::latch_inputs() { ok &= latch_player_inputs_in_work_ram(r); }
void CampaignActor::mission_frame() {   // what the director does after its own state: inputs, combat clocks, checkpoint, camera script
    auto context = layer_context(*this);
    StageCameraScriptHost camera{};
    camera.players = host.camera_players;
    const auto frame = run_mission_frame_in_work_ram(context, a, camera);
    ok &= frame.ok;
}
void CampaignActor::level_label() {     // "LEVEL-n" under the HUD when the soft DIP switch asks for it
    if (!test_soft_dip_credit_level_bit0_in_work_ram(r)) return;
    f_078B98(0x723DU, 0x0B5AU, 5U, 1U);
    f_078BD2(0x72DDU, 3U, r8(0x78C8EU + (u8(r8(0x10FD8BU) + 1U) & 0xFU)));
}
// The joining players share one clock: each counts a call, the last of them takes 8 from the fraction 0x10C51B, and a borrow
// takes one from the decimal seconds 0x10C51A.
void CampaignActor::join_clock() {
    const u8 calls = static_cast<u8>(r8(0x10C51DU) + 1U);
    w8(0x10C51DU, calls);
    if (calls < r8(0x10C51CU)) return;
    w8(0x10C51DU, 0U);
    const u8 fraction = r8(0x10C51BU);
    w8(0x10C51BU, fraction - 8U);
    if (fraction >= 8U) return;
    const u8 left = r8(0x10C51AU);
    w8(0x10C51AU, left == 0U ? 0U : (left & 0x0FU) == 0U ? left - 7U : left - 1U);
}

// --- Numbers ---
u16 CampaignActor::rng() { return need(next_p2_rng_word_in_work_ram(r)); }
u16 CampaignActor::track_done(u32 track, bool ended) {
    if (lng(track) == 0U) fail("no script: a register of the caller");
    return ended ? 0xFFFFU : 0U;
}
CampaignActor::Count CampaignActor::tick_count() {
    const auto ended = tick();
    if (ok && !time_left) fail("a register of the script interpreter");
    return {ended, time_left.value_or(0U)};
}
u32 CampaignActor::refresh_y_long() {   // the parent frame's world Y with the frame number in its low byte
    refresh();
    const auto frame = lng(0x38U);
    if (frame == 0U) fail("a register of the actor before this one");
    return (frame == 0U ? 0U : r32(frame + 0x18U) & 0xFFFFFF00U) | r8(0x105B0AU);
}
bool CampaignActor::rng_was_minus() {   // the closing eor.w into the lagged word, 0x2E bytes past the cursor in the ring
    auto lag = ram_read_u32(r, kP2RngCursorPtrAddress) + 0x2EU;
    if (lag >= kP2RngCursorPtrAddress) lag -= kP2RngTableByteSize;
    return (r16(lag) & 0x8000U) != 0U;
}
u16 CampaignActor::random(u16 range) { return need(next_p2_rng_bounded_in_work_ram(r, range)); }
u16 CampaignActor::difficulty(u32 table) { return need(difficulty_table_word_in_work_ram(r, p1, table, a)); }
u32 CampaignActor::difficulty_mask() {
    const u32 level = r8(0x100088U) == 2U ? r8(0x10FD8BU) & 7U : 3U;
    return (1U << (level + 1U)) - 1U;
}
CampaignActor::Point CampaignActor::polar(u32 speed, u8 angle) {
    const auto vector = need(p2_polar_vector(p2, speed, angle));
    return {vector.d0, vector.d1};
}
u16 CampaignActor::heading(u16 dx, u16 dy) { return need(p2_atan2_byte(p2, static_cast<s16>(dx), static_cast<s16>(dy))); }
CampaignActor::Aim CampaignActor::heading_and_table(u16 dx, u16 dy, u32 a0) {
    // The angle routine loads its table address into A0 only when neither halved distance is zero.
    const auto small = [](u16 distance) {
        const auto half = static_cast<s16>(distance) >> 1;
        return static_cast<u8>(half < 0 ? ~half : half) == 0U;
    };
    return {heading(dx, dy), small(dx) || small(dy) ? a0 : 0x2E0406U};
}

// --- Scenes and stage layers ---
void CampaignActor::scene_sprites(u32 script) {
    if (script >= p1.size()) { fail("a script outside the program", script); return; }
    ok &= reset_scene_sprites_in_work_ram(r, script == 0U ? std::span<const u8>{} : p1.subspan(script), out.lspc_writes);
}
void CampaignActor::scene_camera(u32 script) { ok &= start_scene_camera(r, p1, p2, script, out.lspc_writes); }
void CampaignActor::layer_rect(u32 layer, u32 descriptor, u16 d0, u16 d1, u16 d2, u16 d3, u16 d4, u16 d5) {
    on_base(*this, [=](auto& m) {
        m.redraw(layer, descriptor, static_cast<s16>(d2), static_cast<s16>(d3), static_cast<s16>(d4), static_cast<s16>(d5),
            static_cast<s16>(d0), static_cast<s16>(d1));
    });
}
void CampaignActor::hide_layer(u32 layer) {
    auto context = layer_context(*this);
    ok &= hide_stage_layer_sprites_in_work_ram(context, layer);
}
void CampaignActor::layer_rect_and_sync(u32 layer, u16 d0, u16 d1, u16 d2, u16 d3) {
    auto context = layer_context(*this);
    ok &= draw_stage_layer_rect_and_sync_in_work_ram(context, layer, d0, d1, d2, d3);
}
void CampaignActor::redraw_layer(u32 layer) {
    auto context = layer_context(*this);
    ok &= redraw_stage_layer_in_work_ram(context, layer);
}
// The map picture list at +0x82, sixteen bytes an entry, +0x86 the next one. The picture itself is drawn by the vertical
// blank (0x001428 queues 0x096C62 with these registers); true: the list is over.
bool CampaignActor::next_map_picture() {
    const auto entry = lng(0x82U) + word(0x86U) * 16U;
    const auto descriptor = r32(entry);
    if (descriptor == 0xFFFFFFFFU) return true;
    std::array<u32, 14> registers{};
    for (u32 k = 0U; k < 6U; ++k) registers[k] = r8(entry + 0x0AU + k);
    registers[8] = 0x10D5BEU;
    registers[9] = descriptor;
    registers[13] = 0x108000U;
    word(0x92U, r16(entry + 4U));
    word(0x98U, r16(entry + 6U));
    ok &= enqueue_frame_vblank_callback_in_work_ram(r, 0x096C62U, a, registers).enqueued;
    set_lspc_auto_animation_speed_in_work_ram(r, r16(entry + 8U), [this](u32 address, u16 value) {
        out.lspc_writes.push_back({address, value});
    });
    word(0x86U, word(0x86U) + 1U);
    return false;
}

// --- Entry points for the frame loop ---
namespace {
bool run_campaign_actor(CartridgeRam& ram, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
                        std::uint32_t a, std::uint32_t handler, const NativeActorHost& host, NativeActorDispatchResult& out) {
    if (p1.size() != 0x100000U || p2.size() != 0x200000U) return false;
    ScopedRamTransaction tx(ram);
    CampaignActor actor{tx.ram(), p1, p2, a, host, out};
    if (!actor.run_named_state(handler) || !actor.ok) return false;
    tx.commit();
    return true;
}

std::optional<bool> run_campaign_animation_callback(CartridgeRam& ram, std::span<const std::uint8_t> p1,
    std::span<const std::uint8_t> p2, std::uint32_t a6, std::uint32_t callback, std::uint32_t payload,
    std::uint8_t bios_d00046, std::vector<LspcRegisterWrite>& lspc) {
    if (p1.size() != 0x100000U || p2.size() != 0x200000U) return std::nullopt;
    const NativeActorHost host{bios_d00046, std::nullopt};
    NativeActorDispatchResult out{};
    CampaignActor actor{ram, p1, p2, a6, host, out};
    if (!actor.run_animation_callback(callback, payload)) return std::nullopt;
    lspc.insert(lspc.end(), out.lspc_writes.begin(), out.lspc_writes.end());
    return actor.ok;
}
std::optional<bool> run_campaign_stage_hook(StageLayerRamContext& context, std::uint32_t target) {
    if (context.p1.size() != 0x100000U || context.p2.size() != 0x200000U) return std::nullopt;
    const NativeActorHost host{};
    NativeActorDispatchResult out{};
    CampaignActor director{context.ram, context.p1, context.p2, 0x101344U, host, out};
    if (!director.run_stage_hook(target)) return std::nullopt;
    for (const auto& write : out.lspc_writes) context.reg_write(write.address, write.data);
    return director.ok;
}
}  // namespace
