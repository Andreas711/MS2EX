// Generated from the original code by the drafting tool described in docs/reconstruction.md ("Later missions"), then
// compared with MAME state by state.
// Routines that belong to the endings, the attract demos and the other scenes outside the six missions.
#include "campaign_actor.h"

namespace mslug2::recomp {

// P1 0x000AFA..0x000B53, routine
bool CampaignActor::f_000AFA() {
    const auto v = u32(r8(0x10FDB6U));
    const auto v_2 = u32(r8(0x10FDB7U));
    if (u8((u8(v) == 2U ? 0xFFU : 0U) | (u8(v) == 1U ? 0xFFU : 0U) | (u8(v_2) == 1U ? 0xFFU : 0U) | (u8(v_2) == 2U ? 0xFFU : 0U)) != 0U) {
        return true;
    }
    const auto v_3 = r8(0x10F003U);
    w8(0x10F003U, 0U);
    if (r8(0x10F004U) == 0U) return false;
    w8(0x10F003U, v_3);
    return true;
}

// P1 0x000B64..0x000B85, routine
u8 CampaignActor::f_000B64(u8 d0, u32 a0) {
    if (d0 >= 4U) {
        fail("trap");
        return {};
    }
    const auto v = u16((r8(a0) & 3U) << 2);
    const auto d0_2 = r8(s16((v & 0xFF00U) | u8(v + d0)) + 0xB54U);
    w8(a0, d0_2);
    return d0_2;
}

// P1 0x000D5E..0x000D91, routine
void CampaignActor::f_000D5E(u16 d0) {
    if (d0 >= 1U) {
        w8(0x100012U, d0 - 1U);
        w8(0x100013U, r8(0x100013U) & 0xF7U);
        w16(0x3C0006U, r16(0x100012U));
        return;
    }
    w8(0x100012U, 0U);
    w8(0x100013U, r8(0x100013U) | 8U);
    w16(0x3C0006U, r16(0x100012U));
}

// P1 0x002E2C..0x002E4D, routine
void CampaignActor::f_002E2C(u16 d0, u16 d1) {
    const auto v = u32(byte(0x5AU));
    if (u8(v) == 0U) return;
    fade_palette_slot(byte(0x15U), (v & 1U) == 0U ? d1 : d0, 0x20U);
}

// P1 0x00CD08..0x00CD81, state
void CampaignActor::f_00CD08() {
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    release_palettes();
    palette(0x24FU, 0U);
    byte(0x5EU) = 0U;
    byte(0x5FU) = 0U;
    word(0x4EU, u16(difficulty(0xF0000U)));
    snap_to_floor();
    stop();
    if (word(0x6CU) != 0U) {
        anim(0xCEA8U, 0x100U);
        set(0xCD82U);
        return;
    }
    anim(0xCEAEU, 0x100U);
    set(0xCD82U);
}

// P1 0x00CD82..0x00CDC9, state
void CampaignActor::f_00CD82() {
    refresh();
    tick();
    if (hurt()) byte(0x58U) = 0U;
    if (bit(0x14U, 7U)) {
        free_terrain_slot();
        set(0xCDCAU);
    }
    if (!offscreen(0xCE44U)) return;
    set(0xCE20U);
}

// P1 0x00CDCA..0x00CDFB, state
void CampaignActor::f_00CDCA() {
    if (word(0x6CU) != 0U) {
        anim(0xCEC0U, 0x100U);
        set(0xCDFCU);
        f_00CDFC();
        return;
    }
    anim(0xCEC6U, 0x100U);
    set(0xCDFCU);
    f_00CDFC();
}

// P1 0x00CDFC..0x00CE1F, state
void CampaignActor::f_00CDFC() {
    refresh();
    tick();
    if (!offscreen(0xCE44U)) return;
    set(0xCE20U);
}

// P1 0x00CE20..0x00CE25, state
void CampaignActor::f_00CE20() {
    leave_with_children();
}

// P1 0x00CE28..0x00CE35, animation callback
void CampaignActor::f_00CE28() {
    f_09B664(0xCE58U);
}

// P1 0x00CE36..0x00CE43, animation callback
void CampaignActor::f_00CE36() {
    f_09B664(0xCE7AU);
}

// P1 0x01F342..0x01F351, state
void CampaignActor::f_01F342() {
    w8(0x105BD0U, 0U);
    byte(0x5FU) = 0U;
    set(0x1F352U);
    f_01F352();
}

// P1 0x01F352..0x01F3BD, state
void CampaignActor::f_01F352() {
    if ((f_08FC86().d0 & 0x7070U) == 0U) {
        w8(0x105BD0U, 0U);
    } else {
        w8(0x105BD0U, 0xFFU);
    }
    if (byte(0x5FU) != 0U) return;
    if (word(0x6CU) == 0U) {
        sound(0x2AU);
        byte(0x5FU) = 0xFFU;
        return;
    }
    if (r8(0x105BD0U) != 0U) {
        const auto v = word(0x6CU);
        word(0x6CU, v - 4U);
        if (s16(v - 4U) >= 0) return;
        word(0x6CU, 0U);
        return;
    }
    const auto v_2 = word(0x6CU);
    word(0x6CU, v_2 - 1U);
    if (s16(v_2 - 1U) < 0) word(0x6CU, 0U);
}

// P1 0x01F3BE..0x01F3C9, state
void CampaignActor::f_01F3BE() {
    word(0x7AU, word(0x6CU));
    set(0x1F3CAU);
    f_01F3CA();
}

// P1 0x01F3CA..0x01F3D7, state
void CampaignActor::f_01F3CA() {
    if (word(0x7AU) == 0U) {
        leave();
        return;
    }
    if (r8(0x105BD0U) == 0U) {
        const auto v = word(0x7AU);
        word(0x7AU, v - 1U);
        if (s16(v - 1U) >= 0) return;
        word(0x7AU, 0U);
        return;
    }
    const auto v_2 = word(0x7AU);
    word(0x7AU, v_2 - 4U);
    if (s16(v_2 - 4U) < 0) word(0x7AU, 0U);
}

// P1 0x01F404..0x01F413, state
void CampaignActor::f_01F404() {
    f_002790(u8(word(0x6CU)));
    leave();
}

// P1 0x01F416..0x01F461, state
void CampaignActor::f_01F416() {
    refresh();
    f_01F806(u16(0U));
    const auto a0 = u32(spawn(0x1F462U, 0x1DU).a0);
    w16(a0 + 0x6CU, word(0x6CU));
    w16(a0 + 0x6EU, word(0x6EU));
    w16(a0 + 0x70U, word(0x70U));
    w16(a0 + 0x72U, word(0x72U));
    w16(a0 + 0x74U, word(0x74U));
    w16(a0 + 0x76U, word(0x76U));
    w16(a0 + 0x78U, word(0x78U));
    f_01F63A();
}

// P1 0x01F462..0x01F483, state
void CampaignActor::f_01F462() {
    f_003076(u16(0U), u16(0U));
    f_01F806(u16(1U));
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    f_01F63A();
}

// P1 0x01F484..0x01F48F, state
void CampaignActor::f_01F484() {
    f_01F806(u16(2U));
    f_01F63A();
}

// P1 0x01F490..0x01F4AD, state
void CampaignActor::f_01F490() {
    f_01F806(u16(r8(0x10FD83U) != 2U ? 3U : 0x25U));
    f_01F63A();
}

// P1 0x01F4AE..0x01F4B9, state
void CampaignActor::f_01F4AE() {
    f_01F806(u16(4U));
    f_01F63A();
}

// P1 0x01F4BA..0x01F4C5, state
void CampaignActor::f_01F4BA() {
    f_01F806(u16(5U));
    f_01F63A();
}

// P1 0x01F4C6..0x01F4D1, state
void CampaignActor::f_01F4C6() {
    f_01F806(u16(6U));
    f_01F63A();
}

// P1 0x01F4D2..0x01F4DD, state
void CampaignActor::f_01F4D2() {
    f_01F806(u16(7U));
    f_01F63A();
}

// P1 0x01F4DE..0x01F4E9, state
void CampaignActor::f_01F4DE() {
    f_01F806(u16(8U));
    f_01F63A();
}

// P1 0x01F4EA..0x01F4F5, state
void CampaignActor::f_01F4EA() {
    f_01F806(u16(9U));
    f_01F63A();
}

// P1 0x01F4F6..0x01F501, state
void CampaignActor::f_01F4F6() {
    f_01F806(u16(0xAU));
    f_01F63A();
}

// P1 0x01F502..0x01F50D, state
void CampaignActor::f_01F502() {
    f_01F806(u16(0xBU));
    f_01F63A();
}

// P1 0x01F50E..0x01F519, state
void CampaignActor::f_01F50E() {
    f_01F806(u16(0xCU));
    f_01F63A();
}

// P1 0x01F51A..0x01F525, state
void CampaignActor::f_01F51A() {
    f_01F806(u16(0xDU));
    f_01F63A();
}

// P1 0x01F526..0x01F531, state
void CampaignActor::f_01F526() {
    f_01F806(u16(0xEU));
    f_01F63A();
}

// P1 0x01F532..0x01F53D, state
void CampaignActor::f_01F532() {
    f_01F806(u16(0xFU));
    f_01F63A();
}

// P1 0x01F53E..0x01F549, state
void CampaignActor::f_01F53E() {
    f_01F806(u16(0x10U));
    f_01F63A();
}

// P1 0x01F54A..0x01F555, state
void CampaignActor::f_01F54A() {
    f_01F806(u16(0x11U));
    f_01F63A();
}

// P1 0x01F556..0x01F561, state
void CampaignActor::f_01F556() {
    f_01F806(u16(0x12U));
    f_01F63A();
}

// P1 0x01F562..0x01F56D, state
void CampaignActor::f_01F562() {
    f_01F806(u16(0x13U));
    f_01F63A();
}

// P1 0x01F56E..0x01F579, state
void CampaignActor::f_01F56E() {
    f_01F806(u16(0x14U));
    f_01F63A();
}

// P1 0x01F57A..0x01F585, state
void CampaignActor::f_01F57A() {
    f_01F806(u16(0x15U));
    f_01F63A();
}

// P1 0x01F586..0x01F591, state
void CampaignActor::f_01F586() {
    f_01F806(u16(0x16U));
    f_01F63A();
}

// P1 0x01F592..0x01F59D, state
void CampaignActor::f_01F592() {
    f_01F806(u16(0x17U));
    f_01F63A();
}

// P1 0x01F59E..0x01F5A9, state
void CampaignActor::f_01F59E() {
    f_01F806(u16(0x18U));
    f_01F63A();
}

// P1 0x01F5AA..0x01F5B5, state
void CampaignActor::f_01F5AA() {
    f_01F806(u16(0x19U));
    f_01F63A();
}

// P1 0x01F5B6..0x01F5C1, state
void CampaignActor::f_01F5B6() {
    f_01F806(u16(0x1AU));
    f_01F63A();
}

// P1 0x01F5C2..0x01F5CD, state
void CampaignActor::f_01F5C2() {
    f_01F806(u16(0x1BU));
    f_01F63A();
}

// P1 0x01F5CE..0x01F5D9, state
void CampaignActor::f_01F5CE() {
    f_01F806(u16(0x1CU));
    f_01F63A();
}

// P1 0x01F5DA..0x01F5E5, state
void CampaignActor::f_01F5DA() {
    f_01F806(u16(0x1DU));
    f_01F63A();
}

// P1 0x01F5E6..0x01F5F1, state
void CampaignActor::f_01F5E6() {
    f_01F806(u16(0x1EU));
    f_01F63A();
}

// P1 0x01F5F2..0x01F5FD, state
void CampaignActor::f_01F5F2() {
    f_01F806(u16(0x1FU));
    f_01F63A();
}

// P1 0x01F5FE..0x01F609, state
void CampaignActor::f_01F5FE() {
    f_01F806(u16(0x20U));
    f_01F63A();
}

// P1 0x01F60A..0x01F615, state
void CampaignActor::f_01F60A() {
    f_01F806(u16(0x21U));
    f_01F63A();
}

// P1 0x01F616..0x01F621, state
void CampaignActor::f_01F616() {
    f_01F806(u16(0x22U));
    f_01F63A();
}

// P1 0x01F622..0x01F62D, state
void CampaignActor::f_01F622() {
    f_01F806(u16(0x23U));
    f_01F63A();
}

// P1 0x01F62E..0x01F639, state
void CampaignActor::f_01F62E() {
    f_01F806(u16(0x24U));
    f_01F63A();
}

// P1 0x01F63A..0x01F6CF, routine
void CampaignActor::f_01F63A() {
    refresh();
    if (word(0x6CU) != 0U) {
        const u32 d0 = f_0B2DA8(0x1780000U - lng(0x40U), lng(0x34U));
        const u32 d0_2 = f_0B2A16(d0, u32(word(0x72U)) << 8);
        if ((f_0B2DA8(d0_2, 0x800000U) & 0x10000U) != 0U) byte(0x13U) |= 1U;
        word(0x7EU, s32(0x400000U - d0_2) >> 8);
        word(0x82U, s32(0U - f_0B2A16(d0, u32(word(0x6EU)) << 8)) >> 8);
        set(0x1F77AU);
    } else {
        word(0x80U, 0x2000U);
        set(0x1F6D0U);
    }
    byte(0x5EU) = 0U;
    word(0x7AU, 0U);
}

// P1 0x01F6D0..0x01F779, state
void CampaignActor::f_01F6D0() {
    f_01FA2A();
    advance();
    if (!bit(0x5EU, 0U)) {
        if (word(0x6EU) != 0U) {
            if (r8(0x105BD0U) == 0U) {
                const auto v_3 = word(0x6EU);
                word(0x6EU, v_3 - 1U);
                if (s16(v_3 - 1U) < 0) word(0x6EU, 0U);
            } else {
                const auto v_4 = word(0x6EU);
                word(0x6EU, v_4 - 4U);
                if (s16(v_4 - 4U) < 0) word(0x6EU, 0U);
            }
        } else {
            tick();
            f_01F952();
        }
        f_01ED9C();
        if (gone) return;
        return;
    }
    tick();
    if (bit(0x5EU, 1U)) {
        set(0x1F7FEU);
        f_01ED9C();
        if (gone) return;
        return;
    }
    if (word(0x70U) != 0U) {
        if (r8(0x105BD0U) == 0U) {
            const auto v = word(0x70U);
            word(0x70U, v - 1U);
            if (s16(v - 1U) < 0) word(0x70U, 0U);
        } else {
            const auto v_2 = word(0x70U);
            word(0x70U, v_2 - 4U);
            if (s16(v_2 - 4U) < 0) word(0x70U, 0U);
        }
    } else {
        f_01F9C0();
    }
    f_01ED9C();
    if (gone) return;
}

// P1 0x01F77A..0x01F7FD, state
void CampaignActor::f_01F77A() {
    f_01FA6A();
    advance();
    const auto kept = lng(0x3CU);
    const u32 d0 = f_01F92E(u16(word(0x82U) >> 8), word(0x70U));
    word(0x3CU, word(0x3CU) + (s32(d0) >> 8));
    tick();
    lng(0x3CU, kept);
    word(0x82U, word(0x82U) + word(0x84U));
    const auto d0_2 = u16(f_01F92E(u16(word(0x7EU) >> 8), u16(0xFFU)));
    byte(0x1CU) = s16(d0_2) >= 0 ? u8(d0_2) : u8(0U - d0_2);
    const auto v = word(0x88U);
    const auto v_2 = word(0x7EU);
    word(0x7EU, v_2 + v);
    if (carries<16>(v_2, v) || overflows_add<16>(v_2, v)) byte(0x13U) = u8(byte(0x13U) ^ 1U);
    if (bit(0x13U, 0U)) {
        byte(0x12U) = byte(0x18U);
        f_01ED9C();
        if (gone) return;
        return;
    }
    byte(0x12U) = byte(0x17U);
    f_01ED9C();
    if (gone) return;
}

// P1 0x01F7FE..0x01F803, state
void CampaignActor::f_01F7FE() {
    leave_with_children();
}

// P1 0x01F806..0x01F92D, routine
void CampaignActor::f_01F806(u16 d0) {
    word(0x7CU, d0);
    release_palettes();
    const auto v = u16(d0 + d0);
    anim(r32(s16(v + v) + 0x20468U), 0x100U);
    word(0x64U, 0xFFF1U);
    word(0x1EU, 0xFFF1U);
    if (word(0x78U) != 0U) {
        if (word(0x78U) != 1U) {
            palette(0x63U, 1U);
            palette(0x15DU, 1U);
        } else {
            palette(0x15EU, 1U);
            palette(0x15FU, 1U);
        }
    } else {
        palette(r16(s16(d0 + d0) + 0x203D0U), 1U);
        palette(r16(s16(d0 + d0) + 0x2041CU), 1U);
    }
    byte(0x12U) = byte(0x17U);
    if (word(0x6CU) == 0U) {
        fade_palette_slot(byte(0x17U), 1U, 0x20U);
        fade_palette_slot(byte(0x18U), 1U, 0x20U);
    }
    const auto got = polar(u32(sword(0x74U)) << 8, u8(word(0x76U)));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    word(0x84U, word(0x6EU));
    word(0x88U, word(0x72U));
    word(0x86U, word(0x72U));
    lng(0x8AU, lng(0x30U));
    lng(0x8EU, lng(0x34U));
}

// P1 0x01F92E..0x01F93F, routine
u32 CampaignActor::f_01F92E(u16 d0, u16 d1) {
    return u32((s16(r16(s16(d0 + d0) + 0x2E0086U)) * s16(d1)) >> 8);
}

// P1 0x01F952..0x01F9BF, routine
void CampaignActor::f_01F952() {
    if (sword(0x80U) <= 0) {
        byte(0x5EU) |= 1U;
        fade_palette_slot(byte(0x17U), 1U, 0U);
        fade_palette_slot(byte(0x18U), 1U, 0U);
        return;
    }
    const auto v = u16(word(0x80U) - word(0x86U));
    word(0x80U, v);
    if (s16(v) < 0) word(0x80U, 0U);
    fade_palette_slot(byte(0x17U), 1U, u8(word(0x80U) >> 8));
    fade_palette_slot(byte(0x18U), 1U, u8(word(0x80U) >> 8));
}

// P1 0x01F9C0..0x01FA29, routine
void CampaignActor::f_01F9C0() {
    if (sword(0x80U) > 0x2000) {
        byte(0x5EU) |= 2U;
        fade_palette_slot(byte(0x17U), 1U, 0x20U);
        fade_palette_slot(byte(0x18U), 1U, 0x20U);
        return;
    }
    word(0x80U, word(0x80U) + word(0x86U));
    fade_palette_slot(byte(0x17U), 1U, u8(word(0x80U) >> 8));
    fade_palette_slot(byte(0x18U), 1U, u8(word(0x80U) >> 8));
}

// P1 0x01FA2A..0x01FA69, routine
void CampaignActor::f_01FA2A() {
    if (r8(0x105BD0U) == 0U) {
        word(0x86U, word(0x72U));
        lng(0x30U, lng(0x8AU));
        lng(0x34U, lng(0x8EU));
        return;
    }
    word(0x86U, word(0x72U) << 2);
    lng(0x30U, lng(0x8AU) << 2);
    lng(0x34U, lng(0x8EU) << 2);
}

// P1 0x01FA6A..0x01FAB9, routine
void CampaignActor::f_01FA6A() {
    if (r8(0x105BD0U) == 0U) {
        word(0x84U, word(0x6EU));
        word(0x88U, word(0x72U));
        lng(0x30U, lng(0x8AU));
        lng(0x34U, lng(0x8EU));
        return;
    }
    word(0x84U, word(0x6EU) << 2);
    word(0x88U, word(0x72U) << 2);
    lng(0x30U, lng(0x8AU) << 2);
    lng(0x34U, lng(0x8EU) << 2);
}

// P1 0x0283A6..0x0283BF, state
void CampaignActor::f_0283A6() {
    f_0291BA();
    byte(0x94U) |= 1U;
    byte(0x94U) &= 0xFDU;
    byte(0x94U) &= 0xFBU;
    f_02843E();
}

// P1 0x0283C0..0x0283D9, state
void CampaignActor::f_0283C0() {
    f_0291BA();
    byte(0x94U) |= 1U;
    byte(0x94U) |= 2U;
    byte(0x94U) &= 0xFBU;
    f_02843E();
}

// P1 0x02A9D2..0x02A9DF, state
void CampaignActor::f_02A9D2() {
    f_02B0C8();
    byte(0x80U) |= 4U;
    f_02A9F2();
}

// P1 0x02A9E8..0x02A9F1, state
void CampaignActor::f_02A9E8() {
    f_02B124();
    byte(0x80U) |= 0x20U;
    f_02A9F2();
}

// P1 0x02A9F2..0x02AAF5, routine
void CampaignActor::f_02A9F2() {
    snap_to_floor();
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    stop();
    collide_surface();
    palette(0x22CU, 0U);
    flash_palette(0x306U);
    const auto d0 = u32(difficulty(0xF6652U));
    word(0x4EU, d0);
    word(0x7AU, d0 >> 1);
    if (!f_02B1F0()) byte(0x80U) |= 0x80U;
    const auto got = spawn(0x2AFCEU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    w8(a0 + 0x80U, byte(0x80U));
    w8(a0 + 0x1EU, byte(0x1EU));
    u32 d0_2{};
    if (bit(0x80U, 5U)) {
        d0_2 = 0U;
    } else {
        sound(0x10A5U);
        registry(0x2B354U);
        d0_2 = 0x2B304U;
    }
    lng(0x50U, d0_2);
    f_00638E(u16(0U));
    lng(0x60U, !bit(0x80U, 7U) ? 0xFFFF4000U : 0x18000U);
    u32 a1{};
    if (bit(0x80U, 6U)) {
        byte(0x80U) |= 0x40U;
        a1 = 0x2B558U;
    } else {
        a1 = 0x2B52AU;
    }
    anim(a1, 0x100U);
    set(0x2AAF6U);
    f_02AAF6();
}

// P1 0x02AAF6..0x02AB87, state
void CampaignActor::f_02AAF6() {
    f_02B130();
    if (bit(0x14U, 0U)) set(0x2AB88U);
    f_02B196();
    tick();
    if (!bit(0x80U, 5U)) strike(0x2B334U);
    if (!bit(0x80U, 6U) && sword(0x4EU) < sword(0x7AU)) {
        anim(0x2B558U, 0x100U);
        byte(0x80U) |= 0x40U;
        f_02B29A();
    }
    f_02B238();
    if (f_02B20C()) set(0x2AB88U);
    if (!bit(0x80U, 5U)) {
        f_02AD72();
        return;
    }
    if (!f_0A5FC0()) {
        f_02AD72();
        return;
    }
    set(0x2AC3AU);
    f_02AD72();
}

// P1 0x02AB88..0x02ABC9, state
void CampaignActor::f_02AB88() {
    byte(0x80U) &= 0xFBU;
    stop();
    u32 a1{};
    if (bit(0x80U, 6U)) {
        byte(0x80U) |= 0x40U;
        a1 = 0x2B510U;
    } else {
        a1 = 0x2B4F6U;
    }
    anim(a1, 0x100U);
    stop_sound(0x10A5U);
    set(0x2ABCAU);
    f_02ABCA();
}

// P1 0x02ABCA..0x02AC39, state
void CampaignActor::f_02ABCA() {
    f_02B15E();
    f_02B196();
    tick();
    if (!bit(0x80U, 6U) && sword(0x4EU) < sword(0x7AU)) {
        anim(0x2B510U, 0x100U);
        byte(0x80U) |= 0x40U;
        f_02B29A();
    }
    if (!bit(0x80U, 5U)) {
        f_02AD72();
        return;
    }
    if (f_0A5FC0()) set(0x2AC3AU);
    word(0x7EU, word(0x7EU) - 1U);
    if (sword(0x7EU) > 0) {
        f_02AD72();
        return;
    }
    set(0x2AC3AU);
    f_02AD72();
}

// P1 0x02AC3A..0x02AC8F, state
void CampaignActor::f_02AC3A() {
    lng(0x60U, bit(0x80U, 7U) ? 0xFFFF4000U : 0xC000U);
    u32 a1{};
    if (bit(0x80U, 6U)) {
        byte(0x80U) |= 0x40U;
        a1 = 0x2B5B4U;
    } else {
        a1 = 0x2B586U;
    }
    anim(a1, 0x100U);
    if (bit(0x80U, 5U)) {
        set(0x2AC90U);
        f_02AC90();
        return;
    }
    sound(0x10A5U);
    set(0x2AC90U);
    f_02AC90();
}

// P1 0x02AC90..0x02ACF9, state
void CampaignActor::f_02AC90() {
    f_02B130();
    if (bit(0x14U, 0U)) set(0x2ACFAU);
    f_02B196();
    tick();
    if (!bit(0x80U, 5U)) strike(0x2B334U);
    if (bit(0x80U, 6U) || sword(0x4EU) >= sword(0x7AU)) {
        f_02B238();
        f_02AD72();
        return;
    }
    anim(0x2B558U, 0x100U);
    byte(0x80U) |= 0x40U;
    f_02B29A();
    f_02B238();
    f_02AD72();
}

// P1 0x02ACFA..0x02AD3B, state
void CampaignActor::f_02ACFA() {
    stop_sound(0x10A5U);
    f_090670();
    if (bit(0x80U, 4U)) snap_to_floor();
    stop();
    byte(0x14U) |= 0x80U;
    anim(0x2B5E2U, 0x100U);
    set(0x2AD3CU);
    f_02AD3C();
}

// P1 0x02AD3C..0x02AD71, state
void CampaignActor::f_02AD3C() {
    if (bit(0x80U, 4U)) {
        refresh();
    } else {
        f_02B15E();
    }
    const auto carry = tick();
    if (!carry || bit(0x80U, 0U)) {
        f_02ADA8();
        return;
    }
    set(0x2ADBEU);
    f_02ADA8();
}

// P1 0x02AD72..0x02ADA7, routine
void CampaignActor::f_02AD72() {
    if (lng(0x50U) == 0U) {
        f_02ADA8();
        return;
    }
    if (hurt()) {
        if (byte(0x58U) == 5U) set(0x2ACFAU);
        byte(0x58U) = 0U;
    }
    if (!bit(0x14U, 7U)) {
        f_02ADA8();
        return;
    }
    set(0x2ACFAU);
    f_02ADA8();
}

// P1 0x02ADA8..0x02ADBD, routine
void CampaignActor::f_02ADA8() {
    if (!offscreen(0x2B35CU)) return;
    set(0x2AE14U);
}

// P1 0x02ADBE..0x02AE13, state
void CampaignActor::f_02ADBE() {
    sound(0x102FU);
    const auto got = spawn(0x5096U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0xFFE0U, 0U);
    const auto got_2 = spawn(0x5096U, 0x1DU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (!carry_2) {
        f_02B2BC();
        f_02AE14();
        return;
    }
    inherit(a0_2, 0x20U, 0U);
    f_02B2BC();
    f_02AE14();
}

// P1 0x02AE14..0x02AE19, state
void CampaignActor::f_02AE14() {
    leave();
}

// P1 0x02AE24..0x02AEF3, state
void CampaignActor::f_02AE24() {
    f_02B0C2();
    byte(0x80U) |= 4U;
    byte(0x80U) |= 0x10U;
    refresh();
    byte(0x13U) |= 1U;
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    f_003094();
    palette(0x22CU, 0U);
    flash_palette(0x306U);
    const auto d0 = u32(difficulty(0xF6652U));
    word(0x4EU, d0);
    word(0x7AU, d0 >> 1);
    lng(0x50U, 0x2B304U);
    f_00638E(u16(0U));
    sound(0x10A5U);
    lng(0x60U, (u16(difficulty(0xF6676U)) & 0x7FFFU) << 8);
    const auto d0_2 = lng(0x60U);
    lng(0x30U, sword(0x3CU) <= sword(0x76U) ? d0_2 : 0U - d0_2);
    u32 a1{};
    if (bit(0x80U, 6U)) {
        byte(0x80U) |= 0x40U;
        a1 = 0x2B558U;
    } else {
        a1 = 0x2B52AU;
    }
    anim(a1, 0x100U);
    set(0x2AEF4U);
    f_02AEF4();
}

// P1 0x02AEF4..0x02AF1F, state
void CampaignActor::f_02AEF4() {
    if (word(0x76U) == 0xFFC0U) {
        f_02AF20();
        return;
    }
    const auto v = u32(word(0x78U));
    if (u16(v) == 0U) {
        f_02AF20();
        return;
    }
    if (s16(v) >= s16(r16(0x10E7A0U))) {
        f_02AF20();
        return;
    }
    word(0x76U, 0xFFC0U);
    set(0x2AF20U);
    f_02AF20();
}

// P1 0x02AF20..0x02AFCD, state
void CampaignActor::f_02AF20() {
    advance();
    tick();
    word(0x26U, 0x400U);
    const auto d0 = lng(0x60U);
    const u32 d1 = d0 >> 3;
    if (sword(0x3CU) <= sword(0x76U)) {
        lng(0x30U, lng(0x30U) + d1);
        if (s32(d0) < s32(lng(0x30U))) lng(0x30U, d0);
    } else {
        const u32 d0_2 = 0U - d0;
        lng(0x30U, lng(0x30U) - d1);
        if (s32(d0_2) > s32(lng(0x30U))) lng(0x30U, d0_2);
    }
    const auto v = u16(word(0x3CU) - word(0x76U));
    if (bit(0x80U, 2U) && s16(s16(v) >= 0 ? v : 0U - v) < 8) byte(0x80U) &= 0xFBU;
    if (bit(0x80U, 6U) || sword(0x4EU) >= sword(0x7AU)) {
        f_02B19C();
        f_02AD72();
        return;
    }
    anim(0x2B558U, 0x100U);
    byte(0x80U) |= 0x40U;
    f_02B29A();
    f_02B19C();
    f_02AD72();
}

// P1 0x02AFCE..0x02B01D, state
void CampaignActor::f_02AFCE() {
    if (bit(0x80U, 5U)) {
        lng(0x50U, 0U);
    } else {
        lng(0x50U, 0x2B310U);
    }
    word(0x4EU, r16(lng(0xCU) + 0x4EU));
    f_003076(u16(0U), u16(0U));
    palette(0x22CU, 0U);
    flash_palette(0x306U);
    set(0x2B01EU);
    f_02B01E();
}

// P1 0x02B01E..0x02B0B7, state
void CampaignActor::f_02B01E() {
    if (!f_0022C2().carry) {
        f_02B0B8();
        return;
    }
    refresh();
    byte(0x80U) = r8(lng(0xCU) + 0x80U);
    if (bit(0x80U, 5U)) {
        if (f_0A5FC0()) {
            free_terrain_slot();
        } else {
            f_02B19C();
        }
    }
    if (lng(0x50U) == 0U) return;
    if (hurt()) {
        byte(0x58U) = 0U;
        const auto a0 = lng(0xCU);
        w8(a0 + 0x5AU, byte(0x5AU));
        if (s16(r16(a0 + 0x4EU)) <= sword(0x4EU)) {
            word(0x4EU, r16(a0 + 0x4EU));
        } else {
            w16(a0 + 0x4EU, word(0x4EU));
        }
        if (bit(0x14U, 7U)) w8(a0 + 0x14U, r8(a0 + 0x14U) | 0x80U);
    }
    if (!bit(0x14U, 7U)) return;
    set(0x2B0B8U);
}

// P1 0x02B0B8..0x02B0C1, state
void CampaignActor::f_02B0B8() {
    free_terrain_slot();
    leave_with_children();
}

// P1 0x02B0C2..0x02B0C7, routine
void CampaignActor::f_02B0C2() {
    word(0x78U, word(0x74U));
    f_02B0C8();
}

// P1 0x02B0C8..0x02B0E9, routine
void CampaignActor::f_02B0C8() {
    byte(0x80U) = 0U;
    const auto v = u32(word(0x6CU));
    if (u16(v) == 0U) {
        f_02B0EA();
        return;
    }
    byte(0x80U) |= 1U;
    if (u8(v) == 1U) {
        f_02B0EA();
        return;
    }
    byte(0x80U) |= 2U;
    f_02B0EA();
}

// P1 0x02B0EA..0x02B123, routine
void CampaignActor::f_02B0EA() {
    if (word(0x72U) == 0U) byte(0x13U) |= 1U;
    if (word(0x70U) != 0U) byte(0x80U) |= 8U;
    word(0x76U, word(0x6EU));
    word(0x6CU, 0U);
    word(0x6EU, 0U);
    word(0x70U, 0U);
    word(0x72U, 0U);
    word(0x74U, 0U);
}

// P1 0x02B124..0x02B12F, routine
void CampaignActor::f_02B124() {
    byte(0x80U) = 0U;
    word(0x7EU, word(0x6CU));
    f_02B0EA();
}

// P1 0x02B130..0x02B15D, routine
void CampaignActor::f_02B130() {
    if (bit(0x13U, 6U)) {
        f_099FDC();
        return;
    }
    fall_surface();
    if (!bit(0x13U, 6U)) return;
    lng(0x30U, 0U);
    lng(0x34U, 0U);
}

// P1 0x02B15E..0x02B195, routine
void CampaignActor::f_02B15E() {
    collide_surface();
    if (bit(0x13U, 6U)) {
        lng(0x34U, 0U);
        lng(0x30U, 0U);
        return;
    }
    lng(0x34U, lng(0x34U) - 0x5000U);
    if (!bit(0x13U, 6U)) {
        lng(0x30U, 0U);
        return;
    }
    lng(0x34U, 0U);
    lng(0x30U, 0U);
}

// P1 0x02B196..0x02B19B, routine
void CampaignActor::f_02B196() {
    word(0x1EU, word(0x1EU) - 1U);
}

// P1 0x02B19C..0x02B1EF, routine
void CampaignActor::f_02B19C() {
    terrain_slot(bit(0x80U, 5U) ? 0x2B4BAU : (bit(0x80U, 2U) ? (bit(0x13U, 0U) ? 0x2B41EU : 0x2B3EAU) : (bit(0x13U, 0U) ? 0x2B486U : 0x2B452U)));
}

// P1 0x02B1F0..0x02B20B, routine
bool CampaignActor::f_02B1F0() {
    const auto v = word(0x76U);
    u16 d0{};
    if (!bit(0x80U, 3U)) {
        d0 = v;
    } else {
        const u16 d0_2 = f_003084(v, 0U).d0;
        d0 = d0_2;
    }
    return d0 < word(0x3CU);
}

// P1 0x02B20C..0x02B237, routine
bool CampaignActor::f_02B20C() {
    if (f_02B1F0()) {
        if (bit(0x80U, 7U)) return true;
        return false;
    }
    if (!bit(0x80U, 7U)) return true;
    return false;
}

// P1 0x02B238..0x02B24D, routine
void CampaignActor::f_02B238() {
    if (f_003462(0U, 0U, 0x2B36CU).carry) return;
    byte(0x80U) &= 0xFBU;
}

// P1 0x02B24E..0x02B299, animation callback
void CampaignActor::f_02B24E() {
    byte(0x5EU) = 0xFFU;
    if (bit(0x80U, 5U) || !bit(0x80U, 0U)) return;
    f_09B664(bit(0x80U, 1U) ? 0x2B3B8U : 0x2B386U);
    strike(0x2B344U);
    registry(0U);
}

// P1 0x02B29A..0x02B2BB, animation callback
void CampaignActor::f_02B29A() {
    sound(0x1023U);
    const auto a0 = u32(emitter(0x2B374U));
    w16(a0 + 0x64U, 0x1001U);
    w16(a0 + 0x1EU, 0x1001U);
}

// P1 0x02B2BC..0x02B2C9, routine
void CampaignActor::f_02B2BC() {
    f_02BE4E();
    f_0062AA();
}

// P1 0x02B2CA..0x02B303, animation callback
void CampaignActor::f_02B2CA() {
    sound(0x1033U);
    const auto got = spawn(0x5096U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    w16(a0 + 0x64U, 0x1001U);
    w16(a0 + 0x1EU, 0x1001U);
}

// P1 0x02B61A..0x02B623, state
void CampaignActor::f_02B61A() {
    f_02B982();
    f_02B638(u8(0U));
}

// P1 0x02B624..0x02B62F, state
void CampaignActor::f_02B624() {
    f_02B982();
    f_02B638(u8(1U));
}

// P1 0x02BADC..0x02BB35, state
void CampaignActor::f_02BADC() {
    if (bit(0x84U, 6U)) {
        f_02BA34();
        return;
    }
    release_palettes();
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    sound(0x1021U);
    emitter(0x2BF56U);
    word(0x7CU, 2U);
    palette(0x204U, 0U);
    anim(0x68B0U, 0x100U);
    set(0x2BB36U);
    f_02BB36();
}

// P1 0x02BB36..0x02BB79, state
void CampaignActor::f_02BB36() {
    refresh();
    if (tick()) set(0x2B97AU);
    word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) > 0) strike(0x2BED4U);
    if (!offscreen(0x2BF1AU, false)) return;
    set(0x2B97AU);
}

// P1 0x02BB7A..0x02BB93, state
void CampaignActor::f_02BB7A() {
    f_02BD10();
    anim(0x2C486U, 0x100U);
    set(0x2BB94U);
    f_02BB94();
}

// P1 0x02BB94..0x02BBB5, state
void CampaignActor::f_02BB94() {
    byte(0x12U) = r8(lng(0xCU) + 0x12U);
    refresh();
    if (!tick()) return;
    set(0x2B97AU);
}

// P1 0x02BBB6..0x02BBEB, state
void CampaignActor::f_02BBB6() {
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    palette(0x208U, 0U);
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    anim(0x2C3BEU, 0x100U);
    set(0x2BBECU);
    f_02BBEC();
}

// P1 0x02BBEC..0x02BC03, state
void CampaignActor::f_02BBEC() {
    refresh();
    if (!tick()) return;
    set(0x2B97AU);
}

// P1 0x02BC04..0x02BC2D, state
void CampaignActor::f_02BC04() {
    f_02BCDE();
    const auto d0 = u8(rng());
    anim(r32(s16((d0 & 0xFU) << 2) + 0x2BFA8U), 0x100U);
    const auto d0_2 = u16(rng());
    word(0x60U, (d0_2 & 0x700U) + 0x200U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    byte(0x90U) = 3U;
    byte(0x91U) = 3U;
    const auto d0_3 = u8(rng());
    word(0x88U, (d0_3 & 0x3EU) + 0x20U);
    f_005D74();
}

// P1 0x02BDA6..0x02BDD1, animation callback
void CampaignActor::f_02BDA6() {
    const auto a0 = u32(spawn(0x2BB7AU, 0x2CU).a0);
    byte(0x84U) = r8(a0 + 0x84U);
    w16(a0 + 0x1EU, word(0x1EU) - 1U);
    place(a0, 0U, 0U);
}

// P1 0x02BDD2..0x02BDF7, animation callback
void CampaignActor::f_02BDD2() {
    const auto v = u16((byte(0x83U) + 1U) & 3U);
    const auto d0 = u16(s16(v) < 3 ? u32(v) : 0U);
    byte(0x83U) = u8(d0);
    byte(0x12U) = r8(a + s16(d0 + 0x17U));
}

// P1 0x02BDF8..0x02BE29, animation callback
void CampaignActor::f_02BDF8() {
    const auto got = spawn(0x5096U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0x10U);
    w16(a0 + 0x64U, 0xE0EDU);
    w16(a0 + 0x1EU, 0xE0EDU);
}

// P1 0x02BE2A..0x02BE4D, animation callback
void CampaignActor::f_02BE2A() {
    const auto got = spawn(0x50F6U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) return;
    inherit(a0, 0U, 0U);
}

// P1 0x02BE4E..0x02BE83, animation callback
void CampaignActor::f_02BE4E() {
    auto d0 = u16(0x10U);
    while (ok) {
        const auto got = spawn(0x2BC04U, 0x2CU);
        const auto a0 = u32(got.a0);
        const auto carry = got.made;
        if (carry) inherit(a0, 0U, 0U);
        w8(a0 + 0x81U, byte(0x81U));
        if (d0 == 1U) break;
        d0 = u16(d0 - 1U);
    }
}

// P1 0x051FCC..0x051FCF, routine
u16 CampaignActor::f_051FCC(u32 a0) {
    return r16(a0);
}

// P1 0x051FD0..0x051FF1, routine
u32 CampaignActor::f_051FD0(u16 d0, u32 a0) {
    if (s16(d0) > s16(r16(a0))) return a0 + 2U;
    u16 d0_2 = d0;
    u32 a0_2 = a0 + 2U;
    while (ok) {
        if (d0_2 == 0U) break;
        u32 a0_3 = a0_2;
        while (ok) {
            if (r8(a0_3) == 0U) break;
            a0_3 = a0_3 + 1U;
        }
        d0_2 = u16(d0_2 - 1U);
        a0_2 = a0_3 + 1U;
    }
    return a0_2;
}

// P1 0x051FF2..0x052017, routine
u8 CampaignActor::f_051FF2(u32 a0) {
    u32 a0_2 = a0;
    auto d0 = u8(0U);
    while (ok) {
        const auto v = u32(r8(a0_2));
        if (u8(v) == 0U) break;
        if (u8(v) != 0x40U) {
            if (u8(v) == 0xDEU || u8(v) == 0xDFU) {
                a0_2 = a0_2 + 1U;
            } else {
                a0_2 = a0_2 + 1U;
                d0 = u8(d0 + 1U);
            }
        } else {
            a0_2 = a0_2 + 2U;
        }
    }
    return d0;
}

// P1 0x052018..0x052027, routine
u32 CampaignActor::f_052018(u32 a0) {
    const u16 d0 = f_051FCC(a0);
    const auto d0_2 = u16(random(d0));
    return f_051FD0(d0_2, a0);
}

// P1 0x052028..0x052055, routine
void CampaignActor::f_052028(u16 d1, u16 d2, u32 a0) {
    const auto got = f_052056(u16((word(0x28U) << 5) + word(0x2CU) + 0x7000U), d1, d2, 0x798FEU);
    const u16 d0 = got.d0;
    const u16 d1_2 = got.d1;
    const auto got_2 = f_078E92(d0, d1_2, a0, 0x798FEU);
    const u16 d0_2 = got_2.d0;
    const u16 d1_3 = got_2.d1;
    f_052056(d0_2, d1_3, u16(0U - d2), 0x798FEU);
}

// P1 0x052056..0x052073, routine
auto CampaignActor::f_052056(u16 d0, u16 d1, u16 d2, u32 a1) -> R052056 {
    u16 d0_2{};
    u16 d1_2{};
    if (d2 == 0U || s16(d2) < 0) {
        d0_2 = d0;
        d1_2 = d1;
    } else {
        u16 d2_2 = d2;
        u16 d0_3 = d0;
        u16 d1_3 = d1;
        while (ok) {
            const auto got = f_078E92(d0_3, d1_3, 0x52720U, a1);
            const u16 d0_4 = got.d0;
            const u16 d1_4 = got.d1;
            if (d2_2 == 1U) {
                d0_2 = d0_4;
                d1_2 = d1_4;
                break;
            }
            d2_2 = u16(d2_2 - 1U);
            d0_3 = d0_4;
            d1_3 = d1_4;
        }
    }
    return {d0_2, d1_2};
}

// P1 0x052074..0x052149, routine
void CampaignActor::f_052074(u16 d0, u8 d6, u8 d7) {
    const u32 d0_2 = (u32(d0) << 16) | 0xB00U;
    const u32 d0_3 = (d0_2 & 0xFFFFFF00U) | 0xF4U;
    w32(0x3C0000U, d0_3);
    u8 d6_2 = d6;
    u32 d0_4 = ((d0_3 + 0x200000U) & 0xFFFFFF00U) | 0xF0U;
    while (ok) {
        if (d6_2 <= 2U) break;
        w32(0x3C0000U, d0_4);
        d6_2 = u8(d6_2 - 1U);
        d0_4 = d0_4 + 0x200000U;
    }
    w32(0x3C0000U, (d0_4 & 0xFFFFFF00U) | 0xF5U);
    u8 d7_2 = d7;
    u32 d3 = d0_2;
    while (ok) {
        if (d7_2 <= 2U) break;
        const u32 d0_5 = ((d3 + 0x10000U) & 0xFFFFFF00U) | 0xF2U;
        w32(0x3C0000U, d0_5);
        u8 d6_3 = d6;
        u32 d0_6 = ((d0_5 + 0x200000U) & 0xFFFFFF00U) | 0x60U;
        while (ok) {
            if (d6_3 <= 2U) break;
            w32(0x3C0000U, d0_6);
            d6_3 = u8(d6_3 - 1U);
            d0_6 = d0_6 + 0x200000U;
        }
        w32(0x3C0000U, (d0_6 & 0xFFFFFF00U) | 0xF3U);
        d7_2 = u8(d7_2 - 1U);
        d3 = d3 + 0x10000U;
    }
    const u32 d0_7 = ((d3 + 0x10000U) & 0xFFFFFF00U) | 0xF6U;
    w32(0x3C0000U, d0_7);
    u8 d6_4 = d6;
    u32 d0_8 = ((d0_7 + 0x200000U) & 0xFFFFFF00U) | 0xF1U;
    while (ok) {
        if (d6_4 <= 2U) break;
        w32(0x3C0000U, d0_8);
        d6_4 = u8(d6_4 - 1U);
        d0_8 = d0_8 + 0x200000U;
    }
    w32(0x3C0000U, (d0_8 & 0xFFFFFF00U) | 0xF7U);
}

// P1 0x05214A..0x052187, routine
void CampaignActor::f_05214A(u16 d0, u8 d6, u8 d7) {
    const u32 d0_2 = (u32(d0) << 16) | 0x800U;
    u8 d7_2 = d7;
    u32 d0_3 = d0_2;
    u32 d3 = d0_2;
    while (ok) {
        if (d7_2 == 0U) break;
        u8 d6_2 = d6;
        u32 d0_4 = (d0_3 & 0xFFFFFF00U) | 0x20U;
        while (ok) {
            if (d6_2 == 0U) break;
            w32(0x3C0000U, d0_4);
            d6_2 = u8(d6_2 - 1U);
            d0_4 = d0_4 + 0x200000U;
        }
        d7_2 = u8(d7_2 - 1U);
        d0_3 = d3 + 0x10000U;
        d3 = d3 + 0x10000U;
    }
}

// P1 0x052188..0x0521C5, routine
void CampaignActor::f_052188(u16 d0, u8 d6) {
    const u32 d0_2 = (((u32(d0) << 16) | 0xB00U) & 0xFFFFFF00U) | 0xF8U;
    w32(0x3C0000U, d0_2);
    u8 d6_2 = d6;
    u32 d0_3 = ((d0_2 + 0x200000U) & 0xFFFFFF00U) | 0xF9U;
    while (ok) {
        if (d6_2 <= 2U) break;
        w32(0x3C0000U, d0_3);
        d6_2 = u8(d6_2 - 1U);
        d0_3 = d0_3 + 0x200000U;
    }
    w32(0x3C0000U, (d0_3 & 0xFFFFFF00U) | 0xFAU);
}

// P1 0x0521C6..0x0521F1, routine
void CampaignActor::f_0521C6() {
    const auto v = byte(0x8AU);
    const u32 v_2 = v & 0xFU;
    const auto v_3 = u8(v & 0xF0U);
    byte(0x8AU) = u8(v_2) != 9U ? u8(v + 1U) : (u8(v_2) == 0x90U ? v_3 : u8(v_3 + 0x10U));
    f_0521F2();
}

// P1 0x0521F2..0x052205, routine
void CampaignActor::f_0521F2() {
    if (word(0x7EU) != 0U) {
        f_052206(u16(0x734CU));
        return;
    }
    f_052206(u16(0x712CU));
}

// P1 0x052206..0x052221, routine
void CampaignActor::f_052206(u16 d0) {
    f_078BF2(d0, u16(0x541U), u8(0xFFU), u16(2U), a + 0x8AU, 0x798FEU);
}

// P1 0x052224..0x052239, routine
void CampaignActor::f_052224() {
    f_052206(u16(word(0x7EU) != 0U ? 0x736CU : 0x714CU));
}

// P1 0x05223A..0x05226F, routine
void CampaignActor::f_05223A() {
    if (word(0x80U) == 0U) return;
    word(0x28U, word(0x7EU) != 0U ? 0x1EU : 0xDU);
    word(0x2CU, 0xDU);
    f_052028(u16(0x100U), u16(0U), 0x52722U);
}

// P1 0x052270..0x052273, routine
void CampaignActor::f_052270() {
    f_052274(0x5272CU);
}

// P1 0x052274..0x05229D, routine
void CampaignActor::f_052274(u32 a0) {
    word(0x28U, word(0x7EU) != 0U ? 0x18U : 7U);
    word(0x2CU, 0xCU);
    f_052028(u16(0x500U), u16(0U), a0);
}

// P1 0x05229E..0x0522A3, routine
void CampaignActor::f_05229E() {
    f_052274(0x52736U);
}

// P1 0x0522A4..0x0522D1, routine
void CampaignActor::f_0522A4() {
    f_078BF2(u16(word(0x7EU) != 0U ? 0x730FU : 0x70EFU), u16(0x541U), u8(0U), u16(6U), a + 0x71U, 0x798FEU);
}

// P1 0x0522D4..0x052305, routine
void CampaignActor::f_0522D4() {
    const auto d0 = lng(0x70U);
    lng(0x70U, (d0 & 0xF0000U) != 0x90000U ? d0 + 0x10000U : d0 + 0x70000U);
    lng(0x74U, 0x10000U);
    f_052306();
}

// P1 0x052306..0x052325, routine
void CampaignActor::f_052306() {
    f_0CBA62(u8(word(0x7EU) != 0U ? 2U : 1U), a + 0x74U);
}

// P1 0x052326..0x052359, routine
void CampaignActor::f_052326() {
    const auto d0 = lng(0x70U);
    lng(0x70U, (d0 & 0xF00000U) != 0x900000U ? d0 + 0x100000U : d0 + 0x700000U);
    lng(0x74U, 0x100000U);
    f_052306();
}

// P1 0x05235A..0x0523CB, routine
void CampaignActor::f_05235A(u32 d0, u32 d1) {
    const auto v = u16(word(0x86U) + word(0x88U));
    const u16 d4 = s16(v) < 7 ? v : u16(v - 7U);
    const u32 a3 = lng(0x6CU) + s16(d4 << 3);
    w32(a3 + 0x6CU, d0);
    w32(a3 + 0x70U, d1);
    w8(a + s16(d4) + 0x8FU, f_051FF2(d0));
    if (sword(0x88U) < 7) {
        word(0x88U, word(0x88U) + 1U);
        return;
    }
    word(0x86U, word(0x86U) + 1U);
    if (sword(0x86U) < 7) return;
    word(0x86U, 0U);
}

// P1 0x0523CC..0x05248B, routine
void CampaignActor::f_0523CC() {
    word(0x28U, word(0x7EU) != 0U ? 0x15U : 4U);
    word(0x2CU, 0x14U);
    const auto v = word(0x28U);
    auto d1 = u16(0U);
    auto d0 = word(0x88U);
    while (ok) {
        const auto v_2 = u16(d1 + word(0x86U));
        const u16 d0_2 = s16(v_2) < 7 ? v_2 : u16(v_2 - 7U);
        const auto v_3 = u16(0xAU - ((0U & 0xFF00U) | r8(a + s16(d0_2) + 0x8FU)));
        const u32 a0 = lng(0x6CU) + 0x6CU + s16(d0_2 << 3);
        const auto flag = byte(0x8EU) != 0U;
        f_052028(u16(0x6BU), u16(flag ? 0U : u32(v_3)), flag ? r32(a0 + 4U) : r32(a0));
        u16 d2{};
        u32 a0_3{};
        if (byte(0x8EU) != 0U) {
            const auto a0_2 = r32(a0);
            word(0x28U, word(0x28U) + 4U);
            d2 = u16(0U - (v_3 + 1U));
            a0_3 = a0_2;
        } else {
            const auto a0_4 = r32(a0 + 4U);
            word(0x28U, word(0x28U) + 0xBU);
            d2 = u16(0U);
            a0_3 = a0_4;
        }
        f_052028(u16(0x68U), d2, a0_3);
        word(0x28U, v);
        word(0x2CU, word(0x2CU) + 1U);
        if (s16(d0 - 1U) <= 0) break;
        d1 = u16(d1 + 1U);
        d0 = u16(d0 - 1U);
    }
}

// P1 0x05248C..0x052553, routine
void CampaignActor::f_05248C() {
    byte(0x5EU) = 0U;
    word(0x7CU, 0xFU);
    if (word(0x80U) == 0U) return;
    const auto a0 = u32(spawn(0x52DA4U, 0U).a0);
    w16(a0 + 0x7EU, word(0x7EU));
    w16(a0 + 0x80U, word(0x80U));
    const auto v = u32(word(0x80U));
    const auto v_2 = u32(word(0x82U));
    if (s16(v) > s16(v_2)) {
        word(0x7CU, 0xFU);
        return;
    }
    word(0x7CU, u16(v_2) != 2U ? (!bit(0x8DU, 0U) ? 0x3CU : 0x3DU) : (u16(v) == 2U ? 0x3CU : 0x3DU));
    release_palettes();
    if (word(0x7CU) != 0x3CU) {
        palette(0x9BU, 3U);
        anim(0x53014U, 0x100U);
        return;
    }
    palette(0x3FAU, 3U);
    anim(0x53060U, 0x100U);
}

// P1 0x052554..0x052659, routine
void CampaignActor::f_052554() {
    const auto v = u32(word(0x80U));
    const auto v_2 = u32(word(0x82U));
    u32 d0_2{};
    u32 d1{};
    if (s16(v) > s16(v_2)) {
        const u32 a0 = f_052018(byte(0x8EU) != 0U ? 0x4E9DAU : 0x50770U);
        const auto d0 = u16(random(0x40U));
        const auto flag = byte(0x8EU) != 0U;
        const u32 a0_2 = f_051FD0(u16(r8((flag ? 0x4E8FCU : 0x4E99AU) + s16(d0)) & 0x7FU), flag ? 0x4E886U : 0x4E93CU);
        d0_2 = a0;
        d1 = a0_2;
    } else {
        const auto flag_2 = (u16(v_2) != 2U ? (!bit(0x8DU, 0U) ? 0U : 1U) : (u16(v) == 2U ? 0U : 1U)) != 0U;
        const auto flag_3 = byte(0x8EU) != 0U;
        const auto flag_4 = byte(0x8EU) != 0U;
        d0_2 = flag_2 ? (flag_3 ? 0x526C2U : 0x526B0U) : (flag_4 ? 0x526B8U : 0x526A9U);
        d1 = flag_2 ? (flag_3 ? 0x526DEU : 0x526D3U) : (flag_4 ? 0x526D9U : 0x526CEU);
    }
    f_05235A(d0_2, d1);
    f_0523CC();
    word(0x80U, word(0x80U) - 1U);
    if (word(0x7EU) != 0U) {
        w16(0x105BDEU, r16(0x105BDEU) - 1U);
        f_0521C6();
        return;
    }
    w16(0x105BDAU, r16(0x105BDAU) - 1U);
    f_0521C6();
}

// P1 0x05265A..0x052683, routine
void CampaignActor::f_05265A() {
    if ((byte(0x8CU) & 0xFU) == 0U) return;
    const auto a0 = u32(spawn(0x52E98U, 0U).a0);
    w16(a0 + 0x7EU, word(0x7EU));
    w8(a0 + 0x8CU, byte(0x8CU));
}

// P1 0x052744..0x052767, state
void CampaignActor::f_052744() {
    f_002790(u8(0x60U));
    f_085F4E(u16(0xFFF8U), u16(0xFFF8U), u16(0xFFF8U), u8(5U));
    word(0x7CU, 0xFU);
    set(0x52768U);
    f_052768();
}

// P1 0x052768..0x05284F, state
void CampaignActor::f_052768() {
    const auto v = u32(word(0x7CU));
    word(0x7CU, v - 1U);
    if (u16(v) >= 1U) return;
    byte(0x8EU) = u8(r8(0x100000U) != 0U ? 1U : 0U);
    u16 d0{};
    u32 a0{};
    u16 d1{};
    if (byte(0x8EU) != 0U) {
        d0 = u16(0xAU);
        a0 = 0x52684U;
        d1 = u16(0x400U);
    } else {
        d0 = u16(0xFU);
        a0 = 0x5269BU;
        d1 = u16(0x100U);
    }
    word(0x28U, d0);
    word(0x2CU, 6U);
    f_052028(d1, u16(0U), a0);
    if (!f_0032A8(u8(0U)).carry) {
        w16(0x105BDAU, 0U);
        if (!f_0032A8(u8(1U)).carry) {
            w16(0x105BDEU, 0U);
            f_0528B8();
            return;
        }
    } else {
        const auto a0_2 = u32(spawn(0x52906U, 0U).a0);
        w16(a0_2 + 0x7EU, 0U);
        w8(a0_2 + 0x8EU, byte(0x8EU));
        word(0x7EU, word(0x7EU) | 1U);
    }
    if (!f_0032A8(u8(1U)).carry) {
        w16(0x105BDEU, 0U);
    } else {
        const auto a0_3 = u32(spawn(0x52906U, 0U).a0);
        w16(a0_3 + 0x7EU, 1U);
        w8(a0_3 + 0x8EU, byte(0x8EU));
        word(0x7EU, word(0x7EU) | 2U);
    }
    byte(0x5EU) = 1U;
    set(0x52850U);
    f_052850();
}

// P1 0x052850..0x0528B7, state
void CampaignActor::f_052850() {
    if (word(0x80U) == word(0x7EU)) word(0x84U, 1U);
    if (byte(0x5EU) == 0U) {
        f_0528B8();
        return;
    }
    byte(0x5EU) = 0U;
    if (byte(0x5FU) != 0U) return;
    if ((word(0x7EU) & 1U) != 0U) {
        if ((r8(0x10651FU) & 0x30U) != 0U) byte(0x5FU) = 0xFFU;
    }
    if ((word(0x7EU) & 2U) == 0U || (r8(0x106525U) & 0x30U) == 0U) return;
    byte(0x5FU) = 0xFFU;
}

// P1 0x0528B8..0x0528E1, routine
void CampaignActor::f_0528B8() {
    f_05214A(u16(0x7066U), u8(0x22U), u8(0x16U));
    f_085F4E(u16(0U), u16(0U), u16(0U), u8(5U));
    word(0x7CU, 0xFU);
    set(0x528E2U);
    f_0528E2();
}

// P1 0x0528E2..0x052901, state
void CampaignActor::f_0528E2() {
    tick();
    const auto v = u32(word(0x7CU));
    word(0x7CU, v - 1U);
    if (u16(v) >= 1U) return;
    w8(lng(0xCU) + 0x5EU, 1U);
    leave();
}

// P1 0x052904..0x052905, state
void CampaignActor::f_052904() {
}

// P1 0x052906..0x052B1B, state
void CampaignActor::f_052906() {
    word(0x3CU, word(0x7EU) != 0U ? 0xB8U : 0x30U);
    word(0x40U, 0x190U);
    f_052074(u16(word(0x7EU) != 0U ? 0x7288U : 0x7068U), u8(0x11U), u8(0x14U));
    f_052188(u16(word(0x7EU) != 0U ? 0x72B3U : 0x7093U), u8(0xFU));
    const auto flag = word(0x7EU) != 0U;
    word(0x28U, flag ? 0x1BU : 0xAU);
    word(0x2CU, 9U);
    f_052028(u16(0x541U), u16(0U), flag ? 0x5271AU : 0x52714U);
    u16 d0{};
    u8 d1{};
    u8 d2{};
    if (word(0x7EU) != 0U) {
        d0 = r16(0x105BDEU);
        d1 = r8(0x105BE0U);
        d2 = r8(0x105BE1U);
    } else {
        d0 = r16(0x105BDAU);
        d1 = r8(0x105BDCU);
        d2 = r8(0x105BDDU);
    }
    word(0x80U, d0);
    word(0x84U, d0);
    if (d1 != 0U) {
        byte(0x8DU) |= 1U;
        word(0x82U, word(0x82U) + 1U);
    }
    if (d2 != 0U) {
        byte(0x8DU) |= 2U;
        word(0x82U, word(0x82U) + 1U);
    }
    if (word(0x80U) == 0U) {
        f_052224();
    } else {
        f_0521F2();
    }
    if (word(0x80U) != 0U) {
        u8 d0_2{};
        if (!f_0032A8(u8(0U)).carry) {
            d0_2 = u8(0U);
        } else {
            const auto carry = f_0032A8(u8(1U)).carry;
            d0_2 = u8(!carry ? 0U : 0xFFU);
        }
        if (d0_2 != 0U) {
            byte(0x8DU) |= 0x80U;
            const auto v = u32(r16(0x105BDAU));
            const auto v_2 = u32(r16(0x105BDEU));
            if (u16(v) != u16(v_2)) {
                if (s16(v) > s16(v_2)) byte(0x8DU) |= 0x10U;
                if (word(0x7EU) != 0U) byte(0x8DU) = u8(byte(0x8DU) ^ 0x10U);
            } else {
                byte(0x8DU) |= 0x20U;
            }
        } else {
            if (sword(0x80U) >= 0xA) {
                byte(0x8DU) |= 0x10U;
                byte(0x8DU) |= 0x80U;
            }
        }
    } else {
        byte(0x8DU) |= 0x40U;
        byte(0x8DU) |= 0x80U;
    }
    const u8 d0_3 = f_08FBB8(u8(word(0x7EU)));
    if (d0_3 == 0U) {
        if (f_08FBB8(u8(1U - word(0x7EU))) != 0U) byte(0x8DU) |= 8U;
    } else {
        byte(0x8DU) |= 4U;
        byte(0x8DU) |= 8U;
        byte(0x8CU) = d0_3;
    }
    lng(0x6CU, u32(spawn(0x52904U, 0U).a0));
    palette(0x381U, 3U);
    anim(0x52F7CU, 0x100U);
    f_05223A();
    f_05248C();
    byte(0x5EU) = 0U;
    set(0x52B1CU);
    f_052B1C();
}

// P1 0x052B1C..0x052BB5, state
void CampaignActor::f_052B1C() {
    const auto v = u32(r8(lng(0xCU) + 0x5FU));
    byte(0x5FU) = u8(v);
    if (u8(v) != 0U) word(0x7CU, 1U);
    word(0x7CU, word(0x7CU) - 1U);
    const auto v_2 = u32(byte(0x5EU));
    if (u8(v_2) != 0U) {
        if (u8(v_2) != 0xFFU) {
            if (sword(0x7CU) <= 0) f_05248C();
        } else {
            byte(0x5EU) = 1U;
            f_052554();
            if (sword(0x80U) < sword(0x82U)) {
                f_052270();
                f_0522D4();
                f_0522D4();
            }
            f_0522D4();
            f_0522A4();
        }
    }
    if (sword(0x7CU) <= 0) {
        word(0x7CU, 0U);
        if (u16(r16(0x105BDAU) | r16(0x105BDEU)) == 0U) {
            if (word(0x84U) != 0U) f_05229E();
            set(0x52BB6U);
        }
    }
    const auto a0 = lng(0xCU);
    w8(a0 + 0x5EU, r8(a0 + 0x5EU) + 1U);
    tick();
}

// P1 0x052BB6..0x052BDD, state
void CampaignActor::f_052BB6() {
    f_052224();
    if (bit(0x8DU, 2U)) {
        f_05265A();
        sound(0x1083U);
    }
    word(0x7CU, 0x49U);
    set(0x52BDEU);
    f_052BDE();
}

// P1 0x052BDE..0x052C35, state
void CampaignActor::f_052BDE() {
    const auto v = u32(r8(lng(0xCU) + 0x5FU));
    byte(0x5FU) = u8(v);
    if (u8(v) != 0U) word(0x7CU, 1U);
    word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) <= 0) {
        if (bit(0x8DU, 2U)) {
            f_052326();
            f_0522A4();
            sound(0x10D8U);
        }
        set(0x52C36U);
    }
    if (!bit(0x8DU, 3U)) set(0x52C36U);
    const auto a0 = lng(0xCU);
    w8(a0 + 0x5EU, r8(a0 + 0x5EU) + 1U);
    tick();
}

// P1 0x052C36..0x052C99, state
void CampaignActor::f_052C36() {
    lng(0x78U, !bit(0x8DU, 4U) ? (!bit(0x8DU, 5U) ? (!bit(0x8DU, 6U) ? 0U : 0x52702U) : 0x526F3U) : 0x526EBU);
    word(0x7CU, 0x5AU);
    word(0x28U, word(0x7EU) != 0U ? 0x15U : 4U);
    word(0x2CU, 0x11U);
    set(0x52C9AU);
    f_052C9A();
}

// P1 0x052C9A..0x052D67, state
void CampaignActor::f_052C9A() {
    const auto d0 = lng(0x78U);
    if (d0 != 0U) {
        if ((r16(0x10000EU) & 7U) == 0U) f_052028(u16(0x541U), u16(0U), (r16(0x10000EU) & 8U) != 0U ? 0x526E3U : d0);
    }
    const auto v = u32(r8(lng(0xCU) + 0x5FU));
    byte(0x5FU) = u8(v);
    if (u8(v) != 0U) word(0x7CU, 1U);
    word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) <= 0) {
        if (bit(0x8DU, 4U)) {
            lng(0x70U, lng(0x70U) + 0x100000U);
            sound(0x10D8U);
            f_0522A4();
            lng(0x74U, 0x100000U);
            f_0CBA62(u8(word(0x7EU) != 0U ? 2U : 1U), a + 0x74U);
        }
        const auto d0_2 = lng(0x78U);
        if (d0_2 != 0U) f_052028(u16(0x541U), u16(0U), d0_2);
        set(0x52D68U);
    }
    if (!bit(0x8DU, 7U)) set(0x52D68U);
    const auto a0 = lng(0xCU);
    w8(a0 + 0x5EU, r8(a0 + 0x5EU) + 1U);
    tick();
}

// P1 0x052D68..0x052D73, state
void CampaignActor::f_052D68() {
    word(0x7CU, 0x3CU);
    set(0x52D74U);
    f_052D74();
}

// P1 0x052D74..0x052D8B, state
void CampaignActor::f_052D74() {
    word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) <= 0) set(0x52D8CU);
    const auto a0 = lng(0xCU);
    w8(a0 + 0x5EU, r8(a0 + 0x5EU) + 1U);
    tick();
}

// P1 0x052D8C..0x052D91, state
void CampaignActor::f_052D8C() {
    leave();
}

// P1 0x052DA4..0x052E51, state
void CampaignActor::f_052DA4() {
    refresh();
    const auto v = word(0x80U);
    const auto v_2 = u16((s16(v) <= 0xE ? v : 0xEU) << 3);
    const auto flag = word(0x7EU) != 0U;
    const u16 d1 = flag ? u16(0x125U - v_2) : u16(v_2 + 0x1CU);
    word(0x28U, word(0x28U) + (d1 - word(0x3CU)));
    word(0x2CU, word(0x2CU) + (0x11CU - word(0x40U)));
    const auto d0 = u8(heading(u16((flag ? 0xE8U : 0x60U) - d1), 0x7CU));
    const auto v_3 = u16(d0 + d0);
    const auto v_4 = r16(s16(v_3) + 0x2E0086U);
    lng(0x30U, u32(s16(r16(s16(v_3) + 0x2E0106U)) * 0x1000));
    lng(0x34U, u32(s16(v_4) * 0x1000));
    refresh();
    palette(0x2A2U, 3U);
    anim(0x530D8U, 0x100U);
    set(0x52E52U);
    f_052E52();
}

// P1 0x052E52..0x052E7B, state
void CampaignActor::f_052E52() {
    if (r8(lng(0xCU) + 0x5FU) != 0U) {
        f_052E7C();
        return;
    }
    advance();
    tick();
    if (sword(0x40U) < 0x198) return;
    set(0x52E7CU);
}

// P1 0x052E7C..0x052E95, state
void CampaignActor::f_052E7C() {
    sound(0x10D6U);
    w8(lng(0xCU) + 0x5EU, 0xFFU);
    leave();
}

// P1 0x052E98..0x052F09, state
void CampaignActor::f_052E98() {
    word(0x3CU, word(0x7EU) != 0U ? 0xB8U : 0x30U);
    word(0x40U, 0x174U);
    const auto v = u16(byte(0x8CU) & 0xFU);
    palette(r16(s16(v + v) + 0x52F70U), 3U);
    palette(0x200U, 0U);
    byte(0x12U) = byte(0x17U);
    const auto v_2 = u16(byte(0x8CU) & 0xFU);
    const auto v_3 = u16(v_2 + v_2);
    anim(r32(s16(v_3 + v_3) + 0x52F58U), 0x100U);
    set(0x52F0AU);
    f_052F0A();
}

// P1 0x052F0A..0x052F25, state
void CampaignActor::f_052F0A() {
    tick();
    if (s16(r16(lng(0xCU) + 0x7CU)) > 0xB) return;
    set(0x52F26U);
}

// P1 0x052F26..0x052F2B, state
void CampaignActor::f_052F26() {
    set(0x52F2CU);
    f_052F2C();
}

// P1 0x052F2C..0x052F43, state
void CampaignActor::f_052F2C() {
    tick();
    const auto v = u32(byte(0x1CU));
    byte(0x1CU) = u8(v - 0x18U);
    if (u8(v) >= 0x18U) return;
    leave();
}

// P1 0x052F44..0x052F55, state
void CampaignActor::f_052F44() {
    mission_complete();
    f_08FB18();
    leave();
}

// P1 0x054528..0x05454B, state
void CampaignActor::f_054528() {
    snap_to_floor();
    f_09B664(r32(s16((word(0x6CU) & 3U) << 2) + 0x544DCU));
    leave();
}

// P1 0x08FC86..0x08FCB9, routine
auto CampaignActor::f_08FC86() -> R08FC86 {
    u16 d0{};
    u8 d1{};
    if (r8(0x10FDB6U) == 0U) {
        d0 = u16(0U);
        d1 = u8(0U);
    } else {
        d0 = u16(r8(0x10651EU));
        d1 = r8(0x10651FU);
    }
    const auto zero = r8(0x10FDB7U) == 0U;
    return {zero ? d0 : u16((d0 & 0xFF00U) | u8(d0 | r8(0x106524U))), zero ? d1 : u8(d1 | r8(0x106525U))};
}

// P1 0x08FCBA..0x08FCED, routine
u8 CampaignActor::f_08FCBA() {
    u8 d1{};
    if (r8(0x10FDB6U) != 2U) {
        d1 = u8(0U);
    } else {
        d1 = r8(0x10651FU);
    }
    return r8(0x10FDB7U) != 2U ? d1 : u8(d1 | r8(0x106525U));
}

// P1 0x09F3C0..0x09F3D5, state
void CampaignActor::f_09F3C0() {
    if (!f_0D7A80(u16(0x2CU))) return;
    set(0x9F3D6U);
}

// P1 0x09F3D6..0x09F46B, state
void CampaignActor::f_09F3D6() {
    sound(0x10EDU);
    refresh();
    f_0A1166();
    f_0A1222();
    const auto got = spawn(0xA022EU, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) w32(a0 + 0x6CU, lng(0x6CU));
    const auto got_2 = spawn(0xA0238U, 0x1DU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (carry_2) w32(a0_2 + 0x6CU, lng(0x6CU));
    const auto got_3 = spawn(0xA0320U, 0x1DU);
    const auto a0_3 = u32(got_3.a0);
    const auto carry_3 = got_3.made;
    if (carry_3) w32(a0_3 + 0x6CU, lng(0x6CU));
    const auto got_4 = spawn(0xA032AU, 0x1DU);
    const auto a0_4 = u32(got_4.a0);
    const auto carry_4 = got_4.made;
    if (!carry_4) {
        set(0x9F46CU);
        f_09F46C();
        return;
    }
    w32(a0_4 + 0x6CU, lng(0x6CU));
    set(0x9F46CU);
    f_09F46C();
}

// P1 0x09F46C..0x09F4B3, state
void CampaignActor::f_09F46C() {
    if (sword(0x80U) <= 0x90) {
        lng(0x80U, 0x900000U);
        lng(0x88U, 0U);
        w32(0x10E762U, 0U);
        byte(0x14U) &= 0xBFU;
        const auto got = spawn(0xA0040U, 0x1DU);
        const auto a0 = u32(got.a0);
        const auto carry = got.made;
        if (carry) w32(a0 + 0x6CU, lng(0x6CU));
        set(0x9F4B4U);
    }
    const auto v = u16(word(0x80U) - 0x90U);
    u16 d0{};
    if (s16(v) >= 0) {
        d0 = u16(divu(v * 0xCU, 0x80U) + 4U);
    } else {
        d0 = u16(4U);
    }
    f_000D5E(d0);
    f_09FCE4();
}

// P1 0x09F4B4..0x09F4C1, state
void CampaignActor::f_09F4B4() {
    f_0A0F9C();
    const u32 d0 = f_09F98A();
    set(0x9F4C2U);
    f_09F4C2(d0);
}

// P1 0x09F4C2..0x09F4D7, state
void CampaignActor::f_09F4C2(u32 d0) {
    f_09F9B0(d0);
    const auto v = word(0x94U);
    word(0x94U, v - 1U);
    if (s16(v - 1U) >= 0) {
        f_09FCE4();
        return;
    }
    set(0x9F4D8U);
    f_09FCE4();
}

// P1 0x09F4D8..0x09F4E5, state
void CampaignActor::f_09F4D8() {
    f_0A0FB6();
    f_09F98A();
    set(0x9F4E6U);
    f_09F4E6();
}

// P1 0x09F4E6..0x09F4ED, state
void CampaignActor::f_09F4E6() {
    f_09FA58();
    f_09FCE4();
}

// P1 0x09F4EE..0x09F4F7, state
void CampaignActor::f_09F4EE() {
    const u32 d0 = f_09F5F4();
    set(0x9F4F8U);
    f_09F4F8(d0);
}

// P1 0x09F4F8..0x09F511, state
void CampaignActor::f_09F4F8(u32 d0) {
    f_09F9D4(d0);
    f_09F8D0();
    if (!f_09F8AE()) {
        f_09FD06();
        return;
    }
    set(0x9F512U);
    f_09FD06();
}

// P1 0x09F512..0x09F521, state
void CampaignActor::f_09F512() {
    f_09F658();
    word(0x94U, 0x14U);
    set(0x9F522U);
    f_09F522();
}

// P1 0x09F522..0x09F533, state
void CampaignActor::f_09F522() {
    const auto v = u32(word(0x94U));
    word(0x94U, v - 1U);
    if (u16(v) >= 1U) {
        f_09FD06();
        return;
    }
    set(0x9F534U);
    f_09FD06();
}

// P1 0x09F534..0x09F561, state
void CampaignActor::f_09F534() {
    const auto a0 = u32(emitter(0xA2B1CU));
    w16(a0 + 0x64U, 0x1001U);
    w16(a0 + 0x1EU, 0x1001U);
    word(0x94U, 0x28U);
    w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) | 0x80U);
    set(0x9F562U);
    f_09F562();
}

// P1 0x09F562..0x09F573, state
void CampaignActor::f_09F562() {
    const auto v = u32(word(0x94U));
    word(0x94U, v - 1U);
    if (u16(v) >= 1U) {
        f_09FD06();
        return;
    }
    set(0x9F574U);
    f_09FD06();
}

// P1 0x09F574..0x09F58D, state
void CampaignActor::f_09F574() {
    word(0x94U, 3U);
    f_0D3650(word(0x94U), u8(1U));
    set(0x9F58EU);
    f_09F58E();
}

// P1 0x09F58E..0x09F59F, state
void CampaignActor::f_09F58E() {
    const auto v = u32(word(0x94U));
    word(0x94U, v - 1U);
    if (u16(v) >= 1U) {
        f_09FD06();
        return;
    }
    set(0x9F5A0U);
    f_09FD06();
}

// P1 0x09F5B6..0x09F5CB, state
void CampaignActor::f_09F5B6() {
    refresh();
    const auto v = word(0x94U);
    word(0x94U, v - 1U);
    if (s16(v - 1U) >= 0) return;
    set(0x9F5CCU);
}

// P1 0x09F5CC..0x09F5DD, state
void CampaignActor::f_09F5CC() {
    f_08FB18();
    word(0x94U, 0x78U);
    set(0x9F5DEU);
    f_09F5DE();
}

// P1 0x09F5DE..0x09F5F3, state
void CampaignActor::f_09F5DE() {
    refresh();
    const auto v = word(0x94U);
    word(0x94U, v - 1U);
    if (s16(v - 1U) >= 0) return;
    leave_with_children();
}

// P1 0x09F5F4..0x09F651, routine
u32 CampaignActor::f_09F5F4() {
    sound(0x1032U);
    const auto got = spawn(0x9F652U, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) w32(a0 + 0x6CU, lng(0x6CU));
    const auto got_2 = spawn(0x9FF44U, 0x1DU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (carry_2) w32(a0_2 + 0x6CU, lng(0x6CU));
    f_0A145E();
    f_09F98A();
    f_09FF3C();
    mission_complete();
    return f_0A111A();
}

// P1 0x09F652..0x09F657, state
void CampaignActor::f_09F652() {
    f_078160();
}

// P1 0x09F658..0x09F74D, routine
void CampaignActor::f_09F658() {
    sound(0x1028U);
    word(0x80U, 0x38U);
    lng(0x84U, 0U);
    lng(0x88U, 0U);
    w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) | 0x40U);
    f_09B13C();
    const auto got = spawn(0x9F74EU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) w32(a0 + 0x6CU, lng(0x6CU));
    const auto got_2 = spawn(0xA08A2U, 0x2CU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    bool carry_3{};
    if (!carry_2) {
        carry_3 = carry_2;
    } else {
        inherit(a0_2, 0U, 8U);
        carry_3 = true;
    }
    if (carry_3) w32(a0_2 + 0x6CU, lng(0x6CU));
    const auto got_3 = spawn(0xA08A2U, 0x2CU);
    const auto a0_3 = u32(got_3.a0);
    const auto carry_4 = got_3.made;
    bool carry_5{};
    if (!carry_4) {
        carry_5 = carry_4;
    } else {
        inherit(a0_3, 0x40U, 8U);
        carry_5 = true;
    }
    if (carry_5) w32(a0_3 + 0x6CU, lng(0x6CU));
    const auto got_4 = spawn(0xA08A2U, 0x2CU);
    const auto a0_4 = u32(got_4.a0);
    const auto carry_6 = got_4.made;
    bool carry_7{};
    if (!carry_6) {
        carry_7 = carry_6;
    } else {
        inherit(a0_4, 0xFFC0U, 8U);
        carry_7 = true;
    }
    if (carry_7) w32(a0_4 + 0x6CU, lng(0x6CU));
    f_0A1474();
    f_090670();
}

// P1 0x09F74E..0x09F75D, state
void CampaignActor::f_09F74E() {
    f_003076(u16(0U), u16(0U));
    set(0x9F75EU);
    f_09F75E();
}

// P1 0x09F75E..0x09F7CB, state
void CampaignActor::f_09F75E() {
    if ((r8(lng(0x6CU) + 0x98U) & 0x80U) != 0U) {
        leave();
        return;
    }
    refresh();
    const auto v = u32(byte(0x7CU));
    byte(0x7CU) = u8(v - 0x40U);
    if (u8(v) >= 0x40U) return;
    const auto d0 = u16(random(0x40U));
    const auto d0_2 = u16(random(0xA0U));
    const auto got = spawn(0xA08DEU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) w32(a0 + 0x6CU, lng(0x6CU));
    place(a0, u16(d0_2 - 0x50U), u16(d0 + 0x28U));
}

// P1 0x09F82A..0x09F853, routine
void CampaignActor::f_09F82A() {
    u32 a2 = 0xA2BC8U;
    while (ok) {
        if (r16(a2) == 0xFFFFU) break;
        const auto a0 = u32(emitter(r32(a2)));
        w16(a0 + 0x64U, 0x1001U);
        w16(a0 + 0x1EU, 0x1001U);
        a2 = a2 + 4U;
    }
}

// P1 0x09F8AE..0x09F8CF, routine
bool CampaignActor::f_09F8AE() {
    const u16 d0 = f_0A0E3C(u16(0x38U - word(0x80U)), u16(0x100U), u16(0x300U), u16(0x80U));
    const u32 d0_2 = u32(s16(d0)) << 8;
    lng(0x88U, d0_2);
    return d0_2 == 0U;
}

// P1 0x09F8D0..0x09F8F1, routine
void CampaignActor::f_09F8D0() {
    lng(0x84U, u32(s16(f_0A0E3C(u16(0xA0U - word(0x3CU)), u16(0x80U), u16(0x200U), u16(0x40U)))) << 8);
}

// P1 0x09F8F2..0x09F8FD, routine
void CampaignActor::f_09F8F2() {
    byte(0x12U) = 0x5EU;
    byte(0x15U) = byte(0x12U);
    byte(0x5AU) = 0U;
}

// P1 0x09F8FE..0x09F975, routine
void CampaignActor::f_09F8FE() {
    const auto v = u16(word(0x76U) + (word(0x70U) - word(0x4EU)));
    word(0x76U, v);
    if (v >= 0x64U) {
        word(0x76U, word(0x76U) - 0x64U);
        f_0A1130(u16(0U));
    }
    const auto v_2 = word(0x4EU);
    if (s16(v_2) <= sword(0x8EU)) word(0x8EU, v_2);
    const auto v_3 = u16(v_2 - word(0x8EU));
    word(0x8EU, 0U);
    word(0x4EU, v_3);
    if (u16(word(0x70U) ^ v_3) != 0U) byte(0x5AU) = u8(byte(0x5AU) | 6U);
    word(0x70U, v_3);
    if (bit(0x14U, 6U)) byte(0x5AU) = 0U;
    f_002E2C(u16(0x26U), u16(0x164U));
    const auto v_4 = u32(byte(0x5AU));
    if (u8(v_4) == 0U) return;
    byte(0x5AU) = u8(v_4 - 1U);
}

// P1 0x09F976..0x09F97F, routine
void CampaignActor::f_09F976() {
    byte(0x9BU) = 0U;
    word(0x90U, 0U);
}

// P1 0x09F980..0x09F989, routine
void CampaignActor::f_09F980() {
    byte(0x9BU) = 0U;
    word(0x92U, 0U);
}

// P1 0x09F98A..0x09F9AF, routine
u32 CampaignActor::f_09F98A() {
    lng(0x7CU, lng(0x7CU) + (u32(sword(0x90U)) << 8));
    word(0x90U, 0U);
    const u32 d0 = u32(sword(0x92U)) << 8;
    lng(0x80U, lng(0x80U) + d0);
    word(0x92U, 0U);
    byte(0x9BU) = 0U;
    return d0;
}

// P1 0x09F9B0..0x09F9C1, routine
void CampaignActor::f_09F9B0(u32 d0) {
    word(0x92U, f_09F9E6((d0 & 0xFFFF0000U) | 3U, u16(3U)));
}

// P1 0x09F9C2..0x09F9D3, routine
void CampaignActor::f_09F9C2(u32 d0) {
    word(0x92U, f_09F9E6((d0 & 0xFFFF0000U) | 0x10U, u16(1U)));
}

// P1 0x09F9D4..0x09F9E5, routine
void CampaignActor::f_09F9D4(u32 d0) {
    word(0x90U, f_09F9E6((d0 & 0xFFFF0000U) | 0x40U, u16(1U)));
}

// P1 0x09F9E6..0x09FA07, routine
u16 CampaignActor::f_09F9E6(u32 d0, u16 d1) {
    const auto v = u8(byte(0x9BU) + d0);
    const auto d2 = u16(v);
    byte(0x9BU) = v;
    const auto v_2 = r16(s16(d2 + d2) + 0x2E0086U);
    return d1 == 0U ? v_2 : u16(shl((d0 & 0xFFFF0000U) | v_2, d1 & 0x3FU));
}

// P1 0x09FA08..0x09FA31, routine
void CampaignActor::f_09FA08() {
    const u16 d0 = f_0A0E3C(u16(0x98U - word(0x80U)), u16(0x80U), u16(0x400U), u16(0xC0U));
    const u32 d0_2 = u32(s16(d0)) << 8;
    lng(0x88U, d0_2);
    if (d0_2 != 0U) return;
    f_09F9C2(d0_2);
}

// P1 0x09FA32..0x09FA35, routine
void CampaignActor::f_09FA32() {
    f_09F98A();
}

// P1 0x09FA36..0x09FA57, routine
bool CampaignActor::f_09FA36() {
    const u16 d0 = f_0A0E3C(u16(0x90U - word(0x80U)), u16(0x80U), u16(0x400U), u16(0xC0U));
    const u32 d0_2 = u32(s16(d0)) << 8;
    lng(0x88U, d0_2);
    return d0_2 == 0U;
}

// P1 0x09FA58..0x09FA75, routine
void CampaignActor::f_09FA58() {
    const auto d0 = u16(byte(0x9AU));
    const auto v = u16(d0 + d0);
    const auto v_2 = u16(v + v);
    const auto d0_2 = u32(v_2);
    switch (r32(r32(byte(0x99U) + 0xA2836U) + s16(v_2))) {
    case 0x9FAAAU: {
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) | 1U);
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) & 0xFDU);
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) & 0xFBU);
        word(0x94U, 0x1EU);
        byte(0x9DU) = 0U;
        f_0A145E();
        f_09FA76();
        sound(0x10EBU);
        return;
    }
    case 0x9FAE6U: {
        f_09FA08();
        const auto v_3 = u32(word(0x94U));
        word(0x94U, v_3 - 1U);
        if (u16(v_3) >= 1U) return;
        const u16 d0_3 = f_0A1100();
        word(0x94U, u16(difficulty(r32(s16(d0_3) + 0xA2A52U))));
        const u16 d0_4 = f_0A1100();
        word(0x96U, u16(difficulty(r32(s16(d0_4) + 0xA2A4AU))));
        f_09FA76();
        return;
    }
    case 0x9FB28U: {
        f_09FA08();
        f_0A1052();
        const auto v_4 = u32(word(0x94U));
        word(0x94U, v_4 - 1U);
        if (u16(v_4) >= 1U) return;
        lng(0x84U, 0U);
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) & 0xFEU);
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) | 2U);
        word(0x94U, 0x1EU);
        stop_sound(0x10EBU);
        sound(0x10ECU);
        f_09FA76();
        return;
    }
    case 0x9FB70U: {
        f_09FA08();
        const auto v_5 = u32(word(0x94U));
        word(0x94U, v_5 - 1U);
        if (u16(v_5) >= 1U) return;
        const u16 d0_5 = f_0A1100();
        word(0x94U, u16(difficulty(r32(s16(d0_5) + 0xA2A5AU))));
        const u16 d0_6 = f_0A1100();
        word(0x96U, u16(difficulty(r32(s16(d0_6) + 0xA2A62U))));
        f_09FA76();
        return;
    }
    case 0x9FBB2U: {
        f_09FA08();
        f_0A1052();
        if (sword(0x94U) >= 0) {
            word(0x94U, word(0x94U) - 1U);
            return;
        }
        lng(0x84U, 0U);
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) & 0xFDU);
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) | 4U);
        f_09FA32();
        stop_sound(0x10ECU);
        f_09FA76();
        return;
    }
    case 0x9FBF6U: {
        if (!f_09FA36()) return;
        byte(0x9CU) = 0U;
        f_09FA76();
        return;
    }
    case 0x9FC08U: {
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) & 0xF7U);
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) & 0xEFU);
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) & 0xDFU);
        f_0A145E();
        f_09FA76();
        return;
    }
    case 0x9FC30U: {
        if (!f_0A0FF8()) return;
        word(0x94U, 0U);
        f_09FA76();
        return;
    }
    case 0x9FC44U: {
        const auto v_6 = word(0x94U);
        word(0x94U, v_6 - 1U);
        if (s16(v_6 - 1U) >= 0) return;
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) | 8U);
        f_09FA76();
        return;
    }
    case 0x9FC5CU: {
        f_09F9B0(d0_2);
        if ((r8(lng(0x6CU) + 0x98U) & 0x10U) == 0U) return;
        f_09F98A();
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) & 0xF7U);
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) & 0xEFU);
        f_09FA76();
        return;
    }
    case 0x9FC8CU: {
        if (!f_09FA36()) return;
        f_09FA76();
        return;
    }
    case 0x9FC9AU: {
        f_09F9B0(d0_2);
        if ((r8(lng(0x6CU) + 0x98U) & 0x20U) == 0U) return;
        f_09F98A();
        w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) & 0xDFU);
        f_09FA76();
        return;
    }
    default: fail();
    }
}

// P1 0x09FA76..0x09FAA9, routine
void CampaignActor::f_09FA76() {
    const auto a0 = r32(byte(0x99U) + 0xA2836U);
    const auto d0 = byte(0x9AU);
    const auto d0_2 = u16(u8(d0 + 1U));
    byte(0x9AU) = u8(d0 + 1U);
    const auto v = u16(d0_2 + d0_2);
    if (r32(a0 + s16(v + v)) != 0xFFFFFFFFU) return;
    set(0x9F4B4U);
}

// P1 0x09FCE4..0x09FD05, routine
void CampaignActor::f_09FCE4() {
    if (hurt()) byte(0x58U) = 0U;
    if (sword(0x4EU) > 0) {
        f_09FD06();
        return;
    }
    byte(0x14U) |= 0x80U;
    set(0x9F4EEU);
    f_09FD06();
}

// P1 0x09FD06..0x09FE43, routine
void CampaignActor::f_09FD06() {
    lng(0x7CU, lng(0x7CU) + lng(0x84U));
    lng(0x80U, lng(0x80U) + lng(0x88U));
    const auto d1 = u16(byte(0x9CU));
    const auto v = u16(0xE10U - d1);
    if (s16(v) < sword(0x7CU)) {
        word(0x7CU, v);
        byte(0x9DU) = 1U;
    }
    const auto v_2 = u16(0xD60U + d1);
    if (s16(v_2) > sword(0x7CU)) {
        word(0x7CU, v_2);
        byte(0x9DU) = 2U;
    }
    if (sword(0x7CU) <= 0xD78 && byte(0x9DU) == 1U) byte(0x9DU) = 0U;
    if (sword(0x7CU) >= 0xDF8 && byte(0x9DU) == 2U) byte(0x9DU) = 0U;
    w32(0x10E750U, lng(0x7CU) + (u32(sword(0x90U)) << 8) - r32(0x10C538U));
    w32(0x10E754U, lng(0x80U) + (u32(sword(0x92U)) << 8) - r32(0x10C53CU));
    f_09F8FE();
    auto d1_2 = u16(word(0x74U) ^ word(0x72U));
    auto d0 = u16(0U);
    while (ok) {
        if (d1_2 == 0U) break;
        u16 d0_2{};
        u16 d1_3{};
        if ((d1_2 & 1U) == 0U) {
            d0_2 = d0;
            d1_3 = d1_2;
        } else {
            f_09FE44(d0);
            d0_2 = d0;
            d1_3 = d1_2;
        }
        d1_2 = u16(d1_3 >> 1);
        d0 = u16(d0_2 + 1U);
    }
    if (bit(0x7AU, 0U) && !bit(0x7AU, 2U)) {
        byte(0x7AU) |= 4U;
        f_0A1322(u8(9U));
        f_0A1322(u8(0xBU));
    }
    if (bit(0x7AU, 1U) && !bit(0x7AU, 3U)) {
        byte(0x7AU) |= 8U;
        f_0A1322(u8(0xAU));
        f_0A1322(u8(0xCU));
    }
    word(0x74U, word(0x72U));
    refresh();
}

// P1 0x09FE44..0x09FEE9, routine
void CampaignActor::f_09FE44(u16 d0) {
    f_0A13CC(d0);
    sound(0x1023U);
    if (d0 == 0U) {
        const auto got = spawn(0x9FFAAU, 0x1DU);
        const auto a0 = u32(got.a0);
        const auto carry = got.made;
        if (carry) w32(a0 + 0x6CU, lng(0x6CU));
        w8(a0 + 0x13U, r8(a0 + 0x13U) & 0xFEU);
    }
    if (d0 == 0xAU) {
        const auto got_2 = spawn(0x9FFAAU, 0x1DU);
        const auto a0_2 = u32(got_2.a0);
        const auto carry_2 = got_2.made;
        if (carry_2) w32(a0_2 + 0x6CU, lng(0x6CU));
        w8(a0_2 + 0x13U, r8(a0_2 + 0x13U) | 1U);
    }
    u32 a1 = 0xA2A21U;
    while (ok) {
        if (r8(a1) == 0xFFU) break;
        if (u8(d0) == r8(a1)) {
            f_09FEEA();
            return;
        }
        a1 = a1 + 1U;
    }
    u32 a1_2 = 0xA2A26U;
    while (ok) {
        if (r8(a1_2) == 0xFFU) break;
        if (u8(d0) == r8(a1_2)) {
            f_09FEFC();
            return;
        }
        a1_2 = a1_2 + 1U;
    }
    f_0A12BA(u16(d0 + 0xAU));
}

// P1 0x09FEEA..0x09FEFB, routine
void CampaignActor::f_09FEEA() {
    const u32 d0 = f_0A12BA(u16(8U));
    f_09FF0E(d0, 0xA2A21U);
}

// P1 0x09FEFC..0x09FF0D, routine
void CampaignActor::f_09FEFC() {
    const u32 d0 = f_0A12BA(u16(9U));
    f_09FF0E(d0, 0xA2A26U);
}

// P1 0x09FF0E..0x09FF3B, routine
void CampaignActor::f_09FF0E(u32 d0, u32 a0) {
    const auto v = word(0x72U);
    auto d1 = r8(a0);
    u32 a0_2 = a0 + 1U;
    while (ok) {
        if (d1 == 0xFFU) break;
        if ((shr((d0 & 0xFFFF0000U) | v, d1 & 0x1FU) & 1U) != 0U) f_0A12BA(u16(d1 + 0xAU));
        d1 = r8(a0_2);
        a0_2 = a0_2 + 1U;
    }
}

// P1 0x09FF3C..0x09FF43, routine
void CampaignActor::f_09FF3C() {
    f_09FEEA();
    f_09FEFC();
}

// P1 0x09FF44..0x09FF65, state
void CampaignActor::f_09FF44() {
    f_003076(u16(0U), u16(0U));
    w16(u32(emitter(0xA2AA6U)) + 0x1EU, 0xE0EDU);
    set(0x9FF66U);
    f_09FF66();
}

// P1 0x09FF66..0x09FFA9, state
void CampaignActor::f_09FF66() {
    if ((r8(lng(0x6CU) + 0x98U) & 0x40U) != 0U) {
        leave_with_children();
        return;
    }
    refresh();
    if (u16(u32(random(0x3CU))) != 0U) return;
    w16(u32(emitter(0xA2AF8U)) + 0x1EU, 0x1001U);
    f_09B13C();
}

// P1 0x09FFAA..0x09FFF1, state
void CampaignActor::f_09FFAA() {
    f_003076(u16(bit(0x13U, 0U) ? 0x58U : u32(u16(0U - 0x58U))), u16(0x30U));
    anim(0xA1FB0U, 0x100U);
    word(0x64U, 0xFFF1U);
    word(0x1EU, 0xFFF1U);
    byte(0x13U) |= 4U;
    word(0x7CU, 0x14U);
    set(0x9FFF2U);
    f_09FFF2();
}

// P1 0x09FFF2..0x0A003F, state
void CampaignActor::f_09FFF2() {
    if ((r8(lng(0x6CU) + 0x98U) & 0x40U) != 0U) {
        leave();
        return;
    }
    const auto v = u32(word(0x7CU));
    word(0x7CU, v - 1U);
    if (u16(v) < 1U) {
        word(0x7CU, 0x14U);
        const auto a0 = u32(emitter(0xA2B0AU));
        w16(a0 + 0x64U, 1U);
        w16(a0 + 0x1EU, 1U);
        w8(a0 + 0x13U, r8(a0 + 0x13U) & 0xFBU);
    }
    refresh();
    tick();
}

// P1 0x0A0040..0x0A005D, state
void CampaignActor::f_0A0040() {
    f_003076(u16(0U), u16(0x78U));
    word(0x64U, 0U);
    word(0x1EU, 0U);
    f_0A14C2();
    f_0A005E();
}

// P1 0x0A005E..0x0A0073, state
void CampaignActor::f_0A005E() {
    anim(0xA22DAU, 0x100U);
    set(0xA0074U);
    f_0A0074();
}

// P1 0x0A0074..0x0A0091, state
void CampaignActor::f_0A0074() {
    refresh();
    if ((r8(lng(0x6CU) + 0x98U) & 8U) == 0U) {
        f_0A0218();
        return;
    }
    set(0xA0092U);
    f_0A0218();
}

// P1 0x0A0092..0x0A0121, state
void CampaignActor::f_0A0092() {
    anim(0xA2242U, 0x100U);
    word(0x7CU, 0x1EU);
    const u16 d0 = f_0A1100();
    byte(0x7EU) = u8(difficulty(r32(s16(d0) + 0xA2A7AU)));
    const u8 d0_2 = f_0A0F6E();
    const auto v = u8(byte(0x7EU) - d0_2);
    byte(0x7EU) = v;
    if (s8(v) < 0) byte(0x7EU) = 0U;
    const u16 d0_3 = f_0A1100();
    byte(0x80U) = u8(difficulty(r32(s16(d0_3) + 0xA2A6AU)));
    const u16 d0_4 = f_0A1100();
    byte(0x82U) = u8(difficulty(r32(s16(d0_4) + 0xA2A82U)));
    const u16 d0_5 = f_0A1100();
    byte(0x81U) = u8(difficulty(r32(s16(d0_5) + 0xA2A72U)));
    byte(0x7FU) = 0U;
    set(0xA0122U);
    f_0A0122();
}

// P1 0x0A0122..0x0A014D, state
void CampaignActor::f_0A0122() {
    refresh();
    tick();
    const auto v = u32(word(0x7CU));
    word(0x7CU, v - 1U);
    if (u16(v) >= 1U) {
        f_0A0218();
        return;
    }
    word(0x7CU, 0x1EU);
    if (!f_0A0E74()) {
        f_0A0218();
        return;
    }
    set(0xA0168U);
    f_0A0218();
}

// P1 0x0A0168..0x0A0173, state
void CampaignActor::f_0A0168() {
    word(0x7CU, 0x1EU);
    set(0xA0174U);
    f_0A0174();
}

// P1 0x0A0174..0x0A0191, state
void CampaignActor::f_0A0174() {
    refresh();
    tick();
    const auto v = u32(word(0x7CU));
    word(0x7CU, v - 1U);
    if (u16(v) >= 1U) {
        f_0A0218();
        return;
    }
    set(0xA0192U);
    f_0A0218();
}

// P1 0x0A0192..0x0A01A7, state
void CampaignActor::f_0A0192() {
    anim(0xA2294U, 0x100U);
    set(0xA01A8U);
    f_0A01A8();
}

// P1 0x0A01A8..0x0A01C1, state
void CampaignActor::f_0A01A8() {
    refresh();
    if (!tick()) {
        f_0A0218();
        return;
    }
    set(0xA01C2U);
    f_0A0218();
}

// P1 0x0A01C2..0x0A01DF, state
void CampaignActor::f_0A01C2() {
    w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) | 0x10U);
    if (r8(lng(0x6CU) + 0x99U) == 8U) {
        f_0A01EC();
        return;
    }
    set(0xA01E0U);
    f_0A01E0();
}

// P1 0x0A01E0..0x0A01EB, state
void CampaignActor::f_0A01E0() {
    f_0A0F48();
    if (f_0A0F62()) {
        f_0A01FC();
        return;
    }
    f_0A01EC();
}

// P1 0x0A01EC..0x0A01FB, routine
void CampaignActor::f_0A01EC() {
    w8(lng(0x6CU) + 0x98U, r8(lng(0x6CU) + 0x98U) | 0x20U);
    set(0xA0200U);
    f_0A01FC();
}

// P1 0x0A01FC..0x0A01FF, routine
void CampaignActor::f_0A01FC() {
    f_0A0218();
}

// P1 0x0A0200..0x0A0217, state
void CampaignActor::f_0A0200() {
    if ((r8(lng(0x6CU) + 0x98U) & 0x20U) != 0U) {
        f_0A0218();
        return;
    }
    set(0xA005EU);
    f_0A0218();
}

// P1 0x0A0218..0x0A022D, routine
void CampaignActor::f_0A0218() {
    if ((r8(lng(0x6CU) + 0x14U) & 0x80U) == 0U) return;
    leave();
}

// P1 0x0A022E..0x0A0237, state
void CampaignActor::f_0A022E() {
    byte(0x7DU) = 0U;
    f_0A023E();
}

// P1 0x0A0238..0x0A023D, state
void CampaignActor::f_0A0238() {
    byte(0x7DU) = 1U;
    f_0A023E();
}

// P1 0x0A023E..0x0A027D, routine
void CampaignActor::f_0A023E() {
    f_003076(u16(byte(0x7DU) != 0U ? 0x58U : u32(u16(0U - 0x58U))), u16(0x30U));
    word(0x64U, 0xFFEFU);
    word(0x1EU, 0xFFEFU);
    byte(0x13U) |= 4U;
    const u32 d1 = f_0A14C2();
    byte(0x7CU) = 0xFFU;
    byte(0x13U) &= 0xFEU;
    set(0xA027EU);
    f_0A027E(d1);
}

// P1 0x0A027E..0x0A02A3, state
void CampaignActor::f_0A027E(u32 d1) {
    f_0A02A4(d1);
    refresh();
    tick();
    if ((r8(lng(0x6CU) + 0x98U) & 0x40U) == 0U) return;
    leave();
}

// P1 0x0A02A4..0x0A031F, routine
void CampaignActor::f_0A02A4(u32 d1) {
    const auto a0 = lng(0x6CU);
    const auto d0 = u16((shr(r8(a0 + 0x7AU), (byte(0x7DU) != 0U ? 1U : 0U) & 7U) & 1U) == 0U ? ((shr((d1 & 0xFFFF0000U) | r16(a0 + 0x72U), (byte(0x7DU) != 0U ? 0xBU : 0U) & 0x1FU) & 1U) == 0U ? 0U : 1U) : 2U);
    if (u8(d0) == byte(0x7CU)) return;
    byte(0x7CU) = u8(d0);
    const auto v = u16(d0 + d0);
    anim(r32((byte(0x7DU) != 0U ? 0xA1694U : 0xA1688U) + s16(v + v)), 0x100U);
}

// P1 0x0A0320..0x0A0329, state
void CampaignActor::f_0A0320() {
    byte(0x13U) &= 0xFEU;
    f_0A0330();
}

// P1 0x0A032A..0x0A032F, state
void CampaignActor::f_0A032A() {
    byte(0x13U) |= 1U;
    f_0A0330();
}

// P1 0x0A0330..0x0A0397, routine
void CampaignActor::f_0A0330() {
    f_003076(u16(bit(0x13U, 0U) ? 0x58U : u32(u16(0U - 0x58U))), u16(0x30U));
    word(0x64U, 0U);
    word(0x1EU, 0U);
    byte(0x7DU) = 0xFFU;
    byte(0x7CU) = 0U;
    byte(0x79U) = 0U;
    lng(0x50U, 0xA2736U);
    word(0x4EU, u16(difficulty(0xF0054U)));
    word(0x70U, word(0x4EU));
    word(0x76U, 0U);
    f_0A05F0(0xA280AU);
    set(0xA0398U);
}

// P1 0x0A0398..0x0A03A7, state
void CampaignActor::f_0A0398() {
    f_0A12F8(0xA27EAU);
    set(0xA03A8U);
    f_0A03A8();
}

// P1 0x0A03A8..0x0A03C3, state
void CampaignActor::f_0A03A8() {
    if (r16(lng(0xCU) + 0x80U) >= 0xA0U) {
        f_0A03C4();
        return;
    }
    f_0A1322(u8(5U));
    set(0xA03C4U);
    f_0A03C4();
}

// P1 0x0A03C4..0x0A03DB, state
void CampaignActor::f_0A03C4() {
    if ((r8(lng(0x6CU) + 0x98U) & 1U) == 0U) {
        f_0A0470();
        return;
    }
    set(0xA03DCU);
    f_0A0470();
}

// P1 0x0A03DC..0x0A03F5, state
void CampaignActor::f_0A03DC() {
    f_0A12F8(0xA27F2U);
    f_0A05F0(0xA2812U);
    set(0xA03F6U);
    f_0A03F6();
}

// P1 0x0A03F6..0x0A040D, state
void CampaignActor::f_0A03F6() {
    if ((r8(lng(0x6CU) + 0x98U) & 2U) == 0U) {
        f_0A0470();
        return;
    }
    set(0xA040EU);
    f_0A0470();
}

// P1 0x0A040E..0x0A0427, state
void CampaignActor::f_0A040E() {
    f_0A12F8(0xA27FAU);
    f_0A05F0(0xA281AU);
    set(0xA0428U);
    f_0A0428();
}

// P1 0x0A0428..0x0A043F, state
void CampaignActor::f_0A0428() {
    if ((r8(lng(0x6CU) + 0x98U) & 4U) == 0U) {
        f_0A0470();
        return;
    }
    set(0xA0440U);
    f_0A0470();
}

// P1 0x0A0440..0x0A045D, state
void CampaignActor::f_0A0440() {
    f_0A12F8(0xA2802U);
    byte(0x5EU) = 0U;
    f_0A05F0(0xA280AU);
    set(0xA045EU);
    f_0A045E();
}

// P1 0x0A045E..0x0A046F, state
void CampaignActor::f_0A045E() {
    if (byte(0x5EU) == 0U) {
        f_0A0470();
        return;
    }
    set(0xA0398U);
    f_0A0470();
}

// P1 0x0A0470..0x0A05ED, routine
void CampaignActor::f_0A0470() {
    refresh();
    const auto d0 = u32(lng(0x3CU));
    if ((r8(lng(0x6CU) + 0x14U) & 0x40U) == 0U) {
        byte(0x14U) &= 0xBFU;
    } else {
        byte(0x14U) |= 0x40U;
    }
    if ((r8(lng(0x6CU) + 0x14U) & 0x80U) != 0U) {
        leave_with_children();
        return;
    }
    if (byte(0x7CU) == 0U) {
        const auto v = r16(lng(0x6CU) + 0x72U);
        u32 a1 = bit(0x13U, 0U) ? 0xA2A27U : 0xA2A23U;
        while (ok) {
            if (r8(a1) == 0xFFU) break;
            if ((shr((d0 & 0xFFFF0000U) | v, r8(a1) & 0x1FU) & 1U) != 0U) byte(0x7CU) = 1U;
            a1 = a1 + 1U;
        }
        if (byte(0x7CU) == 0U) {
            const auto v_2 = byte(0x13U);
            byte(0x13U) &= 0xFEU;
            tick();
            byte(0x13U) = v_2;
        }
    }
    const auto d0_2 = u16(byte(0x7DU));
    if (s8(d0_2) >= 0) {
        const auto v_3 = u16(d0_2 + d0_2);
        strike(r32(s16(v_3 + v_3) + 0xA26FAU));
    }
    const auto d0_3 = u16(bit(0x13U, 0U) ? 1U : 0U);
    if ((shr(r8(lng(0xCU) + 0x7AU), d0_3 & 7U) & 1U) == 0U) {
        const auto got = hurt();
        const auto d0_4 = u16(((hurt_word.value_or(d0_3) & 0xFF00U) | byte(0x58U)));
        const auto carry = got;
        if (carry) {
            byte(0x58U) = 0U;
            if (bit(0x14U, 7U)) {
                f_05E8F2(u16((d0_4 & 0xFF00U) | (byte(0x5BU) >> 2)), u16(0U), u16(0U), u8(r8(lng(0xCU) + 0x7AU) == 0U ? 1U : 5U));
                const auto a0 = lng(0xCU);
                w8(a0 + 0x7AU, r8(a0 + 0x7AU) | shl(1U, (bit(0x13U, 0U) ? 1U : 0U) & 7U));
            }
        }
    }
    const auto a0_2 = lng(0xCU);
    w8(a0_2 + 0x5BU, r8(a0_2 + 0x5BU) | byte(0x5BU));
    const auto v_4 = word(0x4EU);
    const auto v_5 = u16(word(0x70U) - v_4);
    const auto a0_3 = lng(0x6CU);
    w16(a0_3 + 0x8EU, r16(a0_3 + 0x8EU) + v_5);
    word(0x70U, v_4);
    const auto v_6 = u16(word(0x76U) + v_5);
    word(0x76U, v_6);
    if (v_6 < 0x64U) return;
    word(0x76U, word(0x76U) - 0x64U);
    f_0A1130(u16(bit(0x13U, 0U) ? 2U : 1U));
}

// P1 0x0A05F0..0x0A0619, routine
void CampaignActor::f_0A05F0(u32 a0) {
    if (byte(0x7CU) != 0U) return;
    anim(r32(a0 + s16(bit(0x13U, 0U) ? 4U : 0U)), 0x100U);
}

// P1 0x0A061A..0x0A063B, state
void CampaignActor::f_0A061A() {
    anim(lng(0x7CU), 0x100U);
    f_003076(u16(0U), u16(0U));
    f_0A0688();
    set(0xA063CU);
    f_0A063C();
}

// P1 0x0A063C..0x0A067F, state
void CampaignActor::f_0A063C() {
    if (!f_0A069E()) {
        f_0A0680();
        return;
    }
    if (byte(0x84U) != 0U) lng(0x2CU, f_002F5A(0U, u32(word(0x82U)) << 16, 0U, 0U, 0x10E76AU, lng(0x38U)).d1);
    refresh();
    if (!tick()) return;
    set(0xA0680U);
}

// P1 0x0A0680..0x0A0685, state
void CampaignActor::f_0A0680() {
    leave_with_children();
}

// P1 0x0A0688..0x0A069D, routine
void CampaignActor::f_0A0688() {
    const auto v = word(0x82U);
    word(0x28U, word(0x80U));
    word(0x2CU, v);
}

// P1 0x0A069E..0x0A06AB, routine
bool CampaignActor::f_0A069E() {
    return r8(lng(0xCU) + 0x78U) == byte(0x78U);
}

// P1 0x0A06AC..0x0A0709, state
void CampaignActor::f_0A06AC() {
    f_002EA6(word(0x28U), word(0x2CU), 0x10E76AU);
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    f_0A0850();
    const auto d0 = u8(rng());
    const auto d0_2 = u16(random(0x40U));
    const auto got = polar((d0_2 + 0x40U) << 16, d0);
    const auto d0_3 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto v = lng(0x2CU);
    lng(0x7CU, d0_3 + lng(0x28U));
    lng(0x7EU, d1 + v);
    set(0xA070AU);
    f_0A070A();
}

// P1 0x0A070A..0x0A0761, state
void CampaignActor::f_0A070A() {
    word(0x30U, f_0A0E3C(u16(word(0x7CU) - word(0x28U)), u16(0x80U), u16(0x10U), u16(2U)));
    word(0x34U, f_0A0E3C(u16(word(0x7EU) - word(0x2CU)), u16(0x80U), u16(0x10U), u16(2U)));
    advance();
    tick();
    if (u16(word(0x30U) | word(0x34U)) != 0U) return;
    leave();
}

// P1 0x0A0762..0x0A07D9, state
void CampaignActor::f_0A0762() {
    const auto d0 = u16(random(0xC5U));
    const auto v = u16(d0 + 0x10U);
    word(0x7CU, (v & 1U) == 0U ? v : 0U - v);
    word(0x80U, 0xFFF0U);
    const auto d0_2 = u16(random(0x32U));
    const auto got = f_073068(word(0x7CU), word(0x80U), 0xFFFFD000U, u16(d0_2 + 0x1EU));
    const u32 d0_3 = got.d0;
    const u32 d1 = got.d1;
    lng(0x30U, d0_3);
    lng(0x34U, d1);
    lng(0x7CU, 0U);
    lng(0x80U, 0xFFFFD000U);
    f_0A0850();
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    byte(0x84U) = u8(rng());
    set(0xA07DAU);
    f_0A07DA();
}

// P1 0x0A07DA..0x0A084F, state
void CampaignActor::f_0A07DA() {
    lng(0x30U, lng(0x30U) + lng(0x7CU));
    lng(0x34U, lng(0x34U) + lng(0x80U));
    collide_surface();
    if (bit(0x13U, 7U)) {
        leave();
        return;
    }
    if (offscreen(0xA2A2AU, false)) {
        leave();
        return;
    }
    tick();
    const auto v = u32(byte(0x84U));
    byte(0x84U) = u8(v - 0x40U);
    if (u8(v) >= 0x40U) return;
    const auto got = spawn(0xD6068U, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) w32(a0 + 0x6CU, lng(0x6CU));
    inherit(a0, 0U, 0U);
}

// P1 0x0A0850..0x0A08A1, routine
void CampaignActor::f_0A0850() {
    const auto d0 = u16(random(5U));
    const auto v = u16(d0 + d0);
    anim(r32(s16(v + v) + 0xA2BDEU), 0x100U);
    palette(r16(s16(d0 + d0) + 0xA2BF2U), 0U);
    word(0x26U, ((u8(rng()) & 0x1FU) + 0x10U) << 4);
}

// P1 0x0A08A2..0x0A08C5, state
void CampaignActor::f_0A08A2() {
    palette(0x204U, 0U);
    anim(0x6CFCU, 0x100U);
    set(0xA08C6U);
    f_0A08C6();
}

// P1 0x0A08C6..0x0A08DD, state
void CampaignActor::f_0A08C6() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x0A08DE..0x0A091D, state
void CampaignActor::f_0A08DE() {
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    palette(0x276U, 0U);
    lng(0x30U, 0x1000U);
    lng(0x34U, 0xC000U);
    anim(0xA22E6U, 0x100U);
    set(0xA091EU);
    f_0A091E();
}

// P1 0x0A091E..0x0A0935, state
void CampaignActor::f_0A091E() {
    advance();
    if (!tick()) return;
    leave();
}

// P1 0x0A0936..0x0A096B, routine
void CampaignActor::f_0A0936() {
    const auto d0 = u16(difficulty(0xF09D8U));
    const auto d0_2 = u16(difficulty(0xF0A1AU));
    f_0A096C(d0, d0_2, u8(0U));
    f_0A096C(d0, d0_2, u8(1U));
}

// P1 0x0A096C..0x0A09CB, routine
void CampaignActor::f_0A096C(u16 d0, u16 d1, u8 d2) {
    const auto got = spawn(0xA09CCU, 0x1DU, 0x1013ECU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) w32(a0 + 0x6CU, lng(0x6CU));
    w16(a0 + 0x7CU, d0);
    w16(a0 + 0x7EU, d1);
    w16(a0 + 0x80U, 0x200U);
    if (d2 != 0U) {
        w8(a0 + 0x13U, r8(a0 + 0x13U) | 1U);
        place(a0, 0U, 0x30U);
        return;
    }
    w8(a0 + 0x13U, r8(a0 + 0x13U) & 0xFEU);
    place(a0, 0U, 0x30U);
}

// P1 0x0A09CC..0x0A09D5, state
void CampaignActor::f_0A09CC() {
    f_0A0AD0();
    set(0xA09D6U);
    f_0A09D6();
}

// P1 0x0A09D6..0x0A09ED, state
void CampaignActor::f_0A09D6() {
    if (!f_0A0B40()) {
        tick();
        f_0A0B94();
        return;
    }
    set(0xA09EEU);
    tick();
    f_0A0B94();
}

// P1 0x0A09EE..0x0A0A0F, state
void CampaignActor::f_0A09EE() {
    anim(0xA246AU, 0x100U);
    word(0x64U, 0xFFF1U);
    word(0x1EU, 0xFFF1U);
    set(0xA0A10U);
    f_0A0A10();
}

// P1 0x0A0A10..0x0A0A29, state
void CampaignActor::f_0A0A10() {
    stand();
    if (!tick()) {
        f_0A0B94();
        return;
    }
    set(0xA0A2AU);
    f_0A0B94();
}

// P1 0x0A0A2A..0x0A0A59, state
void CampaignActor::f_0A0A2A() {
    anim(0xA249EU, 0x100U);
    const auto v = u32(word(0x7CU));
    word(0x84U, !bit(0x13U, 0U) ? v : v >> 1);
    byte(0x13U) &= 0xFEU;
    set(0xA0A5AU);
    f_0A0A5A();
}

// P1 0x0A0A5A..0x0A0A83, state
void CampaignActor::f_0A0A5A() {
    f_0A0BF4();
    f_0A0C32();
    f_0A0C50();
    stand();
    tick();
    if (!f_0A0C5E()) {
        f_0A0B94();
        return;
    }
    set(0xA0A84U);
    f_0A0B94();
}

// P1 0x0A0A84..0x0A0AB5, state
void CampaignActor::f_0A0A84() {
    const auto d0 = u8(f_0A0CAE(byte(0x88U)));
    const auto v = u16(d0 & 0xFU);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0xA2512U), 0x100U);
    f_0A0CB6(byte(0x88U));
    set(0xA0AB6U);
    f_0A0AB6();
}

// P1 0x0A0AB6..0x0A0ACF, state
void CampaignActor::f_0A0AB6() {
    stand();
    if (!tick()) {
        f_0A0B94();
        return;
    }
    set(0xA0A2AU);
    f_0A0B94();
}

// P1 0x0A0AD0..0x0A0B3F, routine
void CampaignActor::f_0A0AD0() {
    anim(0xA23ECU, 0x100U);
    palette(0x238U, 0U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    byte(0x13U) |= 4U;
    snap_to_floor();
    const auto v = word(0x28U);
    word(0x82U, bit(0x13U, 0U) ? v + 0x48U : v - 0x48U);
    if (bit(0x13U, 0U)) {
        byte(0x87U) = 0xF0U;
        return;
    }
    byte(0x87U) = 0x90U;
}

// P1 0x0A0B40..0x0A0B93, routine
bool CampaignActor::f_0A0B40() {
    lng(0x60U, u32(sword(0x80U)) << 8);
    byte(0x13U) |= 1U;
    const auto v = u16(word(0x82U) - word(0x28U));
    if (s16(v) < 0) {
        lng(0x60U, 0U - lng(0x60U));
        byte(0x13U) &= 0xFEU;
    }
    slide_surface();
    bool carry{};
    if (s16(v ^ (word(0x82U) - word(0x28U))) > 0) {
        carry = false;
    } else {
        stop();
        carry = true;
    }
    return carry;
}

// P1 0x0A0B94..0x0A0BF3, routine
void CampaignActor::f_0A0B94() {
    if (word(0x84U) != 0U) word(0x84U, word(0x84U) - 1U);
    if ((r8(lng(0x6CU) + 0x14U) & 0x80U) == 0U) return;
    const auto got = spawn(0x3B730U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    bool carry_2{};
    if (!carry) {
        carry_2 = carry;
    } else {
        inherit(a0, 0U, 0x18U);
        carry_2 = true;
    }
    if (carry_2) w32(a0 + 0x6CU, lng(0x6CU));
    byte(0x58U) = 1U;
    byte(0x14U) |= 0x80U;
    react();
}

// P1 0x0A0BF4..0x0A0C31, routine
void CampaignActor::f_0A0BF4() {
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    u8 d0{};
    if (carry) {
        d0 = u8(0xC0U);
    } else {
        const auto d0_2 = u8(heading(u16(r16(a0 + 0x3CU) - word(0x3CU)), u16(r16(a0 + 0x40U) + 0x20U - word(0x40U))));
        d0 = d0_2;
    }
    const u8 d0_3 = f_0A0C92(d0);
    const u8 d0_4 = f_0A0CB2(d0_3);
    byte(0x86U) = f_0A0CA6(d0_4);
}

// P1 0x0A0C32..0x0A0C4F, routine
void CampaignActor::f_0A0C32() {
    const auto v = u32(byte(0x86U));
    const auto v_2 = u32(byte(0x87U));
    if (u8(v) == u8(v_2)) return;
    if (s8(v - v_2) < 0) {
        byte(0x87U) = u8(byte(0x87U) - 4U);
        return;
    }
    byte(0x87U) = u8(byte(0x87U) + 4U);
}

// P1 0x0A0C50..0x0A0C5D, routine
void CampaignActor::f_0A0C50() {
    byte(0x88U) = f_0A0C7E(byte(0x87U));
}

// P1 0x0A0C5E..0x0A0C7D, routine
bool CampaignActor::f_0A0C5E() {
    if (word(0x84U) != 0U || (byte(0x88U) & 1U) != 0U) return false;
    return true;
}

// P1 0x0A0C7E..0x0A0C91, routine
u8 CampaignActor::f_0A0C7E(u8 d0) {
    const auto v = u8((u8(d0 + 4U) >> 3) - 0x12U);
    return u8(v < 0xDU ? u32(v) : 0U);
}

// P1 0x0A0C92..0x0A0CA5, routine
u8 CampaignActor::f_0A0C92(u8 d0) {
    const auto v = u8((u8(d0 + 8U) >> 4) - 9U);
    return u8(v < 7U ? u32(v) : 0U);
}

// P1 0x0A0CA6..0x0A0CAD, routine
u8 CampaignActor::f_0A0CA6(u8 d0) {
    return u8((d0 + 0x12U) << 3);
}

// P1 0x0A0CAE..0x0A0CB1, routine
u16 CampaignActor::f_0A0CAE(u16 d0) {
    return u16((d0 & 0xFF00U) | (u8(d0) >> 1));
}

// P1 0x0A0CB2..0x0A0CB5, routine
u8 CampaignActor::f_0A0CB2(u8 d0) {
    return u8(d0 + d0);
}

// P1 0x0A0CB6..0x0A0D39, routine
void CampaignActor::f_0A0CB6(u8 d0) {
    const u16 d0_2 = f_0A0CAE(u16(d0));
    const auto v = u16(d0_2 + d0_2);
    const auto v_2 = u32(s16(v + v));
    const u32 a1 = v_2 + 0xA26DEU;
    const auto got = spawn(0x3B944U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) w32(a0 + 0x6CU, lng(0x6CU));
    place(a0, r16(a1), r16(v_2 + 0xA26E0U));
    const auto got_2 = spawn(0xA0D3AU, 0xEU, 0x1013ECU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (carry_2) w32(a0_2 + 0x6CU, lng(0x6CU));
    w8(a0_2 + 0x88U, d0);
    w16(a0_2 + 0x7EU, word(0x7EU));
    place(a0_2, r16(a1), r16(v_2 + 0xA26E0U));
}

// P1 0x0A0D3A..0x0A0DAD, state
void CampaignActor::f_0A0D3A() {
    sound(0x1064U);
    anim(0xA26B0U, 0x100U);
    palette(0x37BU, 0U);
    byte(0x13U) &= 0xFEU;
    byte(0x13U) |= 0x20U;
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    word(0x4EU, u16(difficulty(0xF0A5CU)));
    const u8 d0 = f_0A0CA6(byte(0x88U));
    const auto got = polar(u32(sword(0x7EU)) << 8, d0);
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    set(0xA0DAEU);
    f_0A0DAE();
}

// P1 0x0A0DAE..0x0A0E15, state
void CampaignActor::f_0A0DAE() {
    collide_surface();
    if (offscreen(0xA2A32U, false)) {
        leave();
        return;
    }
    tick();
    if (bit(0x13U, 7U)) {
        sound(0x1022U);
        set(0xA0E16U);
        return;
    }
    if (u16(u32(strike(0xA2712U).hit_class)) != 0U) set(0xA0E16U);
    if ((r8(lng(0x6CU) + 0x14U) & 0x80U) == 0U) return;
    set(0xA0E16U);
}

// P1 0x0A0E16..0x0A0E35, state
void CampaignActor::f_0A0E16() {
    release_palettes();
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    lng(0x50U, 0U);
    f_00507E();
}

// P1 0x0A0E74..0x0A0F47, routine
bool CampaignActor::f_0A0E74() {
    if (r8(lng(0x6CU) + 0x99U) == 8U) {
        f_0A0936();
        return true;
    }
    const auto d0 = u16(byte(0x80U));
    const auto v = u16(d0 + d0);
    const auto got = spawn(r32(s16(v + v) + 0xA2A9AU), 0x1DU, 0x1013ECU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) w32(a0 + 0x6CU, lng(0x6CU));
    w16(a0 + 0x6CU, 0U);
    w16(a0 + 0x6EU, 0U);
    const auto v_2 = u32(byte(0x81U));
    u8 d0_2{};
    if (u8(v_2) != 2U) {
        d0_2 = u8(v_2);
    } else {
        const auto d0_3 = u8(rng());
        d0_2 = d0_3;
    }
    w16(a0 + 0x70U, (d0_2 & 1U) + 1U);
    w16(a0 + 0x72U, byte(0x82U));
    const u16 d0_4 = f_0A1100();
    w16(a0 + 0x74U, u16(difficulty(r32(s16(d0_4) + 0xA2A92U))));
    const auto a1 = lng(0xCU);
    w8(a0 + 0x67U, r8(a1 + 0x67U));
    w8(a0 + 0x66U, r8(a1 + 0x66U));
    place(a0, 0U, 0x20U);
    const auto v_3 = u8(byte(0x7FU) + 1U);
    byte(0x7FU) = v_3;
    if (v_3 < byte(0x7EU)) return false;
    return true;
}

// P1 0x0A0F48..0x0A0F61, routine
void CampaignActor::f_0A0F48() {
    const u16 d0 = f_0A1100();
    byte(0x83U) = u8(difficulty(r32(s16(d0) + 0xA2A8AU)));
}

// P1 0x0A0F62..0x0A0F6D, routine
bool CampaignActor::f_0A0F62() {
    const u8 d0 = f_0A0F6E();
    return byte(0x83U) < d0;
}

// P1 0x0A0F6E..0x0A0F87, routine
u8 CampaignActor::f_0A0F6E() {
    const u8 d0 = f_09063E(r8(lng(0x6CU) + 0x67U));
    if (s8(d0) >= 1) return u8(d0 - 1U);
    fail("trap");
    return {};
}

// P1 0x0A0F9C..0x0A0FB5, routine
void CampaignActor::f_0A0F9C() {
    const u16 d0 = f_0A1100();
    word(0x94U, u16(difficulty(r32(s16(d0) + 0xA2A3AU))));
}

// P1 0x0A0FB6..0x0A0FF7, routine
void CampaignActor::f_0A0FB6() {
    byte(0x9AU) = 0U;
    const u16 d0 = f_0A1100();
    if (d0 != 0U && byte(0x9EU) == 0U) {
        byte(0x9EU) = 1U;
        byte(0x99U) = 8U;
        return;
    }
    const u16 d0_2 = f_0A1100();
    const auto d0_3 = u8(difficulty(r32(s16(d0_2) + 0xA2A42U)));
    const auto v = u8(d0_3 + d0_3);
    byte(0x99U) = u8(v + v);
}

// P1 0x0A0FF8..0x0A1051, routine
bool CampaignActor::f_0A0FF8() {
    lng(0x84U, u32(s16(f_0A0E3C(u16(0xDC8U - word(0x7CU)), u16(0x100U), u16(0x800U), u16(0x80U)))) << 8);
    lng(0x88U, u32(s16(f_0A0E3C(u16(0x80U - word(0x80U)), u16(0x100U), u16(0x800U), u16(0x80U)))) << 8);
    return (lng(0x84U) | lng(0x88U)) != 0U ? false : true;
}

// P1 0x0A1052..0x0A1067, routine
void CampaignActor::f_0A1052() {
    if ((r16(0x10000EU) & 3U) != 0U) return;
    lng(0x84U, f_0A1068());
}

// P1 0x0A1068..0x0A10FF, routine
u32 CampaignActor::f_0A1068() {
    auto d0 = u16(0U);
    u32 d1 = 0x7FFFU;
    while (ok) {
        if (d0 >= 2U) break;
        const auto got = f_0032A8(u8(d0));
        const u32 a0 = got.a0;
        const auto carry = got.carry;
        u32 d1_2{};
        if (!carry) {
            d1_2 = d1;
        } else {
            const auto v = u16(r16(a0 + 0x3CU) - word(0x3CU));
            const u32 d2 = s16(v) < 0 ? 0xFFA8U : 0x58U;
            const auto v_2 = u32(byte(0x9DU));
            const u32 d2_2 = u8(v_2) == 0U ? d2 : (u8(v_2) != 1U ? (d2 & 0xFFFF0000U) | 0xFFA8U : (d2 & 0xFFFF0000U) | 0x58U);
            const auto v_3 = u16(d2_2 - v);
            const u32 d2_3 = s16(v_3) >= 0 ? (d2_2 & 0xFFFF0000U) | v_3 : (u32(s16(v_3)) & 0xFFFF0000U) | u16(0U - v_3);
            if (u16(d1) <= u16(d2_3)) {
                d1_2 = d1;
            } else {
                d1_2 = d2_3;
            }
        }
        d0 = u16(d0 + 1U);
        d1 = d1_2;
    }
    if (u16(d1) == 0x7FFFU) return 0U;
    return u32(s16(f_0A0E3C(s32(d1) < 0 ? u16(d1) : u16(0U - d1), u16(0x80U), word(0x96U), u16(0x80U)))) << 8;
}

// P1 0x0A1100..0x0A1119, routine
u16 CampaignActor::f_0A1100() {
    const auto a1 = lng(0x6CU);
    return u16(r16(a1 + 0x4EU) < r16(a1 + 0x8CU) ? 4U : 0U);
}

// P1 0x0A111A..0x0A112F, routine
u32 CampaignActor::f_0A111A() {
    stop_sound(0x10EBU);
    stop_sound(0x10ECU);
    const auto d0 = u32(u32(0x10ECU));
    return d0;
}

// P1 0x0A1130..0x0A1165, routine
void CampaignActor::f_0A1130(u16 d0) {
    const auto v = u16(d0 + d0);
    const auto v_2 = r8(r32(s16(v + v) + 0xA2A06U) + byte(0x79U));
    if (s8(v_2) < 0) return;
    const auto a0 = lng(0x6CU);
    w16(a0 + 0x72U, r16(a0 + 0x72U) | shl(1U, v_2 & 0x3FU));
    byte(0x79U) = u8(byte(0x79U) + 1U);
}

// P1 0x0A1166..0x0A1221, routine
void CampaignActor::f_0A1166() {
    w32(0x10E762U, 0U);
    f_09ACBE(u8(2U));
    w32(0x10E750U, 0U);
    w32(0x10E754U, 0U);
    hide_layer(0x10C538U);
    f_096B3E(0x10C538U);
    f_096B50(0x10C538U);
    f_002EAA(word(0x28U), u16(0x110U), 0x10C538U, 0x10E76AU);
    w8(0x10C5B8U, r8(0x10C5B8U) & 0xFDU);
    w8(0x10C5B8U, r8(0x10C5B8U) & 0xFBU);
    w8(0x10C5B8U, r8(0x10C5B8U) | 8U);
    f_096A74(u16(0U), u16(9U), 0x10C538U, 0xA287AU, 0xA28B6U);
    layer_rect_and_sync(0x10C538U, 0U, 0U, 0x13U, 0xAU);
    f_09AD46(u8(3U), 0x10C538U);
    f_096842(0x10C538U);
    f_002EA6(u16(0x98U), u16(0U), 0x10C538U);
}

// P1 0x0A1222..0x0A12B9, routine
void CampaignActor::f_0A1222() {
    lng(0x6CU, a);
    byte(0x13U) &= 0xFEU;
    f_09F980();
    f_09F976();
    byte(0x98U) = 0U;
    word(0x72U, 0U);
    word(0x74U, word(0x72U));
    byte(0x9EU) = 0U;
    byte(0x9CU) = 0U;
    byte(0x9DU) = 0U;
    lng(0x7CU, r32(0x10C538U));
    lng(0x80U, r32(0x10C53CU));
    word(0x4EU, u16(difficulty(0xF0012U)));
    word(0x70U, word(0x4EU));
    word(0x76U, 0U);
    word(0x8EU, 0U);
    lng(0x50U, 0xA2722U);
    f_09F8F2();
    byte(0x79U) = 0U;
    byte(0x14U) |= 0x40U;
    lng(0x84U, 0U);
    lng(0x88U, 0xFFFF4000U);
    w32(0x10E762U, 0x3030U);
    word(0x8CU, u16(difficulty(0xF0066U)));
}

// P1 0x0A12BA..0x0A12F7, routine
u32 CampaignActor::f_0A12BA(u16 d0) {
    r.cycles += 198U;       // through the JMP, but not the caller's JSR
    const u32 d0_2 = d0 * 0xAU;
    return f_096C62(u32(r8(d0_2 + 0xA291AU)), u16(r8(d0_2 + 0xA291BU)), u16(r8(d0_2 + 0xA291CU)), u16(r8(d0_2 + 0xA291DU)), r8(d0_2 + 0xA291EU), r8(d0_2 + 0xA291FU), 0x10C538U, r32(d0_2 + 0xA2916U));
}

// P1 0x0A12F8..0x0A1321, routine
void CampaignActor::f_0A12F8(u32 a0) {
    const auto v = u16(byte(0x13U) & 1U);
    const auto v_2 = u16(v + v);
    const auto a0_2 = r32(a0 + s16(v_2 + v_2));
    byte(0x78U) = u8(byte(0x78U) + 1U);
    u32 a0_3 = a0_2;
    while (ok) {
        const auto v_3 = u32(r8(a0_3));
        if (u8(v_3) == 0xFFU) break;
        f_0A1322(u8(v_3));
        a0_3 = a0_3 + 1U;
    }
}

// P1 0x0A1322..0x0A13CB, routine
void CampaignActor::f_0A1322(u8 d0) {
    const auto got = spawn(0xA061AU, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    bool carry_2{};
    if (!carry) {
        carry_2 = carry;
    } else {
        inherit(a0, 0U, 0U);
        carry_2 = true;
    }
    if (carry_2) w32(a0 + 0x6CU, lng(0x6CU));
    w8(a0 + 0x85U, d0);
    w8(a0 + 0x78U, byte(0x78U));
    const u32 d0_2 = d0 * 0xAU;
    w16(a0 + 0x80U, r16(d0_2 + 0xA2756U));
    w16(a0 + 0x82U, r16(d0_2 + 0xA2758U));
    const auto v = u16(r8(d0_2 + 0xA275AU));
    w16(a0 + 0x1EU, r16(s16(v + v) + 0xA274EU));
    const auto v_2 = byte(0x13U);
    const auto v_3 = r8(d0_2 + 0xA275BU);
    w8(a0 + 0x84U, v_3);
    w8(a0 + 0x84U, r8(a0 + 0x84U) & 8U);
    w8(a0 + 0x13U, r8(a0 + 0x13U) & 0xF8U);
    w8(a0 + 0x13U, r8(a0 + 0x13U) | ((v_2 & 0xFBU) ^ (v_3 & 7U)));
    if ((r8(a0 + 0x13U) & 1U) == 0U) {
        w32(a0 + 0x7CU, r32(d0_2 + 0xA2752U));
        return;
    }
    w16(a0 + 0x80U, r16(a0 + 0x80U) + 1U);
    w32(a0 + 0x7CU, r32(d0_2 + 0xA2752U));
}

// P1 0x0A13CC..0x0A145D, routine
void CampaignActor::f_0A13CC(u16 d0) {
    const auto v = u32(s16(u16(d0 + 0xAU) * 0xAU));
    const u32 d0_2 = u32(u8(r8(v + 0xA291EU) + (r8(v + 0xA291CU) >> 1))) << 4;
    const u32 d1 = u32(u8(r8(v + 0xA291FU) + (u8(r8(v + 0xA291DU) - 1U) >> 1))) << 4;
    const auto got = f_002F5A((d0_2 << 16) | (d0_2 >> 16), (d1 << 16) | (d1 >> 16), 0U, 0U, 0x10C538U, 0x10E76AU);
    const u32 d0_3 = got.d0;
    const u32 d1_2 = got.d1;
    auto d2 = u16(0U);
    while (ok) {
        if (s16(d2) >= 4) break;
        const auto got_2 = spawn(0xA06ACU, 0x2CU);
        const auto a0 = u32(got_2.a0);
        const auto carry = got_2.made;
        if (carry) w32(a0 + 0x6CU, lng(0x6CU));
        w32(a0 + 0x28U, d0_3);
        w32(a0 + 0x2CU, d1_2);
        d2 = u16(d2 + 1U);
    }
}

// P1 0x0A145E..0x0A1473, animation callback
void CampaignActor::f_0A145E() {
    const auto a0 = lng(0x6CU);
    w32(a0 + 0x84U, 0U);
    w32(a0 + 0x88U, 0U);
}

// P1 0x0A1474..0x0A14A9, routine
void CampaignActor::f_0A1474() {
    f_09F82A();
    f_096A74(u16(0U), u16(9U), 0x10C538U, 0xA28AAU, 0xA28E0U);
    layer_rect_and_sync(0x10C538U, 0U, 0U, 0x13U, 0xAU);
}

// P1 0x0A14AA..0x0A14B1, animation callback
void CampaignActor::f_0A14AA() {
    release_palettes();
}

// P1 0x0A14B2..0x0A14C1, animation callback
void CampaignActor::f_0A14B2() {
    palette(0x1DU, 0U);
}

// P1 0x0A14C2..0x0A14D1, animation callback
u32 CampaignActor::f_0A14C2() {
    palette(0x26U, 0U);
    const auto d1 = u32(u32(byte(0x1BU)));
    return d1;
}

// P1 0x0A14D2..0x0A14E1, animation callback
void CampaignActor::f_0A14D2() {
    palette(0x27U, 0U);
}

// P1 0x0A14E2..0x0A14F1, animation callback
void CampaignActor::f_0A14E2() {
    palette(0x28U, 0U);
}

// P1 0x0A14F2..0x0A1501, animation callback
void CampaignActor::f_0A14F2() {
    palette(0x29U, 0U);
}

// P1 0x0A1502..0x0A1511, animation callback
void CampaignActor::f_0A1502() {
    palette(0x2AU, 0U);
}

// P1 0x0A1512..0x0A1521, animation callback
void CampaignActor::f_0A1512() {
    palette(0x2BU, 0U);
}

// P1 0x0A1522..0x0A1531, animation callback
void CampaignActor::f_0A1522() {
    palette(0x2CU, 0U);
}

// P1 0x0A1532..0x0A1541, animation callback
void CampaignActor::f_0A1532() {
    palette(0x2DU, 0U);
}

// P1 0x0A1542..0x0A1551, animation callback
void CampaignActor::f_0A1542() {
    palette(0x2EU, 0U);
}

// P1 0x0A1552..0x0A1561, animation callback
void CampaignActor::f_0A1552() {
    palette(0x2FU, 0U);
}

// P1 0x0A1562..0x0A1571, animation callback
void CampaignActor::f_0A1562() {
    palette(0x30U, 0U);
}

// P1 0x0A1572..0x0A1581, animation callback
void CampaignActor::f_0A1572() {
    palette(0x31U, 0U);
}

// P1 0x0A1582..0x0A1591, animation callback
void CampaignActor::f_0A1582() {
    palette(0x32U, 0U);
}

// P1 0x0A1592..0x0A159B, animation callback
void CampaignActor::f_0A1592(u32 d0) {
    f_0A15A2(d0, 0xA2A23U);
}

// P1 0x0A159C..0x0A15A1, animation callback
void CampaignActor::f_0A159C(u32 d0) {
    f_0A15A2(d0, 0xA2A26U);
}

// P1 0x0A15A2..0x0A15D9, routine
void CampaignActor::f_0A15A2(u32 d0, u32 a1) {
    byte(0x7BU) = 0U;
    const auto v = r16(lng(0x6CU) + 0x72U);
    u32 a1_2 = a1;
    while (ok) {
        if (r8(a1_2) == 0xFFU) break;
        if ((shr((d0 & 0xFFFF0000U) | v, r8(a1_2) & 0x1FU) & 1U) != 0U) return;
        a1_2 = a1_2 + 1U;
    }
    byte(0x7BU) = 1U;
    byte(0x13U) |= 4U;
    word(0x64U, 0xFFF0U);
    word(0x1EU, 0xFFF0U);
}

// P1 0x0A15DA..0x0A15ED, animation callback
void CampaignActor::f_0A15DA() {
    byte(0x13U) &= 0xFBU;
    word(0x64U, 0U);
    word(0x1EU, 0U);
}

// P1 0x0A15EE..0x0A15F5, animation callback
void CampaignActor::f_0A15EE() {
    f_0A1322(u8(6U));
}

// P1 0x0A15F6..0x0A15FF, animation callback
void CampaignActor::f_0A15F6() {
    const auto a0 = lng(0xCU);
    w8(a0 + 0x7DU, r8(a0 + 0x7DU) + 1U);
}

// P1 0x0A1600..0x0A160B, animation callback
void CampaignActor::f_0A1600() {
    w8(lng(0xCU) + 0x7DU, 0xFFU);
}

// P1 0x0A160C..0x0A1617, animation callback
void CampaignActor::f_0A160C() {
    w8(lng(0xCU) + 0x5EU, 1U);
}

// P1 0x0A1618..0x0A161D, animation callback
void CampaignActor::f_0A1618(u32 a0) {
    f_0A12BA(r16(a0));
}

// P1 0x0A161E..0x0A163F, animation callback
void CampaignActor::f_0A161E(u32 d0, u32 a0) {
    const auto v = r16(lng(0x6CU) + 0x72U);
    u32 a1 = 0xA2A21U;
    while (ok) {
        if (r8(a1) == 0xFFU) break;
        if ((shr((d0 & 0xFFFF0000U) | v, r8(a1) & 0x1FU) & 1U) != 0U) return;
        a1 = a1 + 1U;
    }
    f_0A1618(a0);
}

// P1 0x0A1640..0x0A1663, animation callback
void CampaignActor::f_0A1640(u32 d0, u32 a0) {
    const auto v = r16(lng(0x6CU) + 0x72U);
    u32 a1 = 0xA2A26U;
    while (ok) {
        if (r8(a1) == 0xFFU) break;
        if ((shr((d0 & 0xFFFF0000U) | v, r8(a1) & 0x1FU) & 1U) != 0U) return;
        a1 = a1 + 1U;
    }
    f_0A1618(a0);
}

// P1 0x0A1664..0x0A1675, animation callback
void CampaignActor::f_0A1664() {
    const auto a0 = lng(0x6CU);
    w16(a0 + 0x72U, r16(a0 + 0x72U) | 0x1000U);
}

// P1 0x0A1676..0x0A1687, animation callback
void CampaignActor::f_0A1676() {
    const auto a0 = lng(0x6CU);
    w16(a0 + 0x72U, r16(a0 + 0x72U) | 0x2000U);
}

// P1 0x0B2844..0x0B288B, state
void CampaignActor::f_0B2844() {
    if ((r8(r32(lng(0xCU) + 0xCU) + 0x5EU) & 8U) != 0U) byte(0x9CU) = 0xFFU;
    refresh();
    const auto carry = tick();
    const u32 a0 = peek32(lng(0xCU) + 0xCU);
    if (!carry || (r8(a0 + 0x5EU) & 8U) == 0U) return;
    w8(a0 + 0x5EU, r8(a0 + 0x5EU) & 0xF7U);
    leave();
}

// P1 0x0B288C..0x0B291D, state
void CampaignActor::f_0B288C() {
    release_palettes();
    palette(0x130U, 0U);
    word(0x64U, 0x87E0U);
    word(0x1EU, 0x87E0U);
    f_003076(u16(0U), u16(0U));
    const auto a0 = r32(lng(0xCU) + 0xCU);
    if ((r8(a0 + 0x9EU) & 8U) == 0U) {
        anim(0xB5472U, 0x100U);
    } else {
        if ((r8(a0 + 0x9EU) & 0x10U) != 0U) {
            anim(0xB55ECU, 0x100U);
        } else {
            anim(0xB514AU, 0x100U);
        }
    }
    byte(0x13U) |= 4U;
    byte(0x9CU) = 0U;
    set(0xB291EU);
    f_0B291E();
}

// P1 0x0B291E..0x0B2965, state
void CampaignActor::f_0B291E() {
    if ((r8(r32(lng(0xCU) + 0xCU) + 0x5EU) & 0x20U) != 0U) byte(0x9CU) = 0xFFU;
    refresh();
    const auto carry = tick();
    const u32 a0 = peek32(lng(0xCU) + 0xCU);
    if (!carry || (r8(a0 + 0x5EU) & 0x20U) == 0U) return;
    w8(a0 + 0x5EU, r8(a0 + 0x5EU) & 0xDFU);
    leave();
}

// P1 0x0B2966..0x0B2981, animation callback
void CampaignActor::f_0B2966() {
    const auto a0 = u32(spawn(0xAF83EU, 0x2CU).a0);
    place(a0, 0x40U, 0x10U);
}

// P1 0x0B2982..0x0B299D, animation callback
void CampaignActor::f_0B2982() {
    const auto a0 = u32(spawn(0xAF8C0U, 0x2CU).a0);
    place(a0, 0xFFC8U, 0x30U);
}

// P1 0x0B299E..0x0B29AD, state
void CampaignActor::f_0B299E() {
    sound(0x1022U);
    f_00507E();
}

// P1 0x0B29AE..0x0B29BD, state
void CampaignActor::f_0B29AE() {
    sound(0x1022U);
    f_005066();
}

// P1 0x0B2A04..0x0B2A15, routine
auto CampaignActor::f_0B2A04(u32 d0, u32 d1, u8 d7) -> R0B2A04 {
    const auto got = mul64(d0, d1);
    const auto d0_2 = u32(u32(got));
    const auto d1_2 = u32(u32(got >> 32));
    if (s32(d1_2) < 0) {
        fail("trap");
        return {};
    }
    const auto zero = d7 == 0U;
    return {zero ? d0_2 : 0U - d0_2, zero ? u16(d1_2) : u16(0U - d1_2 - (d0_2 != 0U ? 1U : 0U))};
}

// P1 0x0B2A16..0x0B2A47, routine
u32 CampaignActor::f_0B2A16(u32 d0, u32 d1) {
    const auto flag = s32(d0) >= 0;
    const u32 d0_2 = flag ? d0 : 0U - d0;
    const auto flag_2 = s32(d1) >= 0;
    const u32 d1_2 = flag_2 ? d1 : 0U - d1;
    const auto d7 = u8(flag ? 0U : u32(u8(~0U)));
    const u8 d7_2 = flag_2 ? d7 : u8(~d7);
    if (d0_2 >= 0x10000U || d1_2 >= 0x10000U) {
        const auto got = f_0B2A04(d0_2, d1_2, d7_2);
        const u32 d0_3 = got.d0;
        const u16 d1_3 = got.d1;
        return (u32(d1_3) << 16) | (((d0_3 & 0xFFFF0000U) | d1_3) >> 16);
    }
    const u32 d0_4 = u32(u16(d0_2)) * u16(d1_2);
    const auto v = u16(d0_4 - d0_4);
    const u32 d0_5 = d1_2 == 0x10000U ? d0_2 : (d0_2 == 0x10000U ? d1_2 : (u32(v) << 16) | (((d0_4 & 0xFFFF0000U) | v) >> 16));
    return d7_2 == 0U ? d0_5 : 0U - d0_5;
}

// P1 0x0B2A8E..0x0B2DA7, routine
u32 CampaignActor::f_0B2A8E(u32 d0, u32 d1) {
    u32 d0_2{};
    if (d0 == 0U) {
        d0_2 = d0;
    } else {
        if (d1 == 0U) {
            fail("trap");
            return {};
        }
        const auto v = u16(0U);
        const auto d1_2 = u16(d0 >> 16);
        const u32 d0_3 = d0 << 16;
        const u32 v_2 = carries<32>(d0_3, d0_3) ? 1U : 0U;
        const u32 d3 = ((d1_2 + d1_2 + v_2) & 0x10000U) != 0U ? 1U : 0U;
        const auto carry = d3 < d1;
        const u32 d3_2 = carry ? d3 : d3 - d1;
        const auto d1_3 = u16(d1_2 + d1_2 + v_2);
        const u32 d0_4 = d0_3 + d0_3;
        const u32 d0_5 = carry ? d0_4 : (d0_4 & 0xFFFF0000U) | u16(d0_4 + 1U);
        const u32 v_3 = carries<32>(d0_5, d0_5) ? 1U : 0U;
        const u32 d3_3 = d3_2 + d3_2 + (((d1_3 + d1_3 + v_3) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_2 = d3_3 < d1;
        const u32 d3_4 = carry_2 ? d3_3 : d3_3 - d1;
        const auto v_4 = u16(d1_3 + d1_3 + v_3);
        const u32 d0_6 = d0_5 + d0_5;
        const u32 d0_7 = carry_2 ? d0_6 : (d0_6 & 0xFFFF0000U) | u16(d0_6 + 1U);
        const u32 v_5 = carries<32>(d0_7, d0_7) ? 1U : 0U;
        const u32 d3_5 = d3_4 + d3_4 + (((v_4 + v_4 + v_5) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_3 = d3_5 < d1;
        const u32 d3_6 = carry_3 ? d3_5 : d3_5 - d1;
        const auto v_6 = u16(v_4 + v_4 + v_5);
        const u32 d0_8 = d0_7 + d0_7;
        const u32 d0_9 = carry_3 ? d0_8 : (d0_8 & 0xFFFF0000U) | u16(d0_8 + 1U);
        const u32 v_7 = carries<32>(d0_9, d0_9) ? 1U : 0U;
        const u32 d3_7 = d3_6 + d3_6 + (((v_6 + v_6 + v_7) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_4 = d3_7 < d1;
        const u32 d3_8 = carry_4 ? d3_7 : d3_7 - d1;
        const auto v_8 = u16(v_6 + v_6 + v_7);
        const u32 d0_10 = d0_9 + d0_9;
        const u32 d0_11 = carry_4 ? d0_10 : (d0_10 & 0xFFFF0000U) | u16(d0_10 + 1U);
        const u32 v_9 = carries<32>(d0_11, d0_11) ? 1U : 0U;
        const u32 d3_9 = d3_8 + d3_8 + (((v_8 + v_8 + v_9) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_5 = d3_9 < d1;
        const u32 d3_10 = carry_5 ? d3_9 : d3_9 - d1;
        const auto v_10 = u16(v_8 + v_8 + v_9);
        const u32 d0_12 = d0_11 + d0_11;
        const u32 d0_13 = carry_5 ? d0_12 : (d0_12 & 0xFFFF0000U) | u16(d0_12 + 1U);
        const u32 v_11 = carries<32>(d0_13, d0_13) ? 1U : 0U;
        const u32 d3_11 = d3_10 + d3_10 + (((v_10 + v_10 + v_11) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_6 = d3_11 < d1;
        const u32 d3_12 = carry_6 ? d3_11 : d3_11 - d1;
        const auto v_12 = u16(v_10 + v_10 + v_11);
        const u32 d0_14 = d0_13 + d0_13;
        const u32 d0_15 = carry_6 ? d0_14 : (d0_14 & 0xFFFF0000U) | u16(d0_14 + 1U);
        const u32 v_13 = carries<32>(d0_15, d0_15) ? 1U : 0U;
        const u32 d3_13 = d3_12 + d3_12 + (((v_12 + v_12 + v_13) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_7 = d3_13 < d1;
        const u32 d3_14 = carry_7 ? d3_13 : d3_13 - d1;
        const auto v_14 = u16(v_12 + v_12 + v_13);
        const u32 d0_16 = d0_15 + d0_15;
        const u32 d0_17 = carry_7 ? d0_16 : (d0_16 & 0xFFFF0000U) | u16(d0_16 + 1U);
        const u32 v_15 = carries<32>(d0_17, d0_17) ? 1U : 0U;
        const u32 d3_15 = d3_14 + d3_14 + (((v_14 + v_14 + v_15) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_8 = d3_15 < d1;
        const u32 d3_16 = carry_8 ? d3_15 : d3_15 - d1;
        const auto v_16 = u16(v_14 + v_14 + v_15);
        const u32 d0_18 = d0_17 + d0_17;
        const u32 d0_19 = carry_8 ? d0_18 : (d0_18 & 0xFFFF0000U) | u16(d0_18 + 1U);
        const u32 v_17 = carries<32>(d0_19, d0_19) ? 1U : 0U;
        const u32 d3_17 = d3_16 + d3_16 + (((v_16 + v_16 + v_17) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_9 = d3_17 < d1;
        const u32 d3_18 = carry_9 ? d3_17 : d3_17 - d1;
        const auto v_18 = u16(v_16 + v_16 + v_17);
        const u32 d0_20 = d0_19 + d0_19;
        const u32 d0_21 = carry_9 ? d0_20 : (d0_20 & 0xFFFF0000U) | u16(d0_20 + 1U);
        const u32 v_19 = carries<32>(d0_21, d0_21) ? 1U : 0U;
        const u32 d3_19 = d3_18 + d3_18 + (((v_18 + v_18 + v_19) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_10 = d3_19 < d1;
        const u32 d3_20 = carry_10 ? d3_19 : d3_19 - d1;
        const auto v_20 = u16(v_18 + v_18 + v_19);
        const u32 d0_22 = d0_21 + d0_21;
        const u32 d0_23 = carry_10 ? d0_22 : (d0_22 & 0xFFFF0000U) | u16(d0_22 + 1U);
        const u32 v_21 = carries<32>(d0_23, d0_23) ? 1U : 0U;
        const u32 d3_21 = d3_20 + d3_20 + (((v_20 + v_20 + v_21) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_11 = d3_21 < d1;
        const u32 d3_22 = carry_11 ? d3_21 : d3_21 - d1;
        const auto v_22 = u16(v_20 + v_20 + v_21);
        const u32 d0_24 = d0_23 + d0_23;
        const u32 d0_25 = carry_11 ? d0_24 : (d0_24 & 0xFFFF0000U) | u16(d0_24 + 1U);
        const u32 v_23 = carries<32>(d0_25, d0_25) ? 1U : 0U;
        const u32 d3_23 = d3_22 + d3_22 + (((v_22 + v_22 + v_23) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_12 = d3_23 < d1;
        const u32 d3_24 = carry_12 ? d3_23 : d3_23 - d1;
        const auto v_24 = u16(v_22 + v_22 + v_23);
        const u32 d0_26 = d0_25 + d0_25;
        const u32 d0_27 = carry_12 ? d0_26 : (d0_26 & 0xFFFF0000U) | u16(d0_26 + 1U);
        const u32 v_25 = carries<32>(d0_27, d0_27) ? 1U : 0U;
        const u32 d3_25 = d3_24 + d3_24 + (((v_24 + v_24 + v_25) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_13 = d3_25 < d1;
        const u32 d3_26 = carry_13 ? d3_25 : d3_25 - d1;
        const auto v_26 = u16(v_24 + v_24 + v_25);
        const u32 d0_28 = d0_27 + d0_27;
        const u32 d0_29 = carry_13 ? d0_28 : (d0_28 & 0xFFFF0000U) | u16(d0_28 + 1U);
        const u32 v_27 = carries<32>(d0_29, d0_29) ? 1U : 0U;
        const u32 d3_27 = d3_26 + d3_26 + (((v_26 + v_26 + v_27) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_14 = d3_27 < d1;
        const u32 d3_28 = carry_14 ? d3_27 : d3_27 - d1;
        const auto v_28 = u16(v_26 + v_26 + v_27);
        const u32 d0_30 = d0_29 + d0_29;
        const u32 d0_31 = carry_14 ? d0_30 : (d0_30 & 0xFFFF0000U) | u16(d0_30 + 1U);
        const u32 v_29 = carries<32>(d0_31, d0_31) ? 1U : 0U;
        const u32 d3_29 = d3_28 + d3_28 + (((v_28 + v_28 + v_29) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_15 = d3_29 < d1;
        const u32 d3_30 = carry_15 ? d3_29 : d3_29 - d1;
        const auto v_30 = u16(v_28 + v_28 + v_29);
        const u32 d0_32 = d0_31 + d0_31;
        const u32 d0_33 = carry_15 ? d0_32 : (d0_32 & 0xFFFF0000U) | u16(d0_32 + 1U);
        const u32 v_31 = carries<32>(d0_33, d0_33) ? 1U : 0U;
        const u32 d3_31 = d3_30 + d3_30 + (((v_30 + v_30 + v_31) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_16 = d3_31 < d1;
        const u32 d3_32 = carry_16 ? d3_31 : d3_31 - d1;
        const auto v_32 = u16(v_30 + v_30 + v_31);
        const u32 d0_34 = d0_33 + d0_33;
        const u32 d0_35 = carry_16 ? d0_34 : (d0_34 & 0xFFFF0000U) | u16(d0_34 + 1U);
        const u32 v_33 = carries<32>(d0_35, d0_35) ? 1U : 0U;
        const u32 d3_33 = d3_32 + d3_32 + (((v_32 + v_32 + v_33) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_17 = d3_33 < d1;
        const u32 d3_34 = carry_17 ? d3_33 : d3_33 - d1;
        const auto v_34 = u16(v_32 + v_32 + v_33);
        const u32 d0_36 = d0_35 + d0_35;
        const u32 d0_37 = carry_17 ? d0_36 : (d0_36 & 0xFFFF0000U) | u16(d0_36 + 1U);
        const u32 v_35 = carries<32>(d0_37, d0_37) ? 1U : 0U;
        const u32 d3_35 = d3_34 + d3_34 + (((v_34 + v_34 + v_35) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_18 = d3_35 < d1;
        const u32 d3_36 = carry_18 ? d3_35 : d3_35 - d1;
        const auto v_36 = u16(v_34 + v_34 + v_35);
        const u32 d0_38 = d0_37 + d0_37;
        const u32 d0_39 = carry_18 ? d0_38 : (d0_38 & 0xFFFF0000U) | u16(d0_38 + 1U);
        const u32 v_37 = carries<32>(d0_39, d0_39) ? 1U : 0U;
        const u32 d3_37 = d3_36 + d3_36 + (((v_36 + v_36 + v_37) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_19 = d3_37 < d1;
        const u32 d3_38 = carry_19 ? d3_37 : d3_37 - d1;
        const auto v_38 = u16(v_36 + v_36 + v_37);
        const u32 d0_40 = d0_39 + d0_39;
        const u32 d0_41 = carry_19 ? d0_40 : (d0_40 & 0xFFFF0000U) | u16(d0_40 + 1U);
        const u32 v_39 = carries<32>(d0_41, d0_41) ? 1U : 0U;
        const u32 d3_39 = d3_38 + d3_38 + (((v_38 + v_38 + v_39) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_20 = d3_39 < d1;
        const u32 d3_40 = carry_20 ? d3_39 : d3_39 - d1;
        const auto v_40 = u16(v_38 + v_38 + v_39);
        const u32 d0_42 = d0_41 + d0_41;
        const u32 d0_43 = carry_20 ? d0_42 : (d0_42 & 0xFFFF0000U) | u16(d0_42 + 1U);
        const u32 v_41 = carries<32>(d0_43, d0_43) ? 1U : 0U;
        const u32 d3_41 = d3_40 + d3_40 + (((v_40 + v_40 + v_41) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_21 = d3_41 < d1;
        const u32 d3_42 = carry_21 ? d3_41 : d3_41 - d1;
        const auto v_42 = u16(v_40 + v_40 + v_41);
        const u32 d0_44 = d0_43 + d0_43;
        const u32 d0_45 = carry_21 ? d0_44 : (d0_44 & 0xFFFF0000U) | u16(d0_44 + 1U);
        const u32 v_43 = carries<32>(d0_45, d0_45) ? 1U : 0U;
        const u32 d3_43 = d3_42 + d3_42 + (((v_42 + v_42 + v_43) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_22 = d3_43 < d1;
        const u32 d3_44 = carry_22 ? d3_43 : d3_43 - d1;
        const auto v_44 = u16(v_42 + v_42 + v_43);
        const u32 d0_46 = d0_45 + d0_45;
        const u32 d0_47 = carry_22 ? d0_46 : (d0_46 & 0xFFFF0000U) | u16(d0_46 + 1U);
        const u32 v_45 = carries<32>(d0_47, d0_47) ? 1U : 0U;
        const u32 d3_45 = d3_44 + d3_44 + (((v_44 + v_44 + v_45) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_23 = d3_45 < d1;
        const u32 d3_46 = carry_23 ? d3_45 : d3_45 - d1;
        const auto v_46 = u16(v_44 + v_44 + v_45);
        const u32 d0_48 = d0_47 + d0_47;
        const u32 d0_49 = carry_23 ? d0_48 : (d0_48 & 0xFFFF0000U) | u16(d0_48 + 1U);
        const u32 v_47 = carries<32>(d0_49, d0_49) ? 1U : 0U;
        const u32 d3_47 = d3_46 + d3_46 + (((v_46 + v_46 + v_47) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_24 = d3_47 < d1;
        const u32 d3_48 = carry_24 ? d3_47 : d3_47 - d1;
        const auto v_48 = u16(v_46 + v_46 + v_47);
        const u32 d0_50 = d0_49 + d0_49;
        const u32 d0_51 = carry_24 ? d0_50 : (d0_50 & 0xFFFF0000U) | u16(d0_50 + 1U);
        const u32 v_49 = carries<32>(d0_51, d0_51) ? 1U : 0U;
        const u32 d3_49 = d3_48 + d3_48 + (((v_48 + v_48 + v_49) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_25 = d3_49 < d1;
        const u32 d3_50 = carry_25 ? d3_49 : d3_49 - d1;
        const auto v_50 = u16(v_48 + v_48 + v_49);
        const u32 d0_52 = d0_51 + d0_51;
        const u32 d0_53 = carry_25 ? d0_52 : (d0_52 & 0xFFFF0000U) | u16(d0_52 + 1U);
        const u32 v_51 = carries<32>(d0_53, d0_53) ? 1U : 0U;
        const u32 d3_51 = d3_50 + d3_50 + (((v_50 + v_50 + v_51) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_26 = d3_51 < d1;
        const u32 d3_52 = carry_26 ? d3_51 : d3_51 - d1;
        const auto v_52 = u16(v_50 + v_50 + v_51);
        const u32 d0_54 = d0_53 + d0_53;
        const u32 d0_55 = carry_26 ? d0_54 : (d0_54 & 0xFFFF0000U) | u16(d0_54 + 1U);
        const u32 v_53 = carries<32>(d0_55, d0_55) ? 1U : 0U;
        const u32 d3_53 = d3_52 + d3_52 + (((v_52 + v_52 + v_53) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_27 = d3_53 < d1;
        const u32 d3_54 = carry_27 ? d3_53 : d3_53 - d1;
        const auto v_54 = u16(v_52 + v_52 + v_53);
        const u32 d0_56 = d0_55 + d0_55;
        const u32 d0_57 = carry_27 ? d0_56 : (d0_56 & 0xFFFF0000U) | u16(d0_56 + 1U);
        const u32 v_55 = carries<32>(d0_57, d0_57) ? 1U : 0U;
        const u32 d3_55 = d3_54 + d3_54 + (((v_54 + v_54 + v_55) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_28 = d3_55 < d1;
        const u32 d3_56 = carry_28 ? d3_55 : d3_55 - d1;
        const auto v_56 = u16(v_54 + v_54 + v_55);
        const u32 d0_58 = d0_57 + d0_57;
        const u32 d0_59 = carry_28 ? d0_58 : (d0_58 & 0xFFFF0000U) | u16(d0_58 + 1U);
        const u32 v_57 = carries<32>(d0_59, d0_59) ? 1U : 0U;
        const u32 d3_57 = d3_56 + d3_56 + (((v_56 + v_56 + v_57) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_29 = d3_57 < d1;
        const u32 d3_58 = carry_29 ? d3_57 : d3_57 - d1;
        const auto v_58 = u16(v_56 + v_56 + v_57);
        const u32 d0_60 = d0_59 + d0_59;
        const u32 d0_61 = carry_29 ? d0_60 : (d0_60 & 0xFFFF0000U) | u16(d0_60 + 1U);
        const u32 v_59 = carries<32>(d0_61, d0_61) ? 1U : 0U;
        const u32 d3_59 = d3_58 + d3_58 + (((v_58 + v_58 + v_59) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_30 = d3_59 < d1;
        const u32 d3_60 = carry_30 ? d3_59 : d3_59 - d1;
        const auto v_60 = u16(v_58 + v_58 + v_59);
        const u32 d0_62 = d0_61 + d0_61;
        const u32 d0_63 = carry_30 ? d0_62 : (d0_62 & 0xFFFF0000U) | u16(d0_62 + 1U);
        const u32 v_61 = carries<32>(d0_63, d0_63) ? 1U : 0U;
        const u32 d3_61 = d3_60 + d3_60 + (((v_60 + v_60 + v_61) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_31 = d3_61 < d1;
        const u32 d3_62 = carry_31 ? d3_61 : d3_61 - d1;
        const auto v_62 = u16(v_60 + v_60 + v_61);
        const u32 d0_64 = d0_63 + d0_63;
        const u32 d0_65 = carry_31 ? d0_64 : (d0_64 & 0xFFFF0000U) | u16(d0_64 + 1U);
        const u32 v_63 = carries<32>(d0_65, d0_65) ? 1U : 0U;
        const u32 d3_63 = d3_62 + d3_62 + (((v_62 + v_62 + v_63) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_32 = d3_63 < d1;
        const u32 d3_64 = carry_32 ? d3_63 : d3_63 - d1;
        const auto v_64 = u16(v_62 + v_62 + v_63);
        const u32 d0_66 = d0_65 + d0_65;
        const u32 d0_67 = carry_32 ? d0_66 : (d0_66 & 0xFFFF0000U) | u16(d0_66 + 1U);
        const u32 v_65 = carries<32>(d0_67, d0_67) ? 1U : 0U;
        const u32 d3_65 = d3_64 + d3_64 + (((v_64 + v_64 + v_65) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_33 = d3_65 < d1;
        const u32 d3_66 = carry_33 ? d3_65 : d3_65 - d1;
        const auto v_66 = u16(v_64 + v_64 + v_65);
        const u32 d0_68 = d0_67 + d0_67;
        const u32 d0_69 = carry_33 ? d0_68 : (d0_68 & 0xFFFF0000U) | u16(d0_68 + 1U);
        const u32 v_67 = carries<32>(d0_69, d0_69) ? 1U : 0U;
        const u32 d3_67 = d3_66 + d3_66 + (((v_66 + v_66 + v_67) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_34 = d3_67 < d1;
        const u32 d3_68 = carry_34 ? d3_67 : d3_67 - d1;
        const auto v_68 = u16(v_66 + v_66 + v_67);
        const u32 d0_70 = d0_69 + d0_69;
        const u32 d0_71 = carry_34 ? d0_70 : (d0_70 & 0xFFFF0000U) | u16(d0_70 + 1U);
        const u32 v_69 = carries<32>(d0_71, d0_71) ? 1U : 0U;
        const u32 d3_69 = d3_68 + d3_68 + (((v_68 + v_68 + v_69) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_35 = d3_69 < d1;
        const u32 d3_70 = carry_35 ? d3_69 : d3_69 - d1;
        const auto v_70 = u16(v_68 + v_68 + v_69);
        const u32 d0_72 = d0_71 + d0_71;
        const u32 d0_73 = carry_35 ? d0_72 : (d0_72 & 0xFFFF0000U) | u16(d0_72 + 1U);
        const u32 v_71 = carries<32>(d0_73, d0_73) ? 1U : 0U;
        const u32 d3_71 = d3_70 + d3_70 + (((v_70 + v_70 + v_71) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_36 = d3_71 < d1;
        const u32 d3_72 = carry_36 ? d3_71 : d3_71 - d1;
        const auto v_72 = u16(v_70 + v_70 + v_71);
        const u32 d0_74 = d0_73 + d0_73;
        const u32 d0_75 = carry_36 ? d0_74 : (d0_74 & 0xFFFF0000U) | u16(d0_74 + 1U);
        const u32 v_73 = carries<32>(d0_75, d0_75) ? 1U : 0U;
        const u32 d3_73 = d3_72 + d3_72 + (((v_72 + v_72 + v_73) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_37 = d3_73 < d1;
        const u32 d3_74 = carry_37 ? d3_73 : d3_73 - d1;
        const auto v_74 = u16(v_72 + v_72 + v_73);
        const u32 d0_76 = d0_75 + d0_75;
        const u32 d0_77 = carry_37 ? d0_76 : (d0_76 & 0xFFFF0000U) | u16(d0_76 + 1U);
        const u32 v_75 = carries<32>(d0_77, d0_77) ? 1U : 0U;
        const u32 d3_75 = d3_74 + d3_74 + (((v_74 + v_74 + v_75) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_38 = d3_75 < d1;
        const u32 d3_76 = carry_38 ? d3_75 : d3_75 - d1;
        const auto v_76 = u16(v_74 + v_74 + v_75);
        const u32 d0_78 = d0_77 + d0_77;
        const u32 d0_79 = carry_38 ? d0_78 : (d0_78 & 0xFFFF0000U) | u16(d0_78 + 1U);
        const u32 v_77 = carries<32>(d0_79, d0_79) ? 1U : 0U;
        const u32 d3_77 = d3_76 + d3_76 + (((v_76 + v_76 + v_77) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_39 = d3_77 < d1;
        const u32 d3_78 = carry_39 ? d3_77 : d3_77 - d1;
        const auto v_78 = u16(v_76 + v_76 + v_77);
        const u32 d0_80 = d0_79 + d0_79;
        const u32 d0_81 = carry_39 ? d0_80 : (d0_80 & 0xFFFF0000U) | u16(d0_80 + 1U);
        const u32 v_79 = carries<32>(d0_81, d0_81) ? 1U : 0U;
        const u32 d3_79 = d3_78 + d3_78 + (((v_78 + v_78 + v_79) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_40 = d3_79 < d1;
        const u32 d3_80 = carry_40 ? d3_79 : d3_79 - d1;
        const auto v_80 = u16(v_78 + v_78 + v_79);
        const u32 d0_82 = d0_81 + d0_81;
        const u32 d0_83 = carry_40 ? d0_82 : (d0_82 & 0xFFFF0000U) | u16(d0_82 + 1U);
        const u32 v_81 = carries<32>(d0_83, d0_83) ? 1U : 0U;
        const u32 d3_81 = d3_80 + d3_80 + (((v_80 + v_80 + v_81) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_41 = d3_81 < d1;
        const u32 d3_82 = carry_41 ? d3_81 : d3_81 - d1;
        const auto v_82 = u16(v_80 + v_80 + v_81);
        const u32 d0_84 = d0_83 + d0_83;
        const u32 d0_85 = carry_41 ? d0_84 : (d0_84 & 0xFFFF0000U) | u16(d0_84 + 1U);
        const u32 v_83 = carries<32>(d0_85, d0_85) ? 1U : 0U;
        const u32 d3_83 = d3_82 + d3_82 + (((v_82 + v_82 + v_83) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_42 = d3_83 < d1;
        const u32 d3_84 = carry_42 ? d3_83 : d3_83 - d1;
        const auto v_84 = u16(v_82 + v_82 + v_83);
        const u32 d0_86 = d0_85 + d0_85;
        const u32 d0_87 = carry_42 ? d0_86 : (d0_86 & 0xFFFF0000U) | u16(d0_86 + 1U);
        const u32 v_85 = carries<32>(d0_87, d0_87) ? 1U : 0U;
        const u32 d3_85 = d3_84 + d3_84 + (((v_84 + v_84 + v_85) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_43 = d3_85 < d1;
        const u32 d3_86 = carry_43 ? d3_85 : d3_85 - d1;
        const auto v_86 = u16(v_84 + v_84 + v_85);
        const u32 d0_88 = d0_87 + d0_87;
        const u32 d0_89 = carry_43 ? d0_88 : (d0_88 & 0xFFFF0000U) | u16(d0_88 + 1U);
        const u32 v_87 = carries<32>(d0_89, d0_89) ? 1U : 0U;
        const u32 d3_87 = d3_86 + d3_86 + (((v_86 + v_86 + v_87) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_44 = d3_87 < d1;
        const u32 d3_88 = carry_44 ? d3_87 : d3_87 - d1;
        const auto v_88 = u16(v_86 + v_86 + v_87);
        const u32 d0_90 = d0_89 + d0_89;
        const u32 d0_91 = carry_44 ? d0_90 : (d0_90 & 0xFFFF0000U) | u16(d0_90 + 1U);
        const u32 v_89 = carries<32>(d0_91, d0_91) ? 1U : 0U;
        const u32 d3_89 = d3_88 + d3_88 + (((v_88 + v_88 + v_89) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_45 = d3_89 < d1;
        const u32 d3_90 = carry_45 ? d3_89 : d3_89 - d1;
        const auto v_90 = u16(v_88 + v_88 + v_89);
        const u32 d0_92 = d0_91 + d0_91;
        const u32 d0_93 = carry_45 ? d0_92 : (d0_92 & 0xFFFF0000U) | u16(d0_92 + 1U);
        const u32 v_91 = carries<32>(d0_93, d0_93) ? 1U : 0U;
        const u32 d3_91 = d3_90 + d3_90 + (((v_90 + v_90 + v_91) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_46 = d3_91 < d1;
        const u32 d3_92 = carry_46 ? d3_91 : d3_91 - d1;
        const auto v_92 = u16(v_90 + v_90 + v_91);
        const u32 d0_94 = d0_93 + d0_93;
        const u32 d0_95 = carry_46 ? d0_94 : (d0_94 & 0xFFFF0000U) | u16(d0_94 + 1U);
        const u32 v_93 = carries<32>(d0_95, d0_95) ? 1U : 0U;
        const u32 d3_93 = d3_92 + d3_92 + (((v_92 + v_92 + v_93) & 0x10000U) != 0U ? 1U : 0U);
        const auto carry_47 = d3_93 < d1;
        const u32 d3_94 = carry_47 ? d3_93 : d3_93 - d1;
        const auto v_94 = u16(v_92 + v_92 + v_93);
        const u32 d0_96 = d0_95 + d0_95;
        const u32 d0_97 = carry_47 ? d0_96 : (d0_96 & 0xFFFF0000U) | u16(d0_96 + 1U);
        const u32 d0_98 = d0_97 + d0_97;
        d0_2 = d3_94 + d3_94 + (((v_94 + v_94 + (carries<32>(d0_97, d0_97) ? 1U : 0U)) & 0x10000U) != 0U ? 1U : 0U) < d1 ? d0_98 : (d0_98 & 0xFFFF0000U) | u16(d0_98 + 1U);
    }
    return d0_2;
}

// P1 0x0B2DA8..0x0B2DCF, routine
u32 CampaignActor::f_0B2DA8(u32 d0, u32 d1) {
    const auto flag = s32(d0) >= 0;
    const auto flag_2 = s32(d1) >= 0;
    const auto d7 = u8(flag ? 0U : u32(u8(~0U)));
    const u32 d0_2 = f_0B2A8E(flag ? d0 : 0U - d0, flag_2 ? d1 : 0U - d1);
    return (flag_2 ? d7 : u8(~d7)) == 0U ? d0_2 : 0U - d0_2;
}

}  // namespace mslug2::recomp
