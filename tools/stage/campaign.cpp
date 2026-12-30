#include "world.h"

// The generated actor code (src/recomp/campaign_*.cpp) and what it needs from the shared routines: registers a routine leaves
// for its caller, and script or box pointers outside the program. tools/check_actor_states_reference.py and
// tools/check_system_return.py compare the same code with MAME.
namespace {
#define CAMPAIGN_CHECK(condition) do { if (!(condition)) { std::cerr << "campaign: " #condition "\n"; \
    return stage_failure(__FILE__, __LINE__); } } while (false)

// 0x0C742E..0x0C7499: the score screen waits for its picture, then 15 frames, and opens a panel for each player. The panels
// know their player from +0x72.
int score_panels() {
    const auto a = World::actor;
    World w;
    w.add(0x000C742EU);
    CAMPAIGN_CHECK(w.run() && w.r32(a) == 0x000C742EU);
    w.b(a + 0x5EU) = 1U;
    CAMPAIGN_CHECK(w.run() && w.r32(a) == 0x000C7444U && w.r16(a + 0x70U) == 0x0EU);
    w.w32(0x10E86EU, 0x00000100U); w.w32(0x10E878U, 0x00000200U);                    // the second player leads
    for (int frame = 0; frame < 13; ++frame) CAMPAIGN_CHECK(w.run() && w.r32(a) == 0x000C7444U);
    CAMPAIGN_CHECK(w.r32(w.r32(a + 8U)) != 0x000C7574U);
    CAMPAIGN_CHECK(w.run() && w.r32(a) == 0x000C749AU && w.b(a + 0x5EU) == 0U && w.r16(a + 0x70U) == 0U);
    const auto second = w.r32(a + 8U), first = w.r32(second + 8U);                   // a child goes in right after its parent
    CAMPAIGN_CHECK(w.r32(second) == 0x000C7574U && w.r32(first) == 0x000C7574U);
    CAMPAIGN_CHECK(w.r32(second + 0x0CU) == a && w.r32(first + 0x0CU) == a);
    CAMPAIGN_CHECK(w.r16(second + 0x72U) == 1U && w.r16(first + 0x72U) == 0U);
    return 0;
}

// 0x078186 returns with D0 changed, and 0x0A0546 goes on with that word.
int hurtbox_leftover() {
    const auto a = World::actor;
    const auto leftover = [&](std::uint16_t type, std::uint16_t x) {
        World w;
        w.add(0x000659DAU);
        w.c16(0x100U, type);
        w.c16(0x102U, 4U); w.c16(0x104U, 0xFFF8U); w.c16(0x106U, 20U); w.c16(0x108U, 32U); w.c16(0x10AU, 0x8000U);
        w.w32(a + 0x50U, 0x00000100U);
        w.w16(a + 0x3CU, x); w.w16(a + 0x40U, 0x0130U);
        const auto boxes = register_combat_actor_hurtboxes_in_work_ram(w.ram(), w.p1, a);
        return boxes.valid ? boxes.exit_d0 : std::nullopt;
    };
    CAMPAIGN_CHECK(leftover(1U, 0x20U) == std::uint16_t{0x02F8U});     // the slot it took
    CAMPAIGN_CHECK(leftover(3U, 0x20U) == std::uint16_t{0xFFFFU});     // the second list's column loop counted down
    CAMPAIGN_CHECK(leftover(1U, 0x200U) == std::uint16_t{0x0204U});    // off screen: the box's left edge
    CAMPAIGN_CHECK(leftover(1U, 0xFF00U) == std::uint16_t{0U});        // off screen to the left: clipped
    World w;
    w.add(0x000659DAU);
    const auto none = register_combat_actor_hurtboxes_in_work_ram(w.ram(), w.p1, a);
    CAMPAIGN_CHECK(none.valid && !none.exit_d0);                       // no box list: D0 as it came in
    return 0;
}

// 0x0AA6AC gives an empty layer the D0 and D1 that the scene's parts before it left: the scene's step, and the animation wait
// that a drawing part looked at last, under the 0x0F its sprite left in the high byte.
int scene_leftovers() {
    constexpr std::uint32_t a = World::actor, scene = 0x001039FCU, waiting = 0x00103AA4U, drawing = 0x00103B4CU, layer = 0x0010D5BEU;
    const auto origin = [&](std::uint32_t script, std::uint16_t clock) {
        World w;
        // A sprite and a wait of 4, a sprite and a wait of 3, and back to the first.
        w.c16(0xF0000U, 0x0440U); w.c16(0xF0008U, 0x0004U); w.c16(0xF000AU, 0x0440U); w.c16(0xF0012U, 0x0003U);
        w.c16(0xF0014U, 0x0800U); w.c32(0xF0016U, 0xF0000U);
        w.add(0x000AA6ACU);
        w.add(0x000AA31CU, waiting);
        w.add(0x000AAB2EU, drawing);
        w.w32(a + 0x0CU, scene); w.w16(scene + 0x88U, 7U);
        w.w32(a + 0x6CU, scene); w.w32(a + 0x70U, scene);
        w.w32(drawing + 0x20U, script); w.w16(drawing + 0x24U, clock);
        w.w16(layer + 0x2AU, 0x8000U);      // no sprites to hide
        return w.run() ? w.r32(layer + 0x30U) : 0U;
    };
    CAMPAIGN_CHECK(origin(0xF0000U, 0x0100U) == 0x0007FF04U);      // the first wait goes on
    CAMPAIGN_CHECK(origin(0xF000AU, 0x0100U) == 0x0007FF03U);
    CAMPAIGN_CHECK(origin(0xF000AU, 0x0000U) == 0x0007FF04U);      // the first wait has just run out
    CAMPAIGN_CHECK(origin(0xF0014U, 0x0200U) == 0x0007FF04U);      // past the jump
    return 0;
}

// 0x08C6D2: with nobody on the field the rebel's spring keeps the follow centre's X in the low word of its pull (no swap), so
// a rebel at rest in the middle drifts by a hair. A player on the field pulls with whole pixels.
int empty_field_spring() {
    constexpr std::uint32_t a = World::actor, player = 0x00101494U;
    const auto velocity = [&](std::uint32_t handler) {
        World w;
        w.add(0x0008D31AU);
        w.w16(a + 0x3CU, 0x00A0U); w.w16(a + 0x40U, 0x0100U);
        w.w32(a + 0x82U, 0x00A00000U); w.w16(a + 0x8AU, 0xFEC1U);       // at rest, the wave at 0
        w.w16(0x10E7BAU, 0x0100U);
        w.w32(player, handler); w.w32(0x10153CU, 0x0000214AU);
        w.b(player + 0x78U) = 0xFFU; w.w16(player + 0x3CU, 0x0140U);
        w.b(player + 0x79U) = 0xFFU; w.w16(player + 0x40U, 0x0100U);
        (void)run_rebel_run_tail_in_work_ram(w.ram(), w.p1, w.p2, a);  // it goes on to the target sense, which this world has
        return w.r32(a + 0x86U);                                        // no tables for
    };
    CAMPAIGN_CHECK(velocity(0x0000214AU) == 0x00000100U >> 7U);
    CAMPAIGN_CHECK(velocity(0x00093966U) == 0x00400000U >> 7U);         // 0xA0 pixels less 0x60
    return 0;
}

// 0x08BE8C: a tumbling body that already blinks is hit again. The reaction 0x08BB54 spawns a splash and runs the body at once,
// whose blink has just been set back to 0, so the actor leaves. With a child it stays in the list as a dead entry (0x002372) and
// the scheduler resumes at itself: the state's own body must not follow.
int dead_with_a_child() {
    constexpr std::uint32_t a = World::actor;
    World w;
    w.add(0x0008BE8CU);
    w.w16(a + 0x10U, 1U);                                   // its depth in the list
    w.w16(a + 0x3CU, 0x00A0U); w.w16(a + 0x40U, 0x0140U);
    w.b(a + 0x14U) = 0xE8U; w.b(a + 0x58U) = 0x0BU; w.b(a + 0x6FU) = 0x1CU; w.b(a + 0x71U) = 0xFFU;
    CAMPAIGN_CHECK(w.run());
    CAMPAIGN_CHECK(w.r32(a) == 0x0000214AU && w.r32(w.r32(a + 8U)) == 0x0008BFB0U);
    CAMPAIGN_CHECK(w.r32(a + 0x34U) == 0x000E2800U);        // 0x100000 less 1/16, eased once toward -0x0C0000
    return 0;
}

// 0x099284: the last life is gone and the player's weapon drops (0x09000C). With fewer than 30 actors free no actor is made for
// it, and the original goes on writing to the spare one, 0x1015E4, which nothing draws.
int last_item_without_a_free_actor() {
    constexpr std::uint32_t a = World::actor;
    const auto drop = [&](std::uint32_t free_actors) {
        auto w = std::make_unique<World>();
        w->add(0x00099284U);
        w->b(a + 0x82U) = 0U;                                            // no life left after this one
        w->w32(0x10C328U, 0x00000200U);                                  // the weapon's place: (0x60, 0x90), not relative
        w->c16(0x204U, 0x0060U); w->c16(0x206U, 0x0090U);
        w->w16(0x105AD0U, free_actors);
        const bool ran = w->run();
        return std::pair{ran, std::move(w)};
    };
    const auto [some_ran, some] = drop(0x1EU);
    const auto made = some->r32(0x101734U + 4U) != 0U ? 0x101734U : 0U;
    CAMPAIGN_CHECK(some_ran && some->r16(0x105AD0U) == 0x1DU && made != 0U);
    CAMPAIGN_CHECK(some->r16(made + 0x6EU) == 0x0384U && some->r16(World::scratch + 0x6EU) == 0U);
    const auto [none_ran, none] = drop(0x1DU);
    CAMPAIGN_CHECK(none_ran && none->r16(0x105AD0U) == 0x1DU);
    CAMPAIGN_CHECK(none->r16(World::scratch + 0x6EU) == 0x0384U && none->r16(World::scratch + 0x70U) == 0x0010U);
    CAMPAIGN_CHECK(none->r16(World::scratch + 0x3CU) == 0x0060U);
    return 0;
}

// Pointers outside the program and work RAM decline or have no effect, and never touch memory.
int out_of_range() {
    const auto a = World::actor;
    World w;
    w.add(0x000659DAU);
    w.ram().bytes.fill(0xA5U);
    const auto before = std::make_unique<CartridgeRam>(w.ram());
    for (const std::uint32_t bad : {0x00000000U, 0x000FFFFFU, 0x0010FFD9U, 0x0010FFFFU, 0x00110000U, 0x00200000U, 0xFFFFFFFFU}) {
        init_actor_animation_in_work_ram(w.ram(), bad, 0x12345678U, 0x0100U);
        w.b(kAnimationPassCountAddress + 1U) = 0xA5U;                  // the one byte that does not belong to the actor
        CAMPAIGN_CHECK(w.ram().bytes == before->bytes);
    }
    init_actor_animation_in_work_ram(w.ram(), 0x0010FFD8U, 0x12345678U, 0x0100U);
    CAMPAIGN_CHECK(w.r32(0x10FFF8U) == 0x12345678U && w.r16(0x10FFFEU) == 0x0100U);
    for (const std::uint32_t bad : {0x000FFFFFU, 0x0010FFFFU, 0x00FFFFFEU, 0xFFFFFFFEU}) {
        World v;
        v.add(0x000659DAU);
        v.w32(a + 0x20U, bad);
        CAMPAIGN_CHECK(!v.run());
        v.w32(a + 0x20U, 0U); v.w32(a + 0x50U, bad);
        CAMPAIGN_CHECK(!register_combat_actor_hurtboxes_in_work_ram(v.ram(), v.p1, a).valid);
    }
    // Work RAM repeats every 64 KiB up to 0x1FFFFF. The hurt boxes' list position 0x105FDA is a word that play counts down from
    // 0x300; whatever stands there, the box goes into work RAM.
    World v;
    v.w16(0x110010U, 0x1234U);
    CAMPAIGN_CHECK(v.r16(0x100010U) == 0x1234U);
    v.add(0x000659DAU);
    v.c16(0x100U, 1U); v.c16(0x102U, 4U); v.c16(0x104U, 0xFFF8U); v.c16(0x106U, 20U); v.c16(0x108U, 32U); v.c16(0x10AU, 0x8000U);
    v.w32(a + 0x50U, 0x00000100U); v.w16(a + 0x3CU, 0x20U); v.w16(a + 0x40U, 0x0130U);
    v.w16(0x105FDAU, 0x7FF8U);
    CAMPAIGN_CHECK(register_combat_actor_hurtboxes_in_work_ram(v.ram(), v.p1, a).valid && v.r16(0x105FDAU) == 0x7FF0U);
    CAMPAIGN_CHECK(v.r32(0x105CDAU + 0x7FF0U) == a);
    v.w16(0x105FDAU, 0xF008U);                                       // 0x114CDA: the mirror of 0x104CDA
    CAMPAIGN_CHECK(register_combat_actor_hurtboxes_in_work_ram(v.ram(), v.p1, a).valid && v.r32(0x104CDAU) == a);
    return 0;
}

// 0x011DBA goes on to 0x012084 only if the animation step 0x002A4E leaves less than 0x10 of D0: the ticks that the frame has left.
int animation_leaves_its_time() {
    // The step's three ways out: the pass before took the time already, a frame with a delay, one without.
    const auto left = [](unsigned time, unsigned speed, unsigned delay, unsigned passes) {
        return player_animation_time_left({static_cast<std::uint16_t>(time), static_cast<std::uint16_t>(speed),
            static_cast<std::uint8_t>(delay), 0U, static_cast<std::uint8_t>(passes), 0U, 0U});
    };
    CAMPAIGN_CHECK(left(0x0500U, 0x0100U, 2U, 0U) == 4U);
    CAMPAIGN_CHECK(left(0x0500U, 0x7000U, 2U, 0U) == 0x0BU);          // the speed counts up to 0x800
    CAMPAIGN_CHECK(left(0x0500U, 0x0100U, 2U, 1U) == 3U);             // time is added in the first pass only
    CAMPAIGN_CHECK(left(0x0500U, 0x0100U, 9U, 0U) == 0xFDU);
    CAMPAIGN_CHECK(left(0x0512U, 0x0100U, 0U, 0U) == 0x12U);
    CAMPAIGN_CHECK(!left(0x0512U, 0x0100U, 0U, 1U));
    CAMPAIGN_CHECK(player_animation_time_left({0x0500U, 0x0100U, 2U, 0U, 3U, 1U, 1U}) == 3U);

    const auto a = World::actor;
    for (const unsigned time : {0x05U, 0x0FU, 0x10U, 0x30U}) {
        World w;
        w.add(0x00011DBAU);
        w.b(a + 0x13U) = 0x40U;
        w.w32(a + 0x2CU, 0x01800000U);
        w.c32(0x010E24U, 0x00010F1EU);                                 // the movement's script: wait
        w.c16(0x400U, 0x0300U); w.c16(0x402U, 0x0A00U);
        w.w32(a + 0x98U, 0x400U);
        w.wide_box(0x0140F8U);                                         // on the screen
        w.c16(0x500U, 0x0001U); w.c16(0x502U, 0x2800U);               // a frame of one tick, then the end
        w.w32(a + 0x20U, 0x500U); w.w16(a + 0x24U, (time + 1U) << 8U); w.w16(a + 0x26U, 0U);
        CAMPAIGN_CHECK(w.run() && w.r32(a) == (time < 0x10U ? 0x00012084U : 0x00011DBAU));
    }
    return 0;
}

// 0x07A428: when a menu window closes, those under it are drawn again, and their letters stay hidden where another one covers them.
int closing_menu_window() {
    const auto a = World::actor;
    for (const bool covered : {false, true}) {
        World w;
        w.add(0x0008664AU);
        const auto window = [&](std::uint32_t at, std::uint32_t menu, std::uint32_t title, char letter, unsigned row, unsigned column) {
            for (unsigned k = 0U; k < 4U; ++k) w.p1[title + k] = static_cast<std::uint8_t>(letter);
            w.c32(menu, title); w.c32(menu + 0x0CU, 0xFFFFFFFFU);
            w.w32(at, menu);
            w.b(at + 4U) = 1U; w.b(at + 6U) = static_cast<std::uint8_t>(row); w.b(at + 7U) = static_cast<std::uint8_t>(column);
            w.b(at + 8U) = 8U; w.b(at + 9U) = 4U; w.b(at + 0x0CU) = 0xFFU;
        };
        window(0x106636U, 0x400U, 0x480U, 'A', 4U, 4U);
        window(0x106628U, 0x500U, 0x580U, 'B', covered ? 4U : 20U, covered ? 4U : 16U);
        window(0x10661AU, 0x600U, 0x680U, 'C', 8U, 8U);
        w.w32(0x106644U, 0x10661AU); w.w32(0x106648U, 0x10661AU); w.w32(0x10664CU, 0x00078BD2U);
        w.b(0x106654U) = 2U; w.b(0x106655U) = 2U;                      // the last step of closing
        const auto result = dispatch_native_actor_in_work_ram(w.ram(), w.p1, w.p2, a, NativeActorHost{});
        CAMPAIGN_CHECK(result.known && result.ok && w.r32(0x106644U) == 0x106628U);
        std::array<int, 3> letters{};
        for (const auto& write : result.lspc_writes)
            if (write.address == 0x3C0002U && (write.data & 0xFFU) >= 'A' && (write.data & 0xFFU) <= 'C') ++letters[(write.data & 0xFFU) - 'A'];
        CAMPAIGN_CHECK(letters[0] == (covered ? 0 : 4) && letters[1] == 4 && letters[2] == 0);
    }
    return 0;
}

// 0x00A652 names 0x0023B0, the way out that routines jump to, as the object's next state: it goes one step later.
int state_that_only_leaves() {
    const auto a = World::actor;
    World w;
    w.add(0x000023B0U);
    w.w16(a + 0x10U, 1U);                                   // its depth in the list: an object, not a list's head
    const auto free_actors = w.r16(0x105AD0U);
    CAMPAIGN_CHECK(w.run() && w.r32(a) == 0x0000214AU);
    CAMPAIGN_CHECK(w.r16(0x105AD0U) == free_actors + 1U && w.r32(0x105ACCU) == a);
    return 0;
}

// 0x097D04, 0x097D82, 0x097FB2 and 0x09800A ask whether the way to a surface inside a cell leads out of it. It never does: no shape
// has its surface beyond the cell, wherever the object stands in it.
int surfaces_stay_in_their_cell() {
    constexpr std::uint32_t last = 0x7FFFFU, none = 0x80000000U;
    const auto inside = [](std::uint32_t from, std::uint32_t way) {
        if ((way & 0x80000000U) != 0U) ++way;                          // 0x097CC6: from below or from the right, one short of it
        return from + way <= last;
    };
    for (std::uint32_t along = 0U; along <= last; ++along) {
        for (std::uint16_t shape = 4U; shape <= 0x34U; shape = static_cast<std::uint16_t>(shape + 4U)) {
            const auto across = terrain_horizontal_shape(shape, 0U, along), up = terrain_vertical_shape(shape, along, 0U);
            CAMPAIGN_CHECK(across && up);
            for (const auto from : std::array<std::uint32_t, 4>{0U, 1U, 0x40000U, last}) {
                const auto x = terrain_horizontal_shape(shape, from, along), y = terrain_vertical_shape(shape, along, from);
                CAMPAIGN_CHECK((*across == none) == (*x == none) && (*x == none || inside(from, *x)) && inside(from, *y));
            }
        }
    }
    return 0;
}
}  // namespace

int stage_campaign() {
    for (const auto test : {score_panels, hurtbox_leftover, scene_leftovers, empty_field_spring, dead_with_a_child,
                            last_item_without_a_free_actor, out_of_range, animation_leaves_its_time, closing_menu_window,
                            state_that_only_leaves, surfaces_stay_in_their_cell})
        if (const int failed = test()) return failed;
    return EXIT_SUCCESS;
}
