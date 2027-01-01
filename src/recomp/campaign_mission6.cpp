// Generated from the original code by the drafting tool described in docs/reconstruction.md ("Later missions"), then
// compared with MAME state by state.
// Routines that belong to Mission 6.
#include "campaign_actor.h"
#include "mslug2/recomp/game_picture.h"

namespace mslug2::recomp {

// P1 0x003046..0x003059, routine
void CampaignActor::f_003046(u16 d0, u16 d1, u32 a0) {
    f_002EAA(d0, d1, a0 + 0x28U, 0x10E76AU);
}

// P1 0x00D872..0x00D8DF, state
void CampaignActor::f_00D872() {
    snap_to_floor();
    const auto a0 = u32(spawn(0xDA6EU, 0x1DU).a0);
    place(a0, 0U, 0U);
    const auto a0_2 = u32(spawn(0xDABAU, 0x1DU).a0);
    place(a0_2, 0U, 0U);
    byte(0x5EU) = 0U;
    word(0x70U, 0U);
    word(0x72U, 0U);
    word(0x78U, 1U);
    word(0x74U, 0U);
    byte(0x83U) = 0U;
    word(0x76U, u16(difficulty(0xF93DEU)));
    set(0xD9B6U);
}

// P1 0x00D8E0..0x00D94B, state
void CampaignActor::f_00D8E0() {
    snap_to_floor();
    const auto a0 = u32(spawn(0xDA6EU, 0x1DU).a0);
    place(a0, 0U, 0U);
    const auto a0_2 = u32(spawn(0xDABAU, 0x1DU).a0);
    place(a0_2, 0U, 0U);
    byte(0x5EU) = 0U;
    word(0x70U, 0U);
    word(0x72U, 0U);
    word(0x78U, 0U);
    word(0x74U, 0U);
    byte(0x83U) = 0U;
    word(0x76U, u16(difficulty(0xF9420U)));
    set(0xD9B6U);
}

// P1 0x00D94C..0x00D981, state
void CampaignActor::f_00D94C() {
    byte(0x5EU) = 0U;
    word(0x70U, 0U);
    word(0x72U, 0U);
    word(0x78U, 1U);
    word(0x74U, 1U);
    byte(0x83U) = 0U;
    word(0x76U, u16(difficulty(0xF9442U)));
    set(0xD9C2U);
}

// P1 0x00D982..0x00D9B5, state
void CampaignActor::f_00D982() {
    byte(0x5EU) = 0U;
    word(0x70U, 0U);
    word(0x72U, 0U);
    word(0x78U, 0U);
    word(0x74U, 1U);
    byte(0x83U) = 0U;
    word(0x76U, u16(difficulty(0xF9484U)));
    set(0xD9C2U);
}

// P1 0x00D9B6..0x00D9C1, state
void CampaignActor::f_00D9B6() {
    f_09B664(0xE346U);
    f_00D9C2();
}

// P1 0x00D9C2..0x00D9C7, state
void CampaignActor::f_00D9C2() {
    set(0xD9C8U);
    f_00D9C8();
}

// P1 0x00D9C8..0x00DA6D, state
void CampaignActor::f_00D9C8() {
    refresh();
    f_003094();
    f_00E0A0();
    if (gone) return;
    if (byte(0x83U) != 0U) return;
    word(0x70U, word(0x70U) + 1U);
    if (sword(0x70U) < sword(0x76U)) return;
    if (word(0x6EU) == 0U) {
        byte(0x83U) = 0xFFU;
    } else {
        word(0x72U, word(0x72U) + 1U);
        if (sword(0x72U) >= sword(0x6EU)) {
            word(0x72U, word(0x6EU));
            byte(0x83U) = 0xFFU;
            return;
        }
    }
    word(0x70U, 0U);
    u32 a0_2{};
    if (word(0x78U) != 1U) {
        const auto a0 = u32(spawn(0xDB64U, 0x1DU).a0);
        a0_2 = a0;
    } else {
        const auto a0_3 = u32(spawn(0xDC44U, 0x1DU).a0);
        a0_2 = a0_3;
    }
    w16(a0_2 + 0x6CU, word(0x6CU));
    w16(a0_2 + 0x74U, word(0x74U));
    lng(0x7AU, a0_2);
    place(a0_2, 0U, 0U);
}

// P1 0x00DA6E..0x00DAB9, state
void CampaignActor::f_00DA6E() {
    release_palettes();
    word(0x64U, 0xFFF1U);
    word(0x1EU, 0xFFF1U);
    palette(0x76U, 0U);
    anim(0xE550U, 0x100U);
    byte(0x5EU) = 0U;
    byte(0x82U) = 0U;
    word(0x78U, 0U);
    word(0x7EU, 0x7FFFU);
    set(0xDB06U);
}

// P1 0x00DABA..0x00DB05, state
void CampaignActor::f_00DABA() {
    release_palettes();
    word(0x64U, 0x8800U);
    word(0x1EU, 0x8800U);
    palette(0x76U, 0U);
    anim(0xE55CU, 0x100U);
    byte(0x5EU) = 0U;
    byte(0x82U) = 0U;
    word(0x78U, 1U);
    byte(0x13U) |= 4U;
    set(0xDB06U);
}

// P1 0x00DB06..0x00DB63, state
void CampaignActor::f_00DB06() {
    refresh();
    f_003094();
    tick();
    f_00E17E();
    if (r8(lng(0xCU) + 0x5EU) != 0U) {
        leave_with_children();
        return;
    }
    if (word(0x78U) != 0U) return;
    if (byte(0x5EU) == 3U && byte(0x82U) != 3U) spawn(0xE032U, 0x1DU);
    byte(0x82U) = byte(0x5EU);
}

// P1 0x00DB64..0x00DC43, state
void CampaignActor::f_00DB64() {
    release_palettes();
    word(0x64U, 0x8801U);
    word(0x1EU, 0x8801U);
    palette(0x74U, 0U);
    anim(0xE49AU, 0x100U);
    flash_palette(0x78U);
    lng(0x50U, 0xE362U);
    word(0x2CU, word(0x2CU) - 0x80U);
    if (word(0x74U) != 0U) {
        lng(0x34U, u32(difficulty(0xF93BCU)) << 8);
        lng(0x30U, 0U);
        word(0x4EU, u16(difficulty(0xF9334U)));
    } else {
        lng(0x34U, u32(difficulty(0xF9378U)) << 8);
        lng(0x30U, 0U);
        word(0x4EU, u16(difficulty(0xF92F0U)));
        byte(0x13U) |= 4U;
    }
    lng(0x7AU, 0xE37AU);
    word(0x78U, 0U);
    spawn(0xDFB0U, 0x1DU);
    set(0xDD24U);
}

// P1 0x00DC44..0x00DD23, state
void CampaignActor::f_00DC44() {
    release_palettes();
    word(0x64U, 0x8801U);
    word(0x1EU, 0x8801U);
    palette(0x74U, 0U);
    flash_palette(0x78U);
    lng(0x50U, 0xE36EU);
    anim(0xE39AU, 0x100U);
    word(0x2CU, word(0x2CU) - 0x80U);
    if (word(0x74U) != 0U) {
        lng(0x34U, u32(difficulty(0xF939AU)) << 8);
        lng(0x30U, 0U);
        word(0x4EU, u16(difficulty(0xF9312U)));
    } else {
        lng(0x34U, u32(difficulty(0xF9356U)) << 8);
        lng(0x30U, 0U);
        word(0x4EU, u16(difficulty(0xF92CEU)));
        byte(0x13U) |= 4U;
    }
    lng(0x7AU, 0xE38AU);
    word(0x78U, 1U);
    spawn(0xDFB0U, 0x1DU);
    set(0xDD24U);
}

// P1 0x00DD24..0x00DDED, state
void CampaignActor::f_00DD24() {
    advance();
    const auto d2 = u32(was_x);
    const auto d3 = u32(was_y);
    if (word(0x78U) != 0U) {
        if (sword(0x40U) >= 0xF0 && byte(0x84U) == 0U) {
            sound(0x1053U);
            byte(0x84U) = 0xFFU;
        }
    } else {
        if (sword(0x40U) >= 0x120 && byte(0x84U) == 0U) {
            sound(0x1053U);
            byte(0x84U) = 0xFFU;
        }
    }
    f_00E0BE(d2, d3);
    if (sword(0x40U) >= 0x200) set(0xDDEEU);
    tick();
    terrain_slot(word(0x78U) != 0U ? 0xE322U : 0xE30AU);
    if (u16(u32(strike(lng(0x7AU)).hit_class)) != 0U) set(0xDF00U);
    if (!hurt()) return;
    if (!bit(0x14U, 7U)) {
        byte(0x58U) = 0U;
        return;
    }
    set(0xDF00U);
}

// P1 0x00DDEE..0x00DE79, state
void CampaignActor::f_00DDEE() {
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    byte(0x13U) &= 0xBFU;
    byte(0x13U) |= 0x20U;
    free_terrain_slot();
    const auto a0 = lng(0xCU);
    if (a == r32(a0 + 0x7AU)) w32(a0 + 0x7AU, 0U);
    if (word(0x6CU) != 0U) {
        leave_with_children();
        return;
    }
    byte(0x13U) |= 2U;
    const auto got = f_0034B0();
    const u32 a0_2 = got.a0;
    const auto carry = got.carry;
    f_002EA6(u16(carry ? 0xA0U : u32(r16(a0_2 + 0x3CU))), u16(0x280U), 0U);
    f_00305A();
    lng(0x30U, 0U);
    lng(0x34U, 0U - lng(0x34U));
    byte(0x13U) &= 0xFBU;
    set(0xDE7AU);
    f_00DE7A();
}

// P1 0x00DE7A..0x00DEFF, state
void CampaignActor::f_00DE7A() {
    advance();
    const auto d2 = u32(was_x);
    const auto d3 = u32(was_y);
    f_00E11E(d2, d3);
    tick();
    if (u16(u32(strike(lng(0x7AU)).hit_class)) != 0U) set(0xDF00U);
    if (hurt()) {
        if (!bit(0x14U, 7U)) {
            byte(0x58U) = 0U;
        } else {
            set(0xDF00U);
        }
    }
    if (!(floor_below(u16(word(0x78U) != 0U ? 0xFF88U : 0xFFC8U)).zero)) {
        f_09B13C();
        set(0xDF00U);
    }
    if (!bit(0x13U, 6U)) return;
    set(0xDF00U);
}

// P1 0x00DF00..0x00DFAF, state
void CampaignActor::f_00DF00() {
    free_terrain_slot();
    const auto a0 = lng(0xCU);
    if (a == r32(a0 + 0x7AU)) w32(a0 + 0x7AU, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    release_palettes();
    free_children();
    if (word(0x78U) != 0U) {
        emitter(0xE2B0U);
        emitter(0xE28CU);
    } else {
        emitter(0xE29EU);
        emitter(0xE27AU);
    }
    const auto kept = lng(0x2CU);
    if (word(0x78U) != 0U) {
        word(0x2CU, word(0x2CU) - 0x78U);
    } else {
        word(0x2CU, word(0x2CU) - 0x38U);
    }
    spawn(0x5096U, 0x1DU);
    lng(0x2CU, kept);
    sound(0x1021U);
    f_00507E();
}

// P1 0x00DFB0..0x00E009, state
void CampaignActor::f_00DFB0() {
    release_palettes();
    word(0x64U, 0x8801U);
    word(0x1EU, 0x8801U);
    palette(0x75U, 0U);
    anim(0xE522U, 0x100U);
    f_003076(u16(0U), u16(0U));
    if ((r8(lng(0xCU) + 0x13U) & 4U) == 0U) {
        set(0xE00AU);
        return;
    }
    byte(0x13U) |= 4U;
    set(0xE00AU);
}

// P1 0x00E00A..0x00E031, state
void CampaignActor::f_00E00A() {
    if ((r8(lng(0xCU) + 0x13U) & 2U) != 0U) byte(0x13U) |= 2U;
    refresh();
    f_003094();
    tick();
}

// P1 0x00E032..0x00E077, state
void CampaignActor::f_00E032() {
    release_palettes();
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    palette(0x77U, 0U);
    anim(0xE640U, 0x100U);
    f_003076(u16(0U), u16(0U));
    set(0xE078U);
}

// P1 0x00E078..0x00E09F, state
void CampaignActor::f_00E078() {
    refresh();
    f_003094();
    tick();
    if (s16(r16(lng(0xCU) + 0x7EU)) < 0x40) return;
    leave();
}

// P1 0x00E0A0..0x00E0BD, routine
void CampaignActor::f_00E0A0() {
    if (!offscreen(0xE302U)) return;
    byte(0x5EU) = 0xFFU;
    leave();
}

// P1 0x00E0BE..0x00E11D, routine
void CampaignActor::f_00E0BE(u32 d2, u32 d3) {
    if (word(0x74U) == 0U) return;
    if (word(0x80U) != 0U) {
        word(0x80U, word(0x80U) - 1U);
        return;
    }
    u16 d7{};
    u32 d2_2{};
    u32 d3_2{};
    if (word(0x78U) != 0U) {
        d7 = u16(0x80U);
        d2_2 = d2;
        d3_2 = d3;
    } else {
        d7 = u16(0x40U);
        d2_2 = d2;
        d3_2 = d3;
    }
    while (ok) {
        const auto kept = lng(0x40U);
        word(0x40U, word(0x40U) + d7);
        const auto got = f_076E2A(d2_2, d3_2);
        const u32 d2_3 = got.d2;
        const u32 d3_3 = got.d3;
        const auto carry = got.carry;
        if (carry) word(0x80U, 0x14U);
        lng(0x40U, kept);
        const auto v = u16(d7 - 0x10U);
        if (word(0x80U) != 0U || s16(v) < 0) break;
        d7 = v;
        d2_2 = d2_3;
        d3_2 = d3_3;
    }
}

// P1 0x00E11E..0x00E17D, routine
void CampaignActor::f_00E11E(u32 d2, u32 d3) {
    if (word(0x74U) == 0U) return;
    if (word(0x80U) != 0U) {
        word(0x80U, word(0x80U) - 1U);
        return;
    }
    u16 d7{};
    u32 d2_2{};
    u32 d3_2{};
    if (word(0x78U) != 0U) {
        d7 = u16(0x80U);
        d2_2 = d2;
        d3_2 = d3;
    } else {
        d7 = u16(0x40U);
        d2_2 = d2;
        d3_2 = d3;
    }
    while (ok) {
        const auto kept = lng(0x40U);
        word(0x40U, word(0x40U) - d7);
        const auto got = f_076E2A(d2_2, d3_2);
        const u32 d2_3 = got.d2;
        const u32 d3_3 = got.d3;
        const auto carry = got.carry;
        if (carry) word(0x80U, 0x14U);
        lng(0x40U, kept);
        const auto v = u16(d7 - 0x10U);
        if (word(0x80U) != 0U || s16(v) < 0) break;
        d7 = v;
        d2_2 = d2_3;
        d3_2 = d3_3;
    }
}

// P1 0x00E17E..0x00E241, routine
void CampaignActor::f_00E17E() {
    const auto a1 = r32(lng(0xCU) + 0x7AU);
    if (a1 == 0U) {
        byte(0x5EU) = 0U;
        word(0x7EU, 0x7FFFU);
        if (word(0x78U) != 0U) {
            anim(0xE55CU, 0x100U);
            return;
        }
        anim(0xE550U, 0x100U);
        return;
    }
    const auto v = u16(r16(a1 + 0x2CU) - word(0x2CU));
    word(0x7EU, v);
    auto d2 = u16(0U);
    while (ok) {
        if (s16(v) <= s16(r16(0xE242U + s16(d2)))) break;
        if (s16(d2 + 4U) >= 0x18) return;
        d2 = u16(d2 + 4U);
    }
    const auto v_2 = r16(s16(d2) + 0xE244U);
    if (u8(v_2) == byte(0x5EU)) return;
    byte(0x5EU) = u8(v_2);
    if (word(0x78U) != 0U) {
        const auto v_3 = u16(v_2 + v_2);
        anim(r32(s16(v_3 + v_3) + 0xE26AU), 0x100U);
        return;
    }
    const auto v_4 = u16(v_2 + v_2);
    anim(r32(s16(v_4 + v_4) + 0xE25AU), 0x100U);
}

// P1 0x00E682..0x00E6A9, state
void CampaignActor::f_00E682() {
    release_palettes();
    palette(0x325U, 0U);
    word(0x76U, 0U);
    f_01EDB4();
    set(0xE6AAU);
}

// P1 0x00E6AA..0x00E6C1, state
void CampaignActor::f_00E6AA() {
    byte(0x7AU) = 0U;
    snap_to_floor();
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    f_00E6C2();
}

// P1 0x00E6C2..0x00E6E9, state
void CampaignActor::f_00E6C2() {
    word(0x4EU, 1U);
    f_01EDD2();
    lng(0x60U, lng(0x30U));
    anim(0xF424U, 0x100U);
    set(0xE6EAU);
    f_00E6EA();
}

// P1 0x00E6EA..0x00E741, state
void CampaignActor::f_00E6EA() {
    slide_surface();
    if (!bit(0x13U, 6U)) set(0xE7F8U);
    tick();
    if (byte(0x7AU) != 0U) {
        lng(0x50U, 0U);
    } else {
        lng(0x50U, 0xFE9EU);
    }
    if (!hurt()) {
        f_00F3B8();
        if (gone) return;
        return;
    }
    byte(0x58U) = 0U;
    byte(0x14U) &= 0x7FU;
    set(0xE742U);
    f_00F3B8();
    if (gone) return;
}

// P1 0x00E742..0x00E75D, state
void CampaignActor::f_00E742() {
    byte(0x7AU) = 0xFFU;
    anim(0xF4A2U, 0x100U);
    set(0xE75EU);
    f_00E75E();
}

// P1 0x00E75E..0x00E77F, state
void CampaignActor::f_00E75E() {
    refresh();
    f_003094();
    if (!tick()) {
        f_00F3B8();
        if (gone) return;
        return;
    }
    set(0xE6C2U);
    f_00F3B8();
    if (gone) return;
}

// P1 0x00E780..0x00E7A7, state
void CampaignActor::f_00E780() {
    release_palettes();
    palette(0x325U, 0U);
    f_01EDB4();
    word(0x76U, 0U);
    set(0xE7A8U);
}

// P1 0x00E7A8..0x00E7D5, state
void CampaignActor::f_00E7A8() {
    snap_to_floor();
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    word(0x4EU, 1U);
    anim(0xF5E0U, 0x100U);
    set(0xE7D6U);
    f_00E7D6();
}

// P1 0x00E7D6..0x00E7F7, state
void CampaignActor::f_00E7D6() {
    refresh();
    f_003094();
    if (!tick()) {
        f_00F3B8();
        if (gone) return;
        return;
    }
    set(0xE6AAU);
    f_00F3B8();
    if (gone) return;
}

// P1 0x00E7F8..0x00E81B, state
void CampaignActor::f_00E7F8() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x60U, 0U);
    byte(0x13U) &= 0xBFU;
    set(0xE81CU);
    f_00E81C();
}

// P1 0x00E81C..0x00E83D, state
void CampaignActor::f_00E81C() {
    fall_surface();
    if (bit(0x13U, 6U)) set(0xE83EU);
    tick();
    f_00F3B8();
    if (gone) return;
}

// P1 0x00E83E..0x00E851, state
void CampaignActor::f_00E83E() {
    const auto v = word(0x76U);
    const auto v_2 = u16(v + v);
    switch (u16(r32(s16(v_2 + v_2) + 0xF40CU))) {
    case 0xE6C2U: {
        f_00E6C2();
        return;
    }
    case 0xE8B2U: {
        f_01EDD2();
        f_00E8DC();
        return;
    }
    default: fail();
    }
}

// P1 0x00E852..0x00E85B, state
void CampaignActor::f_00E852() {
    word(0x70U, 0U);
    f_00E868();
}

// P1 0x00E85C..0x00E867, state
void CampaignActor::f_00E85C() {
    word(0x70U, 1U);
    word(0x72U, 0x10U);
    f_00E868();
}

// P1 0x00E868..0x00E88F, routine
void CampaignActor::f_00E868() {
    release_palettes();
    palette(0x324U, 0U);
    word(0x76U, 1U);
    byte(0x7AU) = 0U;
    set(0xE890U);
}

// P1 0x00E890..0x00E8B1, state
void CampaignActor::f_00E890() {
    snap_to_floor();
    f_01EDB4();
    f_01EDD2();
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    f_00E8DC();
}

// P1 0x00E8BC..0x00E8DB, state
void CampaignActor::f_00E8BC() {
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    f_01EDD2();
    word(0x28U, word(0x28U) + (bit(0x13U, 0U) ? 8U : 0U - 8U));
    f_00E8DC();
}

// P1 0x00E8DC..0x00E919, state
void CampaignActor::f_00E8DC() {
    word(0x4EU, 1U);
    const auto v = word(0x70U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0xF3F4U), 0x100U);
    byte(0x58U) = 0U;
    byte(0x14U) &= 0x7FU;
    lng(0x60U, lng(0x30U));
    byte(0x14U) &= 0xFEU;
    set(0xE91AU);
    f_00E91A();
}

// P1 0x00E91A..0x00E9CD, state
void CampaignActor::f_00E91A() {
    slide_surface();
    if (bit(0x14U, 0U)) set(0xE9CEU);
    if (!bit(0x13U, 6U)) set(0xE7F8U);
    tick();
    if (byte(0x7AU) != 0U) {
        lng(0x50U, 0U);
    } else {
        lng(0x50U, 0xFEAAU);
    }
    if (!hurt()) {
        f_00F3B8();
        if (gone) return;
        return;
    }
    if (word(0x70U) != 0U) {
        if (s8(byte(0x59U)) < 0) {
            if (bit(0x13U, 0U)) {
                const auto v = u32(word(0x72U));
                word(0x72U, v - 1U);
                if (u16(v) != 1U) {
                    set(0xEAD4U);
                    f_00F3B8();
                    if (gone) return;
                    return;
                }
            }
        } else {
            if (!bit(0x13U, 0U)) {
                const auto v_2 = u32(word(0x72U));
                word(0x72U, v_2 - 1U);
                if (u16(v_2) != 1U) {
                    set(0xEAD4U);
                    f_00F3B8();
                    if (gone) return;
                    return;
                }
            }
        }
    }
    byte(0x58U) = 0U;
    byte(0x14U) &= 0x7FU;
    set(0xE9CEU);
    f_00F3B8();
    if (gone) return;
}

// P1 0x00E9CE..0x00EA11, state
void CampaignActor::f_00E9CE() {
    byte(0x7AU) = 0xFFU;
    if (word(0x70U) != 0U) {
        const auto a0 = u32(spawn(0xEB0CU, 0x1DU).a0);
        place(a0, 0U, 0U);
        word(0x70U, 0U);
    }
    anim(0xF9A4U, 0x100U);
    set(0xEA12U);
    f_00EA12();
}

// P1 0x00EA12..0x00EA33, state
void CampaignActor::f_00EA12() {
    refresh();
    f_003094();
    if (!tick()) {
        f_00F3B8();
        if (gone) return;
        return;
    }
    set(0xE8BCU);
    f_00F3B8();
    if (gone) return;
}

// P1 0x00EA34..0x00EA3D, state
void CampaignActor::f_00EA34() {
    word(0x70U, 0U);
    f_00EA4A();
}

// P1 0x00EA3E..0x00EA49, state
void CampaignActor::f_00EA3E() {
    word(0x70U, 1U);
    word(0x72U, 3U);
    f_00EA4A();
}

// P1 0x00EA4A..0x00EA71, routine
void CampaignActor::f_00EA4A() {
    release_palettes();
    palette(0x324U, 0U);
    word(0x76U, 1U);
    byte(0x7AU) = 0U;
    set(0xEA72U);
}

// P1 0x00EA72..0x00EAB1, state
void CampaignActor::f_00EA72() {
    snap_to_floor();
    f_01EDB4();
    f_01EDD2();
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    const auto v = word(0x70U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0xF3FCU), 0x100U);
    set(0xEAB2U);
    f_00EAB2();
}

// P1 0x00EAB2..0x00EAD3, state
void CampaignActor::f_00EAB2() {
    refresh();
    f_003094();
    if (!tick()) {
        f_00F3B8();
        if (gone) return;
        return;
    }
    set(0xE8DCU);
    f_00F3B8();
    if (gone) return;
}

// P1 0x00EAD4..0x00EAE9, state
void CampaignActor::f_00EAD4() {
    anim(0xFAD4U, 0x100U);
    set(0xEAEAU);
    f_00EAEA();
}

// P1 0x00EAEA..0x00EB0B, state
void CampaignActor::f_00EAEA() {
    refresh();
    f_003094();
    if (!tick()) {
        f_00F3B8();
        if (gone) return;
        return;
    }
    set(0xE8DCU);
    f_00F3B8();
    if (gone) return;
}

// P1 0x00EB0C..0x00EB83, state
void CampaignActor::f_00EB0C() {
    release_palettes();
    palette(0x324U, 0U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    lng(0x34U, 0x6AAAAU);
    lng(0x78U, 0xFFFFC71DU);
    lng(0x30U, 0x6AAAAU);
    const auto d0 = u8(rng());
    lng(0x30U, (((d0 & 0x7FU) - 0x3FU) << 8) + lng(0x30U));
    if (bit(0x13U, 0U)) lng(0x30U, 0U - lng(0x30U));
    anim(0xFAEAU, 0x100U);
    set(0xEB84U);
    f_00EB84();
}

// P1 0x00EB84..0x00EB93, state
void CampaignActor::f_00EB84() {
    f_00F3D0();
    tick();
    f_00F3B8();
    if (gone) return;
}

// P1 0x00EB94..0x00EBAB, state
void CampaignActor::f_00EB94() {
    release_palettes();
    palette(0x326U, 0U);
    f_00EBD8();
}

// P1 0x00EBAC..0x00EBC3, state
void CampaignActor::f_00EBAC() {
    release_palettes();
    palette(0x327U, 0U);
    f_00EBD8();
}

// P1 0x00EBC4..0x00EBD7, state
void CampaignActor::f_00EBC4() {
    release_palettes();
    palette(0x328U, 0U);
    f_00EBD8();
}

// P1 0x00EBD8..0x00EBFD, routine
void CampaignActor::f_00EBD8() {
    snap_to_floor();
    f_01EDB4();
    word(0x70U, 1U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    set(0xEC68U);
}

// P1 0x00EBFE..0x00EC15, state
void CampaignActor::f_00EBFE() {
    release_palettes();
    palette(0x326U, 0U);
    f_00EC42();
}

// P1 0x00EC16..0x00EC2D, state
void CampaignActor::f_00EC16() {
    release_palettes();
    palette(0x327U, 0U);
    f_00EC42();
}

// P1 0x00EC2E..0x00EC41, state
void CampaignActor::f_00EC2E() {
    release_palettes();
    palette(0x328U, 0U);
    f_00EC42();
}

// P1 0x00EC42..0x00EC67, routine
void CampaignActor::f_00EC42() {
    snap_to_floor();
    f_01EDB4();
    word(0x70U, 0U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    set(0xEC68U);
}

// P1 0x00EC68..0x00EC9B, state
void CampaignActor::f_00EC68() {
    f_01EDD2();
    lng(0x60U, lng(0x30U));
    word(0x4EU, 1U);
    const auto v = word(0x70U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0xF414U), 0x100U);
    set(0xEC9CU);
    f_00EC9C();
}

// P1 0x00EC9C..0x00ECBD, state
void CampaignActor::f_00EC9C() {
    slide_surface();
    if (!bit(0x13U, 6U)) set(0xECBEU);
    tick();
    f_00F3B8();
    if (gone) return;
}

// P1 0x00ECBE..0x00ECE1, state
void CampaignActor::f_00ECBE() {
    lng(0x30U, 0U);
    lng(0x60U, 0U);
    lng(0x34U, 0U);
    byte(0x13U) &= 0xBFU;
    set(0xECE2U);
    f_00ECE2();
}

// P1 0x00ECE2..0x00ED03, state
void CampaignActor::f_00ECE2() {
    fall_surface();
    if (bit(0x13U, 6U)) set(0xEC68U);
    tick();
    f_00F3B8();
    if (gone) return;
}

// P1 0x00ED04..0x00ED1B, state
void CampaignActor::f_00ED04() {
    release_palettes();
    palette(0x326U, 0U);
    f_00ED48();
}

// P1 0x00ED1C..0x00ED33, state
void CampaignActor::f_00ED1C() {
    release_palettes();
    palette(0x327U, 0U);
    f_00ED48();
}

// P1 0x00ED34..0x00ED47, state
void CampaignActor::f_00ED34() {
    release_palettes();
    palette(0x328U, 0U);
    f_00ED48();
}

// P1 0x00ED48..0x00ED6D, routine
void CampaignActor::f_00ED48() {
    snap_to_floor();
    f_01EDB4();
    word(0x70U, 1U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    set(0xEDD8U);
}

// P1 0x00ED6E..0x00ED85, state
void CampaignActor::f_00ED6E() {
    release_palettes();
    palette(0x326U, 0U);
    f_00EDB2();
}

// P1 0x00ED86..0x00ED9D, state
void CampaignActor::f_00ED86() {
    release_palettes();
    palette(0x327U, 0U);
    f_00EDB2();
}

// P1 0x00ED9E..0x00EDB1, state
void CampaignActor::f_00ED9E() {
    release_palettes();
    palette(0x328U, 0U);
    f_00EDB2();
}

// P1 0x00EDB2..0x00EDD7, routine
void CampaignActor::f_00EDB2() {
    snap_to_floor();
    f_01EDB4();
    word(0x70U, 0U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    set(0xEDD8U);
}

// P1 0x00EDD8..0x00EDF9, state
void CampaignActor::f_00EDD8() {
    const auto v = word(0x70U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0xF41CU), 0x100U);
    set(0xEDFAU);
    f_00EDFA();
}

// P1 0x00EDFA..0x00EE1B, state
void CampaignActor::f_00EDFA() {
    refresh();
    f_003094();
    if (!tick()) {
        f_00F3B8();
        if (gone) return;
        return;
    }
    set(0xEC68U);
    f_00F3B8();
    if (gone) return;
}

// P1 0x00EE1C..0x00EE4F, state
void CampaignActor::f_00EE1C() {
    release_palettes();
    palette(0x325U, 0U);
    snap_to_floor();
    f_01EDB4();
    word(0x64U, 0U);
    word(0x1EU, 0U);
    set(0xEE50U);
}

// P1 0x00EE50..0x00EE83, state
void CampaignActor::f_00EE50() {
    lng(0x50U, 0xFEB6U);
    byte(0x58U) = 0U;
    byte(0x14U) &= 0x7FU;
    word(0x74U, 0x3CU);
    word(0x4EU, 1U);
    anim(0xFD14U, 0x100U);
    set(0xEE84U);
    f_00EE84();
}

// P1 0x00EE84..0x00EEBF, state
void CampaignActor::f_00EE84() {
    u32 v{};
    refresh();
    f_003094();
    tick();
    if (word(0x74U) != 0U) {
        v = u32(word(0x74U));
        word(0x74U, v - 1U);
        if (u16(v) != 1U) goto at_00EEB6;
    }
    if (hurt()) set(0xEEC0U);
at_00EEB6:
    byte(0x58U) = 0U;
    f_00F3B8();
    if (gone) return;
}

// P1 0x00EEC0..0x00EEDB, state
void CampaignActor::f_00EEC0() {
    word(0x74U, 0x28U);
    anim(0xFD2EU, 0x100U);
    set(0xEEDCU);
    f_00EEDC();
}

// P1 0x00EEDC..0x00EF01, state
void CampaignActor::f_00EEDC() {
    refresh();
    f_003094();
    tick();
    const auto v = u32(word(0x74U));
    word(0x74U, v - 1U);
    if (u16(v) != 1U) {
        f_00F3B8();
        if (gone) return;
        return;
    }
    set(0xEE50U);
    f_00F3B8();
    if (gone) return;
}

// P1 0x00EF02..0x00EF19, state
void CampaignActor::f_00EF02() {
    release_palettes();
    palette(0x326U, 0U);
    f_00EF46();
}

// P1 0x00EF1A..0x00EF31, state
void CampaignActor::f_00EF1A() {
    release_palettes();
    palette(0x327U, 0U);
    f_00EF46();
}

// P1 0x00EF32..0x00EF45, state
void CampaignActor::f_00EF32() {
    release_palettes();
    palette(0x328U, 0U);
    f_00EF46();
}

// P1 0x00EF46..0x00EF7B, routine
void CampaignActor::f_00EF46() {
    snap_to_floor();
    f_01EDB4();
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    word(0x4EU, 1U);
    anim(0xFD48U, 0x100U);
    set(0xF398U);
}

// P1 0x00EF7C..0x00EF93, state
void CampaignActor::f_00EF7C() {
    release_palettes();
    palette(0x326U, 0U);
    snap_to_floor();
    f_00EFC6();
}

// P1 0x00EF94..0x00EFAB, state
void CampaignActor::f_00EF94() {
    release_palettes();
    palette(0x327U, 0U);
    snap_to_floor();
    f_00EFC6();
}

// P1 0x00EFAC..0x00EFC5, state
void CampaignActor::f_00EFAC() {
    release_palettes();
    palette(0x328U, 0U);
    snap_to_floor();
    f_00EFC6();
}

// P1 0x00EFC6..0x00EFE9, state
void CampaignActor::f_00EFC6() {
    anim(0xFD62U, 0x100U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    set(0xEFEAU);
}

// P1 0x00EFEA..0x00F007, state
void CampaignActor::f_00EFEA() {
    f_01EDB4();
    f_01EDD2();
    lng(0x60U, lng(0x30U));
    word(0x4EU, 1U);
    set(0xF008U);
    f_00F008();
}

// P1 0x00F008..0x00F029, state
void CampaignActor::f_00F008() {
    slide_surface();
    if (!bit(0x13U, 6U)) set(0xF02AU);
    tick();
    f_00F3B8();
    if (gone) return;
}

// P1 0x00F02A..0x00F04D, state
void CampaignActor::f_00F02A() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x60U, 0U);
    byte(0x13U) &= 0xBFU;
    set(0xF04EU);
    f_00F04E();
}

// P1 0x00F04E..0x00F06F, state
void CampaignActor::f_00F04E() {
    fall_surface();
    if (bit(0x13U, 6U)) set(0xEFC6U);
    tick();
    f_00F3B8();
    if (gone) return;
}

// P1 0x00F070..0x00F087, state
void CampaignActor::f_00F070() {
    release_palettes();
    palette(0x326U, 0U);
    f_00F0B4();
}

// P1 0x00F088..0x00F09F, state
void CampaignActor::f_00F088() {
    release_palettes();
    palette(0x327U, 0U);
    f_00F0B4();
}

// P1 0x00F0A0..0x00F0B3, state
void CampaignActor::f_00F0A0() {
    release_palettes();
    palette(0x328U, 0U);
    f_00F0B4();
}

// P1 0x00F0B4..0x00F0DD, routine
void CampaignActor::f_00F0B4() {
    snap_to_floor();
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    anim(0xFDA4U, 0x100U);
    set(0xEFEAU);
}

// P1 0x00F0DE..0x00F0F5, state
void CampaignActor::f_00F0DE() {
    release_palettes();
    palette(0x326U, 0U);
    f_00F122();
}

// P1 0x00F0F6..0x00F10D, state
void CampaignActor::f_00F0F6() {
    release_palettes();
    palette(0x327U, 0U);
    f_00F122();
}

// P1 0x00F10E..0x00F121, state
void CampaignActor::f_00F10E() {
    release_palettes();
    palette(0x328U, 0U);
    f_00F122();
}

// P1 0x00F122..0x00F14B, routine
void CampaignActor::f_00F122() {
    snap_to_floor();
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    anim(0xFDE6U, 0x100U);
    set(0xEFEAU);
}

// P1 0x00F14C..0x00F17F, state
void CampaignActor::f_00F14C() {
    release_palettes();
    palette(0x325U, 0U);
    snap_to_floor();
    f_01EDB4();
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    set(0xF180U);
}

// P1 0x00F180..0x00F19B, state
void CampaignActor::f_00F180() {
    word(0x4EU, 1U);
    anim(0xFE28U, 0x100U);
    set(0xF19CU);
    f_00F19C();
}

// P1 0x00F19C..0x00F1C3, state
void CampaignActor::f_00F19C() {
    refresh();
    f_003094();
    tick();
    if (sword(0x3CU) > 0xB0) {
        f_00F3B8();
        if (gone) return;
        return;
    }
    set(0xF1C4U);
    f_00F3B8();
    if (gone) return;
}

// P1 0x00F1C4..0x00F1D9, state
void CampaignActor::f_00F1C4() {
    anim(0xFE34U, 0x100U);
    set(0xF1DAU);
    f_00F1DA();
}

// P1 0x00F1DA..0x00F1F1, state
void CampaignActor::f_00F1DA() {
    refresh();
    f_003094();
    tick();
    f_00F3B8();
    if (gone) return;
}

// P1 0x00F1F2..0x00F229, state
void CampaignActor::f_00F1F2() {
    release_palettes();
    palette(0x327U, 0U);
    snap_to_floor();
    f_01EDB4();
    byte(0x5FU) = 0U;
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    set(0xF22AU);
}

// P1 0x00F22A..0x00F245, state
void CampaignActor::f_00F22A() {
    word(0x4EU, 1U);
    anim(0xFE54U, 0x100U);
    set(0xF246U);
    f_00F246();
}

// P1 0x00F246..0x00F27B, state
void CampaignActor::f_00F246() {
    refresh();
    f_003094();
    tick();
    if (byte(0x5FU) != 0U || sword(0x3CU) > 0xB0) {
        f_00F3B8();
        if (gone) return;
        return;
    }
    byte(0x5FU) = 0xFFU;
    set(0xF27CU);
    f_00F3B8();
    if (gone) return;
}

// P1 0x00F27C..0x00F291, state
void CampaignActor::f_00F27C() {
    anim(0xFE6EU, 0x100U);
    set(0xF292U);
    f_00F292();
}

// P1 0x00F292..0x00F2B3, state
void CampaignActor::f_00F292() {
    refresh();
    f_003094();
    if (!tick()) {
        f_00F3B8();
        if (gone) return;
        return;
    }
    set(0xF22AU);
    f_00F3B8();
    if (gone) return;
}

// P1 0x00F2B4..0x00F2DB, state
void CampaignActor::f_00F2B4() {
    release_palettes();
    palette(0x326U, 0U);
    anim(0xFE7AU, 0x100U);
    f_00F378();
}

// P1 0x00F2DC..0x00F303, state
void CampaignActor::f_00F2DC() {
    release_palettes();
    palette(0x327U, 0U);
    anim(0xFE7AU, 0x100U);
    f_00F378();
}

// P1 0x00F304..0x00F32B, state
void CampaignActor::f_00F304() {
    release_palettes();
    palette(0x328U, 0U);
    anim(0xFE7AU, 0x100U);
    f_00F378();
}

// P1 0x00F32C..0x00F353, state
void CampaignActor::f_00F32C() {
    release_palettes();
    palette(0x329U, 0U);
    anim(0xFE86U, 0x100U);
    f_00F378();
}

// P1 0x00F354..0x00F377, state
void CampaignActor::f_00F354() {
    release_palettes();
    palette(0x329U, 0U);
    anim(0xFE92U, 0x100U);
    f_00F378();
}

// P1 0x00F378..0x00F397, routine
void CampaignActor::f_00F378() {
    snap_to_floor();
    f_01EDB4();
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    set(0xF398U);
}

// P1 0x00F398..0x00F3AF, state
void CampaignActor::f_00F398() {
    refresh();
    f_003094();
    tick();
    f_00F3B8();
    if (gone) return;
}

// P1 0x00F3B8..0x00F3CF, routine
void CampaignActor::f_00F3B8() {
    if (!offscreen(0xFEC2U)) return;
    leave();
}

// P1 0x00F3D0..0x00F3F3, routine
void CampaignActor::f_00F3D0() {
    advance();
    lng(0x34U, lng(0x34U) + lng(0x78U));
    if (!bit(0x13U, 6U)) return;
}

// P1 0x02FD62..0x02FD6F, state
void CampaignActor::f_02FD62() {
    f_03114E();
    byte(0x8FU) |= 0x10U;
    f_02FD74();
}

// P1 0x02FD70..0x02FD73, state
void CampaignActor::f_02FD70() {
    f_03114E();
    f_02FD74();
}

// P1 0x02FD74..0x02FDB1, routine
void CampaignActor::f_02FD74() {
    f_0311FE();
    lng(0x70U, u32(s16(u16(difficulty(0xF66CAU)))) << 8);
    word(0x7CU, u16(difficulty(0xF670CU)));
    word(0x4EU, u16(difficulty(0xF6688U)));
    f_02FDF2();
}

// P1 0x02FDB2..0x02FDC5, state
void CampaignActor::f_02FDB2() {
    f_03114E();
    byte(0x8FU) |= 1U;
    byte(0x8FU) |= 4U;
    f_0301A8();
}

// P1 0x02FDC6..0x02FDD3, state
void CampaignActor::f_02FDC6() {
    f_03114E();
    byte(0x8FU) |= 4U;
    f_0301A8();
}

// P1 0x02FDD4..0x02FDE1, state
void CampaignActor::f_02FDD4() {
    f_03114E();
    byte(0x8FU) |= 1U;
    f_0301A8();
}

// P1 0x02FDE2..0x02FDE9, state
void CampaignActor::f_02FDE2() {
    f_03114E();
    f_0301A8();
}

// P1 0x02FDEA..0x02FDF1, state
void CampaignActor::f_02FDEA() {
    f_03118A();
    byte(0x8FU) |= 0x20U;
    f_0311FE();
    lng(0x70U, u32(s16(u16(difficulty(0xF66CAU)))) << 8);
    word(0x7CU, u16(difficulty(0xF670CU)));
    byte(0x89U) = 0U;
    const auto d0 = lng(0x70U);
    u32 d0_2{};
    if (sword(0x3CU) < 0xA0) {
        byte(0x8FU) |= 0x80U;
        d0_2 = d0;
    } else {
        byte(0x8FU) &= 0x7FU;
        d0_2 = 0U - d0;
    }
    lng(0x60U, d0_2);
    word(0x7CU, (u8(rng()) & 0xFU) + 0x1EU);
    if (f_031424()) {
        anim(0x31F7AU, 0x100U);
        set(0x304D6U);
        f_0304D6();
        return;
    }
    anim(0x31EC0U, 0x100U);
    set(0x304D6U);
    f_0304D6();
}

// P1 0x02FDF2..0x02FE23, state
void CampaignActor::f_02FDF2() {
    stop();
    byte(0x89U) = 0U;
    byte(0x8BU) = u8(difficulty(0xF6792U));
    anim(0x32076U, 0x100U);
    set(0x2FE24U);
    f_02FE24();
}

// P1 0x02FE24..0x02FE57, state
void CampaignActor::f_02FE24() {
    f_031452();
    tick();
    if (f_003704()) {
        f_0300E8();
        return;
    }
    const auto v = byte(0x8BU);
    byte(0x8BU) = u8(v - 1U);
    if (s8(v) <= 1) set(0x2FF3CU);
    if (!f_0316DA()) {
        f_0300E8();
        return;
    }
    set(0x2FFA0U);
    f_0300E8();
}

// P1 0x02FE58..0x02FEA3, state
void CampaignActor::f_02FE58() {
    byte(0x89U) = 0U;
    const auto d0 = lng(0x70U);
    lng(0x60U, bit(0x8FU, 7U) ? d0 : 0U - d0);
    if (f_031424()) {
        anim(0x31F7AU, 0x100U);
        set(0x2FEA4U);
        f_02FEA4();
        return;
    }
    anim(0x31EC0U, 0x100U);
    set(0x2FEA4U);
    f_02FEA4();
}

// P1 0x02FEA4..0x02FEE1, state
void CampaignActor::f_02FEA4() {
    if (f_0314A2()) {
        byte(0x8FU) = u8(byte(0x8FU) ^ 0x80U);
        set(0x2FEE2U);
    }
    tick();
    if (f_031504()) set(0x2FEE2U);
    if (!f_0316DA()) {
        f_03133A();
        f_0300E8();
        return;
    }
    set(0x2FEE2U);
    f_03133A();
    f_0300E8();
}

// P1 0x02FEE2..0x02FF1F, state
void CampaignActor::f_02FEE2() {
    stop();
    byte(0x89U) = 0U;
    if (f_031424()) {
        anim(0x320C4U, 0x100U);
        set(0x2FF20U);
        f_02FF20();
        return;
    }
    anim(0x321C2U, 0x100U);
    set(0x2FF20U);
    f_02FF20();
}

// P1 0x02FF20..0x02FF3B, state
void CampaignActor::f_02FF20() {
    f_031452();
    if (!tick()) {
        f_03133A();
        f_0300E8();
        return;
    }
    set(0x2FDF2U);
    f_03133A();
    f_0300E8();
}

// P1 0x02FF3C..0x02FF73, state
void CampaignActor::f_02FF3C() {
    byte(0x89U) = 0U;
    if (f_031424()) {
        anim(0x323D6U, 0x100U);
        set(0x2FF74U);
        f_02FF74();
        return;
    }
    anim(0x322C0U, 0x100U);
    set(0x2FF74U);
    f_02FF74();
}

// P1 0x02FF74..0x02FF9F, state
void CampaignActor::f_02FF74() {
    if (f_0314A2()) {
        byte(0x8FU) = u8(byte(0x8FU) ^ 0x80U);
        set(0x2FEE2U);
    }
    if (!tick()) {
        f_03133A();
        f_0300E8();
        return;
    }
    set(0x2FE58U);
    f_03133A();
    f_0300E8();
}

// P1 0x02FFA0..0x02FFD3, state
void CampaignActor::f_02FFA0() {
    stop();
    lng(0x78U, f_003400().a0);
    byte(0x89U) = 1U;
    byte(0x8BU) = 0U;
    byte(0x8AU) = 0U;
    anim(0x32076U, 0x100U);
    set(0x2FFD4U);
    f_02FFD4();
}

// P1 0x02FFD4..0x02FFEF, state
void CampaignActor::f_02FFD4() {
    f_031452();
    tick();
    if (byte(0x8AU) == 0U) {
        f_0300E8();
        return;
    }
    set(0x2FFF0U);
    f_0300E8();
}

// P1 0x02FFF0..0x030003, state
void CampaignActor::f_02FFF0() {
    byte(0x8BU) = u8(difficulty(0xF6780U));
    f_030012();
}

// P1 0x030004..0x030011, state
void CampaignActor::f_030004() {
    byte(0x8BU) = u8(byte(0x8BU) - 1U);
    if (s8(byte(0x8BU)) > 0) {
        f_030012();
        return;
    }
    word(0x7CU, u16(difficulty(0xF670CU)));
    word(0x7CU, word(0x7CU) + 0x1EU);
    byte(0x8BU) = 0U;
    byte(0x8AU) = 0U;
    byte(0x89U) = 4U;
    anim(0x32076U, 0x100U);
    set(0x300CCU);
    f_0300CC();
}

// P1 0x030012..0x03005D, routine
void CampaignActor::f_030012() {
    const auto flag = byte(0x8EU) != 0U;
    byte(0x89U) = u8(flag ? 3U : 2U);
    byte(0x8EU) = u8(flag ? 0U : 0xFFU);
    byte(0x8AU) = 0U;
    word(0x7CU, u16(difficulty(0xF676EU)));
    anim(0x324ECU, 0x100U);
    set(0x3005EU);
    f_03005E();
}

// P1 0x03005E..0x030091, state
void CampaignActor::f_03005E() {
    f_031452();
    tick();
    if (byte(0x8AU) != 0U) {
        byte(0x8AU) = 0U;
        byte(0x89U) = 5U;
    }
    word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) > 0) {
        f_0300E8();
        return;
    }
    set(0x30004U);
    f_0300E8();
}

// P1 0x0300CC..0x0300E7, state
void CampaignActor::f_0300CC() {
    f_031452();
    tick();
    if (byte(0x8AU) == 0U) {
        f_0300E8();
        return;
    }
    set(0x2FF3CU);
    f_0300E8();
}

// P1 0x0300E8..0x030121, routine
void CampaignActor::f_0300E8() {
    byte(0x8FU) &= 0xBFU;
    if (hurt()) {
        byte(0x58U) = 0U;
        byte(0x8FU) |= 0x40U;
    }
    if (bit(0x14U, 7U)) set(0x30122U);
    if (!f_0313B6()) return;
    set(0x30176U);
}

// P1 0x030122..0x030151, state
void CampaignActor::f_030122() {
    byte(0x5AU) = 0U;
    f_090670();
    byte(0x89U) = 7U;
    registry(0U);
    anim(0x32752U, 0x100U);
    set(0x30152U);
    f_030152();
}

// P1 0x030152..0x030175, state
void CampaignActor::f_030152() {
    f_031452();
    if (tick()) set(0x30176U);
    if (!f_0313B6()) return;
    set(0x30176U);
}

// P1 0x030176..0x030191, state
void CampaignActor::f_030176() {
    word(0x7CU, 0x3CU);
    lng(0x50U, 0U);
    f_090670();
    byte(0x89U) = 7U;
    set(0x30192U);
    f_030192();
}

// P1 0x030192..0x0301A7, state
void CampaignActor::f_030192() {
    word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) > 0) return;
    set(0x30F42U);
}

// P1 0x0301A8..0x0301EB, routine
void CampaignActor::f_0301A8() {
    byte(0x8FU) |= 2U;
    f_0311FE();
    lng(0x70U, u32(s16(u16(difficulty(0xF67F6U)))) << 8);
    word(0x7CU, u16(difficulty(0xF6828U)));
    word(0x4EU, u16(difficulty(0xF67B4U)));
    f_031604();
    f_0301EC();
}

// P1 0x0301EC..0x03023B, state
void CampaignActor::f_0301EC() {
    f_031566();
    byte(0x89U) = 0U;
    const auto d0 = lng(0x70U);
    lng(0x60U, bit(0x8FU, 7U) ? d0 : 0U - d0);
    if (f_031424()) {
        anim(0x31F7AU, 0x100U);
        set(0x3023CU);
        f_03023C();
        return;
    }
    anim(0x31EC0U, 0x100U);
    set(0x3023CU);
    f_03023C();
}

// P1 0x03023C..0x03027D, state
void CampaignActor::f_03023C() {
    if (f_0314A2()) {
        byte(0x8FU) = u8(byte(0x8FU) ^ 0x80U);
        set(0x3027EU);
    }
    tick();
    if (f_031504()) set(0x3027EU);
    word(0x7CU, word(0x7CU) - 1U);
    if (!f_031764()) {
        f_03133A();
        f_0303FA();
        return;
    }
    set(0x302E2U);
    f_03133A();
    f_0303FA();
}

// P1 0x03027E..0x0302AD, state
void CampaignActor::f_03027E() {
    f_0315EA();
    byte(0x89U) = 0U;
    byte(0x8BU) = u8(difficulty(0xF68C0U));
    anim(0x32076U, 0x100U);
    set(0x302AEU);
    f_0302AE();
}

// P1 0x0302AE..0x0302E1, state
void CampaignActor::f_0302AE() {
    f_031452();
    tick();
    byte(0x8BU) = u8(byte(0x8BU) - 1U);
    if (s8(byte(0x8BU)) <= 0) set(0x301ECU);
    word(0x7CU, word(0x7CU) - 1U);
    if (!f_031764()) {
        f_0303FA();
        return;
    }
    set(0x302E2U);
    f_0303FA();
}

// P1 0x0302E2..0x030311, state
void CampaignActor::f_0302E2() {
    if (!bit(0x8FU, 2U)) {
        f_030334();
        return;
    }
    word(0x7CU, u16(difficulty(0xF689CU)));
    anim(0x32076U, 0x100U);
    set(0x30312U);
    f_030312();
}

// P1 0x030312..0x030333, state
void CampaignActor::f_030312() {
    f_031452();
    tick();
    word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) > 0) {
        f_0303FA();
        return;
    }
    set(0x30334U);
    f_0303FA();
}

// P1 0x030334..0x03034B, state
void CampaignActor::f_030334() {
    byte(0x8AU) = 0U;
    byte(0x8BU) = u8(difficulty(0xF68AEU));
    f_03035A();
}

// P1 0x03034C..0x030359, state
void CampaignActor::f_03034C() {
    byte(0x8BU) = u8(byte(0x8BU) - 1U);
    if (s8(byte(0x8BU)) > 0) {
        f_03035A();
        return;
    }
    word(0x7CU, u16(difficulty(0xF6828U)));
    lng(0x78U, 0U);
    f_031604();
    f_03027E();
}

// P1 0x03035A..0x0303A5, routine
void CampaignActor::f_03035A() {
    const auto flag = byte(0x8EU) != 0U;
    byte(0x89U) = u8(flag ? 3U : 2U);
    byte(0x8EU) = u8(flag ? 0U : 0xFFU);
    byte(0x8AU) = 0U;
    word(0x7CU, u16(difficulty(0xF688AU)));
    anim(0x324ECU, 0x100U);
    set(0x303A6U);
    f_0303A6();
}

// P1 0x0303A6..0x0303DD, state
void CampaignActor::f_0303A6() {
    f_031452();
    const auto carry = tick();
    if (carry && byte(0x8AU) != 0U) {
        byte(0x8AU) = 0U;
        byte(0x89U) = 0U;
    }
    word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) > 0) {
        f_0303FA();
        return;
    }
    set(0x3034CU);
    f_0303FA();
}

// P1 0x0303FA..0x030437, routine
void CampaignActor::f_0303FA() {
    f_031604();
    byte(0x8FU) &= 0xBFU;
    if (hurt()) {
        byte(0x58U) = 0U;
        byte(0x8FU) |= 0x40U;
    }
    if (bit(0x14U, 7U)) set(0x30122U);
    if (!f_0313B6()) return;
    set(0x30176U);
}

// P1 0x0304D6..0x030507, state
void CampaignActor::f_0304D6() {
    if (f_0314A2()) {
        byte(0x8FU) = u8(byte(0x8FU) ^ 0x80U);
        set(0x30508U);
    }
    tick();
    word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) > 0) {
        f_0308A6();
        return;
    }
    set(0x30508U);
    f_0308A6();
}

// P1 0x030508..0x030511, state
void CampaignActor::f_030508() {
    byte(0x89U) = 1U;
    f_030656();
}

// P1 0x030512..0x03053F, state
void CampaignActor::f_030512() {
    word(0x7CU, (u8(rng()) & 0xFU) + 0xFU);
    stop();
    anim(0x32076U, 0x100U);
    set(0x30540U);
    f_030540();
}

// P1 0x030540..0x0305A7, state
void CampaignActor::f_030540() {
    f_031452();
    tick();
    if ((u8(rng()) & 0x3FU) == 0U) set(0x306C8U);
    if (byte(0x8AU) != 0U) {
        word(0x7CU, word(0x7CU) - 1U);
        if (sword(0x7CU) <= 0) set(0x30734U);
    }
    if (f_0318E8()) set(0x306C8U);
    if (f_031882()) set(0x306C8U);
    if (!f_031868()) {
        f_0308A6();
        return;
    }
    set(0x306C8U);
    f_0308A6();
}

// P1 0x0305A8..0x0305FF, state
void CampaignActor::f_0305A8() {
    const auto d0 = lng(0x70U);
    lng(0x60U, bit(0x8FU, 7U) ? d0 : 0U - d0);
    const auto d0_2 = u8(rng());
    word(0x7CU, (d0_2 & 0xFU) + 0xFU);
    if (f_031424()) {
        anim(0x31F7AU, 0x100U);
        set(0x30600U);
        f_030600();
        return;
    }
    anim(0x31EC0U, 0x100U);
    set(0x30600U);
    f_030600();
}

// P1 0x030600..0x030655, state
void CampaignActor::f_030600() {
    if (f_0314A2()) {
        byte(0x8FU) = u8(byte(0x8FU) ^ 0x80U);
        set(0x30656U);
    }
    tick();
    if (!f_031882()) word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) <= 0) set(0x30656U);
    if (f_031892()) set(0x30656U);
    if (!f_031868()) {
        f_0308A6();
        return;
    }
    set(0x30656U);
    f_0308A6();
}

// P1 0x030656..0x0306A1, state
void CampaignActor::f_030656() {
    if (sword(0x28U) > 0x148 && sword(0x28U) < 0x1B0) {
        f_0305A8();
        return;
    }
    stop();
    if (f_031424()) {
        anim(0x320C4U, 0x100U);
        set(0x306A2U);
        f_0306A2();
        return;
    }
    anim(0x321C2U, 0x100U);
    set(0x306A2U);
    f_0306A2();
}

// P1 0x0306A2..0x0306C7, state
void CampaignActor::f_0306A2() {
    f_031452();
    if (!tick()) {
        f_0308A6();
        return;
    }
    set(0x30512U);
    if (!f_031868()) {
        f_0308A6();
        return;
    }
    set(0x306C8U);
    f_0308A6();
}

// P1 0x0306C8..0x0306FD, state
void CampaignActor::f_0306C8() {
    f_031892();
    if (f_031424()) {
        anim(0x323D6U, 0x100U);
        set(0x306FEU);
        f_0306FE();
        return;
    }
    anim(0x322C0U, 0x100U);
    set(0x306FEU);
    f_0306FE();
}

// P1 0x0306FE..0x030733, state
void CampaignActor::f_0306FE() {
    if (f_0314A2()) {
        byte(0x8FU) = u8(byte(0x8FU) ^ 0x80U);
        set(0x30656U);
    }
    if (!tick()) {
        f_0308A6();
        return;
    }
    set(0x305A8U);
    if (!f_031868()) {
        f_0308A6();
        return;
    }
    set(0x3082CU);
    f_0308A6();
}

// P1 0x030734..0x030755, state
void CampaignActor::f_030734() {
    byte(0x89U) = 1U;
    stop();
    anim(0x32076U, 0x100U);
    set(0x30756U);
    f_030756();
}

// P1 0x030756..0x030771, state
void CampaignActor::f_030756() {
    f_031452();
    tick();
    if (byte(0x8AU) == 0U) {
        f_0308A6();
        return;
    }
    set(0x30772U);
    f_0308A6();
}

// P1 0x030772..0x03078B, state
void CampaignActor::f_030772() {
    stop();
    byte(0x8BU) = u8(difficulty(0xF6780U));
    f_03079A();
}

// P1 0x03078C..0x030799, state
void CampaignActor::f_03078C() {
    byte(0x8BU) = u8(byte(0x8BU) - 1U);
    if (s8(byte(0x8BU)) > 0) {
        f_03079A();
        return;
    }
    byte(0x8BU) = 0U;
    byte(0x8AU) = 0U;
    byte(0x89U) = 1U;
    f_030512();
}

// P1 0x03079A..0x0307E5, routine
void CampaignActor::f_03079A() {
    byte(0x8AU) = 0U;
    const auto flag = byte(0x8EU) != 0U;
    byte(0x89U) = u8(flag ? 3U : 2U);
    byte(0x8EU) = u8(flag ? 0U : 0xFFU);
    word(0x7CU, u16(difficulty(0xF676EU)));
    anim(0x324ECU, 0x100U);
    set(0x307E6U);
    f_0307E6();
}

// P1 0x0307E6..0x030819, state
void CampaignActor::f_0307E6() {
    f_031452();
    tick();
    if (byte(0x8AU) != 0U) {
        byte(0x8AU) = 0U;
        byte(0x89U) = 5U;
    }
    word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) > 0) {
        f_0308A6();
        return;
    }
    set(0x3078CU);
    f_0308A6();
}

// P1 0x03082C..0x030887, state
void CampaignActor::f_03082C() {
    byte(0x89U) = 4U;
    const auto d0 = lng(0x70U);
    u32 d0_2{};
    if (sword(0x3CU) > 0xA0) {
        byte(0x8FU) |= 0x80U;
        d0_2 = d0;
    } else {
        byte(0x8FU) &= 0x7FU;
        d0_2 = 0U - d0;
    }
    lng(0x60U, d0_2);
    if (f_031424()) {
        anim(0x31F7AU, 0x100U);
        set(0x30888U);
        f_030888();
        return;
    }
    anim(0x31EC0U, 0x100U);
    set(0x30888U);
    f_030888();
}

// P1 0x030888..0x0308A5, state
void CampaignActor::f_030888() {
    if (!f_0314A2()) {
        tick();
        f_0308EC();
        return;
    }
    byte(0x8FU) = u8(byte(0x8FU) ^ 0x80U);
    set(0x30656U);
    tick();
    f_0308EC();
}

// P1 0x0308A6..0x0308EB, routine
void CampaignActor::f_0308A6() {
    word(0x7EU, word(0x7EU) - 1U);
    const auto v = word(0x3CU);
    const auto d1 = u8(s16(v) >= 0x60 ? (s16(v) <= 0xC0 ? 4U : 5U) : 3U);
    byte(0x86U) = !bit(0x13U, 0U) ? d1 : r8((d1 & 0xFU) + 0x31E1CU);
    f_0308EC();
}

// P1 0x0308EC..0x030925, routine
void CampaignActor::f_0308EC() {
    byte(0x8FU) &= 0xBFU;
    if (hurt()) {
        byte(0x58U) = 0U;
        byte(0x8FU) |= 0x40U;
    }
    if (bit(0x14U, 7U)) set(0x30122U);
    if (!f_0313B6()) return;
    set(0x30176U);
}

// P1 0x030926..0x030987, state
void CampaignActor::f_030926() {
    f_0311CA();
    byte(0x8FU) |= 1U;
    f_0312A0();
    word(0x4EU, u16(difficulty(0xF68E2U)));
    const auto d0 = u16(difficulty(0xF6924U));
    const u32 d0_2 = (d0 & 0x7FFFU) << 8;
    lng(0x60U, d0_2);
    lng(0x30U, sword(0x3CU) <= sword(0x80U) ? d0_2 : 0U - d0_2);
    byte(0x8BU) = 0U;
    anim(0x31EC0U, 0x100U);
    set(0x30988U);
    f_030988();
}

// P1 0x030988..0x0309BD, state
void CampaignActor::f_030988() {
    word(0x26U, 0x400U);
    advance();
    tick();
    const auto v = u16(word(0x3CU) - word(0x80U));
    if (s16(s16(v) >= 0 ? v : 0U - v) >= 8) {
        f_030ABA();
        return;
    }
    set(0x309BEU);
    f_030ABA();
}

// P1 0x0309BE..0x030A21, state
void CampaignActor::f_0309BE() {
    anim(0x31EC0U, 0x100U);
    if (s8(byte(0x8BU)) > 0) {
        word(0x7CU, u16(difficulty(0xF688AU)));
        byte(0x8BU) = u8(byte(0x8BU) - 1U);
        set(0x30A22U);
        f_030A22();
        return;
    }
    word(0x7CU, u16(difficulty(0xF6828U)));
    byte(0x8BU) = u8(difficulty(0xF68AEU));
    byte(0x89U) = 1U;
    set(0x30A22U);
    f_030A22();
}

// P1 0x030A22..0x030A4B, state
void CampaignActor::f_030A22() {
    word(0x26U, 0x400U);
    advance();
    tick();
    word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) > 0) {
        f_030ABA();
        return;
    }
    set(0x30A4CU);
    f_030ABA();
}

// P1 0x030A4C..0x030A87, state
void CampaignActor::f_030A4C() {
    const auto flag = byte(0x8EU) != 0U;
    byte(0x89U) = u8(flag ? 3U : 2U);
    byte(0x8EU) = u8(flag ? 0U : 0xFFU);
    byte(0x8AU) = 0U;
    anim(0x32546U, 0x100U);
    set(0x30A88U);
    f_030A88();
}

// P1 0x030A88..0x030AB9, state
void CampaignActor::f_030A88() {
    word(0x26U, 0x100U);
    advance();
    if (tick()) set(0x309BEU);
    if (byte(0x8AU) == 0U) {
        f_030ABA();
        return;
    }
    byte(0x8AU) = 0U;
    byte(0x89U) = 5U;
    f_030ABA();
}

// P1 0x030ABA..0x030B1D, routine
void CampaignActor::f_030ABA() {
    if (word(0x80U) != 0xFFC0U) {
        const auto v = u32(word(0x82U));
        if (u16(v) != 0U && s16(v) < s16(r16(0x10E7A0U))) word(0x80U, 0xFFC0U);
    }
    const auto d0 = lng(0x60U);
    const u32 d1 = d0 >> 3;
    if (sword(0x3CU) <= sword(0x80U)) {
        lng(0x30U, lng(0x30U) + d1);
        if (s32(d0) >= s32(lng(0x30U))) {
            f_0303FA();
            return;
        }
        lng(0x30U, d0);
        f_0303FA();
        return;
    }
    const u32 d0_2 = 0U - d0;
    lng(0x30U, lng(0x30U) - d1);
    if (s32(d0_2) > s32(lng(0x30U))) lng(0x30U, d0_2);
    f_0303FA();
}

// P1 0x030B1E..0x030B41, state
void CampaignActor::f_030B1E() {
    f_031312();
    byte(0x84U) = u8(byte(0x84U) & 3U);
    byte(0x89U) = 0U;
    f_003076(u16(0U), u16(0U));
    if (bit(0x8FU, 1U)) {
        f_030E00();
        return;
    }
    f_030B42();
}

// P1 0x030B42..0x030B5D, routine
void CampaignActor::f_030B42() {
    byte(0x86U) = 8U;
    anim(0x3287CU, 0x100U);
    set(0x30B5EU);
    f_030B5E();
}

// P1 0x030B5E..0x030B93, state
void CampaignActor::f_030B5E() {
    if (byte(0x89U) == 7U) {
        f_030EC0();
        return;
    }
    const auto got = f_031812();
    const u32 a1 = got.a1;
    const auto carry = got.carry;
    if (!carry) {
        f_031366();
        if (!tick()) {
            f_030EA0();
            return;
        }
        anim(0x3287CU, 0x100U);
        f_030EA0();
        return;
    }
    switch (a1) {
    case 0x30B42U: {
        f_030B42();
        return;
    }
    case 0x30B94U: {
        f_030B94();
        return;
    }
    case 0x30CD0U: {
        f_030CD0();
        return;
    }
    case 0x30D26U: {
        f_030D26();
        return;
    }
    case 0x30DB0U: {
        f_030DB0();
        return;
    }
    case 0x30E66U: {
        f_030E66();
        return;
    }
    case 0x30EC0U: {
        f_030EC0();
        return;
    }
    case 0x30F4AU: {
        f_030F4A();
        return;
    }
    case 0x30E00U: {
        f_030E00();
        return;
    }
    case 0x30C40U: {
        f_030C40();
        return;
    }
    default: fail();
    }
}

// P1 0x030B94..0x030BBB, routine
void CampaignActor::f_030B94() {
    byte(0x8BU) = 0U;
    lng(0x78U, r32(lng(0xCU) + 0x78U));
    byte(0x8AU) = 0U;
    anim(0x3287CU, 0x100U);
    set(0x30BBCU);
    f_030BBC();
}

// P1 0x030BBC..0x030C3F, state
void CampaignActor::f_030BBC() {
    if (byte(0x89U) == 7U) {
        f_030EC0();
        return;
    }
    const auto got = f_031812();
    const u32 a1 = got.a1;
    const auto carry = got.carry;
    if (!carry) {
        f_031366();
        bool zero{};
        if (byte(0x8AU) != 0U) {
            byte(0x8BU) = u8(byte(0x8BU) + 1U);
            const u32 v = byte(0x8BU) & 0x3FU;
            byte(0x8BU) = u8(v);
            zero = u8(v) == 0U;
        } else {
            byte(0x8BU) = u8(byte(0x8BU) + 1U);
            const u32 v_2 = byte(0x8BU) & 3U;
            byte(0x8BU) = u8(v_2);
            zero = u8(v_2) == 0U;
        }
        if (zero) {
            f_0313DA();
            w8(lng(0xCU) + 0x8AU, 0U);
            u8 d0{};
            if (!f_031916()) {
                d0 = u8(0U);
            } else {
                w8(lng(0xCU) + 0x8AU, 1U);
                d0 = u8(1U);
            }
            byte(0x8AU) = d0;
        }
        if (!tick()) {
            f_030EA0();
            return;
        }
        anim(0x3287CU, 0x100U);
        f_030EA0();
        return;
    }
    switch (a1) {
    case 0x30B42U: {
        f_030B42();
        return;
    }
    case 0x30B94U: {
        f_030B94();
        return;
    }
    case 0x30CD0U: {
        f_030CD0();
        return;
    }
    case 0x30D26U: {
        f_030D26();
        return;
    }
    case 0x30DB0U: {
        f_030DB0();
        return;
    }
    case 0x30E66U: {
        f_030E66();
        return;
    }
    case 0x30EC0U: {
        f_030EC0();
        return;
    }
    case 0x30F4AU: {
        f_030F4A();
        return;
    }
    case 0x30E00U: {
        f_030E00();
        return;
    }
    case 0x30C40U: {
        f_030C40();
        return;
    }
    default: fail();
    }
}

// P1 0x030C40..0x030C59, routine
void CampaignActor::f_030C40() {
    byte(0x8BU) = 0U;
    anim(0x3287CU, 0x100U);
    set(0x30C5AU);
    f_030C5A();
}

// P1 0x030C5A..0x030CCF, state
void CampaignActor::f_030C5A() {
    if (byte(0x89U) == 7U) {
        f_030EC0();
        return;
    }
    const auto got = f_031812();
    const u32 a1 = got.a1;
    const auto carry = got.carry;
    if (!carry) {
        f_031366();
        byte(0x8BU) = u8(byte(0x8BU) + 1U);
        const u32 v = byte(0x8BU) & 3U;
        byte(0x8BU) = u8(v);
        if (u8(v) == 0U) {
            const auto a0 = lng(0xCU);
            const auto v_2 = u32(r8(a0 + 0x86U));
            const auto v_3 = u32(byte(0x86U));
            if (u8(v_2) == u8(v_3)) {
                w8(a0 + 0x8AU, 1U);
            } else {
                byte(0x86U) = u8(byte(0x86U) + (s8(v_2) >= s8(v_3) ? 1U : 0xFFU));
                w8(a0 + 0x8AU, 0U);
            }
        }
        if (!tick()) {
            f_030EA0();
            return;
        }
        anim(0x3287CU, 0x100U);
        f_030EA0();
        return;
    }
    switch (a1) {
    case 0x30B42U: {
        f_030B42();
        return;
    }
    case 0x30B94U: {
        f_030B94();
        return;
    }
    case 0x30CD0U: {
        f_030CD0();
        return;
    }
    case 0x30D26U: {
        f_030D26();
        return;
    }
    case 0x30DB0U: {
        f_030DB0();
        return;
    }
    case 0x30E66U: {
        f_030E66();
        return;
    }
    case 0x30EC0U: {
        f_030EC0();
        return;
    }
    case 0x30F4AU: {
        f_030F4A();
        return;
    }
    case 0x30E00U: {
        f_030E00();
        return;
    }
    case 0x30C40U: {
        f_030C40();
        return;
    }
    default: fail();
    }
}

// P1 0x030CD0..0x030CF7, routine
void CampaignActor::f_030CD0() {
    const auto v = u16(byte(0x86U) & 0xFU);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x32908U), 0x100U);
    f_0319A2();
    set(0x30CF8U);
    f_030CF8();
}

// P1 0x030CF8..0x030D25, state
void CampaignActor::f_030CF8() {
    if (byte(0x89U) == 7U) {
        f_030EC0();
        return;
    }
    const auto got = f_031812();
    const u32 a1 = got.a1;
    const auto carry = got.carry;
    if (!carry) {
        f_031366();
        if (!tick()) return;
        w8(lng(0xCU) + 0x8AU, 1U);
        return;
    }
    switch (a1) {
    case 0x30B42U: {
        f_030B42();
        return;
    }
    case 0x30B94U: {
        f_030B94();
        return;
    }
    case 0x30CD0U: {
        f_030CD0();
        return;
    }
    case 0x30D26U: {
        f_030D26();
        return;
    }
    case 0x30DB0U: {
        f_030DB0();
        return;
    }
    case 0x30E66U: {
        f_030E66();
        return;
    }
    case 0x30EC0U: {
        f_030EC0();
        return;
    }
    case 0x30F4AU: {
        f_030F4A();
        return;
    }
    case 0x30E00U: {
        f_030E00();
        return;
    }
    case 0x30C40U: {
        f_030C40();
        return;
    }
    default: fail();
    }
}

// P1 0x030D26..0x030D3F, routine
void CampaignActor::f_030D26() {
    byte(0x8BU) = 0U;
    anim(0x3287CU, 0x100U);
    set(0x30D40U);
    f_030D40();
}

// P1 0x030D40..0x030DAF, state
void CampaignActor::f_030D40() {
    if (byte(0x89U) == 7U) {
        f_030EC0();
        return;
    }
    const auto got = f_031812();
    const u32 a1 = got.a1;
    const auto carry = got.carry;
    if (!carry) {
        f_031366();
        byte(0x8BU) = u8(byte(0x8BU) + 1U);
        const u32 v = byte(0x8BU) & 3U;
        byte(0x8BU) = u8(v);
        if (u8(v) == 0U) {
            const auto v_2 = u32(byte(0x86U));
            if (u8(v_2) == 8U) {
                w8(lng(0xCU) + 0x8AU, 1U);
            } else {
                byte(0x86U) = u8(byte(0x86U) + (s8(v_2) <= 8 ? 1U : 0xFFU));
            }
        }
        if (!tick()) {
            f_030EA0();
            return;
        }
        anim(0x3287CU, 0x100U);
        f_030EA0();
        return;
    }
    switch (a1) {
    case 0x30B42U: {
        f_030B42();
        return;
    }
    case 0x30B94U: {
        f_030B94();
        return;
    }
    case 0x30CD0U: {
        f_030CD0();
        return;
    }
    case 0x30D26U: {
        f_030D26();
        return;
    }
    case 0x30DB0U: {
        f_030DB0();
        return;
    }
    case 0x30E66U: {
        f_030E66();
        return;
    }
    case 0x30EC0U: {
        f_030EC0();
        return;
    }
    case 0x30F4AU: {
        f_030F4A();
        return;
    }
    case 0x30E00U: {
        f_030E00();
        return;
    }
    case 0x30C40U: {
        f_030C40();
        return;
    }
    default: fail();
    }
}

// P1 0x030DB0..0x030DC9, routine
void CampaignActor::f_030DB0() {
    byte(0x8BU) = 0U;
    anim(0x3287CU, 0x100U);
    set(0x30DCAU);
    f_030DCA();
}

// P1 0x030DCA..0x030DFF, state
void CampaignActor::f_030DCA() {
    if (byte(0x89U) == 7U) {
        f_030EC0();
        return;
    }
    const auto got = f_031812();
    const u32 a1 = got.a1;
    const auto carry = got.carry;
    if (!carry) {
        f_031366();
        if (!tick()) {
            f_030EA0();
            return;
        }
        anim(0x3287CU, 0x100U);
        f_030EA0();
        return;
    }
    switch (a1) {
    case 0x30B42U: {
        f_030B42();
        return;
    }
    case 0x30B94U: {
        f_030B94();
        return;
    }
    case 0x30CD0U: {
        f_030CD0();
        return;
    }
    case 0x30D26U: {
        f_030D26();
        return;
    }
    case 0x30DB0U: {
        f_030DB0();
        return;
    }
    case 0x30E66U: {
        f_030E66();
        return;
    }
    case 0x30EC0U: {
        f_030EC0();
        return;
    }
    case 0x30F4AU: {
        f_030F4A();
        return;
    }
    case 0x30E00U: {
        f_030E00();
        return;
    }
    case 0x30C40U: {
        f_030C40();
        return;
    }
    default: fail();
    }
}

// P1 0x030E00..0x030E2F, routine
void CampaignActor::f_030E00() {
    byte(0x8BU) = 0U;
    byte(0x86U) = u8(!bit(0x8FU, 0U) ? 0xCU : 4U);
    anim(0x3287CU, 0x100U);
    set(0x30E30U);
    f_030E30();
}

// P1 0x030E30..0x030E65, state
void CampaignActor::f_030E30() {
    if (byte(0x89U) == 7U) {
        f_030EC0();
        return;
    }
    const auto got = f_031812();
    const u32 a1 = got.a1;
    const auto carry = got.carry;
    if (!carry) {
        f_031366();
        if (!tick()) {
            f_030EA0();
            return;
        }
        anim(0x3287CU, 0x100U);
        f_030EA0();
        return;
    }
    switch (a1) {
    case 0x30B42U: {
        f_030B42();
        return;
    }
    case 0x30B94U: {
        f_030B94();
        return;
    }
    case 0x30CD0U: {
        f_030CD0();
        return;
    }
    case 0x30D26U: {
        f_030D26();
        return;
    }
    case 0x30DB0U: {
        f_030DB0();
        return;
    }
    case 0x30E66U: {
        f_030E66();
        return;
    }
    case 0x30EC0U: {
        f_030EC0();
        return;
    }
    case 0x30F4AU: {
        f_030F4A();
        return;
    }
    case 0x30E00U: {
        f_030E00();
        return;
    }
    case 0x30C40U: {
        f_030C40();
        return;
    }
    default: fail();
    }
}

// P1 0x030E66..0x030E7B, routine
void CampaignActor::f_030E66() {
    anim(0x3329CU, 0x100U);
    set(0x30E7CU);
    f_030E7C();
}

// P1 0x030E7C..0x030E9F, state
void CampaignActor::f_030E7C() {
    if (byte(0x89U) == 7U) {
        f_030EC0();
        return;
    }
    const auto got = f_031812();
    const u32 a1 = got.a1;
    const auto carry = got.carry;
    if (!carry) {
        f_031366();
        word(0x1EU, word(0x1EU) - 1U);
        tick();
        return;
    }
    switch (a1) {
    case 0x30B42U: {
        f_030B42();
        return;
    }
    case 0x30B94U: {
        f_030B94();
        return;
    }
    case 0x30CD0U: {
        f_030CD0();
        return;
    }
    case 0x30D26U: {
        f_030D26();
        return;
    }
    case 0x30DB0U: {
        f_030DB0();
        return;
    }
    case 0x30E66U: {
        f_030E66();
        return;
    }
    case 0x30EC0U: {
        f_030EC0();
        return;
    }
    case 0x30F4AU: {
        f_030F4A();
        return;
    }
    case 0x30E00U: {
        f_030E00();
        return;
    }
    case 0x30C40U: {
        f_030C40();
        return;
    }
    default: fail();
    }
}

// P1 0x030EA0..0x030EBF, routine
void CampaignActor::f_030EA0() {
    if ((r8(lng(0xCU) + 0x8FU) & 0x40U) == 0U) return;
    anim(0x32E6AU, 0x100U);
}

// P1 0x030EC0..0x030EED, routine
void CampaignActor::f_030EC0() {
    byte(0x5AU) = 0U;
    lng(0x34U, 0x66666U);
    lng(0x74U, 0xFFFF92C6U);
    lng(0x30U, 0xFFFFBBBCU);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    set(0x30EEEU);
    f_030EEE();
}

// P1 0x030EEE..0x030F41, state
void CampaignActor::f_030EEE() {
    lng(0x34U, lng(0x34U) + lng(0x74U));
    collide_surface();
    if (bit(0x13U, 6U)) set(0x31140U);
    if (bit(0x14U, 0U)) set(0x31140U);
    tick();
    if (sword(0x40U) <= 0xC0) set(0x30F4AU);
    if (!f_0313B6()) return;
    set(0x30F52U);
}

// P1 0x030F42..0x030F47, state
void CampaignActor::f_030F42() {
    leave_with_children();
}

// P1 0x030F4A..0x030F4F, state
void CampaignActor::f_030F4A() {
    leave();
}

// P1 0x030F52..0x030F57, state
void CampaignActor::f_030F52() {
    leave_with_children();
}

// P1 0x030F5A..0x030F6F, state
void CampaignActor::f_030F5A() {
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    lng(0x50U, 0U);
    f_00507E();
}

// P1 0x030F70..0x030FB5, state
void CampaignActor::f_030F70() {
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    palette(0x208U, 0U);
    const auto v = byte(0x88U);
    word(0x28U, word(0x28U) + s8(byte(0x87U)));
    word(0x2CU, word(0x2CU) + (s8(v) - 8U));
    anim(0x6BE8U, 0x100U);
    set(0x30FB6U);
    f_030FB6();
}

// P1 0x030FB6..0x030FCD, state
void CampaignActor::f_030FB6() {
    refresh();
    if (!tick()) return;
    set(0x30F52U);
}

// P1 0x030FCE..0x03103D, state
void CampaignActor::f_030FCE() {
    const auto v = u16(byte(0x86U) & 0xFU);
    const auto v_2 = u16(v + v + v);
    const u32 a1 = r32(s16((byte(0x84U) & 7U) << 2) + 0x31C98U) + s16(v_2 + v_2);
    const auto v_3 = r16(a1 + 2U);
    const auto v_4 = r16(a1 + 4U);
    lng(0x30U, u32(s16(r16(a1))) << 8);
    lng(0x74U, u32(s16(v_3)) << 8);
    lng(0x34U, u32(s16(v_4)) << 8);
    const u32 v_5 = byte(0x86U) & 0xFU;
    if (u16(v_5) == 0U) {
        byte(0x13U) |= 0x20U;
        f_03103E();
        return;
    }
    if (s16(v_5) >= 8) {
        f_03103E();
        return;
    }
    byte(0x13U) |= 0x20U;
    f_03103E();
}

// P1 0x03103E..0x031073, routine
void CampaignActor::f_03103E() {
    palette(0x373U, 0U);
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    byte(0x13U) &= 0xFEU;
    anim(0x334BAU, 0x100U);
    set(0x31074U);
    f_031074();
}

// P1 0x031074..0x0310FF, state
void CampaignActor::f_031074() {
    collide_surface();
    if (bit(0x13U, 6U)) set(0x31140U);
    if (bit(0x14U, 0U)) set(0x31140U);
    byte(0x86U) = u8(u32(heading(u16(sword(0x30U) >> 4), u16(sword(0x34U) >> 4))) >> 3);
    lng(0x34U, lng(0x34U) + lng(0x74U));
    tick();
    if (u16(u32(strike(bit(0x8FU, 5U) ? 0x31B92U : 0x31B82U).hit_class)) != 0U) set(0x30F5AU);
    if (!offscreen(0x31BB0U, false)) return;
    set(0x30F52U);
}

// P1 0x031100..0x03113F, state
void CampaignActor::f_031100() {
    const auto v = u16((byte(0x86U) & 0xFU) << 5);
    const auto d2 = u32(s16(r16(s16(v) + 0x2E0086U)) * 0xC00);
    lng(0x30U, u32(s16(r16(s16(v) + 0x2E0106U)) * 0xC00));
    lng(0x34U, d2);
    lng(0x74U, 0U - (s32(d2) >> 5));
    byte(0x8FU) |= 0x20U;
    f_03103E();
}

// P1 0x031140..0x03114D, state
void CampaignActor::f_031140() {
    sound(0x1025U);
    f_030F5A();
}

// P1 0x03114E..0x031189, routine
void CampaignActor::f_03114E() {
    byte(0x8FU) = 0U;
    if (word(0x6EU) == 0U) {
        byte(0x13U) |= 1U;
        byte(0x8FU) |= 0x80U;
    }
    byte(0x84U) = u8(word(0x6CU));
    byte(0x85U) = u8(word(0x70U));
    word(0x6CU, 0U);
    word(0x6EU, 0U);
    word(0x70U, 0U);
    word(0x72U, 0U);
}

// P1 0x03118A..0x0311C9, routine
void CampaignActor::f_03118A() {
    byte(0x8FU) = 0U;
    if (word(0x6CU) != 0U) {
        byte(0x13U) |= 1U;
        byte(0x8FU) |= 0x80U;
    }
    word(0x7EU, word(0x6EU));
    word(0x4EU, word(0x72U));
    byte(0x85U) = u8(word(0x70U));
    word(0x6CU, 0U);
    word(0x6EU, 0U);
    word(0x70U, 0U);
    word(0x72U, 0U);
}

// P1 0x0311CA..0x0311FD, routine
void CampaignActor::f_0311CA() {
    byte(0x8FU) = 0U;
    word(0x80U, word(0x6EU));
    word(0x82U, word(0x72U));
    byte(0x84U) = u8(word(0x6CU));
    byte(0x85U) = u8(word(0x70U));
    word(0x6CU, 0U);
    word(0x6EU, 0U);
    word(0x70U, 0U);
    word(0x72U, 0U);
}

// P1 0x0311FE..0x03129F, routine
void CampaignActor::f_0311FE() {
    snap_to_floor();
    f_031312();
    word(0x64U, 0x8800U);
    word(0x1EU, 0x8800U);
    u32 d0{};
    if (bit(0x8FU, 5U)) {
        d0 = 0x31B52U;
    } else {
        registry(0x31BA2U);
        const auto got = spawn(0x30B1EU, 0xEU);
        const auto a0 = u32(got.a0);
        const auto carry = got.made;
        if (carry) inherit(a0, 0U, 0U);
        w8(a0 + 0x8FU, byte(0x8FU));
        w8(a0 + 0x84U, byte(0x84U));
        w8(a0 + 0x85U, byte(0x85U));
        d0 = 0x31B46U;
    }
    lng(0x50U, d0);
    const auto got_2 = spawn(0x30B1EU, 0xEU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (carry_2) inherit(a0_2, 0U, 0U);
    w8(a0_2 + 0x8FU, byte(0x8FU));
    w8(a0_2 + 0x85U, byte(0x85U));
}

// P1 0x0312A0..0x031311, routine
void CampaignActor::f_0312A0() {
    refresh();
    word(0x2CU, word(0x2CU) + (0x120U - word(0x40U)));
    refresh();
    f_031312();
    byte(0x13U) |= 1U;
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    f_003094();
    lng(0x50U, 0x31B46U);
    const auto got = spawn(0x30B1EU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    w8(a0 + 0x8FU, byte(0x8FU));
    w8(a0 + 0x84U, byte(0x84U));
    w8(a0 + 0x85U, byte(0x85U));
}

// P1 0x031312..0x031339, routine
void CampaignActor::f_031312() {
    const auto v = u16(byte(0x85U) & 3U);
    palette(r16(s16(v + v) + 0x31BC8U), 0U);
    flash_palette(0x306U);
}

// P1 0x03133A..0x031365, routine
void CampaignActor::f_03133A() {
    if (bit(0x8FU, 5U)) return;
    strike(!bit(0x8FU, 4U) ? 0x31B72U : 0x31B5EU);
}

// P1 0x031366..0x0313B5, routine
void CampaignActor::f_031366() {
    refresh();
    const auto a0 = lng(0xCU);
    word(0x1EU, r16(a0 + 0x1EU));
    const auto v = u16(s8(r8(a0 + 0x87U)));
    word(0x28U, !bit(0x13U, 0U) ? v : 0U - v);
    word(0x2CU, s8(r8(a0 + 0x88U)));
    const u32 v_2 = byte(0x86U) & 0xFU;
    if (u8(v_2) != 0U && u8(v_2) < 8U) {
        f_002DD6();
        return;
    }
    word(0x1EU, word(0x1EU) - 1U);
    f_002DD6();
}

// P1 0x0313B6..0x0313D9, routine
bool CampaignActor::f_0313B6() {
    const auto carry = offscreen(0x31BB0U);
    if (carry || sword(0x3CU) < -0x80) return true;
    return false;
}

// P1 0x0313DA..0x031423, routine
void CampaignActor::f_0313DA() {
    if (!bit(0x8FU, 3U)) return;
    const auto a0 = lng(0x78U);
    const u16 d0 = f_00371C(word(0x3CU), word(0x40U), r16(a0 + 0x3CU), r16(a0 + 0x40U));
    byte(0x84U) = u8((s16(d0) < 0x70 ? 0U : (s16(d0) < 0xB0 ? 1U : 2U)) & 3U);
}

// P1 0x031424..0x031451, routine
bool CampaignActor::f_031424() {
    if (bit(0x8FU, 7U)) {
        if (!bit(0x13U, 0U)) return true;
        return false;
    }
    if (bit(0x13U, 0U)) return true;
    return false;
}

// P1 0x031452..0x0314A1, routine
void CampaignActor::f_031452() {
    const auto v = u8(r16(0x10000EU));
    if (v == byte(0x8DU)) return;
    byte(0x8DU) = v;
    stand();
    if (bit(0x13U, 6U)) {
        lng(0x30U, 0U);
        lng(0x34U, 0U);
        return;
    }
    if (s32(lng(0x34U)) > -0x20000) lng(0x34U, 0xFFFE0000U);
    fall_surface();
}

// P1 0x0314A2..0x031503, routine
bool CampaignActor::f_0314A2() {
    const auto v = u8(r16(0x10000EU));
    if (v == byte(0x8DU)) return false;
    byte(0x8DU) = v;
    stand();
    if (bit(0x13U, 6U)) {
        f_099FDC();
        return bit(0x14U, 0U) ? true : false;
    }
    fall_surface();
    if (!bit(0x13U, 6U)) return bit(0x14U, 0U) ? true : false;
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    return bit(0x14U, 0U) ? true : false;
}

// P1 0x031504..0x031565, routine
bool CampaignActor::f_031504() {
    if (f_0315BE()) {
        byte(0x8FU) = u8(byte(0x8FU) ^ 0x80U);
        return true;
    }
    if (sword(0x3CU) <= 0x30 && !bit(0x8FU, 7U)) {
        byte(0x8FU) |= 0x80U;
        return true;
    }
    if (sword(0x3CU) >= 0x110 && bit(0x8FU, 7U)) {
        byte(0x8FU) &= 0x7FU;
        return true;
    }
    if (f_031566()) return true;
    return false;
}

// P1 0x031566..0x0315BD, routine
bool CampaignActor::f_031566() {
    const auto d0 = lng(0x78U);
    if (!bit(0x8FU, 2U) || d0 == 0U) return false;
    const auto v = r16(d0 + 0x3CU);
    if (bit(0x8FU, 7U)) {
        if (s16(v - 8U) > sword(0x3CU)) return false;
        byte(0x8FU) = u8(byte(0x8FU) ^ 0x80U);
        return true;
    }
    if (s16(v + 8U) < sword(0x3CU)) return false;
    byte(0x8FU) = u8(byte(0x8FU) ^ 0x80U);
    return true;
}

// P1 0x0315BE..0x0315C3, routine
bool CampaignActor::f_0315BE() {
    return false;
}

// P1 0x0315EA..0x031603, routine
void CampaignActor::f_0315EA() {
    byte(0x8CU) = u8(byte(0x8CU) + 1U);
    const u32 v = byte(0x8CU) & 3U;
    byte(0x8CU) = u8(v);
    if (u8(v) != 0U) return;
    lng(0x78U, f_003400().a0);
}

// P1 0x031604..0x0316B5, routine
void CampaignActor::f_031604() {
    if (lng(0x78U) != 0U) {
        const auto got = f_0032A8(u8(0U));
        const u32 a0 = got.a0;
        const auto carry = got.carry;
        if (carry) {
            if (a0 == lng(0x78U)) return;
        }
        const auto got_2 = f_0032A8(u8(1U));
        const u32 a0_2 = got_2.a0;
        const auto carry_2 = got_2.carry;
        if (carry_2 && a0_2 == lng(0x78U)) return;
    }
    lng(0x78U, f_003400().a0);
    const auto got_3 = f_0032A8(u8(0U));
    const u32 a0_3 = got_3.a0;
    const auto carry_3 = got_3.carry;
    if (carry_3) {
        if (f_0316B6(a0_3)) {
            lng(0x78U, a0_3);
            const auto got_4 = f_0032A8(u8(1U));
            const u32 a0_4 = got_4.a0;
            const auto carry_4 = got_4.carry;
            if (!carry_4) return;
            if (!f_0316B6(a0_4)) return;
            lng(0x78U, f_003400().a0);
            return;
        }
    }
    const auto got_5 = f_0032A8(u8(1U));
    const u32 a0_5 = got_5.a0;
    const auto carry_5 = got_5.carry;
    if (carry_5) {
        if (f_0316B6(a0_5)) {
            lng(0x78U, a0_5);
            return;
        }
    }
    lng(0x78U, f_003400().a0);
}

// P1 0x0316B6..0x0316D9, routine
bool CampaignActor::f_0316B6(u32 a0) {
    const auto v = u16(word(0x3CU) - r16(a0 + 0x3CU));
    if (s16(v) < -0x20 || s16(v) > 0x20) return false;
    return true;
}

// P1 0x0316DA..0x031763, routine
bool CampaignActor::f_0316DA() {
    word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) > 0) return false;
    word(0x7CU, 0U);
    if (sword(0x3CU) < 0x20 || sword(0x3CU) > 0x120) return false;
    const u32 a0 = f_003400().a0;
    const auto v = u16(r16(a0 + 0x40U) - word(0x40U));
    const u16 d0 = s16(v) > 0 ? v : u16(0U - v);
    const auto v_2 = u16(r8(r32(s16((byte(0x84U) & 3U) << 2) + 0x31C34U) + ((s16(d0) <= 0x80 ? u32(d0) : 0x80U) >> 5)));
    const auto v_3 = u16(r16(a0 + 0x3CU) - word(0x3CU));
    if (s16(v_3) < s16(0U - v_2) || s16(v_3) > s16(v_2)) return false;
    return true;
}

// P1 0x031764..0x0317BD, routine
bool CampaignActor::f_031764() {
    const auto d0 = lng(0x78U);
    const u16 v = peek16(d0 + 0x3CU);
    if (sword(0x7CU) > 0 || sword(0x3CU) < 0x20 || sword(0x3CU) > 0x120 || (bit(0x8FU, 2U) && (d0 == 0U || s16(v - 8U) > sword(0x3CU) || s16(v + 8U) < sword(0x3CU)))) {
        return false;
    }
    return true;
}

// P1 0x0317BE..0x031811, routine
u8 CampaignActor::f_0317BE(u8 d0) {
    byte(0x6CU) = d0;
    const auto a0 = lng(0x78U);
    const auto v = u16(r16(a0 + 0x40U) - word(0x40U));
    if (s16(v) < -8 || s16(v) > 0x28) return byte(0x6CU);
    const auto v_2 = u16(r16(a0 + 0x3CU) - word(0x3CU));
    return u8(s16(!bit(0x13U, 0U) ? v_2 : 0U - v_2) > 0 ? 0U : 8U);
}

// P1 0x031812..0x031867, routine
auto CampaignActor::f_031812() -> R031812 {
    const u32 a1 = !bit(0x8FU, 5U) ? (!bit(0x8FU, 1U) ? 0x31E2CU : 0x31E50U) : 0x31E74U;
    const auto v = u32(r8(lng(0xCU) + 0x89U));
    if (u8(v) == byte(0x89U)) {
        byte(0x89U) = u8(v);
        return {a1, false};
    }
    byte(0x89U) = u8(v);
    const auto d0 = r32(a1 + s16((v & 0xFU) << 2));
    if (d0 == 0U) return {a1, false};
    return {d0, true};
}

// P1 0x031868..0x031881, routine
bool CampaignActor::f_031868() {
    bool carry_2{};
    if (sword(0x7EU) > 0) {
        const auto carry = f_0A5FC0();
        carry_2 = carry;
    } else {
        carry_2 = true;
    }
    return carry_2;
}

// P1 0x031882..0x031891, routine
bool CampaignActor::f_031882() {
    return !f_003462(0U, 0U, 0x31BC0U).carry;
}

// P1 0x031892..0x0318E7, routine
bool CampaignActor::f_031892() {
    if (sword(0x28U) > 0x148 && sword(0x28U) < 0x1B0) return false;
    if (sword(0x3CU) <= 0x30 && !bit(0x8FU, 7U)) {
        byte(0x8FU) |= 0x80U;
        return true;
    }
    if (sword(0x3CU) < 0x110 || !bit(0x8FU, 7U)) return false;
    byte(0x8FU) &= 0x7FU;
    return true;
}

// P1 0x0318E8..0x031915, routine
bool CampaignActor::f_0318E8() {
    if (sword(0x3CU) <= 0x30) {
        byte(0x8FU) |= 0x80U;
        return true;
    }
    if (sword(0x3CU) < 0x110) return false;
    byte(0x8FU) &= 0x7FU;
    return true;
}

// P1 0x031916..0x0319A1, routine
bool CampaignActor::f_031916() {
    const auto a0 = lng(0x78U);
    const auto v = u16(r16(a0 + 0x3CU) - word(0x3CU));
    const auto d0 = u16(s16(v) > -0x100 ? u32(v) : 0xFF00U);
    const auto v_2 = u32(u16((s16(d0) < 0x100 ? d0 : 0x100U) + 0x100U) >> 4);
    const auto v_3 = r8((s16(r16(a0 + 0x40U)) > sword(0x40U) ? 0x31DD8U : 0x31DFAU) + v_2);
    const u8 d0_2 = f_0317BE(!bit(0x13U, 0U) ? v_3 : r8(s16((v_2 & 0xFF00U) | v_3) + 0x31E1CU));
    const u32 v_4 = d0_2 & 0xFU;
    if (u8(v_4) == byte(0x86U)) return true;
    byte(0x86U) = u8(byte(0x86U) + (s8(v_4 - byte(0x86U)) > 0 ? 1U : 0xFFU));
    return false;
}

// P1 0x0319A2..0x031A91, routine
void CampaignActor::f_0319A2() {
    sound(0x1064U);
    const auto v = byte(0x86U);
    byte(0x6CU) = u8((!bit(0x13U, 0U) ? v : r8((v & 0xFU) + 0x31E1CU)) & 0xFU);
    const auto got = spawn(0x30F70U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    const auto v_2 = byte(0x86U);
    w8(a0 + 0x86U, v_2);
    const auto v_3 = u16((v_2 & 0xFU) << 2);
    const auto v_4 = r16(s16(v_3) + 0x31C58U);
    const auto v_5 = r16(s16(v_3) + 0x31C5AU);
    const u16 d1 = !bit(0x13U, 0U) ? v_4 : u16(0U - v_4);
    w8(a0 + 0x87U, d1);
    w8(a0 + 0x88U, v_5);
    u32 a0_3{};
    if (bit(0x8FU, 5U)) {
        const auto got_2 = spawn(0x31100U, 0x1DU);
        const auto a0_2 = u32(got_2.a0);
        const auto carry_2 = got_2.made;
        if (!carry_2) {
            a0_3 = a0_2;
        } else {
            inherit(a0_2, 0U, 0U);
            a0_3 = a0_2;
        }
    } else {
        const auto got_3 = spawn(0x30FCEU, 0x1DU);
        const auto a0_4 = u32(got_3.a0);
        const auto carry_3 = got_3.made;
        if (carry_3) inherit(a0_4, 0U, 0U);
        a0_3 = a0_4;
    }
    w8(a0_3 + 0x86U, byte(0x6CU));
    w16(a0_3 + 0x28U, r16(a0_3 + 0x28U) + d1);
    w16(a0_3 + 0x2CU, r16(a0_3 + 0x2CU) + v_5);
    w8(a0_3 + 0x84U, byte(0x84U));
}

// P1 0x031A92..0x031ABD, animation callback
void CampaignActor::f_031A92() {
    sound(0x1033U);
    emitter(0x31BD0U);
    const auto a0 = u32(emitter(0x31BE2U));
    w16(a0 + 0x64U, 0x1001U);
    w16(a0 + 0x1EU, 0x1001U);
}

// P1 0x031ABE..0x031B01, animation callback
void CampaignActor::f_031ABE() {
    sound(0x1021U);
    emitter(0x31BE2U);
    const auto got = spawn(0x5096U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    w16(a0 + 0x64U, 0x1001U);
    w16(a0 + 0x1EU, 0x1001U);
}

// P1 0x03A006..0x03A019, state
void CampaignActor::f_03A006() {
    f_03BB14();
    byte(0x8AU) = 0xF0U;
    byte(0x89U) = 8U;
    f_03A0B0();
}

// P1 0x03A01A..0x03A02D, state
void CampaignActor::f_03A01A() {
    f_03BB14();
    byte(0x8AU) = 0xF0U;
    byte(0x89U) = 8U;
    byte(0x91U) |= 8U;
    snap_to_floor();
    f_03A07E();
}

// P1 0x03A02E..0x03A041, state
void CampaignActor::f_03A02E() {
    f_03BB14();
    byte(0x8AU) = 0xF0U;
    byte(0x89U) = 8U;
    byte(0x91U) |= 8U;
    f_03A0C0();
}

// P1 0x0436D0..0x0436D7, state
void CampaignActor::f_0436D0() {
    f_0445BE();
    f_0436F0();
}

// P1 0x0436D8..0x0436E5, state
void CampaignActor::f_0436D8() {
    f_0445BE();
    byte(0x89U) |= 8U;
    f_0436F0();
}

// P1 0x0436E6..0x0436EF, state
void CampaignActor::f_0436E6() {
    f_0445BE();
    byte(0x89U) |= 2U;
    f_0436F0();
}

// P1 0x0436F0..0x043825, routine
void CampaignActor::f_0436F0() {
    if (byte(0x82U) != 0U) {
        palette(0x188U, 0U);
    } else {
        palette(0xC0U, 0U);
    }
    flash_palette(0x149U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    stop();
    collide_surface();
    word(0x4EU, u16(difficulty(0xF8D42U)));
    word(0x7EU, u16(difficulty(0xF8DC6U)));
    lng(0x74U, u32(s16(u16(difficulty(0xF8D84U)))) << 8);
    lng(0x50U, 0x44A00U);
    lng(0x6CU, f_003400().a0);
    f_04464C();
    if (bit(0x89U, 3U) || sword(0x40U) <= 0x200) {
        snap_to_floor();
        stand();
        if (f_003704()) {
            f_043882();
            return;
        }
        f_043966();
        return;
    }
    lng(0x34U, 0U - (u32(s16(u16(difficulty(0xF8EE8U)))) << 8));
    lng(0x50U, 0x44A0CU);
    if (bit(0x89U, 0U)) byte(0x13U) |= 0x20U;
    if (bit(0x89U, 1U)) {
        const auto d0 = lng(0x74U);
        lng(0x30U, sword(0x3CU) <= sword(0x7CU) ? d0 : 0U - d0);
    }
    const auto d0_2 = u16(difficulty(0xF8EFAU));
    word(0x7EU, d0_2);
    anim(0x44F28U, 0x100U);
    set(0x43826U);
    f_043826();
}

// P1 0x043826..0x043881, state
void CampaignActor::f_043826() {
    if (bit(0x89U, 1U)) {
        if (f_0448B4()) lng(0x30U, 0U);
    }
    collide_surface();
    f_003094();
    tick();
    if (f_0448AA()) {
        f_044932();
        byte(0x87U) = u8(byte(0x87U) + 1U);
        word(0x7EU, u16(difficulty(0xF8EFAU)));
    }
    if (!bit(0x13U, 6U)) {
        f_044088();
        return;
    }
    set(0x43E4EU);
    f_044088();
}

// P1 0x043882..0x0438A5, state
void CampaignActor::f_043882() {
    lng(0x50U, 0x44A00U);
    stop();
    anim(0x44B64U, 0x100U);
    set(0x438A6U);
    f_0438A6();
}

// P1 0x0438A6..0x0438F5, state
void CampaignActor::f_0438A6() {
    stand();
    if (bit(0x13U, 6U)) {
        lng(0x30U, 0U);
        lng(0x34U, 0U);
    } else {
        if (s32(lng(0x34U)) > -0x20000) lng(0x34U, 0xFFFE0000U);
        fall_surface();
    }
    tick();
    if (f_003704()) {
        f_044078();
        return;
    }
    set(0x43966U);
    f_044078();
}

// P1 0x043914..0x04392D, state
void CampaignActor::f_043914() {
    stand();
    if (!tick()) {
        f_044078();
        return;
    }
    set(0x43882U);
    f_044078();
}

// P1 0x04394C..0x043965, state
void CampaignActor::f_04394C() {
    stand();
    if (!tick()) {
        f_044078();
        return;
    }
    set(0x43882U);
    f_044078();
}

// P1 0x043966..0x0439BB, state
void CampaignActor::f_043966() {
    lng(0x50U, 0x44A00U);
    if (bit(0x14U, 0U)) byte(0x84U) = 0x10U;
    if (bit(0x89U, 1U)) {
        f_043FB0();
        return;
    }
    word(0x80U, 0U);
    stop();
    const auto d0 = lng(0x74U);
    lng(0x60U, bit(0x13U, 0U) ? d0 : 0U - d0);
    anim(0x44B64U, 0x100U);
    set(0x439BCU);
    f_0439BC();
}

// P1 0x0439BC..0x043A57, state
void CampaignActor::f_0439BC() {
    stand();
    tick();
    f_04466A();
    f_044684();
    if (sword(0x3CU) > 0x110) set(0x43C42U);
    if (byte(0x84U) != 0U) {
        byte(0x84U) = u8(byte(0x84U) - 1U);
    } else {
        if (f_044712()) set(0x43A9CU);
    }
    if (f_04472A()) set(0x43B84U);
    if (f_0447DE()) set(0x43C52U);
    if (f_04481A()) set(0x43C22U);
    if (sword(0x3CU) < 0x30) set(0x43C42U);
    if (f_0448DE()) set(0x43A58U);
    if (!f_044860()) {
        f_044078();
        return;
    }
    set(0x43E96U);
    f_044078();
}

// P1 0x043A58..0x043A7B, state
void CampaignActor::f_043A58() {
    lng(0x50U, 0x44A00U);
    anim(0x44D56U, 0x100U);
    byte(0x85U) = 6U;
    set(0x43A7CU);
    f_043A7C();
}

// P1 0x043A7C..0x043A9B, state
void CampaignActor::f_043A7C() {
    stand();
    if (!tick()) {
        f_044078();
        return;
    }
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    set(0x43966U);
    f_044078();
}

// P1 0x043A9C..0x043AD7, state
void CampaignActor::f_043A9C() {
    lng(0x50U, 0x44A00U);
    word(0x80U, word(0x80U) << 1);
    const auto d0 = lng(0x74U);
    lng(0x60U, bit(0x13U, 0U) ? d0 : 0U - d0);
    anim(0x44C0AU, 0x100U);
    set(0x43AD8U);
    f_043AD8();
}

// P1 0x043AD8..0x043B51, state
void CampaignActor::f_043AD8() {
    slide_surface();
    tick();
    f_044684();
    if (f_0446DE()) set(0x43966U);
    word(0x80U, word(0x80U) - 1U);
    if (sword(0x80U) >= 0) {
        f_044078();
        return;
    }
    word(0x80U, 0U);
    if (f_044778()) set(0x43966U);
    if (f_0447DE()) set(0x43C52U);
    if (f_04481A()) set(0x43C22U);
    if (f_0448DE()) set(0x43A58U);
    if (!f_044860()) {
        f_044078();
        return;
    }
    set(0x43E96U);
    f_044078();
}

// P1 0x043B52..0x043B83, state
void CampaignActor::f_043B52() {
    lng(0x50U, 0x44A00U);
    if (bit(0x89U, 1U)) {
        f_043FB0();
        return;
    }
    const auto d0 = lng(0x74U);
    lng(0x60U, !bit(0x13U, 0U) ? d0 : 0U - d0);
    if (f_0446DE()) {
        f_043A9C();
        return;
    }
    lng(0x50U, 0x44A00U);
    anim(0x44CB0U, 0x100U);
    set(0x43BC4U);
    f_043BC4();
}

// P1 0x043B84..0x043BC3, state
void CampaignActor::f_043B84() {
    if ((u8(rng()) & 1U) != 0U) {
        byte(0x89U) &= 0x7FU;
        byte(0x89U) |= 0x40U;
        lng(0x50U, 0x44A00U);
        anim(0x44E9AU, 0x100U);
        set(0x43C7CU);
        f_043C7C();
        return;
    }
    const auto d0 = lng(0x74U);
    lng(0x60U, !bit(0x13U, 0U) ? d0 : 0U - d0);
    lng(0x50U, 0x44A00U);
    anim(0x44CB0U, 0x100U);
    set(0x43BC4U);
    f_043BC4();
}

// P1 0x043BC4..0x043C21, state
void CampaignActor::f_043BC4() {
    slide_surface();
    tick();
    f_044684();
    if (f_0446DE()) set(0x43966U);
    word(0x80U, word(0x80U) - 1U);
    if (sword(0x80U) >= 0) {
        f_044078();
        return;
    }
    word(0x80U, 0U);
    if (f_044798()) set(0x43966U);
    if (f_0448DE()) set(0x43A58U);
    if (!f_044860()) {
        f_044078();
        return;
    }
    set(0x43E96U);
    f_044078();
}

// P1 0x043C22..0x043C31, state
void CampaignActor::f_043C22() {
    byte(0x89U) &= 0x7FU;
    byte(0x89U) &= 0xBFU;
    lng(0x50U, 0x44A00U);
    anim(0x44E9AU, 0x100U);
    set(0x43C7CU);
    f_043C7C();
}

// P1 0x043C42..0x043C51, state
void CampaignActor::f_043C42() {
    byte(0x89U) |= 0x80U;
    byte(0x89U) |= 0x40U;
    lng(0x50U, 0x44A00U);
    anim(0x44E9AU, 0x100U);
    set(0x43C7CU);
    f_043C7C();
}

// P1 0x043C52..0x043C7B, state
void CampaignActor::f_043C52() {
    byte(0x89U) |= 0x80U;
    byte(0x89U) &= 0xBFU;
    lng(0x50U, 0x44A00U);
    anim(0x44E9AU, 0x100U);
    set(0x43C7CU);
    f_043C7C();
}

// P1 0x043C7C..0x043C95, state
void CampaignActor::f_043C7C() {
    stand();
    if (!tick()) {
        f_044078();
        return;
    }
    set(0x43C96U);
    f_044078();
}

// P1 0x043C96..0x043DFD, state
void CampaignActor::f_043C96() {
    const auto d0 = u8(rng());
    if (bit(0x89U, 6U)) {
        if (bit(0x89U, 7U)) {
            lng(0x34U, 0x66666U);
            lng(0x70U, 0xFFFF92C6U);
            if (bit(0x13U, 0U)) {
                lng(0x30U, 0x66666U);
                f_043DFE();
                return;
            }
            lng(0x30U, 0xFFF9999AU);
            f_043DFE();
            return;
        }
        lng(0x34U, 0x66666U);
        lng(0x70U, 0xFFFF5C29U);
        if (bit(0x13U, 0U)) {
            lng(0x30U, 0xFFFD999AU);
            f_043DFE();
            return;
        }
        lng(0x30U, 0x26666U);
        f_043DFE();
        return;
    }
    if (!bit(0x89U, 7U)) {
        byte(0x13U) &= 0xDFU;
        if ((d0 & 1U) != 0U) {
            lng(0x34U, 0x8CCCCU);
            lng(0x70U, 0xFFFF8F5DU);
            if (bit(0x13U, 0U)) {
                lng(0x30U, 0x13333U);
            } else {
                lng(0x30U, 0xFFFECCCDU);
            }
        } else {
            lng(0x34U, 0x99999U);
            lng(0x70U, 0xFFFF851FU);
            if (bit(0x13U, 0U)) {
                lng(0x30U, 0xCCCCU);
            } else {
                lng(0x30U, 0xFFFF3334U);
            }
        }
        f_043DFE();
        return;
    }
    byte(0x13U) |= 0x20U;
    if ((d0 & 1U) == 0U) {
        lng(0x34U, 0x44444U);
        lng(0x70U, 0xFFFF6E5EU);
        if (bit(0x13U, 0U)) {
            lng(0x30U, 0x11111U);
        } else {
            lng(0x30U, 0xFFFEEEEFU);
        }
        f_043DFE();
        return;
    }
    lng(0x34U, 0x66666U);
    lng(0x70U, 0xFFFEB852U);
    if (bit(0x13U, 0U)) {
        lng(0x30U, 0U);
        f_043DFE();
        return;
    }
    lng(0x30U, 0U);
    f_043DFE();
}

// P1 0x043DFE..0x043E2F, state
void CampaignActor::f_043DFE() {
    if (s32(lng(0x70U)) >= 0) lng(0x70U, 0xFFFFB000U);
    anim(0x44F28U, 0x100U);
    lng(0x50U, 0x44A0CU);
    set(0x43E30U);
    f_043E30();
}

// P1 0x043E30..0x043E4D, state
void CampaignActor::f_043E30() {
    f_04460C();
    tick();
    if (!bit(0x13U, 6U)) {
        f_044088();
        return;
    }
    set(0x43E4EU);
    f_044088();
}

// P1 0x043E4E..0x043E7B, state
void CampaignActor::f_043E4E() {
    lng(0x70U, 0U);
    stop();
    byte(0x13U) &= 0xDFU;
    lng(0x50U, 0x44A00U);
    anim(0x4500CU, 0x100U);
    set(0x43E7CU);
    f_043E7C();
}

// P1 0x043E7C..0x043E95, state
void CampaignActor::f_043E7C() {
    stand();
    if (!tick()) {
        f_044078();
        return;
    }
    set(0x43966U);
    f_044078();
}

// P1 0x043E96..0x043EC7, state
void CampaignActor::f_043E96() {
    byte(0x87U) = 0U;
    lng(0x50U, 0x44A00U);
    byte(0x86U) = u8(difficulty(0xF8E08U));
    anim(0x44DB2U, 0x100U);
    set(0x43EC8U);
    f_043EC8();
}

// P1 0x043EC8..0x043EE1, state
void CampaignActor::f_043EC8() {
    stand();
    if (!tick()) {
        f_044078();
        return;
    }
    set(0x43EE2U);
    f_044078();
}

// P1 0x043EE2..0x043F15, state
void CampaignActor::f_043EE2() {
    byte(0x86U) = u8(byte(0x86U) - 1U);
    sound(0x10D1U);
    word(0x7EU, u16(difficulty(0xF8E1AU)));
    anim(0x44E40U, 0x100U);
    set(0x43F16U);
    f_043F16();
}

// P1 0x043F16..0x043F51, state
void CampaignActor::f_043F16() {
    stand();
    if (!tick()) {
        f_044078();
        return;
    }
    if (s8(byte(0x86U)) <= 0) {
        set(0x43F52U);
        f_044078();
        return;
    }
    byte(0x87U) = u8(byte(0x87U) + 1U);
    if (sword(0x7EU) <= 0) set(0x43EE2U);
    f_044078();
}

// P1 0x043F52..0x043F95, state
void CampaignActor::f_043F52() {
    word(0x80U, (u8(rng()) & 0x1CU) + 8U);
    f_04464C();
    lng(0x6CU, f_003400().a0);
    word(0x7EU, u16(difficulty(0xF8DC6U)));
    anim(0x44E8EU, 0x100U);
    set(0x43F96U);
    f_043F96();
}

// P1 0x043F96..0x043FAF, state
void CampaignActor::f_043F96() {
    stand();
    if (!tick()) {
        f_044078();
        return;
    }
    set(0x43B52U);
    f_044078();
}

// P1 0x043FB0..0x043FD7, state
void CampaignActor::f_043FB0() {
    lng(0x50U, 0x44A00U);
    if (bit(0x89U, 2U)) {
        anim(0x44B64U, 0x100U);
        set(0x43FD8U);
        f_043FD8();
        return;
    }
    lng(0x50U, 0x44A00U);
    if (sword(0x3CU) <= sword(0x7CU)) {
        if (!bit(0x13U, 0U)) {
            f_043A58();
            return;
        }
    } else if (bit(0x13U, 0U)) {
        f_043A58();
        return;
    }
    const auto d0 = lng(0x74U);
    lng(0x60U, bit(0x13U, 0U) ? d0 : 0U - d0);
    anim(0x44C0AU, 0x100U);
    set(0x4405AU);
    f_04405A();
}

// P1 0x043FD8..0x044003, state
void CampaignActor::f_043FD8() {
    stand();
    tick();
    if (f_0448DE()) set(0x43A58U);
    if (!f_0448A8()) {
        f_044078();
        return;
    }
    set(0x43E96U);
    f_044078();
}

// P1 0x04405A..0x044077, state
void CampaignActor::f_04405A() {
    slide_surface();
    tick();
    if (!f_0448B4()) {
        f_044078();
        return;
    }
    set(0x43FB0U);
    f_044078();
}

// P1 0x044078..0x044087, routine
void CampaignActor::f_044078() {
    if (bit(0x13U, 6U)) {
        f_044088();
        return;
    }
    set(0x43DFEU);
    f_044088();
}

// P1 0x044088..0x0440ED, routine
void CampaignActor::f_044088() {
    const auto v = u32(byte(0x85U));
    byte(0x85U) = u8(v - 1U);
    if (u8(v) < 1U) byte(0x85U) = 0U;
    word(0x7EU, word(0x7EU) - 1U);
    if (sword(0x7EU) < 0) word(0x7EU, 0U);
    const auto carry = hurt();
    if (carry && !bit(0x14U, 7U)) byte(0x58U) = 0U;
    if (!bit(0x14U, 7U)) {
        f_0440EE();
        return;
    }
    set(0x44114U);
    if (f_003658()) set(0x4415EU);
    if (bit(0x13U, 6U)) {
        f_0440EE();
        return;
    }
    set(0x44168U);
    f_0440EE();
}

// P1 0x0440EE..0x044113, routine
void CampaignActor::f_0440EE() {
    if (sword(0x3CU) < -0x60) set(0x441DCU);
    if (!offscreen(0x44A34U)) return;
    set(0x441DCU);
}

// P1 0x044114..0x044145, state
void CampaignActor::f_044114() {
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    sound(0x1142U);
    stop();
    anim(0x4509AU, 0x100U);
    set(0x44146U);
    f_044146();
}

// P1 0x044146..0x04415D, state
void CampaignActor::f_044146() {
    stand();
    if (!tick()) {
        f_0440EE();
        return;
    }
    set(0x441DCU);
    f_0440EE();
}

// P1 0x04415E..0x044167, state
void CampaignActor::f_04415E() {
    if (s8(u8(rng())) < 0) {
        f_044114();
        return;
    }
    f_044168();
}

// P1 0x044168..0x0441C1, state
void CampaignActor::f_044168() {
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    sound(0x1142U);
    stop();
    if (byte(0x82U) != 0U) {
        palette(0x18BU, 0U);
    } else {
        palette(0xC3U, 0U);
    }
    anim(0x4524AU, 0x100U);
    set(0x441C2U);
    f_0441C2();
}

// P1 0x0441C2..0x0441DB, state
void CampaignActor::f_0441C2() {
    stand();
    if (!tick()) {
        f_0440EE();
        return;
    }
    set(0x441DCU);
    f_0440EE();
}

// P1 0x0441DC..0x0441E1, state
void CampaignActor::f_0441DC() {
    leave();
}

// P1 0x0441E4..0x0441E9, state
void CampaignActor::f_0441E4() {
    leave_with_children();
}

// P1 0x0441EC..0x0441F3, state
void CampaignActor::f_0441EC() {
    f_04420A(0x44A4CU);
}

// P1 0x0441F4..0x044209, state
void CampaignActor::f_0441F4() {
    if (bit(0x13U, 0U)) {
        f_04420A(0x44A5CU);
        return;
    }
    f_04420A(0x44A54U);
}

// P1 0x04420A..0x0442A5, routine
void CampaignActor::f_04420A(u32 a0) {
    byte(0x88U) = r8(a0 + (byte(0x87U) & 7U));
    word(0x4EU, u16(difficulty(0xF8E2CU)));
    word(0x74U, u16(difficulty(0xF8E3EU)));
    lng(0x50U, 0x44A18U);
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    byte(0x13U) |= 0x20U;
    if (byte(0x83U) != 0U) {
        palette(0x189U, 0U);
    } else {
        palette(0xC1U, 0U);
    }
    anim(0x45324U, 0x100U);
    const auto d0 = u16(difficulty(0xF8E50U));
    word(0x7EU, d0);
    f_04461C();
    set(0x442A6U);
    f_0442A6();
}

// P1 0x0442A6..0x0442C5, state
void CampaignActor::f_0442A6() {
    collide_surface();
    tick();
    word(0x7EU, word(0x7EU) - 1U);
    if (sword(0x7EU) > 0) {
        f_0442C6();
        return;
    }
    set(0x4431EU);
    f_0442C6();
}

// P1 0x0442C6..0x044307, routine
void CampaignActor::f_0442C6() {
    if (f_003400().carry) set(0x443C6U);
    if (u16(u32(strike(0x44A24U).hit_class)) != 0U) set(0x443FAU);
    hurt();
    byte(0x58U) = 0U;
    if (!bit(0x14U, 7U)) {
        f_044308();
        return;
    }
    set(0x443FAU);
    f_044308();
}

// P1 0x044308..0x04431D, routine
void CampaignActor::f_044308() {
    if (!offscreen(0x44A3CU)) return;
    set(0x441E4U);
}

// P1 0x04431E..0x044343, state
void CampaignActor::f_04431E() {
    word(0x74U, u16(difficulty(0xF8E62U)));
    word(0x7EU, u16(difficulty(0xF8EA6U)));
    set(0x44344U);
    f_044344();
}

// P1 0x044344..0x0443C5, state
void CampaignActor::f_044344() {
    collide_surface();
    tick();
    word(0x7EU, word(0x7EU) - 1U);
    if (sword(0x7EU) <= 0) set(0x443C6U);
    byte(0x86U) = u8(byte(0x86U) - 1U);
    if (s8(byte(0x86U)) > 0) {
        f_0442C6();
        return;
    }
    byte(0x86U) = u8(difficulty(0xF8E94U));
    const u32 a0 = f_003400().a0;
    const auto d0 = u8(heading(u16(r16(a0 + 0x3CU) - word(0x3CU)), u16(r16(a0 + 0x40U) + 0x14U - word(0x40U))));
    const auto v = u32(byte(0x88U));
    if (d0 == u8(v)) {
        f_0442C6();
        return;
    }
    byte(0x88U) = u8(byte(0x88U) + (s8(d0) >= s8(v) ? 4U : 0xFCU));
    f_04461C();
    f_0442C6();
}

// P1 0x0443C6..0x0443DF, state
void CampaignActor::f_0443C6() {
    lng(0x50U, 0U);
    anim(0x45488U, 0x100U);
    set(0x443E0U);
    f_0443E0();
}

// P1 0x0443E0..0x0443F9, state
void CampaignActor::f_0443E0() {
    collide_surface();
    if (!tick()) {
        f_044308();
        return;
    }
    set(0x441E4U);
    f_044308();
}

// P1 0x0443FA..0x044437, state
void CampaignActor::f_0443FA() {
    if (byte(0x83U) != 0U) {
        palette(0x18AU, 0U);
    } else {
        palette(0xC2U, 0U);
    }
    anim(0x45516U, 0x100U);
    set(0x44438U);
    f_044438();
}

// P1 0x044438..0x044451, state
void CampaignActor::f_044438() {
    refresh();
    if (!tick()) {
        f_044308();
        return;
    }
    set(0x441E4U);
    f_044308();
}

// P1 0x044452..0x044481, state
void CampaignActor::f_044452() {
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    palette(0xC0U, 0U);
    anim(0x44FCEU, 0x100U);
    set(0x44482U);
    f_044482();
}

// P1 0x044482..0x04449B, state
void CampaignActor::f_044482() {
    refresh();
    if (!tick()) {
        f_044308();
        return;
    }
    set(0x441E4U);
    f_044308();
}

// P1 0x04449C..0x044525, state
void CampaignActor::f_04449C() {
    const auto d0 = u8(rng());
    const auto a1 = r32(s16((d0 & 3U) << 2) + 0x44A64U);
    const auto d1 = u16((byte(0x87U) & 7U) * 0xCU);
    lng(0x34U, r32(a1 + s16(d1)));
    lng(0x70U, r32(a1 + 4U + s16(d1)));
    const auto d0_2 = r32(a1 + 8U + s16(d1));
    lng(0x30U, bit(0x13U, 0U) ? d0_2 : 0U - d0_2);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    byte(0x13U) |= 0x20U;
    palette(0xC3U, 0U);
    anim(0x455A4U, 0x100U);
    if ((u8(rng()) & 1U) == 0U) {
        set(0x44526U);
        f_044526();
        return;
    }
    word(0x26U, 0x80U);
    set(0x44526U);
    f_044526();
}

// P1 0x044526..0x04454D, state
void CampaignActor::f_044526() {
    f_04460C();
    tick();
    if (!bit(0x13U, 6U)) {
        f_04454E();
        return;
    }
    set(0x44564U);
    if (byte(0x86U) != 0U) {
        f_04454E();
        return;
    }
    set(0x441E4U);
    f_04454E();
}

// P1 0x04454E..0x044563, routine
void CampaignActor::f_04454E() {
    if (!offscreen(0x44A44U)) return;
    set(0x441E4U);
}

// P1 0x044564..0x044597, state
void CampaignActor::f_044564() {
    const auto d0 = u8(rng());
    const u32 d0_2 = d0 & 0xFU;
    lng(0x30U, (((d0_2 & 1U) == 0U ? d0_2 : 0U - d0_2) << 4) << 8);
    anim(0x4560EU, 0x100U);
    set(0x44598U);
    f_044598();
}

// P1 0x044598..0x0445BD, state
void CampaignActor::f_044598() {
    collide_surface();
    if (!bit(0x13U, 6U)) lng(0x30U, 0U);
    if (!tick()) {
        f_04454E();
        return;
    }
    set(0x441E4U);
    f_04454E();
}

// P1 0x0445BE..0x04460B, routine
void CampaignActor::f_0445BE() {
    if (word(0x6CU) != 0U) byte(0x89U) |= 1U;
    const auto v = word(0x6EU);
    u16 d0{};
    if (word(0x70U) == 0U) {
        d0 = v;
    } else {
        const u16 d0_2 = f_003084(v, 0U).d0;
        d0 = d0_2;
    }
    word(0x7CU, d0);
    byte(0x82U) = u8(word(0x72U));
    byte(0x83U) = u8(word(0x74U));
    word(0x6CU, 0U);
    word(0x6EU, 0U);
    word(0x70U, 0U);
    word(0x72U, 0U);
    word(0x74U, 0U);
}

// P1 0x04460C..0x04461B, routine
void CampaignActor::f_04460C() {
    collide_surface();
    lng(0x34U, lng(0x34U) + lng(0x70U));
}

// P1 0x04461C..0x04464B, routine
void CampaignActor::f_04461C() {
    const auto v = u16(byte(0x88U));
    const auto v_2 = u16(v + v);
    const auto v_3 = r16(s16(v_2) + 0x2E0086U);
    const auto v_4 = word(0x74U);
    lng(0x30U, u32(s16(r16(s16(v_2) + 0x2E0106U)) * s16(v_4)));
    lng(0x34U, u32(s16(v_3) * s16(v_4)));
}

// P1 0x04464C..0x044669, routine
void CampaignActor::f_04464C() {
    lng(0x78U, s16(u16(difficulty(0xF8F0CU)) << 3) + 0xF8F56U);
}

// P1 0x04466A..0x044683, routine
u32 CampaignActor::f_04466A() {
    const auto a0 = lng(0x6CU);
    const auto carry = f_0032BC(a0).carry;
    u32 a0_2{};
    if (carry) {
        a0_2 = a0;
    } else {
        const u32 a0_3 = f_003400().a0;
        lng(0x6CU, a0_3);
        a0_2 = a0_3;
    }
    return a0_2;
}

// P1 0x044684..0x0446CD, routine
void CampaignActor::f_044684() {
    const auto a0 = lng(0x6CU);
    if (f_0032BC(a0).carry) {
        if (f_0033A2(0U, 0U, a0, lng(0x78U)).carry) {
            byte(0x89U) &= 0xDFU;
            if (!f_0033CC(0U, 0U, lng(0x6CU), lng(0x78U)).carry) {
                byte(0x89U) |= 0x10U;
                return;
            }
            byte(0x89U) &= 0xEFU;
            return;
        }
    }
    byte(0x89U) |= 0x20U;
    byte(0x89U) |= 0x10U;
}

// P1 0x0446CE..0x0446DD, routine
bool CampaignActor::f_0446CE() {
    return !ledge_ahead(word(0x60U));
}

// P1 0x0446DE..0x044711, routine
bool CampaignActor::f_0446DE() {
    const auto v = u32(word(0x60U));
    if (u16(v) == 0U) return false;
    const auto v_2 = word(0x3CU);
    if (s16(v) < 0) {
        if (s16(v_2) < 0x30) return true;
        return false;
    }
    if (s16(v_2) > 0x110) return true;
    return false;
}

// P1 0x044712..0x044729, routine
bool CampaignActor::f_044712() {
    return bit(0x89U, 4U) ? false : true;
}

// P1 0x04472A..0x044777, routine
bool CampaignActor::f_04472A() {
    lng(0x60U, 0U - lng(0x60U));
    if (f_0446DE()) {
        lng(0x60U, 0U - lng(0x60U));
        return false;
    }
    lng(0x60U, 0U - lng(0x60U));
    const auto v = u16(word(0x3CU) - peek16(lng(0x6CU) + 0x3CU));
    if (!bit(0x89U, 5U) || s16(s16(v) >= 0 ? v : 0U - v) >= 0x28) return false;
    return true;
}

// P1 0x044778..0x044797, routine
bool CampaignActor::f_044778() {
    if (bit(0x89U, 4U) || bit(0x14U, 0U)) return true;
    return false;
}

// P1 0x044798..0x0447DD, routine
bool CampaignActor::f_044798() {
    if (!bit(0x89U, 4U) || bit(0x14U, 0U)) return true;
    const auto carry = f_0446DE();
    const auto v = u16(word(0x3CU) - peek16(lng(0x6CU) + 0x3CU));
    if (carry || s16(s16(v) >= 0 ? v : 0U - v) > 0x38) return true;
    return false;
}

// P1 0x0447DE..0x044819, routine
bool CampaignActor::f_0447DE() {
    if (bit(0x89U, 4U)) {
        if (bit(0x89U, 5U) || s16(r16(lng(0x6CU) + 0x40U)) >= sword(0x40U)) return false;
        return true;
    }
    if (f_0446CE()) return true;
    return false;
}

// P1 0x04481A..0x04485F, routine
bool CampaignActor::f_04481A() {
    if (!bit(0x89U, 4U)) {
        if (f_0446CE()) return true;
        return false;
    }
    const auto a0 = lng(0x6CU);
    if (bit(0x89U, 5U) || s16(r16(a0 + 0x40U)) <= sword(0x40U)) return false;
    if (!f_0032A0(a0)) return true;
    return false;
}

// P1 0x044860..0x044869, routine
bool CampaignActor::f_044860() {
    if (!bit(0x89U, 5U)) return false;
    return f_04486A();
}

// P1 0x04486A..0x0448A7, routine
bool CampaignActor::f_04486A() {
    const auto v = word(0x3CU);
    if (sword(0x7EU) > 0 || s16(v) < 0x18 || s16(v) > 0x128 || sword(0x40U) > 0x1E0) return false;
    if (f_003400().carry) return false;
    return true;
}

// P1 0x0448A8..0x0448A9, routine
bool CampaignActor::f_0448A8() {
    return f_04486A();
}

// P1 0x0448AA..0x0448B3, routine
bool CampaignActor::f_0448AA() {
    if (sword(0x40U) > 0x1E0) return false;
    return f_04486A();
}

// P1 0x0448B4..0x0448DD, routine
bool CampaignActor::f_0448B4() {
    const auto v = u16(word(0x3CU) - word(0x7CU));
    if (s16(s16(v) >= 0 ? v : 0U - v) > 8) return false;
    byte(0x89U) |= 4U;
    return true;
}

// P1 0x0448DE..0x0448FD, routine
bool CampaignActor::f_0448DE() {
    if (s8(byte(0x85U)) > 0) return false;
    byte(0x85U) = 0U;
    const u32 a0 = f_04466A();
    return f_0034F0(a0);
}

// P1 0x0448FE..0x044931, animation callback
void CampaignActor::f_0448FE() {
    const auto got = spawn(0x441F4U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0xFFD4U, 0x11U);
    w8(a0 + 0x87U, byte(0x87U));
    w8(a0 + 0x83U, byte(0x83U));
}

// P1 0x044932..0x044987, routine
void CampaignActor::f_044932() {
    const auto got = spawn(0x44452U, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    const auto got_2 = spawn(0x441ECU, 0x1DU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (carry_2) inherit(a0_2, 0xFFFDU, 0x10U);
    w8(a0_2 + 0x87U, byte(0x87U));
    w8(a0_2 + 0x83U, byte(0x83U));
}

// P1 0x044988..0x0449FF, animation callback
void CampaignActor::f_044988() {
    const auto d0 = u16(random(6U));
    const auto got = spawn(0x4449CU, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    auto d0_2 = u16(d0 + 1U);
    u32 a0_2 = a0;
    while (ok) {
        w8(a0_2 + 0x87U, d0_2 - 1U);
        if (((d0_2 - 1U) & 1U) != 0U) w8(a0_2 + 0x86U, 1U);
        if (s16(d0_2 - 1U) <= 0) break;
        const auto got_2 = spawn(0x4449CU, 0x2CU);
        const auto a0_3 = u32(got_2.a0);
        const auto carry_2 = got_2.made;
        if (carry_2) inherit(a0_3, 0U, 0U);
        d0_2 = u16(d0_2 - 1U);
        a0_2 = a0_3;
    }
}

// P1 0x0578EA..0x0578FD, state
void CampaignActor::f_0578EA() {
    const auto a0 = u32(spawn(0x579BCU, 0x1DU).a0);
    f_05792A(a0);
}

// P1 0x0578FE..0x057911, state
void CampaignActor::f_0578FE() {
    const auto a0 = u32(spawn(0x579CEU, 0x1DU).a0);
    f_05792A(a0);
}

// P1 0x057912..0x057929, state
void CampaignActor::f_057912() {
    const auto a0 = u32(spawn(0x579E0U, 0x1DU).a0);
    w16(a0 + 0x72U, word(0x72U));
    f_05792A(a0);
}

// P1 0x05792A..0x05795F, routine
void CampaignActor::f_05792A(u32 a0) {
    w32(a0 + 0x38U, 0x10E76AU);
    word(0x64U, 0U);
    word(0x1EU, 0U);
    lng(0x30U, 0U);
    lng(0x34U, 0x10000U);
    byte(0x13U) &= 0xFEU;
    word(0x6CU, 0x340U);
    word(0x70U, 0U);
    set(0x57960U);
    f_057960();
}

// P1 0x057960..0x0579BB, state
void CampaignActor::f_057960() {
    f_057A9C();
    const auto v = u32(r16(sword(0x70U) + 0x57AD4U));
    const auto v_2 = u32(word(0x2CU));
    if (u16(v) != u16(v_2)) {
        if (s16(v) <= s16(v_2)) {
            lng(0x34U, 0xFFFF0000U);
        } else {
            lng(0x34U, 0x10000U);
        }
    } else {
        lng(0x34U, 0U);
    }
    advance();
    if (r16(0x10E7A0U) < word(0x6CU)) return;
    leave();
}

// P1 0x0579BC..0x0579CD, state
void CampaignActor::f_0579BC() {
    palette(0x4CBU, 0U);
    f_0579EE();
}

// P1 0x0579CE..0x0579DF, state
void CampaignActor::f_0579CE() {
    palette(0x4CCU, 0U);
    f_0579EE();
}

// P1 0x0579E0..0x0579ED, state
void CampaignActor::f_0579E0() {
    palette(0x4CDU, 0U);
    f_0579EE();
}

// P1 0x0579EE..0x057A25, routine
void CampaignActor::f_0579EE() {
    word(0x6CU, r16(lng(0xCU) + 0x6CU));
    anim(0x57AFAU, 0x100U);
    word(0x64U, 0U);
    word(0x1EU, 0U);
    byte(0x13U) &= 0xFEU;
    word(0x74U, 0U);
    set(0x57A26U);
    f_057A26();
}

// P1 0x057A26..0x057A9B, state
void CampaignActor::f_057A26() {
    const auto v = u16(word(0x74U) + 1U);
    u16 d2{};
    if (s16(r16(sword(0x72U) + 0x57ADAU)) > s16(v)) {
        d2 = v;
    } else {
        word(0x72U, (word(0x72U) + 4U) & 0x1CU);
        d2 = u16(0U);
    }
    word(0x74U, d2);
    f_003076(u16(0U), r16(sword(0x72U) + 0x57ADCU));
    refresh();
    terrain_slot(0x57B60U);
    tick();
    if (r16(0x10E7A0U) < word(0x6CU)) return;
    leave();
}

// P1 0x057A9C..0x057AD3, routine
void CampaignActor::f_057A9C() {
    word(0x70U, 0U);
    if (f_0037D2(u8(0U), 0x57B74U)) word(0x70U, word(0x70U) + 2U);
    if (!f_0037D2(u8(1U), 0x57B74U)) return;
    word(0x70U, word(0x70U) + 2U);
}

// P1 0x057B7C..0x057BBB, state
void CampaignActor::f_057B7C() {
    palette(0x509U, 0U);
    anim(0x57B0AU, 0x100U);
    word(0x64U, 0U);
    word(0x1EU, 0U);
    byte(0x13U) &= 0xFEU;
    word(0x6CU, 0x340U);
    byte(0x13U) |= 4U;
    set(0x57504U);
    f_057504();
}

// P1 0x057BBC..0x057BE5, stage hook
void CampaignActor::f_057BBC() {
    const auto a0 = u32(spawn(0x57BE6U, 0x1DU).a0);
    w32(a0 + 0x28U, 0x1B00000U);
    w32(a0 + 0x2CU, 0x600000U);
    w32(a0 + 0x38U, 0x10E76AU);
}

// P1 0x057BE6..0x057C0B, state
void CampaignActor::f_057BE6() {
    anim(0x57C46U, 0x100U);
    word(0x4EU, u16(difficulty(0xF9B0EU)));
    set(0x57C0CU);
    f_057C0C();
}

// P1 0x057C0C..0x057C19, state
void CampaignActor::f_057C0C() {
    refresh();
    tick();
}

// P1 0x057E8E..0x057EC3, routine
void CampaignActor::f_057E8E() {
    sound(0x1021U);
    layer_rect(0x10C538U, 0x57CD4U, 0U, 0U, 0xAU, 0xDU, 8U, 0x10U);
}

// P1 0x057EC4..0x057EF9, routine
void CampaignActor::f_057EC4() {
    sound(0x1021U);
    layer_rect(0x10C538U, 0x57CD4U, 0U, 0U, 0xAU, 0xDU, 0x17U, 0x10U);
}

// P1 0x057EFA..0x057F47, routine
void CampaignActor::f_057EFA() {
    sound(0x102DU);
    f_05E4C6(u16(0U), u16(0U), r16(0xE8020U), u16(0U), u8(0U), u16(0U));
    layer_rect(0x10C538U, 0x57CD4U, 0xDU, 0U, 3U, 3U, 5U, 0xDU);
}

// P1 0x057F48..0x057F7D, routine
void CampaignActor::f_057F48() {
    sound(0x1021U);
    layer_rect(0x10C538U, 0x57CD4U, 0xCU, 4U, 8U, 6U, 0x36U, 0xBU);
}

// P1 0x057F7E..0x057FCD, routine
void CampaignActor::f_057F7E() {
    sound(0x102DU);
    f_05E4C6(u16(0U), u16(0U), r16(0xE8022U), u16(0U), u8(0U), u16(0U));
    layer_rect(0x10C538U, 0x57CD4U, 0xDU, 0xCU, 3U, 3U, 0x5EU, 0xDU);
}

// P1 0x057FCE..0x05801D, routine
void CampaignActor::f_057FCE() {
    sound(0x102DU);
    f_05E4C6(u16(0U), u16(0U), r16(0xE8024U), u16(0U), u8(0U), u16(0U));
    layer_rect(0x10C538U, 0x57CD4U, 0xDU, 0x10U, 3U, 3U, 0x6CU, 0xDU);
}

// P1 0x05801E..0x05815F, stage hook
void CampaignActor::f_05801E() {
    const auto a0 = u32(spawn(0x58160U, 0x1DU).a0);
    w32(a0 + 0x28U, 0xE00000U);
    w32(a0 + 0x2CU, 0x600000U);
    w32(a0 + 0x38U, 0x10E76AU);
    const auto a0_2 = u32(spawn(0x581B0U, 0x1DU).a0);
    w32(a0_2 + 0x28U, 0x1D00000U);
    w32(a0_2 + 0x2CU, 0x600000U);
    w32(a0_2 + 0x38U, 0x10E76AU);
    const auto a0_3 = u32(spawn(0x58200U, 0x1DU).a0);
    w32(a0_3 + 0x28U, 0x700000U);
    w32(a0_3 + 0x2CU, 0xC80000U);
    w32(a0_3 + 0x38U, 0x10E76AU);
    const auto a0_4 = u32(spawn(0x5828AU, 0x1DU).a0);
    w32(a0_4 + 0x28U, 0x3B00000U);
    w32(a0_4 + 0x2CU, 0x800000U);
    w32(a0_4 + 0x38U, 0x10E76AU);
    const auto a0_5 = u32(spawn(0x582F4U, 0x1DU).a0);
    w32(a0_5 + 0x28U, 0x6000000U);
    w32(a0_5 + 0x2CU, 0xC80000U);
    w32(a0_5 + 0x38U, 0x10E76AU);
    const auto a0_6 = u32(spawn(0x5837EU, 0x1DU).a0);
    w32(a0_6 + 0x28U, 0x6E00000U);
    w32(a0_6 + 0x2CU, 0xC80000U);
    w32(a0_6 + 0x38U, 0x10E76AU);
    const auto a0_7 = u32(spawn(0x58408U, 0x1DU).a0);
    w32(a0_7 + 0x28U, 0x4B80000U);
    w32(a0_7 + 0x2CU, 0x1180000U);
    w32(a0_7 + 0x38U, 0x10E76AU);
    const auto a0_8 = u32(spawn(0x5845AU, 0x1DU).a0);
    w32(a0_8 + 0x28U, 0x5380000U);
    w32(a0_8 + 0x2CU, 0xFF0000U);
    w32(a0_8 + 0x38U, 0x10E76AU);
}

// P1 0x058160..0x0581AF, state
void CampaignActor::f_058160() {
    lng(0x50U, 0xF9B70U);
    anim(0x584BEU, 0x100U);
    lng(0x78U, 0x584CAU);
    lng(0x7CU, 0x58858U);
    palette(0x4F2U, 0U);
    word(0x64U, 0xFFF1U);
    word(0x1EU, 0xFFF1U);
    word(0x70U, 0x280U);
    lng(0x74U, 0x57E8EU);
    word(0x4EU, u16(difficulty(0xF9B94U)));
    set(0x58702U);
    f_058702();
}

// P1 0x0581B0..0x0581FF, state
void CampaignActor::f_0581B0() {
    lng(0x50U, 0xF9B70U);
    anim(0x584BEU, 0x100U);
    lng(0x78U, 0x584CAU);
    lng(0x7CU, 0x58858U);
    palette(0x4F2U, 0U);
    word(0x64U, 0xFFF1U);
    word(0x1EU, 0xFFF1U);
    word(0x70U, 0x370U);
    lng(0x74U, 0x57EC4U);
    word(0x4EU, u16(difficulty(0xF9B94U)));
    set(0x58702U);
    f_058702();
}

// P1 0x058200..0x058289, state
void CampaignActor::f_058200() {
    lng(0x50U, 0xF9B88U);
    anim(0x584FAU, 0x100U);
    lng(0x78U, 0x584AEU);
    lng(0x7CU, 0x5885AU);
    palette(0x507U, 0U);
    word(0x64U, 2U);
    word(0x1EU, 2U);
    word(0x70U, 0x210U);
    refresh();
    const auto a0 = u32(spawn(0x58910U, 0x1DU).a0);
    place(a0, 0xFFF8U, 0xFFEAU);
    const auto a0_2 = u32(spawn(0x58A90U, 0x1DU).a0);
    place(a0_2, 0U, 0U);
    lng(0x74U, 0x57EFAU);
    word(0x4EU, u16(difficulty(0xF9B94U)));
    set(0x58702U);
    f_058702();
}

// P1 0x05828A..0x0582F3, state
void CampaignActor::f_05828A() {
    lng(0x50U, 0xF9B7CU);
    anim(0x584DCU, 0x100U);
    lng(0x78U, 0x584E8U);
    lng(0x7CU, 0x58858U);
    palette(0x4F2U, 0U);
    word(0x64U, 0U);
    word(0x1EU, 0U);
    word(0x70U, 0x550U);
    const auto a0 = u32(spawn(0x589F8U, 0x1DU).a0);
    place(a0, 0xFFF8U, 0xFFEAU);
    lng(0x74U, 0x57F48U);
    word(0x4EU, u16(difficulty(0xF9B94U)));
    set(0x58702U);
    f_058702();
}

// P1 0x0582F4..0x05837D, state
void CampaignActor::f_0582F4() {
    lng(0x50U, 0xF9B88U);
    anim(0x58512U, 0x100U);
    lng(0x78U, 0x584AEU);
    lng(0x7CU, 0x5888CU);
    palette(0x507U, 0U);
    word(0x64U, 2U);
    word(0x1EU, 2U);
    word(0x70U, 0x7A0U);
    refresh();
    const auto a0 = u32(spawn(0x589F8U, 0x1DU).a0);
    place(a0, 0xFFF8U, 0xFFEAU);
    const auto a0_2 = u32(spawn(0x58A90U, 0x1DU).a0);
    place(a0_2, 0U, 0U);
    lng(0x74U, 0x57F7EU);
    word(0x4EU, u16(difficulty(0xF9B94U)));
    set(0x58702U);
    f_058702();
}

// P1 0x05837E..0x058407, state
void CampaignActor::f_05837E() {
    lng(0x50U, 0xF9B88U);
    anim(0x58512U, 0x100U);
    lng(0x78U, 0x584AEU);
    lng(0x7CU, 0x5888CU);
    palette(0x507U, 0U);
    word(0x64U, 2U);
    word(0x1EU, 2U);
    word(0x70U, 0x880U);
    refresh();
    const auto a0 = u32(spawn(0x589F8U, 0x1DU).a0);
    place(a0, 0xFFF8U, 0xFFEAU);
    const auto a0_2 = u32(spawn(0x58A90U, 0x1DU).a0);
    place(a0_2, 0U, 0U);
    lng(0x74U, 0x57FCEU);
    word(0x4EU, u16(difficulty(0xF9B94U)));
    set(0x58702U);
    f_058702();
}

// P1 0x058408..0x058459, state
void CampaignActor::f_058408() {
    anim(0x5852AU, 0x100U);
    lng(0x7CU, 0x58858U);
    palette(0x508U, 0U);
    word(0x64U, 1U);
    word(0x1EU, 1U);
    word(0x6CU, r16(0xF9BF6U));
    word(0x6EU, r16(0xF9BF8U));
    word(0x80U, r16(0xF9BFAU));
    word(0x70U, 0x880U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    set(0x587CAU);
    f_0587CA();
}

// P1 0x05845A..0x0584AD, state
void CampaignActor::f_05845A() {
    anim(0x5852AU, 0x100U);
    lng(0x7CU, 0x58858U);
    palette(0x508U, 0U);
    word(0x64U, 1U);
    word(0x1EU, 1U);
    word(0x6CU, r16(0xF9BFCU));
    word(0x6EU, r16(0xF9BFEU));
    word(0x80U, r16(0xF9C00U));
    word(0x70U, 0x880U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    set(0x587CAU);
    f_0587CA();
}

// P1 0x058702..0x058733, state
void CampaignActor::f_058702() {
    refresh();
    tick();
    if (!hurt()) {
        f_058772();
        return;
    }
    f_F58722(lng(0x7CU));
    set(0x58734U);
    word(0x6CU, 1U);
    f_058772();
}

// P1 0x058734..0x058771, state
void CampaignActor::f_058734() {
    refresh();
    tick();
    hurt();
    if (!bit(0x14U, 7U)) {
        f_058772();
        return;
    }
    f_F5875A(lng(0x74U));
    emitter(0x58AE0U);
    f_0062AA();
    set(0x58788U);
    f_058772();
}

// P1 0x058772..0x058787, routine
void CampaignActor::f_058772() {
    if (r16(0x10E7A0U) < word(0x70U)) return;
    leave();
}

// P1 0x058788..0x05879B, state
void CampaignActor::f_058788() {
    anim(lng(0x78U), 0x100U);
    set(0x5879CU);
    f_05879C();
}

// P1 0x05879C..0x0587AF, state
void CampaignActor::f_05879C() {
    refresh();
    tick();
    f_058772();
}

// P1 0x0587B0..0x0587BB, animation callback
void CampaignActor::f_0587B0() {
    strike(0x586D8U);
}

// P1 0x0587CA..0x0587F1, state
void CampaignActor::f_0587CA() {
    if (s16(r16(0x10E7A0U)) < sword(0x6EU)) {
        f_0587F2();
        return;
    }
    anim(0x58536U, 0x100U);
    set(0x587F2U);
    f_0587F2();
}

// P1 0x0587F2..0x058817, state
void CampaignActor::f_0587F2() {
    if (sword(0x6CU) < sword(0x2CU)) {
        f_058818();
        return;
    }
    lng(0x34U, 0U);
    anim(0x58560U, 0x100U);
    set(0x58818U);
    f_058818();
}

// P1 0x058818..0x058851, state
void CampaignActor::f_058818() {
    advance();
    if (sword(0x80U) < sword(0x2CU)) {
        terrain_slot(0x586B0U);
        tick();
        f_058772();
        return;
    }
    terrain_slot(0x586C4U);
    tick();
    f_058772();
}

// P1 0x058858..0x058859, routine
void CampaignActor::f_058858() {
}

// P1 0x05885A..0x05888B, routine
void CampaignActor::f_05885A() {
    anim(0x58506U, 0x100U);
    const auto a0 = u32(spawn(0x588BEU, 0x2CU, 0x1013ECU).a0);
    place(a0, 0U, 0U);
}

// P1 0x05888C..0x0588BD, routine
void CampaignActor::f_05888C() {
    anim(0x58506U, 0x100U);
    const auto a0 = u32(spawn(0x588BEU, 0x2CU, 0x1013ECU).a0);
    place(a0, 0U, 0U);
}

// P1 0x0588BE..0x0588F7, state
void CampaignActor::f_0588BE() {
    palette(0xFU, 0U);
    anim(0x585A8U, 0x100U);
    byte(0x13U) &= 0xFDU;
    byte(0x13U) &= 0xFEU;
    sound(0x102CU);
    set(0x588F8U);
    f_0588F8();
}

// P1 0x0588F8..0x05890F, state
void CampaignActor::f_0588F8() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x058910..0x05892F, state
void CampaignActor::f_058910() {
    palette(0x50EU, 0U);
    byte(0x13U) |= 1U;
    word(0x64U, 0U);
    word(0x1EU, 0U);
    f_058930();
}

// P1 0x058930..0x058951, state
void CampaignActor::f_058930() {
    const auto d0 = u8(rng());
    anim(r32((d0 & 0xCU) + 0x586A0U), 0x100U);
    set(0x58952U);
    f_058952();
}

// P1 0x058952..0x05897B, state
void CampaignActor::f_058952() {
    refresh();
    if (tick()) set(0x58930U);
    if (r16(lng(0xCU) + 0x6CU) == 0U) return;
    set(0x5897CU);
}

// P1 0x05897C..0x058995, state
void CampaignActor::f_05897C() {
    release_palettes();
    palette(0x20EU, 0U);
    byte(0x13U) |= 1U;
    f_058996();
}

// P1 0x058996..0x0589B7, state
void CampaignActor::f_058996() {
    const auto d0 = u8(rng());
    anim(r32((d0 & 0xCU) + 0x586A0U), 0x100U);
    set(0x589B8U);
    f_0589B8();
}

// P1 0x0589B8..0x0589F7, state
void CampaignActor::f_0589B8() {
    refresh();
    if (tick()) set(0x58996U);
    const auto a0 = lng(0xCU);
    if ((r8(a0 + 0x14U) & 0x80U) == 0U) return;
    byte(0x58U) = r8(a0 + 0x58U);
    byte(0x14U) |= 0x80U;
    byte(0x13U) &= 0xBFU;
    react();
    if (gone) return;
}

// P1 0x0589F8..0x058A2D, state
void CampaignActor::f_0589F8() {
    palette(0x50FU, 0U);
    byte(0x13U) |= 1U;
    word(0x64U, 0U);
    word(0x1EU, 0U);
    anim(0x585FAU, 0x100U);
    set(0x58A2EU);
    f_058A2E();
}

// P1 0x058A2E..0x058A4D, state
void CampaignActor::f_058A2E() {
    refresh();
    tick();
    if (r8(lng(0xCU) + 0x58U) == 0U) return;
    set(0x58A4EU);
}

// P1 0x058A4E..0x058A67, state
void CampaignActor::f_058A4E() {
    release_palettes();
    palette(0xC0U, 0U);
    set(0x58A68U);
    f_058A68();
}

// P1 0x058A68..0x058A8F, state
void CampaignActor::f_058A68() {
    refresh();
    tick();
    if ((r8(lng(0xCU) + 0x14U) & 0x80U) == 0U) return;
    f_044988();
    leave();
}

// P1 0x058A90..0x058ABF, state
void CampaignActor::f_058A90() {
    palette(0x507U, 0U);
    word(0x64U, 0U);
    word(0x1EU, 0U);
    anim(0x5851EU, 0x100U);
    set(0x58AC0U);
    f_058AC0();
}

// P1 0x058AC0..0x058ADF, state
void CampaignActor::f_058AC0() {
    refresh();
    tick();
    if (r16(lng(0xCU) + 0x6CU) == 0U) return;
    leave();
}

// P1 0x058B32..0x058B43, stage hook
void CampaignActor::f_058B32() {
    spawn(0x58B4CU, 0x1DU);
}

// P1 0x058B4C..0x058B57, state
void CampaignActor::f_058B4C() {
    w8(0x105C58U, 0U);
    set(0x58B58U);
    f_058B58();
}

// P1 0x058B58..0x058B9F, state
void CampaignActor::f_058B58() {
    if (r8(0x105C58U) == 0U) return;
    const auto a0 = u32(spawn(0x54850U, 0x1DU).a0);
    w32(a0 + 0x38U, 0x10E76AU);
    w32(a0 + 0x28U, 0x11E00000U);
    w32(a0 + 0x2CU, 0x380000U);
    w32(a0 + 0x6CU, 0x58B44U);
    w16(a0 + 0x70U, 0x1220U);
    leave();
}

// P1 0x058BA0..0x058BAD, state
void CampaignActor::f_058BA0() {
    w8(0x105C58U, 1U);
    leave();
}

// P1 0x058CE8..0x058CFF, routine
void CampaignActor::f_058CE8() {
    w8(u32(spawn(0x58D00U, 0x1DU).a0) + 0x6CU, 0U);
}

// P1 0x058D00..0x058D1B, state
void CampaignActor::f_058D00() {
    const auto d2 = byte(0x6CU);
    const auto d2_2 = u32(u8(d2 + 1U));
    byte(0x6CU) = u8(d2 + 1U);
    if (s16(d2_2) <= 0x80) {
        fade_palette_slot(0x23U, 0x506U, u8(d2_2 >> 2));
        return;
    }
    leave();
}

// P1 0x058D30..0x058D59, stage hook
void CampaignActor::f_058D30() {
    const auto a0 = u32(spawn(0x58D5AU, 0x1DU).a0);
    w32(a0 + 0x28U, 0x100000U);
    w32(a0 + 0x2CU, 0x180000U);
    w32(a0 + 0x38U, 0x10E76AU);
}

// P1 0x058D5A..0x058D95, state
void CampaignActor::f_058D5A() {
    anim(0x58DBEU, 0x100U);
    palette(0x504U, 0U);
    word(0x64U, 0xFFF1U);
    word(0x1EU, 0xFFF1U);
    byte(0x13U) &= 0xFEU;
    word(0x6CU, 0x140U);
    set(0x58D96U);
    f_058D96();
}

// P1 0x058D96..0x058DBD, state
void CampaignActor::f_058D96() {
    refresh();
    tick();
    if (r16(0x10E7A0U) < word(0x6CU)) return;
    leave();
}

// P1 0x06DDBC..0x06DDD1, routine
void CampaignActor::f_06DDBC() {
    if (!offscreen(0x6DB4EU)) return;
    leave();
}

// P1 0x06DDD2..0x06DE1D, routine
void CampaignActor::f_06DDD2() {
    palette(0x26CU, 0U);
    if (word(0x6CU) != 0U) {
        word(0x64U, 0xFFF2U);
        word(0x1EU, 0xFFF2U);
    } else {
        word(0x64U, 0x8838U);
        word(0x1EU, 0x8838U);
    }
    lng(0x50U, 0x6DB56U);
    word(0x4EU, u16(difficulty(0xF9706U)));
}

// P1 0x06DE1E..0x06DE37, state
void CampaignActor::f_06DE1E() {
    snap_to_floor();
    f_06DDD2();
    anim(0x6DB82U, 0x100U);
    f_06DE38();
}

// P1 0x06DE38..0x06DE41, state
void CampaignActor::f_06DE38() {
    byte(0x58U) = 0U;
    set(0x6DE42U);
    f_06DE42();
}

// P1 0x06DE42..0x06DE89, state
void CampaignActor::f_06DE42() {
    refresh();
    f_003094();
    terrain_slot(0x6DD6AU, 0U, 0U);
    tick();
    if (hurt()) {
        byte(0x58U) = 0U;
        set(0x6DE8AU);
    }
    if (!bit(0x14U, 7U)) {
        f_06DDBC();
        return;
    }
    set(0x6DEDEU);
    f_06DDBC();
}

// P1 0x06DE8A..0x06DE9F, state
void CampaignActor::f_06DE8A() {
    anim(0x6DB8CU, 0x100U);
    set(0x6DEA0U);
    f_06DEA0();
}

// P1 0x06DEA0..0x06DEDD, state
void CampaignActor::f_06DEA0() {
    refresh();
    f_003094();
    terrain_slot(0x6DD6AU, 0U, 0U);
    if (tick()) set(0x6DE38U);
    if (!bit(0x14U, 7U)) {
        f_06DDBC();
        return;
    }
    set(0x6DEDEU);
    f_06DDBC();
}

// P1 0x06DEDE..0x06DF0D, state
void CampaignActor::f_06DEDE() {
    anim(0x6DBB8U, 0x100U);
    byte(0x14U) &= 0x7FU;
    byte(0x58U) = 0U;
    word(0x4EU, u16(difficulty(0xF9718U)));
    set(0x6DF0EU);
    f_06DF0E();
}

// P1 0x06DF0E..0x06DF59, state
void CampaignActor::f_06DF0E() {
    refresh();
    f_003094();
    terrain_slot(0x6DD88U, 0U, 0U);
    if (tick()) set(0x6DF5AU);
    if (hurt()) byte(0x58U) = 0U;
    if (!bit(0x14U, 7U)) {
        f_06DDBC();
        return;
    }
    set(0x6DFFCU);
    f_06DDBC();
}

// P1 0x06DF5A..0x06DF5F, state
void CampaignActor::f_06DF5A() {
    set(0x6DF60U);
    f_06DF60();
}

// P1 0x06DF60..0x06DFA7, state
void CampaignActor::f_06DF60() {
    refresh();
    f_003094();
    terrain_slot(0x6DD88U, 0U, 0U);
    tick();
    if (hurt()) {
        byte(0x58U) = 0U;
        set(0x6DFA8U);
    }
    if (!bit(0x14U, 7U)) {
        f_06DDBC();
        return;
    }
    set(0x6DFFCU);
    f_06DDBC();
}

// P1 0x06DFA8..0x06DFBD, state
void CampaignActor::f_06DFA8() {
    anim(0x6DBA2U, 0x100U);
    set(0x6DFBEU);
    f_06DFBE();
}

// P1 0x06DFBE..0x06DFFB, state
void CampaignActor::f_06DFBE() {
    refresh();
    f_003094();
    terrain_slot(0x6DD88U, 0U, 0U);
    if (tick()) set(0x6DF5AU);
    if (!bit(0x14U, 7U)) {
        f_06DDBC();
        return;
    }
    set(0x6DFFCU);
    f_06DDBC();
}

// P1 0x06DFFC..0x06E023, state
void CampaignActor::f_06DFFC() {
    byte(0x14U) &= 0x7FU;
    refresh();
    anim(0x6DC6EU, 0x100U);
    free_terrain_slot();
    set(0x6E024U);
    f_06E024();
}

// P1 0x06E024..0x06E043, state
void CampaignActor::f_06E024() {
    refresh();
    f_003094();
    if (!tick()) {
        f_06DDBC();
        return;
    }
    set(0x6E044U);
    f_06DDBC();
}

// P1 0x06E044..0x06E055, state
void CampaignActor::f_06E044() {
    lng(0x50U, 0U);
    byte(0x58U) = 0U;
    set(0x6E056U);
    f_06E056();
}

// P1 0x06E056..0x06E06D, state
void CampaignActor::f_06E056() {
    refresh();
    f_003094();
    tick();
    leave();
}

// P1 0x06E06E..0x06E091, animation callback
void CampaignActor::f_06E06E() {
    const auto got = spawn(0x6E092U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) return;
    inherit(a0, 0U, 0U);
}

// P1 0x06E092..0x06E0C1, state
void CampaignActor::f_06E092() {
    palette(0x26CU, 0U);
    anim(0x68B0U, 0x100U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    set(0x6E0C2U);
    f_06E0C2();
}

// P1 0x06E0C2..0x06E0D9, state
void CampaignActor::f_06E0C2() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x06E0DA..0x06E13B, state
void CampaignActor::f_06E0DA() {
    snap_to_floor();
    palette(0x282U, 0U);
    word(0x4EU, u16(difficulty(0xF972AU)));
    if (word(0x6CU) != 0U) {
        word(0x64U, 0xFFF2U);
        word(0x1EU, 0xFFF2U);
    } else {
        word(0x64U, 0x8838U);
        word(0x1EU, 0x8838U);
    }
    anim(0x6DC98U, 0x100U);
    byte(0x6EU) = 0U;
    set(0x6E13CU);
    f_06E13C();
}

// P1 0x06E13C..0x06E195, state
void CampaignActor::f_06E13C() {
    refresh();
    f_003094();
    terrain_slot(0x6DDA6U, 0U, 0U);
    if (bit(0x14U, 7U)) {
        set(0x6E196U);
        tick();
        f_06DDBC();
        return;
    }
    if (!hurt()) {
        tick();
        f_06DDBC();
        return;
    }
    byte(0x58U) = 0U;
    lng(0x50U, 0U);
    anim(0x6DCA8U, 0x100U);
    tick();
    f_06DDBC();
}

// P1 0x06E196..0x06E1AB, state
void CampaignActor::f_06E196() {
    anim(0x6DCC2U, 0x100U);
    set(0x6E1ACU);
    f_06E1AC();
}

// P1 0x06E1AC..0x06E1E1, state
void CampaignActor::f_06E1AC() {
    refresh();
    f_003094();
    if (tick()) {
        leave();
        return;
    }
    if (byte(0x6EU) != 0U) {
        f_06DDBC();
        return;
    }
    terrain_slot(0x6DDA6U, 0U, 0U);
    f_06DDBC();
}

// P1 0x06E1E2..0x06E1EB, animation callback
void CampaignActor::f_06E1E2() {
    byte(0x6EU) = 0xFFU;
    free_terrain_slot();
}

// P1 0x076E2A..0x076E2F, routine
auto CampaignActor::f_076E2A(u32 d2, u32 d3) -> R076E2A {
    const auto got = f_076E3C(u16(1U), d2, d3);
    const u32 d2_2 = got.d2;
    const u32 d3_2 = got.d3;
    const auto carry = got.carry;
    return {d2_2, d3_2, carry};
}

// P1 0x08BF54..0x08BF87, routine
void CampaignActor::f_08BF54() {
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    const auto got = spawn(0x8BFB0U, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        byte(0x13U) = u8(byte(0x13U) ^ 1U);
        return;
    }
    inherit(a0, 8U, 0U);
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
}

// P1 0x08BF88..0x08BFAF, routine
void CampaignActor::f_08BF88() {
    const auto got = spawn(0x8BFC4U, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) return;
    inherit(a0, 8U, 0U);
}

// P1 0x08BFB0..0x08BFC3, state
void CampaignActor::f_08BFB0() {
    anim(0x8A93EU, 0x100U);
    f_08BFE8();
}

// P1 0x08BFC4..0x08BFD7, state
void CampaignActor::f_08BFC4() {
    anim(0x8A990U, 0x100U);
    f_08BFE8();
}

// P1 0x08CE5C..0x08CE69, state
void CampaignActor::f_08CE5C() {
    f_08CBE6();
    byte(0x7FU) = 8U;
    f_08CE86();
}

// P1 0x08CE6A..0x08CE77, state
void CampaignActor::f_08CE6A() {
    f_08CBE6();
    byte(0x7FU) = 0xCU;
    f_08CE86();
}

// P1 0x08CE78..0x08CE85, state
void CampaignActor::f_08CE78() {
    f_08CBE6();
    byte(0x7FU) = 0xEU;
    f_08CE86();
}

// P1 0x096C62..0x096E7B, routine
u32 CampaignActor::f_096C62(u32 d0, u16 d1, u16 d2, u16 d3, u8 d4, u8 d5, u32 a0, u32 a1) {
    u16 v{};
    u32 d0_2{};
    u16 v_2{};
    u32 d0_4{};
    u16 d2_2{};
    u8 d4_2{};
    u16 v_3{};
    u32 d0_3{};
    u16 d1_2{};
    u16 d3_2{};
    u8 d5_2{};
    u16 v_4{};
    u16 v_5{};
    u16 d2_3{};
    u16 v_6{};
    u16 d3_3{};
    u16 v_7{};
    u8 v_8{};
    u32 a2{};
    u16 v_9{};
    u16 d4_3{};
    u16 d2_4{};
    u16 v_10{};
    u16 d7{};
    u16 d1_3{};
    u16 d6{};
    u32 d7_2{};
    u32 d7_3{};
    u16 v_11{};
    u16 v_12{};
    u8 v_13{};
    u32 v_14{};
    u16 v_15{};
    u16 d4_4{};
    u32 a2_2{};
    u16 d6_2{};
    u16 d2_5{};
    u8 v_16{};
    u16 v_17{};
    u16 d7_4{};
    u32 a4{};
    u16 d1_4{};
    u32 d6_3{};
    u32 d7_5{};
    u32 d7_6{};
    u16 v_18{};
    u16 v_19{};
    u8 v_20{};
    u32 d6_4{};
    u16 d6_5{};
    u32 a2_3{};
    u32 d0_5{};
    u16 d4_5{};
    u16 d2_6{};
    u32 v_21{};
    u32 a3{};
    u8 d7_7{};
    u16 d6_6{};
    u32 v_22{};
    u32 d0_6{};
    u16 d4_6{};
    u32 a2_4{};
    u16 d2_7{};
    u32 v_23{};
    u32 a3_2{};
    u8 d7_8{};
    u32 a2_5{};
    u16 d6_7{};
    u32 v_24{};
    u16 v_25{};
    u16 v_26{};
    r.cycles += stage_layer_rect_cycles(r16(a1 + 8U), r16(a1 + 0xAU), r16(a0 + 0x2AU), r32(a1), r32(a1 + 4U), u16(d0), d1, d2, d3);
    v = u16(s16(d0 << 4) >> 4);
    d0_2 = (d0 & 0xFFFF0000U) | v;
    v_2 = u16(s16(d1 << 4) >> 4);
    if (s16(v - r16(a1 + 8U)) < 0 && s16(v_2 - r16(a1 + 0xAU)) < 0) {
        if (s16(v) >= 0) {
            d0_4 = d0_2;
            d2_2 = d2;
            d4_2 = d4;
        } else {
            v_3 = u16(d2 + v);
            if (s16(v_3) < 0 != overflows_add<16>(d2, v) || v_3 == 0U) {
                d0_3 = d0_2;
                goto at_096E76;
            }
            d0_4 = 0U;
            d2_2 = v_3;
            d4_2 = u8(d4 - v);
        }
        if (s16(v_2) >= 0) {
            d1_2 = v_2;
            d3_2 = d3;
            d5_2 = d5;
        } else {
            v_4 = u16(d3 + v_2);
            if (s16(v_4) < 0 != overflows_add<16>(d3, v_2) || v_4 == 0U) {
                d0_3 = d0_4;
                goto at_096E76;
            }
            d1_2 = u16(0U);
            d3_2 = v_4;
            d5_2 = u8(d5 + v_2);
        }
        v_5 = u16(d0_4 + d2_2 - r16(a1 + 8U));
        if (s16(v_5) < 0) {
            d2_3 = d2_2;
        } else {
            if (s16(d2_2) <= s16(v_5)) {
                d0_3 = d0_4;
                goto at_096E76;
            }
            d2_3 = u16(d2_2 - v_5);
        }
        v_6 = u16(d1_2 + d3_2 - r16(a1 + 0xAU));
        if (s16(v_6) < 0) {
            d3_3 = d3_2;
        } else {
            if (s16(d3_2) <= s16(v_6)) {
                d0_3 = d0_4;
                goto at_096E76;
            }
            d3_3 = u16(d3_2 - v_6);
        }
        v_7 = u16(d4_2 & 0x1FU);
        v_8 = u8(~d5_2 & 0x1FU);
        a2 = peek32(a1);
        if (s16(r16(a0 + 0x2AU)) >= 0 && a2 != 0U) {
            if (r.picture != nullptr) r.picture->fill_plane(GamePicture::plane_at(a0), r16(a0 + 0x2AU));
            if (a2 == 0xFFFFFFFFU) {
                v_9 = u16(r16(a0 + 0x2AU) + 1U);
                d4_3 = u16(v_7 + v_7);
                d2_4 = d2_3;
                while (ok) {
                    v_10 = u16(((s8(r8(a0 + 0x40U + s16(d4_3))) >> 2) + (v_8 + v_8)) & 0x3EU);
                    d7 = u16(((v_9 + v_9 + d4_3) << 5) + v_10);
                    d1_3 = v_10;
                    d6 = d3_3;
                    while (ok) {
                        d7_2 = u32(d7) << 16;
                        if (r.picture != nullptr) r.picture->set_tile(GamePicture::plane_at(a0), d4_3 / 2U, d1_3 / 2U, {});
                        w32(0x3C0000U, d7_2);
                        d7_3 = d7_2 + 0x10000U;
                        w32(0x3C0000U, d7_3);
                        v_11 = u16(0U);
                        v_12 = u16((d7_3 >> 16) - 1U - d1_3);
                        v_13 = u8((d1_3 + 2U) & 0x3EU);
                        if (d6 == 1U) break;
                        d7 = u16((v_12 & 0xFF00U) | u8(v_12 + v_13));
                        d1_3 = u16((d1_3 & 0xFF00U) | v_13);
                        d6 = u16(d6 - 1U);
                    }
                    if (d2_4 == 1U) break;
                    d4_3 = u16((d4_3 + 2U) & 0x3EU);
                    d2_4 = u16(d2_4 - 1U);
                }
            } else {
                v_14 = u32(r16(a1 + 0xAU));
                v_15 = u16(r16(a0 + 0x2AU) + 1U);
                d4_4 = u16(v_7 + v_7);
                a2_2 = a2 + ((u16(d0_4) * v_14 + d1_2) << 2);
                d6_2 = u16(v_14 << 2);
                d2_5 = d2_3;
                while (ok) {
                    v_16 = u8((s8(r8(a0 + 0x40U + s16(d4_4))) >> 3) + r8(a0 + 0x81U));
                    v_17 = u16((v_16 + v_16 + (v_8 + v_8)) & 0x3EU);
                    d7_4 = u16(((v_15 + v_15 + d4_4) << 5) + v_17);
                    a4 = a2_2;
                    d1_4 = v_17;
                    d6_3 = (u32(d6_2) << 16) | d3_3;
                    while (ok) {
                        d7_5 = (u32(d7_4) << 16) | r16(a4);
                        if (r.picture != nullptr) r.picture->set_tile(GamePicture::plane_at(a0), d4_4 / 2U, d1_4 / 2U, {u16(d7_5), r16(a4 + 2U)});
                        w32(0x3C0000U, d7_5);
                        d7_6 = ((d7_5 + 0x10000U) & 0xFFFF0000U) | r16(a4 + 2U);
                        w32(0x3C0000U, d7_6);
                        v_18 = u16(0U);
                        v_19 = u16((d7_6 >> 16) - 1U - d1_4);
                        v_20 = u8((d1_4 + 2U) & 0x3EU);
                        d6_4 = (d6_3 & 0xFFFF0000U) | u16(d6_3 - 1U);
                        if (u16(d6_3) == 1U) break;
                        d7_4 = u16((v_19 & 0xFF00U) | u8(v_19 + v_20));
                        a4 = a4 + 4U;
                        d1_4 = u16((d1_4 & 0xFF00U) | v_20);
                        d6_3 = d6_4;
                    }
                    d6_5 = u16(d6_4 >> 16);
                    if (d2_5 == 1U) break;
                    d4_4 = u16((d4_4 + 2U) & 0x3EU);
                    a2_2 = a2_2 + s16(d6_5);
                    d6_2 = d6_5;
                    d2_5 = u16(d2_5 - 1U);
                }
            }
        }
        a2_3 = r32(a1 + 4U);
        if (a2_3 == 0U) {
            d0_5 = u32(s16(d0_4));
        } else if (a2_3 == 0xFFFFFFFFU) {
            d4_5 = u16(v_7 << 7);
            d2_6 = d2_3;
            while (ok) {
                v_21 = d4_5 & 0xF80U;
                a3 = a0 + 0x86U + v_21;
                d7_7 = u8(v_8 + v_8);
                d6_6 = d3_3;
                while (ok) {
                    v_22 = d7_7 & 0x3EU;
                    w16(a3 + v_22, 0U);
                    w16(a3 + 0x40U + v_22, 0U);
                    if (d6_6 == 1U) break;
                    d7_7 = u8(v_22 + 2U);
                    d6_6 = u16(d6_6 - 1U);
                }
                if (d2_6 == 1U) {
                    d0_5 = 0U;
                    break;
                }
                d4_5 = u16(v_21 + 0x80U);
                d2_6 = u16(d2_6 - 1U);
            }
        } else {
            d0_6 = (u32(u16(d0_4)) * r16(a1 + 0xAU) + d1_2) << 2;
            d4_6 = u16(v_7 << 7);
            a2_4 = a2_3 + d0_6;
            d2_7 = d2_3;
            while (ok) {
                v_23 = d4_6 & 0xF80U;
                a3_2 = a0 + 0x86U + v_23;
                d7_8 = u8(v_8 + v_8);
                a2_5 = a2_4;
                d6_7 = d3_3;
                while (ok) {
                    v_24 = d7_8 & 0x3EU;
                    w8(a3_2 + v_24, r8(a2_5));
                    w8(a3_2 + 0x40U + v_24, r8(a2_5 + 1U));
                    w8(a3_2 + 1U + v_24, r8(a2_5 + 2U));
                    w8(a3_2 + 0x41U + v_24, r8(a2_5 + 3U));
                    if (d6_7 == 1U) break;
                    d7_8 = u8(v_24 + 2U);
                    a2_5 = a2_5 + 4U;
                    d6_7 = u16(d6_7 - 1U);
                }
                v_25 = u16(r16(a1 + 0xAU) - d3_3);
                v_26 = u16(v_25 + v_25);
                if (d2_7 == 1U) break;
                d4_6 = u16(v_23 + 0x80U);
                a2_4 = a2_5 + 4U + s16(v_26 + v_26);
                d2_7 = u16(d2_7 - 1U);
            }
            d0_5 = d0_6;
        }
        return d0_5;
    }
    d0_3 = d0_2;
at_096E76:
    return d0_3;
}

// P1 0x09F1E8..0x09F203, routine
void CampaignActor::f_09F1E8(u16 d0, u16 d1) {
    if (d0 != 0U) {
        w16(0x10E7ECU, d1);
        f_09F1A4(u8(d0), 0x9F24AU);
        return;
    }
    w16(0x10E7EAU, d1);
    f_09F1A4(u8(d0), 0x9F24AU);
}

// P1 0x09F220..0x09F249, routine
void CampaignActor::f_09F220(u16 d0, u16 d1, u8 d2) {
    if (d0 != 0U) {
        w16(0x10E7ECU, d1);
        w8(0x10E7EFU, d2 != 0U ? 0xFFU : 0U);
        f_09F1A4(u8(d0), 0x9F2FCU);
        return;
    }
    w16(0x10E7EAU, d1);
    w8(0x10E7EEU, d2 != 0U ? 0xFFU : 0U);
    f_09F1A4(u8(d0), 0x9F2FCU);
}

// P1 0x0A0E3C..0x0A0E43, routine
u16 CampaignActor::f_0A0E3C(u16 d0, u16 d1, u16 d2, u16 d3) {
    if (d2 < d3) {
        fail("trap");
        return {};
    }
    const auto d0_2 = u16(divu(u32(s16(d0) >= 0 ? d0 : u16(0U - d0)) * u16(d2 - d3), d1));
    u16 d0_3{};
    if (d0_2 == 0U) {
        d0_3 = d0_2;
    } else {
        const auto v = u16(d0_2 + d3);
        if (s16(d0) >= 0) {
            d0_3 = v;
        } else {
            d0_3 = u16(0U - v);
        }
    }
    return d0_3;
}

// P1 0x0A2E14..0x0A2E4D, state
void CampaignActor::f_0A2E14() {
    f_098C14();
    byte(0x84U) = 0U;
    byte(0x85U) = 0U;
    byte(0x86U) = 0U;
    w8(0x10E7F0U, 0U);
    const auto a0 = u32(spawn(0xA2E50U, 0xEU).a0);
    w32(a0 + 0x70U, a);
    place(a0, 0U, 0U);
    set(0xA2E4EU);
    f_0A2E4E();
}

// P1 0x0A2E4E..0x0A2E4F, state
void CampaignActor::f_0A2E4E() {
}

// P1 0x0A2E50..0x0A2E5B, state
void CampaignActor::f_0A2E50() {
    f_0A31A8();
    set(0xA2E5CU);
}

// P1 0x0A2E5C..0x0A2E8F, state
void CampaignActor::f_0A2E5C() {
    const auto got = spawn(0xA831EU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) {
        w32(a0 + 0x6CU, lng(0x6CU));
        w32(a0 + 0x70U, lng(0x70U));
        w8(a0 + 0x7EU, byte(0x7EU));
    }
    byte(0x5EU) = 0U;
    set(0xA2E90U);
    f_0A2E90();
}

// P1 0x0A2E90..0x0A2EA1, state
void CampaignActor::f_0A2E90() {
    if (byte(0x5EU) == 0U) {
        f_0A37F6();
        return;
    }
    set(0xA2EA2U);
    f_0A37F6();
}

// P1 0x0A2EA2..0x0A2EA5, state
void CampaignActor::f_0A2EA2() {
    f_0A340A();
    f_0A2EA6();
}

// P1 0x0A2EA6..0x0A2EB3, state
void CampaignActor::f_0A2EA6() {
    f_0A3B5E();
    f_0A5D10();
    set(0xA2EB4U);
    f_0A2EB4();
}

// P1 0x0A2EB4..0x0A2EC9, state
void CampaignActor::f_0A2EB4() {
    f_0A3BA4();
    if (!f_0A3B7C()) {
        f_0A37F6();
        return;
    }
    set(0xA2ECAU);
    f_0A37F6();
}

// P1 0x0A2ECA..0x0A2ED7, state
void CampaignActor::f_0A2ECA() {
    f_0A3BE4();
    f_0A5CF4();
    set(0xA2ED8U);
    f_0A2ED8();
}

// P1 0x0A2ED8..0x0A2EE9, state
void CampaignActor::f_0A2ED8() {
    if (!f_0A3CE8()) {
        f_0A37F6();
        return;
    }
    set(0xA2EEAU);
    f_0A37F6();
}

// P1 0x0A2EEA..0x0A2EF3, state
void CampaignActor::f_0A2EEA() {
    f_0A5D10();
    set(0xA2EF4U);
    f_0A2EF4();
}

// P1 0x0A2EF4..0x0A2F09, state
void CampaignActor::f_0A2EF4() {
    f_0A3BA4();
    if (!f_0A43A4()) {
        f_0A37F6();
        return;
    }
    set(0xA2EA6U);
    f_0A37F6();
}

// P1 0x0A2F0A..0x0A2F13, state
void CampaignActor::f_0A2F0A() {
    f_0A34A4();
    set(0xA2F14U);
    f_0A2F14();
}

// P1 0x0A2F14..0x0A2F25, state
void CampaignActor::f_0A2F14() {
    if (!f_0A617E()) {
        f_0A37F6();
        return;
    }
    set(0xA2F26U);
    f_0A37F6();
}

// P1 0x0A2F26..0x0A2F39, state
void CampaignActor::f_0A2F26() {
    f_0A354E();
    f_0A375C();
    word(0x94U, 0x14U);
    set(0xA2F3AU);
    f_0A2F3A();
}

// P1 0x0A2F3A..0x0A2F4F, state
void CampaignActor::f_0A2F3A() {
    f_0A3B0E();
    const auto v = word(0x94U);
    word(0x94U, v - 1U);
    if (s16(v - 1U) >= 0) {
        f_0A37F6();
        return;
    }
    set(0xA2F50U);
    f_0A37F6();
}

// P1 0x0A2F50..0x0A2F59, state
void CampaignActor::f_0A2F50() {
    f_0A3712();
    set(0xA2F5AU);
    f_0A2F5A();
}

// P1 0x0A2F5A..0x0A2F6F, state
void CampaignActor::f_0A2F5A() {
    f_0A3B0E();
    if (byte(0x5EU) == 0U) {
        f_0A37F6();
        return;
    }
    set(0xA2F70U);
    f_0A37F6();
}

// P1 0x0A2F70..0x0A2F75, state
void CampaignActor::f_0A2F70() {
    set(0xA2F76U);
    f_0A2F76();
}

// P1 0x0A2F76..0x0A2F8B, state
void CampaignActor::f_0A2F76() {
    f_0A3B0E();
    if (byte(0x7FU) != 0U) {
        f_0A37F6();
        return;
    }
    set(0xA2F8CU);
    f_0A37F6();
}

// P1 0x0A2F8C..0x0A2F95, state
void CampaignActor::f_0A2F8C() {
    f_0A35D8();
    set(0xA2F96U);
    f_0A2F96();
}

// P1 0x0A2F96..0x0A2FAF, state
void CampaignActor::f_0A2F96() {
    f_0A5FCE();
    f_0A3B0E();
    if (byte(0x7FU) != 0U) {
        f_0A37F6();
        return;
    }
    set(0xA2FB0U);
    f_0A37F6();
}

// P1 0x0A2FB0..0x0A2FD3, state
void CampaignActor::f_0A2FB0() {
    f_09B132();
    f_0A60F4();
    f_0A5CF4();
    sound(0x102FU);
    word(0x94U, 0x3CU);
    set(0xA2FD4U);
    f_0A2FD4();
}

// P1 0x0A2FD4..0x0A2FE9, state
void CampaignActor::f_0A2FD4() {
    f_0A3B0E();
    const auto v = word(0x94U);
    word(0x94U, v - 1U);
    if (s16(v - 1U) >= 0) {
        f_0A37F6();
        return;
    }
    set(0xA2FEAU);
    f_0A37F6();
}

// P1 0x0A2FEA..0x0A2FF3, state
void CampaignActor::f_0A2FEA() {
    f_0A3956();
    set(0xA2FF4U);
    f_0A2FF4();
}

// P1 0x0A2FF4..0x0A3009, state
void CampaignActor::f_0A2FF4() {
    f_0A3B0E();
    if (byte(0x7FU) != 0U) {
        f_0A37F6();
        return;
    }
    set(0xA300AU);
    f_0A37F6();
}

// P1 0x0A300A..0x0A300F, state
void CampaignActor::f_0A300A() {
    set(0xA3010U);
    f_0A3010();
}

// P1 0x0A3010..0x0A3021, state
void CampaignActor::f_0A3010() {
    if (!f_0A3B0E()) {
        f_0A37F6();
        return;
    }
    set(0xA3022U);
    f_0A37F6();
}

// P1 0x0A3022..0x0A302B, state
void CampaignActor::f_0A3022() {
    f_0A3982();
    set(0xA302CU);
    f_0A302C();
}

// P1 0x0A302C..0x0A303D, state
void CampaignActor::f_0A302C() {
    if (byte(0x7FU) != 0U) {
        f_0A37F6();
        return;
    }
    set(0xA303EU);
    f_0A37F6();
}

// P1 0x0A303E..0x0A3053, state
void CampaignActor::f_0A303E() {
    word(0x94U, 3U);
    sound(0x1075U);
    set(0xA3054U);
    f_0A3054();
}

// P1 0x0A3054..0x0A3089, state
void CampaignActor::f_0A3054() {
    if (sword(0x94U) >= 0) {
        word(0x2CU, word(0x2CU) + s8(r8(sword(0x94U) + 0xA308AU)));
        word(0x94U, word(0x94U) - 1U);
        f_0A37F6();
        return;
    }
    if (sword(0x94U) >= -0x28) {
        word(0x94U, word(0x94U) - 1U);
        f_0A37F6();
        return;
    }
    set(0xA308EU);
    word(0x94U, word(0x94U) - 1U);
    f_0A37F6();
}

// P1 0x0A308E..0x0A3097, state
void CampaignActor::f_0A308E() {
    f_0A39D6();
    set(0xA3098U);
    f_0A3098();
}

// P1 0x0A3098..0x0A30A9, state
void CampaignActor::f_0A3098() {
    if (byte(0x7FU) != 0U) {
        f_0A37F6();
        return;
    }
    set(0xA30AAU);
    f_0A37F6();
}

// P1 0x0A30AA..0x0A30B3, state
void CampaignActor::f_0A30AA() {
    f_0A3A38();
    set(0xA30B4U);
    f_0A30B4();
}

// P1 0x0A30B4..0x0A30C5, state
void CampaignActor::f_0A30B4() {
    if (byte(0x5EU) == 0U) {
        f_0A37F6();
        return;
    }
    set(0xA30C6U);
    f_0A37F6();
}

// P1 0x0A30C6..0x0A30D3, state
void CampaignActor::f_0A30C6() {
    f_0A3A52();
    f_0A379A();
    set(0xA30D4U);
    f_0A30D4();
}

// P1 0x0A30D4..0x0A30DF, state
void CampaignActor::f_0A30D4() {
    f_0A3D82();
    f_0A3D90();
    f_0A37F6();
}

// P1 0x0A30E0..0x0A30E9, state
void CampaignActor::f_0A30E0() {
    f_0A3604();
    set(0xA30EAU);
    f_0A30EA();
}

// P1 0x0A30EA..0x0A30FB, state
void CampaignActor::f_0A30EA() {
    if (!f_0A617E()) {
        f_0A37F6();
        return;
    }
    set(0xA30FCU);
    f_0A37F6();
}

// P1 0x0A30FC..0x0A310D, state
void CampaignActor::f_0A30FC() {
    f_0A36AA();
    f_0A3712();
    f_0A3774();
    set(0xA310EU);
    f_0A310E();
}

// P1 0x0A310E..0x0A311F, state
void CampaignActor::f_0A310E() {
    if (byte(0x7FU) != 0U) {
        f_0A37F6();
        return;
    }
    set(0xA3120U);
    f_0A37F6();
}

// P1 0x0A3120..0x0A3131, state
void CampaignActor::f_0A3120() {
    if (byte(0x5EU) == 0U) {
        f_0A37F6();
        return;
    }
    set(0xA3132U);
    f_0A37F6();
}

// P1 0x0A3132..0x0A3147, state
void CampaignActor::f_0A3132() {
    if (s8(r8(lng(0x70U) + 0x6DU)) >= 0) {
        f_0A37F6();
        return;
    }
    set(0xA3148U);
    f_0A37F6();
}

// P1 0x0A3148..0x0A3185, state
void CampaignActor::f_0A3148() {
    const auto got = spawn(0xAA23CU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) {
        w32(a0 + 0x6CU, lng(0x6CU));
        w32(a0 + 0x70U, lng(0x70U));
        w8(a0 + 0x7EU, byte(0x7EU));
    }
    place(a0, 0U, 0U);
    byte(0x5EU) = 0U;
    set(0xA3186U);
    f_0A3186();
}

// P1 0x0A3186..0x0A3197, state
void CampaignActor::f_0A3186() {
    if (byte(0x5EU) == 0U) {
        f_0A37F6();
        return;
    }
    set(0xA3198U);
    f_0A37F6();
}

// P1 0x0A3198..0x0A31A3, state
void CampaignActor::f_0A3198() {
    f_08FB18();
    set(0xA31A4U);
    f_0A31A4();
}

// P1 0x0A31A4..0x0A31A7, state
void CampaignActor::f_0A31A4() {
    f_0A37F6();
}

// P1 0x0A31A8..0x0A3409, routine
void CampaignActor::f_0A31A8() {
    lng(0x6CU, a);
    word(0x7CU, 0U);
    byte(0x9EU) = 0U;
    byte(0x7EU) = 0U;
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x8CU, 0U);
    lng(0x90U, 0U);
    f_0A5FAC(u16(0x100U));
    byte(0xA1U) = 0U;
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    f_0A5CF4();
    byte(0x7FU) = 0U;
    byte(0x13U) &= 0xFBU;
    lng(0x50U, 0U);
    byte(0xA3U) = 0U;
    w32(lng(0x70U) + 0x76U, 0xF62DAU);
    refresh();
    word(0x64U, 0x12CU);
    word(0x1EU, 0x12CU);
    palette(0xD7U, 0U);
    anim(0xA6680U, 0x100U);
    const auto got = spawn(0xA444EU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) {
        w32(a0 + 0x6CU, lng(0x6CU));
        w32(a0 + 0x70U, lng(0x70U));
        w8(a0 + 0x7EU, byte(0x7EU));
    }
    w8(a0 + 0x81U, 0U);
    w8(a0 + 0x82U, 0xFFU);
    const auto got_2 = spawn(0xA49D6U, 0xEU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (carry_2) {
        w32(a0_2 + 0x6CU, lng(0x6CU));
        w32(a0_2 + 0x70U, lng(0x70U));
        w8(a0_2 + 0x7EU, byte(0x7EU));
    }
    w8(a0_2 + 0x81U, 1U);
    w8(a0_2 + 0x82U, 0xFFU);
    const auto got_3 = spawn(0xA4694U, 0xEU);
    const auto a0_3 = u32(got_3.a0);
    const auto carry_3 = got_3.made;
    if (carry_3) {
        w32(a0_3 + 0x6CU, lng(0x6CU));
        w32(a0_3 + 0x70U, lng(0x70U));
        w8(a0_3 + 0x7EU, byte(0x7EU));
    }
    w8(a0_3 + 0x81U, 2U);
    w8(a0_3 + 0x82U, 0xFFU);
    const auto got_4 = spawn(0xA486EU, 0xEU);
    const auto a0_4 = u32(got_4.a0);
    const auto carry_4 = got_4.made;
    if (carry_4) {
        w32(a0_4 + 0x6CU, lng(0x6CU));
        w32(a0_4 + 0x70U, lng(0x70U));
        w8(a0_4 + 0x7EU, byte(0x7EU));
    }
    w8(a0_4 + 0x81U, 3U);
    w8(a0_4 + 0x82U, 0xFFU);
    const auto got_5 = spawn(0xA5B76U, 0xEU);
    const auto a0_5 = u32(got_5.a0);
    const auto carry_5 = got_5.made;
    if (carry_5) {
        w32(a0_5 + 0x6CU, lng(0x6CU));
        w32(a0_5 + 0x70U, lng(0x70U));
        w8(a0_5 + 0x7EU, byte(0x7EU));
    }
    w8(a0_5 + 0x81U, 4U);
    w8(a0_5 + 0x82U, 0xFFU);
    w8(lng(0x70U) + 0x6CU, 0U);
    w8(lng(0x70U) + 0x6DU, 0U);
    w8(lng(0x70U) + 0x6EU, 0U);
    w8(lng(0x70U) + 0x6FU, 0U);
    const auto a4 = lng(0x70U);
    w8(a4 + 0x70U, 0U);
    w8(a4 + 0x8CU, 0U);
    w32(0x10E750U, 0U);
    w32(0x10E754U, 0U);
    hide_layer(0x10D5BEU);
    f_096B3E(0x10D5BEU);
    f_096B50(0x10D5BEU);
    f_002EAA(u16(0x2B0U), u16(0x108U), 0x10D5BEU, 0x10E76AU);
    w8(0x10D63EU, r8(0x10D63EU) & 0xFDU);
    w8(0x10D63EU, r8(0x10D63EU) & 0xFBU);
    w8(0x10D63EU, r8(0x10D63EU) | 8U);
    f_09AD46(u8(3U), 0x10D5BEU);
    f_002EA6(u16(0U), u16(0U), 0x10D5BEU);
    lng(0x84U, r32(0x10D5BEU));
    lng(0x88U, r32(0x10D5C2U));
}

// P1 0x0A340A..0x0A34A3, routine
void CampaignActor::f_0A340A() {
    sound(0x2CU);
    f_098C24();
    lng(0x50U, 0xA7D10U);
    byte(0x58U) = 0U;
    byte(0x14U) &= 0x7FU;
    w8(lng(0x70U) + 0x84U, r8(lng(0x70U) + 0x84U) & 0xFDU);
    word(0x4EU, u16(difficulty(0xF3338U)));
    word(0x98U, u16(difficulty(0xF337AU)));
    flash_palette(0xDAU);
    f_0A3B5E();
    const auto a4 = lng(0x70U);
    w8(a4 + 0x70U, 4U);
    w8(a4 + 0x8CU, 0U);
    f_002EAA(u16(0x200U), u16(0xA0U), 0x10D5BEU, 0x10E76AU);
    lng(0x84U, r32(0x10D5BEU));
    lng(0x88U, r32(0x10D5C2U));
    lng(0x8CU, 0U);
    lng(0x90U, 0U);
}

// P1 0x0A34A4..0x0A354D, routine
void CampaignActor::f_0A34A4() {
    w8(lng(0x70U) + 0x6CU, 4U);
    w8(lng(0x70U) + 0x6DU, 2U);
    w8(lng(0x70U) + 0x6EU, 0U);
    w8(lng(0x70U) + 0x6FU, 0U);
    f_0A5D5A();
    lng(0x8CU, 0U);
    lng(0x90U, 0U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x50U, 0U);
    byte(0x58U) = 0U;
    byte(0x14U) &= 0x7FU;
    f_0A5CF4();
    const auto a4 = lng(0x70U);
    w8(a4 + 0x70U, 1U);
    w8(a4 + 0x8CU, 0U);
    const auto got = spawn(0xA5AD4U, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) {
        w32(a0 + 0x6CU, lng(0x6CU));
        w32(a0 + 0x70U, lng(0x70U));
        w8(a0 + 0x7EU, byte(0x7EU));
    }
    w16(a0 + 0x84U, 0x3CU);
    f_0D3650(u16(1U), u8(0U));
    f_0A5D2E();
    f_002790(u8(0x20U));
}

// P1 0x0A354E..0x0A35D7, routine
void CampaignActor::f_0A354E() {
    f_098C14();
    w8(lng(0x70U) + 0x84U, r8(lng(0x70U) + 0x84U) | 1U);
    byte(0x13U) |= 4U;
    f_00305A();
    f_0A5D62(u16(0x1ABU), u16(0xE0U), u16(0x200U), u8(0xCU));
    byte(0xA1U) = 1U;
    lng(0x8CU, 0U);
    lng(0x90U, 0U);
    f_0A5FAC(u16(0x40U));
    f_0A37C2(u16(0xE0U), u16(0x1A0U));
    f_0A36D8();
    const auto got = spawn(0xA43E4U, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        w8(lng(0x70U) + 0x87U, 0U);
        return;
    }
    w32(a0 + 0x6CU, lng(0x6CU));
    w32(a0 + 0x70U, lng(0x70U));
    w8(a0 + 0x7EU, byte(0x7EU));
    w8(lng(0x70U) + 0x87U, 0U);
}

// P1 0x0A35D8..0x0A3603, routine
void CampaignActor::f_0A35D8() {
    f_0A5D62(u16(0x1ABU), u16(0x58U), u16(0x300U), u8(4U));
    byte(0xA1U) = 1U;
    lng(0x8CU, 0U);
    lng(0x90U, 0U);
    w8(lng(0x70U) + 0x8CU, 0xFFU);
}

// P1 0x0A3604..0x0A36A9, routine
void CampaignActor::f_0A3604() {
    w8(lng(0x70U) + 0x6CU, 4U);
    w8(lng(0x70U) + 0x6DU, 2U);
    w8(lng(0x70U) + 0x6FU, 0U);
    const auto a4 = lng(0x70U);
    w8(a4 + 0x70U, 5U);
    w8(a4 + 0x8CU, 0U);
    f_0A5D5A();
    lng(0x8CU, 0U);
    lng(0x90U, 0U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x50U, 0U);
    byte(0x58U) = 0U;
    byte(0x14U) &= 0x7FU;
    const auto got = spawn(0xA5AD4U, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) {
        w32(a0 + 0x6CU, lng(0x6CU));
        w32(a0 + 0x70U, lng(0x70U));
        w8(a0 + 0x7EU, byte(0x7EU));
    }
    w16(a0 + 0x84U, 0x3CU);
    f_0D3650(u16(1U), u8(0U));
    f_002790(u8(0x80U));
    sound(0x10CCU);
    f_0A3B48();
}

// P1 0x0A36AA..0x0A36D7, routine
void CampaignActor::f_0A36AA() {
    w8(0x10F003U, 0U);
    f_0A5D62(u16(0xE0U), u16(0x118U), u16(0x100U), u8(0xCU));
    byte(0xA1U) = 0U;
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    mission_complete();
}

// P1 0x0A36D8..0x0A3711, routine
void CampaignActor::f_0A36D8() {
    f_096A74(u16(0U), u16(0U), 0x10D5BEU, 0xA813EU, 0xA8156U);
    layer_rect_and_sync(0x10D5BEU, 0U, 0U, 0x1AU, 8U);
    f_096842(0x10D5BEU);
}

// P1 0x0A3712..0x0A375B, routine
void CampaignActor::f_0A3712() {
    w8(0x10C35DU, 1U);
    w32(0x10E75EU, 0U);
    w32(0x10E762U, 0U);
    f_09ACBE(u8(3U));
    f_0A5F64(u16(0x100U), u16(0x10U), u16(0xA0U), u16(0xA0U));
    const auto v = r16(0x10E794U);
    const auto a0 = lng(0x70U);
    w16(a0 + 0x80U, r16(0x10E790U));
    w16(a0 + 0x82U, v);
}

// P1 0x0A375C..0x0A3773, routine
void CampaignActor::f_0A375C() {
    f_09F1A4(u8(0U), 0xA3796U);
    f_09F1A4(u8(1U), 0xA3796U);
}

// P1 0x0A3774..0x0A3795, routine
void CampaignActor::f_0A3774() {
    f_09F220(u16(0U), u16(0x170U), u8(0U));
    f_09F220(u16(1U), u16(0x1D8U), u8(1U));
}

// P1 0x0A379A..0x0A37C1, routine
void CampaignActor::f_0A379A() {
    w8(0x10C35DU, 0U);
    w8(0x10C35EU, 0U);
    f_09ACBE(u8(0U));
    f_09F1B6(u8(0U));
    f_09F1B6(u8(1U));
}

// P1 0x0A37C2..0x0A37F5, routine
void CampaignActor::f_0A37C2(u16 d0, u16 d1) {
    f_002EAA(d0, d1, 0x10D5BEU, 0x10E76AU);
    lng(0x84U, r32(0x10D5BEU));
    lng(0x88U, r32(0x10D5C2U));
}

// P1 0x0A37F6..0x0A3955, routine
void CampaignActor::f_0A37F6() {
    if (byte(0xA1U) != 0U) {
        f_0A5D7E();
    } else {
        f_0A5D76();
    }
    advance();
    lng(0x84U, lng(0x84U) + lng(0x8CU));
    lng(0x88U, lng(0x88U) + lng(0x90U));
    const u32 d0 = lng(0x84U) - r32(0x10D5BEU);
    const u32 d1 = lng(0x88U) - r32(0x10D5C2U);
    const auto a1 = lng(0x70U);
    const auto v = u32(r8(a1 + 0x88U));
    w8(a1 + 0x88U, r8(a1 + 0x88U) + r8(a1 + 0x89U));
    if (u16(v) != 0U) w32(a1 + 0x72U, shl(u32(s16(r16(s16(v + v) + 0x2E0086U))), r8(a1 + 0x8AU) & 0x3FU));
    const auto a1_2 = lng(0x70U);
    const auto zero = (r8(a1_2 + 0x8BU) & 2U) == 0U;
    const u32 d2 = peek32(a1_2 + 0x72U);
    const auto zero_2 = (peek8(a1_2 + 0x8BU) & 1U) == 0U;
    w32(0x10E750U, zero ? d0 : (zero_2 ? d0 : d0 + d2));
    w32(0x10E754U, zero ? d1 : (zero_2 ? d1 + d2 : d1));
    if ((r8(lng(0x70U) + 0x84U) & 1U) != 0U) f_0A3ABE();
    const u16 d0_2 = f_0A5FB6();
    const auto v_2 = u32(word(0x26U));
    if (d0_2 != u16(v_2)) {
        if (d0_2 <= u16(v_2)) {
            word(0x26U, word(0x26U) - 2U);
        } else {
            word(0x26U, word(0x26U) + 2U);
        }
    }
    const auto kept = lng(0x28U);
    const auto kept_2 = lng(0x2CU);
    const auto a1_3 = lng(0x70U);
    if ((r8(a1_3 + 0x8BU) & 2U) == 0U) {
        const auto d0_3 = r32(a1_3 + 0x72U);
        if ((r8(a1_3 + 0x8BU) & 1U) == 0U) {
            lng(0x2CU, lng(0x2CU) + d0_3);
        } else {
            lng(0x28U, lng(0x28U) + d0_3);
        }
    }
    refresh();
    tick();
    lng(0x2CU, kept_2);
    lng(0x28U, kept);
    if (!hurt()) return;
    byte(0x58U) = 0U;
    if (!bit(0x14U, 7U)) return;
    w8(lng(0x70U) + 0x84U, r8(lng(0x70U) + 0x84U) | 2U);
    if ((r8(lng(0x70U) + 0x84U) & 1U) != 0U) {
        w8(0x10E7F0U, 0xFFU);
        set(0xA30E0U);
        return;
    }
    byte(0x14U) &= 0x7FU;
    set(0xA2F0AU);
}

// P1 0x0A3956..0x0A3981, routine
void CampaignActor::f_0A3956() {
    f_0A5D62(u16(0xE0U), u16(0x100U), u16(0x100U), u8(0xCU));
    byte(0xA1U) = 0U;
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    sound(0x10CCU);
}

// P1 0x0A3982..0x0A39D5, routine
void CampaignActor::f_0A3982() {
    f_0A5D62(u16(0x1ABU), u16(0xD8U), u16(0x100U), u8(0xCU));
    byte(0xA1U) = 1U;
    lng(0x8CU, 0U);
    lng(0x90U, 0U);
    const auto a4 = lng(0x70U);
    w8(a4 + 0x70U, 0U);
    w8(a4 + 0x8CU, 0U);
    anim(0xA6AE2U, 0x100U);
    f_0A5FAC(u16(0x100U));
    sound(0x10C9U);
}

// P1 0x0A39D6..0x0A3A37, routine
void CampaignActor::f_0A39D6() {
    sound(0x29U);
    anim(0xA6680U, 0x100U);
    word(0x26U, 0x40U);
    f_0A5FAC(u16(0x100U));
    const auto got = f_002F5A(lng(0x28U), lng(0x2CU), lng(0x30U), lng(0x34U), lng(0x38U), 0x10D5BEU);
    const u32 d0 = got.d0;
    const u32 d1 = got.d1;
    const u32 d2 = got.d2;
    const u32 d3 = got.d3;
    lng(0x28U, d0);
    lng(0x2CU, d1);
    lng(0x30U, d2);
    lng(0x34U, d3);
    lng(0x38U, 0x10D5BEU);
    f_0A5D62(u16(0xE0U), u16(0x12AU), u16(0x180U), u8(0xCU));
    byte(0xA1U) = 0U;
    lng(0x30U, 0U);
    lng(0x34U, 0U);
}

// P1 0x0A3A38..0x0A3A51, routine
void CampaignActor::f_0A3A38() {
    const auto a0 = lng(0x70U);
    f_0A5F64(r16(a0 + 0x80U), r16(a0 + 0x82U), u16(0x100U), u16(0x100U));
}

// P1 0x0A3A52..0x0A3ABD, routine
void CampaignActor::f_0A3A52() {
    f_098C24();
    w8(lng(0x70U) + 0x6EU, 2U);
    lng(0x50U, 0xA7CF4U);
    byte(0x58U) = 0U;
    byte(0x14U) &= 0x7FU;
    w8(lng(0x70U) + 0x84U, r8(lng(0x70U) + 0x84U) & 0xFDU);
    word(0x4EU, u16(difficulty(0xF32F6U)));
    f_0A3CB6();
    const auto got = spawn(0xA963EU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) return;
    w32(a0 + 0x6CU, lng(0x6CU));
    w32(a0 + 0x70U, lng(0x70U));
    w8(a0 + 0x7EU, byte(0x7EU));
}

// P1 0x0A3ABE..0x0A3B07, routine
void CampaignActor::f_0A3ABE() {
    if (u16(divu(r16(0x10000EU), 0xCU) >> 16) == 0U) byte(0xA0U) = u8(byte(0xA0U) + 1U);
    const auto v = u16(0U);
    const auto d0 = u16(divu(byte(0xA0U), 3U) >> 16);
    const auto v_2 = u32(byte(0x5AU));
    fade_palette_slot(0x38U, u16(u8(v_2) == 0U || (v_2 & 1U) != 0U ? u32(r16(s16(d0 + d0) + 0xA3B08U)) : 0xDAU), 0x20U);
}

// P1 0x0A3B0E..0x0A3B47, routine
bool CampaignActor::f_0A3B0E() {
    const u16 d0 = f_0A5FB6();
    const auto v = u16(d0 - word(0x26U));
    if ((s16(v) >= 0 ? v : u16(0U - v)) >= 0x20U || byte(0xA2U) != 0U) return false;
    anim(0xA6AD6U, word(0x26U));
    return true;
}

// P1 0x0A3B48..0x0A3B5D, routine
void CampaignActor::f_0A3B48() {
    stop_sound(0x10D0U);
    stop_sound(0x10D2U);
}

// P1 0x0A3B5E..0x0A3B7B, routine
void CampaignActor::f_0A3B5E() {
    const u16 d0 = f_0A5CCC();
    const auto d0_2 = u16(difficulty(r32(s16(d0) + 0xA7F16U)));
    w16(lng(0x70U) + 0x7AU, d0_2);
}

// P1 0x0A3B7C..0x0A3BA3, routine
bool CampaignActor::f_0A3B7C() {
    const auto a0 = lng(0x70U);
    if (r16(a0 + 0x7AU) != 0U) {
        w16(a0 + 0x7AU, r16(a0 + 0x7AU) - 1U);
        return false;
    }
    if (!f_0A5D4C()) return false;
    return true;
}

// P1 0x0A3BA4..0x0A3BE3, routine
void CampaignActor::f_0A3BA4() {
    if (byte(0x7FU) != 0U) return;
    const auto d0 = u16(rng());
    const auto d0_2 = u16(random(0x30U));
    const auto d0_3 = u16(random(0x50U));
    f_0A5D62(u16(d0_3 + 0x1F0U), u16(d0_2 + 0xA0U), u16((d0 & 0xF00U) + 0x100U), u8(0xCU));
}

// P1 0x0A3BE4..0x0A3C87, routine
void CampaignActor::f_0A3BE4() {
    u32 a0{};
    bool carry{};
    u16 d0{};
    u16 v{};
    u32 a0_2{};
    u16 d0_2{};
    u8 d0_3{};
    u8 d0_4{};
    u16 d0_5{};
    byte(0x9DU) = 0U;
    const auto got = f_0034B0();
    a0 = got.a0;
    carry = got.carry;
    if (carry) {
        byte(0x7EU) = 0U;
        return;
    }
    d0 = f_0A3C88(a0);
    v = u16(d0 + d0);
    a0_2 = r32(s16(v + v) + 0xA7EDAU);
    d0_2 = f_0A5CCC();
    d0_3 = u8(difficulty(r32(a0_2 + s16(d0_2))));
    if (d0_3 == 4U || d0_3 == 5U || d0_3 == 6U) {
        if (f_0A5CEC(u8(4U)) == 0U) {
            if (f_0A5CEC(u8(5U)) == 0U) {
                if (f_0A5CEC(u8(6U)) == 0U) {
                    d0_4 = d0_3;
                    goto at_0A3C36;
                }
            }
        }
        d0_5 = u16(rng());
        d0_4 = u8(s16(d0_5) < 0 ? 3U : 2U);
    } else {
        d0_4 = d0_3;
    }
at_0A3C36:
    byte(0x7EU) = d0_4;
}

// P1 0x0A3C88..0x0A3CB5, routine
u16 CampaignActor::f_0A3C88(u32 a0) {
    return u16(s16(r16(a0 + 0x28U)) > 0x190 ? 2U : (s16(r16(a0 + 0x2CU)) < 0x60 ? 1U : 0U));
}

// P1 0x0A3CB6..0x0A3CE7, routine
void CampaignActor::f_0A3CB6() {
    byte(0x9DU) = 0U;
    if (byte(0x7EU) == 8U) {
        byte(0x7EU) = 7U;
        return;
    }
    if (f_0A49AA() != 0U) {
        byte(0x7EU) = 8U;
        return;
    }
    byte(0x7EU) = 7U;
}

// P1 0x0A3CE8..0x0A3D1F, routine
bool CampaignActor::f_0A3CE8() {
    const auto d0 = u16(byte(0x7EU));
    const auto v = u16(d0 + d0);
    const auto v_2 = u16(v + v);
    const auto d0_2 = u16((v_2 & 0xFF00U) | byte(0x9DU));
    const auto v_3 = u16(d0_2 + d0_2);
    const auto a0 = r32(r32(s16(v_2) + 0xA7DDCU) + s16(v_3 + v_3));
    if (a0 == 0xFFFFFFFFU) return true;
    f_FA3D18(a0);
    return false;
}

// P1 0x0A3D20..0x0A3D4F, routine
void CampaignActor::f_0A3D20() {
    const auto d0 = u16(byte(0x7EU));
    const auto v = u16(d0 + d0);
    const auto v_2 = u16(v + v);
    const auto d0_2 = u16((v_2 & 0xFF00U) | byte(0x9DU));
    const auto v_3 = u16(d0_2 + d0_2);
    if (r32(r32(s16(v_2) + 0xA7DDCU) + s16(v_3 + v_3)) == 0xFFFFFFFFU) return;
    byte(0x9DU) = u8(byte(0x9DU) + 1U);
}

// P1 0x0A3D50..0x0A3D7F, routine
void CampaignActor::f_0A3D50(u32 a0) {
    const auto d0 = u16(byte(0x7EU));
    const auto v = u16(d0 + d0);
    const auto a1 = r32(s16(v + v) + 0xA7DDCU);
    auto d0_2 = u16(0U);
    while (ok) {
        const auto v_2 = u16(d0_2 + d0_2);
        if (a0 == r32(a1 + s16(v_2 + v_2))) break;
        d0_2 = u16(d0_2 + 1U);
    }
    byte(0x9DU) = u8(d0_2);
}

// P1 0x0A3D82..0x0A3D8F, routine
void CampaignActor::f_0A3D82() {
    if (!f_0A3CE8()) return;
    f_0A3CB6();
}

// P1 0x0A3D90..0x0A3DDB, routine
void CampaignActor::f_0A3D90() {
    if (s16(r16(r32(lng(0x70U) + 0x76U))) < sword(0x4EU)) return;
    const auto a0 = u32(spawn(0xA3DDCU, 0xEU, 0x1013ECU).a0);
    const auto a1 = lng(0x70U);
    const auto a2 = r32(a1 + 0x76U);
    w32(a0 + 0x84U, r32(a2 + 2U));
    w32(a1 + 0x76U, a2 + 6U);
    const auto v = u8(byte(0x83U) + 1U);
    byte(0x83U) = v;
    w8(a0 + 0x83U, v);
}

// P1 0x0A3DDC..0x0A3DF7, state
void CampaignActor::f_0A3DDC() {
    const auto a0 = u32(spawn(0x906D6U, 0xEU).a0);
    w32(a0 + 0x6CU, lng(0x84U));
    set(0xA3DF8U);
    f_0A3DF8();
}

// P1 0x0A3DF8..0x0A3DF9, state
void CampaignActor::f_0A3DF8() {
}

// P1 0x0A3DFA..0x0A3EB1, routine
void CampaignActor::f_0A3DFA() {
    if (byte(0x7EU) != 1U) {
        const u16 d0 = f_0A5CCC();
        word(0x7CU, u16(difficulty(r32(s16(d0) + 0xA7F66U))));
        const u16 d0_2 = f_0A5CCC();
        byte(0x9CU) = u8(difficulty(r32(s16(d0_2) + 0xA7F76U)));
        const u16 d0_3 = f_0A5CCC();
        word(0x94U, u16(difficulty(r32(s16(d0_3) + 0xA7F86U))));
    } else {
        const u16 d0_4 = f_0A5CCC();
        word(0x7CU, u16(difficulty(r32(s16(d0_4) + 0xA7F26U))));
        const u16 d0_5 = f_0A5CCC();
        byte(0x9CU) = u8(difficulty(r32(s16(d0_5) + 0xA7F36U)));
        const u16 d0_6 = f_0A5CCC();
        word(0x94U, u16(difficulty(r32(s16(d0_6) + 0xA7F46U))));
    }
    f_0A5D62(u16(0x180U), u16(0x100U), u16(0x400U), u8(0xCU));
    f_0A3D20();
}

// P1 0x0A3EB2..0x0A3ED3, routine
void CampaignActor::f_0A3EB2() {
    if (byte(0x7FU) != 0U) return;
    w8(lng(0x70U) + 0x6CU, 2U);
    w8(lng(0x70U) + 0x6DU, 1U);
    f_0A3D20();
}

// P1 0x0A3ED4..0x0A3EE5, routine
void CampaignActor::f_0A3ED4() {
    if (s8(r8(lng(0x70U) + 0x6DU)) >= 0) return;
    f_0A3D20();
}

// P1 0x0A3EE6..0x0A3F7B, routine
void CampaignActor::f_0A3EE6() {
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) {
        f_0A3D50(0xA3FFCU);
        return;
    }
    const auto v = u16(r16(a0 + 0x3CU) - word(0x3CU));
    const auto v_2 = u8(s16(v) < 0 ? 0xFFU : 0U);
    const u16 d0 = f_0A0E3C(v, u16(0x40U), word(0x7CU), u16(0x10U));
    const u32 d0_2 = s16(d0) >= 0 ? u32(s16(d0)) : (u32(s16(d0)) & 0xFFFF0000U) | u16(0U - d0);
    const u32 d0_3 = u16(d0_2) <= word(0x7CU) ? d0_2 : (d0_2 & 0xFFFF0000U) | word(0x7CU);
    lng(0x8CU, u32(s16(s32(d0_3) >= 0 ? d0_3 : 0U - d0_3)) << 8);
    if (word(0x94U) != 0U) {
        word(0x96U, 0x96U);
        word(0x94U, word(0x94U) - 1U);
        byte(0x9FU) = v_2;
        return;
    }
    const auto v_3 = word(0x96U);
    word(0x96U, v_3 - 1U);
    if (s16(v_3 - 1U) >= 0 && s8(byte(0x9FU) ^ v_2) >= 0 && lng(0x8CU) != 0U) {
        byte(0x9FU) = v_2;
        return;
    }
    f_0A3D20();
    byte(0x9FU) = v_2;
}

// P1 0x0A3F7C..0x0A3F8F, routine
void CampaignActor::f_0A3F7C() {
    lng(0x8CU, 0U);
    w8(lng(0x70U) + 0x6DU, 5U);
    f_0A3D20();
}

// P1 0x0A3F90..0x0A3FFB, routine
void CampaignActor::f_0A3F90() {
    if (s8(r8(lng(0x70U) + 0x6DU)) >= 0) return;
    const auto v = u32(byte(0x9CU));
    byte(0x9CU) = u8(v - 1U);
    if (u8(v) == 1U) {
        f_0A3D20();
        return;
    }
    if (byte(0x7EU) != 1U) {
        const u16 d0 = f_0A5CCC();
        word(0x94U, u16(difficulty(r32(s16(d0) + 0xA7F96U))));
        f_0A3D50(0xA403AU);
        return;
    }
    const u16 d0_2 = f_0A5CCC();
    word(0x94U, u16(difficulty(r32(s16(d0_2) + 0xA7F56U))));
    f_0A3D50(0xA3EE6U);
}

// P1 0x0A3FFC..0x0A4015, routine
void CampaignActor::f_0A3FFC() {
    w8(lng(0x70U) + 0x6DU, 2U);
    w8(lng(0x70U) + 0x6CU, 4U);
    f_0A3D20();
}

// P1 0x0A4016..0x0A4027, routine
void CampaignActor::f_0A4016() {
    if (s8(r8(lng(0x70U) + 0x6CU)) >= 0) return;
    f_0A3D20();
}

// P1 0x0A4028..0x0A4031, routine
void CampaignActor::f_0A4028() {
    byte(0x9AU) = 2U;
    f_0A3DFA();
}

// P1 0x0A4032..0x0A4035, routine
void CampaignActor::f_0A4032() {
    f_0A3EB2();
}

// P1 0x0A4036..0x0A4039, routine
void CampaignActor::f_0A4036() {
    f_0A3ED4();
}

// P1 0x0A403A..0x0A4139, routine
void CampaignActor::f_0A403A() {
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) {
        f_0A3D50(0xA4142U);
        return;
    }
    const u32 v = a0 != 0x101494U ? 0xFFU : 0U;
    const auto v_2 = u16(r16(a0 + 0x3CU) - word(0x3CU));
    const auto v_3 = u16(r16(a0 + 0x40U) - word(0x40U) + 0x38U + 0x10U);
    const auto v_4 = u32(byte(0x9AU));
    if (u8(v) != u8(v_4)) byte(0x9AU) = u8(v);
    u8 d0{};
    if (((r16(0x10000EU) & 0xFU) != 0U ? (u8(v) != u8(v_4) ? 0xFFU : 0U) : 0xFFU) == 0U) {
        d0 = byte(0x9BU);
    } else {
        const auto d0_2 = u8(f_0A4F80(v_2, v_3));
        d0 = d0_2;
    }
    const auto d0_3 = u8(sword(0x3CU) >= 0x40 || d0 <= 4U ? u32(d0) : 4U);
    const auto d0_4 = u8(sword(0x3CU) <= 0x100 || d0_3 >= 4U ? u32(d0_3) : 4U);
    byte(0x9BU) = d0_4;
    const auto v_5 = u16(d0_4 & 0xFU);
    const u16 d0_5 = f_0A0E3C(u16(v_2 - ((s16(0U - v_3) * s16(r16(s16(v_5 + v_5) + 0xA7EC8U))) >> 8)), u16(0x40U), word(0x7CU), u16(0x10U));
    const u32 d0_6 = s16(d0_5) >= 0 ? u32(s16(d0_5)) : (u32(s16(d0_5)) & 0xFFFF0000U) | u16(0U - d0_5);
    const u32 d0_7 = u16(d0_6) <= word(0x7CU) ? d0_6 : (d0_6 & 0xFFFF0000U) | word(0x7CU);
    lng(0x8CU, u32(s16(s32(d0_7) >= 0 ? d0_7 : 0U - d0_7)) << 8);
    if (word(0x94U) != 0U) {
        word(0x94U, word(0x94U) - 1U);
        return;
    }
    f_0A3D20();
}

// P1 0x0A413A..0x0A413D, routine
void CampaignActor::f_0A413A() {
    f_0A3F7C();
}

// P1 0x0A413E..0x0A4141, routine
void CampaignActor::f_0A413E() {
    f_0A3F90();
}

// P1 0x0A4142..0x0A4145, routine
void CampaignActor::f_0A4142() {
    f_0A3FFC();
}

// P1 0x0A4146..0x0A4149, routine
void CampaignActor::f_0A4146() {
    f_0A4016();
}

// P1 0x0A414A..0x0A4159, routine
void CampaignActor::f_0A414A() {
    w8(lng(0x70U) + 0x6CU, 2U);
    f_0A3D20();
}

// P1 0x0A415A..0x0A417F, routine
void CampaignActor::f_0A415A() {
    if (s8(r8(lng(0x70U) + 0x6CU)) >= 0) return;
    f_0A5D62(u16(0x280U), u16(0x110U), u16(0x400U), u8(0xCU));
    f_0A3D20();
}

// P1 0x0A4180..0x0A418D, routine
void CampaignActor::f_0A4180() {
    if (byte(0x7FU) != 0U) return;
    f_0A3D20();
}

// P1 0x0A418E..0x0A41E9, routine
void CampaignActor::f_0A418E() {
    w8(lng(0x70U) + 0x6EU, 1U);
    const u16 d0 = f_0A5CCC();
    const auto d0_2 = u16(difficulty(r32(s16(d0) + 0xA7FA6U)));
    const auto v = u16(d0_2 + d0_2);
    const auto v_2 = u16(v + v);
    f_0A6194();
    w16(lng(0x70U) + 0x7EU, r16(s16(v_2) + 0xF3DF2U));
    lng(0x8CU, 0U - (u32(s16(r16(s16(v_2) + 0xF3DF4U))) << 8));
    f_0A3D20();
}

// P1 0x0A41EA..0x0A4227, routine
void CampaignActor::f_0A41EA() {
    if (sword(0x84U) > 0xA0) return;
    w8(lng(0x70U) + 0x6EU, 0U);
    w8(lng(0x70U) + 0x6CU, 4U);
    word(0x88U, word(0x88U) + 0x40U);
    f_0A5D62(u16(0x200U), word(0x88U), u16(0x800U), u8(4U));
    f_0A3D20();
}

// P1 0x0A4228..0x0A4249, routine
void CampaignActor::f_0A4228() {
    if (byte(0x7FU) != 0U) return;
    f_0A5D62(u16(0x200U), u16(0xC0U), u16(0x400U), u8(0xCU));
    f_0A3D20();
}

// P1 0x0A424A..0x0A4257, routine
void CampaignActor::f_0A424A() {
    if (byte(0x7FU) != 0U) return;
    f_0A3D20();
}

// P1 0x0A4258..0x0A4269, routine
void CampaignActor::f_0A4258() {
    if (s8(r8(lng(0x70U) + 0x6CU)) >= 0) return;
    f_0A3D20();
}

// P1 0x0A426A..0x0A4283, routine
void CampaignActor::f_0A426A() {
    f_0A5D62(u16(0x200U), u16(0xE0U), u16(0x400U), u8(0xCU));
    f_0A3D20();
}

// P1 0x0A4284..0x0A429B, routine
void CampaignActor::f_0A4284() {
    if (byte(0x7FU) != 0U) return;
    w8(lng(0x70U) + 0x6CU, 2U);
    f_0A3D20();
}

// P1 0x0A429C..0x0A42B7, routine
void CampaignActor::f_0A429C() {
    if (s8(r8(lng(0x70U) + 0x6CU)) >= 0) return;
    w8(lng(0x70U) + 0x6FU, 1U);
    f_0A3D20();
}

// P1 0x0A42B8..0x0A42DD, routine
void CampaignActor::f_0A42B8() {
    if (s8(r8(lng(0x70U) + 0x6FU)) >= 0) return;
    w8(lng(0x70U) + 0x6FU, 0U);
    w8(lng(0x70U) + 0x6CU, 4U);
    f_0A3D20();
}

// P1 0x0A42DE..0x0A42EF, routine
void CampaignActor::f_0A42DE() {
    if (s8(r8(lng(0x70U) + 0x6CU)) >= 0) return;
    f_0A3D20();
}

// P1 0x0A42F0..0x0A42FF, routine
void CampaignActor::f_0A42F0() {
    w8(lng(0x70U) + 0x6DU, 7U);
    f_0A3D20();
}

// P1 0x0A4300..0x0A4311, routine
void CampaignActor::f_0A4300() {
    if (s8(r8(lng(0x70U) + 0x6DU)) >= 0) return;
    f_0A3D20();
}

// P1 0x0A4312..0x0A432F, routine
void CampaignActor::f_0A4312() {
    if (r8(lng(0x70U) + 0x85U) == 2U) {
        f_0A3D20();
        return;
    }
    w8(lng(0x70U) + 0x6CU, 2U);
    f_0A3D20();
}

// P1 0x0A4330..0x0A4357, routine
void CampaignActor::f_0A4330() {
    const auto a0 = lng(0x70U);
    if (r8(a0 + 0x85U) != 2U) return;
    if (r8(a0 + 0x86U) != 0U) w8(lng(0x70U) + 0x6DU, 2U);
    f_0A3D20();
}

// P1 0x0A4358..0x0A4375, routine
void CampaignActor::f_0A4358() {
    if (r8(lng(0x70U) + 0x86U) != 0U) return;
    w8(lng(0x70U) + 0x6FU, 1U);
    f_0A3D20();
}

// P1 0x0A4376..0x0A4391, routine
void CampaignActor::f_0A4376() {
    if (s8(r8(lng(0x70U) + 0x6FU)) >= 0) return;
    w8(lng(0x70U) + 0x6DU, 1U);
    f_0A3D20();
}

// P1 0x0A4392..0x0A43A3, routine
void CampaignActor::f_0A4392() {
    if (s8(r8(lng(0x70U) + 0x6DU)) >= 0) return;
    f_0A3D20();
}

// P1 0x0A43A4..0x0A43E3, routine
bool CampaignActor::f_0A43A4() {
    const auto d0 = u16(byte(0x7EU));
    const auto v = u16(d0 + d0);
    switch (r32(s16(v + v) + 0xA7EACU)) {
    case 0xA43BAU: {
        return true;
    }
    case 0xA43C0U: {
        if (u8(f_0A5C98()) != 0U) return true;
        if (f_0A5CEC(byte(0x7EU)) == 0U) return true;
        return false;
    }
    default: fail();
    }
    return {};
}

// P1 0x0A43E4..0x0A442D, state
void CampaignActor::f_0A43E4() {
    f_002EA6(u16(0xCBU), u16(0xFFB0U), 0x10D5BEU);
    anim(0xA63DEU, 0x100U);
    palette(0x10CU, 0U);
    word(0x64U, 0x64U);
    word(0x1EU, 0x64U);
    byte(0x13U) |= 4U;
    set(0xA442EU);
    f_0A442E();
}

// P1 0x0A442E..0x0A444D, state
void CampaignActor::f_0A442E() {
    if (r8(lng(0x70U) + 0x87U) != 0U) {
        leave();
        return;
    }
    refresh();
    tick();
}

// P1 0x0A444E..0x0A4457, state
void CampaignActor::f_0A444E() {
    f_0A45D4();
    set(0xA4458U);
    f_0A4458();
}

// P1 0x0A4458..0x0A4461, state
void CampaignActor::f_0A4458() {
    refresh();
    f_0A4632();
}

// P1 0x0A4462..0x0A447F, state
void CampaignActor::f_0A4462() {
    anim(0xA6C2EU, 0x100U);
    f_0A5F2E(u16(0xFFFFU));
    set(0xA4480U);
    f_0A4480();
}

// P1 0x0A4480..0x0A4493, state
void CampaignActor::f_0A4480() {
    refresh();
    f_0A462C();
    tick();
    f_0A4632();
}

// P1 0x0A4494..0x0A44A1, state
void CampaignActor::f_0A4494() {
    f_0A5F2E(u16(0xFFFFU));
    set(0xA44A2U);
    f_0A44A2();
}

// P1 0x0A44A2..0x0A44AB, state
void CampaignActor::f_0A44A2() {
    refresh();
    f_0A4632();
}

// P1 0x0A44AC..0x0A44C1, state
void CampaignActor::f_0A44AC() {
    anim(0xA6B38U, 0x100U);
    set(0xA44C2U);
    f_0A44C2();
}

// P1 0x0A44C2..0x0A44E1, state
void CampaignActor::f_0A44C2() {
    refresh();
    f_0A462C();
    if (!tick()) {
        f_0A4632();
        return;
    }
    f_0A5F2E(u16(3U));
    f_0A4632();
}

// P1 0x0A44E2..0x0A44F7, state
void CampaignActor::f_0A44E2() {
    anim(0xA6BC2U, 0x100U);
    set(0xA44F8U);
    f_0A44F8();
}

// P1 0x0A44F8..0x0A450B, state
void CampaignActor::f_0A44F8() {
    refresh();
    f_0A462C();
    tick();
    f_0A4632();
}

// P1 0x0A450C..0x0A4539, state
void CampaignActor::f_0A450C() {
    refresh();
    f_0A462C();
    tick();
    if ((r8(lng(0x70U) + 0x6DU) & 0x7FU) != 0U) {
        f_0A4632();
        return;
    }
    set(0xA453AU);
    f_0A4632();
}

// P1 0x0A453A..0x0A456B, state
void CampaignActor::f_0A453A() {
    refresh();
    f_0A462C();
    tick();
    const auto a0 = lng(0x70U);
    if (r8(a0 + 0x85U) == 0U) {
        f_0A4596();
        return;
    }
    if (r8(a0 + 0x85U) != 2U) {
        f_0A4632();
        return;
    }
    set(0xA456CU);
    f_0A4632();
}

// P1 0x0A456C..0x0A4581, state
void CampaignActor::f_0A456C() {
    anim(0xA6BD6U, 0x100U);
    set(0xA4582U);
    f_0A4582();
}

// P1 0x0A4582..0x0A4595, state
void CampaignActor::f_0A4582() {
    refresh();
    f_0A462C();
    if (!tick()) {
        f_0A459E();
        return;
    }
    f_0A4596();
}

// P1 0x0A4596..0x0A459D, routine
void CampaignActor::f_0A4596() {
    f_0A5F2E(u16(0U));
    f_0A459E();
}

// P1 0x0A459E..0x0A45A1, routine
void CampaignActor::f_0A459E() {
    f_0A4632();
}

// P1 0x0A45A2..0x0A45BF, state
void CampaignActor::f_0A45A2() {
    anim(0xA6C50U, 0x100U);
    f_0A5F2E(u16(0xFFFFU));
    set(0xA45C0U);
    f_0A45C0();
}

// P1 0x0A45C0..0x0A45D3, state
void CampaignActor::f_0A45C0() {
    refresh();
    f_0A462C();
    tick();
    f_0A4632();
}

// P1 0x0A45D4..0x0A462B, routine
void CampaignActor::f_0A45D4() {
    w8(lng(0x70U) + 0x85U, 0U);
    word(0x64U, 0x64U);
    word(0x1EU, 0x64U);
    palette(0xD7U, 0U);
    palette(0xD8U, 0U);
    palette(0x10BU, 0U);
    flash_palette(0xDBU);
    f_003076(u16(0U), u16(0xFFC8U));
}

// P1 0x0A462C..0x0A4631, routine
void CampaignActor::f_0A462C() {
    f_002DD6();
}

// P1 0x0A4632..0x0A4693, routine
void CampaignActor::f_0A4632() {
    const auto a0 = lng(0x6CU);
    if ((r8(a0 + 0x13U) & 4U) == 0U) {
        byte(0x13U) &= 0xFBU;
    } else {
        byte(0x13U) |= 4U;
    }
    w16(a0 + 0x26U, r16(a0 + 0x26U));
    if (r8(lng(0x70U) + 0x85U) == 0U) {
        f_0A5EEE();
        return;
    }
    const u32 v = (word(0x84U) + 0x180U) & 0x3FFFU;
    word(0x84U, v);
    const auto v_2 = u16((v >> 8) - 0x20U);
    fade_palette_slot(byte(0x18U), 0xD9U, s16(v_2) >= 0 ? u8(v_2) : u8(0U - v_2));
    f_0A5EEE();
}

// P1 0x0A4694..0x0A46C1, state
void CampaignActor::f_0A4694() {
    f_003076(u16(0U), u16(0xFFC8U));
    palette(0x176U, 0U);
    word(0x64U, 0xC8U);
    word(0x1EU, 0xC8U);
    set(0xA46C2U);
    f_0A46C2();
}

// P1 0x0A46C2..0x0A46C5, state
void CampaignActor::f_0A46C2() {
    f_0A4772();
}

// P1 0x0A46C6..0x0A46CF, state
void CampaignActor::f_0A46C6() {
    refresh();
    f_0A4772();
}

// P1 0x0A46D0..0x0A46E5, state
void CampaignActor::f_0A46D0() {
    word(0x84U, r16(lng(0x70U) + 0x7EU));
    word(0x86U, word(0x84U));
    set(0xA46E6U);
    f_0A46E6();
}

// P1 0x0A46E6..0x0A46FD, state
void CampaignActor::f_0A46E6() {
    refresh();
    const auto v = word(0x86U);
    word(0x86U, v - 1U);
    if (s16(v) > 1) {
        f_0A4772();
        return;
    }
    set(0xA46FEU);
    f_0A4772();
}

// P1 0x0A46FE..0x0A4713, state
void CampaignActor::f_0A46FE() {
    anim(0xA73F8U, 0x100U);
    set(0xA4714U);
    f_0A4714();
}

// P1 0x0A4714..0x0A476B, state
void CampaignActor::f_0A4714() {
    refresh();
    if (!tick()) {
        f_0A4772();
        return;
    }
    word(0x86U, word(0x84U));
    const auto got = spawn(0xA4776U, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) {
        w32(a0 + 0x6CU, lng(0x6CU));
        w32(a0 + 0x70U, lng(0x70U));
        w8(a0 + 0x7EU, byte(0x7EU));
    }
    place(a0, 0U, 0U);
    set(0xA46E6U);
    f_0A4772();
}

// P1 0x0A476C..0x0A4771, state
void CampaignActor::f_0A476C() {
    leave();
}

// P1 0x0A4772..0x0A4775, routine
void CampaignActor::f_0A4772() {
    f_0A5EEE();
}

// P1 0x0A4776..0x0A47CF, state
void CampaignActor::f_0A4776() {
    anim(0xA7422U, 0x100U);
    palette(0x169U, 0U);
    word(0x64U, 0xC8U);
    word(0x1EU, 0xC8U);
    byte(0x13U) |= 0x20U;
    lng(0x30U, 0U);
    lng(0x34U, 0xFFFE0000U);
    const u16 d0 = f_0A5CCC();
    word(0x4EU, u16(difficulty(r32(s16(d0) + 0xA80BEU))));
    set(0xA47D0U);
    f_0A47D0();
}

// P1 0x0A47D0..0x0A4843, state
void CampaignActor::f_0A47D0() {
    lng(0x34U, lng(0x34U) - 0x4000U);
    collide_surface();
    tick();
    if (offscreen(0xA7DD4U)) {
        leave();
        return;
    }
    if (u16(u32(strike(0xA7D9CU).hit_class)) != 0U) set(0xA4844U);
    if (hurt()) {
        byte(0x58U) = 0U;
        if (bit(0x14U, 7U)) set(0xA4844U);
    }
    if (!bit(0x13U, 7U)) return;
    set(0xA4844U);
}

// P1 0x0A4844..0x0A486D, state
void CampaignActor::f_0A4844() {
    sound(0x1022U);
    release_palettes();
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    lng(0x50U, 0U);
    f_0051F6();
}

// P1 0x0A486E..0x0A4881, state
void CampaignActor::f_0A486E() {
    f_003076(u16(0U), u16(0xFFC8U));
    set(0xA4882U);
    f_0A4882();
}

// P1 0x0A4882..0x0A4885, state
void CampaignActor::f_0A4882() {
    f_0A48B8();
}

// P1 0x0A4886..0x0A488F, state
void CampaignActor::f_0A4886() {
    refresh();
    f_0A48B8();
}

// P1 0x0A4890..0x0A489D, state
void CampaignActor::f_0A4890() {
    f_0A48BC();
    word(0x84U, 0U);
    set(0xA489EU);
    f_0A489E();
}

// P1 0x0A489E..0x0A48B7, state
void CampaignActor::f_0A489E() {
    refresh();
    if (!f_0A4930()) {
        f_0A48B8();
        return;
    }
    f_0A5F2E(u16(0U));
    f_0A48B8();
}

// P1 0x0A48B8..0x0A48BB, routine
void CampaignActor::f_0A48B8() {
    f_0A5EEE();
}

// P1 0x0A48BC..0x0A492F, routine
void CampaignActor::f_0A48BC() {
    byte(0x86U) = 0U;
    if (byte(0x7EU) == 4U) {
        const u16 d0_2 = f_0A5CCC();
        byte(0x87U) = u8(difficulty(r32(s16(d0_2) + 0xA7FF6U)));
        return;
    }
    if (byte(0x7EU) == 5U) {
        byte(0x87U) = 1U;
        return;
    }
    if (byte(0x7EU) == 6U) {
        const u16 d0 = f_0A5CCC();
        byte(0x87U) = u8(difficulty(r32(s16(d0) + 0xA8086U)));
        return;
    }
    if (byte(0x7EU) != 8U) return;
    byte(0x87U) = f_0A49AA();
}

// P1 0x0A4930..0x0A49A9, routine
bool CampaignActor::f_0A4930() {
    const auto v = u32(word(0x84U));
    word(0x84U, v - 1U);
    if (u16(v) >= 1U) return false;
    const auto v_2 = u32(byte(0x86U));
    if (u8(v_2) >= byte(0x87U)) return true;
    byte(0x86U) = u8(v_2 + 1U);
    word(0x84U, 0x3CU);
    const auto a0 = u32(spawn(0xA5020U, 0x1DU, 0x1013ECU).a0);
    w32(a0 + 0x6CU, lng(0x6CU));
    w32(a0 + 0x70U, lng(0x70U));
    w8(a0 + 0x7EU, byte(0x7EU));
    w8(a0 + 0x67U, byte(0x7EU) - 3U);
    w8(a0 + 0x9EU, byte(0x86U));
    f_002EAA(u16(0U), u16(0xFFD0U), a0 + 0x28U, a + 0x28U);
    return false;
}

// P1 0x0A49AA..0x0A49D5, routine
u8 CampaignActor::f_0A49AA() {
    const u16 d0 = f_0A5CCC();
    const auto d0_2 = u8(difficulty(r32(s16(d0) + 0xA810EU)));
    const u8 d0_3 = f_0A5CEC(u8(8U));
    const auto v = u8(d0_2 - d0_3);
    return u8(s8(v) >= 0 ? u32(v) : 0U);
}

// P1 0x0A49D6..0x0A4A33, state
void CampaignActor::f_0A49D6() {
    palette(0xD7U, 0U);
    palette(0xE7U, 0U);
    palette(0x109U, 0U);
    flash_palette(0xDAU);
    word(0x64U, 0x12CU);
    word(0x1EU, 0x12CU);
    f_003076(u16(0U), u16(0xFFC8U));
    w8(lng(0x70U) + 0x86U, 0U);
    set(0xA4A34U);
    f_0A4A34();
}

// P1 0x0A4A34..0x0A4A3D, state
void CampaignActor::f_0A4A34() {
    refresh();
    f_0A4D96();
}

// P1 0x0A4A3E..0x0A4A4D, state
void CampaignActor::f_0A4A3E() {
    w8(lng(0x6CU) + 0x9EU, 0U);
    set(0xA4A4EU);
    f_0A4A4E();
}

// P1 0x0A4A4E..0x0A4A5D, state
void CampaignActor::f_0A4A4E() {
    byte(0x5AU) = 0U;
    refresh();
    f_0A4D96();
}

// P1 0x0A4A5E..0x0A4A6D, state
void CampaignActor::f_0A4A5E() {
    w8(lng(0x6CU) + 0x9EU, 0U);
    set(0xA4A6EU);
    f_0A4A6E();
}

// P1 0x0A4A6E..0x0A4A91, state
void CampaignActor::f_0A4A6E() {
    refresh();
    if ((r8(lng(0x70U) + 0x6CU) & 0x7FU) != 3U) {
        f_0A4D96();
        return;
    }
    set(0xA4A92U);
    f_0A4D96();
}

// P1 0x0A4A92..0x0A4AAD, state
void CampaignActor::f_0A4A92() {
    anim(0xA6C6AU, 0x100U);
    byte(0x12U) = byte(0x17U);
    set(0xA4AAEU);
    f_0A4AAE();
}

// P1 0x0A4AAE..0x0A4ACD, state
void CampaignActor::f_0A4AAE() {
    refresh();
    f_0A4D90();
    if (!tick()) {
        f_0A4D96();
        return;
    }
    f_0A5F2E(u16(3U));
    f_0A4D96();
}

// P1 0x0A4ACE..0x0A4ADD, state
void CampaignActor::f_0A4ACE() {
    w8(lng(0x6CU) + 0x9EU, 0U);
    set(0xA4ADEU);
    f_0A4ADE();
}

// P1 0x0A4ADE..0x0A4B0F, state
void CampaignActor::f_0A4ADE() {
    const auto a0 = lng(0x70U);
    if (r8(a0 + 0x86U) == 0U) {
        f_0A4B4A();
        return;
    }
    if (r8(a0 + 0x86U) == 2U) set(0xA4B10U);
    refresh();
    f_0A4D90();
    tick();
    f_0A4D96();
}

// P1 0x0A4B10..0x0A4B35, state
void CampaignActor::f_0A4B10() {
    anim(0xA6D12U, 0x100U);
    byte(0x12U) = byte(0x17U);
    w8(lng(0x6CU) + 0x9EU, 0U);
    set(0xA4B36U);
    f_0A4B36();
}

// P1 0x0A4B36..0x0A4B49, state
void CampaignActor::f_0A4B36() {
    refresh();
    f_0A4D90();
    if (!tick()) {
        f_0A4B58();
        return;
    }
    f_0A4B4A();
}

// P1 0x0A4B4A..0x0A4B57, routine
void CampaignActor::f_0A4B4A() {
    byte(0x5AU) = 0U;
    f_0A5F2E(u16(0U));
    f_0A4B58();
}

// P1 0x0A4B58..0x0A4B5B, routine
void CampaignActor::f_0A4B58() {
    f_0A4D96();
}

// P1 0x0A4B5C..0x0A4B61, state
void CampaignActor::f_0A4B5C() {
    byte(0x13U) |= 4U;
    f_0A4B62();
}

// P1 0x0A4B62..0x0A4B87, state
void CampaignActor::f_0A4B62() {
    anim(0xA6CFEU, 0x100U);
    byte(0x12U) = byte(0x17U);
    w8(lng(0x6CU) + 0x9EU, 0U);
    set(0xA4B88U);
    f_0A4B88();
}

// P1 0x0A4B88..0x0A4B9B, state
void CampaignActor::f_0A4B88() {
    refresh();
    f_0A4D90();
    tick();
    f_0A4D96();
}

// P1 0x0A4B9C..0x0A4BC5, state
void CampaignActor::f_0A4B9C() {
    anim(0xA6DBAU, 0x100U);
    byte(0x12U) = byte(0x18U);
    w8(lng(0x6CU) + 0x9EU, 1U);
    byte(0x5EU) = 0U;
    set(0xA4BC6U);
    f_0A4BC6();
}

// P1 0x0A4BC6..0x0A4BF5, state
void CampaignActor::f_0A4BC6() {
    refresh();
    byte(0x5AU) = 0U;
    tick();
    if (byte(0x5EU) == 0U) {
        f_0A4D96();
        return;
    }
    w8(lng(0x6CU) + 0x9EU, 0U);
    f_0A5F2E(u16(3U));
    f_0A4D96();
}

// P1 0x0A4BF6..0x0A4C71, state
void CampaignActor::f_0A4BF6() {
    anim(0xA63EAU, 0x100U);
    word(0x64U, 0x12CU);
    word(0x1EU, 0x12CU);
    const auto got = spawn(0xA4D9AU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) {
        w32(a0 + 0x6CU, lng(0x6CU));
        w32(a0 + 0x70U, lng(0x70U));
        w8(a0 + 0x7EU, byte(0x7EU));
    }
    place(a0, 0U, 0U);
    w8(lng(0x6CU) + 0x9EU, 1U);
    const u16 d0 = f_0A5CCC();
    word(0x84U, u16(difficulty(r32(s16(d0) + 0xA80CEU))));
    byte(0x86U) = 0U;
    set(0xA4C72U);
    f_0A4C72();
}

// P1 0x0A4C72..0x0A4C95, state
void CampaignActor::f_0A4C72() {
    const auto v = word(0x84U);
    word(0x84U, v - 1U);
    if (s16(v - 1U) < 0) set(0xA4C96U);
    refresh();
    byte(0x5AU) = 0U;
    tick();
    f_0A4D96();
}

// P1 0x0A4C96..0x0A4CCD, state
void CampaignActor::f_0A4C96() {
    anim(0xA6430U, 0x100U);
    const u16 d0 = f_0A5CCC();
    word(0x84U, u16(difficulty(r32(s16(d0) + 0xA80DEU))));
    byte(0x86U) = 1U;
    byte(0x88U) = 0U;
    set(0xA4CCEU);
    f_0A4CCE();
}

// P1 0x0A4CCE..0x0A4D05, state
void CampaignActor::f_0A4CCE() {
    if (byte(0x88U) != 0U) strike(0xA7DACU);
    const auto v = word(0x84U);
    word(0x84U, v - 1U);
    if (s16(v - 1U) < 0) set(0xA4D06U);
    refresh();
    byte(0x5AU) = 0U;
    tick();
    f_0A4D96();
}

// P1 0x0A4D06..0x0A4D21, state
void CampaignActor::f_0A4D06() {
    anim(0xA64ACU, 0x100U);
    byte(0x86U) = 2U;
    set(0xA4D22U);
    f_0A4D22();
}

// P1 0x0A4D22..0x0A4D4D, state
void CampaignActor::f_0A4D22() {
    refresh();
    byte(0x5AU) = 0U;
    if (!tick()) {
        f_0A4D96();
        return;
    }
    f_0A5F2E(u16(3U));
    stop_sound(0x10D2U);
    f_0A4D96();
}

// P1 0x0A4D4E..0x0A4D79, state
void CampaignActor::f_0A4D4E() {
    anim(0xA63EAU, 0x100U);
    word(0x64U, 0x12CU);
    word(0x1EU, 0x12CU);
    w8(lng(0x6CU) + 0x9EU, 1U);
    set(0xA4D7AU);
    f_0A4D7A();
}

// P1 0x0A4D7A..0x0A4D8F, state
void CampaignActor::f_0A4D7A() {
    refresh();
    byte(0x5AU) = 0U;
    tick();
    f_0A4D96();
}

// P1 0x0A4D90..0x0A4D95, routine
void CampaignActor::f_0A4D90() {
    f_002DD6();
}

// P1 0x0A4D96..0x0A4D99, routine
void CampaignActor::f_0A4D96() {
    f_0A5EEE();
}

// P1 0x0A4D9A..0x0A4DC9, state
void CampaignActor::f_0A4D9A() {
    palette(0x109U, 0U);
    word(0x64U, 0x64U);
    word(0x1EU, 0x64U);
    byte(0x86U) = 0xFFU;
    byte(0x87U) = 0U;
    word(0x2CU, 0x30U);
    set(0xA4DCAU);
    f_0A4DCA();
}

// P1 0x0A4DCA..0x0A4E2B, state
void CampaignActor::f_0A4DCA() {
    if ((r8(lng(0x70U) + 0x84U) & 2U) != 0U) {
        leave();
        return;
    }
    const auto v = u32(r8(lng(0xCU) + 0x86U));
    if (u8(v) != byte(0x86U)) {
        byte(0x86U) = u8(v);
        const auto v_2 = u16(v + v);
        anim(r32(s16(v_2 + v_2) + 0xA6674U), 0x100U);
    }
    refresh();
    tick();
    if (byte(0x87U) == 0U) return;
    leave();
}

// P1 0x0A4E2C..0x0A4E87, state
void CampaignActor::f_0A4E2C() {
    f_003076(u16(0U), u16(0U));
    f_0A4F0C();
    palette(0xE8U, 0U);
    palette(0xE9U, 0U);
    if (byte(0x7EU) != 0U) {
        word(0x64U, 0x12CU);
        word(0x1EU, 0x12CU);
    } else {
        word(0x64U, 0x64U);
        word(0x1EU, 0x64U);
    }
    byte(0x86U) = 0U;
    set(0xA4E88U);
    f_0A4E88();
}

// P1 0x0A4E88..0x0A4EB5, state
void CampaignActor::f_0A4E88() {
    refresh();
    if (tick()) {
        w8(lng(0xCU) + 0x5EU, 1U);
        leave_with_children();
        return;
    }
    if (byte(0x86U) == 0U) return;
    f_0A4EB6();
}

// P1 0x0A4EB6..0x0A4F0B, routine
void CampaignActor::f_0A4EB6() {
    const auto v = word(0x84U);
    const auto d2 = r16(s16(v + v) + 0xA7EC8U);
    auto d1 = u16((r16(0x10000EU) & 1U) + 1U);
    while (ok) {
        const auto kept = lng(0x3CU);
        const auto kept_2 = lng(0x40U);
        word(0x3CU, word(0x3CU) + (s16(s16(d2) * s16(d1)) >> 4));
        word(0x40U, word(0x40U) - (d1 << 4));
        strike(0xA7DBCU);
        lng(0x40U, kept_2);
        lng(0x3CU, kept);
        const auto v_2 = u16(d1 + 2U);
        if (v_2 >= 0xAU) break;
        d1 = v_2;
    }
}

// P1 0x0A4F0C..0x0A4F7F, routine
void CampaignActor::f_0A4F0C() {
    if (byte(0x7EU) == 0U) {
        anim(0xA730CU, 0x100U);
        return;
    }
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    u16 d0_2{};
    if (!carry) {
        const u16 d0 = f_0A4F80(u16(r16(a0 + 0x3CU) - word(0x3CU)), u16(r16(a0 + 0x40U) - word(0x40U)));
        d0_2 = d0;
    } else {
        d0_2 = u16(4U);
    }
    word(0x84U, d0_2);
    u16 d0_3{};
    if (s16(d0_2 - 4U) >= 0) {
        byte(0x13U) |= 1U;
        d0_3 = u16(d0_2 - 4U);
    } else {
        byte(0x13U) &= 0xFEU;
        d0_3 = u16(0U - (d0_2 - 4U));
    }
    const auto v = u16(d0_3 + d0_3);
    anim(r32(s16(v + v) + 0xA72CAU), 0x100U);
}

// P1 0x0A4F80..0x0A4FC7, routine
u16 CampaignActor::f_0A4F80(u16 d0, u16 d1) {
    const auto d0_2 = u8(heading(d0, d1));
    const auto v = u8((u8(d0_2 + 4U) >> 3) - 8U);
    const auto flag = byte(0x7EU) != 1U;
    const auto d2 = u8(flag ? 0x14U : 0x11U);
    const auto d1_2 = u8(flag ? 0xCU : 0xFU);
    const u8 d0_3 = d1_2 <= v ? v : d1_2;
    const auto v_2 = u8((d2 >= d0_3 ? d0_3 : d2) - 0xCU);
    if (v_2 <= 8U) return u16(v_2);
    fail("trap");
    return {};
}

// P1 0x0A4FDC..0x0A5011, state
void CampaignActor::f_0A4FDC() {
    word(0x2CU, 0x30U);
    palette(0xE8U, 0U);
    word(0x64U, 0x190U);
    word(0x1EU, 0x190U);
    anim(0xA72DEU, 0x100U);
    set(0xA5012U);
    f_0A5012();
}

// P1 0x0A5012..0x0A501F, state
void CampaignActor::f_0A5012() {
    refresh();
    tick();
}

// P1 0x0A5020..0x0A5029, state
void CampaignActor::f_0A5020() {
    f_0A570E();
    set(0xA502AU);
    f_0A502A();
}

// P1 0x0A502A..0x0A5043, state
void CampaignActor::f_0A502A() {
    refresh();
    if (!tick()) {
        f_0A5818();
        return;
    }
    set(0xA5044U);
    f_0A5818();
}

// P1 0x0A5044..0x0A50AF, state
void CampaignActor::f_0A5044() {
    f_00305A();
    refresh();
    anim(0xA76DEU, 0x100U);
    lng(0x50U, 0xA7D2CU);
    byte(0x99U) = f_0A5878();
    u32 d5_2{};
    if (byte(0x7EU) == 4U) {
        const u16 d0 = f_0A5CCC();
        const auto d0_2 = u32(difficulty(r32(s16(d0) + 0xA7FB6U)));
        if (u16(d0_2) > 3U) {
            fail("trap");
            return;
        }
        const auto v = u16(d0_2 + d0_2);
        const auto v_2 = u16(v + v);
        const auto carry = f_0A6194();
        const u32 a0 = carry ? 0xF54CEU : 0xF3E34U;
        word(0x94U, r16(a0 + s16(v_2)));
        word(0x96U, r16(a0 + 2U + s16(v_2)));
        const u16 d0_3 = f_0A5CCC();
        word(0x8CU, u16(difficulty(r32(s16(d0_3) + 0xA7FD6U))));
        const u16 d0_4 = f_0A5CCC();
        const auto got = difficulty(r32(s16(d0_4) + 0xA7FC6U));
        const auto d0_5 = u8(got);
        const auto d5 = u32(u32(r8(r32(s16(d0_4) + 0xA7FC6U) + 1U)));
        byte(0x9BU) = d0_5;
        d5_2 = d5;
    } else {
        if (byte(0x7EU) == 5U) {
            const u16 d0_6 = f_0A5CCC();
            byte(0x9BU) = u8(difficulty(r32(s16(d0_6) + 0xA8016U)));
            f_0A5274();
            return;
        }
        if (byte(0x7EU) == 6U) {
            const u16 d0_7 = f_0A5CCC();
            const auto d0_8 = u32(difficulty(r32(s16(d0_7) + 0xA8046U)));
            if (u16(d0_8) > 3U) {
                fail("trap");
                return;
            }
            const auto v_3 = u16(d0_8 + d0_8);
            const auto v_4 = u16(v_3 + v_3);
            const auto carry_2 = f_0A6194();
            const u32 a0_2 = carry_2 ? 0xF5C06U : 0xF456CU;
            word(0x94U, r16(a0_2 + s16(v_4)));
            word(0x96U, r16(a0_2 + 2U + s16(v_4)));
            const u16 d0_9 = f_0A5CCC();
            word(0x8CU, u16(difficulty(r32(s16(d0_9) + 0xA8066U))));
            const u16 d0_10 = f_0A5CCC();
            const auto got_2 = difficulty(r32(s16(d0_10) + 0xA8056U));
            const auto d0_11 = u8(got_2);
            const auto d5_3 = u32(u32(r8(r32(s16(d0_10) + 0xA8056U) + 1U)));
            byte(0x9BU) = d0_11;
            d5_2 = d5_3;
        } else {
            const u16 d0_12 = f_0A5CCC();
            const auto d0_13 = u32(difficulty(r32(s16(d0_12) + 0xA80EEU)));
            if (u16(d0_13) > 3U) {
                fail("trap");
                return;
            }
            const auto v_5 = u16(d0_13 + d0_13);
            const auto v_6 = u16(v_5 + v_5);
            const auto carry_3 = f_0A6194();
            const u32 a0_3 = carry_3 ? 0xF60D0U : 0xF4A36U;
            word(0x94U, r16(a0_3 + s16(v_6)));
            word(0x96U, r16(a0_3 + 2U + s16(v_6)));
            const u16 d0_14 = f_0A5CCC();
            word(0x8CU, u16(difficulty(r32(s16(d0_14) + 0xA811EU))));
            const u16 d0_15 = f_0A5CCC();
            const auto got_3 = difficulty(r32(s16(d0_15) + 0xA80FEU));
            const auto d0_16 = u8(got_3);
            const auto d5_4 = u32(u32(r8(r32(s16(d0_15) + 0xA80FEU) + 1U)));
            byte(0x9BU) = d0_16;
            d5_2 = d5_4;
        }
    }
    f_0A553C();
    byte(0x98U) = 0x80U;
    const auto got_4 = f_0032A8(byte(0x99U));
    const u32 a0_4 = got_4.a0;
    const auto carry_4 = got_4.carry;
    if (!carry_4) {
        f_0A5274();
        return;
    }
    f_0A5406(d5_2, a0_4);
    f_0A5274();
}

// P1 0x0A5274..0x0A52AD, state
void CampaignActor::f_0A5274() {
    const u16 d0 = f_0A5CCC();
    const auto got = difficulty(r32(s16(d0) + 0xA8026U));
    const auto d0_2 = u16(got);
    const auto d5 = u32(u32(r8(r32(s16(d0) + 0xA8026U) + 1U)));
    word(0x8CU, d0_2);
    if (s8(u8(rng())) < 0) {
        byte(0x9DU) &= 0xFEU;
        set(0xA52AEU);
        f_0A52AE(d5);
        return;
    }
    byte(0x9DU) |= 1U;
    set(0xA52AEU);
    f_0A52AE(d5);
}

// P1 0x0A52AE..0x0A52F9, state
void CampaignActor::f_0A52AE(u32 d5) {
    if (f_0A52FA()) set(0xA55C8U);
    const auto got = f_0032A8(byte(0x99U));
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) {
        if (byte(0x7EU) != 5U) {
            f_0A53C4(d5, a0);
        } else {
            f_0A5352(a0);
        }
    } else {
        set(0xA5672U);
    }
    advance();
    tick();
    f_0A5818();
}

// P1 0x0A52FA..0x0A5351, routine
bool CampaignActor::f_0A52FA() {
    if (word(0x8CU) != 0U) {
        word(0x8CU, word(0x8CU) - 1U);
        return false;
    }
    if (byte(0x7EU) != 5U) {
        word(0x8EU, 0x5AU);
        return true;
    }
    const auto v = word(0x8EU);
    word(0x8EU, v - 1U);
    if (s16(v - 1U) < 0) {
        word(0x8EU, 0x5AU);
        return true;
    }
    const auto got = f_0032A8(byte(0x99U));
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    const auto v_2 = u16(peek16(a0 + 0x3CU) - word(0x3CU));
    if (!carry || (s16(v_2) >= 0 ? v_2 : u16(0U - v_2)) < 0x30U) return false;
    word(0x8EU, 0x5AU);
    return true;
}

// P1 0x0A5352..0x0A53C3, routine
void CampaignActor::f_0A5352(u32 a0) {
    const auto v = word(0x90U);
    const auto v_2 = u16(r16(a0 + 0x3CU) + (!bit(0x9DU, 1U) ? v : 0U - v));
    if (s16(v_2) > 0x130) byte(0x9DU) |= 2U;
    if (s16(v_2) < 0x10) byte(0x9DU) &= 0xFDU;
    const auto v_3 = word(0x90U);
    const auto v_4 = r16(a0 + 0x40U);
    const auto got = f_0A5EBC(u16(r16(a0 + 0x3CU) + (!bit(0x9DU, 1U) ? v_3 : 0U - v_3)), !bit(0x9DU, 0U) ? u16(v_4 + 8U) : u16(v_4 + 0x1CU));
    const u16 d0 = got.d0;
    const u16 d1 = got.d1;
    f_0A5D62(d0, d1, u16(0x600U), u8(0xCU));
}

// P1 0x0A53C4..0x0A5405, routine
void CampaignActor::f_0A53C4(u32 d5, u32 a0) {
    if ((r16(0x10000EU) & 0xFU) == (byte(0x9EU) & 0xFU)) f_0A5406(d5, a0);
    const auto got = f_0A54B4(a0);
    const u16 d0 = got.d0;
    const u16 d1 = got.d1;
    f_0A5D62(d0, d1, u16(0x600U), u8(0xCU));
    if ((u8(rng()) & 0x1FU) != 0U) return;
    f_0A553C();
}

// P1 0x0A5406..0x0A54B3, routine
void CampaignActor::f_0A5406(u32 d5, u32 a0) {
    const auto v = r16(a0 + 0x3CU);
    const u32 d5_2 = s16(v) <= 0xF0 ? (d5 & 0xFFFF0000U) | 0x1FFU : (d5 & 0xFFFF0000U) | 0x1E0U;
    const u32 d5_3 = s16(v) >= 0x50 ? d5_2 : (d5_2 & 0xFFFF0000U) | (d5_2 & 0xFU);
    const auto v_2 = word(0x3CU);
    const u32 d5_4 = s16(v_2) <= 0x110 ? d5_3 : (d5_3 & 0xFFFF0000U) | (d5_3 & 0x1E0U);
    const u32 d5_5 = s16(v_2) >= 0x30 ? d5_4 : (d5_4 & 0xFFFF0000U) | (d5_4 & 0xFU);
    const u32 d5_6 = sword(0x40U) <= 0x1D0 ? d5_5 : (d5_5 & 0xFFFF0000U) | (d5_5 & 0x183U);
    const u32 d5_7 = byte(0x9AU) == 0U ? d5_6 : (d5_6 & 0xFFFF0000U) | (d5_6 & 0x1C7U);
    const auto d0 = u8(heading(u16(r16(a0 + 0x3CU) - word(0x3CU)), u16(r16(a0 + 0x40U) + 0x10U - word(0x40U))));
    const u8 d0_2 = f_0A5518(d0);
    auto d0_3 = u16(8U);
    auto d6 = u8(0U);
    while (ok) {
        u8 d6_2{};
        if ((shr(u16(d5_7) != 0U ? d5_7 : (d5_7 & 0xFFFF0000U) | 0x1FFU, d0_3 & 0x1FU) & 1U) == 0U) {
            d6_2 = d6;
        } else {
            const u8 d2 = f_0A554C(u8(d0_3), d0_2);
            if (d6 >= d2) {
                d6_2 = d6;
            } else {
                byte(0x98U) = u8(d0_3);
                d6_2 = d2;
            }
        }
        if (d0_3 < 1U) break;
        d0_3 = u16(d0_3 - 1U);
        d6 = d6_2;
    }
    byte(0x98U) = f_0A5536(byte(0x98U));
}

// P1 0x0A54B4..0x0A5517, routine
auto CampaignActor::f_0A54B4(u32 a0) -> R0A54B4 {
    const auto v = u16(r16(a0 + 0x3CU) - word(0x3CU));
    const auto v_2 = u16(r16(a0 + 0x40U) + 0x10U - word(0x40U));
    const u16 d0 = f_2E05A0(v, v_2);
    const u32 v_3 = d0 & 0xFFF0U;
    const auto v_4 = u32(word(0x96U));
    const u16 d0_2 = u16(v_3) >= u16(v_4) ? u16(v_3) : u16(v_4);
    const auto v_5 = u32(word(0x94U));
    const auto got = polar(((d0_2 <= u16(v_5) ? d0_2 : v_5) << 16) >> 8, byte(0x98U));
    const auto d0_3 = u32(got.x);
    const auto d1 = u32(got.y);
    return {u16(v - (s32(d0_3) >> 8) + word(0x28U)), u16(v_2 - (s32(d1) >> 8) + word(0x2CU))};
}

// P1 0x0A5518..0x0A5525, routine
u8 CampaignActor::f_0A5518(u8 d0) {
    return r8(((u8(d0 + 8U) >> 4) & 0xFU) + 0xA5526U);
}

// P1 0x0A5536..0x0A553B, routine
u8 CampaignActor::f_0A5536(u8 d0) {
    return u8((d0 + 8U) << 4);
}

// P1 0x0A553C..0x0A554B, routine
void CampaignActor::f_0A553C() {
    byte(0x9FU) = u8(u8(rng()) & 3U);
}

// P1 0x0A554C..0x0A5563, routine
u8 CampaignActor::f_0A554C(u8 d0, u8 d1) {
    const auto v = u8(d1 - d0);
    const auto v_2 = u32(s8(v) >= 0 ? v : u8(0U - v));
    if (u16(v_2) > 8U) {
        fail("trap");
        return {};
    }
    const auto v_3 = u32((byte(0x9EU) & 1U) != 0U ? d0 : u8(0U - (d0 - 8U)));
    if (u16(v_3) <= 8U) {
        const auto v_4 = u8(r8(v_2 + 0xA55B6U) + r8(v_3 + 0xA55BFU));
        return d0 != byte(0x9FU) ? v_4 : u8(v_4 + 0x1EU);
    }
    fail("trap");
    return {};
}

// P1 0x0A55C8..0x0A5639, state
void CampaignActor::f_0A55C8() {
    byte(0x7FU) = 0U;
    if (sword(0x3CU) < 0x10) {
        f_0A5646();
        return;
    }
    if (sword(0x3CU) > 0x130) {
        f_0A5646();
        return;
    }
    if (sword(0x40U) > 0x1F0) {
        f_0A5646();
        return;
    }
    const auto got = spawn(0xA5908U, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    bool carry_2{};
    if (!carry) {
        carry_2 = carry;
    } else {
        w32(a0 + 0x6CU, lng(0x6CU));
        w32(a0 + 0x70U, lng(0x70U));
        w8(a0 + 0x7EU, byte(0x7EU));
        carry_2 = true;
    }
    if (!carry_2) {
        f_0A5646();
        return;
    }
    w8(a0 + 0x99U, byte(0x99U));
    w32(a0 + 0x84U, lng(0x84U));
    sound(0x10D1U);
    byte(0x5EU) = 0U;
    set(0xA563AU);
    f_0A563A();
}

// P1 0x0A563A..0x0A5645, state
void CampaignActor::f_0A563A() {
    if (byte(0x5EU) == 0U) {
        f_0A5662();
        return;
    }
    byte(0x9CU) = u8(byte(0x9CU) + 1U);
    f_0A5646();
}

// P1 0x0A5646..0x0A5661, routine
void CampaignActor::f_0A5646() {
    if (s8(byte(0x9CU)) >= s8(byte(0x9BU))) {
        set(0xA5672U);
        f_0A5662();
        return;
    }
    set(0xA5274U);
    f_0A5662();
}

// P1 0x0A5662..0x0A5671, routine
void CampaignActor::f_0A5662() {
    refresh();
    tick();
    f_0A5818();
}

// P1 0x0A5672..0x0A56AB, state
void CampaignActor::f_0A5672() {
    const auto got = f_073068(u16(!bit(0x13U, 0U) ? 0xFFC0U : u32(u16(0U - 0xFFC0U))), u16(0x50U), 0x6000U, u16(0x28U));
    const u32 d0 = got.d0;
    const u32 d1 = got.d1;
    lng(0x30U, d0);
    lng(0x34U, d1);
    lng(0x74U, 0x6000U);
    byte(0x7FU) = 0U;
    set(0xA56ACU);
    f_0A56AC();
}

// P1 0x0A56AC..0x0A56C3, state
void CampaignActor::f_0A56AC() {
    lng(0x34U, lng(0x34U) + lng(0x74U));
    advance();
    tick();
    f_0A5818();
}

// P1 0x0A56C4..0x0A56F5, state
void CampaignActor::f_0A56C4() {
    sound(0x102CU);
    free_children();
    anim(0xA79A4U, 0x100U);
    byte(0x12U) = byte(0x18U);
    byte(0x7FU) = 0U;
    set(0xA56F6U);
    f_0A56F6();
}

// P1 0x0A56F6..0x0A570D, state
void CampaignActor::f_0A56F6() {
    refresh();
    if (!tick()) return;
    set(0xA5870U);
}

// P1 0x0A570E..0x0A5817, routine
void CampaignActor::f_0A570E() {
    anim(0xA74A0U, 0x100U);
    if (u16((((byte(0x7EU) == 6U ? 0xFFU : 0U) << 8) & 0xFF00U) | (byte(0x7EU) == 8U ? 0xFFU : 0U)) != 0U) {
        palette(0x184U, 0U);
        palette(0x185U, 0U);
        palette(0x186U, 0U);
    } else {
        palette(0xD2U, 0U);
        palette(0xD6U, 0U);
        palette(0xD4U, 0U);
    }
    byte(0x12U) = byte(0x17U);
    word(0x64U, 0x8800U);
    word(0x1EU, 0x8800U);
    byte(0x13U) &= 0xFEU;
    byte(0x7FU) = 0U;
    const auto carry = f_0A6194();
    const auto v = u16(byte(0x7EU) - 4U);
    const auto v_2 = u16(v + v);
    word(0x4EU, u16(difficulty(r32((carry ? 0xA80AAU : 0xA8096U) + s16(v_2 + v_2)))));
    byte(0x9AU) = 0U;
    const u16 d0 = f_0A5CCC();
    const auto d0_2 = u16(difficulty(r32(s16(d0) + 0xA8006U)));
    word(0x90U, s16(d0_2) >= 0x38 ? d0_2 : 0x38U);
    word(0x8EU, 0x5AU);
    lng(0x84U, a);
    byte(0x9DU) = 0U;
}

// P1 0x0A5818..0x0A586F, routine
void CampaignActor::f_0A5818() {
    if (offscreen(0xA7DCCU)) {
        f_0A5870();
        return;
    }
    if (hurt()) {
        byte(0x9AU) = u8(byte(0x9AU) | 6U);
        if (byte(0x58U) == 0xCU) set(0xA56C4U);
        if (bit(0x14U, 7U)) set(0xA56C4U);
        byte(0x58U) = 0U;
    }
    const auto v = u32(byte(0x9AU));
    if (u8(v) == 0U) {
        f_0A5D7E();
        return;
    }
    byte(0x9AU) = u8(v - 1U);
    f_0A5D7E();
}

// P1 0x0A5870..0x0A5875, state
void CampaignActor::f_0A5870() {
    leave_with_children();
}

// P1 0x0A5878..0x0A5897, routine
u8 CampaignActor::f_0A5878() {
    const auto d0 = u8(f_003360().d0);
    u8 d0_2{};
    if (d0 != 3U) {
        d0_2 = u8(d0 - 1U);
    } else {
        const auto d0_3 = u8(rng());
        d0_2 = u8(d0_3 & 1U);
    }
    return d0_2;
}

// P1 0x0A5898..0x0A5907, animation callback
void CampaignActor::f_0A5898() {
    u32 a1{};
    if ((r8(lng(0x70U) + 0x84U) & 1U) != 0U) {
        if (f_0A6194()) {
            a1 = 0xF62C2U;
        } else {
            a1 = 0xF4C28U;
        }
    } else {
        const auto carry = f_0A6194();
        a1 = carry ? 0xF62AAU : 0xF4C10U;
    }
    const auto d0 = u16(random(0x64U));
    u32 a1_2 = a1;
    u16 d0_2 = d0;
    while (ok) {
        const auto v = r16(a1_2 + 2U);
        if (s16(d0_2) < s16(v)) break;
        a1_2 = a1_2 + 4U;
        d0_2 = u16(d0_2 - v);
    }
    f_05E4C6(u16(0U), u16(0U), r16(a1_2), u16(0x96U), u8(0U), u16(0U));
}

// P1 0x0A5908..0x0A5941, state
void CampaignActor::f_0A5908() {
    f_003076(u16(0U), u16(0U));
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    anim(0xA7A9CU, 0x100U);
    palette(0xD3U, 0U);
    set(0xA5942U);
    f_0A5942();
}

// P1 0x0A5942..0x0A5963, state
void CampaignActor::f_0A5942() {
    refresh();
    if (!tick()) return;
    w8(lng(0xCU) + 0x5EU, 1U);
    leave();
}

// P1 0x0A5964..0x0A59CD, state
void CampaignActor::f_0A5964() {
    anim(0xA7B30U, 0x100U);
    palette(0xD3U, 0U);
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    byte(0x13U) &= 0xFEU;
    byte(0x13U) |= 0x20U;
    refresh();
    const auto v = u8(byte(0x98U) & 0xF0U);
    const u8 d0 = f_0A5518(v);
    u8 d0_2{};
    if (d0 < 5U) {
        d0_2 = d0;
    } else {
        byte(0x13U) |= 1U;
        d0_2 = u8(0U - (d0 - 8U));
    }
    byte(0x98U) = d0_2;
    if (s8(d0_2) > 4) {
        fail("trap");
        return;
    }
    const auto v_2 = u8(d0_2 + d0_2);
    lng(0x88U, r32(u8(v_2 + v_2) + 0xA7D38U));
    const auto got = polar(u32(sword(0x92U)) << 8, v);
    const auto d0_3 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_3);
    lng(0x34U, d1);
    set(0xA5A0CU);
    f_0A5A0C();
}

// P1 0x0A5A0C..0x0A5A6B, state
void CampaignActor::f_0A5A0C() {
    collide_surface();
    tick();
    if (offscreen(0xA7DD4U, false)) {
        leave();
        return;
    }
    if (u16(u32(strike(lng(0x88U)).hit_class)) != 0U) set(0xA5AB4U);
    if (bit(0x13U, 7U)) set(0xA5A6CU);
    if ((r8(lng(0x84U) + 0x14U) & 0x80U) == 0U) return;
    set(0xA5AB4U);
}

// P1 0x0A5A6C..0x0A5A9B, state
void CampaignActor::f_0A5A6C() {
    anim(0xA7BEEU, 0x100U);
    palette(0xD5U, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    set(0xA5A9CU);
    f_0A5A9C();
}

// P1 0x0A5A9C..0x0A5AB3, state
void CampaignActor::f_0A5A9C() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x0A5AB4..0x0A5AD3, state
void CampaignActor::f_0A5AB4() {
    release_palettes();
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    lng(0x50U, 0U);
    f_00507E();
}

// P1 0x0A5AD4..0x0A5AE7, state
void CampaignActor::f_0A5AD4() {
    const auto v = word(0x84U);
    word(0x84U, v - 1U);
    if (s16(v - 1U) >= 0) {
        f_078160();
        return;
    }
    leave();
}

// P1 0x0A5AE8..0x0A5B75, state
void CampaignActor::f_0A5AE8() {
    const u32 d1 = u32(sword(0x88U)) << 8;
    const u32 d0 = r32(0x10E790U) - (u32(word(0x84U)) << 16);
    const u32 d1_2 = s32(d0) < 0 ? d1 : 0U - d1;
    u32 d1_3{};
    if (s32((d0 + d1_2) ^ d0) > 0) {
        d1_3 = d1_2;
    } else {
        w32(0x10E790U, u32(word(0x84U)) << 16);
        d1_3 = 0U;
    }
    w32(0x10E75EU, d1_3);
    const u32 d1_4 = u32(sword(0x8AU)) << 8;
    const u32 d0_2 = r32(0x10E794U) - (u32(word(0x86U)) << 16);
    const u32 d1_5 = s32(d0_2) < 0 ? d1_4 : 0U - d1_4;
    u32 d1_6{};
    if (s32((d0_2 + d1_5) ^ d0_2) > 0) {
        d1_6 = d1_5;
    } else {
        w32(0x10E794U, u32(word(0x86U)) << 16);
        d1_6 = 0U;
    }
    w32(0x10E762U, d1_6);
    if ((r32(0x10E75EU) | r32(0x10E762U)) != 0U) return;
    w8(lng(0xCU) + 0x5EU, 1U);
    leave();
}

// P1 0x0A5B76..0x0A5B83, state
void CampaignActor::f_0A5B76() {
    f_003076(u16(0U), u16(0U));
    f_0A5B84();
}

// P1 0x0A5B84..0x0A5B8D, state
void CampaignActor::f_0A5B84() {
    word(0x88U, 0U);
    set(0xA5B8EU);
    f_0A5B8E();
}

// P1 0x0A5B8E..0x0A5B97, state
void CampaignActor::f_0A5B8E() {
    refresh();
    f_0A5C94();
}

// P1 0x0A5B98..0x0A5BCD, state
void CampaignActor::f_0A5B98() {
    if ((r8(lng(0x6CU) + 0x13U) & 4U) == 0U) {
        byte(0x13U) &= 0xFBU;
    } else {
        byte(0x13U) |= 4U;
    }
    lng(0x84U, 0xA8188U);
    byte(0x8AU) = 0x18U;
    word(0x88U, 0x1033U);
    byte(0x8BU) = 0U;
    set(0xA5C26U);
    f_0A5C26();
}

// P1 0x0A5BCE..0x0A5C03, state
void CampaignActor::f_0A5BCE() {
    if ((r8(lng(0x6CU) + 0x13U) & 4U) == 0U) {
        byte(0x13U) &= 0xFBU;
    } else {
        byte(0x13U) |= 4U;
    }
    lng(0x84U, 0xA819AU);
    byte(0x8AU) = 0x18U;
    word(0x88U, 0x1021U);
    byte(0x8BU) = 0U;
    set(0xA5C26U);
    f_0A5C26();
}

// P1 0x0A5C04..0x0A5C25, state
void CampaignActor::f_0A5C04() {
    byte(0x13U) &= 0xFBU;
    lng(0x84U, 0xA81ACU);
    byte(0x8AU) = 0x40U;
    byte(0x8BU) = 0U;
    set(0xA5C26U);
    f_0A5C26();
}

// P1 0x0A5C26..0x0A5C6B, state
void CampaignActor::f_0A5C26() {
    refresh();
    const auto v = u32(byte(0x8AU));
    const auto v_2 = u32(byte(0x8BU));
    byte(0x8BU) = u8(v_2 - v);
    if (u8(v_2) >= u8(v)) {
        f_0A5C94();
        return;
    }
    const auto a0 = u32(emitter(lng(0x84U)));
    w16(a0 + 0x64U, 0x190U);
    w16(a0 + 0x1EU, 0x190U);
    const auto v_3 = u32(word(0x88U));
    if (u16(v_3) == 0U || r8(lng(0x70U) + 0x8CU) != 0U) {
        f_0A5C94();
        return;
    }
    sound(u16(v_3));
    f_0A5C94();
}

// P1 0x0A5C6C..0x0A5C83, state
void CampaignActor::f_0A5C6C() {
    spawn(0x6EA72U, 0xEU);
    set(0xA5B84U);
    byte(0x8BU) = 0U;
    set(0xA5C26U);
    f_0A5C26();
}

// P1 0x0A5C84..0x0A5C93, state
void CampaignActor::f_0A5C84() {
    free_children();
    set(0xA5B84U);
    f_0A5C94();
}

// P1 0x0A5C94..0x0A5C97, routine
void CampaignActor::f_0A5C94() {
    f_0A5EEE();
}

// P1 0x0A5C98..0x0A5CCB, routine
u16 CampaignActor::f_0A5C98() {
    const auto a0 = lng(0x6CU);
    return u16((r8(lng(0x70U) + 0x84U) & 1U) != 0U ? 4U : (s16(r16(a0 + 0x4EU)) <= s16(r16(a0 + 0x98U)) ? 4U : 0U));
}

// P1 0x0A5CCC..0x0A5CEB, routine
u16 CampaignActor::f_0A5CCC() {
    const u16 d0 = f_0A5C98();
    return u16(d0 + (f_0A6194() ? 8U : 0U));
}

// P1 0x0A5CEC..0x0A5CF3, routine
u8 CampaignActor::f_0A5CEC(u8 d0) {
    return f_09063E(u8(d0 - 3U));
}

// P1 0x0A5CF4..0x0A5D0F, routine
void CampaignActor::f_0A5CF4() {
    const auto a1 = lng(0x70U);
    w8(a1 + 0x88U, 0U);
    w8(a1 + 0x89U, 0U);
    w8(a1 + 0x8AU, 0U);
    w8(a1 + 0x8BU, 0U);
    w32(a1 + 0x72U, 0U);
}

// P1 0x0A5D10..0x0A5D2D, routine
void CampaignActor::f_0A5D10() {
    const auto a1 = lng(0x70U);
    w8(a1 + 0x89U, 6U);
    w8(a1 + 0x8AU, 0xAU);
    w8(a1 + 0x8BU, r8(a1 + 0x8BU) & 0xFEU);
    w8(a1 + 0x8BU, r8(a1 + 0x8BU) | 2U);
}

// P1 0x0A5D2E..0x0A5D4B, routine
void CampaignActor::f_0A5D2E() {
    const auto a1 = lng(0x70U);
    w8(a1 + 0x89U, 0x40U);
    w8(a1 + 0x8AU, 8U);
    w8(a1 + 0x8BU, r8(a1 + 0x8BU) | 1U);
    w8(a1 + 0x8BU, r8(a1 + 0x8BU) & 0xFDU);
}

// P1 0x0A5D4C..0x0A5D59, routine
bool CampaignActor::f_0A5D4C() {
    return (r8(lng(0x70U) + 0x88U) & 0x7EU) == 0U;
}

// P1 0x0A5D5A..0x0A5D61, routine
void CampaignActor::f_0A5D5A() {
    byte(0x7FU) = 0U;
}

// P1 0x0A5D62..0x0A5D63, routine
void CampaignActor::f_0A5D62(u16 d0, u16 d1, u16 d2, u8 d3) {
    f_0A5D64(d0, d1, d2, d3, a);
}

// P1 0x0A5D64..0x0A5D75, routine
void CampaignActor::f_0A5D64(u16 d0, u16 d1, u16 d2, u8 d3, u32 a0) {
    w16(a0 + 0x78U, d0);
    w16(a0 + 0x7AU, d1);
    w16(a0 + 0x7CU, d2);
    w8(a0 + 0x7FU, d3);
}

// P1 0x0A5D76..0x0A5D7D, routine
void CampaignActor::f_0A5D76() {
    f_0A5D82(a + 0x84U);
}

// P1 0x0A5D7E..0x0A5D81, routine
void CampaignActor::f_0A5D7E() {
    f_0A5D82(a + 0x28U);
}

// P1 0x0A5D82..0x0A5EBB, routine
void CampaignActor::f_0A5D82(u32 a1) {
    u32 d0{};
    u16 v{};
    u16 v_2{};
    u8 d0_2{};
    u32 d0_3{};
    u32 d1{};
    u32 d0_4{};
    u32 d1_2{};
    u16 d2{};
    u16 d3{};
    u16 v_3{};
    u16 v_4{};
    u8 d0_5{};
    u16 v_5{};
    u16 v_6{};
    u32 d0_6{};
    u32 d1_3{};
    u32 d0_7{};
    u32 d1_4{};
    d0 = u32(byte(0x7FU));
    if (s8(d0) < 0) {
        if (byte(0x80U) != 0U) {
            byte(0x80U) = u8(byte(0x80U) - 1U);
        } else {
            byte(0x7FU) = u8(byte(0x7FU) & 0x7FU);
            byte(0x80U) = 0U;
        }
        w32(a1 + 8U, 0U);
        w32(a1 + 0xCU, 0U);
        return;
    }
    switch (u16(d0)) {
    case 0U: {
        return;
    }
    case 4U: {
        v = u16(word(0x78U) - r16(a1));
        v_2 = u16(word(0x7AU) - r16(a1 + 4U));
        d0_2 = u8(heading(v, v_2));
        const auto got = polar(u32(word(0x7CU)) << 8, d0_2);
        d0_3 = u32(got.x);
        d1 = u32(got.y);
        d0_4 = d0_3;
        d1_2 = d1;
        d2 = v;
        d3 = v_2;
        goto at_0A5E00;
    }
    case 8U: {
        break;
    }
    case 0xCU: {
        break;
    }
    default: fail();
    }
    v_3 = u16(word(0x78U) - r16(a1));
    v_4 = u16(word(0x7AU) - r16(a1 + 4U));
    d0_5 = u8(heading(v_3, v_4));
    v_5 = u16(word(0x7CU) - 0x40U);
    v_6 = u16(((u16((s16(v_3) >= 0 ? v_3 : 0U - v_3) + (s16(v_4) >= 0 ? v_4 : 0U - v_4)) * (s16(v_5) >= 0x40 ? u32(v_5) : 0x40U)) >> 7) + 0x40U);
    {
        const auto got_2 = polar(u32(s16(byte(0x7FU) != 0xCU || v_6 < word(0x7CU) ? v_6 : word(0x7CU))) << 8, d0_5);
        d0_6 = u32(got_2.x);
        d1_3 = u32(got_2.y);
    }
    d0_4 = d0_6;
    d1_2 = d1_3;
    d2 = v_3;
    d3 = v_4;
at_0A5E00:
    if (s32((d0_4 - (u32(d2) << 16)) ^ d0_4) < 0) {
        d0_7 = d0_4;
    } else {
        w32(a1, lng(0x78U));
        d0_7 = 0U;
    }
    if (s32((d1_2 - (u32(d3) << 16)) ^ d1_2) < 0) {
        d1_4 = d1_2;
    } else {
        w32(a1 + 4U, lng(0x7AU));
        d1_4 = 0U;
    }
    w32(a1 + 8U, d0_7);
    w32(a1 + 0xCU, d1_4);
    if ((d0_7 | d1_4) != 0U) return;
    byte(0x7FU) = 0U;
}

// P1 0x0A5EBC..0x0A5EED, routine
auto CampaignActor::f_0A5EBC(u16 d0, u16 d1) -> R0A5EBC {
    const auto got = f_002F5A(u32(d0) << 16, u32(d1) << 16, 0U, 0U, 0U, 0x10E76AU);
    const u32 d0_2 = got.d0;
    const u32 d1_2 = got.d1;
    return {u16(d0_2 >> 16), u16(d1_2 >> 16)};
}

// P1 0x0A5EEE..0x0A5F2D, routine
void CampaignActor::f_0A5EEE() {
    const auto d0 = u32(byte(0x81U));
    const auto v = u32(r8(lng(0x70U) + 0x6CU + d0));
    if (u8(v) == byte(0x82U)) {
        byte(0x7EU) = r8(lng(0x6CU) + 0x7EU);
        return;
    }
    byte(0x82U) = u8(v);
    const auto v_2 = u16(d0 + d0);
    const auto v_3 = u16(v & 0x7FU);
    const auto v_4 = u16(v_3 + v_3);
    lng(0U, r32(r32(s16(v_2 + v_2) + 0xA82A2U) + s16(v_4 + v_4)));
    byte(0x7EU) = r8(lng(0x6CU) + 0x7EU);
}

// P1 0x0A5F2E..0x0A5F63, routine
void CampaignActor::f_0A5F2E(u16 d0) {
    const auto a0 = lng(0x70U);
    const auto d3 = u32(byte(0x81U));
    const u32 v = byte(0x82U) & 0x7FU;
    if (u8(v) != r8(a0 + 0x6CU + d3)) return;
    w8(a0 + 0x6CU + d3, (s16(d0) >= 0 ? d0 : v) | 0x80U);
    byte(0x82U) = u8(v | 0x80U);
}

// P1 0x0A5F64..0x0A5FAB, routine
void CampaignActor::f_0A5F64(u16 d0, u16 d1, u16 d2, u16 d3) {
    const auto got = spawn(0xA5AE8U, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) {
        w32(a0 + 0x6CU, lng(0x6CU));
        w32(a0 + 0x70U, lng(0x70U));
        w8(a0 + 0x7EU, byte(0x7EU));
    }
    w16(a0 + 0x84U, d0);
    w16(a0 + 0x86U, d1);
    w16(a0 + 0x88U, d2);
    w16(a0 + 0x8AU, d3);
    byte(0x5EU) = 0U;
}

// P1 0x0A5FAC..0x0A5FB5, routine
void CampaignActor::f_0A5FAC(u16 d0) {
    w16(lng(0x70U) + 0x7CU, d0);
}

// P1 0x0A5FB6..0x0A5FBF, routine
u16 CampaignActor::f_0A5FB6() {
    return r16(lng(0x70U) + 0x7CU);
}

// P1 0x0A5FCE..0x0A5FFB, routine
void CampaignActor::f_0A5FCE() {
    const auto v = word(0x2CU);
    u32 a0 = 0xA5FFCU;
    auto d0 = u16(0xFFFFU);
    while (ok) {
        if (s16(v) >= s16(r16(a0))) break;
        a0 = a0 + 2U;
        d0 = u16(d0 + 1U);
    }
    if (u8(d0) == byte(0xA3U)) return;
    byte(0xA3U) = u8(d0);
    if (s8(d0) < 0) return;
    f_0A6008(d0);
}

// P1 0x0A6008..0x0A6067, routine
void CampaignActor::f_0A6008(u16 d0) {
    if (s16(d0) >= 5) return;
    const u16 d0_2 = f_0A6068(d0);
    const auto v = u16(d0_2 + d0_2);
    const auto v_2 = u16(v + v);
    f_096C62(r16(s16(v_2) + 0xA8174U), r16(s16(v_2) + 0xA8176U), u16(0xBU), u16(7U), u8(0x14U), u8(9U), 0x10C538U, 0xA814AU);
    byte(0x7FU) = u8(byte(0x7FU) | 0x80U);
    byte(0x80U) = 0xCU;
    f_09B13C();
    sound(0x102FU);
}

// P1 0x0A6068..0x0A609B, routine
u16 CampaignActor::f_0A6068(u16 d0) {
    const auto got = spawn(0xA609CU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        w8(a0 + 0x84U, d0);
        return d0;
    }
    w32(a0 + 0x6CU, lng(0x6CU));
    w32(a0 + 0x70U, lng(0x70U));
    w8(a0 + 0x7EU, byte(0x7EU));
    w8(a0 + 0x84U, d0);
    return d0;
}

// P1 0x0A609C..0x0A60ED, state
void CampaignActor::f_0A609C() {
    f_002EA6(u16(0x140U), u16(0x90U - (((0U & 0xFF00U) | byte(0x84U)) << 3)), 0x10E76AU);
    const auto a0 = u32(emitter(0xA81FEU));
    w16(a0 + 0x64U, 0x190U);
    w16(a0 + 0x1EU, 0x190U);
    const auto a0_2 = u32(emitter(0xA8210U));
    w16(a0_2 + 0x64U, 0x190U);
    w16(a0_2 + 0x1EU, 0x190U);
    set(0xA60EEU);
    f_0A60EE();
}

// P1 0x0A60EE..0x0A60F3, state
void CampaignActor::f_0A60EE() {
    leave();
}

// P1 0x0A60F4..0x0A6141, routine
void CampaignActor::f_0A60F4() {
    const auto got = spawn(0xA6142U, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0xFFE8U);
    const auto got_2 = spawn(0xA6142U, 0x2CU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (!carry_2) return;
    inherit(a0_2, 0x30U, 0xFFE8U);
}

// P1 0x0A6142..0x0A6165, state
void CampaignActor::f_0A6142() {
    palette(0x204U, 0U);
    anim(0x6CFCU, 0x100U);
    set(0xA6166U);
    f_0A6166();
}

// P1 0x0A6166..0x0A617D, state
void CampaignActor::f_0A6166() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x0A617E..0x0A6193, routine
bool CampaignActor::f_0A617E() {
    const auto carry = f_0032A8(u8(0U)).carry;
    if (!carry) return f_0032A8(u8(1U)).carry;
    return carry;
}

// P1 0x0A6194..0x0A61D3, routine
bool CampaignActor::f_0A6194() {
    const auto got = f_0032A8(u8(0U));
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        if (f_0D4320(d0).d0 != 0U) return true;
    }
    const auto got_2 = f_0032A8(u8(1U));
    const u8 d0_2 = got_2.d0;
    const auto carry_2 = got_2.carry;
    if (!carry_2) return false;
    if (f_0D4320(d0_2).d0 != 0U) return true;
    return false;
}

// P1 0x0A61D4..0x0A6223, animation callback
void CampaignActor::f_0A61D4() {
    const auto a0 = u32(spawn(0xA5964U, 0xEU, 0x1013ECU).a0);
    w32(a0 + 0x6CU, lng(0x6CU));
    w32(a0 + 0x70U, lng(0x70U));
    w8(a0 + 0x7EU, byte(0x7EU));
    w32(a0 + 0x84U, lng(0x84U));
    inherit(a0, 0U, 0U);
    const auto d0 = u16(r32(a0 + 0x3CU));
    if (byte(0x7EU) != 5U) {
        f_0A6276(d0, a0);
        return;
    }
    f_0A6224(a0);
}

// P1 0x0A6224..0x0A6275, routine
void CampaignActor::f_0A6224(u32 a0) {
    const u16 d0 = f_0A5CCC();
    w16(a0 + 0x92U, u16(difficulty(r32(s16(d0) + 0xA8036U))));
    const auto got = f_0032A8(byte(0x99U));
    const u32 a0_2 = got.a0;
    const auto carry = got.carry;
    w8(a0 + 0x98U, !carry ? 0x80U : (s16(r16(a0_2 + 0x3CU)) <= sword(0x3CU) ? 0x80U : 0U));
}

// P1 0x0A6276..0x0A6323, routine
void CampaignActor::f_0A6276(u16 d0, u32 a0) {
    u16 d0_2{};
    if (byte(0x7EU) != 4U) {
        if (byte(0x7EU) != 6U) {
            if (byte(0x7EU) != 8U) {
                d0_2 = d0;
            } else {
                const u16 d0_3 = f_0A5CCC();
                const auto d0_4 = u16(difficulty(r32(s16(d0_3) + 0xA812EU)));
                d0_2 = d0_4;
            }
        } else {
            const u16 d0_5 = f_0A5CCC();
            const auto d0_6 = u16(difficulty(r32(s16(d0_5) + 0xA8076U)));
            d0_2 = d0_6;
        }
    } else {
        const u16 d0_7 = f_0A5CCC();
        const auto d0_8 = u16(difficulty(r32(s16(d0_7) + 0xA7FE6U)));
        d0_2 = d0_8;
    }
    w16(a0 + 0x92U, d0_2);
    const auto got = f_0032A8(byte(0x99U));
    const u32 a0_2 = got.a0;
    const auto carry = got.carry;
    u8 d0_9{};
    if (!carry) {
        d0_9 = u8(0x80U);
    } else {
        const auto d0_10 = u8(heading(u16(r16(a0_2 + 0x3CU) - word(0x3CU)), u16(r16(a0_2 + 0x40U) + 0x10U - word(0x40U))));
        const u8 d0_11 = f_0A5518(d0_10);
        const u8 d0_12 = f_0A5536(d0_11);
        d0_9 = d0_12;
    }
    w8(a0 + 0x98U, d0_9);
}

// P1 0x0A6324..0x0A6359, animation callback
void CampaignActor::f_0A6324() {
    sound(0x10CEU);
    const auto got = spawn(0xA4E2CU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) return;
    w32(a0 + 0x6CU, lng(0x6CU));
    w32(a0 + 0x70U, lng(0x70U));
    w8(a0 + 0x7EU, byte(0x7EU));
}

// P1 0x0A635A..0x0A63C7, animation callback
void CampaignActor::f_0A635A() {
    if (byte(0x7EU) == 0U) return;
    const auto got = spawn(0xA4FDCU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) {
        w32(a0 + 0x6CU, lng(0x6CU));
        w32(a0 + 0x70U, lng(0x70U));
        w8(a0 + 0x7EU, byte(0x7EU));
    }
    const u32 d1 = f_002F5A(0U, lng(0x2CU), 0U, 0U, lng(0x38U), 0x10E76AU).d1;
    const auto v = u16(0U);
    const auto v_2 = word(0x84U);
    place(a0, u16((s16(r16(s16(v_2 + v_2) + 0xA7EC8U)) * s16((d1 >> 16) - 0x30U)) >> 8), 0U);
}

// P1 0x0A63C8..0x0A63D7, animation callback
void CampaignActor::f_0A63C8(u32 a0) {
    w8(lng(0x70U) + r8(a0 + 1U), r8(a0));
}

// P1 0x0A831E..0x0A83A3, state
void CampaignActor::f_0A831E() {
    f_003046(u16(0x200U), u16(0xA0U), a);
    snap_to_floor();
    u32 a1 = 0xA9512U;
    while (ok) {
        if (r32(a1) == 0xFFFFFFFFU) break;
        const auto got = spawn(0xA8500U, 0xEU);
        const auto a0 = u32(got.a0);
        const auto carry = got.made;
        if (carry) {
            w32(a0 + 0x6CU, lng(0x6CU));
            w32(a0 + 0x70U, lng(0x70U));
            w8(a0 + 0x7EU, byte(0x7EU));
        }
        w32(a0 + 0x84U, r32(a1));
        place(a0, r16(a1 + 4U), r16(a1 + 6U));
        a1 = a1 + 8U;
    }
    lng(0x84U, 0xA94D6U);
    f_0A846A();
    f_0A84A4();
    set(0xA83A4U);
    f_0A83A4();
}

// P1 0x0A83A4..0x0A83F1, state
void CampaignActor::f_0A83A4() {
    if (!f_09F1BC(u16(0U))) {
        byte(0x91U) |= 1U;
        f_09F1A4(u8(0U), 0xA84DEU);
    }
    if (!f_09F1BC(u16(1U))) {
        byte(0x91U) |= 2U;
        f_09F1A4(u8(1U), 0xA84DEU);
    }
    const auto d0 = u8(f_003360().d0);
    if (d0 != byte(0x91U)) return;
    set(0xA83F2U);
}

// P1 0x0A83F2..0x0A840F, state
void CampaignActor::f_0A83F2() {
    w8(0x10C35DU, 1U);
    w32(0x10E75EU, 0x20000U);
    f_09ACBE(u8(1U));
    set(0xA8410U);
    f_0A8410();
}

// P1 0x0A8410..0x0A8469, state
void CampaignActor::f_0A8410() {
    if (byte(0x8EU) == 0U) {
        const auto v = word(0x8AU);
        word(0x8AU, v - 1U);
        if (s16(v - 1U) >= 0) return;
    } else if (byte(0x8FU) == 0U) return;
    if (!f_0A846A()) return;
    w8(0x10C35DU, 0U);
    w8(0x10C35EU, 0U);
    w32(0x10E75EU, 0U);
    f_09ACBE(u8(0U));
    w8(lng(0xCU) + 0x5EU, 1U);
    f_0A84E2();
    leave_with_children();
}

// P1 0x0A846A..0x0A84A3, routine
bool CampaignActor::f_0A846A() {
    const auto a0 = lng(0x84U);
    const auto v = u16(r8(a0));
    if (s8(v) < 0) return true;
    word(0x88U, v);
    const auto v_2 = u16(r8(a0 + 1U));
    const auto v_3 = u16(v_2 + v_2);
    word(0x8AU, v_3);
    byte(0x8EU) = u8(v_3 == 0U ? 0xFFU : 0U);
    byte(0x8FU) = 0U;
    lng(0x84U, a0 + 2U);
    return false;
}

// P1 0x0A84A4..0x0A84DD, routine
void CampaignActor::f_0A84A4() {
    byte(0x91U) = 0U;
    f_09F1E8(u16(0U), u16(0x180U));
    f_09F1E8(u16(1U), u16(0x170U));
    word(0x8CU, r16(0x10E7BAU));
    w16(0x10E7BAU, 8U);
    f_08FE44(0x20000U);
}

// P1 0x0A84E2..0x0A84FF, routine
void CampaignActor::f_0A84E2() {
    w16(0x10E7BAU, word(0x8CU));
    f_09F1B6(u8(0U));
    f_09F1B6(u8(1U));
    f_08FE44(0xFFFFFFFFU);
}

// P1 0x0A8500..0x0A8503, state
void CampaignActor::f_0A8500() {
    f_0A8504();
}

// P1 0x0A8504..0x0A8527, routine
void CampaignActor::f_0A8504() {
    const auto a0 = lng(0x84U);
    const auto v = u32(r16(a0));
    if (r16(lng(0xCU) + 0x88U) != u16(v)) return;
    byte(0x8AU) = u8(v);
    lng(0U, r32(a0 + 2U));
    lng(0x84U, a0 + 6U);
}

// P1 0x0A852E..0x0A852F, state
void CampaignActor::f_0A852E() {
    f_0A8504();
}

// P1 0x0A8536..0x0A8543, state
void CampaignActor::f_0A8536() {
    refresh();
    tick();
    f_0A8504();
}

// P1 0x0A854E..0x0A8571, state
void CampaignActor::f_0A854E() {
    if (byte(0x8BU) == 0U) {
        f_0A8572();
        return;
    }
    const auto a0 = lng(0xCU);
    if (u8(r16(a0 + 0x88U)) != byte(0x8AU)) {
        set(0xA8572U);
        f_0A8572();
        return;
    }
    w8(a0 + 0x8FU, 1U);
    set(0xA8572U);
    f_0A8572();
}

// P1 0x0A8572..0x0A857F, state
void CampaignActor::f_0A8572() {
    refresh();
    tick();
    f_0A8504();
}

// P1 0x0A8580..0x0A8595, state
void CampaignActor::f_0A8580() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x74U, 0xE00U);
    set(0xA8596U);
    f_0A8596();
}

// P1 0x0A8596..0x0A85BF, state
void CampaignActor::f_0A8596() {
    lng(0x34U, lng(0x34U) + lng(0x74U));
    advance();
    tick();
    if (u16(word(0x40U) - 0x100U) < 0x100U) {
        f_0A85C0();
        return;
    }
    set(0xA85C0U);
    f_0A85C0();
}

// P1 0x0A85C0..0x0A85C3, state
void CampaignActor::f_0A85C0() {
    f_0A8504();
}

// P1 0x0A85C4..0x0A8625, state
void CampaignActor::f_0A85C4() {
    anim(0xA8B5EU, 0x100U);
    word(0x64U, 0xC8U);
    word(0x1EU, 0xC8U);
    palette(0xEAU, 0U);
    palette(0xEBU, 0U);
    palette(0xECU, 0U);
    byte(0x12U) = byte(0x17U);
    byte(0x89U) = 0U;
    refresh();
    byte(0x89U) = 2U;
    set(0xA8626U);
    f_0A8626();
}

// P1 0x0A8626..0x0A863B, state
void CampaignActor::f_0A8626() {
    if (sword(0x3CU) >= 0x128) {
        f_0A863C();
        return;
    }
    byte(0x88U) = 1U;
    set(0xA863CU);
    f_0A863C();
}

// P1 0x0A863C..0x0A8673, state
void CampaignActor::f_0A863C() {
    refresh();
    tick();
    if (byte(0x88U) == 0U) {
        f_0A8504();
        return;
    }
    const auto v = u32(byte(0x88U));
    byte(0x88U) = u8(v - 1U);
    if (u8(v) != 1U) {
        f_0A8504();
        return;
    }
    byte(0x88U) = 0x2CU;
    const auto v_2 = byte(0x89U);
    byte(0x89U) = u8(v_2 - 1U);
    if (s8(v_2 - 1U) < 0) {
        f_0A8504();
        return;
    }
    sound(0x1141U);
    f_0A8504();
}

// P1 0x0A8674..0x0A8687, state
void CampaignActor::f_0A8674() {
    anim(0xA8B8CU, 0x100U);
    set(0xA8536U);
    f_0A8536();
}

// P1 0x0A8688..0x0A869B, state
void CampaignActor::f_0A8688() {
    anim(0xA8C5AU, 0x100U);
    byte(0x8BU) = 0U;
    set(0xA854EU);
    f_0A854E();
}

// P1 0x0A869C..0x0A86AF, state
void CampaignActor::f_0A869C() {
    anim(0xA8C96U, 0x100U);
    set(0xA8536U);
    f_0A8536();
}

// P1 0x0A86B0..0x0A86BD, state
void CampaignActor::f_0A86B0() {
    f_0D3650(u16(1U), u8(0U));
    set(0xA852EU);
    f_0A852E();
}

// P1 0x0A86BE..0x0A86ED, state
void CampaignActor::f_0A86BE() {
    sound(0x10D0U);
    snap_to_floor();
    anim(0xA8CC4U, 0x100U);
    word(0x64U, 0x65U);
    word(0x1EU, 0x65U);
    f_0A8580();
}

// P1 0x0A86EE..0x0A872F, state
void CampaignActor::f_0A86EE() {
    anim(0xA8D16U, 0x100U);
    word(0x64U, 0xC7U);
    word(0x1EU, 0xC7U);
    palette(0xEDU, 0U);
    palette(0xEEU, 0U);
    byte(0x12U) = byte(0x17U);
    set(0xA8536U);
    f_0A8536();
}

// P1 0x0A8730..0x0A8743, state
void CampaignActor::f_0A8730() {
    anim(0xA8D22U, 0x100U);
    set(0xA8536U);
    f_0A8536();
}

// P1 0x0A8744..0x0A8791, state
void CampaignActor::f_0A8744() {
    sound(0x102FU);
    anim(0xA8D50U, 0x100U);
    const auto a0 = u32(emitter(0xA9460U));
    w16(a0 + 0x64U, 0x12CU);
    w16(a0 + 0x1EU, 0x12CU);
    const auto a0_2 = u32(emitter(0xA9472U));
    w16(a0_2 + 0x64U, 0x12CU);
    w16(a0_2 + 0x1EU, 0x12CU);
    set(0xA8536U);
    f_0A8536();
}

// P1 0x0A8792..0x0A87CF, state
void CampaignActor::f_0A8792() {
    sound(0x1021U);
    const auto a0 = u32(emitter(0xA9472U));
    w16(a0 + 0x64U, 0x12CU);
    w16(a0 + 0x1EU, 0x12CU);
    const auto a0_2 = u32(emitter(0xA9484U));
    w16(a0_2 + 0x64U, 0x12CU);
    w16(a0_2 + 0x1EU, 0x12CU);
    set(0xA852EU);
    f_0A852E();
}

// P1 0x0A87D0..0x0A87E9, state
void CampaignActor::f_0A87D0() {
    f_002EA6(u16(0U), u16(0xFFC8U), lng(0x6CU) + 0x28U);
    set(0xA852EU);
    f_0A852E();
}

// P1 0x0A87EA..0x0A8817, state
void CampaignActor::f_0A87EA() {
    sound(0x10CFU);
    f_058CE8();
    f_0A5D64(u16(0x200U), u16(0x108U), u16(0x280U), u8(0xCU), lng(0x6CU));
    set(0xA852EU);
    f_0A852E();
}

// P1 0x0A8818..0x0A882F, state
void CampaignActor::f_0A8818() {
    w8(lng(0x70U) + 0x6CU, 2U);
    w8(lng(0x70U) + 0x6DU, 1U);
    set(0xA852EU);
    f_0A852E();
}

// P1 0x0A8830..0x0A883D, state
void CampaignActor::f_0A8830() {
    w8(lng(0x70U) + 0x6DU, 6U);
    set(0xA852EU);
    f_0A852E();
}

// P1 0x0A883E..0x0A884B, state
void CampaignActor::f_0A883E() {
    w8(lng(0x70U) + 0x6DU, 2U);
    set(0xA852EU);
    f_0A852E();
}

// P1 0x0A884C..0x0A885B, state
void CampaignActor::f_0A884C() {
    w8(lng(0x70U) + 0x6CU, 5U);
    set(0xA885CU);
    f_0A885C();
}

// P1 0x0A885C..0x0A8899, state
void CampaignActor::f_0A885C() {
    if (s8(r8(lng(0x70U) + 0x6CU)) >= 0) {
        f_0A8504();
        return;
    }
    anim(0xA9354U, 0x100U);
    word(0x64U, 0x63U);
    word(0x1EU, 0x63U);
    palette(0x10AU, 0U);
    byte(0x8BU) = 0U;
    set(0xA854EU);
    f_0A854E();
}

// P1 0x0A889A..0x0A88AF, state
void CampaignActor::f_0A889A() {
    anim(0xA9402U, 0x100U);
    set(0xA88B0U);
    f_0A88B0();
}

// P1 0x0A88B0..0x0A88DD, state
void CampaignActor::f_0A88B0() {
    refresh();
    if (!tick()) {
        f_0A8504();
        return;
    }
    stop_sound(0x10D0U);
    w8(lng(0x70U) + 0x6CU, 4U);
    set(0xA88DEU);
    f_0A8504();
}

// P1 0x0A88DE..0x0A8907, state
void CampaignActor::f_0A88DE() {
    if (s8(r8(lng(0x70U) + 0x6CU)) >= 0) {
        f_0A8504();
        return;
    }
    const auto a0 = lng(0xCU);
    if (u8(r16(a0 + 0x88U)) != byte(0x8AU)) {
        set(0xA852EU);
        f_0A852E();
        return;
    }
    w8(a0 + 0x8FU, 1U);
    set(0xA852EU);
    f_0A852E();
}

// P1 0x0A8908..0x0A892F, state
void CampaignActor::f_0A8908() {
    f_002790(u8(0x40U));
    f_0A5D64(u16(0x200U), u16(0xA0U), u16(0x100U), u8(4U), lng(0x6CU));
    set(0xA852EU);
    f_0A852E();
}

// P1 0x0A8930..0x0A895D, state
void CampaignActor::f_0A8930() {
    anim(0xA90A4U, 0x100U);
    palette(0x20EU, 0U);
    word(0x64U, 0x190U);
    word(0x1EU, 0x190U);
    set(0xA8536U);
    f_0A8536();
}

// P1 0x0A895E..0x0A8971, state
void CampaignActor::f_0A895E() {
    anim(0xA90E6U, 0x100U);
    set(0xA8536U);
    f_0A8536();
}

// P1 0x0A8972..0x0A8985, state
void CampaignActor::f_0A8972() {
    anim(0xA91C8U, 0x100U);
    set(0xA899CU);
    f_0A899C();
}

// P1 0x0A8986..0x0A899B, state
void CampaignActor::f_0A8986() {
    anim(0xA928CU, 0x100U);
    set(0xA899CU);
    f_0A899C();
}

// P1 0x0A899C..0x0A89E9, state
void CampaignActor::f_0A899C() {
    refresh();
    tick();
    if (bit(0x14U, 3U)) {
        const auto v = u32(byte(0x90U));
        if (u8(v) == 0U) {
            leave();
            return;
        }
        byte(0x90U) = u8(v - 1U);
        f_0A8504();
        return;
    }
    const auto v_2 = u32(byte(0x90U));
    if (u8(v_2) != 0U) {
        u8 d0{};
        if (u8(v_2) != 1U) {
            d0 = u8(v_2 - 1U);
        } else {
            byte(0x14U) |= 8U;
            d0 = u8(0x1EU);
        }
        byte(0x90U) = d0;
    }
    f_0A8504();
}

// P1 0x0A89EA..0x0A8A2B, state
void CampaignActor::f_0A89EA() {
    anim(0xA8D5CU, 0x100U);
    palette(0xC0U, 0U);
    palette(0xEFU, 0U);
    word(0x64U, 0xC8U);
    word(0x1EU, 0xC8U);
    byte(0x12U) = byte(0x17U);
    set(0xA8536U);
    f_0A8536();
}

// P1 0x0A8A2C..0x0A8A3F, state
void CampaignActor::f_0A8A2C() {
    anim(0xA8E02U, 0x100U);
    byte(0x8BU) = 0U;
    set(0xA854EU);
    f_0A854E();
}

// P1 0x0A8A40..0x0A8A53, state
void CampaignActor::f_0A8A40() {
    anim(0xA8E6CU, 0x100U);
    byte(0x8BU) = 0U;
    set(0xA854EU);
    f_0A854E();
}

// P1 0x0A8A54..0x0A8A71, state
void CampaignActor::f_0A8A54() {
    sound(0x10D1U);
    anim(0xA8EFEU, 0x100U);
    byte(0x8BU) = 0U;
    set(0xA854EU);
    f_0A854E();
}

// P1 0x0A8A72..0x0A8A79, state
void CampaignActor::f_0A8A72() {
    f_0A8A7E(u16(0x1F8U));
}

// P1 0x0A8A7A..0x0A8A7D, state
void CampaignActor::f_0A8A7A() {
    f_0A8A7E(u16(0x208U));
}

// P1 0x0A8A7E..0x0A8AB1, routine
void CampaignActor::f_0A8A7E(u16 d0) {
    f_0A5D62(d0, word(0x2CU), u16(0x200U), u8(4U));
    anim(0xA8F58U, 0x100U);
    word(0x64U, 0x65U);
    word(0x1EU, 0x65U);
    set(0xA8AB2U);
    f_0A8AB2();
}

// P1 0x0A8AB2..0x0A8AEF, state
void CampaignActor::f_0A8AB2() {
    f_0A5D7E();
    advance();
    tick();
    if (byte(0x7FU) != 0U) {
        f_0A8504();
        return;
    }
    sound(0x10D0U);
    anim(0xA8FFEU, 0x100U);
    set(0xA8580U);
    f_0A8504();
}

// P1 0x0A8AF0..0x0A8B1D, state
void CampaignActor::f_0A8AF0() {
    anim(0xA9454U, 0x100U);
    palette(0x506U, 0U);
    word(0x64U, 0x1F4U);
    word(0x1EU, 0x1F4U);
    set(0xA8536U);
    f_0A8536();
}

// P1 0x0A8B1E..0x0A8B21, state
void CampaignActor::f_0A8B1E() {
    set(0xA852EU);
    f_0A852E();
}

// P1 0x0A8B22..0x0A8B45, state
void CampaignActor::f_0A8B22() {
    palette(0x113U, 0U);
    anim(0xBA578U, 0x100U);
    set(0xA8B46U);
    f_0A8B46();
}

// P1 0x0A8B46..0x0A8B5D, state
void CampaignActor::f_0A8B46() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x0A963E..0x0A9649, state
void CampaignActor::f_0A963E() {
    byte(0x84U) = 2U;
    set(0xA964AU);
    f_0A964A();
}

// P1 0x0A964A..0x0A966F, state
void CampaignActor::f_0A964A() {
    if (f_0A5FC0()) {
        leave();
        return;
    }
    const u8 d0 = f_09063E(u8(6U));
    f_0A9670(u8(0U - (d0 - byte(0x84U))));
}

// P1 0x0A9670..0x0A9683, routine
void CampaignActor::f_0A9670(u8 d0) {
    u8 d0_2 = d0;
    while (ok) {
        if (d0_2 == 0U) break;
        f_0A9684();
        d0_2 = u8(d0_2 - 1U);
    }
}

// P1 0x0A9684..0x0A9781, routine
void CampaignActor::f_0A9684() {
    const auto d0 = u16(random(4U));
    const auto v = u16(d0 + d0);
    switch (u16(v + v)) {
    case 0U: {
        const auto a0 = u32(spawn(0xA97F6U, 0x1DU, 0x1013ECU).a0);
        f_0A9782(a0);
        return;
    }
    case 4U: {
        const auto a0_2 = u32(spawn(0xA97ECU, 0x1DU, 0x1013ECU).a0);
        f_0A9782(a0_2);
        return;
    }
    case 8U: {
        const auto a0_3 = u32(spawn(0x2FDEAU, 0x1DU, 0x1013ECU).a0);
        w16(a0_3 + 0x6CU, f_0A9782(a0_3) ^ 1U);
        w16(a0_3 + 0x6EU, 0x708U);
        w16(a0_3 + 0x70U, u8(rng()) & 1U);
        w16(a0_3 + 0x72U, u16((u8(rng()) & 3U) + 1U) * 0x10U);
        return;
    }
    case 0xCU: {
        const auto a0_4 = u32(spawn(0x3E260U, 0x1DU, 0x1013ECU).a0);
        const u32 d0_2 = f_0A9782(a0_4);
        w16(a0_4 + 0x6CU, 0U);
        const auto d0_3 = u8(rng());
        const auto v_2 = u16(d0_3 + 0x20U);
        w16(a0_4 + 0x6EU, f_002F5A((u32(v_2) << 16) | (((d0_2 & 0xFFFF0000U) | v_2) >> 16), 0U, 0U, 0U, 0U, 0x10E76AU).d0 >> 16);
        w16(a0_4 + 0x70U, 0xFFFFU);
        w16(a0_4 + 0x72U, 0U);
        return;
    }
    default: fail();
    }
}

// P1 0x0A9782..0x0A97BB, routine
u32 CampaignActor::f_0A9782(u32 a0) {
    if ((u8(rng()) & 1U) != 0U) return (f_0A97BC(0x1700000U, 0x1300000U, a0) & 0xFFFF0000U) | 1U;
    return (f_0A97BC(0xFFD00000U, 0x1300000U, a0) & 0xFFFF0000U) | 0U;
}

// P1 0x0A97BC..0x0A97EB, routine
u32 CampaignActor::f_0A97BC(u32 d0, u32 d1, u32 a0) {
    w8(a0 + 0x67U, 6U);
    const auto got = f_002F5A(d0, d1, 0U, 0U, 0U, 0x10E76AU);
    const u32 d0_2 = got.d0;
    const u32 d1_2 = got.d1;
    return f_002EAA(u16(d0_2 >> 16), u16(d1_2 >> 16), a0 + 0x28U, 0x10E76AU).d0;
}

// P1 0x0AA23C..0x0AA2A9, state
void CampaignActor::f_0AA23C() {
    refresh();
    u32 a1 = 0xAB94AU;
    while (ok) {
        if (r32(a1) == 0xFFFFFFFFU) break;
        const auto got = spawn(0xAA31CU, 0xEU);
        const auto a0 = u32(got.a0);
        const auto carry = got.made;
        if (carry) {
            w32(a0 + 0x6CU, lng(0x6CU));
            w32(a0 + 0x70U, lng(0x70U));
            w8(a0 + 0x7EU, byte(0x7EU));
        }
        w32(a0 + 0x84U, r32(a1));
        place(a0, r16(a1 + 4U), r16(a1 + 6U));
        a1 = a1 + 8U;
    }
    lng(0x84U, 0xAB92EU);
    f_0AA2E2();
    set(0xAA2AAU);
    f_0AA2AA();
}

// P1 0x0AA2AA..0x0AA2DF, state
void CampaignActor::f_0AA2AA() {
    if (byte(0x8CU) == 0U) {
        const auto v = word(0x8AU);
        word(0x8AU, v - 1U);
        if (s16(v - 1U) >= 0) return;
    } else if (byte(0x8DU) == 0U) return;
    if (!f_0AA2E2()) {
        f_0AA2E0();
        return;
    }
    w8(lng(0xCU) + 0x5EU, 1U);
    set(0xAA2E0U);
    f_0AA2E0();
}

// P1 0x0AA2E0..0x0AA2E1, state
void CampaignActor::f_0AA2E0() {
}

// P1 0x0AA2E2..0x0AA31B, routine
bool CampaignActor::f_0AA2E2() {
    const auto a0 = lng(0x84U);
    const auto v = u16(r8(a0));
    if (s8(v) < 0) return true;
    word(0x88U, v);
    const auto v_2 = u16(r8(a0 + 1U));
    const auto v_3 = u16(v_2 + v_2);
    word(0x8AU, v_3);
    byte(0x8CU) = u8(v_3 == 0U ? 0xFFU : 0U);
    byte(0x8DU) = 0U;
    lng(0x84U, a0 + 2U);
    return false;
}

// P1 0x0AA31C..0x0AA31F, state
void CampaignActor::f_0AA31C() {
    f_0AA320();
}

// P1 0x0AA320..0x0AA33D, routine
void CampaignActor::f_0AA320() {
    const auto a0 = lng(0x84U);
    if (r16(lng(0xCU) + 0x88U) != r16(a0)) return;
    lng(0U, r32(a0 + 2U));
    lng(0x84U, a0 + 6U);
}

// P1 0x0AA33E..0x0AA3B7, state
void CampaignActor::f_0AA33E() {
    const auto got = spawn(0xAA456U, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) {
        w32(a0 + 0x6CU, lng(0x6CU));
        w32(a0 + 0x70U, lng(0x70U));
        w8(a0 + 0x7EU, byte(0x7EU));
    }
    byte(0x13U) |= 4U;
    word(0xA0U, 0x100U);
    anim(0xAAC22U, 0x100U);
    palette(0x248U, 0U);
    word(0x64U, 0xC8U);
    word(0x1EU, 0xC8U);
    lng(0x98U, 0xAB85EU);
    word(0x9CU, 0U);
    byte(0x9EU) = 0U;
    byte(0x90U) = 0xFFU;
    set(0xAA3B8U);
    f_0AA3B8();
}

// P1 0x0AA3B8..0x0AA3D5, state
void CampaignActor::f_0AA3B8() {
    if (f_010DEC()) set(0xAA3D6U);
    f_0AA422();
    tick();
    f_0AA320();
}

// P1 0x0AA3D6..0x0AA421, state
void CampaignActor::f_0AA3D6() {
    sound(0x1035U);
    byte(0x13U) &= 0xFBU;
    w8(lng(0xCU) + 0x8DU, 1U);
    f_012BA8();
    f_09B13C();
    release_palettes();
    set(0x5096U);
    word(0x64U, 0x190U);
    word(0x1EU, 0x190U);
    word(0x2CU, word(0x2CU) - 0x20U);
    free_children();
}

// P1 0x0AA422..0x0AA42D, routine
void CampaignActor::f_0AA422() {
    byte(0x8FU) = u8(byte(0xA2U) >> 3);
}

// P1 0x0AA456..0x0AA47F, state
void CampaignActor::f_0AA456() {
    anim(0xAAD82U, 0x100U);
    palette(0x248U, 0U);
    byte(0x13U) |= 4U;
    set(0xAA480U);
    f_0AA480();
}

// P1 0x0AA480..0x0AA4B1, state
void CampaignActor::f_0AA480() {
    const auto a0 = lng(0xCU);
    byte(0x8FU) = r8(a0 + 0x8FU);
    word(0x1EU, r16(a0 + 0x1EU));
    lng(0x3CU, r32(a0 + 0x3CU));
    lng(0x40U, r32(a0 + 0x40U));
    if (r8(a0 + 0x90U) == 0U) {
        tick();
        return;
    }
    byte(0x8FU) = 0x10U;
    tick();
}

// P1 0x0AA4B2..0x0AA4CB, state
void CampaignActor::f_0AA4B2() {
    w8(lng(0x70U) + 0x6CU, 2U);
    w8(lng(0x70U) + 0x6DU, 1U);
    set(0xAA4CCU);
    f_0AA4CC();
}

// P1 0x0AA4CC..0x0AA4E1, state
void CampaignActor::f_0AA4CC() {
    if (s8(r8(lng(0x70U) + 0x6DU)) >= 0) {
        f_0AA320();
        return;
    }
    set(0xAA4E2U);
    f_0AA320();
}

// P1 0x0AA4E2..0x0AA4F1, state
void CampaignActor::f_0AA4E2() {
    w8(lng(0x70U) + 0x6DU, 8U);
    set(0xAA4F2U);
    f_0AA4F2();
}

// P1 0x0AA4F2..0x0AA4F5, state
void CampaignActor::f_0AA4F2() {
    f_0AA320();
}

// P1 0x0AA4F6..0x0AA503, state
void CampaignActor::f_0AA4F6() {
    w8(lng(0x70U) + 0x6DU, 4U);
    f_0AA320();
}

// P1 0x0AA504..0x0AA547, state
void CampaignActor::f_0AA504() {
    sound(0x1033U);
    refresh();
    f_0AA54C(u16(0U));
    f_0AA54C(u16(1U));
    f_0AA54C(u16(2U));
    f_0AA54C(u16(3U));
    f_0AA54C(u16(4U));
    f_09B132();
    set(0xAA548U);
    f_0AA548();
}

// P1 0x0AA548..0x0AA54B, state
void CampaignActor::f_0AA548() {
    f_0AA320();
}

// P1 0x0AA54C..0x0AA59F, routine
void CampaignActor::f_0AA54C(u16 d0) {
    const auto got = spawn(0xAA7B4U, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) {
        w32(a0 + 0x6CU, lng(0x6CU));
        w32(a0 + 0x70U, lng(0x70U));
        w8(a0 + 0x7EU, byte(0x7EU));
    }
    w16(a0 + 0x64U, 0x1F4U);
    w16(a0 + 0x1EU, 0x1F4U);
    w8(a0 + 0x13U, r8(a0 + 0x13U) | 4U);
    w8(a0 + 0x84U, d0);
    place(a0, r16(s16(d0 + d0) + 0xAA5A0U), 0xFFE0U);
}

// P1 0x0AA5AA..0x0AA5F1, state
void CampaignActor::f_0AA5AA() {
    const auto a0 = u32(emitter(0xAB8DCU));
    w16(a0 + 0x64U, 0x190U);
    w16(a0 + 0x1EU, 0x190U);
    const auto got = spawn(0xAA5FCU, 0xEU);
    const auto a0_2 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        set(0xAA5F2U);
        f_0AA5F2();
        return;
    }
    w32(a0_2 + 0x6CU, lng(0x6CU));
    w32(a0_2 + 0x70U, lng(0x70U));
    w8(a0_2 + 0x7EU, byte(0x7EU));
    set(0xAA5F2U);
    f_0AA5F2();
}

// P1 0x0AA5F2..0x0AA5FB, state
void CampaignActor::f_0AA5F2() {
    refresh();
    f_0AA320();
}

// P1 0x0AA5FC..0x0AA607, state
void CampaignActor::f_0AA5FC() {
    byte(0x91U) = 0x3CU;
    set(0xAA608U);
    f_0AA608();
}

// P1 0x0AA608..0x0AA62F, state
void CampaignActor::f_0AA608() {
    const auto v = u8(byte(0x91U) - 1U);
    byte(0x91U) = v;
    if (s8(v) < 0) {
        leave();
        return;
    }
    if ((v & 1U) != 0U) return;
    sound(0x1026U);
}

// P1 0x0AA630..0x0AA67B, state
void CampaignActor::f_0AA630() {
    sound(0x10CBU);
    f_0A5D64(u16(0xE0U), u16(0x172U), u16(0xC0U), u8(4U), lng(0x6CU));
    w8(lng(0x70U) + 0x6DU, 2U);
    w8(lng(0x70U) + 0x6CU, 4U);
    const auto a4 = lng(0x70U);
    w8(a4 + 0x70U, 3U);
    w8(a4 + 0x8CU, 0U);
    set(0xAA67CU);
    f_0AA67C();
}

// P1 0x0AA67C..0x0AA69B, state
void CampaignActor::f_0AA67C() {
    if (r8(lng(0x6CU) + 0x7FU) != 0U) {
        f_0AA69C();
        return;
    }
    w8(lng(0xCU) + 0x8DU, 1U);
    f_0AA6A0();
    set(0xAA69CU);
    f_0AA69C();
}

// P1 0x0AA69C..0x0AA69F, state
void CampaignActor::f_0AA69C() {
    f_0AA320();
}

// P1 0x0AA6A0..0x0AA6AB, routine
void CampaignActor::f_0AA6A0() {
    sound(0x1028U);
}

// D0 and D1 as the scene's parts that ran just before this one leave them. Each ends in 0x0AA320, which loads the scene's
// step into D0. Those in state 0x0AA31C do nothing else. The one before them has just drawn a sprite, which leaves
// 0x0F00 | height in D1 (0x07A980), and then stepped its animation, which puts the wait it looked at last into the low
// byte (0x002B32): the one that has just run out, or the one in progress.
CampaignActor::Registers CampaignActor::left_by_scene_parts() {
    Registers left{r16(lng(0xCU) + 0x88U), 0U};
    auto before = lng(4U);
    while (before > 0x1010A4U && before < 0x105900U && r32(before) == 0xAA31CU) before = r32(before + 4U);
    if (before < 0x1010A4U || before >= 0x105900U) return left;
    auto script = r32(before + 0x20U);
    if (script < 0x1000U || script >= 0x100000U) return left;
    if (r8(before + 0x24U) == 0U) {
        script -= 2U;
    } else {
        for (int command = 0; command < 8 && r8(script) != 0U; ++command) {
            if (r8(script) == 8U) script = r32(script + 2U);
            else if (r8(script) == 4U) script += 8U;
            else return left;
        }
    }
    left.d1 = u16(0x0F00U | r8(script + 1U));
    return left;
}

// P1 0x0AA6AC..0x0AA731, state. The layer gets no map (A1 = A2 = 0) and the leftover D0, D1 as its origin: nothing shows it.
void CampaignActor::f_0AA6AC(Registers left) {
    w8(0x10D63EU, r8(0x10D63EU) | 2U);
    w8(0x10D63EU, r8(0x10D63EU) | 4U);
    hide_layer(0x10D5BEU);
    f_096A74(left.d0, left.d1, 0x10D5BEU, 0U, 0U);
    w8(lng(0x70U) + 0x87U, 0x80U);
    w8(lng(0x70U) + 0x6DU, 0U);
    w8(lng(0x70U) + 0x6CU, 0U);
    const auto a4 = lng(0x70U);
    w8(a4 + 0x70U, 2U);
    w8(a4 + 0x8CU, 0U);
    f_0A5D64(u16(0xE0U), u16(0xF0U), u16(0x50U), u8(4U), lng(0x6CU));
    sound(0x2FU);
    set(0xAA732U);
    f_0AA732();
}

// P1 0x0AA732..0x0AA74D, state
void CampaignActor::f_0AA732() {
    if (r8(lng(0x6CU) + 0x7FU) != 0U) {
        f_0AA74E();
        return;
    }
    w8(lng(0xCU) + 0x8DU, 1U);
    set(0xAA74EU);
    f_0AA74E();
}

// P1 0x0AA74E..0x0AA751, state
void CampaignActor::f_0AA74E() {
    f_0AA320();
}

// P1 0x0AA752..0x0AA7AF, state
void CampaignActor::f_0AA752() {
    refresh();
    f_002A18(u16(0x100U), lng(0x6CU) + 0x20U, 0U);
    w8(lng(0x70U) + 0x6CU, 1U);
    const auto a0 = u32(emitter(0xAB88AU));
    w16(a0 + 0x64U, 0x190U);
    w16(a0 + 0x1EU, 0x190U);
    const auto a4 = lng(0x70U);
    w8(a4 + 0x70U, 0U);
    w8(a4 + 0x8CU, 0U);
    sound(0x102FU);
    set(0xAA7B0U);
    f_0AA7B0();
}

// P1 0x0AA7B0..0x0AA7B3, state
void CampaignActor::f_0AA7B0() {
    f_0AA320();
}

// P1 0x0AA7B4..0x0AA7FB, state
void CampaignActor::f_0AA7B4() {
    const auto d0 = u16(random(0x800U));
    const auto d0_2 = u16(byte(0x84U));
    f_0A5D62(u16(r16(s16(d0_2 + d0_2) + 0xAA850U) + word(0x28U)), u16(0x10U), u16(d0 + 0x800U), u8(4U));
    byte(0x86U) = 0xAU;
    byte(0x85U) = u8(rng());
    set(0xAA7FCU);
    f_0AA7FC();
}

// P1 0x0AA7FC..0x0AA849, state
void CampaignActor::f_0AA7FC() {
    f_0A5D7E();
    advance();
    if (byte(0x7FU) == 0U) {
        leave();
        return;
    }
    const auto v = u32(byte(0x85U));
    byte(0x85U) = u8(v - 0x40U);
    if (u8(v) < 0x40U) {
        const auto a0 = u32(spawn(0x507EU, 0xEU).a0);
        inherit(a0, 0U, 0U);
    }
    const auto v_2 = u32(byte(0x86U));
    byte(0x86U) = u8(v_2 - 1U);
    if (u8(v_2) != 1U) return;
    byte(0x13U) &= 0xFBU;
}

// P1 0x0AA85A..0x0AA8B7, state
void CampaignActor::f_0AA85A() {
    byte(0x13U) &= 0xFBU;
    word(0x64U, 0xFFF1U);
    word(0x1EU, 0xFFF1U);
    byte(0x8EU) = 0xFFU;
    palette(0x101U, 0U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x74U, 0xFFFFF400U);
    refresh();
    word(0x88U, divu(u16(0U - u16(floor_below(u16(0U - word(0x40U))).d0)), 5U));
    set(0xAA8B8U);
    f_0AA8B8();
}

// P1 0x0AA8B8..0x0AA90B, state
void CampaignActor::f_0AA8B8() {
    const u8 d0 = f_0AA90C();
    if (d0 != byte(0x8EU)) {
        byte(0x8EU) = d0;
        const auto v = u16(d0 + d0);
        anim(r32(s16(v + v) + 0xAB1A0U), 0x100U);
    }
    lng(0x34U, lng(0x34U) + lng(0x74U));
    collide_surface();
    tick();
    if (!bit(0x13U, 6U)) {
        f_0AA320();
        return;
    }
    set(0xAA94AU);
    f_0AA320();
}

// P1 0x0AA90C..0x0AA947, routine
u8 CampaignActor::f_0AA90C() {
    const auto got = floor_below(u16(0U - word(0x40U)));
    const auto d0 = u16(got.d0);
    const auto carry = got.hit;
    if (!carry) return u8(0U);
    auto d2 = word(0x88U);
    auto d0_2 = u16(0U);
    while (ok) {
        if (d2 >= u16(0U - d0)) return u8(d0_2);
        if (u16(d0_2 + 1U) >= 3U) break;
        d2 = u16(d2 + word(0x88U));
        d0_2 = u16(d0_2 + 1U);
    }
    return u8(3U);
}

// P1 0x0AA94A..0x0AA963, state
void CampaignActor::f_0AA94A() {
    anim(0xAB236U, 0x100U);
    byte(0x5FU) = 0U;
    set(0xAA964U);
    f_0AA964();
}

// P1 0x0AA964..0x0AA989, state
void CampaignActor::f_0AA964() {
    if (byte(0x5FU) != 0U) {
        byte(0x5FU) = 0U;
        w8(lng(0xCU) + 0x8DU, 1U);
    }
    refresh();
    tick();
    f_0AA320();
}

// P1 0x0AA98A..0x0AA9AD, state
void CampaignActor::f_0AA98A() {
    f_0AAC16();
    f_0A5D62(u16(0x120U), word(0x2CU), u16(0x140U), u8(4U));
    byte(0x8CU) = 0U;
    f_0AAA62();
}

// P1 0x0AA9AE..0x0AA9D1, state
void CampaignActor::f_0AA9AE() {
    f_0AAC16();
    f_0A5D62(u16(0x138U), word(0x2CU), u16(0x170U), u8(4U));
    byte(0x8CU) = 1U;
    f_0AAA62();
}

// P1 0x0AA9D2..0x0AA9F5, state
void CampaignActor::f_0AA9D2() {
    f_0AAC16();
    f_0A5D62(u16(0x150U), word(0x2CU), u16(0x360U), u8(4U));
    byte(0x8CU) = 0U;
    f_0AAA62();
}

// P1 0x0AA9F6..0x0AAA19, state
void CampaignActor::f_0AA9F6() {
    f_0AAC16();
    f_0A5D62(u16(0x1F0U), word(0x2CU), u16(0x200U), u8(4U));
    byte(0x8CU) = 0U;
    f_0AAA62();
}

// P1 0x0AAA1A..0x0AAA3D, state
void CampaignActor::f_0AAA1A() {
    f_0AAC16();
    f_0A5D62(u16(0x208U), word(0x2CU), u16(0x320U), u8(4U));
    byte(0x8CU) = 1U;
    f_0AAA62();
}

// P1 0x0AAA3E..0x0AAA61, state
void CampaignActor::f_0AAA3E() {
    f_0AAC16();
    f_0A5D62(u16(0x220U), word(0x2CU), u16(0x1D0U), u8(4U));
    byte(0x8CU) = 0U;
    f_0AAA62();
}

// P1 0x0AAA62..0x0AAAD7, routine
void CampaignActor::f_0AAA62() {
    if (byte(0x8CU) != 0U) {
        anim(0xAB5EAU, 0x100U);
        palette(0x9FU, 0U);
    } else {
        anim(0xAB434U, 0x100U);
        palette(0x20EU, 0U);
    }
    if (s16(word(0x28U) - word(0x78U)) < 0) {
        byte(0x13U) |= 1U;
    } else {
        byte(0x13U) &= 0xFEU;
    }
    word(0x64U, 0xFFF1U);
    word(0x1EU, 0xFFF1U);
    set(0xAAAD8U);
    f_0AAAD8();
}

// P1 0x0AAAD8..0x0AAAFB, state
void CampaignActor::f_0AAAD8() {
    f_0A5D7E();
    if (byte(0x7FU) == 0U) set(0xAAAFCU);
    collide_surface();
    tick();
    f_0AA320();
}

// P1 0x0AAAFC..0x0AAB2D, state
void CampaignActor::f_0AAAFC() {
    if (byte(0x8CU) != 0U) {
        anim(0xAB668U, 0x100U);
        set(0xAAB2EU);
        f_0AAB2E();
        return;
    }
    anim(0xAB4B2U, 0x100U);
    set(0xAAB2EU);
    f_0AAB2E();
}

// P1 0x0AAB2E..0x0AAB3D, state
void CampaignActor::f_0AAB2E() {
    stand();
    tick();
    f_0AA320();
}

// P1 0x0AAB3E..0x0AAB85, state
void CampaignActor::f_0AAB3E() {
    sound(0x1145U);
    if (byte(0x8CU) != 0U) {
        anim(0xAB6BEU, 0x100U);
        set(0xAAB86U);
        f_0AAB86();
        return;
    }
    const auto d0 = u8(rng());
    anim(r32((d0 & 4U) + 0xAAB96U), 0x100U);
    f_0AABD2();
    set(0xAAB86U);
    f_0AAB86();
}

// P1 0x0AAB86..0x0AAB95, state
void CampaignActor::f_0AAB86() {
    refresh();
    tick();
    f_0AA320();
}

// P1 0x0AAB9E..0x0AABB3, state
void CampaignActor::f_0AAB9E() {
    anim(0xAB77CU, 0x100U);
    set(0xAABB4U);
    f_0AABB4();
}

// P1 0x0AABB4..0x0AABD1, state
void CampaignActor::f_0AABB4() {
    refresh();
    if (!tick()) {
        f_0AA320();
        return;
    }
    w8(lng(0xCU) + 0x8DU, 1U);
    f_0AA320();
}

// P1 0x0AABD2..0x0AABF3, animation callback
void CampaignActor::f_0AABD2() {
    byte(0x8DU) = u8((u8(rng()) & 1U) == 0U ? 0xFFU : 0U);
    word(0x26U, (u8(rng()) & 0x18U) + 0xF0U);
}

// P1 0x0AABF4..0x0AAC05, animation callback
void CampaignActor::f_0AABF4() {
    byte(0x8DU) = u8(u8(random(3U)) + 1U);
}

// P1 0x0AAC06..0x0AAC15, animation callback
void CampaignActor::f_0AAC06() {
    byte(0x8DU) = u8(u8(rng()) & 3U);
}

// P1 0x0AAC16..0x0AAC21, routine
void CampaignActor::f_0AAC16() {
    byte(0x13U) |= 0x20U;
    snap_to_floor();
}

// P1 0x0BF174..0x0BF18F, routine
bool CampaignActor::f_0BF174() {
    collide_surface();
    if (bit(0x13U, 6U)) return true;
    return false;
}

// P1 0x0BF190..0x0BF1EF, routine
void CampaignActor::f_0BF190() {
    if (byte(0x82U) == 0U) {
        slide_surface();
        if (bit(0x13U, 6U)) return;
        lng(0x34U, lng(0x34U) - 0x5000U);
        byte(0x82U) = 0xFFU;
        return;
    }
    lng(0x34U, lng(0x34U) + lng(0x70U));
    if (sword(0x2CU) <= 0xD8) byte(0x83U) = 0xFFU;
    if (s8(byte(0x83U)) >= 0) {
        byte(0x83U) = u8(byte(0x83U) - 1U);
        advance();
    } else {
        byte(0x82U) = u8(!f_0BF174() ? 0xFFU : 0U);
    }
}

// P1 0x0BF1F0..0x0BF28D, routine
void CampaignActor::f_0BF1F0() {
    u32 v{};
    u32 d0{};
    u32 a0{};
    bool carry{};
    u32 a0_2{};
    bool carry_2{};
    u32 a0_3{};
    bool carry_3{};
    u32 d0_2{};
    v = u32(byte(0x8BU));
    if (u8(v) != 0U) byte(0x8BU) = u8(v - 1U);
    d0 = lng(0x6CU);
    if (s32(d0) >= 0) {
        if (f_0032BC(d0).carry) {
            const auto got = f_003462(0U, 0U, 0xBF154U);
            a0 = got.a0;
            carry = got.carry;
            byte(0x89U) = u8(!carry ? 0xFFU : 0U);
            if (!carry) lng(0x6CU, a0);
            goto at_0BF260;
        }
        lng(0x6CU, 0xFFFFFFFFU);
    }
    {
        const auto got_2 = f_003462(0U, 0U, 0xBF154U);
        a0_2 = got_2.a0;
        carry_2 = got_2.carry;
    }
    byte(0x89U) = u8(!carry_2 ? 0xFFU : 0U);
    if (carry_2) {
        const auto got_3 = f_003400();
        a0_3 = got_3.a0;
        carry_3 = got_3.carry;
        if (!carry_3) lng(0x6CU, a0_3);
    } else {
        lng(0x6CU, a0_2);
    }
at_0BF260:
    d0_2 = lng(0x6CU);
    if (s32(d0_2) < 0) {
        byte(0x87U) = 0xFFU;
        return;
    }
    byte(0x87U) = u8((bit(0x13U, 0U) ? 0xFFU : 0U) ^ (s16(r16(d0_2 + 0x3CU) - word(0x3CU)) < 0 ? 0xFFU : 0U));
}

// P1 0x0BF28E..0x0BF2EF, routine
bool CampaignActor::f_0BF28E() {
    const auto d0 = lng(0x6CU);
    const auto v = u16(peek16(d0 + 0x3CU) - word(0x3CU));
    const auto v_2 = u16(peek16(d0 + 0x2CU) - word(0x2CU));
    if (u16(word(0x3CU) - 0x20U) >= 0x100U || byte(0x8BU) != 0U || s32(d0) < 0 || u8((s16(v) < 0 ? 0xFFU : 0U) ^ (bit(0x13U, 0U) ? 0xFFU : 0U)) == 0U || s16(v_2) < 0) {
        return false;
    }
    return u16(v_2 - (s16(v) >= 0 ? v : 0U - v) - 0x10U) < 0x20U;
}

// P1 0x0BF2F0..0x0BF31F, routine
bool CampaignActor::f_0BF2F0() {
    if (u16(word(0x3CU) - 0x20U) >= 0x100U || byte(0x8BU) != 0U || (byte(0x87U) & byte(0x89U)) == 0U) return false;
    return true;
}

// P1 0x0BF320..0x0BF34B, routine
bool CampaignActor::f_0BF320() {
    if (s32(lng(0x30U)) < 0) {
        if (s16(word(0x3CU) - 0x30U) < 0) return true;
        return false;
    }
    if (s16(word(0x3CU) - 0x110U) >= 0) return true;
    return false;
}

// P1 0x0BF34C..0x0BF397, routine
bool CampaignActor::f_0BF34C() {
    if (s32(lng(0x6CU)) < 0 || sword(0x2CU) >= 0x138 || byte(0x8EU) != 0U) return false;
    if (byte(0x89U) != 0U) {
        if (u8(byte(0x8CU) | byte(0x8DU)) != 0U) return true;
    }
    const auto d0 = u8(rng());
    if ((d0 & 0xFU) < byte(0x8AU)) return true;
    return false;
}

// P1 0x0BF398..0x0BF41B, routine
bool CampaignActor::f_0BF398() {
    if (byte(0x80U) != 0U) byte(0x80U) = u8(byte(0x80U) - 1U);
    const auto d0 = lng(0x6CU);
    const auto v = u32(word(0x40U));
    const auto v_2 = u32(peek16(d0 + 0x40U));
    const auto v_3 = u16(v - v_2);
    const auto v_4 = u16(word(0x3CU) - peek16(d0 + 0x3CU));
    const u16 d1 = s16(v_4) >= 0 ? v_4 : u16(0U - v_4);
    if (s32(d0) < 0 || byte(0x87U) == 0U || u16(v) == u16(v_2) || s16(v_3) < 0 || u16(d1 + d1) < v_3 || s32(lng(0x6CU)) < 0) {
        return false;
    }
    const auto d0_2 = u8(rng());
    const auto a1 = lng(0x6CU);
    byte(0x86U) = u8(heading(u16((d0_2 & 0x1FU) - 0x10U + r16(a1 + 0x3CU) - word(0x3CU)), u16(r16(a1 + 0x40U) - word(0x40U))));
    return true;
}

// P1 0x0BF41C..0x0BF453, routine
bool CampaignActor::f_0BF41C() {
    const auto v = word(0x3CU);
    if (byte(0x90U) != 0U || s16(v - 0x20U) < 0 || s16(v - 0x300U) >= 0) return false;
    if (u16(u32(strike(0xBF0ECU).hit_class)) == 0U) return false;
    return true;
}

// P1 0x0BF454..0x0BF49D, animation callback
void CampaignActor::f_0BF454() {
    const auto a0 = u32(spawn(0xC005CU, 0x1DU, 0x1013ECU).a0);
    inherit(a0, 0U, 0x10U);
    if (s32(lng(0x6CU)) >= 0) {
        w8(a0 + 0x7EU, byte(0x86U));
        return;
    }
    w8(a0 + 0x7EU, 0x80U);
    if (!bit(0x13U, 0U)) return;
    w8(a0 + 0x7EU, 0U);
}

// P1 0x0BF49E..0x0BF4E9, routine
bool CampaignActor::f_0BF49E() {
    if (s32(lng(0x6CU)) < 0) return false;
    if (sword(0x2CU) <= 0xD8 || byte(0x8FU) != 0U) return false;
    if (byte(0x89U) != 0U) {
        if (u8(byte(0x8CU) | byte(0x8DU)) != 0U) return true;
    }
    const auto d0 = u8(rng());
    if ((d0 & 0xFU) < byte(0x8AU)) return true;
    return false;
}

// P1 0x0BF4EA..0x0BF519, routine
bool CampaignActor::f_0BF4EA() {
    if (byte(0x90U) != 0U) return false;
    if (byte(0x88U) == 0U) {
        if (byte(0x8DU) != 0U) return true;
        return false;
    }
    if (byte(0x8CU) != 0U) return true;
    return false;
}

// P1 0x0BF51A..0x0BF587, routine
void CampaignActor::f_0BF51A() {
    if (byte(0x81U) != 0U) byte(0x81U) = u8(byte(0x81U) - 1U);
    if (byte(0x90U) != 0U) {
        byte(0x90U) = u8(byte(0x90U) - 1U);
    } else {
        hurt();
    }
    if (byte(0x58U) != 0U) {
        byte(0x58U) = 0U;
        if (byte(0x81U) == 0U) {
            f_08BF20();
            byte(0x81U) = 0xCU;
        }
        if (word(0x4EU) < word(0x74U)) {
            word(0x74U, word(0x74U) - word(0x76U));
            f_0C02F0();
        }
    }
    if (!bit(0x14U, 7U)) {
        f_0BF588();
        return;
    }
    set(0xBFC82U);
    f_0BF588();
}

// P1 0x0BF588..0x0BF59F, routine
void CampaignActor::f_0BF588() {
    if (byte(0x85U) != 0U) return;
    if (!offscreen(0xBF15CU, false)) return;
    f_0BF5A0();
}

// P1 0x0BF5A0..0x0BF5D7, state
void CampaignActor::f_0BF5A0() {
    f_090670();
    w8(0x10C35DU, 0U);
    w8(0x10C35EU, 0U);
    f_09F1B6(u8(0U));
    f_09F1B6(u8(1U));
    f_098C24();
    f_09ACBE(u8(0U));
    w8(0x10E7F4U, 0U);
    leave();
}

// P1 0x0BF5D8..0x0BF5E9, animation callback
void CampaignActor::f_0BF5D8() {
    spawn(0xBFF4EU, 0x2CU);
}

// P1 0x0BF5EA..0x0BF5FB, animation callback
void CampaignActor::f_0BF5EA() {
    spawn(0xBFF62U, 0x2CU);
}

// P1 0x0BF5FC..0x0BF637, animation callback
void CampaignActor::f_0BF5FC() {
    const auto a0 = u32(spawn(0xC01D6U, 0xEU, 0x1013ECU).a0);
    if (bit(0x13U, 0U)) {
        w8(a0 + 0x7EU, 0U);
    } else {
        w8(a0 + 0x7EU, 0x80U);
    }
    inherit(a0, 0xFFC8U, 0x18U);
    sound(0x10F4U);
}

// P1 0x0BF638..0x0BF681, animation callback
void CampaignActor::f_0BF638() {
    const auto a0 = u32(spawn(0xC01D6U, 0xEU, 0x1013ECU).a0);
    if (bit(0x13U, 0U)) {
        w8(a0 + 0x7EU, 0x20U);
    } else {
        w8(a0 + 0x7EU, 0x60U);
    }
    inherit(a0, 0xFFD8U, 0x40U);
    sound(0x10F4U);
}

// P1 0x0BF682..0x0BF68B, state
void CampaignActor::f_0BF682() {
    w8(0x10E7F4U, 0xFFU);
    set(0xBF68CU);
    f_0BF68C();
}

// P1 0x0BF68C..0x0BF69B, state
void CampaignActor::f_0BF68C() {
    if (r8(0x10E7F4U) != 0U) return;
    leave();
}

// P1 0x0BF69C..0x0BF6B5, state
void CampaignActor::f_0BF69C() {
    const auto d0 = u32(difficulty(0xF70A2U));
    word(0x4EU, d0);
    if (u16(d0) == 0U) {
        fail("trap");
        return;
    }
    const auto d0_2 = u16(divu(d0, 5U));
    word(0x76U, d0_2);
    word(0x74U, d0 - d0_2);
    lng(0x54U, 0xF721AU);
    word(0x64U, 0U);
    word(0x1EU, 0U);
    palette(0x38EU, 1U);
    byte(0x84U) = 0U;
    spawn(0xBFEE6U, 0x1DU);
    spawn(0xBFEF4U, 0x1DU);
    spawn(0xBFECAU, 0x1DU);
    spawn(0xBFED8U, 0x1DU);
    byte(0x8BU) = 0U;
    byte(0x8AU) = 0U;
    byte(0x80U) = 0U;
    byte(0x81U) = 0U;
    byte(0x85U) = 0xFFU;
    byte(0x88U) = 0xFFU;
    if (word(0x28U) < 0x8C0U) {
        byte(0x13U) |= 1U;
        byte(0x88U) = 0U;
    }
    f_0BF1F0();
    set(0xBF77AU);
}

// P1 0x0BF77A..0x0BF7A1, state
void CampaignActor::f_0BF77A() {
    lng(0x50U, 0U);
    anim(0xBEB9CU, 0x100U);
    f_0BF7CC();
    lng(0x30U, lng(0x60U));
    set(0xBF7A2U);
    f_0BF7A2();
}

// P1 0x0BF7A2..0x0BF7CB, state
void CampaignActor::f_0BF7A2() {
    advance();
    tick();
    if (u16(word(0x3CU) - 0x30U) >= 0xE0U) {
        f_0BF51A();
        return;
    }
    byte(0x85U) = 0U;
    set(0xBF7E2U);
    f_0BF51A();
}

// P1 0x0BF7CC..0x0BF7E1, routine
void CampaignActor::f_0BF7CC() {
    lng(0x60U, byte(0x88U) == 0U ? 0x60000U : 0xFFFA0000U);
}

// P1 0x0BF7E2..0x0BF80D, state
void CampaignActor::f_0BF7E2() {
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    anim(0xBEEA0U, 0x100U);
    word(0x78U, 0x5AU);
    lng(0x60U, 0U);
    set(0xBF80EU);
    f_0BF80E();
}

// P1 0x0BF80E..0x0BF843, state
void CampaignActor::f_0BF80E() {
    byte(0x90U) = 0x1EU;
    f_0BF1F0();
    slide_surface();
    tick();
    const auto v = u32(word(0x78U));
    word(0x78U, v - 1U);
    if (u16(v) != 1U) {
        f_0BF51A();
        return;
    }
    lng(0x50U, 0xBE884U);
    byte(0x90U) = 1U;
    set(0xBF844U);
    f_0BF51A();
}

// P1 0x0BF844..0x0BF883, state
void CampaignActor::f_0BF844() {
    f_0BF7CC();
    if (u8(byte(0x88U) ^ (bit(0x13U, 0U) ? 0xFFU : 0U)) == 0U) {
        anim(0xBEC10U, 0x100U);
        set(0xBF884U);
        f_0BF884();
        return;
    }
    anim(0xBEB9CU, 0x100U);
    set(0xBF884U);
    f_0BF884();
}

// P1 0x0BF884..0x0BF92F, state
void CampaignActor::f_0BF884() {
    f_0BF1F0();
    f_0BF190();
    tick();
    if (s32(lng(0x6CU)) < 0) set(0xBFA36U);
    if (byte(0x87U) == 0U) set(0xBF930U);
    if (f_0BF28E()) set(0xBF9ECU);
    if (f_0BF2F0()) set(0xBF9D8U);
    if (f_0BF41C()) set(0xBFC26U);
    if (f_0BF398()) set(0xBF97CU);
    if (f_0BF320()) set(0xBF970U);
    if (f_0BF34C()) set(0xBFB3CU);
    if (f_0BF49E()) set(0xBFBE6U);
    if (f_0BF4EA()) set(0xBF970U);
    if (byte(0x82U) == 0U) {
        f_0BF51A();
        return;
    }
    set(0xBFAAEU);
    f_0BF51A();
}

// P1 0x0BF930..0x0BF94D, state
void CampaignActor::f_0BF930() {
    byte(0x80U) = 0U;
    anim(0xBEC5CU, 0x100U);
    lng(0x60U, 0U);
    set(0xBF94EU);
    f_0BF94E();
}

// P1 0x0BF94E..0x0BF96F, state
void CampaignActor::f_0BF94E() {
    f_0BF1F0();
    f_0BF190();
    if (!tick()) {
        f_0BF51A();
        return;
    }
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    set(0xBF844U);
    f_0BF51A();
}

// P1 0x0BF970..0x0BF97B, state
void CampaignActor::f_0BF970() {
    byte(0x8AU) = u8(byte(0x8AU) + 1U);
    byte(0x88U) = u8(~byte(0x88U));
    f_0BF844();
}

// P1 0x0BF97C..0x0BF9BB, state
void CampaignActor::f_0BF97C() {
    if (byte(0x80U) == 0U) {
        byte(0x80U) = 0x1EU;
        const auto d0 = u8(rng());
        sound(r16((d0 & 6U) + 0xBF16CU));
    }
    anim(0xBEE3EU, 0x100U);
    lng(0x60U, 0U);
    set(0xBF9BCU);
    f_0BF9BC();
}

// P1 0x0BF9BC..0x0BF9D7, state
void CampaignActor::f_0BF9BC() {
    f_0BF1F0();
    f_0BF190();
    if (!tick()) {
        f_0BF51A();
        return;
    }
    set(0xBF844U);
    f_0BF51A();
}

// P1 0x0BF9D8..0x0BF9EB, state
void CampaignActor::f_0BF9D8() {
    anim(0xBE8CCU, 0x100U);
    byte(0x80U) = 0U;
    lng(0x60U, 0U);
    set(0xBFA0AU);
    f_0BFA0A();
}

// P1 0x0BF9EC..0x0BFA09, state
void CampaignActor::f_0BF9EC() {
    anim(0xBE9CEU, 0x100U);
    byte(0x80U) = 0U;
    lng(0x60U, 0U);
    set(0xBFA0AU);
    f_0BFA0A();
}

// P1 0x0BFA0A..0x0BFA35, state
void CampaignActor::f_0BFA0A() {
    f_0BF1F0();
    f_0BF190();
    if (!tick()) {
        f_0BF51A();
        return;
    }
    byte(0x8BU) = u8(difficulty(0xF70E4U));
    set(0xBF844U);
    f_0BF51A();
}

// P1 0x0BFA36..0x0BFA4F, state
void CampaignActor::f_0BFA36() {
    lng(0x60U, 0U);
    anim(0xBEEA0U, 0x100U);
    set(0xBFA50U);
    f_0BFA50();
}

// P1 0x0BFA50..0x0BFA6F, state
void CampaignActor::f_0BFA50() {
    f_0BF1F0();
    f_0BF190();
    tick();
    if (s32(lng(0x6CU)) < 0) {
        f_0BF51A();
        return;
    }
    set(0xBF844U);
    f_0BF51A();
}

// P1 0x0BFA70..0x0BFA91, state
void CampaignActor::f_0BFA70() {
    byte(0x80U) = 0U;
    anim(0xBED0CU, 0x100U);
    byte(0x8AU) = 0U;
    lng(0x60U, 0U);
    set(0xBFA92U);
    f_0BFA92();
}

// P1 0x0BFA92..0x0BFAAD, state
void CampaignActor::f_0BFA92() {
    f_0BF1F0();
    f_0BF190();
    if (!tick()) {
        f_0BF51A();
        return;
    }
    set(0xBF844U);
    f_0BF51A();
}

// P1 0x0BFAAE..0x0BFB3B, state
void CampaignActor::f_0BFAAE() {
    u32 d0{};
    if (sword(0x2CU) < 0x138) {
        d0 = lng(0x6CU);
        if (s32(d0) >= 0) {
            if (r16(d0 + 0x40U) >= word(0x40U)) goto at_0BFB18;
            f_0BFB3C();
            return;
        }
    }
    if (byte(0x89U) == 0U) {
        anim(0xBECC4U, 0x100U);
        lng(0x34U, 0x88885U);
        lng(0x70U, 0xFFFEDCBBU);
        lng(0x30U, byte(0x88U) == 0U ? 0x51111U : 0xFFFAEEEFU);
        byte(0x82U) = 0xFFU;
        set(0xBFBB8U);
        f_0BFBB8();
        return;
    }
at_0BFB18:
    anim(0xBECC4U, 0x100U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x70U, 0xFFFFB000U);
    set(0xBFBB8U);
    f_0BFBB8();
}

// P1 0x0BFB3C..0x0BFBB7, state
void CampaignActor::f_0BFB3C() {
    anim(0xBECC4U, 0x100U);
    lng(0x34U, u32(s16((0xF0U * 0x1111U) >> 8)) << 8);
    const auto v = u16(0U);
    lng(0x70U, u32(s16(0U - ((u16((0x180U * 0x1111U) >> 8) * 0x1111U) >> 16))) << 8);
    const auto d0 = u16(sword(0x2CU) >= 0x108 ? 0x60U : 0x30U);
    lng(0x30U, u32(s16((s16(word(0x3CU) - 0xA0U) < 0 ? d0 : 0U - d0 + 0x140U) - word(0x3CU)) * 0x11) << 8);
    byte(0x82U) = 0xFFU;
    set(0xBFBB8U);
    f_0BFBB8();
}

// P1 0x0BFBB8..0x0BFBE5, state
void CampaignActor::f_0BFBB8() {
    f_0BF1F0();
    f_0BF190();
    tick();
    if (byte(0x82U) == 0U) set(0xBFA70U);
    if (!f_0BF41C()) {
        f_0BF51A();
        return;
    }
    set(0xBFC26U);
    f_0BF51A();
}

// P1 0x0BFBE6..0x0BFC25, state
void CampaignActor::f_0BFBE6() {
    anim(0xBECC4U, 0x100U);
    lng(0x30U, 0U);
    lng(0x34U, 0x92492U);
    lng(0x70U, 0xFFFD6344U);
    byte(0x82U) = 0xFFU;
    byte(0x83U) = 6U;
    set(0xBFBB8U);
    f_0BFBB8();
}

// P1 0x0BFC26..0x0BFC3F, state
void CampaignActor::f_0BFC26() {
    byte(0x80U) = 0U;
    anim(0xBEF4AU, 0x100U);
    set(0xBFC40U);
    f_0BFC40();
}

// P1 0x0BFC40..0x0BFC81, state
void CampaignActor::f_0BFC40() {
    f_0BF1F0();
    f_0BF190();
    if (tick()) set(0xBF844U);
    if (byte(0x82U) == 0U) {
        stop();
        f_0BF51A();
        return;
    }
    const auto d1 = lng(0x30U);
    lng(0x60U, u32(s32(lng(0x60U)) >> 1));
    lng(0x30U, u32(s32(d1) >> 1));
    f_0BF51A();
}

// P1 0x0BFC82..0x0BFCAF, state
void CampaignActor::f_0BFC82() {
    f_08BF54();
    spawn(0xBFE9AU, 0x1DU);
    if (byte(0x82U) == 0U) {
        anim(0xBED54U, 0x100U);
        f_0BFCB0();
        return;
    }
    anim(0xBEDF6U, 0x100U);
    lng(0x30U, 0U);
    lng(0x34U, 0x40000U);
    lng(0x70U, 0xFFFF0000U);
    set(0xBFD3CU);
    f_0BFD3C();
}

// P1 0x0BFCB0..0x0BFCD5, routine
void CampaignActor::f_0BFCB0() {
    f_078160();
    f_090670();
    f_09ACBE(u8(3U));
    stop();
    byte(0x85U) = 0xFFU;
    set(0xBFCD6U);
    f_0BFCD6();
}

// P1 0x0BFCD6..0x0BFD03, state
void CampaignActor::f_0BFCD6() {
    w32(0x10E75EU, 0U);
    w32(0x10E762U, 0U);
    f_0BFD76();
    byte(0x90U) = 2U;
    f_0BF190();
    if (!tick()) {
        f_0BF588();
        return;
    }
    set(0xBFD82U);
    f_0BF588();
}

// P1 0x0BFD3C..0x0BFD5D, state
void CampaignActor::f_0BFD3C() {
    byte(0x90U) = 2U;
    f_0BF190();
    tick();
    if (byte(0x82U) != 0U) {
        f_0BF588();
        return;
    }
    set(0xBFD5EU);
    f_0BF588();
}

// P1 0x0BFD5E..0x0BFD71, state
void CampaignActor::f_0BFD5E() {
    anim(0xBEE16U, 0x100U);
    f_0BFCB0();
}

// P1 0x0BFD76..0x0BFD81, routine
void CampaignActor::f_0BFD76() {
    f_092540(u16(0xFU));
}

// P1 0x0BFD82..0x0BFDE9, state
void CampaignActor::f_0BFD82() {
    f_098C14();
    w8(0x10C35DU, 0U);
    w8(0x10C35EU, 0xFFU);
    f_09F1A4(u8(0U), 0xBFD72U);
    f_09F1A4(u8(1U), 0xBFD72U);
    stop();
    word(0x7CU, r16(0x10E794U));
    word(0x2CU, word(0x2CU) - 0x18U);
    anim(0xBEDD8U, 0x100U);
    spawn(0xC0752U, 0U);
    byte(0x5EU) = 0U;
    set(0xBFDEAU);
    f_0BFDEA();
}

// P1 0x0BFDEA..0x0BFE3B, state
void CampaignActor::f_0BFDEA() {
    f_0BFD76();
    w32(0x10E762U, 0xFFF20000U);
    w32(0x10E75EU, 0U);
    lng(0x34U, lng(0x34U) - 0x3000U);
    if (byte(0x5EU) == 0U) {
        advance();
        tick();
    } else {
        stop();
    }
    if (s8(byte(0x5EU)) >= 0) {
        f_0BF588();
        return;
    }
    stop();
    byte(0x7FU) = 0x3CU;
    set(0xBFE3CU);
    f_0BFE3C();
}

// P1 0x0BFE3C..0x0BFE55, state
void CampaignActor::f_0BFE3C() {
    refresh();
    const auto v = u32(byte(0x7FU));
    byte(0x7FU) = u8(v - 1U);
    if (u8(v) != 1U) {
        f_0BF588();
        return;
    }
    word(0x78U, 0x12CU);
    set(0xBFE56U);
    f_0BFE56();
}

// P1 0x0BFE56..0x0BFE99, state
void CampaignActor::f_0BFE56() {
    f_0BFD76();
    const auto v = u16(word(0x7CU) - r16(0x10E794U));
    u16 d0{};
    if (s16(v) <= 4) {
        set(0xBF5A0U);
        d0 = v;
    } else {
        d0 = u16(4U);
    }
    w32(0x10E762U, u32(d0) << 16);
    w32(0x10E75EU, 0U);
    const auto v_2 = word(0x78U);
    word(0x78U, v_2 - 1U);
    if (s16(v_2 - 1U) >= 0) return;
    set(0xBF5A0U);
}

// P1 0x0BFE9A..0x0BFEA5, state
void CampaignActor::f_0BFE9A() {
    byte(0x7AU) = 0x20U;
    set(0xBFEA6U);
    f_0BFEA6();
}

// P1 0x0BFEA6..0x0BFEC9, state
void CampaignActor::f_0BFEA6() {
    const auto v = byte(0x7AU);
    byte(0x7AU) = u8(v - 1U);
    if (s8(v - 1U) >= 0) {
        fade_palette_slot(r8(lng(0xCU) + 0x12U), 0x3C2U, byte(0x7AU));
        return;
    }
    leave();
}

// P1 0x0BFECA..0x0BFED7, state
void CampaignActor::f_0BFECA() {
    word(0x7AU, 0x8EU);
    lng(0x50U, 0xBE89CU);
    f_003076(u16(0U), u16(0U));
    set(0xBFF12U);
    f_0BFF12();
}

// P1 0x0BFED8..0x0BFEE5, state
void CampaignActor::f_0BFED8() {
    word(0x7AU, 0x8FU);
    lng(0x50U, 0xBE8A8U);
    f_003076(u16(0U), u16(0U));
    set(0xBFF12U);
    f_0BFF12();
}

// P1 0x0BFEE6..0x0BFEF3, state
void CampaignActor::f_0BFEE6() {
    word(0x7AU, 0x8CU);
    lng(0x50U, 0xBE8B4U);
    f_003076(u16(0U), u16(0U));
    set(0xBFF12U);
    f_0BFF12();
}

// P1 0x0BFEF4..0x0BFF11, state
void CampaignActor::f_0BFEF4() {
    word(0x7AU, 0x8DU);
    lng(0x50U, 0xBE8C0U);
    f_003076(u16(0U), u16(0U));
    set(0xBFF12U);
    f_0BFF12();
}

// P1 0x0BFF12..0x0BFF4D, state
void CampaignActor::f_0BFF12() {
    if (!f_0022C2().carry) {
        leave();
        return;
    }
    refresh();
    hurt();
    const auto a0 = lng(0xCU);
    w8(a0 + sword(0x7AU), r8(a0 + 0x81U) != 0U ? 0U : (byte(0x58U) != 0U ? 0xFFU : 0U));
    byte(0x58U) = 0U;
}

// P1 0x0BFF4E..0x0BFF61, state
void CampaignActor::f_0BFF4E() {
    anim(0xBE97CU, 0x100U);
    f_0BFF72();
}

// P1 0x0BFF62..0x0BFF71, state
void CampaignActor::f_0BFF62() {
    anim(0xBEAA6U, 0x100U);
    f_0BFF72();
}

// P1 0x0BFF72..0x0BFF95, routine
void CampaignActor::f_0BFF72() {
    palette(0x38FU, 0U);
    f_002FAA();
    f_003076(u16(0U), u16(0U));
    set(0xBFF96U);
    f_0BFF96();
}

// P1 0x0BFF96..0x0BFFAD, state
void CampaignActor::f_0BFF96() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x0C005C..0x0C00DF, state
void CampaignActor::f_0C005C() {
    byte(0x13U) |= 0x20U;
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    const auto d0 = u16(difficulty(0xF7166U));
    const auto got = polar(u32(s16(d0)) << 8, byte(0x7EU));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    palette(0x35DU, 0U);
    palette(0x364U, 0U);
    palette(0x365U, 0U);
    anim(0xBFFB6U, 0x100U);
    lng(0x50U, 0xBE890U);
    word(0x78U, 3U);
    set(0xC00E0U);
    f_0C00E0();
}

// P1 0x0C00E0..0x0C013B, state
void CampaignActor::f_0C00E0() {
    if (f_0BF174()) set(0xC013CU);
    const auto v = word(0x78U);
    word(0x78U, v - 1U);
    if (s16(v - 1U) < 0) {
        if (u16(u32(strike(0xBF110U).hit_class)) != 0U) {
            f_0C013C();
            return;
        }
    }
    byte(0x12U) = r8(a + s16(r16(s16((r16(0x10000EU) & 3U) << 1) + 0xBFFAEU)));
    tick();
    if (offscreen(0xBF14CU, false)) {
        leave_with_children();
        return;
    }
    f_0785CA();
}

// P1 0x0C013C..0x0C01A3, state
void CampaignActor::f_0C013C() {
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    sound(0x1027U);
    lng(0x50U, 0U);
    byte(0x58U) = 0U;
    byte(0x14U) &= 0x7FU;
    release_palettes();
    palette(0x3E0U, 0U);
    anim(0x4718U, 0x100U);
    strike(0xBF124U);
    strike(0xBF138U);
    set(0xC01A4U);
}

// P1 0x0C01A4..0x0C01BB, state
void CampaignActor::f_0C01A4() {
    refresh();
    if (!tick()) return;
    leave_with_children();
}

// P1 0x0C01D6..0x0C0239, state
void CampaignActor::f_0C01D6() {
    palette(0x22U, 0U);
    palette(0x178U, 0U);
    palette(0x179U, 0U);
    anim(0xAEA56U, 0x100U);
    const auto d0 = u16(difficulty(0xF71A8U));
    const auto got = polar(u32(s16(d0)) << 8, byte(0x7EU));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    set(0xC023AU);
    f_0C023A();
}

// P1 0x0C023A..0x0C0269, state
void CampaignActor::f_0C023A() {
    collide_surface();
    if (!bit(0x13U, 6U) && !bit(0x14U, 0U)) {
        tick();
        if (u16(u32(strike(0xC01C2U).hit_class)) == 0U) {
            f_0C026A();
            return;
        }
    }
    if (lng(0x34U) != 0U) {
        anim(0xBF03AU, 0x100U);
    } else {
        anim(0xBEFE8U, 0x100U);
    }
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    byte(0x12U) = byte(0x17U);
    set(0xC02D2U);
    f_0C02D2();
}

// P1 0x0C026A..0x0C0291, routine
void CampaignActor::f_0C026A() {
    if (u16(word(0x3CU) + 0x10U) >= 0x160U || u16(word(0x40U) - 0xF0U) >= 0x120U) {
        leave();
        return;
    }
    f_0785CA();
}

// P1 0x0C02D2..0x0C02DF, state
void CampaignActor::f_0C02D2() {
    if (!tick()) {
        f_0C026A();
        return;
    }
    leave();
}

// P1 0x0C02E0..0x0C02E9, animation callback
void CampaignActor::f_0C02E0() {
    strike(0xBF0FCU);
}

// P1 0x0C02F0..0x0C0343, routine
void CampaignActor::f_0C02F0() {
    if (byte(0x84U) >= 0x20U) {
        fade_palette_slot(byte(0x12U), u16(byte(0x84U) != 0x1CU ? (byte(0x84U) != 0x15U ? (byte(0x84U) != 0xEU ? (byte(0x84U) != 7U ? u32(u16(0U)) : 0x3BFU) : 0x3C0U) : 0x3C1U) : 0x3C2U), 0x20U);
        return;
    }
    byte(0x84U) = u8(byte(0x84U) + 7U);
    fade_palette_slot(byte(0x12U), u16(byte(0x84U) != 0x1CU ? (byte(0x84U) != 0x15U ? (byte(0x84U) != 0xEU ? (byte(0x84U) != 7U ? u32(u16(0U)) : 0x3BFU) : 0x3C0U) : 0x3C1U) : 0x3C2U), 0x20U);
}

// P1 0x0C0344..0x0C0363, animation callback
void CampaignActor::f_0C0344() {
    w32(f_05E520(u16(0U), u16(0U), u16(0x49U), u16(0U), u8(0U)) + 0x34U, 0x20000U);
}

// P1 0x0C0364..0x0C038D, state
void CampaignActor::f_0C0364() {
    front_layer();
    palette(0x166U, 0U);
    anim(0x7B7CU, 0x100U);
    set(0xC038EU);
    f_0C038E();
}

// P1 0x0C038E..0x0C03A5, state
void CampaignActor::f_0C038E() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x0C03A6..0x0C03ED, state
void CampaignActor::f_0C03A6() {
    sound(0x1052U);
    const auto got = spawn(0xC0364U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    w16(a0 + 0x64U, 0xFFF1U);
    w16(a0 + 0x1EU, 0xFFF1U);
    word(0x78U, 2U);
    set(0xC03EEU);
    f_0C03EE();
}

// P1 0x0C03EE..0x0C043B, state
void CampaignActor::f_0C03EE() {
    refresh();
    const auto v = word(0x78U);
    word(0x78U, v - 1U);
    if (s16(v - 1U) >= 0) return;
    const auto got = spawn(0xC0364U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0x30U, 0U);
    w16(a0 + 0x64U, 0xFFF1U);
    w16(a0 + 0x1EU, 0xFFF1U);
    word(0x78U, 2U);
    set(0xC043CU);
    f_0C043C();
}

// P1 0x0C043C..0x0C0483, state
void CampaignActor::f_0C043C() {
    refresh();
    const auto v = word(0x78U);
    word(0x78U, v - 1U);
    if (s16(v - 1U) >= 0) return;
    const auto got = spawn(0xC0364U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0xFFD0U, 0U);
    w16(a0 + 0x64U, 0xFFF1U);
    w16(a0 + 0x1EU, 0xFFF1U);
    set(0xC0484U);
    f_0C0484();
}

// P1 0x0C0484..0x0C0497, state
void CampaignActor::f_0C0484() {
    refresh();
    const auto a0 = lng(0xCU);
    if (s32(r32(a0 + 0x34U)) >= 0) return;
    if (s16(r16(a0 + 0x2CU)) > -4) return;
    sound(0x1051U);
    const auto got = spawn(0xC0364U, 0x1DU);
    const auto a0_2 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0_2, 0U, 0U);
    w16(a0_2 + 0x64U, 0xFFF1U);
    w16(a0_2 + 0x1EU, 0xFFF1U);
    word(0x78U, 2U);
    set(0xC04F0U);
    f_0C04F0();
}

// P1 0x0C04F0..0x0C053D, state
void CampaignActor::f_0C04F0() {
    refresh();
    const auto v = word(0x78U);
    word(0x78U, v - 1U);
    if (s16(v - 1U) >= 0) return;
    const auto got = spawn(0xC0364U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0x30U, 0U);
    w16(a0 + 0x64U, 0xFFF1U);
    w16(a0 + 0x1EU, 0xFFF1U);
    word(0x78U, 2U);
    set(0xC053EU);
    f_0C053E();
}

// P1 0x0C053E..0x0C0585, state
void CampaignActor::f_0C053E() {
    refresh();
    const auto v = word(0x78U);
    word(0x78U, v - 1U);
    if (s16(v - 1U) >= 0) return;
    const auto got = spawn(0xC0364U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0xFFD0U, 0U);
    w16(a0 + 0x64U, 0xFFF1U);
    w16(a0 + 0x1EU, 0xFFF1U);
    leave();
}

// P1 0x0C0586..0x0C05C1, state
void CampaignActor::f_0C0586() {
    front_layer();
    palette(0x165U, 0U);
    anim(0xC0600U, 0x100U);
    word(0x64U, 0xFFF0U);
    word(0x1EU, 0xFFF0U);
    word(0x78U, 0x28U);
    set(0xC05C2U);
    f_0C05C2();
}

// P1 0x0C05C2..0x0C05E3, state
void CampaignActor::f_0C05C2() {
    refresh();
    const auto v = word(0x78U);
    word(0x78U, v - 1U);
    if (s16(v - 1U) >= 0) return;
    word(0x2CU, word(0x2CU) + 4U);
    word(0x78U, 0x28U);
    set(0xC05E4U);
    f_0C05E4();
}

// P1 0x0C05E4..0x0C05FF, state
void CampaignActor::f_0C05E4() {
    const auto v = word(0x78U);
    word(0x78U, v - 1U);
    if (s16(v - 1U) < 0) {
        leave();
        return;
    }
    refresh();
    tick();
}

// P1 0x0C062E..0x0C06AF, state
void CampaignActor::f_0C062E() {
    back_layer();
    palette(0x3FDU, 0U);
    anim(0xB76B6U, 0x100U);
    word(0x64U, 0xFFF1U);
    word(0x1EU, 0xFFF1U);
    byte(0x13U) |= 0x20U;
    byte(0x7AU) = 0U;
    lng(0x30U, u32(s16(u16(random(0x100U)) + 0x30U)) << 8);
    lng(0x34U, u32(s16(u16(random(0x400U)) + 0x400U)) << 8);
    if (s8(u8(rng())) >= 0) {
        set(0xC06B0U);
        f_0C06B0();
        return;
    }
    byte(0x13U) |= 1U;
    lng(0x30U, 0U - lng(0x30U));
    set(0xC06B0U);
    f_0C06B0();
}

// P1 0x0C06B0..0x0C06EB, state
void CampaignActor::f_0C06B0() {
    lng(0x34U, lng(0x34U) - 0x5000U);
    advance();
    const auto d2 = u32(was_x);
    const auto d3 = u32(was_y);
    if (byte(0x7AU) == 0U) {
        if (f_076E24(d2, d3)) byte(0x7AU) = 0xFFU;
    }
    tick();
    if (sword(0x40U) >= 0x100) return;
    leave();
}

// P1 0x0C06EC..0x0C0725, state
void CampaignActor::f_0C06EC() {
    f_003076(u16(0U), u16(0U));
    palette(0x13CU, 0U);
    word(0x64U, 0xFFEFU);
    word(0x1EU, 0xFFEFU);
    anim(0xBF0A0U, 0x100U);
    set(0xC0726U);
    f_0C0726();
}

// P1 0x0C0726..0x0C0751, state
void CampaignActor::f_0C0726() {
    if (s8(r8(lng(0xCU) + 0x5FU)) < 0) {
        leave();
        return;
    }
    refresh();
    if (r8(lng(0xCU) + 0x5FU) == 0U) return;
    tick();
}

// P1 0x0C0752..0x0C0781, state
void CampaignActor::f_0C0752() {
    f_002EA6(r16(lng(0xCU) + 0x28U), u16(0x1CU), 0x10C538U);
    f_002FAA();
    word(0x64U, 0U);
    word(0x1EU, 0U);
    set(0xC0782U);
    f_0C0782();
}

// P1 0x0C0782..0x0C091F, state
void CampaignActor::f_0C0782() {
    refresh();
    if (s16(r16(lng(0xCU) + 0x2CU)) > 0xDE) return;
    const auto got = spawn(0xC03A6U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    const auto got_2 = spawn(0xC0586U, 0x1DU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (carry_2) inherit(a0_2, 0U, 0U);
    const auto got_3 = spawn(0xC0586U, 0x1DU);
    const auto a0_3 = u32(got_3.a0);
    const auto carry_3 = got_3.made;
    if (carry_3) inherit(a0_3, 0x14U, 0U);
    const auto got_4 = spawn(0xC0586U, 0x1DU);
    const auto a0_4 = u32(got_4.a0);
    const auto carry_4 = got_4.made;
    if (carry_4) inherit(a0_4, 0xFFECU, 0U);
    const auto got_5 = spawn(0xC0586U, 0x1DU);
    const auto a0_5 = u32(got_5.a0);
    const auto carry_5 = got_5.made;
    if (carry_5) inherit(a0_5, 0x28U, 0U);
    const auto got_6 = spawn(0xC0586U, 0x1DU);
    const auto a0_6 = u32(got_6.a0);
    const auto carry_6 = got_6.made;
    if (carry_6) inherit(a0_6, 0xFFD8U, 0U);
    const auto got_7 = spawn(0xC0586U, 0x1DU);
    const auto a0_7 = u32(got_7.a0);
    const auto carry_7 = got_7.made;
    if (carry_7) inherit(a0_7, 0x3CU, 0U);
    const auto got_8 = spawn(0xC0586U, 0x1DU);
    const auto a0_8 = u32(got_8.a0);
    const auto carry_8 = got_8.made;
    if (carry_8) inherit(a0_8, 0xFFC4U, 0U);
    const auto got_9 = spawn(0xC06ECU, 0x1DU);
    const auto a0_9 = u32(got_9.a0);
    const auto carry_9 = got_9.made;
    if (carry_9) inherit(a0_9, 0U, 0U);
    byte(0x5FU) = 0U;
    word(0x2CU, word(0x2CU) - 0xB0U);
    palette(0x13CU, 0U);
    anim(0xBF096U, 0x100U);
    lng(0x30U, 0U);
    lng(0x34U, 0xB0000U);
    set(0xC0920U);
    f_0C0920();
}

// P1 0x0C0920..0x0C0989, state
void CampaignActor::f_0C0920() {
    lng(0x34U, lng(0x34U) - 0x5000U);
    advance();
    if (s32(lng(0x2CU)) > 0x1C0000) lng(0x2CU, 0x1C0000U);
    if (s16(r16(lng(0xCU) + 0x7CU) - r16(0x10E794U)) >= 0x30) {
        tick();
        byte(0x5FU) = 1U;
    }
    if (s16(r16(lng(0xCU) + 0x2CU) - word(0x2CU)) > 0x50) return;
    w8(lng(0xCU) + 0x5EU, 1U);
    set(0xC098AU);
}

// P1 0x0C098A..0x0C09A3, state
void CampaignActor::f_0C098A() {
    byte(0x5FU) = 0xFFU;
    anim(0xBF0AAU, 0x100U);
    set(0xC09A4U);
    f_0C09A4();
}

// P1 0x0C09A4..0x0C09EB, state
void CampaignActor::f_0C09A4() {
    lng(0x34U, lng(0x34U) - 0x5000U);
    advance();
    if (s32(lng(0x2CU)) > 0x1C0000) lng(0x2CU, 0x1C0000U);
    tick();
    if (sword(0x2CU) > -0x94) return;
    lng(0x2CU, 0x1C0000U);
    word(0x78U, 0x28U);
    set(0xC09ECU);
    f_0C09EC();
}

// P1 0x0C09EC..0x0C0A2D, state
void CampaignActor::f_0C09EC() {
    refresh();
    const auto v = word(0x78U);
    word(0x78U, v - 1U);
    if (s16(v - 1U) >= 0) return;
    word(0x78U, 0x3CU);
    const u16 d1 = f_08FD76().d1;
    palette(d1, 0U);
    anim(0x79EEU, 0x100U);
    front_layer();
    set(0xC0A2EU);
    f_0C0A2E();
}

// P1 0x0C0A2E..0x0C0A93, state
void CampaignActor::f_0C0A2E() {
    refresh();
    const auto v = word(0x78U);
    word(0x78U, v - 1U);
    if (s16(v - 1U) < 0) {
        w8(lng(0xCU) + 0x5EU, 0xFFU);
        leave();
        return;
    }
    if ((word(0x78U) & 3U) == 0U) {
        const auto got = spawn(0xC062EU, 0x1DU);
        const auto a0 = u32(got.a0);
        const auto carry = got.made;
        if (carry) inherit(a0, 0U, 0U);
    }
    if (!tick()) return;
    anim(0x79EEU, 0x100U);
}

// The computed jump at P1 0x094A5C, routine
void CampaignActor::f_F94A5C(u32 a4) {
    switch (a4) {
    case 0x94EF0U: {
        f_094EF0();
        return;
    }
    case 0x94F86U: {
        f_094F86();
        return;
    }
    case 0x94FE8U: {
        f_094FE8();
        return;
    }
    case 0x95010U: {
        f_095010();
        return;
    }
    case 0x9502AU: {
        f_09502A();
        return;
    }
    case 0x9510AU: {
        f_09510A();
        return;
    }
    case 0x9522EU: {
        f_09522E();
        return;
    }
    case 0x95278U: {
        f_095278();
        return;
    }
    case 0x952B8U: {
        f_0952B8();
        return;
    }
    case 0x95386U: {
        f_095386();
        return;
    }
    case 0x9544AU: {
        f_09544A();
        return;
    }
    case 0x9550AU: {
        f_09550A();
        return;
    }
    case 0x955DAU: {
        f_0955DA();
        return;
    }
    case 0x95610U: {
        f_095610();
        return;
    }
    case 0x9568EU: {
        f_09568E();
        return;
    }
    case 0x9571AU: {
        f_09571A();
        return;
    }
    case 0x95728U: {
        f_095728();
        return;
    }
    case 0x95736U: {
        f_095736();
        return;
    }
    case 0x95744U: {
        f_095744();
        return;
    }
    case 0x9576EU: {
        f_09576E();
        return;
    }
    case 0x958B2U: {
        f_0958B2();
        return;
    }
    default: fail();
    }
}

// The computed jump at P1 0x0960CA, routine
void CampaignActor::f_F960CA(u32 a4) {
    switch (a4) {
    case 0x94EF0U: {
        f_094EF0();
        return;
    }
    case 0x94F86U: {
        f_094F86();
        return;
    }
    case 0x94FE8U: {
        f_094FE8();
        return;
    }
    case 0x95010U: {
        f_095010();
        return;
    }
    case 0x9502AU: {
        f_09502A();
        return;
    }
    case 0x9510AU: {
        f_09510A();
        return;
    }
    case 0x9522EU: {
        f_09522E();
        return;
    }
    case 0x95278U: {
        f_095278();
        return;
    }
    case 0x952B8U: {
        f_0952B8();
        return;
    }
    case 0x95386U: {
        f_095386();
        return;
    }
    case 0x9544AU: {
        f_09544A();
        return;
    }
    case 0x9550AU: {
        f_09550A();
        return;
    }
    case 0x955DAU: {
        f_0955DA();
        return;
    }
    case 0x95610U: {
        f_095610();
        return;
    }
    case 0x9568EU: {
        f_09568E();
        return;
    }
    case 0x9571AU: {
        f_09571A();
        return;
    }
    case 0x95728U: {
        f_095728();
        return;
    }
    case 0x95736U: {
        f_095736();
        return;
    }
    case 0x95744U: {
        f_095744();
        return;
    }
    case 0x9576EU: {
        f_09576E();
        return;
    }
    case 0x958B2U: {
        f_0958B2();
        return;
    }
    default: fail();
    }
}

// The computed jump at P1 0x0A3D18, routine
void CampaignActor::f_FA3D18(u32 a0) {
    switch (a0) {
    case 0xA3DFAU: {
        f_0A3DFA();
        return;
    }
    case 0xA3EB2U: {
        f_0A3EB2();
        return;
    }
    case 0xA3ED4U: {
        f_0A3ED4();
        return;
    }
    case 0xA3EE6U: {
        f_0A3EE6();
        return;
    }
    case 0xA3F7CU: {
        f_0A3F7C();
        return;
    }
    case 0xA3F90U: {
        f_0A3F90();
        return;
    }
    case 0xA3FFCU: {
        f_0A3FFC();
        return;
    }
    case 0xA4016U: {
        f_0A4016();
        return;
    }
    case 0xA4028U: {
        f_0A4028();
        return;
    }
    case 0xA4032U: {
        f_0A4032();
        return;
    }
    case 0xA4036U: {
        f_0A4036();
        return;
    }
    case 0xA403AU: {
        f_0A403A();
        return;
    }
    case 0xA413AU: {
        f_0A413A();
        return;
    }
    case 0xA413EU: {
        f_0A413E();
        return;
    }
    case 0xA4142U: {
        f_0A4142();
        return;
    }
    case 0xA4146U: {
        f_0A4146();
        return;
    }
    case 0xA414AU: {
        f_0A414A();
        return;
    }
    case 0xA415AU: {
        f_0A415A();
        return;
    }
    case 0xA4180U: {
        f_0A4180();
        return;
    }
    case 0xA418EU: {
        f_0A418E();
        return;
    }
    case 0xA41EAU: {
        f_0A41EA();
        return;
    }
    case 0xA4228U: {
        f_0A4228();
        return;
    }
    case 0xA424AU: {
        f_0A424A();
        return;
    }
    case 0xA4258U: {
        f_0A4258();
        return;
    }
    case 0xA426AU: {
        f_0A426A();
        return;
    }
    case 0xA4284U: {
        f_0A4284();
        return;
    }
    case 0xA429CU: {
        f_0A429C();
        return;
    }
    case 0xA42B8U: {
        f_0A42B8();
        return;
    }
    case 0xA42DEU: {
        f_0A42DE();
        return;
    }
    case 0xA42F0U: {
        f_0A42F0();
        return;
    }
    case 0xA4300U: {
        f_0A4300();
        return;
    }
    case 0xA4312U: {
        f_0A4312();
        return;
    }
    case 0xA4330U: {
        f_0A4330();
        return;
    }
    case 0xA4358U: {
        f_0A4358();
        return;
    }
    case 0xA4376U: {
        f_0A4376();
        return;
    }
    case 0xA4392U: {
        f_0A4392();
        return;
    }
    default: fail();
    }
}

}  // namespace mslug2::recomp
