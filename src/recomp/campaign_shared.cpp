// Generated from the original code by the drafting tool described in docs/reconstruction.md ("Later missions"), then
// compared with MAME state by state.
// Routines that belong to more than one mission.
#include "campaign_actor.h"
#include "mslug2/recomp/game_picture.h"

#include <bit>

namespace mslug2::recomp {

// P1 0x000DE6..0x000E63, routine
bool CampaignActor::f_000DE6(u16 d0, u16 d1, u16 d2, u16 d3, u32 a0, u32 a1) {
    const auto v = u16(d1 + r16(a0 + 2U));
    const auto v_2 = u16(d2 + r16(a1) - (d0 + r16(a0)));
    const auto v_3 = u16(d3 + r16(a1 + 2U));
    if (s16(v_2) < 0) {
        if (s16(v_2 + r16(a1 + 4U)) < 0) return false;
        const auto v_4 = u16(v_3 - v);
        if (s16(v_4) < 0) {
            if (s16(v_4 + r16(a1 + 6U)) >= 0) return true;
            return false;
        }
        if (s16(v_4 - r16(a0 + 6U)) < 0) return true;
        return false;
    }
    if (s16(v_2 - r16(a0 + 4U)) >= 0) return false;
    const auto v_5 = u16(v_3 - v);
    if (s16(v_5) < 0) {
        if (s16(v_5 + r16(a1 + 6U)) >= 0) return true;
        return false;
    }
    if (s16(v_5 - r16(a0 + 6U)) < 0) return true;
    return false;
}

// P1 0x0013EA..0x0013F9, routine
u8 CampaignActor::f_0013EA() {
    return r8((r8(0x10FD8CU) & 7U) + 0x13E2U);
}

// P1 0x00170E..0x001719, routine
u16 CampaignActor::f_00170E() {
    return u16(u8(r8(0x10008BU) + r8(0x10008AU)));
}

// P1 0x00171A..0x001727, routine
void CampaignActor::f_00171A() {
    w16(0x10000EU, 0U);
    w16(0x101110U, 0U);
}

// P1 0x001746..0x00174F, routine
void CampaignActor::f_001746() {
    w8(0x101098U, 0xFFU);
}

// P1 0x001750..0x001757, routine
void CampaignActor::f_001750() {
    w8(0x101098U, 0U);
}

// P1 0x00214A..0x00214F, state
void CampaignActor::f_00214A() {
    w16(0x105AD2U, r16(0x105AD2U) + 1U);
}

// P1 0x0022B4..0x0022C1, routine
bool CampaignActor::f_0022B4() {
    return word(0x10U) < r16(lng(8U) + 0x10U);
}

// P1 0x0022C2..0x0022D3, routine
auto CampaignActor::f_0022C2() -> R0022C2 {
    const auto a0 = lng(0xCU);
    if (a0 == 0U) return {a0, true};
    const auto carry = f_0022D4(a0);
    return {a0, carry};
}

// P1 0x0022D4..0x0022E3, routine
bool CampaignActor::f_0022D4(u32 a0) {
    const auto v = r32(a0);
    // `r.cycles` here and below: the 68000's cycles through the RTS, but not the caller's JSR.
    r.cycles += v == 0x214AU ? 30U + 16U : 32U + 20U + 16U;
    return v == 0x214AU ? v < 0x214AU : true;
}

// P1 0x002410..0x002433, routine
void CampaignActor::f_002410(u32 a0) {
    if (word(0x10U) != 0U) {
        fail("trap");
        return;
    }
    if (r16(a0 + 0x10U) != 0U) {
        fail("trap");
        return;
    }
    const auto self = std::exchange(a, a0);
    free_children();
    a = self;
}

// P1 0x002584..0x00259B, routine
u8 CampaignActor::f_002584() {
    const auto got = can_start(0U);
    const auto d0 = u8(u16(0U & 1U));
    const auto zero = !got;
    const auto d7 = u8(zero ? 0U : u32(u8(shl(1U, d0 & 0x1FU))));
    const auto got_2 = can_start(1U);
    const auto d0_2 = u8(u16(1U & 1U));
    const auto zero_2 = !got_2;
    return zero_2 ? d7 : u8(d7 | shl(1U, d0_2 & 0x1FU));
}

// P1 0x0025DA..0x002623, routine
void CampaignActor::f_0025DA(u8 d0) {
    if (d0 < 0x20U) {
        if (d0 == r8(0x105AFCU)) return;
        w8(0x105AFCU, d0);
    }
    const auto v = r16(0x105AFAU);
    w8(s16(v) + 0x105AD8U, d0);
    const u32 v_2 = (v + 1U) & 0x1FU;
    if (u16(v_2) == r16(0x105AF8U)) {
        w8(0x105AFCU, 0xFFU);
        return;
    }
    w16(0x105AFAU, v_2);
}

// P1 0x002750..0x002755, routine
void CampaignActor::f_002750() {
    f_0025DA(u8(6U));
}

// P1 0x002756..0x00275B, routine
void CampaignActor::f_002756() {
    f_0025DA(u8(5U));
}

// P1 0x002790..0x002799, routine
void CampaignActor::f_002790(u8 d0) {
    f_0025DA(u8(0xAU));
    f_0025DA(u8((d0 + 0x20U) | (carries<8>(d0, 0x20U) ? 0xFFU : 0U)));
}

// P1 0x002A18..0x002A37, routine
void CampaignActor::f_002A18(u16 d0, u32 a0, u32 a1) {
    if (false) {
        fail("trap");
        return;
    }
    w32(a0, a1);
    w16(a0 + 4U, 0U);
    w16(a0 + 6U, d0);
    w8(0x105B07U, 0U);
}

// P1 0x002DD6..0x002DFF, routine
auto CampaignActor::f_002DD6() -> R002DD6 {
    const auto a0 = lng(0xCU);
    const auto v = u32(r8(a0 + 0x5AU));
    if (u8(v) == 0U) return {a0, false};
    const u8 d0 = s8(v) < 0 ? u8(v) : u8(v + 1U);
    byte(0x5AU) = d0;
    if ((d0 & 1U) != 0U) return {a0, false};
    return {a0, true};
}

// P1 0x002E7C..0x002EA5, routine
void CampaignActor::f_002E7C(u32 a0) {
    w32(a0 + 0x10U, 0U);
    w32(a0, 0U);
    w32(a0 + 4U, 0U);
    w32(a0 + 8U, 0U);
    w32(a0 + 0xCU, 0U);
    w32(a0 + 0x14U, 0U);
    w32(a0 + 0x18U, 0U);
    w32(a0 + 0x1CU, 0U);
    w32(a0 + 0x20U, 0U);
    w16(a0 + 0x24U, 0U);
}

// P1 0x002EA6..0x002EA9, routine
void CampaignActor::f_002EA6(u16 d0, u16 d1, u32 a1) {
    f_002EAA(d0, d1, a + 0x28U, a1);
}

// P1 0x002EAA..0x002EC3, routine
auto CampaignActor::f_002EAA(u16 d0, u16 d1, u32 a0, u32 a1) -> R002EAA {
    w32(a0 + 0x10U, a1);
    w32(a0, u32(d0) << 16);
    w32(a0 + 4U, u32(d1) << 16);
    w16(a0 + 0x24U, 0U);
    const auto got = refresh_node(a0);
    const auto d0_2 = u32(got.x);
    const auto d2 = u32(was_x);
    const auto d3 = u32(was_y);
    return {d0_2, d2, d3};
}

// P1 0x002F5A..0x002F9B, routine
auto CampaignActor::f_002F5A(u32 d0, u32 d1, u32 d2, u32 d3, u32 a0, u32 a1) -> R002F5A {
    if (a0 == a1) return {d0, d1, d2, d3};
    const u32 d2_2 = d2 + d0;
    const u32 d3_2 = d3 + d1;
    u32 d0_2{};
    u32 d1_2{};
    u32 d2_3{};
    u32 d3_3{};
    if (a0 == 0U) {
        d0_2 = d0;
        d1_2 = d1;
        d2_3 = d2_2;
        d3_3 = d3_2;
    } else {
        d0_2 = d0 + r32(a0 + 0x1CU);
        d1_2 = d1 + r32(a0 + 0x20U);
        d2_3 = d2_2 + r32(a0 + 0x14U);
        d3_3 = d3_2 + r32(a0 + 0x18U);
    }
    u32 d0_3{};
    u32 d2_4{};
    u32 d1_3{};
    u32 d3_4{};
    if (a1 == 0U) {
        d0_3 = d0_2;
        d2_4 = d2_3;
        d1_3 = d1_2;
        d3_4 = d3_3;
    } else {
        d0_3 = d0_2 - r32(a1 + 0x1CU);
        d2_4 = d2_3 - r32(a1 + 0x14U);
        d1_3 = d1_2 - r32(a1 + 0x20U);
        d3_4 = d3_3 - r32(a1 + 0x18U);
    }
    return {d0_3, d1_3, d2_4 - d0_3, d3_4 - d1_3};
}

// P1 0x002F9C..0x002FA9, routine
void CampaignActor::f_002F9C(u32 a0) {
    w8(a0 + 0x13U, byte(0x13U) & 3U);
}

// P1 0x002FAA..0x002FC5, routine
u32 CampaignActor::f_002FAA() {
    const auto a0 = lng(0xCU);
    byte(0x13U) = u8(0U | (r8(a0 + 0x13U) & 3U));
    return a0;
}

// P1 0x00305A..0x003075, routine
void CampaignActor::f_00305A() {
    const auto got = f_002F5A(lng(0x28U), lng(0x2CU), lng(0x30U), lng(0x34U), lng(0x38U), 0x10E76AU);
    const u32 d0 = got.d0;
    const u32 d1 = got.d1;
    const u32 d2 = got.d2;
    const u32 d3 = got.d3;
    lng(0x28U, d0);
    lng(0x2CU, d1);
    lng(0x30U, d2);
    lng(0x34U, d3);
    lng(0x38U, 0x10E76AU);
    refresh();
}

// P1 0x003076..0x003083, routine
void CampaignActor::f_003076(u16 d0, u16 d1) {
    f_002EA6(d0, d1, lng(0xCU) + 0x28U);
}

// P1 0x003084..0x003093, routine
auto CampaignActor::f_003084(u16 d0, u16 d1) -> R003084 {
    return {u16(d0 + r16(0x10E77EU)), u16(d1 + r16(0x10E782U))};
}

// P1 0x003094..0x0030B1, routine
u16 CampaignActor::f_003094() {
    const auto v = word(0x64U);
    u16 d0{};
    if ((v & 0xF000U) != 0x8000U) {
        d0 = v;
    } else {
        const auto v_2 = u16(v - word(0x40U));
        word(0x1EU, v_2);
        d0 = v_2;
    }
    return d0;
}

// P1 0x0031F2..0x003237, routine
bool CampaignActor::f_0031F2(u8 d0) {
    const u32 a0 = f_09F192(d0);
    if ((r16(a0) & 2U) == 0U) return false;
    const u32 a0_2 = d0 != 0U ? 0x10153CU : 0x101494U;
    const auto carry = f_0022D4(a0_2);
    if (!carry || (r8(a0_2 + 0x13U) & 0x40U) == 0U) return false;
    return true;
}

// P1 0x003238..0x003281, routine
bool CampaignActor::f_003238(u32 a0) {
    if (a0 != 0x101494U && a0 != 0x10153CU) return false;
    if (!f_0022D4(a0)) return false;
    const u32 a0_2 = f_09F192(u8(r16(a0 + 0x6EU)));
    if ((r8(a0 + 0x13U) & 0x40U) == 0U || (r16(a0_2) & 2U) == 0U) return false;
    return true;
}

// P1 0x003282..0x003289, routine
auto CampaignActor::f_003282(u8 d0) -> R003282 {
    const auto got = f_0032A8(d0);
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (!carry) return {a0, false};
    const auto carry_2 = f_00328A(a0);
    return {a0, carry_2};
}

// P1 0x00328A..0x00329F, routine
bool CampaignActor::f_00328A(u32 a0) {
    if ((r8(a0 + 0x13U) & 0x40U) != 0U) return false;
    return true;
}

// P1 0x0032A0..0x0032A7, routine
bool CampaignActor::f_0032A0(u32 a0) {
    if (!f_0032BC(a0).carry) return false;
    return f_00328A(a0);
}

// P1 0x0032A8..0x0032BB, routine
auto CampaignActor::f_0032A8(u8 d0) -> R0032A8 {
    r.cycles += 24U + (d0 == 0U ? 10U : 12U + 8U);
    if (d0 == 0U) {
        const auto got = f_0032BC(0x101494U);
        const u8 d0_2 = got.d0;
        const auto carry = got.carry;
        return {d0_2, 0x101494U, carry};
    }
    const auto got_2 = f_0032BC(0x10153CU);
    const u8 d0_3 = got_2.d0;
    const auto carry_2 = got_2.carry;
    return {d0_3, 0x10153CU, carry_2};
}

// P1 0x0032BC..0x00330B, routine
auto CampaignActor::f_0032BC(u32 a0) -> R0032BC {
    const bool first = a0 == 0x101494U;
    r.cycles += (first ? 24U : 26U + (a0 == 0x10153CU ? 26U : 24U)) + (first ? 28U : 30U + 4U) + 36U;
    if (a0 != 0x101494U && a0 != 0x10153CU) return {u8(a0 == 0x101494U ? 0U : 1U), false};
    const auto carry = f_0022D4(a0);
    r.cycles += !carry ? 30U : 32U + ((r8(a0 + 0x14U) & 0x80U) != 0U ? 26U : 28U);
    if (!carry || (r8(a0 + 0x14U) & 0x80U) != 0U) return {u8(a0 == 0x101494U ? 0U : 1U), false};
    return {u8(a0 == 0x101494U ? 0U : 1U), true};
}

// P1 0x003360..0x0033A1, routine
auto CampaignActor::f_003360() -> R003360 {
    const auto carry = f_0032A8(u8(0U)).carry;
    const auto carry_2 = f_0032A8(u8(1U)).carry;
    r.cycles += 22U + (carry ? 12U + 18U : 10U + 4U) + 38U + (carry_2 ? 12U + 18U : 10U + 4U) + 20U + (carry || carry_2 ? 12U : 10U) + 36U;
    const auto v = u16((!carry ? 0U : 1U) | (!carry_2 ? 0U : 2U));
    if (v == 0U) return {v, true};
    return {v, false};
}

// P1 0x0033A2..0x0033CB, routine
auto CampaignActor::f_0033A2(u32 d2, u32 d3, u32 a0, u32 a1) -> R0033A2 {
    const auto v = u16(r16(a0 + 0x40U) - word(0x40U));
    const auto v_2 = r16(a1 + 2U);
    const u32 d2_2 = (d2 & 0xFFFF0000U) | v_2;
    const auto v_3 = u16(v_2 + r16(a1 + 6U));
    const u32 d3_2 = (d3 & 0xFFFF0000U) | v_3;
    const u16 d1 = !bit(0x13U, 1U) ? v : u16(0U - v);
    r.cycles += (!bit(0x13U, 1U) ? 78U : 80U + 4U) + 4U + (s16(d1) < s16(v_2) ? 10U + 36U : 12U + 4U + (s16(d1) > s16(v_3) ? 10U + 36U : 12U));
    if (s16(d1) < s16(v_2) || s16(d1) > s16(v_3)) return {d2_2, d3_2, true};
    const auto got = f_0033CC(d2_2, d3_2, a0, a1);
    const u32 d2_3 = got.d2;
    const u32 d3_3 = got.d3;
    const auto carry = got.carry;
    return {d2_3, d3_3, carry};
}

// P1 0x0033CC..0x0033FF, routine
auto CampaignActor::f_0033CC(u32 d2, u32 d3, u32 a0, u32 a1) -> R0033CC {
    const auto v = u16(r16(a0 + 0x3CU) - word(0x3CU));
    const auto v_2 = r16(a1);
    const u32 d2_2 = (d2 & 0xFFFF0000U) | v_2;
    const auto v_3 = u16(v_2 + r16(a1 + 4U));
    const u32 d3_2 = (d3 & 0xFFFF0000U) | v_3;
    const u16 d1 = !bit(0x13U, 0U) ? v : u16(0U - v);
    r.cycles += (!bit(0x13U, 0U) ? 74U : 76U + 4U) + 4U + (s16(d1) < s16(v_2) ? 10U : 12U + 4U + (s16(d1) > s16(v_3) ? 10U : 12U)) + 36U;
    if (s16(d1) < s16(v_2) || s16(d1) > s16(v_3)) return {d2_2, d3_2, true};
    return {d2_2, d3_2, false};
}

// P1 0x003400..0x003403, routine
auto CampaignActor::f_003400() -> R003400 {
    r.cycles += 18U;
    const auto d0 = u8(f_003360().d0);
    const auto got = f_003404(d0, 0U);
    const auto d0_2 = u8(got.d0);
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    return {d0_2, a0, carry};
}

// P1 0x003404..0x003461, routine
auto CampaignActor::f_003404(u16 d0, u32 d2) -> R003404 {
    u16 d0_3{};
    u32 d2_3{};
    u16 v{};
    u16 v_2{};
    u16 v_3{};
    u16 v_4{};
    u32 d2_4{};
    u16 v_5{};
    u16 d0_2{};
    u32 d2_2{};
    r.cycles += u8(d0) == 0U ? 14U + 48U : 16U + (u8(d0) == 1U ? 42U + 36U : 44U + (u8(d0) == 2U ? 18U + 40U : 20U));
    if (u8(d0) == 0U) return {d0, d2, 0x101494U, true};
    if (u8(d0) != 1U) {
        if (u8(d0) == 2U) {
            d0_3 = d0;
            d2_3 = d2;
        } else {
            v = word(0x3CU);
            v_2 = r16(0x1014D0U);
            v_3 = r16(0x101578U);
            v_4 = u16(v_3 - v);
            d2_4 = s16(v_3) >= s16(v) ? (d2 & 0xFFFF0000U) | v_4 : (d2 & 0xFFFF0000U) | u16(0U - v_4);
            v_5 = u16(v_2 - v);
            r.cycles += 40U + (s16(v_2) >= s16(v) ? 10U : 12U + 4U) + 4U + (s16(v_3) >= s16(v) ? 10U : 12U + 4U) + 4U +
                        (s16(d2_4) >= s16(s16(v_2) >= s16(v) ? v_5 : 0U - v_5) ? 12U + 36U : 10U + 40U);
            if (s16(d2_4) >= s16(s16(v_2) >= s16(v) ? v_5 : 0U - v_5)) {
                d0_2 = v;
                d2_2 = d2_4;
                goto at_003448;
            }
            d0_3 = v;
            d2_3 = d2_4;
        }
        return {d0_3, d2_3, 0x10153CU, false};
    }
    d0_2 = d0;
    d2_2 = d2;
at_003448:
    return {d0_2, d2_2, 0x101494U, false};
}

// P1 0x003462..0x0034AF, routine
auto CampaignActor::f_003462(u32 d2, u32 d3, u32 a0) -> R003462 {
    const auto got = f_003360();
    const u16 d0 = got.d0;
    const auto carry = got.carry;
    r.cycles += 30U + (carry ? 10U + 22U : 12U + 46U + 10U + 10U);
    if (carry) {
        const auto got_2 = f_003404(d0, d2);
        const u16 d0_2 = got_2.d0;
        const u32 d2_2 = got_2.d2;
        const u32 a0_2 = got_2.a0;
        const auto carry_2 = got_2.carry;
        return {d0_2, d2_2, d3, a0_2, carry_2};
    }
    u16 d0_3{};
    u32 d3_2{};
    u32 d2_3{};
    if ((d0 & 1U) == 0U) {
        d0_3 = d0;
        d3_2 = d3;
        d2_3 = d2;
    } else {
        const auto got_3 = f_0033A2(d2, d3, 0x101494U, a0);
        const u32 d2_4 = got_3.d2;
        const u32 d3_3 = got_3.d3;
        const auto carry_3 = got_3.carry;
        r.cycles += 2U + 22U + (!carry_3 ? 10U : 12U + 8U);
        if (!carry_3) {
            d0_3 = d0;
            d3_2 = d3_3;
            d2_3 = d2_4;
        } else {
            d0_3 = u16((d0 & 0xFF00U) | u8(d0 ^ 1U));
            d3_2 = d3_3;
            d2_3 = d2_4;
        }
    }
    r.cycles += (d0_3 & 2U) == 0U ? 10U : 12U;
    u16 d0_4{};
    u32 d2_5{};
    u32 d3_4{};
    if ((d0_3 & 2U) == 0U) {
        d0_4 = d0_3;
        d2_5 = d2_3;
        d3_4 = d3_2;
    } else {
        const auto got_4 = f_0033A2(d2_3, d3_2, 0x10153CU, a0);
        const u32 d2_6 = got_4.d2;
        const u32 d3_5 = got_4.d3;
        const auto carry_4 = got_4.carry;
        r.cycles += 22U + (!carry_4 ? 10U : 12U + 8U);
        if (!carry_4) {
            d0_4 = d0_3;
            d2_5 = d2_6;
            d3_4 = d3_5;
        } else {
            d0_4 = u16((d0_3 & 0xFF00U) | u8(d0_3 ^ 2U));
            d2_5 = d2_6;
            d3_4 = d3_5;
        }
    }
    r.cycles += 10U;
    const auto got_5 = f_003404(d0_4, d2_5);
    const u16 d0_5 = got_5.d0;
    const u32 d2_7 = got_5.d2;
    const u32 a0_3 = got_5.a0;
    const auto carry_5 = got_5.carry;
    return {d0_5, d2_7, d3_4, a0_3, carry_5};
}

// P1 0x0034B0..0x0034EF, routine
auto CampaignActor::f_0034B0() -> R0034B0 {
    const u16 d0 = f_003360().d0;
    u16 d0_2{};
    if (d0 < 3U) {
        d0_2 = d0;
    } else {
        const auto d0_3 = u8(rng());
        d0_2 = u16((d0_3 & 1U) + 1U);
    }
    const u32 a0 = d0_2 != 2U ? 0x101494U : 0x10153CU;
    if (d0_2 == 0U) return {d0_2, a0, true};
    return {d0_2, a0, false};
}

// P1 0x0034F0..0x003523, routine
bool CampaignActor::f_0034F0(u32 a0) {
    const auto v = u16(word(0x3CU) - r16(a0 + 0x3CU));
    if (bit(0x13U, 0U)) {
        if (s16(v) > 0) return true;
        return false;
    }
    if (s16(v) < 0) return true;
    return false;
}

// P1 0x003524..0x00355B, routine
auto CampaignActor::f_003524() -> R003524 {
    const auto got = f_0032A8(u8(0U));
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) {
        if (!f_0034F0(a0)) return {a0, false};
    }
    const auto got_2 = f_0032A8(u8(1U));
    const u32 a0_2 = got_2.a0;
    const auto carry_2 = got_2.carry;
    if (!carry_2) return {a0_2, true};
    if (f_0034F0(a0_2)) return {a0_2, true};
    return {a0_2, false};
}

// P1 0x00355C..0x003593, routine
bool CampaignActor::f_00355C() {
    const auto got = f_0032A8(u8(0U));
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) {
        if (f_0034F0(a0)) return false;
    }
    const auto got_2 = f_0032A8(u8(1U));
    const u32 a0_2 = got_2.a0;
    const auto carry_2 = got_2.carry;
    if (!carry_2) return true;
    if (!f_0034F0(a0_2)) return true;
    return false;
}

// P1 0x003594..0x0035AF, routine
u16 CampaignActor::f_003594(u32 a0) {
    return u16(u8(heading(u16(r16(a0 + 0x3CU) - word(0x3CU)), u16(r16(a0 + 0x40U) - word(0x40U)))));
}

// P1 0x0035B0..0x0035C7, routine
u8 CampaignActor::f_0035B0(u32 a0) {
    const auto got = f_0035C8(a0);
    const u16 d0 = got.d0;
    const u16 d1 = got.d1;
    return u8(heading(u16(d0 - word(0x3CU)), u16(d1 - word(0x40U))));
}

// P1 0x0035C8..0x003625, routine
auto CampaignActor::f_0035C8(u32 a0) -> R0035C8 {
    if (a0 == 0U) return {u16(0xA0U), u16(0x180U)};
    const auto v = r16(a0 + 0x3CU);
    const auto v_2 = r16(a0 + 0x40U);
    const auto a1 = r32(a0 + 0x50U);
    const auto zero = a1 == 0U;
    const auto v_3 = u16((s16(peek16(a1 + 6U)) >> 1) + peek16(a1 + 2U));
    const auto v_4 = u16((s16(peek16(a1 + 8U)) >> 1) + peek16(a1 + 4U));
    return {zero ? v : u16(v + (!bit(0x13U, 0U) ? v_3 : 0U - v_3)), zero ? v_2 : u16(v_2 + (!bit(0x13U, 1U) ? v_4 : 0U - v_4))};
}

// P1 0x003626..0x003641, routine
u8 CampaignActor::f_003626(u16 d0, u16 d1, u32 a0) {
    return u8(heading(u16(d0 + r16(a0 + 0x3CU) - word(0x3CU)), u16(d1 + r16(a0 + 0x40U) - word(0x40U))));
}

// P1 0x003652..0x003657, routine
bool CampaignActor::f_003652() {
    return false;
}

// P1 0x003658..0x00369F, routine
bool CampaignActor::f_003658() {
    const auto v = u32(byte(0x58U));
    if (u8(v) == 0U || (u8(v) != 9U && u8(v) != 0xAU && u8(v) != 0xBU && u8(v) != 0xCU && u8(v) != 0xDU && u8(v) != 0xEU)) {
        return false;
    }
    return true;
}

// P1 0x0036C2..0x003703, routine
void CampaignActor::f_0036C2(u32 a0) {
    w16(a0 + 0x1EU, word(0x1EU));
    w16(a0 + 0x64U, word(0x64U));
    if (bit(0x13U, 0U)) w8(a0 + 0x13U, r8(a0 + 0x13U) | 1U);
    if (bit(0x13U, 1U)) w8(a0 + 0x13U, r8(a0 + 0x13U) | 2U);
    if (!bit(0x13U, 2U)) return;
    w8(a0 + 0x13U, r8(a0 + 0x13U) | 4U);
}

// P1 0x003704..0x00371B, routine
bool CampaignActor::f_003704() {
    return byte(0x6AU) != 3U ? false : true;
}

// P1 0x00371C..0x00373D, routine
u16 CampaignActor::f_00371C(u16 d0, u16 d1, u16 d2, u16 d3) {
    const auto v = u16(d0 - d2);
    const u16 d0_2 = s16(v) >= 0 ? v : u16(0U - v);
    const auto v_2 = u16(d1 - d3);
    const u16 d1_2 = s16(v_2) >= 0 ? v_2 : u16(0U - v_2);
    if (s16(d0_2) > s16(d1_2)) return u16(d0_2 + (d1_2 >> 1));
    return u16((d0_2 >> 1) + d1_2);
}

// P1 0x00373E..0x003755, routine
bool CampaignActor::f_00373E() {
    return r8(0x10FD8FU) == 0U ? true : false;
}

// P1 0x0037D2..0x0037ED, routine
bool CampaignActor::f_0037D2(u8 d0, u32 a1) {
    const auto got = f_0032A8(d0);
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (!carry) return false;
    if (!f_0033A2(0U, 0U, a0, a1).carry) return true;
    return false;
}

// P1 0x0037EE..0x0037F3, routine
bool CampaignActor::f_0037EE() {
    return f_098C3A();
}

// P1 0x0047EC..0x004809, routine
void CampaignActor::f_0047EC(u16 d0) {
    const auto v = r16(0x10000EU);
    if (carries<16>(u16(r16(0x105B0CU) - v), 0xCU)) return;
    w16(0x105B0CU, v);
    sound(d0);
}

// P1 0x00480A..0x004845, state
void CampaignActor::f_00480A() {
    sound(0x10F7U);
    lng(0x78U, 0x7E90U);
    lng(0x70U, 0x100000U);
    anim(0x3AA0U, 0x100U);
    palette(0x202U, 0U);
    f_00492C();
}

// P1 0x004846..0x00487D, state
void CampaignActor::f_004846() {
    f_0047EC(u16(0x10F4U));
    lng(0x78U, 0x3A3AU);
    lng(0x70U, 0x100000U);
    anim(0x39FAU, 0x100U);
    palette(0x202U, 0U);
    f_00492C();
}

// P1 0x00487E..0x0048B9, state
void CampaignActor::f_00487E() {
    sound(0x108CU);
    lng(0x78U, 0x7E90U);
    lng(0x70U, 0x100000U);
    anim(0x3DB8U, 0x100U);
    palette(0x3D6U, 0U);
    f_00492C();
}

// P1 0x0048BA..0x0048F3, state
void CampaignActor::f_0048BA() {
    f_0047EC(u16(0x10F4U));
    lng(0x78U, 0x7E90U);
    lng(0x70U, 0x100000U);
    anim(0x3DB8U, 0x100U);
    palette(0x202U, 0U);
    f_00492C();
}

// P1 0x0048F4..0x00492B, state
void CampaignActor::f_0048F4() {
    sound(0x10F7U);
    lng(0x78U, 0x7E90U);
    lng(0x70U, 0x100000U);
    anim(0x3B28U, 0x100U);
    palette(0x202U, 0U);
    f_00492C();
}

// P1 0x00492C..0x00499B, routine
void CampaignActor::f_00492C() {
    byte(0x76U) = 3U;
    byte(0x13U) |= 0x20U;
    word(0x64U, 0xE000U);
    word(0x1EU, 0xE000U);
    byte(0x13U) &= 0xFEU;
    const auto got = polar(lng(0x70U), byte(0x6CU));
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0);
    lng(0x34U, d1);
    const auto v = byte(0x6CU);
    const auto v_2 = u16((((v & 0x20U) == 0U ? u16((d0 & 0xFF00U) | v) : u16((d0 & 0xFF00U) | u8(v + 0xFU))) >> 4) & 0xFU);
    byte(0x6DU) = u8(v_2);
    const auto v_3 = byte(0x6CU);
    byte(0x6EU) = u8((((v_3 & 0x20U) == 0U ? u16((v_2 & 0xFF00U) | v_3) : u16((v_2 & 0xFF00U) | u8(v_3 + 3U))) >> 2) & 0x3FU);
    set(0x49DCU);
    f_0049DC();
}

// P1 0x0049DC..0x0049FF, state
void CampaignActor::f_0049DC() {
    u32 d0{};
    u32 d2{};
    u32 d3{};
    u16 v{};
    u8 v_2{};
    u16 d0_2{};
    u32 d0_3{};
    u32 d1{};
    u8 v_3{};
    u16 v_4{};
    u8 v_5{};
    u32 a0{};
    u32 d2_2{};
    u32 d3_2{};
    u32 a0_2{};
    collide_surface();
    const auto got = strike(r32(s16((byte(0x6DU) & 0xFU) << 2) + 0x499CU));
    d0 = u32(got.hit_class);
    d2 = u32(need(got.d2));
    d3 = u32(need(got.d3));
    if (u8(d0) == 0U) {
        f_004A00(d2, d3);
        return;
    }
    if (u16(d0) < 6U) {
        v = u16(d0 + d0);
        switch (u16(v + v)) {
        case 0U: {
            break;
        }
        case 4U: {
            break;
        }
        case 8U: {
            sound(0x108DU);
            break;
        }
        case 0xCU: {
            sound(0x108EU);
            v_2 = byte(0x76U);
            byte(0x76U) = u8(v_2 - 1U);
            if (s8(v_2) < 1) goto at_004C02;
            d0_2 = u16(rng());
            byte(0x6CU) = u8(u16((d0_2 & 0x3FFFU) - 0x1F80U + ((byte(0x6CU) << 8) - 0x8000U)) >> 8);
            const auto got_2 = polar(lng(0x70U), byte(0x6CU));
            d0_3 = u32(got_2.x);
            d1 = u32(got_2.y);
            lng(0x30U, d0_3);
            lng(0x34U, d1);
            v_3 = byte(0x6CU);
            v_4 = u16((((v_3 & 0x20U) == 0U ? u16((d0_3 & 0xFF00U) | v_3) : u16((d0_3 & 0xFF00U) | u8(v_3 + 0xFU))) >> 4) & 0xFU);
            byte(0x6DU) = u8(v_4);
            v_5 = byte(0x6CU);
            byte(0x6EU) = u8((((v_5 & 0x20U) == 0U ? u16((v_4 & 0xFF00U) | v_5) : u16((v_4 & 0xFF00U) | u8(v_5 + 3U))) >> 2) & 0x3FU);
            a0 = u32(spawn(0x4C2EU, 0x2CU, 0x1013ECU).a0);
            w32(a0 + 0x78U, lng(0x78U));
            place(a0, 0U, 0U);
            d2_2 = u32(was_x);
            d3_2 = u32(was_y);
            set(0x4BE2U);
            f_004A00(d2_2, d3_2);
            return;
        }
        case 0x10U: {
            break;
        }
        case 0x14U: {
            break;
        }
        default: fail();
        }
    }
at_004C02:
    a0_2 = u32(spawn(0x4C2EU, 0x2CU, 0x1013ECU).a0);
    w32(a0_2 + 0x78U, lng(0x78U));
    place(a0_2, 0U, 0U);
    leave();
}

// P1 0x004A00..0x004B01, routine
void CampaignActor::f_004A00(u32 d2, u32 d3) {
    if (byte(0x77U) == 0U) byte(0x77U) = u8(f_076E24(d2, d3) ? 0xFFU : 0U);
    if (!bit(0x13U, 7U)) {
        tick();
        if (word(0x3CU) >= 0x140U) {
            leave();
            return;
        }
        if (u16(word(0x40U) - 0x100U) < 0x100U) return;
        leave();
        return;
    }
    if (byte(0x77U) != 0U) {
        leave();
        return;
    }
    if (s8(byte(0x6CU) - 0x40U) >= 0) byte(0x13U) |= 1U;
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    u32 a0{};
    if (!bit(0x14U, 0U)) {
        if (!bit(0x14U, 1U)) {
            const auto d0 = u8(rng());
            word(0x28U, word(0x28U) + ((d0 & 0xFU) - 7U));
            if (byte(0x6BU) != 0x40U) {
                const auto d0_2 = u8(rng());
                word(0x2CU, word(0x2CU) + ((d0_2 & 0xFU) - 7U));
            }
            a0 = 0x3FBEU;
        } else {
            const auto d0_3 = u8(rng());
            word(0x28U, word(0x28U) + ((d0_3 & 0xFU) - 7U));
            byte(0x13U) |= 2U;
            a0 = 0x3FBEU;
        }
    } else {
        const auto d0_4 = u8(rng());
        word(0x2CU, word(0x2CU) + ((d0_4 & 0xFU) - 7U));
        a0 = 0x4024U;
    }
    anim(a0, 0x100U);
    set(0x4C82U);
}

// P1 0x004BE2..0x004C01, state
void CampaignActor::f_004BE2() {
    collide_surface();
    const auto got = strike(0x39AEU);
    const auto d0 = u8(got.hit_class);
    const auto d2 = u32(need(got.d2));
    const auto d3 = u32(need(got.d3));
    if (d0 != 0U) {
        f_004A00(d2, d3);
        return;
    }
    set(0x49DCU);
    f_004A00(d2, d3);
}

// P1 0x004C2E..0x004C81, state
void CampaignActor::f_004C2E() {
    palette(0x202U, 0U);
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    front_layer();
    anim(lng(0x78U), 0x100U);
    const auto d0 = u8(rng());
    word(0x28U, word(0x28U) + ((d0 & 0xFU) - 7U));
    const auto d0_2 = u8(rng());
    word(0x2CU, word(0x2CU) + ((d0_2 & 0xFU) - 7U));
    set(0x4C82U);
    f_004C82();
}

// P1 0x004C82..0x004CC1, state
void CampaignActor::f_004C82() {
    refresh();
    if (tick()) {
        leave();
        return;
    }
    if (word(0x3CU) >= 0x140U) {
        leave();
        return;
    }
    if (u16(word(0x40U) - 0x100U) < 0x100U) return;
    leave();
}

// P1 0x004CDA..0x004D27, state
void CampaignActor::f_004CDA() {
    const auto v = u16(word(0x6EU) & 3U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x4CCAU), 0x100U);
    const auto v_3 = word(0x6EU);
    palette(r16(s16(v_3 + v_3) + 0x4CC2U), 0U);
    lng(0x84U, 0xFFF053A0U);
    f_004DFC(0x90000U, 0x85B6AU);
}

// P1 0x004D28..0x004D5D, state
void CampaignActor::f_004D28() {
    palette(0x204U, 0U);
    anim(0x41F8U, 0x100U);
    lng(0x84U, 0xFFF053A0U);
    f_004DFC(0x90000U, 0x6448FU);
}

// P1 0x004D5E..0x004D93, state
void CampaignActor::f_004D5E() {
    palette(0x204U, 0U);
    anim(0x41F8U, 0x100U);
    lng(0x84U, 0xFFF053A0U);
    f_004DFC(0x90000U, 0x85B6AU);
}

// P1 0x004D94..0x004DC9, state
void CampaignActor::f_004D94() {
    palette(0x27CU, 0U);
    anim(0x40F0U, 0x100U);
    lng(0x84U, 0xFFF053A0U);
    f_004DFC(0x90000U, 0x6448FU);
}

// P1 0x004DCA..0x004DFB, state
void CampaignActor::f_004DCA() {
    palette(0x27CU, 0U);
    anim(0x40F0U, 0x100U);
    lng(0x84U, 0xFFF053A0U);
    f_004DFC(0x90000U, 0x85B6AU);
}

// P1 0x004DFC..0x004E53, routine
void CampaignActor::f_004DFC(u32 d0, u32 d1) {
    const auto zero = !bit(0x13U, 0U);
    lng(0x30U, lng(0x30U) + (zero ? d0 : 0U - d0));
    lng(0x34U, lng(0x34U) + d1);
    word(0x74U, zero ? 0x400U : 0U - 0x400U);
    word(0x72U, 0U);
    word(0x64U, 0xE000U);
    word(0x1EU, 0xE000U);
    byte(0x13U) |= 0x20U;
    byte(0x13U) &= 0xFEU;
    word(0x70U, 1U);
    water_wake(1U);
    f_0928B2(word(0x6CU));
    set(0x4E54U);
    f_004E54();
}

// P1 0x004E54..0x004F31, state
void CampaignActor::f_004E54() {
    u32 d0{};
    u32 d1{};
    u32 d0_2{};
    u32 d1_2{};
    u32 v{};
    u16 v_2{};
    if (u8(strike(0x39BEU).hit_class) == 0U) {
        lng(0x78U, lng(0x30U));
        lng(0x7CU, lng(0x34U));
        word(0x76U, u16(collide_surface()));
        if (bit(0x13U, 6U)) {
            f_0785CA();
            const auto got = f_005020(lng(0x78U), lng(0x7CU), word(0x76U));
            d0 = got.d0;
            d1 = got.d1;
            lng(0x30U, u32(s32(d0) >> 1));
            lng(0x34U, d1);
            const auto got_2 = polar_by_word(u32(s32(u32(word(0x74U)) << 16) >> 6), word(0x76U));
            d0_2 = u32(got_2.x);
            d1_2 = u32(got_2.y);
            lng(0x30U, lng(0x30U) + d1_2);
            lng(0x34U, lng(0x34U) - d0_2);
            v = u32(word(0x70U));
            word(0x70U, v - 1U);
            if (u16(v) < 1U) goto at_004F34;
        }
        lng(0x34U, lng(0x34U) + (s32(lng(0x84U) - lng(0x34U)) >> 4));
        lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 4));
        v_2 = word(0x74U);
        word(0x74U, word(0x74U) - (s16(v_2) >> 4));
        word(0x72U, (v_2 + word(0x72U)) & 0x1FFFU);
        tick();
        if (word(0x3CU) >= 0x140U) {
            f_0928C6(word(0x6CU));
            leave();
            return;
        }
        if (u16(word(0x40U) - 0x100U) < 0x140U) return;
        f_0928C6(word(0x6CU));
        leave();
        return;
    }
at_004F34:
    f_0928C6(word(0x6CU));
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    set(0x4F7AU);
}

// P1 0x004F5E..0x004F79, state
void CampaignActor::f_004F5E() {
    const auto a4 = lng(0x80U);
    if (r32(a4) == 0U) {
        f_0928C6(word(0x6CU));
        leave();
        return;
    }
    const auto a0 = r32(a4);
    lng(0x80U, a4 + 4U);
    strike(a0);
}

// P1 0x004F7A..0x004FC1, state
void CampaignActor::f_004F7A() {
    sound(0x1027U);
    release_palettes();
    palette(0x378U, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    anim(0x4718U, 0x100U);
    lng(0x80U, 0x39EEU);
    set(0x4FC2U);
    f_004FC2();
}

// P1 0x004FC2..0x00501F, state
void CampaignActor::f_004FC2() {
    const auto a4 = lng(0x80U);
    if (r32(a4) != 0U) {
        const auto a0 = r32(a4);
        lng(0x80U, a4 + 4U);
        strike(a0);
    }
    refresh();
    if (tick()) {
        leave();
        return;
    }
    if (u16(word(0x3CU) + 0x20U) >= 0x180U) {
        leave();
        return;
    }
    if (u16(word(0x40U) - 0x100U) < 0x140U) return;
    leave();
}

// P1 0x005020..0x005065, routine
auto CampaignActor::f_005020(u32 d0, u32 d1, u16 d7) -> R005020 {
    const auto d0_2 = u8(heading(u16(d0 >> 16), u16(d1 >> 16)));
    const u32 d1_2 = s32(d1) >= 0 ? d1 : 0U - d1;
    const u32 d0_3 = s32(d0) >= 0 ? d0 : 0U - d0;
    const auto flag = d1_2 <= d0_3;
    const auto got = polar_by_word((flag ? d0_3 : d0_3 >> 1) + (flag ? d1_2 >> 1 : d1_2), u16(d7 + d7 - (d0_2 << 8) - 0x8000U));
    const auto d0_4 = u32(got.x);
    const auto d1_3 = u32(got.y);
    return {d0_4, d1_3};
}

// P1 0x005066..0x00507D, state
void CampaignActor::f_005066() {
    anim(0x6758U, 0x100U);
    f_00518C(0x65C0U);
}

// P1 0x00507E..0x005095, state
void CampaignActor::f_00507E() {
    anim(0x67F0U, 0x100U);
    f_00518C(0x65B8U);
}

// P1 0x005096..0x0050AD, state
void CampaignActor::f_005096() {
    anim(0x68B0U, 0x100U);
    f_00518C(0x65C8U);
}

// P1 0x00518C..0x0051A1, routine
void CampaignActor::f_00518C(u32 a0) {
    lng(0x80U, a0);
    palette(0x204U, 0U);
    f_0065A2();
    byte(0x13U) &= 0xFDU;
    lng(0x50U, 0U);
    set(0x535EU);
    f_00535E();
}

// P1 0x0051A2..0x0051CB, state
void CampaignActor::f_0051A2() {
    anim(0x6758U, 0x100U);
    palette(0x345U, 0U);
    lng(0x80U, 0x65C0U);
    f_0065A2();
    byte(0x13U) &= 0xFDU;
    lng(0x50U, 0U);
    set(0x535EU);
    f_00535E();
}

// P1 0x0051CC..0x0051F5, state
void CampaignActor::f_0051CC() {
    anim(0x67F0U, 0x100U);
    palette(0x26CU, 0U);
    lng(0x80U, 0x65B8U);
    f_0065A2();
    byte(0x13U) &= 0xFDU;
    lng(0x50U, 0U);
    set(0x535EU);
    f_00535E();
}

// P1 0x0051F6..0x00521F, state
void CampaignActor::f_0051F6() {
    anim(0x67F0U, 0x100U);
    palette(0x175U, 0U);
    lng(0x80U, 0x65B8U);
    f_0065A2();
    byte(0x13U) &= 0xFDU;
    lng(0x50U, 0U);
    set(0x535EU);
    f_00535E();
}

// P1 0x005220..0x005249, state
void CampaignActor::f_005220() {
    anim(0x817EU, 0x100U);
    palette(0x20DU, 0U);
    lng(0x80U, 0x65F8U);
    f_0065A2();
    byte(0x13U) &= 0xFDU;
    lng(0x50U, 0U);
    set(0x535EU);
    f_00535E();
}

// P1 0x00535E..0x00538D, state
void CampaignActor::f_00535E() {
    refresh();
    if (tick()) {
        leave();
        return;
    }
    if (!offscreen(lng(0x80U), false)) return;
    leave();
}

// P1 0x005404..0x00543D, state
void CampaignActor::f_005404() {
    refresh();
    if (tick()) {
        leave();
        return;
    }
    if (!offscreen(lng(0x80U), false)) {
        strike(lng(0x74U));
        return;
    }
    leave();
}

// P1 0x0054D6..0x00550D, state
void CampaignActor::f_0054D6() {
    const auto a0 = u32(spawn(0x550EU, 0x2CU).a0);
    place(a0, 0x10U, 0U);
    const auto a0_2 = u32(spawn(0x550EU, 0x2CU).a0);
    place(a0_2, 0xFFF0U, 0U);
    f_00550E();
}

// P1 0x00550E..0x005525, state
void CampaignActor::f_00550E() {
    anim(0x78DEU, 0x100U);
    lng(0x80U, 0x65D8U);
    const u16 d1 = f_08FD76().d1;
    palette(d1, 0U);
    front_layer();
    f_0065A2();
    byte(0x13U) &= 0xFDU;
    lng(0x50U, 0U);
    set(0x535EU);
    f_00535E();
}

// P1 0x0055D4..0x0055DF, state
void CampaignActor::f_0055D4() {
    f_00597C(u16(0xAU), u8(0U));
}

// P1 0x0055E0..0x0055EB, state
void CampaignActor::f_0055E0() {
    f_00597C(u16(0xAU), u8(1U));
}

// P1 0x0055EC..0x0055F7, state
void CampaignActor::f_0055EC() {
    f_00597C(u16(0xAU), u8(2U));
}

// P1 0x0055F8..0x005603, state
void CampaignActor::f_0055F8() {
    f_00597C(u16(0xAU), u8(3U));
}

// P1 0x005604..0x00560F, state
void CampaignActor::f_005604() {
    f_00597C(u16(0xAU), u8(4U));
}

// P1 0x005610..0x00561B, state
void CampaignActor::f_005610() {
    f_00597C(u16(0xAU), u8(5U));
}

// P1 0x00561C..0x005627, state
void CampaignActor::f_00561C() {
    f_00597C(u16(0xAU), u8(6U));
}

// P1 0x005628..0x005633, state
void CampaignActor::f_005628() {
    f_00597C(u16(0xAU), u8(7U));
}

// P1 0x005634..0x00563F, state
void CampaignActor::f_005634() {
    f_00597C(u16(0xAU), u8(8U));
}

// P1 0x005640..0x00564B, state
void CampaignActor::f_005640() {
    f_00597C(u16(0xAU), u8(9U));
}

// P1 0x00564C..0x005657, state
void CampaignActor::f_00564C() {
    f_00597C(u16(0xAU), u8(0xAU));
}

// P1 0x005658..0x005663, state
void CampaignActor::f_005658() {
    f_00597C(u16(0xAU), u8(0xBU));
}

// P1 0x005664..0x00566F, state
void CampaignActor::f_005664() {
    f_00597C(u16(0xAU), u8(0xCU));
}

// P1 0x005670..0x00567B, state
void CampaignActor::f_005670() {
    f_00597C(u16(0xAU), u8(0xDU));
}

// P1 0x00567C..0x005687, state
void CampaignActor::f_00567C() {
    f_00597C(u16(0xAU), u8(0xEU));
}

// P1 0x005688..0x005693, state
void CampaignActor::f_005688() {
    f_00597C(u16(0xAU), u8(0xFU));
}

// P1 0x005694..0x00569F, state
void CampaignActor::f_005694() {
    f_00597C(u16(0xAU), u8(0x10U));
}

// P1 0x0056A0..0x0056AB, state
void CampaignActor::f_0056A0() {
    f_00597C(u16(0xAU), u8(0x11U));
}

// P1 0x0056AC..0x0056B7, state
void CampaignActor::f_0056AC() {
    f_00597C(u16(0xAU), u8(0x12U));
}

// P1 0x0056B8..0x0056C3, state
void CampaignActor::f_0056B8() {
    f_00597C(u16(0xAU), u8(0x13U));
}

// P1 0x0056C4..0x0056CF, state
void CampaignActor::f_0056C4() {
    f_00597C(u16(0xBU), u8(0x14U));
}

// P1 0x0056D0..0x0056DB, state
void CampaignActor::f_0056D0() {
    f_00597C(u16(0xBU), u8(0x15U));
}

// P1 0x0056DC..0x0056E7, state
void CampaignActor::f_0056DC() {
    f_00597C(u16(0xBU), u8(0x16U));
}

// P1 0x0056E8..0x0056F3, state
void CampaignActor::f_0056E8() {
    f_00591C(u16(0x168U), u8(0x15U));
}

// P1 0x0056F4..0x0056FF, state
void CampaignActor::f_0056F4() {
    f_00591C(u16(0x168U), u8(0x16U));
}

// P1 0x005700..0x00570B, state
void CampaignActor::f_005700() {
    f_00591C(u16(0x167U), u8(0xFU));
}

// P1 0x00570C..0x005717, state
void CampaignActor::f_00570C() {
    f_00591C(u16(0x167U), u8(0x10U));
}

// P1 0x005718..0x005723, state
void CampaignActor::f_005718() {
    f_00591C(u16(0x167U), u8(0x11U));
}

// P1 0x005724..0x00572F, state
void CampaignActor::f_005724() {
    f_00591C(u16(0x167U), u8(0x12U));
}

// P1 0x005730..0x00573B, state
void CampaignActor::f_005730() {
    f_00591C(u16(0x167U), u8(0x13U));
}

// P1 0x00573C..0x005747, state
void CampaignActor::f_00573C() {
    f_00597C(u16(0x9EU), u8(6U));
}

// P1 0x005748..0x005753, state
void CampaignActor::f_005748() {
    f_00597C(u16(0x9EU), u8(7U));
}

// P1 0x005754..0x00575F, state
void CampaignActor::f_005754() {
    f_00597C(u16(0x9EU), u8(8U));
}

// P1 0x005760..0x00576B, state
void CampaignActor::f_005760() {
    f_00597C(u16(0x9EU), u8(9U));
}

// P1 0x00576C..0x005777, state
void CampaignActor::f_00576C() {
    f_00597C(u16(0x9EU), u8(0xAU));
}

// P1 0x005778..0x005783, state
void CampaignActor::f_005778() {
    f_00597C(u16(0x9EU), u8(0xBU));
}

// P1 0x005784..0x00578F, state
void CampaignActor::f_005784() {
    f_00597C(u16(0x9EU), u8(0xCU));
}

// P1 0x005790..0x00579B, state
void CampaignActor::f_005790() {
    f_00597C(u16(0x9EU), u8(0xDU));
}

// P1 0x00579C..0x0057A7, state
void CampaignActor::f_00579C() {
    f_00597C(u16(0x9EU), u8(0xEU));
}

// P1 0x0057A8..0x0057B3, state
void CampaignActor::f_0057A8() {
    f_005964(u16(0xF7U), u8(0xBU));
}

// P1 0x0057B4..0x0057BF, state
void CampaignActor::f_0057B4() {
    f_005964(u16(0xF7U), u8(0xCU));
}

// P1 0x0057C0..0x0057CB, state
void CampaignActor::f_0057C0() {
    f_005964(u16(0xF7U), u8(0xDU));
}

// P1 0x0057CC..0x0057D7, state
void CampaignActor::f_0057CC() {
    f_005964(u16(0xF7U), u8(0xEU));
}

// P1 0x0057D8..0x0057E3, state
void CampaignActor::f_0057D8() {
    f_00597C(u16(0x88U), u8(0x10U));
}

// P1 0x0057E4..0x0057EF, state
void CampaignActor::f_0057E4() {
    f_00597C(u16(0x77U), u8(0x11U));
}

// P1 0x0057F0..0x0057FB, state
void CampaignActor::f_0057F0() {
    f_00597C(u16(0x77U), u8(0x13U));
}

// P1 0x0057FC..0x005807, state
void CampaignActor::f_0057FC() {
    f_00597C(u16(0x28U), u8(0x10U));
}

// P1 0x005808..0x005813, state
void CampaignActor::f_005808() {
    f_00597C(u16(0x28U), u8(0x13U));
}

// P1 0x005814..0x00581F, state
void CampaignActor::f_005814() {
    f_00597C(u16(0x77U), u8(0x13U));
}

// P1 0x005820..0x00582B, state
void CampaignActor::f_005820() {
    f_00597C(u16(0x78U), u8(0x15U));
}

// P1 0x00582C..0x005837, state
void CampaignActor::f_00582C() {
    f_005934(u8(0x17U));
}

// P1 0x005838..0x005843, state
void CampaignActor::f_005838() {
    f_005934(u8(0x18U));
}

// P1 0x005844..0x00584F, state
void CampaignActor::f_005844() {
    f_005934(u8(0x19U));
}

// P1 0x005850..0x00585B, state
void CampaignActor::f_005850() {
    f_005934(u8(0x1AU));
}

// P1 0x00585C..0x005867, state
void CampaignActor::f_00585C() {
    f_005934(u8(0x1BU));
}

// P1 0x005868..0x005873, state
void CampaignActor::f_005868() {
    f_005934(u8(0x1CU));
}

// P1 0x005874..0x00587F, state
void CampaignActor::f_005874() {
    f_00594C(u8(0xBU));
}

// P1 0x005880..0x00588B, state
void CampaignActor::f_005880() {
    f_00594C(u8(0xCU));
}

// P1 0x00588C..0x005897, state
void CampaignActor::f_00588C() {
    f_00594C(u8(0xDU));
}

// P1 0x005898..0x0058A3, state
void CampaignActor::f_005898() {
    f_00594C(u8(0xEU));
}

// P1 0x0058A4..0x0058AF, state
void CampaignActor::f_0058A4() {
    f_005964(u16(0x144U), u8(0xBU));
}

// P1 0x0058B0..0x0058BB, state
void CampaignActor::f_0058B0() {
    f_005964(u16(0x144U), u8(0xCU));
}

// P1 0x0058BC..0x0058C7, state
void CampaignActor::f_0058BC() {
    f_005964(u16(0x144U), u8(0xDU));
}

// P1 0x0058C8..0x0058D3, state
void CampaignActor::f_0058C8() {
    f_005964(u16(0x144U), u8(0xEU));
}

// P1 0x0058D4..0x0058DF, state
void CampaignActor::f_0058D4() {
    f_005964(u16(0x144U), u8(0U));
}

// P1 0x0058E0..0x0058EB, state
void CampaignActor::f_0058E0() {
    f_005964(u16(0x144U), u8(1U));
}

// P1 0x0058EC..0x0058F7, state
void CampaignActor::f_0058EC() {
    f_005964(u16(0x144U), u8(2U));
}

// P1 0x0058F8..0x005903, state
void CampaignActor::f_0058F8() {
    f_005964(u16(0x144U), u8(3U));
}

// P1 0x005904..0x00590F, state
void CampaignActor::f_005904() {
    f_005964(u16(0x144U), u8(4U));
}

// P1 0x005910..0x00591B, state
void CampaignActor::f_005910() {
    f_005964(u16(0x144U), u8(5U));
}

// P1 0x00591C..0x005933, routine
void CampaignActor::f_00591C(u16 d0, u8 d1) {
    byte(0x8FU) = u8(d1 << 2);
    palette(d0, 0U);
    f_005990();
}

// P1 0x005934..0x00594B, routine
void CampaignActor::f_005934(u8 d1) {
    byte(0x8FU) = u8(d1 << 2);
    palette(0x106U, 0U);
    f_005990();
}

// P1 0x00594C..0x005963, routine
void CampaignActor::f_00594C(u8 d1) {
    byte(0x8FU) = u8(d1 << 2);
    palette(0x167U, 0U);
    f_005990();
}

// P1 0x005964..0x00597B, routine
void CampaignActor::f_005964(u16 d0, u8 d1) {
    byte(0x8FU) = u8(d1 << 2);
    palette(d0, 0U);
    f_005990();
}

// P1 0x00597C..0x00598F, routine
void CampaignActor::f_00597C(u16 d0, u8 d1) {
    byte(0x8FU) = u8(d1 << 2);
    palette(u16(d0 + 0x200U), 0U);
    f_005990();
}

// P1 0x005990..0x005A47, routine
void CampaignActor::f_005990() {
    const u32 v = byte(0x8FU) & 0xFCU;
    lng(0x80U, r32(v + 0x6694U));
    anim(r32(v + 0x6620U), 0x100U);
    f_0065A2();
    lng(0x34U, 0x80000U);
    lng(0x7CU, 0xFFFFBBBCU);
    lng(0x30U, 0x20000U);
    const auto d0 = u16(rng());
    const u32 d0_2 = ((u32(d0) << 16) >> 1) & 0x38000U;
    lng(0x30U, (d0 & 1U) != 0U ? d0_2 : 0U - d0_2);
    const auto d0_3 = u16(rng());
    lng(0x34U, lng(0x34U) - (((u32(d0_3) << 16) >> 1) & 0x78000U));
    if (sword(0x34U) > 0xFB) word(0x34U, 0xFBU);
    if (s32(lng(0x7CU)) > -0x1000) lng(0x7CU, 0xFFFFF000U);
    byte(0x13U) |= 0x20U;
    lng(0x50U, 0U);
    byte(0x1CU) = 0xFFU;
    byte(0x1DU) = 0xFFU;
    set(0x5A48U);
    f_005A48();
}

// P1 0x005A48..0x005AA3, state
void CampaignActor::f_005A48() {
    collide_surface();
    if (bit(0x13U, 6U)) {
        stop();
        leave();
        return;
    }
    lng(0x34U, lng(0x34U) + lng(0x7CU));
    if (f_003652()) return;
    if (tick()) {
        leave();
        return;
    }
    if (!offscreen(lng(0x80U), false)) return;
    leave();
}

// P1 0x005AA4..0x005B03, state
void CampaignActor::f_005AA4() {
    const auto d0 = u16(rng());
    word(0x60U, (d0 & 0x700U) + 0x100U);
    if ((d0 & 2U) != 0U) {
        anim(0x75B6U, 0x100U);
        palette(0x278U, 0U);
        f_005CA2();
        return;
    }
    anim(0x7478U, 0x100U);
    palette(0x277U, 0U);
    f_005CA2();
}

// P1 0x005C62..0x005CA1, state
void CampaignActor::f_005C62() {
    const auto d0 = u16(rng());
    word(0x60U, (d0 & 0x700U) + 0x100U);
    const auto v = u16(d0 & 7U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x6708U), 0x100U);
    palette(0xF7U, 0U);
    f_005CA2();
}

// P1 0x005CA2..0x005CD1, routine
void CampaignActor::f_005CA2() {
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    byte(0x90U) = 1U;
    byte(0x91U) = 1U;
    word(0x88U, (u8(rng()) & 0x3EU) + 0x20U);
    f_005D74();
}

// P1 0x005D74..0x005E6B, routine
void CampaignActor::f_005D74() {
    if (sword(0x60U) <= 0) word(0x60U, 0x200U);
    const auto d0 = u8(rng());
    const auto v = u16(u8(word(0x88U)));
    const auto v_2 = u16(v + v);
    const auto v_3 = r16(s16(v_2) + 0x2E0106U);
    const auto v_4 = word(0x60U);
    lng(0x34U, u32(s16(s16(s16(r16(s16(v_2) + 0x2E0086U)) * s16((d0 & 7U) + 1U)) >> 2) * s16(v_4)));
    lng(0x30U, u32(s16(v_3) * s16(v_4)));
    if (s8(u8(rng())) <= 0) {
        const auto d0_2 = u8(rng());
        const auto d1 = u32(s32(lng(0x30U)) >> 8);
        word(0x30U, s16(s16((d0_2 & 3U) + 2U) * s16(d1)) >> 1);
        const auto d0_3 = u8(rng());
        word(0x34U, s16(s16((d0_3 & 3U) + 2U) * s16(s32((d1 & 0xFFFF0000U) | word(0x34U)) >> 8)) >> 1);
    }
    const auto d0_4 = lng(0x34U);
    const u32 d0_5 = s32(d0_4) <= 0x100000 ? d0_4 : 0x100000U;
    lng(0x34U, s32(d0_5) >= 0 ? d0_5 : 0U);
    const auto d0_6 = lng(0x30U);
    const u32 d0_7 = s32(d0_6) <= 0x80000 ? d0_6 : 0x80000U;
    lng(0x30U, s32(d0_7) >= -0x80000 ? d0_7 : 0xFFF80000U);
    lng(0x78U, lng(0x34U));
    lng(0x7CU, 0xFFFFB000U);
    byte(0x13U) |= 0x20U;
    set(0x5E6CU);
    f_005E6C();
}

// P1 0x005E6C..0x005EEB, state
void CampaignActor::f_005E6C() {
    collide_surface();
    if (!bit(0x13U, 7U)) {
        lng(0x34U, lng(0x34U) + lng(0x7CU));
    } else {
        lng(0x30U, u32(s32(lng(0x30U)) >> 2));
        const auto d0 = u32(s32(lng(0x78U)) >> 1);
        lng(0x34U, d0);
        lng(0x78U, d0);
        byte(0x90U) = u8(byte(0x90U) - 1U);
        if (s8(byte(0x90U)) <= 0) set(0x603CU);
    }
    if (byte(0x91U) != byte(0x90U)) byte(0x14U) |= 8U;
    if (!f_003652()) tick();
    if (!offscreen(0x65F0U, false)) return;
    set(0x603CU);
}

// P1 0x005EEC..0x005F37, state
void CampaignActor::f_005EEC() {
    const auto a0 = lng(0x84U);
    byte(0x8EU) = r8(a0 + 1U);
    word(0x8CU, r16(a0 + 2U));
    if (r8(a0) != 0U) f_003076(u16(0U), u16(0U));
    refresh();
    if (byte(0x8EU) != 0xFFU) {
        set(0x5F40U);
        f_005F40();
        return;
    }
    while (ok) {
        if (word(0x8CU) == 0U) break;
        f_00617C();
        word(0x8CU, word(0x8CU) - 1U);
    }
    leave();
}

// P1 0x005F40..0x005F6B, state
void CampaignActor::f_005F40() {
    refresh();
    const auto v = u32(byte(0x8EU));
    byte(0x8EU) = u8(v - 1U);
    if (u8(v) == 1U) {
        byte(0x8EU) = r8(lng(0x84U) + 1U);
        f_00617C();
    }
    const auto v_2 = u32(word(0x8CU));
    word(0x8CU, v_2 - 1U);
    if (u16(v_2) != 1U) return;
    leave();
}

// P1 0x005F6C..0x005FA3, state
void CampaignActor::f_005F6C() {
    f_003076(word(0x6CU), word(0x6EU));
    word(0x4EU, r16(lng(0xCU) + 0x4EU) >> 1);
    anim(0x844EU, 0x100U);
    tick();
    set(0x5FA4U);
    f_005FA4();
}

// P1 0x005FA4..0x005FB1, state
void CampaignActor::f_005FA4() {
    const auto got = f_006490();
    const auto minus = got.minus;
    const auto zero = got.zero;
    const auto over = got.over;
    if (!(minus != over) && !zero) {
        f_005FB2();
        return;
    }
    set(0x5FD4U);
    f_005FB2();
}

// P1 0x005FB2..0x005FD3, routine
void CampaignActor::f_005FB2() {
    if (bit(0x14U, 7U)) set(0x6034U);
    if (f_0022C2().carry) return;
    set(0x6034U);
}

// P1 0x005FD4..0x005FE3, state
void CampaignActor::f_005FD4() {
    word(0x4EU, word(0x4EU) >> 1);
    set(0x5FE4U);
    f_005FE4();
}

// P1 0x005FE4..0x006007, state
void CampaignActor::f_005FE4() {
    const auto got = f_006490();
    const auto minus = got.minus;
    const auto zero = got.zero;
    const auto over = got.over;
    if (minus != over || zero) set(0x6008U);
    byte(0x8AU) = u8(byte(0x8AU) + 1U);
    if ((byte(0x8AU) & 7U) != 0U) {
        f_005FB2();
        return;
    }
    f_00650E();
    f_005FB2();
}

// P1 0x006008..0x006033, state
void CampaignActor::f_006008() {
    f_006490();
    byte(0x8AU) = u8(byte(0x8AU) + 1U);
    const auto v = byte(0x8AU);
    if ((v & 0xFU) == 0U) {
        f_0064E8();
        f_005FB2();
        return;
    }
    if ((v & 3U) != 0U) {
        f_005FB2();
        return;
    }
    f_00650E();
    f_005FB2();
}

// P1 0x006034..0x006039, state
void CampaignActor::f_006034() {
    leave();
}

// P1 0x00603C..0x006041, state
void CampaignActor::f_00603C() {
    leave_with_children();
}

// P1 0x006044..0x006057, state
void CampaignActor::f_006044() {
    anim(0x817EU, 0x100U);
    f_006068();
}

// P1 0x006058..0x006067, state
void CampaignActor::f_006058() {
    anim(0x823AU, 0x100U);
    f_006068();
}

// P1 0x006068..0x0060C5, routine
void CampaignActor::f_006068() {
    palette(0x20DU, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    stop();
    const auto d0 = u16(rng());
    const u32 d0_2 = (d0 & 0xFF00U) + 0x4000U;
    lng(0x34U, d0_2);
    lng(0x7CU, 0U - (d0_2 >> 6));
    word(0x88U, 0U);
    if (sword(0x8AU) > 0xA) {
        set(0x60C6U);
        f_0060C6();
        return;
    }
    word(0x8AU, 0xAU);
    set(0x60C6U);
    f_0060C6();
}

// P1 0x0060C6..0x00613F, state
void CampaignActor::f_0060C6() {
    const auto d0 = u16(rng());
    const auto v = u16(d0 & 0x3FFU);
    word(0x88U, word(0x88U) + (s16(d0) > 0 ? v : 0U - v));
    const auto v_2 = u16(byte(0x88U));
    const auto v_3 = r16(s16(v_2 + v_2) + 0x2E0086U);
    const auto v_4 = u16(v_3 << 8);
    lng(0x30U, (u32(s16(v_3)) & 0xFFFF0000U) | u16(v_4 + v_4));
    collide_surface();
    lng(0x34U, lng(0x34U) + lng(0x7CU));
    if (tick()) set(0x603CU);
    const auto v_5 = word(0x8AU);
    word(0x8AU, v_5 - 1U);
    if (s16(v_5) <= 1) set(0x603CU);
    if (!offscreen(0x65F8U, false)) return;
    set(0x603CU);
}

// P1 0x00617C..0x006221, routine
void CampaignActor::f_00617C() {
    const auto d0 = u16(random(r16(lng(0x84U) + 6U)));
    const auto a1 = lng(0x84U);
    const auto v = u16(d0 + r16(a1 + 4U));
    word(0x30U, !bit(0x13U, 0U) ? v : 0U - v);
    const auto d0_2 = u16(random(r16(a1 + 0xAU)));
    const auto a1_2 = lng(0x84U);
    const auto v_2 = u16(d0_2 + r16(a1_2 + 8U));
    word(0x34U, !bit(0x13U, 1U) ? v_2 : 0U - v_2);
    const auto a0 = r32(a1_2 + 0xEU);
    u32 a0_2{};
    if (r8(a1_2 + 0xDU) == 0U) {
        a0_2 = a0;
    } else {
        const auto d0_3 = u8(rng());
        a0_2 = r32(a0 + (d0_3 & 0x3CU));
    }
    const auto a0_3 = u32(spawn(a0_2, 0x2CU).a0);
    w16(a0_3 + 0x1EU, word(0x1EU));
    if (bit(0x13U, 2U)) w8(a0_3 + 0x13U, r8(a0_3 + 0x13U) | 4U);
    place(a0_3, word(0x30U), word(0x34U));
    const auto a1_3 = lng(0xCU);
    w8(a0_3 + 0x1CU, r8(a1_3 + 0x1CU));
    w8(a0_3 + 0x1DU, r8(a1_3 + 0x1DU));
}

// P1 0x0062AA..0x0062AD, routine
void CampaignActor::f_0062AA() {
    f_0062AE(u16(0x10U));
}

// P1 0x0062AE..0x0062E3, routine
void CampaignActor::f_0062AE(u16 d0) {
    u16 d0_2 = d0;
    while (ok) {
        const auto got = spawn(0x5AA4U, 0x2CU);
        const auto a0 = u32(got.a0);
        const auto carry = got.made;
        if (carry) inherit(a0, 0U, 0x18U);
        if (s16(d0_2 - 1U) <= 0) break;
        d0_2 = u16(d0_2 - 1U);
    }
}

// P1 0x00638E..0x0063CD, routine
void CampaignActor::f_00638E(u16 d0) {
    const auto got = spawn(0x5F6CU, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    w8(a0 + 0x92U, 0U);
    w16(a0 + 0x6CU, 0U);
    w16(a0 + 0x6EU, d0);
    w16(a0 + 0x70U, 0x3FU);
    w16(a0 + 0x72U, 0x1FU);
}

// P1 0x006490..0x0064E7, routine
auto CampaignActor::f_006490() -> R006490 {
    refresh();
    const auto a0 = lng(0xCU);
    byte(0x1CU) = r8(a0 + 0x1CU);
    byte(0x1DU) = r8(a0 + 0x1DU);
    if ((r8(a0 + 0x13U) & 1U) != 0U) {
        byte(0x13U) |= 1U;
    } else {
        byte(0x13U) &= 0xFEU;
    }
    byte(0x14U) &= 0x7FU;
    if (byte(0x92U) == 0U && (r8(a0 + 0x14U) & 0x80U) != 0U) byte(0x14U) |= 0x80U;
    const auto v = u32(r16(a0 + 0x4EU));
    const auto v_2 = u32(word(0x4EU));
    return {s16(v - v_2) < 0, u16(v) == u16(v_2), overflows_sub<16>(u16(v), u16(v_2))};
}

// P1 0x0064E8..0x00650D, routine
void CampaignActor::f_0064E8() {
    const auto got = spawn(0x6058U, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        f_006530(a0);
        return;
    }
    inherit(a0, 0U, 0U);
    f_006530(a0);
}

// P1 0x00650E..0x00652F, routine
void CampaignActor::f_00650E() {
    const auto got = spawn(0x6044U, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        f_006530(a0);
        return;
    }
    inherit(a0, 0U, 0U);
    f_006530(a0);
}

// P1 0x006530..0x0065A1, routine
void CampaignActor::f_006530(u32 a0) {
    w16(a0 + 0x8AU, 0x1EU);
    const auto d0 = u16(rng());
    const auto v = u32(word(0x70U));
    const auto v_2 = u16((d0 & v) - (v >> 1));
    u16 d0_2{};
    if (byte(0x1CU) == 0xFFU) {
        d0_2 = v_2;
    } else {
        d0_2 = u16(s16(s16(v_2) * s16(byte(0x1CU) + 1U)) >> 8);
    }
    w16(a0 + 0x28U, r16(a0 + 0x28U) + d0_2);
    const auto d0_3 = u16(rng());
    const auto v_3 = u16((d0_3 & word(0x72U)) + 8U);
    u16 d0_4{};
    if (byte(0x1DU) == 0xFFU) {
        d0_4 = v_3;
    } else {
        d0_4 = u16(s16(s16(v_3) * s16(byte(0x1DU) + 1U)) >> 8);
    }
    w16(a0 + 0x2CU, r16(a0 + 0x2CU) + d0_4);
    w8(a0 + 0x1CU, byte(0x1CU));
    w8(a0 + 0x1DU, byte(0x1DU));
}

// P1 0x0065A2..0x0065B7, routine
void CampaignActor::f_0065A2() {
    if ((u8(rng()) & 2U) != 0U) return;
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
}

// P1 0x008452..0x008475, state
void CampaignActor::f_008452() {
    anim(0x83ACU, 0x100U);
    palette(0x143U, 0U);
    set(0x8476U);
    f_008476();
}

// P1 0x008476..0x00848D, state
void CampaignActor::f_008476() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x00848E..0x00849B, routine
void CampaignActor::f_00848E() {
    f_00849C(u16(0U));
    f_00849C(u16(1U));
}

// P1 0x00849C..0x0084A5, routine
void CampaignActor::f_00849C(u16 d0) {
    w8(f_0084A6(d0).a1 + 7U, 0U);
}

// P1 0x0084A6..0x0084D1, routine
auto CampaignActor::f_0084A6(u16 d0) -> R0084A6 {
    const auto flag = d0 != 0U;
    const u32 a1 = flag ? 0x105B16U : 0x105B0EU;
    w8(a1 + 6U, 0U);
    w8(a1 + 5U, 0U);
    return {a1, flag ? 0x105B0EU : 0x105B16U};
}

// P1 0x0084D2..0x008509, routine
void CampaignActor::f_0084D2(u16 d0, u16 d1, u16 d2, u8 d3) {
    const u32 a1 = d2 != 0U ? 0x105B16U : 0x105B0EU;
    w16(a1, d0);
    w16(a1 + 2U, d1);
    if (d3 == r8(a1 + 4U)) return;
    w8(a1 + 4U, d3);
    if (s8(r8(a1 + 5U)) > 0) return;
    w8(a1 + 6U, 0U);
}

// P1 0x00850A..0x008597, routine
void CampaignActor::f_00850A(u16 d0, u8 d1, u8 d2) {
    const auto flag = d0 != 0U;
    const u32 a1 = flag ? 0x105B16U : 0x105B0EU;
    if (r8(a1 + 6U) == 0U) {
        w8(a1 + 7U, 1U);
        if (r8((flag ? 0x105B0EU : 0x105B16U) + 7U) == 0U) sound(0x10F8U);
        const auto got = spawn(0x8598U, 0xEU);
        const auto a0 = u32(got.a0);
        const auto carry = got.made;
        if (carry) inherit(a0, 0U, 0U);
        w8(a0 + 0x5BU, byte(0x5BU));
        w16(a0 + 0x6CU, d0);
        w8(a0 + 0x6EU, d1);
        w8(a1 + 6U, 1U);
    }
    w8(a1 + 5U, d2 & 0x7FU);
    w8(a1 + 4U, d1);
}

// P1 0x008598..0x0085D9, state
void CampaignActor::f_008598() {
    byte(0x13U) |= 0x20U;
    word(0x64U, 0xE000U);
    word(0x1EU, 0xE000U);
    palette(0x98U, 0U);
    palette(0x99U, 0U);
    palette(0x9AU, 0U);
    byte(0x12U) = byte(0x17U);
    f_0085DA();
}

// P1 0x0085DA..0x0085EF, state
void CampaignActor::f_0085DA() {
    byte(0x7CU) = 0U;
    if (byte(0x6EU) != 0U) {
        lng(0x30U, 0U);
        set(0x865AU);
        f_00865A();
        return;
    }
    lng(0x34U, 0U);
    set(0x85F0U);
    f_0085F0();
}

// P1 0x0085F0..0x008659, state
void CampaignActor::f_0085F0() {
    f_008BC6();
    if (f_008CDA()) {
        f_0087F6();
        return;
    }
    if (byte(0x6EU) != 0U) {
        lng(0x30U, 0U);
        set(0x865AU);
        f_00865A();
        return;
    }
    anim(0x9030U, 0x100U);
    tick();
    anim(0x906CU, 0x100U);
    if (!f_008D08()) {
        f_0086B6();
        return;
    }
    anim(0x90A8U, 0x100U);
    tick();
    f_008EBE();
    f_0086B6();
}

// P1 0x00865A..0x0086B5, state
void CampaignActor::f_00865A() {
    f_008BC6();
    if (f_008CDA()) {
        f_0087F6();
        return;
    }
    if (byte(0x6EU) == 0U) {
        lng(0x34U, 0U);
        set(0x85F0U);
        f_0085F0();
        return;
    }
    anim(0x91C8U, 0x100U);
    tick();
    anim(0x9204U, 0x100U);
    if (!f_008D94()) {
        f_0086B6();
        return;
    }
    anim(0x9240U, 0x100U);
    tick();
    f_008EBE();
    f_0086B6();
}

// P1 0x0086B6..0x0086E7, routine
void CampaignActor::f_0086B6() {
    byte(0x7CU) = u8(byte(0x7CU) + 1U);
    if (s8(byte(0x7CU)) >= 6) byte(0x7CU) = 0U;
    if (sword(0x74U) <= 0) set(0x86E8U);
    if (!f_008CDA()) return;
    set(0x87F6U);
}

// P1 0x0086E8..0x0086FD, state
void CampaignActor::f_0086E8() {
    byte(0x7CU) = 0U;
    if (byte(0x6EU) != 0U) {
        lng(0x30U, 0U);
        set(0x8764U);
        f_008764();
        return;
    }
    lng(0x34U, 0U);
    set(0x86FEU);
    f_0086FE();
}

// P1 0x0086FE..0x008763, state
void CampaignActor::f_0086FE() {
    f_008BC6();
    if (f_008CDA()) {
        f_0087F6();
        return;
    }
    if (byte(0x6EU) != 0U) {
        lng(0x30U, 0U);
        set(0x8764U);
        f_008764();
        return;
    }
    anim(0x90E4U, 0x100U);
    tick();
    anim(0x9150U, 0x100U);
    if (!f_008D08()) {
        f_0087C2();
        return;
    }
    anim(0x91BCU, 0x100U);
    tick();
    f_0087C2();
}

// P1 0x008764..0x0087C1, state
void CampaignActor::f_008764() {
    f_008BC6();
    if (f_008CDA()) {
        f_0087F6();
        return;
    }
    if (byte(0x6EU) == 0U) {
        lng(0x34U, 0U);
        set(0x86FEU);
        f_0086FE();
        return;
    }
    anim(0x927CU, 0x100U);
    tick();
    anim(0x92E8U, 0x100U);
    tick();
    if (!f_008D94()) {
        f_0087C2();
        return;
    }
    anim(0x9354U, 0x100U);
    tick();
    f_0087C2();
}

// P1 0x0087C2..0x0087F5, routine
void CampaignActor::f_0087C2() {
    byte(0x7CU) = u8(byte(0x7CU) + 1U);
    if (s8(byte(0x7CU)) >= 0xC) set(0x87F6U);
    if (sword(0x74U) > 0) set(0x85DAU);
    if (!f_008CDA()) return;
    set(0x87F6U);
}

// P1 0x0087F6..0x008813, state
void CampaignActor::f_0087F6() {
    const auto got = f_0084A6(word(0x6CU));
    const u32 a1 = got.a1;
    const u32 a2 = got.a2;
    w8(a1 + 7U, 0U);
    if (r8(a2 + 7U) != 0U) {
        f_008814();
        return;
    }
    stop_sound(0x10F8U);
    f_008814();
}

// P1 0x008814..0x008819, state
void CampaignActor::f_008814() {
    leave();
}

// P1 0x00881C..0x008823, state
void CampaignActor::f_00881C() {
    f_008E84();
    f_008844();
}

// P1 0x008824..0x00882F, state
void CampaignActor::f_008824() {
    f_008E84();
    lng(0x34U, 0U);
    f_008834();
}

// P1 0x008830..0x008833, state
void CampaignActor::f_008830() {
    f_008E84();
    f_008834();
}

// P1 0x008834..0x008843, routine
void CampaignActor::f_008834() {
    if (s8(u8(rng())) >= 0) {
        f_008844();
        return;
    }
    lng(0x30U, 0U - lng(0x30U));
    f_008844();
}

// P1 0x008844..0x00889D, routine
void CampaignActor::f_008844() {
    byte(0x13U) |= 0x20U;
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    palette(0x98U, 0U);
    palette(0x99U, 0U);
    palette(0x9AU, 0U);
    byte(0x12U) = byte(0x17U);
    anim(0x9360U, 0x100U);
    set(0x889EU);
}

// P1 0x00889E..0x0088E1, state
void CampaignActor::f_00889E() {
    lng(0x34U, lng(0x34U) + lng(0x70U));
    collide_surface();
    if (tick()) set(0x8814U);
    if (bit(0x13U, 6U)) set(0x8814U);
    if (!offscreen(0x8FC8U)) return;
    set(0x8814U);
}

// P1 0x0088E2..0x0088F7, state
void CampaignActor::f_0088E2() {
    f_00890A(0x80000U, 0x85B6AU, 0xFFF053A0U);
}

// P1 0x0088F8..0x008909, state
void CampaignActor::f_0088F8() {
    f_00890A(0x80000U, 0x6448FU, 0xFFF053A0U);
}

// P1 0x00890A..0x008961, routine
void CampaignActor::f_00890A(u32 d0, u32 d1, u32 d2) {
    byte(0x13U) |= 0x20U;
    lng(0x30U, lng(0x30U) + (!bit(0x13U, 0U) ? d0 : 0U - d0));
    lng(0x34U, lng(0x34U) + d1);
    lng(0x70U, d2);
    f_0928B2(word(0x6CU));
    word(0x64U, 0xE000U);
    word(0x1EU, 0xE000U);
    palette(0x203U, 0U);
    anim(0x94A2U, 0x100U);
    set(0x8962U);
    f_008962();
}

// P1 0x008962..0x0089AF, state
void CampaignActor::f_008962() {
    const auto d0 = u8(strike(0x8F98U).hit_class);
    if (d0 != 2U && d0 != 3U) {
        collide_surface();
        lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 4));
        lng(0x34U, lng(0x34U) + (s32(lng(0x70U) - lng(0x34U)) >> 4));
        tick();
        if (!bit(0x13U, 6U)) {
            f_0089B0();
            return;
        }
        set(0x8A20U);
        f_0089B0();
        return;
    }
    sound(0x1027U);
    const auto got = spawn(0x5162U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    w16(a0 + 0x64U, 0x1001U);
    w16(a0 + 0x1EU, 0x1001U);
    strike(0x8FA8U);
    f_008B0A();
}

// P1 0x0089B0..0x0089D9, routine
void CampaignActor::f_0089B0() {
    if (word(0x3CU) >= 0x140U) set(0x8B0AU);
    if (u16(word(0x40U) - 0x100U) < 0x140U) return;
    set(0x8B0AU);
}

// P1 0x00B50E..0x00B51B, state
void CampaignActor::f_00B50E() {
    f_00BCE6(0xBF82U);
    f_00B56A();
}

// P1 0x00B56A..0x00B5AB, routine
void CampaignActor::f_00B56A() {
    f_00BDF0();
    lng(0x50U, 0U);
    if (f_00373E()) {
        byte(0x12U) = byte(0x19U);
    } else {
        byte(0x12U) = byte(0x18U);
    }
    anim(0xC594U, 0x100U);
    f_090670();
    set(0xB5ACU);
    f_00B5AC();
}

// P1 0x00B5AC..0x00B5C7, state
void CampaignActor::f_00B5AC() {
    stand();
    if (tick()) {
        leave();
        return;
    }
    f_00BB0E();
    if (gone) return;
}

// P1 0x00B5C8..0x00B607, state
void CampaignActor::f_00B5C8() {
    release_palettes();
    palette(0x3FDU, 0U);
    anim(0xB76B6U, 0x100U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    byte(0x5FU) = 0U;
    byte(0x5EU) = 0U;
    set(0xB976U);
}

// P1 0x00B608..0x00B647, state
void CampaignActor::f_00B608() {
    release_palettes();
    palette(0x17U, 0U);
    anim(0xC552U, 0x100U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    byte(0x5FU) = 0U;
    byte(0x5EU) = 0U;
    set(0xB976U);
}

// P1 0x00B648..0x00B6EF, state
void CampaignActor::f_00B648() {
    if ((u8(rng()) & 1U) != 0U) {
        anim(0xC866U, 0x100U);
    } else {
        anim(0xC7E8U, 0x100U);
    }
    const auto d0 = u8(rng());
    const u32 v = d0 & 3U;
    if (u8(v) != 0U) {
        if ((v & 1U) != 0U) byte(0x13U) |= 1U;
        if ((v & 2U) != 0U) byte(0x13U) |= 2U;
    }
    release_palettes();
    if (f_00373E()) {
        palette(0x19U, 0U);
    } else {
        palette(0x18U, 0U);
    }
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    byte(0x5FU) = 0U;
    byte(0x5EU) = 0U;
    set(0xB976U);
}

// P1 0x00B6F0..0x00B797, state
void CampaignActor::f_00B6F0() {
    if ((u8(rng()) & 1U) != 0U) {
        anim(0xC76AU, 0x100U);
    } else {
        anim(0xC6ECU, 0x100U);
    }
    const auto d0 = u8(rng());
    const u32 v = d0 & 3U;
    if (u8(v) != 0U) {
        if ((v & 1U) != 0U) byte(0x13U) |= 1U;
        if ((v & 2U) != 0U) byte(0x13U) |= 2U;
    }
    release_palettes();
    if (f_00373E()) {
        palette(0x1AU, 0U);
    } else {
        palette(0x17U, 0U);
    }
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    byte(0x5FU) = 0U;
    byte(0x5EU) = 0U;
    set(0xB976U);
}

// P1 0x00B798..0x00B83F, state
void CampaignActor::f_00B798() {
    if ((u8(rng()) & 1U) != 0U) {
        anim(0xC962U, 0x100U);
    } else {
        anim(0xC8E4U, 0x100U);
    }
    const auto d0 = u8(rng());
    const u32 v = d0 & 3U;
    if (u8(v) != 0U) {
        if ((v & 1U) != 0U) byte(0x13U) |= 1U;
        if ((v & 2U) != 0U) byte(0x13U) |= 2U;
    }
    release_palettes();
    if (f_00373E()) {
        palette(0x1AU, 0U);
    } else {
        palette(0x17U, 0U);
    }
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    byte(0x5FU) = 0U;
    byte(0x5EU) = 0U;
    set(0xB976U);
}

// P1 0x00BB0E..0x00BB25, routine
void CampaignActor::f_00BB0E() {
    if (!offscreen(0xC23AU)) return;
    leave();
}

// P1 0x00BCE6..0x00BD1B, routine
void CampaignActor::f_00BCE6(u32 a1) {
    const auto d0 = u8(rng());
    const auto v = u16(d0 & 1U);
    const auto a1_2 = r32(a1 + s16((s8(byte(0x59U)) >= 0 ? v : v + 2U) << 2));
    const auto d0_2 = u8(rng());
    u32 a1_3 = a1_2;
    auto d6 = u16(0U);
    while (ok) {
        if (r32(a1_3) == 0xFFFFFFFFU) return;
        u16 d6_2{};
        if (r32(a1_3) != 0xB840U) {
            d6_2 = d6;
        } else {
            if (word(0x74U) == 0U) return;
            if (s16(d6 + 1U) > 5) break;
            if (s16(d6 + 1U) > sword(0x74U)) return;
            d6_2 = u16(d6 + 1U);
        }
        const auto a0 = u32(spawn(r32(a1_3), 0x2CU).a0);
        place(a0, 0U, 0U);
        const auto v_2 = u32(r8(a1_3 + s16(4U + (d0_2 & 3U))));
        w8(a0 + 0x90U, r8(v_2 + 0xBF68U));
        w32(a0 + 0x8AU, u32(s16(r16(s16(v_2 << 1) + 0xBF36U))) << 8);
        const auto d0_3 = u16(rng());
        w32(a0 + 0x8AU, r32(a0 + 0x8AU) + (((d0_3 & 0x1FFFU) << 4) - 0x10000U));
        if (s32(r32(a0 + 0x8AU)) > 0x80000) w32(a0 + 0x8AU, 0x80000U);
        const auto d0_4 = u8(rng());
        w8(a0 + 0x90U, r8(a0 + 0x90U) + ((d0_4 & 7U) - 4U));
        f_00BE5E(a0);
        a1_3 = a1_3 + 8U;
        d6 = d6_2;
    }
}

// P1 0x00BDF0..0x00BE5D, routine
void CampaignActor::f_00BDF0() {
    const auto v = u32(word(0x76U));
    if (u16(v) == 0U) return;
    auto d7 = u16(v - 1U);
    while (ok) {
        const u32 a0 = f_05E520(u16(0U), u16(0U), u16(0x24U), word(0x78U), u8(0U));
        const auto d0 = u8(rng());
        const auto got = polar(0x40000U, u8(0x20U + (d0 & 0x3FU)));
        const auto d0_2 = u32(got.x);
        const auto d1 = u32(got.y);
        w32(a0 + 0x30U, d0_2);
        w32(a0 + 0x34U, d1);
        w32(a0 + 0x34U, ((u16(rng()) & 0x1FFFU) << 4) + 0x50000U);
        if (u16(d7 - 1U) == 0xFFFFU) break;
        d7 = u16(d7 - 1U);
    }
}

// P1 0x00BE5E..0x00BE79, routine
void CampaignActor::f_00BE5E(u32 a0) {
    const auto got = polar(r32(a0 + 0x8AU), r8(a0 + 0x90U));
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    w32(a0 + 0x30U, d0);
    w32(a0 + 0x34U, d1);
}

// P1 0x00BE7A..0x00BED3, routine
void CampaignActor::f_00BE7A() {
    if (s32(lng(0x30U)) < 0) {
        if (s32(lng(0x30U)) <= 0xE00) lng(0x30U, lng(0x30U) + 0xE00U);
    } else {
        if (s32(lng(0x30U)) >= 0xE00) lng(0x30U, lng(0x30U) - 0xE00U);
    }
    lng(0x34U, lng(0x34U) - 0x1000U);
    fall_surface();
    if (!bit(0x13U, 6U)) return;
    if (byte(0x5EU) != 0U) {
        leave();
        return;
    }
    byte(0x13U) &= 0xBFU;
    byte(0x14U) |= 8U;
    byte(0x5EU) = 1U;
    lng(0x34U, u32(s32(0U - lng(0x34U)) >> 1));
    const auto d0 = u16(random(0x200U));
    word(0x26U, word(0x26U) + (d0 - 0x80U));
}

// P1 0x00BF0A..0x00BF11, animation callback
void CampaignActor::f_00BF0A() {
    byte(0x5EU) |= 1U;
}

// P1 0x00BF12..0x00BF19, animation callback
void CampaignActor::f_00BF12() {
    byte(0x5EU) &= 0xFEU;
}

// P1 0x00BF1A..0x00BF21, animation callback
void CampaignActor::f_00BF1A() {
    byte(0x5EU) |= 4U;
}

// P1 0x00BF22..0x00BF29, animation callback
void CampaignActor::f_00BF22() {
    byte(0x5EU) &= 0xFBU;
}

// P1 0x00BF2A..0x00BF35, animation callback
void CampaignActor::f_00BF2A() {
    w8(lng(0xCU) + 0x14U, r8(lng(0xCU) + 0x14U) | 0x80U);
}

// P1 0x00D0F2..0x00D153, state
void CampaignActor::f_00D0F2() {
    byte(0x5EU) = 0U;
    byte(0x5FU) = 0U;
    const auto a0 = u32(spawn(0xD21CU, 0x1DU).a0);
    place(a0, 0xFFC0U, 0U);
    const auto a0_2 = u32(spawn(0xD3F8U, 0x1DU).a0);
    place(a0_2, 0xFFE0U, 0U);
    const auto a0_3 = u32(spawn(0xD16CU, 0x1DU).a0);
    place(a0_3, 0U, 0U);
    set(0xD154U);
    f_00D154();
}

// P1 0x00D154..0x00D16B, state
void CampaignActor::f_00D154() {
    if (byte(0x5FU) != 0xFFU) {
        word(0x6CU, 0U);
        return;
    }
    leave();
}

// P1 0x00D16C..0x00D1B7, state
void CampaignActor::f_00D16C() {
    snap_to_floor();
    release_palettes();
    palette(0x20EU, 0U);
    byte(0x5EU) = 0U;
    byte(0x5FU) = 0U;
    word(0x4EU, 1U);
    word(0x64U, 0x8844U);
    word(0x1EU, 0x8844U);
    anim(0xD658U, 0x100U);
    set(0xD1B8U);
    f_00D1B8();
}

// P1 0x00D1B8..0x00D21B, state
void CampaignActor::f_00D1B8() {
    refresh();
    f_003094();
    tick();
    if (!hurt()) {
        if (r8(lng(0xCU) + 0x5FU) == 0xFFU) set(0x8E1F2U);
    } else {
        if (!bit(0x14U, 7U)) {
            byte(0x58U) = 0U;
        } else {
            react();
            if (gone) return;
        }
    }
    if (!offscreen(0xD650U)) return;
    set(0xD5F0U);
}

// P1 0x00D21C..0x00D251, state
void CampaignActor::f_00D21C() {
    snap_to_floor();
    release_palettes();
    palette(0x20EU, 0U);
    byte(0x5EU) = 0U;
    byte(0x5FU) = 0U;
    word(0x4EU, 1U);
    word(0x64U, 0x8844U);
    word(0x1EU, 0x8844U);
    f_00D252();
}

// P1 0x00D252..0x00D267, state
void CampaignActor::f_00D252() {
    anim(0xD6A6U, 0x100U);
    set(0xD268U);
    f_00D268();
}

// P1 0x00D268..0x00D2E5, state
void CampaignActor::f_00D268() {
    refresh();
    f_003094();
    tick();
    if (r16(lng(0xCU) + 0x6CU) == 2U) set(0xD2E6U);
    if (!hurt()) {
        if (r8(lng(0xCU) + 0x5FU) == 0xFFU) {
            byte(0x13U) = u8(byte(0x13U) ^ 1U);
            set(0x8E1F2U);
        }
    } else {
        if (!bit(0x14U, 7U)) {
            byte(0x58U) = 0U;
        } else {
            react();
            if (gone) return;
        }
    }
    if (!offscreen(0xD650U)) return;
    set(0xD5F0U);
}

// P1 0x00D2E6..0x00D2FB, state
void CampaignActor::f_00D2E6() {
    anim(0xD6DAU, 0x100U);
    set(0xD2FCU);
    f_00D2FC();
}

// P1 0x00D2FC..0x00D36F, state
void CampaignActor::f_00D2FC() {
    refresh();
    f_003094();
    if (tick()) set(0xD252U);
    if (!hurt()) {
        if (r8(lng(0xCU) + 0x5FU) == 0xFFU) {
            byte(0x13U) = u8(byte(0x13U) ^ 1U);
            set(0x8E1F2U);
        }
    } else {
        if (!bit(0x14U, 7U)) {
            byte(0x58U) = 0U;
        } else {
            react();
            if (gone) return;
        }
    }
    if (!offscreen(0xD650U)) return;
    set(0xD5F0U);
}

// P1 0x00D370..0x00D3A5, state
void CampaignActor::f_00D370() {
    release_palettes();
    palette(0x208U, 0U);
    word(0x64U, 0x8843U);
    word(0x1EU, 0x8843U);
    anim(0xD816U, 0x100U);
    set(0xD3A6U);
    f_00D3A6();
}

// P1 0x00D3A6..0x00D3F7, state
void CampaignActor::f_00D3A6() {
    refresh();
    f_003094();
    tick();
    word(0x26U, 0x80U);
    const auto a0 = lng(0xCU);
    if (r16(a0 + 0x6CU) != 0U) word(0x26U, 0x100U);
    if (r8(a0 + 0x5EU) == 0xFFU) set(0xD576U);
    if (!offscreen(0xD648U)) return;
    set(0xD5F0U);
}

// P1 0x00D3F8..0x00D447, state
void CampaignActor::f_00D3F8() {
    snap_to_floor();
    release_palettes();
    palette(0x22EU, 0U);
    byte(0x5EU) = 0U;
    byte(0x5FU) = 0U;
    word(0x4EU, 1U);
    word(0x64U, 0x8844U);
    word(0x1EU, 0x8844U);
    const auto a0 = u32(spawn(0xD370U, 0x1DU).a0);
    place(a0, 0U, 0U);
    f_00D448();
}

// P1 0x00D448..0x00D45D, state
void CampaignActor::f_00D448() {
    anim(0xD700U, 0x100U);
    set(0xD45EU);
    f_00D45E();
}

// P1 0x00D45E..0x00D4CB, state
void CampaignActor::f_00D45E() {
    refresh();
    f_003094();
    tick();
    const auto v = u32(r16(lng(0xCU) + 0x6CU));
    if (u16(v) == 1U || u16(v) == 2U) {
        word(0x6CU, v);
        set(0xD4CCU);
    }
    if (hurt()) {
        if (!bit(0x14U, 7U)) {
            byte(0x58U) = 0U;
        } else {
            set(0xD556U);
        }
    }
    if (!offscreen(0xD648U)) return;
    set(0xD5F8U);
}

// P1 0x00D4CC..0x00D4FF, state
void CampaignActor::f_00D4CC() {
    if (word(0x6CU) != 1U) {
        anim(0xD734U, 0x100U);
        set(0xD500U);
        f_00D500();
        return;
    }
    anim(0xD7C8U, 0x100U);
    set(0xD500U);
    f_00D500();
}

// P1 0x00D500..0x00D555, state
void CampaignActor::f_00D500() {
    refresh();
    f_003094();
    if (tick()) set(0xD448U);
    if (hurt()) {
        if (!bit(0x14U, 7U)) {
            byte(0x58U) = 0U;
        } else {
            set(0xD556U);
        }
    }
    if (!offscreen(0xD648U)) return;
    set(0xD5F8U);
}

// P1 0x00D556..0x00D575, state
void CampaignActor::f_00D556() {
    byte(0x5EU) = 0xFFU;
    w8(lng(0xCU) + 0x5FU, 0xFFU);
    sound(0x109FU);
    f_00507E();
}

// P1 0x00D576..0x00D58D, state
void CampaignActor::f_00D576() {
    word(0x26U, 0x100U);
    byte(0x14U) |= 8U;
    word(0x6EU, 0x14U);
    set(0xD58EU);
    f_00D58E();
}

// P1 0x00D58E..0x00D5C5, state
void CampaignActor::f_00D58E() {
    refresh();
    f_003094();
    tick();
    if (offscreen(0xD648U)) set(0xD5F8U);
    const auto v = u32(word(0x6EU));
    word(0x6EU, v - 1U);
    if (u16(v) != 1U) return;
    leave();
}

// P1 0x00D5F0..0x00D5F5, state
void CampaignActor::f_00D5F0() {
    leave();
}

// P1 0x00D5F8..0x00D607, state
void CampaignActor::f_00D5F8() {
    w8(lng(0xCU) + 0x5FU, 0xFFU);
    leave_with_children();
}

// P1 0x00D60A..0x00D627, animation callback
void CampaignActor::f_00D60A() {
    const auto d0 = u8(rng());
    const auto v = u16(d0 & 3U);
    w16(lng(0xCU) + 0x6CU, r16(s16(v + v) + 0xD628U));
}

// P1 0x0103CA..0x0103E5, state
void CampaignActor::f_0103CA() {
    f_085F4E(u16(0xFFE1U), u16(0xFFE1U), u16(0xFFE1U), u8(0U));
    f_098C14();
    set(0x103E6U);
}

// P1 0x0103E6..0x0104AF, state
void CampaignActor::f_0103E6() {
    f_07905C();
    scene_sprites(0xFF12U);
    scene_camera(0xFF52U);
    spawn(0x10652U, 0x2CU);
    w16(u32(spawn(0x1059EU, 0x2CU).a0) + 0x70U, 0U);
    w16(u32(spawn(0x1059EU, 0x2CU).a0) + 0x70U, 1U);
    w16(u32(spawn(0x107A2U, 0x2CU).a0) + 0x70U, 0U);
    w16(u32(spawn(0x107A2U, 0x2CU).a0) + 0x70U, 1U);
    w16(u32(spawn(0x107A2U, 0x2CU).a0) + 0x70U, 2U);
    w16(u32(spawn(0x107A2U, 0x2CU).a0) + 0x70U, 3U);
    sound(0x30U);
    word(0x6CU, 0U);
    byte(0x5EU) = 0U;
    set(0x104B0U);
    f_0104B0();
}

// P1 0x0104B0..0x010561, state
void CampaignActor::f_0104B0() {
    if (sword(0x6CU) < 0x14) {
        word(0x6CU, word(0x6CU) + 1U);
        if (word(0x6CU) == 2U) f_085F4E(u16(0U), u16(0U), u16(0U), u8(8U));
        return;
    }
    if (byte(0x5EU) == 0xFFU) {
        const auto got = f_098D22();
        const u8 d0 = got.d0;
        const u32 a0 = got.a0;
        if (d0 == 0U) {
            byte(0x5EU) = 0U;
            word(0x6CU, 0x5AU);
            f_098C14();
            set(0x10562U);
        } else {
            f_078C3C(u16(0x727BU), u16(3U), u8(0U), u16(2U), a0);
        }
    }
    if (byte(0x5EU) != 4U) return;
    byte(0x5EU) = 0xFFU;
    f_098C24();
    w16(u32(spawn(0x106AAU, 0x2CU).a0) + 0x70U, 0U);
    w16(u32(spawn(0x106AAU, 0x2CU).a0) + 0x70U, 1U);
}

// P1 0x010562..0x01058F, state
void CampaignActor::f_010562() {
    const auto v = u32(word(0x6CU));
    word(0x6CU, v - 1U);
    if (u16(v) != 1U) return;
    f_098C24();
    const auto a0 = lng(0xCU);
    f_085F4E(u16(0xFFE1U), u16(0xFFE1U), u16(0xFFE1U), u8(0U));
    w8(a0 + 0x5EU, 0xFFU);
    leave_with_children();
}

// P1 0x010590..0x01059D, routine
void CampaignActor::f_010590() {
    refresh();
    tick();
}

// P1 0x01059E..0x0105C1, state
void CampaignActor::f_01059E() {
    word(0x6EU, word(0x70U) != 0U ? 0x731BU : 0x709BU);
    word(0x6CU, 0U);
    set(0x105C2U);
    f_0105C2();
}

// P1 0x0105C2..0x010651, state
void CampaignActor::f_0105C2() {
    if (f_098C3A()) {
        f_078E92(word(0x6EU), u16(0U), 0xFEDCU, 0x798FEU);
        word(0x6CU, word(0x6CU) + 1U);
        return;
    }
    if (f_098C92(word(0x70U)).d1 != 0xFFFFU) {
        f_078E92(word(0x6EU), u16(0U), 0xFF00U, 0x798FEU);
        word(0x6CU, word(0x6CU) + 1U);
        return;
    }
    u32 a0{};
    if ((word(0x6CU) & 0x10U) != 0U) {
        a0 = 0xFF00U;
    } else {
        const auto zero = !can_start(word(0x70U));
        a0 = zero ? 0xFECAU : 0xFEEEU;
    }
    f_078E92(word(0x6EU), u16(0U), a0, 0x798FEU);
    word(0x6CU, word(0x6CU) + 1U);
}

// P1 0x010652..0x0106A3, state
void CampaignActor::f_010652() {
    word(0x64U, 0xC0U);
    word(0x1EU, 0xC0U);
    release_palettes();
    palette(0x34U, 0U);
    byte(0x13U) |= 4U;
    f_002EA6(u16(0xA0U), u16(0x1A0U), 0U);
    anim(0x10120U, 0x100U);
    set(0x106A4U);
}

// P1 0x0106A4..0x0106A9, state
void CampaignActor::f_0106A4() {
    f_010590();
}

// P1 0x0106AA..0x010711, state
void CampaignActor::f_0106AA() {
    word(0x64U, 0x60U);
    word(0x1EU, 0x60U);
    release_palettes();
    palette(0x33U, 0U);
    palette(0x9EU, 0U);
    f_002EA6(u16(0xA0U), u16(0x1A0U), 0U);
    byte(0x13U) |= 4U;
    word(0x6CU, 4U);
    byte(0x5EU) = 0U;
    word(0x78U, 0xFFFFU);
    byte(0x7AU) = 0xFFU;
    set(0x10712U);
}

// P1 0x010712..0x0107A1, state
void CampaignActor::f_010712() {
    const auto v = u32(word(0x6CU));
    word(0x6CU, v - 1U);
    if (u16(v) == 1U) {
        word(0x6CU, 4U);
        byte(0x5EU) = u8(byte(0x5EU) + 1U);
    }
    if (bit(0x5EU, 0U)) {
        byte(0x12U) = byte(0x18U);
    } else {
        byte(0x12U) = byte(0x17U);
    }
    const auto got = f_098C92(word(0x70U));
    const u16 d1 = got.d1;
    const u16 d2 = got.d2;
    if (d1 == 0xFFFFU) return;
    if (byte(0x7AU) != 0U) {
        byte(0x7AU) = 0U;
        word(0x78U, d2);
    } else {
        if (d2 != word(0x78U)) {
            word(0x78U, d2);
            sound(0x10D6U);
        }
    }
    anim(r32(r32(s16(word(0x70U) << 2) + 0x100F8U) + s16(d2 << 2)), 0x100U);
    f_010590();
}

// P1 0x0107A2..0x010831, state
void CampaignActor::f_0107A2() {
    word(0x64U, 0x80U);
    word(0x1EU, 0x80U);
    release_palettes();
    palette(0x36U, 0U);
    const auto v = u16(word(0x70U) << 2);
    f_002EA6(r16(s16(v) + 0xFFB8U), r16(s16(v) + 0xFFBAU), 0U);
    anim(0x10198U, 0x100U);
    const auto a0 = u32(spawn(0x10AF2U, 0x2CU).a0);
    w16(a0 + 0x70U, word(0x70U));
    word(0x6CU, u16(random(0xAU)) + 0x14U);
    word(0x6EU, 0U);
    byte(0x5FU) = 0U;
    byte(0x5EU) = 0U;
    set(0x10832U);
}

// P1 0x010832..0x010897, state
void CampaignActor::f_010832() {
    f_010590();
    if (byte(0x5FU) == 0U) {
        const auto v = u32(word(0x6CU));
        word(0x6CU, v - 1U);
        if (u16(v) == 1U) byte(0x5FU) = 1U;
        return;
    }
    if (word(0x6EU) == 0U) {
        word(0x2CU, word(0x2CU) - 2U);
        word(0x6EU, 0xFFFFU);
        sound(0x10E3U);
        return;
    }
    word(0x2CU, word(0x2CU) + 0xAU);
    if (sword(0x2CU) >= 0x170) byte(0x5FU) = 2U;
    if (sword(0x2CU) < 0x1B0) return;
    set(0x10898U);
}

// P1 0x010898..0x0108A1, state
void CampaignActor::f_010898() {
    if (byte(0x5EU) == 0U) return;
    const auto a0 = lng(0xCU);
    w8(a0 + 0x5EU, r8(a0 + 0x5EU) + 1U);
    byte(0x5FU) = 3U;
    set(0x108BAU);
    f_0108BA();
}

// P1 0x0108BA..0x010957, state
void CampaignActor::f_0108BA() {
    byte(0x5FU) = 0U;
    const auto got = f_098C92(u16(0U));
    const u16 d1 = got.d1;
    const u16 d2 = got.d2;
    if (d1 == 1U && d2 == word(0x70U)) byte(0x5FU) = 1U;
    const auto got_2 = f_098C92(u16(1U));
    const u16 d1_2 = got_2.d1;
    const u16 d2_2 = got_2.d2;
    if (d1_2 == 1U && d2_2 == word(0x70U)) byte(0x5FU) = 1U;
    if (byte(0x5FU) == 0U) return;
    sound(0x1124U);
    word(0x6CU, 0xAU);
    const auto a0 = u32(spawn(0x10A6CU, 0x2CU).a0);
    w16(a0 + 0x70U, word(0x70U));
    palette(0x35U, 0U);
    anim(0x1018CU, 0x100U);
    byte(0x7AU) = 0U;
    set(0x10958U);
}

// P1 0x010958..0x0109C3, state
void CampaignActor::f_010958() {
    f_010590();
    if (word(0x6CU) != 0U) {
        word(0x6CU, word(0x6CU) - 1U);
        return;
    }
    if (byte(0x7AU) == 0U) {
        sound(0x10E2U);
        byte(0x7AU) = 0xFFU;
    }
    word(0x2CU, word(0x2CU) - 0x10U);
    if (sword(0x2CU) <= 0x12C) {
        word(0x6EU, 0U);
        word(0x2CU, 0x12CU);
        word(0x76U, word(0x2CU));
        const auto a0 = u32(spawn(0x109F8U, 0x2CU).a0);
        w16(a0 + 0x70U, word(0x70U));
        set(0x109C4U);
    }
}

// P1 0x0109C4..0x0109F7, state
void CampaignActor::f_0109C4() {
    f_010590();
    if (sword(0x6EU) >= 0x10) {
        word(0x2CU, word(0x76U));
        return;
    }
    const auto v = word(0x6EU);
    word(0x2CU, r16(s16(v + v) + 0x101E2U) + word(0x76U));
    word(0x6EU, word(0x6EU) + 1U);
}

// P1 0x0109F8..0x010A53, state
void CampaignActor::f_0109F8() {
    word(0x64U, 0x80U);
    word(0x1EU, 0x80U);
    release_palettes();
    palette(0x204U, 0U);
    anim(0x101A4U, 0x100U);
    const auto v = u16(word(0x70U) << 2);
    f_002EA6(r16(s16(v) + 0xFFB8U), r16(s16(v) + 0xFFBAU), 0U);
    byte(0x13U) |= 4U;
    set(0x10A54U);
}

// P1 0x010A54..0x010A6B, state
void CampaignActor::f_010A54() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x010A6C..0x010ACF, state
void CampaignActor::f_010A6C() {
    word(0x64U, 0xA0U);
    word(0x1EU, 0xA0U);
    release_palettes();
    const auto v = word(0x70U);
    palette(r16(s16(v + v) + 0xFFB0U), 0U);
    anim(r32(s16(word(0x70U) << 2) + 0xFFA0U), 0x100U);
    const auto a0 = lng(0xCU);
    word(0x28U, r16(a0 + 0x28U));
    word(0x2CU, r16(a0 + 0x2CU));
    word(0x28U, word(0x28U) - 0x20U);
    word(0x2CU, word(0x2CU) + 0x20U);
    set(0x10AD0U);
}

// P1 0x010AD0..0x010AF1, state
void CampaignActor::f_010AD0() {
    f_010590();
    const auto a0 = lng(0xCU);
    word(0x28U, r16(a0 + 0x28U));
    word(0x2CU, r16(a0 + 0x2CU));
    word(0x28U, word(0x28U) - 0x20U);
    word(0x2CU, word(0x2CU) + 0x20U);
}

// P1 0x010AF2..0x010B8F, state
void CampaignActor::f_010AF2() {
    word(0x64U, 0x40U);
    word(0x1EU, 0x40U);
    release_palettes();
    const auto v = u16(word(0x70U) << 2);
    f_002EA6(r16(s16(v) + 0xFFB8U), r16(s16(v) + 0xFFBAU), 0U);
    const auto a0 = r32(s16(v) + 0xFFC8U);
    palette(r16(a0 + 2U), 1U);
    palette(r16(a0 + 6U), 1U);
    palette(r16(a0 + 0xAU), 1U);
    anim(r32(s16(v) + 0x10008U), 0x100U);
    byte(0x5FU) = 0U;
    byte(0x5EU) = 0U;
    word(0x72U, 0U);
    set(0x10B90U);
}

// P1 0x010B90..0x010C0B, state
void CampaignActor::f_010B90() {
    const auto got = f_098C92(u16(0U));
    const u16 d1 = got.d1;
    const u16 d2 = got.d2;
    if (d1 != 0xFFFFU && d2 == word(0x70U)) byte(0x5EU) = 1U;
    const auto got_2 = f_098C92(u16(1U));
    const u16 d1_2 = got_2.d1;
    const u16 d2_2 = got_2.d2;
    if (d1_2 != 0xFFFFU && d2_2 == word(0x70U)) byte(0x5EU) = 1U;
    f_010590();
    if (s8(r8(lng(0xCU) + 0x5FU)) < 2) return;
    if (byte(0x5EU) == 0U) {
        w8(lng(0xCU) + 0x5EU, 0xFFU);
        set(0x10C3CU);
        return;
    }
    word(0x6EU, 0U);
    set(0x10C0CU);
}

// P1 0x010C0C..0x010C3B, state
void CampaignActor::f_010C0C() {
    if (sword(0x6EU) < 0x20) {
        f_010D4A(u8(word(0x6EU)));
        word(0x6EU, word(0x6EU) + 1U);
        f_010590();
        return;
    }
    w8(lng(0xCU) + 0x5EU, 0xFFU);
    set(0x10C3CU);
    f_010590();
}

// P1 0x010C3C..0x010CCB, state
void CampaignActor::f_010C3C() {
    byte(0x5EU) = 0U;
    const auto got = f_098C92(u16(0U));
    const u16 d1 = got.d1;
    const u16 d2 = got.d2;
    if (d2 == word(0x70U) && d1 != 0xFFFFU) {
        byte(0x5EU) = 1U;
        if (d1 == 1U) byte(0x5EU) = 2U;
    }
    const auto got_2 = f_098C92(u16(1U));
    const u16 d1_2 = got_2.d1;
    const u16 d2_2 = got_2.d2;
    if (d2_2 == word(0x70U) && d1_2 != 0xFFFFU) {
        byte(0x5EU) = 1U;
        if (d1_2 == 1U) byte(0x5EU) = 2U;
    }
    if (byte(0x5EU) == 0U) {
        f_010D98();
        f_010590();
        return;
    }
    f_010D4A(u8(0x20U));
    if (byte(0x5EU) != 2U) {
        f_010590();
        return;
    }
    set(0x10CCCU);
    f_010590();
}

// P1 0x010CCC..0x010D2B, state
void CampaignActor::f_010CCC() {
    fade_palette_slot(byte(0x17U), 0U, 0x20U);
    fade_palette_slot(byte(0x18U), 0U, 0x20U);
    fade_palette_slot(byte(0x19U), 0U, 0x20U);
    anim(r32(s16(word(0x70U) << 2) + 0x10018U), 0x100U);
    word(0x6CU, 2U);
    set(0x10D2CU);
    f_010D2C();
}

// P1 0x010D2C..0x010D49, state
void CampaignActor::f_010D2C() {
    if (word(0x6CU) == 0U) {
        f_010590();
        return;
    }
    const auto v = u32(word(0x6CU));
    word(0x6CU, v - 1U);
    if (u16(v) != 1U) {
        f_010590();
        return;
    }
    f_010D4A(u8(0x20U));
    f_010590();
}

// P1 0x010D4A..0x010D97, routine
void CampaignActor::f_010D4A(u8 d2) {
    const auto a0 = r32(s16(word(0x70U) << 2) + 0xFFC8U);
    fade_palette_slot(byte(0x17U), r16(a0), d2);
    fade_palette_slot(byte(0x18U), r16(a0 + 4U), d2);
    fade_palette_slot(byte(0x19U), r16(a0 + 8U), d2);
}

// P1 0x010D98..0x010DEB, routine
void CampaignActor::f_010D98() {
    const auto a0 = r32(s16(word(0x70U) << 2) + 0xFFC8U);
    fade_palette_slot(byte(0x17U), r16(a0 + 2U), 0x20U);
    fade_palette_slot(byte(0x18U), r16(a0 + 6U), 0x20U);
    fade_palette_slot(byte(0x19U), r16(a0 + 0xAU), 0x20U);
}

// P1 0x010DEC..0x010E17, routine
bool CampaignActor::f_010DEC() {
    // `r.cycles`: the 68000's cycles through the RTS, but not the caller's JSR, nor what the routines that a path calls take.
    r.cycles += 48U + 8U;
    refresh();
    auto a0 = lng(0x98U);
    auto d5 = word(0xA0U);
    while (ok) {
        const auto v = u32(r8(a0));
        r.cycles += 34U + 54U;
        if (u8(v) >= 0xBU) {
            fail("trap");
            return {};
        }
        switch (r32(s16((v & 0xFU) << 2) + 0x10E18U)) {
        case 0x10F0AU: {
            r.cycles += 80U;
            word(0xA2U, r8(a0 + 1U) << 8);
            lng(0x98U, a0 + 2U);
            a0 = a0 + 2U;
            continue;
        }
        case 0x10F3EU: {
            r.cycles += 18U;
            if (d5 == 0U) break;
            r.cycles += 2U + 96U;
            const u32 d0 = ((u32(r16(a0 + 2U)) << 16) & 0xFFFF0000U) - (lng(0x9CU) & 0xFFFFFF00U);
            if (d0 < 0x1000000U) {
                const auto d0_2 = u16(d0 >> 8);
                r.cycles += 2U + 38U;
                if (d5 >= d0_2) {
                    r.cycles += 2U + 152U;
                    byte(0x9EU) = 0U;
                    word(0x9CU, 0U);
                    f_011018(d0_2, byte(0xA2U));
                    lng(0x98U, a0 + 4U);
                    a0 = a0 + 4U;
                    d5 = u16(d5 - d0_2);
                    continue;
                }
            }
            break;
        }
        case 0x10FB2U: {
            r.cycles += 18U;
            if (d5 == 0U) break;
            r.cycles += 120U - 2U;
            const u32 d0_3 = (((u32(r16(a0 + 4U)) << 16) & 0xFFFF0000U) >> 8) - (lng(0x9CU) & 0xFFFFFF00U);
            if (d0_3 < 0x1000000U) {
                const auto d0_4 = u16(d0_3 >> 8);
                r.cycles += 38U - 2U;
                if (d5 >= d0_4) {
                    r.cycles += 180U + 10U - 2U;
                    byte(0x9EU) = 0U;
                    word(0x9CU, 0U);
                    f_011018(d0_4, byte(0xA2U));
                    byte(0xA2U) = u8(byte(0xA2U) + r8(a0 + 1U));
                    u32 a0_2{};
                    if (byte(0xA2U) != r8(a0 + 2U)) {
                        a0_2 = a0;
                    } else {
                        r.cycles += 2U + 24U;
                        lng(0x98U, a0 + 6U);
                        a0_2 = a0 + 6U;
                    }
                    a0 = a0_2;
                    d5 = u16(d5 - d0_4);
                    continue;
                }
            }
            break;
        }
        case 0x10F1EU: {
            word(0x9CU, word(0x9CU) + 1U);
            r.cycles += 50U + 36U;
            if (r16(a0 + 2U) > word(0x9CU)) return false;
            r.cycles += 2U + 40U;
            word(0x9CU, 0U);
            lng(0x98U, a0 + 4U);
            return false;
        }
        case 0x10E6CU: {
            r.cycles += 42U;
            const auto a0_3 = r32(a0 + 2U);
            lng(0x98U, a0_3);
            a0 = a0_3;
            continue;
        }
        case 0x10EEAU: {
            r.cycles += 98U;
            const auto d0_5 = r32(a0 + 4U);
            const auto v_2 = u32(r16(a0 + 2U));
            if (u16(v_2) >= 0xA8U) {
                fail("trap");
                return {};
            }
            w32(a + s16(v_2), d0_5);
            lng(0x98U, a0 + 8U);
            a0 = a0 + 8U;
            continue;
        }
        case 0x10ECAU: {
            r.cycles += 90U;
            const auto v_3 = r16(a0 + 2U);
            const auto v_4 = u32(r16(a0 + 4U));
            if (u16(v_4) >= 0xA8U) {
                fail("trap");
                return {};
            }
            w16(a + s16(v_4), v_3);
            lng(0x98U, a0 + 6U);
            a0 = a0 + 6U;
            continue;
        }
        case 0x10EAAU: {
            r.cycles += 90U;
            const auto v_5 = r8(a0 + 1U);
            const auto v_6 = u32(r16(a0 + 2U));
            if (u16(v_6) >= 0xA8U) {
                fail("trap");
                return {};
            }
            w8(a + s16(v_6), v_5);
            lng(0x98U, a0 + 4U);
            a0 = a0 + 4U;
            continue;
        }
        case 0x10E76U: {
            r.cycles += 118U;
            f_F10E7E(r32(a0 + 2U));
            lng(0x98U, a0 + 6U);
            a0 = a0 + 6U;
            continue;
        }
        case 0x10E8EU: {
            r.cycles += 118U;
            sound(r16(a0 + 2U));
            lng(0x98U, a0 + 4U);
            a0 = a0 + 4U;
            continue;
        }
        case 0x10E5CU: {
            r.cycles += 70U;
            f_011018(d5, byte(0xA2U));
            return true;
        }
        default: fail();
        }
        r.cycles += 36U;
        if (d5 == 0U) return false;
        r.cycles += 102U;
        lng(0x9CU, lng(0x9CU) + (u32(d5) << 8));
        f_011018(d5, byte(0xA2U));
        return false;
    }
    return {};
}

// P1 0x011018..0x011047, routine
void CampaignActor::f_011018(u16 d0, u8 d1) {
    r.cycles += 236U + 4U * u32(std::popcount(u16(d0 ^ (d0 << 1U))));      // MULS: 2 for every change between neighbouring bits
    const auto v = u16(d1 + d1);
    const auto d3 = u32(s16(r16(s16(v) + 0x2E0106U)) * s16(d0));
    const auto d2 = u32(s16(r16(s16(v) + 0x2E0086U)) * s16(d0));
    lng(0x30U, d3);
    lng(0x34U, d2);
    lng(0x28U, lng(0x28U) + d3);
    lng(0x2CU, lng(0x2CU) + d2);
}

// P1 0x011048..0x0110AF, state
void CampaignActor::f_011048() {
    f_012BF8();
    byte(0x5EU) = 0U;
    byte(0x5FU) = 0U;
    const auto d0 = u8(rng());
    const auto v = u32(byte(0x85U));
    if (u8(v) == 0U) {
        set(0x113B2U);
        return;
    }
    auto d2 = u16(((0U & 0xFF00U) | u8(v)) - 1U);
    auto d1 = u16(0U);
    while (ok) {
        const auto a0 = u32(spawn(0x110C4U, 0x1DU).a0);
        w32(a0 + 0x28U, 0x1200000U);
        w32(a0 + 0x2CU, 0x1C00000U);
        w16(a0 + 0x6EU, d0 & 3U);
        w16(a0 + 0x72U, d1);
        if (u16(d2 - 1U) == 0xFFFFU) break;
        d2 = u16(d2 - 1U);
        d1 = u16(d1 + 1U);
    }
    set(0x110B0U);
    f_0110B0();
}

// P1 0x0110B0..0x0110C3, state
void CampaignActor::f_0110B0() {
    if (byte(0x85U) != byte(0x5EU)) return;
    set(0x113B2U);
}

// P1 0x0110C4..0x01116B, state
void CampaignActor::f_0110C4() {
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    palette(0x332U, 0U);
    const auto v = u16(word(0x6EU) << 3);
    const auto a1 = r32(s16(v) + 0x143A0U);
    const auto a2 = r32(s16(v) + 0x143A4U);
    const auto v_2 = word(0x72U);
    byte(0x1CU) = r8(a2 + s16(v_2));
    byte(0x1DU) = r8(a2 + s16(v_2));
    const auto v_3 = u16(v_2 + v_2);
    const auto v_4 = u16(v_3 + v_3);
    word(0x28U, word(0x28U) + r16(a1 + s16(v_4)));
    word(0x2CU, word(0x2CU) + r16(a1 + 2U + s16(v_4)));
    byte(0x5FU) = 0U;
    if (word(0x72U) == 0U) sound(0x10BAU);
    f_00305A();
    lng(0x30U, 0xFFFD0000U);
    lng(0x34U, 0U);
    anim(0x1312CU, 0x100U);
    spawn(0x11AD6U, 0x1DU);
    set(0x1116CU);
    f_01116C();
}

// P1 0x01116C..0x01119F, state
void CampaignActor::f_01116C() {
    advance();
    tick();
    if (sword(0x3CU) < 0xE0) set(0x111A0U);
    if (!offscreen(0x140F0U)) return;
    set(0x113A2U);
}

// P1 0x0111A0..0x0111B5, state
void CampaignActor::f_0111A0() {
    anim(0x13138U, 0x100U);
    set(0x111B6U);
    f_0111B6();
}

// P1 0x0111B6..0x0111E3, state
void CampaignActor::f_0111B6() {
    advance();
    if (tick()) set(0x111E4U);
    if (!offscreen(0x140F0U)) return;
    set(0x113A2U);
}

// P1 0x0111E4..0x01121D, state
void CampaignActor::f_0111E4() {
    const auto got = polar(0x40000U, 0x88U);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0);
    lng(0x34U, d1);
    byte(0x5FU) = 0U;
    word(0x80U, 0xFFE0U);
    if (word(0x72U) != 0U) {
        set(0x1121EU);
        f_01121E();
        return;
    }
    sound(0x10B9U);
    set(0x1121EU);
    f_01121E();
}

// P1 0x01121E..0x011291, state
void CampaignActor::f_01121E() {
    advance();
    f_012C3A();
    if (byte(0x5FU) == 0U && byte(0x1CU) >= 0x80U) {
        byte(0x5FU) = 0xFFU;
        word(0x64U, 0xE0EFU);
        word(0x1EU, 0xE0EFU);
    }
    tick();
    if (byte(0x1CU) != 0xFFU) {
        byte(0x1CU) = u8(byte(0x1CU) + 3U);
        byte(0x1DU) = u8(byte(0x1DU) + 3U);
        if (byte(0x1CU) <= 2U) {
            byte(0x1CU) = 0xFFU;
            byte(0x1DU) = 0xFFU;
        }
    }
    if (!offscreen(0x140F0U)) return;
    set(0x113A2U);
}

// P1 0x011292..0x011347, state
void CampaignActor::f_011292() {
    release_palettes();
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    palette(0x333U, 0U);
    const auto v = u16(word(0x6EU) << 3);
    word(0x28U, r16(s16(v) + 0x14234U));
    word(0x2CU, r16(s16(v) + 0x14236U));
    word(0x76U, r16(s16(v) + 0x14238U));
    if (r16(s16(v) + 0x1423AU) != 0U) {
        byte(0x13U) |= 1U;
    } else {
        byte(0x13U) &= 0xFEU;
    }
    byte(0x1CU) = 0x80U;
    byte(0x1DU) = 0x80U;
    byte(0x5FU) = 0xFFU;
    byte(0x5EU) = 0U;
    const auto v_2 = word(0x6EU);
    const auto v_3 = u16(v_2 + v_2);
    lng(0x98U, r32(s16(v_3 + v_3) + 0x1421CU));
    word(0x9CU, 0U);
    byte(0x9EU) = 0U;
    byte(0x85U) = 0U;
    f_00305A();
    sound(0x10BAU);
    spawn(0x11AD6U, 0x1DU);
    set(0x11348U);
}

// P1 0x011348..0x01136F, state
void CampaignActor::f_011348() {
    const auto v = word(0x72U);
    word(0x4EU, r16(r32(lng(0xCU) + 0xCU) + s16(v + v + 0x6EU)));
    f_0063CE(u16(0xFFF0U));
    set(0x11370U);
    f_011370();
}

// P1 0x011370..0x0113A1, state
void CampaignActor::f_011370() {
    f_01299A();
    if (f_010DEC()) set(0x113A2U);
    tick();
    if (!offscreen(0x140F0U)) return;
    set(0x113A2U);
}

// P1 0x0113A2..0x0113AF, state
void CampaignActor::f_0113A2() {
    const auto a0 = lng(0xCU);
    w8(a0 + 0x5EU, r8(a0 + 0x5EU) + 1U);
    leave_with_children();
}

// P1 0x0113B2..0x01141D, state
void CampaignActor::f_0113B2() {
    word(0x6EU, 0xFFFFU);
    word(0x70U, 0xFFFFU);
    word(0x72U, 0xFFFFU);
    word(0x74U, 0xFFFFU);
    word(0x76U, 0xFFFFU);
    word(0x78U, 0xFFFFU);
    word(0x7AU, 0xFFFFU);
    word(0x7CU, 0xFFFFU);
    word(0x6CU, 0U);
    byte(0x82U) = 0U;
    byte(0x84U) = 0U;
    byte(0x83U) = 0U;
    word(0x7EU, u16(difficulty(0xF6CDAU)));
    word(0x80U, u16(difficulty(0xF6CECU)));
    word(0x4EU, u16(difficulty(0xF6D0EU)));
    set(0x1141EU);
    f_01141E();
}

// P1 0x01141E..0x0114CB, state
void CampaignActor::f_01141E() {
    u16 d0{};
    u16 d0_3{};
    u16 d0_2{};
    u32 a0{};
    u16 v{};
    u8 v_2{};
    if (byte(0x86U) == 0U) {
        byte(0x5EU) = 0xFFU;
        leave();
        return;
    }
    word(0x6CU, word(0x6CU) + 1U);
    if (sword(0x6CU) < sword(0x80U)) return;
    word(0x6CU, 0U);
    d0 = u16(0U);
    while (ok) {
        if ((shr(byte(0x83U), d0 & 7U) & 1U) != 0U && (shr(byte(0x84U), d0 & 7U) & 1U) == 0U) {
            d0_3 = d0;
            break;
        }
        if (s16(d0 + 1U) < 8) {
            d0 = u16(d0 + 1U);
            continue;
        }
        d0_2 = u16(0U);
        while (ok) {
            if ((shr(byte(0x83U), d0_2 & 7U) & 1U) == 0U) {
                d0_3 = d0_2;
                break;
            }
            if (s16(d0_2 + 1U) >= 8) goto at_0114C4;
            d0_2 = u16(d0_2 + 1U);
        }
        break;
    at_0114C4:
        set(0x114CCU);
        return;
    }
    a0 = u32(spawn(0x114FEU, 0x1DU).a0);
    w16(a0 + 0x72U, d0_3);
    byte(0x83U) = u8(byte(0x83U) | shl(1U, d0_3 & 7U));
    byte(0x84U) = u8(byte(0x84U) | shl(1U, d0_3 & 7U));
    v = u16(d0_3 + d0_3 + 0x6EU);
    if (r16(a + s16(v)) == 0xFFFFU) w16(a + s16(v), word(0x4EU));
    w16(a0 + 0x4EU, r16(a + s16(v)));
    byte(0x82U) = u8(byte(0x82U) + 1U);
    v_2 = byte(0x82U);
    if (s8(v_2) >= s8(byte(0x86U)) || s8(v_2) >= s8(byte(0x87U))) goto at_0114C4;
}

// P1 0x0114CC..0x0114FD, state
void CampaignActor::f_0114CC() {
    if (byte(0x86U) == 0U) {
        byte(0x5EU) = 0xFFU;
        leave();
        return;
    }
    if (byte(0x82U) != 0U) return;
    word(0x6CU, word(0x6CU) + 1U);
    if (sword(0x6CU) < sword(0x7EU)) return;
    word(0x6CU, 0U);
    set(0x1141EU);
}

// P1 0x0114FE..0x011555, state
void CampaignActor::f_0114FE() {
    palette(0x248U, 0U);
    flash_palette(0x30CU);
    word(0x64U, 0x8800U);
    word(0x1EU, 0x8800U);
    byte(0x5EU) = 0U;
    lng(0x50U, 0x140C8U);
    const auto a0 = u32(spawn(0x11292U, 0x1DU).a0);
    w16(a0 + 0x72U, word(0x72U));
    w16(a0 + 0x6EU, word(0x6EU));
    w16(a0 + 0x4EU, word(0x4EU));
    set(0x11556U);
    f_011556();
}

// P1 0x011556..0x011591, state
void CampaignActor::f_011556() {
    if (byte(0x5EU) == 0U) return;
    f_01288A();
    f_00305A();
    spawn(0x11604U, 0x1DU);
    spawn(0x11AD6U, 0x1DU);
    set(0x11592U);
}

// P1 0x011592..0x0115B5, state
void CampaignActor::f_011592() {
    const auto v = word(0x72U);
    word(0x4EU, r16(lng(0xCU) + s16(v + v + 0x6EU)));
    f_0063CE(u16(0xFFE0U));
    set(0x115B6U);
    f_0115B6();
}

// P1 0x0115B6..0x011603, state
void CampaignActor::f_0115B6() {
    f_01299A();
    if (f_010DEC()) set(0x12368U);
    tick();
    if (hurt()) byte(0x58U) = 0U;
    if (bit(0x14U, 7U)) f_011BE0();
    if (!offscreen(0x140F8U)) return;
    set(0x123AAU);
}

// P1 0x011604..0x011677, state
void CampaignActor::f_011604() {
    release_palettes();
    palette(0x249U, 0U);
    flash_palette(0x30CU);
    word(0x76U, u16(difficulty(0xF6E3EU)));
    f_003076(u16(0U), u16(0U));
    if ((r8(lng(0xCU) + 0x13U) & 1U) != 0U) {
        anim(0x13EA8U, 0x100U);
        set(0x11678U);
        f_011678();
        return;
    }
    anim(0x13D9CU, 0x100U);
    set(0x11678U);
    f_011678();
}

// P1 0x011678..0x01173B, state
void CampaignActor::f_011678() {
    const u32 a0 = f_0129C6();
    if ((r8(a0 + 0x13U) & 1U) != 0U) {
        anim(0x13EA8U, 0x100U);
    } else {
        anim(0x13D9CU, 0x100U);
    }
    const auto a0_2 = lng(0xCU);
    byte(0x84U) = r8(a0_2 + 0x84U);
    if (r8(a0_2 + 0x85U) == 0xFFU) {
        if (bit(0x13U, 0U)) {
            byte(0x84U) = 0U;
        } else {
            byte(0x84U) = 0x10U;
        }
    }
    byte(0x1CU) = r8(a0_2 + 0x1CU);
    byte(0x1DU) = r8(a0_2 + 0x1DU);
    if (byte(0x84U) != 0x10U) {
        if (byte(0x84U) != 0U) {
            f_011A5E();
        } else {
            f_0119F6();
        }
    } else {
        f_0119F6();
    }
    refresh();
    if (r16(lng(0xCU) + 0x70U) == 0U) tick();
    if (f_011A70()) set(0x11768U);
    if (!f_011A8A()) {
        f_01173C();
        return;
    }
    set(0x11768U);
    f_01173C();
}

// P1 0x01173C..0x011767, routine
void CampaignActor::f_01173C() {
    const auto a0 = lng(0xCU);
    if (r8(a0 + 0x5EU) == 0xFFU) set(0x123D4U);
    if ((r8(a0 + 0x14U) & 0x80U) == 0U) return;
    f_00305A();
    set(0x507EU);
}

// P1 0x011768..0x0117D3, state
void CampaignActor::f_011768() {
    if (!bit(0x13U, 0U)) {
        if (byte(0x84U) != 0U) {
            anim(0x13CE8U, 0x100U);
        } else {
            anim(0x13D12U, 0x100U);
        }
        set(0x117D4U);
        f_0117D4();
        return;
    }
    if (byte(0x84U) != 0U) {
        anim(0x13D12U, 0x100U);
        set(0x117D4U);
        f_0117D4();
        return;
    }
    anim(0x13CE8U, 0x100U);
    set(0x117D4U);
    f_0117D4();
}

// P1 0x0117D4..0x01186B, state
void CampaignActor::f_0117D4() {
    const u32 a0 = f_0129C6();
    byte(0x84U) = r8(a0 + 0x84U);
    if (r8(a0 + 0x85U) == 0xFFU) {
        if (bit(0x13U, 0U)) {
            byte(0x84U) = 0U;
        } else {
            byte(0x84U) = 0x10U;
        }
    }
    byte(0x1CU) = r8(a0 + 0x1CU);
    byte(0x1DU) = r8(a0 + 0x1DU);
    if (byte(0x84U) != 0x10U) {
        if (byte(0x84U) != 0U) {
            f_011A5E();
        } else {
            f_0119F6();
        }
    } else {
        f_0119F6();
    }
    refresh();
    if (!tick()) {
        f_01173C();
        return;
    }
    const auto a0_2 = lng(0xCU);
    if (r8(a0_2 + 0x86U) != 0xFFU || r32(a0_2 + 0x50U) != 0U) {
        set(0x1186CU);
        f_01173C();
        return;
    }
    set(0x507EU);
    f_01173C();
}

// P1 0x01186C..0x0118FF, state
void CampaignActor::f_01186C() {
    f_00305A();
    byte(0x13U) &= 0xFDU;
    if (byte(0x84U) != 0U) {
        byte(0x13U) &= 0xFEU;
    } else {
        byte(0x13U) |= 1U;
    }
    byte(0x5EU) = 0U;
    word(0x80U, 0x10U);
    word(0x82U, 0U);
    lng(0x34U, 0U);
    if (byte(0x84U) != 0U) {
        lng(0x30U, 0xFFFB0000U);
    } else {
        lng(0x30U, 0x50000U);
    }
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    word(0x4EU, u16(difficulty(0xF6DFCU)));
    lng(0x50U, 0x140D4U);
    anim(0x13D3CU, 0x100U);
    set(0x11900U);
    f_011900();
}

// P1 0x011900..0x0119BD, state
void CampaignActor::f_011900() {
    fall_surface();
    f_0129D8();
    if (bit(0x13U, 6U)) set(0x12868U);
    if (byte(0x5EU) == 0U) {
        if (f_01206E()) {
            byte(0x5EU) = 0xFFU;
            if (s8(r8(r32(lng(0xCU) + 0xCU) + 0x8CU)) >= 2) {
                const auto a0 = u32(spawn(0x550EU, 0x1DU).a0);
                w16(a0 + 0x1EU, 0x1001U);
                w16(a0 + 0x2CU, 0x120U);
            }
        }
    }
    f_0119BE();
    refresh();
    tick();
    if (u16(u32(strike(0x140E0U).hit_class)) != 0U) set(0x12868U);
    if (hurt()) byte(0x58U) = 0U;
    if (bit(0x14U, 7U)) set(0x12868U);
    if (!offscreen(0x140F8U)) return;
    set(0x123D4U);
}

// P1 0x0119BE..0x0119F5, routine
void CampaignActor::f_0119BE() {
    const auto d0 = lng(0x30U);
    if (s32(d0) >= 0) {
        const auto d0_2 = u32(s32(d0) >> 6);
        const auto v = lng(0x30U);
        lng(0x30U, v - d0_2);
        if (v >= d0_2) return;
        lng(0x30U, 0U);
        return;
    }
    const u32 d1 = 0U - d0;
    const auto d0_3 = u32(s32(0U - d0) >> 6);
    if (d1 >= d0_3) {
        lng(0x30U, 0U - (d1 - d0_3));
    } else {
        lng(0x30U, 0U);
    }
}

// P1 0x0119F6..0x011A5D, routine
void CampaignActor::f_0119F6() {
    if (bit(0x13U, 0U)) {
        if (byte(0x84U) != 0U) {
            lng(0x28U, 0xFFF80000U);
            lng(0x2CU, 0x100000U);
            return;
        }
        lng(0x28U, 0x80000U);
        lng(0x2CU, 0xFFF00000U);
        return;
    }
    if (byte(0x84U) != 0U) {
        lng(0x28U, 0xFFF80000U);
        lng(0x2CU, 0xFFF00000U);
    } else {
        lng(0x28U, 0x80000U);
        lng(0x2CU, 0x100000U);
    }
}

// P1 0x011A5E..0x011A6F, routine
void CampaignActor::f_011A5E() {
    lng(0x28U, 0U);
    lng(0x2CU, 0U);
}

// P1 0x011A70..0x011A89, routine
bool CampaignActor::f_011A70() {
    return r8(lng(0xCU) + 0x86U) == 0U ? true : false;
}

// P1 0x011A8A..0x011AD5, routine
bool CampaignActor::f_011A8A() {
    const auto a0 = lng(0xCU);
    if (r8(a0 + 0x86U) != 1U) return false;
    const auto a1 = r32(a0 + 0x7CU);
    if (s16(r16(a0 + 0x6EU)) >= 3) {
        if (s16(r16(a1 + 0x3CU) - word(0x3CU)) > 0x60) return false;
        return true;
    }
    if (s16(word(0x3CU) - r16(a1 + 0x3CU)) <= 0x60) return true;
    return false;
}

// P1 0x011AD6..0x011B43, state
void CampaignActor::f_011AD6() {
    release_palettes();
    palette(0x248U, 0U);
    flash_palette(0x30CU);
    f_003076(u16(0U), u16(0U));
    if ((r8(lng(0xCU) + 0x13U) & 1U) != 0U) {
        anim(0x138CAU, 0x100U);
        byte(0x5EU) = 0xFFU;
        set(0x11B44U);
        f_011B44();
        return;
    }
    anim(0x134ACU, 0x100U);
    byte(0x5EU) = 0U;
    set(0x11B44U);
    f_011B44();
}

// P1 0x011B44..0x011BDF, state
void CampaignActor::f_011B44() {
    f_0129C6();
    if (bit(0x13U, 0U)) {
        if (byte(0x5EU) == 0U) {
            anim(0x138CAU, 0x100U);
            byte(0x5EU) = 0xFFU;
        }
    } else {
        if (byte(0x5EU) != 0U) {
            anim(0x134ACU, 0x100U);
            byte(0x5EU) = 0U;
        }
    }
    const auto a0 = lng(0xCU);
    byte(0x84U) = r8(a0 + 0x84U);
    if (r8(a0 + 0x85U) == 0xFFU) {
        if (bit(0x13U, 0U)) {
            byte(0x84U) = 0U;
        } else {
            byte(0x84U) = 0x10U;
        }
    }
    byte(0x1CU) = r8(a0 + 0x1CU);
    byte(0x1DU) = r8(a0 + 0x1DU);
    if (r8(a0 + 0x5EU) == 0xFFU) {
        f_0123D4();
        return;
    }
    refresh();
    tick();
}

// P1 0x011BE0..0x011C49, routine
void CampaignActor::f_011BE0() {
    lng(0x50U, 0U);
    if (byte(0x86U) == 1U) byte(0x86U) = 0xFFU;
    const auto a0 = lng(0xCU);
    w8(a0 + 0x86U, r8(a0 + 0x86U) - 1U);
    const auto v = word(0x72U);
    w8(a0 + 0x83U, r8(a0 + 0x83U) & ~shl(1U, v & 7U));
    w8(a0 + 0x84U, r8(a0 + 0x84U) & ~shl(1U, v & 7U));
    w16(a0 + s16(v + v + 0x6EU), 0xFFFFU);
    w8(a0 + 0x82U, r8(a0 + 0x82U) - 1U);
    const auto d0 = u16((0U & 0xFF00U) | byte(0x5EU));
    const auto v_2 = u16(d0 + d0);
    const auto a0_2 = r32(s16(v_2 + v_2) + 0x142A4U);
    const auto d0_2 = u8(rng());
    const auto v_3 = u16(d0_2 & 7U);
    const auto v_4 = u16(v_3 + v_3);
    lng(0U, r32(a0_2 + s16(v_4 + v_4)));
}

// P1 0x011C4A..0x011CA1, state
void CampaignActor::f_011C4A() {
    lng(0x34U, 0xFFFE0000U);
    word(0x82U, 0xB000U);
    lng(0x30U, bit(0x13U, 0U) ? 0x40000U : 0xFFFC0000U);
    const auto d0 = u8(rng());
    word(0x6CU, (d0 & 0x3FU) + 0x3CU);
    byte(0x13U) &= 0xBFU;
    byte(0x85U) = 0xFFU;
    anim(0x13240U, 0x100U);
    set(0x11CA2U);
    f_011CA2();
}

// P1 0x011CA2..0x011CC7, state
void CampaignActor::f_011CA2() {
    const auto v = u32(word(0x6CU));
    word(0x6CU, v - 1U);
    if (u16(v) != 1U) {
        f_011CC8();
        return;
    }
    set(0x11CC8U);
    if (s32(u8(rng()) & 0xFU) > 5) {
        f_011CC8();
        return;
    }
    set(0x12192U);
    f_011CC8();
}

// P1 0x011CC8..0x011D17, state
void CampaignActor::f_011CC8() {
    fall_surface();
    if (bit(0x13U, 6U)) set(0x12084U);
    tick();
    if (f_01204C()) set(0x12192U);
    if (f_01206E()) set(0x12088U);
    if (!offscreen(0x140F8U)) return;
    set(0x12392U);
}

// P1 0x011D18..0x011D53, state
void CampaignActor::f_011D18() {
    if (!bit(0x13U, 0U)) {
        lng(0x98U, 0x12E84U);
    } else {
        lng(0x98U, 0x12EBCU);
    }
    byte(0x5EU) = 0U;
    word(0x9CU, 0U);
    byte(0x9EU) = 0U;
    byte(0x13U) &= 0xBFU;
    set(0x11DBAU);
    f_011DBA();
}

// P1 0x011D54..0x011DB9, state
void CampaignActor::f_011D54() {
    if (s8(byte(0xA2U)) < 0x18 || s8(byte(0xA2U)) > 0x68) {
        lng(0x98U, 0x12F4CU);
        if (bit(0x13U, 0U)) lng(0x98U, 0x12FC2U);
    } else {
        lng(0x98U, 0x12F8AU);
        if (bit(0x13U, 0U)) lng(0x98U, 0x13000U);
    }
    byte(0x5EU) = 0U;
    word(0x9CU, 0U);
    byte(0x9EU) = 0U;
    byte(0x13U) &= 0xBFU;
    set(0x11DBAU);
    f_011DBA();
}

// P1 0x011DBA..0x011E1F, state
void CampaignActor::f_011DBA() {
    f_01299A();
    if (f_010DEC()) set(0x12392U);
    const auto d0 = u8(tick_count().d0);
    if (bit(0x13U, 6U) && (d0 & 0xF0U) == 0U) set(0x12084U);
    if (f_01204C()) set(0x12192U);
    if (f_01206E()) set(0x12088U);
    if (!offscreen(0x140F8U)) return;
    set(0x12392U);
}

// P1 0x011E20..0x011E5F, state
void CampaignActor::f_011E20() {
    if (!bit(0x13U, 0U)) {
        lng(0x98U, 0x12EF4U);
    } else {
        lng(0x98U, 0x12F20U);
    }
    byte(0x5EU) = 0U;
    word(0x9CU, 0U);
    byte(0x9EU) = 0U;
    word(0x76U, word(0x76U) << 1);
    word(0x82U, 0U);
    byte(0x13U) &= 0xBFU;
    set(0x11E60U);
    f_011E60();
}

// P1 0x011E60..0x011E81, state
void CampaignActor::f_011E60() {
    const auto v = u16(word(0x76U) - word(0x82U));
    u16 d0{};
    if (s16(v) >= 0) {
        d0 = v;
    } else {
        word(0x82U, 0xE000U);
        set(0x11ED6U);
        d0 = u16(0U);
    }
    word(0x76U, d0);
    f_01299A();
    f_011E82();
}

// P1 0x011E82..0x011ED5, routine
void CampaignActor::f_011E82() {
    if (f_010DEC()) set(0x12392U);
    const auto d0 = u8(tick_count().d0);
    if (bit(0x13U, 6U) && (d0 & 0xF0U) == 0U) set(0x12084U);
    if (f_01206E()) set(0x12088U);
    if (!offscreen(0x140F8U)) return;
    set(0x12392U);
}

// P1 0x011ED6..0x011EEF, state
void CampaignActor::f_011ED6() {
    fall_surface();
    if (!bit(0x13U, 6U)) {
        f_011E82();
        return;
    }
    set(0x12084U);
    f_011E82();
}

// P1 0x011F30..0x011F81, state
void CampaignActor::f_011F30() {
    f_01299A();
    if (s8(byte(0x1CU)) > 0x10) {
        const auto v = u32(word(0x6CU));
        word(0x6CU, v - 1U);
        if (u16(v) == 1U) {
            word(0x6CU, 1U);
            byte(0x1CU) = u8(byte(0x1CU) - 1U);
            byte(0x1DU) = u8(byte(0x1DU) - 1U);
        }
    }
    if (!f_010DEC()) set(0x12084U);
    tick();
    if (!offscreen(0x140F8U)) return;
    set(0x12392U);
}

// P1 0x011F82..0x011FFB, state
void CampaignActor::f_011F82() {
    if (!bit(0x13U, 0U)) {
        anim(0x13294U, 0x100U);
    } else {
        anim(0x133A0U, 0x100U);
    }
    byte(0x5EU) = 0U;
    byte(0x5FU) = 1U;
    const auto v = u32(byte(0xA2U));
    byte(0x84U) = u8((u8(v) < 0xF8U ? u32(u8(v)) : 0U) >> 3);
    const u32 d0 = u32(sword(0xA0U)) << 8;
    const auto got = polar(d0 + (s32(d0) >> 1), byte(0xA2U));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    byte(0x13U) &= 0xBFU;
    set(0x11FFCU);
    f_011FFC();
}

// P1 0x011FFC..0x01204B, state
void CampaignActor::f_011FFC() {
    fall_surface();
    if (bit(0x13U, 6U)) set(0x12084U);
    tick();
    if (f_01206E()) set(0x12088U);
    if (f_01204C()) set(0x12192U);
    if (!offscreen(0x140F8U)) return;
    set(0x12392U);
}

// P1 0x01204C..0x01206D, routine
bool CampaignActor::f_01204C() {
    if (sword(0x3CU) <= 0x20 || sword(0x3CU) >= 0x120 || sword(0x40U) >= 0x200) return true;
    return false;
}

// P1 0x01206E..0x012083, routine
bool CampaignActor::f_01206E() {
    if (sword(0x40U) <= 0x110) return true;
    return false;
}

// P1 0x012084..0x012087, state
void CampaignActor::f_012084() {
    f_0120B2();
}

// P1 0x012088..0x0120B1, state
void CampaignActor::f_012088() {
    if (s8(r8(lng(0xCU) + 0x8CU)) < 2) {
        f_0120B2();
        return;
    }
    const auto a0 = u32(spawn(0x54D6U, 0x1DU).a0);
    w16(a0 + 0x1EU, 0x1001U);
    w16(a0 + 0x2CU, 0x120U);
    f_0120B2();
}

// P1 0x0120B2..0x012191, routine
void CampaignActor::f_0120B2() {
    const auto a0 = u32(spawn(0x5096U, 0x1DU).a0);
    w8(a0 + 0x1CU, byte(0x1CU));
    w8(a0 + 0x1DU, byte(0x1DU));
    place(a0, 0U, 0U);
    const auto a0_2 = u32(emitter(0x14108U));
    w8(a0_2 + 0x1CU, byte(0x1CU));
    w8(a0_2 + 0x1DU, byte(0x1DU));
    const auto a0_3 = u32(spawn(0x12518U, 0x1DU).a0);
    w8(a0_3 + 0x1CU, byte(0x1CU));
    w8(a0_3 + 0x1DU, byte(0x1DU));
    place(a0_3, 0U, 0U);
    const auto a0_4 = u32(spawn(0x12518U, 0x1DU).a0);
    w8(a0_4 + 0x13U, r8(a0_4 + 0x13U) ^ 1U);
    w8(a0_4 + 0x1CU, byte(0x1CU));
    w8(a0_4 + 0x1DU, byte(0x1DU));
    place(a0_4, 0U, 0U);
    const auto a0_5 = u32(spawn(0x1252CU, 0x1DU).a0);
    w8(a0_5 + 0x1CU, byte(0x1CU));
    w8(a0_5 + 0x1DU, byte(0x1DU));
    place(a0_5, 0U, 0U);
    const auto a0_6 = u32(spawn(0x12540U, 0x1DU).a0);
    w8(a0_6 + 0x1CU, byte(0x1CU));
    w8(a0_6 + 0x1DU, byte(0x1DU));
    place(a0_6, 0U, 0U);
    f_012392();
}

// P1 0x012192..0x012367, state
void CampaignActor::f_012192() {
    if ((r8(lng(0xCU) + 0x8CU) & 1U) == 0U) {
        if (!f_003652()) {
            const auto a0 = u32(spawn(0x123DCU, 0x1DU).a0);
            w8(a0 + 0x1CU, byte(0x1CU));
            w8(a0 + 0x1DU, byte(0x1DU));
            place(a0, 0U, 0U);
            const auto a0_2 = u32(spawn(0x12400U, 0x1DU).a0);
            w8(a0_2 + 0x1CU, byte(0x1CU));
            w8(a0_2 + 0x1DU, byte(0x1DU));
            place(a0_2, 0U, 0U);
            const auto a0_3 = u32(spawn(0x12428U, 0x1DU).a0);
            w8(a0_3 + 0x1CU, byte(0x1CU));
            w8(a0_3 + 0x1DU, byte(0x1DU));
            place(a0_3, 0U, 0U);
            const auto a0_4 = u32(spawn(0x12450U, 0x1DU).a0);
            w8(a0_4 + 0x1CU, byte(0x1CU));
            w8(a0_4 + 0x1DU, byte(0x1DU));
            place(a0_4, 0U, 0U);
        }
    }
    sound(0x10BAU);
    const auto a0_5 = u32(spawn(0x5096U, 0x1DU).a0);
    w8(a0_5 + 0x1CU, byte(0x1CU));
    w8(a0_5 + 0x1DU, byte(0x1DU));
    place(a0_5, 0U, 0U);
    const auto a0_6 = u32(emitter(0x1411AU));
    w8(a0_6 + 0x1CU, byte(0x1CU));
    w8(a0_6 + 0x1DU, byte(0x1DU));
    w8(a0_6 + 0xA2U, byte(0xA2U));
    w16(a0_6 + 0xA0U, word(0xA0U));
    const auto a0_7 = u32(spawn(0x1256EU, 0x1DU).a0);
    w8(a0_7 + 0x1CU, byte(0x1CU));
    w8(a0_7 + 0x1DU, byte(0x1DU));
    w8(a0_7 + 0xA2U, byte(0xA2U));
    w16(a0_7 + 0xA0U, word(0xA0U));
    place(a0_7, 0U, 0U);
    const auto a0_8 = u32(spawn(0x1256EU, 0x1DU).a0);
    w8(a0_8 + 0x1CU, byte(0x1CU));
    w8(a0_8 + 0x1DU, byte(0x1DU));
    w8(a0_8 + 0xA2U, byte(0xA2U));
    w16(a0_8 + 0xA0U, word(0xA0U));
    w8(a0_8 + 0x13U, r8(a0_8 + 0x13U) ^ 1U);
    place(a0_8, 0U, 0U);
    const auto a0_9 = u32(spawn(0x12582U, 0x1DU).a0);
    w8(a0_9 + 0x1CU, byte(0x1CU));
    w8(a0_9 + 0x1DU, byte(0x1DU));
    w8(a0_9 + 0xA2U, byte(0xA2U));
    w16(a0_9 + 0xA0U, word(0xA0U));
    place(a0_9, 0U, 0U);
    const auto a0_10 = u32(spawn(0x125BCU, 0x1DU).a0);
    w8(a0_10 + 0x1CU, byte(0x1CU));
    w8(a0_10 + 0x1DU, byte(0x1DU));
    w8(a0_10 + 0xA2U, byte(0xA2U));
    w16(a0_10 + 0xA0U, word(0xA0U));
    place(a0_10, 0U, 0U);
    f_012392();
}

// P1 0x012368..0x01238F, state
void CampaignActor::f_012368() {
    const auto a0 = lng(0xCU);
    const auto v = word(0x72U);
    w8(a0 + 0x84U, r8(a0 + 0x84U) & ~shl(1U, v & 7U));
    w16(a0 + s16(v + v + 0x6EU), word(0x4EU));
    w8(a0 + 0x82U, r8(a0 + 0x82U) - 1U);
    byte(0x5EU) = 0xFFU;
    leave_with_children();
}

// P1 0x012392..0x0123A7, state
void CampaignActor::f_012392() {
    sound(0x1023U);
    byte(0x5EU) = 0xFFU;
    leave();
}

// P1 0x0123AA..0x0123D1, state
void CampaignActor::f_0123AA() {
    const auto a0 = lng(0xCU);
    const auto v = word(0x72U);
    w8(a0 + 0x84U, r8(a0 + 0x84U) & ~shl(1U, v & 7U));
    w16(a0 + s16(v + v + 0x6EU), word(0x4EU));
    w8(a0 + 0x82U, r8(a0 + 0x82U) - 1U);
    byte(0x5EU) = 0xFFU;
    leave();
}

// P1 0x0123D4..0x0123D9, state
void CampaignActor::f_0123D4() {
    leave();
}

// P1 0x0123DC..0x0123FF, state
void CampaignActor::f_0123DC() {
    const auto d0 = u8(rng());
    const auto got = polar(0x200000U, u8(d0 & 0x3FU));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    f_012474();
}

// P1 0x012400..0x012427, state
void CampaignActor::f_012400() {
    const auto d0 = u8(rng());
    const auto got = polar(0x200000U, u8((d0 & 0x3FU) + 0x40U));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    f_012474();
}

// P1 0x012428..0x01244F, state
void CampaignActor::f_012428() {
    const auto d0 = u8(rng());
    const auto got = polar(0x200000U, u8((d0 & 0x3FU) - 0x80U));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    f_012474();
}

// P1 0x012450..0x012473, state
void CampaignActor::f_012450() {
    const auto d0 = u8(rng());
    const auto got = polar(0x200000U, u8((d0 & 0x3FU) - 0x40U));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    f_012474();
}

// P1 0x012474..0x012499, routine
void CampaignActor::f_012474() {
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    word(0x6CU, 3U);
    word(0x72U, 3U);
    word(0x74U, 4U);
    set(0x1249AU);
}

// P1 0x01249A..0x0124FD, state
void CampaignActor::f_01249A() {
    refresh();
    const auto v = u32(word(0x6CU));
    word(0x6CU, v - 1U);
    if (u16(v) != 1U) return;
    word(0x6CU, word(0x72U));
    lng(0x28U, lng(0x28U) + lng(0x30U));
    lng(0x2CU, lng(0x2CU) + lng(0x34U));
    if (f_003652()) {
        leave();
        return;
    }
    const auto a0 = u32(spawn(0x5066U, 0x1DU).a0);
    place(a0, 0U, 0U);
    w8(a0 + 0x1CU, byte(0x1CU));
    w8(a0 + 0x1DU, byte(0x1DU));
    const auto v_2 = u32(word(0x74U));
    word(0x74U, v_2 - 1U);
    if (u16(v_2) != 1U) return;
    leave();
}

// P1 0x012518..0x01252B, state
void CampaignActor::f_012518() {
    anim(0x13FB4U, 0x100U);
    f_012550();
}

// P1 0x01252C..0x01253F, state
void CampaignActor::f_01252C() {
    anim(0x14010U, 0x100U);
    f_012550();
}

// P1 0x012540..0x01254F, state
void CampaignActor::f_012540() {
    anim(0x1406CU, 0x100U);
    f_012550();
}

// P1 0x012550..0x01256D, routine
void CampaignActor::f_012550() {
    word(0x64U, 0x8800U);
    word(0x1EU, 0x8800U);
    palette(0x248U, 0U);
    if (sword(0xA0U) <= 0) word(0xA0U, 0x400U);
    const auto d0 = u8(rng());
    const auto got = polar(u32(sword(0xA0U)) << 8, u8((d0 & 0x1FU) + 0x30U));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1 << 1);
    if (s8(u8(rng())) <= 0) {
        const auto d0_3 = u8(rng());
        const auto v = u16((d0_3 & 3U) + 1U);
        const auto d1_2 = lng(0x30U);
        lng(0x30U, u32(s32((u32(s16(v) * s16(d1_2 >> 16)) << 16) + u32(u16(d1_2)) * v) >> 1));
        const auto d0_4 = u8(rng());
        const auto v_2 = u16((d0_4 & 3U) + 1U);
        const auto d1_3 = lng(0x34U);
        lng(0x34U, u32(s32((u32(s16(v_2) * s16(d1_3 >> 16)) << 16) + u32(u16(d1_3)) * v_2) >> 1));
    }
    const auto d0_5 = lng(0x34U);
    lng(0x78U, s32(d0_5) <= 0xC0000 ? d0_5 : 0xC0000U);
    word(0x82U, 0xFFE0U);
    set(0x12810U);
    f_012810();
}

// P1 0x01256E..0x012581, state
void CampaignActor::f_01256E() {
    anim(0x13FB4U, 0x100U);
    f_0125CC();
}

// P1 0x012582..0x0125BB, state
void CampaignActor::f_012582() {
    anim(0x14010U, 0x100U);
    byte(0x13U) |= 1U;
    if (byte(0xA2U) <= 0x40U) {
        f_0125CC();
        return;
    }
    if (byte(0xA2U) > 0xC0U) {
        f_0125CC();
        return;
    }
    byte(0x13U) &= 0xFEU;
    byte(0x13U) &= 0xFDU;
    f_0125CC();
}

// P1 0x0125BC..0x0125CB, state
void CampaignActor::f_0125BC() {
    anim(0x1406CU, 0x100U);
    f_0125CC();
}

// P1 0x0125CC..0x0125E9, routine
void CampaignActor::f_0125CC() {
    word(0x64U, 0x8800U);
    word(0x1EU, 0x8800U);
    palette(0x248U, 0U);
    f_01274A();
}

// P1 0x0125EA..0x012601, state
void CampaignActor::f_0125EA() {
    anim(0x7422U, 0x100U);
    f_01265E(u16(0x20AU));
}

// P1 0x012602..0x012619, state
void CampaignActor::f_012602() {
    anim(0x73CCU, 0x100U);
    f_01265E(u16(0x20AU));
}

// P1 0x01261A..0x012631, state
void CampaignActor::f_01261A() {
    anim(0x7478U, 0x100U);
    f_01265E(u16(0x20AU));
}

// P1 0x012632..0x012649, state
void CampaignActor::f_012632() {
    anim(0x75B6U, 0x100U);
    f_01265E(u16(0x20BU));
}

// P1 0x01264A..0x01265D, state
void CampaignActor::f_01264A() {
    anim(0x760CU, 0x100U);
    f_01265E(u16(0x20BU));
}

// P1 0x01265E..0x012687, routine
void CampaignActor::f_01265E(u16 d0) {
    palette(d0, 0U);
    const auto a0 = lng(0xCU);
    word(0xA0U, r16(a0 + 0xA0U));
    word(0xA2U, r16(a0 + 0xA2U));
    word(0x64U, 0x8800U);
    word(0x1EU, 0x8800U);
    f_01274A();
}

// P1 0x01274A..0x01280F, routine
void CampaignActor::f_01274A() {
    if (sword(0xA0U) <= 0) word(0xA0U, 0x400U);
    const auto d0 = u8(rng());
    const auto got = polar((u32(sword(0xA0U)) << 8) << 1, u8(byte(0xA2U) + ((d0 & 0x1FU) - 0x10U)));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    if (s8(u8(rng())) <= 0) {
        const auto d0_3 = u8(rng());
        const auto v = u16((d0_3 & 3U) + 1U);
        const auto d1_2 = lng(0x30U);
        lng(0x30U, u32(s32((u32(s16(v) * s16(d1_2 >> 16)) << 16) + u32(u16(d1_2)) * v) >> 1));
        const auto d0_4 = u8(rng());
        const auto v_2 = u16((d0_4 & 3U) + 1U);
        const auto d1_3 = lng(0x34U);
        lng(0x34U, u32(s32((u32(s16(v_2) * s16(d1_3 >> 16)) << 16) + u32(u16(d1_3)) * v_2) >> 1));
    }
    const auto d0_5 = lng(0x34U);
    lng(0x78U, s32(d0_5) <= 0xC0000 ? d0_5 : 0xC0000U);
    word(0x82U, 0xFFE0U);
    set(0x12810U);
    f_012810();
}

// P1 0x012810..0x012867, state
void CampaignActor::f_012810() {
    fall_surface();
    if (bit(0x13U, 6U)) {
        byte(0x13U) &= 0xBFU;
        word(0x82U, 0xFFE0U);
        lng(0x30U, u32(s32(lng(0x30U)) >> 2));
        const auto d0 = u32(s32(lng(0x78U)) >> 1);
        lng(0x34U, d0);
        lng(0x78U, d0);
        set(0x123D4U);
    }
    tick();
    if (!offscreen(0x14100U)) return;
    set(0x123D4U);
}

// P1 0x012868..0x012889, state
void CampaignActor::f_012868() {
    sound(0x1022U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    release_palettes();
    f_00507E();
}

// P1 0x01288A..0x012959, routine
void CampaignActor::f_01288A() {
    const auto got = f_0034B0();
    const u16 d0 = got.d0;
    const u32 a0 = got.a0;
    lng(0x7CU, a0);
    u16 d0_2{};
    u16 d2{};
    u32 a1{};
    if (s16(r16(a0 + 0x3CU)) > 0xD0) {
        d0_2 = d0;
        d2 = u16(0U);
        a1 = 0x141CCU;
    } else if (s16(r16(a0 + 0x3CU)) <= 0x70) {
        d0_2 = d0;
        d2 = u16(0U);
        a1 = 0x141ACU;
    } else {
        const auto d0_3 = u8(rng());
        const auto v = u16((d0_3 & 1U) << 5);
        d0_2 = v;
        d2 = v;
        a1 = 0x141ACU;
    }
    const auto a0_2 = lng(0xCU);
    const auto v_2 = u32(r8(a0_2 + 0x88U));
    u16 d0_4{};
    if (u8(v_2) < 3U) {
        d0_4 = u16((d0_2 & 0xFF00U) | u8(v_2));
    } else {
        const auto d0_5 = u16(random(3U));
        d0_4 = d0_5;
    }
    word(0x2CU, s8(r8(a0_2 + s16(d0_4 + 0x89U))));
    const auto v_3 = u16(d2 + (d0_4 << 3));
    word(0x28U, r16(a1 + s16(v_3)));
    word(0x2CU, word(0x2CU) + r16(a1 + 2U + s16(v_3)));
    const auto v_4 = u8(r16(a1 + 4U + s16(v_3)));
    byte(0x13U) &= 0xFEU;
    byte(0x13U) &= 0xFDU;
    byte(0x13U) = u8(byte(0x13U) + v_4);
    const auto v_5 = r16(a1 + 6U + s16(v_3));
    word(0x6EU, v_5);
    const auto v_6 = u16(v_5 + v_5);
    const auto v_7 = u16(v_6 + v_6);
    lng(0x98U, r32(s16(v_7) + 0x141ECU));
    word(0x9CU, 0U);
    byte(0x9EU) = 0U;
    word(0x76U, u16(difficulty(r32(s16(v_7) + 0x14204U))));
    byte(0x85U) = 0U;
    byte(0x86U) = 0xFFU;
}

// P1 0x01299A..0x0129C5, routine
void CampaignActor::f_01299A() {
    const auto v = u16(byte(0xA2U) >> 3);
    word(0xA0U, (s16(r16(s16(v + v) + 0x1295AU)) * sword(0x76U)) >> 8);
    byte(0x84U) = u8(byte(0xA2U) >> 3);
}

// P1 0x0129C6..0x0129D7, routine
u32 CampaignActor::f_0129C6() {
    const auto a0 = lng(0xCU);
    byte(0x13U) = r8(a0 + 0x13U);
    word(0x1EU, r16(a0 + 0x1EU));
    return a0;
}

// P1 0x0129D8..0x012A25, routine
void CampaignActor::f_0129D8() {
    const auto d0 = lng(0x30U);
    if (s32(d0) >= 0) {
        const u32 d1_2 = u32(sword(0x80U)) << 8;
        if (d0 >= d1_2) {
            lng(0x30U, d0 - d1_2);
        } else {
            lng(0x30U, 0U);
        }
        return;
    }
    const u32 d0_2 = 0U - d0;
    const u32 d1 = u32(sword(0x80U)) << 8;
    if (d0_2 >= d1) {
        lng(0x30U, 0U - (d0_2 - d1));
        return;
    }
    lng(0x30U, 0U);
}

// P1 0x0264A4..0x0264B7, state
void CampaignActor::f_0264A4() {
    f_0274A2();
    byte(0x7BU) |= 1U;
    byte(0x7BU) &= 0xFDU;
    f_0264DC();
}

// P1 0x0264B8..0x0264CB, state
void CampaignActor::f_0264B8() {
    f_0274A2();
    byte(0x7BU) |= 1U;
    byte(0x7BU) |= 2U;
    f_0264DC();
}

// P1 0x0264CC..0x0264DB, state
void CampaignActor::f_0264CC() {
    f_0274A2();
    byte(0x7BU) &= 0xFEU;
    byte(0x7BU) &= 0xFDU;
    f_0264DC();
}

// P1 0x0264DC..0x0265A3, routine
void CampaignActor::f_0264DC() {
    snap_to_floor();
    refresh();
    stop();
    word(0x64U, 0x8800U);
    word(0x1EU, 0x8800U);
    if (bit(0x7BU, 2U)) {
        palette(0x3CCU, 0U);
    } else {
        palette(0x2F2U, 0U);
    }
    flash_palette(0x305U);
    word(0x4EU, u16(difficulty(0xF6308U)));
    word(0x74U, u16(difficulty(0xF638CU)));
    if (sword(0x3CU) >= 0xA0) byte(0x7BU) |= 0x40U;
    byte(0x7BU) &= 0x7FU;
    lng(0x50U, 0x27574U);
    registry(0x275D8U);
    f_00638E(u16(0U));
    collide_surface();
    if (!f_003704()) {
        f_0265CA();
        return;
    }
    anim(0x2776CU, 0x100U);
    set(0x265A4U);
    f_0265A4();
}

// P1 0x0265A4..0x0265C9, state
void CampaignActor::f_0265A4() {
    collide_surface();
    if (!f_003704()) set(0x265CAU);
    tick();
    hurt();
    f_026B8C();
}

// P1 0x0265CA..0x02662D, state
void CampaignActor::f_0265CA() {
    if (bit(0x7BU, 5U)) {
        f_026690();
        return;
    }
    sound(0x109DU);
    stop();
    u32 d0{};
    if (f_027214()) {
        anim(0x2769AU, 0x100U);
        d0 = 0x10000U;
    } else {
        anim(0x27658U, 0x100U);
        d0 = 0xFFFF0000U;
    }
    lng(0x60U, d0);
    word(0x76U, 0U);
    f_0271F4();
    set(0x2662EU);
    f_02662E();
}

// P1 0x02662E..0x02668F, state
void CampaignActor::f_02662E() {
    f_099FDC();
    if (bit(0x14U, 0U)) set(0x26816U);
    if (lng(0x30U) == 0U) set(0x26816U);
    tick();
    if (f_027242()) set(0x26816U);
    if (f_027298()) set(0x2681CU);
    if (!f_0272DA()) {
        strike(0x27598U);
        f_026B6E();
        return;
    }
    set(0x2681CU);
    strike(0x27598U);
    f_026B6E();
}

// P1 0x026690..0x0266B1, state
void CampaignActor::f_026690() {
    stop();
    word(0x26U, 0x100U);
    anim(0x2776CU, 0x100U);
    set(0x266B2U);
    f_0266B2();
}

// P1 0x0266B2..0x026705, state
void CampaignActor::f_0266B2() {
    collide_surface();
    if (tick()) {
        if (!bit(0x7BU, 5U)) {
            set(0x26782U);
        } else {
            anim(0x2776CU, 0x100U);
        }
    }
    if (f_027298()) set(0x268C2U);
    if (!f_0272DA()) {
        f_026B6E();
        return;
    }
    set(0x26706U);
    f_026B6E();
}

// P1 0x026706..0x026753, state
void CampaignActor::f_026706() {
    stop();
    sound(0x109DU);
    byte(0x79U) = u8(difficulty(0xF6402U));
    word(0x26U, ((u8(difficulty(0xF6414U)) & 3U) + 1U) << 7);
    anim(0x276DCU, 0x100U);
    set(0x26754U);
    f_026754();
}

// P1 0x026754..0x026781, state
void CampaignActor::f_026754() {
    collide_surface();
    if (tick()) set(0x26690U);
    strike(0x27598U);
    hurt();
    byte(0x58U) = 0U;
    f_026B8C();
}

// P1 0x026782..0x0267E9, state
void CampaignActor::f_026782() {
    word(0x26U, 0x100U);
    if (f_027298()) {
        f_0268C2();
        return;
    }
    if (bit(0x7BU, 5U)) {
        f_026690();
        return;
    }
    u32 d0{};
    if (f_027214()) {
        anim(0x2791AU, 0x100U);
        d0 = 0x10000U;
    } else {
        anim(0x2783AU, 0x100U);
        d0 = 0xFFFF0000U;
    }
    lng(0x70U, u32(s32(!bit(0x13U, 0U) ? d0 : 0U - d0) >> 5));
    set(0x267EAU);
    f_0267EA();
}

// P1 0x0267EA..0x026815, state
void CampaignActor::f_0267EA() {
    f_099FDC();
    lng(0x60U, lng(0x60U) + lng(0x70U));
    if (!tick()) {
        strike(0x27598U);
        f_026B6E();
        return;
    }
    set(0x265CAU);
    strike(0x27598U);
    f_026B6E();
}

// P1 0x026816..0x02681B, state
void CampaignActor::f_026816() {
    byte(0x7BU) = u8(byte(0x7BU) ^ 0x80U);
    f_02681C();
}

// P1 0x02681C..0x026877, state
void CampaignActor::f_02681C() {
    const auto v = word(0x60U);
    if (s16(!bit(0x13U, 0U) ? v : 0U - v) > 0) {
        anim(0x277F2U, 0x100U);
    } else {
        anim(0x277AAU, 0x100U);
    }
    const auto d0 = lng(0x60U);
    word(0x76U, 0U);
    lng(0x70U, 0U - (s32(d0) >> 5));
    stop_sound(0x109DU);
    set(0x26878U);
    f_026878();
}

// P1 0x026878..0x0268C1, state
void CampaignActor::f_026878() {
    f_099FDC();
    if (lng(0x70U) == 0U) {
        lng(0x60U, 0U);
    } else {
        if (lng(0x60U) != 0U) {
            lng(0x60U, lng(0x60U) + lng(0x70U));
        } else {
            lng(0x70U, 0U);
        }
    }
    f_0271F4();
    if (!tick()) {
        f_027298();
        f_026B6E();
        return;
    }
    set(0x26690U);
    f_027298();
    f_026B6E();
}

// P1 0x0268C2..0x0268E3, state
void CampaignActor::f_0268C2() {
    stop();
    word(0x26U, 0x100U);
    anim(0x279FAU, 0x100U);
    set(0x268E4U);
    f_0268E4();
}

// P1 0x0268E4..0x0268FD, state
void CampaignActor::f_0268E4() {
    collide_surface();
    if (!tick()) {
        f_026BC8();
        return;
    }
    set(0x268FEU);
    f_026BC8();
}

// P1 0x0268FE..0x026913, state
void CampaignActor::f_0268FE() {
    word(0x26U, 0x100U);
    byte(0x78U) = u8(difficulty(0xF63CEU));
    f_026914();
}

// P1 0x026914..0x026967, state
void CampaignActor::f_026914() {
    word(0x74U, u16(difficulty(0xF63E0U)));
    if (s8(byte(0x78U)) <= 1 || sword(0x74U) > 0x3C) {
        anim(0x27A6CU, 0x100U);
    } else {
        anim(0x27B00U, 0x100U);
    }
    stop();
    set(0x26968U);
    f_026968();
}

// P1 0x026968..0x0269C7, state
void CampaignActor::f_026968() {
    collide_surface();
    const auto carry = tick();
    if (carry && s8(byte(0x78U)) <= 1) {
        set(0x26690U);
        word(0x74U, u16(difficulty(0xF638CU)));
    }
    if (s8(byte(0x78U)) <= 0) {
        f_026BC8();
        return;
    }
    word(0x74U, word(0x74U) - 1U);
    if (sword(0x74U) > 0) {
        f_026BC8();
        return;
    }
    byte(0x78U) = u8(byte(0x78U) - 1U);
    if (s8(byte(0x78U)) <= 0) {
        f_026BC8();
        return;
    }
    set(0x26914U);
    f_026BC8();
}

// P1 0x0269F4..0x026A11, state
void CampaignActor::f_0269F4() {
    collide_surface();
    if (!tick()) {
        f_027298();
        f_026B6E();
        return;
    }
    set(0x26782U);
    f_027298();
    f_026B6E();
}

// P1 0x026A12..0x026A3D, state
void CampaignActor::f_026A12() {
    word(0x26U, 0x100U);
    stop();
    stop_sound(0x109DU);
    anim(0x27BA2U, 0x100U);
    set(0x26A3EU);
    f_026A3E();
}

// P1 0x026A3E..0x026A69, state
void CampaignActor::f_026A3E() {
    collide_surface();
    if (tick()) set(0x26782U);
    f_027298();
    if (!hurt()) {
        f_026B8C();
        return;
    }
    byte(0x58U) = 0U;
    f_026B8C();
}

// P1 0x026A6A..0x026AB5, state
void CampaignActor::f_026A6A() {
    word(0x26U, 0x100U);
    stop();
    const auto got = spawn(0x5096U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0xFFE8U, 0U);
    byte(0x5EU) = 1U;
    anim(0x27C30U, 0x100U);
    set(0x26AB6U);
    f_026AB6();
}

// P1 0x026AB6..0x026AE9, state
void CampaignActor::f_026AB6() {
    collide_surface();
    const auto carry = tick();
    if (carry && byte(0x5EU) == 0U) set(0x26AEAU);
    if (!offscreen(0x275EEU)) return;
    set(0x26BD8U);
}

// P1 0x026AEA..0x026B03, state
void CampaignActor::f_026AEA() {
    word(0x26U, 0x100U);
    anim(0x27CDEU, 0x100U);
    f_090670();
    stop();
    set(0x26B2CU);
    f_026B2C();
}

// P1 0x026B04..0x026B2B, state
void CampaignActor::f_026B04() {
    word(0x26U, 0x100U);
    anim(0x27D32U, 0x100U);
    f_090670();
    stop();
    set(0x26B2CU);
    f_026B2C();
}

// P1 0x026B2C..0x026B61, state
void CampaignActor::f_026B2C() {
    collide_surface();
    const auto carry = tick();
    if (carry && !bit(0x7BU, 0U)) set(0x26B62U);
    if (!offscreen(0x275EEU)) return;
    set(0x26BD8U);
}

// P1 0x026B62..0x026B6D, state
void CampaignActor::f_026B62() {
    f_02739A();
    set(0x26BD8U);
}

// P1 0x026B6E..0x026B8B, routine
void CampaignActor::f_026B6E() {
    if (!hurt()) {
        f_026B8C();
        return;
    }
    if (!f_003658()) {
        byte(0x58U) = 0U;
        f_026B8C();
        return;
    }
    set(0x26A12U);
    byte(0x58U) = 0U;
    f_026B8C();
}

// P1 0x026B8C..0x026BC7, routine
void CampaignActor::f_026B8C() {
    if (bit(0x14U, 7U)) {
        set(0x26A6AU);
        if (f_003658()) set(0x26B04U);
    }
    byte(0x58U) = 0U;
    if (!offscreen(0x275EEU)) return;
    set(0x26BD8U);
}

// P1 0x026BC8..0x026BD7, routine
void CampaignActor::f_026BC8() {
    if (!hurt()) {
        f_026B8C();
        return;
    }
    byte(0x58U) = 0U;
    f_026B8C();
}

// P1 0x026BD8..0x026BDD, state
void CampaignActor::f_026BD8() {
    leave();
}

// P1 0x026BE0..0x026BE5, state
void CampaignActor::f_026BE0() {
    leave_with_children();
}

// P1 0x026BE8..0x026C51, state
void CampaignActor::f_026BE8() {
    const auto d0 = u16(difficulty(0xF634AU));
    const u32 d0_2 = (u32(d0) << 16) >> 8;
    lng(0x30U, bit(0x13U, 0U) ? d0_2 : 0U - d0_2);
    lng(0x34U, 0U);
    if (bit(0x7BU, 3U)) word(0x2CU, word(0x2CU) + 8U);
    anim(0x27E06U, 0x100U);
    palette(0x3CFU, 0U);
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    byte(0x13U) |= 0x20U;
    set(0x26C52U);
    f_026C52();
}

// P1 0x026C52..0x026C9B, state
void CampaignActor::f_026C52() {
    collide_surface();
    tick();
    if (u16(u32(strike(0x275B8U).hit_class)) != 0U) set(0x2707CU);
    if (bit(0x13U, 7U)) set(0x2707CU);
    if (!offscreen(0x275E6U, false)) return;
    set(0x26BE0U);
}

// P1 0x026C9C..0x026CD1, state
void CampaignActor::f_026C9C() {
    palette(0x208U, 0U);
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    anim(0x27E34U, 0x100U);
    set(0x26CD2U);
    f_026CD2();
}

// P1 0x026CD2..0x026CE9, state
void CampaignActor::f_026CD2() {
    refresh();
    if (!tick()) return;
    set(0x26BE0U);
}

// P1 0x026CEA..0x026D75, state
void CampaignActor::f_026CEA() {
    f_003076(u16((r8(lng(0xCU) + 0x13U) & 1U) != 0U ? 4U : u32(u16(0U - 4U))), u16(0x28U));
    palette(0x21AU, 0U);
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (!carry) {
        byte(0x13U) &= 0xFEU;
        if (r16(a0 + 0x3CU) >= word(0x3CU)) byte(0x13U) |= 1U;
    }
    const auto v = u32(byte(0x7AU));
    u8 d0{};
    if (u8(v) != 2U) {
        d0 = u8(v);
    } else {
        const auto d0_2 = u8(rng());
        d0 = u8(d0_2 & 1U);
    }
    if (d0 == 0U) {
        byte(0x7AU) = 1U;
        byte(0x7BU) &= 0xEFU;
        anim(0x27ED6U, 0x100U);
        set(0x26E20U);
        f_026E20();
        return;
    }
    byte(0x7AU) = 0U;
    byte(0x7BU) |= 0x10U;
    anim(0x27F4CU, 0x100U);
    set(0x26D76U);
    f_026D76();
}

// P1 0x026D76..0x026D8D, state
void CampaignActor::f_026D76() {
    f_02731C();
    if (!tick()) {
        f_026F4C();
        return;
    }
    set(0x26D8EU);
    f_026F4C();
}

// P1 0x026D8E..0x026DA9, state
void CampaignActor::f_026D8E() {
    byte(0x7BU) &= 0xEFU;
    anim(0x27F9AU, 0x100U);
    set(0x26DAAU);
    f_026DAA();
}

// P1 0x026DAA..0x026DC1, state
void CampaignActor::f_026DAA() {
    f_02731C();
    if (!tick()) {
        f_026F4C();
        return;
    }
    set(0x26DC2U);
    f_026F4C();
}

// P1 0x026DC2..0x026DFD, state
void CampaignActor::f_026DC2() {
    const auto got = spawn(0x270ACU, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    byte(0x7BU) &= 0xEFU;
    anim(0x27F18U, 0x100U);
    set(0x26E20U);
    f_026E20();
}

// P1 0x026E20..0x026E37, state
void CampaignActor::f_026E20() {
    f_02731C();
    if (!tick()) {
        f_026F4C();
        return;
    }
    set(0x26E38U);
    f_026F4C();
}

// P1 0x026E38..0x026E95, state
void CampaignActor::f_026E38() {
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    lng(0x34U, 0x44444U);
    lng(0x6CU, 0xFFFF6E5EU);
    if (bit(0x13U, 0U)) {
        lng(0x30U, 0x11111U);
    } else {
        lng(0x30U, 0xFFFEEEEFU);
    }
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    w8(lng(0xCU) + 0x5EU, 0U);
    if (byte(0x7AU) == 1U) {
        f_08E226();
        return;
    }
    f_08E21A();
}

// P1 0x026E96..0x026F21, state
void CampaignActor::f_026E96() {
    if (f_027332()) {
        anim(0x28096U, 0x100U);
    } else {
        anim(0x27FFCU, 0x100U);
    }
    if (!bit(0x7BU, 4U)) {
        const auto got = spawn(0x270ACU, 0x1DU);
        const auto a0 = u32(got.a0);
        const auto carry = got.made;
        if (carry) inherit(a0, 0U, 0U);
    } else {
        const auto got_2 = spawn(0x27098U, 0x1DU);
        const auto a0_2 = u32(got_2.a0);
        const auto carry_2 = got_2.made;
        if (carry_2) inherit(a0_2, 0U, 0U);
    }
    w8(lng(0xCU) + 0x5EU, 0U);
    set(0x26F22U);
    f_026F22();
}

// P1 0x026F22..0x026F4B, state
void CampaignActor::f_026F22() {
    f_02731C();
    word(0x1EU, word(0x1EU) + 1U);
    if (tick()) set(0x26BD8U);
    if (f_0022C2().carry) return;
    set(0x26BD8U);
}

// P1 0x026F4C..0x026F77, routine
void CampaignActor::f_026F4C() {
    hurt();
    if (bit(0x14U, 7U)) {
        set(0x26E96U);
        byte(0x58U) = 0U;
    }
    if (f_0022C2().carry) return;
    set(0x26BD8U);
}

// P1 0x026F78..0x026FE9, state
void CampaignActor::f_026F78() {
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    byte(0x13U) |= 0x20U;
    palette(0x216U, 0U);
    palette(0x3D2U, 0U);
    palette(0x367U, 0U);
    lng(0x30U, bit(0x13U, 0U) ? 0x10000U : 0xFFFF0000U);
    lng(0x34U, 0U);
    word(0x4EU, 1U);
    anim(0x2831AU, 0x100U);
    set(0x26FEAU);
    f_026FEA();
}

// P1 0x026FEA..0x02707B, state
void CampaignActor::f_026FEA() {
    collide_surface();
    lng(0x30U, lng(0x30U) + (s32(lng(0x30U)) >> 5));
    lng(0x34U, lng(0x34U) + lng(0x6CU));
    byte(0x12U) = r8(a + r8((r16(0x10000EU) & 3U) + 0x275FEU));
    tick();
    if (u16(u32(strike(0x275A8U).hit_class)) != 0U) set(0x2707CU);
    if (bit(0x13U, 7U)) set(0x2707CU);
    hurt();
    byte(0x58U) = 0U;
    if (bit(0x14U, 7U)) set(0x2707CU);
    if (!offscreen(0x275E6U, false)) return;
    set(0x26BE0U);
}

// P1 0x02707C..0x027097, state
void CampaignActor::f_02707C() {
    release_palettes();
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    lng(0x50U, 0U);
    f_00507E();
}

// P1 0x027098..0x0270AB, state
void CampaignActor::f_027098() {
    anim(0x281CEU, 0x100U);
    f_0270BC();
}

// P1 0x0270AC..0x0270BB, state
void CampaignActor::f_0270AC() {
    anim(0x28274U, 0x100U);
    f_0270BC();
}

// P1 0x0270BC..0x0270F3, routine
void CampaignActor::f_0270BC() {
    palette(0x21AU, 0U);
    lng(0x34U, 0x99999U);
    lng(0x6CU, 0xFFFF0A3EU);
    lng(0x30U, 0xCCCCU);
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    set(0x270F4U);
    f_0270F4();
}

// P1 0x0270F4..0x02712D, state
void CampaignActor::f_0270F4() {
    collide_surface();
    lng(0x34U, lng(0x34U) + lng(0x6CU));
    if (bit(0x13U, 7U)) set(0x26BE0U);
    tick();
    if (!offscreen(0x275E6U, false)) return;
    set(0x26BE0U);
}

// P1 0x02712E..0x027165, state
void CampaignActor::f_02712E() {
    palette(0x218U, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    anim(0x2813CU, 0x100U);
    f_003076(u16(0U), u16(0U));
    set(0x271C8U);
    f_0271C8();
}

// P1 0x027166..0x027193, state
void CampaignActor::f_027166() {
    palette(0x348U, 0U);
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    anim(0x27DA0U, 0x100U);
    set(0x271C8U);
    f_0271C8();
}

// P1 0x027194..0x0271C7, state
void CampaignActor::f_027194() {
    palette(0x204U, 0U);
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    anim(0x6CFCU, 0x100U);
    set(0x271C8U);
    f_0271C8();
}

// P1 0x0271C8..0x0271F3, state
void CampaignActor::f_0271C8() {
    refresh();
    if (tick()) set(0x26BE0U);
    if (!offscreen(0x275E6U, false)) return;
    set(0x26BE0U);
}

// P1 0x0271F4..0x027213, routine
void CampaignActor::f_0271F4() {
    const auto v = u32(word(0x76U));
    word(0x76U, word(0x76U) + 1U);
    const auto v_2 = u16(v >> 4);
    word(0x26U, ((s16(v_2) <= 3 ? v_2 : 3U) + 1U) << 7);
}

// P1 0x027214..0x027241, routine
bool CampaignActor::f_027214() {
    if (bit(0x13U, 0U)) {
        if (!bit(0x7BU, 7U)) return true;
        return false;
    }
    if (bit(0x7BU, 7U)) return true;
    return false;
}

// P1 0x027242..0x027297, routine
bool CampaignActor::f_027242() {
    const auto v = word(0x3CU);
    if (bit(0x7BU, 6U)) {
        if (sword(0x30U) >= 0) {
            if (s16(v) > 0x118) return true;
            return false;
        }
        if (s16(v) < 0xB0) return true;
        return false;
    }
    if (sword(0x30U) >= 0) {
        if (s16(v) > 0x90) return true;
    } else if (s16(v) < 0x28) return true;
    return false;
}

// P1 0x027298..0x0272D9, routine
bool CampaignActor::f_027298() {
    word(0x74U, word(0x74U) - 1U);
    if (sword(0x74U) > 0) return false;
    word(0x74U, 0U);
    const auto carry = f_003400().carry;
    const auto v = word(0x3CU);
    if (carry || s16(v) < 0x10 || s16(v) > 0x120) return false;
    word(0x74U, 0U);
    return true;
}

// P1 0x0272DA..0x027305, routine
bool CampaignActor::f_0272DA() {
    if (s8(byte(0x79U)) > 0) {
        byte(0x79U) = u8(byte(0x79U) - 1U);
        return false;
    }
    if (!f_003400().carry) return f_003524().carry;
    return false;
}

// P1 0x027306..0x02731B, animation callback
void CampaignActor::f_027306() {
    sound(0x1033U);
    emitter(0x27602U);
}

// P1 0x02731C..0x027331, routine
void CampaignActor::f_02731C() {
    refresh();
    word(0x1EU, r16(lng(0xCU) + 0x1EU) - 1U);
}

// P1 0x027332..0x027349, routine
bool CampaignActor::f_027332() {
    if (bit(0x13U, 0U)) return false;
    return true;
}

// P1 0x027352..0x027375, animation callback
void CampaignActor::f_027352() {
    const auto got = spawn(0x27166U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) return;
    inherit(a0, 0U, 0U);
}

// P1 0x027376..0x027399, animation callback
void CampaignActor::f_027376() {
    const auto got = spawn(0x27194U, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) return;
    inherit(a0, 0U, 0U);
}

// P1 0x02739A..0x0273CD, routine
void CampaignActor::f_02739A() {
    sound(0x1033U);
    const auto got = spawn(0x5096U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        f_0062AA();
        return;
    }
    inherit(a0, 0U, 0U);
    f_0062AA();
}

// P1 0x0273CE..0x0273F7, animation callback
void CampaignActor::f_0273CE() {
    const auto got = spawn(0x26CEAU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        w8(a0 + 0x7AU, byte(0x7AU));
        return;
    }
    inherit(a0, 0U, 0U);
    w8(a0 + 0x7AU, byte(0x7AU));
}

// P1 0x0273F8..0x02744D, animation callback
void CampaignActor::f_0273F8() {
    sound(0x1067U);
    const auto got = spawn(0x26BE8U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0xFFE2U, 0x2CU);
    const auto got_2 = spawn(0x26C9CU, 0x1DU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (!carry_2) return;
    inherit(a0_2, 0U, 0xAU);
}

// P1 0x02744E..0x0274A1, animation callback
void CampaignActor::f_02744E() {
    sound(0x10AAU);
    const auto got = spawn(0x2712EU, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    const auto got_2 = spawn(0x26F78U, 0x1DU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (!carry_2) return;
    inherit(a0_2, 0xFFF0U, 0x10U);
}

// P1 0x0274A2..0x0274FF, routine
void CampaignActor::f_0274A2() {
    byte(0x7BU) = 0U;
    if (word(0x6CU) != 0U) byte(0x7BU) |= 0x20U;
    if (word(0x6EU) != 0U) byte(0x7BU) |= 8U;
    if (word(0x72U) != 0U) byte(0x7BU) |= 4U;
    byte(0x7AU) = u8(word(0x70U));
    word(0x7CU, word(0x74U));
    word(0x7EU, word(0x76U));
    word(0x6CU, 0U);
    word(0x6EU, 0U);
    word(0x70U, 0U);
    word(0x72U, 0U);
    word(0x74U, 0U);
    word(0x76U, 0U);
}

// P1 0x027500..0x027523, animation callback
void CampaignActor::f_027500() {
    if (word(0x7CU) == 0xFFFFU) return;
    f_05E520(u16(0U), u16(0U), word(0x7CU), word(0x7EU), u8(0U));
}

// P1 0x027524..0x02752B, animation callback
void CampaignActor::f_027524() {
    byte(0x14U) |= 8U;
}

// P1 0x02752C..0x027573, animation callback
void CampaignActor::f_02752C() {
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    if (!bit(0x7BU, 0U)) {
        registry(0U);
        return;
    }
    f_09B664(bit(0x7BU, 1U) ? 0x27636U : 0x27614U);
    strike(0x275C8U);
    registry(0U);
}

// P1 0x0335CE..0x0335DB, state
void CampaignActor::f_0335CE() {
    f_034966();
    byte(0x92U) |= 1U;
    f_0335E0();
}

// P1 0x0335DC..0x0335DF, state
void CampaignActor::f_0335DC() {
    f_034966();
    f_0335E0();
}

// P1 0x0335E0..0x03368B, routine
void CampaignActor::f_0335E0() {
    snap_to_floor();
    f_034A9A();
    f_035032();
    byte(0x8CU) = 8U;
    byte(0x8EU) = 0xFFU;
    lng(0x50U, 0x35252U);
    registry(0x35322U);
    word(0x64U, 0x8800U);
    word(0x1EU, 0x8800U);
    lng(0x6CU, u32(s16(u16(difficulty(0xF66CAU)))) << 8);
    word(0x7EU, u16(difficulty(0xF670CU)));
    word(0x4EU, u16(difficulty(0xF6688U)));
    lng(0x78U, f_09A322());
    const auto got = spawn(0x33FDCU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    w8(a0 + 0x92U, byte(0x92U));
    w8(a0 + 0x8FU, byte(0x8FU));
    w8(a0 + 0x90U, byte(0x90U));
    f_03368C();
}

// P1 0x03368C..0x0336DF, state
void CampaignActor::f_03368C() {
    if (f_034F7E().carry) {
        f_033CE2();
        return;
    }
    f_034A2A();
    byte(0x87U) = 0U;
    byte(0x5EU) = 0U;
    byte(0x88U) = u8(difficulty(0xF6792U));
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        f_033CE2();
        return;
    }
    byte(0x8EU) = d0;
    const auto v = u16(d0 & 3U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x336E0U), 0x100U);
    f_035040();
    set(0x336F6U);
    f_0336F6();
}

// P1 0x0336F6..0x033737, state
void CampaignActor::f_0336F6() {
    f_03499E();
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        f_033DBC();
        return;
    }
    if (d0 != byte(0x8EU)) {
        const auto got_2 = f_034F7E();
        const u8 d0_2 = got_2.d0;
        const auto carry_2 = got_2.carry;
        if (carry_2) {
            f_033CE2();
            return;
        }
        byte(0x8EU) = d0_2;
        const auto v = u16(d0_2 & 3U);
        const auto v_2 = u16(v + v);
        anim(r32(s16(v_2 + v_2) + 0x33738U), 0x100U);
        f_035040();
    }
    tick();
    const auto v_3 = byte(0x88U);
    byte(0x88U) = u8(v_3 - 1U);
    if (s8(v_3) <= 1) set(0x33A0EU);
    if (!f_034D84()) {
        f_033EF0();
        return;
    }
    set(0x33AFAU);
    f_033EF0();
}

// P1 0x03376E..0x0337BD, state
void CampaignActor::f_03376E() {
    byte(0x5EU) = 0U;
    const auto d0 = lng(0x6CU);
    lng(0x60U, bit(0x92U, 7U) ? d0 : 0U - d0);
    if (f_034FAA()) {
        const auto got = f_034F7E();
        const u8 d0_2 = got.d0;
        const auto carry = got.carry;
        if (carry) {
            f_033CE2();
            return;
        }
        byte(0x8EU) = d0_2;
        const auto v = u16(d0_2 & 3U);
        const auto v_2 = u16(v + v);
        anim(r32(s16(v_2 + v_2) + 0x33800U), 0x100U);
        f_035040();
        set(0x33816U);
        f_033816();
        return;
    }
    const auto got_2 = f_034F7E();
    const u8 d0_3 = got_2.d0;
    const auto carry_2 = got_2.carry;
    if (carry_2) {
        f_033CE2();
        return;
    }
    byte(0x8EU) = d0_3;
    const auto v_3 = u16(d0_3 & 3U);
    const auto v_4 = u16(v_3 + v_3);
    anim(r32(s16(v_4 + v_4) + 0x337BEU), 0x100U);
    f_035040();
    set(0x33816U);
    f_033816();
}

// P1 0x033816..0x03385F, state
void CampaignActor::f_033816() {
    f_03499E();
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        f_033CE2();
        return;
    }
    if (d0 != byte(0x8EU)) {
        if (f_034FAA()) {
            const auto got_2 = f_034F7E();
            const u8 d0_2 = got_2.d0;
            const auto carry_2 = got_2.carry;
            if (carry_2) {
                f_033CE2();
                return;
            }
            byte(0x8EU) = d0_2;
            const auto v = u16(d0_2 & 3U);
            const auto v_2 = u16(v + v);
            anim(r32(s16(v_2 + v_2) + 0x338A2U), 0x100U);
            f_035040();
        } else {
            const auto got_3 = f_034F7E();
            const u8 d0_3 = got_3.d0;
            const auto carry_3 = got_3.carry;
            if (carry_3) {
                f_033CE2();
                return;
            }
            byte(0x8EU) = d0_3;
            const auto v_3 = u16(d0_3 & 3U);
            const auto v_4 = u16(v_3 + v_3);
            anim(r32(s16(v_4 + v_4) + 0x33860U), 0x100U);
            f_035040();
        }
    }
    tick();
    if (!f_034F2E()) {
        if (sword(0x3CU) >= 0x30 || bit(0x92U, 7U)) {
            if (sword(0x3CU) > 0x110 && bit(0x92U, 7U)) {
                byte(0x92U) &= 0x7FU;
                set(0x3392EU);
            }
        } else {
            byte(0x92U) |= 0x80U;
            set(0x3392EU);
        }
    } else {
        byte(0x92U) = u8(byte(0x92U) ^ 0x80U);
        set(0x3392EU);
    }
    f_035064();
    if (!f_034D84()) {
        f_033EF0();
        return;
    }
    set(0x3392EU);
    f_033EF0();
}

// P1 0x03392E..0x033979, state
void CampaignActor::f_03392E() {
    if (f_034F7E().carry) {
        f_033CE2();
        return;
    }
    byte(0x5EU) = 0U;
    f_034A2A();
    byte(0x87U) = 0U;
    if (!f_034FAA()) {
        const auto got = f_034F7E();
        const u8 d0 = got.d0;
        const auto carry = got.carry;
        if (carry) {
            f_033CE2();
            return;
        }
        byte(0x8EU) = d0;
        const auto v = u16(d0 & 3U);
        const auto v_2 = u16(v + v);
        anim(r32(s16(v_2 + v_2) + 0x339BCU), 0x100U);
        f_035040();
        set(0x339D2U);
        f_0339D2();
        return;
    }
    const auto got_2 = f_034F7E();
    const u8 d0_2 = got_2.d0;
    const auto carry_2 = got_2.carry;
    if (carry_2) {
        f_033CE2();
        return;
    }
    byte(0x8EU) = d0_2;
    const auto v_3 = u16(d0_2 & 3U);
    const auto v_4 = u16(v_3 + v_3);
    anim(r32(s16(v_4 + v_4) + 0x3397AU), 0x100U);
    f_035040();
    set(0x339D2U);
    f_0339D2();
}

// P1 0x0339D2..0x033A0D, state
void CampaignActor::f_0339D2() {
    f_03499E();
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        set(0x3368CU);
    } else {
        if (d0 != byte(0x8EU)) set(0x3368CU);
    }
    if (!tick()) {
        f_035064();
        f_033EF0();
        return;
    }
    set(0x3368CU);
    f_035064();
    f_033EF0();
}

// P1 0x033A0E..0x033A51, state
void CampaignActor::f_033A0E() {
    byte(0x5EU) = 0U;
    if (f_034F7E().carry) {
        f_033CE2();
        return;
    }
    if (f_034FAA()) {
        const auto got = f_034F7E();
        const u8 d0 = got.d0;
        const auto carry = got.carry;
        if (carry) {
            f_033CE2();
            return;
        }
        byte(0x8EU) = d0;
        const auto v = u16(d0 & 3U);
        const auto v_2 = u16(v + v);
        anim(r32(s16(v_2 + v_2) + 0x33A94U), 0x100U);
        f_035040();
        set(0x33AAAU);
        f_033AAA();
        return;
    }
    const auto got_2 = f_034F7E();
    const u8 d0_2 = got_2.d0;
    const auto carry_2 = got_2.carry;
    if (carry_2) {
        f_033CE2();
        return;
    }
    byte(0x8EU) = d0_2;
    const auto v_3 = u16(d0_2 & 3U);
    const auto v_4 = u16(v_3 + v_3);
    anim(r32(s16(v_4 + v_4) + 0x33A52U), 0x100U);
    f_035040();
    set(0x33AAAU);
    f_033AAA();
}

// P1 0x033AAA..0x033AF9, state
void CampaignActor::f_033AAA() {
    f_03499E();
    if (f_034E22()) {
        byte(0x92U) = u8(byte(0x92U) ^ 0x80U);
        set(0x3392EU);
    }
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        set(0x33DBCU);
    } else {
        if (d0 != byte(0x8EU)) set(0x3368CU);
    }
    if (!tick()) {
        f_035064();
        f_033EF0();
        return;
    }
    set(0x3376EU);
    f_035064();
    f_033EF0();
}

// P1 0x033AFA..0x033B4F, state
void CampaignActor::f_033AFA() {
    f_034A2A();
    byte(0x87U) = 0U;
    if (f_034F7E().carry) {
        f_033CE2();
        return;
    }
    lng(0x74U, f_003400().a0);
    byte(0x5EU) = 2U;
    byte(0x88U) = 0U;
    byte(0x5FU) = 0U;
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        f_033CE2();
        return;
    }
    byte(0x8EU) = d0;
    const auto v = u16(d0 & 3U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x33B50U), 0x100U);
    f_035040();
    set(0x33B66U);
    f_033B66();
}

// P1 0x033B66..0x033B81, state
void CampaignActor::f_033B66() {
    f_034A1C();
    tick();
    if (byte(0x5FU) == 0U) {
        f_033EF0();
        return;
    }
    set(0x33B82U);
    f_033EF0();
}

// P1 0x033B82..0x033B91, state
void CampaignActor::f_033B82() {
    byte(0x88U) = u8(difficulty(0xF6780U));
    f_033B92();
}

// P1 0x033B92..0x033BF5, state
void CampaignActor::f_033B92() {
    const auto flag = byte(0x91U) != 0U;
    byte(0x5EU) = u8(flag ? 4U : 3U);
    byte(0x91U) = u8(flag ? 0U : 0xFFU);
    byte(0x5FU) = 0U;
    word(0x7EU, u16(difficulty(0xF676EU)));
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        f_033CE2();
        return;
    }
    byte(0x8EU) = d0;
    const auto v = u16(d0 & 3U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x33BF6U), 0x100U);
    f_035040();
    set(0x33C0CU);
    f_033C0C();
}

// P1 0x033C0C..0x033C57, state
void CampaignActor::f_033C0C() {
    f_034A1C();
    tick();
    if (byte(0x5FU) != 0U) {
        byte(0x5FU) = 0U;
        byte(0x5EU) = 6U;
    }
    word(0x7EU, word(0x7EU) - 1U);
    if (sword(0x7EU) > 0) {
        f_033EF0();
        return;
    }
    byte(0x88U) = u8(byte(0x88U) - 1U);
    if (s8(byte(0x88U)) <= 0) {
        set(0x33C58U);
        f_033EF0();
        return;
    }
    set(0x33B92U);
    f_033EF0();
}

// P1 0x033C58..0x033CAF, state
void CampaignActor::f_033C58() {
    word(0x7EU, u16(difficulty(0xF670CU)) + 0x1EU);
    byte(0x88U) = 0U;
    byte(0x5FU) = 0U;
    if (f_034F7E().carry) {
        f_033CE2();
        return;
    }
    byte(0x5EU) = 5U;
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        f_033CE2();
        return;
    }
    byte(0x8EU) = d0;
    const auto v = u16(d0 & 3U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x33CB0U), 0x100U);
    f_035040();
    set(0x33CC6U);
    f_033CC6();
}

// P1 0x033CC6..0x033CE1, state
void CampaignActor::f_033CC6() {
    f_034A1C();
    tick();
    if (byte(0x5FU) == 0U) {
        f_033EF0();
        return;
    }
    set(0x33A0EU);
    f_033EF0();
}

// P1 0x033CE2..0x033D23, state
void CampaignActor::f_033CE2() {
    const auto d0 = lng(0x6CU);
    lng(0x60U, bit(0x92U, 7U) ? d0 : 0U - d0);
    byte(0x5EU) = 1U;
    lng(0x50U, 0x35276U);
    registry(0x3534CU);
    anim(0x35A6EU, 0x100U);
    set(0x33D24U);
    f_033D24();
}

// P1 0x033D24..0x033DBB, state
void CampaignActor::f_033D24() {
    f_03499E();
    if (!f_034F7E().carry) set(0x3376EU);
    tick();
    byte(0x92U) &= 0xBFU;
    if (hurt()) byte(0x58U) = 0U;
    word(0x7EU, word(0x7EU) - 1U);
    if (f_034F2E()) {
        byte(0x92U) = u8(byte(0x92U) ^ 0x80U);
        set(0x33DBCU);
        f_035064();
        f_033F0A();
        return;
    }
    if (sword(0x3CU) < 0x10 && !bit(0x92U, 7U)) {
        byte(0x92U) |= 0x80U;
        set(0x33DBCU);
        f_035064();
        f_033F0A();
        return;
    }
    if (sword(0x3CU) <= 0x130 || !bit(0x92U, 7U)) {
        f_035064();
        f_033F0A();
        return;
    }
    byte(0x92U) &= 0x7FU;
    set(0x33DBCU);
    f_035064();
    f_033F0A();
}

// P1 0x033DBC..0x033E03, state
void CampaignActor::f_033DBC() {
    f_034A2A();
    byte(0x87U) = 0U;
    byte(0x5EU) = 1U;
    lng(0x50U, 0x35276U);
    registry(0x3534CU);
    byte(0x88U) = u8(u8(difficulty(0xF6792U)) >> 1);
    anim(0x35A6EU, 0x100U);
    set(0x33E04U);
    f_033E04();
}

// P1 0x033E04..0x033E45, state
void CampaignActor::f_033E04() {
    f_03499E();
    if (!f_034F7E().carry) set(0x3368CU);
    tick();
    byte(0x92U) &= 0xBFU;
    if (hurt()) byte(0x58U) = 0U;
    word(0x7EU, word(0x7EU) - 1U);
    const auto v = byte(0x88U);
    byte(0x88U) = u8(v - 1U);
    if (s8(v) > 1) {
        f_033F0A();
        return;
    }
    set(0x33CE2U);
    f_033F0A();
}

// P1 0x033EA4..0x033EEF, state
void CampaignActor::f_033EA4() {
    f_03499E();
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        set(0x3368CU);
    } else {
        if (d0 != byte(0x8EU)) set(0x3368CU);
    }
    if (tick()) set(0x33A0EU);
    byte(0x92U) &= 0xBFU;
    if (!hurt()) {
        f_033F0A();
        return;
    }
    byte(0x58U) = 0U;
    f_033F0A();
}

// P1 0x033EF0..0x033F09, routine
void CampaignActor::f_033EF0() {
    byte(0x92U) &= 0xBFU;
    if (!hurt()) {
        f_033F0A();
        return;
    }
    byte(0x58U) = 0U;
    byte(0x92U) |= 0x40U;
    f_033F0A();
}

// P1 0x033F0A..0x033F29, routine
void CampaignActor::f_033F0A() {
    if (bit(0x14U, 7U)) set(0x33F2AU);
    if (!f_034FD8()) return;
    set(0x33F92U);
}

// P1 0x033F2A..0x033F6D, state
void CampaignActor::f_033F2A() {
    byte(0x5AU) = 0U;
    stop();
    f_090670();
    registry(0U);
    byte(0x5EU) = 8U;
    const u8 d0 = f_034F7E().d0;
    const auto v = u16(d0 & 3U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x353D6U), 0x100U);
    set(0x33F6EU);
    f_033F6E();
}

// P1 0x033F6E..0x033F91, state
void CampaignActor::f_033F6E() {
    f_03499E();
    if (tick()) set(0x33F92U);
    if (!f_034FD8()) return;
    set(0x33F92U);
}

// P1 0x033F92..0x033FAD, state
void CampaignActor::f_033F92() {
    word(0x7EU, 0x3CU);
    lng(0x50U, 0U);
    f_090670();
    byte(0x5EU) = 8U;
    set(0x33FAEU);
    f_033FAE();
}

// P1 0x033FAE..0x033FC3, state
void CampaignActor::f_033FAE() {
    word(0x7EU, word(0x7EU) - 1U);
    if (sword(0x7EU) > 0) return;
    set(0x33FC4U);
}

// P1 0x033FC4..0x033FC9, state
void CampaignActor::f_033FC4() {
    leave_with_children();
}

// P1 0x033FCC..0x033FD1, state
void CampaignActor::f_033FCC() {
    leave();
}

// P1 0x033FD4..0x033FD9, state
void CampaignActor::f_033FD4() {
    leave_with_children();
}

// P1 0x033FDC..0x034007, state
void CampaignActor::f_033FDC() {
    f_034A9A();
    byte(0x5EU) = 0U;
    byte(0x8FU) = u8(byte(0x8FU) & 3U);
    byte(0x86U) = r8((byte(0x8FU) & 3U) + 0x3594AU);
    f_003076(u16(0U), u16(0U));
    f_034008();
}

// P1 0x034008..0x034041, routine
void CampaignActor::f_034008() {
    byte(0x8DU) = 8U;
    byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        f_034138();
        return;
    }
    byte(0x8EU) = d0;
    const auto v = u16(d0 & 3U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x34042U), 0x100U);
    set(0x34058U);
    f_034058();
}

// P1 0x034058..0x0340D5, state
void CampaignActor::f_034058() {
    const auto v = u32(r8(lng(0xCU) + 0x5EU));
    if (u8(v) == byte(0x5EU)) {
        byte(0x5EU) = u8(v);
        f_034A44();
        const auto got = f_034F7E();
        const u8 d0 = got.d0;
        const auto carry = got.carry;
        if (carry) {
            f_034138();
            return;
        }
        if (d0 != byte(0x8EU)) {
            byte(0x8EU) = d0;
            byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
            const auto got_2 = f_034F7E();
            const u8 d0_2 = got_2.d0;
            const auto carry_2 = got_2.carry;
            if (carry_2) {
                f_034138();
                return;
            }
            byte(0x8EU) = d0_2;
            const auto v_2 = u16(d0_2 & 3U);
            const auto v_3 = u16(v_2 + v_2);
            anim(r32(s16(v_3 + v_3) + 0x340D6U), 0x100U);
        }
        if (!tick()) {
            f_034712();
            return;
        }
        byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
        const auto got_3 = f_034F7E();
        const u8 d0_3 = got_3.d0;
        const auto carry_3 = got_3.carry;
        if (carry_3) {
            f_034138();
            return;
        }
        byte(0x8EU) = d0_3;
        const auto v_4 = u16(d0_3 & 3U);
        const auto v_5 = u16(v_4 + v_4);
        anim(r32(s16(v_5 + v_5) + 0x34124U), 0x100U);
        f_034712();
        return;
    }
    if (byte(0x5EU) == 8U) {
        f_034766();
        return;
    }
    byte(0x5EU) = u8(v);
    switch (r32(s16((v & 0xFU) << 2) + 0x35A3AU)) {
    case 0x34008U: {
        f_034008();
        return;
    }
    case 0x34138U: {
        f_034138();
        return;
    }
    case 0x3419AU: {
        f_03419A();
        return;
    }
    case 0x34306U: {
        f_034306();
        return;
    }
    case 0x34398U: {
        f_034398();
        return;
    }
    case 0x34500U: {
        f_034500();
        return;
    }
    case 0x3462EU: {
        f_03462E();
        return;
    }
    case 0x34766U: {
        f_034766();
        return;
    }
    case 0x33FCCU: {
        f_033FCC();
        return;
    }
    default: fail();
    }
}

// P1 0x034138..0x034153, routine
void CampaignActor::f_034138() {
    byte(0x8DU) = 8U;
    anim(0x378B6U, 0x100U);
    set(0x34154U);
    f_034154();
}

// P1 0x034154..0x034199, state
void CampaignActor::f_034154() {
    const auto v = u32(r8(lng(0xCU) + 0x5EU));
    if (u8(v) == byte(0x5EU)) {
        byte(0x5EU) = u8(v);
        f_034A44();
        if (!f_034F7E().carry) {
            f_034008();
            return;
        }
        tick();
        return;
    }
    if (byte(0x5EU) == 8U) {
        f_034766();
        return;
    }
    byte(0x5EU) = u8(v);
    switch (r32(s16((v & 0xFU) << 2) + 0x35A3AU)) {
    case 0x34008U: {
        f_034008();
        return;
    }
    case 0x34138U: {
        f_034138();
        return;
    }
    case 0x3419AU: {
        f_03419A();
        return;
    }
    case 0x34306U: {
        f_034306();
        return;
    }
    case 0x34398U: {
        f_034398();
        return;
    }
    case 0x34500U: {
        f_034500();
        return;
    }
    case 0x3462EU: {
        f_03462E();
        return;
    }
    case 0x34766U: {
        f_034766();
        return;
    }
    case 0x33FCCU: {
        f_033FCC();
        return;
    }
    default: fail();
    }
}

// P1 0x03419A..0x0341DF, routine
void CampaignActor::f_03419A() {
    byte(0x88U) = 0U;
    lng(0x74U, r32(lng(0xCU) + 0x74U));
    f_034CD6();
    byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        f_034138();
        return;
    }
    byte(0x8EU) = d0;
    const auto v = u16(d0 & 3U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x341E0U), 0x100U);
    set(0x341F6U);
    f_0341F6();
}

// P1 0x0341F6..0x0342A3, state
void CampaignActor::f_0341F6() {
    byte(0x88U) = u8(byte(0x88U) + 1U);
    const u32 v = byte(0x88U) & 3U;
    byte(0x88U) = u8(v);
    if (u8(v) == 0U) {
        f_034CCA();
        if (!f_034AC2()) {
            w8(lng(0xCU) + 0x5FU, 0U);
        } else {
            w8(lng(0xCU) + 0x5FU, 1U);
        }
    }
    const auto v_2 = u32(r8(lng(0xCU) + 0x5EU));
    if (u8(v_2) == byte(0x5EU)) {
        byte(0x5EU) = u8(v_2);
        f_034A44();
        const auto got = f_034F7E();
        const u8 d0 = got.d0;
        const auto carry = got.carry;
        if (carry) {
            f_034138();
            return;
        }
        if (d0 != byte(0x8EU)) {
            byte(0x8EU) = d0;
            byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
            const auto got_2 = f_034F7E();
            const u8 d0_2 = got_2.d0;
            const auto carry_2 = got_2.carry;
            if (carry_2) {
                f_034138();
                return;
            }
            byte(0x8EU) = d0_2;
            const auto v_3 = u16(d0_2 & 3U);
            const auto v_4 = u16(v_3 + v_3);
            anim(r32(s16(v_4 + v_4) + 0x342A4U), 0x100U);
        }
        if (!tick()) {
            f_034712();
            return;
        }
        byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
        const auto got_3 = f_034F7E();
        const u8 d0_3 = got_3.d0;
        const auto carry_3 = got_3.carry;
        if (carry_3) {
            f_034138();
            return;
        }
        byte(0x8EU) = d0_3;
        const auto v_5 = u16(d0_3 & 3U);
        const auto v_6 = u16(v_5 + v_5);
        anim(r32(s16(v_6 + v_6) + 0x342F2U), 0x100U);
        f_034712();
        return;
    }
    if (byte(0x5EU) == 8U) {
        f_034766();
        return;
    }
    byte(0x5EU) = u8(v_2);
    switch (r32(s16((v_2 & 0xFU) << 2) + 0x35A3AU)) {
    case 0x34008U: {
        f_034008();
        return;
    }
    case 0x34138U: {
        f_034138();
        return;
    }
    case 0x3419AU: {
        f_03419A();
        return;
    }
    case 0x34306U: {
        f_034306();
        return;
    }
    case 0x34398U: {
        f_034398();
        return;
    }
    case 0x34500U: {
        f_034500();
        return;
    }
    case 0x3462EU: {
        f_03462E();
        return;
    }
    case 0x34766U: {
        f_034766();
        return;
    }
    case 0x33FCCU: {
        f_033FCC();
        return;
    }
    default: fail();
    }
}

// P1 0x034306..0x03434B, routine
void CampaignActor::f_034306() {
    byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        f_034138();
        return;
    }
    byte(0x8EU) = d0;
    anim(r32(r32(s16((d0 & 3U) << 2) + 0x3544AU) + s16((byte(0x8DU) & 0xFU) << 2)), 0x100U);
    f_03508C();
    set(0x3434CU);
    f_03434C();
}

// P1 0x03434C..0x034397, state
void CampaignActor::f_03434C() {
    const auto v = u32(r8(lng(0xCU) + 0x5EU));
    if (u8(v) == byte(0x5EU)) {
        byte(0x5EU) = u8(v);
        f_034A44();
        if (!tick()) return;
        w8(lng(0xCU) + 0x5FU, 1U);
        return;
    }
    if (byte(0x5EU) == 8U) {
        f_034766();
        return;
    }
    byte(0x5EU) = u8(v);
    switch (r32(s16((v & 0xFU) << 2) + 0x35A3AU)) {
    case 0x34008U: {
        f_034008();
        return;
    }
    case 0x34138U: {
        f_034138();
        return;
    }
    case 0x3419AU: {
        f_03419A();
        return;
    }
    case 0x34306U: {
        f_034306();
        return;
    }
    case 0x34398U: {
        f_034398();
        return;
    }
    case 0x34500U: {
        f_034500();
        return;
    }
    case 0x3462EU: {
        f_03462E();
        return;
    }
    case 0x34766U: {
        f_034766();
        return;
    }
    case 0x33FCCU: {
        f_033FCC();
        return;
    }
    default: fail();
    }
}

// P1 0x034398..0x0343CF, routine
void CampaignActor::f_034398() {
    byte(0x88U) = 0U;
    byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        f_034138();
        return;
    }
    byte(0x8EU) = d0;
    const auto v = u16(d0 & 3U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x343D0U), 0x100U);
    set(0x343E6U);
    f_0343E6();
}

// P1 0x0343E6..0x03449D, state
void CampaignActor::f_0343E6() {
    byte(0x88U) = u8(byte(0x88U) + 1U);
    const u32 v = byte(0x88U) & 3U;
    byte(0x88U) = u8(v);
    if (u8(v) == 0U) {
        const auto v_2 = u32(byte(0x8DU));
        if (u8(v_2) == 8U) {
            w8(lng(0xCU) + 0x5FU, 1U);
        } else {
            byte(0x8DU) = u8(byte(0x8DU) + (s8(v_2) >= 8 ? 0xFFU : 1U));
        }
    }
    const auto v_3 = u32(r8(lng(0xCU) + 0x5EU));
    if (u8(v_3) == byte(0x5EU)) {
        byte(0x5EU) = u8(v_3);
        f_034A44();
        const auto got = f_034F7E();
        const u8 d0 = got.d0;
        const auto carry = got.carry;
        if (carry) {
            f_034138();
            return;
        }
        if (d0 != byte(0x8EU)) {
            byte(0x8EU) = d0;
            byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
            const auto got_2 = f_034F7E();
            const u8 d0_2 = got_2.d0;
            const auto carry_2 = got_2.carry;
            if (carry_2) {
                f_034138();
                return;
            }
            byte(0x8EU) = d0_2;
            const auto v_4 = u16(d0_2 & 3U);
            const auto v_5 = u16(v_4 + v_4);
            anim(r32(s16(v_5 + v_5) + 0x3449EU), 0x100U);
        }
        if (!tick()) {
            f_034712();
            return;
        }
        byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
        const auto got_3 = f_034F7E();
        const u8 d0_3 = got_3.d0;
        const auto carry_3 = got_3.carry;
        if (carry_3) {
            f_034138();
            return;
        }
        byte(0x8EU) = d0_3;
        const auto v_6 = u16(d0_3 & 3U);
        const auto v_7 = u16(v_6 + v_6);
        anim(r32(s16(v_7 + v_7) + 0x344ECU), 0x100U);
        f_034712();
        return;
    }
    if (byte(0x5EU) == 8U) {
        f_034766();
        return;
    }
    byte(0x5EU) = u8(v_3);
    switch (r32(s16((v_3 & 0xFU) << 2) + 0x35A3AU)) {
    case 0x34008U: {
        f_034008();
        return;
    }
    case 0x34138U: {
        f_034138();
        return;
    }
    case 0x3419AU: {
        f_03419A();
        return;
    }
    case 0x34306U: {
        f_034306();
        return;
    }
    case 0x34398U: {
        f_034398();
        return;
    }
    case 0x34500U: {
        f_034500();
        return;
    }
    case 0x3462EU: {
        f_03462E();
        return;
    }
    case 0x34766U: {
        f_034766();
        return;
    }
    case 0x33FCCU: {
        f_033FCC();
        return;
    }
    default: fail();
    }
}

// P1 0x034500..0x034537, routine
void CampaignActor::f_034500() {
    byte(0x88U) = 0U;
    byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        f_034138();
        return;
    }
    byte(0x8EU) = d0;
    const auto v = u16(d0 & 3U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x34538U), 0x100U);
    set(0x3454EU);
    f_03454E();
}

// P1 0x03454E..0x0345CB, state
void CampaignActor::f_03454E() {
    const auto v = u32(r8(lng(0xCU) + 0x5EU));
    if (u8(v) == byte(0x5EU)) {
        byte(0x5EU) = u8(v);
        f_034A44();
        const auto got = f_034F7E();
        const u8 d0 = got.d0;
        const auto carry = got.carry;
        if (carry) {
            f_034138();
            return;
        }
        if (d0 != byte(0x8EU)) {
            byte(0x8EU) = d0;
            byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
            const auto got_2 = f_034F7E();
            const u8 d0_2 = got_2.d0;
            const auto carry_2 = got_2.carry;
            if (carry_2) {
                f_034138();
                return;
            }
            byte(0x8EU) = d0_2;
            const auto v_2 = u16(d0_2 & 3U);
            const auto v_3 = u16(v_2 + v_2);
            anim(r32(s16(v_3 + v_3) + 0x345CCU), 0x100U);
        }
        if (!tick()) {
            f_034712();
            return;
        }
        byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
        const auto got_3 = f_034F7E();
        const u8 d0_3 = got_3.d0;
        const auto carry_3 = got_3.carry;
        if (carry_3) {
            f_034138();
            return;
        }
        byte(0x8EU) = d0_3;
        const auto v_4 = u16(d0_3 & 3U);
        const auto v_5 = u16(v_4 + v_4);
        anim(r32(s16(v_5 + v_5) + 0x3461AU), 0x100U);
        f_034712();
        return;
    }
    if (byte(0x5EU) == 8U) {
        f_034766();
        return;
    }
    byte(0x5EU) = u8(v);
    switch (r32(s16((v & 0xFU) << 2) + 0x35A3AU)) {
    case 0x34008U: {
        f_034008();
        return;
    }
    case 0x34138U: {
        f_034138();
        return;
    }
    case 0x3419AU: {
        f_03419A();
        return;
    }
    case 0x34306U: {
        f_034306();
        return;
    }
    case 0x34398U: {
        f_034398();
        return;
    }
    case 0x34500U: {
        f_034500();
        return;
    }
    case 0x3462EU: {
        f_03462E();
        return;
    }
    case 0x34766U: {
        f_034766();
        return;
    }
    case 0x33FCCU: {
        f_033FCC();
        return;
    }
    default: fail();
    }
}

// P1 0x03462E..0x034661, routine
void CampaignActor::f_03462E() {
    byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        f_034138();
        return;
    }
    byte(0x8EU) = d0;
    const auto v = u16(d0 & 3U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x34662U), 0x100U);
    set(0x34678U);
    f_034678();
}

// P1 0x034678..0x0346F5, state
void CampaignActor::f_034678() {
    const auto v = u32(r8(lng(0xCU) + 0x5EU));
    if (u8(v) == byte(0x5EU)) {
        byte(0x5EU) = u8(v);
        f_034A44();
        const auto got = f_034F7E();
        const u8 d0 = got.d0;
        const auto carry = got.carry;
        if (carry) {
            f_034138();
            return;
        }
        if (d0 != byte(0x8EU)) {
            byte(0x8EU) = d0;
            byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
            const auto got_2 = f_034F7E();
            const u8 d0_2 = got_2.d0;
            const auto carry_2 = got_2.carry;
            if (carry_2) {
                f_034138();
                return;
            }
            byte(0x8EU) = d0_2;
            const auto v_2 = u16(d0_2 & 3U);
            const auto v_3 = u16(v_2 + v_2);
            anim(r32(s16(v_3 + v_3) + 0x346F6U), 0x100U);
        }
        word(0x1EU, word(0x1EU) - 1U);
        tick();
        return;
    }
    if (byte(0x5EU) == 8U) {
        f_034766();
        return;
    }
    byte(0x5EU) = u8(v);
    switch (r32(s16((v & 0xFU) << 2) + 0x35A3AU)) {
    case 0x34008U: {
        f_034008();
        return;
    }
    case 0x34138U: {
        f_034138();
        return;
    }
    case 0x3419AU: {
        f_03419A();
        return;
    }
    case 0x34306U: {
        f_034306();
        return;
    }
    case 0x34398U: {
        f_034398();
        return;
    }
    case 0x34500U: {
        f_034500();
        return;
    }
    case 0x3462EU: {
        f_03462E();
        return;
    }
    case 0x34766U: {
        f_034766();
        return;
    }
    case 0x33FCCU: {
        f_033FCC();
        return;
    }
    default: fail();
    }
}

// P1 0x034712..0x034753, routine
void CampaignActor::f_034712() {
    if ((r8(lng(0xCU) + 0x92U) & 0x40U) == 0U) return;
    byte(0x8CU) = r8(lng(0xCU) + 0x8CU);
    const auto got = f_034F7E();
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) {
        f_034138();
        return;
    }
    byte(0x8EU) = d0;
    const auto v = u16(d0 & 3U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x34754U), 0x100U);
}

// P1 0x034766..0x034793, routine
void CampaignActor::f_034766() {
    byte(0x5AU) = 0U;
    lng(0x34U, 0x66666U);
    lng(0x70U, 0xFFFF92C6U);
    lng(0x30U, 0xFFFFBBBCU);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    set(0x34794U);
    f_034794();
}

// P1 0x034794..0x0347F7, state
void CampaignActor::f_034794() {
    collide_surface();
    lng(0x34U, lng(0x34U) + lng(0x70U));
    if (bit(0x13U, 6U)) set(0x347F8U);
    if (bit(0x14U, 0U)) set(0x347F8U);
    tick();
    if (sword(0x40U) <= 0xC0) set(0x33FCCU);
    if (f_0022C2().carry) set(0x34802U);
    if (!f_034FD8()) return;
    set(0x33FD4U);
}

// P1 0x0347F8..0x034801, state
void CampaignActor::f_0347F8() {
    sound(0x1025U);
    f_034802();
}

// P1 0x034802..0x034817, state
void CampaignActor::f_034802() {
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    lng(0x50U, 0U);
    f_00507E();
}

// P1 0x034818..0x03485D, state
void CampaignActor::f_034818() {
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    palette(0x208U, 0U);
    const auto v = byte(0x85U);
    word(0x28U, word(0x28U) + s8(byte(0x84U)));
    word(0x2CU, word(0x2CU) + (s8(v) - 8U));
    anim(0x6BE8U, 0x100U);
    set(0x3485EU);
    f_03485E();
}

// P1 0x03485E..0x034875, state
void CampaignActor::f_03485E() {
    refresh();
    if (!tick()) return;
    set(0x33FD4U);
}

// P1 0x034876..0x034903, state
void CampaignActor::f_034876() {
    byte(0x13U) |= 0x20U;
    refresh();
    const auto v = u32(r16(lng(0xCU) + 0x3CU));
    const auto v_2 = u32(word(0x3CU));
    const auto v_3 = lng(0x30U);
    if (v_3 != 0U) {
        bool minus{};
        bool over{};
        bool zero{};
        if (s32(v_3) >= 0) {
            minus = s16(v - v_2) < 0;
            over = overflows_sub<16>(u16(v), u16(v_2));
            zero = u16(v) == u16(v_2);
        } else {
            minus = s16(v_2 - v) < 0;
            over = overflows_sub<16>(u16(v_2), u16(v));
            zero = u16(v_2) == u16(v);
        }
        if (!(minus != over) && !zero) lng(0x30U, 0U - lng(0x30U));
    }
    const u32 v_4 = byte(0x8DU) & 0xFU;
    if (u16(v_4) == 0U) byte(0x13U) |= 0x20U;
    if (s16(v_4) >= 8) byte(0x13U) |= 0x20U;
    palette(0x373U, 0U);
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    byte(0x13U) &= 0xFEU;
    anim(0x39E8EU, 0x100U);
    set(0x34904U);
    f_034904();
}

// P1 0x034904..0x034965, state
void CampaignActor::f_034904() {
    lng(0x34U, lng(0x34U) - 0x4000U);
    collide_surface();
    tick();
    if (u16(u32(strike(0x35282U).hit_class)) != 0U) set(0x34802U);
    if (bit(0x13U, 6U)) set(0x347F8U);
    if (bit(0x14U, 0U)) set(0x347F8U);
    if (!offscreen(0x35362U, false)) return;
    set(0x33FD4U);
}

// P1 0x034966..0x03499D, routine
void CampaignActor::f_034966() {
    byte(0x92U) = 0U;
    if (word(0x6EU) == 0U) {
        byte(0x13U) |= 1U;
        byte(0x92U) |= 0x80U;
    }
    byte(0x8FU) = u8(word(0x6CU));
    byte(0x90U) = u8(word(0x70U));
    word(0x6CU, 0U);
    word(0x6EU, 0U);
    word(0x70U, 0U);
}

// P1 0x03499E..0x034A1B, routine
void CampaignActor::f_03499E() {
    const auto v = u8(r16(0x10000EU));
    if (v == byte(0x89U)) return;
    byte(0x89U) = v;
    byte(0x8AU) = u8(byte(0x8AU) + 1U);
    if (!f_034E86()) {
        byte(0x92U) &= 0xDFU;
    } else {
        byte(0x92U) |= 0x20U;
    }
    word(0x80U, word(0x3CU));
    word(0x82U, word(0x40U));
    u16 d0_2{};
    if (!bit(0x13U, 6U)) {
        lng(0x34U, lng(0x34U) - 0xA000U);
        const auto d0 = u16(vehicle_terrain(lng(0x78U), false, false));
        if (!bit(0x13U, 6U)) {
            d0_2 = d0;
        } else {
            lng(0x30U, 0U);
            lng(0x34U, 0U);
            d0_2 = d0;
        }
    } else {
        const auto d0_3 = u16(vehicle_terrain(lng(0x78U), true, false));
        d0_2 = d0_3;
    }
    f_034FFC(u8(d0_2 >> 8));
}

// P1 0x034A1C..0x034A29, routine
void CampaignActor::f_034A1C() {
    const auto kept = byte(0x8CU);
    f_03499E();
    byte(0x8CU) = kept;
}

// P1 0x034A2A..0x034A43, routine
void CampaignActor::f_034A2A() {
    lng(0x60U, 0U);
    lng(0x30U, 0U);
    if (!bit(0x13U, 6U)) return;
    lng(0x34U, 0U);
}

// P1 0x034A44..0x034A99, routine
void CampaignActor::f_034A44() {
    const auto a0 = lng(0xCU);
    word(0x1EU, r16(a0 + 0x1EU));
    byte(0x8CU) = r8(a0 + 0x8CU);
    const auto v = u16(s8(r8(a0 + 0x84U)));
    word(0x28U, !bit(0x13U, 0U) ? v : 0U - v);
    word(0x2CU, s8(r8(a0 + 0x85U)));
    refresh();
    const u32 v_2 = byte(0x8DU) & 0xFU;
    if (u8(v_2) != 0U && u8(v_2) < 8U) {
        f_002DD6();
        return;
    }
    word(0x1EU, word(0x1EU) - 1U);
    f_002DD6();
}

// P1 0x034A9A..0x034AC1, routine
void CampaignActor::f_034A9A() {
    const auto v = u16(byte(0x90U) & 3U);
    palette(r16(s16(v + v) + 0x3536AU), 0U);
    flash_palette(0x306U);
}

// P1 0x034AC2..0x034AFF, routine
bool CampaignActor::f_034AC2() {
    const u8 d0 = f_034B00(byte(0x8BU));
    const u32 v = d0 & 0xFU;
    bool carry{};
    if (u8(v) != byte(0x8DU)) {
        byte(0x8DU) = u8(byte(0x8DU) + (s8(v - byte(0x8DU)) <= 0 ? 0xFFU : 1U));
        carry = false;
    } else {
        carry = true;
    }
    return carry;
}

// P1 0x034B00..0x034B6D, routine
u8 CampaignActor::f_034B00(u8 d0) {
    const auto a4 = lng(0x74U);
    const auto v = u16(peek16(a4 + 0x3CU) - word(0x3CU));
    const auto v_2 = u16(peek16(a4 + 0x40U) - word(0x40U));
    if (byte(0x8EU) != 1U || s16(s16(v) >= 0 ? v : 0U - v) <= 0x30 || s16(v_2) < -8 || s16(v_2) > 0x28) return d0;
    const auto v_3 = u16(r16(a4 + 0x3CU) - word(0x3CU));
    return u8(s16(!bit(0x13U, 0U) ? v_3 : 0U - v_3) >= 0 ? 0U : 8U);
}

// P1 0x034B6E..0x034B91, routine
bool CampaignActor::f_034B6E(u8 d0) {
    if (byte(0x8EU) != 1U || (d0 != 0U && d0 != 8U)) return false;
    return true;
}

// P1 0x034B92..0x034BBF, routine
auto CampaignActor::f_034B92(u8 d0) -> R034B92 {
    const auto a1 = r32(s16((byte(0x8EU) & 3U) << 2) + 0x3545AU);
    const auto v = u16((d0 & 0xFU) << 2);
    const auto v_2 = r16(a1 + s16(v));
    return {!bit(0x13U, 0U) ? v_2 : u16(0U - v_2), r16(a1 + 2U + s16(v))};
}

// P1 0x034BC0..0x034C4B, routine
u16 CampaignActor::f_034BC0(u32 d0, u32 d1, u32 a0) {
    const auto got = heading_and_table(u16((d0 << 3) >> 16), u16((d1 << 3) >> 16), a0);
    const auto d0_2 = u16(got.angle);
    const auto a0_2 = u32(got.table);
    const auto v = u16(r16(a0_2 + 0x3CU) - word(0x3CU));
    const auto v_2 = u16(u8((((s16(s16(v) >= 0 ? v : 0U - v) >= 0x30 ? d0_2 : (s16(d0_2) >= 0x30 ? (s16(d0_2) <= 0x50 ? d0_2 : 0x50U) : 0x30U)) + 8U) & 0xF0U) + ((byte(0x8EU) << 5) - 0x20U)));
    const u32 v_3 = ((s16(v_2) <= 0x80 ? u32(v_2) : (s16(v_2) >= 0xC0 ? 0U : 0x80U)) >> 4) & 0xFU;
    return !bit(0x13U, 0U) ? u16(v_3) : u16((v_3 & 0xFF00U) | r8(v_3 + 0x35A1AU));
}

// P1 0x034C4C..0x034CC9, routine
u8 CampaignActor::f_034C4C(u16 d0, u32 a0) {
    const auto v = u16(r16(a0 + 0x3CU) - word(0x3CU));
    u16 d0_2{};
    if (d0 != 4U) {
        d0_2 = d0;
    } else {
        const auto zero = !bit(0x13U, 0U);
        if (s16(v) < 0x10) {
            d0_2 = u16(s16(v) > -0x10 ? u32(d0) : (zero ? 5U : 3U));
        } else {
            d0_2 = u16(zero ? 3U : 5U);
        }
    }
    const auto zero_2 = !bit(0x13U, 0U);
    return u8(d0_2 != 0xCU ? u32(u8(d0_2)) : (s16(v) < 0x10 ? (s16(v) > -0x10 ? u32(u8(d0_2)) : (zero_2 ? 0xDU : 0xBU)) : (zero_2 ? 0xBU : 0xDU)));
}

// P1 0x034CCA..0x034CD5, routine
void CampaignActor::f_034CCA() {
    if (!bit(0x92U, 1U)) return;
    f_034CD6();
}

// P1 0x034CD6..0x034D83, routine
void CampaignActor::f_034CD6() {
    const auto d0 = lng(0x74U);
    if (d0 == 0U) return;
    const auto got = f_073068(u16(r16(d0 + 0x3CU) - word(0x3CU)), u16(r16(d0 + 0x40U) + 0x10U - word(0x40U)), 0xFFFFE000U, u16(byte(0x86U) & 0x7FU));
    const u32 d0_2 = got.d0;
    const u32 d1 = got.d1;
    const auto d0_3 = u8(f_034BC0(d0_2, d1 << 1, lng(0x74U)));
    const auto got_2 = f_034B92(d0_3);
    const u16 d2 = got_2.d2;
    const u16 d3 = got_2.d3;
    const auto a0 = lng(0x74U);
    const auto got_3 = f_073068(u16(r16(a0 + 0x3CU) - word(0x3CU) - d2), u16(r16(a0 + 0x40U) + 0x10U - word(0x40U) - d3), 0xFFFFE000U, u16(byte(0x86U) & 0x7FU));
    const u32 d0_4 = got_3.d0;
    const u32 d1_2 = got_3.d1;
    const u32 d1_3 = d1_2 << 1;
    lng(0x30U, d0_4);
    lng(0x34U, d1_3);
    const u16 d0_5 = f_034BC0(d0_4, d1_3, lng(0x74U));
    const u8 d0_6 = f_034C4C(d0_5, lng(0x74U));
    byte(0x8BU) = u8(s16(r16(lng(0x74U) + 0x40U)) >= sword(0x40U) ? u32(d0_6) : (0x10U - d0_6) & 0xFU);
}

// P1 0x034D84..0x034E21, routine
bool CampaignActor::f_034D84() {
    if (byte(0x8EU) != 1U && r16(0x10C31EU) == 3U) return false;
    word(0x7EU, word(0x7EU) - 1U);
    if (sword(0x7EU) > 0) return false;
    word(0x7EU, 0U);
    if (sword(0x3CU) < 0x20 || sword(0x3CU) > 0x120) return false;
    const u32 a0 = f_003400().a0;
    const auto v = u16(r16(a0 + 0x40U) - word(0x40U));
    const u16 d0 = s16(v) >= 0 ? v : u16(0U - v);
    const auto v_2 = u16(r8(r32(s16((byte(0x8FU) & 3U) << 2) + 0x353E6U) + ((s16(d0) <= 0x80 ? u32(d0) : 0x80U) >> 5)));
    const auto v_3 = u16(r16(a0 + 0x3CU) - word(0x3CU));
    if (s16(v_3) < s16(0U - v_2) || s16(v_3) > s16(v_2)) return false;
    return true;
}

// P1 0x034E22..0x034E6D, routine
bool CampaignActor::f_034E22() {
    if (!bit(0x14U, 0U)) {
        byte(0x87U) = 0U;
        return false;
    }
    byte(0x87U) = u8(byte(0x87U) + 1U);
    const auto v = word(0x3CU);
    if (s8(s16(v) <= 0x30 || s16(v) >= 0x110 ? 0xAU : 0x1EU) >= s8(byte(0x87U))) return false;
    byte(0x14U) &= 0xFEU;
    return true;
}

// P1 0x034E6E..0x034E85, routine
u32 CampaignActor::f_034E6E() {
    return r32(s16((byte(0x8EU) & 3U) << 2) + 0x3541AU) + 4U;
}

// P1 0x034E86..0x034F01, routine
bool CampaignActor::f_034E86() {
    if (!bit(0x13U, 3U)) return false;
    if (!f_0032A8(u8(0U)).carry) return f_034F02(0x10153CU);
    u32 a0{};
    if (!f_0032A8(u8(1U)).carry) {
        a0 = 0x101494U;
    } else {
        const u32 a1 = f_034E6E();
        if (f_0033A2(0U, 0U, 0x101494U, a1).carry) {
            if (f_0033A2(0U, 0U, 0x10153CU, a1).carry) return false;
        } else {
            if (f_034F02(0x101494U)) return true;
            if (f_0033A2(0U, 0U, 0x10153CU, a1).carry) return false;
        }
        a0 = 0x10153CU;
    }
    return f_034F02(a0);
}

// P1 0x034F02..0x034F2D, routine
bool CampaignActor::f_034F02(u32 a0) {
    if (s16(r16(a0 + 0x3CU)) <= sword(0x3CU)) {
        if (s32(lng(0x60U)) >= 0) return false;
        return true;
    }
    if (s32(lng(0x60U)) < 0) return false;
    return true;
}

// P1 0x034F2E..0x034F45, routine
bool CampaignActor::f_034F2E() {
    return !bit(0x92U, 5U) ? false : true;
}

// P1 0x034F7E..0x034FA9, routine
auto CampaignActor::f_034F7E() -> R034F7E {
    const auto flag = (byte(0x8CU) & 7U) != 0U;
    return {u8(flag ? 3U : ((byte(0x8CU) & 0x1FU) >> 3) & 3U), flag ? true : false};
}

// P1 0x034FAA..0x034FD7, routine
bool CampaignActor::f_034FAA() {
    if (bit(0x92U, 7U)) {
        if (bit(0x13U, 0U)) return false;
        return true;
    }
    if (!bit(0x13U, 0U)) return false;
    return true;
}

// P1 0x034FD8..0x034FFB, routine
bool CampaignActor::f_034FD8() {
    const auto carry = offscreen(0x3535AU);
    if (carry || sword(0x3CU) < -0x30) return true;
    return false;
}

// P1 0x034FFC..0x035031, routine
void CampaignActor::f_034FFC(u8 d0) {
    const auto v = u16(s8(d0 + 0x20U) >= 0 ? u32(u8(d0 + 0x20U)) : 0U);
    const auto d0_2 = u16(s16(v) <= 0x40 ? u32(v) : 0x40U);
    byte(0x8CU) = u8((bit(0x13U, 0U) ? d0_2 : u16(0x40U - d0_2)) >> 2);
}

// P1 0x035032..0x03503F, routine
void CampaignActor::f_035032() {
    byte(0x14U) |= 0x10U;
    byte(0x14U) |= 0x20U;
}

// P1 0x035040..0x035063, routine
void CampaignActor::f_035040() {
    const auto v = u16((byte(0x8EU) & 3U) << 2);
    lng(0x50U, r32(s16(v) + 0x3540AU));
    registry(r32(s16(v) + 0x3541AU));
}

// P1 0x035064..0x03508B, routine
void CampaignActor::f_035064() {
    strike(r32((bit(0x92U, 0U) ? 0x3542AU : 0x3543AU) + s16((byte(0x8EU) & 3U) << 2)));
}

// P1 0x03508C..0x035179, routine
void CampaignActor::f_03508C() {
    sound(0x1064U);
    const auto v = byte(0x8DU);
    byte(0x7CU) = u8((!bit(0x13U, 0U) ? v : r8((v & 0xFU) + 0x35A1AU)) & 0xFU);
    const auto got = spawn(0x34818U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    w8(a0 + 0x8DU, byte(0x8DU));
    const auto got_2 = f_034B92(byte(0x8DU));
    const u16 d2 = got_2.d2;
    const u16 d3 = got_2.d3;
    w8(a0 + 0x84U, d2);
    w8(a0 + 0x85U, d3);
    w8(a0 + 0x8EU, byte(0x8EU));
    const auto got_3 = spawn(0x34876U, 0x1DU);
    const auto a0_2 = u32(got_3.a0);
    const auto carry_2 = got_3.made;
    if (carry_2) inherit(a0_2, 0U, 0U);
    w8(a0_2 + 0x8DU, byte(0x7CU));
    w16(a0_2 + 0x28U, r16(a0_2 + 0x28U) + d2);
    w16(a0_2 + 0x2CU, r16(a0_2 + 0x2CU) + d3);
    w8(a0_2 + 0x8EU, byte(0x8EU));
    const auto v_2 = byte(0x8DU);
    if (!f_034B6E(v_2)) {
        w32(a0_2 + 0x30U, lng(0x30U));
        w32(a0_2 + 0x34U, lng(0x34U));
        return;
    }
    w32(a0_2 + 0x30U, r8((v_2 & 0xFU) + 0x35A1AU) != 0U ? 0x50000U : 0xFFFB0000U);
    w32(a0_2 + 0x34U, 0x10000U);
}

// P1 0x03517A..0x0351B1, animation callback
void CampaignActor::f_03517A() {
    sound(0x1033U);
    const auto a0 = u32(emitter(0x35372U));
    w16(a0 + 0x64U, 0x1001U);
    w16(a0 + 0x1EU, 0x1001U);
    const auto a0_2 = u32(emitter(0x35384U));
    w16(a0_2 + 0x64U, 0x1001U);
    w16(a0_2 + 0x1EU, 0x1001U);
}

// P1 0x0351B2..0x035201, animation callback
void CampaignActor::f_0351B2() {
    sound(0x1021U);
    const auto a0 = u32(emitter(0x35384U));
    w16(a0 + 0x64U, 0x1001U);
    w16(a0 + 0x1EU, 0x1001U);
    const auto got = spawn(0x5096U, 0x1DU);
    const auto a0_2 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0_2, 0U, 0U);
    w16(a0_2 + 0x64U, 0x1001U);
    w16(a0_2 + 0x1EU, 0x1001U);
}

// P1 0x035202..0x035251, animation callback
void CampaignActor::f_035202() {
    sound(0x1021U);
    const auto a0 = u32(emitter(0x35384U));
    w16(a0 + 0x64U, 0x1001U);
    w16(a0 + 0x1EU, 0x1001U);
    const auto got = spawn(0x5096U, 0x1DU);
    const auto a0_2 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0_2, 0U, 0U);
    w16(a0_2 + 0x64U, 0x1001U);
    w16(a0_2 + 0x1EU, 0x1001U);
}

// P1 0x039FCA..0x039FDD, state
void CampaignActor::f_039FCA() {
    f_03BB14();
    byte(0x8AU) = 0xF0U;
    byte(0x89U) = 8U;
    f_03A062();
}

// P1 0x039FDE..0x039FF1, state
void CampaignActor::f_039FDE() {
    f_03BB14();
    byte(0x8AU) = 0xC0U;
    byte(0x89U) = 0x20U;
    f_03A0B0();
}

// P1 0x039FF2..0x03A005, state
void CampaignActor::f_039FF2() {
    f_03BB14();
    byte(0x8AU) = 0xE0U;
    byte(0x89U) = 0x10U;
    f_03A0B0();
}

// P1 0x03A042..0x03A061, state
void CampaignActor::f_03A042() {
    release_palettes();
    byte(0x8AU) = 0xF0U;
    byte(0x89U) = 8U;
    byte(0x91U) &= 0xF7U;
    f_03BACE();
    f_03A082();
}

// P1 0x03A062..0x03A071, routine
void CampaignActor::f_03A062() {
    snap_to_floor();
    byte(0x91U) &= 0xF7U;
    f_03A07E();
}

// P1 0x03A07E..0x03A081, routine
void CampaignActor::f_03A07E() {
    f_03BABE();
    f_03A082();
}

// P1 0x03A082..0x03A0AF, routine
void CampaignActor::f_03A082() {
    lng(0x6CU, f_003400().a0);
    stop();
    collide_surface();
    if (f_003704()) {
        f_03A242();
        return;
    }
    if (!bit(0x91U, 4U)) {
        f_03A122();
        return;
    }
    f_03A276();
}

// P1 0x03A0B0..0x03A0B9, routine
void CampaignActor::f_03A0B0() {
    byte(0x91U) &= 0xF7U;
    f_03A0C0();
}

// P1 0x03A0C0..0x03A0E9, routine
void CampaignActor::f_03A0C0() {
    snap_to_floor();
    f_03BABE();
    lng(0x6CU, f_003400().a0);
    anim(0x3D426U, 0x100U);
    set(0x3A0EAU);
    f_03A0EA();
}

// P1 0x03A0EA..0x03A10F, state
void CampaignActor::f_03A0EA() {
    f_03BC3A();
    if (tick()) set(0x3A122U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03A110..0x03A121, state
void CampaignActor::f_03A110() {
    lng(0x50U, 0x3C326U);
    lng(0x6CU, f_0034B0().a0);
    f_03A122();
}

// P1 0x03A122..0x03A149, state
void CampaignActor::f_03A122() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    f_03C126();
    byte(0x91U) = u8(byte(0x91U) ^ 1U);
    anim(0x3C54EU, 0x100U);
    set(0x3A14AU);
    f_03A14A();
}

// P1 0x03A14A..0x03A241, state
void CampaignActor::f_03A14A() {
    f_03BC3A();
    tick();
    if (!bit(0x91U, 4U)) {
        if (f_03BFC0()) set(0x3A722U);
    } else {
        if (byte(0x8FU) != 0U) {
            byte(0x8FU) = u8(byte(0x8FU) - 1U);
            if (f_03BFC0()) set(0x3A722U);
        } else {
            const auto got = f_0032BC(lng(0x6CU));
            const u8 d0 = got.d0;
            const auto carry = got.carry;
            if (!carry) {
                lng(0x6CU, f_0034B0().a0);
            } else {
                if (f_0D4320(d0).d0 != 4U) {
                    const u16 d0_2 = f_03BCA6();
                    if (d0_2 != 1U) {
                        if (d0_2 == 2U) set(0x3A3AAU);
                    } else {
                        set(0x3A2FEU);
                    }
                }
                if (f_03BEAE()) set(0x3A276U);
                if (f_03C064()) set(0x3A594U);
                if (f_03BFC0()) set(0x3A722U);
                if (f_03BEF6()) set(0x3A44EU);
                if (f_03BF3C()) set(0x3A600U);
            }
        }
    }
    if (f_03BD10()) set(0x3A81EU);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03A242..0x03A257, state
void CampaignActor::f_03A242() {
    anim(0x3C54EU, 0x100U);
    set(0x3A258U);
    f_03A258();
}

// P1 0x03A258..0x03A275, state
void CampaignActor::f_03A258() {
    f_03BC3A();
    if (f_003704()) {
        tick();
        f_03B542();
        return;
    }
    set(0x3A122U);
    tick();
    f_03B542();
}

// P1 0x03A276..0x03A29B, state
void CampaignActor::f_03A276() {
    f_03C126();
    lng(0x60U, 0x40000U);
    f_03C140();
    anim(0x3C590U, 0x100U);
    set(0x3A29CU);
    f_03A29C();
}

// P1 0x03A29C..0x03A2FD, state
void CampaignActor::f_03A29C() {
    f_03BBEA();
    tick();
    if (f_03BC72()) set(0x3A6CAU);
    if (f_03BE5A()) set(0x3A6CAU);
    if (f_03BFC0()) set(0x3A6CAU);
    if (f_03BEF6()) set(0x3A6CAU);
    if (f_03BF3C()) set(0x3A6CAU);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03A2FE..0x03A32B, state
void CampaignActor::f_03A2FE() {
    f_03C126();
    if (f_03C0F2()) {
        f_03A3AA();
        return;
    }
    lng(0x60U, 0x10000U);
    f_03C140();
    anim(0x3C642U, 0x100U);
    set(0x3A32CU);
    f_03A32C();
}

// P1 0x03A32C..0x03A3A9, state
void CampaignActor::f_03A32C() {
    f_03BBEA();
    tick();
    if (f_03BC72()) {
        set(0x3A3AAU);
        if (f_03C012()) set(0x3A504U);
    }
    if (f_03BE5A()) set(0x3A122U);
    if (f_03BFC0()) set(0x3A722U);
    if (f_03BEF6()) set(0x3A44EU);
    if (f_03C0F2()) set(0x3A3AAU);
    if (f_03BF3C()) set(0x3A600U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03A3AA..0x03A3DD, state
void CampaignActor::f_03A3AA() {
    f_03C126();
    byte(0x91U) = u8(byte(0x91U) ^ 1U);
    if (f_03C0F2()) {
        f_03A2FE();
        return;
    }
    lng(0x60U, 0x10000U);
    f_03C140();
    anim(0x3C68EU, 0x100U);
    set(0x3A3DEU);
    f_03A3DE();
}

// P1 0x03A3DE..0x03A44D, state
void CampaignActor::f_03A3DE() {
    f_03BBEA();
    tick();
    if (f_03BC72()) set(0x3A2FEU);
    if (f_03BE5A()) set(0x3A122U);
    if (f_03BFC0()) set(0x3A722U);
    if (f_03BEF6()) set(0x3A44EU);
    if (f_03C0F2()) set(0x3A2FEU);
    if (f_03BF3C()) set(0x3A600U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03A44E..0x03A493, state
void CampaignActor::f_03A44E() {
    f_03C126();
    byte(0x91U) = u8(byte(0x91U) ^ 1U);
    if (f_03C0F2()) {
        f_03A122();
        return;
    }
    lng(0x6CU, f_003462(0U, 0U, 0x3C396U).a0);
    lng(0x60U, 0x10000U);
    f_03C140();
    lng(0x60U, 0U - lng(0x60U));
    anim(0x3C68EU, 0x100U);
    set(0x3A494U);
    f_03A494();
}

// P1 0x03A494..0x03A503, state
void CampaignActor::f_03A494() {
    f_03BBEA();
    tick();
    if (f_03BC72()) set(0x3A81EU);
    if (f_03BD10()) set(0x3A122U);
    if (f_03BFC0()) set(0x3A722U);
    if (!f_03BEF6()) set(0x3A122U);
    if (f_03C0F2()) set(0x3A122U);
    if (f_03BF3C()) set(0x3A600U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03A504..0x03A565, state
void CampaignActor::f_03A504() {
    lng(0x34U, 0x80000U);
    lng(0x74U, 0xFFFF3334U);
    if (bit(0x13U, 0U)) {
        lng(0x30U, 0x19999U);
    } else {
        lng(0x30U, 0xFFFE6667U);
    }
    if ((u8(rng()) & 1U) == 0U) word(0x30U, word(0x30U) + (sword(0x30U) >> 1));
    word(0x7CU, word(0x30U));
    anim(0x3C93EU, 0x100U);
    set(0x3A566U);
    f_03A566();
}

// P1 0x03A566..0x03A593, state
void CampaignActor::f_03A566() {
    lng(0x34U, lng(0x34U) + lng(0x74U));
    word(0x30U, word(0x7CU));
    collide_surface();
    tick();
    if (!bit(0x13U, 6U)) {
        f_03B542();
        return;
    }
    set(0x3A7DCU);
    f_03B542();
}

// P1 0x03A594..0x03A5D7, state
void CampaignActor::f_03A594() {
    lng(0x34U, 0x66666U);
    lng(0x74U, 0xFFFEB852U);
    if (bit(0x13U, 0U)) {
        lng(0x30U, 0xFFFB3334U);
    } else {
        lng(0x30U, 0x4CCCCU);
    }
    anim(0x3C93EU, 0x100U);
    set(0x3A5D8U);
    f_03A5D8();
}

// P1 0x03A5D8..0x03A5FF, state
void CampaignActor::f_03A5D8() {
    collide_surface();
    lng(0x34U, lng(0x34U) + lng(0x74U));
    tick();
    if (!bit(0x13U, 6U)) {
        f_03B542();
        return;
    }
    set(0x3A7DCU);
    f_03B542();
}

// P1 0x03A600..0x03A645, state
void CampaignActor::f_03A600() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    f_03C126();
    byte(0x91U) = u8(byte(0x91U) ^ 1U);
    if (f_03C0F2()) {
        f_03A722();
        return;
    }
    if (f_03BFD4()) {
        f_03A66C();
        return;
    }
    lng(0x6CU, f_003462(0U, 0U, 0x3C396U).a0);
    anim(0x3C99CU, 0x100U);
    set(0x3A646U);
    f_03A646();
}

// P1 0x03A646..0x03A66B, state
void CampaignActor::f_03A646() {
    f_03BC3A();
    if (tick()) set(0x3A66CU);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03A66C..0x03A691, state
void CampaignActor::f_03A66C() {
    f_03C126();
    lng(0x60U, 0x40000U);
    f_03C140();
    anim(0x3C590U, 0x100U);
    set(0x3A692U);
    f_03A692();
}

// P1 0x03A692..0x03A6C9, state
void CampaignActor::f_03A692() {
    f_03BBEA();
    tick();
    if (!f_03BF7A()) set(0x3A6CAU);
    if (f_03C0F2()) set(0x3A6CAU);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03A6CA..0x03A6FB, state
void CampaignActor::f_03A6CA() {
    if (!f_0032BC(lng(0x6CU)).carry) {
        f_03A110();
        return;
    }
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    byte(0x8EU) = 0U;
    anim(0x3C60EU, 0x100U);
    set(0x3A6FCU);
    f_03A6FC();
}

// P1 0x03A6FC..0x03A721, state
void CampaignActor::f_03A6FC() {
    f_03BC3A();
    if (tick()) set(0x3A122U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03A722..0x03A76F, state
void CampaignActor::f_03A722() {
    byte(0x8BU) = u8(byte(0x8BU) + 1U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (r16((!carry ? a0 : a) + 0x40U) >= word(0x40U)) {
        anim(0x3CA3AU, 0x100U);
        set(0x3A770U);
        f_03A770();
        return;
    }
    anim(0x3C99CU, 0x100U);
    set(0x3A770U);
    f_03A770();
}

// P1 0x03A770..0x03A795, state
void CampaignActor::f_03A770() {
    f_03BC3A();
    if (tick()) set(0x3A122U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03A796..0x03A7BD, state
void CampaignActor::f_03A796() {
    lng(0x50U, 0x3C326U);
    lng(0x30U, u32(s32(lng(0x30U)) >> 1));
    anim(0x3C93EU, 0x100U);
    set(0x3A7BEU);
    f_03A7BE();
}

// P1 0x03A7BE..0x03A7DB, state
void CampaignActor::f_03A7BE() {
    fall_surface();
    tick();
    if (f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A7DCU);
    f_03B542();
}

// P1 0x03A7DC..0x03A7F7, state
void CampaignActor::f_03A7DC() {
    stop();
    anim(0x3C97CU, 0x100U);
    set(0x3A7F8U);
    f_03A7F8();
}

// P1 0x03A7F8..0x03A81D, state
void CampaignActor::f_03A7F8() {
    f_03BC3A();
    if (tick()) set(0x3A122U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03A81E..0x03A8E1, state
void CampaignActor::f_03A81E() {
    if (bit(0x91U, 3U)) {
        const auto carry = f_003238(lng(0x6CU));
        if (carry && r16(lng(0x6CU) + 0x40U) == word(0x40U)) {
            lng(0x50U, 0x3C34AU);
            anim(0x3C842U, 0x100U);
            set(0x3ABACU);
            f_03ABAC();
            return;
        }
    }
    byte(0x8BU) = 0U;
    lng(0x30U, 0U);
    const auto d0 = u8(f_003594(lng(0x6CU)));
    byte(0x88U) = u8(d0 + byte(0x89U));
    const auto a0 = lng(0x6CU);
    u8 d1{};
    if (f_03C18A(a0)) {
        d1 = byte(0x8AU);
    } else {
        byte(0x88U) = u8(sword(0x3CU) > s16(r16(a0 + 0x3CU)) ? 0x80U : 0U);
        d1 = u8(0x80U);
    }
    const auto v = u8(u32(byte(0x88U) & d1) >> 4);
    byte(0x88U) = v;
    byte(0x87U) = v;
    if (s8(v) > 8) {
        byte(0x91U) |= 2U;
        anim(0x3CAF8U, 0x100U);
        set(0x3A8E2U);
        f_03A8E2();
        return;
    }
    byte(0x91U) &= 0xFDU;
    anim(0x3CAD8U, 0x100U);
    set(0x3A8E2U);
    f_03A8E2();
}

// P1 0x03A8E2..0x03A907, state
void CampaignActor::f_03A8E2() {
    f_03BC3A();
    if (tick()) set(0x3A908U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03A908..0x03A981, state
void CampaignActor::f_03A908() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    if (bit(0x91U, 1U)) {
        anim(0x3CBECU, 0x100U);
        byte(0x88U) = u8(byte(0x88U) - 9U);
        if (bit(0x13U, 0U)) byte(0x88U) = u8(6U - byte(0x88U));
    } else {
        anim(0x3CB58U, 0x100U);
        if (!bit(0x13U, 0U)) byte(0x88U) = u8(8U - byte(0x88U));
    }
    byte(0x88U) = u8(byte(0x88U) + byte(0x88U));
    byte(0x86U) = 0U;
    set(0x3A982U);
    f_03A982();
}

// P1 0x03A982..0x03A9B7, state
void CampaignActor::f_03A982() {
    f_03BC3A();
    tick();
    if ((byte(0x88U) & 0x1FU) == byte(0x86U)) set(0x3A9B8U);
    byte(0x86U) = u8(byte(0x86U) + 1U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03A9B8..0x03A9D3, state
void CampaignActor::f_03A9B8() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    byte(0x86U) = u8(byte(0x86U) - 1U);
    byte(0x81U) = u8(difficulty(0xF6F44U));
    f_03A9D4();
}

// P1 0x03A9D4..0x03AA2F, state
void CampaignActor::f_03A9D4() {
    const auto v = u16(byte(0x87U) & 0xFU);
    if (bit(0x13U, 0U)) {
        const auto v_2 = u16(v + v);
        anim(r32(s16(v_2 + v_2) + 0x3C406U), 0x100U);
    } else {
        const auto v_3 = u16(v + v);
        anim(r32(s16(v_3 + v_3) + 0x3C3C6U), 0x100U);
    }
    f_03C20E();
    word(0x7AU, u16(difficulty(0xF6F02U)));
    set(0x3AA30U);
    f_03AA30();
}

// P1 0x03AA30..0x03AA7D, state
void CampaignActor::f_03AA30() {
    f_03BC3A();
    const auto carry = tick();
    if ((carry || s8(byte(0x81U)) > 1) && sword(0x7AU) <= 0) {
        set(0x3A9D4U);
        byte(0x81U) = u8(byte(0x81U) - 1U);
        if (s8(byte(0x81U)) <= 0) set(0x3AA7EU);
    }
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03AA7E..0x03AADF, state
void CampaignActor::f_03AA7E() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    bool minus{};
    bool over{};
    u8 d0{};
    if (bit(0x91U, 1U)) {
        anim(0x3CBECU, 0x100U);
        const auto v = byte(0x86U);
        minus = s8(v - 6U) < 0;
        over = overflows_sub<8>(v, 6U);
        d0 = u8(0xCU);
    } else {
        anim(0x3CB58U, 0x100U);
        const auto v_2 = byte(0x86U);
        minus = s8(v_2 - 8U) < 0;
        over = overflows_sub<8>(v_2, 8U);
        d0 = u8(0x10U);
    }
    if (minus != over) {
        set(0x3AAE0U);
        f_03AAE0();
        return;
    }
    byte(0x86U) = u8(d0 - byte(0x86U));
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    set(0x3AAE0U);
    f_03AAE0();
}

// P1 0x03AAE0..0x03AB1B, state
void CampaignActor::f_03AAE0() {
    f_03BC3A();
    tick();
    if (byte(0x86U) == 0U) set(0x3AB1CU);
    if ((r16(0x10000EU) & 1U) == 0U) byte(0x86U) = u8(byte(0x86U) - 1U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03AB1C..0x03AB67, state
void CampaignActor::f_03AB1C() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    word(0x7AU, u16(difficulty(0xF6EC0U)));
    if (bit(0x91U, 1U)) {
        anim(0x3CB38U, 0x100U);
        set(0x3AB68U);
        f_03AB68();
        return;
    }
    anim(0x3CB18U, 0x100U);
    set(0x3AB68U);
    f_03AB68();
}

// P1 0x03AB68..0x03AB8D, state
void CampaignActor::f_03AB68() {
    f_03BC3A();
    if (tick()) set(0x3A110U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3A796U);
    f_03B542();
}

// P1 0x03ABAC..0x03ABD1, state
void CampaignActor::f_03ABAC() {
    f_03BC3A();
    if (tick()) set(0x3ABD2U);
    if (!f_03BC4A()) {
        f_03B5DA();
        return;
    }
    set(0x3A796U);
    f_03B5DA();
}

// P1 0x03ABD2..0x03ABE9, state
void CampaignActor::f_03ABD2() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    byte(0x81U) = u8(difficulty(0xF6F44U));
    f_03ABEA();
}

// P1 0x03ABEA..0x03AC17, state
void CampaignActor::f_03ABEA() {
    word(0x7AU, u16(difficulty(0xF6F02U)));
    lng(0x50U, 0x3C356U);
    anim(0x3C8A8U, 0x100U);
    set(0x3AC18U);
    f_03AC18();
}

// P1 0x03AC18..0x03AC6F, state
void CampaignActor::f_03AC18() {
    f_03BC3A();
    const auto carry = tick();
    if (carry && sword(0x7AU) <= 0) {
        byte(0x81U) = u8(byte(0x81U) - 1U);
        if (s8(byte(0x81U)) > 0) {
            set(0x3ABEAU);
        } else {
            set(0x3AC70U);
            word(0x7AU, u16(difficulty(0xF6EC0U)));
        }
    }
    if (!f_03BC4A()) {
        f_03B5DA();
        return;
    }
    set(0x3A796U);
    f_03B5DA();
}

// P1 0x03AC70..0x03AC8D, state
void CampaignActor::f_03AC70() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    anim(0x3C8CEU, 0x100U);
    set(0x3AC8EU);
    f_03AC8E();
}

// P1 0x03AC8E..0x03ACB3, state
void CampaignActor::f_03AC8E() {
    f_03BC3A();
    if (tick()) set(0x3A110U);
    if (!f_03BC4A()) {
        f_03B5DA();
        return;
    }
    set(0x3A796U);
    f_03B5DA();
}

// P1 0x03ACB4..0x03ACC1, state
void CampaignActor::f_03ACB4() {
    f_03BB6A();
    byte(0x91U) |= 4U;
    f_03ACC6();
}

// P1 0x03ACC6..0x03AD07, routine
void CampaignActor::f_03ACC6() {
    snap_to_floor();
    f_03BABE();
    if (word(0x7EU) == 0U) {
        if (bit(0x91U, 2U)) {
            f_03AE94();
            return;
        }
        f_03B024();
        return;
    }
    if (byte(0x80U) != 0U) word(0x7AU, byte(0x80U));
    stand();
    if (!f_03BC4A()) {
        f_03AD90();
        return;
    }
    f_03AD08();
}

// P1 0x03AD08..0x03AD2F, state
void CampaignActor::f_03AD08() {
    lng(0x30U, u32(s32(lng(0x30U)) >> 1));
    lng(0x50U, 0x3C326U);
    anim(0x3C93EU, 0x100U);
    set(0x3AD30U);
    f_03AD30();
}

// P1 0x03AD30..0x03AD4D, state
void CampaignActor::f_03AD30() {
    fall_surface();
    tick();
    if (f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3AD4EU);
    f_03B542();
}

// P1 0x03AD4E..0x03AD69, state
void CampaignActor::f_03AD4E() {
    stop();
    anim(0x3C97CU, 0x100U);
    set(0x3AD6AU);
    f_03AD6A();
}

// P1 0x03AD6A..0x03AD8F, state
void CampaignActor::f_03AD6A() {
    f_03BC3A();
    if (tick()) set(0x3AD90U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3AD08U);
    f_03B542();
}

// P1 0x03AD90..0x03ADBD, state
void CampaignActor::f_03AD90() {
    f_03C126();
    lng(0x60U, 0x40000U);
    f_03C140();
    lng(0x50U, 0x3C326U);
    anim(0x3C590U, 0x100U);
    set(0x3ADBEU);
    f_03ADBE();
}

// P1 0x03ADBE..0x03AE1D, state
void CampaignActor::f_03ADBE() {
    f_03BBEA();
    tick();
    const u16 d0 = f_003084(word(0x7EU), 0U).d0;
    if (bit(0x13U, 0U)) {
        if (s16(d0) <= sword(0x3CU)) set(0x3AE1EU);
    } else {
        if (s16(d0) >= sword(0x3CU)) set(0x3AE1EU);
    }
    if (f_03BC72()) set(0x3AE1EU);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3AD08U);
    f_03B542();
}

// P1 0x03AE1E..0x03AE55, state
void CampaignActor::f_03AE1E() {
    if (!bit(0x91U, 2U)) {
        lng(0x30U, 0U);
        lng(0x34U, 0U);
        anim(0x3C6DAU, 0x100U);
        set(0x3AFFEU);
        f_03AFFE();
        return;
    }
    lng(0x34U, 0xCCCCCU);
    lng(0x74U, 0xFFFAE148U);
    lng(0x30U, 0xFFF9999AU);
    anim(0x3C842U, 0x100U);
    set(0x3AE56U);
    f_03AE56();
}

// P1 0x03AE56..0x03AE93, state
void CampaignActor::f_03AE56() {
    collide_surface();
    if (bit(0x13U, 6U)) {
        stop();
    } else {
        lng(0x34U, lng(0x34U) + lng(0x74U));
    }
    const auto carry = tick();
    if (!carry || word(0x30U) != 0U) {
        f_03B542();
        return;
    }
    set(0x3AE94U);
    f_03B542();
}

// P1 0x03AE94..0x03AEB9, state
void CampaignActor::f_03AE94() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x50U, 0x3C34AU);
    anim(0x3C89CU, 0x100U);
    set(0x3AEBAU);
    f_03AEBA();
}

// P1 0x03AEBA..0x03AEF1, state
void CampaignActor::f_03AEBA() {
    f_03BC3A();
    tick();
    if (f_03C084()) set(0x3AF90U);
    if (f_03BD62()) set(0x3AEF2U);
    if (!f_03BC4A()) {
        f_03B5DA();
        return;
    }
    set(0x3AD08U);
    f_03B5DA();
}

// P1 0x03AEF2..0x03AF09, state
void CampaignActor::f_03AEF2() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    byte(0x81U) = u8(difficulty(0xF6F44U));
    f_03AF0A();
}

// P1 0x03AF0A..0x03AF37, state
void CampaignActor::f_03AF0A() {
    word(0x7AU, u16(difficulty(0xF6F02U)));
    lng(0x50U, 0x3C356U);
    anim(0x3C8A8U, 0x100U);
    set(0x3AF38U);
    f_03AF38();
}

// P1 0x03AF38..0x03AF8F, state
void CampaignActor::f_03AF38() {
    f_03BC3A();
    const auto carry = tick();
    if (carry && sword(0x7AU) <= 0) {
        byte(0x81U) = u8(byte(0x81U) - 1U);
        if (s8(byte(0x81U)) > 0) {
            set(0x3AF0AU);
        } else {
            set(0x3AE94U);
            word(0x7AU, u16(difficulty(0xF6EC0U)));
        }
    }
    if (!f_03BC4A()) {
        f_03B5DA();
        return;
    }
    set(0x3AD08U);
    f_03B5DA();
}

// P1 0x03AF90..0x03AFB5, state
void CampaignActor::f_03AF90() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x50U, 0x3C326U);
    anim(0x3C8CEU, 0x100U);
    set(0x3AFB6U);
    f_03AFB6();
}

// P1 0x03AFB6..0x03AFDF, state
void CampaignActor::f_03AFB6() {
    f_03BC3A();
    if (tick()) {
        set(0x3B1C0U);
        f_03B5DA();
        return;
    }
    if (!f_03BC4A()) {
        f_03B5DA();
        return;
    }
    set(0x3AD08U);
    f_03B5DA();
}

// P1 0x03AFFE..0x03B023, state
void CampaignActor::f_03AFFE() {
    f_03BC3A();
    if (tick()) set(0x3B024U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3AD08U);
    f_03B542();
}

// P1 0x03B024..0x03B049, state
void CampaignActor::f_03B024() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x50U, 0x3C33EU);
    anim(0x3C722U, 0x100U);
    set(0x3B04AU);
    f_03B04A();
}

// P1 0x03B04A..0x03B081, state
void CampaignActor::f_03B04A() {
    f_03BC3A();
    tick();
    if (f_03C084()) set(0x3B170U);
    if (f_03BD78()) set(0x3B082U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3AD08U);
    f_03B542();
}

// P1 0x03B082..0x03B0B5, state
void CampaignActor::f_03B082() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x50U, 0x3C326U);
    byte(0x81U) = u8(difficulty(0xF6F44U));
    anim(0x3C7A2U, 0x100U);
    set(0x3B0CCU);
    f_03B0CC();
}

// P1 0x03B0B6..0x03B0CB, state
void CampaignActor::f_03B0B6() {
    anim(0x3C7FCU, 0x100U);
    set(0x3B0CCU);
    f_03B0CC();
}

// P1 0x03B0CC..0x03B123, state
void CampaignActor::f_03B0CC() {
    f_03BC3A();
    const auto carry = tick();
    if (carry && sword(0x7AU) <= 0) {
        byte(0x81U) = u8(byte(0x81U) - 1U);
        if (s8(byte(0x81U)) > 0) {
            set(0x3B0B6U);
        } else {
            set(0x3B124U);
            word(0x7AU, u16(difficulty(0xF6EC0U)));
        }
    }
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3AD08U);
    f_03B542();
}

// P1 0x03B124..0x03B149, state
void CampaignActor::f_03B124() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x50U, 0x3C33EU);
    anim(0x3C81EU, 0x100U);
    set(0x3B14AU);
    f_03B14A();
}

// P1 0x03B14A..0x03B16F, state
void CampaignActor::f_03B14A() {
    f_03BC3A();
    if (tick()) set(0x3B024U);
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3AD08U);
    f_03B542();
}

// P1 0x03B170..0x03B195, state
void CampaignActor::f_03B170() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x50U, 0x3C326U);
    anim(0x3C764U, 0x100U);
    set(0x3B196U);
    f_03B196();
}

// P1 0x03B196..0x03B1BF, state
void CampaignActor::f_03B196() {
    f_03BC3A();
    if (tick()) {
        set(0x3B1C0U);
        f_03B542();
        return;
    }
    if (!f_03BC4A()) {
        f_03B542();
        return;
    }
    set(0x3AD08U);
    f_03B542();
}

// P1 0x03B1C0..0x03B1F1, state
void CampaignActor::f_03B1C0() {
    lng(0x50U, 0x3C326U);
    const auto got = spawn(0x3B730U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        set(0x3B1F2U);
        f_03B1F2();
        return;
    }
    inherit(a0, 0U, 0x18U);
    set(0x3B1F2U);
    f_03B1F2();
}

// P1 0x03B1F2..0x03B1F7, state
void CampaignActor::f_03B1F2() {
    f_08E226();
}

// P1 0x03B3A4..0x03B3B1, state
void CampaignActor::f_03B3A4() {
    f_03BB8C();
    byte(0x13U) &= 0xDFU;
    f_03B3BC();
}

// P1 0x03B3B2..0x03B3BB, state
void CampaignActor::f_03B3B2() {
    f_03BB8C();
    byte(0x13U) |= 0x20U;
    f_03B3BC();
}

// P1 0x03B3BC..0x03B439, routine
void CampaignActor::f_03B3BC() {
    word(0x4EU, 1U);
    lng(0x50U, 0x3C332U);
    palette(0x238U, 0U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    const auto d0 = u16(difficulty(0xF7090U));
    const u32 d0_2 = 0U - (u32(s16(d0)) << 8);
    lng(0x34U, d0_2);
    lng(0x60U, d0_2);
    lng(0x6CU, f_003400().a0);
    byte(0x86U) = 0U;
    byte(0x89U) = 8U;
    byte(0x8AU) = 0xF0U;
    const auto got = spawn(0x3B7AAU, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        f_03B43A();
        return;
    }
    inherit(a0, 0U, 0U);
    f_03B43A();
}

// P1 0x03B43A..0x03B465, state
void CampaignActor::f_03B43A() {
    word(0x7AU, u16(difficulty(0xF704EU)));
    byte(0x84U) = 0U;
    anim(0x3CDC0U, 0x100U);
    set(0x3B466U);
    f_03B466();
}

// P1 0x03B466..0x03B4A3, state
void CampaignActor::f_03B466() {
    if (f_03BBA2()) set(0x3B4F6U);
    tick();
    word(0x7AU, word(0x7AU) - 1U);
    if (sword(0x7AU) < 0) word(0x7AU, 0U);
    if (!f_03BD8E()) {
        f_03B654();
        return;
    }
    byte(0x84U) = 1U;
    set(0x3B4A4U);
    f_03B654();
}

// P1 0x03B4A4..0x03B4D3, state
void CampaignActor::f_03B4A4() {
    byte(0x84U) = 1U;
    f_03C1E6();
    const auto v = u16((byte(0x86U) >> 1) & 0xFU);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x3C446U), 0x100U);
    set(0x3B4D4U);
    f_03B4D4();
}

// P1 0x03B4D4..0x03B4F5, state
void CampaignActor::f_03B4D4() {
    if (f_03BBA2()) set(0x3B4F6U);
    if (!tick()) {
        f_03B654();
        return;
    }
    set(0x3B43AU);
    f_03B654();
}

// P1 0x03B4F6..0x03B527, state
void CampaignActor::f_03B4F6() {
    if (s8(byte(0x86U)) > 8) byte(0x13U) |= 1U;
    stop();
    byte(0x84U) = 3U;
    anim(0x3CF1AU, 0x100U);
    set(0x3B528U);
    f_03B528();
}

// P1 0x03B528..0x03B541, state
void CampaignActor::f_03B528() {
    collide_surface();
    if (!tick()) {
        f_03B654();
        return;
    }
    set(0x3A042U);
    f_03B654();
}

// P1 0x03B542..0x03B5A5, routine
void CampaignActor::f_03B542() {
    f_03C0D8();
    const auto v = word(0x7AU);
    word(0x7AU, v - 1U);
    if (s16(v - 1U) < 0) word(0x7AU, 0U);
    if (bit(0x14U, 0U)) byte(0x8FU) = 0x1EU;
    if (f_03C1AE()) set(0x3B1C0U);
    hurt();
    if (!bit(0x14U, 7U)) {
        byte(0x58U) = 0U;
    } else {
        set(0x3B5A6U);
    }
    if (!offscreen(0x3C3A6U)) return;
    set(0x3B708U);
}

// P1 0x03B5A6..0x03B5CF, state
void CampaignActor::f_03B5A6() {
    const auto got = spawn(0x3B730U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        set(0x3B5D0U);
        f_03B5D0();
        return;
    }
    inherit(a0, 0U, 0x18U);
    set(0x3B5D0U);
    f_03B5D0();
}

// P1 0x03B5D0..0x03B5D9, state
void CampaignActor::f_03B5D0() {
    react();
    if (gone) return;
    run_state();
}

// P1 0x03B5DA..0x03B61F, routine
void CampaignActor::f_03B5DA() {
    f_03C0D8();
    const auto v = word(0x7AU);
    word(0x7AU, v - 1U);
    if (s16(v - 1U) < 0) word(0x7AU, 0U);
    hurt();
    if (!bit(0x14U, 7U)) {
        byte(0x58U) = 0U;
    } else {
        set(0x3B620U);
    }
    if (!offscreen(0x3C3A6U)) return;
    set(0x3B708U);
}

// P1 0x03B620..0x03B649, state
void CampaignActor::f_03B620() {
    const auto got = spawn(0x3B730U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        set(0x3B64AU);
        f_03B64A();
        return;
    }
    inherit(a0, 0U, 0x10U);
    set(0x3B64AU);
    f_03B64A();
}

// P1 0x03B64A..0x03B653, state
void CampaignActor::f_03B64A() {
    react(true);
    if (gone) return;
    run_state();
}

// P1 0x03B654..0x03B6BF, routine
void CampaignActor::f_03B654() {
    f_03C0D8();
    hurt();
    if (bit(0x14U, 7U)) {
        byte(0x84U) = 2U;
        set(0x3B6C0U);
        return;
    }
    byte(0x58U) = 0U;
    if (sword(0x3CU) <= -0x20) set(0x3B708U);
    if (sword(0x3CU) >= 0x160) set(0x3B708U);
    if (sword(0x40U) <= 0xD0) set(0x3B708U);
    if (!offscreen(0x3C3AEU)) return;
    set(0x3B708U);
}

// P1 0x03B6C0..0x03B6FD, state
void CampaignActor::f_03B6C0() {
    const auto got = spawn(0x3B730U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0x18U);
    w32(a0 + 0x30U, s8(byte(0x59U)) < 0 ? 0x8000U : 0xFFFF8000U);
    set(0x3B6FEU);
    f_03B6FE();
}

// P1 0x03B6FE..0x03B707, state
void CampaignActor::f_03B6FE() {
    react();
    if (gone) return;
    run_state();
}

// P1 0x03B708..0x03B70D, state
void CampaignActor::f_03B708() {
    leave();
}

// P1 0x03B710..0x03B715, state
void CampaignActor::f_03B710() {
    leave_with_children();
}

// P1 0x03B718..0x03B72F, state
void CampaignActor::f_03B718() {
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    release_palettes();
    f_00507E();
}

// P1 0x03B730..0x03B76B, state
void CampaignActor::f_03B730() {
    lng(0x34U, 0x4CCCCU);
    lng(0x74U, 0xFFFF851FU);
    lng(0x30U, 0xFFFF3334U);
    palette(0x238U, 0U);
    anim(0x3D552U, 0x100U);
    set(0x3B76CU);
    f_03B76C();
}

// P1 0x03B76C..0x03B7A9, state
void CampaignActor::f_03B76C() {
    collide_surface();
    if (bit(0x13U, 6U)) {
        set(0x3B710U);
    } else {
        lng(0x34U, lng(0x34U) + lng(0x74U));
    }
    tick();
    if (!offscreen(0x3C3B6U, false)) return;
    set(0x3B710U);
}

// P1 0x03B7AA..0x03B7CF, state
void CampaignActor::f_03B7AA() {
    palette(0x38DU, 0U);
    lng(0x50U, 0x3C362U);
    word(0x4EU, 0x14U);
    f_003076(u16(0U), u16(0U));
    f_03B7D0();
}

// P1 0x03B7D0..0x03B7E5, state
void CampaignActor::f_03B7D0() {
    anim(0x3CF62U, 0x100U);
    set(0x3B7E6U);
    f_03B7E6();
}

// P1 0x03B7E6..0x03B827, state
void CampaignActor::f_03B7E6() {
    if (!f_0022C2().carry) {
        f_03B710();
        return;
    }
    refresh();
    const auto a0 = lng(0xCU);
    word(0x1EU, r16(a0 + 0x1EU) - 1U);
    if (r8(a0 + 0x84U) == 1U) set(0x3B828U);
    byte(0x86U) = r8(a0 + 0x86U);
    word(0x1EU, word(0x1EU) - 1U);
    tick();
    f_03B8E0();
}

// P1 0x03B828..0x03B851, state
void CampaignActor::f_03B828() {
    const auto v = u16((r8(lng(0xCU) + 0x86U) >> 1) & 0xFU);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x3C46AU), 0x100U);
    set(0x3B852U);
    f_03B852();
}

// P1 0x03B852..0x03B889, state
void CampaignActor::f_03B852() {
    if (!f_0022C2().carry) {
        f_03B710();
        return;
    }
    refresh();
    const auto a0 = lng(0xCU);
    word(0x1EU, r16(a0 + 0x1EU) - 1U);
    if (r8(a0 + 0x84U) != 0U) {
        tick();
        f_03B8E0();
        return;
    }
    set(0x3B7D0U);
    tick();
    f_03B8E0();
}

// P1 0x03B88A..0x03B89D, state
void CampaignActor::f_03B88A() {
    anim(0x3D332U, 0x100U);
    byte(0x14U) |= 8U;
    f_00305A();
    lng(0x50U, 0U);
    set(0x3B8C8U);
    f_03B8C8();
}

// P1 0x03B89E..0x03B8C7, state
void CampaignActor::f_03B89E() {
    anim(0x3D3DEU, 0x100U);
    byte(0x14U) |= 8U;
    f_00305A();
    lng(0x50U, 0U);
    set(0x3B8C8U);
    f_03B8C8();
}

// P1 0x03B8C8..0x03B8DF, state
void CampaignActor::f_03B8C8() {
    refresh();
    if (!tick()) return;
    set(0x3B710U);
}

// P1 0x03B8E0..0x03B943, routine
void CampaignActor::f_03B8E0() {
    const auto a0 = lng(0xCU);
    if (r8(a0 + 0x84U) == 3U) {
        set(0x3B88AU);
        return;
    }
    if (r8(a0 + 0x84U) == 2U) {
        set(0x3B89EU);
        return;
    }
    hurt();
    if (bit(0x14U, 7U)) {
        w8(a0 + 0x58U, byte(0x58U));
        w8(lng(0xCU) + 0x14U, r8(lng(0xCU) + 0x14U) | 0x80U);
        set(0x3B89EU);
    }
    byte(0x58U) = 0U;
    if (f_0022C2().carry) return;
    set(0x3B710U);
}

// P1 0x03B944..0x03B973, state
void CampaignActor::f_03B944() {
    palette(0x204U, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    anim(0x3D4B0U, 0x100U);
    set(0x3B974U);
    f_03B974();
}

// P1 0x03B974..0x03B99F, state
void CampaignActor::f_03B974() {
    refresh();
    if (tick()) set(0x3B710U);
    if (!offscreen(0x3C3B6U, false)) return;
    set(0x3B710U);
}

// P1 0x03B9A0..0x03B9C7, state
void CampaignActor::f_03B9A0() {
    const auto d0 = u16(difficulty(0xF6F56U));
    const u32 d0_2 = u32(s16(d0)) << 8;
    lng(0x30U, bit(0x13U, 0U) ? d0_2 : 0U - d0_2);
    word(0x34U, 0U);
    f_03B9FE();
}

// P1 0x03B9C8..0x03B9FD, state
void CampaignActor::f_03B9C8() {
    const auto d0 = u16(difficulty(0xF6F56U));
    const auto v = u16((byte(0x87U) & 0xFU) << 5);
    const auto v_2 = r16(s16(v) + 0x2E0086U);
    lng(0x30U, u32(s16(r16(s16(v) + 0x2E0106U)) * s16(d0)));
    lng(0x34U, u32(s16(v_2) * s16(d0)));
    f_03B9FE();
}

// P1 0x03B9FE..0x03BA43, routine
void CampaignActor::f_03B9FE() {
    word(0x78U, 0x96U);
    palette(0x37BU, 0U);
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    byte(0x13U) |= 0x20U;
    sound(0x1064U);
    anim(0x3D482U, 0x100U);
    set(0x3BA44U);
    f_03BA44();
}

// P1 0x03BA44..0x03BA73, state
void CampaignActor::f_03BA44() {
    collide_surface();
    const auto d2 = u32(was_x);
    const auto d3 = u32(was_y);
    if (byte(0x90U) == 0U) byte(0x90U) = u8(f_076E24(d2, d3) ? 0xFFU : 0U);
    if (bit(0x13U, 7U)) {
        if (byte(0x90U) == 0U) {
            f_03B718();
            return;
        }
        leave();
        return;
    }
    tick();
    word(0x78U, word(0x78U) - 1U);
    if (sword(0x78U) <= 0) set(0x3B718U);
    if (u16(u32(strike(0x3C36EU).hit_class)) != 0U) set(0x3B718U);
    if (!offscreen(0x3C3B6U, false)) return;
    set(0x3B710U);
}

// P1 0x03BABE..0x03BACD, routine
void CampaignActor::f_03BABE() {
    if (sword(0x3CU) > 0xA0) {
        f_03BACE();
        return;
    }
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    f_03BACE();
}

// P1 0x03BACE..0x03BB13, routine
void CampaignActor::f_03BACE() {
    stop();
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    palette(0x238U, 0U);
    word(0x4EU, 1U);
    lng(0x50U, 0x3C326U);
    word(0x7AU, u16(difficulty(0xF6EC0U)));
    water_wake(2U);
}

// P1 0x03BB14..0x03BB2B, routine
void CampaignActor::f_03BB14() {
    if (bit(0x91U, 7U)) {
        f_03BB68();
        return;
    }
    if (word(0x6CU) == 0U) {
        f_03BB2C();
        return;
    }
    byte(0x91U) |= 0x10U;
    f_03BB2C();
}

// P1 0x03BB2C..0x03BB41, routine
void CampaignActor::f_03BB2C() {
    byte(0x91U) |= 0x80U;
    const auto v = u8(word(0x70U));
    byte(0x83U) = u8(word(0x6EU));
    byte(0x82U) = v;
    f_03BB42();
}

// P1 0x03BB42..0x03BB67, routine
void CampaignActor::f_03BB42() {
    word(0x6CU, 0U);
    word(0x6EU, 0U);
    word(0x70U, 0U);
    word(0x72U, 0U);
    word(0x74U, 0U);
    word(0x76U, 0U);
    lng(0x6CU, f_003400().a0);
}

// P1 0x03BB68..0x03BB69, routine
void CampaignActor::f_03BB68() {
    f_03BB42();
}

// P1 0x03BB6A..0x03BB81, routine
void CampaignActor::f_03BB6A() {
    if (bit(0x91U, 7U)) {
        f_03BB68();
        return;
    }
    word(0x7EU, word(0x6CU));
    byte(0x80U) = u8(word(0x72U));
    f_03BB2C();
}

// P1 0x03BB8C..0x03BBA1, routine
void CampaignActor::f_03BB8C() {
    if (bit(0x91U, 7U)) {
        f_03BB68();
        return;
    }
    byte(0x7CU) = u8(sword(0x74U) >> 4);
    f_03BB14();
}

// P1 0x03BBA2..0x03BBE9, routine
bool CampaignActor::f_03BBA2() {
    byte(0x85U) = u8(byte(0x85U) - 2U);
    const auto v = u16(byte(0x85U));
    const auto d1 = u32(0xB0 * s16(r16(s16(v + v) + 0x2E0106U)));
    lng(0x30U, (d1 & 0xFFFF0000U) | u16(d1 + word(0x7CU)));
    lng(0x34U, lng(0x60U));
    collide_surface();
    return !bit(0x13U, 6U) ? false : true;
}

// P1 0x03BBEA..0x03BC0F, routine
void CampaignActor::f_03BBEA() {
    stand();
    if (!bit(0x13U, 6U)) {
        f_03BC10();
        return;
    }
    slide_surface();
    if (lng(0x30U) != 0U) return;
    byte(0x14U) |= 1U;
}

// P1 0x03BC10..0x03BC39, routine
void CampaignActor::f_03BC10() {
    if (sword(0x34U) >= 0) lng(0x34U, 0xFFFF0000U);
    fall_surface();
    if (!bit(0x13U, 6U)) return;
    lng(0x30U, 0U);
    lng(0x34U, 0U);
}

// P1 0x03BC3A..0x03BC49, routine
void CampaignActor::f_03BC3A() {
    stand();
    if (bit(0x13U, 6U)) return;
    f_03BC10();
}

// P1 0x03BC4A..0x03BC71, routine
bool CampaignActor::f_03BC4A() {
    if (bit(0x13U, 6U)) {
        byte(0x8DU) = 0U;
        return false;
    }
    byte(0x8DU) = u8(byte(0x8DU) + 1U);
    if (s8(byte(0x8DU)) < 6) return false;
    return true;
}

// P1 0x03BC72..0x03BCA5, routine
bool CampaignActor::f_03BC72() {
    if (!bit(0x14U, 0U)) {
        byte(0x8EU) = 0U;
        return false;
    }
    byte(0x8FU) = 0x1EU;
    byte(0x8EU) = u8(byte(0x8EU) + 1U);
    if (s8(byte(0x8EU)) < 0xF) return false;
    byte(0x8EU) = 0xFU;
    return true;
}

// P1 0x03BCA6..0x03BCE9, routine
u16 CampaignActor::f_03BCA6() {
    if (f_03BE5A()) return u16(0U);
    if (byte(0x8AU) == 0xC0U) return u16(1U);
    if (!f_03BED2().carry) return u16(1U);
    f_03BE88();
    if ((u8(rng()) & 1U) == 0U) return u16(1U);
    return u16(2U);
}

// P1 0x03BCEA..0x03BD0F, routine
bool CampaignActor::f_03BCEA() {
    const auto v = word(0x3CU);
    if (s16(v) < 0x18 || s16(v) > 0x128) return false;
    return !f_003400().carry;
}

// P1 0x03BD10..0x03BD61, routine
bool CampaignActor::f_03BD10() {
    if (!f_03BCEA()) return false;
    u32 a0{};
    if (s8(byte(0x8BU)) > 5) {
        a0 = lng(0x6CU);
    } else {
        if (sword(0x7AU) > 0) return false;
        word(0x7AU, 0U);
        const auto got = f_03BED2();
        const u32 a0_2 = got.a0;
        const auto carry = got.carry;
        if (!carry) return false;
        a0 = a0_2;
    }
    if (!bit(0x91U, 4U)) return true;
    if (!f_03C18A(a0)) return true;
    if (!f_03BE88()) return false;
    return true;
}

// P1 0x03BD62..0x03BD77, routine
bool CampaignActor::f_03BD62() {
    if (sword(0x7AU) > 0) return false;
    return f_03BCEA();
}

// P1 0x03BD78..0x03BD8D, routine
bool CampaignActor::f_03BD78() {
    if (sword(0x7AU) > 0) return false;
    return f_03BCEA();
}

// P1 0x03BD8E..0x03BDFF, routine
bool CampaignActor::f_03BD8E() {
    u32 d0{};
    u16 d0_2{};
    u32 v{};
    u16 v_2{};
    u8 d1{};
    u8 d0_3{};
    u8 v_3{};
    u32 v_4{};
    bool carry{};
    u16 v_5{};
    d0 = lng(0x6CU);
    if (d0 == 0U) return false;
    d0_2 = f_003594(d0);
    v = (u16(d0_2 + 8U) >> 4) & 0xFU;
    if (u16(v) != 0U) {
        v_2 = u16(v - 4U);
        if (u16(v) < 4U) {
            if (byte(0x86U) == 0x10U) return false;
            d1 = u8(1U);
            goto at_03BE42;
        }
        if (v_2 < 4U) {
            if (byte(0x86U) == 0U) return false;
            d1 = u8(0xFFU);
            goto at_03BE42;
        }
        d0_3 = u8(v_2 - 4U);
    } else {
        d0_3 = u8(8U);
    }
    v_3 = u8(d0_3 + d0_3);
    v_4 = u32(byte(0x86U));
    if (v_3 == u8(v_4)) {
        if (sword(0x7AU) > 0) return false;
        carry = f_03BCEA();
        v_5 = word(0x40U);
        if (!carry || s16(v_5) > 0x1E0 || s16(v_5) < 0x100) return false;
        return true;
    }
    if (s8(v_3) >= s8(v_4)) {
        if (byte(0x86U) == 0x10U) return false;
        d1 = u8(1U);
    } else {
        if (byte(0x86U) == 0U) return false;
        d1 = u8(0xFFU);
    }
at_03BE42:
    if ((r16(0x10000EU) & 3U) != 0U) return false;
    byte(0x86U) = u8(byte(0x86U) + d1);
    return false;
}

// P1 0x03BE5A..0x03BE87, routine
bool CampaignActor::f_03BE5A() {
    if (f_003400().carry) return true;
    const auto got = f_03BED2();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (!carry) return false;
    if (!f_03C18A(a0)) return true;
    if (!f_03BE88()) return false;
    return true;
}

// P1 0x03BE88..0x03BEAD, routine
bool CampaignActor::f_03BE88() {
    const auto d0 = u8(f_003594(lng(0x6CU)));
    if ((u8(d0 + byte(0x89U)) & byte(0x8AU)) != d0) return false;
    return true;
}

// P1 0x03BEAE..0x03BED1, routine
bool CampaignActor::f_03BEAE() {
    if (f_03BED2().carry) return false;
    if (s16(f_03C176(lng(0x6CU))) > 0xC0) return true;
    return false;
}

// P1 0x03BED2..0x03BEF5, routine
auto CampaignActor::f_03BED2() -> R03BED2 {
    const auto a0 = lng(0x6CU);
    const auto carry = f_0033A2(0U, 0U, a0, r32(s16((byte(0x83U) & 3U) << 2) + 0xF6F98U)).carry;
    return {a0, !carry};
}

// P1 0x03BEF6..0x03BF3B, routine
bool CampaignActor::f_03BEF6() {
    if (f_03C0F2()) return false;
    const auto got = f_003462(0U, 0U, 0x3C396U);
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) return false;
    if (f_03C18A(a0)) return false;
    const u16 d0 = f_03C176(a0);
    if (s16(d0) >= s16(r16(s16((byte(0x82U) & 3U) << 3) + 0xF6FC8U))) return false;
    return true;
}

// P1 0x03BF3C..0x03BF79, routine
bool CampaignActor::f_03BF3C() {
    const auto got = f_003462(0U, 0U, 0x3C396U);
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) return false;
    if (f_03C18A(a0)) return false;
    const u16 d0 = f_03C176(a0);
    if (s16(d0) >= s16(r16(s16((byte(0x82U) & 3U) << 3) + 0xF6FCAU))) return false;
    return true;
}

// P1 0x03BF7A..0x03BFBF, routine
bool CampaignActor::f_03BF7A() {
    if (bit(0x14U, 0U)) {
        byte(0x8FU) = 0x1EU;
        return false;
    }
    const auto got = f_003462(0U, 0U, 0x3C396U);
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) return false;
    const u16 d0 = f_03C176(a0);
    if (s16(d0) >= s16(r16(s16((byte(0x82U) & 3U) << 3) + 0xF6FCCU))) return false;
    return true;
}

// P1 0x03BFC0..0x03BFD3, routine
bool CampaignActor::f_03BFC0() {
    byte(0x8CU) = u8(byte(0x8CU) + 1U);
    if (s8(byte(0x8CU)) < 0x1E) return false;
    byte(0x8CU) = 0x1EU;
    return f_03BFD4();
}

// P1 0x03BFD4..0x03C011, routine
bool CampaignActor::f_03BFD4() {
    if (f_003400().carry) return false;
    if (!f_003462(0U, 0U, 0x3C386U).carry) return false;
    if (!f_003462(0U, 0U, 0x3C38EU).carry) return true;
    return f_0034F0(lng(0x6CU));
}

// P1 0x03C012..0x03C063, routine
bool CampaignActor::f_03C012() {
    word(0x2CU, word(0x2CU) + 0x18U);
    word(0x40U, word(0x40U) + 0x18U);
    bool carry{};
    if (!wall_beside(u16(sword(0x60U) < 0 ? 0xFFF8U : 8U), 0U)) {
        word(0x2CU, word(0x2CU) - 0x18U);
        word(0x40U, word(0x40U) - 0x18U);
        carry = true;
    } else {
        word(0x2CU, word(0x2CU) - 0x18U);
        word(0x40U, word(0x40U) - 0x18U);
        carry = false;
    }
    return carry;
}

// P1 0x03C064..0x03C083, routine
bool CampaignActor::f_03C064() {
    if (!bit(0x91U, 3U)) return false;
    return !f_003462(0U, 0U, 0x3C39EU).carry;
}

// P1 0x03C084..0x03C0AD, routine
bool CampaignActor::f_03C084() {
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) return false;
    if (f_03C18A(a0)) return false;
    if (s16(f_03C176(a0)) > 0x30) return false;
    return true;
}

// P1 0x03C0D8..0x03C0F1, routine
void CampaignActor::f_03C0D8() {
    if (f_0032BC(lng(0x6CU)).carry) return;
    lng(0x6CU, f_0034B0().a0);
}

// P1 0x03C0F2..0x03C125, routine
bool CampaignActor::f_03C0F2() {
    if ((sword(0x3CU) <= 0x20 && bit(0x91U, 0U)) || (sword(0x3CU) >= 0x120 && !bit(0x91U, 0U))) return true;
    return false;
}

// P1 0x03C126..0x03C13F, routine
void CampaignActor::f_03C126() {
    if (!bit(0x13U, 0U)) {
        byte(0x91U) |= 1U;
        return;
    }
    byte(0x91U) &= 0xFEU;
}

// P1 0x03C140..0x03C175, routine
void CampaignActor::f_03C140() {
    const auto d0 = lng(0x60U);
    const u32 d0_2 = bit(0x91U, 0U) ? (s32(d0) < 0 ? d0 : 0U - d0) : (s32(d0) >= 0 ? d0 : 0U - d0);
    lng(0x60U, d0_2);
    const auto d0_3 = u32(s32(d0_2) >> 1);
    word(0x26U, (s32(d0_3) >= 0 ? d0_3 : 0U - d0_3) >> 8);
}

// P1 0x03C176..0x03C189, routine
u16 CampaignActor::f_03C176(u32 a0) {
    const auto v = u16(word(0x3CU) - r16(a0 + 0x3CU));
    return s16(v) >= 0 ? v : u16(0U - v);
}

// P1 0x03C18A..0x03C1AD, routine
bool CampaignActor::f_03C18A(u32 a0) {
    const auto v = u16(r16(a0 + 0x40U) - word(0x40U));
    if (s16(v) > 0x30 || s16(v) < -0x10) return true;
    return false;
}

// P1 0x03C1AE..0x03C1E5, routine
bool CampaignActor::f_03C1AE() {
    const auto v = word(0x28U);
    if (r16(0x10C31EU) != 5U || r16(0x10C320U) != 0U || s16(v) <= 0x820 || s16(v) >= 0x880) return false;
    return true;
}

// P1 0x03C1E6..0x03C1F9, routine
void CampaignActor::f_03C1E6() {
    const auto v = u8((byte(0x86U) >> 1) + 8U);
    byte(0x87U) = v;
    f_03C228(v, 0x3C50EU);
}

// P1 0x03C1FA..0x03C20D, animation callback
void CampaignActor::f_03C1FA() {
    byte(0x87U) = 8U;
    if (!bit(0x13U, 0U)) {
        f_03C20E();
        return;
    }
    byte(0x87U) = 0U;
    f_03C20E();
}

// P1 0x03C20E..0x03C227, routine
void CampaignActor::f_03C20E() {
    f_03C228(byte(0x87U), bit(0x13U, 0U) ? 0x3C4CEU : 0x3C48EU);
}

// P1 0x03C228..0x03C2C5, routine
void CampaignActor::f_03C228(u8 d0, u32 a0) {
    lng(0x70U, u16((d0 & 0xFU) << 2) + a0);
    const auto a0_2 = u32(spawn(0x3B944U, 0x1DU).a0);
    const auto a1 = lng(0x70U);
    const auto v = r16(a1);
    const auto v_2 = r16(a1 + 2U);
    f_0036C2(a0_2);
    place(a0_2, v, v_2);
    const auto a0_3 = u32(spawn(0x3B9C8U, 0x1DU).a0);
    const auto a1_2 = lng(0x70U);
    const auto v_3 = r16(a1_2);
    const auto v_4 = r16(a1_2 + 2U);
    word(0x2CU, word(0x2CU) + 0xFU);
    word(0x40U, word(0x40U) + 0xFU);
    const auto d6 = u32(sweep_child(a0_3, 0xFFU, v_3, u16(v_4 - 0xFU)));
    word(0x2CU, word(0x2CU) - 0xFU);
    word(0x40U, word(0x40U) - 0xFU);
    if (u8(d6) != 0U) w32(a0_3, 0x3B718U);
    const auto a1_3 = lng(0x70U);
    const auto v_5 = r16(a1_3);
    const auto v_6 = r16(a1_3 + 2U);
    w8(a0_3 + 0x87U, byte(0x87U));
    f_0036C2(a0_3);
    place(a0_3, v_5, v_6);
}

// P1 0x03C2C6..0x03C313, animation callback
void CampaignActor::f_03C2C6() {
    const auto got = spawn(0x3B944U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0xFFE0U, 0xEU);
    const auto got_2 = spawn(0x3B9A0U, 0x1DU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (!carry_2) return;
    inherit(a0_2, 0xFFE0U, 0xEU);
}

// P1 0x03C314..0x03C325, animation callback
void CampaignActor::f_03C314() {
    word(0x7AU, u16(difficulty(0xF6F02U)));
}

// P1 0x03D648..0x03D655, state
void CampaignActor::f_03D648() {
    f_03F1F2();
    byte(0x8EU) |= 4U;
    f_03D65A();
}

// P1 0x03D656..0x03D659, state
void CampaignActor::f_03D656() {
    f_03F1F2();
    f_03D65A();
}

// P1 0x03D65A..0x03D69D, routine
void CampaignActor::f_03D65A() {
    f_03F264();
    word(0x7AU, u16(difficulty(0xF7316U)));
    if (bit(0x8EU, 5U)) word(0x7AU, 0x34U);
    stop();
    collide_surface();
    if (f_003704()) {
        anim(0x3FEC2U, 0x100U);
        set(0x3D7B8U);
        f_03D7B8();
        return;
    }
    if (bit(0x8EU, 0U)) {
        f_03D86E();
        return;
    }
    f_03D69E();
}

// P1 0x03D69E..0x03D6C3, state
void CampaignActor::f_03D69E() {
    byte(0x8AU) = 0U;
    stop();
    word(0x26U, 0x100U);
    anim(0x3FEC2U, 0x100U);
    set(0x3D6C4U);
    f_03D6C4();
}

// P1 0x03D6C4..0x03D7A1, state
void CampaignActor::f_03D6C4() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    tick();
    if (bit(0x8EU, 0U)) {
        if (s8(byte(0x89U)) > 0) {
            byte(0x89U) = u8(byte(0x89U) - 1U);
        } else {
            if (f_03F960()) set(0x3D86EU);
            if (f_03F64C()) set(0x3D964U);
            if (f_03F60E()) set(0x3D86EU);
        }
    }
    if (f_03F680()) set(0x3D7D6U);
    if (f_03F88E()) set(0x3DE3CU);
    if (f_03F820()) set(0x3D9DEU);
    if (f_03F92A()) set(0x3DB16U);
    if (f_03F7C2()) set(0x3D82AU);
    word(0x78U, word(0x78U) - 1U);
    if (f_03F43A()) {
        if (bit(0x14U, 7U)) {
            registry(0U);
            free_terrain_slot();
            set(0x3DD70U);
            return;
        }
        byte(0x58U) = 0U;
        set(0x3DC38U);
        if (f_003658()) set(0x3DC58U);
    }
    if (!f_03FAF2()) return;
    set(0x3EBF4U);
}

// P1 0x03D7B8..0x03D7D5, state
void CampaignActor::f_03D7B8() {
    f_03F384();
    if (f_003704()) {
        tick();
        f_03DCA4();
        return;
    }
    set(0x3D69EU);
    tick();
    f_03DCA4();
}

// P1 0x03D7D6..0x03D7FB, state
void CampaignActor::f_03D7D6() {
    byte(0x87U) = 0U;
    word(0x26U, 0x100U);
    stop();
    anim(0x4002AU, 0x100U);
    set(0x3D7FCU);
    f_03D7FC();
}

// P1 0x03D7FC..0x03D829, state
void CampaignActor::f_03D7FC() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3D69EU);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03D82A..0x03D84D, state
void CampaignActor::f_03D82A() {
    lng(0x6CU, 0xFFFF8000U);
    word(0x26U, 0x100U);
    anim(0x400AAU, 0x100U);
    set(0x3D84EU);
    f_03D84E();
}

// P1 0x03D84E..0x03D86D, state
void CampaignActor::f_03D84E() {
    f_03F474();
    f_03F4A2();
    if (!f_03F322()) {
        tick();
        f_03DCA4();
        return;
    }
    set(0x3D69EU);
    tick();
    f_03DCA4();
}

// P1 0x03D86E..0x03D887, state
void CampaignActor::f_03D86E() {
    anim(0x3FF0EU, 0x100U);
    f_03F3B8();
    set(0x3D888U);
    f_03D888();
}

// P1 0x03D888..0x03D903, state
void CampaignActor::f_03D888() {
    f_03F474();
    f_03F4A2();
    f_03F348();
    tick();
    if (s8(byte(0x88U)) > 0) {
        byte(0x88U) = u8(byte(0x88U) - 1U);
    } else {
        if (f_03F828()) set(0x3D904U);
        if (f_03F932()) set(0x3D904U);
        if (f_03F57A()) set(0x3D904U);
        if (f_03F5B4()) set(0x3D904U);
        if (f_03F680()) set(0x3D904U);
    }
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03D904..0x03D925, state
void CampaignActor::f_03D904() {
    stop();
    word(0x26U, 0x100U);
    anim(0x3FF96U, 0x100U);
    set(0x3D926U);
    f_03D926();
}

// P1 0x03D926..0x03D963, state
void CampaignActor::f_03D926() {
    f_03F384();
    if (tick()) {
        if (byte(0x89U) == 0x1EU) {
            byte(0x89U) = u8(byte(0x89U) - 1U);
            set(0x3D7D6U);
        } else {
            set(0x3D69EU);
        }
    }
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03D964..0x03D981, state
void CampaignActor::f_03D964() {
    anim(0x3FFD4U, 0x100U);
    f_03F3B8();
    lng(0x60U, 0U - lng(0x60U));
    set(0x3D982U);
    f_03D982();
}

// P1 0x03D982..0x03D9DD, state
void CampaignActor::f_03D982() {
    f_03F474();
    f_03F4A2();
    f_03F348();
    tick();
    if (f_03F5D2()) set(0x3D69EU);
    if (f_03F820()) set(0x3D9DEU);
    if (f_03F92A()) set(0x3DB16U);
    if (f_03F680()) set(0x3D7D6U);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03D9DE..0x03DA15, state
void CampaignActor::f_03D9DE() {
    stop();
    word(0x26U, 0x100U);
    stop();
    byte(0x85U) = u8(difficulty(0xF73FAU));
    anim(0x40110U, 0x100U);
    set(0x3DA16U);
    f_03DA16();
}

// P1 0x03DA16..0x03DA43, state
void CampaignActor::f_03DA16() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3DA44U);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03DA44..0x03DA6F, state
void CampaignActor::f_03DA44() {
    word(0x26U, 0x100U);
    word(0x78U, u16(difficulty(0xF746EU)));
    anim(0x4019CU, 0x100U);
    set(0x3DA70U);
    f_03DA70();
}

// P1 0x03DA70..0x03DABB, state
void CampaignActor::f_03DA70() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    const auto carry = tick();
    if (carry && sword(0x78U) <= 0) {
        set(0x3DA44U);
        byte(0x85U) = u8(byte(0x85U) - 1U);
        if (s8(byte(0x85U)) <= 0) set(0x3DABCU);
    }
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03DABC..0x03DAE7, state
void CampaignActor::f_03DABC() {
    word(0x26U, 0x100U);
    word(0x78U, u16(difficulty(0xF742CU)));
    anim(0x401E6U, 0x100U);
    set(0x3DAE8U);
    f_03DAE8();
}

// P1 0x03DAE8..0x03DB15, state
void CampaignActor::f_03DAE8() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3D69EU);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03DB16..0x03DB3D, state
void CampaignActor::f_03DB16() {
    stop();
    word(0x26U, 0x100U);
    byte(0x85U) = 1U;
    anim(0x40644U, 0x100U);
    set(0x3DB3EU);
    f_03DB3E();
}

// P1 0x03DB3E..0x03DB6B, state
void CampaignActor::f_03DB3E() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3DB6CU);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03DB6C..0x03DB8D, state
void CampaignActor::f_03DB6C() {
    word(0x26U, 0x100U);
    word(0x78U, 0xAU);
    anim(0x406ACU, 0x100U);
    set(0x3DB8EU);
    f_03DB8E();
}

// P1 0x03DB8E..0x03DBDD, state
void CampaignActor::f_03DB8E() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    const auto carry = tick();
    if (carry && sword(0x78U) <= 0) {
        set(0x3DB6CU);
        byte(0x85U) = u8(byte(0x85U) - 1U);
        if (s8(byte(0x85U)) <= 0) set(0x3DBDEU);
    }
    f_03F3F0();
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03DBDE..0x03DC09, state
void CampaignActor::f_03DBDE() {
    word(0x26U, 0x100U);
    word(0x78U, u16(difficulty(0xF74A0U)));
    anim(0x40810U, 0x100U);
    set(0x3DC0AU);
    f_03DC0A();
}

// P1 0x03DC0A..0x03DC37, state
void CampaignActor::f_03DC0A() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3D69EU);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03DC38..0x03DC57, state
void CampaignActor::f_03DC38() {
    stop();
    word(0x26U, 0x100U);
    anim(0x4094CU, 0x100U);
    set(0x3DC7AU);
    f_03DC7A();
}

// P1 0x03DC58..0x03DC79, state
void CampaignActor::f_03DC58() {
    stop();
    word(0x26U, 0x100U);
    anim(0x40868U, 0x100U);
    set(0x3DC7AU);
    f_03DC7A();
}

// P1 0x03DC7A..0x03DCA3, state
void CampaignActor::f_03DC7A() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3D69EU);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03DCA4..0x03DCCD, routine
void CampaignActor::f_03DCA4() {
    word(0x78U, word(0x78U) - 1U);
    if (f_03F43A()) byte(0x58U) = 0U;
    if (bit(0x14U, 7U)) {
        registry(0U);
        free_terrain_slot();
        set(0x3DD70U);
        return;
    }
    if (!f_03FAF2()) return;
    set(0x3EBF4U);
}

// P1 0x03DCCE..0x03DD03, state
void CampaignActor::f_03DCCE() {
    stop();
    free_terrain_slot();
    word(0x26U, 0x100U);
    if (bit(0x8EU, 6U)) f_03FC70();
    anim(0x74614U, 0x100U);
    set(0x3DD04U);
    f_03DD04();
}

// P1 0x03DD04..0x03DD1F, state
void CampaignActor::f_03DD04() {
    f_03F384();
    if (!tick()) {
        lng(0x50U, 0U);
        f_03DCA4();
        return;
    }
    set(0x3DD20U);
    lng(0x50U, 0U);
    f_03DCA4();
}

// P1 0x03DD20..0x03DD57, state
void CampaignActor::f_03DD20() {
    if (bit(0x8EU, 4U)) {
        f_0A97F6();
        return;
    }
    byte(0x14U) &= 0x7FU;
    byte(0x58U) = 0U;
    byte(0x5AU) = 0xFFU;
    lng(0x50U, 0x3FCACU);
    registry(0U);
    f_08E21A();
}

// P1 0x03DD70..0x03DDB5, state
void CampaignActor::f_03DD70() {
    if (bit(0x8EU, 6U)) {
        f_03FC3C();
        f_03F4D2();
        set(0x3DDBAU);
        run_state();
        return;
    }
    byte(0x5AU) = 0xFFU;
    byte(0x58U) = byte(0x84U);
    if (bit(0x8EU, 4U)) {
        f_08B88E();
        if (gone) return;
        run_state();
        return;
    }
    react();
    if (gone) return;
    run_state();
}

// P1 0x03DDB6..0x03DDB9, state
void CampaignActor::f_03DDB6() {
    f_03F4D2();
    f_03DDBA();
}

// P1 0x03DDBA..0x03DDF5, state
void CampaignActor::f_03DDBA() {
    const auto got = spawn(0x3DE1CU, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0x18U);
    anim(0x40B74U, 0x100U);
    set(0x3DDF6U);
    f_03DDF6();
}

// P1 0x03DDF6..0x03DE1B, state
void CampaignActor::f_03DDF6() {
    refresh();
    if (tick()) set(0x3EBF4U);
    if (!f_03FAF2()) return;
    set(0x3EBF4U);
}

// P1 0x03DE1C..0x03DE3B, state
void CampaignActor::f_03DE1C() {
    palette(0x20DU, 0U);
    anim(0x40B7AU, 0x100U);
    set(0x3DDF6U);
    f_03DDF6();
}

// P1 0x03DE3C..0x03DE7B, state
void CampaignActor::f_03DE3C() {
    stop();
    if (bit(0x8EU, 3U)) {
        anim(0x4025CU, 0x100U);
    } else {
        anim(0x402B4U, 0x100U);
    }
    word(0x26U, 0x100U);
    set(0x3DE7CU);
    f_03DE7C();
}

// P1 0x03DE7C..0x03DEA9, state
void CampaignActor::f_03DE7C() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3DEAAU);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03DEAA..0x03DF05, state
void CampaignActor::f_03DEAA() {
    const auto got = spawn(0x3EE48U, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    w8(a0 + 0x8EU, byte(0x8EU));
    if (bit(0x8EU, 3U)) {
        anim(0x4030CU, 0x100U);
        set(0x3DF06U);
        f_03DF06();
        return;
    }
    anim(0x4039AU, 0x100U);
    set(0x3DF06U);
    f_03DF06();
}

// P1 0x03DF06..0x03DFBB, state
void CampaignActor::f_03DF06() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    tick();
    if (!f_03F8D2()) set(0x3DFBCU);
    if (f_03F8F4()) set(0x3E024U);
    if (f_03F7C2()) set(0x3D82AU);
    word(0x78U, word(0x78U) - 1U);
    if (f_03F43A()) {
        byte(0x58U) = 0U;
        set(0x3E1AAU);
        if (f_003658()) set(0x3E1E2U);
    }
    if (bit(0x14U, 7U)) {
        registry(0U);
        free_terrain_slot();
        set(0x3DD70U);
        return;
    }
    if (f_03FAF2()) set(0x3EBF4U);
    if (lng(0U) != 0x3DF06U) {
        free_terrain_slot();
        return;
    }
    if (bit(0x8EU, 3U)) terrain_slot(bit(0x13U, 0U) ? 0x3FE78U : 0x3FE6AU);
}

// P1 0x03DFBC..0x03DFEF, state
void CampaignActor::f_03DFBC() {
    if (bit(0x8EU, 3U)) {
        anim(0x40428U, 0x100U);
        set(0x3DFF0U);
        f_03DFF0();
        return;
    }
    anim(0x40480U, 0x100U);
    set(0x3DFF0U);
    f_03DFF0();
}

// P1 0x03DFF0..0x03E023, state
void CampaignActor::f_03DFF0() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    tick();
    if (tick()) set(0x3D69EU);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03E024..0x03E06D, state
void CampaignActor::f_03E024() {
    word(0x26U, 0x100U);
    byte(0x85U) = u8(difficulty(0xF73FAU));
    if (bit(0x8EU, 3U)) {
        anim(0x404D8U, 0x100U);
        set(0x3E06EU);
        f_03E06E();
        return;
    }
    anim(0x4050CU, 0x100U);
    set(0x3E06EU);
    f_03E06E();
}

// P1 0x03E06E..0x03E09B, state
void CampaignActor::f_03E06E() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3E09CU);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03E09C..0x03E0E5, state
void CampaignActor::f_03E09C() {
    word(0x26U, 0x100U);
    word(0x78U, u16(difficulty(0xF746EU)));
    if (bit(0x8EU, 3U)) {
        anim(0x40540U, 0x100U);
        set(0x3E0E6U);
        f_03E0E6();
        return;
    }
    anim(0x4058EU, 0x100U);
    set(0x3E0E6U);
    f_03E0E6();
}

// P1 0x03E0E6..0x03E131, state
void CampaignActor::f_03E0E6() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    const auto carry = tick();
    if (carry && sword(0x78U) <= 0) {
        set(0x3E09CU);
        byte(0x85U) = u8(byte(0x85U) - 1U);
        if (s8(byte(0x85U)) <= 0) set(0x3E132U);
    }
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03E132..0x03E17B, state
void CampaignActor::f_03E132() {
    word(0x26U, 0x100U);
    word(0x78U, u16(difficulty(0xF742CU)));
    if (bit(0x8EU, 3U)) {
        anim(0x405DCU, 0x100U);
        set(0x3E17CU);
        f_03E17C();
        return;
    }
    anim(0x40610U, 0x100U);
    set(0x3E17CU);
    f_03E17C();
}

// P1 0x03E17C..0x03E1A9, state
void CampaignActor::f_03E17C() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3DEAAU);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03E1AA..0x03E1E1, state
void CampaignActor::f_03E1AA() {
    word(0x26U, 0x100U);
    if (bit(0x8EU, 3U)) {
        anim(0x4096CU, 0x100U);
        set(0x3E21CU);
        f_03E21C();
        return;
    }
    anim(0x40996U, 0x100U);
    set(0x3E21CU);
    f_03E21C();
}

// P1 0x03E1E2..0x03E21B, state
void CampaignActor::f_03E1E2() {
    word(0x26U, 0x100U);
    if (bit(0x8EU, 3U)) {
        anim(0x408C8U, 0x100U);
        set(0x3E21CU);
        f_03E21C();
        return;
    }
    anim(0x4090AU, 0x100U);
    set(0x3E21CU);
    f_03E21C();
}

// P1 0x03E21C..0x03E249, state
void CampaignActor::f_03E21C() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3DEAAU);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3D82AU);
    f_03DCA4();
}

// P1 0x03E24A..0x03E25F, state
void CampaignActor::f_03E24A() {
    f_03F1F2();
    f_03F264();
    if (bit(0x8EU, 0U)) {
        f_03E5CA();
        return;
    }
    f_03E2C2();
}

// P1 0x03E260..0x03E287, state
void CampaignActor::f_03E260() {
    f_03F1F2();
    byte(0x8EU) |= 0x10U;
    byte(0x8EU) |= 4U;
    byte(0x8EU) |= 8U;
    f_03F264();
    if (bit(0x8EU, 0U)) {
        f_03E5CA();
        return;
    }
    f_03E2C2();
}

// P1 0x03E288..0x03E2A9, state
void CampaignActor::f_03E288() {
    f_03F1F2();
    byte(0x8EU) |= 4U;
    byte(0x8EU) |= 8U;
    f_03F264();
    if (bit(0x8EU, 0U)) {
        f_03E5CA();
        return;
    }
    f_03E2C2();
}

// P1 0x03E2AA..0x03E2C1, state
void CampaignActor::f_03E2AA() {
    f_03F1F2();
    byte(0x8EU) |= 4U;
    f_03F264();
    if (bit(0x8EU, 0U)) {
        f_03E5CA();
        return;
    }
    f_03E2C2();
}

// P1 0x03E2C2..0x03E2DD, state
void CampaignActor::f_03E2C2() {
    word(0x26U, 0x100U);
    anim(0x3FEC2U, 0x100U);
    set(0x3E2DEU);
    f_03E2DE();
}

// P1 0x03E2DE..0x03E385, state
void CampaignActor::f_03E2DE() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    tick();
    if (f_03F866()) set(0x3E68CU);
    if (f_03F92A()) set(0x3E93EU);
    if (bit(0x8EU, 2U)) set(0x3E386U);
    if (f_03F680()) set(0x3E57CU);
    if (f_03F7C2()) set(0x3EA5AU);
    if (f_03FB18()) set(0x3EAB2U);
    word(0x78U, word(0x78U) - 1U);
    if (f_03F43A()) {
        byte(0x58U) = 0U;
        set(0x3EB90U);
        if (f_003658()) set(0x3EBAAU);
    }
    if (bit(0x14U, 7U)) {
        registry(0U);
        free_terrain_slot();
        set(0x3DD70U);
        return;
    }
    if (!f_03FAF2()) return;
    set(0x3EBF4U);
}

// P1 0x03E386..0x03E3C5, state
void CampaignActor::f_03E386() {
    stop();
    if (bit(0x8EU, 3U)) {
        anim(0x4025CU, 0x100U);
    } else {
        anim(0x402B4U, 0x100U);
    }
    word(0x26U, 0x100U);
    set(0x3E3C6U);
    f_03E3C6();
}

// P1 0x03E3C6..0x03E3F3, state
void CampaignActor::f_03E3C6() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3E3F4U);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03E3F4..0x03E44F, state
void CampaignActor::f_03E3F4() {
    const auto got = spawn(0x3EE48U, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    w8(a0 + 0x8EU, byte(0x8EU));
    if (bit(0x8EU, 3U)) {
        anim(0x4030CU, 0x100U);
        set(0x3E450U);
        f_03E450();
        return;
    }
    anim(0x4039AU, 0x100U);
    set(0x3E450U);
    f_03E450();
}

// P1 0x03E450..0x03E513, state
void CampaignActor::f_03E450() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    tick();
    if (f_03F92A()) set(0x3E514U);
    if (f_03F90A()) set(0x3E7B8U);
    if (f_03F7C2()) set(0x3EA5AU);
    if (f_03FB18()) set(0x3EAB2U);
    word(0x78U, word(0x78U) - 1U);
    if (f_03F43A()) {
        byte(0x58U) = 0U;
        set(0x3EAF0U);
        if (f_003658()) set(0x3E514U);
    }
    if (bit(0x14U, 7U)) {
        registry(0U);
        free_terrain_slot();
        set(0x3DD70U);
        return;
    }
    if (f_03FAF2()) set(0x3EBF4U);
    if (lng(0U) != 0x3E450U) {
        free_terrain_slot();
        return;
    }
    if (bit(0x8EU, 3U)) terrain_slot(bit(0x13U, 0U) ? 0x3FE78U : 0x3FE6AU);
}

// P1 0x03E514..0x03E547, state
void CampaignActor::f_03E514() {
    if (bit(0x8EU, 3U)) {
        anim(0x40428U, 0x100U);
        set(0x3E548U);
        f_03E548();
        return;
    }
    anim(0x40480U, 0x100U);
    set(0x3E548U);
    f_03E548();
}

// P1 0x03E548..0x03E57B, state
void CampaignActor::f_03E548() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    tick();
    if (tick()) set(0x3E2C2U);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03E57C..0x03E59B, state
void CampaignActor::f_03E57C() {
    byte(0x87U) = 0U;
    word(0x26U, 0x100U);
    anim(0x4002AU, 0x100U);
    set(0x3E59CU);
    f_03E59C();
}

// P1 0x03E59C..0x03E5C9, state
void CampaignActor::f_03E59C() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3E2C2U);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03E5CA..0x03E5E3, state
void CampaignActor::f_03E5CA() {
    f_03F3B8();
    anim(0x3FF0EU, 0x100U);
    set(0x3E5E4U);
    f_03E5E4();
}

// P1 0x03E5E4..0x03E63D, state
void CampaignActor::f_03E5E4() {
    f_03F474();
    f_03F4A2();
    f_03F348();
    tick();
    const u16 d0 = f_003084(word(0x7CU), 0U).d0;
    if (bit(0x13U, 0U)) {
        if (s16(d0) <= sword(0x3CU)) set(0x3E63EU);
    } else {
        if (s16(d0) >= sword(0x3CU)) set(0x3E63EU);
    }
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03E63E..0x03E665, state
void CampaignActor::f_03E63E() {
    stop();
    byte(0x8EU) &= 0xFEU;
    word(0x26U, 0x100U);
    anim(0x3FF96U, 0x100U);
    set(0x3E666U);
    f_03E666();
}

// P1 0x03E666..0x03E68B, state
void CampaignActor::f_03E666() {
    f_03F384();
    if (tick()) set(0x3E2C2U);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03E68C..0x03E6B7, state
void CampaignActor::f_03E68C() {
    word(0x26U, 0x100U);
    byte(0x85U) = u8(difficulty(0xF73FAU));
    anim(0x40110U, 0x100U);
    set(0x3E6B8U);
    f_03E6B8();
}

// P1 0x03E6B8..0x03E6E5, state
void CampaignActor::f_03E6B8() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3E6E6U);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03E6E6..0x03E711, state
void CampaignActor::f_03E6E6() {
    word(0x26U, 0x100U);
    word(0x78U, u16(difficulty(0xF746EU)));
    anim(0x4019CU, 0x100U);
    set(0x3E712U);
    f_03E712();
}

// P1 0x03E712..0x03E75D, state
void CampaignActor::f_03E712() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    const auto carry = tick();
    if (carry && sword(0x78U) <= 0) {
        set(0x3E6E6U);
        byte(0x85U) = u8(byte(0x85U) - 1U);
        if (s8(byte(0x85U)) <= 0) set(0x3E75EU);
    }
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03E75E..0x03E789, state
void CampaignActor::f_03E75E() {
    word(0x26U, 0x100U);
    word(0x78U, u16(difficulty(0xF742CU)));
    anim(0x401E6U, 0x100U);
    set(0x3E78AU);
    f_03E78A();
}

// P1 0x03E78A..0x03E7B7, state
void CampaignActor::f_03E78A() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3E2C2U);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03E7B8..0x03E801, state
void CampaignActor::f_03E7B8() {
    word(0x26U, 0x100U);
    byte(0x85U) = u8(difficulty(0xF73FAU));
    if (bit(0x8EU, 3U)) {
        anim(0x404D8U, 0x100U);
        set(0x3E802U);
        f_03E802();
        return;
    }
    anim(0x4050CU, 0x100U);
    set(0x3E802U);
    f_03E802();
}

// P1 0x03E802..0x03E82F, state
void CampaignActor::f_03E802() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3E830U);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03E830..0x03E879, state
void CampaignActor::f_03E830() {
    word(0x26U, 0x100U);
    word(0x78U, u16(difficulty(0xF746EU)));
    if (bit(0x8EU, 3U)) {
        anim(0x40540U, 0x100U);
        set(0x3E87AU);
        f_03E87A();
        return;
    }
    anim(0x4058EU, 0x100U);
    set(0x3E87AU);
    f_03E87A();
}

// P1 0x03E87A..0x03E8C5, state
void CampaignActor::f_03E87A() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    const auto carry = tick();
    if (carry && sword(0x78U) <= 0) {
        set(0x3E830U);
        byte(0x85U) = u8(byte(0x85U) - 1U);
        if (s8(byte(0x85U)) <= 0) set(0x3E8C6U);
    }
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03E8C6..0x03E90F, state
void CampaignActor::f_03E8C6() {
    word(0x26U, 0x100U);
    word(0x78U, u16(difficulty(0xF742CU)));
    if (bit(0x8EU, 3U)) {
        anim(0x405DCU, 0x100U);
        set(0x3E910U);
        f_03E910();
        return;
    }
    anim(0x40610U, 0x100U);
    set(0x3E910U);
    f_03E910();
}

// P1 0x03E910..0x03E93D, state
void CampaignActor::f_03E910() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3E3F4U);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03E93E..0x03E95F, state
void CampaignActor::f_03E93E() {
    word(0x26U, 0x100U);
    byte(0x85U) = 1U;
    anim(0x40644U, 0x100U);
    set(0x3E960U);
    f_03E960();
}

// P1 0x03E960..0x03E98D, state
void CampaignActor::f_03E960() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3E98EU);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03E98E..0x03E9AF, state
void CampaignActor::f_03E98E() {
    word(0x26U, 0x100U);
    word(0x78U, 0xAU);
    anim(0x406ACU, 0x100U);
    set(0x3E9B0U);
    f_03E9B0();
}

// P1 0x03E9B0..0x03E9FF, state
void CampaignActor::f_03E9B0() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    const auto carry = tick();
    if (carry && sword(0x78U) <= 0) {
        set(0x3E98EU);
        byte(0x85U) = u8(byte(0x85U) - 1U);
        if (s8(byte(0x85U)) <= 0) set(0x3EA00U);
    }
    f_03F3F0();
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03EA00..0x03EA2B, state
void CampaignActor::f_03EA00() {
    word(0x26U, 0x100U);
    word(0x78U, u16(difficulty(0xF74A0U)));
    anim(0x40810U, 0x100U);
    set(0x3EA2CU);
    f_03EA2C();
}

// P1 0x03EA2C..0x03EA59, state
void CampaignActor::f_03EA2C() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3E2C2U);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03EA5A..0x03EA7D, state
void CampaignActor::f_03EA5A() {
    lng(0x6CU, 0xFFFF8000U);
    word(0x26U, 0x100U);
    anim(0x400AAU, 0x100U);
    set(0x3EA7EU);
    f_03EA7E();
}

// P1 0x03EA7E..0x03EAB1, state
void CampaignActor::f_03EA7E() {
    f_03F474();
    f_03F4A2();
    if (!f_03F322()) {
        tick();
        f_03DCA4();
        return;
    }
    if (bit(0x8EU, 0U)) {
        set(0x3E5CAU);
        tick();
        f_03DCA4();
        return;
    }
    set(0x3E2C2U);
    tick();
    f_03DCA4();
}

// P1 0x03EAB2..0x03EACB, state
void CampaignActor::f_03EAB2() {
    f_03F3B8();
    anim(0x3FF0EU, 0x100U);
    set(0x3EACCU);
    f_03EACC();
}

// P1 0x03EACC..0x03EAEF, state
void CampaignActor::f_03EACC() {
    f_03F474();
    f_03F4A2();
    f_03F348();
    tick();
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03EAF0..0x03EB27, state
void CampaignActor::f_03EAF0() {
    word(0x26U, 0x100U);
    if (bit(0x8EU, 3U)) {
        anim(0x4096CU, 0x100U);
        set(0x3EB62U);
        f_03EB62();
        return;
    }
    anim(0x40996U, 0x100U);
    set(0x3EB62U);
    f_03EB62();
}

// P1 0x03EB62..0x03EB8F, state
void CampaignActor::f_03EB62() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3E3F4U);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03EB90..0x03EBA9, state
void CampaignActor::f_03EB90() {
    word(0x26U, 0x100U);
    anim(0x4094CU, 0x100U);
    set(0x3EBC6U);
    f_03EBC6();
}

// P1 0x03EBAA..0x03EBC5, state
void CampaignActor::f_03EBAA() {
    word(0x26U, 0x100U);
    anim(0x40868U, 0x100U);
    set(0x3EBC6U);
    f_03EBC6();
}

// P1 0x03EBC6..0x03EBF3, state
void CampaignActor::f_03EBC6() {
    f_03F474();
    f_03F4A2();
    f_03F384();
    if (tick()) set(0x3E2C2U);
    if (!f_03F7C2()) {
        f_03DCA4();
        return;
    }
    set(0x3EA5AU);
    f_03DCA4();
}

// P1 0x03EBF4..0x03EBF9, state
void CampaignActor::f_03EBF4() {
    leave();
}

// P1 0x03EBFC..0x03EC01, state
void CampaignActor::f_03EBFC() {
    leave_with_children();
}

// P1 0x03EC04..0x03EC75, state
void CampaignActor::f_03EC04() {
    if (bit(0x8EU, 6U)) {
        palette(0x3C7U, 0U);
        flash_palette(0x171U);
    } else {
        palette(0x238U, 0U);
        flash_palette(0x38CU);
    }
    const auto d0 = u16(difficulty(0xF7242U));
    word(0x4EU, d0);
    f_03FA72();
    f_003076(u16(0U), u16(0U));
    anim(0x40A22U, 0x100U);
    set(0x3EC76U);
    f_03EC76();
}

// P1 0x03EC76..0x03ED51, state
void CampaignActor::f_03EC76() {
    const auto v = u32(r8(lng(0xCU) + 0x8BU));
    if (u8(v) != byte(0x8BU)) {
        byte(0x8BU) = u8(v);
        const auto v_2 = u16(v & 0xFU);
        const auto v_3 = u16(v_2 + v_2);
        anim(r32(s16(v_3 + v_3) + 0x3FE86U), 0x100U);
    }
    refresh();
    const auto a0 = lng(0xCU);
    byte(0x8EU) = r8(a0 + 0x8EU);
    word(0x26U, r16(a0 + 0x26U));
    if ((r8(a0 + 0x13U) & 1U) != 0U) {
        byte(0x13U) |= 1U;
    } else {
        byte(0x13U) &= 0xFEU;
    }
    tick();
    if ((r8(lng(0xCU) + 0x14U) & 0x80U) != 0U) {
        lng(0x50U, 0U);
        set(0x3ED52U);
    } else {
        if (!hurt()) {
            byte(0x8EU) &= 0xFDU;
        } else {
            byte(0x58U) = 0U;
            byte(0x8EU) |= 2U;
        }
        if (bit(0x14U, 7U)) {
            w32(lng(0xCU), 0x3DCCEU);
            f_00305A();
            lng(0x50U, 0U);
            set(0x3ED52U);
        }
    }
    if (f_0022C2().carry) return;
    set(0x3EBFCU);
}

// P1 0x03ED52..0x03EDA3, state
void CampaignActor::f_03ED52() {
    byte(0x58U) = 0U;
    byte(0x5AU) = 0xFFU;
    lng(0x50U, 0U);
    word(0x26U, 0x100U);
    word(0x28U, word(0x28U) - 8U);
    word(0x2CU, word(0x2CU) + 0x12U);
    lng(0x34U, 0x7AE14U);
    lng(0x6CU, 0xFFFF62B7U);
    lng(0x30U, 0x3D70AU);
    anim(0x409C0U, 0x100U);
    set(0x3EDA4U);
    f_03EDA4();
}

// P1 0x03EDA4..0x03EDB7, state
void CampaignActor::f_03EDA4() {
    if (!f_03F322()) {
        tick();
        f_03EDB8();
        return;
    }
    set(0x3EDCEU);
    tick();
    f_03EDB8();
}

// P1 0x03EDB8..0x03EDCD, routine
void CampaignActor::f_03EDB8() {
    if (!offscreen(0x3FE52U, false)) return;
    set(0x3EBFCU);
}

// P1 0x03EDCE..0x03EDFB, state
void CampaignActor::f_03EDCE() {
    lng(0x34U, 0x99999U);
    lng(0x6CU, 0xFFFE147BU);
    lng(0x30U, 0x33333U);
    anim(0x409C0U, 0x100U);
    set(0x3EDFCU);
    f_03EDFC();
}

// P1 0x03EDFC..0x03EE11, state
void CampaignActor::f_03EDFC() {
    if (!f_03F322()) {
        tick();
        f_03EDB8();
        return;
    }
    set(0x3EE12U);
    tick();
    f_03EDB8();
}

// P1 0x03EE12..0x03EE23, state
void CampaignActor::f_03EE12() {
    byte(0x14U) |= 8U;
    word(0x78U, 0x1EU);
    set(0x3EE24U);
    f_03EE24();
}

// P1 0x03EE24..0x03EE47, state
void CampaignActor::f_03EE24() {
    refresh();
    tick();
    word(0x78U, word(0x78U) - 1U);
    if (sword(0x78U) > 0) {
        f_03EDB8();
        return;
    }
    set(0x3EBFCU);
    f_03EDB8();
}

// P1 0x03EE48..0x03EEAF, state
void CampaignActor::f_03EE48() {
    if (bit(0x8EU, 6U)) {
        palette(0x3C7U, 0U);
    } else {
        palette(0x238U, 0U);
    }
    if (bit(0x8EU, 3U)) {
        anim(0x40358U, 0x100U);
    } else {
        anim(0x403E6U, 0x100U);
    }
    f_003076(u16(0U), u16(0U));
    set(0x3EEB0U);
    f_03EEB0();
}

// P1 0x03EEB0..0x03EEDB, state
void CampaignActor::f_03EEB0() {
    const auto a0 = lng(0xCU);
    word(0x1EU, r16(a0 + 0x1EU));
    if (r32(a0) != 0x3DF06U && r32(a0) != 0x3E450U) {
        f_03EBFC();
        return;
    }
    refresh();
    tick();
}

// P1 0x03EEDC..0x03EF03, state
void CampaignActor::f_03EEDC() {
    byte(0x82U) = u8(!bit(0x13U, 0U) ? 0x80U : 0U);
    word(0x30U, 0x100U);
    word(0x34U, 0U);
    f_03EF42();
}

// P1 0x03EF04..0x03EF17, state
void CampaignActor::f_03EF04() {
    word(0x30U, 0U);
    word(0x34U, 0x100U);
    byte(0x82U) = 0x40U;
    f_03EF42();
}

// P1 0x03EF18..0x03EF41, state
void CampaignActor::f_03EF18() {
    byte(0x82U) = 0xC0U;
    byte(0x13U) &= 0xFEU;
    if (f_003462(0U, 0U, 0x3FE42U).carry) f_003400();
    word(0x30U, 0U);
    word(0x34U, 0xFF00U);
    f_03EF42();
}

// P1 0x03EF42..0x03EFA3, routine
void CampaignActor::f_03EF42() {
    const auto d0 = u16(difficulty(0xF73B8U));
    const auto v = word(0x30U);
    const auto v_2 = word(0x34U);
    lng(0x30U, u32(s16(bit(0x13U, 0U) ? v : 0U - v) * s16(d0)));
    lng(0x34U, u32(s16(v_2) * s16(d0)));
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    byte(0x13U) |= 0x20U;
    palette(0x22U, 0U);
    anim(0x40AA0U, 0x100U);
    set(0x3EFA4U);
    f_03EFA4();
}

// P1 0x03EFA4..0x03EFF7, state
void CampaignActor::f_03EFA4() {
    collide_surface();
    const auto got = strike(bit(0x8EU, 4U) ? 0x3FDC4U : 0x3FDB4U);
    const auto d0 = u32(got.hit_class);
    const auto d2 = u32(need(got.d2));
    const auto d3 = u32(need(got.d3));
    if (u16(d0) != 0U) {
        release_palettes();
        palette(0x202U, 0U);
        const auto d0_2 = u8(rng());
        word(0x28U, word(0x28U) + ((d0_2 & 0xFU) - 7U));
        const auto d0_3 = u8(rng());
        word(0x2CU, word(0x2CU) + ((d0_3 & 0xFU) - 7U));
        word(0x64U, 0xE0EDU);
        word(0x1EU, 0xE0EDU);
        anim(0x7E90U, 0x100U);
        set(0x3F12AU);
        return;
    }
    if (byte(0x83U) == 0U) byte(0x83U) = u8(f_076E24(d2, d3) ? 0xFFU : 0U);
    if (!bit(0x13U, 7U)) {
        tick();
        if (!offscreen(0x3FE52U, false)) return;
        set(0x3EBFCU);
        return;
    }
    if (byte(0x83U) != 0U) {
        leave();
        return;
    }
    release_palettes();
    palette(0x202U, 0U);
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    if (s8(byte(0x82U) - 0x40U) >= 0) byte(0x13U) |= 1U;
    u32 a0{};
    if (!bit(0x14U, 0U)) {
        if (!bit(0x14U, 1U)) {
            const auto d0_4 = u8(rng());
            word(0x28U, word(0x28U) + ((d0_4 & 0xFU) - 7U));
            if (byte(0x6BU) != 0x40U) {
                const auto d0_5 = u8(rng());
                word(0x2CU, word(0x2CU) + ((d0_5 & 0xFU) - 7U));
            }
            a0 = 0x40BAEU;
        } else {
            const auto d0_6 = u8(rng());
            word(0x28U, word(0x28U) + ((d0_6 & 0xFU) - 7U));
            byte(0x13U) |= 2U;
            a0 = 0x40BAEU;
        }
    } else {
        const auto d0_7 = u8(rng());
        word(0x2CU, word(0x2CU) + ((d0_7 & 0xFU) - 7U));
        a0 = 0x40C14U;
    }
    anim(a0, 0x100U);
    set(0x3F12AU);
}

// P1 0x03F12A..0x03F169, state
void CampaignActor::f_03F12A() {
    refresh();
    if (tick()) {
        leave();
        return;
    }
    if (word(0x3CU) >= 0x140U) {
        leave();
        return;
    }
    if (u16(word(0x40U) - 0x100U) < 0x100U) return;
    leave();
}

// P1 0x03F16A..0x03F17D, state
void CampaignActor::f_03F16A() {
    anim(0x40ABAU, 0x100U);
    f_03F1A6();
}

// P1 0x03F17E..0x03F191, state
void CampaignActor::f_03F17E() {
    anim(0x40AF8U, 0x100U);
    f_03F1A6();
}

// P1 0x03F192..0x03F1A5, state
void CampaignActor::f_03F192() {
    anim(0x40B36U, 0x100U);
    f_03F1A6();
}

// P1 0x03F1A6..0x03F1C5, routine
void CampaignActor::f_03F1A6() {
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    palette(0x37AU, 0U);
    set(0x3F1C6U);
    f_03F1C6();
}

// P1 0x03F1C6..0x03F1F1, state
void CampaignActor::f_03F1C6() {
    refresh();
    if (tick()) set(0x3EBFCU);
    if (!offscreen(0x3FE52U, false)) return;
    set(0x3EBFCU);
}

// P1 0x03F1F2..0x03F263, routine
void CampaignActor::f_03F1F2() {
    byte(0x8EU) = 0U;
    const auto v = word(0x6CU);
    u8 d0{};
    if (s16(v) < 2) {
        d0 = u8(v);
    } else {
        const auto d0_2 = u8(rng());
        d0 = d0_2;
    }
    if ((d0 & 1U) != 0U) {
        byte(0x8EU) |= 0x20U;
    } else {
        byte(0x8EU) &= 0xDFU;
    }
    word(0x7CU, word(0x6EU));
    if (word(0x6EU) != 0U) byte(0x8EU) |= 1U;
    const auto v_2 = u32(word(0x70U));
    if (u16(v_2) != 0xFFFFU) {
        word(0x7EU, v_2);
        word(0x80U, word(0x72U));
        byte(0x8EU) |= 0x40U;
    }
    word(0x6CU, 0U);
    word(0x6EU, 0U);
    word(0x70U, 0U);
    word(0x72U, 0U);
}

// P1 0x03F264..0x03F321, routine
void CampaignActor::f_03F264() {
    snap_to_floor();
    stop();
    collide_surface();
    if (sword(0x3CU) < 0x100) byte(0x13U) |= 1U;
    if (bit(0x8EU, 6U)) {
        palette(0x3C7U, 0U);
        flash_palette(0x171U);
    } else {
        palette(0x238U, 0U);
        flash_palette(0x38CU);
    }
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    byte(0x8CU) = 0U;
    word(0x4EU, 1U);
    f_03F992();
    const auto got = spawn(0x3EC04U, 0xEU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    w8(a0 + 0x8EU, byte(0x8EU));
    lng(0x70U, a0);
    const auto d0 = u16(difficulty(0xF742CU));
    word(0x78U, d0);
    water_wake(2U);
}

// P1 0x03F322..0x03F347, routine
bool CampaignActor::f_03F322() {
    collide_surface();
    lng(0x34U, lng(0x34U) + lng(0x6CU));
    return bit(0x13U, 6U) ? true : false;
}

// P1 0x03F348..0x03F383, routine
void CampaignActor::f_03F348() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    collide_surface();
    if (bit(0x13U, 6U)) {
        slide_surface();
        return;
    }
    fall_surface();
    if (!bit(0x13U, 6U)) return;
    lng(0x30U, 0U);
    lng(0x34U, 0U);
}

// P1 0x03F384..0x03F3B7, routine
void CampaignActor::f_03F384() {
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

// P1 0x03F3B8..0x03F3EF, routine
void CampaignActor::f_03F3B8() {
    const auto d0 = u16(difficulty(0xF7284U));
    lng(0x60U, (bit(0x13U, 0U) ? u32(s16(d0)) : 0U - s16(d0)) << 8);
    const u32 v = (d0 & 0x700U) >> 1;
    word(0x26U, u16(v) != 0U ? v : 0x80U);
}

// P1 0x03F3F0..0x03F439, routine
void CampaignActor::f_03F3F0() {
    if (byte(0x8DU) == 0U) return;
    strike(byte(0x8DU) != 1U ? (bit(0x8EU, 4U) ? 0x3FE04U : 0x3FDF4U) : (bit(0x8EU, 4U) ? 0x3FDE4U : 0x3FDD4U));
}

// P1 0x03F43A..0x03F473, routine
bool CampaignActor::f_03F43A() {
    bool carry{};
    if (hurt()) {
        byte(0x84U) = byte(0x58U);
        carry = true;
    } else {
        bool carry_2{};
        if (bit(0x8EU, 1U)) {
            byte(0x5AU) = r8(lng(0x70U) + 0x5AU);
            carry_2 = true;
        } else {
            carry_2 = false;
        }
        carry = carry_2;
    }
    return carry;
}

// P1 0x03F474..0x03F4A1, routine
void CampaignActor::f_03F474() {
    if (byte(0x8CU) != 0U || (r8(lng(0x70U) + 0x8EU) & 2U) == 0U) {
        byte(0x8EU) &= 0xFDU;
        return;
    }
    byte(0x8EU) |= 2U;
}

// P1 0x03F4A2..0x03F4D1, routine
void CampaignActor::f_03F4A2() {
    if (bit(0x8EU, 4U)) return;
    if (r32(lng(0x70U) + 0x50U) == 0U) {
        registry(0U);
        return;
    }
    registry(0x3FE14U);
}

// P1 0x03F4D2..0x03F503, routine
void CampaignActor::f_03F4D2() {
    release_palettes();
    if (f_00373E()) {
        palette(0x3A3U, 0U);
        return;
    }
    palette(0x39FU, 0U);
}

// P1 0x03F504..0x03F517, routine
u16 CampaignActor::f_03F504(u32 a0) {
    const auto v = u16(word(0x3CU) - r16(a0 + 0x3CU));
    return s16(v) >= 0 ? v : u16(0U - v);
}

// P1 0x03F518..0x03F545, routine
bool CampaignActor::f_03F518(u32 a0) {
    const auto v = u16(peek16(a0 + 0x40U) - word(0x40U));
    if (!bit(0x8EU, 2U) || (s16(v) <= 0x40 && s16(v) >= -0x30)) return false;
    return true;
}

// P1 0x03F546..0x03F579, routine
bool CampaignActor::f_03F546() {
    if ((sword(0x3CU) <= 0x20 && bit(0x13U, 0U)) || (sword(0x3CU) >= 0x120 && !bit(0x13U, 0U))) return true;
    return false;
}

// P1 0x03F57A..0x03F5B3, routine
bool CampaignActor::f_03F57A() {
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) return true;
    if (f_03F518(a0)) {
        if (s16(f_03F504(a0)) <= 4) return true;
        return false;
    }
    const u16 d0 = f_03F504(a0);
    if (s16(d0) <= sword(0x7AU)) return true;
    return false;
}

// P1 0x03F5B4..0x03F5D1, routine
bool CampaignActor::f_03F5B4() {
    bool carry{};
    if (!bit(0x14U, 0U)) {
        carry = false;
    } else {
        byte(0x89U) = 0x1EU;
        carry = true;
    }
    return carry;
}

// P1 0x03F5D2..0x03F60D, routine
bool CampaignActor::f_03F5D2() {
    if (f_03F546()) return true;
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry || bit(0x14U, 0U)) return true;
    if (f_03F518(a0)) return true;
    const u16 d0 = f_03F504(a0);
    if (s16(d0) > sword(0x7AU)) return true;
    return false;
}

// P1 0x03F60E..0x03F64B, routine
bool CampaignActor::f_03F60E() {
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) return false;
    if (f_03F518(a0)) {
        if (s16(f_03F504(a0)) > 4) return true;
        return false;
    }
    const u16 d0 = f_03F504(a0);
    if (s16(d0 - 0x10U) > sword(0x7AU)) return true;
    return false;
}

// P1 0x03F64C..0x03F67F, routine
bool CampaignActor::f_03F64C() {
    if (f_03F546()) return false;
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) return false;
    if (f_03F518(a0)) return false;
    const u16 d0 = f_03F504(a0);
    if (s16(d0 + 8U) > sword(0x7AU)) return false;
    return true;
}

// P1 0x03F680..0x03F7A5, routine
bool CampaignActor::f_03F680() {
    byte(0x87U) = u8(byte(0x87U) + 1U);
    if (s8(byte(0x87U)) < 0xF) return false;
    byte(0x87U) = 0xFU;
    const auto got = f_0032A8(u8(0U));
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    u32 a0_3{};
    if (!carry) {
        const auto got_2 = f_0032A8(u8(1U));
        const u32 a0_2 = got_2.a0;
        const auto carry_2 = got_2.carry;
        if (!carry_2) return false;
        a0_3 = a0_2;
    } else {
        lng(0x74U, a0);
        const auto got_3 = f_0032A8(u8(1U));
        const u32 a0_4 = got_3.a0;
        const auto carry_3 = got_3.carry;
        if (carry_3) {
            u32 a0_5{};
            if (f_0034F0(a0_4)) {
                const auto d0 = lng(0x74U);
                lng(0x74U, a0_4);
                const auto carry_4 = f_0034F0(d0);
                if (carry_4) return true;
                a0_5 = d0;
            } else {
                const auto d0_2 = lng(0x74U);
                lng(0x74U, a0_4);
                if (!f_0034F0(d0_2)) return false;
                a0_5 = d0_2;
            }
            const auto v = word(0x40U);
            if (!f_03F7A6(u16(r16(a0_5 + 0x40U) - v))) {
                if (!f_03F7A6(u16(r16(a0_5 + 0x40U) - v))) return false;
                return f_0034F0(a0_5);
            }
            if (f_03F7A6(u16(r16(a0_5 + 0x40U) - v))) {
                const auto v_2 = word(0x3CU);
                const auto v_3 = u16(r16(a0_5 + 0x3CU) - v_2);
                const auto v_4 = u16(r16(a0_5 + 0x3CU) - v_2);
                if (s16(s16(v_3) >= 0 ? v_3 : 0U - v_3) <= 0x20) {
                    if (s16(s16(v_4) >= 0 ? v_4 : 0U - v_4) <= 0x20) return false;
                }
            }
            return f_0034F0(a0_5);
        }
        a0_3 = lng(0x74U);
    }
    if (!f_0034F0(a0_3)) return false;
    return true;
}

// P1 0x03F7A6..0x03F7C1, routine
bool CampaignActor::f_03F7A6(u16 d0) {
    if (s16(d0) > 0x40 || s16(d0) > -0x30) return false;
    return true;
}

// P1 0x03F7C2..0x03F7F9, routine
bool CampaignActor::f_03F7C2() {
    bool carry{};
    if (bit(0x13U, 6U)) {
        byte(0x86U) = 0U;
        carry = false;
    } else {
        byte(0x86U) = u8(byte(0x86U) + 1U);
        bool carry_2{};
        if (s8(byte(0x86U)) <= 6) {
            carry_2 = false;
        } else {
            byte(0x86U) = 6U;
            carry_2 = true;
        }
        carry = carry_2;
    }
    return carry;
}

// P1 0x03F7FA..0x03F81F, routine
bool CampaignActor::f_03F7FA() {
    const auto v = word(0x3CU);
    if (s16(v) < 0x18 || s16(v) > 0x128) return false;
    return !f_003400().carry;
}

// P1 0x03F820..0x03F827, routine
bool CampaignActor::f_03F820() {
    if (!f_03F7FA()) return false;
    return f_03F828();
}

// P1 0x03F828..0x03F865, routine
bool CampaignActor::f_03F828() {
    if (bit(0x8EU, 5U) || sword(0x78U) > 0) return false;
    const auto got = f_003462(0U, 0U, 0x3FE22U);
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) return false;
    const u16 d0 = f_03F504(a0);
    if (s16(d0 - 0x10U) > sword(0x7AU)) return false;
    return true;
}

// P1 0x03F866..0x03F88D, routine
bool CampaignActor::f_03F866() {
    const auto carry = f_03F7FA();
    if (!carry || bit(0x8EU, 5U) || sword(0x78U) > 0) return false;
    if (f_003462(0U, 0U, 0x3FE22U).carry) return false;
    return true;
}

// P1 0x03F88E..0x03F8D1, routine
bool CampaignActor::f_03F88E() {
    if (!bit(0x8EU, 2U)) return false;
    if (!f_003462(0U, 0U, 0x3FE32U).carry) {
        byte(0x8EU) |= 8U;
        return true;
    }
    if (f_003462(0U, 0U, 0x3FE3AU).carry) return false;
    byte(0x8EU) &= 0xF7U;
    return true;
}

// P1 0x03F8D2..0x03F8F3, routine
bool CampaignActor::f_03F8D2() {
    return !f_003462(0U, 0U, bit(0x8EU, 3U) ? 0x3FE32U : 0x3FE3AU).carry;
}

// P1 0x03F8F4..0x03F909, routine
bool CampaignActor::f_03F8F4() {
    const auto carry = f_03F7FA();
    bool carry_2{};
    if (!carry) {
        carry_2 = carry;
    } else {
        if (sword(0x78U) <= 0) return f_03F8D2();
        carry_2 = false;
    }
    return carry_2;
}

// P1 0x03F90A..0x03F929, routine
bool CampaignActor::f_03F90A() {
    const auto carry = f_03F7FA();
    return !carry ? carry : (sword(0x78U) > 0 ? false : true);
}

// P1 0x03F92A..0x03F931, routine
bool CampaignActor::f_03F92A() {
    if (!f_03F7FA()) return false;
    return f_03F932();
}

// P1 0x03F932..0x03F95F, routine
bool CampaignActor::f_03F932() {
    if (!bit(0x8EU, 5U) || sword(0x78U) > 0) return false;
    if (f_003462(0U, 0U, 0x3FE2AU).carry) return false;
    return true;
}

// P1 0x03F960..0x03F991, routine
bool CampaignActor::f_03F960() {
    if (sword(0x3CU) < 0x128 && sword(0x3CU) > 0x18) return false;
    byte(0x8AU) = u8(byte(0x8AU) + 1U);
    if (s8(byte(0x8AU)) < 0x1E) return false;
    byte(0x88U) = 6U;
    return true;
}

// P1 0x03F992..0x03F9B1, animation callback
void CampaignActor::f_03F992() {
    if (bit(0x8EU, 4U)) {
        lng(0x50U, 0x3FCB8U);
        return;
    }
    lng(0x50U, 0x3FCACU);
}

// P1 0x03F9B2..0x03F9D1, animation callback
void CampaignActor::f_03F9B2() {
    if (bit(0x8EU, 4U)) {
        lng(0x50U, 0x3FCE8U);
        return;
    }
    lng(0x50U, 0x3FCDCU);
}

// P1 0x03F9D2..0x03F9F1, animation callback
void CampaignActor::f_03F9D2() {
    if (bit(0x8EU, 4U)) {
        lng(0x50U, 0x3FD18U);
        return;
    }
    lng(0x50U, 0x3FD0CU);
}

// P1 0x03F9F2..0x03FA11, animation callback
void CampaignActor::f_03F9F2() {
    if (bit(0x8EU, 4U)) {
        lng(0x50U, 0x3FD30U);
        return;
    }
    lng(0x50U, 0x3FD24U);
}

// P1 0x03FA12..0x03FA31, animation callback
void CampaignActor::f_03FA12() {
    if (bit(0x8EU, 4U)) {
        lng(0x50U, 0x3FD60U);
        return;
    }
    lng(0x50U, 0x3FD54U);
}

// P1 0x03FA32..0x03FA51, animation callback
void CampaignActor::f_03FA32() {
    if (bit(0x8EU, 4U)) {
        lng(0x50U, 0x3FD78U);
        return;
    }
    lng(0x50U, 0x3FD6CU);
}

// P1 0x03FA52..0x03FA71, animation callback
void CampaignActor::f_03FA52() {
    if (bit(0x8EU, 4U)) {
        lng(0x50U, 0x3FDA8U);
        return;
    }
    lng(0x50U, 0x3FD9CU);
}

// P1 0x03FA72..0x03FA91, animation callback
void CampaignActor::f_03FA72() {
    if (bit(0x8EU, 4U)) {
        lng(0x50U, 0x3FCD0U);
        return;
    }
    lng(0x50U, 0x3FCC4U);
}

// P1 0x03FA92..0x03FAB1, animation callback
void CampaignActor::f_03FA92() {
    if (bit(0x8EU, 4U)) {
        lng(0x50U, 0x3FD00U);
        return;
    }
    lng(0x50U, 0x3FCF4U);
}

// P1 0x03FAB2..0x03FAD1, animation callback
void CampaignActor::f_03FAB2() {
    if (bit(0x8EU, 4U)) {
        lng(0x50U, 0x3FD48U);
        return;
    }
    lng(0x50U, 0x3FD3CU);
}

// P1 0x03FAD2..0x03FAF1, animation callback
void CampaignActor::f_03FAD2() {
    if (bit(0x8EU, 4U)) {
        lng(0x50U, 0x3FD90U);
        return;
    }
    lng(0x50U, 0x3FD84U);
}

// P1 0x03FAF2..0x03FB17, routine
bool CampaignActor::f_03FAF2() {
    if (sword(0x3CU) < -0x40 || sword(0x3CU) > 0x1C0) return true;
    return offscreen(0x3FE4AU);
}

// P1 0x03FB18..0x03FB2F, routine
bool CampaignActor::f_03FB18() {
    if (!bit(0x8EU, 4U)) return false;
    return f_0A5FC0();
}

// P1 0x03FB30..0x03FB89, animation callback
void CampaignActor::f_03FB30() {
    sound(0x10FFU);
    const auto got = spawn(0x3F16AU, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    const auto got_2 = spawn(0x3EEDCU, 0x1DU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (!carry_2) {
        w8(a0_2 + 0x8EU, byte(0x8EU));
        return;
    }
    inherit(a0_2, 0xFFE2U, 0x1CU);
    w8(a0_2 + 0x8EU, byte(0x8EU));
}

// P1 0x03FB8A..0x03FBE3, animation callback
void CampaignActor::f_03FB8A() {
    sound(0x10FFU);
    const auto got = spawn(0x3F17EU, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    const auto got_2 = spawn(0x3EF04U, 0x1DU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (!carry_2) {
        w8(a0_2 + 0x8EU, byte(0x8EU));
        return;
    }
    inherit(a0_2, 0xFFFEU, 0x33U);
    w8(a0_2 + 0x8EU, byte(0x8EU));
}

// P1 0x03FBE4..0x03FC3B, animation callback
void CampaignActor::f_03FBE4() {
    sound(0x10FFU);
    const auto got = spawn(0x3F192U, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    const auto got_2 = spawn(0x3EF18U, 0x1DU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (!carry_2) {
        w8(a0_2 + 0x8EU, byte(0x8EU));
        return;
    }
    inherit(a0_2, 0xFFFBU, 0U);
    w8(a0_2 + 0x8EU, byte(0x8EU));
}

// P1 0x03FC3C..0x03FC6F, routine
void CampaignActor::f_03FC3C() {
    if (!bit(0x8EU, 6U) || bit(0x8EU, 7U)) return;
    f_05E520(u16(0U), u16(4U), word(0x7EU), word(0x80U), u8(0U));
    byte(0x8EU) |= 0x80U;
}

// P1 0x03FC70..0x03FCAB, routine
void CampaignActor::f_03FC70() {
    if (!bit(0x8EU, 6U) || bit(0x8EU, 7U)) return;
    w32(f_05E520(u16(0U), u16(0x10U), word(0x7EU), word(0x80U), u8(0U)) + 0x34U, 0x80000U);
    byte(0x8EU) |= 0x80U;
}

// P1 0x0484BC..0x0484C9, state
void CampaignActor::f_0484BC() {
    byte(0x5BU) = r8(lng(0x74U) + 0x5BU);
    lng(0x6CU, 0U);
    f_0484CA();
}

// P1 0x0484CA..0x0484E5, state
void CampaignActor::f_0484CA() {
    stop();
    anim(0x48C12U, 0x100U);
    set(0x484E6U);
    f_0484E6();
}

// P1 0x0484E6..0x048537, state
void CampaignActor::f_0484E6() {
    collide_surface();
    tick();
    if (f_0037EE()) {
        f_0487DC();
        return;
    }
    if (f_048A2C()) set(0x48538U);
    if (f_0489FA()) set(0x48652U);
    if (f_0489C8()) set(0x486EAU);
    if (!f_048A7C()) {
        f_0487DC();
        return;
    }
    set(0x48598U);
    f_0487DC();
}

// P1 0x048538..0x04856B, state
void CampaignActor::f_048538() {
    if (f_048B00()) {
        stop();
        anim(0x4AB18U, 0x100U);
        set(0x48638U);
        f_048638();
        return;
    }
    lng(0x60U, bit(0x13U, 0U) ? 0x40000U : 0xFFFC0000U);
    anim(0x4AA9AU, 0x100U);
    set(0x4856CU);
    f_04856C();
}

// P1 0x04856C..0x048597, state
void CampaignActor::f_04856C() {
    slide_surface();
    tick();
    if (f_048A54()) set(0x484CAU);
    if (!f_048ABC()) {
        f_0487C8();
        return;
    }
    set(0x48730U);
    f_0487C8();
}

// P1 0x048598..0x0485E1, state
void CampaignActor::f_048598() {
    u32 d0{};
    if (sword(0x3CU) >= 0xA0) {
        if (bit(0x13U, 0U)) goto at_04861C;
        d0 = 0xFFFC0000U;
    } else {
        if (!bit(0x13U, 0U)) goto at_04861C;
        d0 = 0x40000U;
    }
    lng(0x60U, d0);
    word(0x80U, 0x14U);
    anim(0x4AA9AU, 0x100U);
    set(0x485E2U);
    f_0485E2();
    return;
at_04861C:
    stop();
    anim(0x4AB18U, 0x100U);
    set(0x48638U);
    f_048638();
}

// P1 0x0485E2..0x04861B, state
void CampaignActor::f_0485E2() {
    slide_surface();
    tick();
    word(0x80U, word(0x80U) - 1U);
    const auto carry = f_048A7C();
    if (!carry && sword(0x80U) <= 1) set(0x484CAU);
    if (!f_048ABC()) {
        f_0487C8();
        return;
    }
    set(0x48730U);
    f_0487C8();
}

// P1 0x048638..0x048651, state
void CampaignActor::f_048638() {
    collide_surface();
    if (!tick()) {
        f_0487EC();
        return;
    }
    set(0x484CAU);
    f_0487EC();
}

// P1 0x048652..0x048673, state
void CampaignActor::f_048652() {
    stop();
    if (!f_048AEE()) {
        anim(0x48C7CU, 0x100U);
        set(0x48674U);
        f_048674();
        return;
    }
    stop();
    anim(0x4AB18U, 0x100U);
    set(0x48638U);
    f_048638();
}

// P1 0x048674..0x0486BD, state
void CampaignActor::f_048674() {
    collide_surface();
    if (!tick()) {
        f_0486BE();
        return;
    }
    set(0x484CAU);
    if (f_0037EE()) {
        f_0486BE();
        return;
    }
    if (f_0489FA()) set(0x48652U);
    if (f_0489C8()) set(0x486EAU);
    if (!f_048A7C()) {
        f_0486BE();
        return;
    }
    set(0x48598U);
    f_0486BE();
}

// P1 0x0486BE..0x0486E9, routine
void CampaignActor::f_0486BE() {
    if (!f_048A9C()) {
        f_0487DC();
        return;
    }
    if (sword(0x3CU) >= 0xA0) {
        byte(0x13U) &= 0xFEU;
    } else {
        byte(0x13U) |= 1U;
    }
    set(0x48598U);
    f_0487DC();
}

// P1 0x0486EA..0x048717, state
void CampaignActor::f_0486EA() {
    stop();
    if (f_048AEE()) {
        stop();
        anim(0x4AB18U, 0x100U);
        set(0x48638U);
        f_048638();
        return;
    }
    sound(0x113BU);
    anim(0x48D7CU, 0x100U);
    set(0x48718U);
    f_048718();
}

// P1 0x048718..0x04872F, state
void CampaignActor::f_048718() {
    collide_surface();
    if (!tick()) {
        f_0486BE();
        return;
    }
    set(0x484CAU);
    f_0486BE();
}

// P1 0x048730..0x048761, state
void CampaignActor::f_048730() {
    lng(0x34U, 0x100000U);
    lng(0x70U, 0xFFFE6667U);
    if (bit(0x13U, 0U)) {
        lng(0x30U, 0x40000U);
    } else {
        lng(0x30U, 0xFFFC0000U);
    }
    lng(0x78U, lng(0x30U));
    anim(0x4A834U, 0x100U);
    set(0x48786U);
    f_048786();
}

// P1 0x048762..0x048785, state
void CampaignActor::f_048762() {
    lng(0x70U, 0xFFFFB000U);
    lng(0x78U, lng(0x30U));
    anim(0x4A834U, 0x100U);
    set(0x48786U);
    f_048786();
}

// P1 0x048786..0x0487C7, state
void CampaignActor::f_048786() {
    lng(0x34U, lng(0x34U) + lng(0x70U));
    lng(0x7CU, lng(0x34U));
    collide_surface();
    lng(0x30U, lng(0x78U));
    lng(0x34U, lng(0x7CU));
    if (sword(0x34U) >= 0 || !bit(0x13U, 6U)) {
        tick();
        f_0487EC();
        return;
    }
    set(0x484CAU);
    tick();
    f_0487EC();
}

// P1 0x0487C8..0x0487DB, routine
void CampaignActor::f_0487C8() {
    if (bit(0x13U, 6U)) {
        f_0487EC();
        return;
    }
    set(0x48730U);
    f_0487EC();
}

// P1 0x0487DC..0x0487EB, routine
void CampaignActor::f_0487DC() {
    if (bit(0x13U, 6U)) {
        f_0487EC();
        return;
    }
    set(0x48762U);
    f_0487EC();
}

// P1 0x0487EC..0x04882F, routine
void CampaignActor::f_0487EC() {
    const auto a0 = lng(0x74U);
    if ((r8(a0 + 0x14U) & 0x80U) == 0U) {
        if (f_0032BC(a0).carry) {
            if (!offscreen(0x48C02U, false)) return;
            set(0x48830U);
            return;
        }
    }
    set(0x49DB4U);
    if (!f_048B00()) return;
    set(0x49DAEU);
}

// P1 0x048830..0x048835, state
void CampaignActor::f_048830() {
    leave();
}

// P1 0x048838..0x0488C7, state
void CampaignActor::f_048838() {
    refresh();
    const auto got = strike(0x48BF2U);
    const auto d0 = u32(got.hit_class);
    const auto a0 = u32(got.target);
    if (u16(d0) != 0U && a0 != 0U && s32(r32(a0 + 0x3CU)) >= 0x20 && s32(r32(a0 + 0x3CU)) <= 0x100) lng(0x6CU, 0U);
    word(0x82U, (byte(0x84U) & 0x1FU) << 3);
    f_04899C();
    word(0x80U, 0xFU);
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    byte(0x13U) &= 0xFEU;
    byte(0x13U) |= 0x20U;
    palette(0x3FAU, 0U);
    anim(0x48DFCU, 0x100U);
    set(0x488C8U);
    f_0488C8();
}

// P1 0x0488C8..0x048949, state
void CampaignActor::f_0488C8() {
    const auto d0 = lng(0x6CU);
    if (d0 == 0U) {
        set(0x4894AU);
    } else {
        if (!f_0022D4(d0)) {
            lng(0x6CU, 0U);
        } else {
            const auto d0_2 = u8(heading(u16(r16(d0 + 0x3CU) - word(0x3CU)), u16(r16(d0 + 0x40U) + 0x14U - word(0x40U))));
            const auto v = u8(word(0x82U));
            if (v != d0_2) {
                if (s8(v - d0_2) < 0) {
                    word(0x82U, word(0x82U) + 8U);
                } else {
                    word(0x82U, word(0x82U) - 8U);
                }
                word(0x82U, u8(word(0x82U)));
                f_04899C();
                byte(0x84U) = u8(u8(word(0x82U)) >> 3);
            }
        }
    }
    const auto v_2 = u32(word(0x80U));
    word(0x80U, v_2 - 1U);
    if (u16(v_2) != 1U) {
        f_04894A();
        return;
    }
    set(0x4894AU);
    f_04894A();
}

// P1 0x04894A..0x048983, state
void CampaignActor::f_04894A() {
    advance();
    tick();
    if (u16(u32(strike(0x48BB2U).hit_class)) != 0U) set(0x48984U);
    if (!offscreen(0x48C0AU, false)) return;
    set(0x48830U);
}

// P1 0x048984..0x04899B, state
void CampaignActor::f_048984() {
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    release_palettes();
    f_00507E();
}

// P1 0x04899C..0x0489C7, routine
void CampaignActor::f_04899C() {
    const auto v = word(0x82U);
    const auto v_2 = u16(v + v);
    const auto v_3 = r16(s16(v_2) + 0x2E0086U);
    lng(0x30U, u32(s16(r16(s16(v_2) + 0x2E0106U)) * 0x1000));
    lng(0x34U, u32(s16(v_3) * 0x1000));
}

// P1 0x0489C8..0x0489F9, routine
bool CampaignActor::f_0489C8() {
    const auto got = strike(0x48BE2U);
    const auto d0 = u32(got.hit_class);
    const auto a0 = u32(got.target);
    bool carry{};
    if (u16(d0) != 5U) {
        carry = false;
    } else {
        lng(0x6CU, a0);
        carry = a0 == 0U ? false : true;
    }
    return carry;
}

// P1 0x0489FA..0x048A2B, routine
bool CampaignActor::f_0489FA() {
    const auto got = strike(0x48BD2U);
    const auto d0 = u32(got.hit_class);
    const auto a0 = u32(got.target);
    bool carry{};
    if (u16(d0) == 0U) {
        carry = false;
    } else {
        lng(0x6CU, a0);
        carry = a0 == 0U ? false : true;
    }
    return carry;
}

// P1 0x048A2C..0x048A53, routine
bool CampaignActor::f_048A2C() {
    const auto v = u16(r16(lng(0x74U) + 0x3CU) - word(0x3CU));
    if (s16(s16(v) >= 0 ? v : 0U - v) > 0x28) return true;
    return false;
}

// P1 0x048A54..0x048A7B, routine
bool CampaignActor::f_048A54() {
    const auto v = u16(r16(lng(0x74U) + 0x3CU) - word(0x3CU));
    if (s16(s16(v) >= 0 ? v : 0U - v) < 0x18) return true;
    return false;
}

// P1 0x048A7C..0x048A9B, routine
bool CampaignActor::f_048A7C() {
    const auto v = word(0x3CU);
    if (s16(v) > 0x100 || s16(v) < 0x20) return true;
    return false;
}

// P1 0x048A9C..0x048ABB, routine
bool CampaignActor::f_048A9C() {
    const auto v = word(0x3CU);
    if (s16(v) > 0x120 || s16(v) < 0) return true;
    return false;
}

// P1 0x048ABC..0x048AED, routine
bool CampaignActor::f_048ABC() {
    if (!bit(0x14U, 0U)) {
        if (ledge_ahead(word(0x60U))) return false;
    }
    if (r16(lng(0x74U) + 0x40U) == word(0x40U)) return false;
    return true;
}

// P1 0x048AEE..0x048AFF, routine
bool CampaignActor::f_048AEE() {
    const auto d0 = lng(0x6CU);
    bool carry{};
    if (d0 == 0U) {
        carry = false;
    } else {
        const auto carry_2 = f_0034F0(d0);
        carry = carry_2;
    }
    return carry;
}

// P1 0x048B00..0x048B0B, routine
bool CampaignActor::f_048B00() {
    return f_0034F0(lng(0x74U));
}

// P1 0x048B0C..0x048B17, animation callback
void CampaignActor::f_048B0C() {
    strike(0x48BA2U);
}

// P1 0x048B18..0x048BA1, animation callback
void CampaignActor::f_048B18() {
    if (u16(u32(strike(0x48BC2U).hit_class)) != 0U) {
        const auto got = spawn(0x48984U, 0x2CU);
        const auto a0 = u32(got.a0);
        const auto carry = got.made;
        if (!carry) return;
        inherit(a0, 0xFFC8U, 0x14U);
        return;
    }
    const auto got_2 = spawn(0x48838U, 0x1DU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (carry_2) inherit(a0_2, 0xFFC8U, 0x14U);
    w8(a0_2 + 0x5BU, byte(0x5BU));
    w32(a0_2 + 0x6CU, lng(0x6CU));
    if (bit(0x13U, 0U)) {
        w8(a0_2 + 0x84U, 0U);
    } else {
        w8(a0_2 + 0x84U, 0x10U);
    }
}

// P1 0x04900E..0x049093, state
void CampaignActor::f_04900E() {
    u32 d0{};
    if (word(0x6CU) == 0U) {
        byte(0x13U) &= 0xFEU;
        d0 = 0x8000U;
    } else {
        byte(0x13U) |= 1U;
        d0 = 0xFFFF8000U;
    }
    lng(0x60U, d0);
    lng(0x74U, u32(word(0x72U)) << 16);
    snap_to_floor();
    lng(0x50U, 0x49486U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    palette(0x9BU, 0U);
    word(0x7AU, u16(difficulty(0xF780EU)));
    lng(0x60U, 0U);
    anim(0x494EAU, 0x100U);
    set(0x49094U);
    f_049094();
}

// P1 0x049094..0x0490CD, state
void CampaignActor::f_049094() {
    f_0492D6();
    tick();
    if (hurt()) set(0x490CEU);
    if (f_049360()) set(0x4916EU);
    if (lng(0x74U) != 0U) {
        f_0492A4();
        return;
    }
    set(0x491CEU);
    f_0492A4();
}

// P1 0x0490CE..0x049101, state
void CampaignActor::f_0490CE() {
    word(0x78U, u16(difficulty(0xF77FCU)));
    const auto v = u16(byte(0x7EU) & 0x1FU);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x494AAU), 0x100U);
    set(0x49102U);
    f_049102();
}

// P1 0x049102..0x049157, state
void CampaignActor::f_049102() {
    f_0492D6();
    tick();
    word(0x78U, word(0x78U) - 1U);
    if (sword(0x78U) <= 0) {
        word(0x78U, u16(difficulty(0xF77FCU)));
        if (f_049412()) set(0x49158U);
    }
    if (f_049360()) set(0x4916EU);
    if (lng(0x74U) != 0U) {
        f_0492A4();
        return;
    }
    set(0x491CEU);
    f_0492A4();
}

// P1 0x049158..0x04916D, state
void CampaignActor::f_049158() {
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (!carry) {
        const auto v = u32(r16(a0 + 0x3CU));
        const auto v_2 = u32(word(0x3CU));
        f_049174(s16(v - v_2) < 0, u16(v) == u16(v_2), overflows_sub<16>(u16(v), u16(v_2)));
        return;
    }
    lng(0x60U, 0U);
    anim(0x497C6U, 0x100U);
    set(0x491A2U);
    f_0491A2();
}

// P1 0x04916E..0x049173, state
void CampaignActor::f_04916E() {
    const auto v = u32(word(0x3CU));
    f_049174(s16(v - 0xA0U) < 0, u16(v) == 0xA0U, overflows_sub<16>(u16(v), 0xA0U));
}

// P1 0x049174..0x0491A1, routine
void CampaignActor::f_049174(bool flag_n, bool flag_z, bool flag_v) {
    if (flag_n != flag_v || flag_z) {
        byte(0x13U) |= 1U;
    } else {
        byte(0x13U) &= 0xFEU;
    }
    lng(0x60U, 0U);
    anim(0x497C6U, 0x100U);
    set(0x491A2U);
    f_0491A2();
}

// P1 0x0491A2..0x0491B9, state
void CampaignActor::f_0491A2() {
    f_0492D6();
    if (!tick()) {
        f_0492A4();
        return;
    }
    set(0x491BAU);
    f_0492A4();
}

// P1 0x0491BA..0x0491CD, state
void CampaignActor::f_0491BA() {
    anim(0x4983CU, 0x100U);
    f_0491EE();
}

// P1 0x0491CE..0x0491ED, state
void CampaignActor::f_0491CE() {
    word(0x7CU, 0x20U);
    word(0x70U, 1U);
    f_0493C0();
    anim(0x4985AU, 0x100U);
    f_0491EE();
}

// P1 0x0491EE..0x04921B, routine
void CampaignActor::f_0491EE() {
    const u32 a0 = f_003400().a0;
    if (s16(r16(a0 + 0x3CU)) <= sword(0x3CU)) {
        byte(0x13U) |= 1U;
    } else {
        byte(0x13U) &= 0xFEU;
    }
    stop();
    set(0x4921CU);
    f_04921C();
}

// P1 0x04921C..0x049235, state
void CampaignActor::f_04921C() {
    collide_surface();
    if (!tick()) {
        f_0492A4();
        return;
    }
    set(0x49236U);
    f_0492A4();
}

// P1 0x049236..0x049271, state
void CampaignActor::f_049236() {
    const auto d0 = u16(difficulty(0xF77EAU));
    const u32 d0_2 = u32(s16(d0)) << 8;
    lng(0x60U, bit(0x13U, 0U) ? d0_2 : 0U - d0_2);
    word(0x78U, 0x1EU);
    anim(0x49892U, 0x100U);
    set(0x49272U);
    f_049272();
}

// P1 0x049272..0x0492A3, state
void CampaignActor::f_049272() {
    f_0492D6();
    tick();
    if (!bit(0x14U, 0U)) {
        f_0492A4();
        return;
    }
    byte(0x14U) |= 8U;
    word(0x78U, word(0x78U) - 1U);
    if (sword(0x78U) > 0) {
        f_0492A4();
        return;
    }
    set(0x492CEU);
    f_0492A4();
}

// P1 0x0492A4..0x0492CD, routine
void CampaignActor::f_0492A4() {
    if (offscreen(0x4949AU, false)) set(0x492CEU);
    if (!offscreen(0x49492U)) return;
    set(0x492CEU);
}

// P1 0x0492CE..0x0492D3, state
void CampaignActor::f_0492CE() {
    leave();
}

// P1 0x0492D6..0x049309, routine
void CampaignActor::f_0492D6() {
    stand();
    if (bit(0x13U, 6U)) {
        slide_surface();
        return;
    }
    fall_surface();
    if (!bit(0x13U, 6U)) return;
    lng(0x30U, 0U);
    lng(0x34U, 0U);
}

// P1 0x04930A..0x049349, animation callback
void CampaignActor::f_04930A() {
    if (!bit(0x13U, 6U)) return;
    f_04934A();
    slide_surface();
    const auto d0 = lng(0x60U);
    lng(0x74U, lng(0x74U) - (s32(d0) >= 0 ? d0 : 0U - d0));
    if (s32(lng(0x74U)) < 0) lng(0x74U, 0U);
    lng(0x60U, 0U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
}

// P1 0x04934A..0x04935F, animation callback
void CampaignActor::f_04934A() {
    const auto d0 = lng(0x60U);
    lng(0x60U, !bit(0x13U, 0U) ? d0 : 0U - d0);
}

// P1 0x049360..0x0493BF, routine
bool CampaignActor::f_049360() {
    u32 a0{};
    bool carry{};
    u8 d0{};
    u32 a0_2{};
    bool carry_2{};
    if (bit(0x14U, 0U)) return true;
    const auto got = f_0032A8(u8(0U));
    a0 = got.a0;
    carry = got.carry;
    if (carry) {
        if (!f_0033A2(0U, 0U, a0, 0x494A2U).carry) {
            d0 = u8(0U);
            goto at_0493B4;
        }
    }
    {
        const auto got_2 = f_0032A8(u8(1U));
        a0_2 = got_2.a0;
        carry_2 = got_2.carry;
    }
    if (!carry_2) return false;
    if (f_0033A2(0U, 0U, a0_2, 0x494A2U).carry) return false;
    d0 = u8(1U);
at_0493B4:
    f_04A48A(d0);
    return true;
}

// P1 0x0493C0..0x0493EF, routine
void CampaignActor::f_0493C0() {
    const u32 a0 = f_049436();
    const auto d0 = u32(s32((word(0x70U) & 7U) << 16) >> 1);
    w32(a0 + 0x34U, 0x30000U);
    w32(a0 + 0x34U, r32(a0 + 0x34U) + d0);
    w32(a0 + 0x30U, bit(0x13U, 0U) ? d0 : 0U - d0);
}

// P1 0x0493F0..0x049411, animation callback
void CampaignActor::f_0493F0() {
    if (sword(0x70U) <= 0) return;
    word(0x7CU, 8U);
    word(0x70U, 1U);
    f_0493C0();
    word(0x70U, 0U);
}

// P1 0x049412..0x049435, routine
bool CampaignActor::f_049412() {
    word(0x7CU, 8U);
    if (sword(0x70U) <= 0) return true;
    f_049436();
    word(0x70U, word(0x70U) - 1U);
    return false;
}

// P1 0x049436..0x049485, routine
u32 CampaignActor::f_049436() {
    const auto d0 = u8(rng());
    const u32 a0 = f_05E520(u16(bit(0x13U, 0U) ? 0xCU : u32(u16(0U - 0xCU))), word(0x7CU), u16(r8(r32(s16(word(0x6EU) << 2) + 0xF7820U) + (d0 & 7U)) & 0x7FU), word(0x7AU), u8(0U));
    w8(a0 + 0x1CU, 0x18U);
    w8(a0 + 0x1DU, 0x18U);
    return a0;
}

// P1 0x0498F2..0x0498F9, state
void CampaignActor::f_0498F2() {
    f_04A55C();
    anim(0x4A720U, 0x100U);
    set(0x49936U);
    f_049936();
}

// P1 0x049908..0x04990F, state
void CampaignActor::f_049908() {
    f_04A55C();
    const auto v = u32(word(0x6EU));
    const auto d0 = u16(u16(v) < 4U ? u32(u16(v)) : 3U);
    word(0x6EU, d0);
    lng(0x50U, r32(s16(d0 << 2) + 0x4A6F0U));
    while (ok) {
        const auto got = spawn(0x4A334U, 0x1DU);
        const auto a0 = u32(got.a0);
        const auto carry = got.made;
        if (carry) inherit(a0, 0U, 0U);
        w16(a0 + 0x6EU, word(0x6EU));
        const auto v_2 = u32(word(0x6EU));
        word(0x6EU, v_2 - 1U);
        if (u16(v_2) < 1U) break;
    }
    anim(0x4A7AAU, 0x100U);
    set(0x499E6U);
    f_0499E6();
}

// P1 0x049910..0x049917, state
void CampaignActor::f_049910() {
    f_04A55C();
    f_049A40();
}

// P1 0x049918..0x04991F, state
void CampaignActor::f_049918() {
    f_04A55C();
    f_049ACC();
}

// P1 0x049936..0x049953, state
void CampaignActor::f_049936() {
    f_04A5C4();
    tick();
    if (!hurt()) {
        f_04A0C4();
        return;
    }
    set(0x49954U);
    f_04A0C4();
}

// P1 0x049954..0x049969, state
void CampaignActor::f_049954() {
    anim(0x4A77CU, 0x100U);
    set(0x4996AU);
    f_04996A();
}

// P1 0x04996A..0x049981, state
void CampaignActor::f_04996A() {
    f_04A5C4();
    if (!tick()) {
        f_04A0C4();
        return;
    }
    set(0x49ACCU);
    f_04A0C4();
}

// P1 0x0499E6..0x049A05, state
void CampaignActor::f_0499E6() {
    refresh();
    tick();
    if (!hurt()) {
        f_04A0C4();
        return;
    }
    set(0x49A06U);
    f_04A0C4();
}

// P1 0x049A06..0x049A1B, state
void CampaignActor::f_049A06() {
    anim(0x4A830U, 0x100U);
    set(0x49A1CU);
    f_049A1C();
}

// P1 0x049A1C..0x049A3F, state
void CampaignActor::f_049A1C() {
    f_04A5C4();
    if (!bit(0x13U, 6U)) {
        tick();
        f_04A0C4();
        return;
    }
    stop();
    set(0x49ACCU);
    tick();
    f_04A0C4();
}

// P1 0x049A40..0x049A55, state
void CampaignActor::f_049A40() {
    anim(0x4A906U, 0x100U);
    set(0x49A56U);
    f_049A56();
}

// P1 0x049A56..0x049A73, state
void CampaignActor::f_049A56() {
    f_04A5C4();
    tick();
    if (!hurt()) {
        f_04A0C4();
        return;
    }
    set(0x49A74U);
    f_04A0C4();
}

// P1 0x049A74..0x049A8F, state
void CampaignActor::f_049A74() {
    stop();
    anim(0x4AA2EU, 0x100U);
    set(0x49A90U);
    f_049A90();
}

// P1 0x049A90..0x049ACB, state
void CampaignActor::f_049A90() {
    collide_surface();
    if (!tick()) {
        f_04A0C4();
        return;
    }
    const auto got = spawn(0x4A2ECU, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0U);
    set(0x49ACCU);
    f_04A0C4();
}

// P1 0x049ACC..0x049AF3, state
void CampaignActor::f_049ACC() {
    release_palettes();
    palette(0x381U, 0U);
    palette(0x3FAU, 0U);
    byte(0x12U) = byte(0x17U);
    f_049AF4();
}

// P1 0x049AF4..0x049B35, state
void CampaignActor::f_049AF4() {
    lng(0x50U, 0x4A654U);
    byte(0x58U) = 0U;
    byte(0x14U) &= 0x7FU;
    const auto v = u32(word(0x6CU));
    u16 d0{};
    if (u16(v) == 0U) {
        d0 = u16(0xFU);
    } else {
        if (u8(v) != 1U) {
            byte(0x13U) |= 1U;
        } else {
            byte(0x13U) &= 0xFEU;
        }
        d0 = u16(0x7FFFU);
    }
    word(0x76U, d0);
    f_049B36();
}

// P1 0x049B36..0x049B61, state
void CampaignActor::f_049B36() {
    anim(0x4AA9AU, 0x100U);
    lng(0x60U, bit(0x13U, 0U) ? 0x18000U : 0xFFFE8000U);
    set(0x49B62U);
    f_049B62();
}

// P1 0x049B62..0x049BE9, state
void CampaignActor::f_049B62() {
    if (bit(0x82U, 0U)) {
        stand();
    } else {
        f_04A5C4();
        if (bit(0x13U, 6U)) {
            if (bit(0x14U, 0U)) set(0x49C36U);
            if (byte(0x6CU) == 0U) {
                const auto v = u32(word(0x76U));
                word(0x76U, v - 1U);
                if (u16(v) < 1U) set(0x49C36U);
            }
        } else {
            set(0x49BEAU);
        }
    }
    const auto got = f_0873F2();
    const u16 d0 = got.d0;
    const u8 d1 = got.d1;
    if (s16(d0) < 0) {
        tick();
        f_04A0AE();
        return;
    }
    byte(0x80U) = u8(d0);
    if ((d1 & 1U) != 0U) set(0x49E82U);
    if ((d1 & 2U) == 0U) {
        tick();
        f_04A0AE();
        return;
    }
    set(0x49FE6U);
    tick();
    f_04A0AE();
}

// P1 0x049BEA..0x049C0F, state
void CampaignActor::f_049BEA() {
    lng(0x50U, 0x4A654U);
    anim(0x4A834U, 0x100U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    set(0x49C10U);
    f_049C10();
}

// P1 0x049C10..0x049C35, state
void CampaignActor::f_049C10() {
    fall_surface();
    f_003094();
    if (!bit(0x13U, 6U)) {
        tick();
        f_04A0AE();
        return;
    }
    set(0x49B36U);
    tick();
    f_04A0AE();
}

// P1 0x049C36..0x049C4F, state
void CampaignActor::f_049C36() {
    lng(0x60U, 0U);
    anim(0x4AB18U, 0x100U);
    set(0x49C50U);
    f_049C50();
}

// P1 0x049C50..0x049C6D, state
void CampaignActor::f_049C50() {
    f_04A5C4();
    if (!tick()) {
        f_04A0AE();
        return;
    }
    word(0x76U, 0x1EU);
    set(0x49B36U);
    f_04A0AE();
}

// P1 0x049C6E..0x049CEB, state
void CampaignActor::f_049C6E() {
    sound(0x113AU);
    f_04A446(byte(0x7FU));
    lng(0x50U, 0U);
    anim(0x4AA9AU, 0x100U);
    u16 d0{};
    if (!bit(0x82U, 0U)) {
        if (sword(0x3CU) <= 0xC0) {
            byte(0x13U) &= 0xFEU;
            lng(0x60U, 0x70000U);
        } else {
            byte(0x13U) |= 1U;
            lng(0x60U, 0xFFF90000U);
        }
        d0 = u16(4U);
    } else {
        byte(0x13U) |= 1U;
        lng(0x60U, 0xFFF00000U);
        d0 = u16(5U);
    }
    word(0x76U, d0);
    set(0x49CECU);
    f_049CEC();
}

// P1 0x049CEC..0x049D1F, state
void CampaignActor::f_049CEC() {
    f_04A5C4();
    tick();
    const auto v = u32(word(0x76U));
    word(0x76U, v - 1U);
    if (u16(v) != 1U) {
        f_04A0C4();
        return;
    }
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    if (sword(0x72U) >= 0) {
        set(0x49D20U);
        f_04A0C4();
        return;
    }
    set(0x49D80U);
    f_04A0C4();
}

// P1 0x049D20..0x049D67, state
void CampaignActor::f_049D20() {
    const auto got = f_0032A8(byte(0x7FU));
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) {
        if (sword(0x3CU) <= s16(r16(a0 + 0x3CU))) {
            byte(0x13U) |= 1U;
        } else {
            byte(0x13U) &= 0xFEU;
        }
    }
    anim(0x4AB34U, 0x100U);
    lng(0x30U, 0U);
    lng(0x60U, 0U);
    set(0x49D68U);
    f_049D68();
}

// P1 0x049D68..0x049D7F, state
void CampaignActor::f_049D68() {
    f_04A5C4();
    if (!tick()) {
        f_04A0C4();
        return;
    }
    set(0x49D80U);
    f_04A0C4();
}

// P1 0x049D80..0x049DAD, state
void CampaignActor::f_049D80() {
    const auto got = f_0032A8(byte(0x7FU));
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (!carry) {
        f_049DB4();
        return;
    }
    if (sword(0x3CU) <= s16(r16(a0 + 0x3CU))) {
        byte(0x13U) |= 1U;
        f_049DB4();
        return;
    }
    byte(0x13U) &= 0xFEU;
    f_049DB4();
}

// P1 0x049DAE..0x049DB3, state
void CampaignActor::f_049DAE() {
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    f_049DB4();
}

// P1 0x049DB4..0x049DCD, state
void CampaignActor::f_049DB4() {
    anim(0x4AEFEU, 0x100U);
    lng(0x60U, 0U);
    set(0x49DCEU);
    f_049DCE();
}

// P1 0x049DCE..0x049E0D, state
void CampaignActor::f_049DCE() {
    f_04A5C4();
    if (!tick()) {
        f_04A0C4();
        return;
    }
    set(0x49E0EU);
    if (word(0x72U) != 0xFFFEU) {
        f_04A0C4();
        return;
    }
    const auto got = f_0032A8(byte(0x7FU));
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (!carry) {
        f_04A0C4();
        return;
    }
    word(0x72U, 0xFFFFU);
    lng(0x74U, a0);
    set(0x484BCU);
}

// P1 0x049E0E..0x049E31, state
void CampaignActor::f_049E0E() {
    anim(0x4AEA8U, 0x100U);
    byte(0x13U) &= 0xFEU;
    lng(0x60U, 0xFFFC0000U);
    set(0x49E32U);
    f_049E32();
}

// P1 0x049E32..0x049E4F, state
void CampaignActor::f_049E32() {
    f_04A5C4();
    tick();
    if (!bit(0x14U, 0U)) {
        f_04A0C4();
        return;
    }
    set(0x49E50U);
    f_04A0C4();
}

// P1 0x049E50..0x049E61, state
void CampaignActor::f_049E50() {
    word(0x76U, 0x1EU);
    byte(0x14U) |= 8U;
    set(0x49E62U);
    f_049E62();
}

// P1 0x049E62..0x049E81, state
void CampaignActor::f_049E62() {
    f_04A5C4();
    tick();
    word(0x76U, word(0x76U) - 1U);
    if (sword(0x76U) > 0) {
        f_04A0C4();
        return;
    }
    set(0x4A0DAU);
    f_04A0C4();
}

// P1 0x049E82..0x049E9D, state
void CampaignActor::f_049E82() {
    stop();
    anim(0x4AC2CU, 0x100U);
    set(0x49E9EU);
    f_049E9E();
}

// P1 0x049E9E..0x049EBF, state
void CampaignActor::f_049E9E() {
    word(0x34U, 0U);
    f_0874D8(byte(0x80U));
    if (!tick()) {
        f_04A0AE();
        return;
    }
    set(0x49EC0U);
    f_04A0AE();
}

// P1 0x049EC0..0x049EDD, state
void CampaignActor::f_049EC0() {
    anim(0x4AC42U, 0x100U);
    lng(0x34U, 0x15500U);
    set(0x49EDEU);
    f_049EDE();
}

// P1 0x049EDE..0x049F23, state
void CampaignActor::f_049EDE() {
    const u16 d0 = f_0874D8(byte(0x80U));
    if (s16(d0) >= 0) {
        if (d0 < 0x24U) set(0x49F24U);
    } else {
        set(0x49AF4U);
    }
    if (!tick()) {
        f_04A0AE();
        return;
    }
    anim(0x4AC42U, 0x100U);
    f_04A0AE();
}

// P1 0x049F24..0x049F3F, state
void CampaignActor::f_049F24() {
    stop();
    anim(0x4ACBCU, 0x100U);
    set(0x49F40U);
    f_049F40();
}

// P1 0x049F40..0x049F59, state
void CampaignActor::f_049F40() {
    collide_surface();
    if (!tick()) {
        f_04A0AE();
        return;
    }
    set(0x49F5AU);
    f_04A0AE();
}

// P1 0x049F5A..0x049F8D, state
void CampaignActor::f_049F5A() {
    byte(0x7EU) = 0xCU;
    anim(0x4AD64U, 0x100U);
    lng(0x34U, 0x4CCCCU);
    lng(0x7AU, 0xFFFF0A3EU);
    lng(0x30U, 0xFFFE6667U);
    set(0x49F8EU);
    f_049F8E();
}

// P1 0x049F8E..0x049FBD, state
void CampaignActor::f_049F8E() {
    const auto d0 = lng(0x30U);
    if (d0 != 0U) {
        const auto d0_2 = u32(s32(d0) >> 4);
        const auto d1 = u32(s8(d0_2 == 0U ? 0xFFU : 0U));
        lng(0x30U, lng(0x30U) - ((d0_2 ^ d1) - d1));
    }
    byte(0x7EU) = u8(byte(0x7EU) - 1U);
    if (s8(byte(0x7EU)) > 0) {
        f_049FBE();
        return;
    }
    lng(0x30U, 0U);
    set(0x49FBEU);
    f_049FBE();
}

// P1 0x049FBE..0x049FE5, state
void CampaignActor::f_049FBE() {
    lng(0x34U, lng(0x34U) + lng(0x7AU));
    collide_surface();
    tick();
    if (!bit(0x13U, 6U)) {
        f_04A0AE();
        return;
    }
    set(0x49AF4U);
    f_04A0AE();
}

// P1 0x049FE6..0x04A001, state
void CampaignActor::f_049FE6() {
    stop();
    anim(0x4AD70U, 0x100U);
    set(0x4A002U);
    f_04A002();
}

// P1 0x04A002..0x04A01F, state
void CampaignActor::f_04A002() {
    f_0874D8(byte(0x80U));
    if (!tick()) {
        f_04A0AE();
        return;
    }
    set(0x4A020U);
    f_04A0AE();
}

// P1 0x04A020..0x04A03D, state
void CampaignActor::f_04A020() {
    anim(0x4AE18U, 0x100U);
    lng(0x34U, 0xFFFEAB00U);
    set(0x4A03EU);
    f_04A03E();
}

// P1 0x04A03E..0x04A079, state
void CampaignActor::f_04A03E() {
    const u16 d0 = f_0874D8(byte(0x80U));
    if (tick()) set(0x4A020U);
    if (s16(d0) < 0) set(0x49BEAU);
    if (bit(0x13U, 6U)) {
        f_04A0AE();
        return;
    }
    set(0x4A07AU);
    f_04A0AE();
}

// P1 0x04A07A..0x04A095, state
void CampaignActor::f_04A07A() {
    stop();
    anim(0x4AE92U, 0x100U);
    set(0x4A096U);
    f_04A096();
}

// P1 0x04A096..0x04A0AD, state
void CampaignActor::f_04A096() {
    f_04A5C4();
    if (!tick()) {
        f_04A0AE();
        return;
    }
    set(0x49AF4U);
    f_04A0AE();
}

// P1 0x04A0AE..0x04A0C3, routine
void CampaignActor::f_04A0AE() {
    const auto got = f_04A4E0(0x4A6E8U);
    const u8 d0 = got.d0;
    const auto carry = got.carry;
    if (!carry) {
        f_04A0C4();
        return;
    }
    byte(0x7FU) = d0;
    set(0x49C6EU);
    f_04A0C4();
}

// P1 0x04A0C4..0x04A0D9, routine
void CampaignActor::f_04A0C4() {
    if (!offscreen(0x4A6D8U, false)) return;
    set(0x4A0DAU);
}

// P1 0x04A0DA..0x04A0DF, state
void CampaignActor::f_04A0DA() {
    leave();
}

// P1 0x04A0E2..0x04A0EB, state
void CampaignActor::f_04A0E2() {
    word(0x7AU, 1U);
    f_04A0FA();
}

// P1 0x04A0F6..0x04A0F9, state
void CampaignActor::f_04A0F6() {
    word(0x7AU, 0U);
    f_04A0FA();
}

// P1 0x04A0FA..0x04A13F, routine
void CampaignActor::f_04A0FA() {
    const auto v = u16((word(0x6CU) & 3U) << 2);
    lng(0x50U, r32(s16(v) + 0x4A700U));
    word(0x7CU, r16(s16(v) + 0x4A710U));
    word(0x7EU, r16(s16(v) + 0x4A712U));
    word(0x4EU, word(0x70U));
    if (word(0x6EU) != 0U) {
        set(0x4A140U);
        f_04A140();
        return;
    }
    word(0x6EU, u16(random(3U)));
    set(0x4A140U);
    f_04A140();
}

// P1 0x04A140..0x04A15F, state
void CampaignActor::f_04A140() {
    refresh();
    hurt();
    byte(0x58U) = 0U;
    if (!bit(0x14U, 7U)) {
        f_04A160();
        return;
    }
    set(0x4A208U);
    f_04A160();
}

// P1 0x04A160..0x04A175, routine
void CampaignActor::f_04A160() {
    if (!offscreen(0x4A6E0U, false)) return;
    set(0x4A0DAU);
}

// P1 0x04A208..0x04A213, state
void CampaignActor::f_04A208() {
    word(0x78U, word(0x6EU));
    set(0x4A214U);
    f_04A214();
}

// P1 0x04A214..0x04A2EB, state
void CampaignActor::f_04A214() {
    refresh();
    if (sword(0x6EU) <= 0) {
        set(0x4A0DAU);
        f_04A160();
        return;
    }
    if (sword(0x78U) <= 1) {
        word(0x80U, 0U);
        word(0x82U, 4U);
    } else {
        const auto v = u32(word(0x7CU));
        u16 d0{};
        if (u16(v) == 0U) {
            d0 = u16(v);
        } else {
            const auto d0_2 = u16(random(u16(v)));
            d0 = d0_2;
        }
        word(0x80U, d0 - (sword(0x7CU) >> 1));
        const auto v_2 = u32(word(0x7EU));
        u16 d0_3{};
        if (u16(v_2) == 0U) {
            d0_3 = u16(v_2);
        } else {
            const auto d0_4 = u16(random(u16(v_2)));
            d0_3 = d0_4;
        }
        word(0x82U, d0_3 - (sword(0x7EU) >> 1));
    }
    word(0x6EU, word(0x6EU) - 1U);
    if (word(0x7AU) != 0U) {
        f_05E520(word(0x80U), word(0x82U), word(0x72U), word(0x74U), u8(0U));
    } else {
        const auto got = spawn(0x49918U, 0x1DU);
        const auto a0 = u32(got.a0);
        const auto carry = got.made;
        if (carry) inherit(a0, 0U, 0U);
        w16(a0 + 0x28U, r16(a0 + 0x28U) + word(0x80U));
        w16(a0 + 0x2CU, r16(a0 + 0x2CU) + word(0x82U));
        w16(a0 + 0x72U, word(0x72U));
        w16(a0 + 0x74U, word(0x74U));
        w16(a0 + 0x6CU, word(0x76U));
    }
    f_04A160();
}

// P1 0x04A2EC..0x04A31B, state
void CampaignActor::f_04A2EC() {
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    palette(0x382U, 0U);
    anim(0x4AA52U, 0x100U);
    set(0x4A31CU);
    f_04A31C();
}

// P1 0x04A31C..0x04A333, state
void CampaignActor::f_04A31C() {
    refresh();
    if (!tick()) return;
    set(0x4A0DAU);
}

// P1 0x04A334..0x04A369, state
void CampaignActor::f_04A334() {
    palette(0x382U, 0U);
    word(0x1EU, word(0x1EU) - 1U);
    word(0x1CU, r16(lng(0xCU) + 0x1CU));
    const auto v = u16(word(0x6EU) << 4);
    f_003076(u16(0U), u16(v + (v + v)));
    set(0x4A36AU);
    f_04A36A();
}

// P1 0x04A36A..0x04A3A1, state
void CampaignActor::f_04A36A() {
    refresh();
    draw_at(r32(lng(0xCU) + 0x76U), 0U);
    if (r8(lng(0xCU) + 0x58U) != 0U) set(0x4A3B8U);
    if (f_0022C2().carry) {
        f_04A3A2();
        return;
    }
    set(0x4A0DAU);
    f_04A3A2();
}

// P1 0x04A3A2..0x04A3B7, routine
void CampaignActor::f_04A3A2() {
    if (!offscreen(0x4A6D8U, false)) return;
    set(0x4A0DAU);
}

// P1 0x04A3B8..0x04A3F5, state
void CampaignActor::f_04A3B8() {
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    if (word(0x6EU) != 0U) {
        anim(0x4A8D2U, 0x100U);
        set(0x4A3F6U);
        f_04A3F6();
        return;
    }
    anim(0x4A88AU, 0x100U);
    set(0x4A3F6U);
    f_04A3F6();
}

// P1 0x04A3F6..0x04A40D, state
void CampaignActor::f_04A3F6() {
    refresh();
    if (!tick()) {
        f_04A3A2();
        return;
    }
    leave();
}

// P1 0x04A40E..0x04A417, routine
void CampaignActor::f_04A40E() {
    f_04A41E();
    f_04A432();
}

// P1 0x04A418..0x04A41D, routine
void CampaignActor::f_04A418(u8 d0) {
    if (d0 != 0U) {
        f_04A432();
        return;
    }
    f_04A41E();
}

// P1 0x04A41E..0x04A431, routine
void CampaignActor::f_04A41E() {
    w16(0x105BDAU, 0U);
    w8(0x105BDCU, 0U);
    w8(0x105BDDU, 0U);
}

// P1 0x04A432..0x04A445, routine
void CampaignActor::f_04A432() {
    w16(0x105BDEU, 0U);
    w8(0x105BE0U, 0U);
    w8(0x105BE1U, 0U);
}

// P1 0x04A446..0x04A489, routine
void CampaignActor::f_04A446(u8 d0) {
    if (!f_0032A8(d0).carry) return;
    const auto flag = d0 != 0U;
    const u32 a1 = flag ? 0x105BDEU : 0x105BDAU;
    const u32 a2 = flag ? 0x105BE1U : 0x105BDDU;
    w16(a1, r16(a1) + 1U);
    if (word(0x72U) != 0xFFFEU) return;
    w8(a2, r8(a2) + 1U);
}

// P1 0x04A48A..0x04A4C3, routine
void CampaignActor::f_04A48A(u8 d0) {
    if (!f_0032A8(d0).carry) return;
    const auto flag = d0 != 0U;
    const u32 a1 = flag ? 0x105BDEU : 0x105BDAU;
    const u32 a2 = flag ? 0x105BE0U : 0x105BDCU;
    w16(a1, r16(a1) + 1U);
    w8(a2, r8(a2) + 1U);
}

// P1 0x04A4C4..0x04A4DF, routine
bool CampaignActor::f_04A4C4(u32 a0, u32 a1) {
    if ((r8(a0 + 0x14U) & 0x80U) != 0U) return false;
    return !f_0033A2(0U, 0U, a0, a1).carry;
}

// P1 0x04A4E0..0x04A55B, routine
auto CampaignActor::f_04A4E0(u32 a1) -> R04A4E0 {
    if (f_08FB00()) return {0, false};
    const auto got = f_0032A8(u8(0U));
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    u32 kept{};
    if (!carry) {
        kept = 0xFFFFFFFFU;
    } else {
        const auto carry_2 = f_04A4C4(a0, a1);
        if (!carry_2) {
            kept = 0xFFFFFFFFU;
        } else {
            kept = a0;
        }
    }
    const auto got_2 = f_0032A8(u8(1U));
    const u32 a0_2 = got_2.a0;
    const auto carry_3 = got_2.carry;
    u32 kept_2{};
    if (!carry_3) {
        kept_2 = kept;
    } else {
        const auto carry_4 = f_04A4C4(a0_2, a1);
        if (!carry_4) {
            kept_2 = kept;
        } else {
            kept_2 = s32(kept) < 0 || r16(a0_2 + 0x3CU) >= r16(kept + 0x3CU) ? a0_2 : kept;
        }
    }
    if (s32(kept_2) < 0) return {0, false};
    return {u8(kept_2 == 0x101494U ? 0U : 1U), true};
}

// P1 0x04A55C..0x04A5C3, routine
void CampaignActor::f_04A55C() {
    if (word(0x70U) != 0U) byte(0x13U) |= 1U;
    if (word(0x6CU) == 3U) word(0x6CU, u16(random(3U)));
    stop();
    collide_surface();
    palette(0x382U, 0U);
    palette(0x3FAU, 0U);
    byte(0x12U) = byte(0x17U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    water_wake(1U);
}

// P1 0x04A5C4..0x04A5F7, routine
void CampaignActor::f_04A5C4() {
    if (bit(0x13U, 6U)) {
        slide_surface();
        return;
    }
    fall_surface();
    f_003094();
    if (!bit(0x13U, 6U)) return;
    lng(0x30U, 0U);
    lng(0x34U, 0U);
}

// P1 0x04A614..0x04A653, animation callback
void CampaignActor::f_04A614() {
    if (word(0x72U) == 0xFFFFU) return;
    const u32 a0 = f_05E520(u16(0U), u16(0U), word(0x72U), word(0x74U), u8(0U));
    sweep_child(a0, 0U, u16(bit(0x13U, 0U) ? 0x10U : u32(u16(0U - 0x10U))), 8U);
}

// P1 0x04D1C0..0x04D225, animation callback
void CampaignActor::f_04D1C0(u32 a0) {
    const auto a0_2 = u32(spawn(0x4D22EU, 0x2CU, 0x1013ECU).a0);
    w8(a0_2 + 0x5BU, byte(0x5BU));
    const auto v = r16(a0);
    const auto v_2 = r16(a0 + 2U);
    w32(a0_2 + 0x6CU, r32(a0 + 8U));
    place(a0_2, !bit(0x13U, 0U) ? v : u16(0U - v), !bit(0x13U, 1U) ? v_2 : u16(0U - v_2));
    f_002F9C(a0_2);
    f_002A18(u16(0x100U), a0_2 + 0x20U, r32(a0 + 4U));
}

// P1 0x04D22E..0x04D24F, state
void CampaignActor::f_04D22E() {
    palette(0x363U, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    set(0x4D250U);
}

// P1 0x04D250..0x04D265, state
void CampaignActor::f_04D250() {
    refresh();
    strike(lng(0x6CU));
    set(0x4D266U);
    f_04D266();
}

// P1 0x04D266..0x04D28B, state
void CampaignActor::f_04D266() {
    if (tick()) {
        leave();
        return;
    }
    if (!offscreen(0x4D226U, false)) return;
    leave();
}

// P1 0x04D29C..0x04D333, state
void CampaignActor::f_04D29C() {
    sound(0x10F5U);
    word(0x64U, 0xE000U);
    word(0x1EU, 0xE000U);
    byte(0x13U) |= 0x20U;
    palette(0x37CU, 0U);
    if ((byte(0x6CU) & 0x7FU) != 0U) {
        lng(0x74U, 0x4D180U);
        anim(0x4CF02U, 0x100U);
        if (s8(byte(0x6CU)) < 0) byte(0x13U) |= 2U;
    } else {
        lng(0x74U, 0x4D170U);
        anim(0x4CF3EU, 0x100U);
        lng(0x7CU, 0xFFFF0000U);
        lng(0x80U, 0U);
    }
    lng(0x34U, 0U);
    word(0x72U, 0U);
    set(0x4D334U);
}

// P1 0x04D334..0x04D487, state
void CampaignActor::f_04D334() {
    const auto got = strike(lng(0x74U));
    const auto a0 = u32(got.target);
    const u32 v = byte(0x6CU) & 0x7FU;
    if (u8(v) != 0U) {
        lng(0x30U, lng(0x30U) + (s32((a0 == 0U ? 0U : u32(s32(r32(a0 + 0x3CU) - lng(0x3CU)) >> 2)) - lng(0x30U)) >> 6));
    } else {
        u32 d0_2{};
        if (a0 == 0U) {
            d0_2 = got.miss_d0;     // the hit test's D0; zero with the box 0x04D170 that a level rocket has
        } else {
            const u16 d1 = f_0035C8(a0).d1;
            d0_2 = u32(s32(((u32(d1) << 16) | r16(a0 + 0x42U)) - lng(0x40U)) >> 2);
        }
        lng(0x34U, lng(0x34U) + ((s32(d0_2 - lng(0x34U)) >> 6) + lng(0x7CU)));
        lng(0x80U, lng(0x80U) + lng(0x7CU));
        lng(0x7CU, lng(0x7CU) - (s32((s32(lng(0x80U)) >> 1) + lng(0x7CU)) >> 2));
    }
    if ((byte(0x6CU) & 0x7FU) != 0U) {
        lng(0x34U, lng(0x34U) + (!bit(0x13U, 1U) ? 0x6000U : 0xFFFFA000U));
    } else {
        lng(0x30U, lng(0x30U) + (!bit(0x13U, 0U) ? 0x6000U : 0xFFFFA000U));
    }
    collide_surface();
    if (bit(0x13U, 7U) && (!bit(0x13U, 6U) || s32(lng(0x7CU)) >= 0)) {
        f_04D488();
        return;
    }
    tick();
    if (u8(strike((byte(0x6CU) & 0x7FU) != 0U ? 0x4D160U : 0x4D150U).hit_class) != 0U) set(0x4D488U);
    if (offscreen(0x4D28CU, false)) {
        f_09295C(word(0x6EU), u8(1U));
        leave();
        return;
    }
    const auto v_2 = u32(byte(0x72U));
    byte(0x72U) = u8(v_2 - 0x70U);
    if (u8(v_2) >= 0x70U) return;
    const auto a0_2 = u32(spawn(0x4D6C2U, 0x2CU).a0);
    place(a0_2, 0U, 0U);
}

// P1 0x04D488..0x04D4CB, state
void CampaignActor::f_04D488() {
    f_09295C(word(0x6EU), u8(1U));
    if ((byte(0x6CU) & 0x7FU) != 0U) {
        anim(0x4D036U, 0x100U);
        set(0x4D4CCU);
        f_04D4CC();
        return;
    }
    anim(0x4CFF6U, 0x100U);
    set(0x4D4CCU);
    f_04D4CC();
}

// P1 0x04D4CC..0x04D4E3, state
void CampaignActor::f_04D4CC() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x04D4E4..0x04D56F, state
void CampaignActor::f_04D4E4() {
    sound(0x10F5U);
    lng(0x74U, 0x4D140U);
    anim(0x4CCF0U, 0x100U);
    byte(0x13U) |= 0x20U;
    palette(0x202U, 0U);
    byte(0x13U) &= 0xFEU;
    lng(0x60U, 0x40000U);
    const auto got = polar(0x20000U, byte(0x6CU));
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0);
    lng(0x34U, d1);
    word(0x72U, 0U);
    const auto d0_2 = u16(rng());
    word(0x86U, (d0_2 & 0xFFFU) - 0x800U + (s16(0x4000U - word(0x6CU)) >> 4));
    word(0x84U, word(0x6CU));
    set(0x4D570U);
}

// P1 0x04D570..0x04D685, state
void CampaignActor::f_04D570() {
    const auto a0 = u32(strike(lng(0x74U)).target);
    if (a0 != 0U) byte(0x84U) = f_0035B0(a0);
    word(0x86U, word(0x86U) + (s16((s16(word(0x84U) - word(0x6CU)) >> 2) - word(0x86U)) >> 3));
    const auto v = word(0x86U);
    word(0x6CU, word(0x6CU) + v);
    const auto v_2 = byte(0x6CU);
    byte(0x88U) = u8(((s8(v_2) >> 3) + ((v_2 & 4U) != 0U ? 1U : 0U)) & 0x1FU);
    word(0x70U, ((v & 0xFF00U) | byte(0x6CU)) + 0x80U);
    const auto d0 = lng(0x60U);
    lng(0x60U, d0 + 0x4000U);
    const auto got = polar(d0 + 0x4000U, byte(0x6CU));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, lng(0x30U) + (s32(d0_2 - lng(0x30U)) >> 4));
    lng(0x34U, lng(0x34U) + (s32(d1 - lng(0x34U)) >> 4));
    collide_surface();
    tick();
    if (bit(0x13U, 7U)) set(0x4D686U);
    if (u8(strike(0x4D130U).hit_class) != 0U) set(0x4D686U);
    if (offscreen(0x4D294U, false)) {
        f_09295C(word(0x6EU), u8(1U));
        leave();
        return;
    }
    const auto v_3 = u32(byte(0x72U));
    byte(0x72U) = u8(v_3 - 0x70U);
    if (u8(v_3) >= 0x70U) {
        f_0785CA();
        return;
    }
    const auto a0_2 = u32(spawn(0x4D6C2U, 0x2CU).a0);
    const auto got_2 = polar(0xFFF00000U, byte(0x6CU));
    const auto d0_3 = u32(got_2.x);
    const auto d1_2 = u32(got_2.y);
    place(a0_2, u16(d0_3 >> 16), u16(d1_2 >> 16));
    f_0785CA();
}

// P1 0x04D686..0x04D6A9, state
void CampaignActor::f_04D686() {
    f_09295C(word(0x6EU), u8(1U));
    anim(0x4D076U, 0x100U);
    set(0x4D6AAU);
    f_04D6AA();
}

// P1 0x04D6AA..0x04D6C1, state
void CampaignActor::f_04D6AA() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x04D6C2..0x04D76B, state
void CampaignActor::f_04D6C2() {
    palette(0x37CU, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    anim(0x4D08EU, 0x100U);
    const auto a0 = lng(0xCU);
    lng(0x30U, u32(s32(r32(a0 + 0x30U)) >> 1));
    lng(0x34U, u32(s32(r32(a0 + 0x34U)) >> 1));
    const auto got = polar(0x2000U, r8(a0 + 0x70U));
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto a0_2 = lng(0xCU);
    const u32 d1_2 = (r8(a0_2 + 0x13U) & 2U) == 0U ? d1 : 0U - d1;
    lng(0x6CU, (r8(a0_2 + 0x13U) & 1U) == 0U ? d0 : 0U - d0);
    lng(0x70U, d1_2);
    const auto d0_2 = u16(rng());
    if (s16(d0_2) < 0) byte(0x13U) |= 1U;
    lng(0x30U, lng(0x30U) + (s16(d0_2) >> 2));
    rng();
    lng(0x34U, lng(0x34U) + d1_2);
    refresh();
    set(0x4D76CU);
}

// P1 0x04D76C..0x04D7AB, state
void CampaignActor::f_04D76C() {
    const auto a0 = lng(4U);
    lng(0x30U, lng(0x30U) + ((s32(r32(a0 + 0x3CU) - lng(0x3CU)) >> 8) + lng(0x6CU)));
    lng(0x34U, lng(0x34U) + ((s32(r32(a0 + 0x40U) - lng(0x40U)) >> 8) + lng(0x70U)));
    advance();
    if (!tick()) return;
    leave();
}

// P1 0x04D8E4..0x04D961, state
void CampaignActor::f_04D8E4() {
    sound(0x10F6U);
    word(0x64U, 0x1110U);
    word(0x1EU, 0x1110U);
    palette(0x39BU, 0U);
    if (r16(0x10C31EU) == 5U && r16(0x10C320U) == 0U) front_layer();
    if ((byte(0x6CU) & 0x7FU) != 0U) {
        anim(0x4D830U, 0x100U);
        set(0x4D962U);
        return;
    }
    anim(0x4D7ACU, 0x100U);
    set(0x4D962U);
}

// P1 0x04D962..0x04D9AD, state
void CampaignActor::f_04D962() {
    refresh();
    u32 a0{};
    if ((byte(0x6CU) & 0x7FU) != 0U) {
        if (s8(byte(0x6CU)) < 0) {
            byte(0x13U) = u8(byte(0x13U) ^ 2U);
            a0 = 0x4D8D4U;
        } else {
            a0 = 0x4D8C4U;
        }
    } else {
        a0 = 0x4D8B4U;
    }
    strike(a0);
    f_085E4A(u8(0xFFU));
    set(0x4D9AEU);
    f_04D9BC();
}

// P1 0x04D9AE..0x04D9BB, state
void CampaignActor::f_04D9AE() {
    f_085E4A(u8(0U));
    set(0x4D9BCU);
    f_04D9BC();
}

// P1 0x04D9BC..0x04D9F5, state
void CampaignActor::f_04D9BC() {
    lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 3));
    lng(0x34U, lng(0x34U) - (s32(lng(0x34U)) >> 3));
    advance();
    if (!tick()) return;
    f_09295C(word(0x6EU), u8(0U));
    leave();
}

// P1 0x04DE32..0x04DED3, state
void CampaignActor::f_04DE32() {
    sound(0x10F3U);
    word(0x64U, 0x1110U);
    word(0x1EU, 0x1110U);
    byte(0x13U) |= 0x20U;
    palette(0x384U, 0U);
    anim(0x4D9F6U, 0x100U);
    if ((byte(0x6CU) & 0x7FU) != 0U) {
        u32 d0{};
        if (s8(byte(0x6CU)) >= 0) {
            d0 = 0xC0000U;
        } else {
            byte(0x13U) |= 2U;
            d0 = 0xFFF40000U;
        }
        lng(0x34U, d0);
    } else {
        const auto v = byte(0x13U);
        lng(0x34U, 0U);
        lng(0x30U, lng(0x30U) + ((v & 1U) == 0U ? 0xC0000U : 0xFFF40000U));
    }
    lng(0x34U, lng(0x34U) - 0x80000U);
    byte(0x72U) = 0U;
    byte(0x73U) = 0U;
    word(0x70U, 0xCU);
    refresh();
    set(0x4DED4U);
}

// P1 0x04DED4..0x04DF6D, state
void CampaignActor::f_04DED4() {
    const auto d0 = lng(0x30U);
    lng(0x30U, lng(0x30U) - (s32(d0) >> 4));
    lng(0x34U, lng(0x34U) + (s32(u32(s32(s32(d0) < 0 ? d0 : 0U - d0) >> 1) + 0x100000U - lng(0x34U)) >> 4));
    collide_surface();
    const auto d0_2 = u8(strike(0x4DE0AU).hit_class);
    if (d0_2 != 0U || bit(0x13U, 7U)) {
        const auto d0_3 = u16(rng());
        lng(0x30U, lng(0x30U) + (u32(s16(d0_3)) << 2));
        const auto d0_4 = u16(rng());
        lng(0x34U, lng(0x34U) + (u32(s16(d0_4)) << 2));
    }
    if (offscreen(0x4DE2AU, false)) set(0x4DF6EU);
    const auto v = u32(word(0x70U));
    word(0x70U, v - 1U);
    if (u16(v) < 1U) set(0x4DF6EU);
    tick();
    const auto v_2 = u32(byte(0x72U));
    byte(0x72U) = u8(v_2 + 0x60U);
    if (u8(v_2) >= 0xA0U) return;
    f_04DFCC();
}

// P1 0x04DF6E..0x04DF87, state
void CampaignActor::f_04DF6E() {
    byte(0x14U) |= 0x80U;
    f_09295C(word(0x6EU), u8(2U));
    set(0x4DF88U);
    f_04DF88();
}

// P1 0x04DF88..0x04DFCB, state
void CampaignActor::f_04DF88() {
    if (bit(0x13U, 6U)) {
        const auto d0 = u16(rng());
        lng(0x30U, lng(0x30U) + (u32(s16(d0)) << 1));
    }
    lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 4));
    lng(0x34U, lng(0x34U) - (s32(lng(0x34U)) >> 4));
    collide_surface();
    if (f_0022B4()) return;
    leave();
}

// P1 0x04DFCC..0x04E015, routine
void CampaignActor::f_04DFCC() {
    const auto v = byte(0x73U);
    byte(0x73U) |= 0x80U;
    u32 a0_2{};
    if ((v & 0x80U) != 0U) {
        const auto a0 = u32(spawn(0x4E04EU, 0x2CU).a0);
        a0_2 = a0;
    } else {
        const auto a0_3 = u32(spawn(0x4E016U, 0xEU).a0);
        a0_2 = a0_3;
    }
    w16(a0_2 + 0x6CU, word(0x6CU));
    w16(a0_2 + 0x70U, word(0x70U));
    place(a0_2, 0U, 0U);
    f_002F9C(a0_2);
}

// P1 0x04E016..0x04E04D, state
void CampaignActor::f_04E016() {
    if ((byte(0x6CU) & 0x40U) != 0U) {
        anim(0x4DC08U, 0x300U);
        f_04E090();
        return;
    }
    anim(0x4DA10U, 0x300U);
    f_04E090();
}

// P1 0x04E04E..0x04E08F, state
void CampaignActor::f_04E04E() {
    if (s16(u16(rng())) < 0) byte(0x13U) = u8(byte(0x13U) ^ 1U);
    if ((byte(0x6CU) & 0x40U) != 0U) {
        anim(0x4DD04U, 0x300U);
        f_04E090();
        return;
    }
    anim(0x4DB02U, 0x300U);
    f_04E090();
}

// P1 0x04E090..0x04E11B, routine
void CampaignActor::f_04E090() {
    palette(0x384U, 0U);
    word(0x64U, 0x1110U);
    word(0x1EU, 0x1110U);
    const auto d0 = u32(word(0x30U));
    const auto d1 = u32(word(0x34U));
    u32 d0_2{};
    u32 d1_2{};
    if (u16(d0 | d1) == 0U) {
        d0_2 = d0;
        d1_2 = d1;
    } else {
        const auto d0_3 = u8(heading(u16(d0), u16(d1)));
        const auto got = polar(0x100000U, d0_3);
        const auto d0_4 = u32(got.x);
        const auto d1_3 = u32(got.y);
        d0_2 = 0U - d0_4;
        d1_2 = 0U - d1_3;
    }
    lng(0x74U, d0_2);
    lng(0x78U, d1_2);
    lng(0x30U, u32(s32(lng(0x30U)) >> 1));
    lng(0x34U, u32(s32(lng(0x34U)) >> 1));
    const auto d0_5 = u16(rng());
    lng(0x30U, lng(0x30U) + (u32(s16(d0_5)) << 1));
    const auto d0_6 = u16(rng());
    lng(0x34U, lng(0x34U) + (u32(s16(d0_6)) << 1));
    refresh();
    set(0x4E11CU);
}

// P1 0x04E11C..0x04E1B7, state
void CampaignActor::f_04E11C() {
    const auto a0 = lng(4U);
    lng(0x30U, lng(0x30U) + (s32((s32(r32(a0 + 0x3CU) + lng(0x74U) - lng(0x3CU)) >> 4) - lng(0x30U)) >> 4));
    lng(0x34U, lng(0x34U) + (s32((s32(r32(a0 + 0x40U) + lng(0x78U) - lng(0x40U)) >> 4) - lng(0x34U)) >> 4));
    advance();
    const auto v = u16(word(0x70U) + 1U);
    word(0x70U, v);
    if ((v & 3U) == 0U) strike(0x4DE1AU);
    if (offscreen(0x4DE2AU, false)) {
        leave();
        return;
    }
    if (!tick()) {
        word(0x26U, word(0x26U) + (s16(((r8(lng(0xCU) + 0x14U) & 0x80U) == 0U ? 0x80U : 0x180U) - word(0x26U)) >> 3));
        return;
    }
    leave();
}

// P1 0x05D17C..0x05D181, animation callback
void CampaignActor::f_05D17C() {
    byte(0x76U) = 0xFFU;
}

// P1 0x05D182..0x05D187, routine
void CampaignActor::f_05D182(u16 d0, u32 a0) {
    f_05D1A0(d0, u16(3U), a0);
}

// P1 0x05D188..0x05D18D, routine
void CampaignActor::f_05D188(u16 d0, u32 a0) {
    f_05D1A0(d0, u16(0U), a0);
}

// P1 0x05D18E..0x05D193, routine
void CampaignActor::f_05D18E(u16 d0, u32 a0) {
    f_05D1A0(d0, u16(2U), a0);
}

// P1 0x05D194..0x05D199, routine
void CampaignActor::f_05D194(u16 d0, u32 a0) {
    f_05D1A0(d0, u16(1U), a0);
}

// P1 0x05D19A..0x05D19F, routine
void CampaignActor::f_05D19A(u16 d0, u32 a0) {
    f_05D1A0(d0, u16(4U), a0);
}

// P1 0x05D1A0..0x05D1C5, routine
void CampaignActor::f_05D1A0(u16 d0, u16 d1, u32 a0) {
    u16 d0_3{};
    if (f_092486(d0, d1)) {
        const u16 d0_2 = f_05D3E6(d0);
        d0_3 = d0_2;
    } else {
        const u16 d0_4 = f_05D402(d0, a0);
        const u16 d0_5 = f_05D3BC(d0_4);
        d0_3 = d0_5;
    }
    f_05D3A0(d0_3, a0);
}

// P1 0x05D1C6..0x05D1CB, routine
void CampaignActor::f_05D1C6(u16 d0, u32 a0) {
    f_05D1DE(d0, u16(1U), a0);
}

// P1 0x05D1CC..0x05D1D1, routine
void CampaignActor::f_05D1CC(u16 d0, u32 a0) {
    f_05D1DE(d0, u16(2U), a0);
}

// P1 0x05D1D2..0x05D1D7, routine
void CampaignActor::f_05D1D2(u16 d0, u32 a0) {
    f_05D1DE(d0, u16(3U), a0);
}

// P1 0x05D1D8..0x05D1DD, routine
void CampaignActor::f_05D1D8(u16 d0, u32 a0) {
    f_05D1DE(d0, u16(4U), a0);
}

// P1 0x05D1DE..0x05D209, routine
void CampaignActor::f_05D1DE(u16 d0, u16 d1, u32 a0) {
    u16 d0_4{};
    if (f_0925CC(u8(d0), u8(d1))) {
        const u16 d0_2 = f_05E47E(d0, u16(d1 + 3U));
        const u16 d0_3 = f_05D3E6(d0_2);
        d0_4 = d0_3;
    } else {
        const u16 d0_5 = f_05D402(d0, a0);
        const u16 d0_6 = f_05D3BC(d0_5);
        d0_4 = d0_6;
    }
    f_05D3A0(d0_4, a0);
}

// P1 0x05D20A..0x05D25F, routine
void CampaignActor::f_05D20A(u16 d0, u32 a0) {
    const u8 d7 = f_09224A(u8(d0));
    u16 d0_4{};
    if (f_09262A(u8(d0), u16(d7 != 4U ? (d7 != 3U ? 0xAU : 0x64U) : 0x64U))) {
        const u16 d0_2 = f_05D3E6(d0);
        const u16 d0_3 = f_05E47E(d0_2, u16(3U));
        d0_4 = d0_3;
    } else {
        const u16 d0_5 = f_05D402(d0, a0);
        const u16 d0_6 = f_05D3BC(d0_5);
        d0_4 = d0_6;
    }
    f_05D3A0(d0_4, a0);
}

// P1 0x05D260..0x05D28D, routine
void CampaignActor::f_05D260(u16 d0, u32 a0) {
    const auto got = f_092676(u8(d0), u16(0xAU));
    const u16 d1 = got.d1;
    const auto carry = got.carry;
    u16 d0_4{};
    if (carry) {
        const u16 d0_2 = f_05D3E6(d0);
        const u16 d0_3 = f_05E47E(d0_2, u16(d1 + 3U));
        d0_4 = d0_3;
    } else {
        const u16 d0_5 = f_05D402(d0, a0);
        const u16 d0_6 = f_05D3BC(d0_5);
        d0_4 = d0_6;
    }
    f_05D3A0(d0_4, a0);
}

// P1 0x05D28E..0x05D2BB, routine
void CampaignActor::f_05D28E(u16 d0, u32 a0) {
    u16 d0_4{};
    if (f_0926EC(u8(d0), u16(0x10U))) {
        const u16 d0_2 = f_05D3E6(d0);
        const u16 d0_3 = f_05E47E(d0_2, u16(0U));
        d0_4 = d0_3;
    } else {
        const u16 d0_5 = f_05D402(d0, a0);
        const u16 d0_6 = f_05D3BC(d0_5);
        d0_4 = d0_6;
    }
    f_05D3A0(d0_4, a0);
}

// P1 0x05D2BC..0x05D2F9, routine
void CampaignActor::f_05D2BC(u16 d0, u32 a0) {
    sound(0x1121U);
    u16 d0_4{};
    if (f_0927CA(u8(d0))) {
        const u16 d0_2 = f_05D3E6(d0);
        const u16 d0_3 = f_05E47E(d0_2, u16(1U));
        d0_4 = d0_3;
    } else {
        const u16 d0_5 = f_05D402(d0, a0);
        const u16 d0_6 = f_05D3BC(d0_5);
        d0_4 = d0_6;
    }
    f_05D3A0(d0_4, a0);
}

// P1 0x05D2FA..0x05D337, routine
void CampaignActor::f_05D2FA(u16 d0, u32 a0) {
    sound(0x1121U);
    u16 d0_4{};
    if (f_09277E(u8(d0))) {
        const u16 d0_2 = f_05D3E6(d0);
        const u16 d0_3 = f_05E47E(d0_2, u16(2U));
        d0_4 = d0_3;
    } else {
        const u16 d0_5 = f_05D402(d0, a0);
        const u16 d0_6 = f_05D3BC(d0_5);
        d0_4 = d0_6;
    }
    f_05D3A0(d0_4, a0);
}

// P1 0x05D338..0x05D367, routine
void CampaignActor::f_05D338(u16 d0, u32 a0) {
    sound(0x1121U);
    const u16 d0_2 = f_05D402(d0, a0);
    w8(s16(d0_2) + 0x105C98U, 0xFFU);
    w16(s16(d0_2 + d0_2) + 0x105C92U, 0U);
    f_05D3A0(d0_2, a0);
}

// P1 0x05D368..0x05D39F, routine
void CampaignActor::f_05D368(u16 d0, u32 a0) {
    sound(0x1121U);
    if (r8(a0 + 3U) != 0U && byte(0x78U) == 0U) f_0926F2(u8(d0));
    const u16 d0_2 = f_05D402(d0, a0);
    const u16 d0_3 = f_05D3BC(d0_2);
    f_05D3A0(d0_3, a0);
}

// P1 0x05D3A0..0x05D3BB, routine
void CampaignActor::f_05D3A0(u16 d0, u32 a0) {
    if (r8(a0) == 0U) return;
    const auto v = u16(d0 + d0);
    w32(s16(v + v) + 0x105C6EU, r32(0x105C6AU));
}

// P1 0x05D3BC..0x05D3E5, routine
u16 CampaignActor::f_05D3BC(u16 d0) {
    u16 d0_2{};
    if (d0 == 2U) {
        d0_2 = d0;
    } else {
        const auto v = u16(d0 + d0);
        f_0CBA62(u8(d0 + 1U), u16(v + v) + 0x105C7AU);
        d0_2 = d0;
    }
    return d0_2;
}

// P1 0x05D3E6..0x05D401, routine
u16 CampaignActor::f_05D3E6(u16 d0) {
    const auto v = u16(d0 + d0);
    w32(s16(v + v) + 0x105C7AU, 0U);
    return d0;
}

// P1 0x05D402..0x05D4E7, routine
u16 CampaignActor::f_05D402(u16 d0, u32 a0) {
    u16 v{};
    u16 v_2{};
    u16 v_3{};
    u32 v_4{};
    u16 v_5{};
    u16 v_6{};
    u32 a0_2{};
    v = u16(d0 + d0);
    v_2 = u16(v + v);
    if (r8(a0) != 0U) {
        if (r32(0x105C6AU) - r32(s16(v_2) + 0x105C6EU) <= 0xFU) {
            if (r8(s16(d0) + 0x105C98U) != 0U) {
                w32(s16(v_2) + 0x105C7AU, r32(0x5EF74U));
            } else {
                v_3 = u16(d0 + d0);
                v_4 = s16(v_3) + 0x105C86U;
                w16(v_4, r16(v_4) + 4U);
                if (r16(s16(v_3) + 0x105C86U) > 0x28U) w16(s16(v_3) + 0x105C86U, 0x28U);
                w32(s16(v_2) + 0x105C7AU, r32(s16(r16(s16(v_3) + 0x105C86U)) + 0x5EF34U));
            }
            goto at_05D4B0;
        }
    }
    if (byte(0x79U) != 0U) {
        v_5 = u16(word(0x6CU) - 0xFU);
        v_6 = u16(v_5 + v_5);
        w32(s16(v_2) + 0x105C7AU, r32(s16(v_6 + v_6) + 0x5EF04U));
    } else {
        w32(s16(v_2) + 0x105C7AU, r32(a0 + 0xCU));
    }
    w16(s16(d0 + d0) + 0x105C86U, 0U);
at_05D4B0:
    a0_2 = u32(spawn(0x5EA52U, 0xEU, 0x1013ECU).a0);
    w32(a0_2 + 0x6CU, r32(s16(v_2) + 0x105C7AU));
    if (s32(r32(a0_2 + 0x6CU)) > 0x50000) {
        fail("trap");
        return {};
    }
    place(a0_2, 0U, 0U);
    w8(a0_2 + 0x70U, d0);
    return d0;
}

// P1 0x05D51E..0x05D543, routine
void CampaignActor::f_05D51E() {
    collide_surface();
    if (!bit(0x13U, 6U)) {
        lng(0x34U, lng(0x34U) - 0xA000U);
        f_05D544();
        return;
    }
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    f_05D544();
}

// P1 0x05D544..0x05D55D, routine
void CampaignActor::f_05D544() {
    const auto v = byte(0x1CU);
    byte(0x1CU) = u8(v + 8U);
    if (carries<8>(v, 8U)) byte(0x1CU) = 0xFFU;
    const auto v_2 = byte(0x1DU);
    byte(0x1DU) = u8(v_2 + 8U);
    if (!carries<8>(v_2, 8U)) return;
    byte(0x1DU) = 0xFFU;
}

// P1 0x05D57C..0x05D5A3, routine
void CampaignActor::f_05D57C() {
    collide_surface();
    if (!bit(0x13U, 6U)) {
        lng(0x34U, lng(0x34U) - 0x5000U);
        f_05D544();
        return;
    }
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    f_05D544();
}

// P1 0x05D5A4..0x05D615, routine
void CampaignActor::f_05D5A4() {
    collide_surface();
    if (!bit(0x13U, 6U)) {
        lng(0x34U, lng(0x34U) - 0xA000U);
    } else {
        const auto d7 = lng(0x34U);
        if (s32(d7) < 0) {
            const auto d7_2 = u32(s32(0U - d7) >> 1);
            lng(0x34U, d7_2);
            if (s32(d7_2) <= 0x4000) {
                lng(0x30U, 0U);
                lng(0x34U, 0U);
            }
        }
    }
    const auto d7_3 = lng(0x30U);
    if (d7_3 == 0U) {
        f_05D544();
        return;
    }
    lng(0x30U, s32(d7_3) >= 0 ? (s32(d7_3 - 0x800U) >= 0 ? d7_3 - 0x800U : 0U) : (s32(d7_3 + 0x800U) < 0 ? d7_3 + 0x800U : 0U));
    f_05D544();
}

// P1 0x05D616..0x05D61D, routine
void CampaignActor::f_05D616() {
    f_05E442();
    f_05D544();
}

// P1 0x05D61E..0x05D68F, routine
void CampaignActor::f_05D61E() {
    collide_surface();
    if (!bit(0x13U, 6U)) {
        lng(0x34U, lng(0x34U) - 0x5000U);
    } else {
        const auto d7 = lng(0x34U);
        if (s32(d7) < 0) {
            const auto d7_2 = u32(s32(0U - d7) >> 1);
            lng(0x34U, d7_2);
            if (s32(d7_2) <= 0x4000) {
                lng(0x30U, 0U);
                lng(0x34U, 0U);
            }
        }
    }
    const auto d7_3 = lng(0x30U);
    if (d7_3 == 0U) {
        f_05D544();
        return;
    }
    lng(0x30U, s32(d7_3) >= 0 ? (s32(d7_3 - 0x800U) >= 0 ? d7_3 - 0x800U : 0U) : (s32(d7_3 + 0x800U) < 0 ? d7_3 + 0x800U : 0U));
    f_05D544();
}

// P1 0x05D690..0x05D6FD, routine
void CampaignActor::f_05D690() {
    collide_surface();
    if (!bit(0x13U, 6U)) {
        lng(0x34U, lng(0x34U) - 0x5000U);
    } else {
        const auto d7 = lng(0x34U);
        if (s32(d7) < 0) {
            const auto d7_2 = u32(s32(0U - d7) >> 1);
            lng(0x34U, d7_2);
            if (s32(d7_2) <= 0x4000) lng(0x34U, 0U);
        }
    }
    const auto d7_3 = lng(0x30U);
    if (d7_3 == 0U) {
        f_05D544();
        return;
    }
    lng(0x30U, s32(d7_3) >= 0 ? (s32(d7_3 - 0x800U) >= 0 ? d7_3 - 0x800U : 0U) : (s32(d7_3 + 0x800U) < 0 ? d7_3 + 0x800U : 0U));
    f_05D544();
}

// P1 0x05D712..0x05D79D, routine
void CampaignActor::f_05D712() {
    u16 v{};
    u16 v_2{};
    u32 v_3{};
    u32 v_4{};
    u32 d7{};
    u32 d6{};
    u8 v_5{};
    u8 v_6{};
    v = word(0x74U);
    v_2 = u16(v + v);
    switch (r32(s16(v_2 + v_2) + 0x5D6FEU)) {
    case 0x5D71AU: {
        refresh();
        word(0x74U, 1U);
        lng(0x30U, 0U);
        lng(0x34U, 0U);
        break;
    }
    case 0x5D734U: {
        refresh();
        v_3 = u32(word(0x72U));
        word(0x72U, v_3 - 1U);
        if (u16(v_3) < 1U) word(0x74U, 2U);
        break;
    }
    case 0x5D74CU: {
        collide_surface();
        lng(0x34U, lng(0x34U) - 0x5000U);
        break;
    }
    case 0x5D75EU: {
        collide_surface();
        lng(0x34U, lng(0x34U) - 0x5000U);
        if (bit(0x13U, 6U)) {
            v_4 = u32(word(0x72U));
            word(0x72U, v_4 - 1U);
            if (u16(v_4) == 1U) word(0x74U, 4U);
            d7 = u32(s32(0U - lng(0x34U)) >> 1);
            d6 = u32(s32(d7) >> 1);
            lng(0x34U, d7 + d6 + (s32(d6) >> 1));
        }
        break;
    }
    case 0x5D51EU: {
        f_05D51E();
        return;
    }
    case 0x5D7CCU: {
        if (lng(0x60U) != 0U) goto at_05D81C;
        if (bit(0x71U, 2U)) {
            byte(0x13U) |= 1U;
            goto at_05D81C;
        }
        if (bit(0x71U, 3U)) {
            byte(0x13U) &= 0xFEU;
            goto at_05D81C;
        }
        refresh();
        byte(0x13U) &= 0xFEU;
        if (sword(0x3CU) >= 0xA0) goto at_05D81C;
        lng(0x60U, 0U - lng(0x60U));
        byte(0x13U) |= 1U;
        goto at_05D81C;
    }
    case 0x5D81CU: {
        goto at_05D81C;
    }
    case 0x5D85EU: {
        word(0x72U, word(0x72U) + 1U);
        f_05E442();
        if (bit(0x14U, 0U)) {
            lng(0x60U, 0U - lng(0x60U));
            byte(0x13U) = u8(byte(0x13U) ^ 1U);
        }
        if (word(0x72U) >= 0x1EU) {
            word(0x72U, 0x1EU);
            if ((u8(rng()) & 0x3FU) == 0U) word(0x74U, 3U);
        }
        if ((u8(rng()) & 0x3FU) != 0U) return;
        return;
    }
    case 0x5D8AEU: {
        anim(0x602BAU, 0x100U);
        word(0x26U, 0U);
        lng(0x60U, 0U);
        word(0x74U, 4U);
        word(0x72U, 0U);
        f_05E442();
        return;
    }
    case 0x5D8D4U: {
        word(0x72U, word(0x72U) + 1U);
        if (word(0x72U) < 0xAU) {
            f_05E442();
            return;
        }
        if ((u8(rng()) & 0xFU) != 0U) {
            f_05E442();
            return;
        }
        word(0x74U, 1U);
        f_05E442();
        return;
    }
    default: fail();
    }
    v_5 = byte(0x1CU);
    byte(0x1CU) = u8(v_5 + 0x10U);
    if (carries<8>(v_5, 0x10U)) byte(0x1CU) = 0xFFU;
    v_6 = byte(0x1DU);
    byte(0x1DU) = u8(v_6 + 0x10U);
    if (!carries<8>(v_6, 0x10U)) return;
    byte(0x1DU) = 0xFFU;
    return;
at_05D81C:
    anim(0x60228U, 0x100U);
    if (!bit(0x13U, 0U)) {
        lng(0x60U, 0xFFFF4000U);
    } else {
        lng(0x60U, 0xC000U);
    }
    word(0x74U, 2U);
    word(0x72U, 0U);
    word(0x26U, 0x100U);
    f_05E442();
}

// P1 0x05D7B2..0x05D7B9, routine
void CampaignActor::f_05D7B2() {
    f_05E442();
    f_05D544();
}

// P1 0x05D8FA..0x05D973, routine
void CampaignActor::f_05D8FA() {
    w32(0x105C6AU, 0U);
    w32(0x105C6EU, 0U);
    w32(0x105C72U, 0U);
    w32(0x105C76U, 0U);
    w32(0x105C7AU, 0U);
    w32(0x105C7EU, 0U);
    w32(0x105C82U, 0U);
    w16(0x105C92U, 0U);
    w16(0x105C94U, 0U);
    w16(0x105C96U, 0U);
    w16(0x105C98U, 0U);
    w8(0x105C98U, 0U);
    w8(0x105C9BU, 0U);
    w32(0x105C9CU, 0U);
    w32(0x105CA0U, 0U);
    w32(0x105CA4U, 0U);
    w32(0x105CA8U, 0U);
    w32(0x105CACU, 0U);
    w32(0x105CB0U, 0U);
    w32(0x105CB4U, 0U);
    w32(0x105CB8U, 0U);
    w32(0x105CBCU, 0U);
    w32(0x105CC0U, 0U);
    w16(0x105C8CU, 0U);
    w16(0x105C8EU, 0U);
    w16(0x105C90U, 0U);
    w16(0x105CC4U, u8(rng()) & 7U);
}

// P1 0x05DA6A..0x05DA83, routine
u16 CampaignActor::f_05DA6A(u32 a0) {
    if (byte(0x1CU) != 0xFFU) return u16(0xFFFFU);
    if (byte(0x78U) == 0U) return f_05DA84(a0);
    return u16(2U);
}

// P1 0x05DA84..0x05DAFB, routine
u16 CampaignActor::f_05DA84(u32 a0) {
    const auto carry = f_000DE6(word(0x3CU), word(0x40U), r16(0x1014D0U), r16(0x1014D4U), a0, 0x105CC6U);
    const auto carry_2 = f_000DE6(word(0x3CU), word(0x40U), r16(0x101578U), r16(0x10157CU), a0, 0x105CCEU);
    if (!carry) {
        if (!carry_2) return u16(0xFFFFU);
        return u16(1U);
    }
    if (!carry_2) return u16(0U);
    return u16(u8(rng()) & 1U);
}

// P1 0x05DC6E..0x05DC75, state
void CampaignActor::f_05DC6E() {
    byte(0x8AU) = 0xFFU;
    f_05DC7A();
}

// P1 0x05DC76..0x05DC79, state
void CampaignActor::f_05DC76() {
    byte(0x8AU) = 0U;
    f_05DC7A();
}

// P1 0x05DC7A..0x05DDB3, routine
void CampaignActor::f_05DC7A() {
    if (word(0x6CU) == 0xFFFFU) {
        leave();
        return;
    }
    if (byte(0x7DU) != 0U) snap_to_floor();
    if (bit(0x71U, 0U)) byte(0x13U) |= 1U;
    if (bit(0x71U, 1U)) byte(0x13U) |= 2U;
    if (bit(0x71U, 4U)) byte(0x8AU) = 0U;
    f_090670();
    word(0x64U, 0x8838U);
    word(0x1EU, 0x8838U);
    byte(0x7EU) = 0U;
    byte(0x7BU) = 0U;
    word(0x74U, 0U);
    lng(0x60U, 0U);
    byte(0x78U) = 0U;
    byte(0x7CU) = 0U;
    word(0x76U, 5U);
    const u32 a0 = f_05E9FC(word(0x6CU));
    lng(0x80U, a0);
    palette(r16(a0 + 8U + s16(0U + 0U)), 0U);
    palette(r16(a0 + 8U + s16(1U + 1U)), 0U);
    palette(0x380U, 0U);
    f_05E338();
    word(0x84U, 0x78U);
    if (word(0x6EU) == 0U) word(0x6EU, 0x258U);
    if (byte(0x8AU) != 0U || r8(lng(0x80U) + 2U) == 0U) {
        anim(r32(lng(0x80U) + 4U), 0x100U);
        byte(0x8AU) = 0xFFU;
        byte(0x12U) = byte(0x17U);
    } else {
        anim(0x5FB94U, 0x100U);
        byte(0x12U) = byte(0x19U);
        byte(0x7EU) = 0xFFU;
    }
    refresh();
    set(0x5DDB4U);
    f_05DDB4();
}

// P1 0x05DDB4..0x05DDDB, state
void CampaignActor::f_05DDB4() {
    if (word(0x6EU) == 0xFFFFU) {
        f_05DDE4();
        return;
    }
    const auto v = u32(word(0x6EU));
    word(0x6EU, v - 1U);
    if (u16(v) != 1U) {
        f_05DDE4();
        return;
    }
    byte(0x14U) |= 8U;
    word(0x6EU, 0x1EU);
    set(0x5DDDCU);
    f_05DDE4();
}

// P1 0x05DDDC..0x05DDE3, state
void CampaignActor::f_05DDDC() {
    const auto v = u32(word(0x6EU));
    word(0x6EU, v - 1U);
    if (u16(v) != 1U) {
        f_05DDE4();
        return;
    }
    f_05E366();
    leave();
}

// P1 0x05DDE4..0x05DEE7, routine
void CampaignActor::f_05DDE4() {
    const auto v = u32(word(0x84U));
    word(0x84U, v - 1U);
    if (u16(v) < 1U) byte(0x7AU) = 0xFFU;
    f_F5DDF8(r32(lng(0x80U) + 0x14U));
    if (byte(0x7EU) == 0U) {
        if (word(0x76U) != 0U) {
            word(0x76U, word(0x76U) - 1U);
        } else {
            const u16 d0 = f_05DA6A(0x5EFF6U);
            if (s8(d0) >= 0) {
                const auto a0 = lng(0x80U);
                f_F5DE22(d0, a0, r32(a0 + 0x10U));
                f_05E366();
                if (r8(lng(0x80U) + 2U) != 0U) {
                    byte(0x12U) = byte(0x18U);
                    const auto a0_2 = u32(spawn(0x5DF0CU, 0x2CU, 0x1013ECU).a0);
                    place(a0_2, 0U, 0U);
                }
                byte(0x8CU) = 2U;
                set(0x5DEE8U);
                f_05DEE8();
                return;
            }
        }
    }
    f_003094();
    if (tick()) {
        if (byte(0x8AU) != 0U) {
            const auto v_2 = word(0x6CU);
            u32 a4 = 0x5EF1CU;
            while (ok) {
                const auto v_3 = u32(r16(a4));
                if (s16(v_3) < 0) break;
                if (v_2 == u16(v_3)) {
                    f_05E366();
                    leave();
                    return;
                }
                a4 = a4 + 2U;
            }
        } else {
            anim(r32(lng(0x80U) + 4U), 0x100U);
            byte(0x8AU) = 0xFFU;
            byte(0x12U) = byte(0x17U);
        }
    }
    if (byte(0x8BU) != 0U) {
        if (f_0022C2().carry) return;
    }
    if (!offscreen(0x5EFFEU)) return;
    f_05E366();
    leave();
}

// P1 0x05DEE8..0x05DF0B, state
void CampaignActor::f_05DEE8() {
    f_F5DEF0(r32(lng(0x80U) + 0x14U));
    tick();
    const auto v = u32(byte(0x8CU));
    byte(0x8CU) = u8(v - 1U);
    if (u8(v) != 1U) return;
    f_05E366();
    leave();
}

// P1 0x05DF0C..0x05DF2F, state
void CampaignActor::f_05DF0C() {
    anim(0x5FB56U, 0x100U);
    palette(0x380U, 0U);
    set(0x5DF30U);
    f_05DF30();
}

// P1 0x05DF30..0x05DF47, state
void CampaignActor::f_05DF30() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x05DF48..0x05E0BD, state
void CampaignActor::f_05DF48() {
    f_090670();
    if (lng(0x70U) == 0U) {
        lng(0x6CU, lng(0x6CU));
        byte(0x70U) = byte(0x84U);
        f_05EA52();
        return;
    }
    const auto d7 = u16(byte(0x84U));
    const auto v = u16(d7 + d7);
    const u32 v_2 = s16(v) + 0x105C8CU;
    w16(v_2, r16(v_2) + 1U);
    word(0x7EU, r16(s16(v) + 0x105C8CU));
    byte(0x81U) = 0U;
    word(0x7AU, 0U);
    byte(0x87U) = 0U;
    word(0x7CU, 7U);
    if (lng(0x70U) != 0U) {
        byte(0x87U) = 0xFFU;
        const auto a4 = lng(0x70U);
        word(0x7CU, r8(a4) - 1U);
        lng(0x70U, a4 + 1U);
    }
    refresh();
    byte(0x80U) = u8(((word(0x7EU) + 2U) & 7U) + 6U);
    while (ok) {
        u16 d7_2{};
        if (lng(0x70U) == 0U) {
            const auto d6 = u8(word(0x7CU));
            const auto v_3 = u8(d6 + d6);
            const u32 v_4 = shr(lng(0x6CU), (v_3 + v_3) & 0x3FU) & 0xFU;
            if (u16(v_4) == 0U) {
                d7_2 = u16(v_4);
            } else {
                byte(0x87U) = 0xFFU;
                d7_2 = u16(v_4);
            }
        } else {
            const auto a4_2 = lng(0x70U);
            const auto d7_3 = u16(r8(a4_2));
            lng(0x70U, a4_2 + 1U);
            d7_2 = d7_3;
        }
        if (byte(0x87U) != 0U) {
            const auto a0 = u32(spawn(0x5E14AU, 0U).a0);
            w16(a0 + 0x74U, d7_2);
            w16(a0 + 0x76U, word(0x7CU));
            w16(a0 + 0x7AU, word(0x7AU));
            w8(a0 + 0x82U, byte(0x7BU));
            if (byte(0x85U) != 0U) {
                f_002FC6(u16(0U), u16(0U), a0);
            } else {
                place(a0, 0U, 0U);
            }
            w8(a0 + 0x84U, byte(0x84U));
            w8(a0 + 0x80U, byte(0x80U));
            word(0x7AU, word(0x7AU) + 1U);
        }
        const auto v_5 = u32(word(0x7CU));
        word(0x7CU, v_5 - 1U);
        if (u16(v_5) < 1U) break;
    }
    if (byte(0x87U) == 0U && lng(0x6CU) == 0U) {
        const auto a0_2 = u32(spawn(0x5E14AU, 0xEU).a0);
        w16(a0_2 + 0x76U, 0U);
        w16(a0_2 + 0x7AU, 0U);
        if (byte(0x85U) != 0U) {
            f_002FC6(u16(0U), u16(0U), a0_2);
        } else {
            place(a0_2, 0U, 0U);
        }
        w8(a0_2 + 0x84U, byte(0x84U));
        w8(a0_2 + 0x80U, byte(0x80U));
        word(0x7AU, word(0x7AU) + 1U);
    }
    byte(0x81U) = byte(0x7BU);
    set(0x5E0BEU);
    f_05E0BE();
}

// P1 0x05E0BE..0x05E0E1, state
void CampaignActor::f_05E0BE() {
    if (f_05E122()) {
        leave_with_children();
        return;
    }
    if (word(0x7AU) != 0U) return;
    word(0x78U, 0xFU);
    set(0x5E0E2U);
}

// P1 0x05E0E2..0x05E103, state
void CampaignActor::f_05E0E2() {
    if (f_05E122()) {
        leave_with_children();
        return;
    }
    const auto v = u32(word(0x78U));
    word(0x78U, v - 1U);
    if (u16(v) != 1U) return;
    byte(0x87U) = 0U;
    set(0x5E104U);
}

// P1 0x05E104..0x05E121, state
void CampaignActor::f_05E104() {
    if (f_05E122()) {
        leave_with_children();
        return;
    }
    if (byte(0x81U) != 0U) return;
    leave();
}

// P1 0x05E122..0x05E149, routine
bool CampaignActor::f_05E122() {
    const auto d7 = u16(byte(0x84U));
    if (u16(word(0x7EU) + 4U) >= r16(s16(d7 + d7) + 0x105C8CU)) return false;
    return true;
}

// P1 0x05E14A..0x05E1EF, state
void CampaignActor::f_05E14A() {
    const auto d7 = u16(byte(0x84U));
    const auto v = u16(d7 + d7);
    const auto a0 = r32(s16(v + v) + 0x5EF78U);
    palette(r16(a0 + s16(0U + 0U)), 0U);
    palette(r16(a0 + s16(1U + 1U)), 0U);
    byte(0x12U) = byte(0x17U);
    word(0x64U, 0xFFFFU);
    word(0x1EU, 0xFFFFU);
    const auto v_2 = word(0x74U);
    const auto v_3 = u16(v_2 + v_2);
    const auto carry = f_05E6BA();
    anim(r32((!carry ? 0x5F034U : 0x5F0C8U) + s16(v_3 + v_3)), 0x100U);
    word(0x28U, word(0x28U) - (word(0x76U) << 3));
    word(0x2CU, word(0x2CU) + 0x10U);
    lng(0x30U, 0U);
    lng(0x34U, 0x50000U);
    byte(0x83U) = 0U;
    set(0x5E1F0U);
    f_05E1F0();
}

// P1 0x05E1F0..0x05E207, state
void CampaignActor::f_05E1F0() {
    if (byte(0x82U) == 0U) set(0x5E208U);
    byte(0x82U) = u8(byte(0x82U) - 1U);
    byte(0x83U) = u8(byte(0x83U) + 1U);
}

// P1 0x05E208..0x05E219, state
void CampaignActor::f_05E208() {
    const auto v = u32(byte(0x80U));
    byte(0x80U) = u8(v - 1U);
    if (u8(v) != 1U) {
        f_05E30C();
        return;
    }
    set(0x5E21AU);
    f_05E30C();
}

// P1 0x05E21A..0x05E223, state
void CampaignActor::f_05E21A() {
    word(0x7CU, 0U);
    set(0x5E224U);
    f_05E224();
}

// P1 0x05E224..0x05E251, state
void CampaignActor::f_05E224() {
    const auto v = word(0x7CU);
    const auto v_2 = u16(v + v);
    const auto d7 = r32(s16(v_2 + v_2) + 0x5EFC6U);
    lng(0x34U, d7);
    if (d7 != 0x80000000U) {
        word(0x7CU, word(0x7CU) + 1U);
        f_05E30C();
        return;
    }
    set(0x5E252U);
    word(0x7CU, word(0x7CU) + 1U);
    f_05E30C();
}

// P1 0x05E252..0x05E26F, state
void CampaignActor::f_05E252() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    word(0x78U, 0x96U);
    const auto a4 = lng(0xCU);
    w16(a4 + 0x7AU, r16(a4 + 0x7AU) - 1U);
    set(0x5E270U);
    f_05E270();
}

// P1 0x05E270..0x05E295, state
void CampaignActor::f_05E270() {
    const auto v = u32(word(0x78U));
    word(0x78U, v - 1U);
    if (u16(v) != 1U && r8(lng(0xCU) + 0x87U) != 0U) {
        f_05E30C();
        return;
    }
    word(0x78U, 0U);
    lng(0x34U, 0U);
    set(0x5E296U);
    f_05E30C();
}

// P1 0x05E296..0x05E30B, state
void CampaignActor::f_05E296() {
    byte(0x83U) = u8(byte(0x83U) + 1U);
    lng(0x34U, lng(0x34U) + 0x3000U);
    const auto v = word(0x78U);
    word(0x78U, word(0x78U) + 1U);
    const auto d6 = u32(r8(s16(v) + 0x5EFA4U));
    if (u8(d6) == 0xFFU) {
        const auto a4 = lng(0xCU);
        w8(a4 + 0x81U, r8(a4 + 0x81U) - 1U);
        leave();
        return;
    }
    const auto v_2 = u16(d6 + d6);
    switch (r32(s16(v_2 + v_2) + 0x5EF98U)) {
    case 0x5E2DCU: {
        byte(0x12U) = byte(0x18U);
        advance();
        tick();
        return;
    }
    case 0x5E2F0U: {
        byte(0x12U) = byte(0x17U);
        advance();
        tick();
        return;
    }
    case 0x5E304U: {
        advance();
        return;
    }
    default: fail();
    }
}

// P1 0x05E30C..0x05E337, routine
void CampaignActor::f_05E30C() {
    if (bit(0x83U, 1U)) {
        byte(0x12U) = byte(0x18U);
    } else {
        byte(0x12U) = byte(0x17U);
    }
    advance();
    tick();
    byte(0x83U) = u8(byte(0x83U) + 1U);
}

// P1 0x05E338..0x05E365, routine
void CampaignActor::f_05E338() {
    if (r8(lng(0x80U) + 1U) == 0U) return;
    auto d2 = u16(0U);
    auto d1 = u16(7U);
    while (ok) {
        if (r32(0x105C9CU + s16(d2)) == 0U) {
            w32(0x105C9CU + s16(d2), a);
            return;
        }
        if (u16(d1 - 1U) == 0xFFFFU) break;
        d2 = u16(d2 + 4U);
        d1 = u16(d1 - 1U);
    }
}

// P1 0x05E366..0x05E39D, routine
void CampaignActor::f_05E366() {
    if (r8(lng(0x80U) + 1U) == 0U) return;
    auto d2 = u16(0U);
    auto d1 = u16(7U);
    while (ok) {
        if (a == r32(0x105C9CU + s16(d2))) break;
        if (u16(d1 - 1U) == 0xFFFFU) return;
        d2 = u16(d2 + 4U);
        d1 = u16(d1 - 1U);
    }
    w32(0x105C9CU + s16(d2), 0U);
    w8((d2 >> 2) + 0x105CBCU, 0U);
}

// P1 0x05E39E..0x05E3D5, routine
auto CampaignActor::f_05E39E() -> R05E39E {
    if (!f_05E420()) {
        auto d2 = u16(0U);
        auto d1 = u16(7U);
        while (ok) {
            if (r32(0x105C9CU + s16(d2)) != 0U) break;
            if (u16(d1 - 1U) == 0xFFFFU) return {0U, false};
            d2 = u16(d2 + 4U);
            d1 = u16(d1 - 1U);
        }
        const auto a1 = r32(0x105C9CU + s16(d2));
        w8((d2 >> 2) + 0x105CBCU, 0xFFU);
        return {a1, true};
    }
    auto d2_2 = u16(0U);
    auto d1_2 = u16(7U);
    while (ok) {
        if (r8(0x105CBCU + s16(d2_2)) != 0U) break;
        if (u16(d1_2 - 1U) == 0xFFFFU) {
            fail("trap");
            return {};
        }
        d2_2 = u16(d2_2 + 1U);
        d1_2 = u16(d1_2 - 1U);
    }
    const auto v = u16(d2_2 + d2_2);
    return {r32(s16(v + v) + 0x105C9CU), true};
}

// P1 0x05E416..0x05E41F, routine
void CampaignActor::f_05E416() {
    w32(0x105CBCU, 0U);
    w32(0x105CC0U, 0U);
}

// P1 0x05E420..0x05E441, routine
bool CampaignActor::f_05E420() {
    if (r32(0x105CBCU) != 0U) return true;
    if (r32(0x105CC0U) == 0U) return false;
    return true;
}

// P1 0x05E442..0x05E45D, routine
u32 CampaignActor::f_05E442() {
    u32 d7_2{};
    if (bit(0x13U, 6U)) {
        const auto d7 = u32(slide_surface());
        d7_2 = d7;
    } else {
        const auto d7_3 = u32(fall_surface());
        d7_2 = d7_3;
    }
    return d7_2;
}

// P1 0x05E45E..0x05E471, routine
bool CampaignActor::f_05E45E() {
    if (r8(0x105C9BU) == 0U) return false;
    return true;
}

// P1 0x05E472..0x05E477, routine
void CampaignActor::f_05E472() {
    w8(0x105C9BU, 0xFFU);
}

// P1 0x05E478..0x05E47D, routine
void CampaignActor::f_05E478() {
    w8(0x105C9BU, 0U);
}

// P1 0x05E47E..0x05E4C5, routine
u16 CampaignActor::f_05E47E(u16 d0, u16 d1) {
    const auto a0 = u32(spawn(0x5DF48U, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x85U, 0U);
    w8(a0 + 0x86U, 0U);
    w8(a0 + 0x84U, d0);
    const auto v = u16(d1 + d1);
    w32(a0 + 0x70U, r32(s16(v + v) + 0x5F15CU));
    place(a0, 0U, 0U);
    return d0;
}

// P1 0x05E4C6..0x05E4D1, routine
u32 CampaignActor::f_05E4C6(u16 d0, u16 d1, u16 d2, u16 d3, u8 d4, u16 d5) {
    const u32 a0 = f_05E520(d0, d1, d2, d3, d4);
    w16(a0 + 0x70U, d5);
    return a0;
}

// P1 0x05E4D2..0x05E4DD, routine
u32 CampaignActor::f_05E4D2(u16 d0, u16 d1, u16 d2, u16 d3, u8 d4, u16 d5) {
    const u32 a0 = f_05E568(d0, d1, d2, d3, d4);
    w16(a0 + 0x70U, d5);
    return a0;
}

// P1 0x05E4DE..0x05E51F, routine
u32 CampaignActor::f_05E4DE(u16 d0, u16 d1, u16 d2, u16 d3, u8 d4, u16 d5) {
    if (d2 >= 0x4AU) return 0x1015E4U;
    const auto a0 = u32(spawn(0x5DC6EU, 0x1DU).a0);
    w8(a0 + 0x8BU, d4);
    w16(a0 + 0x6EU, d3);
    w16(a0 + 0x6CU, d2);
    w16(a0 + 0x70U, d5);
    w8(a0 + 0x7DU, 0U);
    place(a0, d0, d1);
    return a0;
}

// P1 0x05E520..0x05E567, routine
u32 CampaignActor::f_05E520(u16 d0, u16 d1, u16 d2, u16 d3, u8 d4) {
    if (d2 >= 0x4AU) return 0x1015E4U;
    const auto a0 = u32(spawn(0x5DC6EU, 0x1DU, 0x1013ECU).a0);
    w8(a0 + 0x8BU, d4);
    w16(a0 + 0x6EU, d3);
    w16(a0 + 0x6CU, d2);
    w16(a0 + 0x70U, 0U);
    w8(a0 + 0x7DU, 0U);
    place(a0, d0, d1);
    return a0;
}

// P1 0x05E568..0x05E5AF, routine
u32 CampaignActor::f_05E568(u16 d0, u16 d1, u16 d2, u16 d3, u8 d4) {
    if (d2 >= 0x4AU) return 0x1015E4U;
    const auto a0 = u32(spawn(0x5DC6EU, 0x2CU, 0x1013ECU).a0);
    w8(a0 + 0x8BU, d4);
    w16(a0 + 0x6EU, d3);
    w16(a0 + 0x6CU, d2);
    w16(a0 + 0x70U, 0U);
    w8(a0 + 0x7DU, 0U);
    place(a0, d0, d1);
    return a0;
}

// P1 0x05E7F4..0x05E863, state
void CampaignActor::f_05E7F4() {
    const auto d7 = u16(byte(0x6EU));
    const auto v = u16(d7 - 1U + (d7 - 1U));
    anim(r32(s16(v + v) + 0x5E7AEU), 0x100U);
    const auto d7_2 = u16(byte(0x6FU));
    const auto v_2 = u16(d7_2 + d7_2);
    const auto a0 = r32(s16(v_2 + v_2) + 0x5EF78U);
    palette(r16(a0 + s16(0U + 0U)), 0U);
    palette(r16(a0 + s16(1U + 1U)), 0U);
    lng(0x30U, 0U);
    lng(0x34U, 0x50000U);
    set(0x5E864U);
    f_05E864();
}

// P1 0x05E864..0x05E8A9, state
void CampaignActor::f_05E864() {
    lng(0x34U, lng(0x34U) - 0x5000U);
    if (s32(lng(0x34U)) < -0x20000) set(0x5E8AAU);
    advance();
    const u32 v = byte(0x70U) & 1U;
    byte(0x70U) = u8(v);
    if (u8(v) != 0U) {
        byte(0x12U) = byte(0x18U);
    } else {
        byte(0x12U) = byte(0x17U);
    }
    tick();
    byte(0x70U) = u8(byte(0x70U) + 1U);
}

// P1 0x05E8AA..0x05E8B7, state
void CampaignActor::f_05E8AA() {
    lng(0x34U, 0U);
    word(0x6CU, 0U);
    set(0x5E8B8U);
    f_05E8B8();
}

// P1 0x05E8B8..0x05E8F1, state
void CampaignActor::f_05E8B8() {
    lng(0x34U, lng(0x34U) + 0x3000U);
    const auto v = word(0x6CU);
    word(0x6CU, word(0x6CU) + 1U);
    const auto d6 = u32(r8(s16(v) + 0x5EFA4U));
    if (u8(d6) == 0xFFU) {
        leave();
        return;
    }
    const auto v_2 = u16(d6 + d6);
    switch (r32(s16(v_2 + v_2) + 0x5EF98U)) {
    case 0x5E2DCU: {
        byte(0x12U) = byte(0x18U);
        advance();
        tick();
        return;
    }
    case 0x5E2F0U: {
        byte(0x12U) = byte(0x17U);
        advance();
        tick();
        return;
    }
    case 0x5E304U: {
        advance();
        return;
    }
    default: fail();
    }
}

// P1 0x05E8F2..0x05E98D, routine
void CampaignActor::f_05E8F2(u16 d0, u16 d1, u16 d2, u8 d3) {
    sound(0x1121U);
    if ((d0 & 1U) == 0U && (d0 & 2U) == 0U) return;
    const auto d3_2 = u16(u8(d3 - 1U));
    const auto v = u16(d3_2 + d3_2);
    const u32 a0 = u16(v + v) + 0x5EF60U;
    u8 d0_2{};
    if (d0 != 3U) {
        d0_2 = u8(d0);
    } else {
        f_0CBA62(u8(1U), a0);
        d0_2 = u8(2U);
    }
    f_0CBA62(d0_2, a0);
    const auto a0_2 = u32(spawn(0x5E7F4U, 0x2CU, 0x1013ECU).a0);
    w8(a0_2 + 0x85U, 0U);
    w8(a0_2 + 0x6FU, (d0 != 3U ? d0 : 0U) - 1U);
    w8(a0_2 + 0x6EU, d3);
    place(a0_2, d1, d2);
}

// P1 0x05E9A6..0x05E9FB, routine
u16 CampaignActor::f_05E9A6(u16 d0) {
    const u8 d0_2 = f_0D4320(u8(d0)).d0;
    const auto v = u16(d0_2 + d0_2);
    switch (r32(s16(v + v) + 0x5E98EU)) {
    case 0x5E9C6U: {
        const u16 d0_3 = f_0921DE(d0);
        if (!f_0031F2(u8(d0))) return d0_3;
        return u16(d0_3 + 4U);
    }
    case 0x5E9E8U: {
        return u16(8U);
    }
    case 0x5E9ECU: {
        return u16(0xAU);
    }
    case 0x5E9F0U: {
        return u16(0xCU);
    }
    case 0x5E9F4U: {
        return u16(0xDU);
    }
    case 0x5E9F8U: {
        return u16(0xEU);
    }
    default: fail();
    }
    return {};
}

// P1 0x05E9FC..0x05EA05, routine
u32 CampaignActor::f_05E9FC(u16 d0) {
    if (d0 < 0x4AU) return s16(d0 * 0x18U) + 0x5F1DAU;
    fail("trap");
    return {};
}

// P1 0x0665D2..0x0665ED, animation callback
void CampaignActor::f_0665D2() {
    const auto a0 = u32(spawn(0x68578U, 0x1DU).a0);
    f_066424(u16(0xFFFEU), u16(0x27U), a0);
}

// P1 0x06669C..0x0666B7, animation callback
void CampaignActor::f_06669C() {
    const auto a0 = u32(spawn(0x68578U, 0x1DU).a0);
    f_066424(u16(0xFFF8U), u16(0x20U), a0);
}

// P1 0x066766..0x066781, animation callback
void CampaignActor::f_066766() {
    const auto a0 = u32(spawn(0x68578U, 0x1DU).a0);
    f_066424(u16(0U), u16(0x13U), a0);
}

// P1 0x066830..0x06684B, animation callback
void CampaignActor::f_066830() {
    const auto a0 = u32(spawn(0x68578U, 0x1DU).a0);
    f_066424(u16(0U), u16(8U), a0);
}

// P1 0x0668FA..0x066915, animation callback
void CampaignActor::f_0668FA() {
    const auto a0 = u32(spawn(0x68578U, 0x1DU).a0);
    f_066424(u16(0xFFFAU), u16(0x12U), a0);
}

// P1 0x0669C4..0x0669DF, animation callback
void CampaignActor::f_0669C4() {
    const auto a0 = u32(spawn(0x68578U, 0x1DU).a0);
    f_066424(u16(0xFFFAU), u16(8U), a0);
}

// P1 0x0670FE..0x067107, state
void CampaignActor::f_0670FE() {
    word(0x72U, 0U);
    f_067126();
}

// P1 0x067108..0x067111, state
void CampaignActor::f_067108() {
    word(0x72U, 1U);
    f_067126();
}

// P1 0x067112..0x06711B, state
void CampaignActor::f_067112() {
    word(0x72U, 2U);
    f_067126();
}

// P1 0x06711C..0x067125, state
void CampaignActor::f_06711C() {
    word(0x72U, 3U);
    f_067126();
}

// P1 0x067126..0x067131, routine
void CampaignActor::f_067126() {
    if (sword(0x6CU) > 1) {
        fail("trap");
        return;
    }
    byte(0x87U) = 0U;
    byte(0x88U) = 0xFFU;
    word(0x7CU, 0x3CU);
    byte(0x89U) = 0U;
    byte(0x8BU) = 0U;
    byte(0x86U) = 0xFFU;
    const auto v = u32(word(0x72U));
    if (u16(v) == 0U) byte(0x86U) = 0U;
    if (u16(v) == 1U) byte(0x86U) = 0xFFU;
    byte(0x8AU) = byte(0x86U);
    word(0x64U, 0x8800U);
    word(0x1EU, 0x8800U);
    word(0x4EU, u16(difficulty(0xF7CF4U)));
    lng(0x50U, 0x65AACU);
    if (byte(0x86U) != 0U) {
        registry(0x65AE2U);
    } else {
        registry(0x65AD4U);
    }
    palette(0x9CU, 0U);
    palette(0x9DU, 0U);
    palette(0x1DU, 0U);
    byte(0x12U) = byte(0x17U);
    flash_palette(0x30BU);
    refresh();
    if (sword(0x3CU) >= 0xA0) {
        snap_to_floor();
        f_06722C();
        return;
    }
    byte(0x13U) |= 1U;
    snap_to_floor();
    f_06722C();
}

// P1 0x06722C..0x067265, state
void CampaignActor::f_06722C() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    collide_surface();
    const auto d2 = u32(was_x);
    const auto d3 = u32(was_y);
    if (f_06841E(d2, d3)) {
        f_067266();
        return;
    }
    refresh();
    f_067D68();
    if (!f_067E12()) {
        set(0x672F0U);
        return;
    }
    set(0x675B2U);
}

// P1 0x067266..0x06729B, state
void CampaignActor::f_067266() {
    if (byte(0x86U) == 0U) {
        anim(0x65CDAU, 0x100U);
    } else {
        anim(0x65CACU, 0x100U);
    }
    byte(0x89U) = 0xFFU;
    set(0x6729CU);
    f_06729C();
}

// P1 0x06729C..0x0672EF, state
void CampaignActor::f_06729C() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    stand();
    const auto d2 = u32(was_x);
    const auto d3 = u32(was_y);
    const auto carry = f_06841E(d2, d3);
    byte(0x89U) = u8(carry ? 0xFFU : 0U);
    if (!carry) {
        f_06722C();
        return;
    }
    if (tick()) {
        if (byte(0x8BU) != 0U) {
            anim(lng(0x82U), 0x100U);
            byte(0x8BU) = 0U;
        }
    }
    f_068054();
    if (gone) return;
    byte(0x58U) = 0U;
}

// P1 0x0672F0..0x067307, state
void CampaignActor::f_0672F0() {
    refresh();
    f_067D68();
    f_067E32();
    f_067EA0();
    set(0x67308U);
    f_067308();
}

// P1 0x067308..0x06743B, state
void CampaignActor::f_067308() {
    bool carry{};
    bool carry_2{};
    u16 d7{};
    u16 v{};
    if (bit(0x13U, 6U)) {
        slide_surface();
    } else {
        fall_surface();
    }
    carry = hurt();
    if (carry && byte(0x89U) != 0U && !bit(0x14U, 7U) && byte(0x87U) == 0U && byte(0x8BU) == 0U) {
        byte(0x8BU) = 0xFFU;
        lng(0x82U, lng(0x20U));
        carry_2 = f_003658();
        d7 = u16(!carry_2 ? 0U : 4U);
        anim(r32(s16(byte(0x86U) != 0U ? d7 : d7 | 8U) + 0x65C7CU), 0x100U);
    }
    if (byte(0x86U) == 0U) {
        lng(0x50U, 0x65AC8U);
    } else {
        lng(0x50U, 0x65AACU);
    }
    if (tick()) {
        if (byte(0x8BU) != 0U) {
            anim(lng(0x82U), 0x100U);
            byte(0x8BU) = 0U;
        }
    }
    f_067D68();
    if (byte(0x8BU) == 0U) {
        v = u16(word(0x78U) + word(0x74U));
        if (s32(lng(0x60U)) >= 0) {
            if (s16(v) > sword(0x3CU)) goto at_06740E;
        } else if (s16(v) < sword(0x3CU)) goto at_06740E;
        byte(0x88U) = 0xFFU;
        set(0x676F8U);
    }
at_06740E:
    if (s32(lng(0x60U)) >= 0) {
        strike(0x65B00U);
    } else {
        strike(0x65AF0U);
    }
    f_067EFA();
    f_068054();
    if (gone) return;
    byte(0x58U) = 0U;
}

// P1 0x06743C..0x067489, state
void CampaignActor::f_06743C() {
    if (lng(0x60U) != 0U) {
        f_0676F8();
        return;
    }
    word(0x7AU, u16(difficulty(0xF7D58U)));
    if (byte(0x86U) == 0U) {
        anim(0x65CDAU, 0x100U);
    } else {
        anim(0x65CACU, 0x100U);
    }
    byte(0x89U) = 0xFFU;
    set(0x6748AU);
    f_06748A();
}

// P1 0x06748A..0x0675B1, state
void CampaignActor::f_06748A() {
    lng(0x60U, 0U);
    if (bit(0x13U, 6U)) {
        slide_surface();
    } else {
        fall_surface();
    }
    const auto carry = hurt();
    if (carry && byte(0x89U) != 0U && !bit(0x14U, 7U) && byte(0x87U) == 0U && byte(0x8BU) == 0U) {
        byte(0x8BU) = 0xFFU;
        lng(0x82U, lng(0x20U));
        const auto carry_2 = f_003658();
        const auto d7 = u16(!carry_2 ? 0U : 4U);
        anim(r32(s16(byte(0x86U) != 0U ? d7 : d7 | 8U) + 0x65C7CU), 0x100U);
    }
    if (byte(0x86U) == 0U) {
        lng(0x50U, 0x65AC8U);
    } else {
        lng(0x50U, 0x65AACU);
    }
    if (tick()) {
        if (byte(0x8BU) != 0U) {
            anim(lng(0x82U), 0x100U);
            byte(0x8BU) = 0U;
        }
    }
    if (byte(0x8BU) == 0U) {
        const auto v = u32(word(0x7AU));
        word(0x7AU, v - 1U);
        if (u16(v) < 1U) {
            word(0x7AU, 0U);
            byte(0x89U) = 0U;
            f_067D68();
            if (word(0x74U) == word(0x76U)) {
                if (!f_067E12()) {
                    set(0x672F0U);
                } else {
                    set(0x6743CU);
                }
            } else {
                set(0x672F0U);
            }
        }
    }
    f_067EFA();
    f_068054();
    if (gone) return;
    byte(0x58U) = 0U;
}

// P1 0x0675B2..0x0675EF, state
void CampaignActor::f_0675B2() {
    if (lng(0x60U) != 0U) {
        f_0676F8();
        return;
    }
    if (byte(0x86U) == 0U) {
        anim(0x65CDAU, 0x100U);
    } else {
        anim(0x65CACU, 0x100U);
    }
    byte(0x89U) = 0xFFU;
    set(0x675F0U);
    f_0675F0();
}

// P1 0x0675F0..0x0676F7, state
void CampaignActor::f_0675F0() {
    lng(0x60U, 0U);
    if (bit(0x13U, 6U)) {
        slide_surface();
    } else {
        fall_surface();
    }
    const auto carry = hurt();
    if (carry && byte(0x89U) != 0U && !bit(0x14U, 7U) && byte(0x87U) == 0U && byte(0x8BU) == 0U) {
        byte(0x8BU) = 0xFFU;
        lng(0x82U, lng(0x20U));
        const auto carry_2 = f_003658();
        const auto d7 = u16(!carry_2 ? 0U : 4U);
        anim(r32(s16(byte(0x86U) != 0U ? d7 : d7 | 8U) + 0x65C7CU), 0x100U);
    }
    if (byte(0x86U) == 0U) {
        lng(0x50U, 0x65AC8U);
    } else {
        lng(0x50U, 0x65AACU);
    }
    if (tick()) {
        if (byte(0x8BU) != 0U) {
            anim(lng(0x82U), 0x100U);
            byte(0x8BU) = 0U;
        }
    }
    const auto v = word(0x3CU);
    if (s16(v) >= 0x30 && s16(v) <= 0x120 && byte(0x8BU) == 0U) {
        byte(0x89U) = 0U;
        byte(0x88U) = 0xFFU;
        set(0x6743CU);
    }
    f_067EFA();
    f_068054();
    if (gone) return;
    byte(0x58U) = 0U;
}

// P1 0x0676F8..0x06772D, state
void CampaignActor::f_0676F8() {
    lng(0x60U, 0U);
    if (byte(0x86U) == 0U) {
        anim(0x65EB2U, 0x100U);
        set(0x6772EU);
        f_06772E();
        return;
    }
    anim(0x65E60U, 0x100U);
    set(0x6772EU);
    f_06772E();
}

// P1 0x06772E..0x067819, state
void CampaignActor::f_06772E() {
    if (bit(0x13U, 6U)) {
        slide_surface();
    } else {
        fall_surface();
    }
    const auto carry = hurt();
    if (carry && byte(0x89U) != 0U && !bit(0x14U, 7U) && byte(0x87U) == 0U && byte(0x8BU) == 0U) {
        byte(0x8BU) = 0xFFU;
        lng(0x82U, lng(0x20U));
        const auto carry_2 = f_003658();
        const auto d7 = u16(!carry_2 ? 0U : 4U);
        anim(r32(s16(byte(0x86U) != 0U ? d7 : d7 | 8U) + 0x65C7CU), 0x100U);
    }
    if (byte(0x86U) == 0U) {
        lng(0x50U, 0x65AC8U);
    } else {
        lng(0x50U, 0x65AACU);
    }
    bool carry_3{};
    if (!tick()) {
        carry_3 = false;
    } else {
        if (byte(0x8BU) != 0U) {
            anim(lng(0x82U), 0x100U);
            byte(0x8BU) = 0U;
        }
        carry_3 = true;
    }
    if (carry_3 && byte(0x8BU) == 0U) set(0x6743CU);
    f_067EFA();
    f_068054();
    if (gone) return;
    byte(0x58U) = 0U;
}

// P1 0x06781A..0x06784F, state
void CampaignActor::f_06781A() {
    byte(0x87U) = 0xFFU;
    if (byte(0x86U) == 0U) {
        anim(0x66158U, 0x100U);
        set(0x67850U);
        f_067850();
        return;
    }
    anim(0x661C8U, 0x100U);
    set(0x67850U);
    f_067850();
}

// P1 0x067850..0x067983, state
void CampaignActor::f_067850() {
    lng(0x60U, 0U);
    if (bit(0x13U, 6U)) {
        slide_surface();
    } else {
        fall_surface();
    }
    const auto carry = hurt();
    if (carry && byte(0x89U) != 0U && !bit(0x14U, 7U) && byte(0x87U) == 0U && byte(0x8BU) == 0U) {
        byte(0x8BU) = 0xFFU;
        lng(0x82U, lng(0x20U));
        const auto carry_2 = f_003658();
        const auto d7 = u16(!carry_2 ? 0U : 4U);
        anim(r32(s16(byte(0x86U) != 0U ? d7 : d7 | 8U) + 0x65C7CU), 0x100U);
    }
    if (byte(0x86U) == 0U) {
        lng(0x50U, 0x65AC8U);
    } else {
        lng(0x50U, 0x65AACU);
    }
    if (byte(0x86U) != 0U) {
        registry(0x65AE2U);
    } else {
        registry(0x65AD4U);
    }
    bool carry_3{};
    if (!tick()) {
        carry_3 = false;
    } else {
        if (byte(0x8BU) != 0U) {
            anim(lng(0x82U), 0x100U);
            byte(0x8BU) = 0U;
        }
        carry_3 = true;
    }
    if (carry_3) {
        byte(0x86U) = u8(byte(0x86U) == 0U ? 0xFFU : 0U);
        byte(0x87U) = 0U;
        if (byte(0x86U) != 0U) {
            registry(0x65AE2U);
        } else {
            registry(0x65AD4U);
        }
        set(0x6743CU);
    }
    f_067EFA();
    f_068054();
    if (gone) return;
    byte(0x58U) = 0U;
}

// P1 0x067984..0x06798F, state
void CampaignActor::f_067984() {
    lng(0x60U, 0U);
    byte(0x89U) = 0U;
    word(0x7EU, 0U);
    f_067990();
}

// P1 0x067990..0x067A27, state
void CampaignActor::f_067990() {
    const auto v = u16(word(0x7EU) & 3U);
    const auto v_2 = u16(v + v);
    anim(r32((byte(0x86U) == 0U ? 0x65C4CU : 0x65C3CU) + s16(v_2 + v_2)), 0x100U);
    if (word(0x7EU) != 0U) {
        word(0x80U, 1U);
    } else {
        word(0x80U, u16(difficulty(0xF7D9CU)));
    }
    const auto a0 = u32(spawn(0x68724U, 0x1DU).a0);
    place(a0, 0U, 0U);
    w8(a0 + 0x86U, byte(0x86U));
    w16(a0 + 0x7EU, word(0x7EU));
    w16(a0 + 0x7EU, r16(a0 + 0x7EU) & 3U);
    w16(a0 + 0x80U, word(0x80U));
    if (!bit(0x13U, 0U)) {
        set(0x67A28U);
        f_067A28();
        return;
    }
    w8(a0 + 0x13U, r8(a0 + 0x13U) | 1U);
    set(0x67A28U);
    f_067A28();
}

// P1 0x067A28..0x067B13, state
void CampaignActor::f_067A28() {
    if (bit(0x13U, 6U)) {
        slide_surface();
    } else {
        fall_surface();
    }
    const auto carry = hurt();
    if (carry && byte(0x89U) != 0U && !bit(0x14U, 7U) && byte(0x87U) == 0U && byte(0x8BU) == 0U) {
        byte(0x8BU) = 0xFFU;
        lng(0x82U, lng(0x20U));
        const auto carry_2 = f_003658();
        const auto d7 = u16(!carry_2 ? 0U : 4U);
        anim(r32(s16(byte(0x86U) != 0U ? d7 : d7 | 8U) + 0x65C7CU), 0x100U);
    }
    if (byte(0x86U) == 0U) {
        lng(0x50U, 0x65AC8U);
    } else {
        lng(0x50U, 0x65AACU);
    }
    if (tick()) {
        if (byte(0x8BU) != 0U) {
            anim(lng(0x82U), 0x100U);
            byte(0x8BU) = 0U;
        }
    }
    const auto v = u32(word(0x80U));
    word(0x80U, v - 1U);
    if (u16(v) < 1U && byte(0x8BU) == 0U) set(0x67B14U);
    f_068054();
    if (gone) return;
    byte(0x58U) = 0U;
}

// P1 0x067B14..0x067B4D, state
void CampaignActor::f_067B14() {
    free_children();
    const auto v = u16(word(0x7EU) & 3U);
    const auto v_2 = u16(v + v);
    anim(r32((byte(0x86U) == 0U ? 0x65C6CU : 0x65C5CU) + s16(v_2 + v_2)), 0x100U);
    set(0x67B4EU);
    f_067B4E();
}

// P1 0x067B4E..0x067C67, state
void CampaignActor::f_067B4E() {
    if (bit(0x13U, 6U)) {
        slide_surface();
    } else {
        fall_surface();
    }
    const auto carry = hurt();
    if (carry && byte(0x89U) != 0U && !bit(0x14U, 7U) && byte(0x87U) == 0U && byte(0x8BU) == 0U) {
        byte(0x8BU) = 0xFFU;
        lng(0x82U, lng(0x20U));
        const auto carry_2 = f_003658();
        const auto d7 = u16(!carry_2 ? 0U : 4U);
        anim(r32(s16(byte(0x86U) != 0U ? d7 : d7 | 8U) + 0x65C7CU), 0x100U);
    }
    if (byte(0x86U) == 0U) {
        lng(0x50U, 0x65AC8U);
    } else {
        lng(0x50U, 0x65AACU);
    }
    bool carry_3{};
    if (!tick()) {
        carry_3 = false;
    } else {
        if (byte(0x8BU) != 0U) {
            anim(lng(0x82U), 0x100U);
            byte(0x8BU) = 0U;
        }
        carry_3 = true;
    }
    if (carry_3 && byte(0x8BU) == 0U) {
        word(0x7EU, word(0x7EU) + 1U);
        const auto d0 = u32(difficulty(0xF7D7AU));
        if (word(0x7EU) < u16(d0)) {
            set(0x67990U);
        } else {
            byte(0x8AU) = byte(0x86U);
            word(0x7CU, 0x3CU);
            set(0x6743CU);
        }
    }
    f_068054();
    if (gone) return;
    byte(0x58U) = 0U;
}

// P1 0x067C68..0x067C97, state
void CampaignActor::f_067C68() {
    if (byte(0x86U) == 0U) {
        anim(0x66CD0U, 0x100U);
        f_067CC4();
        return;
    }
    anim(0x66C06U, 0x100U);
    f_067CC4();
}

// P1 0x067C98..0x067CC3, state
void CampaignActor::f_067C98() {
    if (byte(0x86U) == 0U) {
        anim(0x66F4CU, 0x100U);
        f_067CC4();
        return;
    }
    anim(0x66D9AU, 0x100U);
    f_067CC4();
}

// P1 0x067CC4..0x067CE1, routine
void CampaignActor::f_067CC4() {
    lng(0x60U, 0U);
    registry(0U);
    sound(0x1021U);
    set(0x67CE2U);
    f_067CE2();
}

// P1 0x067CE2..0x067D67, state
void CampaignActor::f_067CE2() {
    if (bit(0x13U, 6U)) {
        slide_surface();
    } else {
        fall_surface();
    }
    bool carry{};
    if (!tick()) {
        carry = false;
    } else {
        if (byte(0x8BU) != 0U) {
            anim(lng(0x82U), 0x100U);
            byte(0x8BU) = 0U;
        }
        carry = true;
    }
    if (!carry) return;
    sound(0x102FU);
    f_0062AA();
    const auto a0 = u32(spawn(0xD04F0U, 0x2CU, 0x1013ECU).a0);
    place(a0, 0U, 0U);
    leave();
}

// P1 0x067D68..0x067D9D, routine
void CampaignActor::f_067D68() {
    if (word(0x6CU) == 0U) {
        word(0x74U, f_003084(word(0x6EU), 0U).d0);
        word(0x76U, f_003084(word(0x70U), 0U).d0);
        return;
    }
    word(0x74U, word(0x6EU));
    word(0x76U, word(0x70U));
}

// P1 0x067DE4..0x067E11, routine
u16 CampaignActor::f_067DE4() {
    const auto d0 = u16(!bit(0x13U, 0U) ? 0U : 1U);
    const u16 d0_2 = byte(0x86U) == 0U ? d0 : u16(d0 | 2U);
    const u16 d0_3 = s32(lng(0x60U)) < 0 ? d0_2 : u16(d0_2 | 4U);
    const auto v = u16(d0_3 + d0_3);
    return u16(v + v);
}

// P1 0x067E12..0x067E31, routine
bool CampaignActor::f_067E12() {
    const auto v = word(0x3CU);
    if (s16(v) > sword(0x76U) || s16(v) < sword(0x74U)) return false;
    return true;
}

// P1 0x067E32..0x067E9F, routine
void CampaignActor::f_067E32() {
    const auto v = u32(word(0x76U));
    const auto v_2 = u32(word(0x74U));
    const auto v_3 = u16(v - v_2);
    u16 d0{};
    if (u16(v) == u16(v_2)) {
        d0 = v_3;
    } else {
        const auto d0_2 = u16(random(v_3));
        d0 = d0_2;
    }
    word(0x78U, d0);
    const auto v_4 = u16(d0 + word(0x74U));
    const auto v_5 = word(0x3CU);
    if (s16(v_4) >= s16(v_5)) {
        if (s16(v_4 - v_5) < 0x10) {
            word(0x78U, word(0x78U) + 0x10U);
            if (s16(word(0x78U) + word(0x74U)) > sword(0x76U)) word(0x78U, word(0x74U) - word(0x76U));
        }
        return;
    }
    if (s16(v_5 - v_4) >= 0x10) return;
    const auto v_6 = u32(word(0x78U));
    word(0x78U, v_6 - 0x10U);
    if (u16(v_6) >= 0x10U) return;
    word(0x78U, 0U);
}

// P1 0x067EA0..0x067EF9, routine
void CampaignActor::f_067EA0() {
    if (s16(word(0x78U) + word(0x74U)) > sword(0x3CU)) {
        lng(0x60U, u32(difficulty(0xF7D36U)) << 8);
    } else {
        lng(0x60U, 0U - (u32(difficulty(0xF7D36U)) << 8));
    }
    const u16 d0 = f_067DE4();
    anim(r32(s16(d0) + 0x65C8CU), 0x100U);
}

// P1 0x067EFA..0x067F37, routine
void CampaignActor::f_067EFA() {
    if (byte(0x88U) == 0U) return;
    const auto v = u32(word(0x7CU));
    word(0x7CU, v - 1U);
    if (u16(v) >= 1U) return;
    word(0x7CU, 0U);
    if (byte(0x87U) != 0U || byte(0x8BU) != 0U) return;
    if (!f_067F38()) {
        set(0x67984U);
        return;
    }
    set(0x6781AU);
}

// P1 0x067F38..0x067FCB, routine
bool CampaignActor::f_067F38() {
    const auto v = u32(word(0x72U));
    if (u16(v) == 0U || u16(v) == 1U) return false;
    if (u16(v) == 2U) {
        if (byte(0x86U) != byte(0x8AU)) return false;
        return true;
    }
    if (u16(v) != 3U) return true;
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) return true;
    const u16 v_2 = peek16(a0 + 0x3CU);
    const u16 d0 = s16(v_2) >= 0 ? v_2 : u16(0U - v_2);
    const auto v_3 = u16(d0 - 0x7EU);
    const auto v_4 = u16(d0 - 0x70U);
    if (s16(r16(a0 + 0x40U) - word(0x40U)) >= 0x40 || s16(s16(v_3) >= 0 ? v_3 : 0U - v_3) >= s16(s16(v_4) >= 0 ? v_4 : 0U - v_4)) {
        if (byte(0x86U) != 0U) return false;
        return true;
    }
    if (byte(0x86U) == 0U) return false;
    return true;
}

// P1 0x067FCC..0x068053, animation callback
void CampaignActor::f_067FCC() {
    sound(0x1064U);
    const auto a0 = u32(spawn(0x68096U, 0xEU, 0x1013ECU).a0);
    const u32 a4 = byte(0x86U) == 0U ? 0x66BF6U : 0x66BE6U;
    const auto v = u16(word(0x7EU) & 3U);
    const auto v_2 = u16(v + v);
    const auto v_3 = u16(v_2 + v_2);
    const auto v_4 = r16(a4 + s16(v_3));
    place(a0, !bit(0x13U, 0U) ? v_4 : u16(0U - v_4), r16(a4 + 2U + s16(v_3)));
    w16(a0 + 0x6CU, word(0x7EU));
    w16(a0 + 0x6CU, r16(a0 + 0x6CU) & 3U);
    w8(a0 + 0x74U, byte(0x86U));
    if (!bit(0x13U, 0U)) {
        w8(a0 + 0x13U, r8(a0 + 0x13U) & 0xFEU);
        return;
    }
    w8(a0 + 0x13U, r8(a0 + 0x13U) | 1U);
}

// P1 0x068054..0x068095, routine
void CampaignActor::f_068054() {
    if (byte(0x87U) == 0U && bit(0x14U, 7U)) {
        if (byte(0x58U) != 0xDU) {
            set(0x67C98U);
        } else {
            set(0x67C68U);
        }
    }
    if (!offscreen(0x65B2CU)) return;
    leave();
}

// P1 0x068096..0x06812D, state
void CampaignActor::f_068096() {
    byte(0x13U) |= 0x20U;
    if (byte(0x74U) == 0U) {
        lng(0x30U, 0xFFFA8000U);
        lng(0x34U, 0U);
        byte(0x75U) = 0x20U;
    } else {
        lng(0x30U, 0xFFFD0000U);
        lng(0x34U, 0x28000U);
        byte(0x75U) = 0x18U;
    }
    if (bit(0x13U, 0U)) lng(0x30U, 0U - lng(0x30U));
    byte(0x76U) = 0U;
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    word(0x4EU, u16(difficulty(0xF7DBEU)));
    lng(0x50U, 0x65B10U);
    palette(0x9CU, 0U);
    anim(0x669E0U, 0x100U);
    set(0x6812EU);
    f_06812E();
}

// P1 0x06812E..0x06821D, state
void CampaignActor::f_06812E() {
    collide_surface();
    if (!bit(0x13U, 6U)) byte(0x75U) = u8(u32(heading(u16(s32(lng(0x30U)) >> 12), u16(s32(lng(0x34U)) >> 12))) >> 2);
    tick();
    if (!bit(0x13U, 6U) && !bit(0x14U, 0U) && !bit(0x14U, 7U)) {
        hurt();
        byte(0x58U) = 0U;
        const auto d7 = u16(byte(0x75U));
        const auto v = u16(d7 + d7);
        if (u16(u32(strike(r32(s16(v + v) + 0x6831EU)).hit_class)) == 0U) {
            if (offscreen(0x65B2CU)) {
                leave();
                return;
            }
            lng(0x34U, lng(0x34U) - 0x5000U);
            const u32 v_2 = byte(0x76U) & 1U;
            byte(0x76U) = u8(v_2);
            if (u8(v_2) != 0U) {
                byte(0x76U) = u8(byte(0x76U) + 1U);
                return;
            }
            const auto v_3 = u16(byte(0x75U) & 0x3FU);
            const auto v_4 = u16(v_3 + v_3);
            const auto v_5 = u16(v_4 + v_4);
            const auto v_6 = r16(s16(v_5) + 0x65B3CU);
            f_0CE5D4(bit(0x13U, 0U) ? v_6 : u16(0U - v_6), u16(0U - r16(s16(v_5) + 0x65B3EU)));
            byte(0x76U) = u8(byte(0x76U) + 1U);
            return;
        }
    }
    sound(0x1022U);
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    release_palettes();
    f_00507E();
}

// P1 0x06841E..0x068433, routine
bool CampaignActor::f_06841E(u32 d2, u32 d3) {
    return surface_tag(lng(0x28U), lng(0x2CU), lng(0x38U), 3U, d2, d3).carry;
}

// P1 0x068578..0x0685C3, state
void CampaignActor::f_068578() {
    if (byte(0x86U) == 0U) {
        anim(0x684D6U, 0x100U);
    } else {
        anim(0x68434U, 0x100U);
    }
    word(0x64U, 0xE0F0U);
    word(0x1EU, 0xE0F0U);
    palette(0x9DU, 0U);
    set(0x685C4U);
    f_0685C4();
}

// P1 0x0685C4..0x0685DB, state
void CampaignActor::f_0685C4() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x068724..0x06877B, state
void CampaignActor::f_068724() {
    const auto v = u16(word(0x7EU) & 3U);
    const auto v_2 = u16(v + v);
    anim(r32((byte(0x86U) == 0U ? 0x685F0U : 0x685DCU) + s16(v_2 + v_2)), 0x100U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    palette(0x9DU, 0U);
    sound(0x10A3U);
    set(0x6877CU);
    f_06877C();
}

// P1 0x06877C..0x0687AF, state
void CampaignActor::f_06877C() {
    refresh();
    if ((r8(lng(0xCU) + 0x14U) & 0x80U) != 0U) {
        leave();
        return;
    }
    if (!f_0022C2().carry) {
        leave();
        return;
    }
    tick();
    const auto v = u32(word(0x80U));
    word(0x80U, v - 1U);
    if (u16(v) >= 1U) return;
    leave();
}

// P1 0x0688B6..0x0688CB, animation callback
void CampaignActor::f_0688B6() {
    spawn(0x69118U, 0x1DU);
    byte(0x7FU) = 0xFFU;
}

// P1 0x06BA82..0x06BA95, state
void CampaignActor::f_06BA82() {
    anim(0x6B8DAU, 0x100U);
    f_06BAD2();
}

// P1 0x06BA96..0x06BAA9, state
void CampaignActor::f_06BA96() {
    anim(0x6B864U, 0x100U);
    f_06BAD2();
}

// P1 0x06BAAA..0x06BABD, state
void CampaignActor::f_06BAAA() {
    anim(0x6B7EEU, 0x100U);
    f_06BAD2();
}

// P1 0x06BABE..0x06BAD1, state
void CampaignActor::f_06BABE() {
    anim(0x6B950U, 0x100U);
    f_06BAD2();
}

// P1 0x06BAD2..0x06BAFF, routine
void CampaignActor::f_06BAD2() {
    palette(0x3ADU, 0U);
    word(0x64U, 0xFFF1U);
    word(0x1EU, 0xFFF1U);
    f_003076(word(0x6CU), word(0x6EU));
    set(0x6BB00U);
    f_06BB00();
}

// P1 0x06BB00..0x06BB41, state
void CampaignActor::f_06BB00() {
    refresh();
    tick();
    if (f_08F14C()) {
        leave();
        return;
    }
    if (s8(f_0D43FC()) >= 0) {
        leave();
        return;
    }
    if (!f_0022C2().carry) {
        leave();
        return;
    }
    if (!offscreen(0x69BA4U)) return;
    leave();
}

// P1 0x06BB42..0x06BB73, state
void CampaignActor::f_06BB42() {
    f_003076(word(0x6CU), word(0x6EU));
    anim(0x6B9ECU, 0x100U);
    palette(0x3B0U, 0U);
    set(0x6BB74U);
    f_06BB74();
}

// P1 0x06BB74..0x06BBB9, state
void CampaignActor::f_06BB74() {
    refresh();
    word(0x1EU, r16(lng(0xCU) + 0x1EU));
    word(0x1EU, word(0x1EU) - 3U);
    tick();
    if (s8(f_0D43FC()) < 0) {
        leave();
        return;
    }
    if (!f_0022C2().carry) {
        leave();
        return;
    }
    if (!offscreen(0x69BACU)) return;
    leave();
}

// P1 0x06BBBA..0x06BBD7, routine
void CampaignActor::f_06BBBA(u16 d0, u16 d1) {
    const auto a0 = u32(spawn(0x6BABEU, 0x1DU).a0);
    w16(a0 + 0x6CU, d0);
    w16(a0 + 0x6EU, d1);
}

// P1 0x06BBD8..0x06BBED, routine
void CampaignActor::f_06BBD8(u16 d0, u16 d1) {
    const auto a0 = u32(spawn(0x6BB42U, 0x1DU).a0);
    w16(a0 + 0x6CU, d0);
    w16(a0 + 0x6EU, d1);
}

// P1 0x071230..0x071255, state
void CampaignActor::f_071230() {
    lng(0x50U, 0x71D56U);
    const u16 d0 = f_071918();
    word(0x80U, d0);
    word(0x82U, d0);
    byte(0x8EU) = 0U;
    if (word(0x6EU) != word(0x7AU)) {
        f_07136E();
        return;
    }
    f_071256();
}

// P1 0x071256..0x071267, state
void CampaignActor::f_071256() {
    f_071944();
    f_07192A();
    f_0712F0();
    set(0x71268U);
    f_071268();
}

// P1 0x071268..0x0712D3, state
void CampaignActor::f_071268() {
    f_0717B8();
    if (!bit(0x13U, 6U)) {
        f_071666();
        return;
    }
    if (bit(0x14U, 0U)) set(0x7136EU);
    if (!f_0718D4()) {
        word(0x82U, word(0x80U));
        word(0x70U, word(0x70U) & 0xFFFDU);
        if (f_07194A()) set(0x7136EU);
    } else {
        if (word(0x70U) == 0U) {
            const auto v = u32(word(0x82U));
            word(0x82U, v - 1U);
            if (u16(v) < 1U) set(0x713A4U);
        }
    }
    if (!f_0712D4()) {
        f_071666();
        return;
    }
    set(0x71310U);
    f_071666();
}

// P1 0x0712D4..0x0712EF, routine
bool CampaignActor::f_0712D4() {
    const auto carry = f_07190C();
    if (carry || byte(0x91U) != 0U) return false;
    return true;
}

// P1 0x0712F0..0x07130F, routine
void CampaignActor::f_0712F0() {
    const auto d0 = u16(byte(0x8EU));
    const auto v = u16(d0 + d0);
    anim(r32(s16(v + v) + 0x71A48U), 0x100U);
}

// P1 0x071310..0x071333, state
void CampaignActor::f_071310() {
    const auto a0 = u32(spawn(0x716B2U, 0xEU).a0);
    f_0036C2(a0);
    byte(0x5EU) = 0U;
    f_07134E();
    set(0x71334U);
    f_071334();
}

// P1 0x071334..0x07134D, state
void CampaignActor::f_071334() {
    if (byte(0x5EU) == 0U) {
        f_0717B8();
        f_071666();
        return;
    }
    byte(0x91U) = 0xFU;
    f_071256();
}

// P1 0x07134E..0x07136D, routine
void CampaignActor::f_07134E() {
    const auto d0 = u16(byte(0x8EU));
    const auto v = u16(d0 + d0);
    anim(r32(s16(v + v) + 0x71ABAU), 0x100U);
}

// P1 0x07136E..0x071387, state
void CampaignActor::f_07136E() {
    anim(0x71C18U, 0x100U);
    lng(0x60U, 0U);
    set(0x71388U);
    f_071388();
}

// P1 0x071388..0x0713A3, state
void CampaignActor::f_071388() {
    if (!f_0717B8()) {
        f_071666();
        return;
    }
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    byte(0x8EU) = 0U;
    set(0x71256U);
    f_071666();
}

// P1 0x0713A4..0x0713CD, state
void CampaignActor::f_0713A4() {
    anim(0x71B94U, 0x100U);
    const u16 d0 = f_071918();
    word(0x80U, d0);
    word(0x82U, d0);
    lng(0x60U, 0U);
    lng(0x30U, 0U);
    set(0x713CEU);
    f_0713CE();
}

// P1 0x0713CE..0x0713F7, state
void CampaignActor::f_0713CE() {
    f_0717B8();
    const auto v = u32(word(0x82U));
    word(0x82U, v - 1U);
    if (u16(v) < 1U) {
        word(0x70U, word(0x70U) | 2U);
        set(0x71230U);
    }
    if (f_0718D4()) {
        f_071666();
        return;
    }
    set(0x71230U);
    f_071666();
}

// P1 0x0713F8..0x07149F, state
void CampaignActor::f_0713F8() {
    sound(0x103FU);
    if (byte(0x58U) != 0xAU) {
        if (byte(0x58U) == 0xBU || ((byte(0x59U) + 1U) & 7U) > 2U) {
            f_00B50E();
            return;
        }
    }
    if (u16(u32(random(4U))) == 0U) {
        const auto v = u32(byte(0x58U));
        if (u8(v) >= 0x14U) {
            f_00B50E();
            return;
        }
        const auto v_2 = u16(v + v);
        switch (u16(v_2 + v_2)) {
        case 0U: {
            f_00B50E();
            return;
        }
        case 4U: {
            f_00B50E();
            return;
        }
        case 8U: {
            f_00B50E();
            return;
        }
        case 0xCU: {
            break;
        }
        case 0x10U: {
            break;
        }
        case 0x14U: {
            f_00B50E();
            return;
        }
        case 0x18U: {
            f_00B50E();
            return;
        }
        case 0x1CU: {
            f_00B50E();
            return;
        }
        case 0x20U: {
            f_00B50E();
            return;
        }
        case 0x24U: {
            f_00B50E();
            return;
        }
        case 0x28U: {
            f_00B50E();
            return;
        }
        case 0x2CU: {
            f_00B50E();
            return;
        }
        case 0x30U: {
            f_00B50E();
            return;
        }
        case 0x34U: {
            f_00B50E();
            return;
        }
        case 0x38U: {
            f_00B50E();
            return;
        }
        case 0x3CU: {
            f_00B50E();
            return;
        }
        case 0x40U: {
            f_00B50E();
            return;
        }
        case 0x44U: {
            f_00B50E();
            return;
        }
        case 0x48U: {
            f_00B50E();
            return;
        }
        case 0x4CU: {
            f_00B50E();
            return;
        }
        default: fail();
        }
    } else {
        const auto v_3 = u32(byte(0x58U));
        if (u8(v_3) < 0x14U) {
            const auto v_4 = u16(v_3 + v_3);
            switch (u16(v_4 + v_4)) {
            case 0U: {
                break;
            }
            case 4U: {
                break;
            }
            case 8U: {
                f_00B50E();
                return;
            }
            case 0xCU: {
                break;
            }
            case 0x10U: {
                break;
            }
            case 0x14U: {
                break;
            }
            case 0x18U: {
                break;
            }
            case 0x1CU: {
                break;
            }
            case 0x20U: {
                break;
            }
            case 0x24U: {
                f_00B50E();
                return;
            }
            case 0x28U: {
                break;
            }
            case 0x2CU: {
                break;
            }
            case 0x30U: {
                break;
            }
            case 0x34U: {
                break;
            }
            case 0x38U: {
                break;
            }
            case 0x3CU: {
                break;
            }
            case 0x40U: {
                break;
            }
            case 0x44U: {
                break;
            }
            case 0x48U: {
                break;
            }
            case 0x4CU: {
                break;
            }
            default: fail();
            }
        }
    }
    f_090670();
    anim(0x71C56U, 0x100U);
    const auto got = spawn(0x7172EU, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0U, 0x10U);
    f_08BF20();
    if (byte(0x58U) == 0xAU) {
        lng(0x30U, 0x640000U);
    } else {
        lng(0x30U, 0x200000U);
    }
    lng(0x34U, 0x60000U);
    lng(0x7CU, 0x20000U);
    if (s8(byte(0x59U)) < 0) {
        byte(0x13U) |= 1U;
        lng(0x30U, 0U - lng(0x30U));
        lng(0x7CU, 0U - lng(0x7CU));
    } else {
        byte(0x13U) &= 0xFEU;
    }
    lng(0x60U, lng(0x30U));
    byte(0x13U) &= 0xBFU;
    set(0x715B4U);
    f_0715B4();
}

// P1 0x0715B4..0x071601, state
void CampaignActor::f_0715B4() {
    f_071602();
    tick();
    f_07169A();
    if (gone) return;
    if (bit(0x14U, 3U)) {
        const auto v = u32(byte(0x8CU));
        if (u8(v) != 0U) {
            byte(0x8CU) = u8(v - 1U);
            return;
        }
        leave();
        return;
    }
    const auto v_2 = u32(byte(0x8CU));
    if (u8(v_2) != 0U) {
        u8 d0{};
        if (u8(v_2) != 1U) {
            d0 = u8(v_2 - 1U);
        } else {
            byte(0x14U) |= 8U;
            d0 = u8(0x1EU);
        }
        byte(0x8CU) = d0;
    }
}

// P1 0x071602..0x071665, routine
void CampaignActor::f_071602() {
    if (!bit(0x13U, 6U)) {
        lng(0x34U, lng(0x34U) + (s32(0xFFF40000U - lng(0x34U)) >> 4));
        lng(0x30U, lng(0x30U) + (s32(lng(0x7CU) - lng(0x30U)) >> 1));
        lng(0x60U, lng(0x30U));
        collide_surface();
    } else {
        lng(0x60U, lng(0x60U) + (s32(lng(0x7CU) - lng(0x60U)) >> 3));
        slide_surface();
    }
    const auto flag = bit(0x13U, 6U);
    byte(0x8DU) = u8(flag ? 0xFFU : 0U);
    if (!flag) return;
    lng(0x7CU, 0U);
}

// P1 0x071666..0x071699, routine
void CampaignActor::f_071666() {
    f_07169A();
    if (gone) return;
    if (hurt()) {
        if (!bit(0x14U, 7U)) {
            byte(0x58U) = 0U;
        } else {
            set(0x713F8U);
        }
    }
    if (byte(0x91U) == 0U) return;
    byte(0x91U) = u8(byte(0x91U) - 1U);
}

// P1 0x07169A..0x0716B1, routine
void CampaignActor::f_07169A() {
    if (!offscreen(0x71D8AU)) return;
    leave();
}

// P1 0x0716B2..0x0716E3, state
void CampaignActor::f_0716B2() {
    anim(0x71AD2U, 0x100U);
    palette(0x17U, 0U);
    f_003076(u16(0U), u16(0U));
    byte(0x8FU) = 0U;
    set(0x716E4U);
    f_0716E4();
}

// P1 0x0716E4..0x07172D, state
void CampaignActor::f_0716E4() {
    refresh();
    if (tick()) {
        w8(lng(0xCU) + 0x5EU, 1U);
        leave();
        return;
    }
    if ((r8(lng(0xCU) + 0x14U) & 0x80U) != 0U) {
        leave();
        return;
    }
    if (byte(0x8FU) == 0U) return;
    strike(0x71D7AU);
}

// P1 0x07172E..0x071757, state
void CampaignActor::f_07172E() {
    anim(0x71CCEU, 0x100U);
    palette(0x17U, 0U);
    word(0x26U, 0U);
    set(0x71758U);
    f_071758();
}

// P1 0x071758..0x0717B7, state
void CampaignActor::f_071758() {
    lng(0x30U, 0U);
    fall_surface();
    tick();
    if (bit(0x13U, 6U)) word(0x26U, 0x100U);
    if (bit(0x14U, 3U)) {
        const auto v = u32(byte(0x8CU));
        if (u8(v) != 0U) {
            byte(0x8CU) = u8(v - 1U);
            return;
        }
        leave();
        return;
    }
    const auto v_2 = u32(byte(0x8CU));
    if (u8(v_2) != 0U) {
        u8 d0{};
        if (u8(v_2) != 1U) {
            d0 = u8(v_2 - 1U);
        } else {
            byte(0x14U) |= 8U;
            d0 = u8(0x1EU);
        }
        byte(0x8CU) = d0;
    }
}

// P1 0x0717B8..0x0717EB, routine
bool CampaignActor::f_0717B8() {
    if (!bit(0x13U, 6U)) {
        fall_surface();
        return tick();
    }
    if (lng(0x60U) != 0U) {
        slide_surface();
    } else {
        stand();
    }
    return tick();
}

// P1 0x0717EC..0x0718A5, routine
void CampaignActor::f_0717EC() {
    f_0718A6();
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    palette(0x17U, 0U);
    palette(0x20BU, 0U);
    palette(0x3BAU, 0U);
    byte(0x12U) = byte(0x17U);
    if (word(0x6EU) != 0U) {
        byte(0x13U) |= 1U;
    } else {
        byte(0x13U) &= 0xFEU;
    }
    snap_to_floor();
    word(0x84U, u16(difficulty(0xF8950U)));
    word(0x86U, u16(difficulty(0xF8992U)));
    word(0x4EU, u16(difficulty(0xF89D4U)));
    const auto d0 = u8(rng());
    word(0x86U, word(0x86U) + ((d0 & 0xFU) - 7U));
    word(0x86U, 0U - word(0x86U));
    word(0x70U, word(0x70U) & 1U);
    stop();
    byte(0x91U) = 0U;
    water_wake(1U);
}

// P1 0x0718A6..0x0718D3, routine
void CampaignActor::f_0718A6() {
    if (word(0x6CU) != 0U) {
        anim(0x71B94U, 0x100U);
        return;
    }
    anim(0x71B4CU, 0x100U);
}

// P1 0x0718D4..0x0718E9, routine
bool CampaignActor::f_0718D4() {
    const auto d0 = u32(difficulty(0xF89E6U));
    if (u16(d0) <= 3U) {
        const auto v = u16(d0 + d0);
        return f_003462(0U, 0U, r32(s16(v + v) + 0x71D92U)).carry;
    }
    fail("trap");
    return {};
}

// P1 0x07190C..0x071917, routine
bool CampaignActor::f_07190C() {
    return f_003462(0U, 0U, 0x71DC2U).carry;
}

// P1 0x071918..0x071929, routine
u16 CampaignActor::f_071918() {
    return u16(((u8(rng()) & 7U) << 3) + 0x40U);
}

// P1 0x07192A..0x071943, routine
void CampaignActor::f_07192A() {
    const u32 d0 = u32(word(0x84U)) << 8;
    lng(0x60U, bit(0x13U, 0U) ? d0 : 0U - d0);
}

// P1 0x071944..0x071949, routine
void CampaignActor::f_071944() {
    word(0x88U, 0U);
}

// P1 0x07194A..0x0719E3, routine
bool CampaignActor::f_07194A() {
    if (word(0x70U) != 0U) return false;
    const auto v = u16(word(0x8AU) - word(0x28U));
    if (sword(0x88U) < 0 && s16(s16(v) < 0 ? v : 0U - v) <= sword(0x86U)) return true;
    auto d1 = u16(0x8000U);
    auto d0 = u16(1U);
    u16 d1_2{};
    while (ok) {
        const auto got = f_0032A8(u8(d0));
        const u32 a0 = got.a0;
        const auto carry = got.carry;
        const auto v_2 = u16(peek16(a0 + 0x3CU) - word(0x3CU));
        const u16 d2 = bit(0x13U, 0U) ? v_2 : u16(0U - v_2);
        d1_2 = !carry ? d1 : (s16(d2) <= s16(d1) ? d1 : d2);
        if (d0 < 1U) break;
        d1 = d1_2;
        d0 = u16(d0 - 1U);
    }
    bool carry_2{};
    if (d1_2 == 0x8000U) {
        carry_2 = false;
    } else {
        bool carry_3{};
        if (s16(d1_2) > sword(0x86U)) {
            word(0x88U, d1_2);
            if (s16(d1_2) >= 0) {
                carry_3 = false;
            } else {
                word(0x8AU, word(0x28U));
                carry_3 = false;
            }
        } else {
            carry_3 = true;
        }
        carry_2 = carry_3;
    }
    return carry_2;
}

// P1 0x0719E4..0x0719ED, animation callback
void CampaignActor::f_0719E4() {
    byte(0x90U) = u8(!f_07190C() ? 0xFFU : 0U);
}

// P1 0x072E54..0x072E85, routine
void CampaignActor::f_072E54(u16 d0) {
    u16 d0_2 = d0;
    u32 a0 = 0x72FBCU;
    auto d4 = u16(4U);
    while (ok) {
        u32 a0_2 = a0;
        auto d3 = u16(6U);
        u16 d0_3 = d0_2;
        while (ok) {
            const u16 d0_4 = f_078B98(d0_3, r16(a0_2), u16(2U), u16(2U));
            if (d3 == 1U) break;
            a0_2 = a0_2 + 2U;
            d3 = u16(d3 - 1U);
            d0_3 = d0_4;
        }
        if (d4 == 1U) break;
        d0_2 = u16(d0_2 + 2U);
        a0 = a0_2 + 2U;
        d4 = u16(d4 - 1U);
    }
}

// P1 0x072E86..0x072E9B, state
void CampaignActor::f_072E86() {
    word(0x70U, 1U);
    word(0x72U, 0x27U);
    byte(0x74U) = 0U;
    set(0x72E9CU);
    f_072E9C();
}

// P1 0x072E9C..0x072FBB, state
void CampaignActor::f_072E9C() {
    if (r16(0x10E7A0U) >= word(0x6CU)) {
        f_078B4A(u16(0x7028U), u16(0x320U), u16(0x26U), u16(0x14U), 0U);
        leave();
        return;
    }
    const auto v = u32(byte(0x74U));
    byte(0x74U) = u8(v - 0x80U);
    if (u8(v) >= 0x80U) return;
    const auto v_2 = u16((word(0x6EU) + 4U) & 0xCU);
    word(0x6EU, v_2);
    const auto v_3 = word(0x72U);
    auto d5 = word(0x70U);
    while (ok) {
        const auto v_4 = u16((d5 << 5) + 8U + 0x7000U);
        const auto v_5 = u16((d5 & 3U) - 0x5B00U + v_2);
        w16(0x3C0000U, v_4);
        w16(0x3C0000U + 2U, v_5);
        const auto v_6 = u16(v_4 + 1U);
        const auto v_7 = u16(v_5 + 0x10U);
        w16(0x3C0000U, v_6);
        w16(0x3C0000U + 2U, v_7);
        const auto v_8 = u16(v_6 + 1U);
        const auto v_9 = u16(v_7 + 0x10U);
        w16(0x3C0000U, v_8);
        w16(0x3C0000U + 2U, v_9);
        const auto v_10 = u16(v_8 + 1U);
        const auto v_11 = u16(v_9 + 0x10U);
        w16(0x3C0000U, v_10);
        w16(0x3C0000U + 2U, v_11);
        const auto v_12 = u16(v_10 + 1U);
        const auto v_13 = u16(v_11 + 0x10U);
        w16(0x3C0000U, v_12);
        w16(0x3C0000U + 2U, v_13);
        const auto v_14 = u16(v_12 + 1U);
        const auto v_15 = u16(v_13 + 0x10U);
        w16(0x3C0000U, v_14);
        w16(0x3C0000U + 2U, v_15);
        const auto v_16 = u16(v_14 + 1U);
        const auto v_17 = u16(v_15 + 0x10U);
        w16(0x3C0000U, v_16);
        w16(0x3C0000U + 2U, v_17);
        const auto v_18 = u16(v_16 + 1U);
        const auto v_19 = u16(v_17 + 0x10U);
        w16(0x3C0000U, v_18);
        w16(0x3C0000U + 2U, v_19);
        const auto v_20 = u16(v_18 + 1U);
        const auto v_21 = u16(v_19 + 0x10U);
        w16(0x3C0000U, v_20);
        w16(0x3C0000U + 2U, v_21);
        const auto v_22 = u16(v_20 + 1U);
        const auto v_23 = u16(v_21 + 0x10U);
        w16(0x3C0000U, v_22);
        w16(0x3C0000U + 2U, v_23);
        const auto v_24 = u16(v_22 + 1U);
        const auto v_25 = u16(v_23 + 0x10U);
        w16(0x3C0000U, v_24);
        w16(0x3C0000U + 2U, v_25);
        const auto v_26 = u16(v_24 + 1U);
        const auto v_27 = u16(v_25 + 0x10U);
        w16(0x3C0000U, v_26);
        w16(0x3C0000U + 2U, v_27);
        const auto v_28 = u16(v_26 + 1U);
        const auto v_29 = u16(v_27 + 0x10U);
        w16(0x3C0000U, v_28);
        w16(0x3C0000U + 2U, v_29);
        const auto v_30 = u16(v_28 + 1U);
        const auto v_31 = u16(v_29 + 0x10U);
        w16(0x3C0000U, v_30);
        w16(0x3C0000U + 2U, v_31);
        const auto v_32 = u16(v_30 + 1U);
        const auto v_33 = u16(v_31 + 0x10U);
        w16(0x3C0000U, v_32);
        w16(0x3C0000U + 2U, v_33);
        const auto v_34 = u16(v_32 + 1U);
        w16(0x3C0000U, v_34);
        w16(0x3C0000U + 2U, v_33 + 0x10U);
        const auto v_35 = u16(v_34 + 1U);
        const auto v_36 = u16((d5 & 3U) - 0x5300U + v_2);
        w16(0x3C0000U, v_35);
        w16(0x3C0000U + 2U, v_36);
        const auto v_37 = u16(v_35 + 1U);
        const auto v_38 = u16(v_36 + 0x10U);
        w16(0x3C0000U, v_37);
        w16(0x3C0000U + 2U, v_38);
        const auto v_39 = u16(v_37 + 1U);
        const auto v_40 = u16(v_38 + 0x10U);
        w16(0x3C0000U, v_39);
        w16(0x3C0000U + 2U, v_40);
        w16(0x3C0000U, v_39 + 1U);
        w16(0x3C0000U + 2U, v_40 + 0x10U);
        if (s16(d5 + 1U) >= s16(v_3)) break;
        d5 = u16(d5 + 1U);
    }
}

// P1 0x073068..0x0730A3, routine
auto CampaignActor::f_073068(u16 d0, u16 d1, u32 d2, u16 d3) -> R073068 {
    const auto d3_2 = u16(s16(d3) >= 2 ? u32(d3) : 2U);
    const u32 d2_2 = s32(d2) >= 0 ? d2 : 0U - d2;
    const auto d4 = u16(divu(0x10000U, d3_2));
    const auto d3_3 = u32(s32(u32(d3_2) * u16(d2_2) + ((u32(d3_2) * u16(d2_2 >> 16)) << 16)) >> 1);
    return {u32(s16(d0) * s16(d4)), s16(d1) * s16(d4) - (s32(d2) >= 0 ? d3_3 : 0U - d3_3)};
}

// P1 0x0730A4..0x073105, routine
auto CampaignActor::f_0730A4(u16 d0, u16 d1, u32 d2, u8 d3) -> R0730A4 {
    const auto got = polar(d2, d3);
    const auto d0_2 = u32(got.x);
    const auto d1_2 = u32(got.y);
    const u32 d0_3 = d0 != 0U ? u32(s16(d0)) : (u32(s16(d0)) & 0xFFFF0000U) | 1U;
    const auto d2_2 = u32(s16(s32(d0_2) >> 8));
    const auto d3_2 = u16(s32(d1_2) >> 8);
    const u32 d7 = f_073106(d0_3, u32(s32(d2_2) * s32(d2_2)));
    const u32 d7_2 = f_073106(d0_3, u32(s32(d2_2) * s16(d1)));
    const u32 d7_3 = f_073106(d0_3, u32(s16(u32(s32(d7_2) >> 1) - d3_2) * s32(d2_2)));
    return {d2_2 << 8, u32(s16(d3_2)) << 8, 0U - (s32(d7) >> 1), d7_3};
}

// P1 0x073106..0x07312F, routine
u32 CampaignActor::f_073106(u32 d0, u32 d7) {
    const auto flag = s32(d7) >= 0;
    const auto v = u8(s32(d0) < 0 ? 0xFFU : 0U);
    const u32 d7_2 = f_073130(s32(d0) >= 0 ? d0 : 0U - d0, flag ? d7 : 0U - d7);
    return (flag ? v : u8(~v)) == 0U ? d7_2 : 0U - d7_2;
}

// P1 0x073130..0x073153, routine
u32 CampaignActor::f_073130(u32 d0, u32 d7) {
    if (d0 == 0U) return d7;
    const u32 d6 = divu(d7 >> 16, u16(d0));
    const u32 d6_2 = (d6 << 16) | (d6 >> 16);
    const u32 d7_2 = (d7 << 16) | u16(d6_2);
    const u32 d7_3 = (divu((d7_2 << 16) | (d7_2 >> 16), u16(d0)) << 16) | u16(d6_2 >> 16);
    return (d7_3 << 16) | (d7_3 >> 16);
}

// P1 0x0738F8..0x073971, state
void CampaignActor::f_0738F8() {
    const auto a0 = lng(0x6CU);
    f_002EA6(u16(s8(r8(a0))), u16(s8(r8(a0 + 1U))), lng(0xCU) + 0x28U);
    const auto d0 = u16(byte(0x70U));
    word(0x7AU, r16(s16(d0 + d0) + 0x738D8U));
    const auto d0_2 = u16(byte(0x70U));
    palette(r16(s16(d0_2 + d0_2) + 0x738F0U), 0U);
    if (byte(0x71U) == 0U) byte(0x71U) = 2U;
    if (byte(0x73U) == 0U) byte(0x73U) = 5U;
    anim(0x73154U, 0x100U);
    set(0x73972U);
}

// P1 0x073972..0x073BFD, state
void CampaignActor::f_073972() {
    const auto got = f_0022C2();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    const auto v = u32(peek16(lng(0x6CU)));
    if (!carry || (r8(a0 + 0x14U) & 0x80U) != 0U || u16(v) == 0x8000U) {
        const u8 d0 = f_0D43FC();
        if (s8(d0) >= 0) f_0D4454(d0, u16(0xFFFFU));
        anim(0x737B4U, 0x100U);
        f_00305A();
        lng(0x34U, 0x38E38U);
        lng(0x30U, 0x71C7U);
        byte(0x74U) = 0x32U;
        set(0x73BFEU);
        f_073BFE();
        return;
    }
    if (u16(v) == 0x8080U) return;
    word(0x82U, word(0x82U) >> 1);
    const u8 d0_2 = f_0D43FC();
    if (s8(d0_2) >= 0) {
        byte(0x5BU) = u8(shl(1U, d0_2 & 0x1FU));
        f_0D4454(d0_2, u16(byte(0x7AU)));
        const u32 a0_2 = f_09F192(d0_2);
        const auto v_2 = u8(r16(a0_2));
        if ((v_2 & 0x10U) != 0U) {
            if (byte(0x75U) == 0U) byte(0x74U) = byte(0x72U);
            byte(0x75U) = byte(0x73U);
        }
        const auto v_3 = u16(v_2 & 0xFU);
        const auto v_4 = u16(v_3 + v_3);
        const auto d1 = u16(byte(0x70U));
        const auto v_5 = u16(d1 + d1);
        const auto d1_2 = r32(r32(s16(v_5 + v_5) + 0x738E0U) + s16(v_4 + v_4));
        u16 d1_3{};
        if (s32(d1_2) >= 0) {
            d1_3 = u16(d1_2);
        } else {
            const auto v_6 = word(0x7AU);
            word(0x80U, v_6);
            d1_3 = v_6;
        }
        const auto v_7 = u32(word(0x80U));
        word(0x80U, d1_3);
        if (d1_3 != u16(v_7)) {
            word(0x7CU, 0x800U);
            word(0x7EU, 0U);
        }
        const auto v_8 = u16(word(0x7CU) + word(0x7EU));
        const auto v_9 = u32(word(0x7AU));
        const auto v_10 = u16(d1_3 - v_9);
        if (d1_3 != u16(v_9)) {
            if (v_10 != 0x8000U) {
                byte(0x77U) = u8(s16(v_10 - 0x8000U) >= 0 ? 0xFFU : 0U);
            } else {
                byte(0x77U) = u8(~byte(0x77U));
            }
            const u16 d7 = byte(0x77U) == 0U ? v_8 : u16(0U - v_8);
            const auto v_11 = u16(v_10 - d7);
            const auto v_12 = u16(v_9 + d7);
            word(0x7AU, s16(d7 ^ v_11) >= 0 ? u32(v_12) : u32(v_12 + v_11));
            word(0x7CU, word(0x7CU) + (s16(0xFA00U - word(0x7CU)) >> 2));
            word(0x7EU, word(0x7EU) + (s16(0x3000U - word(0x7EU)) >> 4));
        }
        const auto v_13 = u32(byte(0x75U));
        if (u8(v_13) != 0U) {
            const auto v_14 = u32(byte(0x74U));
            byte(0x74U) = u8(v_14 - 1U);
            if (u8(v_14) < 1U) {
                byte(0x75U) = u8(v_13 - 1U);
                byte(0x76U) = 0xFFU;
                byte(0x74U) = u8(byte(0x74U) + byte(0x71U));
                const auto a0_3 = u32(spawn(0x487EU, 0xEU, 0x1013ECU).a0);
                w8(a0_3 + 0x5BU, byte(0x5BU));
                const auto v_15 = u32(byte(0x7AU));
                u8 d2{};
                if (u8(v_15) != byte(0x79U)) {
                    d2 = u8(0U);
                } else {
                    const auto d2_2 = byte(0x78U);
                    const auto d2_3 = u8(u8(d2_2 + 1U) < 3U ? u32(u8(d2_2 + 1U)) : 0U);
                    byte(0x78U) = d2_3;
                    const auto v_16 = u8(d2_3 - 1U);
                    d2 = u8(v_16 + v_16);
                }
                byte(0x79U) = u8(v_15);
                const auto v_17 = u8(v_15 + d2);
                w8(a0_3 + 0x6CU, v_17);
                const auto got_2 = polar(0x1C0000U, u8(v_17 - d2));
                const auto d0_3 = u32(got_2.x);
                const auto d1_4 = u32(got_2.y);
                const auto got_3 = sweep_child(a0_3, 0xFFU, u16(d0_3 >> 16), u16(d1_4 >> 16));
                const auto d0_4 = u32(r32(a0_3 + 0x28U));
                const auto d1_5 = u32(r32(a0_3 + 0x2CU));
                const auto d6 = u32(got_3);
                const auto a1 = u32(r32(a0_3 + 0x38U));
                if (u8(d6) != 0U && word(0x82U) == 0U) {
                    word(0x82U, 0xFFU);
                    const auto a0_4 = u32(spawn(0x73C70U, 0x2CU).a0);
                    f_002EAA(u16(d0_4 >> 16), u16(d1_5 >> 16), a0_4 + 0x28U, a1);
                }
            }
        } else {
            byte(0x76U) = 0U;
        }
    } else {
        byte(0x76U) = 0U;
        byte(0x74U) = 0U;
        byte(0x75U) = 0U;
    }
    const auto v_18 = byte(0x7AU);
    byte(0x84U) = u8(((s8(v_18) >> 3) + ((v_18 & 4U) != 0U ? 1U : 0U)) & 0x1FU);
    word(0x1EU, r16(lng(0xCU) + 0x1EU));
    const auto a0_5 = lng(0x6CU);
    const auto d1_6 = r8(a0_5 + 1U);
    word(0x28U, s8(r8(a0_5)));
    word(0x2CU, s8(d1_6));
    refresh();
    tick();
}

// P1 0x073BFE..0x073C6F, state
void CampaignActor::f_073BFE() {
    lng(0x34U, lng(0x34U) - 0x143AU);
    if (!bit(0x13U, 6U)) {
        const auto v = u32(byte(0x74U));
        byte(0x74U) = u8(v - 1U);
        if (u8(v) >= 1U) {
            collide_surface();
            tick();
            if (word(0x3CU) >= 0x140U) {
                leave();
                return;
            }
            if (s16(word(0x40U) - 0x100U) >= 0) return;
            leave();
            return;
        }
    }
    const auto a0 = u32(spawn(0x507EU, 0x2CU, 0x1013ECU).a0);
    place(a0, 0U, 0U);
    leave();
}

// P1 0x073C70..0x073C93, state
void CampaignActor::f_073C70() {
    palette(0x3D6U, 0U);
    anim(0x73828U, 0x100U);
    set(0x73C94U);
    f_073C94();
}

// P1 0x073C94..0x073CAB, state
void CampaignActor::f_073C94() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x074BC2..0x074BC9, animation callback
void CampaignActor::f_074BC2() {
    byte(0x13U) &= 0xFEU;
}

// P1 0x074BCA..0x074BD7, animation callback
void CampaignActor::f_074BCA() {
    word(0x2CU, word(0x2CU) + 0x24U);
    refresh();
}

// P1 0x074BD8..0x074BE5, animation callback
void CampaignActor::f_074BD8() {
    word(0x2CU, word(0x2CU) - 0x24U);
    refresh();
}

// P1 0x075DA0..0x075DCD, animation callback
void CampaignActor::f_075DA0() {
    const auto a0 = u32(spawn(0x75E3AU, 0x1DU, 0x1013ECU).a0);
    w16(a0 + 0x6CU, 0U);
    place(a0, 0U, 0x20U);
    f_002F9C(a0);
}

// P1 0x075DCE..0x075DFB, animation callback
void CampaignActor::f_075DCE() {
    const auto a0 = u32(spawn(0x75E3AU, 0x1DU, 0x1013ECU).a0);
    w16(a0 + 0x6CU, 1U);
    place(a0, 0U, 0x18U);
    f_002F9C(a0);
}

// P1 0x075DFC..0x075E29, animation callback
void CampaignActor::f_075DFC() {
    const auto a0 = u32(spawn(0x75E3AU, 0x1DU, 0x1013ECU).a0);
    w16(a0 + 0x6CU, 2U);
    place(a0, 0U, 0x20U);
    f_002F9C(a0);
}

// P1 0x075E3A..0x075F4B, state
void CampaignActor::f_075E3A() {
    palette(0x35DU, 0U);
    palette(0x364U, 0U);
    palette(0x365U, 0U);
    const auto d7 = u32(0U);
    byte(0x13U) |= 0x20U;
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    anim(0x75A4AU, 0x100U);
    const auto v = u32(word(0x6CU));
    if (u16(v) != 0U && u16(v) != 1U) byte(0x13U) = u8(byte(0x13U) ^ 1U);
    const auto got = f_003462(0U, 0U, 0x75E32U);
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    u16 d1_2{};
    u16 d0{};
    if (!carry) {
        const auto v_2 = u16(r16(a0 + 0x40U) - word(0x40U));
        const auto d1 = u16(sword(0x40U) <= 0x1A0 ? (s16(v_2) <= 0x60 ? 0x50U : 0x70U) : 0x40U);
        const auto v_3 = u16(r16(a0 + 0x3CU) - word(0x3CU));
        const u32 d7_2 = s16(v_3) >= 0 ? (d7 & 0xFFFF0000U) | v_3 : (d7 & 0xFFFF0000U) | u16(0U - v_3);
        const auto v_4 = u16((s16(0U - v_2) >> 1) + d7_2);
        const auto v_5 = u16(u32(s32((d7_2 & 0xFFFF0000U) | d1) >> 1) + d1);
        d1_2 = d1;
        d0 = u16((((v_4 < v_5 ? v_4 : v_5) + 0x20U) & 0xFFC0U) - 0x20U + 0x40U);
    } else {
        d1_2 = u16(0x40U);
        d0 = u16(0x20U);
    }
    lng(0x34U, d1_2 * 0x1B33U);
    const auto d0_2 = u32(s32(u32(d0) << 16) >> 5);
    lng(0x30U, bit(0x13U, 0U) ? d0_2 : 0U - d0_2);
    set(0x75F4CU);
    f_075F4C();
}

// P1 0x075F4C..0x075FDB, state
void CampaignActor::f_075F4C() {
    lng(0x34U, lng(0x34U) + (s32(0xFFF40000U - lng(0x34U)) >> 5));
    lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 5));
    collide_surface();
    tick();
    if (bit(0x13U, 7U)) set(0x75FDCU);
    if (u16(u32(strike(0x769FAU).hit_class)) != 0U) set(0x75FF6U);
    if (f_078170()) set(0x75FF6U);
    const u32 d0 = r16(0x10000EU) & 3U;
    byte(0x12U) = r8(a + 0x17U + s16(u16(d0) < 3U ? d0 : 1U));
    if (!offscreen(0x75E2AU, false)) return;
    leave();
}

// P1 0x075FDC..0x075FF5, state
void CampaignActor::f_075FDC() {
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    sound(0x1027U);
    release_palettes();
    f_005274();
}

// P1 0x075FF6..0x076017, state
void CampaignActor::f_075FF6() {
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    sound(0U);
    release_palettes();
    f_005274();
}

// P1 0x076018..0x07603D, animation callback
void CampaignActor::f_076018() {
    const auto a0 = u32(spawn(0x7603EU, 0x1DU, 0x1013ECU).a0);
    place(a0, 0U, 0U);
    f_002F9C(a0);
}

// P1 0x07603E..0x0760A5, state
void CampaignActor::f_07603E() {
    byte(0x13U) |= 0x20U;
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    anim(0x75AF0U, 0x100U);
    palette(0x212U, 0U);
    palette(0x213U, 0U);
    word(0x2CU, word(0x2CU) + 0x18U);
    const auto flag = bit(0x13U, 0U);
    word(0x28U, word(0x28U) + (flag ? 0x18U : 0xFFE8U));
    lng(0x30U, flag ? 0x18000U : 0xFFFE8000U);
    set(0x760A6U);
    f_0760A6();
}

// P1 0x0760A6..0x0760D1, state
void CampaignActor::f_0760A6() {
    if (bit(0x13U, 6U)) set(0x76110U);
    lng(0x34U, lng(0x34U) + (s32(0xFFF00000U - lng(0x34U)) >> 5));
    collide_surface();
    tick();
    f_0760D2();
}

// P1 0x0760D2..0x07610F, routine
void CampaignActor::f_0760D2() {
    if ((r16(0x10000EU) & 3U) == 0U) {
        if (byte(0x12U) == byte(0x17U)) {
            byte(0x12U) = byte(0x18U);
        } else {
            byte(0x12U) = byte(0x17U);
        }
    }
    if (!offscreen(0x75E2AU, false)) return;
    leave();
}

// P1 0x076110..0x076143, state
void CampaignActor::f_076110() {
    anim(0x75AFCU, 0x100U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x60U, 0U);
    word(0x6CU, 0x78U);
    set(0x76144U);
    f_076144();
}

// P1 0x076144..0x076189, state
void CampaignActor::f_076144() {
    if (!bit(0x13U, 6U)) {
        lng(0x34U, lng(0x34U) + (s32(0xFFF40000U - lng(0x34U)) >> 5));
        collide_surface();
    } else {
        slide_surface();
    }
    if (!tick()) {
        f_0760D2();
        return;
    }
    const auto v = u32(word(0x6CU));
    word(0x6CU, v - 1U);
    if (u16(v) >= 1U) {
        f_0760D2();
        return;
    }
    set(0x7618AU);
    f_0760D2();
}

// P1 0x07618A..0x07619F, state
void CampaignActor::f_07618A() {
    anim(0x75CF2U, 0x100U);
    set(0x761A0U);
    f_0761A0();
}

// P1 0x0761A0..0x0761FB, state
void CampaignActor::f_0761A0() {
    refresh();
    if (!tick()) {
        f_0760D2();
        return;
    }
    sound(0x1022U);
    strike(0x76A0AU);
    release_palettes();
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    palette(0x36BU, 0U);
    anim(0x75D3AU, 0x100U);
    set(0x761FCU);
    f_0761FC();
}

// P1 0x0761FC..0x076213, state
void CampaignActor::f_0761FC() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x07637E..0x0763B7, routine
void CampaignActor::f_07637E() {
    const auto a0 = u32(spawn(0x763B8U, 0x1DU, 0x1013ECU).a0);
    place(a0, u16(bit(0x13U, 0U) ? 8U : 0xFFF8U), 0x1CU);
    f_002F9C(a0);
    w8(a0 + 0x66U, byte(0x66U));
}

// P1 0x0763B8..0x076461, state
void CampaignActor::f_0763B8() {
    palette(0x17AU, 0U);
    palette(0x181U, 0U);
    palette(0x182U, 0U);
    byte(0x14U) |= 0x10U;
    word(0x4EU, u16(difficulty(0xF996AU)));
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    anim(0x762A6U, 0x100U);
    byte(0x1CU) = 0x40U;
    byte(0x1DU) = 0x40U;
    const u32 d0 = bit(0x13U, 0U) ? 0x800U : 0xFFFFF800U;
    lng(0x30U, d0);
    lng(0x30U, d0);
    lng(0x6CU, bit(0x13U, 0U) ? 0x28000U : 0xFFFD8000U);
    lng(0x34U, 0xFFFF0000U);
    word(0x70U, 0U);
    set(0x76462U);
    f_076462();
}

// P1 0x076462..0x076589, state
void CampaignActor::f_076462() {
    word(0x70U, word(0x70U) + 1U);
    if (word(0x70U) >= 3U) word(0x70U, 0U);
    byte(0x12U) = r8(a + 0x17U + sword(0x70U));
    const auto d0 = u32(byte(0x1CU));
    byte(0x1CU) = u8(d0 + 8U <= 0xFFU ? u32(u8(d0 + 8U)) : 0xFFU);
    const auto d0_2 = u32(byte(0x1DU));
    byte(0x1DU) = u8(d0_2 + 8U <= 0xBFU ? u32(u8(d0_2 + 8U)) : 0xBFU);
    if (!bit(0x13U, 6U)) lng(0x34U, lng(0x34U) + (0xFFFE0000U - lng(0x34U)));
    lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 6));
    if (bit(0x13U, 6U)) {
        lng(0x30U, lng(0x30U) + (s32(lng(0x6CU) - lng(0x30U)) >> 3));
        lng(0x6CU, lng(0x6CU) + (s32(lng(0x30U) - lng(0x6CU)) >> 6));
    }
    collide_surface();
    const auto d0_3 = lng(0x6CU);
    word(0x26U, s32(s32(d0_3) >= 0 ? d0_3 : 0U - d0_3) >> 8);
    tick();
    if (s8((!bit(0x13U, 0U) ? 0xFFU : 0U) ^ byte(0x30U)) < 0) set(0x7658AU);
    if (bit(0x14U, 0U)) set(0x7658AU);
    if (u8(strike(0x76240U).hit_class) != 0U) set(0x7658AU);
    if (bit(0x14U, 7U)) set(0x7658AU);
    if (!offscreen(0x75E2AU, false)) return;
    leave();
}

// P1 0x07658A..0x0765AB, state
void CampaignActor::f_07658A() {
    sound(0x1085U);
    release_palettes();
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    f_005138();
}

// P1 0x0765AC..0x0765D9, animation callback
void CampaignActor::f_0765AC() {
    const auto a0 = u32(spawn(0x765DAU, 0x1DU, 0x1013ECU).a0);
    place(a0, 0U, 0x14U);
    f_002F9C(a0);
    w8(a0 + 0x66U, byte(0x66U));
}

// P1 0x0765DA..0x076643, state
void CampaignActor::f_0765DA() {
    palette(0x20EU, 0U);
    byte(0x14U) |= 0x10U;
    word(0x4EU, u16(difficulty(0xF996AU)));
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    anim(0x76250U, 0x100U);
    const u32 d0 = bit(0x13U, 0U) ? 0x20000U : 0xFFFE0000U;
    lng(0x30U, d0);
    lng(0x6CU, d0 << 1);
    lng(0x34U, 0x20000U);
    set(0x76644U);
    f_076644();
}

// P1 0x076644..0x076703, state
void CampaignActor::f_076644() {
    lng(0x34U, lng(0x34U) + (s32(0xFFF00000U - lng(0x34U)) >> 6));
    lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 6));
    if (bit(0x13U, 6U)) {
        lng(0x30U, lng(0x30U) + (s32(lng(0x6CU) - lng(0x30U)) >> 3));
        lng(0x6CU, lng(0x6CU) + (s32(lng(0x30U) - lng(0x6CU)) >> 6));
    }
    collide_surface();
    const auto d0 = lng(0x6CU);
    word(0x26U, s32(s32(d0) >= 0 ? d0 : 0U - d0) >> 8);
    tick();
    if (s8((!bit(0x13U, 0U) ? 0xFFU : 0U) ^ byte(0x30U)) < 0) set(0x76704U);
    if (bit(0x14U, 0U)) set(0x76704U);
    if (u8(strike(0x76220U).hit_class) != 0U) set(0x76704U);
    if (bit(0x14U, 7U)) set(0x76704U);
    if (!offscreen(0x75E2AU, false)) return;
    leave();
}

// P1 0x076704..0x07672F, state
void CampaignActor::f_076704() {
    strike(0x76230U);
    sound(0x1022U);
    release_palettes();
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    f_00507E();
}

// P1 0x076846..0x07686D, animation callback
void CampaignActor::f_076846() {
    const auto a0 = u32(spawn(0x7686EU, 0x1DU, 0x1013ECU).a0);
    place(a0, 0U, 0x2CU);
    f_002F9C(a0);
}

// P1 0x07686E..0x0768DD, state
void CampaignActor::f_07686E() {
    byte(0x14U) |= 0x40U;
    byte(0x13U) |= 0x20U;
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    palette(0x20EU, 0U);
    anim(0x7674CU, 0x100U);
    lng(0x34U, 0x20000U);
    lng(0x60U, bit(0x13U, 0U) ? 0x60000U : 0xFFFA0000U);
    lng(0x30U, 0U);
    lng(0x50U, 0x76740U);
    byte(0x6CU) = 1U;
    set(0x768DEU);
    f_0768DE();
}

// P1 0x0768DE..0x0769D7, state
void CampaignActor::f_0768DE() {
    lng(0x30U, lng(0x30U) + (s32(lng(0x60U) - lng(0x30U)) >> 4));
    const auto got = floor_below(0xFFC0U);
    const auto d0 = u16(got.d0);
    const auto d2 = u32(got.d2);
    const auto d3 = u32(got.d3);
    const auto carry = got.hit;
    lng(0x34U, lng(0x34U) + ((s32((!carry ? 0xFFC0U : d0 + 0x18U) << 16) >> 7) - (s32(lng(0x34U)) >> 3)));
    const auto v = u16(word(0x34U) + 4U);
    if (s16(v) >= 0) {
        if (v >= 8U) {
            byte(0x6CU) = 2U;
        } else {
            byte(0x6CU) = 1U;
        }
    } else {
        byte(0x6CU) = 0U;
    }
    if (f_076E2A(d2, d3).carry) {
        release_palettes();
        word(0x64U, 0xE0EDU);
        word(0x1EU, 0xE0EDU);
        set(0x507EU);
        return;
    }
    lng(0x6EU, lng(0x30U));
    collide_surface();
    lng(0x30U, lng(0x6EU));
    tick();
    if (offscreen(0x75E2AU, false)) {
        leave();
        return;
    }
    if (u16(u32(strike(0x76730U).hit_class)) != 0U) set(0x769D8U);
    if (hurt()) {
        byte(0x58U) = 0U;
        word(0x34U, word(0x34U) + 4U);
        lng(0x30U, 0U);
    }
    if (!bit(0x14U, 0U)) return;
    set(0x769D8U);
}

// P1 0x0769D8..0x0769F9, state
void CampaignActor::f_0769D8() {
    sound(0x1022U);
    release_palettes();
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    f_00507E();
}

// P1 0x076DBA..0x076E23, routine
auto CampaignActor::f_076DBA(u32 d2, u32 d3) -> R076DBA {
    const auto got = surface_tag(lng(0x3CU), lng(0x40U) - 0x10000U, 0U, 5U, d2, d3);
    const auto d0 = u32(got.d0);
    const auto d1 = u32(got.d1);
    const auto a0 = u32(got.a0);
    const auto carry = got.carry;
    u32 d1_2{};
    u32 d0_2{};
    u32 a0_2{};
    if (carry) {
        d1_2 = d1;
        d0_2 = d0;
        a0_2 = a0;
    } else {
        const auto got_2 = surface_tag(d0, d1 + 0x80000U, a0, 5U, d2, d3);
        const auto d0_3 = u32(got_2.d0);
        const auto d1_3 = u32(got_2.d1);
        const auto a0_3 = u32(got_2.a0);
        const auto carry_2 = got_2.carry;
        if (carry_2) {
            d1_2 = d1_3;
            d0_2 = d0_3;
            a0_2 = a0_3;
        } else {
            const auto got_3 = surface_tag(d0_3, d1_3 + 0x80000U, a0_3, 5U, d2, d3);
            const auto d0_4 = u32(got_3.d0);
            const auto d1_4 = u32(got_3.d1);
            const auto a0_4 = u32(got_3.a0);
            const auto carry_3 = got_3.carry;
            if (!carry_3) return {d0_4, d1_4, a0_4, carry_3};
            d1_2 = d1_4;
            d0_2 = d0_4;
            a0_2 = a0_4;
        }
    }
    u32 d0_5{};
    u32 d1_5{};
    u32 a0_5{};
    while (ok) {
        const auto got_4 = surface_tag(d0_2, d1_2 + 0x80000U, a0_2, 5U, d2, d3);
        d0_5 = u32(got_4.d0);
        d1_5 = u32(got_4.d1);
        a0_5 = u32(got_4.a0);
        const auto carry_4 = got_4.carry;
        if (!carry_4) break;
        d1_2 = d1_5;
        d0_2 = d0_5;
        a0_2 = a0_5;
    }
    return {d0_5, (d1_5 & 0xFFF80000U) - 1U, a0_5, true};
}

// P1 0x076E24..0x076E29, routine
bool CampaignActor::f_076E24(u32 d2, u32 d3) {
    return f_076E3C(u16(0U), d2, d3).carry;
}

// P1 0x076E3C..0x076E87, routine
auto CampaignActor::f_076E3C(u16 d0, u32 d2, u32 d3) -> R076E3C {
    const auto got = f_076DBA(d2, d3);
    const u32 d0_2 = got.d0;
    const u32 d1 = got.d1;
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (!carry) return {d2, d3, false};
    const auto a0_2 = u32(spawn(0x770E8U, 0x2CU, 0x1013ECU).a0);
    const auto got_2 = f_002EAA(u16(d0_2 >> 16), u16(d1 >> 16), a0_2 + 0x28U, a0);
    const u32 d2_2 = got_2.d2;
    const u32 d3_2 = got_2.d3;
    w16(a0_2 + 0x6CU, d0);
    return {d2_2, d3_2, true};
}

// P1 0x076E88..0x076EAD, state
void CampaignActor::f_076E88(u32 d2, u32 d3) {
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    front_layer();
    const u16 d0 = f_08FD76().d0;
    palette(d0, 0U);
    set(0x76EAEU);
    f_076EAE(d2, d3);
}

// P1 0x076EAE..0x076ED5, state
void CampaignActor::f_076EAE(u32 d2, u32 d3) {
    const auto a1 = lng(0xCU);
    const auto got = surface_tag(r32(a1 + 0x28U), r32(a1 + 0x2CU) - 0x20000U, r32(a1 + 0x38U), 5U, d2, d3);
    const auto d0 = u32(got.d0);
    const auto d1 = u32(got.d1);
    const auto a0 = u32(got.a0);
    const auto carry = got.carry;
    if (!carry) {
        f_0770BA();
        return;
    }
    lng(0x38U, a0);
    lng(0x28U, d0);
    const u32 d1_2 = d1 | 0x7FFFFU;
    lng(0x2CU, d1_2);
    const auto got_2 = surface_tag(d0, d1_2 + 0x80000U, a0, 5U, d2, d3);
    const auto d0_2 = u32(got_2.d0);
    const auto d1_3 = u32(got_2.d1);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.carry;
    if (carry_2) {
        lng(0x38U, a0_2);
        lng(0x28U, d0_2);
        lng(0x2CU, d1_3);
    }
    const auto v = word(0x6CU);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x76ED6U), 0x100U);
    byte(0x1CU) = 0xFFU;
    set(0x76FC2U);
    f_0770BA();
}

// P1 0x076F42..0x076FC1, routine
void CampaignActor::f_076F42(u32 d2, u32 d3) {
    const auto a4 = lng(0xCU);
    const auto got = surface_tag(r32(a4 + 0x28U), r32(a4 + 0x2CU) - 0x20000U, r32(a4 + 0x38U), 5U, d2, d3);
    const auto d0 = u32(got.d0);
    const auto a0 = u32(got.a0);
    const auto carry = got.carry;
    byte(0x6EU) = u8(carry ? 0xFFU : 0U);
    if (carry) {
        const u32 d0_2 = d0 + r32(a0 + 0x14U);
        const auto a0_2 = lng(0x38U);
        lng(0x28U, a0_2 == 0U ? d0_2 : d0_2 - r32(a0_2 + 0x14U));
    }
    refresh();
    const auto a0_3 = lng(0xCU);
    const u32 d0_3 = lng(0x40U) - r32(a0_3 + 0x40U);
    if (d0_3 + 0x20000U >= 0xA0000U) {
        byte(0x1CU) = 0xFFU;
        word(0x1EU, r16(a0_3 + 0x1EU));
        return;
    }
    const auto v = u8(0U);
    byte(0x1CU) = u8((((d0_3 - 0x80000U) << 4) >> 16) + 0U);
    word(0x1EU, r16(a0_3 + 0x1EU));
}

// P1 0x076FC2..0x076FEB, state
void CampaignActor::f_076FC2(u32 d2, u32 d3) {
    f_076F42(d2, d3);
    if (!tick()) {
        f_0770BA();
        return;
    }
    if (byte(0x6EU) == 0U) {
        set(0x76EAEU);
        f_0770BA();
        return;
    }
    set(0x76FFCU);
    f_0770BA();
}

// P1 0x076FFC..0x077041, state
void CampaignActor::f_076FFC(u32 d2, u32 d3) {
    const auto v = word(0x6CU);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x76FECU), 0x100U);
    if (word(0x6CU) != 3U || r32(lng(0xCU) + 0x30U) == 0U) {
        set(0x77042U);
        f_077042(d2, d3);
        return;
    }
    anim(0x76AD6U, 0x100U);
    set(0x77042U);
    f_077042(d2, d3);
}

// P1 0x077042..0x07706F, state
void CampaignActor::f_077042(u32 d2, u32 d3) {
    f_076F42(d2, d3);
    tick();
    word(0x26U, (u8(rng()) & 0x7FU) + 0x40U);
    if (byte(0x6EU) != 0U) {
        f_0770BA();
        return;
    }
    set(0x77080U);
    f_0770BA();
}

// P1 0x077080..0x07709F, state
void CampaignActor::f_077080() {
    const auto v = word(0x6CU);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x77070U), 0x100U);
    set(0x770A0U);
    enter(0x770A0U);
}

// P1 0x0770BA..0x0770D7, routine
void CampaignActor::f_0770BA() {
    f_002FAA();
    front_layer();
    if (f_0022C2().carry) return;
    leave();
}

// P1 0x0770E8..0x07713F, state
void CampaignActor::f_0770E8() {
    front_layer();
    const u16 d1 = f_08FD76().d1;
    palette(d1, 0U);
    const auto v = word(0x6CU);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x770D8U), 0x100U);
    word(0x26U, ((4U - word(0x6CU)) << 2) + 0x100U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    set(0x77140U);
    f_077140();
}

// P1 0x077140..0x077171, state
void CampaignActor::f_077140() {
    refresh();
    const auto d2 = u32(was_x);
    const auto d3 = u32(was_y);
    const auto got = f_076DBA(d2, d3);
    const u32 d0 = got.d0;
    const u32 d1 = got.d1;
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (!carry) {
        leave();
        return;
    }
    lng(0x28U, d0);
    lng(0x2CU, d1);
    lng(0x38U, a0);
    if (!tick()) return;
    leave();
}

// P1 0x07766C..0x077697, state
void CampaignActor::f_07766C() {
    f_2E0000(u16(0xFFFFU));
    scene_sprites(0x77172U);
    byte(0x5EU) = 0U;
    byte(0x6EU) = 0U;
    word(0x6CU, 0U);
    set(0x77698U);
    f_077698();
}

// P1 0x077698..0x0776E3, state
void CampaignActor::f_077698() {
    const auto v = u32(word(0x6CU));
    word(0x6CU, v - 1U);
    if (u16(v) >= 1U) {
        f_0776E4();
        return;
    }
    const auto a0 = u32(spawn(0x7779AU, 0U).a0);
    w8(a0 + 0x6EU, byte(0x6EU));
    const auto v_2 = u32(s16(byte(0x6EU) << 2));
    w16(a0 + 0x70U, r16(v_2 + 0x77454U));
    word(0x6CU, r16(v_2 + 0x77456U));
    const auto v_3 = u8(byte(0x6EU) + 1U);
    byte(0x6EU) = v_3;
    if (v_3 < 0xAU) {
        f_0776E4();
        return;
    }
    set(0x776E4U);
    f_0776E4();
}

// P1 0x0776E4..0x077703, state
void CampaignActor::f_0776E4() {
    if (byte(0x5EU) == 0U) return;
    f_085F4E(u16(0x1FU), u16(0x1FU), u16(0x1FU), u8(0U));
    set(0x77704U);
}

// P1 0x077704..0x077735, state
void CampaignActor::f_077704() {
    free_children();
    scene_sprites(0x7717AU);
    scene_camera(0x77232U);
    spawn(0x77932U, 0U);
    set(0x77736U);
}

// P1 0x077736..0x077779, state
void CampaignActor::f_077736() {
    anim(0x77662U, 0x100U);
    palette(0xDEU, 0U);
    word(0x3CU, 0x120U);
    word(0x40U, 0x130U);
    f_085F4E(u16(0U), u16(0U), u16(0U), u8(0x10U));
    word(0x6CU, 0x78U);
    set(0x7777AU);
    f_07777A();
}

// P1 0x07777A..0x077799, state
void CampaignActor::f_07777A() {
    tick();
    const auto v = u32(word(0x6CU));
    word(0x6CU, v - 1U);
    if (u16(v) >= 1U) return;
    w8(lng(0xCU) + 0x5EU, 0xFFU);
    leave();
}

// P1 0x07779A..0x0777DF, state
void CampaignActor::f_07779A() {
    palette(0x134U, 1U);
    palette(0x145U, 1U);
    fade_palette_slot(byte(0x12U), 0x159U, 0x20U);
    anim(0x772D6U, 0x100U);
    set(0x777E0U);
}

// P1 0x0777E0..0x077929, state
void CampaignActor::f_0777E0() {
    u32 d0{};
    u32 v{};
    u16 v_2{};
    u16 v_3{};
    u16 d7{};
    u32 d0_2{};
    u16 d0_3{};
    u8 v_4{};
    u16 d0_4{};
    u16 v_5{};
    u32 v_6{};
    u16 v_7{};
    u16 v_8{};
    u16 v_9{};
    u16 d7_2{};
    u16 d0_5{};
    u16 v_10{};
    u32 v_11{};
    word(0x72U, word(0x72U) + 1U);
    fade_palette_slot(byte(0x12U), 0x159U, u8(0U - divu(word(0x72U) * 0x20U, word(0x70U)) + 0x20U));
    d0 = u32(word(0x70U));
    v = u32(word(0x72U));
    if (u16(v) < u16(d0)) {
        v_2 = u16(v + v + d0);
        v_3 = u16(v_2 - 3U);
        if (s16(v_2) <= 3) {
            d7 = u16(0x300U);
        } else {
            d0_2 = u32(u16(d0 - 1U)) << 8;
            d0_3 = u16(divu(d0_2, v_3));
            v_4 = u8(d0_3 - 1U);
            if (d0_3 < 1U) goto at_0778A8;
            byte(0x1CU) = v_4;
            byte(0x1DU) = v_4;
            d7 = u16(divu(d0_2 + d0_2 + d0_2, v_3));
        }
        d0_4 = u16(byte(0x6EU));
        v_5 = u16(d0_4 + d0_4);
        v_6 = u32(s16(v_5 + v_5));
        v_7 = u16(((s16(r16(v_6 + 0x7742CU) - 0xA0U) * s16(d7)) >> 8) + 0xA0U);
        v_8 = u16(((s16(r16(v_6 + 0x7742EU) - 0x110U) * s16(d7)) >> 8) + 0x110U);
        word(0x3CU, v_7);
        word(0x40U, v_8);
        v_9 = u16(v_7 - 0xA0U);
        word(0x1EU, ((s16(v_9) < 0 ? v_9 : u16(0U - v_9)) >> 2) - 0x8000U - v_8 + ((word(0x70U) - word(0x72U)) << 8));
        if (word(0x40U) >= 0x280U) return;
        tick();
        return;
    }
at_0778A8:
    if (byte(0x6EU) != 9U) {
        sound(0x10E1U);
        d7_2 = u16(0x20U);
        while (ok) {
            spawn(0x77978U, 0xEU);
            if (d7_2 == 1U) break;
            d7_2 = u16(d7_2 - 1U);
        }
    } else {
        sound(0x10E5U);
        w8(lng(0xCU) + 0x5EU, 0xFFU);
    }
    anim(0x7732CU, 0x100U);
    d0_5 = u16(byte(0x6EU));
    v_10 = u16(d0_5 + d0_5);
    v_11 = u32(s16(v_10 + v_10));
    word(0x3CU, r16(v_11 + 0x7742CU));
    word(0x40U, r16(v_11 + 0x7742EU));
    byte(0x1CU) = 0xFFU;
    byte(0x1DU) = 0xFFU;
    set(0x7792AU);
    f_07792A();
}

// P1 0x07792A..0x077931, state
void CampaignActor::f_07792A() {
    tick();
}

// P1 0x077932..0x077951, state
void CampaignActor::f_077932() {
    palette(0xDFU, 0U);
    word(0x1EU, 0U);
    byte(0x13U) |= 4U;
    set(0x77952U);
    f_077952();
}

// P1 0x077952..0x07796B, state
void CampaignActor::f_077952() {
    word(0x3CU, 0xA0U);
    word(0x40U, 0x160U);
    draw_at(0x14FCC4U, 0U);
}

// P1 0x077A3A..0x077AA3, state
void CampaignActor::f_077A3A() {
    const auto kept = word(0x26U);
    u32 a1 = a + 0x6CU;
    auto d7 = u16(3U);
    while (ok) {
        lng(0x28U, r32(a1));
        lng(0x2CU, r32(a1 + 4U));
        lng(0x30U, r32(a1 + 8U));
        lng(0x34U, r32(a1 + 0xCU));
        advance();
        if (tick()) byte(0x14U) |= 0x80U;
        word(0x26U, 0U);
        w32(a1, lng(0x28U));
        w32(a1 + 4U, lng(0x2CU));
        if (d7 == 1U) break;
        a1 = a1 + 0x10U;
        d7 = u16(d7 - 1U);
    }
    word(0x26U, kept);
    if (!bit(0x14U, 7U)) return;
    leave();
}

// P1 0x077B46..0x077B81, routine
void CampaignActor::f_077B46() {
    w8(0x10640CU, 0U);
    w8(0x10640DU, 0U);
    w8(0x10640EU, 0U);
    w8(0x10640FU, 0U);
    u32 a4 = 0x106386U;
    while (ok) {
        w32(a4, 0U);
        w32(a4 + 4U, 0U);
        if (a4 + 8U >= 0x106406U) break;
        a4 = a4 + 8U;
    }
    f_077B82(0x105CDAU);
    f_077B82(0x106030U);
}

// P1 0x077B82..0x077BA7, routine
void CampaignActor::f_077B82(u32 a4) {
    w16(a4 + 0x300U, 0x300U);
    w16(a4 + 0x302U, 0xFFFFU);
    w16(a4 + 0x304U, 0xFFFFU);
    w32(0x106510U, 0x106410U);
    u32 a0 = 0x106410U;
    auto d7 = u16(0xFFU);
    while (ok) {
        w8(a0, 0U);
        if (u16(d7 - 1U) == 0xFFFFU) break;
        a0 = a0 + 1U;
        d7 = u16(d7 - 1U);
    }
}

// P1 0x077BA8..0x077CBF, routine
void CampaignActor::f_077BA8() {
    // `r.cycles` counts the 68000's cycles through the RTS, but not the caller's JSR.
    const auto a0 = r32(0x106510U);
    r.cycles += (a0 + 0x20U < 0x106510U ? 236U : 238U + 8U) + ((r8(0x105CD8U) & 0x80U) != 0U ? 138U : 140U + 10U) + 312U;
    w16(a0, r16(a0) >> 1);
    w16(a0 + 2U, r16(a0 + 2U) >> 1);
    w16(a0 + 4U, r16(a0 + 4U) >> 1);
    w16(a0 + 6U, r16(a0 + 6U) >> 1);
    w16(a0 + 8U, r16(a0 + 8U) >> 1);
    w16(a0 + 0xAU, r16(a0 + 0xAU) >> 1);
    w16(a0 + 0xCU, r16(a0 + 0xCU) >> 1);
    w16(a0 + 0xEU, r16(a0 + 0xEU) >> 1);
    w16(a0 + 0x10U, r16(a0 + 0x10U) >> 1);
    w16(a0 + 0x12U, r16(a0 + 0x12U) >> 1);
    w16(a0 + 0x14U, r16(a0 + 0x14U) >> 1);
    w16(a0 + 0x16U, r16(a0 + 0x16U) >> 1);
    w16(a0 + 0x18U, r16(a0 + 0x18U) >> 1);
    w16(a0 + 0x1AU, r16(a0 + 0x1AU) >> 1);
    w16(a0 + 0x1CU, r16(a0 + 0x1CU) >> 1);
    w16(a0 + 0x1EU, r16(a0 + 0x1EU) >> 1);
    w32(0x106510U, a0 + 0x20U < 0x106510U ? a0 + 0x20U : 0x106410U);
    w8(0x10640CU, r8(0x10640DU));
    w8(0x10640DU, 0U);
    w8(0x10640EU, r8(0x10640FU));
    w8(0x10640FU, 0U);
    const auto v = r8(0x105CD8U);
    w8(0x105CD8U, v ^ 0x80U);
    u32 a4{};
    u32 a3{};
    u16 d7{};
    if ((v & 0x80U) != 0U) {
        a4 = 0x105CDAU;
        a3 = 0x106030U;
        d7 = u16(1U);
    } else {
        a4 = 0x106030U;
        a3 = 0x105CDAU;
        d7 = u16(0U);
    }
    w16(a4 + 0x300U, 0x300U);
    w16(a4 + 0x302U, 0xFFFFU);
    w16(a4 + 0x304U, 0xFFFFU);
    w32(a4 + 0x306U, 0U);
    w32(a4 + 0x30AU, 0U);
    w32(a4 + 0x30EU, 0U);
    w32(a4 + 0x312U, 0U);
    w32(a4 + 0x316U, 0U);
    w32(a4 + 0x31AU, 0U);
    w32(a4 + 0x31EU, 0U);
    w32(a4 + 0x322U, 0U);
    w32(a4 + 0x326U, 0U);
    w32(a4 + 0x32AU, 0U);
    w32(a4 + 0x32EU, 0U);
    w32(a4 + 0x332U, 0U);
    w32(a4 + 0x336U, 0U);
    w32(a4 + 0x33AU, 0U);
    w32(a4 + 0x33EU, 0U);
    w32(a4 + 0x342U, 0U);
    w32(a4 + 0x346U, 0U);
    w32(a4 + 0x34AU, 0U);
    w32(a4 + 0x34EU, 0U);
    w32(a4 + 0x352U, 0U);
    auto d0 = r16(a3 + 0x300U);
    while (ok) {
        if (d0 >= 0x300U) break;
        const auto a0_2 = r32(a3 + s16(d0));
        r.cycles += 20U + (a0_2 != 0U ? 40U : 38U) + 14U;
        if (a0_2 != 0U) {
            if (f_0022D4(a0_2)) {
                const bool same = u16(r8(a0_2 + 0x5CU + s16(d7)) << 3) == d0;
                r.cycles += 68U + 30U + (same ? 52U : 54U + 18U);
                if (!same) w32(a3 + s16(d0), 0U);
            } else {
                r.cycles += 46U + 32U + 28U;
                w32(a3 + s16(d0), 0U);
            }
        }
        d0 = u16(d0 + 8U);
    }
    u32 a4_2 = 0x106386U;
    auto d7_2 = u8(0U);
    r.cycles += 18U + 12U + 16U - 2U;
    while (ok) {
        const auto a0_3 = r32(a4_2);
        const bool moved = a0_3 != 0U && d7_2 != r8(a0_3 + 0x69U);
        r.cycles += (a0_3 == 0U ? 32U : 34U + (moved ? 24U + 20U : 22U)) + 36U;
        if (moved) w32(a4_2, 0U);
        if (a4_2 + 8U >= 0x106406U) break;
        a4_2 = a4_2 + 8U;
        d7_2 = u8(d7_2 + 1U);
    }
}

// P1 0x078160..0x078167, routine
void CampaignActor::f_078160() {
    w8(0x10640DU, 0xFFU);
}

// P1 0x078168..0x07816F, routine
void CampaignActor::f_078168() {
    w8(0x10640FU, 0xFFU);
}

// P1 0x078170..0x07817D, routine
bool CampaignActor::f_078170() {
    return r8(0x10640EU) == 0U ? false : true;
}

// P1 0x0785CA..0x078677, routine
void CampaignActor::f_0785CA() {
    const auto v = u16(word(0x40U) - 0x100U);
    const u32 v_2 = (v >> 4) & 0xEU;
    const auto v_3 = u16(word(0x3CU) - 0x20U);
    if (v >= 0x100U || v_3 >= 0x200U) return;
    const u32 v_4 = (v_3 >> 1) & 0xF0U;
    const u32 a0 = v_2 + 0x106410U + v_4;
    w16(a0, r16(a0) + 0x100U);
    if (u16(v_2) >= 2U) {
        const u32 v_5 = a0 - 2U;
        w16(v_5, r16(v_5) + 0xC0U);
        if (u16(v_4) >= 0x10U) {
            const u32 v_6 = a0 - 0x12U;
            w16(v_6, r16(v_6) + 0x80U);
        }
        if (u16(v_4) < 0xF0U) {
            const u32 v_7 = a0 + 0xEU;
            w16(v_7, r16(v_7) + 0x80U);
        }
    }
    if (u16(v_4) >= 0x10U) {
        const u32 v_8 = a0 - 0x10U;
        w16(v_8, r16(v_8) + 0xC0U);
    }
    if (u16(v_4) < 0xF0U) {
        const u32 v_9 = a0 + 0x10U;
        w16(v_9, r16(v_9) + 0xC0U);
    }
    if (u16(v_2) < 0xEU) {
        const u32 v_10 = a0 + 2U;
        w16(v_10, r16(v_10) + 0xC0U);
        if (u16(v_4) >= 0x10U) {
            const u32 v_11 = a0 - 0xEU;
            w16(v_11, r16(v_11) + 0x80U);
        }
        if (u16(v_4) < 0xF0U) {
            const u32 v_12 = a0 + 0x12U;
            w16(v_12, r16(v_12) + 0x80U);
        }
    }
}

// P1 0x078678..0x0786AB, routine
u16 CampaignActor::f_078678(u16 d0, u16 d1) {
    r.cycles += u16(d1 - 0x100U) >= 0x100U ? 26U + 20U : 28U + (u16(d0 - 0x20U) >= 0x200U ? 48U + 20U : 50U + 64U);
    if (u16(d1 - 0x100U) >= 0x100U || u16(d0 - 0x20U) >= 0x200U) return u16(0U);
    return r16(((u16(d0 - 0x20U) >> 1) & 0xF0U) + 0x106410U + ((u16(d1 - 0x100U) >> 4) & 0xEU));
}

// P1 0x0786EC..0x0786F3, routine
void CampaignActor::f_0786EC(u16 d0) {
    w16(0x106542U, d0);
}

// P1 0x078B4A..0x078B97, routine
auto CampaignActor::f_078B4A(u16 d0, u16 d1, u16 d2, u16 d3, u16 d7) -> R078B4A {
    auto zero = d2 == 0U;
    u16 d0_2 = d0;
    u16 d7_2 = d7;
    u16 d2_2 = d2;
    while (ok) {
        if (zero) break;
        auto zero_2 = d3 == 0U;
        u32 d7_3 = (u32(d0_2) << 16) | d1;
        u16 d6 = d3;
        while (ok) {
            if (zero_2) break;
            if (d7_3 >= 0x75000000U) {
                fail("trap");
                return {};
            }
            w32(0x3C0000U, d7_3);
            zero_2 = d6 == 1U;
            d7_3 = d7_3 + 0x10000U;
            d6 = u16(d6 - 1U);
        }
        zero = d2_2 == 1U;
        d0_2 = u16(d0_2 + 0x20U);
        d7_2 = u16(d7_3);
        d2_2 = u16(d2_2 - 1U);
    }
    w16(0x3C0004U, 0U);
    w32(0x3C0000U, 0x82000000U);
    return {d0_2, d2_2, d7_2};
}

// P1 0x078B98..0x078BD1, routine
u16 CampaignActor::f_078B98(u16 d0, u16 d1, u16 d2, u16 d3) {
    u16 d0_2 = d0;
    u16 d1_2 = d1;
    u16 d2_2 = d2;
    while (ok) {
        u32 d7 = (u32(d0_2) << 16) | d1_2;
        u16 d6 = d3;
        while (ok) {
            if (d7 >= 0x75000000U) {
                fail("trap");
                return {};
            }
            w32(0x3C0000U, d7);
            if (d6 == 1U) break;
            d7 = ((d7 + 0x10000U) & 0xFFFFFF00U) | u8(d7 + 0x10U);
            d6 = u16(d6 - 1U);
        }
        if (d2_2 == 1U) break;
        d0_2 = u16(d0_2 + 0x20U);
        d1_2 = u16((d1_2 & 0xFF00U) | u8(d1_2 + 1U));
        d2_2 = u16(d2_2 - 1U);
    }
    w16(0x3C0000U, 0x8200U);
    return u16(d0_2 + 0x20U);
}

// P1 0x078BD2..0x078BF1, routine
u16 CampaignActor::f_078BD2(u16 d0, u16 d1, u8 d2) {
    r.cycles += 108U;
    const u32 d0_2 = (u32(d0) << 16) | d1;
    const u32 d0_3 = (((d0_2 & 0xFFFF0000U) | u16(((d0_2 & 0xFF00U) | u8(d0_2 << 4)) << 4)) & 0xFFFFFF00U) | d2;
    w32(0x3C0000U, d0_3);
    const auto v = u16(0U);
    w16(0x3C0000U, 0x8200U);
    return u16((d0_3 >> 16) + 0x20U);
}

// P1 0x078BF2..0x078C3B, routine
void CampaignActor::f_078BF2(u16 d0, u16 d1, u8 d3, u16 d4, u32 a0, u32 a1) {
    u32 a0_2 = a0;
    u16 d4_2 = d4;
    u8 d3_2 = d3;
    u16 d0_2 = d0;
    while (ok) {
        const auto v = u32(r8(a0_2));
        const u32 v_2 = ((d4_2 & 1U) != 0U ? v : v >> 4) & 0xFU;
        const auto flag = u16(v_2) != 0U || d4_2 == 1U;
        r.cycles += ((d4_2 & 1U) != 0U ? 28U + 8U : 30U + 24U) + (u16(v_2) != 0U ? 18U + 18U : d4_2 == 1U ? 16U + 20U + 18U
            : 16U + 18U + (d3_2 != 0U ? 14U : 16U + 8U)) + (d4_2 == 1U ? 82U + 16U : 84U);
        const u16 d0_3 = f_F78C32(d0_2, d1, r8(s16(flag ? v_2 : (d3_2 != 0U ? v_2 : (v_2 & 0xFF00U) | 0x10U)) + 0x78C8EU), 0x78BD2U, a1);
        if (d4_2 == 1U) break;
        a0_2 = (d4_2 & 1U) != 0U ? a0_2 + 1U : a0_2;
        d4_2 = u16(d4_2 - 1U);
        d3_2 = u8(flag ? 0xFFU : u32(d3_2));
        d0_2 = d0_3;
    }
}

// P1 0x078C3C..0x078C41, routine
void CampaignActor::f_078C3C(u16 d0, u16 d1, u8 d3, u16 d4, u32 a0) {
    r.cycles += 18U;
    f_078BF2(d0, d1, d3, d4, a0, 0x78BD2U);
}

// The start of the loops 0x078CA4 and 0x078D0C, which are alike: one decimal digit of D7.
u32 CampaignActor::digit_cycles(u16 place, u16 value) {
    u32 cycles = place != 1U ? 18U : 20U + 8U;
    if (place >= 6U) return cycles + 26U;
    const auto unit = u16(peek16(place + place + 0x78CFCU));
    return cycles + 28U + 42U + divu_cycles(value, unit) + divu_cycles(value / unit, 10U);
}

// P1 0x078CA0..0x078CFB, routine
void CampaignActor::f_078CA0(u16 d0, u16 d1, u8 d3, u16 d4, u16 d7) {
    u16 d4_2 = d4;
    u8 d3_2 = d3;
    u16 d0_2 = d0;
    r.cycles += 8U;
    while (ok) {
        const auto d3_3 = u8(d4_2 != 1U ? u32(d3_2) : 0xFFU);
        const auto d2 = u16(d4_2 >= 6U ? 0U : u32(u16(divu(u16(divu(d7, peek16(s16(d4_2 + d4_2) + 0x78CFCU))), 0xAU) >> 16)));
        const auto zero = d2 == 0U;
        r.cycles += digit_cycles(d4_2, d7) + (!zero ? 16U + 18U : 14U + (d3_3 != 0U ? 14U : 16U + 8U)) + (d4_2 == 1U ? 58U + 16U : 60U);
        const u16 d0_3 = f_F78CF4(d0_2, d1, r8(s16(zero ? (d3_3 != 0U ? d2 : 0x10U) : d2) + 0x78C8EU), 0x78BD2U);
        if (d4_2 == 1U) break;
        d4_2 = u16(d4_2 - 1U);
        d3_2 = u8(zero ? u32(d3_3) : 0xFFU);
        d0_2 = d0_3;
    }
}

// P1 0x078D08..0x078D63, routine
void CampaignActor::f_078D08(u16 d0, u16 d1, u8 d3, u16 d4, u16 d7) {
    u16 d4_2{};
    u8 d3_2{};
    u16 d0_2{};
    u8 d3_3{};
    u16 d2{};
    u8 d3_4{};
    u16 d0_3{};
    u8 d3_5{};
    u16 d0_4{};
    d4_2 = d4;
    d3_2 = d3;
    d0_2 = d0;
    r.cycles += 8U;
    while (ok) {
        d3_3 = u8(d4_2 != 1U ? u32(d3_2) : 0xFFU);
        d2 = u16(d4_2 >= 6U ? 0U : u32(u16(divu(u16(divu(d7, peek16(s16(d4_2 + d4_2) + 0x78CFCU))), 0xAU) >> 16)));
        r.cycles += digit_cycles(d4_2, d7) + (d2 != 0U ? 16U + 18U + 70U : d3_3 == 0U ? 14U + 14U : 14U + 16U + 70U) +
            (d4_2 == 1U ? 12U + 16U : 14U);
        if (d2 == 0U) {
            if (d3_3 == 0U) {
                d3_4 = d3_3;
                d0_3 = d0_2;
                goto at_078D5E;
            }
            d3_5 = d3_3;
        } else {
            d3_5 = u8(0xFFU);
        }
        d0_4 = f_F78D5A(d0_2, d1, r8(s16(d2) + 0x78C8EU), 0x78BD2U);
        d3_4 = d3_5;
        d0_3 = d0_4;
    at_078D5E:
        if (d4_2 == 1U) break;
        d4_2 = u16(d4_2 - 1U);
        d3_2 = d3_4;
        d0_2 = d0_3;
    }
}

// P1 0x078D64..0x078DAD, routine
u16 CampaignActor::f_078D64(u16 d2, u8 d3, u16 d4, u16 d7, u32 a0) {
    if (d4 > d7) {
        fail("trap");
        return {};
    }
    u32 a0_2 = a0;
    u16 d2_2 = d2;
    auto d5 = u16(0U);
    u8 d3_2 = d3;
    u32 v_2{};
    u8 d3_3{};
    while (ok) {
        const auto v = r8(a0_2);
        const auto flag = ((d5 ^ d7) & 1U) != 0U;
        v_2 = (flag ? u32(v) : u32(u16((d2_2 & 0xFF00U) | v) >> 4)) & 0xFU;
        d3_3 = u8(u16(v_2) != 0U || d7 == d4 ? 0xFFU : u32(d3_2));
        if (d4 == u16(d5 + 1U)) break;
        a0_2 = flag ? a0_2 + 1U : a0_2;
        d2_2 = u16(v_2);
        d5 = u16(d5 + 1U);
        d3_2 = d3_3;
    }
    const auto d2_3 = u16(d3_3 != 0U ? u32(u16(v_2)) : 0x10U);
    return u16((d2_3 & 0xFF00U) | r8(s16(d2_3) + 0x78DAEU));
}

// P1 0x078DC0..0x078DEF, routine
auto CampaignActor::f_078DC0(u32 a0) -> R078DC0 {
    const auto v = u8(r8(a0) - 0x30U);
    u16 d7{};
    u32 a0_2{};
    if (v >= 0xAU) {
        d7 = u16(0xFFFFU);
        a0_2 = a0;
    } else {
        u32 a0_3 = a0;
        auto d0 = u16(0U);
        auto d7_2 = u16(v);
        while (ok) {
            const auto v_2 = u8(r8(a0_3 + 1U) - 0x30U);
            const auto d0_2 = u16((d0 & 0xFF00U) | v_2);
            if (v_2 >= 0xAU) {
                d7 = d7_2;
                a0_2 = a0_3 + 1U;
                break;
            }
            a0_3 = a0_3 + 1U;
            d0 = d0_2;
            d7_2 = u16(d7_2 * 0xAU + d0_2);
        }
    }
    return {d7, a0_2};
}

// P1 0x078DF0..0x078E61, routine
auto CampaignActor::f_078DF0(u16 d0, u16 d1, u16 d2, u16 d3, u32 a0) -> R078DF0 {
    u32 a0_2 = a0;
    u16 d2_2 = d2;
    u16 d0_2 = d0;
    u16 d1_2 = d1;
    u16 d3_2 = d3;
    while (ok) {
        const auto v = u32(r8(a0_2));
        r.cycles += u8(v) != 0x5CU ? 28U + 16U : 26U + 26U;
        if (u8(v) != 0x5CU) return {d0_2, d1_2, u16((d2_2 & 0xFF00U) | u8(v)), d3_2, a0_2 + 1U};
        const auto v_2 = u32(r8(a0_2 + 1U));
        const auto d2_3 = u16((d2_2 & 0xFF00U) | u8(v_2));
        if (u8(v_2) == 0x6EU) {
            if (u16(d3_2 + 1U) >= 0x7500U) break;
            r.cycles += 22U + 14U;
            a0_2 = a0_2 + 2U;
            d2_2 = d2_3;
            d0_2 = u16(d3_2 + 1U);
            d3_2 = u16(d3_2 + 1U);
        } else if (u8(v_2) == 0x63U) {
            r.cycles += 2U + 18U + 26U;
            d2_2 = d2_3;
            d1_2 = u16(((d1_2 & 0xFF00U) & 0xFF00U) | r8(a0_2 + 2U));
            a0_2 = a0_2 + 3U;
        } else if (u8(v_2) == 0x70U) {
            r.cycles += 2U + 20U + 18U + 60U;
            d2_2 = d2_3;
            d1_2 = u16(u8(d1_2) | ((r8(a0_2 + 2U) & 0xFU) << 8));
            a0_2 = a0_2 + 3U;
        } else {
            r.cycles += 2U + 20U + 20U + (u8(v_2) != 0x6CU ? 20U + 16U : 18U + 62U + 14U);
            if (u8(v_2) != 0x6CU) return {d0_2, d1_2, d2_3, d3_2, a0_2 + 2U};
            const auto v_3 = u16(r8(a0_2 + 2U) << 5);
            const auto v_4 = u16(((v_3 & 0xFF00U) | u8(v_3 + r8(a0_2 + 3U))) + 0x7000U);
            if (v_4 >= 0x7500U) {
                fail("trap");
                return {};
            }
            a0_2 = a0_2 + 4U;
            d2_2 = d2_3;
            d0_2 = v_4;
            d3_2 = v_4;
        }
    }
    fail("trap");
    return {};
}

// P1 0x078E7C..0x078E91, routine
u16 CampaignActor::f_078E7C(u16 d0, u16 d1, u32 a0) {
    u32 a0_2 = a0;
    u16 d3 = d0;
    u16 d0_2 = d0;
    u16 d1_2 = d1;
    u16 d0_3{};
    r.cycles += 4U + 2U + 16U - 28U;
    while (ok) {
        r.cycles += 36U + 28U;
        const auto got = f_078DF0(d0_2, d1_2, 0U, d3, a0_2);
        d0_3 = got.d0;
        const u16 d1_3 = got.d1;
        const auto d2 = u8(got.d2);
        const u16 d3_2 = got.d3;
        const u32 a0_3 = got.a0;
        if (d2 == 0U) break;
        const u16 d0_4 = f_078BD2(d0_3, d1_3, d2);
        a0_2 = a0_3;
        d3 = d3_2;
        d0_2 = d0_4;
        d1_2 = d1_3;
    }
    return d0_3;
}

// P1 0x078E92..0x078EA5, routine
auto CampaignActor::f_078E92(u16 d0, u16 d1, u32 a0, u32 a1) -> R078E92 {
    u32 a0_2 = a0;
    u16 d3 = d0;
    u16 d0_2 = d0;
    u16 d1_2 = d1;
    u16 d0_3{};
    u16 d1_3{};
    while (ok) {
        const auto got = f_078DF0(d0_2, d1_2, 0U, d3, a0_2);
        d0_3 = got.d0;
        d1_3 = got.d1;
        const auto d2 = u8(got.d2);
        const u16 d3_2 = got.d3;
        const u32 a0_3 = got.a0;
        if (d2 == 0U) break;
        const auto got_2 = f_F78EA2(d0_3, d1_3, d2, a0_3, a1);
        const u16 d0_4 = got_2.d0;
        const u32 a0_4 = got_2.a0;
        a0_2 = a0_4;
        d3 = d3_2;
        d0_2 = d0_4;
        d1_2 = d1_3;
    }
    return {d0_3, d1_3};
}

// P1 0x078ECA..0x078EE7, routine
void CampaignActor::f_078ECA(u16 d0, u16 d1, u32 a0, u32 a1, u32 a2, u32 a3) {
    w32(a3 + 6U, a0);
    w32(a3 + 0xAU, a1);
    w32(a3 + 0xEU, a2);
    w16(a3, d0);
    w16(a3 + 2U, d0);
    w16(a3 + 4U, d1);
    w16(a3 + 0x16U, 0U);
}

// P1 0x078EE8..0x078FE9, routine
auto CampaignActor::f_078EE8(u16 d2, u32 a2, u32 a3) -> R078EE8 {
    const auto a1 = r32(a3 + 0xAU);
    auto a0 = r32(a3 + 6U);
    u16 d2_2 = d2;
    u32 a2_2 = a2;
    u16 d1{};
    u16 d2_4{};
    u32 a0_3{};
    while (ok) {
        const auto got = f_078DF0(r16(a3), r16(a3 + 4U), d2_2, r16(a3 + 2U), a0);
        const u16 d0 = got.d0;
        d1 = got.d1;
        const u16 d2_3 = got.d2;
        const u16 d3 = got.d3;
        const u32 a0_2 = got.a0;
        if (u8(d2_3) == 0U) return {d1, d2_3, a2_2, true};
        w16(a3 + 2U, d3);
        w16(a3 + 4U, d1);
        w16(a3, d0);
        if (u8(d2_3) != 0x25U) {
            d2_4 = d2_3;
            a0_3 = a0_2;
            break;
        }
        const auto v = u32(r8(a0_2));
        if (u8(v) == 0x25U) {
            d2_4 = u16((d2_3 & 0xFF00U) | u8(v));
            a0_3 = a0_2 + 1U;
            break;
        }
        const auto v_2 = u8(u8(v) == 0x30U ? 0xFFU : 0U);
        const auto got_2 = f_078DC0(a0_2);
        const u16 d7 = got_2.d7;
        const u32 a0_4 = got_2.a0;
        if (d7 == 0U) {
            fail("trap");
            return {};
        }
        const auto v_3 = u32(r8(a0_4));
        const auto d2_5 = u16((d2_3 & 0xFF00U) | u8(v_3));
        const auto a2_3 = r32(a3 + 0xEU);
        const auto v_4 = u32(r16(a3 + 0x16U));
        if (d7 != u16(v_4)) {
            u32 a0_5{};
            u32 a2_4{};
            if (u8(v_4) != 0U) {
                a0_5 = r32(a3 + 0x12U);
                a2_4 = a2_3;
            } else {
                const auto a0_6 = r32(a2_3);
                w32(a3 + 0xEU, a2_3 + 4U);
                w32(a3 + 0x12U, a0_6);
                a0_5 = a0_6;
                a2_4 = a2_3 + 4U;
            }
            if (u8(v_3) != 0x73U) {
                if (u8(v_3) != 0x78U) {
                    fail("trap");
                    return {};
                }
                const auto v_5 = u16(r16(a3 + 0x16U) + 1U);
                w16(a3 + 0x16U, v_5);
                const u16 d2_8 = f_078D64(d2_5, v_2, v_5, d7, a0_5);
                const auto got_5 = f_F78FE0(r16(a3), d1, d2_8, 0x78BD2U, a1);
                const u16 d0_4 = got_5.d0;
                const u16 d1_4 = got_5.d1;
                const u16 d2_9 = got_5.d2;
                w16(a3, d0_4);
                return {d1_4, d2_9, a2_4, false};
            }
            w16(a3 + 0x16U, r16(a3 + 0x16U) + 1U);
            const auto got_3 = f_078DF0(r16(a3), d1, r16(a3 + 2U), u16((d3 & 0xFF00U) | v_2), a0_5);
            const u16 d0_2 = got_3.d0;
            const u16 d1_2 = got_3.d1;
            const u16 d2_6 = got_3.d2;
            const u16 d3_2 = got_3.d3;
            const u32 a0_7 = got_3.a0;
            w16(a3 + 4U, d1_2);
            w16(a3 + 2U, d3_2);
            const auto got_4 = f_F78FB0(d0_2, d1_2, d2_6, a0_7, a1);
            const u16 d0_3 = got_4.d0;
            const u16 d1_3 = got_4.d1;
            const u16 d2_7 = got_4.d2;
            const u32 a0_8 = got_4.a0;
            w32(a3 + 0x12U, a0_8);
            w16(a3, d0_3);
            if (r8(a0_8) != 0U) return {d1_3, d2_7, a2_4, false};
            w16(a3 + 0x16U, d7);
            return {d1_3, d2_7, a2_4, false};
        }
        w16(a3 + 0x16U, 0U);
        w32(a3 + 6U, a0_4 + 1U);
        a0 = a0_4 + 1U;
        d2_2 = d2_5;
        a2_2 = a2_3;
    }
    const auto got_6 = f_F78F8A(r16(a3), d1, d2_4, a0_3, a1);
    const u16 d0_5 = got_6.d0;
    const u16 d1_5 = got_6.d1;
    const u16 d2_10 = got_6.d2;
    const u32 a0_9 = got_6.a0;
    w16(a3, d0_5);
    w32(a3 + 6U, a0_9);
    return {d1_5, d2_10, a2_2, false};
}

// P1 0x078FEA..0x078FFB, routine
auto CampaignActor::f_078FEA(u16 d0, u16 d1, u16 d2, u32 a0, u32 a1, u32 a2) -> R078FEA {
    f_078ECA(d0, d1, a0, a1, a2, 0x106546U);
    u16 d2_2 = d2;
    u32 a2_2 = a2;
    u16 d1_2{};
    u16 d2_3{};
    u32 a2_3{};
    while (ok) {
        const auto got = f_078EE8(d2_2, a2_2, 0x106546U);
        d1_2 = got.d1;
        d2_3 = got.d2;
        a2_3 = got.a2;
        const auto carry = got.carry;
        if (carry) break;
        d2_2 = d2_3;
        a2_2 = a2_3;
    }
    return {d1_2, d2_3, a2_3};
}

// P1 0x07905C..0x079079, routine
void CampaignActor::f_07905C() {
    f_085E56(0x78FFCU);
    fade_palette_slot(0xFU, 1U, 0xCU);
}

// P1 0x0798FE..0x079CFB, routine
auto CampaignActor::f_0798FE(u16 d0, u16 d1, u8 d2, u32 a0) -> R0798FE {
    u16 d0_29{};
    u32 v{};
    u8 d2_2{};
    u32 a0_2{};
    bool flag{};
    u32 d0_18{};
    u32 d0_19{};
    u32 d0_20{};
    u16 v_13{};
    u16 d0_3{};
    u32 a0_3{};
    u8 v_8{};
    u32 a1_2{};
    u32 d7{};
    u32 d0_15{};
    u32 d0_16{};
    u32 a0_5{};
    u16 d0_2{};
    u32 v_2{};
    u32 d0_14{};
    u32 a0_4{};
    u32 d0_4{};
    u32 d0_5{};
    u32 d0_6{};
    u32 d0_7{};
    u16 v_3{};
    u32 v_4{};
    u32 a1{};
    u32 v_5{};
    u32 d0_8{};
    u32 d0_9{};
    u32 d0_10{};
    u32 d0_11{};
    u16 v_6{};
    u32 d0_12{};
    u32 d0_13{};
    u16 v_7{};
    u32 a1_3{};
    u8 d2_3{};
    u32 a0_6{};
    u32 v_9{};
    u8 d7_2{};
    bool flag_2{};
    u32 v_10{};
    u8 d7_3{};
    u8 v_11{};
    u32 d0_17{};
    u16 v_12{};
    u32 d0_21{};
    u8 v_14{};
    u32 d0_22{};
    u32 d0_23{};
    u8 v_15{};
    u32 a1_4{};
    u32 d0_24{};
    u16 v_16{};
    u32 d0_25{};
    u8 v_17{};
    u32 d0_26{};
    u32 d0_27{};
    u16 v_18{};
    u16 d0_28{};
    if (u8(d1) < 0x10U) {
        d0_29 = f_078BD2(d0, d1, d2);
        return {d0_29, a0};
    }
    v = u32(r8(a0));
    if (u8(v) == 0xDEU) {
        if (d2 == 0xB3U) {
            d2_2 = u8(0xE0U);
            a0_2 = a0 + 1U;
            goto at_07998E;
        }
        if (d2 >= 0xB6U && d2 <= 0xC4U) {
            d2_2 = u8(d2 + 0x2BU);
            a0_2 = a0 + 1U;
            goto at_07998E;
        }
        if (d2 >= 0xCAU && d2 <= 0xCEU) {
            d2_2 = u8(d2 + 0x36U + (d2 + 0x36U) - 0x10U);
            a0_2 = a0 + 1U;
            goto at_07998E;
        }
    }
    flag = u8(v) != 0xDFU || d2 < 0xCAU || d2 > 0xCEU;
    d2_2 = flag ? d2 : u8(d2 + 0x36U + (d2 + 0x36U) - 0xFU);
    a0_2 = flag ? a0 : a0 + 1U;
at_07998E:
    if (u8(d1) != 0x30U) {
        if (u8(d1) != 0x61U) {
            if (u8(d1) != 0x48U) {
                if (u8(d1) != 0x4BU) {
                    if (u8(d1) != 0x41U) {
                        if (u8(d1) == 0x31U) {
                            d0_18 = (u32(d0) << 16) | d1;
                            d0_19 = (((d0_18 & 0xFFFF0000U) | u16(((d0_18 & 0xFF00U) | 0x40U) << 4)) & 0xFFFFFF00U) | u8(d2_2 - 0x80U);
                            w32(0x3C0000U, d0_19);
                            w32(0x3C0000U, d0_19 + 0x10010U);
                            d0_20 = d0_19 + 0x20020U;
                            w32(0x3C0000U, d0_20);
                            v_13 = u16(0U);
                            d0_3 = u16((d0_20 >> 16) + 0x1EU);
                            a0_3 = a0_2;
                            goto at_079CF6;
                        }
                        if (u8(d1) != 0x68U) {
                            if (u8(d1) != 0x6BU) {
                                if (u8(d1) == 0x58U) {
                                    if (d2_2 < 0x80U || (d2_2 >= 0xA0U && d2_2 < 0xE0U)) goto at_079A1C;
                                    v_8 = r8(a0_2);
                                    a1_2 = 0x7907AU;
                                    while (ok) {
                                        d7 = r32(a1_2);
                                        if (u16(((d2_2 << 8) & 0xFF00U) | v_8) == u16(d7) || u16(d7) == 0U) break;
                                        a1_2 = a1_2 + 4U;
                                    }
                                    d0_15 = (u32(d0) << 16) | u16(d7 >> 16);
                                    d0_16 = (d0_15 & 0xFFFF0000U) | u16(d0_15 | ((d1 << 4) & 0xF000U));
                                    a0_5 = a0_2 + 1U;
                                    goto at_079A46;
                                }
                                if (u8(d1) != 0x32U || d2_2 != 0x40U) {
                                    d0_2 = f_078BD2(d0, u16((d1 & 0xFF00U) | 3U), d2_2);
                                    d0_3 = d0_2;
                                    a0_3 = a0_2;
                                    goto at_079CF6;
                                }
                                v_2 = u32(r8(a0_2));
                                if (u8(v_2) == 0x21U) {
                                    d0_14 = (u32(d0) << 16) | 0xBEAU;
                                    a0_4 = a0_2 + 1U;
                                    goto at_079B52;
                                }
                                if (u8(v_2) == 0x63U || u8(v_2) == 0x43U) {
                                    d0_4 = (u32(d0) << 16) | d1;
                                    d0_5 = (((d0_4 & 0xFFFF0000U) | u16(((d0_4 & 0xFF00U) | 0x30U) << 4)) & 0xFFFFFF00U) | u8(v_2);
                                    w32(0x3C0000U, d0_5);
                                    d0_6 = d0_5 + 0x10000U;
                                    d0_7 = (d0_6 & 0xFFFF0000U) | u16((d0_6 & 0xF00U) | 0xBEBU);
                                    w32(0x3C0000U, d0_7);
                                    v_3 = u16(0U);
                                    d0_3 = u16((d0_7 >> 16) + 0x1FU);
                                    a0_3 = a0_2 + 1U;
                                    goto at_079CF6;
                                }
                                v_4 = u32(r8(a0_2 + 1U));
                                if (u8(v_4) == 0x61U) {
                                    a1 = 0x79CFCU;
                                } else if (u8(v_4) == 0x69U) {
                                    a1 = 0x79D36U;
                                } else if (u8(v_4) == 0x75U) {
                                    a1 = 0x79D40U;
                                } else if (u8(v_4) == 0x65U) {
                                    a1 = 0x79D5AU;
                                } else if (u8(v_4) == 0x6FU) {
                                    a1 = 0x79D7CU;
                                } else if (u8(v_4) == 0x41U) {
                                    a1 = 0x79DA6U;
                                } else if (u8(v_4) == 0x49U) {
                                    a1 = 0x79DC8U;
                                } else if (u8(v_4) == 0x55U) {
                                    a1 = 0x79DD2U;
                                } else if (u8(v_4) == 0x45U) {
                                    a1 = 0x79DDCU;
                                } else {
                                    if (u8(v_4) != 0x4FU) goto at_079CA0;
                                    a1 = 0x79DF6U;
                                }
                                while (ok) {
                                    v_5 = u32(r16(a1));
                                    if (u16(v_5) == 0U) break;
                                    if (u16(v_5) == u16(((v_2 << 8) & 0xFF00U) | u8(v_4))) {
                                        d0_8 = (u32(d0) << 16) | d1;
                                        d0_9 = (d0_8 & 0xFFFF0000U) | u16(((d0_8 << 4) & 0xF000U) | r16(a1 + 2U));
                                        w32(0x3C0000U, d0_9);
                                        d0_10 = d0_9 - 0x10000U;
                                        d0_11 = (d0_10 & 0xFFFF0000U) | u16((d0_10 & 0xF000U) | r16(a1 + 4U));
                                        w32(0x3C0000U, d0_11);
                                        v_6 = u16(0U);
                                        d0_3 = u16((d0_11 >> 16) + 0x21U);
                                        a0_3 = a0_2 + 2U;
                                        goto at_079CF6;
                                    }
                                    a1 = a1 + 8U;
                                }
                            at_079CA0:
                                d0_12 = (u32(d0) << 16) | d1;
                                d0_13 = (((d0_12 & 0xFFFF0000U) | u16(((d0_12 & 0xFF00U) | 0x30U) << 4)) & 0xFFFFFF00U) | u8(v_4);
                                w32(0x3C0000U, d0_13);
                                v_7 = u16(0U);
                                d0_3 = u16((d0_13 >> 16) + 0x20U);
                                a0_3 = a0_2 + 1U;
                                goto at_079CF6;
                            }
                            a1_3 = 0x794FEU;
                        } else {
                            a1_3 = 0x796FEU;
                        }
                        if (d2_2 != 0x40U) {
                            d2_3 = d2_2;
                            a0_6 = a0_2;
                        } else {
                            v_9 = u32(r8(a0_2));
                            if (u8(v_9) == 0x2EU) {
                                d7_2 = u8(0U);
                            } else if (u8(v_9) == 0x3AU) {
                                d7_2 = u8(1U);
                            } else {
                                if (u8(v_9) != 0x7EU && u8(v_9) != 0x2DU) {
                                    flag_2 = u8(v_9) != 0x60U;
                                    d2_3 = flag_2 ? u8(v_9) : r8(a0_2 + 1U);
                                    a0_6 = flag_2 ? a0_2 + 1U : a0_2 + 2U;
                                    goto at_079B46;
                                }
                                d7_2 = u8(2U);
                            }
                            v_10 = u32(r8(a0_2 + 1U));
                            if (u8(v_10) == 0x61U) {
                                d7_3 = d7_2;
                            } else if (u8(v_10) == 0x75U) {
                                d7_3 = u8(d7_2 + 3U);
                            } else {
                                v_11 = u8(d7_2 + 3U + 3U);
                                if (u8(v_10) == 0x65U) {
                                    d7_3 = v_11;
                                } else {
                                    if (u8(v_10) != 0x6FU) {
                                        d2_3 = u8(v_10);
                                        a0_6 = a0_2 + 2U;
                                        goto at_079B46;
                                    }
                                    d7_3 = u8(v_11 + 2U);
                                }
                            }
                            d2_3 = u8(d7_3 - 0x80U);
                            a0_6 = a0_2 + 2U;
                        }
                    at_079B46:
                        d0_14 = (u32(d0) << 16) | r16(a1_3 + s16(d2_3 + d2_3));
                        a0_4 = a0_6;
                    at_079B52:
                        d0_17 = (d0_14 & 0xFFFF0000U) | u16(d0_14 | ((d1 << 4) & 0xF000U));
                        w32(0x3C0000U, d0_17);
                        v_12 = u16(0U);
                        d0_3 = u16((d0_17 >> 16) + 0x20U);
                        a0_3 = a0_4;
                        goto at_079CF6;
                    }
                at_079A1C:
                    d0_21 = (u32(d0) << 16) | d1;
                    v_14 = u8(d2_2 & 0xF0U);
                    d0_22 = (((d0_21 & 0xFFFF0000U) | u16(((d0_21 & 0xFF00U) | 0x80U) << 4)) & 0xFFFFFF00U) | u8(v_14 + v_14);
                    d0_23 = (d2_2 & 0xFU) < 8U ? d0_22 : (d0_21 & 0xFFFF0000U) | u16(d0_22 + 0x100U);
                    v_15 = u8(d2_2 & 7U);
                    d0_16 = (d0_23 & 0xFFFFFF00U) | u8(d0_23 | (v_15 + v_15));
                    a0_5 = a0_2;
                    goto at_079A46;
                }
                a1_4 = 0x792FEU;
            } else {
                a1_4 = 0x790FEU;
            }
            d0_24 = (u32(d0) << 16) | d1;
            d0_16 = (d0_24 & 0xFFFF0000U) | u16(((d0_24 << 4) & 0xF000U) | r16(a1_4 + s16(d2_2 + d2_2)));
            a0_5 = a0_2;
        at_079A46:
            w32(0x3C0000U, d0_16);
            w32(0x3C0000U, d0_16 + 0x10010U);
            w32(0x3C0000U, d0_16 + 0x210011U);
            w32(0x3C0000U, d0_16 + 0x200001U);
            v_16 = u16(0U);
            d0_3 = u16(((d0_16 + 0x200001U) >> 16) + 0x20U);
            a0_3 = a0_5;
        } else {
            d0_25 = (u32(d0) << 16) | d1;
            v_17 = u8(d2_2 & 0xF0U);
            d0_26 = (((d0_25 & 0xFFFF0000U) | u16(((d0_25 & 0xFF00U) | 0xA0U) << 4)) & 0xFFFFFF00U) | u8(v_17 + v_17 + (d2_2 & 0xFU));
            w32(0x3C0000U, d0_26);
            d0_27 = d0_26 + 0x10010U;
            w32(0x3C0000U, d0_27);
            v_18 = u16(0U);
            d0_3 = u16((d0_27 >> 16) + 0x1FU);
            a0_3 = a0_2;
        }
    } else {
        d0_28 = f_078BD2(d0, u16((d1 & 0xFF00U) | 3U), d2_2);
        d0_3 = d0_28;
        a0_3 = a0_2;
    }
at_079CF6:
    return {d0_3, a0_3};
}

// P1 0x079E10..0x079E19, routine
u16 CampaignActor::f_079E10(u16 d0, u16 d1, u32 a0) {
    return f_078E92(d0, d1, a0, 0x798FEU).d1;
}

// P1 0x085E2E..0x085E43, routine
void CampaignActor::f_085E2E(u16 d0) {
    w16(0x10C242U, r16(s16(d0 + d0) + 0x214000U));
    w16(0x10C244U, 0x2000U);
}

// P1 0x085E44..0x085E49, routine
u16 CampaignActor::f_085E44() {
    return r16(0x10C244U);
}

// P1 0x085E4A..0x085E4F, routine
void CampaignActor::f_085E4A(u8 d0) {
    w8(0x10C246U, d0);
}

// P1 0x085E56..0x085EC7, routine
void CampaignActor::f_085E56(u32 a0) {
    auto d0 = r16(a0);
    u32 a0_2 = a0;
    while (ok) {
        if (d0 == 0xFFFFU) break;
        const auto v = u32(s16(d0 << 4));
        w16(v + 0x10921AU, 0xFFFFU);
        const auto d1 = u32(r16(a0_2 + 2U));
        if (u16(d1) != 0xFFFFU) {
            w32(v + 0x10921CU, (d1 << 5) + 0x200000U);
            w32(v + 0x109220U, 0U);
            w8(v + 0x109226U, r8(v + 0x109226U) | 1U);
        } else {
            w32(v + 0x10921CU, 0U);
            w32(v + 0x109220U, 0U);
        }
        w8(v + 0x109225U, r8(a0_2 + 4U));
        d0 = r16(a0_2 + 6U);
        a0_2 = a0_2 + 6U;
    }
}

// P1 0x085EC8..0x085EFF, routine
void CampaignActor::f_085EC8() {
    u32 a0 = 0x10921AU;
    auto d7 = u16(0xFFU);
    while (ok) {
        if (r16(a0) == 0xFFFFU) {
            w16(a0, 0U);
            w32(a0 + 2U, 0U);
            w8(a0 + 0xCU, 0U);
            w8(a0 + 0xBU, 2U);
        }
        if (u16(d7 - 1U) == 0xFFFFU) break;
        a0 = a0 + 0x10U;
        d7 = u16(d7 - 1U);
    }
}

// P1 0x085F4E..0x085FEB, routine
u16 CampaignActor::f_085F4E(u16 d0, u16 d1, u16 d2, u8 d3) {
    const auto v = u16((s16(d0) <= 0x1F ? (s16(d0) >= -0x1F ? d0 : 0xE1U) : 0x1FU) << 8);
    const auto v_2 = u16((s16(d1) <= 0x1F ? (s16(d1) >= -0x1F ? d1 : 0xE1U) : 0x1FU) << 8);
    const auto v_3 = u16((s16(d2) <= 0x1F ? (s16(d2) >= -0x1F ? d2 : 0xE1U) : 0x1FU) << 8);
    w16(0x10C220U, v);
    w16(0x10C222U, v_2);
    w16(0x10C224U, v_3);
    w8(0x10C22DU, d3);
    if (d3 < 2U) {
        w8(0x10C22DU, 1U);
        return u16(d3);
    }
    const auto v_4 = r16(0x10C21CU);
    const auto v_5 = r16(0x10C21EU);
    w16(0x10C226U, divs(u32(s16(v - r16(0x10C21AU))), d3));
    w16(0x10C228U, divs(u32(s16(v_2 - v_4)), d3));
    w16(0x10C22AU, divs(u32(s16(v_3 - v_5)), d3));
    return u16(d3);
}

// P1 0x086FD4..0x086FFD, routine
void CampaignActor::f_086FD4(u8 d0) {
    const auto v = u16(d0 & 1U);
    const auto v_2 = u16(v + v);
    w16(s16(v_2) + 0x10C268U, 0U);
    w16(s16(v_2) + 0x10C25EU, 0U);
    const u32 v_3 = v_2 & 7U;
    const auto v_4 = u32(r8(0x10C25CU));
    w8(0x10C25CU, v_4 & ~shl(1U, v_3));
    if ((shr(v_4, v_3) & 1U) != 0U) return;
    w16(s16(v_2) + 0x10C262U, 0U);
}

// P1 0x086FFE..0x08700D, routine
void CampaignActor::f_086FFE(u8 d0) {
    const auto v = u16(d0 & 1U);
    const u32 v_2 = s16(v + v) + 0x10C268U;
    w16(v_2, r16(v_2) + 1U);
}

// P1 0x08700E..0x08708D, routine
void CampaignActor::f_08700E() {
    const auto v = u8(r16(0x10C31EU) + 1U);
    if (v >= r8(0x10C25DU)) w8(0x10C25DU, v);
    const auto d0 = r32(0x10C268U);
    const auto v_2 = u16(d0 + r16(0x10C260U));
    const u32 d0_2 = v_2 <= 0x3E8U ? (d0 & 0xFFFF0000U) | v_2 : (d0 & 0xFFFF0000U) | 0x3E8U;
    w16(0x10C260U, d0_2);
    const auto v_3 = u16(0U);
    const auto d0_3 = u16((d0_2 >> 16) + r16(0x10C25EU));
    w16(0x10C25EU, d0_3 <= 0x3E8U ? d0_3 : 0x3E8U);
    w32(0x10C268U, 0U);
    const auto v_4 = u16(r16(0x105BDAU) + r16(0x10C262U));
    w16(0x10C262U, v_4 <= 0x3E8U ? v_4 : 0x3E8U);
    const auto v_5 = u16(r16(0x105BDEU) + r16(0x10C264U));
    w16(0x10C264U, v_5 <= 0x3E8U ? v_5 : 0x3E8U);
}

// P1 0x08708E..0x0870A1, routine
auto CampaignActor::f_08708E(u8 d0) -> R08708E {
    const auto v = u16(d0 & 1U);
    const auto v_2 = u16(v + v);
    return {r16(s16(v_2) + 0x10C25EU), r16(s16(v_2) + 0x10C262U)};
}

// P1 0x0870F8..0x087125, state
void CampaignActor::f_0870F8() {
    f_08E598();
    f_085EC8();
    f_085E56(0x79054U);
    f_085F4E(u16(0xFFE1U), u16(0xFFE1U), u16(0xFFE1U), u8(0U));
    set(0x87126U);
}

// P1 0x087126..0x0871E3, state
void CampaignActor::f_087126() {
    const u16 d0 = f_078B4A(u16(0x7086U), u16(0x66F0U), u16(1U), u16(1U), 0U).d0;
    const u16 d0_2 = f_078B4A(d0, u16(0x66F1U), u16(0x1EU), u16(1U), 0U).d0;
    f_078B4A(d0_2, u16(0x66F2U), u16(1U), u16(1U), 0U);
    f_078B4A(u16(0x7087U), u16(0x66F3U), u16(1U), u16(0xEU), 0U);
    f_078B4A(u16(0x7467U), u16(0x66F4U), u16(1U), u16(0xEU), 0U);
    const u16 d0_3 = f_078B4A(u16(0x7095U), u16(0x66F5U), u16(1U), u16(1U), 0U).d0;
    const u16 d0_4 = f_078B4A(d0_3, u16(0x66F6U), u16(0x1EU), u16(1U), 0U).d0;
    f_078B4A(d0_4, u16(0x66F7U), u16(1U), u16(1U), 0U);
    u32 a0 = 0x870D2U;
    while (ok) {
        if (r16(a0) == 0U) break;
        f_078B98(r16(a0), r16(a0 + 2U), u16(r8(a0 + 4U)), u16(r8(a0 + 5U)));
        a0 = a0 + 6U;
    }
    f_085F4E(u16(0U), u16(0U), u16(0U), u8(0xFU));
    word(0x6CU, 0x78U);
    set(0x871E4U);
    f_0871E4();
}

// P1 0x0871E4..0x0871F3, state
void CampaignActor::f_0871E4() {
    const auto v = u32(word(0x6CU));
    word(0x6CU, v - 1U);
    if (u16(v) >= 1U) return;
    set(0x871F4U);
    f_0871F4();
}

// P1 0x0871F4..0x08720D, state
void CampaignActor::f_0871F4() {
    f_085F4E(u16(0xFFE1U), u16(0xFFE1U), u16(0xFFE1U), u8(0xFU));
    word(0x6CU, 0x14U);
    set(0x8720EU);
    f_08720E();
}

// P1 0x08720E..0x08723B, state
void CampaignActor::f_08720E() {
    const auto v = u32(word(0x6CU));
    word(0x6CU, v - 1U);
    if (u16(v) >= 1U) return;
    w8(lng(0xCU) + 0x5EU, 0xFFU);
    f_08E598();
    f_085F4E(u16(0U), u16(0U), u16(0U), u8(0U));
    leave();
}

// P1 0x08734E..0x08739F, routine
auto CampaignActor::f_08734E(u32 d0, u32 d1, u32 a0) -> R08734E {
    const auto v = r16(a0 + 0x50U);
    u32 a4 = a0;
    u32 d5 = 0xFFFFFFFFU;
    u32 d6 = 0xFFFFFFFFU;
    u32 a1 = 0U;
    while (ok) {
        if (a0 + s16(v) <= a4) break;
        const u32 d2 = d1 - r32(a4 + 4U);
        u32 d5_2{};
        u32 d6_2{};
        u32 a1_2{};
        if (d2 >= u32(r8(a4 + 8U)) << 16) {
            d5_2 = d5;
            d6_2 = d6;
            a1_2 = a1;
        } else {
            const u32 d2_2 = 0U - (d2 >> 3) + r32(a4);
            const u32 d3 = d0 - d2_2;
            const u32 d3_2 = s32(d3) >= 0 ? d3 : 0U - d3;
            if (d5 <= d3_2) {
                d5_2 = d5;
                d6_2 = d6;
                a1_2 = a1;
            } else {
                d5_2 = d3_2;
                d6_2 = d2_2;
                a1_2 = a4;
            }
        }
        a4 = a4 + 0xAU;
        d5 = d5_2;
        d6 = d6_2;
        a1 = a1_2;
    }
    return {d5, d6, a1};
}

// P1 0x0873A0..0x0873C7, routine
u32 CampaignActor::f_0873A0(u8 d0, u32 a0) {
    const auto v = r16(a0 + 0x50U);
    u32 a1 = a0;
    while (ok) {
        if (a0 + s16(v) <= a1) break;
        if (d0 == r8(a1 + 9U)) return a1;
        a1 = a1 + 0xAU;
    }
    return 0U;
}

// P1 0x0873C8..0x0873D9, routine
void CampaignActor::f_0873C8() {
    w16(0x10C2BCU, 0U);
    w16(0x10C30EU, 0U);
}

// P1 0x0873DA..0x0873F1, routine
void CampaignActor::f_0873DA() {
    w16(((r8(0x10000FU) & 1U) == 0U ? 0x10C2BEU : 0x10C26CU) + 0x50U, 0U);
}

// P1 0x0873F2..0x08747D, routine
auto CampaignActor::f_0873F2() -> R0873F2 {
    const auto d0 = lng(0x28U);
    const auto d1 = lng(0x2CU);
    const auto a0 = lng(0x38U);
    const auto zero = a0 == 0U;
    const u32 d0_2 = (zero ? d0 : d0 + peek32(a0 + 0x14U)) - r32(0x10E77EU);
    const u32 d1_2 = (zero ? d1 : d1 + peek32(a0 + 0x18U)) - r32(0x10E782U);
    const auto got = f_08734E(d0_2, d1_2, (r8(0x10000FU) & 1U) == 0U ? 0x10C26CU : 0x10C2BEU);
    const u32 d5 = got.d5;
    const u32 d6 = got.d6;
    const u32 a1 = got.a1;
    if (s32(d5) < 0) return {u16(0xFFFFU), u8(d1_2)};
    const auto d7 = lng(0x30U);
    const auto a0_2 = lng(0x38U);
    if (s32((d0_2 - d6) ^ ((a0_2 == 0U ? d7 : d7 + r32(a0_2 + 0x14U) - r32(a0_2 + 0x1CU)) - r32(0x10E77EU) + r32(0x10E786U) + d0_2 - d6)) >= 0) {
        return {u16(0xFFFFU), u8(d1_2)};
    }
    const u32 d1_3 = d1_2 - r32(a1 + 4U);
    return {u16(r8(a1 + 9U)), u8((s8(((d1_3 + d1_3) >> 16) - r8(a1 + 8U)) < 0 ? 0xFFU : 0U) + 2U)};
}

// P1 0x0874D8..0x08755D, routine
u16 CampaignActor::f_0874D8(u8 d0) {
    f_003094();
    const u32 a1 = f_0873A0(d0, (r8(0x10000FU) & 1U) == 0U ? 0x10C26CU : 0x10C2BEU);
    if (a1 == 0U) {
        stand();
        return u16(0x8000U);
    }
    const auto got = f_002F5A(lng(0x28U), lng(0x2CU), 0U, lng(0x34U), lng(0x38U), 0x10E76AU);
    const u32 d0_2 = got.d0;
    const u32 d1 = got.d1;
    const u32 d3 = got.d3;
    const auto d2 = r32(a1);
    const auto v = r32(a1 + 4U);
    lng(0x28U, d0_2);
    lng(0x2CU, d1);
    lng(0x30U, d2 - d0_2 - (s32(d1 + d3 - v) >> 3));
    lng(0x34U, d3);
    lng(0x38U, 0x10E76AU);
    collide_surface();
    const u32 d1_2 = u32(r8(a1 + 8U)) << 16;
    const u32 d0_3 = d1_2 + r32(a1 + 4U) + r32(0x10E782U) - lng(0x40U);
    return u16((s32(d0_3) <= s32(d1_2) ? d0_3 : 0xFFFFFFFFU) >> 16);
}

// P1 0x08755E..0x087587, routine
void CampaignActor::f_08755E(u16 d0, u16 d1, u16 d2) {
    const auto a0 = u32(spawn(0x87588U, 0x1DU).a0);
    w16(a0 + 0x6CU, d2);
    f_002EAA(d0, d1, a0 + 0x28U, a + 0x28U);
}

// P1 0x087588..0x087591, state
void CampaignActor::f_087588() {
    byte(0x6FU) = 0xFFU;
    f_087598();
}

// P1 0x087592..0x087597, state
void CampaignActor::f_087592() {
    byte(0x6FU) = 0U;
    f_087598();
}

// P1 0x087598..0x0875B1, routine
void CampaignActor::f_087598() {
    f_090670();
    const auto v = u8(r8(0x10C310U) + 1U);
    w8(0x10C310U, v);
    byte(0x6EU) = v;
    set(0x875B2U);
    f_0875B2();
}

// P1 0x0875B2..0x08761B, state
void CampaignActor::f_0875B2() {
    refresh();
    if (byte(0x6FU) != 0U) {
        if (!f_0022C2().carry) {
            leave();
            return;
        }
        if ((r8(lng(0xCU) + 0x14U) & 0x80U) != 0U) {
            leave();
            return;
        }
    } else if (u16(word(0x3CU) + 0x30U) >= 0x1A0U) {
        leave();
        return;
    }
    const u32 a0 = (r8(0x10000FU) & 1U) == 0U ? 0x10C2BEU : 0x10C26CU;
    const auto v = u8(word(0x6CU));
    const auto v_2 = byte(0x6EU);
    const auto v_3 = u32(r16(a0 + 0x50U));
    if (u16(v_3) >= 0x50U) return;
    const u32 a1 = a0 + s16(v_3);
    w16(a0 + 0x50U, v_3 + 0xAU);
    const auto d0 = lng(0x28U);
    const auto d1 = lng(0x2CU);
    const auto a4 = lng(0x38U);
    const auto zero = a4 == 0U;
    const u32 v_4 = peek32(a4 + 0x18U);
    const auto v_5 = r32(0x10E782U);
    w32(a1, (zero ? d0 : d0 + r32(a4 + 0x14U)) - r32(0x10E77EU));
    w32(a1 + 4U, (zero ? d1 : d1 + v_4) - v_5);
    w8(a1 + 8U, v);
    w8(a1 + 9U, v_2);
}

// P1 0x08794C..0x08795D, animation callback
void CampaignActor::f_08794C(u32 a0) {
    const auto d0 = u16(byte(0x72U));
    const auto v = u16(d0 + d0);
    lng(0x6EU, r32(a0 + s16(v + v)));
}

// P1 0x08795E..0x08796F, animation callback
void CampaignActor::f_08795E(u32 a0) {
    const auto d0 = u16(byte(0x73U));
    const auto v = u16(d0 + d0);
    lng(0x6EU, r32(a0 + s16(v + v)));
}

// P1 0x087970..0x087A71, routine
bool CampaignActor::f_087970() {
    const auto d0 = u16(byte(0x72U));
    const auto v = u16(d0 + d0);
    lng(0x50U, r32((bit(0x13U, 6U) ? (byte(0x75U) >= 1U ? 0x878C4U : 0x87880U) : 0x87908U) + s16(v + v)));
    byte(0x76U) = u8(lng(0x30U) != 0U ? 0xFFU : 0U);
    const auto v_2 = u16(sword(0x82U) >> 5);
    const auto v_3 = u16(v_2 - 1U);
    byte(0x72U) = u8(u16((s16(v_2) < 0 ? ~(~v_2 & 0xE0U) : (v_2 < 1U ? u32(v_3) : u32(u8(v_3))) + 1U) + 0x100U) >> 5);
    const auto v_4 = word(0x82U);
    if (s16(v_4) >= -0x1500) {
        if (s16(v_4) >= -0x500) {
            if (s16(v_4) > 0x500) {
                if (s16(v_4) > 0x1500) {
                    byte(0x73U) = 4U;
                } else {
                    byte(0x73U) = 3U;
                }
            } else {
                byte(0x73U) = 2U;
            }
        } else {
            byte(0x73U) = 1U;
        }
    } else {
        byte(0x73U) = 0U;
    }
    const u32 v_5 = (s16(s16(v_4) >= 0 ? v_4 : v_4 + 0x1FFU) >> 1) & 0xFF00U;
    byte(0x74U) = u8((u16(v_5) == 0x1000U ? 0xFFU : 0U) | (u16(v_5) == 0x500U ? 0xFFU : 0U) | (u16(v_5) == 0U ? 0xFFU : 0U) | (u16(v_5) == 0xFB00U ? 0xFFU : 0U) | (u16(v_5) == 0xF000U ? 0xFFU : 0U));
    return tick();
}

// P1 0x087A72..0x087AAD, routine
void CampaignActor::f_087A72() {
    const auto a0 = lng(0x88U);
    if (bit(0x13U, 6U)) {
        word(0x82U, u16(vehicle_terrain(a0, true, true)));
        return;
    }
    lng(0x30U, lng(0x60U));
    lng(0x34U, lng(0x34U) + (s32(0xFFDC7200U - lng(0x34U)) >> 6));
    word(0x82U, u16(vehicle_terrain(a0, false, true)));
}

// P1 0x087AAE..0x087AE9, routine
void CampaignActor::f_087AAE() {
    const auto a0 = lng(0x88U);
    if (bit(0x13U, 6U)) {
        word(0x82U, u16(vehicle_terrain(a0, true, false)));
        return;
    }
    lng(0x30U, lng(0x60U));
    lng(0x34U, lng(0x34U) + (s32(0xFFDC7200U - lng(0x34U)) >> 6));
    word(0x82U, u16(vehicle_terrain(a0, false, false)));
}

// P1 0x087AEA..0x087B9B, routine
bool CampaignActor::f_087AEA() {
    if (word(0x86U) != 0U) return false;
    if (!f_0D4256(u8(word(0x7EU))).carry) return false;
    word(0x86U, 0x18U);
    const auto a0 = u32(spawn(0x8A21AU, 0xEU).a0);
    place(a0, 0U, 0U);
    const auto a4 = lng(0x6EU);
    const auto v = r8(a4 + 5U);
    w16(a0 + 0x30U, s8(r8(a4 + 4U)));
    w16(a0 + 0x34U, s8(v));
    w16(a0 + 0x1EU, word(0x1EU));
    u32 a0_3{};
    if (byte(0x7AU) != 4U) {
        const auto a0_2 = u32(spawn(0x897A2U, 0xEU).a0);
        a0_3 = a0_2;
    } else {
        const auto a0_4 = u32(spawn(0x8994CU, 0xEU).a0);
        a0_3 = a0_4;
    }
    w8(a0_3 + 0x5BU, byte(0x5BU));
    w16(a0_3 + 0x6CU, word(0x82U));
    const auto a4_2 = lng(0x6EU);
    sweep_child(a0_3, 0xFFU, u16(s8(r8(a4_2 + 4U))), u16(s8(r8(a4_2 + 5U))));
    return true;
}

// P1 0x087B9C..0x087BC5, routine
void CampaignActor::f_087B9C() {
    if (word(0x86U) != 0U) return;
    word(0x86U, 6U);
    const auto a4 = lng(0x6EU);
    f_0923D8(u8(word(0x7EU)), u16(s8(r8(a4 + 2U))), u16(s8(r8(a4 + 3U))));
}

// P1 0x087BE8..0x087C6D, state
void CampaignActor::f_087BE8() {
    palette(0x3D3U, 1U);
    palette(0x39DU, 1U);
    palette(0x203U, 1U);
    word(0x64U, 0x8810U);
    word(0x1EU, 0x8810U);
    word(0x82U, 0U);
    if (word(0x6CU) == 0U) snap_to_floor();
    lng(0x88U, f_09A322());
    word(0x4EU, 0x30U);
    byte(0x7AU) = 3U;
    byte(0x79U) = 0xAU;
    w32(u32(spawn(0x738F8U, 0xEU).a0) + 0x6CU, a + 0x84U);
    set(0x87C6EU);
}

// P1 0x087C6E..0x087CA3, state
void CampaignActor::f_087C6E() {
    byte(0x12U) = byte(0x19U);
    lng(0x8CU, 0U);
    anim(0x2E05C2U, 0x100U);
    lng(0x60U, 0U);
    f_06BBBA(u16(0U), u16(0x20U));
    set(0x87CA4U);
    f_087CA4();
}

// P1 0x087CA4..0x087D33, state
void CampaignActor::f_087CA4() {
    if (word(0x4EU) == 0U) {
        f_0887BE();
        return;
    }
    byte(0x58U) = 0U;
    word(0x7CU, 8U);
    f_087AAE();
    f_087970();
    if (offscreen(r16(0x10C31EU) != 5U ? 0x87BD0U : 0x87BD8U)) {
        leave();
        return;
    }
    const auto got = boarding_player(0x87BE0U);
    const auto d0 = u16(u16(got));
    const auto carry = got >= 0;
    if (carry) {
        word(0x7EU, d0);
        const auto got_2 = f_0D4070(u8(d0), u16(0U), u16(0U));
        const u16 d0_2 = got_2.d0;
        const auto carry_2 = got_2.carry;
        if (carry_2) {
            word(0x80U, d0_2);
            f_0D414A(u8(word(0x7EU)), u8(1U), byte(0x79U), byte(0x7AU), u16(0x30U));
            set(0x87D34U);
        }
    }
    const auto a0 = lng(0x6EU);
    byte(0x84U) = r8(a0);
    byte(0x85U) = r8(a0 + 1U);
}

// P1 0x087D34..0x087D53, state
void CampaignActor::f_087D34() {
    word(0x86U, 0U);
    byte(0x5EU) = u8(!spawn(0x8A374U, 0U).made ? 0xFFU : 0U);
    set(0x87D54U);
    f_087D54();
}

// P1 0x087D54..0x087D91, state
void CampaignActor::f_087D54() {
    byte(0x7CU) = 0xFU;
    if (byte(0x5EU) != 0U) {
        anim(0x2E06A0U, 0x100U);
        set(0x87D92U);
        f_087D92();
        return;
    }
    byte(0x7CU) = 5U;
    lng(0x60U, 0U);
    f_087A72();
    f_087970();
    f_08889E();
}

// P1 0x087D92..0x087DB5, state
void CampaignActor::f_087D92() {
    byte(0x7CU) = 0xFU;
    lng(0x60U, 0U);
    f_087A72();
    if (!f_087970()) {
        f_08889E();
        return;
    }
    set(0x88394U);
    f_08889E();
}

// P1 0x087DB6..0x087DDD, state
void CampaignActor::f_087DB6() {
    lng(0x8CU, 0U);
    if (byte(0x75U) >= 7U) {
        f_088320();
        return;
    }
    anim(0x2E2BB2U, 0x100U);
    set(0x87DDEU);
    f_087DDE();
}

// P1 0x087DDE..0x087E3F, state
void CampaignActor::f_087DDE() {
    if (!bit(0x13U, 6U)) {
        f_088472();
        return;
    }
    const u32 a0 = f_09F192(u8(word(0x7EU)));
    const auto v = u8(r16(a0));
    if ((v & 8U) != 0U) {
        f_087E40();
        return;
    }
    if ((v & 4U) != 0U) {
        f_087E90();
        return;
    }
    if ((v & 0x80U) != 0U) {
        f_088A38();
        return;
    }
    if ((v & 0x20U) != 0U) {
        f_088456();
        return;
    }
    if ((v & 2U) != 0U) {
        f_088254();
        return;
    }
    if ((v & 0x40U) != 0U) {
        if (f_087AEA()) {
            f_088170();
            return;
        }
    }
    lng(0x60U, 0U);
    f_087A72();
    f_087970();
    f_08889E();
}

// P1 0x087E40..0x087E67, routine
void CampaignActor::f_087E40() {
    byte(0x91U) = 5U;
    lng(0x60U, 0x2A000U);
    anim(byte(0x75U) < 7U ? 0x2E354AU : 0x2E4F5CU, 0x100U);
    byte(0x78U) = byte(0x74U);
    set(0x87EF6U);
    f_087EF6();
}

// P1 0x087E6E..0x087E8F, routine
void CampaignActor::f_087E6E() {
    lng(0x60U, 0x2A000U);
    anim(byte(0x75U) < 7U ? 0x2E3BCAU : 0x2E55DCU, 0x100U);
    byte(0x78U) = byte(0x74U);
    set(0x87EF6U);
    f_087EF6();
}

// P1 0x087E90..0x087EB7, routine
void CampaignActor::f_087E90() {
    byte(0x91U) = 5U;
    lng(0x60U, 0xFFFD6000U);
    anim(byte(0x75U) < 7U ? 0x2E4178U : 0x2E5B8AU, 0x100U);
    byte(0x78U) = byte(0x74U);
    set(0x87EF6U);
    f_087EF6();
}

// P1 0x087EBE..0x087EF5, routine
void CampaignActor::f_087EBE() {
    lng(0x60U, 0xFFFD6000U);
    anim(byte(0x75U) < 7U ? 0x2E47F8U : 0x2E620AU, 0x100U);
    byte(0x78U) = byte(0x74U);
    set(0x87EF6U);
    f_087EF6();
}

// P1 0x087EF6..0x0880AF, state
void CampaignActor::f_087EF6() {
    const u32 a0 = f_09F192(u8(word(0x7EU)));
    const auto v = u8(r16(a0));
    if ((v & 1U) == 0U) {
        byte(0x14U) &= 0xDFU;
    } else {
        byte(0x14U) |= 0x20U;
    }
    if ((v & 2U) == 0U) {
        byte(0x14U) &= 0xEFU;
    } else {
        byte(0x14U) |= 0x10U;
    }
    if ((v & 8U) == 0U) {
        if ((v & 4U) == 0U) {
            const auto v_2 = u32(byte(0x74U));
            byte(0x78U) = u8(v_2);
            if (u8(v_2) == 0U) {
                f_087DB6();
                return;
            }
            byte(0x7BU) = u8(s32(lng(0x60U)) < 0 ? 0xFFU : 0U);
            anim(byte(0x75U) >= 7U ? (s8(byte(0x7BU)) >= 0 ? 0x2E71E2U : 0x2E761CU) : (s8(byte(0x7BU)) >= 0 ? 0x2E696EU : 0x2E6DA8U), 0x100U);
            lng(0x60U, 0U);
            set(0x880B0U);
            f_0880B0();
            return;
        }
        if (s32(lng(0x60U)) >= 0) {
            byte(0x91U) = 3U;
            f_087EBE();
            return;
        }
    } else if (s32(lng(0x60U)) <= 0) {
        byte(0x91U) = 3U;
        f_087E6E();
        return;
    }
    if (byte(0x75U) >= 5U) {
        if ((v & 2U) == 0U) {
            f_088394();
            return;
        }
        if ((v & 0x80U) != 0U) {
            f_088A38();
            return;
        }
        if ((v & 0x20U) != 0U) {
            f_0889B4();
            return;
        }
        if ((v & 0x40U) != 0U) f_087B9C();
    } else {
        if ((v & 0x80U) != 0U) {
            f_088A38();
            return;
        }
        if ((v & 2U) != 0U) {
            f_088254();
            return;
        }
        if ((v & 0x20U) != 0U) {
            f_088456();
            return;
        }
        if ((v & 0x40U) != 0U) {
            if (f_087AEA()) {
                f_088170();
                return;
            }
        }
    }
    f_087A72();
    const auto v_3 = byte(0x74U);
    const auto v_4 = byte(0x78U);
    byte(0x78U) = v_3;
    if (s8(v_4 ^ v_3) < 0) {
        anim(s32(lng(0x60U)) < 0 ? (byte(0x75U) < 7U ? 0x2E47F8U : 0x2E620AU) : (byte(0x75U) < 7U ? 0x2E3BCAU : 0x2E55DCU), 0x100U);
    }
    f_087970();
    if (!bit(0x13U, 6U)) set(0x88472U);
    const auto d0 = u32(byte(0x91U));
    if (u8(d0) == 0U) {
        f_08889E();
        return;
    }
    const auto v_5 = u8(d0 << 4);
    const auto v_6 = u32(byte(0x90U));
    byte(0x90U) = u8(v_6 - v_5);
    if (u8(v_6) >= v_5) {
        f_08889E();
        return;
    }
    byte(0x91U) = u8(byte(0x91U) - 1U);
    spawn(0x8A6D2U, 0x2CU);
    f_08889E();
}

// P1 0x0880B0..0x08816F, state
void CampaignActor::f_0880B0() {
    if (!bit(0x13U, 6U)) {
        f_088472();
        return;
    }
    const u32 a0 = f_09F192(u8(word(0x7EU)));
    const auto v = u8(r16(a0));
    if ((v & 8U) != 0U) {
        if (s8(byte(0x7BU)) >= 0) {
            f_087E40();
            return;
        }
        f_087EBE();
        return;
    }
    if ((v & 4U) != 0U) {
        if (s8(byte(0x7BU)) >= 0) {
            f_087E6E();
            return;
        }
        f_087E90();
        return;
    }
    if (byte(0x75U) >= 5U) {
        if ((v & 2U) == 0U) {
            f_088394();
            return;
        }
        if ((v & 0x80U) != 0U) {
            f_088A38();
            return;
        }
        if ((v & 0x20U) != 0U) {
            f_0889B4();
            return;
        }
        if ((v & 0x40U) != 0U) f_087B9C();
    } else {
        if ((v & 0x80U) != 0U) {
            f_088A38();
            return;
        }
        if ((v & 2U) != 0U) {
            f_088254();
            return;
        }
        if ((v & 0x20U) != 0U) {
            f_088456();
            return;
        }
        if ((v & 0x40U) != 0U) {
            if (f_087AEA()) {
                f_088170();
                return;
            }
        }
    }
    const auto v_2 = byte(0x74U);
    const auto v_3 = byte(0x78U);
    byte(0x78U) = v_2;
    if (s8(v_3 ^ v_2) < 0) {
        f_087DB6();
        return;
    }
    f_087A72();
    if (!f_087970()) {
        f_08889E();
        return;
    }
    set(0x87DB6U);
    f_08889E();
}

// P1 0x088170..0x088197, routine
void CampaignActor::f_088170() {
    byte(0x75U) = 0U;
    byte(0x78U) = byte(0x74U);
    byte(0x77U) = 0xFFU;
    anim(0x2E8A32U, 0x100U);
    set(0x88198U);
    f_088198();
}

// P1 0x088198..0x088253, state
void CampaignActor::f_088198() {
    if (!bit(0x13U, 6U)) {
        f_088472();
        return;
    }
    const u32 a0 = f_09F192(u8(word(0x7EU)));
    const auto v = u8(r16(a0));
    if (byte(0x77U) == 0U) {
        if ((v & 2U) != 0U) {
            f_088254();
            return;
        }
        if ((v & 8U) != 0U) {
            f_087E6E();
            return;
        }
        if ((v & 4U) != 0U) {
            f_087EBE();
            return;
        }
        lng(0x60U, 0U);
    } else {
        if ((v & 8U) == 0U) {
            if ((v & 4U) == 0U) {
                lng(0x60U, 0U);
            } else {
                lng(0x60U, 0xFFFD6000U);
            }
        } else {
            lng(0x60U, 0x2A000U);
        }
    }
    if ((v & 0x80U) != 0U) {
        f_088A38();
        return;
    }
    if ((v & 0x20U) != 0U) {
        f_088456();
        return;
    }
    if ((v & 0x40U) != 0U) {
        if (f_087AEA()) {
            f_088170();
            return;
        }
    }
    f_087A72();
    const auto carry = f_087970();
    if (!carry && (byte(0x78U) == 0U || byte(0x74U) != 0U)) {
        f_08889E();
        return;
    }
    set(0x87DB6U);
    f_08889E();
}

// P1 0x088254..0x088279, routine
void CampaignActor::f_088254() {
    sound(0x108FU);
    byte(0x78U) = byte(0x74U);
    anim(0x2E1DCAU, 0x100U);
    set(0x8827AU);
    f_08827A();
}

// P1 0x08827A..0x08831F, state
void CampaignActor::f_08827A() {
    const auto v = u32(byte(0x74U));
    if (u8(v) != byte(0x78U)) {
        byte(0x78U) = u8(v);
        anim(0x2E1DCAU, 0x100U);
    }
    if (!bit(0x13U, 6U)) {
        f_088472();
        return;
    }
    const u32 a0 = f_09F192(u8(word(0x7EU)));
    const auto v_2 = u8(r16(a0));
    if ((v_2 & 8U) == 0U) {
        if ((v_2 & 4U) == 0U) {
            lng(0x60U, 0U);
        } else {
            lng(0x60U, 0xFFFD6000U);
        }
    } else {
        lng(0x60U, 0x2A000U);
    }
    if ((v_2 & 0x80U) != 0U) {
        f_088A38();
        return;
    }
    if ((v_2 & 0x20U) != 0U) {
        f_0889B4();
        return;
    }
    if ((v_2 & 2U) == 0U) {
        f_088394();
        return;
    }
    if ((v_2 & 0x40U) != 0U) f_087B9C();
    f_087A72();
    if (!f_087970()) {
        f_08889E();
        return;
    }
    word(0x86U, 0U);
    set(0x88320U);
    f_08889E();
}

// P1 0x088320..0x088335, state
void CampaignActor::f_088320() {
    anim(0x2E307EU, 0x100U);
    set(0x88336U);
    f_088336();
}

// P1 0x088336..0x088393, state
void CampaignActor::f_088336() {
    if (!bit(0x13U, 6U)) {
        f_088472();
        return;
    }
    const u32 a0 = f_09F192(u8(word(0x7EU)));
    const auto v = u8(r16(a0));
    if ((v & 8U) != 0U) {
        f_087E40();
        return;
    }
    if ((v & 4U) != 0U) {
        f_087E90();
        return;
    }
    if ((v & 2U) == 0U) {
        f_088394();
        return;
    }
    if ((v & 0x80U) != 0U) {
        f_088A38();
        return;
    }
    if ((v & 0x20U) != 0U) {
        f_0889B4();
        return;
    }
    if ((v & 0x40U) != 0U) f_087B9C();
    lng(0x60U, 0U);
    f_087A72();
    f_087970();
    f_08889E();
}

// P1 0x088394..0x0883B9, state
void CampaignActor::f_088394() {
    sound(0x1092U);
    byte(0x78U) = byte(0x74U);
    anim(0x2E1108U, 0x100U);
    set(0x883BAU);
    f_0883BA();
}

// P1 0x0883BA..0x088455, state
void CampaignActor::f_0883BA() {
    if (!bit(0x13U, 6U)) {
        f_088472();
        return;
    }
    const auto v = u32(byte(0x74U));
    if (u8(v) != byte(0x78U)) {
        byte(0x78U) = u8(v);
        anim(0x2E1108U, 0x100U);
    }
    const u32 a0 = f_09F192(u8(word(0x7EU)));
    const auto v_2 = u8(r16(a0));
    if ((v_2 & 8U) == 0U) {
        if ((v_2 & 4U) == 0U) {
            lng(0x60U, 0U);
        } else {
            lng(0x60U, 0xFFFD6000U);
        }
    } else {
        lng(0x60U, 0x2A000U);
    }
    if ((v_2 & 0x80U) != 0U) {
        f_088A38();
        return;
    }
    if ((v_2 & 0x20U) != 0U) {
        f_088456();
        return;
    }
    if ((v_2 & 2U) != 0U) {
        f_088254();
        return;
    }
    if ((v_2 & 0x40U) != 0U) {
        f_088170();
        return;
    }
    f_087A72();
    if (!f_087970()) {
        f_08889E();
        return;
    }
    set(0x87DB6U);
    f_08889E();
}

// P1 0x088456..0x088471, routine
void CampaignActor::f_088456() {
    sound(0x1090U);
    lng(0x34U, 0U);
    anim(0x2E7A5EU, 0x100U);
    set(0x88496U);
    f_088496();
}

// P1 0x088472..0x088495, state
void CampaignActor::f_088472() {
    anim(byte(0x75U) == 0U ? 0x2E2BB2U : 0x2E1108U, 0x100U);
    set(0x88496U);
    f_088496();
}

// P1 0x088496..0x08854D, state
void CampaignActor::f_088496() {
    const auto d0 = u16(byte(0x73U));
    f_09ABAE(r16(s16(d0 + d0) + 0x87BC6U), lng(0x88U));
    lng(0x34U, lng(0x34U) + (s32(0xFFDC7200U - lng(0x34U)) >> 6));
    const u32 a0 = f_09F192(u8(word(0x7EU)));
    const auto v = u8(r16(a0));
    const auto zero = (v & 8U) == 0U;
    const auto zero_2 = (v & 4U) == 0U;
    lng(0x30U, lng(0x30U) + sar(s32((zero ? (zero_2 ? 0U : 0xFFFD4000U) : 0x2C000U) - lng(0x30U)), (zero ? (zero_2 ? 6U : 3U) : 3U) & 0x3FU));
    if ((v & 0x40U) != 0U) f_087AEA();
    word(0x82U, u16(vehicle_terrain(lng(0x88U), false, true)));
    if (f_087970()) anim(0x2E2BB2U, 0x100U);
    if (!bit(0x13U, 6U) || s32(lng(0x34U)) >= 0) {
        f_08889E();
        return;
    }
    set(0x8854EU);
    f_08889E();
}

// P1 0x08854E..0x088575, state
void CampaignActor::f_08854E() {
    sound(0x1091U);
    anim(0x2E7F86U, 0x100U);
    lng(0x60U, 0U);
    set(0x88576U);
    f_088576();
}

// P1 0x088576..0x0885ED, state
void CampaignActor::f_088576() {
    if (!bit(0x13U, 6U)) {
        f_088472();
        return;
    }
    const u32 a0 = f_09F192(u8(word(0x7EU)));
    const auto v = u8(r16(a0));
    if ((v & 8U) == 0U) {
        if ((v & 4U) == 0U) {
            lng(0x60U, 1U);
        } else {
            lng(0x60U, 0xFFFD6000U);
        }
    } else {
        lng(0x60U, 0x2A000U);
    }
    if ((v & 0x20U) != 0U) {
        f_088456();
        return;
    }
    if ((v & 2U) != 0U) {
        f_088254();
        return;
    }
    if ((v & 0x40U) != 0U) f_087AEA();
    f_087A72();
    if (!f_087970()) {
        f_08889E();
        return;
    }
    set(0x87DB6U);
    f_08889E();
}

// P1 0x0885EE..0x088649, state
void CampaignActor::f_0885EE() {
    if (word(0x4EU) == 0U) {
        f_0887BE();
        return;
    }
    byte(0x58U) = 0U;
    if (!bit(0x13U, 6U)) {
        u32 a1{};
        if (s8(byte(0x59U)) >= 0) {
            sound(0x108AU);
            a1 = 0x2E9F22U;
        } else {
            sound(0x1089U);
            a1 = 0x2E9EC0U;
        }
        anim(a1, 0x100U);
        lng(0x34U, lng(0x34U) + 0x3A550U);
        set(0x886C0U);
        f_0886C0();
        return;
    }
    u32 a1_2{};
    if (s8(byte(0x59U)) >= 0) {
        sound(0x108AU);
        a1_2 = 0x2EAF76U;
    } else {
        sound(0x1089U);
        a1_2 = 0x2EAB38U;
    }
    anim(a1_2, 0x100U);
    lng(0x60U, 0U);
    set(0x8864AU);
    f_08864A();
}

// P1 0x08864A..0x08867B, state
void CampaignActor::f_08864A() {
    byte(0x7CU) = u8(byte(0x7CU) | 0x3EU);
    f_087A72();
    if (!f_087970()) {
        f_08889E();
        return;
    }
    lng(0x8CU, 0U);
    set(0x87DB6U);
    if (word(0x4EU) != 0U) {
        f_08889E();
        return;
    }
    set(0x887BEU);
    f_08889E();
}

// P1 0x0886C0..0x088765, state
void CampaignActor::f_0886C0() {
    byte(0x7CU) = u8(byte(0x7CU) | 0x3EU);
    lng(0x34U, lng(0x34U) + (s32(0xFFDC7200U - lng(0x34U)) >> 6));
    const u32 a0 = f_09F192(u8(word(0x7EU)));
    const auto v = u8(r16(a0));
    const auto zero = (v & 8U) == 0U;
    const auto zero_2 = (v & 4U) == 0U;
    lng(0x30U, lng(0x30U) + sar(s32((zero ? (zero_2 ? 0U : 0xFFFD4000U) : 0x2C000U) - lng(0x30U)), (zero ? (zero_2 ? 6U : 3U) : 3U) & 0x3FU));
    word(0x82U, u16(vehicle_terrain(lng(0x88U), false, true)));
    if (!bit(0x13U, 6U)) {
        f_087970();
        f_08889E();
        return;
    }
    anim(s8(byte(0x59U)) >= 0 ? 0x2EA506U : 0x2E9F64U, 0x100U);
    lng(0x60U, 0U);
    set(0x8864AU);
    f_087970();
    f_08889E();
}

// P1 0x0887BE..0x088801, state
void CampaignActor::f_0887BE() {
    sound(0x1089U);
    sound(0x10E9U);
    anim(0x2E2BB2U, 0x100U);
    lng(0x8CU, 0x88766U);
    f_06BBD8(u16(0U), u16(0x38U));
    word(0x86U, 0x60U);
    set(0x88802U);
    f_088802();
}

// P1 0x088802..0x08889D, state
void CampaignActor::f_088802() {
    const auto a0 = lng(0x8CU);
    if (a0 != 0U) {
        byte(0x12U) = byte(0x18U);
        const auto v = u32(r16(a0));
        const auto flag = u16(v) != 0xFFFFU;
        const u32 a0_2 = a0 + 2U + s16(peek16(a0 + 2U));
        const u16 v_2 = peek16(a0_2);
        lng(0x8CU, flag ? a0 + 2U : a0_2 + 2U);
        set_palette_slot(byte(0x12U), flag ? u16(v) : v_2);
    }
    lng(0x60U, 0U);
    byte(0x7CU) = 0xFFU;
    if (sword(0x7EU) < 0) {
        f_087AAE();
    } else {
        const u32 a0_3 = f_09F192(u8(word(0x7EU)));
        if ((r16(a0_3) & 0x20U) != 0U) f_0D410C(u8(word(0x7EU)), u8(1U));
        if (!f_0D4070(u8(word(0x7EU)), u16(0U), u16(0U)).carry) byte(0x7EU) = 0xFFU;
        f_087A72();
    }
    f_087970();
    const auto v_3 = word(0x86U);
    word(0x86U, v_3 - 1U);
    if (s16(v_3 - 1U) < 0) set(0x88B2AU);
    const auto a0_4 = lng(0x6EU);
    byte(0x84U) = r8(a0_4);
    byte(0x85U) = r8(a0_4 + 1U);
}

// P1 0x08889E..0x0889B3, routine
void CampaignActor::f_08889E() {
    if (word(0x86U) != 0U) word(0x86U, word(0x86U) - 1U);
    const auto v = byte(0x14U);
    byte(0x14U) &= 0xBFU;
    if ((v & 0x40U) != 0U) {
        byte(0x14U) &= 0x7FU;
        byte(0x58U) = 0U;
    }
    const auto a0 = lng(0x8CU);
    if (a0 == 0U) {
        byte(0x12U) = byte(0x19U);
        const auto v_2 = u32(byte(0x7CU));
        if (u8(v_2) != 0U) {
            const auto v_3 = u8(v_2 - 1U);
            byte(0x7CU) = v_3;
            if ((v_3 & 1U) != 0U) byte(0x12U) = byte(0x17U);
            byte(0x14U) |= 0x40U;
        }
    } else {
        byte(0x12U) = byte(0x18U);
        const auto v_4 = u32(r16(a0));
        const auto flag = u16(v_4) != 0xFFFFU;
        const u32 a0_2 = a0 + 2U + s16(peek16(a0 + 2U));
        const u16 v_5 = peek16(a0_2);
        lng(0x8CU, flag ? a0 + 2U : a0_2 + 2U);
        set_palette_slot(byte(0x12U), flag ? u16(v_4) : v_5);
        byte(0x14U) |= 0x40U;
    }
    if ((r8(0x10F000U) & 0x80U) != 0U) byte(0x14U) |= 0x40U;
    if (f_0D4070(u8(word(0x7EU)), u16(0U), u16(0U)).carry) {
        const auto got = f_0D4320(u8(word(0x7EU)));
        const u8 d0 = got.d0;
        const u8 d1 = got.d1;
        const u8 d2 = got.d2;
        if (d0 == 1U) {
            byte(0x79U) = d1;
            byte(0x7AU) = d2;
        }
    } else {
        set(0x87C6EU);
    }
    const auto carry = f_0D4294(u8(word(0x7EU)));
    if (carry || bit(0x14U, 7U)) {
        const auto v_6 = byte(0x14U);
        byte(0x14U) |= 0x40U;
        if ((v_6 & 0x40U) == 0U) set(0x885EEU);
    }
    if (bit(0x13U, 6U) && lng(0x60U) != 0U) strike(0x88A18U);
    const auto a0_3 = lng(0x6EU);
    byte(0x84U) = r8(a0_3);
    byte(0x85U) = r8(a0_3 + 1U);
}

// P1 0x0889B4..0x0889D9, routine
void CampaignActor::f_0889B4() {
    lng(0x50U, 0U);
    anim(0x2E0ADEU, 0x100U);
    lng(0x60U, 0U);
    set(0x889DAU);
    f_0889DA();
}

// P1 0x0889DA..0x0889F7, state
void CampaignActor::f_0889DA() {
    f_087A72();
    if (!f_087970()) {
        f_08889E();
        return;
    }
    f_0D410C(u8(word(0x7EU)), u8(1U));
    f_08889E();
}

// P1 0x088A38..0x088A75, routine
void CampaignActor::f_088A38() {
    sound(0x10E9U);
    lng(0x8CU, 0x88766U);
    anim(0x2E4DA6U, 0x100U);
    f_0D410C(u8(word(0x7EU)), u8(1U));
    lng(0x60U, 0U);
    set(0x88A76U);
    f_088A76();
}

// P1 0x088A76..0x088B29, state
void CampaignActor::f_088A76() {
    u32 a0{};
    u32 v{};
    bool flag{};
    u32 a0_2{};
    u16 v_2{};
    u32 d0{};
    u16 v_3{};
    u32 a0_3{};
    a0 = lng(0x8CU);
    if (a0 != 0U) {
        byte(0x12U) = byte(0x18U);
        v = u32(r16(a0));
        flag = u16(v) != 0xFFFFU;
        a0_2 = a0 + 2U + s16(peek16(a0 + 2U));
        v_2 = peek16(a0_2);
        lng(0x8CU, flag ? a0 + 2U : a0_2 + 2U);
        set_palette_slot(byte(0x12U), flag ? u16(v) : v_2);
    }
    lng(0x60U, lng(0x60U) + (s32(0xC0000U - lng(0x60U)) >> 5));
    f_087AAE();
    word(0x84U, 0x8000U);
    f_087970();
    if (!bit(0x14U, 0U) && sword(0x3CU) <= 0x120) {
        d0 = u32(strike(0x889F8U).hit_class);
        if (u16(d0) < 6U) {
            v_3 = u16(d0 + d0);
            switch (u16(v_3 + v_3)) {
            case 0U: {
                break;
            }
            case 4U: {
                break;
            }
            case 8U: {
                goto at_088B16;
            }
            case 0xCU: {
                goto at_088B16;
            }
            case 0x10U: {
                break;
            }
            case 0x14U: {
                break;
            }
            default: fail();
            }
        }
        if (!offscreen(0x87BD0U)) goto at_088B26;
    }
at_088B16:
    strike(0x88A08U);
    set(0x88B2AU);
at_088B26:
    a0_3 = lng(0x6EU);
    byte(0x84U) = r8(a0_3);
    byte(0x85U) = r8(a0_3 + 1U);
}

// P1 0x088B2A..0x088BF1, state
void CampaignActor::f_088B2A() {
    sound(0x1034U);
    strike(0x88A28U);
    const auto d0 = u8(word(0x7EU));
    byte(0x58U) = 7U;
    f_0D410C(d0, u8(0U));
    f_0D3650(u16(1U), u8(0U));
    const u32 a0 = f_0D2F2A();
    w32(a0 + 0x30U, 0xFFF20000U);
    w32(a0 + 0x34U, 0x280000U);
    w16(a0 + 0x4EU, 0xAU);
    const u32 a0_2 = f_0D2F2A();
    w32(a0_2 + 0x30U, 0xA0000U);
    w32(a0_2 + 0x34U, 0x250000U);
    w16(a0_2 + 0x4EU, 7U);
    const u32 a0_3 = f_0D2F2A();
    w32(a0_3 + 0x30U, 0xFFF70000U);
    w32(a0_3 + 0x34U, 0x10000U);
    w16(a0_3 + 0x4EU, 7U);
    const u32 a0_4 = f_0D2F2A();
    w32(a0_4 + 0x30U, 0x70000U);
    w32(a0_4 + 0x34U, 0xFFFC0000U);
    w16(a0_4 + 0x4EU, 5U);
    const auto a0_5 = u32(spawn(0x88BF2U, 0x2CU, 0x1013ECU).a0);
    place(a0_5, 0U, 0x10U);
    leave();
}

// P1 0x088BF2..0x088C21, state
void CampaignActor::f_088BF2() {
    palette(0x363U, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    anim(0x68B0U, 0x100U);
    set(0x88C22U);
    f_088C22();
}

// P1 0x088C22..0x088C41, state
void CampaignActor::f_088C22() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    collide_surface();
    if (!tick()) return;
    leave();
}

// P1 0x0897A2..0x089813, state
void CampaignActor::f_0897A2() {
    sound(0x1084U);
    byte(0x13U) |= 0x20U;
    word(0x64U, 0xE000U);
    word(0x1EU, 0xE000U);
    anim(0x88C42U, 0U);
    palette(0x258U, 0U);
    const auto got = polar(0x120000U, byte(0x6CU));
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d7 = r32(lng(0xCU) + 0x30U);
    const u32 d7_2 = u32(sword(0x6CU)) << 5;
    lng(0x30U, d0 + d7 + d7_2);
    lng(0x34U, d1 - d7 + d7_2);
    set(0x89814U);
}

// P1 0x089814..0x0898A3, state
void CampaignActor::f_089814() {
    const auto d0 = u32(s32(lng(0x30U)) >> 3);
    lng(0x30U, lng(0x30U) - d0);
    const u32 d0_2 = s32(d0) >= 0 ? d0 : 0U - d0;
    lng(0x34U, lng(0x34U) - ((s32(lng(0x34U) + 0x19EB85U) >> 3) - d0_2 - d0_2));
    byte(0x77U) = u8((s16((d0_2 & 0xFF00U) | byte(0x6CU)) >> 3) & 0x1FU);
    collide_surface();
    if (bit(0x13U, 6U)) {
        f_0898A4();
        return;
    }
    if (bit(0x14U, 0U)) {
        f_0898A4();
        return;
    }
    const auto d0_3 = u32(strike(0x89772U).hit_class);
    if (u16(d0_3) < 6U) {
        const auto v = u16(d0_3 + d0_3);
        switch (u16(v + v)) {
        case 0U: {
            break;
        }
        case 4U: {
            break;
        }
        case 8U: {
            f_0898A4();
            return;
        }
        case 0xCU: {
            f_0898A4();
            return;
        }
        case 0x10U: {
            break;
        }
        case 0x14U: {
            break;
        }
        default: fail();
        }
    }
    if (!bit(0x14U, 1U)) {
        f_0898AA();
        return;
    }
    byte(0x13U) |= 2U;
    f_0898A4();
}

// P1 0x0898A4..0x0898A9, routine
void CampaignActor::f_0898A4() {
    set(0x898F0U);
    f_0898AA();
}

// P1 0x0898AA..0x0898EF, routine
void CampaignActor::f_0898AA() {
    tick();
    if (s32(lng(0x34U)) < 0) word(0x6CU, word(0x6CU) - (s16(word(0x6CU) + 0x4000U) >> 2));
    word(0x26U, word(0x26U) - (s16(word(0x26U) - 0x100U) >> 3));
    if (u16(word(0x3CU) + 0x10U) < 0x160U && s16(word(0x40U) - 0x100U) >= 0) return;
    leave();
}

// P1 0x0898F0..0x089933, state
void CampaignActor::f_0898F0() {
    sound(0x10F2U);
    strike(0x89782U);
    palette(0x378U, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    anim(0x89680U, 0x100U);
    set(0x89934U);
    f_089934();
}

// P1 0x089934..0x08994B, state
void CampaignActor::f_089934() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x08994C..0x0899C3, state
void CampaignActor::f_08994C() {
    sound(0x1084U);
    byte(0x13U) |= 0x20U;
    word(0x64U, 0xE000U);
    word(0x1EU, 0xE000U);
    anim(0x88C42U, 0U);
    palette(0x258U, 0U);
    const auto got = polar(0x120000U, byte(0x6CU));
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0);
    lng(0x34U, d1);
    const auto d0_2 = u32(s32(d0) >> 4);
    lng(0x6EU, d0_2);
    lng(0x72U, u32(s32(d1) >> 4));
    byte(0x77U) = u8((s16((d0_2 & 0xFF00U) | byte(0x6CU)) >> 3) & 0x1FU);
    set(0x899C4U);
}

// P1 0x0899C4..0x089A9D, state
void CampaignActor::f_0899C4() {
    u32 d1{};
    u32 d0{};
    u16 v{};
    u32 v_2{};
    u32 a0{};
    u32 d0_2{};
    u32 d1_2{};
    d1 = lng(0x72U);
    lng(0x30U, lng(0x30U) + lng(0x6EU));
    lng(0x34U, lng(0x34U) + d1);
    collide_surface();
    if (bit(0x13U, 6U)) {
        f_0898A4();
        return;
    }
    if (bit(0x14U, 0U)) {
        f_0898A4();
        return;
    }
    d0 = u32(strike(0x89792U).hit_class);
    if (u16(d0) < 6U) {
        v = u16(d0 + d0);
        switch (u16(v + v)) {
        case 0U: {
            break;
        }
        case 4U: {
            break;
        }
        case 8U: {
            goto at_089A30;
        }
        case 0xCU: {
            goto at_089A30;
        }
        case 0x10U: {
            break;
        }
        case 0x14U: {
            break;
        }
        default: fail();
        }
    }
    if (!bit(0x14U, 1U)) goto at_089A36;
    byte(0x13U) |= 2U;
at_089A30:
    set(0x898F0U);
at_089A36:
    tick();
    word(0x26U, word(0x26U) - (s16(word(0x26U) - 0x100U) >> 3));
    v_2 = u32(byte(0x76U));
    byte(0x76U) = u8(v_2 + 0x40U);
    if (u8(v_2) < 0xC0U) {
        a0 = u32(spawn(0x89B04U, 0x2CU).a0);
        const auto got = polar(0xFFF80000U, byte(0x6CU));
        d0_2 = u32(got.x);
        d1_2 = u32(got.y);
        place(a0, u16(d0_2 >> 16), u16(d1_2 >> 16));
    }
    if (u16(word(0x3CU) + 0x10U) < 0x160U && s16(word(0x40U) - 0x100U) >= 0) return;
    leave();
}

// P1 0x089B04..0x089B8D, state
void CampaignActor::f_089B04() {
    palette(0x204U, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    anim(0x89A9EU, 0x100U);
    const auto a0 = lng(0xCU);
    lng(0x30U, r32(a0 + 0x30U));
    lng(0x34U, r32(a0 + 0x34U));
    const auto got = polar(0x18000U, u8(r8(a0 + 0x6CU) - 0x80U));
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x6EU, d0);
    lng(0x72U, d1);
    const auto d0_2 = u16(rng());
    if (s16(d0_2) < 0) byte(0x13U) |= 1U;
    if (s8(d0_2) < 0) byte(0x13U) |= 2U;
    refresh();
    set(0x89B8EU);
}

// P1 0x089B8E..0x089BCD, state
void CampaignActor::f_089B8E() {
    const auto a0 = lng(4U);
    lng(0x30U, lng(0x30U) + ((s32(r32(a0 + 0x3CU) - lng(0x3CU)) >> 7) + lng(0x6EU)));
    lng(0x34U, lng(0x34U) + ((s32(r32(a0 + 0x40U) - lng(0x40U)) >> 7) + lng(0x72U)));
    advance();
    if (!tick()) return;
    leave();
}

// P1 0x08A20C..0x08A219, animation callback
void CampaignActor::f_08A20C() {
    byte(0x1DU) = r8(byte(0x72U) + 0x8A1FAU);
}

// P1 0x08A21A..0x08A25B, state
void CampaignActor::f_08A21A() {
    palette(0x208U, 0U);
    const auto a0 = lng(0xCU);
    byte(0x72U) = r8(a0 + 0x72U);
    byte(0x74U) = r8(a0 + 0x74U);
    if ((r8(a0 + 0x13U) & 0x40U) != 0U) {
        anim(0x89BCEU, 0x100U);
        set(0x8A25CU);
        f_08A25C();
        return;
    }
    const auto v = word(0x34U);
    word(0x28U, word(0x28U) + word(0x30U));
    word(0x2CU, word(0x2CU) + v);
    anim(0x89F5EU, 0x100U);
    set(0x8A2E0U);
    f_08A2E0();
}

// P1 0x08A25C..0x08A2B9, state
void CampaignActor::f_08A25C() {
    refresh();
    const auto d0 = byte(0x1DU);
    if (!carries<8>(d0, 1U)) word(0x40U, word(0x40U) - (((u8(d0 + 1U) * sword(0x34U)) >> 8) - word(0x34U)));
    const auto v = byte(0x85U);
    const auto v_2 = word(0x34U);
    word(0x3CU, word(0x3CU) - (s8(byte(0x84U)) - word(0x30U)));
    word(0x40U, word(0x40U) - (s8(v) - v_2));
    if (!tick()) {
        byte(0x1DU) = u8(byte(0x1DU) - (s16(byte(0x1DU) - 0xFFU) >> 3));
        return;
    }
    leave();
}

// P1 0x08A2E0..0x08A2F7, state
void CampaignActor::f_08A2E0() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x08A374..0x08A417, state
void CampaignActor::f_08A374() {
    const auto d0 = u8(f_0921DE(u8(r16(lng(0xCU) + 0x7EU))));
    const auto a0 = lng(0xCU);
    if (d0 != 2U) {
        if (d0 != 1U) {
            const auto v = r16(a0 + 0x80U);
            const auto v_2 = u16(v + v);
            anim(r32(s16(v_2 + v_2) + 0x8A33CU), 0x100U);
        } else {
            const auto v_3 = r16(a0 + 0x80U);
            const auto v_4 = u16(v_3 + v_3);
            anim(r32(s16(v_4 + v_4) + 0x8A34CU), 0x100U);
        }
    } else {
        const auto v_5 = r16(a0 + 0x80U);
        const auto v_6 = u16(v_5 + v_5);
        anim(r32(s16(v_6 + v_6) + 0x8A35CU), 0x100U);
    }
    const auto v_7 = r16(lng(0xCU) + 0x80U);
    palette(r16(s16(v_7 + v_7) + 0x8A36CU), 0U);
    f_003076(u16(0U), u16(0U));
    set(0x8A418U);
    f_08A418();
}

// P1 0x08A418..0x08A455, state
void CampaignActor::f_08A418() {
    const auto d0 = u16(r8(lng(0xCU) + 0x72U));
    const auto v = u16(d0 + d0);
    const auto v_2 = u32(s16(v + v));
    word(0x28U, r16(v_2 + 0x8A2F8U));
    word(0x2CU, r16(v_2 + 0x8A2FAU));
    refresh();
    if (!tick()) return;
    w8(lng(0xCU) + 0x5EU, 0xFFU);
    leave();
}

// P1 0x08A6D2..0x08A76B, state
void CampaignActor::f_08A6D2() {
    anim(0x8A4DEU, 0x100U);
    palette(0x204U, 0U);
    const auto a0 = lng(0xCU);
    word(0x26U, r8(a0 + 0x90U) + 0x100U);
    byte(0x73U) = r8(a0 + 0x73U);
    byte(0x72U) = r8(a0 + 0x72U);
    if (s32(r32(a0 + 0x30U)) < 0) {
        byte(0x13U) |= 1U;
        byte(0x73U) = u8(0U - byte(0x73U) + 4U);
    }
    const auto v = u32(s16(byte(0x72U) << 3));
    const auto d0 = r16(v + 0x8A456U);
    const auto v_2 = r16(v + 0x8A458U);
    const auto zero = !bit(0x13U, 0U);
    f_002EAA(u16((zero ? d0 : 0U - d0) + r16(a0 + 0x3CU) - r16(0x10E77EU)), u16((zero ? v_2 : 0U - v_2) + r16(a0 + 0x40U) - r16(0x10E782U)), a + 0x28U, 0x10E76AU);
    set(0x8A76CU);
    f_08A76C();
}

// P1 0x08A76C..0x08A795, state
void CampaignActor::f_08A76C() {
    const auto got = f_0022C2();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (!carry) return;
    word(0x1EU, r16(a0 + 0x1EU));
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x08A884..0x08A89B, state
void CampaignActor::f_08A884() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x08B6AA..0x08B6C1, routine
void CampaignActor::f_08B6AA() {
    if (u16(word(0x3CU) + 0x20U) < 0x180U && word(0x40U) >= 0xE0U) return;
    leave();
}

// P1 0x08B6C2..0x08B6F3, routine
void CampaignActor::f_08B6C2() {
    release_palettes();
    if (f_00373E()) {
        palette(0x22FU, 0U);
        return;
    }
    palette(0x20EU, 0U);
}

// P1 0x08B6F4..0x08B709, animation callback
void CampaignActor::f_08B6F4() {
    release_palettes();
    palette(0x385U, 0U);
}

// P1 0x08B70A..0x08B71F, animation callback
void CampaignActor::f_08B70A() {
    release_palettes();
    palette(0x214U, 0U);
}

// P1 0x08B720..0x08B735, animation callback
void CampaignActor::f_08B720() {
    release_palettes();
    palette(0x35CU, 0U);
}

// P1 0x08B736..0x08B74B, animation callback
void CampaignActor::f_08B736() {
    release_palettes();
    palette(0x20EU, 0U);
}

// P1 0x08B74C..0x08B761, animation callback
void CampaignActor::f_08B74C() {
    release_palettes();
    palette(0x221U, 0U);
}

// P1 0x08B762..0x08B777, animation callback
void CampaignActor::f_08B762() {
    release_palettes();
    palette(0x21AU, 0U);
}

// P1 0x08B87A..0x08B88D, state
void CampaignActor::f_08B87A() {
    f_08BA52();
    if (s8(u8(rng())) >= 0) {
        anim(0x8B080U, 0x100U);
        lng(0x30U, 0U);
        lng(0x34U, 0x20000U);
        set(0x8BEC8U);
        return;
    }
    const auto d0 = u32(rng());
    lng(0x30U, d0);
    lng(0x74U, d0);
    rng();
    const auto minus = rng_was_minus();
    if (minus) {
        lng(0x30U, 0U - lng(0x30U));
        lng(0x74U, 0U - lng(0x74U));
    }
    lng(0x34U, (u32(rng()) << 2) + 0x30000U);
    f_08BDA4();
}

// P1 0x08B88E..0x08B8A1, routine
void CampaignActor::f_08B88E() {
    if (byte(0x58U) == 0U) return;
    byte(0x71U) = 0xFFU;
    react();
}

// P1 0x08B91E..0x08B929, state
void CampaignActor::f_08B91E() {
    f_08BA52();
    set(0x8BD66U);
}

// P1 0x08B92A..0x08BA1F, routine
void CampaignActor::f_08B92A() {
    if (bit(0x13U, 6U)) {
        lng(0x60U, lng(0x60U) + (s32(lng(0x74U) - lng(0x60U)) >> 2));
        slide_surface();
        const auto d6_4 = u16(flags);
        if ((d6_4 & 0x208U) != 0U) byte(0x70U) = 0xFFU;
        if (bit(0x13U, 5U)) {
            const auto v = u32(byte(0x6AU));
            if (u8(v) == 7U || u8(v) == 4U) {
                byte(0x13U) &= 0xBFU;
                byte(0x72U) = 0xFFU;
            }
        }
        byte(0x6EU) = u8(bit(0x13U, 6U) ? 0xFFU : 0U);
        return;
    }
    lng(0x34U, lng(0x34U) + (s32(0xFFF40000U - lng(0x34U)) >> 5));
    lng(0x30U, lng(0x30U) + (s32(lng(0x74U) - lng(0x30U)) >> 5));
    lng(0x60U, lng(0x30U));
    if (byte(0x72U) != 0U) {
        const auto got = f_002F5A(lng(0x28U), lng(0x2CU), lng(0x30U), lng(0x34U), lng(0x38U), 0x10E76AU);
        const u32 d0 = got.d0;
        const u32 d1 = got.d1;
        const u32 d2 = got.d2;
        const u32 d3 = got.d3;
        lng(0x28U, d0);
        lng(0x2CU, d1);
        lng(0x30U, d2);
        lng(0x34U, d3);
        lng(0x38U, 0x10E76AU);
        advance();
        byte(0x6EU) = u8(bit(0x13U, 6U) ? 0xFFU : 0U);
        return;
    }
    u16 d6_2{};
    if (!bit(0x13U, 5U) || byte(0x70U) == 0U) {
        collide_surface();
        const auto d6 = u16(flags);
        d6_2 = d6;
    } else {
        drop_surface();
        const auto d6_3 = u16(flags);
        d6_2 = d6_3;
    }
    if ((d6_2 & 0x200U) != 0U) byte(0x13U) |= 0x20U;
    if ((d6_2 & 1U) != 0U) byte(0x70U) = u8((d6_2 & 8U) != 0U ? 0xFFU : 0U);
    byte(0x6EU) = u8(bit(0x13U, 6U) ? 0xFFU : 0U);
}

// P1 0x08BA20..0x08BA2D, animation callback
void CampaignActor::f_08BA20(u32 a0) {
    byte(0x6DU) = u8(random(r16(a0)));
}

// P1 0x08BA2E..0x08BA35, animation callback
void CampaignActor::f_08BA2E() {
    byte(0x13U) |= 0x20U;
}

// P1 0x08BA36..0x08BA51, animation callback
void CampaignActor::f_08BA36(u32 a0) {
    const u32 d0 = u32(r16(a0)) << 16;
    const u32 d0_2 = bit(0x13U, 0U) ? d0 : 0U - d0;
    lng(0x30U, d0_2);
    lng(0x60U, d0_2);
}

// P1 0x08BA52..0x08BAD7, routine
void CampaignActor::f_08BA52() {
    if (!bit(0x14U, 6U)) {
        byte(0x14U) |= 0x40U;
        byte(0x6CU) = 0U;
    }
    lng(0x50U, 0U);
    byte(0x14U) &= 0x7FU;
    f_08B6C2();
    lng(0x50U, 0U);
    f_090670();
    const auto d6 = u8(floor_below(0xFFFFU).d6);
    const auto flag = (d6 & 8U) != 0U;
    byte(0x70U) = u8(flag ? 0xFFU : 0U);
    if (flag) {
        word(0x64U, 0xFFF2U);
        word(0x1EU, 0xFFF2U);
    }
    byte(0x6EU) = u8(bit(0x13U, 6U) ? 0xFFU : 0U);
    lng(0x74U, 0U);
    lng(0x60U, 0U);
    byte(0x6FU) = 0U;
    byte(0x6DU) = 0U;
    byte(0x72U) = 0U;
}

// P1 0x08BAD8..0x08BAE7, routine
bool CampaignActor::f_08BAD8() {
    bool carry{};
    if (byte(0x71U) != 0U) {
        carry = false;
    } else {
        const auto carry_2 = hurt();
        carry = carry_2;
    }
    return carry;
}

// P1 0x08BBB8..0x08BBCD, state
void CampaignActor::f_08BBB8() {
    if (s32(lng(0x34U)) < 0) {
        f_08BEC8();
        return;
    }
    lng(0x34U, lng(0x34U) - (s32(lng(0x34U)) >> 4));
    f_08BEC8();
}

// P1 0x08BD66..0x08BDA3, state
void CampaignActor::f_08BD66() {
    const auto d0 = u32(rng());
    const u32 d0_2 = (d0 << 2) - 0x10000U;
    const u32 d0_3 = s8(byte(0x59U)) >= 0 ? d0_2 : 0U - d0_2;
    lng(0x74U, d0_3);
    lng(0x30U, d0_3);
    lng(0x34U, (u32(rng()) << 3) + 0x40000U);
    f_08BDA4();
}

// P1 0x08BDA4..0x08BDDD, routine
void CampaignActor::f_08BDA4() {
    const auto got = rng();
    const auto d0 = u8(got);
    const auto minus = rng_was_minus();
    if (minus) byte(0x13U) = u8(byte(0x13U) ^ 1U);
    word(0x26U, (d0 & 0x3FU) + 0x80U);
    anim(0x8B31CU, 0x100U);
    byte(0x13U) &= 0xBFU;
    set(0x8BDDEU);
}

// P1 0x08BDDE..0x08BE3D, state
void CampaignActor::f_08BDDE() {
    if (bit(0x13U, 6U)) {
        lng(0x74U, 0U);
        word(0x26U, 0x100U);
    } else {
        const auto d0 = u8(rng());
        const auto v = u16((d0 & 0xFU) - 0xAU + word(0x26U));
        word(0x26U, s16(v - 0x20U) >= 0 ? v : 0x20U);
    }
    if (s32(lng(0x34U)) < 0) lng(0x50U, 0x8AB1EU);
    if (!f_08BAD8()) {
        f_08BEC8();
        return;
    }
    set(0x8BE98U);
    f_08BEC8();
}

// P1 0x08BE8C..0x08BE97, state
void CampaignActor::f_08BE8C() {
    f_08BAD8();
    react();
    if (gone) return;
    f_08BEC8();
}

// P1 0x08BE98..0x08BEAF, state
void CampaignActor::f_08BE98() {
    anim(0x8AAA0U, 0x100U);
    set(0x8BEC8U);
}

// P1 0x08BEB0..0x08BEC7, state
void CampaignActor::f_08BEB0() {
    anim(0x8A9F6U, 0x100U);
    set(0x8BEC8U);
}

// P1 0x08BEC8..0x08BF1F, state
void CampaignActor::f_08BEC8() {
    f_08B6AA();
    if (gone) return;
    f_08B92A();
    if (tick()) {
        leave();
        return;
    }
    if (bit(0x14U, 3U)) {
        const auto v = u32(byte(0x6FU));
        if (u8(v) != 0U) {
            byte(0x6FU) = u8(v - 1U);
            return;
        }
        leave();
        return;
    }
    const auto v_2 = u32(byte(0x6FU));
    if (u8(v_2) != 0U) {
        u8 d0{};
        if (u8(v_2) != 1U) {
            d0 = u8(v_2 - 1U);
        } else {
            byte(0x14U) |= 8U;
            d0 = u8(0x1EU);
        }
        byte(0x6FU) = d0;
    }
}

// P1 0x08BF20..0x08BF53, animation callback
void CampaignActor::f_08BF20() {
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    const auto got = spawn(0x8BFD8U, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        byte(0x13U) = u8(byte(0x13U) ^ 1U);
        return;
    }
    inherit(a0, 8U, 0U);
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
}

// P1 0x08BFD8..0x08BFE7, state
void CampaignActor::f_08BFD8() {
    anim(0x8A89CU, 0x100U);
    f_08BFE8();
}

// P1 0x08BFE8..0x08C023, routine
void CampaignActor::f_08BFE8() {
    if (f_00373E()) {
        palette(0x3BAU, 0U);
    } else {
        palette(0x37AU, 0U);
    }
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    set(0x8C024U);
    f_08C024();
}

// P1 0x08C024..0x08C03B, state
void CampaignActor::f_08C024() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x08C044..0x08C083, state
void CampaignActor::f_08C044() {
    palette(0x20EU, 0U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    if (word(0x28U) < 0xA0U) byte(0x13U) |= 1U;
    lng(0x50U, 0x73CACU);
    snap_to_floor();
    set(0x8C084U);
}

// P1 0x08C084..0x08C0BD, state
void CampaignActor::f_08C084() {
    const auto d0 = u32(rng());
    const u32 d0_2 = (d0 << 3) + 0x10000U;
    const u32 d0_3 = bit(0x13U, 0U) ? d0_2 : 0U - d0_2;
    lng(0x30U, d0_3);
    lng(0x60U, d0_3);
    anim(0x73CF4U, 0x100U);
    set(0x8C0BEU);
    f_08C0BE();
}

// P1 0x08C0BE..0x08C0FF, state
void CampaignActor::f_08C0BE() {
    lng(0x34U, lng(0x34U) - 0x5000U);
    lng(0x30U, lng(0x30U) + (s32(lng(0x60U) - lng(0x30U)) >> 4));
    collide_surface();
    tick();
    if (!offscreen(0x8C03CU)) {
        hurt();
        return;
    }
    leave();
}

// P1 0x08C100..0x08C105, state
void CampaignActor::f_08C100() {
    leave();
}

// P1 0x08C2FA..0x08C30F, routine
void CampaignActor::f_08C2FA() {
    if (!bit(0x13U, 6U)) {
        f_08CABA();
        return;
    }
    slide_surface();
}

// P1 0x08C310..0x08C39B, state
void CampaignActor::f_08C310() {
    byte(0x7AU) = u8(word(0x74U) == 2U ? 0xFFU : 0U);
    palette(0x20EU, 0U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    const auto d0 = u32(difficulty(0xF9866U));
    word(0x6EU, (d0 * word(0x6EU)) >> 8);
    const auto d0_2 = u32(difficulty(0xF97E4U));
    word(0x70U, (d0_2 * word(0x70U)) >> 8);
    if (sword(0x3CU) < 0xA0) byte(0x13U) |= 1U;
    if (word(0x6CU) == 0U) {
        set(0x8C496U);
        return;
    }
    if (word(0x74U) == 0U) {
        set(0x8C39CU);
        return;
    }
    snap_to_floor();
    set(0x8C39CU);
}

// P1 0x08C39C..0x08C441, state
void CampaignActor::f_08C39C() {
    const auto v = u32(word(0x74U));
    if (u16(v) != 2U) {
        if (u16(v) != 3U) {
            anim(0x73CF4U, 0x100U);
            lng(0x60U, 0x30000U);
        } else {
            anim(0x8C106U, 0x100U);
            lng(0x60U, 0x10000U);
        }
    } else {
        byte(0x7AU) = 0xFFU;
        anim(0x8C18AU, 0x100U);
        lng(0x60U, 0x10000U);
    }
    if (!bit(0x13U, 0U)) lng(0x60U, 0U - lng(0x60U));
    const auto v_2 = u32(word(0x78U));
    if (u16(v_2) == 0U) {
        set(0x8C442U);
        f_08C442();
        return;
    }
    const u32 d0 = u32(s16(v_2)) << 8;
    u32 d0_2{};
    if (s32(d0) >= 0) {
        d0_2 = d0;
    } else {
        byte(0x13U) = u8(byte(0x13U) ^ 1U);
        d0_2 = 0U - d0;
    }
    lng(0x60U, bit(0x13U, 0U) ? d0_2 : 0U - d0_2);
    set(0x8C442U);
    f_08C442();
}

// P1 0x08C442..0x08C495, state
void CampaignActor::f_08C442() {
    f_08C2FA();
    const u32 d0 = lng(0x3CU) - r32(0x10E77EU) - lng(0x44U) + r32(0x10E786U);
    const u32 d0_2 = s32(d0) >= 0 ? d0 : 0U - d0;
    const u32 d1 = (u32(word(0x6CU)) << 16) | word(0x7CU);
    const u32 d1_2 = d1 - d0_2;
    if (d1 < d0_2) set(0x8C496U);
    word(0x7CU, d1_2);
    word(0x6CU, d1_2 >> 16);
    tick();
    if (!f_08CA9C()) {
        f_08C628();
        return;
    }
    set(0x8C534U);
    f_08C628();
}

// P1 0x08C496..0x08C4AF, state
void CampaignActor::f_08C496() {
    anim(0x8C1D6U, 0x100U);
    lng(0x60U, 0U);
    set(0x8C4B0U);
    f_08C4B0();
}

// P1 0x08C4B0..0x08C533, state
void CampaignActor::f_08C4B0() {
    f_08C2FA();
    tick();
    if (bit(0x13U, 6U)) {
        if (f_08CA9C()) set(0x8C534U);
        if (word(0x6EU) == 0U) {
            const auto v = word(0x3CU);
            if (s16(v) <= 0x18 || s16(v) >= s16(r16(0x128U))) {
                if (word(0x72U) != 0U) {
                    word(0x72U, word(0x72U) - 1U);
                } else {
                    set(0x8C5E6U);
                }
                word(0x6EU, word(0x70U));
            } else {
                set(0x8C566U);
            }
        }
    }
    if (!f_003524().carry) {
        f_08C61A();
        return;
    }
    if (f_00355C()) {
        f_08C61A();
        return;
    }
    set(0x8C5B0U);
    f_08C61A();
}

// P1 0x08C534..0x08C54D, state
void CampaignActor::f_08C534() {
    anim(0x8C286U, 0x100U);
    lng(0x60U, 0U);
    set(0x8C54EU);
    f_08C54E();
}

// P1 0x08C54E..0x08C565, state
void CampaignActor::f_08C54E() {
    f_08C2FA();
    if (!tick()) {
        f_08C61A();
        return;
    }
    set(0x8C496U);
    f_08C61A();
}

// P1 0x08C566..0x08C589, state
void CampaignActor::f_08C566() {
    if (word(0x72U) == 0U) {
        f_08C5E6();
        return;
    }
    word(0x6EU, word(0x70U));
    anim(0x8C1E4U, 0x100U);
    set(0x8C58AU);
    f_08C58A();
}

// P1 0x08C58A..0x08C5AF, state
void CampaignActor::f_08C58A() {
    f_08C2FA();
    if (!tick()) {
        f_08C61A();
        return;
    }
    set(0x8C496U);
    const auto v = u32(word(0x72U));
    word(0x72U, v - 1U);
    if (u16(v) != 1U) {
        f_08C61A();
        return;
    }
    set(0x8C5E6U);
    f_08C61A();
}

// P1 0x08C5B0..0x08C5CD, state
void CampaignActor::f_08C5B0() {
    anim(0x8C2ECU, 0x100U);
    lng(0x60U, 0U);
    set(0x8C5CEU);
    f_08C5CE();
}

// P1 0x08C5CE..0x08C5E5, state
void CampaignActor::f_08C5CE() {
    f_08C2FA();
    if (!tick()) {
        f_08C61A();
        return;
    }
    set(0x8C496U);
    f_08C61A();
}

// P1 0x08C5E6..0x08C619, state
void CampaignActor::f_08C5E6() {
    if (byte(0x7AU) != 0U) {
        rng();
        const auto minus = rng_was_minus();
        if (!minus) {
            f_08E20E();
            return;
        }
        f_08E324();
        return;
    }
    rng();
    const auto minus_2 = rng_was_minus();
    if (!minus_2) {
        f_08E226();
        return;
    }
    f_08E21A();
}

// P1 0x08C61A..0x08C627, routine
void CampaignActor::f_08C61A() {
    const auto v = u32(word(0x6EU));
    if (u16(v) == 0U) {
        f_08C628();
        return;
    }
    word(0x6EU, v - 1U);
    f_08C628();
}

// P1 0x08C628..0x08C665, routine
void CampaignActor::f_08C628() {
    hurt();
    if (bit(0x14U, 7U)) {
        if (byte(0x7AU) == 0U) {
            react();
            if (gone) return;
        } else {
            react(true);
            if (gone) return;
        }
    }
    if (!offscreen(0x8C03CU)) return;
    leave();
}

// P1 0x08C6B6..0x08C847, routine
void CampaignActor::f_08C6B6() {
    // What a branch over one word costs: 10 cycles, or 12 and the word when it is not taken.
    const auto over = [](bool taken, u32 word_cycles) { return taken ? 10U : 12U + word_cycles; };
    u32 d2{};
    r.cycles += 36U + (u16(word(0x3CU) - 0x20U) >= 0x100U ? 10U : 12U + 24U + 12U);
    if (u16(word(0x3CU) - 0x20U) >= 0x100U) {
        d2 = 0U;
    } else {
        const auto got = f_08FC02(0U);
        const u16 d0 = got.d0;
        const u16 d1 = got.d1;
        const u32 d2_2 = got.d2;
        const u16 d3 = got.d3;
        const u16 d7 = got.d7;
        r.cycles += d7 == 0U ? 10U : 12U;
        u32 d2_3{};
        if (d7 == 0U) {
            d2_3 = d2_2;
        } else {
            const auto v = u16(d1 - word(0x40U));
            const auto v_2 = u16(0x60U - ((s16(v) >= 0 ? v : u16(0U - v)) >> 1));
            const auto v_3 = u16(d0 - word(0x82U));
            const u16 d0_2 = s16(v_3) >= 0 ? u16(v_3 - v_2) : u16(v_3 + v_2);
            const u16 d0_3 = byte(0x7EU) == 0U ? d0_2 : u16(d0_2 - (s16(d0_2) >> 2));
            const auto v_4 = u16(d3 - word(0x40U));
            const auto v_5 = u16(0x60U - ((s16(v_4) >= 0 ? v_4 : u16(0U - v_4)) >> 1));
            const auto d6 = u16(s16(v_5) >= 0 ? u32(v_5) : 0U);
            const auto v_6 = u16(d2_2 - word(0x82U));
            const u16 d2_4 = s16(v_6) >= 0 ? u16(v_6 - d6) : u16(v_6 + d6);
            const u16 d2_5 = byte(0x7EU) == 1U ? d2_4 : u16(d2_4 - (s16(d2_4) >> 2));
            const u16 d2_6 = (s16(d0_3) >= 0 ? d0_3 : u16(0U - d0_3)) < (s16(d2_5) >= 0 ? d2_5 : u16(0U - d2_5)) ? d2_5 : d0_3;
            const auto v_7 = u16(d2_6 + 0x10U);
            const u16 d2_7 = v_7 >= 0x20U ? d2_6 : u16(0U - d2_6);
            r.cycles += 20U + over(s16(v) >= 0, 4U) + 24U + (s16(v_3) >= 0 ? 10U + 4U : 12U + 14U) + 16U + over(byte(0x7EU) == 0U, 18U) +
                        20U + over(s16(v_4) >= 0, 4U) + 12U + over(s16(v_5) >= 0, 4U) + 12U + (s16(v_6) >= 0 ? 10U + 4U : 12U + 14U) + 16U +
                        over(byte(0x7EU) == 1U, 18U) + 4U + over(s16(d0_3) >= 0, 4U) + 4U + over(s16(d2_5) >= 0, 4U) + 4U +
                        over((s16(d0_3) >= 0 ? d0_3 : u16(0U - d0_3)) < (s16(d2_5) >= 0 ? d2_5 : u16(0U - d2_5)), 4U) + 20U +
                        over(v_7 >= 0x20U, 4U) + 12U + over(u16(v_7 + 8U) >= 0x30U, 4U) + 8U;
            d2_3 = (u16(v_7 + 8U) >= 0x30U ? d2_7 : 0U - d2_7) << 16;
        }
        const auto v_8 = u32(word(0x90U));
        r.cycles += u16(v_8) == 0U ? 10U : 12U;
        if (u16(v_8) == 0U) {
            d2 = d2_3;
        } else {
            const auto v_9 = u16(word(0x40U) - word(0x8EU) - r16(0x10E782U));
            const u16 d1_2 = s16(v_9) >= 0 ? v_9 : u16(0U - v_9);
            const auto d7_2 = u16(u16(v_8) >= d1_2 ? u32(u16(v_8 - d1_2)) : 0U);
            const auto d7_3 = u16(d7_2 < 0x40U ? u32(d7_2) : 0x40U);
            const auto v_10 = u16(word(0x8CU) + r16(0x10E77EU) - word(0x3CU));
            const auto v_11 = u16(v_10 + d7_3);
            const auto v_12 = u16(v_10 - d7_3);
            const auto d0_4 = u16(s16(v_10) < 0 ? (s16(v_11) >= 0 ? u32(v_11) : 0U) : (s16(v_12) < 0 ? u32(v_12) : 0U));
            const auto d0_5 = u32(d0_4 + d0_4) << 16;
            r.cycles += 36U + over(s16(v_9) >= 0, 4U) + 4U + over(u16(v_8) >= d1_2, 4U) + 8U + over(d7_2 < 0x40U, 8U) + 36U +
                        (s16(v_10) < 0 ? 10U + 4U + over(s16(v_11) >= 0, 4U) : 12U + 4U + over(s16(v_12) < 0, 4U) + 10U) + 20U +
                        over(s32(d0_5) >= 0, 6U) + 4U + over(s32(d2_3) >= 0, 6U) + 6U +
                        over((s32(d0_5) >= 0 ? d0_5 : 0U - d0_5) < (s32(d2_3) >= 0 ? d2_3 : 0U - d2_3), 4U);
            if ((s32(d0_5) >= 0 ? d0_5 : 0U - d0_5) < (s32(d2_3) >= 0 ? d2_3 : 0U - d2_3)) {
                d2 = d2_3;
            } else {
                d2 = d0_5;
            }
        }
    }
    const u32 d0_6 = 0xA00000U - lng(0x82U);
    const u32 d0_7 = d0_6 - 0x600000U;
    const u32 d0_8 = d0_6 + 0x600000U;
    const auto d0_9 = word(0x8AU);
    word(0x8AU, d0_9 + 0x13FU);
    const u32 d0_10 = u32(u16(d0_9 + 0x13FU)) << 3;
    const auto d1_3 = lng(0x86U);
    r.cycles += 30U + (s32(d0_6) >= 0 ? 10U + 16U + over(s32(d0_7) >= 0, 4U) : 12U + 16U + over(s32(d0_8) < 0, 4U) + 10U) + 92U +
                over(s32(d1_3) < 0, 6U) + 130U;
    const u32 d2_8 = (s32(d2 + (s32(d0_6) >= 0 ? (s32(d0_7) >= 0 ? d0_7 : 0U) : (s32(d0_8) < 0 ? d0_8 : 0U)) - lng(0x86U)) >> 7) - (s32(d1_3 + (s32(d1_3) < 0 ? d0_10 : 0U - d0_10)) >> 5) + lng(0x86U);
    lng(0x86U, d2_8);
    lng(0x82U, lng(0x82U) + d2_8);
}

// P1 0x08C848..0x08C865, routine
void CampaignActor::f_08C848(u16 d0, u16 d2, u16 d3) {
    r.cycles += (d0 <= word(0x90U) ? 22U : 24U + 60U) + 16U;
    if (d0 <= word(0x90U)) return;
    word(0x90U, d0);
    const auto v = r16(0x10E782U);
    word(0x8CU, d2 - r16(0x10E77EU));
    word(0x8EU, d3 - v);
}

// P1 0x08C866..0x08CA8B, routine
void CampaignActor::f_08C866() {
    // Counted but for the random numbers and the table of the difficulty.
    const auto d0 = u8(f_003360().d0);
    r.cycles += 24U + (d0 == 0U ? 12U + 34U : 10U + 8U + (d0 == 1U ? 12U + 34U : 10U + 8U + (d0 == 2U ? 12U + 34U : 10U)));
    if (d0 != 0U) {
        u32 a0{};
        if (d0 != 1U) {
            if (d0 != 2U) {
                const auto v = word(0x3CU);
                const auto v_2 = u16(r16(0x1014D0U) - v);
                const u16 d0_2 = s16(v_2) >= 0 ? v_2 : u16(0U - v_2);
                const auto v_3 = u16(r16(0x101578U) - v);
                const u16 d1 = s16(v_3) >= 0 ? v_3 : u16(0U - v_3);
                const auto flag = byte(0x7EU) != 0U;
                const auto d1_2 = u16(flag ? u32(d1 >> 2) : u32(u16(d1 << 4)));
                const auto d0_3 = u32(random(u16((flag ? d0_2 << 4 : d0_2 >> 2) + d1_2)));
                const auto flag_2 = d1_2 >= u16(d0_3);
                r.cycles += 56U + (s16(v_2) >= 0 ? 10U : 12U + 4U) + 4U + (s16(v_3) >= 0 ? 10U : 12U + 4U) + 12U +
                            (flag ? 10U + 24U : 12U + 34U) + 32U + (flag_2 ? 10U : 12U + 8U) + 12U;
                byte(0x7EU) = u8(flag_2 ? 0U : 1U);
                a0 = flag_2 ? 0x101494U : 0x10153CU;
            } else {
                byte(0x7EU) = 1U;
                a0 = 0x10153CU;
            }
        } else {
            byte(0x7EU) = 0U;
            a0 = 0x101494U;
        }
        const bool right = s16(r16(a0 + 0x3CU) - word(0x3CU)) >= 0, flipped = bit(0x13U, 0U);
        r.cycles += 44U + (right ? 6U : 4U) + (flipped ? 6U : 4U) + (right != flipped ? 10U + 20U : 12U + 30U);
        if (s8((bit(0x13U, 0U) ? 0xFFU : 0U) ^ (s16(r16(a0 + 0x3CU) - word(0x3CU)) >= 0 ? 0xFFU : 0U)) < 0) {
            byte(0x7AU) &= 0xFEU;
        } else {
            byte(0x7AU) |= 1U;
        }
    } else {
        byte(0x7EU) = 0xFFU;
    }
    const auto v_4 = u32(word(0x6EU));
    r.cycles += 12U + (u16(v_4) == 0U ? 10U : 12U + 16U);
    if (u16(v_4) != 0U) word(0x6EU, v_4 - 1U);
    byte(0x7AU) &= 0xFDU;
    const auto d0_4 = u32(difficulty(0xF98E8U));
    const auto d0_5 = u32(rng());
    r.cycles += 92U + (u8(d0_5) >= u16(d0_4) ? 10U : 12U + 26U + (d0_5 >> 8 >= u16(d0_4) ? 10U : 12U + 44U + (bit(0x13U, 0U) ? 10U : 12U + 4U) + 94U));
    if (u8(d0_5) < u16(d0_4)) {
        if (d0_5 >> 8 < u16(d0_4)) {
            byte(0x7AU) |= 2U;
            const auto v_5 = u16((bit(0x13U, 0U) ? 0x20U : 0U - 0x20U) + word(0x3CU));
            const auto v_6 = word(0x40U);
            const u16 d0_6 = f_078678(v_5, v_6);
            f_08C848(d0_6, v_5, v_6);
        }
    }
    const auto v_7 = u32(word(0x6CU));
    r.cycles += 12U + (u16(v_7) == 0U ? 10U : 12U + 8U + (u16(v_7) == 1U ? 12U + 50U : 10U + 20U));
    if (u16(v_7) != 0U) {
        if (u16(v_7) != 1U) {
            rng();
            const auto minus = rng_was_minus();
            r.cycles += !minus ? 10U + 40U : 12U + 50U;
            if (!minus) {
                byte(0x14U) |= 0x20U;
                byte(0x14U) &= 0xEFU;
            } else {
                byte(0x14U) &= 0xDFU;
                byte(0x14U) |= 0x10U;
            }
        } else {
            byte(0x14U) |= 0x10U;
            byte(0x14U) |= 0x20U;
        }
    }
    r.cycles += 20U;
    if (!f_003360().carry) {
        r.cycles += 10U + 20U;
        byte(0x7AU) &= 0xFBU;
    } else {
        r.cycles += 12U + 30U;
        byte(0x7AU) |= 4U;
    }
    const auto v_8 = u32(word(0x72U));
    r.cycles += 12U + (u16(v_8) == 0U ? 10U : 12U + 16U);
    if (u16(v_8) != 0U) word(0x72U, v_8 - 1U);
    rng();
    const auto minus_2 = rng_was_minus();
    r.cycles += 20U + (!minus_2 ? 10U : 12U + 20U) + 28U + (u16(word(0x3CU) - 0x20U) >= 0x100U ? 10U + 20U : 12U + 30U);
    if (minus_2) byte(0x7AU) = u8(byte(0x7AU) ^ 0x80U);
    if (u16(word(0x3CU) - 0x20U) >= 0x100U) {
        byte(0x7AU) &= 0xF7U;
    } else {
        byte(0x7AU) |= 8U;
    }
    const auto v_9 = u32(word(0x90U));
    r.cycles += 12U + (u16(v_9) == 0U ? 10U : 12U + 16U + (u16(s16(v_9) >> 5) != 0U ? 10U : 12U + 4U) + 16U);
    if (u16(v_9) != 0U) {
        const auto v_10 = u16(s16(v_9) >> 5);
        word(0x90U, word(0x90U) - (v_10 != 0U ? v_10 : 1U));
    }
    byte(0x7AU) &= 0xDFU;
    byte(0x7AU) &= 0xEFU;
    const auto d6 = u16(terrain_between(0U, 0x20U, u16(bit(0x13U, 0U) ? 0x24U : u32(u16(0U - 0x24U))), 0x34U));
    r.cycles += 84U + (bit(0x13U, 0U) ? 10U : 12U + 4U) + 30U + ((d6 & 0x100U) != 0U ? 12U + 20U : 10U) + 10U + ((d6 & 4U) != 0U ? 12U + 20U : 10U) + 16U;
    if ((d6 & 0x100U) != 0U) byte(0x7AU) |= 0x10U;
    if ((d6 & 4U) == 0U) return;
    byte(0x7AU) |= 0x20U;
}

// P1 0x08CA9C..0x08CAB9, routine
bool CampaignActor::f_08CA9C() {
    if (u8(strike(0x8C666U).hit_class) != 5U) return false;
    return true;
}

// P1 0x08CABA..0x08CADD, routine
void CampaignActor::f_08CABA() {
    lng(0x30U, lng(0x30U) + (s32(lng(0x60U) - lng(0x30U)) >> 5));
    lng(0x34U, lng(0x34U) + (s32(0xFFF00000U - lng(0x34U)) >> 5));
    collide_surface();
}

// P1 0x08CADE..0x08CAE7, routine
bool CampaignActor::f_08CADE() {
    return f_003462(0U, 0U, 0x8CAE8U).carry;
}

// P1 0x08CAF0..0x08CBC9, routine
u8 CampaignActor::f_08CAF0() {
    const auto v = word(0x3CU);
    if (s16(v) < 0x18 || s16(v) > 0x128 || !bit(0x7AU, 3U) || bit(0x7AU, 2U)) return u8(0U);
    const auto carry = f_08CADE();
    const auto v_2 = byte(0x7FU);
    const auto d1 = u8(bit(0x13U, 6U) ? u32(v_2) : v_2 & 2U);
    if (!carry || word(0x6EU) != 0U || d1 == 0U) return u8(0U);
    const auto v_3 = u8(d1 + d1);
    const auto v_4 = u8(v_3 + v_3);
    const auto v_5 = u8(v_4 + v_4);
    const auto v_6 = u8(v_5 + v_5);
    const auto v_7 = u8(v_6 + v_6);
    const auto v_8 = u8(v_7 + v_7);
    const auto v_9 = u8(v_8 + v_8);
    const auto d0 = u32(random(u16((carries<8>(d1, d1) ? 1U : 0U) + (carries<8>(v_3, v_3) ? 1U : 0U) + (carries<8>(v_4, v_4) ? 1U : 0U) + (carries<8>(v_5, v_5) ? 1U : 0U) + (carries<8>(v_6, v_6) ? 1U : 0U) + (carries<8>(v_7, v_7) ? 1U : 0U) + (carries<8>(v_8, v_8) ? 1U : 0U) + (carries<8>(v_9, v_9) ? 1U : 0U))));
    const auto d2 = byte(0x7FU);
    const u32 v_10 = carries<8>(d2, d2) ? 1U : 0U;
    const auto v_11 = u16(d0 - v_10);
    const auto v_12 = u8(d2 + d2);
    u8 d0_2{};
    if (((d0 - v_10) & 0x10000U) != 0U) {
        d0_2 = u8(7U);
    } else {
        const u32 v_13 = carries<8>(v_12, v_12) ? 1U : 0U;
        const auto v_14 = u8(7U - 1U);
        const auto v_15 = u16(v_11 - v_13);
        const auto v_16 = u8(v_12 + v_12);
        if (((v_11 - v_13) & 0x10000U) != 0U) {
            d0_2 = v_14;
        } else {
            const u32 v_17 = carries<8>(v_16, v_16) ? 1U : 0U;
            const auto v_18 = u8(v_14 - 1U);
            const auto v_19 = u16(v_15 - v_17);
            const auto v_20 = u8(v_16 + v_16);
            if (((v_15 - v_17) & 0x10000U) != 0U) {
                d0_2 = v_18;
            } else {
                const u32 v_21 = carries<8>(v_20, v_20) ? 1U : 0U;
                const auto v_22 = u8(v_18 - 1U);
                const auto v_23 = u16(v_19 - v_21);
                const auto v_24 = u8(v_20 + v_20);
                if (((v_19 - v_21) & 0x10000U) != 0U) {
                    d0_2 = v_22;
                } else {
                    const u32 v_25 = carries<8>(v_24, v_24) ? 1U : 0U;
                    const auto v_26 = u8(v_22 - 1U);
                    const auto v_27 = u16(v_23 - v_25);
                    const auto v_28 = u8(v_24 + v_24);
                    if (((v_23 - v_25) & 0x10000U) != 0U) {
                        d0_2 = v_26;
                    } else {
                        const u32 v_29 = carries<8>(v_28, v_28) ? 1U : 0U;
                        const auto v_30 = u8(v_26 - 1U);
                        const auto v_31 = u16(v_27 - v_29);
                        const auto v_32 = u8(v_28 + v_28);
                        if (((v_27 - v_29) & 0x10000U) != 0U) {
                            d0_2 = v_30;
                        } else {
                            const u32 v_33 = carries<8>(v_32, v_32) ? 1U : 0U;
                            const auto v_34 = u8(v_30 - 1U);
                            const auto v_35 = u8(v_32 + v_32);
                            if (((v_31 - v_33) & 0x10000U) != 0U) {
                                d0_2 = v_34;
                            } else {
                                if (((u16(v_31 - v_33) - (carries<8>(v_35, v_35) ? 1U : 0U)) & 0x10000U) == 0U) {
                                    return u8(0U);
                                }
                                d0_2 = u8(v_34 - 1U);
                            }
                        }
                    }
                }
            }
        }
    }
    return d0_2;
}

// P1 0x08CBCA..0x08CBE5, animation callback
void CampaignActor::f_08CBCA() {
    if (u8(strike(0x8C676U).hit_class) == 0U) return;
    sound(0x10FAU);
}

// P1 0x08CBE6..0x08CCC9, routine
void CampaignActor::f_08CBE6() {
    water_wake(2U);
    const auto d0 = u32(difficulty(0xF9866U));
    const auto v = u32(word(0x6EU));
    u32 d0_2{};
    if (u16(v) == 0U) {
        d0_2 = d0;
    } else {
        d0_2 = d0 * v;
    }
    word(0x6EU, d0_2 >> 8);
    const auto d0_3 = u32(difficulty(0xF97E4U));
    const auto v_2 = u32(word(0x70U));
    word(0x70U, (d0_3 * (u16(v_2) != 0U ? u32(u16(v_2)) : 0x1EU)) >> 8);
    const auto d0_4 = u8(rng());
    word(0x70U, word(0x70U) + (d0_4 & 7U));
    if (word(0x72U) == 0U) word(0x72U, 0x5AU);
    release_palettes();
    palette(0x20EU, 0U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    const auto v_3 = u32(word(0x74U));
    if (u16(v_3) != 0U && u16(v_3) != 7U && u16(v_3) != 5U && u16(v_3) != 6U) snap_to_floor();
    refresh();
    if (s16(word(0x3CU) - 0xA0U) < 0) byte(0x13U) |= 1U;
    refresh();
    word(0x82U, (s16(word(0x3CU) - 0xA0U) >> 2) + 0xA0U);
    word(0x84U, u16(rng()));
    f_08C6B6();
    f_08C866();
}

// P1 0x08CD3E..0x08CD79, routine
bool CampaignActor::f_08CD3E() {
    if (!bit(0x7AU, 1U) || byte(0x6BU) != 0x40U) return false;
    if (f_078678(word(0x3CU), u16(word(0x40U) + 0x10U)) < 0x40U) return false;
    return true;
}

// P1 0x08CDA0..0x08CDE3, routine
void CampaignActor::f_08CDA0() {
    const auto got = f_0873F2();
    const u16 d0 = got.d0;
    const u8 d1 = got.d1;
    if (s16(d0) < 0) return;
    byte(0x7CU) = u8(d0);
    if (bit(0x14U, 5U) && (d1 & 1U) != 0U) {
        set(0x8DD3AU);
        return;
    }
    if (!bit(0x14U, 4U) || (d1 & 2U) == 0U) return;
    set(0x8DE48U);
}

// P1 0x08CE16..0x08CE23, state
void CampaignActor::f_08CE16() {
    f_08CBE6();
    byte(0x7FU) = 2U;
    f_08CE86();
}

// P1 0x08CE24..0x08CE31, state
void CampaignActor::f_08CE24() {
    f_08CBE6();
    byte(0x7FU) = 0x10U;
    f_08CE86();
}

// P1 0x08CE4E..0x08CE5B, state
void CampaignActor::f_08CE4E() {
    f_08CBE6();
    byte(0x7FU) = 4U;
    f_08CE86();
}

// P1 0x08CE86..0x08CF57, routine
void CampaignActor::f_08CE86() {
    const auto v = u32(word(0x74U));
    if (u16(v) == 2U) {
        set(0x8DB8EU);
        return;
    }
    if (u16(v) == 3U) {
        byte(0x13U) &= 0xFEU;
        set(0x8E010U);
        return;
    }
    if (u16(v) == 4U) {
        byte(0x13U) |= 1U;
        set(0x8E010U);
        return;
    }
    if (u16(v) == 7U) {
        set(0x8CF58U);
        return;
    }
    if (u16(v) == 5U) {
        byte(0x13U) &= 0xFEU;
        set(0x8CFA0U);
        return;
    }
    if (u16(v) == 6U) {
        byte(0x13U) |= 1U;
        set(0x8CFA0U);
        return;
    }
    if ((word(0x76U) & 1U) != 0U) {
        if ((u16(floor_below(0U).d6) & 0x200U) != 0U) {
            set(0x8D450U);
            return;
        }
    }
    const auto got = floor_below(0xFFFFU);
    const auto d6 = u8(got.d6);
    const auto d7 = u32(got.d7);
    if (u16(d7 >> 16) == 3U) {
        set(0x8D01EU);
        return;
    }
    if ((d6 & 1U) == 0U) {
        set(0x8D2D8U);
        return;
    }
    set(0x8D95AU);
}

// P1 0x08CF58..0x08CF85, state
void CampaignActor::f_08CF58() {
    strike(0x8C6A6U);
    anim(0x75966U, 0x100U);
    lng(0x60U, 0U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    set(0x8CF86U);
    f_08CF86();
}

// P1 0x08CF86..0x08CF9F, state
void CampaignActor::f_08CF86() {
    collide_surface();
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8D01EU);
    f_08E19A();
}

// P1 0x08CFA0..0x08CFBB, state
void CampaignActor::f_08CFA0() {
    f_003094();
    anim(0x75904U, 0x100U);
    set(0x8CFBCU);
    f_08CFBC();
}

// P1 0x08CFBC..0x08CFE5, state
void CampaignActor::f_08CFBC() {
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    collide_surface();
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8CFE6U);
    f_08E19A();
}

// P1 0x08CFE6..0x08D003, state
void CampaignActor::f_08CFE6() {
    anim(0x742DEU, 0x100U);
    lng(0x60U, 0U);
    set(0x8D004U);
    f_08D004();
}

// P1 0x08D004..0x08D01D, state
void CampaignActor::f_08D004() {
    slide_surface();
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8D01EU);
    f_08E19A();
}

// P1 0x08D152..0x08D16F, state
void CampaignActor::f_08D152() {
    anim(0x74580U, 0x100U);
    lng(0x60U, 0U);
    set(0x8D170U);
    f_08D170();
}

// P1 0x08D170..0x08D193, state
void CampaignActor::f_08D170() {
    if (!bit(0x13U, 6U)) {
        f_08D95A();
        return;
    }
    slide_surface();
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8D01EU);
    f_08E19A();
}

// P1 0x08D40A..0x08D435, state
void CampaignActor::f_08D40A() {
    anim(0x73D78U, 0x100U);
    lng(0x60U, bit(0x13U, 0U) ? 0x10000U : 0xFFFF0000U);
    set(0x8D436U);
    f_08D436();
}

// P1 0x08D436..0x08D44F, state
void CampaignActor::f_08D436() {
    slide_surface();
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8D450U);
    f_08E19A();
}

// P1 0x08D450..0x08D483, state
void CampaignActor::f_08D450() {
    anim(0x759AAU, 0x100U);
    lng(0x30U, bit(0x13U, 0U) ? 0x18000U : 0xFFFE8000U);
    lng(0x34U, 0U);
    set(0x8D484U);
    f_08D484();
}

// P1 0x08D484..0x08D4AB, state
void CampaignActor::f_08D484() {
    word(0x1EU, 0xE0ECU);
    drop_surface();
    const auto d6 = u16(flags);
    if ((d6 & 0x200U) == 0U) set(0x8D4ACU);
    tick();
    f_08CDA0();
    f_08E19A();
}

// P1 0x08D4AC..0x08D4C9, state
void CampaignActor::f_08D4AC() {
    anim(0x75A1AU, 0x100U);
    lng(0x60U, 0U);
    set(0x8D4CAU);
    f_08D4CA();
}

// P1 0x08D4CA..0x08D4E9, state
void CampaignActor::f_08D4CA() {
    slide_surface();
    word(0x1EU, 0xE0ECU);
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8D01EU);
    f_08E19A();
}

// P1 0x08D4EA..0x08D4FF, state
void CampaignActor::f_08D4EA() {
    anim(0x73D78U, 0x100U);
    set(0x8D500U);
    f_08D500();
}

// P1 0x08D500..0x08D52D, state
void CampaignActor::f_08D500() {
    lng(0x60U, lng(0x60U) - (s32(lng(0x60U)) >> 3));
    if (!bit(0x13U, 6U)) {
        f_08D95A();
        return;
    }
    slide_surface();
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8D01EU);
    f_08E19A();
}

// P1 0x08D52E..0x08D54B, state
void CampaignActor::f_08D52E() {
    anim(0x7455EU, 0x100U);
    lng(0x60U, 0U);
    set(0x8D54CU);
    f_08D54C();
}

// P1 0x08D54C..0x08D56F, state
void CampaignActor::f_08D54C() {
    if (!bit(0x13U, 6U)) {
        f_08D95A();
        return;
    }
    slide_surface();
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8D2D8U);
    f_08E19A();
}

// P1 0x08D570..0x08D583, state
void CampaignActor::f_08D570() {
    anim(0x73F98U, 0x100U);
    word(0x6EU, word(0x70U));
    lng(0x60U, 0U);
    set(0x8D5BCU);
    f_08D5BC();
}

// P1 0x08D584..0x08D597, state
void CampaignActor::f_08D584() {
    anim(0x7420CU, 0x100U);
    word(0x6EU, word(0x70U));
    lng(0x60U, 0U);
    set(0x8D5BCU);
    f_08D5BC();
}

// P1 0x08D598..0x08D5BB, state
void CampaignActor::f_08D598() {
    anim(0x74194U, 0x100U);
    word(0x6EU, word(0x70U));
    lng(0x60U, 0U);
    set(0x8D5BCU);
    f_08D5BC();
}

// P1 0x08D5BC..0x08D5EF, state
void CampaignActor::f_08D5BC() {
    stand();
    if (!bit(0x13U, 6U)) {
        fall_surface();
    } else {
        slide_surface();
    }
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8D01EU);
    f_08E19A();
}

// P1 0x08D5F0..0x08D61D, state
void CampaignActor::f_08D5F0() {
    anim(0x73EF6U, 0x100U);
    lng(0x60U, 0U);
    f_08C848(u16(0x100U), word(0x3CU), word(0x40U));
    set(0x8D61EU);
    f_08D61E();
}

// P1 0x08D61E..0x08D637, state
void CampaignActor::f_08D61E() {
    slide_surface();
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8DAC6U);
    f_08E19A();
}

// P1 0x08D638..0x08D683, state
void CampaignActor::f_08D638() {
    if (f_0D4320(byte(0x7EU)).d0 != 0U) {
        f_08D570();
        return;
    }
    anim(0x73CF4U, 0x100U);
    if (!bit(0x7AU, 0U)) byte(0x13U) = u8(byte(0x13U) ^ 1U);
    lng(0x60U, bit(0x13U, 0U) ? 0x40000U : 0xFFFC0000U);
    set(0x8D684U);
    f_08D684();
}

// P1 0x08D684..0x08D6D5, state
void CampaignActor::f_08D684() {
    if (!bit(0x13U, 6U)) {
        f_08D95A();
        return;
    }
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) {
        f_08D4EA();
        return;
    }
    if (u16(r16(a0 + 0x3CU) - word(0x3CU) + 0x40U) < 0x80U) set(0x8D6D6U);
    slide_surface();
    tick();
    if (!bit(0x14U, 0U)) {
        f_08CDA0();
        f_08E19A();
        return;
    }
    set(0x8D838U);
    f_08CDA0();
    f_08E19A();
}

// P1 0x08D6D6..0x08D713, state
void CampaignActor::f_08D6D6() {
    anim(0x755E6U, 0x100U);
    lng(0x30U, lng(0x60U));
    lng(0x34U, 0x8A000U);
    const u32 d0 = bit(0x13U, 0U) ? 0x20000U : 0xFFFE0000U;
    lng(0x60U, d0);
    lng(0x30U, d0);
    set(0x8D714U);
    f_08D714();
}

// P1 0x08D714..0x08D751, state
void CampaignActor::f_08D714() {
    f_08CABA();
    tick();
    if (sword(0x34U) < 0) {
        if (u8(strike(0x8C686U).hit_class) == 5U) set(0x8D752U);
    }
    if (!bit(0x13U, 6U)) {
        f_08E19A();
        return;
    }
    set(0x8D800U);
    f_08E19A();
}

// P1 0x08D752..0x08D767, state
void CampaignActor::f_08D752() {
    anim(0x75660U, 0x100U);
    set(0x8D768U);
    f_08D768();
}

// P1 0x08D768..0x08D7BB, state
void CampaignActor::f_08D768() {
    lng(0x30U, lng(0x30U) + (s32(lng(0x60U) - lng(0x30U)) >> 5));
    lng(0x34U, lng(0x34U) + (s32(0xFFF00000U - lng(0x34U)) >> 5));
    collide_surface();
    tick();
    if (u8(strike(0x8C696U).hit_class) != 0U) set(0x8D7BCU);
    if (!bit(0x13U, 6U)) {
        f_08E19A();
        return;
    }
    set(0x8D800U);
    f_08E19A();
}

// P1 0x08D7BC..0x08D7C1, state
void CampaignActor::f_08D7BC() {
    set(0x8D7C2U);
    f_08D7C2();
}

// P1 0x08D7C2..0x08D7FF, state
void CampaignActor::f_08D7C2() {
    lng(0x30U, lng(0x30U) + (s32(lng(0x60U) - lng(0x30U)) >> 5));
    lng(0x34U, lng(0x34U) + (s32(0xFFF00000U - lng(0x34U)) >> 5));
    collide_surface();
    tick();
    if (!bit(0x13U, 6U)) {
        f_08E19A();
        return;
    }
    set(0x8D800U);
    f_08E19A();
}

// P1 0x08D800..0x08D81D, state
void CampaignActor::f_08D800() {
    anim(0x75694U, 0x100U);
    lng(0x60U, 0U);
    set(0x8D81EU);
    f_08D81E();
}

// P1 0x08D81E..0x08D837, state
void CampaignActor::f_08D81E() {
    slide_surface();
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8D01EU);
    f_08E19A();
}

// P1 0x08D838..0x08D86F, state
void CampaignActor::f_08D838() {
    lng(0x34U, 0x8A000U);
    const u32 d0 = bit(0x13U, 0U) ? 0x20000U : 0xFFFE0000U;
    lng(0x60U, d0);
    lng(0x30U, d0);
    anim(0x74984U, 0x100U);
    set(0x8D870U);
    f_08D870();
}

// P1 0x08D870..0x08D8AD, state
void CampaignActor::f_08D870() {
    lng(0x30U, lng(0x30U) + (s32(lng(0x60U) - lng(0x30U)) >> 5));
    lng(0x34U, lng(0x34U) + (s32(0xFFF00000U - lng(0x34U)) >> 5));
    collide_surface();
    tick();
    if (!bit(0x13U, 6U)) {
        f_08E19A();
        return;
    }
    set(0x8D9CAU);
    f_08E19A();
}

// P1 0x08D8AE..0x08D8DF, state
void CampaignActor::f_08D8AE() {
    anim(0x74A94U, 0x100U);
    lng(0x30U, 0U);
    lng(0x60U, 0U);
    lng(0x34U, 0x8A000U);
    set(0x8D988U);
    f_08D988();
}

// P1 0x08D8E0..0x08D91B, state
void CampaignActor::f_08D8E0() {
    anim(0x74A94U, 0x100U);
    const u32 d0 = !bit(0x13U, 0U) ? 0x30000U : 0xFFFD0000U;
    lng(0x60U, d0);
    lng(0x30U, d0);
    lng(0x34U, 0x20000U);
    set(0x8D988U);
    f_08D988();
}

// P1 0x08D95A..0x08D987, state
void CampaignActor::f_08D95A() {
    lng(0x30U, 0U);
    anim(0x74A94U, 0x100U);
    lng(0x60U, 0U);
    lng(0x34U, 0U);
    set(0x8D988U);
    f_08D988();
}

// P1 0x08D988..0x08D9C9, state
void CampaignActor::f_08D988() {
    lng(0x30U, lng(0x30U) + (s32(lng(0x60U) - lng(0x30U)) >> 5));
    lng(0x34U, lng(0x34U) + (s32(0xFFF00000U - lng(0x34U)) >> 5));
    collide_surface();
    const auto carry = tick();
    if (!carry || !bit(0x13U, 6U)) {
        f_08E19A();
        return;
    }
    set(0x8D9CAU);
    f_08E19A();
}

// P1 0x08D9CA..0x08D9E7, state
void CampaignActor::f_08D9CA() {
    anim(0x7478EU, 0x100U);
    lng(0x60U, 0U);
    set(0x8D9E8U);
    f_08D9E8();
}

// P1 0x08D9E8..0x08DA0B, state
void CampaignActor::f_08D9E8() {
    if (!bit(0x13U, 6U)) {
        f_08D95A();
        return;
    }
    slide_surface();
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8D01EU);
    f_08E19A();
}

// P1 0x08DA0C..0x08DA2F, state
void CampaignActor::f_08DA0C() {
    anim(0x73E76U, 0x100U);
    lng(0x30U, lng(0x60U));
    lng(0x60U, 0U);
    set(0x8DA30U);
    f_08DA30();
}

// P1 0x08DA30..0x08DA71, state
void CampaignActor::f_08DA30() {
    lng(0x30U, lng(0x30U) + (s32(lng(0x60U) - lng(0x30U)) >> 5));
    lng(0x34U, lng(0x34U) + (s32(0xFFF00000U - lng(0x34U)) >> 5));
    collide_surface();
    const auto carry = tick();
    if (!carry || !bit(0x13U, 6U)) {
        f_08E180();
        return;
    }
    set(0x8DA72U);
    f_08E180();
}

// P1 0x08DA72..0x08DAA1, state
void CampaignActor::f_08DA72() {
    anim(0x73ED0U, 0x100U);
    word(0x80U, (u8(rng()) & 0x3FU) + 0x10U);
    lng(0x60U, 0U);
    set(0x8DAA2U);
    f_08DAA2();
}

// P1 0x08DAA2..0x08DAC5, state
void CampaignActor::f_08DAA2() {
    if (!bit(0x13U, 6U)) {
        f_08DCD0();
        return;
    }
    slide_surface();
    if (!tick()) {
        f_08E180();
        return;
    }
    set(0x8DAC6U);
    f_08E180();
}

// P1 0x08DAC6..0x08DAF9, state
void CampaignActor::f_08DAC6() {
    if (f_08CD3E()) {
        const auto d0 = u8(rng());
        word(0x80U, word(0x80U) + (d0 & 0x1FU));
    }
    anim(0x7477CU, 0x100U);
    lng(0x60U, 0U);
    set(0x8DAFAU);
    f_08DAFA();
}

// P1 0x08DAFA..0x08DB2B, state
void CampaignActor::f_08DAFA() {
    if (!bit(0x13U, 6U)) {
        f_08DCD0();
        return;
    }
    slide_surface();
    tick();
    const auto v = u16(word(0x82U) - word(0x3CU));
    if ((s16(v) >= 0 ? v : u16(0U - v)) < 0x10U) {
        f_08DB2C();
        return;
    }
    set(0x8DB8EU);
    f_08DB2C();
}

// P1 0x08DB2C..0x08DB8D, routine
void CampaignActor::f_08DB2C() {
    const u8 d0 = f_08CAF0();
    if (d0 != 0U) {
        if (d0 != 1U) {
            set(0x8DC8EU);
        } else {
            set(0x8DC46U);
        }
    }
    const auto v = word(0x80U);
    word(0x80U, v - 1U);
    if (s16(v - 1U) < 0) set(0x8DC8EU);
    if (!bit(0x7AU, 0U)) set(0x8DBFAU);
    if (word(0x72U) == 0U) set(0x8E338U);
    if (byte(0x6BU) == 0x40U) {
        f_08E180();
        return;
    }
    set(0x8DC8EU);
    f_08E180();
}

// P1 0x08DB8E..0x08DBD5, state
void CampaignActor::f_08DB8E() {
    anim(0x74738U, 0x100U);
    const auto d0 = u32(s32(lng(0x82U) - lng(0x3CU)) >> 5);
    lng(0x60U, s32(d0) <= 0x18000 ? (s32(d0) >= -0x18000 ? d0 : 0xFFFE8000U) : 0x18000U);
    set(0x8DBD6U);
    f_08DBD6();
}

// P1 0x08DBD6..0x08DBF9, state
void CampaignActor::f_08DBD6() {
    if (!bit(0x13U, 6U)) {
        f_08DCD0();
        return;
    }
    slide_surface();
    if (!tick()) {
        f_08DB2C();
        return;
    }
    set(0x8DAC6U);
    f_08DB2C();
}

// P1 0x08DBFA..0x08DC21, state
void CampaignActor::f_08DBFA() {
    if (bit(0x7AU, 2U)) {
        f_08DC8E();
        return;
    }
    anim(0x758A6U, 0x100U);
    lng(0x60U, 0U);
    set(0x8DC22U);
    f_08DC22();
}

// P1 0x08DC22..0x08DC45, state
void CampaignActor::f_08DC22() {
    if (!bit(0x13U, 6U)) {
        f_08DCD0();
        return;
    }
    slide_surface();
    if (!tick()) {
        f_08E180();
        return;
    }
    set(0x8DAC6U);
    f_08E180();
}

// P1 0x08DC46..0x08DC69, state
void CampaignActor::f_08DC46() {
    anim(0x7406AU, 0x100U);
    word(0x6EU, word(0x70U));
    lng(0x60U, 0U);
    set(0x8DC6AU);
    f_08DC6A();
}

// P1 0x08DC6A..0x08DC8D, state
void CampaignActor::f_08DC6A() {
    if (!bit(0x13U, 6U)) {
        f_08DCD0();
        return;
    }
    slide_surface();
    if (!tick()) {
        f_08E180();
        return;
    }
    set(0x8DAC6U);
    f_08E180();
}

// P1 0x08DC8E..0x08DCAB, state
void CampaignActor::f_08DC8E() {
    anim(0x74328U, 0x100U);
    lng(0x60U, 0U);
    set(0x8DCACU);
    f_08DCAC();
}

// P1 0x08DCAC..0x08DCCF, state
void CampaignActor::f_08DCAC() {
    if (!bit(0x13U, 6U)) {
        f_08DCD0();
        return;
    }
    slide_surface();
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8D01EU);
    f_08E19A();
}

// P1 0x08DCD0..0x08DCFB, state
void CampaignActor::f_08DCD0() {
    anim(0x73EAAU, 0x100U);
    lng(0x30U, lng(0x60U));
    lng(0x60U, 0U);
    lng(0x34U, 0U);
    set(0x8DCFCU);
    f_08DCFC();
}

// P1 0x08DCFC..0x08DD39, state
void CampaignActor::f_08DCFC() {
    lng(0x30U, lng(0x30U) + (s32(lng(0x60U) - lng(0x30U)) >> 5));
    lng(0x34U, lng(0x34U) + (s32(0xFFF00000U - lng(0x34U)) >> 5));
    collide_surface();
    tick();
    if (!bit(0x13U, 6U)) {
        f_08E19A();
        return;
    }
    set(0x8DA72U);
    f_08E19A();
}

// P1 0x08DD3A..0x08DD55, state
void CampaignActor::f_08DD3A() {
    byte(0x13U) &= 0xFEU;
    anim(0x74BE6U, 0x100U);
    set(0x8DD56U);
    f_08DD56();
}

// P1 0x08DD56..0x08DD7B, state
void CampaignActor::f_08DD56() {
    lng(0x34U, 0U);
    f_0874D8(byte(0x7CU));
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8DD7CU);
    f_08E19A();
}

// P1 0x08DD7C..0x08DD99, state
void CampaignActor::f_08DD7C() {
    anim(0x74C26U, 0x100U);
    lng(0x34U, 0x15555U);
    set(0x8DD9AU);
    f_08DD9A();
}

// P1 0x08DD9A..0x08DDE1, state
void CampaignActor::f_08DD9A() {
    const u16 d0 = f_0874D8(byte(0x7CU));
    if (s16(d0) >= 0) {
        if (d0 < 0x24U) set(0x8DDE2U);
    } else {
        set(0x8D95AU);
    }
    if (u8(track_done(0x20U, tick())) == 0U) {
        f_08E19A();
        return;
    }
    anim(0x74C26U, 0x100U);
    f_08E19A();
}

// P1 0x08DDE2..0x08DE07, state
void CampaignActor::f_08DDE2() {
    anim(0x74C98U, 0x100U);
    lng(0x30U, 0U);
    lng(0x34U, 0x30000U);
    set(0x8DE08U);
    f_08DE08();
}

// P1 0x08DE08..0x08DE47, state
void CampaignActor::f_08DE08() {
    lng(0x34U, 0U);
    f_0874D8(byte(0x7CU));
    if (u16(u32(track_done(0x20U, tick()))) == 0U) {
        f_08E19A();
        return;
    }
    lng(0x30U, 0xFFFE0000U);
    lng(0x60U, 0xFFFE0000U);
    lng(0x34U, 0x20000U);
    set(0x8DA0CU);
    f_08E19A();
}

// P1 0x08DE48..0x08DE6B, state
void CampaignActor::f_08DE48() {
    byte(0x13U) &= 0xFEU;
    anim(0x74D62U, 0x100U);
    lng(0x34U, 0U);
    set(0x8DE6CU);
    f_08DE6C();
}

// P1 0x08DE6C..0x08DE89, state
void CampaignActor::f_08DE6C() {
    f_0874D8(byte(0x7CU));
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8DE8AU);
    f_08E19A();
}

// P1 0x08DE8A..0x08DEA7, state
void CampaignActor::f_08DE8A() {
    anim(0x74E58U, 0x100U);
    lng(0x34U, 0xFFFEAAABU);
    set(0x8DEA8U);
    f_08DEA8();
}

// P1 0x08DEA8..0x08DEEB, state
void CampaignActor::f_08DEA8() {
    if (s16(f_0874D8(byte(0x7CU))) < 0) set(0x8D95AU);
    if (tick()) anim(0x74E58U, 0x100U);
    if (!bit(0x13U, 6U)) {
        f_08E19A();
        return;
    }
    set(0x8DEECU);
    f_08E19A();
}

// P1 0x08DEEC..0x08DF11, state
void CampaignActor::f_08DEEC() {
    anim(0x74EC4U, 0x100U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    set(0x8DF12U);
    f_08DF12();
}

// P1 0x08DF12..0x08DF2B, state
void CampaignActor::f_08DF12() {
    collide_surface();
    if (!tick()) {
        f_08E19A();
        return;
    }
    set(0x8D01EU);
    f_08E19A();
}

// P1 0x08DF74..0x08DFAF, state
void CampaignActor::f_08DF74() {
    if (s16(f_0874D8(byte(0x7CU))) < 0) set(0x8D95AU);
    if (!tick()) {
        f_08E19A();
        return;
    }
    if (s32(lng(0x60U)) < 0) {
        set(0x8DE8AU);
        f_08E19A();
        return;
    }
    set(0x8DD7CU);
    f_08E19A();
}

// P1 0x08DFB0..0x08DFCD, state
void CampaignActor::f_08DFB0() {
    anim(0x75742U, 0x100U);
    lng(0x60U, 0U);
    set(0x8DFCEU);
    f_08DFCE();
}

// P1 0x08DFCE..0x08DFF7, state
void CampaignActor::f_08DFCE() {
    slide_surface();
    if (tick()) set(0x8D01EU);
    if (bit(0x13U, 6U)) {
        f_08E19A();
        return;
    }
    set(0x8D95AU);
    f_08E19A();
}

// P1 0x08E010..0x08E039, state
void CampaignActor::f_08E010() {
    const auto d0 = u8(rng());
    anim(r32((d0 & 0xCU) + 0x8DFF8U), 0x100U);
    lng(0x60U, 0U);
    set(0x8E03AU);
    f_08E03A();
}

// P1 0x08E03A..0x08E0E1, state
void CampaignActor::f_08E03A() {
    r.cycles += 16U + (!bit(0x13U, 6U) ? 10U : 12U);
    if (!bit(0x13U, 6U)) {
        f_08D95A();
        return;
    }
    slide_surface();
    const bool ended = tick();
    r.cycles += 40U + (ended ? 12U + 20U : 10U) + 16U + 10U;      // the last 10: 0x08E0DE
    if (ended) set(0x8E010U);
    r.cycles += bit(0x7AU, 2U) ? 10U : 12U + 24U;
    if (bit(0x7AU, 2U)) {
        f_08E19A();
        return;
    }
    if (f_09F1BC(u16(0U))) {
        r.cycles += 10U;
        f_08E19A();
        return;
    }
    r.cycles += 12U + 24U;
    if (f_09F1BC(u16(1U))) {
        r.cycles += 10U;
        f_08E19A();
        return;
    }
    const auto carry = f_0022D4(0x101494U);
    r.cycles += 12U + 32U + (!carry ? 10U : 12U + 12U + (r8(0x10150CU) == 0U ? 10U : 12U));
    if (carry && r8(0x10150CU) == 0U) {
        f_08E19A();
        return;
    }
    const auto carry_2 = f_0022D4(0x10153CU);
    r.cycles += 32U + (!carry_2 ? 10U : 12U + 12U + (r8(0x1015B4U) == 0U ? 10U : 12U));
    if (carry_2 && r8(0x1015B4U) == 0U) {
        f_08E19A();
        return;
    }
    const bool out_of_reach = f_003462(0U, 0U, 0x8E008U).carry;
    r.cycles += 28U + (out_of_reach ? 10U : 12U + 20U) + 56U;
    if (!out_of_reach) set(0x8E0E2U);
    if (f_078678(word(0x3CU), u16(word(0x40U) + 0x10U)) == 0U) {
        r.cycles += 10U;
        f_08E19A();
        return;
    }
    r.cycles += 12U + 20U;
    set(0x8E0E2U);
    f_08E19A();
}

// P1 0x08E0E2..0x08E111, state
void CampaignActor::f_08E0E2() {
    sound(0x104AU);
    anim(0x74614U, 0x100U);
    if (bit(0x7AU, 0U)) {
        set(0x8E112U);
        f_08E112();
        return;
    }
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    set(0x8E112U);
    f_08E112();
}

// P1 0x08E112..0x08E16F, state
void CampaignActor::f_08E112() {
    if (bit(0x13U, 6U)) {
        stand();
    } else {
        fall_surface();
    }
    if (!tick()) {
        f_08E19A();
        return;
    }
    word(0x40U, word(0x40U) + 0x20U);
    word(0x3CU, word(0x3CU) + 0x40U);
    f_0785CA();
    word(0x3CU, word(0x3CU) - 0x80U);
    f_0785CA();
    word(0x3CU, word(0x3CU) + 0x40U);
    f_0785CA();
    word(0x40U, word(0x40U) - 0x20U);
    set(0x8D2D8U);
    f_08E19A();
}

// P1 0x08E180..0x08E199, routine
void CampaignActor::f_08E180() {
    hurt();
    if (!bit(0x14U, 7U)) {
        f_08E1B4();
        return;
    }
    react(true);
    if (gone) return;
    f_08E1B4();
}

// P1 0x08E19A..0x08E1B3, routine
void CampaignActor::f_08E19A() {
    hurt();
    r.cycles += 36U + (!bit(0x14U, 7U) ? 10U : 12U + 20U) + 10U;
    if (!bit(0x14U, 7U)) {
        f_08E1B4();
        return;
    }
    react();
    if (gone) return;
    f_08E1B4();
}

// P1 0x08E1B4..0x08E1CF, routine
void CampaignActor::f_08E1B4() {
    r.cycles += 46U;
    f_08C6B6();
    if (!offscreen(0x8E170U)) {
        r.cycles += 10U + 10U;
        f_08C866();
        return;
    }
    r.cycles += 12U + 12U;
    leave();
}

// P1 0x08E1D0..0x08E1F1, routine
void CampaignActor::f_08E1D0() {
    word(0x6CU, 2U);
    word(0x6EU, 0U);
    word(0x72U, 0U);
    word(0x76U, 0U);
    word(0x74U, 0U);
    f_08CBE6();
    word(0x6EU, 0xFFFFU);
}

// P1 0x08E1F2..0x08E1FD, state
void CampaignActor::f_08E1F2() {
    f_08E1D0();
    byte(0x7AU) |= 0x80U;
    f_08E324();
}

// P1 0x08E20E..0x08E219, state
void CampaignActor::f_08E20E() {
    f_08E1D0();
    byte(0x7AU) &= 0x7FU;
    f_08E338();
}

// P1 0x08E21A..0x08E225, state
void CampaignActor::f_08E21A() {
    f_08E1D0();
    byte(0x7AU) |= 0x80U;
    f_08E232();
}

// P1 0x08E226..0x08E231, state
void CampaignActor::f_08E226() {
    f_08E1D0();
    byte(0x7AU) &= 0x7FU;
    f_08E232();
}

// P1 0x08E232..0x08E2A3, state
void CampaignActor::f_08E232() {
    lng(0x86U, u8(rng()) - 0x80U);
    if (!bit(0x7AU, 7U)) {
        anim(0x73CF4U, 0x100U);
    } else {
        anim(0x74B3EU, 0x100U);
    }
    const auto d0 = u32(rng());
    lng(0x60U, bit(0x13U, 0U) ? d0 + 0x40000U : 0U - (d0 + 0x40000U));
    lng(0x82U, lng(0x3CU));
    set(0x8E2A4U);
    enter(0x8E2A4U);
}

// P1 0x08E324..0x08E337, state
void CampaignActor::f_08E324() {
    anim(0x742DEU, 0x100U);
    set(0x8E34EU);
    enter(0x8E34EU);
}

// P1 0x08E338..0x08E34D, state
void CampaignActor::f_08E338() {
    anim(0x74328U, 0x100U);
    set(0x8E34EU);
    enter(0x8E34EU);
}

// P1 0x08E372..0x08E3A3, state
void CampaignActor::f_08E372() {
    anim(0x7559EU, 0x100U);
    lng(0x60U, bit(0x13U, 0U) ? 0x10000U : 0xFFFF0000U);
    lng(0x82U, lng(0x3CU));
    set(0x8E3A4U);
    enter(0x8E3A4U);
}

// P1 0x08E412..0x08E441, state
void CampaignActor::f_08E412() {
    const u32 d0 = bit(0x13U, 0U) ? 0x20000U : 0xFFFE0000U;
    lng(0x60U, d0);
    lng(0x30U, d0);
    anim(0x74984U, 0x100U);
    set(0x8E442U);
    enter(0x8E442U);
}

// P1 0x08E480..0x08E49D, state
void CampaignActor::f_08E480() {
    anim(0x7478EU, 0x100U);
    lng(0x60U, 0U);
    set(0x8E49EU);
    enter(0x8E49EU);
}

// P1 0x08E598..0x08E5FB, routine
void CampaignActor::f_08E598() {
    w8(0x1011BCU, 0U);
    f_078B4A(u16(0x7021U), u16(0x320U), u16(0x26U), u16(0x1EU), 0U);
    f_078B4A(u16(0x701FU), u16(0U), u16(0x28U), u16(1U), 0U);
    f_078B4A(u16(0x7000U), u16(0U), u16(0x28U), u16(1U), 0U);
    f_078B4A(u16(0x7000U), u16(0U), u16(1U), u16(0x20U), 0U);
    f_078B4A(u16(0x74E0U), u16(0U), u16(1U), u16(0x20U), 0U);
    level_label();
}

// P1 0x08E734..0x08E75D, state
void CampaignActor::f_08E734() {
    w8(0x10C313U, 0xFFU);
    w8(0x10C312U, 0U);
    w32(0x10C360U, 0U);
    w8(0x10F003U, 3U);
    f_085E2E(u16(0x7FFFU));
    set(0x8E75EU);
    f_08E75E();
}

// P1 0x08E75E..0x08E771, state
void CampaignActor::f_08E75E() {
    if (f_085E44() != 0U) return;
    set(0x8E772U);
    enter(0x8E772U);
}

// P1 0x08F078..0x08F093, routine
void CampaignActor::f_08F078() {
    f_002750();
    w8(0x10C31CU, 0U);
    f_04A40E();
    f_092980();
    f_0D3E06();
    f_08F094();
}

// P1 0x08F094..0x08F0E3, routine
void CampaignActor::f_08F094() {
    w8(0x10C322U, 0U);
    w8(0x10C323U, 0U);
    f_000DAE();
    w8(0x10C31DU, 0U);
    f_09F0B4();
    f_077B46();
    f_05D8FA();
    f_00848E();
    f_0873C8();
    f_098996();
    w8(0x10C35DU, 0U);
    w8(0x10C35EU, 0U);
    w32(0x10C314U, 0x8ED2CU);
    w32(0x10C318U, 0x8ED2CU);
}

// P1 0x08F13E..0x08F14B, routine
bool CampaignActor::f_08F13E() {
    return r8(0x10C31CU) == 0U ? false : true;
}

// P1 0x08F14C..0x08F159, routine
bool CampaignActor::f_08F14C() {
    return r8(0x10C322U) == 0U ? false : true;
}

// P1 0x08F15A..0x08F181, routine
void CampaignActor::f_08F15A() {
    f_08F078();
    f_08E598();
    const auto v = r16(0x10C31EU);
    const auto v_2 = u16(v + v);
    lng(0x72U, r32(s16(v_2 + v_2) + 0x8ED3CU) + s16(r16(0x10C320U) * 0x16U));
    f_08F182();
}

// P1 0x08F182..0x08F24B, routine
void CampaignActor::f_08F182() {
    f_08F094();
    w8(0x10C312U, 0xFFU);
    free_children();
    f_002410(0x1013ECU);
    f_09283E();
    f_09F1B6(u8(0U));
    f_09F1B6(u8(1U));
    f_085EC8();
    f_07905C();
    f_085E56(0x7902EU);
    const auto a4 = lng(0x72U);
    word(0x7CU, r16(a4 + 0x12U));
    w8(0x10C326U, r8(a4 + 0x14U));
    w8(0x10C327U, 0U);
    scene_sprites(r32(a4));
    scene_camera(r32(lng(0x72U) + 4U));
    w32(0x10C360U, r32(lng(0x72U) + 8U));
    f_090678(r16(lng(0x72U) + 0x10U));
    f_08FEE4(r32(lng(0x72U) + 0xCU));
    lng(0x72U, lng(0x72U) + 0x16U);
    lng(0x6CU, 0xA0000U);
    byte(0x70U) = f_0013EA();
    byte(0x71U) = 0xFFU;
}

// P1 0x08F352..0x08F357, state
void CampaignActor::f_08F352() {
    word(0x1EU, 0xFFFFU);
    f_08F358();
}

// P1 0x08F358..0x08F3AB, routine
void CampaignActor::f_08F358() {
    f_08F15A();
    spawn(0xBE184U, 0U);
    const auto v = u32(word(0x7CU));
    if (u16(v) != 0U) {
        word(0x7AU, v);
        sound(u16(v));
    }
    if (r8(0x100088U) != 2U) f_072E54(u16(0x71C3U));
    word(0x76U, f_085F4E(u16(0U), u16(0U), u16(0U), u8(0xAU)));
    set(0x8F3ACU);
    f_08F3AC();
}

// P1 0x08F3AC..0x08F3ED, state
void CampaignActor::f_08F3AC() {
    const auto v = u32(word(0x76U));
    word(0x76U, v - 1U);
    if (u16(v) >= 1U) {
        mission_frame();
        return;
    }
    if (r8(0x100088U) != 2U) {
        set(0x8F6AAU);
        mission_frame();
        return;
    }
    spawn(0x6FE12U, 0xEU);
    const auto v_2 = r16(0x10C31EU);
    sound(r16(s16(v_2 + v_2) + 0x8F346U));
    set(0x8F6AAU);
    mission_frame();
}

// P1 0x08F3EE..0x08F43F, state
void CampaignActor::f_08F3EE() {
    f_098D8E();
    w8(0x10C313U, 0U);
    w16(0x10C320U, r16(0x10C320U) + 1U);
    if (r16(lng(0x72U) + 0x12U) != word(0x7AU)) f_002790(u8(0x80U));
    byte(0x5EU) = 0U;
    if (!spawn(0x72D8CU, 0U).made) {
        f_08F448();
        return;
    }
    f_001746();
    set(0x8F440U);
    f_08F440();
}

// P1 0x08F440..0x08F447, state
void CampaignActor::f_08F440() {
    if (byte(0x5EU) == 0U) {
        mission_frame();
        return;
    }
    f_08F448();
}

// P1 0x08F448..0x08F47B, routine
void CampaignActor::f_08F448() {
    f_08F182();
    spawn(0xBE184U, 0U);
    byte(0x5EU) = 0U;
    if (!spawn(0x72DA4U, 0U).made) {
        f_08F484();
        return;
    }
    set(0x8F47CU);
    f_08F47C();
}

// P1 0x08F47C..0x08F483, state
void CampaignActor::f_08F47C() {
    if (byte(0x5EU) == 0U) {
        mission_frame();
        return;
    }
    f_08F484();
}

// P1 0x08F484..0x08F4AB, routine
void CampaignActor::f_08F484() {
    f_001750();
    f_08E598();
    const auto v = u32(word(0x7CU));
    if (u16(v) == word(0x7AU)) {
        w8(0x10C313U, 0xFFU);
        f_08F6AA();
        return;
    }
    sound(u16(v));
    w8(0x10C313U, 0xFFU);
    f_08F6AA();
}

// P1 0x08F4AC..0x08F4B7, state
void CampaignActor::f_08F4AC() {
    word(0x76U, 0x1EU);
    set(0x8F4B8U);
    f_08F4B8();
}

// P1 0x08F4B8..0x08F4E7, state
void CampaignActor::f_08F4B8() {
    const auto v = u32(word(0x76U));
    word(0x76U, v - 1U);
    if (u16(v) != 1U) {
        mission_frame();
        return;
    }
    f_08700E();
    f_001746();
    byte(0x5EU) = 0U;
    spawn(0x52744U, 0U);
    set(0x8F4E8U);
    f_08F4E8();
}

// P1 0x08F4E8..0x08F52B, state
void CampaignActor::f_08F4E8() {
    if (byte(0x5EU) == 0U) {
        mission_frame();
        return;
    }
    f_001750();
    word(0x76U, 0xA0U);
    sound(0x20U);
    byte(0x5EU) = 0U;
    spawn(0x6FE94U, 0U);
    sound(0x1137U);
    set(0x8F52CU);
    f_08F52C();
}

// P1 0x08F52C..0x08F54D, state
void CampaignActor::f_08F52C() {
    const auto v = u32(word(0x76U));
    word(0x76U, v - 1U);
    if (u16(v) >= 1U) {
        mission_frame();
        return;
    }
    word(0x76U, 0x18U);
    f_085F4E(u16(0xFFE1U), u16(0xFFE1U), u16(0xFFE1U), u8(0x18U));
    set(0x8F54EU);
    f_08F54E();
}

// P1 0x08F54E..0x08F5F1, state
void CampaignActor::f_08F54E() {
    const auto v = u32(word(0x76U));
    word(0x76U, v - 1U);
    if (u16(v) >= 1U) {
        mission_frame();
        return;
    }
    w16(0x10C320U, 0U);
    const auto v_2 = u16(r16(0x10C31EU) + 1U);
    w8(0x10E876U, v_2);
    w8(0x10E880U, v_2);
    if (u8(v_2) < 6U) {
        w16(0x10C31EU, v_2);
        f_08F358();
        return;
    }
    w16(0x10C31EU, 0xFFFFU);
    w8(0x10F003U, 0U);
    f_000B64(u8(3U), 0x10FDB6U);
    f_000B64(u8(3U), 0x10FDB7U);
    w8(0x10C312U, 0xFFU);
    free_children();
    f_002410(0x1013ECU);
    f_09283E();
    f_098D8E();
    f_08E598();
    scene_sprites(0U);
    byte(0x5EU) = u8(!spawn(0xC738AU, 0U).made ? 0xFFU : 0U);
    set(0x8F5F2U);
    f_08F5F2();
}

// P1 0x08F5F2..0x08F623, state
void CampaignActor::f_08F5F2() {
    if (byte(0x5EU) == 0U) {
        mission_frame();
        return;
    }
    f_001746();
    w16(0x10C31EU, 6U);
    w16(0x10C320U, 0U);
    f_08F15A();
    f_085F4E(u16(0U), u16(0U), u16(0U), u8(0xAU));
    set(0x8F624U);
    f_08F624();
}

// P1 0x08F624..0x08F637, state
void CampaignActor::f_08F624() {
    if ((r8(0x101400U) & 0x80U) == 0U) {
        mission_frame();
        return;
    }
    f_08F8C4();
}

// P1 0x08F666..0x08F6A9, state
void CampaignActor::f_08F666() {
    word(0x1EU, 0xFFFFU);
    front_layer();
    tick();
    const auto v = u32(word(0x76U));
    word(0x76U, v - 1U);
    if (u16(v) >= 1U) {
        mission_frame();
        return;
    }
    byte(0x70U) = f_0013EA();
    byte(0x71U) = 0xFFU;
    anim(0x8F24CU, 0x100U);
    set(0x8F6D4U);
    f_08F6D4();
}

// P1 0x08F6AA..0x08F6D3, state
void CampaignActor::f_08F6AA() {
    anim(0x8F24CU, 0x100U);
    f_098D7A();
    f_098C24();
    w8(0x10C312U, 0U);
    set(0x8F6D4U);
    f_08F6D4();
}

// P1 0x08F6D4..0x08F8BB, state
void CampaignActor::f_08F6D4() {
    bool carry{};
    u32 v{};
    u16 d0{};
    u16 d0_2{};
    u32 v_2{};
    u8 v_3{};
    u32 v_4{};
    if (r8(0x10C327U) != 0U) w8(0x10C326U, 0U);
    if (r8(0x100088U) != 2U) {
        mission_frame();
        return;
    }
    if (word(0x78U) == 0U) {
        if (f_098D2C()) {
            if (!f_000AFA()) {
                f_002750();
                sound(0x2DU);
                f_001746();
                f_085F4E(u16(0U), u16(0xFFE1U), u16(0xFFE1U), u8(0x30U));
                word(0x76U, 0x20U);
                set(0x8F8BCU);
                f_08F8BC();
                return;
            }
        }
    }
    f_098DAA(byte(0x70U));
    if (f_08FEBA()) {
        if (r8(0x10C31DU) != 0U) {
            f_098C14();
            f_09253E();
            if (word(0x78U) != 0U) word(0x78U, 0x9FFU);
            if (r32(lng(0x72U)) != 0xFFFFFFFFU) {
                set(0x8F3EEU);
                mission_frame();
                return;
            }
            w8(0x10C31CU, 0xFFU);
            set(0x8F4ACU);
            mission_frame();
            return;
        }
        carry = f_098C3A();
        if (!carry && r8(0x10C322U) == 0U && r8(0x10F003U) != 0U) {
            v = u32(word(0x70U));
            if (u16(v) != 0xFFFFU) {
                if (u16(v) <= 2U) {
                    word(0x70U, 0U);
                    f_098DAA(u8(0U));
                    f_092592();
                    word(0x70U, 0U);
                    anim(0x8F2FCU, 0x100U);
                    word(0x3CU, 0xA0U);
                    word(0x40U, 0x180U);
                    word(0x76U, 0x5AU);
                    set(0x8F666U);
                    f_08F666();
                    return;
                }
                word(0x70U, v - 2U);
            }
        }
    }
    if (word(0x78U) == 0U) {
        mission_frame();
        return;
    }
    if (word(0x78U) < 0x780U) {
        if ((f_08FCBA() & 0x20U) != 0U) {
            d0 = u16((word(0x78U) & 0xFF00U) | 0x80U);
            d0_2 = u16(d0 >= 0x100U ? u32(u16(d0 - 0x100U)) : 0U);
            goto at_08F7EE;
        }
    }
    v_2 = u32(word(0x78U));
    d0_2 = u16(u16(v_2) >= 5U ? u32(u16(v_2 - 5U)) : 0U);
at_08F7EE:
    word(0x76U, word(0x78U));
    word(0x78U, d0_2);
    if (word(0x78U) == 0U || r8(0x10FDB6U) == 1U || r8(0x10FDB7U) == 1U || r8(0x10F003U) == 0U) {
        mission_frame();
        return;
    }
    if (f_098C3A()) {
        mission_frame();
        return;
    }
    if (byte(0x76U) != byte(0x78U)) sound(0x10D4U);
    byte(0x12U) = 0xFEU;
    word(0x3CU, 0xA0U);
    word(0x40U, 0x170U);
    v_3 = u8(word(0x78U));
    v_4 = u32(r16(((!overflows_add<8>(v_3, v_3) ? v_3 + v_3 : 0x80U) & 0xFEU) + 0x2E0086U));
    byte(0x1CU) = u8(u16(v_4) >= 1U ? u32(u8(v_4 - 1U)) : 0U);
    word(0x1EU, 0xFFFFU);
    front_layer();
    tick();
    mission_frame();
}

// P1 0x08F8BC..0x08F8C3, state
void CampaignActor::f_08F8BC() {
    const auto v = u32(word(0x76U));
    word(0x76U, v - 1U);
    if (u16(v) >= 1U) {
        mission_frame();
        return;
    }
    f_08F8C4();
}

// P1 0x08F8C4..0x08F8DD, routine
void CampaignActor::f_08F8C4() {
    f_085F4E(u16(0xFFE1U), u16(0xFFE1U), u16(0xFFE1U), u8(0x1EU));
    word(0x76U, 0x1EU);
    set(0x8F8DEU);
    f_08F8DE();
}

// P1 0x08F8DE..0x08F94B, state
void CampaignActor::f_08F8DE() {
    f_098D8E();
    const auto v = u32(word(0x76U));
    word(0x76U, v - 1U);
    if (u16(v) >= 1U) {
        mission_frame();
        return;
    }
    free_children();
    f_002410(0x1013ECU);
    f_09283E();
    f_000DAE();
    f_08E598();
    f_085EC8();
    f_07905C();
    scene_sprites(0x8EFDEU);
    scene_camera(0x8F008U);
    f_085F4E(u16(0U), u16(0U), u16(0U), u8(0x1EU));
    word(0x76U, 0x64U);
    set(0x8F94CU);
    f_08F94C();
}

// P1 0x08F94C..0x08F95B, state
void CampaignActor::f_08F94C() {
    const auto v = u32(word(0x76U));
    word(0x76U, v - 1U);
    if (u16(v) >= 1U) return;
    leave();
}

// P1 0x08FB00..0x08FB17, routine
bool CampaignActor::f_08FB00() {
    return r8(0x10C31DU) == 0U ? false : true;
}

// P1 0x08FB18..0x08FB47, routine
void CampaignActor::f_08FB18() {
    w8(0x10C31DU, 0xFFU);
    if (r8(0x10C322U) != 0U) return;
    w8(0x10C324U, f_0D4320(u8(0U)).d0);
    w8(0x10C325U, f_0D4320(u8(1U)).d0);
}

// P1 0x08FBB8..0x08FBCF, routine
u8 CampaignActor::f_08FBB8(u8 d0) {
    if ((d0 & 1U) != 0U) return r8(0x10C325U);
    return r8(0x10C324U);
}

// P1 0x08FBD0..0x08FBD9, routine
u8 CampaignActor::f_08FBD0(u16 d0) {
    return u8(u16((d0 & 0xFF00U) | r8(0x10C323U)) >> 2);
}

// P1 0x08FBDA..0x08FBE1, routine
void CampaignActor::f_08FBDA() {
    w16(0x1013BCU, 0x9FFU);
}

// P1 0x08FBE2..0x08FBE9, routine
void CampaignActor::f_08FBE2() {
    w16(0x1013BCU, 0U);
}

// P1 0x08FBEA..0x08FBEF, routine
u16 CampaignActor::f_08FBEA() {
    return r16(0x1013BCU);
}

// P1 0x08FBF0..0x08FC01, routine
u8 CampaignActor::f_08FBF0() {
    return u8(u16(r16(0x1013B4U) + 0xFFU) >> 8);
}

// P1 0x08FC02..0x08FC85, routine
auto CampaignActor::f_08FC02(u32 d2) -> R08FC02 {
    const auto v = r16(0x10E7BAU);
    const auto v_2 = r16(0x10E7BCU);
    const u32 d2_2 = (d2 & 0xFFFF0000U) | v;
    const auto carry = f_0022D4(0x101494U);
    // For each player: SCS or SCC takes 6 cycles when it sets the byte, otherwise 4.
    const auto counts = [this](bool left, u32 at) {
        return 32U + (!left ? 6U : 4U) + (r8(at) == 0U ? 10U : 12U + 12U) + 12U + (r8(at + 1U) == 0U ? 10U : 12U + 12U);
    };
    r.cycles += 60U + (carry ? 6U + 12U : 4U + 10U) + 32U;
    u8 d7{};
    u16 d0{};
    u16 d1{};
    if (!carry) {
        d7 = u8(carry ? 0xFFU : 0U);
        d0 = v;
        d1 = v_2;
    } else {
        const auto carry_2 = f_092882(0x101494U);
        r.cycles += counts(carry_2, 0x10150CU);
        const auto v_3 = u8(!carry_2 ? 0xFFU : 0U);
        const u16 d0_2 = r8(0x10150CU) == 0U ? v : r16(0x1014D0U);
        if (r8(0x10150DU) == 0U) {
            d7 = v_3;
            d0 = d0_2;
            d1 = v_2;
        } else {
            d7 = v_3;
            d0 = d0_2;
            d1 = r16(0x1014D4U);
        }
    }
    const auto carry_3 = f_0022D4(0x10153CU);
    r.cycles += carry_3 ? 6U + 12U : 4U + 10U;
    u16 d7_2{};
    u32 d2_3{};
    u16 d3{};
    if (!carry_3) {
        d7_2 = u16((s8(d7) & 0xFF00U) | (carry_3 ? 0xFFU : 0U));
        d2_3 = d2_2;
        d3 = v_2;
    } else {
        const auto carry_4 = f_092882(0x10153CU);
        r.cycles += counts(carry_4, 0x1015B4U);
        const auto d7_3 = u16((s8(d7) & 0xFF00U) | (!carry_4 ? 0xFFU : 0U));
        const u32 d2_4 = r8(0x1015B4U) == 0U ? d2_2 : (d2 & 0xFFFF0000U) | r16(0x101578U);
        if (r8(0x1015B5U) == 0U) {
            d7_2 = d7_3;
            d2_3 = d2_4;
            d3 = v_2;
        } else {
            d7_2 = d7_3;
            d2_3 = d2_4;
            d3 = r16(0x10157CU);
        }
    }
    const auto minus = s16(d7_2) < 0;
    const auto flag = u8(d7_2) != 0U;
    r.cycles += 4U + (flag ? 10U : 12U + 8U) + 4U + (minus ? 10U : 12U + 8U) + 16U;
    const u32 d2_5 = flag ? d2_3 : (d2_3 & 0xFFFF0000U) | d0;
    const u16 d3_2 = flag ? d3 : d1;
    return {minus ? d0 : u16(d2_5), minus ? d1 : d3_2, d2_5, d3_2, d7_2};
}

// P1 0x08FCEE..0x08FD05, routine
void CampaignActor::f_08FCEE() {
    w8(0x1013B4U, f_0013EA());
    w8(0x1013B5U, 0xFFU);
}

// P1 0x08FD06..0x08FD3D, state
void CampaignActor::f_08FD06() {
    const u8 d0 = f_0013EA();
    if (d0 == 0xFFU) {
        leave();
        return;
    }
    w16(0x1013B4U, ((d0 << 8) & 0xFF00U) | 0xFFU);
    leave();
}

// P1 0x08FD3E..0x08FD75, routine
u16 CampaignActor::f_08FD3E() {
    const auto v = u32(r16(0x10C31EU));
    if (u16(v) == 0U) return u16(1U);
    if (u16(v) == 1U && r16(0x10C320U) == 0U) return u16(1U);
    if (u16(v) != 5U) return u16(0U);
    return u16(2U);
}

// P1 0x08FD76..0x08FE43, routine
auto CampaignActor::f_08FD76() -> R08FD76 {
    const auto v = u32(r16(0x10C31EU));
    u16 d1{};
    u16 d0{};
    if (u16(v) != 1U) {
        if (u16(v) != 2U) {
            if (u16(v) != 5U) {
                if (u16(v) != 3U) {
                    if (u16(v) != 4U) return {u16(0x210U), u16(0x20CU)};
                    if (r16(0x10C320U) != 2U) return {u16(0x210U), u16(0x20CU)};
                    d1 = u16(0x153U);
                    d0 = u16(0x14DU);
                } else {
                    d1 = u16(0x150U);
                    d0 = u16(0x14AU);
                }
            } else if (r16(0x10C320U) != 0U) {
                if (r16(0x10C320U) != 1U) return {u16(0x210U), u16(0x20CU)};
                d1 = u16(0x155U);
                d0 = u16(0x14FU);
            } else {
                const auto flag = r16(0x10E7A0U) >= 0x700U;
                d1 = u16(flag ? 0x166U : 0x154U);
                d0 = u16(flag ? 0x165U : 0x14EU);
            }
        } else {
            d1 = u16(0x152U);
            d0 = u16(0x14CU);
        }
    } else {
        if (r16(0x10C320U) != 0U) return {u16(0x210U), u16(0x20CU)};
        d1 = u16(0x151U);
        d0 = u16(0x14BU);
    }
    return {d0, d1};
}

// P1 0x08FE44..0x08FE55, routine
void CampaignActor::f_08FE44(u32 d0) {
    w32(0x1013B0U, s32(d0) >= 0 ? d0 : 0xA0000U);
}

// P1 0x08FE56..0x08FE7B, routine
u8 CampaignActor::f_08FE56(u8 d0) {
    if (r8(0x10C326U) == 0U) return u8(0U);
    const auto v = r8(0x10C325U);
    const auto v_2 = r8(0x10C324U);
    w8(0x10C327U, 0xFFU);
    return d0 != 0U ? v : v_2;
}

// P1 0x09063E..0x090657, routine
u8 CampaignActor::f_09063E(u8 d0) {
    if (d0 < 9U) return r8((d0 & 0xFU) + 0x10C32EU);
    return u8(0U);
}

// P1 0x090658..0x09066F, routine
u16 CampaignActor::f_090658(u16 d0) {
    const auto v = u16(d0 - d0);
    return u16((v & 0xFF00U) | u8(v + r8(0x10C32EU) + r8(0x10C32FU) + r8(0x10C330U) + r8(0x10C331U) + r8(0x10C332U) + r8(0x10C333U) + r8(0x10C334U) + r8(0x10C335U)));
}

// P1 0x090670..0x090677, routine
void CampaignActor::f_090670() {
    byte(0x67U) = 0xFFU;
}

// P1 0x090678..0x0906A3, routine
void CampaignActor::f_090678(u16 d0) {
    const auto kept = r32(s16(d0) + 0xE0000U);
    restart(0x1013ECU, 0x906D6U);
    w32(0x101424U, 0U);
    w16(0x101418U, 0x100U);
    w32(0x101458U, kept);
}

// P1 0x0906A4..0x0906D5, routine
void CampaignActor::f_0906A4() {
    w32(0x10C32EU, 0U);
    w32(0x10C332U, 0U);
    w8(0x10C336U, 0U);
    // `r.cycles` counts the 68000's cycles through the RTS, but not the caller's JSR.
    auto a1 = lng(8U);
    auto d0 = u16(0U);
    r.cycles += 68U + 16U + 16U;
    while (ok) {
        if (a == a1) break;
        const auto d0_2 = u16((d0 & 0xFF00U) | r8(a1 + 0x67U));
        r.cycles += 18U + (d0_2 < 9U ? 32U + 18U : 30U) + 26U;
        if (d0_2 < 9U) {
            const u32 v = 0x10C32EU + s16(d0_2);
            w8(v, r8(v) + 1U);
        }
        a1 = r32(a1 + 8U);
        d0 = d0_2;
    }
}

// P1 0x092174..0x0921DD, routine
u8 CampaignActor::f_092174(u8 d0) {
    if (f_08F14C()) return u8(0xFFU);
    const u32 a0 = d0 != 0U ? 0x10153CU : 0x101494U;
    const auto carry = f_0022D4(a0);
    if (!carry || (r8(a0 + 0x14U) & 0x80U) != 0U) return u8(0xFFU);
    const auto v = u32(r8(a0 + 0x9CU));
    u8 d0_2{};
    if (u8(v) != 0U) {
        d0_2 = u8(v);
    } else {
        if (r8(a0 + 0x91U) == 3U || s32(r32(a0 + 0x34U)) >= 0 || (r8(a0 + 0x13U) & 0x40U) != 0U) return u8(0xFFU);
        d0_2 = u8(0U);
    }
    return d0_2;
}

// P1 0x0921DE..0x0921F1, routine
u16 CampaignActor::f_0921DE(u16 d0) {
    return u16((d0 & 0xFF00U) | r8((u8(d0) == 0U ? 0x101494U : 0x10153CU) + 0x91U));
}

// P1 0x0921F2..0x092249, routine
auto CampaignActor::f_0921F2(u8 d0) -> R0921F2 {
    const u32 a0 = (d0 & 1U) != 0U ? 0x10153CU : 0x101494U;
    const auto carry = f_0022D4(a0);
    if (!carry || (r8(a0 + 0x14U) & 0x80U) != 0U) return {u8(0U), u8(0U), u8(0U)};
    const auto v = u32(r16(a0 + 0x82U));
    return {u8(r16(a0 + 0x82U) != 0U ? 0xFFU : 0U), u8((r8(a0 + 0x98U) & 4U) != 0U ? 0xFFU : 0U), u8(u16(v) < 0x10U ? 0U : ((v & 1U) != 0U ? 0xFFU : 0U))};
}

// P1 0x09224A..0x092259, routine
u8 CampaignActor::f_09224A(u8 d0) {
    const auto v = u16(d0 & 1U);
    return r8(s16(v + v) + 0x10C346U);
}

// P1 0x0922A6..0x092323, routine
auto CampaignActor::f_0922A6(u8 d0, u8 d1) -> R0922A6 {
    const u32 v = d0 & 1U;
    const u32 a0 = u16(v) != 0U ? 0x10153CU : 0x101494U;
    const auto carry = f_0022D4(a0);
    u8 d1_2{};
    if (!carry) {
        d1_2 = d1;
    } else {
        const auto v_2 = u8(d1 != 0U ? 0xFFU : 0U);
        if (s8(((r8(a0 + 0x13U) & 1U) != 0U ? 0xFFU : 0U) ^ v_2) < 0 || (r8(a0 + 0x14U) & 0x80U) != 0U || (r8(a0 + 0x13U) & 0x40U) == 0U || r8(a0 + 0x91U) == 3U || r8(a0 + 0x91U) == 2U) {
            d1_2 = v_2;
        } else {
            const u32 a0_2 = f_09F192(u8(v));
            const auto v_3 = u32(r16(a0_2));
            if (u16(v_3) != 0U && (v_3 & 0xFFEFU) == 0U) return {u8(0U), v_2};
            d1_2 = v_2;
        }
    }
    return {u8(0xFFU), d1_2};
}

// P1 0x092324..0x09234B, routine
u16 CampaignActor::f_092324(u16 d0) {
    const u8 d0_2 = f_0D4320(u8(d0)).d0;
    if (d0_2 == 0U || d0_2 == 5U) return r16(s16(d0 + d0) + 0x10C34CU);
    return u16(0xFFFFU);
}

// P1 0x09234C..0x0923AF, routine
auto CampaignActor::f_09234C(u8 d0) -> R09234C {
    const u32 v = d0 & 1U;
    const auto got = f_0D4320(u8(v));
    const u8 d0_2 = got.d0;
    const u8 d1 = got.d1;
    const u8 d2 = got.d2;
    if (d0_2 == 0U) {
        const auto got_2 = f_0923B0(u8(v));
        const u16 d0_3 = got_2.d0;
        const u16 d1_2 = got_2.d1;
        return {d0_3, d1_2};
    }
    if (d0_2 == 1U) {
        const u32 a0 = f_09F192(u8(v));
        if ((r16(a0) & 2U) == 0U || (r8((u16(v) == 0U ? 0x101494U : 0x10153CU) + 0x13U) & 0x40U) == 0U) {
            return {u16(d1), u16(d2)};
        }
        const auto got_5 = f_0923B0(u8(v));
        const u16 d0_6 = got_5.d0;
        const u16 d1_5 = got_5.d1;
        return {d0_6, d1_5};
    }
    if (d0_2 == 2U) {
        const auto got_3 = f_0923B0(u8(v));
        const u16 d0_4 = got_3.d0;
        const u16 d1_3 = got_3.d1;
        return {d0_4, d1_3};
    }
    if (d0_2 != 5U) return {u16(d1), u16(d2)};
    const auto got_4 = f_0923B0(u8(v));
    const u16 d0_5 = got_4.d0;
    const u16 d1_4 = got_4.d1;
    return {d0_5, d1_4};
}

// P1 0x0923B0..0x0923C7, routine
auto CampaignActor::f_0923B0(u8 d0) -> R0923B0 {
    const u32 v = d0 & 1U;
    return {u16(r8(v + 0x10C348U)), u16(r8(v + 0x10C34AU)), u16(v)};
}

// P1 0x0923C8..0x0923D7, routine
bool CampaignActor::f_0923C8(u16 d7) {
    return r8(s16(d7) + 0x10C340U) < 2U;
}

// P1 0x0923D8..0x092461, routine
void CampaignActor::f_0923D8(u8 d0, u16 d2, u16 d3) {
    const u32 d0_2 = d0 & 1U;
    if ((r8(0x10F001U) & 4U) == 0U) {
        if (r8(d0_2 + 0x10C348U) == 0U) return;
        const u32 v = d0_2 + 0x10C348U;
        w8(v, r8(v) - 1U);
    }
    u32 a0_2{};
    if (r8((u16(d0_2) != 0U ? 0x10153CU : 0x101494U) + 0x91U) != 2U) {
        const auto a0 = u32(spawn(0x4D94U, 0xEU, 0x1013ECU).a0);
        a0_2 = a0;
    } else {
        const auto a0_3 = u32(spawn(0x4D28U, 0xEU, 0x1013ECU).a0);
        a0_2 = a0_3;
    }
    w8(a0_2 + 0x5BU, byte(0x5BU));
    w16(a0_2 + 0x6CU, d0_2);
    sweep_child(a0_2, 0U, d2, d3);
}

// P1 0x092486..0x09253D, routine
bool CampaignActor::f_092486(u16 d0, u16 d1) {
    if (d0 >= 2U) {
        fail("trap");
        return {};
    }
    if (d1 >= 5U) {
        fail("trap");
        return {};
    }
    const u32 a0 = d0 != 0U ? 0x10153CU : 0x101494U;
    if (!f_0022D4(a0)) return false;
    w8(a0 + 0x93U, 0U);
    if (r8(a0 + 0x91U) == 3U) return false;
    w8(a0 + 0x92U, 1U);
    const auto v = u32(r8(s16(d0) + 0x10C346U));
    w8(s16(d0) + 0x10C346U, d1);
    w8(s16(d0) + 0x10C344U, r8(s16(d1) + 0x92462U));
    if (u8(d1) != u8(v)) {
        w8(s16(d0) + 0x10C342U, 0U);
        w16(s16(d0 + d0) + 0x10C34CU, r16(s16(d1 + d1) + 0x92468U));
        sound(r16(s16(d1 + d1) + 0x9247CU));
        return true;
    }
    const auto v_2 = u16(d0 + d0);
    const auto v_3 = u16(r16(s16(d1 + d1) + 0x92472U) + r16(s16(v_2) + 0x10C34CU));
    w16(s16(v_2) + 0x10C34CU, v_3 < 0x3E8U ? v_3 : 0x3E7U);
    sound(r16(s16(d1 + d1) + 0x9247CU));
    return true;
}

// P1 0x092540..0x092591, routine
void CampaignActor::f_092540(u16 d0) {
    const auto carry = f_0022D4(0x101494U);
    if (carry && d0 >= r16(0x101516U)) {
        w16(0x101516U, d0);
        w8(0x1014A8U, r8(0x1014A8U) | 0x40U);
        w8(0x10152CU, r8(0x10152CU) & 0xFBU);
    }
    const auto carry_2 = f_0022D4(0x10153CU);
    if (!carry_2 || d0 < r16(0x1015BEU)) return;
    w16(0x1015BEU, d0);
    w8(0x101550U, r8(0x101550U) | 0x40U);
    w8(0x1015D4U, r8(0x1015D4U) & 0xFBU);
}

// P1 0x092592..0x0925CB, routine
void CampaignActor::f_092592() {
    if (f_0022D4(0x101494U)) {
        w8(0x101531U, 0xFFU);
        w8(0x1014ECU, 6U);
    }
    if (!f_0022D4(0x10153CU)) return;
    w8(0x1015D9U, 0xFFU);
    w8(0x101594U, 6U);
}

// P1 0x0925CC..0x092629, routine
bool CampaignActor::f_0925CC(u8 d0, u8 d1) {
    const auto carry = f_0D41A8(d0, u8(0xAU), d1).carry;
    if (carry) return carry;
    if (d1 != 1U && d1 != 2U) return false;
    f_092676(d0, u8(0xAU));
    const u32 v = d0 & 1U;
    if (d1 == r8(v + 0x10C34AU)) return false;
    w8(v + 0x10C34AU, d1);
    return true;
}

// P1 0x09262A..0x092675, routine
bool CampaignActor::f_09262A(u8 d0, u16 d1) {
    const u32 v = d0 & 1U;
    const auto v_2 = u16(v + v);
    const auto v_3 = u32(peek16(s16(v_2) + 0x10C34CU));
    if (r8(v + 0x10C346U) >= 5U || u16(v_3) >= 0x3E7U) return false;
    const auto v_4 = u16(d1 + v_3);
    w16(s16(v_2) + 0x10C34CU, v_4 < 0x3E8U ? v_4 : 0x3E7U);
    sound(0x1124U);
    return true;
}

// P1 0x092676..0x0926EB, routine
auto CampaignActor::f_092676(u8 d0, u16 d1) -> R092676 {
    u32 a0{};
    bool carry{};
    u16 d1_3{};
    u16 d1_4{};
    u16 v{};
    u16 d1_2{};
    u8 v_2{};
    a0 = d0 != 0U ? 0x10153CU : 0x101494U;
    carry = f_0022D4(a0);
    if (carry) {
        d1_3 = f_0D41A8(d0, u8(d1), u8(0U)).d1;
        if (u8(d1_3) != 0U) {
            d1_4 = d1_3;
        } else {
            v = r16(a0 + 0x6EU);
            if (r8(s16(v) + 0x10C348U) >= 0x63U) {
                d1_2 = v;
                goto at_0926E6;
            }
            v_2 = u8(d1 + r8(s16(v) + 0x10C348U));
            w8(s16(v) + 0x10C348U, v_2 < 0x64U ? v_2 : 0x63U);
            d1_4 = u16((v & 0xFF00U) | r8(s16(v) + 0x10C34AU));
        }
        sound(0x1124U);
        return {d1_4, true};
    }
    d1_2 = d1;
at_0926E6:
    return {d1_2, false};
}

// P1 0x0926EC..0x0926F1, routine
bool CampaignActor::f_0926EC(u8 d0, u16 d1) {
    return f_0D4378(d0, d1).carry;
}

// P1 0x0926F2..0x09273B, routine
void CampaignActor::f_0926F2(u8 d0) {
    const u32 v = d0 & 1U;
    const u32 a0 = u16(v) != 0U ? 0x10153CU : 0x101494U;
    w8(a0 + 0x98U, r8(a0 + 0x98U) | 0x10U);
    if (r16(0x10C31EU) != 3U) return;
    const auto v_2 = u16(v + v);
    const u32 v_3 = s16(v_2) + 0x10C350U;
    w16(v_3, r16(v_3) + 0x100U);
    if (r16(s16(v_2) + 0x10C350U) < 0x780U) return;
    w8(a0 + 0x92U, 2U);
}

// P1 0x09277E..0x0927C9, routine
bool CampaignActor::f_09277E(u8 d0) {
    const u32 v = d0 & 1U;
    const u32 a0 = u16(v) != 0U ? 0x10153CU : 0x101494U;
    const auto carry = f_0022D4(a0);
    if (!carry) return carry;
    if (r8(a0 + 0x91U) != 2U) return false;
    w16(a0 + 0x92U, 0U);
    w16(s16(v + v) + 0x10C350U, 0U);
    return true;
}

// P1 0x0927CA..0x09280D, routine
bool CampaignActor::f_0927CA(u8 d0) {
    const u32 a0 = d0 != 0U ? 0x10153CU : 0x101494U;
    const auto carry = f_0022D4(a0);
    if (!carry) return carry;
    if (r8(a0 + 0x91U) != 3U) return false;
    w8(a0 + 0x92U, 0U);
    return true;
}

// P1 0x09280E..0x09283D, routine
void CampaignActor::f_09280E(u8 d0) {
    const u32 v = d0 & 1U;
    const u32 a0 = u16(v) != 0U ? 0x10153CU : 0x101494U;
    if (!f_0022D4(a0)) return;
    const auto self = std::exchange(a, a0);
    f_092A28(u16(v));
    a = self;
}

// P1 0x09283E..0x092853, routine
void CampaignActor::f_09283E() {
    w16(0x10C354U, 0x100U);
    f_092854(0x101494U);
    f_092854(0x10153CU);
}

// P1 0x092854..0x092881, routine
void CampaignActor::f_092854(u32 a0) {
    const auto carry = f_0022D4(a0);
    if (!carry || r32(a0) == 0x92C12U) return;
    w32(a0, 0x92C38U);
    w8(a0 + 0x14U, r8(a0 + 0x14U) | 0x80U);
    w8(a0 + 0x79U, 0U);
    w8(a0 + 0x78U, 0U);
}

// P1 0x092882..0x092897, routine
bool CampaignActor::f_092882(u32 a0) {
    r.cycles += (r32(a0) != 0x92C38U ? 30U : 32U) + 36U;
    if (r32(a0) != 0x92C38U) return false;
    return true;
}

// P1 0x0928B2..0x0928C5, routine
void CampaignActor::f_0928B2(u16 d0) {
    if (d0 >= 2U) {
        fail("trap");
        return;
    }
    const u32 v = s16(d0) + 0x10C340U;
    w8(v, r8(v) + 1U);
}

// P1 0x0928C6..0x0928E1, routine
void CampaignActor::f_0928C6(u16 d0) {
    if (d0 >= 2U) {
        fail("trap");
        return;
    }
    if (r8(s16(d0) + 0x10C340U) == 0U) return;
    const u32 v = s16(d0) + 0x10C340U;
    w8(v, r8(v) - 1U);
}

// P1 0x0928E2..0x09295B, routine
bool CampaignActor::f_0928E2(u8 d0, u8 d1) {
    const u32 v = d0 & 1U;
    const auto v_2 = u16(v + v);
    if (d1 != r8(v + 0x10C346U)) return false;
    if ((r8(0x10F001U) & 8U) == 0U) {
        if (r16(s16(v_2) + 0x10C34CU) == 0U) return false;
        const auto v_3 = u32(r16(s16(v_2) + 0x10C34CU));
        if (u16(v_3) != 0xFFFFU) w16(s16(v_2) + 0x10C34CU, u16(v_3) >= 1U ? v_3 - 1U : 0U);
    }
    if (d1 == 3U || d1 == 4U) return true;
    const auto v_4 = u32(r8(v + 0x10C342U));
    const auto v_5 = u32(r8(v + 0x10C344U));
    if (u8(v_4) >= u8(v_5)) return u8(v_4) < u8(v_5);
    const u32 v_6 = v + 0x10C342U;
    w8(v_6, r8(v_6) + 1U);
    return true;
}

// P1 0x09295C..0x09297F, routine
void CampaignActor::f_09295C(u16 d0, u8 d1) {
    if (d0 >= 2U) {
        fail("trap");
        return;
    }
    if (d1 != r8(s16(d0) + 0x10C346U) || r8(s16(d0) + 0x10C342U) == 0U) return;
    const u32 v = s16(d0) + 0x10C342U;
    w8(v, r8(v) - 1U);
}

// P1 0x092980..0x09299B, routine
void CampaignActor::f_092980() {
    w16(0x10C340U, 0U);
    w16(0x10C342U, 0U);
    f_09299C(0x101494U);
    f_09299C(0x10153CU);
}

// P1 0x09299C..0x0929B1, routine
void CampaignActor::f_09299C(u32 a0) {
    if (!f_0022D4(a0)) return;
    const auto self = std::exchange(a, a0);
    f_0929B2();
    a = self;
}

// P1 0x0929B2..0x0929F1, routine
void CampaignActor::f_0929B2() {
    byte(0x91U) = 0U;
    byte(0x92U) = 0xFFU;
    byte(0x93U) = 0U;
    byte(0x98U) = 0U;
    const auto v = word(0x6EU);
    w8(s16(v) + 0x10C348U, 0xAU);
    w8(s16(v) + 0x10C34AU, 1U);
    w16(s16(v + v) + 0x10C350U, 0U);
    f_09280E(u8(v));
    if (word(0x6EU) != 0U) {
        f_0D3E30(0x10E8A6U);
        return;
    }
    f_0D3E30(0x10E882U);
}

// P1 0x0929F2..0x092A27, routine
void CampaignActor::f_0929F2() {
    byte(0x9CU) = 0U;
    const u32 v = word(0x6EU) & 1U;
    w8(v + 0x10C342U, 0U);
    w8(v + 0x10C340U, 0U);
    if (byte(0x91U) != 0U) return;
    w8(v + 0x10C346U, 0xFFU);
    w16(s16(v + v) + 0x10C34CU, 0xFFFFU);
}

// P1 0x092A28..0x092A47, routine
void CampaignActor::f_092A28(u16 d0) {
    byte(0x93U) = 0U;
    byte(0x92U) = 0U;
    w8(s16(d0) + 0x10C346U, 0xFFU);
    w16(s16(d0 + d0) + 0x10C34CU, 0xFFFFU);
}

// P1 0x092A48..0x092A63, routine
void CampaignActor::f_092A48() {
    byte(0x96U) = 0U;
    byte(0x8EU) = 0xFFU;
    byte(0x8FU) = 0xFFU;
    lng(0x7AU, 0x94EF0U);
}

// P1 0x092A64..0x092A93, routine
void CampaignActor::f_092A64(u32 a0) {
    const auto d7 = u16(byte(0x91U));
    const auto v = u16(d7 + d7);
    const auto v_2 = u16(v + v + word(0x6CU));
    const auto v_3 = u16(v_2 + v_2);
    const auto v_4 = u16(v_3 + v_3);
    const auto d0 = r32(a0 + s16(v_4));
    anim(d0 != 0U ? d0 : r32(a0 + (v_4 & 0xCU)), 0x100U);
}

// P1 0x092A94..0x092AC7, routine
void CampaignActor::f_092A94(u32 a0) {
    const auto d7 = u16(byte(0x91U));
    const auto v = u16(d7 + d7);
    const auto v_2 = u16(v + v + word(0x6CU));
    const auto v_3 = u16(v_2 + v_2);
    const auto v_4 = u16(v_3 + v_3);
    const auto d0 = r32(a0 + s16(v_4));
    f_002A18(u16(0x100U), a + 0x86U, d0 != 0U ? d0 : r32(a0 + (v_4 & 0xCU)));
}

// P1 0x092AC8..0x092AE7, routine
bool CampaignActor::f_092AC8(u32 a0) {
    const auto d7 = u16(byte(0x91U));
    const auto v = u16(d7 + d7);
    const auto v_2 = u16(v + v + word(0x6CU));
    const auto v_3 = u16(v_2 + v_2);
    return r32(a0 + s16(v_3 + v_3)) == 0U ? false : true;
}

// P1 0x092AE8..0x092AFF, routine
u8 CampaignActor::f_092AE8(u32 a0) {
    const auto v = word(0x6CU);
    const auto v_2 = u16(v + v);
    anim(r32(a0 + s16(v_2 + v_2)), 0x100U);
    return u8(0U);
}

// P1 0x092B00..0x092B1B, routine
void CampaignActor::f_092B00(u32 a0) {
    const auto v = word(0x6CU);
    const auto v_2 = u16(v + v);
    f_002A18(u16(0x100U), a + 0x86U, r32(a0 + s16(v_2 + v_2)));
}

// P1 0x092B1C..0x092BD5, routine
u8 CampaignActor::f_092B1C() {
    const u32 a0 = f_09F192(u8(word(0x6EU)));
    const auto v = word(0x6EU);
    const auto d0 = u16(r8(s16(v) + 0x10C340U) < 2U ? 0xFFFFU : 0xFFBFU);
    const auto d0_2 = u16(s8(r8(s16(v) + 0x10C346U)) < 0 || bit(0x98U, 0U) ? u32(d0) : (peek8(s16(v) + 0x10C344U) > peek8(s16(v) + 0x10C342U) ? u32(d0) : d0 & 0xFFEFU));
    const auto d0_3 = u8((((u32(d0_2) << 16) | d0_2) & r32(a0)) >> 16);
    if ((d0_3 & 1U) == 0U) {
        byte(0x14U) &= 0xDFU;
    } else {
        byte(0x14U) |= 0x20U;
    }
    if ((d0_3 & 2U) == 0U) {
        byte(0x14U) &= 0xEFU;
    } else {
        byte(0x14U) |= 0x10U;
    }
    byte(0x98U) &= 0xF7U;
    if (bit(0x13U, 0U)) {
        if ((d0_3 & 8U) != 0U) byte(0x98U) |= 8U;
    } else {
        if ((d0_3 & 4U) != 0U) byte(0x98U) |= 8U;
    }
    const auto v_2 = u8(d0_3 & byte(0x9AU));
    byte(0x99U) = u8(byte(0x99U) | v_2);
    return v_2;
}

// P1 0x092BD6..0x092C11, routine
void CampaignActor::f_092BD6(u8 d0) {
    if ((d0 & 0x50U) != 0U && bit(0x98U, 3U)) byte(0x13U) = u8(byte(0x13U) ^ 1U);
    const auto kept = lng(0x34U);
    air_move_surface();
    if (s32(kept) < 0) return;
    lng(0x34U, !bit(0x14U, 1U) ? kept : 0U);
}

// P1 0x092C12..0x092C37, state
void CampaignActor::f_092C12() {
    byte(0x14U) |= 0x80U;
    word(0x64U, 0x8834U);
    word(0x1EU, 0x8834U);
    lng(0x50U, 0xF7714U);
    byte(0x5BU) = u8(byte(0x5BU) | shl(1U, word(0x6EU) & 7U));
    f_0929B2();
    f_092C38();
}

// P1 0x092C38..0x092C5F, state
void CampaignActor::f_092C38() {
    byte(0x13U) &= 0xFEU;
    f_0929F2();
    byte(0x14U) |= 0x80U;
    free_children();
    byte(0x79U) = 0U;
    byte(0x78U) = 0U;
    set(0x92C60U);
    f_092C60();
}

// P1 0x092C60..0x092DD7, state
void CampaignActor::f_092C60() {
    if (r8(0x10C312U) != 0U) return;
    if (f_098C3A()) return;
    release_palettes();
    if (byte(0x91U) != 3U) {
        const auto v = word(0x6CU);
        palette(r16(s16(v + v) + 0x90E54U), 1U);
        const auto v_2 = word(0x6CU);
        palette(r16(s16(v_2 + v_2) + 0x90E54U), 1U);
        const auto v_3 = word(0x6CU);
        palette(r16(s16(v_3 + v_3) + 0x90E54U), 1U);
    } else {
        const auto v_4 = word(0x6CU);
        palette(r16(s16(v_4 + v_4) + 0x90E7CU), 1U);
        const auto v_5 = word(0x6CU);
        palette(r16(s16(v_5 + v_5) + 0x90E7CU), 1U);
        const auto v_6 = word(0x6CU);
        palette(r16(s16(v_6 + v_6) + 0x90E7CU), 1U);
    }
    fade_palette_slot(byte(0x18U), 0U, 8U);
    byte(0x12U) = byte(0x17U);
    water_wake(2U);
    byte(0x14U) &= 0x7FU;
    f_00849C(word(0x6EU));
    f_092A48();
    byte(0x9CU) = f_08FE56(u8(word(0x6EU)));
    const auto got = f_08FF8A();
    const u16 d6 = got.d6;
    const u16 d7 = got.d7;
    if (byte(0x9CU) != 0U) {
        set(0x92E00U);
        return;
    }
    if (d7 == 2U) {
        set(0x92F0CU);
        return;
    }
    if (d7 == 1U) {
        byte(0x78U) = 0xFFU;
        byte(0x78U) = 0xFFU;
        set(0x9390AU);
        return;
    }
    if (d7 == 3U) {
        set(0x92E00U);
        return;
    }
    if (d7 == 4U) {
        word(0x7EU, d6);
        set(0x92DD8U);
        return;
    }
    if (d7 != 5U) {
        set(0x9308CU);
        return;
    }
    set(0x93092U);
}

// P1 0x092DD8..0x092DFF, state
void CampaignActor::f_092DD8() {
    refresh();
    const auto v = u16(word(0x40U) - r16(0x10C354U));
    if (floor_beside(v < word(0x7EU) ? v : word(0x7EU))) {
        f_09308C();
        return;
    }
    f_093092();
}

// P1 0x092E00..0x092E57, state
void CampaignActor::f_092E00() {
    refresh();
    f_09F1E8(word(0x6EU), u16(word(0x3CU) - r16(0x10E77EU)));
    f_002EAA(u16(0U), word(0x40U), a + 0x28U, 0U);
    snap_to_floor(true);
    word(0x7EU, 0U);
    if (word(0x6EU) != 0U) word(0x7EU, 0xFU);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    set(0x92E58U);
    f_092E58();
}

// P1 0x092E58..0x092EF3, state
void CampaignActor::f_092E58() {
    const auto v = u32(word(0x7EU));
    word(0x7EU, v - 1U);
    if (u16(v) >= 1U) {
        air_move_surface();
        return;
    }
    spawn(0x96658U, 0xEU);
    word(0x82U, 0x78U);
    byte(0x79U) = 0U;
    byte(0x78U) = 0U;
    word(0x64U, 0x8834U);
    word(0x1EU, 0x8834U);
    if (byte(0x91U) != 3U) {
        set(0x9390AU);
    } else {
        set(0x9327AU);
    }
    const auto d0 = u32(byte(0x9CU));
    if (u16(d0) >= 6U) {
        air_move_surface();
        return;
    }
    const auto v_2 = u16(d0 + d0);
    const auto d0_2 = r32(s16(v_2 + v_2) + 0x92EF4U);
    if (d0_2 == 0U) {
        byte(0x9CU) = 0U;
        air_move_surface();
        return;
    }
    const auto a0 = u32(spawn(d0_2, 0x1DU, 0x1013ECU).a0);
    place(a0, 0U, 0U);
    air_move_surface();
}

// P1 0x092F0C..0x092F49, state
void CampaignActor::f_092F0C() {
    byte(0x78U) = 0xFFU;
    byte(0x79U) = 0U;
    lng(0x30U, 0U);
    lng(0x34U, 0xFFF80000U);
    word(0x64U, 0xE0ECU);
    word(0x1EU, 0xE0ECU);
    word(0x82U, 0x78U);
    spawn(0x96012U, 0x1DU);
    f_092F4A();
}

// P1 0x092F4A..0x092F69, routine
void CampaignActor::f_092F4A() {
    f_092A64(0x91894U);
    byte(0x5FU) = 0U;
    byte(0x8EU) = 2U;
    byte(0x98U) |= 4U;
    set(0x92F6AU);
    f_092F6A();
}

// P1 0x092F6A..0x093033, state
void CampaignActor::f_092F6A() {
    f_0D3DD8();
    const auto d1 = lng(0x40U);
    const auto d0 = u32(s32((s32(d1 - 0x1C00000U) < 0 ? 0xFFFF0000U : 0xFFFF0000U - (s32(d1 - 0x1C00000U) >> 5)) - lng(0x34U)) >> 3);
    lng(0x34U, lng(0x34U) + d0);
    const auto d0_2 = u16(rng());
    lng(0x30U, lng(0x30U) + (s32(((d0 & 0xFFFF0000U) | d0_2) - lng(0x30U) - 0x8000U) >> 4));
    const u8 d0_3 = f_092B1C();
    if ((d0_3 & 0x20U) != 0U || (word(0x40U) < 0x1C0U && (d0_3 & 0x10U) != 0U)) {
        spawn(0x96658U, 0xEU);
        lng(0x34U, 0x20000U);
        byte(0x5FU) = 2U;
        f_093034();
        return;
    }
    air_move_surface();
    if (!bit(0x13U, 6U)) {
        byte(0x76U) = u8(sword(0x34U) >= -1 ? 0xFFU : 0U);
        f_094A5E();
        return;
    }
    spawn(0x96658U, 0xEU);
    byte(0x5FU) = 1U;
    word(0x64U, 0x8834U);
    word(0x1EU, 0x8834U);
    f_09390A();
}

// P1 0x093034..0x093057, state
void CampaignActor::f_093034() {
    lng(0x50U, 0xF7714U);
    f_092A64(0x917D4U);
    byte(0x8EU) = 2U;
    byte(0x76U) = 0U;
    lng(0x30U, 0U);
    set(0x93058U);
    f_093058();
}

// P1 0x093058..0x09308B, state
void CampaignActor::f_093058() {
    f_0D3DD8();
    const auto d0 = u32(s32(0xFFEA0000U - lng(0x34U)) >> 5);
    lng(0x34U, lng(0x34U) + d0);
    f_092BD6(u8(d0));
    tick();
    if (!bit(0x13U, 6U)) {
        f_094A30();
        return;
    }
    set(0x9387EU);
    f_094A30();
}

// P1 0x09308C..0x093091, state
void CampaignActor::f_09308C() {
    snap_to_floor(true);
    f_093092();
}

// P1 0x093092..0x0930D9, state
void CampaignActor::f_093092() {
    byte(0x78U) = 0xFFU;
    byte(0x79U) = 0xFFU;
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x60U, 0U);
    byte(0x74U) = 0U;
    word(0x64U, 0xE0ECU);
    word(0x1EU, 0xE0ECU);
    f_092A64(0x91514U);
    f_092A48();
    set(0x930DAU);
    f_0930DA();
}

// P1 0x0930DA..0x093121, state
void CampaignActor::f_0930DA() {
    f_0D3DD8();
    word(0x82U, 0x78U);
    ground_move_surface();
    if (!tick()) {
        f_094A30();
        return;
    }
    spawn(0x96658U, 0xEU);
    byte(0x98U) |= 4U;
    word(0x64U, 0x8834U);
    word(0x1EU, 0x8834U);
    set(0x93C3CU);
    f_094A30();
}

// P1 0x093122..0x093169, state
void CampaignActor::f_093122() {
    const auto v = word(0x6CU);
    const auto v_2 = r16(s16(v + v) + 0x90E54U);
    set_palette_slot(byte(0x17U), v_2);
    set_palette_slot(byte(0x18U), v_2);
    fade_palette_slot(byte(0x18U), 0U, 8U);
    byte(0x98U) |= 4U;
    f_092A48();
    f_09390A();
}

// P1 0x09316A..0x0931B9, state
void CampaignActor::f_09316A() {
    byte(0x58U) = 0U;
    byte(0x14U) &= 0x7FU;
    const auto v = word(0x6CU);
    set_palette_slot(byte(0x18U), r16(s16(v + v) + 0x90E8CU));
    byte(0x98U) |= 4U;
    f_092A48();
    f_092A64(0x912D4U);
    byte(0x5EU) = u8(!spawn(0x963C0U, 0U).made ? 0xFFU : 0U);
    set(0x931BAU);
    f_0931BA();
}

// P1 0x0931BA..0x093247, state
void CampaignActor::f_0931BA() {
    word(0x82U, word(0x82U) | 0xEU);
    byte(0x98U) |= 4U;
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    air_move_surface();
    tick();
    if (byte(0x5EU) == 0U) {
        f_094A30();
        return;
    }
    const auto v = word(0x6CU);
    const auto v_2 = r16(s16(v + v) + 0x90E7CU);
    set_palette_slot(byte(0x17U), v_2);
    set_palette_slot(byte(0x18U), v_2);
    fade_palette_slot(byte(0x18U), 0U, 8U);
    f_092A48();
    word(0x82U, 0x5AU);
    spawn(0x96658U, 0xEU);
    set(0x9327AU);
    f_094A30();
}

// P1 0x093248..0x093261, state
void CampaignActor::f_093248() {
    f_092A48();
    f_092AE8(0x920D4U);
    lng(0x60U, 0U);
    set(0x93262U);
    f_093262();
}

// P1 0x093262..0x093279, state
void CampaignActor::f_093262() {
    const u8 d0 = f_092B1C();
    if ((d0 & 0x10U) != 0U) {
        f_09327A();
        return;
    }
    if ((d0 & 0x40U) != 0U) {
        f_09327A();
        return;
    }
    f_0932A2();
}

// P1 0x09327A..0x0932A1, state
void CampaignActor::f_09327A() {
    byte(0x78U) = 0xFFU;
    byte(0x79U) = 0xFFU;
    byte(0x8EU) = 0U;
    f_092AE8(0x92004U);
    lng(0x60U, 0U);
    set(0x932A2U);
    f_0932A2();
}

// P1 0x0932A2..0x0932E9, state
void CampaignActor::f_0932A2() {
    if (!bit(0x13U, 6U)) {
        byte(0x8EU) = 2U;
        f_092AE8(0x92034U);
        byte(0x74U) = 0xFFU;
        set(0x93428U);
        f_093428();
        return;
    }
    const u8 d0 = f_092B1C();
    if ((d0 & 4U) != 0U) {
        f_093330();
        return;
    }
    if ((d0 & 8U) != 0U) {
        f_093330();
        return;
    }
    if ((d0 & 0x20U) != 0U) {
        f_0933AA();
        return;
    }
    if ((d0 & 2U) != 0U) {
        f_092A48();
        f_092AE8(0x92084U);
        lng(0x60U, 0U);
        set(0x934F4U);
        f_0934F4();
        return;
    }
    ground_move_surface();
    if (!tick()) {
        f_094A30();
        return;
    }
    set(0x9327AU);
    f_094A30();
}

// P1 0x093318..0x09332F, state
void CampaignActor::f_093318() {
    const u8 d0 = f_092B1C();
    if ((d0 & 0x10U) != 0U) {
        f_093330();
        return;
    }
    if ((d0 & 0x40U) != 0U) {
        f_093330();
        return;
    }
    f_09334A();
}

// P1 0x093330..0x093349, state
void CampaignActor::f_093330() {
    f_092AE8(0x92014U);
    word(0x26U, 0x80U);
    byte(0x8EU) = 1U;
    set(0x9334AU);
    f_09334A();
}

// P1 0x09334A..0x0933A9, state
void CampaignActor::f_09334A() {
    if (!bit(0x13U, 6U)) {
        byte(0x8EU) = 2U;
        f_092AE8(0x92034U);
        byte(0x74U) = 0xFFU;
        set(0x93428U);
        f_093428();
        return;
    }
    const u8 d0 = f_092B1C();
    if (bit(0x98U, 3U)) {
        byte(0x13U) = u8(byte(0x13U) ^ 1U);
        if (byte(0x96U) == 2U) {
            f_093330();
            return;
        }
        f_092AE8(byte(0x90U) == 0U ? 0x92044U : 0x92054U);
        f_092A48();
        set(0x93318U);
        f_093318();
        return;
    }
    if ((d0 & 0xCU) == 0U) {
        f_09327A();
        return;
    }
    if ((d0 & 0x20U) != 0U) {
        f_0933AA();
        return;
    }
    if ((d0 & 2U) != 0U) {
        f_092A48();
        f_092AE8(0x92084U);
        lng(0x60U, 0U);
        set(0x934F4U);
        f_0934F4();
        return;
    }
    lng(0x60U, !bit(0x13U, 0U) ? 0x18000U : 0xFFFE8000U);
    ground_move_surface();
    if (!tick()) {
        f_094A30();
        return;
    }
    set(0x93330U);
    f_094A30();
}

// P1 0x0933AA..0x0933D1, state
void CampaignActor::f_0933AA() {
    byte(0x8EU) = 3U;
    f_092AE8(0x92024U);
    lng(0x30U, lng(0x60U));
    lng(0x60U, 0U);
    word(0x7EU, 3U);
    set(0x933D2U);
    f_0933D2();
}

// P1 0x0933D2..0x0933F7, state
void CampaignActor::f_0933D2() {
    ground_move_surface();
    tick();
    const auto v = u32(word(0x7EU));
    word(0x7EU, v - 1U);
    if (u16(v) >= 1U) {
        f_094A30();
        return;
    }
    lng(0x34U, 0x90000U);
    set(0x93428U);
    f_094A30();
}

// P1 0x0933F8..0x093427, routine
void CampaignActor::f_0933F8() {
    lng(0x34U, 0xFFF00000U);
    air_move_surface();
    lng(0x34U, 0U);
    byte(0x8EU) = 2U;
    f_092AE8(0x92034U);
    byte(0x74U) = 0xFFU;
    set(0x93428U);
    f_093428();
}

// P1 0x093428..0x09348D, state
void CampaignActor::f_093428() {
    lng(0x34U, lng(0x34U) + (s32(0xFFF20000U - lng(0x34U)) >> 5));
    const u8 d0 = f_092B1C();
    const auto zero = (d0 & 8U) == 0U;
    const auto zero_2 = (d0 & 4U) == 0U;
    lng(0x30U, lng(0x30U) + sar(s32((zero ? (zero_2 ? 0U : 0xFFFC2000U) : 0x3E000U) - lng(0x30U)), (zero ? (zero_2 ? 5U : 3U) : 3U) & 0x3FU));
    f_092BD6(d0);
    tick();
    if (!bit(0x13U, 6U)) {
        f_094A30();
        return;
    }
    set(0x9348EU);
    f_094A30();
}

// P1 0x09348E..0x0934A3, state
void CampaignActor::f_09348E() {
    f_092AE8(0x92074U);
    lng(0x60U, 0U);
    set(0x934A4U);
    f_0934A4();
}

// P1 0x0934A4..0x0934D9, state
void CampaignActor::f_0934A4() {
    const u8 d0 = f_092B1C();
    if ((d0 & 0x20U) != 0U) {
        f_0933AA();
        return;
    }
    if ((d0 & 0x40U) != 0U && (d0 & 2U) != 0U) {
        f_093676();
        return;
    }
    ground_move_surface();
    if (!tick()) {
        f_094A30();
        return;
    }
    set(0x9327AU);
    f_094A30();
}

// P1 0x0934F4..0x09352B, state
void CampaignActor::f_0934F4() {
    if (!bit(0x13U, 6U)) {
        f_0933F8();
        return;
    }
    const u8 d0 = f_092B1C();
    if ((d0 & 2U) == 0U) {
        f_093248();
        return;
    }
    if ((d0 & 0x10U) != 0U) {
        f_093692();
        return;
    }
    ground_move_surface();
    if (!tick()) {
        f_094A30();
        return;
    }
    set(0x9352CU);
    f_094A30();
}

// P1 0x09352C..0x093545, state
void CampaignActor::f_09352C() {
    f_092A48();
    f_092AE8(0x92094U);
    lng(0x60U, 0U);
    set(0x93546U);
    f_093546();
}

// P1 0x093546..0x09359F, state
void CampaignActor::f_093546() {
    if (!bit(0x13U, 6U)) {
        f_0933F8();
        return;
    }
    const u8 d0 = f_092B1C();
    if ((d0 & 0xCU) != 0U) {
        f_092A48();
        f_092AE8(0x920A4U);
        set(0x935A0U);
        f_0935A0();
        return;
    }
    if ((d0 & 2U) == 0U) {
        f_093248();
        return;
    }
    if ((d0 & 0x20U) != 0U) {
        f_0933AA();
        return;
    }
    if ((d0 & 0x40U) != 0U) {
        f_093676();
        return;
    }
    if ((d0 & 0x10U) != 0U) {
        f_093692();
        return;
    }
    ground_move_surface();
    tick();
    f_094A30();
}

// P1 0x0935A0..0x093613, state
void CampaignActor::f_0935A0() {
    if (!bit(0x13U, 6U)) {
        f_0933F8();
        return;
    }
    const u8 d0 = f_092B1C();
    if ((d0 & 4U) == 0U) {
        if ((d0 & 8U) == 0U) {
            f_09352C();
            return;
        }
        lng(0x60U, 0x10000U);
    } else {
        lng(0x60U, 0xFFFF0000U);
    }
    if (bit(0x98U, 3U)) {
        f_093614();
        return;
    }
    if ((d0 & 2U) == 0U) {
        f_093248();
        return;
    }
    if ((d0 & 0x20U) != 0U) {
        f_0933AA();
        return;
    }
    if ((d0 & 0x40U) != 0U) {
        f_093676();
        return;
    }
    if ((d0 & 0x10U) != 0U) {
        f_093692();
        return;
    }
    ground_move_surface();
    tick();
    f_094A30();
}

// P1 0x093614..0x093635, state
void CampaignActor::f_093614() {
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    if (byte(0x96U) == 2U) {
        f_092A48();
        f_092AE8(0x920A4U);
        set(0x935A0U);
        f_0935A0();
        return;
    }
    f_092AE8(0x92064U);
    f_092A48();
    set(0x93636U);
    f_093636();
}

// P1 0x093636..0x093675, state
void CampaignActor::f_093636() {
    if (!bit(0x13U, 6U)) {
        f_0933F8();
        return;
    }
    const u8 d0 = f_092B1C();
    if ((d0 & 2U) == 0U) {
        f_093248();
        return;
    }
    if ((d0 & 0x40U) != 0U) {
        f_093676();
        return;
    }
    if ((d0 & 0x10U) != 0U) {
        f_093692();
        return;
    }
    ground_move_surface();
    if (!tick()) {
        f_094A30();
        return;
    }
    set(0x9352CU);
    f_094A30();
}

// P1 0x093676..0x093691, state
void CampaignActor::f_093676() {
    f_092A48();
    f_092AE8(0x920C4U);
    byte(0x99U) = u8(byte(0x99U) & 0xBFU);
    byte(0x9AU) = u8(byte(0x9AU) & 0xBFU);
    byte(0x74U) = 0U;
    lng(0x60U, 0U);
    set(0x936BEU);
    f_0936BE();
}

// P1 0x093692..0x0936BD, state
void CampaignActor::f_093692() {
    f_092A48();
    f_092AE8(0x920B4U);
    byte(0x99U) = u8(byte(0x99U) & 0xEFU);
    byte(0x9AU) = u8(byte(0x9AU) & 0xEFU);
    byte(0x74U) = 0U;
    lng(0x60U, 0U);
    set(0x936BEU);
    f_0936BE();
}

// P1 0x0936BE..0x093735, state
void CampaignActor::f_0936BE() {
    if (!bit(0x13U, 6U)) {
        f_0933F8();
        return;
    }
    ground_move_surface();
    if (tick()) set(0x9352CU);
    const u8 d0 = f_092B1C();
    u8 d0_2{};
    if (byte(0x74U) == 0U) {
        d0_2 = d0;
    } else {
        if ((d0 & 0x10U) != 0U) set(0x93692U);
        const auto d0_3 = u8(d0 & 0xAFU);
        if (((d0 & 0xEFU) & 0x40U) != 0U) set(0x93676U);
        if ((d0_3 & 2U) == 0U) set(0x93248U);
        if (!bit(0x98U, 3U)) {
            d0_2 = d0_3;
        } else {
            set(0x93614U);
            d0_2 = d0_3;
        }
    }
    if ((d0_2 & 0x20U) == 0U) {
        f_094A30();
        return;
    }
    set(0x933AAU);
    f_094A30();
}

// P1 0x093736..0x09373D, state
void CampaignActor::f_093736() {
    f_093742(0x920F4U);
}

// P1 0x09373E..0x093741, state
void CampaignActor::f_09373E() {
    f_093742(0x92104U);
}

// P1 0x093742..0x093763, routine
void CampaignActor::f_093742(u32 a0) {
    f_092AE8(a0);
    f_092A48();
    word(0x82U, 0x5AU);
    byte(0x98U) |= 4U;
    lng(0x60U, 0U);
    set(0x93764U);
    f_093764();
}

// P1 0x093764..0x0937DB, state
void CampaignActor::f_093764() {
    if (!bit(0x13U, 6U)) {
        lng(0x34U, lng(0x34U) + (s32(0xFFEA0000U - lng(0x34U)) >> 5));
        lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 5));
        air_move_surface();
        if (bit(0x13U, 6U)) lng(0x60U, lng(0x30U));
    } else {
        lng(0x60U, lng(0x60U) - (s32(lng(0x60U)) >> 3));
        ground_move_surface();
    }
    if (!tick()) {
        f_094A30();
        return;
    }
    if (s8(r8(sword(0x6EU) + 0x10C346U)) >= 0) byte(0x92U) = 1U;
    set(0x9390AU);
    f_094A30();
}

// P1 0x0937DC..0x0937EB, state
void CampaignActor::f_0937DC() {
    lng(0x60U, 0U);
    f_0938D8(0x912D4U);
}

// P1 0x0937EC..0x0937FB, state
void CampaignActor::f_0937EC() {
    lng(0x50U, 0xF7714U);
    f_0938D8(0x91554U);
}

// P1 0x0937FC..0x09380B, state
void CampaignActor::f_0937FC() {
    lng(0x50U, 0xF7714U);
    f_0938D8(0x91594U);
}

// P1 0x09380C..0x09381B, state
void CampaignActor::f_09380C() {
    lng(0x50U, 0xF7714U);
    f_0938D8(0x915D4U);
}

// P1 0x09381C..0x093831, state
void CampaignActor::f_09381C() {
    lng(0x50U, 0xF7714U);
    byte(0x98U) &= 0xDFU;
    f_0938D8(0x91614U);
}

// P1 0x093832..0x093847, state
void CampaignActor::f_093832() {
    lng(0x50U, 0xF7714U);
    byte(0x98U) &= 0xDFU;
    f_0938D8(0x916D4U);
}

// P1 0x093848..0x093863, state
void CampaignActor::f_093848() {
    byte(0x84U) = 0U;
    lng(0x50U, 0xF7714U);
    byte(0x98U) &= 0xDFU;
    f_0938D8(0x91714U);
}

// P1 0x093864..0x09387D, state
void CampaignActor::f_093864() {
    byte(0x98U) &= 0xDFU;
    lng(0x50U, 0xF7714U);
    f_092A48();
    f_0938D8(0x91654U);
}

// P1 0x09387E..0x0938AD, state
void CampaignActor::f_09387E() {
    byte(0x78U) = 0xFFU;
    byte(0x79U) = 0xFFU;
    if (byte(0x91U) != 2U) {
        f_0938AE();
        return;
    }
    const auto a0 = u32(spawn(0x96464U, 0x2CU).a0);
    place(a0, 0U, 0U);
    f_0938AE();
}

// P1 0x0938AE..0x0938D7, state
void CampaignActor::f_0938AE() {
    byte(0x79U) = 0xFFU;
    lng(0x50U, 0xF7714U);
    if (s8(byte(0x90U)) > 0) {
        f_09390A();
        return;
    }
    lng(0x60U, 0U);
    if (byte(0x96U) != 0U) {
        f_09390A();
        return;
    }
    f_0938D8(0x90E94U);
}

// P1 0x0938D8..0x0938F9, routine
void CampaignActor::f_0938D8(u32 a0) {
    byte(0x90U) = 0U;
    f_092A64(a0);
    f_092A48();
    byte(0x98U) &= 0xDFU;
    lng(0x60U, 0U);
    set(0x938FAU);
    f_0938FA();
}

// P1 0x0938FA..0x093909, state
void CampaignActor::f_0938FA() {
    if ((f_092B1C() & 0x51U) != 0U) {
        f_09393C();
        return;
    }
    f_093966();
}

// P1 0x09390A..0x09393B, state
void CampaignActor::f_09390A() {
    if (byte(0x91U) == 2U && byte(0x84U) >= 0x20U) {
        f_093848();
        return;
    }
    byte(0x98U) |= 0x20U;
    byte(0x79U) = 0xFFU;
    byte(0x78U) = 0xFFU;
    word(0x64U, 0x8834U);
    word(0x1EU, 0x8834U);
    f_09393C();
}

// P1 0x09393C..0x093965, routine
void CampaignActor::f_09393C() {
    lng(0x50U, 0xF7714U);
    byte(0x8EU) = 0U;
    f_092A64(0x91754U);
    lng(0x60U, 0U);
    byte(0x94U) = 0U;
    set(0x93966U);
    f_093966();
}

// P1 0x093966..0x093B07, state
void CampaignActor::f_093966() {
    if (!bit(0x13U, 6U)) {
        f_094074();
        return;
    }
    const u8 d0 = f_092B1C();
    if ((d0 & 4U) != 0U) {
        f_0941B4();
        return;
    }
    if ((d0 & 8U) != 0U) {
        f_0941B4();
        return;
    }
    if ((d0 & 0x20U) != 0U) {
        f_093FC2();
        return;
    }
    if ((d0 & 2U) != 0U) {
        f_093BBE();
        return;
    }
    if (byte(0x9BU) != 0U && bit(0x98U, 0U)) {
        if ((f_092B1C() & 0x10U) != 0U) {
            f_093B08();
            return;
        }
    }
    const auto d0_2 = u16(ground_offset(ground_move_surface()));
    if (bit(0x98U, 5U)) {
        const auto carry = f_08F13E();
        if (carry && byte(0x91U) != 2U && byte(0x91U) != 3U) {
            const u8 d0_3 = f_08FBD0(d0_2);
            if ((d0_3 & byte(0x5BU)) != 0U) set(0x93832U);
        }
        if (byte(0x6AU) == 2U) {
            if (f_092AC8(0x91654U)) {
                if (!ledge_ahead(u16(!bit(0x13U, 0U) ? 0x10U : u32(u16(0U - 0x10U))))) set(0x93864U);
            }
        }
        if (byte(0x90U) == 0U) {
            const auto d0_4 = byte(0x94U);
            const auto v = u8(d0_4 + 1U - (carries<8>(d0_4, 1U) ? 1U : 0U));
            byte(0x94U) = v;
            if (v >= 0x10U) {
                const auto d0_5 = u32(rng());
                if (u16(d0_5) < byte(0x94U)) {
                    byte(0x94U) = 0U;
                    if (!f_092AC8(0x91594U)) {
                        if (f_092AC8(0x91554U)) set(0x937ECU);
                    } else {
                        if (u16(u32(rng())) < 0x4000U) set(0x937FCU);
                    }
                }
            }
            const u16 d0_6 = f_08FD3E();
            if (d0_6 != 0U) {
                if (d0_6 != 1U) {
                    if (f_092AC8(0x91614U)) {
                        if (u16(u32(rng())) < 0x100U) set(0x9381CU);
                    }
                } else {
                    if (f_092AC8(0x915D4U)) {
                        if (u16(u32(rng())) < 0x100U) set(0x9380CU);
                    }
                }
            }
        }
    }
    if (!tick()) {
        f_094A30();
        return;
    }
    set(0x9390AU);
    f_094A30();
}

// P1 0x093B08..0x093B41, state
void CampaignActor::f_093B08() {
    lng(0x60U, 0U);
    lng(0x50U, 0xF7714U);
    const auto v = byte(0x98U);
    byte(0x98U) = u8(v ^ 2U);
    f_092A64((v & 2U) != 0U ? 0x91214U : 0x911D4U);
    f_092A48();
    byte(0x74U) = 0U;
    set(0x93B42U);
    f_093B42();
}

// P1 0x093B42..0x093BBD, state
void CampaignActor::f_093B42() {
    const u8 d0 = f_092B1C();
    if ((d0 & 0x20U) != 0U) {
        f_09390A();
        return;
    }
    if (byte(0x74U) == 0U) {
        const u32 a0 = f_09F192(u8(word(0x6EU)));
        w16(a0 + 4U, r16(a0 + 4U) | 1U);
        if (bit(0x98U, 3U)) {
            f_0941B4();
            return;
        }
    } else {
        if ((d0 & 2U) != 0U) {
            f_093BBE();
            return;
        }
        if ((d0 & 0x40U) != 0U) {
            f_09390A();
            return;
        }
        if (((d0 & 0xBFU) & 0x10U) != 0U) {
            f_09390A();
            return;
        }
        if (((d0 & 0xAFU) & 4U) != 0U) {
            f_0941B4();
            return;
        }
        if (((d0 & 0xABU) & 8U) != 0U) {
            f_0941B4();
            return;
        }
    }
    lng(0x60U, 0U);
    ground_move_surface();
    if (!tick()) {
        f_094A30();
        return;
    }
    set(0x9390AU);
    f_094A30();
}

// P1 0x093BBE..0x093BDF, state
void CampaignActor::f_093BBE() {
    lng(0x60U, 0U);
    lng(0x50U, 0xF7720U);
    f_092A64(0x90F54U);
    f_092A48();
    set(0x93BE0U);
    f_093BE0();
}

// P1 0x093BE0..0x093C1F, state
void CampaignActor::f_093BE0() {
    if (!bit(0x13U, 6U)) {
        f_094074();
        return;
    }
    const u8 d0 = f_092B1C();
    if ((d0 & 0x20U) != 0U) {
        f_093FC2();
        return;
    }
    if ((d0 & 0x10U) != 0U) {
        f_093DEC();
        return;
    }
    if ((d0 & 0x40U) != 0U) {
        f_093DDA();
        return;
    }
    ground_move_surface();
    if (!tick()) {
        f_094A30();
        return;
    }
    set(0x93C44U);
    f_094A30();
}

// P1 0x093C20..0x093C33, state
void CampaignActor::f_093C20() {
    f_092A48();
    f_092AE8(0x91FE4U);
    set(0x93C56U);
    f_093C56();
}

// P1 0x093C34..0x093C3B, state
void CampaignActor::f_093C34() {
    f_092A64(0x91014U);
    f_092A48();
    set(0x93C56U);
    f_093C56();
}

// P1 0x093C3C..0x093C43, state
void CampaignActor::f_093C3C() {
    f_092A64(0x90FD4U);
    f_092A48();
    set(0x93C56U);
    f_093C56();
}

// P1 0x093C44..0x093C55, state
void CampaignActor::f_093C44() {
    f_092A64(0x90F94U);
    f_092A48();
    set(0x93C56U);
    f_093C56();
}

// P1 0x093C56..0x093CCD, state
void CampaignActor::f_093C56() {
    if (!bit(0x13U, 6U)) {
        f_09405E();
        return;
    }
    const u8 d0 = f_092B1C();
    if ((d0 & 4U) != 0U) {
        if (bit(0x13U, 0U)) {
            f_093D56();
            return;
        }
        f_093CCE();
        return;
    }
    if ((d0 & 8U) != 0U) {
        if (!bit(0x13U, 0U)) {
            f_093D56();
            return;
        }
        f_093CCE();
        return;
    }
    if ((d0 & 0x20U) != 0U) {
        f_093FC2();
        return;
    }
    if ((d0 & 0x40U) != 0U) {
        f_093DDA();
        return;
    }
    if ((d0 & 0x10U) != 0U) {
        f_093DEC();
        return;
    }
    if ((d0 & 2U) == 0U) {
        f_0937DC();
        return;
    }
    lng(0x60U, 0U);
    ground_move_surface();
    if (!tick()) {
        f_094A30();
        return;
    }
    set(0x93C44U);
    f_094A30();
}

// P1 0x093CCE..0x093CFD, state
void CampaignActor::f_093CCE() {
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    f_092A64(0x91094U);
    f_092A48();
    byte(0x99U) = u8(byte(0x99U) & 0xEFU);
    byte(0x9AU) = u8(byte(0x9AU) & 0xEFU);
    byte(0x99U) = u8(byte(0x99U) & 0xBFU);
    byte(0x9AU) = u8(byte(0x9AU) & 0xBFU);
    set(0x93CFEU);
    f_093CFE();
}

// P1 0x093CFE..0x093D55, state
void CampaignActor::f_093CFE() {
    if (!bit(0x13U, 6U)) {
        f_09405E();
        return;
    }
    const u8 d0 = f_092B1C();
    if ((d0 & 2U) == 0U) {
        f_0937DC();
        return;
    }
    if ((d0 & 0x20U) != 0U) {
        f_093FC2();
        return;
    }
    ground_move_surface();
    if (!tick()) {
        f_094A30();
        return;
    }
    set(0x93C44U);
    if (bit(0x99U, 4U)) set(0x93DECU);
    if (!bit(0x99U, 6U)) {
        f_094A30();
        return;
    }
    set(0x93DDAU);
    f_094A30();
}

// P1 0x093D56..0x093D7D, state
void CampaignActor::f_093D56() {
    f_092A64(0x91054U);
    f_092A48();
    lng(0x60U, !bit(0x13U, 0U) ? 0x12000U : 0xFFFEE000U);
    set(0x93D7EU);
    f_093D7E();
}

// P1 0x093D7E..0x093DD9, state
void CampaignActor::f_093D7E() {
    if (!bit(0x13U, 6U)) {
        f_09405E();
        return;
    }
    const u8 d0 = f_092B1C();
    if (bit(0x98U, 3U)) {
        f_093CCE();
        return;
    }
    if ((d0 & 0xCU) == 0U) {
        f_093C44();
        return;
    }
    if ((d0 & 0x20U) != 0U) {
        f_093FC2();
        return;
    }
    if ((d0 & 0x40U) != 0U) {
        f_093DDA();
        return;
    }
    if ((d0 & 0x10U) != 0U) {
        f_093DEC();
        return;
    }
    if ((d0 & 2U) == 0U) {
        f_0937DC();
        return;
    }
    ground_move_surface();
    if (!tick()) {
        f_094A30();
        return;
    }
    set(0x93C44U);
    f_094A30();
}

// P1 0x093DDA..0x093DEB, state
void CampaignActor::f_093DDA() {
    byte(0x7EU) = 0U;
    f_092A64(0x91114U);
    f_093ED8();
}

// P1 0x093DEC..0x093E71, state
void CampaignActor::f_093DEC() {
    byte(0x7EU) = 1U;
    u32 a0{};
    if (!bit(0x98U, 0U)) {
        const auto v = u32(byte(0x91U));
        if (u8(v) == 0U) {
            a0 = 0x910D4U;
        } else {
            u8 d0{};
            if (u8(v) != 1U) {
                d0 = u8(v);
            } else {
                const auto v_2 = word(0x6EU);
                const auto d7 = u16(r8(s16(v_2) + 0x10C346U));
                if (s8(d7) >= 0) {
                    const auto v_3 = u16(d7 + d7);
                    f_092AE8(r32(s16(v_3 + v_3) + 0x93E72U));
                    f_093ED8();
                    return;
                }
                d0 = u8(v_2);
            }
            if (d0 == 2U && r8(sword(0x6EU) + 0x10C346U) == 3U) {
                f_092AE8(0x92144U);
                f_093ED8();
                return;
            }
            a0 = 0x910D4U;
        }
    } else {
        u32 a0_2{};
        if (byte(0x9BU) != 0U) {
            const auto v_4 = byte(0x98U);
            byte(0x98U) = u8(v_4 ^ 2U);
            a0_2 = (v_4 & 2U) != 0U ? 0x91294U : 0x91254U;
        } else {
            const auto v_5 = byte(0x98U);
            byte(0x98U) = u8(v_5 ^ 2U);
            a0_2 = (v_5 & 2U) != 0U ? 0x91194U : 0x91154U;
        }
        a0 = a0_2;
    }
    f_092A64(a0);
    byte(0x7EU) = 0xFFU;
    const auto v_6 = u32(r8(sword(0x6EU) + 0x10C346U));
    if (u8(v_6) != 3U && u8(v_6) != 4U) {
        f_093ED8();
        return;
    }
    byte(0x7EU) = 4U;
    f_093ED8();
}

// P1 0x093ED8..0x093EFF, routine
void CampaignActor::f_093ED8() {
    byte(0x99U) = u8(byte(0x99U) & 0xEFU);
    byte(0x9AU) = u8(byte(0x9AU) & 0xEFU);
    byte(0x99U) = u8(byte(0x99U) & 0xBFU);
    byte(0x9AU) = u8(byte(0x9AU) & 0xBFU);
    f_092A48();
    byte(0x74U) = 0U;
    set(0x93F00U);
    f_093F00();
}

// P1 0x093F00..0x093FAF, state
void CampaignActor::f_093F00() {
    if (!bit(0x13U, 6U)) {
        f_09405E();
        return;
    }
    const u8 d0 = f_092B1C();
    if ((d0 & 2U) == 0U) {
        f_0937DC();
        return;
    }
    if ((d0 & 0x20U) != 0U) {
        f_093FC2();
        return;
    }
    lng(0x60U, 0U);
    ground_move_surface();
    if (tick()) {
        if (byte(0x7EU) == 0U) {
            set(0x93C34U);
        } else {
            set(0x93C3CU);
        }
    }
    if (byte(0x74U) != 0U) {
        if (bit(0x99U, 4U)) set(0x93DECU);
        if (bit(0x99U, 6U)) set(0x93DDAU);
        if (bit(0x98U, 3U)) set(0x93CCEU);
    }
    const auto v = u32(byte(0x7EU));
    if (s8(v) < 0) {
        f_094A30();
        return;
    }
    if (u8(v) != 0U) {
        byte(0x7EU) = u8(v - 1U);
        f_094A30();
        return;
    }
    if (!bit(0x98U, 3U)) {
        f_094A30();
        return;
    }
    set(0x93CCEU);
    f_094A30();
}

// P1 0x093FB0..0x093FC1, state
void CampaignActor::f_093FB0() {
    f_092A64(0x91814U);
    byte(0x8EU) = 3U;
    lng(0x34U, 0xA9000U);
    set(0x93FEAU);
    f_093FEA();
}

// P1 0x093FC2..0x093FE9, state
void CampaignActor::f_093FC2() {
    lng(0x30U, 0U);
    f_092A64(0x917D4U);
    lng(0x50U, 0xF772CU);
    byte(0x8EU) = 2U;
    lng(0x34U, 0xA9000U);
    set(0x93FEAU);
    f_093FEA();
}

// P1 0x093FEA..0x09405D, state
void CampaignActor::f_093FEA() {
    f_092B1C();
    lng(0x34U, lng(0x34U) + (s32(0xFFEA0000U - lng(0x34U)) >> 5));
    const u8 d0 = f_092B1C();
    const auto zero = (d0 & 8U) == 0U;
    const auto zero_2 = (d0 & 4U) == 0U;
    lng(0x30U, lng(0x30U) + sar(s32((zero ? (zero_2 ? 0U : 0xFFFC0000U) : 0x40000U) - lng(0x30U)), (zero ? (zero_2 ? 5U : 2U) : 2U) & 0x3FU));
    f_092BD6(d0);
    byte(0x76U) = u8(sword(0x34U) >= -1 ? 0xFFU : 0U);
    tick();
    if (!bit(0x13U, 6U)) {
        f_094A30();
        return;
    }
    set(0x9387EU);
    f_094A30();
}

// P1 0x09405E..0x094073, state
void CampaignActor::f_09405E() {
    lng(0x34U, 0xFFF00000U);
    air_move_surface();
    lng(0x34U, 0U);
    f_094074();
}

// P1 0x094074..0x09409D, state
void CampaignActor::f_094074() {
    lng(0x50U, 0xF7714U);
    byte(0x78U) = 0xFFU;
    f_092A64(0x917D4U);
    byte(0x8EU) = 2U;
    byte(0x76U) = 0U;
    set(0x93FEAU);
    f_093FEA();
}

// P1 0x09409E..0x0940FF, state
void CampaignActor::f_09409E() {
    lng(0x50U, 0xF7714U);
    const auto v = u32(byte(0x96U));
    if (u8(v) == 1U) {
        f_094140();
        return;
    }
    byte(0x13U) = u8(byte(0x13U) ^ 1U);
    if (u8(v) == 2U) {
        f_0941B4();
        return;
    }
    f_092A64(s8(byte(0x90U)) > 0 ? 0x90F14U : 0x90ED4U);
    f_092A48();
    if (!bit(0x13U, 0U)) {
        lng(0x60U, 0x30000U);
        set(0x94100U);
        f_094100();
        return;
    }
    lng(0x60U, 0xFFFD0000U);
    set(0x94100U);
    f_094100();
}

// P1 0x094100..0x09413F, state
void CampaignActor::f_094100() {
    if (!bit(0x13U, 6U)) {
        f_094074();
        return;
    }
    if (byte(0x96U) != 0U) {
        f_0941B4();
        return;
    }
    const u8 d0 = f_092B1C();
    if ((d0 & 0x20U) != 0U) {
        f_093FB0();
        return;
    }
    if ((d0 & 2U) != 0U) {
        f_093BBE();
        return;
    }
    ground_move_surface();
    if (!tick()) {
        f_094A30();
        return;
    }
    set(0x941B4U);
    f_094A30();
}

// P1 0x094140..0x094151, state
void CampaignActor::f_094140() {
    lng(0x60U, 0U);
    f_092A64(0x91854U);
    set(0x94152U);
    f_094152();
}

// P1 0x094152..0x0941B3, state
void CampaignActor::f_094152() {
    if (!bit(0x13U, 6U)) {
        f_094074();
        return;
    }
    if (byte(0x96U) != 1U) {
        f_0941B4();
        return;
    }
    const u8 d0 = f_092B1C();
    if ((d0 & 0xCU) == 0U) {
        f_09390A();
        return;
    }
    if (!bit(0x98U, 3U)) {
        f_0941B4();
        return;
    }
    if ((d0 & 0x20U) != 0U) {
        f_093FC2();
        return;
    }
    if ((d0 & 2U) != 0U) {
        f_093BBE();
        return;
    }
    lng(0x60U, bit(0x13U, 0U) ? 0x30000U : 0xFFFD0000U);
    ground_move_surface();
    tick();
    f_094A30();
}

// P1 0x0941B4..0x0941DF, state
void CampaignActor::f_0941B4() {
    lng(0x50U, 0xF7714U);
    byte(0x75U) = 0U;
    f_092A64(0x91794U);
    word(0x26U, 0x280U);
    byte(0x8EU) = 1U;
    word(0x7EU, 0x3FU);
    set(0x941E0U);
    f_0941E0();
}

// P1 0x0941E0..0x09428F, state
void CampaignActor::f_0941E0() {
    const auto v = byte(0x84U);
    byte(0x84U) = u8(v + 1U);
    byte(0x84U) = u8(byte(0x84U) | (carries<8>(v, 1U) ? 0xFFU : 0U));
    word(0x7EU, sword(0x7EU) >> 1);
    if (!bit(0x13U, 6U)) {
        f_094074();
        return;
    }
    const u8 d0 = f_092B1C();
    if (bit(0x98U, 3U)) {
        if (byte(0x96U) != 2U) {
            f_09409E();
            return;
        }
        byte(0x13U) = u8(byte(0x13U) ^ 1U);
    }
    if ((d0 & 0xCU) == 0U) {
        if (word(0x7EU) != 0U) {
            f_09390A();
            return;
        }
        f_0938AE();
        return;
    }
    if ((d0 & 0x20U) != 0U) {
        f_093FB0();
        return;
    }
    if ((d0 & 2U) != 0U) {
        f_093BBE();
        return;
    }
    if (byte(0x9BU) != 0U && bit(0x98U, 0U)) {
        if ((f_092B1C() & 0x10U) != 0U) {
            f_093B08();
            return;
        }
    }
    const u32 d0_2 = byte(0x91U) != 2U ? 0x30000U : 0x20000U;
    lng(0x60U, !bit(0x13U, 0U) ? d0_2 : 0U - d0_2);
    ground_move_surface();
    tick();
    f_094A30();
}

// P1 0x094298..0x094339, state
void CampaignActor::f_094298() {
    byte(0x98U) &= 0x7FU;
    byte(0x12U) = byte(0x17U);
    const auto v = word(0x6CU);
    sound(r16(s16(v + v) + 0x94290U));
    lng(0x50U, 0U);
    word(0x64U, 0xE0ECU);
    word(0x1EU, 0xE0ECU);
    if (byte(0x91U) == 2U) {
        f_092AE8(0x92154U);
        f_092A48();
        set(0x94350U);
        f_094350();
        return;
    }
    const auto v_2 = u32(byte(0x58U));
    if (u8(v_2) >= 0x14U) {
        f_094682();
        return;
    }
    const auto v_3 = u16(v_2 + v_2);
    switch (u16(v_3 + v_3)) {
    case 0U: {
        f_094682();
        return;
    }
    case 4U: {
        f_094682();
        return;
    }
    case 8U: {
        f_08BF88();
        u32 a0{};
        if (!bit(0x13U, 6U)) {
            a0 = 0x914D4U;
        } else {
            lng(0x30U, 0U);
            lng(0x34U, 0U);
            a0 = 0x91454U;
        }
        f_092A64(a0);
        f_092A48();
        if (s8(byte(0x59U)) < 0) {
            byte(0x13U) &= 0xFEU;
        } else {
            byte(0x13U) |= 1U;
        }
        word(0x7EU, 0x100U);
        byte(0x76U) = 0xFFU;
        set(0x94706U);
        f_094706();
        return;
    }
    case 0xCU: {
        f_094682();
        return;
    }
    case 0x10U: {
        f_094682();
        return;
    }
    case 0x14U: {
        f_094682();
        return;
    }
    case 0x18U: {
        f_094682();
        return;
    }
    case 0x1CU: {
        release_palettes();
        const auto v_4 = word(0x6CU);
        palette(r16(s16(v_4 + v_4) + 0x90E64U), 0U);
        const auto v_5 = word(0x6CU);
        palette(r16(s16(v_5 + v_5) + 0x90E64U), 0U);
        break;
    }
    case 0x20U: {
        release_palettes();
        const auto v_6 = word(0x6CU);
        palette(r16(s16(v_6 + v_6) + 0x90E54U), 0U);
        const auto v_7 = word(0x6CU);
        palette(r16(s16(v_7 + v_7) + 0x90E5CU), 0U);
        palette(0x51U, 0U);
        byte(0x12U) = byte(0x17U);
        f_092A64(0x91414U);
        f_092A48();
        if (s8(byte(0x59U)) < 0) {
            byte(0x13U) &= 0xFDU;
            lng(0x30U, 0xFFFE0000U);
        } else {
            byte(0x13U) |= 1U;
            lng(0x30U, 0x20000U);
        }
        lng(0x34U, 0xA9000U);
        byte(0x76U) = 0xFFU;
        set(0x94466U);
        f_094466();
        return;
    }
    case 0x24U: {
        f_094682();
        return;
    }
    case 0x28U: {
        f_094682();
        return;
    }
    case 0x2CU: {
        f_094682();
        return;
    }
    case 0x30U: {
        f_094682();
        return;
    }
    case 0x34U: {
        f_094682();
        return;
    }
    case 0x38U: {
        f_094682();
        return;
    }
    case 0x3CU: {
        f_094682();
        return;
    }
    case 0x40U: {
        release_palettes();
        const auto v_8 = word(0x6CU);
        palette(r16(s16(v_8 + v_8) + 0x90E84U), 0U);
        const auto v_9 = word(0x6CU);
        palette(r16(s16(v_9 + v_9) + 0x90E64U), 0U);
        break;
    }
    case 0x44U: {
        f_094682();
        return;
    }
    case 0x48U: {
        f_08BF88();
        if (!bit(0x13U, 6U)) {
            f_094682();
            return;
        }
        if (s8(byte(0x59U)) < 0) {
            byte(0x13U) &= 0xFEU;
        } else {
            byte(0x13U) |= 1U;
        }
        f_092A64(0x91494U);
        f_092A48();
        lng(0x60U, 0U);
        set(0x943BAU);
        f_0943BA();
        return;
    }
    case 0x4CU: {
        f_094682();
        return;
    }
    default: fail();
    }
    byte(0x12U) = byte(0x17U);
    f_092A64(0x913D4U);
    f_092A48();
    word(0x7EU, 0x80U);
    f_0946C0();
}

// P1 0x094350..0x094377, state
void CampaignActor::f_094350() {
    lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 5));
    lng(0x34U, lng(0x34U) - (s32(lng(0x34U)) >> 5));
    air_move_surface();
    if (!tick()) {
        f_0947C6();
        return;
    }
    set(0x947F0U);
    f_0947F0();
}

// P1 0x0943BA..0x0943D3, state
void CampaignActor::f_0943BA() {
    ground_move_surface();
    if (!tick()) {
        f_0947C6();
        return;
    }
    set(0x94782U);
    f_0947C6();
}

// P1 0x094466..0x0944A9, state
void CampaignActor::f_094466() {
    lng(0x34U, lng(0x34U) + (s32(0xFFEA0000U - lng(0x34U)) >> 6));
    lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 6));
    air_move_surface();
    if (tick()) set(0x94782U);
    if (!bit(0x13U, 6U)) {
        f_0947C6();
        return;
    }
    byte(0x76U) = 0U;
    f_0947C6();
}

// P1 0x0945C4..0x09462D, state
void CampaignActor::f_0945C4(u32 d2, u32 d3) {
    u32 v{};
    u32 d1{};
    u32 a0{};
    bool carry{};
    lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 4));
    v = u32(word(0x7EU));
    if (u16(v) != 0U) {
        word(0x7EU, v - 1U);
        const auto got = f_076DBA(d2, d3);
        d1 = got.d1;
        a0 = got.a0;
        carry = got.carry;
        if (carry) {
            lng(0x34U, u32(s32(d1 + r32(a0 + 0x18U) - 0x80000U - lng(0x40U)) >> 3));
            goto at_09460E;
        }
    }
    lng(0x34U, lng(0x34U) + (s32(0xFFF00000U - lng(0x34U)) >> 5));
at_09460E:
    tick();
    collide_surface();
    if (!bit(0x13U, 6U)) {
        f_0947C6();
        return;
    }
    leave();
}

// P1 0x09462E..0x094681, state
void CampaignActor::f_09462E(u32 d2, u32 d3) {
    word(0x64U, 0xE0ECU);
    word(0x1EU, 0xE0ECU);
    byte(0x98U) &= 0x7FU;
    byte(0x12U) = byte(0x17U);
    const auto v = word(0x6CU);
    sound(r16(s16(v + v) + 0x94290U));
    byte(0x12U) = byte(0x17U);
    byte(0x59U) = u8(s16(word(0x3CU) - 0xA0U) >= 0 ? 0xFFU : 0U);
    if (!f_076DBA(d2, d3).carry) {
        f_094682();
        return;
    }
    if (u8(f_08FD3E()) != 2U) {
        f_094682();
        return;
    }
    release_palettes();
    const auto v_2 = word(0x6CU);
    palette(r16(s16(v_2 + v_2) + 0x90E6CU), 0U);
    f_092A64(0x91354U);
    f_092A48();
    lng(0x34U, 0U);
    word(0x7EU, 0x1EU);
    set(0x945C4U);
    f_0945C4(d2, d3);
}

// P1 0x094682..0x0946BF, routine
void CampaignActor::f_094682() {
    release_palettes();
    const auto v = word(0x6CU);
    palette(r16(s16(v + v) + 0x90E54U), 0U);
    f_092A64(!bit(0x13U, 6U) ? 0x91394U : 0x91314U);
    f_092A48();
    word(0x7EU, 0x20U);
    f_0946C0();
}

// P1 0x0946C0..0x094705, routine
void CampaignActor::f_0946C0() {
    lng(0x34U, 0xA9000U);
    if (s8(byte(0x59U)) < 0) {
        byte(0x13U) &= 0xFEU;
        lng(0x30U, 0xFFFE0000U);
    } else {
        byte(0x13U) |= 1U;
        lng(0x30U, 0x20000U);
    }
    f_096150();
    byte(0x76U) = 0xFFU;
    byte(0x13U) &= 0xBFU;
    set(0x94706U);
    f_094706();
}

// P1 0x094706..0x094781, state
void CampaignActor::f_094706() {
    if (bit(0x13U, 6U)) {
        lng(0x60U, 0U);
        ground_move_surface();
    } else {
        lng(0x34U, lng(0x34U) + (s32(0xFFEA0000U - lng(0x34U)) >> 5));
        lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 5));
        air_move_surface();
    }
    word(0x26U, word(0x26U) + (s16(word(0x7EU) - word(0x26U)) >> 4));
    if (tick()) set(0x94782U);
    if (!bit(0x13U, 6U)) {
        f_0947C6();
        return;
    }
    lng(0x30U, 0U);
    word(0x7EU, 0x100U);
    byte(0x76U) = 0U;
    f_0947C6();
}

// P1 0x094782..0x09478D, state
void CampaignActor::f_094782() {
    byte(0x7EU) = 0x1EU;
    set(0x9478EU);
    f_09478E();
}

// P1 0x09478E..0x0947C5, state
void CampaignActor::f_09478E() {
    const auto v = u32(byte(0x7EU));
    if (u8(v) < 1U) {
        set(0x947F0U);
        f_0947F0();
        return;
    }
    byte(0x7EU) = u8(v - 1U);
    lng(0x30U, 0U);
    lng(0x34U, lng(0x34U) - 0x5000U);
    air_move_surface();
    if (!bit(0x7EU, 0U)) {
        f_0947C6();
        return;
    }
    tick();
    f_0947C6();
}

// P1 0x0947C6..0x0947EF, routine
void CampaignActor::f_0947C6() {
    f_0D3DD8();
    if (word(0x3CU) < 0x140U && u16(word(0x40U) - 0xC0U) < 0x200U) return;
    set(0x947F0U);
    f_0947F0();
}

// P1 0x0947F0..0x094803, state
void CampaignActor::f_0947F0() {
    if (f_08FBF0() == 0U) return;
    leave();
}

// P1 0x094804..0x09482D, state
void CampaignActor::f_094804() {
    byte(0x9CU) = 0U;
    byte(0x79U) = 0xFFU;
    byte(0x78U) = 0xFFU;
    byte(0x13U) &= 0xFEU;
    lng(0x50U, 0U);
    f_092A48();
    set(0x9482EU);
    f_09482E();
}

// P1 0x09482E..0x094897, state
void CampaignActor::f_09482E() {
    f_0D3E60();
    if (!f_08F14C()) {
        byte(0x98U) |= 0x80U;
        f_094A30();
        return;
    }
    byte(0x98U) &= 0x7FU;
    if (f_0D4320(u8(word(0x6EU))).d0 == 4U) {
        f_0948FA();
        return;
    }
    if (!bit(0x13U, 6U)) {
        byte(0x98U) |= 0x80U;
        f_094A30();
        return;
    }
    const u32 a0 = f_09F192(u8(word(0x6EU)));
    w16(a0 + 4U, r16(a0 + 4U) | 4U);
    const u32 a0_2 = f_09F192(u8(word(0x6EU)));
    w16(a0_2 + 4U, r16(a0_2 + 4U) | 8U);
    f_0949B4();
}

// P1 0x0948FA..0x094939, routine
void CampaignActor::f_0948FA() {
    word(0x64U, 0x87F4U);
    word(0x1EU, 0x87F4U);
    set_palette_slot(byte(0x19U), 0xDU);
    f_092AE8(0x91FF4U);
    lng(0x30U, 0U);
    lng(0x34U, 0xC0000U);
    lng(0x7EU, 0x100000U);
    set(0x9493AU);
    f_09493A();
}

// P1 0x09493A..0x094995, state
void CampaignActor::f_09493A() {
    f_0D3DD8();
    lng(0x7EU, lng(0x7EU) + (s32(0xFFE80000U - lng(0x7EU)) >> 4));
    lng(0x34U, lng(0x34U) + (s32(lng(0x7EU) - lng(0x34U)) >> 4));
    air_move_surface();
    tick();
    if (s32(lng(0x34U)) <= -0x40000) set(0x94996U);
    if (!bit(0x13U, 6U)) {
        word(0x82U, word(0x82U) | 6U);
        f_094A30();
        return;
    }
    set(0x94996U);
    word(0x82U, word(0x82U) | 6U);
    f_094A30();
}

// P1 0x094996..0x0949B3, state
void CampaignActor::f_094996() {
    if (!spawn(0x96012U, 0x1DU).made) {
        f_094074();
        return;
    }
    word(0x82U, 0x5AU);
    f_092F4A();
}

// P1 0x0949B4..0x0949D1, state
void CampaignActor::f_0949B4() {
    f_092A64(0x91694U);
    f_092A48();
    lng(0x30U, 0U);
    lng(0x34U, 0xB7000U);
    set(0x949D2U);
    f_0949D2();
}

// P1 0x0949D2..0x094A0B, state
void CampaignActor::f_0949D2() {
    if (f_08F14C()) {
        const u32 a0 = f_09F192(u8(word(0x6EU)));
        w16(a0 + 4U, r16(a0 + 4U) | 4U);
        const u32 a0_2 = f_09F192(u8(word(0x6EU)));
        w16(a0_2 + 4U, r16(a0_2 + 4U) | 8U);
    }
    f_0D3DD8();
    word(0x82U, word(0x82U) | 0x1EU);
    f_093FEA();
}

// P1 0x094A30..0x094A5D, routine
void CampaignActor::f_094A30() {
    if (bit(0x13U, 6U) && byte(0x6AU) == 8U) f_053606();
    byte(0x77U) = u8(0U - (byte(0x8EU) == 3U ? 0xFFU : 0U));
    f_F94A5C(lng(0x7AU));
    f_094A5E();
}

// P1 0x094A5E..0x094E4B, routine
void CampaignActor::f_094A5E() {
    if (byte(0x58U) == 0xFU) byte(0x9DU) = 0xFFU;
    const auto v = u32(byte(0x91U));
    const auto v_2 = u32(byte(0x6AU));
    byte(0x9BU) = u8(u8(v) == 0U || u8(v) == 1U ? u32(u8((u8(v_2) == 7U ? 0xFFU : 0U) | (u8(v_2) == 4U ? 0xFFU : 0U))) : 0U);
    if (!bit(0x14U, 7U)) {
        if (!f_0D3D68()) {
            const auto v_3 = byte(0x98U);
            byte(0x98U) &= 0x7FU;
            if ((v_3 & 0x80U) != 0U) {
                byte(0x98U) &= 0x7FU;
                const auto got = f_0D3EBC();
                const u8 d0 = got.d0;
                const u8 d1 = got.d1;
                if (d0 == 0U) {
                    if (f_08F14C()) {
                        f_0949B4();
                        return;
                    }
                    byte(0x58U) = d1;
                    byte(0x14U) |= 0x80U;
                    f_094298();
                    return;
                }
                if (d0 == 1U) {
                    f_0949B4();
                    return;
                }
                if (d0 == 2U) {
                    lng(0x30U, 0U);
                    lng(0x34U, 0x20000U);
                    f_094074();
                    return;
                }
                if (d0 == 3U) {
                    f_09390A();
                    return;
                }
                if (d0 == 5U) {
                    byte(0x13U) |= 1U;
                    f_09390A();
                    return;
                }
                if (d0 == 4U) {
                    f_0948FA();
                    return;
                }
                f_0949B4();
                return;
            }
        } else {
            const auto v_4 = byte(0x98U);
            byte(0x98U) |= 0x80U;
            if ((v_4 & 0x80U) == 0U) set(0x94804U);
        }
    }
    const auto v_5 = word(0x6EU);
    const auto v_6 = u16(v_5 + v_5);
    if (bit(0x14U, 7U)) {
        w8(s16(v_5) + 0x10C346U, 0xFFU);
        w16(s16(v_6) + 0x10C34CU, 0xFFFFU);
    }
    if (r16(s16(v_6) + 0x10C34CU) == 0U) {
        w16(s16(v_6) + 0x10C34CU, 0xFFFFU);
        w8(s16(v_5) + 0x10C346U, 0xFFU);
    }
    const auto v_7 = word(0x6EU);
    const auto v_8 = u16(v_7 + v_7);
    const auto v_9 = u32(r16(s16(v_8) + 0x10C350U));
    if (u16(v_9) != 0U) {
        const auto v_10 = u16(v_9 - 1U);
        w16(s16(v_8) + 0x10C350U, v_10);
        if (v_10 == 0U && byte(0x91U) == 2U) byte(0x92U) = 0U;
    }
    if (byte(0x91U) == 1U) {
        if (r8(sword(0x6EU) + 0x10C346U) == 0xFFU && byte(0x92U) != 0U) {
            byte(0x92U) = 0U;
            const auto a0 = u32(spawn(0x964BEU, 0x2CU, 0x1013ECU).a0);
            w16(a0 + 0x6CU, word(0x6CU));
            f_002F9C(a0);
            place(a0, 0U, 0x10U);
        }
    }
    if (!bit(0x98U, 7U)) {
        const auto d0_2 = u32(byte(0x92U));
        if (u8(d0_2) < 4U) {
            byte(0x92U) = 0xFFU;
            const auto d1_2 = u32(byte(0x91U));
            const auto v_11 = u16(d1_2 + d1_2);
            const auto v_12 = u32(r8(s16(d0_2 + (v_11 + v_11)) + 0x94A20U));
            if (s8(v_12) >= 0) {
                byte(0x91U) = u8(v_12);
                if (u8(v_12) != 1U) {
                    if (u8(v_12) != 3U) {
                        if (u8(v_12) != 2U) {
                            if (u8(d1_2) != 2U) {
                                if (u8(d1_2) != 3U) {
                                    if (lng(0x7AU) == 0x94EF0U) {
                                        if (bit(0x13U, 6U)) {
                                            if ((f_092B1C() & 2U) != 0U) set(0x93C20U);
                                        }
                                    } else {
                                        lng(0x7AU, 0x94FE8U);
                                    }
                                } else {
                                    set(0x93122U);
                                }
                            } else {
                                set(0x9373EU);
                            }
                        } else {
                            if (!bit(0x98U, 7U) && bit(0x13U, 6U)) set(0x93736U);
                        }
                    } else {
                        const auto d0_3 = word(0x6EU);
                        w8(s16(d0_3) + 0x10C346U, 0xFFU);
                        w16(s16(d0_3 + d0_3) + 0x10C34CU, 0xFFFFU);
                        byte(0x58U) = 0U;
                        byte(0x14U) &= 0x7FU;
                        byte(0x14U) |= 0x40U;
                        word(0x82U, 0x14U);
                        set(0x9316AU);
                    }
                } else {
                    byte(0x97U) = 6U;
                    if (lng(0x7AU) == 0x94EF0U) {
                        if (bit(0x13U, 6U)) {
                            if ((f_092B1C() & 2U) != 0U) set(0x93C44U);
                        }
                    } else {
                        lng(0x7AU, 0x9502AU);
                    }
                }
            }
        }
    }
    const auto v_13 = u32(byte(0x97U));
    if (u8(v_13) != 0U) {
        const auto v_14 = u8(v_13 - 1U);
        byte(0x97U) = v_14;
        const auto v_15 = word(0x6CU);
        fade_palette_slot(byte(0x17U), u16(v_14 == 3U || v_14 == 5U ? 0x390U : u32(r16((v_14 != 1U ? 0x90E54U : 0x90E74U) + s16(v_15 + v_15)))), 0x20U);
    }
    byte(0x14U) &= 0xBFU;
    if (word(0x82U) != 0U) {
        byte(0x14U) |= 0x40U;
        byte(0x12U) = byte(0x17U);
        const auto v_16 = u32(word(0x82U));
        word(0x82U, v_16 - 1U);
        if (u16(v_16) != 1U) {
            if (bit(0x98U, 2U)) {
                const auto v_17 = u32(word(0x82U));
                if (u16(v_17) >= 0x10U) {
                    if ((v_17 & 1U) != 0U) byte(0x12U) = byte(0x18U);
                }
            }
        } else {
            byte(0x98U) &= 0xFBU;
        }
    }
    if ((r8(0x10F000U) & 0x80U) != 0U) byte(0x14U) |= 0x40U;
    if (f_09F1BC(word(0x6EU))) byte(0x14U) |= 0x40U;
    if (bit(0x14U, 6U)) {
        byte(0x58U) = 0U;
        byte(0x14U) &= 0x7FU;
    }
    hurt();
    const auto d0_4 = u32(byte(0x58U));
    if (u8(d0_4) != 0x10U) {
        if (bit(0x14U, 7U)) set(0x94298U);
    } else {
        if (byte(0x91U) == 3U) {
            set(0x94298U);
        } else {
            byte(0x58U) = 0U;
            byte(0x14U) &= 0x7FU;
            byte(0x14U) |= 0x40U;
            byte(0x92U) = 3U;
        }
    }
    if (sword(0x40U) < s16(r16(0x10C354U))) {
        byte(0x14U) |= 0x80U;
        set(0x9462EU);
    }
    if (byte(0x9DU) != 0U) {
        byte(0x14U) |= 0x80U;
        byte(0x58U) = 6U;
        set(0x94298U);
    }
    byte(0x98U) &= 0xFEU;
    const auto d0_5 = u8(strike(0xF7750U).hit_class);
    if (d0_5 != 5U && d0_5 != 4U) {
        byte(0x9AU) = 0xFFU;
        return;
    }
    byte(0x98U) |= 1U;
    byte(0x9AU) = 0xFFU;
}

// P1 0x094E4C..0x094EA1, routine
u16 CampaignActor::f_094E4C() {
    const auto v = word(0x70U);
    const auto v_2 = word(0x72U);
    const u16 d0 = !bit(0x13U, 0U) ? v : u16(0U - v);
    const u16 d1 = !bit(0x13U, 1U) ? v_2 : u16(0U - v_2);
    word(0x3CU, word(0x3CU) + d0);
    word(0x40U, word(0x40U) + d1);
    word(0x44U, word(0x44U) + d0);
    word(0x48U, word(0x48U) + d1);
    const auto d7 = u16(track_done(a + 0x86U - a, tick_track(a + 0x86U)));
    word(0x3CU, word(0x3CU) - d0);
    word(0x40U, word(0x40U) - d1);
    word(0x44U, word(0x44U) - d0);
    word(0x48U, word(0x48U) - d1);
    return d7;
}

// P1 0x094EA2..0x094EEF, routine
void CampaignActor::f_094EA2(u32 a0) {
    u32 v{};
    u32 d1{};
    u8 d0{};
    u32 a0_2{};
    u32 a0_3{};
    u32 v_2{};
    u32 a0_4{};
    v = u32(byte(0x8EU));
    if (u8(v) != 0xFFU) {
        d1 = u32(byte(0x8FU));
        d0 = u8(u8(d1) == 0xFFU || (shr(peek16(u8(d1 + d1) + 0x90E44U), v & 0x1FU) & 1U) == 0U ? u32(u8(v)) : 0xFFU);
        if (d0 == 2U) {
            byte(0x96U) = 0U;
            byte(0x8FU) = 2U;
            a0_2 = 0x91CD4U;
        } else {
            if (d0 != 3U) {
                if (d0 != 1U) {
                    if (d0 != 0U) goto at_094EEE;
                    f_09502A();
                    return;
                }
                byte(0x96U) = 0U;
                byte(0x8FU) = 1U;
                if (s8(byte(0x90U)) > 0) {
                    a0_3 = 0x91AD4U;
                } else {
                    byte(0x90U) = 0U;
                    a0_3 = 0x91954U;
                }
                if (byte(0x91U) == 0U) {
                    f_09505C(a0_3);
                    return;
                }
                f_0950D2(a0_3);
                return;
            }
            byte(0x96U) = 0U;
            byte(0x8FU) = 3U;
            a0_2 = 0x91D14U;
        }
        v_2 = u32(byte(0x90U));
        if (u8(v_2) == 0U) {
            a0_4 = a0_2;
        } else if (s8(v_2) < 0) {
            a0_4 = 0x91C14U;
        } else {
            byte(0x90U) = 0U;
            byte(0x8FU) = 5U;
            a0_4 = 0x91B54U;
        }
        f_092A94(a0_4);
        byte(0x95U) = 0U;
        lng(0x7AU, 0x9510AU);
        f_09510A();
        return;
    }
at_094EEE:
    switch (a0) {
    case 0x94F02U: {
        return;
    }
    case 0x95018U: {
        if (f_094E4C() == 0U) return;
        byte(0x8FU) = 0xFFU;
        return;
    }
    case 0x951E0U: {
        if (f_094E4C() == 0U) return;
        byte(0x8FU) = 0xFFU;
        return;
    }
    default: fail();
    }
}

// P1 0x094EF0..0x094F01, routine
void CampaignActor::f_094EF0() {
    byte(0x96U) = 0U;
    byte(0x8FU) = 0xFFU;
    f_094EA2(0x94F02U);
}

// P1 0x094F86..0x094FB5, routine
void CampaignActor::f_094F86() {
    byte(0x96U) = 0U;
    byte(0x8FU) = 6U;
    const auto v = u32(byte(0x90U));
    f_0950D2(u8(v) != 0U ? (s8(v) < 0 ? 0x91C14U : 0x91A94U) : 0x918D4U);
}

// P1 0x094FE8..0x09500F, routine
void CampaignActor::f_094FE8() {
    byte(0x98U) &= 0xDFU;
    f_092B00(0x91FD4U);
    byte(0x90U) = 0U;
    byte(0x8FU) = 4U;
    byte(0x95U) = 0U;
    lng(0x7AU, 0x95010U);
    f_095010();
}

// P1 0x095010..0x095017, routine
void CampaignActor::f_095010() {
    f_094EA2(0x95018U);
}

// P1 0x09502A..0x09505B, routine
void CampaignActor::f_09502A() {
    byte(0x98U) |= 0x20U;
    byte(0x96U) = 0U;
    byte(0x8FU) = 0U;
    const auto v = u32(byte(0x90U));
    if (u8(v) == 0U) {
        f_09505C(0x918D4U);
        return;
    }
    if (s8(v) < 0) {
        f_09505C(0x91C14U);
        return;
    }
    f_09505C(0x91A94U);
}

// P1 0x09505C..0x0950D1, routine
void CampaignActor::f_09505C(u32 a0) {
    if (byte(0x90U) != 0U) {
        f_0950D2(a0);
        return;
    }
    const auto v = word(0x6EU);
    const auto v_2 = u32(r8(s16((((v & 0xFF00U) | u8(r8(s16(v) + 0x10C346U) + 1U)) << 2) + word(0x6CU)) + 0x94FD0U));
    if (u8(v_2) == 0xFFU) {
        f_0950D2(a0);
        return;
    }
    if (u8(v_2) > byte(0x93U)) {
        f_0950D2(a0);
        return;
    }
    if (!bit(0x13U, 6U)) {
        f_0950D2(a0);
        return;
    }
    if (!f_092AC8(0x91D54U)) {
        f_0950D2(a0);
        return;
    }
    byte(0x93U) = 0U;
    byte(0x98U) &= 0xDFU;
    byte(0x8FU) = 4U;
    if (byte(0x91U) == 0U) {
        f_0950D2(0x91D54U);
        return;
    }
    byte(0x8FU) = 7U;
    f_0950D2(0x91D54U);
}

// P1 0x0950D2..0x095109, routine
void CampaignActor::f_0950D2(u32 a0) {
    u8 v{};
    if (byte(0x91U) == 2U) {
        v = byte(0x98U);
        byte(0x98U) &= 0xEFU;
        if ((v & 0x10U) != 0U) {
            f_092B00(0x92164U);
            byte(0x8FU) = 4U;
            goto at_0950FC;
        }
    }
    f_092A94(a0);
at_0950FC:
    byte(0x95U) = 0U;
    lng(0x7AU, 0x9510AU);
    f_09510A();
}

// P1 0x09510A..0x0951DF, routine
void CampaignActor::f_09510A() {
    u8 d0{};
    u32 v{};
    u8 d0_2{};
    u8 v_2{};
    u32 d0_3{};
    bool carry{};
    u32 d1{};
    d0 = f_092B1C();
    if ((d0 & 0x40U) != 0U) {
        f_095278();
        return;
    }
    if ((d0 & 0x10U) != 0U) {
        f_0952B8();
        return;
    }
    v = u32(byte(0x90U));
    if (u8(v) != 0U) {
        if (s8(v) < 0) {
            if ((d0 & 1U) != 0U) {
                byte(0x90U) = 1U;
                f_092A94(0x91C94U);
                goto at_0958A4;
            }
            if ((d0 & 2U) == 0U) {
                byte(0x90U) = 0U;
                f_092A94(0x91C54U);
                goto at_0958A4;
            }
        } else {
            if ((d0 & 2U) != 0U) {
                byte(0x90U) = 0xFFU;
                f_092A94(0x91B94U);
                goto at_0958A4;
            }
            if ((d0 & 1U) == 0U) {
                byte(0x90U) = 0U;
                f_092A94(0x91B14U);
                goto at_0958A4;
            }
        }
    } else {
        if (!bit(0x13U, 6U)) {
            if ((d0 & 2U) != 0U) {
                byte(0x90U) = 0xFFU;
                f_092A94(0x91BD4U);
                goto at_0958A4;
            }
        } else if ((d0 & 1U) != 0U) {
            byte(0x90U) = 1U;
            f_092A94(0x91A54U);
            goto at_0958A4;
        }
    }
    if (byte(0x90U) != 0U) {
        f_094EA2(0x951E0U);
        return;
    }
    d0_2 = byte(0x95U);
    v_2 = u8(d0_2 + 1U - (carries<8>(d0_2, 1U) ? 1U : 0U));
    byte(0x95U) = v_2;
    if (v_2 < 4U) {
        f_094EA2(0x951E0U);
        return;
    }
    d0_3 = u32(rng());
    if (u16(d0_3) >= byte(0x95U)) {
        f_094EA2(0x951E0U);
        return;
    }
    byte(0x95U) = 0U;
    carry = f_092AC8(0x91914U);
    d1 = u32(byte(0x8FU));
    if (!carry || u8(d1) == 0xFFU || (r16(u8(d1 + d1) + 0x90E44U) & 0x10U) != 0U) {
        f_094EA2(0x951E0U);
        return;
    }
    byte(0x98U) &= 0xDFU;
    byte(0x96U) = 0U;
    byte(0x8FU) = 4U;
    f_0950D2(0x91914U);
    return;
at_0958A4:
    byte(0x96U) = 1U;
    lng(0x7AU, 0x958B2U);
    f_0958B2();
}

// P1 0x0951F2..0x09522D, routine
void CampaignActor::f_0951F2() {
    byte(0x98U) &= 0xDFU;
    byte(0x90U) = 0U;
    byte(0x96U) = 1U;
    byte(0x90U) = 0U;
    const auto v = byte(0x98U);
    byte(0x98U) = u8(v ^ 2U);
    f_092A94((v & 2U) != 0U ? 0x91994U : 0x919D4U);
    byte(0x74U) = 0U;
    lng(0x7AU, 0x9522EU);
    f_09522E();
}

// P1 0x09522E..0x095277, routine
void CampaignActor::f_09522E() {
    const u8 d0 = f_092B1C();
    if (byte(0x74U) == 0U) {
        const u32 a0 = f_09F192(u8(word(0x6EU)));
        w16(a0 + 4U, r16(a0 + 4U) | 2U);
    } else {
        byte(0x96U) = 0U;
        if ((d0 & 0x40U) != 0U) {
            f_095278();
            return;
        }
        if (((d0 & 0xBFU) & 0x10U) != 0U) {
            f_0952B8();
            return;
        }
    }
    if (f_094E4C() == 0U) return;
    lng(0x7AU, 0x94F86U);
}

// P1 0x095278..0x0952B7, routine
void CampaignActor::f_095278() {
    byte(0x98U) &= 0xDFU;
    byte(0x96U) = 2U;
    byte(0x99U) = u8(byte(0x99U) & 0xBFU);
    byte(0x9AU) = u8(byte(0x9AU) & 0xBFU);
    if (f_095F88()) {
        f_092B00(0x920E4U);
        f_095360();
        return;
    }
    byte(0x90U) = 0U;
    byte(0x74U) = 0U;
    f_09535C(0x91A14U);
}

// P1 0x0952B8..0x09535B, routine
void CampaignActor::f_0952B8() {
    byte(0x99U) = u8(byte(0x99U) & 0xEFU);
    byte(0x9AU) = u8(byte(0x9AU) & 0xEFU);
    byte(0x98U) &= 0xDFU;
    byte(0x96U) = 2U;
    if (byte(0x91U) != 3U) {
        if (bit(0x98U, 0U)) {
            f_0951F2();
            return;
        }
        if (byte(0x91U) == 1U) {
            if (r8(sword(0x6EU) + 0x10C346U) < 5U) {
                f_09550A();
                return;
            }
        }
        if (byte(0x91U) == 2U && r8(sword(0x6EU) + 0x10C346U) == 3U) {
            byte(0x99U) = u8(byte(0x99U) & 0xEFU);
            byte(0x9AU) = u8(byte(0x9AU) & 0xEFU);
            byte(0x99U) = u8(byte(0x99U) & 0xBFU);
            byte(0x9AU) = u8(byte(0x9AU) & 0xBFU);
            byte(0x74U) = 0U;
            const u8 d0 = f_092B1C();
            byte(0x90U) = 0U;
            u32 a0{};
            if ((d0 & 1U) == 0U) {
                a0 = 0x92114U;
            } else {
                byte(0x90U) = 1U;
                a0 = 0x92124U;
            }
            u32 a0_2{};
            if ((d0 & 2U) == 0U) {
                a0_2 = a0;
            } else {
                byte(0x90U) = 0xFFU;
                a0_2 = 0x92134U;
            }
            f_092B00(a0_2);
            lng(0x7AU, 0x9544AU);
            f_09544A();
            return;
        }
    }
    const u8 d0_2 = f_092B1C();
    if ((d0_2 & 1U) != 0U) {
        byte(0x90U) = 1U;
        f_09535C(0x91DD4U);
        return;
    }
    if ((d0_2 & 2U) == 0U) {
        byte(0x90U) = 0U;
        f_09535C(0x91D94U);
        return;
    }
    byte(0x90U) = 0xFFU;
    f_09535C(0x91E14U);
}

// P1 0x09535C..0x09535F, routine
void CampaignActor::f_09535C(u32 a0) {
    f_092A94(a0);
    f_095360();
}

// P1 0x095360..0x095385, routine
void CampaignActor::f_095360() {
    byte(0x99U) = u8(byte(0x99U) & 0xEFU);
    byte(0x9AU) = u8(byte(0x9AU) & 0xEFU);
    byte(0x99U) = u8(byte(0x99U) & 0xBFU);
    byte(0x9AU) = u8(byte(0x9AU) & 0xBFU);
    byte(0x74U) = 0U;
    lng(0x7AU, 0x95386U);
    f_095386();
}

// P1 0x095386..0x0953ED, routine
void CampaignActor::f_095386() {
    f_092B1C();
    if (byte(0x74U) == 0U) {
        if (bit(0x13U, 6U)) {
            const u32 a0 = f_09F192(u8(word(0x6EU)));
            w16(a0 + 4U, r16(a0 + 4U) | 2U);
        }
    } else {
        byte(0x96U) = 0U;
        if (bit(0x99U, 4U)) lng(0x7AU, 0x952B8U);
        if (bit(0x99U, 6U)) lng(0x7AU, 0x95278U);
    }
    if (f_094E4C() == 0U) return;
    lng(0x7AU, 0x94F86U);
}

// P1 0x09544A..0x0954E5, routine
void CampaignActor::f_09544A() {
    const u8 d0 = f_092B1C();
    if (byte(0x74U) != 0U) {
        byte(0x96U) = 0U;
        const auto v = byte(0x99U);
        byte(0x99U) &= 0xBFU;
        if ((v & 0x40U) != 0U) {
            f_095278();
            return;
        }
        const auto v_2 = byte(0x99U);
        byte(0x99U) &= 0xEFU;
        if ((v_2 & 0x10U) != 0U) {
            f_0952B8();
            return;
        }
        u8 d0_2{};
        if (byte(0x90U) == 1U || (d0 & 1U) == 0U) {
            d0_2 = d0;
        } else {
            byte(0x90U) = 1U;
            const u8 d0_3 = f_092AE8(0x92124U);
            d0_2 = d0_3;
        }
        u8 d0_4{};
        if (byte(0x90U) == 0xFFU || (d0_2 & 2U) == 0U) {
            d0_4 = d0_2;
        } else {
            byte(0x90U) = 0xFFU;
            const u8 d0_5 = f_092AE8(0x92134U);
            d0_4 = d0_5;
        }
        if (byte(0x90U) != 0U && (d0_4 & 3U) == 0U) {
            byte(0x90U) = 0U;
            f_092AE8(0x92114U);
        }
    }
    if (f_094E4C() == 0U) return;
    lng(0x7AU, 0x94F86U);
}

// P1 0x09550A..0x095575, routine
void CampaignActor::f_09550A() {
    const auto v = word(0x6EU);
    const auto v_2 = u32(r8(s16(v) + 0x10C346U));
    const auto d0 = u16((v & 0xFF00U) | u8(v_2));
    if (u8(v_2) == 3U) {
        f_095610();
        return;
    }
    if (u8(v_2) == 4U) {
        f_095576();
        return;
    }
    const u8 d0_2 = f_092B1C();
    u32 a0{};
    if ((d0_2 & 1U) == 0U) {
        if ((d0_2 & 2U) == 0U) {
            byte(0x90U) = 0U;
            a0 = 0x954E6U;
        } else {
            byte(0x90U) = 0xFFU;
            a0 = 0x954FEU;
        }
    } else {
        byte(0x90U) = 1U;
        a0 = 0x954F2U;
    }
    const auto v_3 = u16(d0 + d0);
    f_092B00(r32(a0 + s16(v_3 + v_3)));
    f_095360();
}

// P1 0x095576..0x0955D9, routine
void CampaignActor::f_095576() {
    byte(0x99U) = u8(byte(0x99U) & 0xEFU);
    byte(0x9AU) = u8(byte(0x9AU) & 0xEFU);
    if (bit(0x98U, 0U)) {
        f_0951F2();
        return;
    }
    byte(0x96U) = 2U;
    const u8 d0 = f_092B1C();
    byte(0x90U) = 0U;
    u32 a0{};
    if ((d0 & 1U) == 0U) {
        a0 = 0x91F54U;
    } else {
        byte(0x90U) = 1U;
        a0 = 0x91F64U;
    }
    u32 a0_2{};
    if ((d0 & 2U) == 0U) {
        a0_2 = a0;
    } else {
        byte(0x90U) = 0xFFU;
        a0_2 = 0x91F74U;
    }
    f_092B00(a0_2);
    byte(0x74U) = 0U;
    lng(0x7AU, 0x955DAU);
    f_0955FC();
}

// P1 0x0955DA..0x0955FB, routine
void CampaignActor::f_0955DA() {
    if ((f_092B1C() & 0x40U) != 0U) {
        f_095278();
        return;
    }
    if (byte(0x74U) == 0U) {
        f_0955FC();
        return;
    }
    const auto v = byte(0x99U);
    byte(0x99U) &= 0xEFU;
    if ((v & 0x10U) != 0U) {
        f_095576();
        return;
    }
    f_0955FC();
}

// P1 0x0955FC..0x09560F, routine
void CampaignActor::f_0955FC() {
    if (f_094E4C() == 0U) return;
    lng(0x7AU, 0x94F86U);
}

// P1 0x095610..0x09568D, routine
void CampaignActor::f_095610() {
    byte(0x99U) = u8(byte(0x99U) & 0xEFU);
    byte(0x9AU) = u8(byte(0x9AU) & 0xEFU);
    if (bit(0x98U, 0U)) {
        f_0951F2();
        return;
    }
    byte(0x96U) = 2U;
    const u8 d0 = f_092B1C();
    u32 a0{};
    if ((d0 & 1U) == 0U) {
        if ((d0 & 2U) == 0U) {
            const auto v = byte(0x90U);
            if (s8(v) > 0) {
                f_095736();
                return;
            }
            if (s8(v) < 0) {
                f_095744();
                return;
            }
            a0 = 0x91ED4U;
        } else {
            const auto v_2 = u32(byte(0x90U));
            if (u8(v_2) == 0U) {
                f_09571A();
                return;
            }
            if (s8(v_2) >= 0) {
                f_095736();
                return;
            }
            a0 = 0x91EF4U;
        }
    } else {
        const auto v_3 = u32(byte(0x90U));
        if (u8(v_3) == 0U) {
            f_095728();
            return;
        }
        if (s8(v_3) < 0) {
            f_095744();
            return;
        }
        a0 = 0x91EE4U;
    }
    f_092B00(a0);
    byte(0x74U) = 0U;
    lng(0x7AU, 0x9568EU);
    f_0956F0();
}

// P1 0x09568E..0x0956EF, routine
void CampaignActor::f_09568E() {
    const u8 d0 = f_092B1C();
    if (byte(0x74U) == 0U) {
        if ((d0 & 1U) == 0U) {
            if ((d0 & 2U) == 0U) {
                const auto v = byte(0x90U);
                if (s8(v) > 0) {
                    f_095736();
                    return;
                }
                if (s8(v) < 0) {
                    f_095744();
                    return;
                }
            } else {
                const auto v_2 = u32(byte(0x90U));
                if (u8(v_2) == 0U) {
                    f_09571A();
                    return;
                }
                if (s8(v_2) >= 0) {
                    f_095736();
                    return;
                }
            }
        } else {
            const auto v_3 = u32(byte(0x90U));
            if (u8(v_3) == 0U) {
                f_095728();
                return;
            }
            if (s8(v_3) < 0) {
                f_095744();
                return;
            }
        }
    }
    if ((d0 & 0x40U) != 0U) {
        f_095278();
        return;
    }
    if (byte(0x74U) == 0U) {
        f_0956F0();
        return;
    }
    const auto v_4 = byte(0x99U);
    byte(0x99U) &= 0xEFU;
    if ((v_4 & 0x10U) != 0U) {
        f_095610();
        return;
    }
    f_0956F0();
}

// P1 0x0956F0..0x095719, routine
void CampaignActor::f_0956F0() {
    if (f_094E4C() == 0U) return;
    const auto v = byte(0x99U);
    byte(0x99U) &= 0xEFU;
    if ((v & 0x10U) == 0U) {
        lng(0x7AU, 0x94F86U);
        return;
    }
    lng(0x7AU, 0x95610U);
}

// P1 0x09571A..0x095727, routine
void CampaignActor::f_09571A() {
    byte(0x90U) = 0xFFU;
    f_095752(0x91F14U);
}

// P1 0x095728..0x095735, routine
void CampaignActor::f_095728() {
    byte(0x90U) = 1U;
    f_095752(0x91F04U);
}

// P1 0x095736..0x095743, routine
void CampaignActor::f_095736() {
    byte(0x90U) = 0U;
    f_095752(0x91F24U);
}

// P1 0x095744..0x095751, routine
void CampaignActor::f_095744() {
    byte(0x90U) = 0U;
    f_095752(0x91F34U);
}

// P1 0x095752..0x09576D, routine
void CampaignActor::f_095752(u32 a0) {
    f_092B00(a0);
    byte(0x99U) = u8(byte(0x99U) & 0xEFU);
    byte(0x9AU) = u8(byte(0x9AU) & 0xEFU);
    lng(0x7AU, 0x9576EU);
    f_09577A();
}

// P1 0x09576E..0x095779, routine
void CampaignActor::f_09576E() {
    if ((f_092B1C() & 0x40U) != 0U) {
        f_095278();
        return;
    }
    f_09577A();
}

// P1 0x09577A..0x09583B, routine
void CampaignActor::f_09577A() {
    if (f_094E4C() == 0U) return;
    const auto v = byte(0x99U);
    byte(0x99U) &= 0xEFU;
    if ((v & 0x10U) == 0U) {
        lng(0x7AU, 0x94F86U);
        return;
    }
    const u8 d0 = f_092B1C();
    if ((d0 & 1U) != 0U) {
        const auto v_4 = u32(byte(0x90U));
        if (u8(v_4) == 0U) {
            lng(0x7AU, 0x95728U);
            return;
        }
        if (s8(v_4) >= 0) {
            lng(0x7AU, 0x9550AU);
            return;
        }
        lng(0x7AU, 0x95744U);
        return;
    }
    if ((d0 & 2U) == 0U) {
        const auto v_2 = byte(0x90U);
        if (s8(v_2) > 0) {
            lng(0x7AU, 0x95736U);
            return;
        }
        if (s8(v_2) >= 0) {
            lng(0x7AU, 0x9550AU);
            return;
        }
        lng(0x7AU, 0x95744U);
        return;
    }
    const auto v_3 = u32(byte(0x90U));
    if (u8(v_3) == 0U) {
        lng(0x7AU, 0x9571AU);
        return;
    }
    if (s8(v_3) < 0) {
        lng(0x7AU, 0x9550AU);
        return;
    }
    lng(0x7AU, 0x95736U);
}

// P1 0x0958B2..0x0958D9, routine
void CampaignActor::f_0958B2() {
    const u8 d0 = f_092B1C();
    if ((d0 & 0x40U) != 0U) {
        f_095278();
        return;
    }
    if ((d0 & 0x10U) != 0U) {
        f_0952B8();
        return;
    }
    if (f_094E4C() == 0U) return;
    lng(0x7AU, 0x9502AU);
}

// P1 0x0958DA..0x09593F, animation callback
void CampaignActor::f_0958DA(u32 a0) {
    const auto kept = lng(0x3CU);
    const auto kept_2 = lng(0x40U);
    const auto kept_3 = r32(a0);
    refresh();
    const auto d0 = u8(strike(kept_3).hit_class);
    lng(0x40U, kept_2);
    lng(0x3CU, kept);
    if (d0 == 0U) return;
    u8 d0_2{};
    if (d0 != 5U) {
        d0_2 = d0;
    } else {
        if (r16(kept_3 + 8U) == 2U) {
            sound(0x10FBU);
            return;
        }
        sound(0x10F9U);
        d0_2 = u8(0xF9U);
    }
    if (d0_2 != 4U) return;
    sound(0x1069U);
}

// P1 0x095940..0x095953, routine
u8 CampaignActor::f_095940() {
    const auto v = u8((divu(byte(0x93U), 3U) >> 16) - 1U);
    return u8(v + v);
}

// P1 0x095954..0x09595B, animation callback
void CampaignActor::f_095954() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0xC0U : u32(u8(0U - (0xC0U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x09595C..0x095967, animation callback
void CampaignActor::f_09595C() {
    const u8 d7 = f_095940();
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const u8 d7_2 = !bit(0x13U, 0U) ? u8(d7 - 0x40U) : u8(0U - (d7 - 0x40U - 0x40U) + 0x40U);
    w8(a0 + 0x6CU, d7_2);
    const auto got = polar(0xC0000U, d7_2);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x095968..0x09596F, animation callback
void CampaignActor::f_095968() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0xC8U : u32(u8(0U - (0xC8U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x095970..0x095977, animation callback
void CampaignActor::f_095970() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0xD0U : u32(u8(0U - (0xD0U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x095978..0x09597F, animation callback
void CampaignActor::f_095978() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0xD8U : u32(u8(0U - (0xD8U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x095980..0x095987, animation callback
void CampaignActor::f_095980() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0xE0U : u32(u8(0U - (0xE0U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x095988..0x09598F, animation callback
void CampaignActor::f_095988() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0xE8U : u32(u8(0U - (0xE8U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x095990..0x095997, animation callback
void CampaignActor::f_095990() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0xF0U : u32(u8(0U - (0xF0U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x095998..0x09599F, animation callback
void CampaignActor::f_095998() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0xF8U : u32(u8(0U - (0xF8U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x0959A0..0x0959A7, animation callback
void CampaignActor::f_0959A0() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0U : u32(u8(0U - (0U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x0959A8..0x0959AF, animation callback
void CampaignActor::f_0959A8() {
    const u8 d7 = f_095940();
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const u8 d7_2 = !bit(0x13U, 0U) ? d7 : u8(0U - (d7 - 0x40U) + 0x40U);
    w8(a0 + 0x6CU, d7_2);
    const auto got = polar(0xC0000U, d7_2);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x0959B0..0x0959B7, animation callback
void CampaignActor::f_0959B0() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 8U : u32(u8(0U - (8U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x0959B8..0x0959BF, animation callback
void CampaignActor::f_0959B8() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0x10U : u32(u8(0U - (0x10U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x0959C0..0x0959C7, animation callback
void CampaignActor::f_0959C0() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0x18U : u32(u8(0U - (0x18U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x0959C8..0x0959CF, animation callback
void CampaignActor::f_0959C8() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0x20U : u32(u8(0U - (0x20U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x0959D0..0x0959D7, animation callback
void CampaignActor::f_0959D0() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0x28U : u32(u8(0U - (0x28U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x0959D8..0x0959DF, animation callback
void CampaignActor::f_0959D8() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0x30U : u32(u8(0U - (0x30U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x0959E0..0x0959E7, animation callback
void CampaignActor::f_0959E0() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0x38U : u32(u8(0U - (0x38U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x0959E8..0x0959EF, animation callback
void CampaignActor::f_0959E8() {
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const auto d7 = u8(!bit(0x13U, 0U) ? 0x40U : u32(u8(0U - (0x40U - 0x40U) + 0x40U)));
    w8(a0 + 0x6CU, d7);
    const auto got = polar(0xC0000U, d7);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x0959F0..0x095A99, animation callback
void CampaignActor::f_0959F0() {
    const u8 d7 = f_095940();
    if (!f_0928E2(u8(word(0x6EU)), u8(3U))) return;
    const auto a0 = u32(spawn(0x48BAU, 0xEU, 0x1013ECU).a0);
    w8(a0 + 0x5BU, byte(0x5BU));
    byte(0x93U) = u8(byte(0x93U) + 1U);
    const u8 d7_2 = !bit(0x13U, 0U) ? u8(d7 + 0x40U) : u8(0U - (d7 + 0x40U - 0x40U) + 0x40U);
    w8(a0 + 0x6CU, d7_2);
    const auto got = polar(0xC0000U, d7_2);
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto d0_2 = u16(d0 >> 16);
    const auto v = u16(0U);
    const auto d1_2 = u16(d1 >> 16);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, zero ? d0_2 : u16(d0_2 + word(0x70U)), zero ? u16(d1_2 + 0x14U) : u16((s8(r8(a0 + 0x6CU)) < 0 ? u32(d1_2) : u32(d1_2 + (s16(d1_2) >> 1))) + word(0x72U) + 2U));
}

// P1 0x095B1A..0x095BAF, animation callback
void CampaignActor::f_095B1A(u32 a0) {
    const auto v = r16(a0);
    if ((v & 1U) == 0U) f_0928E2(u8(word(0x6EU)), u8(4U));
    f_00850A(word(0x6EU), u8(byte(0x8EU) == 0xFFU ? 0U : u32(byte(0x90U))), u8(4U));
    const auto v_2 = u16(v + v);
    const auto v_3 = u16(v_2 + v_2);
    u16 d0{};
    u16 d1{};
    if (byte(0x8EU) == 0xFFU) {
        byte(0x90U) = 0U;
        const auto v_4 = u32(s16(v_3));
        d0 = r16(v_4 + 0x95A9AU);
        d1 = r16(v_4 + 0x95A9CU);
    } else {
        const auto v_5 = u32(byte(0x90U));
        const u32 a0_2 = (u8(v_5) == 0U ? 0x95AFAU : (s8(v_5) < 0 ? 0x95ADAU : 0x95ABAU)) + s16(v_3);
        d0 = u16(r16(a0_2) + word(0x70U));
        d1 = u16(r16(a0_2 + 2U) + word(0x72U));
    }
    f_0084D2(d0, d1, word(0x6EU), byte(0x90U));
}

// P1 0x095BB0..0x095CB1, animation callback
void CampaignActor::f_095BB0() {
    const auto v = u32(r8(sword(0x6EU) + 0x10C346U));
    if (u8(v) == 1U) {
        f_095DB2();
        return;
    }
    if (u8(v) == 0U) {
        f_095E02();
        return;
    }
    if (u8(v) == 3U) {
        f_0928E2(u8(word(0x6EU)), u8(3U));
        const auto a0 = u32(spawn(0x4846U, 0xEU, 0x1013ECU).a0);
        byte(0x93U) = u8(byte(0x93U) + 1U);
        f_095D30(a0);
        const auto v_2 = u8(0U);
        const auto d0 = u8((divu(byte(0x93U), 3U) >> 16) - 1U);
        w8(a0 + 0x6CU, r8(a0 + 0x6CU) + d0);
        w8(a0 + 0x6CU, r8(a0 + 0x6CU) + (d0 + d0));
        return;
    }
    if (u8(v) != 4U) {
        if (u8(v) == 2U) {
            f_095E2E();
            return;
        }
        f_095CF2();
        return;
    }
    f_0928E2(u8(word(0x6EU)), u8(4U));
    f_00850A(word(0x6EU), byte(0x90U), u8(4U));
    const auto zero = byte(0x8EU) == 0xFFU;
    const auto v_3 = u32(s16(s8(byte(0x91U)) << 2));
    const auto v_4 = byte(0x90U);
    const auto v_5 = u16((s8((s8(v_4) < 0 ? 0xFFU : 0U) + (s8(v_4) <= 0 ? 0xFFU : 0U)) + 2U) << 2);
    const auto v_6 = u32(s16(((v_5 & 0xFF00U) | u8(v_5 + byte(0x91U))) << 2));
    f_0084D2(zero ? r16(v_3 + 0x95CE2U) : u16(r16(v_6 + 0x95CB2U) + word(0x70U)), zero ? r16(v_3 + 0x95CE4U) : u16(r16(v_6 + 0x95CB4U) + word(0x72U)), word(0x6EU), byte(0x90U));
}

// P1 0x095CF2..0x095D2F, animation callback
void CampaignActor::f_095CF2() {
    u32 a0_2{};
    if (byte(0x91U) != 2U) {
        const auto a0 = u32(spawn(0x48F4U, 0xEU, 0x1013ECU).a0);
        a0_2 = a0;
    } else {
        const auto a0_3 = u32(spawn(0x480AU, 0xEU, 0x1013ECU).a0);
        a0_2 = a0_3;
    }
    byte(0x93U) = u8(byte(0x93U) + 1U);
    f_095D30(a0_2);
}

// P1 0x095D30..0x095DB1, routine
void CampaignActor::f_095D30(u32 a0) {
    f_002F9C(a0);
    u16 d2{};
    u8 d7{};
    u16 d3{};
    if (byte(0x8EU) == 0xFFU) {
        const auto v = u32(s16(s8(byte(0x91U)) << 2));
        d2 = r16(v + 0x95CE2U);
        d7 = u8(0U);
        d3 = r16(v + 0x95CE4U);
    } else {
        const auto v_2 = byte(0x90U);
        const auto v_3 = u16(s8((s8(v_2) < 0 ? 0xFFU : 0U) + (s8(v_2) <= 0 ? 0xFFU : 0U)) + 2U);
        const auto v_4 = u16(v_3 << 2);
        const auto v_5 = u32(s16(((v_4 & 0xFF00U) | u8(v_4 + byte(0x91U))) << 2));
        d2 = u16(r16(v_5 + 0x95CB2U) + word(0x70U));
        d7 = u8((v_3 - 1U) << 6);
        d3 = u16(r16(v_5 + 0x95CB4U) + word(0x72U));
    }
    const auto zero = !bit(0x13U, 0U);
    w8(a0 + 0x6CU, zero ? d7 : 0U - (d7 - 0x80U));
    w16(a0 + 0x6EU, word(0x6EU));
    w8(a0 + 0x5BU, byte(0x5BU));
    sweep_child(a0, 0xFFU, zero ? d2 : u16(0U - d2), d3);
}

// P1 0x095DB2..0x095E01, animation callback
void CampaignActor::f_095DB2() {
    if (!f_0928E2(u8(word(0x6EU)), u8(1U))) return;
    u32 a0_2{};
    if (byte(0x91U) != 2U) {
        const auto a0 = u32(spawn(0x4D29CU, 0xEU, 0x1013ECU).a0);
        a0_2 = a0;
    } else {
        const auto a0_3 = u32(spawn(0x4D4E4U, 0xEU, 0x1013ECU).a0);
        a0_2 = a0_3;
    }
    f_095D30(a0_2);
}

// P1 0x095E02..0x095E2D, animation callback
void CampaignActor::f_095E02() {
    if (!f_0928E2(u8(word(0x6EU)), u8(0U))) return;
    const auto a0 = u32(spawn(0x4D8E4U, 0xEU, 0x1013ECU).a0);
    f_095D30(a0);
}

// P1 0x095E2E..0x095E59, animation callback
void CampaignActor::f_095E2E() {
    if (!f_0928E2(u8(word(0x6EU)), u8(2U))) return;
    const auto a0 = u32(spawn(0x4DE32U, 0xEU, 0x1013ECU).a0);
    f_095D30(a0);
}

// P1 0x095E5A..0x095F47, animation callback
void CampaignActor::f_095E5A() {
    const auto v = word(0x6EU);
    if ((r8(0x10F001U) & 4U) == 0U) {
        if (r8(s16(v) + 0x10C348U) == 0U) return;
        const u32 v_2 = s16(v) + 0x10C348U;
        w8(v_2, r8(v_2) - 1U);
    }
    if (r8(s16(v) + 0x10C34AU) != 1U) {
        if (byte(0x8EU) != 0xFFU) {
            const auto a0 = u32(spawn(0x88E2U, 0xEU, 0x1013ECU).a0);
            f_095F48(a0);
            return;
        }
        const auto a0_2 = u32(spawn(0x88F8U, 0xEU, 0x1013ECU).a0);
        f_095F48(a0_2);
        return;
    }
    u32 a0_4{};
    if (byte(0x91U) == 2U) {
        if (byte(0x8EU) != 0xFFU) {
            const auto a0_3 = u32(spawn(0x4D5EU, 0xEU, 0x1013ECU).a0);
            a0_4 = a0_3;
        } else {
            const auto a0_5 = u32(spawn(0x4D28U, 0xEU, 0x1013ECU).a0);
            a0_4 = a0_5;
        }
    } else {
        u32 a0_7{};
        if (byte(0x8EU) != 0xFFU) {
            const auto a0_6 = u32(spawn(0x4DCAU, 0xEU, 0x1013ECU).a0);
            a0_7 = a0_6;
        } else {
            const auto a0_8 = u32(spawn(0x4D94U, 0xEU, 0x1013ECU).a0);
            a0_7 = a0_8;
        }
        a0_4 = a0_7;
    }
    f_095F48(a0_4);
}

// P1 0x095F48..0x095F87, routine
void CampaignActor::f_095F48(u32 a0) {
    w16(a0 + 0x6CU, word(0x6EU));
    w8(a0 + 0x5BU, byte(0x5BU));
    f_002F9C(a0);
    const auto zero = byte(0x8EU) == 0xFFU;
    sweep_child(a0, 0xFFU, u16(zero ? 0U : u32(word(0x70U))), u16(zero ? 0x10U : u32(u16(word(0x72U) + 4U))));
}

// P1 0x095F88..0x095FCD, routine
bool CampaignActor::f_095F88() {
    if (byte(0x91U) != 3U) return false;
    if ((u8(rng()) & 7U) != 0U) return false;
    if ((r8(0x10F001U) & 4U) != 0U) return true;
    if (r8(sword(0x6EU) + 0x10C348U) == 0U) return false;
    return true;
}

// P1 0x095FCE..0x096011, animation callback
void CampaignActor::f_095FCE() {
    const auto v = word(0x6EU);
    if ((r8(0x10F001U) & 4U) == 0U) {
        if (r8(s16(v) + 0x10C348U) == 0U) return;
        const u32 v_2 = s16(v) + 0x10C348U;
        w8(v_2, r8(v_2) - 1U);
    }
    const auto a0 = u32(spawn(0x4CDAU, 0xEU, 0x1013ECU).a0);
    w16(a0 + 0x6EU, word(0x6CU));
    f_095F48(a0);
}

// P1 0x096012..0x096025, state
void CampaignActor::f_096012() {
    anim(0x2F1F7AU, 0x100U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    f_003076(u16(0U), u16(0U));
    palette(0x38DU, 0U);
    set(0x96068U);
    f_096068();
}

// P1 0x096068..0x0960F9, state
void CampaignActor::f_096068() {
    const auto a0 = lng(0xCU);
    const auto carry = f_0022D4(a0);
    if (carry && (r8(a0 + 0x14U) & 0x80U) == 0U) {
        word(0x28U, !bit(0x13U, 0U) ? 0xFFFCU : 0U - 0xFFFCU);
        const auto v = u32(r8(a0 + 0x5FU));
        if (u8(v) != 2U) {
            if (u8(v) == 1U) {
                anim(0x2F2112U, 0x100U);
                set(0x96128U);
                f_096128();
                return;
            }
            word(0x1EU, r16(a0 + 0x1EU));
            advance();
            tick();
            const auto a6 = lng(0xCU);
            const auto self = std::exchange(a, a6);
            tick();
            a = self;
            const auto self_2 = std::exchange(a, a6);
            f_F960CA(r32(a6 + 0x7AU));
            a = self_2;
            return;
        }
    }
    byte(0x14U) |= 8U;
    anim(0x2F20CAU, 0x100U);
    f_00305A();
    lng(0x34U, 0U);
    set(0x960FAU);
    f_0960FA();
}

// P1 0x0960FA..0x096111, state
void CampaignActor::f_0960FA() {
    advance();
    if (!tick()) return;
    leave();
}

// P1 0x096128..0x09614F, state
void CampaignActor::f_096128() {
    const u32 a0 = f_002FAA();
    word(0x1EU, r16(a0 + 0x1EU) - 1U);
    advance();
    if (!tick()) return;
    leave();
}

// P1 0x096150..0x09618B, routine
void CampaignActor::f_096150() {
    if (word(0x6CU) != 3U) return;
    const auto a0 = u32(spawn(0x9618CU, 0x2CU).a0);
    place(a0, u16(!bit(0x13U, 0U) ? 8U : u32(u16(0U - 8U))), 0x20U);
    f_002F9C(a0);
}

// P1 0x09618C..0x0961E1, state
void CampaignActor::f_09618C() {
    byte(0x13U) |= 0x20U;
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    anim(0x2F21C8U, 0U);
    palette(5U, 0U);
    const auto a0 = lng(0xCU);
    const auto d0 = r32(a0 + 0x30U);
    lng(0x30U, d0 + (s32(d0) >= 0 ? 0x10000U : 0xFFFF0000U));
    lng(0x34U, r32(a0 + 0x34U));
    set(0x961E2U);
    f_0961E2();
}

// P1 0x0961E2..0x096277, state
void CampaignActor::f_0961E2() {
    lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 4));
    const auto d0 = lng(0x30U);
    const u32 d0_2 = d0 + d0;
    lng(0x34U, lng(0x34U) + (s32((s32(d0_2) >= 0 ? d0_2 : 0U - d0_2) - 0x60000U - lng(0x34U)) >> 4));
    u16 d0_3{};
    if (!bit(0x13U, 6U)) {
        d0_3 = u16(0x80U);
    } else {
        lng(0x34U, 0U);
        d0_3 = u16(0x400U);
    }
    word(0x26U, word(0x26U) + (s16(d0_3 - word(0x26U)) >> 3));
    collide_surface();
    if (tick()) {
        const auto v = u16(word(0x7EU) + 1U);
        word(0x7EU, v);
        if (v >= 0xFU) byte(0x14U) |= 8U;
        if (v >= 0x1EU) {
            leave();
            return;
        }
    }
    if (s16(word(0x40U) - 0x100U) >= 0) return;
    leave();
}

// P1 0x0963C0..0x0963FD, state
void CampaignActor::f_0963C0() {
    palette(0xB0U, 0U);
    anim(0x96278U, 0x100U);
    byte(0x5EU) = 0U;
    f_003076(u16(0U), u16(0U));
    sound(0x1085U);
    set(0x963FEU);
    f_0963FE();
}

// P1 0x0963FE..0x096425, state
void CampaignActor::f_0963FE() {
    const auto a0 = lng(0xCU);
    word(0x1EU, r16(a0 + 0x1EU));
    w8(a0 + 0x5EU, byte(0x5EU));
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x096464..0x096487, state
void CampaignActor::f_096464() {
    anim(0x96426U, 0x100U);
    palette(0x2DU, 0U);
    set(0x96488U);
    f_096488();
}

// P1 0x096488..0x0964AD, state
void CampaignActor::f_096488() {
    word(0x1EU, r16(lng(0xCU) + 0x1EU) - 1U);
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x0964BE..0x096513, state
void CampaignActor::f_0964BE() {
    const auto v = word(0x6CU);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0x964AEU), 0x100U);
    const auto v_3 = word(0x6CU);
    palette(r16(s16(v_3 + v_3) + 0x90E54U), 0U);
    word(0x34U, 4U);
    word(0x30U, !bit(0x13U, 0U) ? 4U : 0U - 4U);
    byte(0x7EU) = 1U;
    set(0x96514U);
    f_096514();
}

// P1 0x096514..0x09656F, state
void CampaignActor::f_096514() {
    lng(0x30U, lng(0x30U) - (s32(lng(0x30U)) >> 4));
    lng(0x34U, lng(0x34U) + (s32(0xFFF00000U - lng(0x34U)) >> 4));
    const auto kept = lng(0x34U);
    collide_surface();
    u32 d0{};
    if (!bit(0x13U, 6U)) {
        d0 = kept;
    } else {
        const auto v = u32(byte(0x7EU));
        byte(0x7EU) = u8(v - 1U);
        if (u8(v) < 1U) {
            leave();
            return;
        }
        d0 = 0U - kept;
    }
    lng(0x34U, d0);
    tick();
    if (s16(word(0x40U) - 0x100U) >= 0) return;
    leave();
}

// P1 0x096658..0x0966B5, state
void CampaignActor::f_096658() {
    word(0x64U, 0xFFFEU);
    word(0x1EU, 0xFFFEU);
    if (r16(lng(0xCU) + 0x6EU) != 0U) {
        palette(0x2A2U, 0U);
        anim(0x965E4U, 0x100U);
        set(0x966B6U);
        f_0966B6();
        return;
    }
    palette(0x2A3U, 0U);
    anim(0x96570U, 0x100U);
    set(0x966B6U);
    f_0966B6();
}

// P1 0x0966B6..0x0966CB, state
void CampaignActor::f_0966B6() {
    if ((r8(lng(0xCU) + 0x13U) & 0x40U) == 0U) return;
    set(0x966CCU);
    f_0966CC();
}

// P1 0x0966CC..0x0966F3, state
void CampaignActor::f_0966CC() {
    front_layer();
    const auto a0 = lng(0xCU);
    word(0x3CU, r16(a0 + 0x3CU));
    word(0x40U, r16(a0 + 0x40U));
    if (!tick()) return;
    leave();
}

// P1 0x0966F4..0x09679F, routine
auto CampaignActor::f_0966F4(u16 d0, u16 d2, u8 d4, u32 a0, u32 a1) -> R0966F4 {
    const auto v = u16(s16(d0 << 4) >> 4);
    const auto a2 = r32(a0 + 0x3CU);
    r.cycles += 64U + (a2 == 0xFFFFFFFFU ? 2U + 16U : 24U + 4U + 40U);      // as update_stage_layer_column_heights_in_work_ram
    if (a2 == 0xFFFFFFFFU) return {v, d4, a1};
    const auto a1_2 = r32(a0 + 0x2CU);
    u8 d4_2 = d4;
    u16 d0_2 = v;
    u32 a2_2 = a2;
    auto d6 = u16(d2 - 1U);
    u32 a2_5{};
    while (ok) {
        const auto v_2 = u16(d4_2 & 0x1FU);
        const u32 a3 = a0 + 0x40U + s16(v_2 + v_2);
        r.cycles += 50U + 18U;
        if (d0_2 < r16(a1_2 + 8U)) {
            r.cycles += a2_2 != 0U ? 20U : 22U + 22U;
            if (a2_2 != 0U) {
                u32 a2_3 = a2_2;
                u32 a2_4{};
                while (ok) {
                    const auto v_3 = u32(r16(a2_3));
                    r.cycles += u16(v_3) == 0U ? 18U : 20U + 14U;
                    if (u16(v_3) == 0U || d0_2 >= u16(v_3)) {
                        a2_4 = a2_3;
                        break;
                    }
                    r.cycles += 2U + 18U;
                    a2_3 = a2_3 - 4U;
                }
                while (ok) {
                    r.cycles += 22U;
                    if (d0_2 < r16(a2_4 + 4U)) break;
                    r.cycles += 2U + 18U;
                    a2_4 = a2_4 + 4U;
                }
                const auto v_4 = u32(r8(a2_4 + 3U));
                r.cycles += u8(v_4) >= 0x20U ? 32U + 42U : 30U + 68U;
                if (u8(v_4) < 0x20U) {
                    w8(a3 + 1U, v_4);
                    w8(a3, (0U - r8(a2_4 + 2U) + 1U + r16(a0 + 0x32U)) << 3);
                    a2_5 = a2_4;
                } else {
                    w16(a3, 0x21U);
                    a2_5 = a2_4;
                }
            } else {
                w16(a3, 0x21U);
                a2_5 = a2_2;
            }
        } else {
            r.cycles += 2U + 26U + 10U + ((r8(a0 + 0x80U) & 8U) != 0U ? 2U + 16U : 0U);
            if ((r8(a0 + 0x80U) & 8U) != 0U) w16(a3, r16(a3) & 0xFF00U);
            a2_5 = a2_2;
        }
        if (u16(d6 - 1U) == 0xFFFFU) break;
        d4_2 = u8(d4_2 + 1U);
        d0_2 = u16(d0_2 + 1U);
        a2_2 = a2_5;
        d6 = u16(d6 - 1U);
    }
    w32(a0 + 0x3CU, a2_5);
    return {u16(d0_2 + 1U - d2), u8(d4_2 + 1U - d2), a1_2};
}

// P1 0x096842..0x096849, routine
void CampaignActor::f_096842(u32 a0) {
    w8(a0 + 0x80U, r8(a0 + 0x80U) | 1U);
}

// P1 0x096A74..0x096AA9, routine
void CampaignActor::f_096A74(u16 d0, u16 d1, u32 a0, u32 a1, u32 a2) {
    w32(a0 + 0x2CU, a1);
    const auto v = u16(s16(d1 << 4) >> 4);
    if (a2 != 0xFFFFFFFFU) {
        w8(a0 + 0x81U, 0U);
    } else {
        w8(a0 + 0x81U, r8(a0 + 0x32U) - v);
    }
    w16(a0 + 0x30U, s16(d0 << 4) >> 4);
    w16(a0 + 0x32U, v);
    w32(a0 + 0x3CU, a2);
}

// P1 0x096AAA..0x096AD1, routine
void CampaignActor::f_096AAA(u16 d0, u16 d1, u32 a0) {
    const auto v = r16(a0 + 0x32U);
    w16(a0 + 0x30U, s16((d0 + r16(a0 + 0x30U)) << 4) >> 4);
    w16(a0 + 0x32U, s16((d1 + v) << 4) >> 4);
    w16(a0 + 0x34U, r16(a0 + 0x38U));
    w16(a0 + 0x36U, r16(a0 + 0x3AU));
    const auto a1 = r32(a0 + 0x2CU);
    if (a1 == 0U) return;
    const auto v_2 = u16(0U);
    const auto d0_2 = u16(s16(((0xFFC0U << 16) - r32(a0 + 0x14U)) >> 16) >> 4);
    const auto v_3 = u32(r16(a0 + 0x34U));
    w16(a0 + 0x38U, v_3);
    w16(a0 + 0x34U, d0_2);
    u32 a1_2{};
    if (u16(v_3) == d0_2) {
        a1_2 = a1;
    } else {
        const auto v_4 = u16(s16((v_3 - d0_2) << 4) >> 4);
        const auto flag = s16(v_4) >= 0;
        const auto v_5 = u16(0U - v_4);
        const u16 d0_3 = flag ? d0_2 : u16(d0_2 - v_5 + 0x20U);
        const u16 d7 = flag ? v_4 : v_5;
        const auto v_6 = u16(0U);
        const auto v_7 = u16((s16(((0x80U << 16) - r32(a0 + 0x18U)) >> 16) >> 4) + 0x1FU);
        const auto v_8 = r16(a0 + 0x32U);
        const auto got = f_0966F4(u16(d0_3 - r16(a0 + 0x30U)), d7, u8(d0_3), a0, a1);
        const u16 d0_4 = got.d0;
        const u8 d4 = got.d4;
        const u32 a1_3 = got.a1;
        if ((r8(a0 + 0x80U) & 2U) == 0U) {
            a1_2 = a1_3;
        } else {
            f_096C62(d0_4, u16(0U - (v_7 - v_8)), d7, u16(0x20U), d4, u8(v_7), a0, a1_3);
            a1_2 = a1_3;
        }
    }
    if ((r8(a0 + 0x80U) & 4U) == 0U) return;
    const auto v_9 = u16(0U);
    const auto d1_2 = u16(s16(((0x80U << 16) - r32(a0 + 0x18U)) >> 16) >> 4);
    const auto v_10 = u32(r16(a0 + 0x36U));
    w16(a0 + 0x3AU, v_10);
    w16(a0 + 0x36U, d1_2);
    if (u16(v_10) == d1_2) return;
    const auto v_11 = u16(s16((v_10 - d1_2) << 4) >> 4);
    const auto flag_2 = s16(v_11) >= 0;
    const u16 d1_3 = flag_2 ? u16(d1_2 + v_11) : u16(d1_2 + 0x1FU);
    const auto v_12 = u16(0U);
    const auto d0_5 = u16(s16(((0xFFC0U << 16) - r32(a0 + 0x14U)) >> 16) >> 4);
    f_096C62(u16(d0_5 - r16(a0 + 0x30U)), u16(0U - (d1_3 - r16(a0 + 0x32U))), u16(0x20U), flag_2 ? v_11 : u16(0U - v_11), u8(d0_5), u8(d1_3), a0, a1_2);
}

// P1 0x096B3E..0x096B4F, routine
void CampaignActor::f_096B3E(u32 a0) {
    u32 a1 = a0 + 0x86U;
    auto d7 = u16(0x400U);
    while (ok) {
        w32(a1, 0U);
        if (d7 == 1U) break;
        a1 = a1 + 4U;
        d7 = u16(d7 - 1U);
    }
}

// P1 0x096B50..0x096B85, routine
void CampaignActor::f_096B50(u32 a0) {
    const auto v = r16(a0 + 0x2AU);
    if (s16(v) < 0) return;
    if (r.picture != nullptr) r.picture->clear_tiles(GamePicture::plane_at(a0), v);
    u32 d7 = ((v + 1U) << 6) << 16;
    auto d6 = u16(0x3FFU);
    while (ok) {
        w32(0x3C0000U, d7);
        w32(0x3C0000U, d7 + 0x10000U);
        if (u16(d6 - 1U) == 0xFFFFU) break;
        d7 = d7 + 0x20000U;
        d6 = u16(d6 - 1U);
    }
}

// P1 0x098996..0x0989BB, routine
void CampaignActor::f_098996() {
    u32 a0 = 0x10C3B6U;
    while (ok) {
        w32(a0 + 0x26U, 0U);
        w16(a0 + 0x2AU, 0U);
        f_002E7C(a0);
        if (a0 + 0x2CU >= 0x10C516U) break;
        a0 = a0 + 0x2CU;
    }
}

// P1 0x0989BC..0x0989E1, routine
void CampaignActor::f_0989BC() {
    u32 a0 = 0x10C3B6U;
    while (ok) {
        const auto v = u32(r16(a0 + 0x2AU));
        if (u16(v) != 0U) w16(a0 + 0x2AU, v - 1U);
        refresh_node(a0);
        if (a0 + 0x2CU >= 0x10C516U) break;
        a0 = a0 + 0x2CU;
    }
}

// P1 0x098C14..0x098C23, routine
void CampaignActor::f_098C14() {
    w8(0x10C521U, 0xFFU);
    f_078168();
}

// P1 0x098C24..0x098C39, routine
void CampaignActor::f_098C24() {
    w8(0x10C521U, 0U);
    w8(0x101278U, 0U);
    w8(0x101320U, 0U);
}

// P1 0x098C3A..0x098C49, routine
bool CampaignActor::f_098C3A() {
    return r8(0x10C521U) == 0U ? false : true;
}

// P1 0x09966A..0x099703, state
void CampaignActor::f_09966A() {
    const u8 d0 = f_000B64(u8(3U), sword(0x6CU) + 0x10FDB6U);
    if (d0 == 0U) {
        f_099032();
        return;
    }
    if (d0 == 1U) {
        f_099128();
        return;
    }
    if (d0 == 2U) {
        f_0994E0();
        return;
    }
    f_098F84();
    const u16 d0_2 = f_0CBC5A(word(0x6CU) != 0U ? 0x10E878U : 0x10E86EU).d0;
    if (s16(d0_2) < 0) {
        byte(0x86U) = 3U;
        word(0x7EU, 0x1EU);
        set(0x99746U);
        f_099746(d0_2);
        return;
    }
    byte(0x5EU) = 0U;
    const auto got = spawn(0xCC218U, 0U);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        f_099716();
        return;
    }
    const auto v = u32(word(0x6CU));
    w16(a0 + 0x6CU, v);
    w16(a0 + 0x6EU, word(0x72U) + 0x40U);
    w32(a0 + 0x70U, u16(v) != 0U ? 0x10E87CU : 0x10E872U);
    set(0x99704U);
    f_099704();
}

// P1 0x099704..0x099715, state
void CampaignActor::f_099704() {
    if (byte(0x5EU) == 0U) {
        byte(0x8BU) = 0U;
        return;
    }
    f_098F84();
    free_children();
    f_099716();
}

// P1 0x099716..0x099745, routine
void CampaignActor::f_099716() {
    const u16 d0 = f_0CBD98(word(0x6CU) != 0U ? 0x10E878U : 0x10E86EU);
    byte(0x86U) = 3U;
    word(0x7EU, 0x1EU);
    set(0x99746U);
    f_099746(d0);
}

// P1 0x099746..0x0997AF, state
void CampaignActor::f_099746(u16 d0) {
    const auto v = u32(byte(0x7EU));
    if (u8(v) == 0U) {
        if (u8((r8(0x10FDB6U) == 1U ? 0xFFU : 0U) | (r8(0x10FDB7U) == 1U ? 0xFFU : 0U)) != 0U) {
            f_099032();
            return;
        }
    } else {
        word(0x7EU, ((d0 & 0xFF00U) | u8(v)) - 1U);
    }
    const auto v_2 = u32(r8(0x10C51FU));
    byte(0x84U) = u8(v_2);
    if (u8(v_2) != 0U) {
        const auto v_3 = word(0x72U);
        f_078E92(word(0x6CU) != 0U ? u16(v_3 + 0x80U) : u16(v_3 + 0x20U), u16(0U), 0x98E92U, 0x798FEU);
    }
    byte(0x84U) = r8(0x10C51FU);
    byte(0x8BU) = 0U;
}

// P1 0x0997B0..0x0997FF, routine
void CampaignActor::f_0997B0() {
    byte(0x8BU) = 0xFFU;
    const auto v = u32(r8(0x10C51FU));
    byte(0x84U) = u8(v);
    if (u8(v) == 0U) return;
    const u16 d0 = f_098F58();
    if (d0 == 0U) return;
    if (s16(d0) < 0) {
        f_098FAA();
        return;
    }
    const auto v_2 = word(0x72U);
    f_078E92(word(0x6CU) != 0U ? u16(v_2 + 0x80U) : u16(v_2 + 0x20U), u16(0U), 0x98E6EU, 0x798FEU);
}

// P1 0x099800..0x099973, routine
void CampaignActor::f_099800() {
    const auto got = f_0D4378(u8(word(0x6CU)), u16(0U));
    const u16 d6 = got.d6;
    const u16 d7 = got.d7;
    const auto carry = got.carry;
    if (carry) {
        u16 d7_2{};
        if (d6 != 0U) {
            if (d7 < d6) {
                d7_2 = u16(divu(d7 * 0x3000U, d6));
            } else {
                d7_2 = u16(0x3000U);
            }
        } else {
            d7_2 = u16(0U);
        }
        const auto v = u32(word(0x7CU));
        word(0x7CU, d7_2);
        if (d7_2 != u16(v)) {
            if (s16(d7_2 - v) >= 0) {
                byte(0x87U) &= 0xF7U;
            } else {
                byte(0x87U) |= 8U;
            }
        }
        if (bit(0x87U, 3U)) {
            const auto v_2 = u32(word(0x7CU));
            const auto d1 = u32(word(0x7AU));
            const auto v_3 = u16(v_2 - d1);
            if (u16(v_2) != u16(d1)) {
                const auto v_4 = u16(s16(v_3) >> 1);
                word(0x7AU, word(0x7AU) + (v_3 + v_4 + ((v_3 & 1U) != 0U ? 1U : 0U) + (s16(v_4) >> 1) + ((v_4 & 1U) != 0U ? 1U : 0U)));
            }
        } else {
            const auto v_5 = u32(word(0x7CU));
            const auto v_6 = u32(word(0x7AU));
            const auto v_7 = u16(v_5 - v_6);
            if (u16(v_5) != u16(v_6)) {
                word(0x7AU, word(0x7AU) + (s16(v_7) <= 0x200 ? (s16(v_7) >= -0x200 ? v_7 : 0xFE00U) : 0x200U));
            } else if (word(0x7CU) >= 0x1800U) return;
        }
    } else {
        if (word(0x7AU) == 0U) return;
        word(0x7AU, 0U);
        word(0x7CU, 0U);
    }
    const u32 d0 = ((word(0x74U) + 1U) << 16) | 0x6B00U;
    const auto v_8 = u32(word(0x7CU));
    const auto v_9 = word(0x7AU);
    const u32 d0_2 = ((u16(v_8) == 0U || u16(v_8) >= 0x1800U ? d0 : ((r16(0x10000EU) & 7U) != 0U ? d0 : (d0 & 0xFFFF0000U) | 0x7B00U)) & 0xFFFFFF00U) | 0xA5U;
    w32(0x3C0000U, d0_2);
    auto d1_2 = u16(s16(v_9) >= 0 ? u32(v_9) : 0U);
    u32 d0_3 = ((d0_2 + 0x200000U) & 0xFFFFFF00U) | 0xAEU;
    auto d2 = u16(6U);
    u32 d0_6{};
    while (ok) {
        if (s16(d1_2 - 0x800U) < 0) {
            const u32 d0_4 = (d0_3 & 0xFFFFFF00U) | u8(d0_3 + (s16(d1_2 - 0x800U) >> 8));
            w32(0x3C0000U, d0_4);
            const u32 d0_5 = d0_4 + 0x200000U;
            if (d2 == 1U) {
                d0_6 = d0_5;
                break;
            }
            u32 d0_7 = (d0_5 & 0xFFFFFF00U) | 0xA6U;
            auto d2_2 = u16(d2 - 1U);
            while (ok) {
                w32(0x3C0000U, d0_7);
                if (d2_2 == 1U) {
                    d0_6 = d0_7 + 0x200000U;
                    break;
                }
                d0_7 = d0_7 + 0x200000U;
                d2_2 = u16(d2_2 - 1U);
            }
            break;
        }
        w32(0x3C0000U, d0_3);
        if (d2 == 1U) {
            d0_6 = d0_3 + 0x200000U;
            break;
        }
        d1_2 = u16(d1_2 - 0x800U);
        d0_3 = d0_3 + 0x200000U;
        d2 = u16(d2 - 1U);
    }
    w32(0x3C0000U, (d0_6 & 0xFFFFFF00U) | 0xAFU);
}

// P1 0x099974..0x0999F9, routine
void CampaignActor::f_099974() {
    const auto v = u32(r16(word(0x6CU) == 0U ? 0x105BDAU : 0x105BDEU));
    const auto d7 = u16(u16(v) < 0xEU ? u32(u16(v)) : 0xEU);
    if (u8(d7) == byte(0x89U)) return;
    byte(0x89U) = u8(d7);
    const auto flag = word(0x6CU) != 0U;
    const u32 d1 = (flag ? 0xFFE0U : 0x20U) << 16;
    u16 d7_2 = d7;
    u32 d0 = ((flag ? 0x749CU : 0x707CU) << 16) | 0x310U;
    while (ok) {
        if (d7_2 == 0U) break;
        w32(0x3C0000U, d0);
        d7_2 = u16(d7_2 - 1U);
        d0 = d0 + d1;
    }
    auto d6 = u16(0xEU - d7);
    u32 d0_2 = (d0 & 0xFFFF0000U) | 0x320U;
    while (ok) {
        if (d6 == 0U) break;
        w32(0x3C0000U, d0_2);
        d6 = u16(d6 - 1U);
        d0_2 = d0_2 + d1;
    }
}

// P1 0x099B3A..0x099BBB, state
void CampaignActor::f_099B3A() {
    if (r16(lng(0xCU) + 0x6CU) != 0U) {
        word(0x3CU, 0xC0U);
    } else {
        word(0x3CU, 0x30U);
    }
    word(0x40U, 0x1D0U);
    if (r8(0x10C312U) != 0U) return;
    palette(0x7AU, 1U);
    palette(0x7CU, 1U);
    palette(0x7EU, 1U);
    palette(0x80U, 1U);
    anim(0x999FAU, 0x100U);
    word(0x1EU, 0xFFFFU);
    set(0x99BBCU);
    f_099BBC();
}

// P1 0x099BBC..0x099D0D, state
void CampaignActor::f_099BBC() {
    const auto a0 = lng(0xCU);
    const u16 v = peek16(a0 + 0x72U);
    const auto v_2 = u32(peek16(a0 + 0x6CU));
    if (r8(a0 + 0x85U) == 0U && r8(0x10C51AU) < 0xAU) {
        f_078BF2(u16(v_2) != 0U ? u16(v + 0x1C0U) : u16(v + 0x20U), u16(0x431U), u8(0U), u16(1U), 0x10C51AU, 0x798FEU);
    }
    front_layer();
    const auto a0_2 = lng(0xCU);
    if (r8(a0_2 + 0x85U) != 0U) {
        leave();
        return;
    }
    if (r8(0x10C51FU) == 0U) return;
    byte(0x6EU) = r8(a0_2 + 0x81U);
    set_palette_slot(byte(0x17U), u16(byte(0x6EU) != 0U ? ((r8(0x10C51EU) & 1U) != 0U ? 0x81U : 0x7AU) : 0x79U));
    set_palette_slot(byte(0x18U), u16(byte(0x6EU) != 1U ? ((r8(0x10C51EU) & 2U) != 0U ? 0x82U : 0x7CU) : 0x7BU));
    set_palette_slot(byte(0x19U), u16(byte(0x6EU) != 2U ? ((r8(0x10C51EU) & 4U) != 0U ? 0x83U : 0x7EU) : 0x7DU));
    set_palette_slot(byte(0x1AU), u16(byte(0x6EU) != 3U ? ((r8(0x10C51EU) & 8U) != 0U ? 0x84U : 0x80U) : 0x7FU));
    tick();
    word(0x6CU, word(0x6CU) + 0x2AU);
    if (word(0x6CU) < 0x600U) return;
    word(0x6CU, word(0x6CU) - 0x600U);
}

// P1 0x099FDC..0x09A01B, routine
void CampaignActor::f_099FDC() {
    const auto kept = lng(0x28U);
    const auto kept_2 = lng(0x2CU);
    const auto kept_3 = lng(0x38U);
    const auto d7 = u16(slide_surface());
    if (!bit(0x13U, 6U) || d7 == 0x4000U) return;
    lng(0x38U, kept_3);
    lng(0x2CU, kept_2);
    lng(0x28U, kept);
    byte(0x14U) |= 1U;
    refresh();
}

// P1 0x09A310..0x09A321, state
void CampaignActor::f_09A310() {
    if (f_0022C2().carry) return;
    leave();
}

// P1 0x09A322..0x09A34B, routine
u32 CampaignActor::f_09A322() {
    refresh();
    const auto a0 = u32(spawn(0x9A310U, 0xEU).a0);
    const auto d0 = lng(0x3CU);
    const auto d1 = lng(0x40U);
    w32(a0 + 0x7AU, d0);
    w32(a0 + 0x7EU, d1);
    w32(a0 + 0x72U, d0);
    w32(a0 + 0x76U, d1);
    return a0;
}

// P1 0x09ABAE..0x09ABCB, routine
void CampaignActor::f_09ABAE(u16 d0, u32 a0) {
    w16(a0 + 0x8EU, d0);
    w8(a0 + 0x90U, 0U);
    w8(a0 + 0x91U, 0U);
    w8(a0 + 0x92U, 0U);
    w16(a0 + 0x88U, 0U);
}

// P1 0x09ACBE..0x09ACC3, routine
void CampaignActor::f_09ACBE(u8 d0) {
    w8(0x10E75CU, d0);
}

// P1 0x09AD46..0x09AD87, routine
void CampaignActor::f_09AD46(u8 d0, u32 a0) {
    if (a0 == 0x10C538U) {
        w8(0x10E758U, d0);
        return;
    }
    if (a0 == 0x10D5BEU) {
        w8(0x10E759U, d0);
        return;
    }
    if (a0 == 0x10E644U) {
        w8(0x10E75AU, d0);
        return;
    }
    if (a0 != 0x10E6CAU) return;
    w8(0x10E75BU, d0);
}

// P1 0x09B132..0x09B13B, routine
void CampaignActor::f_09B132() {
    w32(0x10E7D2U, 0x80000U);
}

// P1 0x09B13C..0x09B145, routine
void CampaignActor::f_09B13C() {
    w32(0x10E7D2U, 0x40000U);
}

// P1 0x09B664..0x09B751, routine
void CampaignActor::f_09B664(u32 a1) {
    u32 a0{};
    u16 v{};
    u16 v_2{};
    u16 d5{};
    u16 d0{};
    u32 a1_2{};
    u16 d1{};
    u16 d5_2{};
    u16 d4{};
    u16 d1_2{};
    u16 d5_3{};
    u16 d1_3{};
    u32 a2{};
    u16 d5_4{};
    u32 a3{};
    u8 v_3{};
    u32 v_4{};
    a0 = lng(0x38U);
    if (a0 != 0x10C538U && a0 != 0x10D5BEU) return;
    v = r16(a0 + 0x14U);
    v_2 = r16(a0 + 0x18U);
    d5 = u16(r8(a1 + 3U));
    d0 = u16((sword(0x28U) >> 3) + s8(r8(a1)));
    a1_2 = a1 + 0xAU;
    d1 = u16(0U - ((sword(0x2CU) >> 3) + s8(r8(a1 + 1U)) + d5));
    d5_2 = d5;
    d4 = u16(r8(a1 + 2U));
    while (ok) {
        if (u16(d0 - (s16(0xFFC0U - v) >> 3)) >= 0x40U) {
            d1_2 = d1;
            d5_3 = d5_2;
        } else {
            d1_3 = d1;
            a2 = a1_2;
            d5_4 = d5_2;
            while (ok) {
                if (u16(d1_3 - (0U - ((s16(0x80U - v_2) >> 3) + 0x3FU))) < 0x40U) {
                    a3 = a0 + 0x86U + s16(((d0 & 0x3FU) << 6) + (d1_3 & 0x3FU));
                    v_3 = r8(a3);
                    if ((v_3 & 0xFU) != 0U) {
                        if ((shr(r32(a1 + 6U), v_3 & 0xFU) & 1U) == 0U) goto at_09B734;
                    }
                    v_4 = u32(r8(a2));
                    if (u8(v_4) >= 0x10U) {
                        fail("trap");
                        return;
                    }
                    w8(a3, (r8(a1 + 4U) == 0U ? v_4 : v_4 | 0x10U) + (r8(a3) & 0xE0U));
                }
            at_09B734:
                if (d5_4 == 1U) break;
                d1_3 = u16(d1_3 + 1U);
                a2 = a2 + r8(a1 + 2U);
                d5_4 = u16(d5_4 - 1U);
            }
            d1_2 = d1;
            d5_3 = d5_2;
        }
        if (d4 == 1U) break;
        d0 = u16(d0 + 1U);
        a1_2 = a1_2 + 1U;
        d1 = d1_2;
        d5_2 = d5_3;
        d4 = u16(d4 - 1U);
    }
}

// P1 0x09F192..0x09F1A3, routine
u32 CampaignActor::f_09F192(u8 d0) {
    if (d0 != 0U) return 0x10E7DCU;
    return 0x10E7D6U;
}

// P1 0x09F1A4..0x09F1B5, routine
void CampaignActor::f_09F1A4(u8 d0, u32 a0) {
    if (d0 != 0U) {
        w32(0x10E7E6U, a0);
        return;
    }
    w32(0x10E7E2U, a0);
}

// P1 0x09F1B6..0x09F1BB, routine
void CampaignActor::f_09F1B6(u8 d0) {
    f_09F1A4(d0, 0U);
}

// P1 0x09F1BC..0x09F1E7, routine
bool CampaignActor::f_09F1BC(u16 d0) {
    r.cycles += (d0 != 0U ? 14U + 12U : 16U + 22U) + (r32(d0 != 0U ? 0x10E7E6U : 0x10E7E2U) != 0U ? 30U : 32U) + 36U;
    if (r32(d0 != 0U ? 0x10E7E6U : 0x10E7E2U) != 0U) return true;
    return false;
}

// P1 0x0A5FC0..0x0A5FCD, routine
bool CampaignActor::f_0A5FC0() {
    return r8(0x10E7F0U) == 0U ? false : true;
}

// P1 0x0A97EC..0x0A97F5, state
void CampaignActor::f_0A97EC() {
    byte(0x91U) = 0U;
    f_0A9ACC();
    f_0A9800();
}

// P1 0x0A97F6..0x0A97FF, state
void CampaignActor::f_0A97F6() {
    byte(0x91U) = 1U;
    f_0A9ACC();
    f_0A9800();
}

// P1 0x0A9800..0x0A9803, state
void CampaignActor::f_0A9800() {
    f_0A9B0C();
    f_0A9804();
}

// P1 0x0A9804..0x0A980B, routine
void CampaignActor::f_0A9804() {
    if (!f_0A9B52()) {
        f_0A980C();
        return;
    }
    anim(0xA9E5AU, 0x100U);
    set(0xA9866U);
    f_0A9866();
}

// P1 0x0A980C..0x0A9821, state
void CampaignActor::f_0A980C() {
    anim(0xA9D94U, 0x100U);
    set(0xA9822U);
    f_0A9822();
}

// P1 0x0A9822..0x0A984F, state
void CampaignActor::f_0A9822() {
    const auto kept = word(0x3CU);
    collide_surface();
    tick();
    if (s16((word(0x3CU) - word(0x8CU)) ^ (kept - word(0x8CU))) > 0) {
        f_0A9A86();
        return;
    }
    set(0xA98B0U);
    f_0A9A86();
}

// P1 0x0A9866..0x0A987F, state
void CampaignActor::f_0A9866() {
    stand();
    if (!tick()) {
        f_0A9A86();
        return;
    }
    set(0xA980CU);
    f_0A9A86();
}

// P1 0x0A9896..0x0A98AF, state
void CampaignActor::f_0A9896() {
    stand();
    if (!tick()) {
        f_0A9A86();
        return;
    }
    set(0xA98B0U);
    f_0A9A86();
}

// P1 0x0A98B0..0x0A98CD, state
void CampaignActor::f_0A98B0() {
    if (!f_0A9BBA()) {
        f_0A98E8();
        return;
    }
    anim(0xA9E5AU, 0x100U);
    set(0xA98CEU);
    f_0A98CE();
}

// P1 0x0A98CE..0x0A98E7, state
void CampaignActor::f_0A98CE() {
    stand();
    if (!tick()) {
        f_0A9A86();
        return;
    }
    set(0xA98E8U);
    f_0A9A86();
}

// P1 0x0A98E8..0x0A9909, state
void CampaignActor::f_0A98E8() {
    if (byte(0x91U) == 0U) {
        anim(0xAA09CU, 0x100U);
        set(0xA99F6U);
        f_0A99F6();
        return;
    }
    anim(0xA9E76U, 0x100U);
    set(0xA990AU);
    f_0A990A();
}

// P1 0x0A990A..0x0A9923, state
void CampaignActor::f_0A990A() {
    stand();
    if (!tick()) {
        f_0A9A86();
        return;
    }
    set(0xA9924U);
    f_0A9A86();
}

// P1 0x0A9924..0x0A992F, state
void CampaignActor::f_0A9924() {
    byte(0x90U) = 0U;
    f_0A9B74();
    anim(0xA9E96U, 0x100U);
    set(0xA994EU);
    f_0A994E();
}

// P1 0x0A9930..0x0A994D, state
void CampaignActor::f_0A9930() {
    const auto v = byte(0x8FU);
    byte(0x8FU) = u8(v - 1U);
    if (s8(v - 1U) < 0) {
        anim(0xA9EC0U, 0x100U);
        set(0xA9996U);
        f_0A9996();
        return;
    }
    anim(0xA9E96U, 0x100U);
    set(0xA994EU);
    f_0A994E();
}

// P1 0x0A994E..0x0A997F, state
void CampaignActor::f_0A994E() {
    stand();
    if (tick()) set(0xA9930U);
    f_0A9B86();
    f_0A9BA4();
    if (s8(byte(0x90U)) <= 0x14) {
        f_0A9A86();
        return;
    }
    set(0xA99B0U);
    f_0A9A86();
}

// P1 0x0A9996..0x0A99AF, state
void CampaignActor::f_0A9996() {
    stand();
    if (!tick()) {
        f_0A9A86();
        return;
    }
    set(0xA99B0U);
    f_0A9A86();
}

// P1 0x0A99B0..0x0A99C5, state
void CampaignActor::f_0A99B0() {
    anim(0xA9FD6U, 0x100U);
    set(0xA99C6U);
    f_0A99C6();
}

// P1 0x0A99C6..0x0A99DF, state
void CampaignActor::f_0A99C6() {
    stand();
    if (!tick()) {
        f_0A9A86();
        return;
    }
    set(0xA9800U);
    f_0A9A86();
}

// P1 0x0A99F6..0x0A9A0F, state
void CampaignActor::f_0A99F6() {
    stand();
    if (!tick()) {
        f_0A9A86();
        return;
    }
    set(0xA9800U);
    f_0A9A86();
}

// P1 0x0A9A10..0x0A9A49, state
void CampaignActor::f_0A9A10() {
    f_090670();
    if (byte(0x91U) == 0U) {
        f_08B88E();
        return;
    }
    const auto got = spawn(0xA9BE8U, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        f_08B88E();
        return;
    }
    inherit(a0, 0U, 0x18U);
    f_08B88E();
}

// P1 0x0A9A4A..0x0A9A85, state
void CampaignActor::f_0A9A4A() {
    lng(0x30U, 0x20000U);
    const auto d0 = u16(sword(0x3CU) < 0xA0 ? 0xF000U : 0x1000U);
    word(0x8CU, d0);
    if (s16(d0) > sword(0x3CU)) {
        byte(0x8EU) = 1U;
        f_0A9804();
        return;
    }
    lng(0x30U, 0U - lng(0x30U));
    byte(0x8EU) = 1U;
    f_0A9804();
}

// P1 0x0A9A86..0x0A9ACB, routine
void CampaignActor::f_0A9A86() {
    if (byte(0x8EU) == 0U) {
        if (f_0A5FC0()) set(0xA9A4AU);
        hurt();
    }
    if (bit(0x14U, 7U)) set(0xA9A10U);
    if (!offscreen(0xAA224U)) return;
    leave();
}

// P1 0x0A9ACC..0x0A9B0B, routine
void CampaignActor::f_0A9ACC() {
    stop();
    byte(0x13U) |= 0x20U;
    snap_to_floor();
    palette(0x102U, 0U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    lng(0x50U, 0xAA208U);
    word(0x4EU, 1U);
    byte(0x8EU) = 0U;
}

// P1 0x0A9B0C..0x0A9B51, routine
void CampaignActor::f_0A9B0C() {
    lng(0x30U, u32(s16(u8(rng()) - 0x7FU + 0x200U)) << 8);
    const auto d0 = u16(random(0x70U));
    const auto v = u16((sword(0x3CU) < 0xA0 ? d0 : 0U - d0) + 0xA0U);
    word(0x8CU, v);
    if (s16(v) > sword(0x3CU)) return;
    lng(0x30U, 0U - lng(0x30U));
}

// P1 0x0A9B52..0x0A9B73, routine
bool CampaignActor::f_0A9B52() {
    return (((sword(0x30U) >= 0 ? 0xFFU : 0U) ^ byte(0x13U)) & 1U) == 0U ? false : true;
}

// P1 0x0A9B74..0x0A9B85, animation callback
void CampaignActor::f_0A9B74() {
    byte(0x8FU) = u8((u8(rng()) & 3U) + 1U);
}

// P1 0x0A9B86..0x0A9BA3, routine
void CampaignActor::f_0A9B86() {
    if (sword(0x3CU) <= 0x30) byte(0x90U) = u8(byte(0x90U) + 1U);
    if (sword(0x3CU) < 0x110) return;
    byte(0x90U) = u8(byte(0x90U) + 1U);
}

// P1 0x0A9BA4..0x0A9BB9, routine
void CampaignActor::f_0A9BA4() {
    if (f_003462(0U, 0U, 0xAA22CU).carry) return;
    byte(0x90U) = u8(byte(0x90U) + 1U);
}

// P1 0x0A9BBA..0x0A9BE7, routine
bool CampaignActor::f_0A9BBA() {
    return (((sword(0x3CU) > 0xA0 ? 0U : 0U | 1U) ^ byte(0x13U)) & 1U) == 0U ? false : true;
}

// P1 0x0A9BE8..0x0A9C23, state
void CampaignActor::f_0A9BE8() {
    lng(0x34U, 0x22222U);
    lng(0x84U, 0xFFFFDB98U);
    lng(0x30U, 0U);
    anim(0xA9FF6U, 0x100U);
    palette(0x102U, 0U);
    set(0xA9C24U);
    f_0A9C24();
}

// P1 0x0A9C24..0x0A9C4D, state
void CampaignActor::f_0A9C24() {
    collide_surface();
    if (bit(0x13U, 6U)) {
        leave();
        return;
    }
    lng(0x34U, lng(0x34U) + lng(0x84U));
    tick();
}

// P1 0x0A9C4E..0x0A9CC7, state
void CampaignActor::f_0A9C4E() {
    palette(0x35DU, 0U);
    palette(0x364U, 0U);
    palette(0x365U, 0U);
    byte(0x13U) |= 0x20U;
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    anim(0xAA162U, 0x100U);
    const auto got = f_073068(u16(bit(0x13U, 0U) ? 0x80U : u32(u16(0U - 0x80U))), u16(0U), 0xFFFFB000U, u16(0x4CU));
    const u32 d0 = got.d0;
    const u32 d1 = got.d1;
    lng(0x30U, d0);
    lng(0x34U, d1);
    set(0xA9CC8U);
    f_0A9CC8();
}

// P1 0x0A9CC8..0x0A9D2F, state
void CampaignActor::f_0A9CC8() {
    fall_surface();
    tick();
    if (bit(0x13U, 7U)) set(0xA9D30U);
    if (u16(u32(strike(0xAA214U).hit_class)) != 0U) set(0xA9D4AU);
    const u32 d0 = r16(0x10000EU) & 3U;
    byte(0x12U) = r8(a + 0x17U + s16(u16(d0) < 3U ? d0 : 1U));
    if (!offscreen(0xAA234U, false)) return;
    leave();
}

// P1 0x0A9D30..0x0A9D49, state
void CampaignActor::f_0A9D30() {
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    sound(0x1027U);
    release_palettes();
    f_005274();
}

// P1 0x0A9D4A..0x0A9D6B, state
void CampaignActor::f_0A9D4A() {
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    sound(0U);
    release_palettes();
    f_005274();
}

// P1 0x0A9D6C..0x0A9D93, animation callback
void CampaignActor::f_0A9D6C() {
    const auto got = spawn(0xA9C4EU, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) return;
    inherit(a0, 0U, 0x20U);
}

// P1 0x0ABE08..0x0ABE57, state
void CampaignActor::f_0ABE08() {
    release_palettes();
    palette(0x21U, 0U);
    flash_palette(0x15CU);
    word(0x64U, 0x8600U);
    word(0x1EU, 0x8600U);
    f_003076(u16(0U), u16(0U));
    anim(0xAE794U, 0x100U);
    set(0xABE58U);
}

// P1 0x0ABE58..0x0ABEC3, state
void CampaignActor::f_0ABE58() {
    const auto a0 = lng(0xCU);
    if (r8(a0 + 0x5FU) != 0U) {
        leave();
        return;
    }
    byte(0x94U) = r8(a0 + 0x94U);
    if ((r8(a0 + 0x13U) & 1U) != 0U) {
        byte(0x13U) |= 1U;
    } else {
        byte(0x13U) &= 0xFEU;
    }
    if (s8(byte(0x94U)) > 7) {
        if (byte(0x5EU) != 0U) byte(0x13U) = u8(byte(0x13U) ^ 1U);
        byte(0x94U) = u8(0U - (byte(0x94U) - 0xEU));
    }
    refresh();
    f_002DD6();
    tick();
}

// P1 0x0ABF78..0x0ABFB5, state
void CampaignActor::f_0ABF78() {
    const auto a0 = lng(0xCU);
    word(0x7EU, r16(a0 + 0x7EU));
    byte(0x94U) = r8(a0 + 0x94U);
    if (s8(byte(0x94U)) <= 7) {
        anim(0xAEBA0U, 0x100U);
        f_0ABFB6();
        return;
    }
    byte(0x94U) = u8(0U - (byte(0x94U) - 0xEU));
    byte(0x13U) |= 1U;
    anim(0xAEBA0U, 0x100U);
    f_0ABFB6();
}

// P1 0x0ABFB6..0x0ABFEB, routine
void CampaignActor::f_0ABFB6() {
    release_palettes();
    palette(0x22U, 0U);
    word(0x64U, 0x8600U);
    word(0x1EU, 0x8600U);
    f_003076(u16(0U), u16(0U));
    set(0xABFECU);
}

// P1 0x0ABFEC..0x0AC007, state
void CampaignActor::f_0ABFEC() {
    refresh();
    if (tick()) {
        leave();
        return;
    }
    f_0AD38A();
    if (gone) return;
}

// P1 0x0AC008..0x0AC01B, state
void CampaignActor::f_0AC008() {
    word(0x74U, u16(difficulty(0xF80ECU)));
    f_0AC040();
}

// P1 0x0AC01C..0x0AC02F, state
void CampaignActor::f_0AC01C() {
    word(0x74U, u16(difficulty(0xF812EU)));
    f_0AC040();
}

// P1 0x0AC030..0x0AC03F, state
void CampaignActor::f_0AC030() {
    word(0x74U, u16(difficulty(0xF8170U)));
    f_0AC040();
}

// P1 0x0AC040..0x0AC0F7, routine
void CampaignActor::f_0AC040() {
    release_palettes();
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    byte(0x13U) |= 0x20U;
    palette(0x22U, 0U);
    palette(0x178U, 0U);
    palette(0x179U, 0U);
    palette(0x202U, 0U);
    byte(0x12U) = byte(0x17U);
    const auto got = polar(u32(sword(0x74U)) << 8, u8(r16(lng(0xCU) + 0x7EU)));
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0);
    lng(0x34U, d1);
    anim(0xAEA56U, 0x100U);
    const auto a0 = lng(0xCU);
    const auto v = u16(r8(a0 + 0x94U) << 2);
    const auto v_2 = r16(s16(v) + 0xAE444U);
    word(0x28U, word(0x28U) + ((r8(a0 + 0x13U) & 1U) == 0U ? v_2 : 0U - v_2));
    word(0x2CU, word(0x2CU) + r16(s16(v) + 0xAE446U));
    set(0xAC0F8U);
    f_0AC0F8();
}

// P1 0x0AC0F8..0x0AC153, state
void CampaignActor::f_0AC0F8() {
    collide_surface();
    if (word(0x88U) != 0U) {
        word(0x88U, word(0x88U) - 1U);
    } else {
        tick();
    }
    if (bit(0x13U, 7U)) set(0xAC884U);
    if (bit(0x14U, 0U)) set(0xAC884U);
    if (u16(u32(strike(0xAE4E4U).hit_class)) == 0U) {
        f_0AD38A();
        if (gone) return;
        return;
    }
    set(0xAC154U);
    f_0AD38A();
    if (gone) return;
}

// P1 0x0AC154..0x0AC19B, state
void CampaignActor::f_0AC154() {
    byte(0x12U) = byte(0x1AU);
    const auto d0 = u8(rng());
    word(0x28U, word(0x28U) + ((d0 & 0xFU) - 7U));
    const auto d0_2 = u8(rng());
    word(0x2CU, word(0x2CU) + ((d0_2 & 0xFU) - 7U));
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    anim(0x7E90U, 0x100U);
    set(0xAC19CU);
    f_0AC19C();
}

// P1 0x0AC884..0x0AC8D3, state
void CampaignActor::f_0AC884() {
    release_palettes();
    palette(0x22U, 0U);
    word(0x64U, 0x8600U);
    word(0x1EU, 0x8600U);
    anim(0xAEDA0U, 0x100U);
    byte(0x5EU) = 0U;
    const auto d0 = u16(random(9U));
    word(0x28U, word(0x28U) + (d0 - 4U));
    snap_to_floor();
    set(0xAC8D4U);
    f_0AC8D4();
}

// P1 0x0AC8D4..0x0AC8EF, state
void CampaignActor::f_0AC8D4() {
    refresh();
    if (tick()) {
        leave();
        return;
    }
    f_0AD38A();
    if (gone) return;
}

// P1 0x0AC8F0..0x0AC95F, state
void CampaignActor::f_0AC8F0() {
    byte(0x93U) = 0U;
    byte(0x5FU) = 0U;
    byte(0x5EU) = 0U;
    byte(0x94U) = 0U;
    word(0x8CU, 0U);
    byte(0x98U) = 0U;
    byte(0x99U) = 0U;
    byte(0x9AU) = 0U;
    word(0x8AU, u16(difficulty(0xF7F2AU)));
    refresh();
    auto d7 = word(0x70U);
    while (ok) {
        const auto a0 = u32(spawn(0xAC9F8U, 0x1DU).a0);
        place(a0, 0U, 0U);
        w8(a0 + 0x5FU, d7 - 1U);
        byte(0x94U) = u8(byte(0x94U) + 1U);
        if (d7 == 1U) break;
        d7 = u16(d7 - 1U);
    }
    set(0xAC960U);
}

// P1 0x0AC960..0x0AC9F7, state
void CampaignActor::f_0AC960() {
    refresh();
    byte(0x93U) = 0U;
    if (byte(0x94U) == 0U) {
        f_090670();
        byte(0x5FU) = 0xFFU;
        leave();
        return;
    }
    if (s8(byte(0x94U)) > s8(byte(0x97U))) {
        word(0x8CU, 0U);
    } else {
        if (sword(0x8CU) < 0x40) {
            word(0x8CU, word(0x8CU) + 1U);
        } else {
            byte(0x97U) = 0U;
            word(0x88U, 0U);
        }
    }
    if (byte(0x97U) != 0U) word(0x88U, word(0x88U) + 1U);
    if (!bit(0x98U, 0U)) return;
    if (byte(0x99U) != 0U) {
        byte(0x99U) = u8(byte(0x99U) - 1U);
        return;
    }
    if (s8(byte(0x9AU)) < 5) {
        byte(0x99U) = 5U;
        byte(0x98U) = u8(byte(0x98U) | shl(1U, byte(0x9AU) & 7U));
        byte(0x9AU) = u8(byte(0x9AU) + 1U);
    }
}

// P1 0x0AC9F8..0x0ACA07, state
void CampaignActor::f_0AC9F8() {
    byte(0x92U) = u8(byte(0x5FU) << 4);
    set(0xACA08U);
    f_0ACA08();
}

// P1 0x0ACA08..0x0ACA57, state
void CampaignActor::f_0ACA08() {
    refresh();
    if (byte(0x92U) != 0U) {
        byte(0x92U) = u8(byte(0x92U) - 1U);
        f_0AD312();
        if (gone) return;
        return;
    }
    if (sword(0x3CU) >= 0xA0) {
        byte(0x13U) &= 0xFEU;
    } else {
        byte(0x13U) |= 1U;
    }
    byte(0x5EU) = 0U;
    spawn(0xACB6EU, 0x1DU);
    set(0xACA58U);
    f_0AD312();
    if (gone) return;
}

// P1 0x0ACA58..0x0ACA6B, state
void CampaignActor::f_0ACA58() {
    word(0x72U, r16(lng(0xCU) + 0x72U));
    f_0AD8F6();
    set(0xACA6CU);
    f_0ACA6C();
}

// P1 0x0ACA6C..0x0ACABB, state
void CampaignActor::f_0ACA6C() {
    f_0ADA70();
    f_0ADB5E();
    advance();
    if (f_0ADF12(u16(8U))) set(0xACABCU);
    const auto a0 = lng(0xCU);
    const auto v = u16((byte(0x5FU) << 2) + 0x74U);
    w16(a0 + s16(v), word(0x3CU));
    w16(a0 + 2U + s16(v), word(0x40U));
    w8(a0 + s16(byte(0x5FU) + 0x8EU), byte(0xA2U));
    f_0AD312();
    if (gone) return;
}

// P1 0x0ACABC..0x0ACB1D, state
void CampaignActor::f_0ACABC() {
    word(0x72U, 0U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    word(0xA0U, 0U);
    byte(0x5EU) = 1U;
    const auto v = r16(lng(0xCU) + 0x6EU);
    const auto v_2 = u16(v + v);
    lng(0x98U, r32((bit(0x13U, 0U) ? 0xAE524U : 0xAE518U) + s16(v_2 + v_2)));
    word(0x9CU, 0U);
    byte(0x9EU) = 0U;
    word(0x74U, u16(difficulty(0xF8206U)));
    set(0xACB1EU);
    f_0ACB1E();
}

// P1 0x0ACB1E..0x0ACB6D, state
void CampaignActor::f_0ACB1E() {
    word(0xA0U, word(0xA0U) + 0x30U);
    if (sword(0x74U) <= sword(0xA0U)) word(0xA0U, word(0x74U));
    f_010DEC();
    const auto a0 = lng(0xCU);
    const auto v = u16((byte(0x5FU) << 2) + 0x74U);
    w16(a0 + s16(v), word(0x3CU));
    w16(a0 + 2U + s16(v), word(0x40U));
    w8(a0 + s16(byte(0x5FU) + 0x8EU), byte(0xA2U));
    f_0AD312();
    if (gone) return;
}

// P1 0x0ACB6E..0x0ACC29, state
void CampaignActor::f_0ACB6E() {
    f_0ADF8A();
    release_palettes();
    word(0x64U, 0x8600U);
    word(0x1EU, 0x8600U);
    lng(0x50U, 0xAE4D8U);
    f_003076(u16(0U), u16(0U));
    word(0x4EU, u16(difficulty(0xF7E64U)));
    byte(0x5FU) = 0U;
    byte(0x5EU) = 0U;
    byte(0x94U) = 0U;
    anim(0xAEE12U, 0x100U);
    byte(0x14U) |= 0x40U;
    if (r8(lng(0xCU) + 0x5FU) != 0U) {
        palette(0x20U, 0U);
    } else {
        palette(0x15AU, 0U);
        sound(0x10E8U);
    }
    flash_palette(0x15CU);
    w8(u32(spawn(0xABE08U, 0x1DU).a0) + 0x5EU, 1U);
    set(0xACC2AU);
}

// P1 0x0ACC2A..0x0ACC6D, state
void CampaignActor::f_0ACC2A() {
    if ((r8(lng(0xCU) + 0x13U) & 1U) != 0U) {
        byte(0x13U) |= 1U;
    } else {
        byte(0x13U) &= 0xFEU;
    }
    refresh();
    tick();
    if (r8(lng(0xCU) + 0x5EU) != 1U) {
        f_0AD294();
        if (gone) return;
        return;
    }
    set(0xACC6EU);
    f_0AD294();
    if (gone) return;
}

// P1 0x0ACC6E..0x0ACCA9, state
void CampaignActor::f_0ACC6E() {
    f_00305A();
    if (bit(0x13U, 0U)) {
        byte(0x94U) = 0xBU;
    } else {
        byte(0x94U) = 3U;
    }
    anim(0xAEE22U, 0x100U);
    byte(0x13U) &= 0xFEU;
    byte(0x14U) &= 0xBFU;
    f_0ACCAA();
}

// P1 0x0ACCAA..0x0ACCB3, state
void CampaignActor::f_0ACCAA() {
    word(0x82U, 0U);
    set(0xACCB4U);
    f_0ACCB4();
}

// P1 0x0ACCB4..0x0ACCF1, state
void CampaignActor::f_0ACCB4() {
    f_0ADFC6();
    advance();
    f_003094();
    f_0ADD4E();
    if (f_0AE130()) set(0xACCF2U);
    tick();
    byte(0x94U) = u8(byte(0x94U) + 3U);
    const auto a0 = r32(lng(0xCU) + 0xCU);
    w8(a0 + 0x93U, r8(a0 + 0x93U) + 1U);
    f_0AD294();
    if (gone) return;
}

// P1 0x0ACCF2..0x0ACD17, state
void CampaignActor::f_0ACCF2() {
    byte(0x95U) = u8(difficulty(0xF80DAU));
    byte(0x96U) = u8(difficulty(0xF8074U));
    set(0xACD18U);
    f_0ACD18();
}

// P1 0x0ACD18..0x0ACDA1, state
void CampaignActor::f_0ACD18() {
    f_0ADFC6();
    advance();
    f_003094();
    if (f_0ADD1E(u8(4U))) {
        if (byte(0x95U) != 0U) {
            byte(0x95U) = u8(byte(0x95U) - 1U);
        } else {
            byte(0x95U) = u8(difficulty(0xF80DAU));
            word(0x7EU, (byte(0x94U) << 3) + 0xA0U);
            w8(u32(spawn(0xABF78U, 0x2CU).a0) + 0x5EU, 0U);
            const auto v = u32(byte(0x96U));
            byte(0x96U) = u8(v - 1U);
            if (u8(v) == 1U) set(0xACCAAU);
        }
    }
    tick();
    byte(0x94U) = u8(byte(0x94U) + 3U);
    const auto a0 = r32(lng(0xCU) + 0xCU);
    w8(a0 + 0x93U, r8(a0 + 0x93U) + 1U);
    f_0AD294();
    if (gone) return;
}

// P1 0x0ACDA2..0x0ACDE1, state
void CampaignActor::f_0ACDA2(u16 d0) {
    byte(0x5AU) = 0xFFU;
    byte(0x5EU) = 0xFFU;
    const auto a0 = lng(0xCU);
    f_05E8F2(u16((d0 & 0xFF00U) | (r8(r32(a0 + 0xCU) + 0x5BU) >> 2)), u16(0U), u16(0xFFE8U), u8(r8(a0 + 0x5FU) + 1U));
    f_00305A();
    word(0x26U, 0U);
    f_0AD086();
}

// P1 0x0ACDE2..0x0ACDF1, state
void CampaignActor::f_0ACDE2() {
    byte(0x5AU) = 0xFFU;
    byte(0x5EU) = 0xFFU;
    f_0ACDFC();
}

// P1 0x0ACDFC..0x0ACEA7, routine
void CampaignActor::f_0ACDFC() {
    f_00305A();
    word(0x26U, 0U);
    if ((u8(rng()) & 1U) == 0U) {
        f_0AD086();
        return;
    }
    const auto got = polar(0x50000U, u8(s32(lng(0x30U)) >= 0 ? 0x20U : 0x60U));
    const auto d0 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0);
    lng(0x34U, d1);
    emitter(0xAE476U);
    const auto a0 = u32(spawn(0x5096U, 0x2CU).a0);
    place(a0, 0U, 0U);
    w16(a0 + 0x64U, 0x1001U);
    w16(a0 + 0x1EU, 0x1001U);
    word(0x92U, 5U);
    word(0x8CU, word(0x92U));
    word(0x8AU, (u8(rng()) & 0x1FU) + 0x10U);
    sound(0x1022U);
    set(0xACEA8U);
    f_0ACEA8();
}

// P1 0x0ACEA8..0x0ACF77, state
void CampaignActor::f_0ACEA8() {
    collide_surface();
    lng(0x34U, lng(0x34U) - 0xE000U);
    const auto v = byte(0x94U);
    if (s8(v) >= 3) byte(0x94U) = u8(byte(0x94U) - 3U);
    tick();
    byte(0x94U) = v;
    const auto d0 = lng(0x34U);
    if (s32(d0) < 0) {
        if (floor_below(u16(d0 >> 16)).hit) set(0xACF78U);
    }
    const auto v_2 = u32(word(0x8CU));
    word(0x8CU, v_2 - 1U);
    if (u16(v_2) == 1U) {
        word(0x8CU, word(0x92U));
        const auto a0 = u32(spawn(0x5066U, 0x2CU).a0);
        place(a0, 0U, 0U);
        w16(a0 + 0x64U, 0x1001U);
        w16(a0 + 0x1EU, 0x1001U);
    }
    if (byte(0x8AU) != 0U) {
        const auto v_3 = u32(word(0x8AU));
        word(0x8AU, v_3 - 1U);
        if (u16(v_3) == 1U) {
            if ((u8(rng()) & 1U) == 0U) set(0xACFBEU);
        }
    }
    if (!offscreen(0xAE4C8U)) return;
    if (byte(0x5EU) == 0U) {
        byte(0x5FU) = 0xFFU;
        leave();
        return;
    }
    const auto a0_2 = r32(lng(0xCU) + 0xCU);
    w8(a0_2 + 0x94U, r8(a0_2 + 0x94U) - 1U);
    byte(0x5FU) = 0xFFU;
    leave();
}

// P1 0x0ACF78..0x0ACFBD, state
void CampaignActor::f_0ACF78() {
    emitter(0xAE464U);
    byte(0x5FU) = 0xFFU;
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    release_palettes();
    if (byte(0x5EU) != 0U) {
        const auto a0 = r32(lng(0xCU) + 0xCU);
        w8(a0 + 0x94U, r8(a0 + 0x94U) - 1U);
    }
    sound(0x1021U);
    anim(0x68B0U, 0x100U);
    palette(0x204U, 0U);
    f_0065A2();
    byte(0x13U) &= 0xFDU;
    lng(0x50U, 0U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    set(0xAD04AU);
    f_0AD04A();
}

// P1 0x0ACFBE..0x0AD00D, state
void CampaignActor::f_0ACFBE() {
    emitter(0xAE464U);
    byte(0x5FU) = 0xFFU;
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    release_palettes();
    if (byte(0x5EU) != 0U) {
        const auto a0 = r32(lng(0xCU) + 0xCU);
        w8(a0 + 0x94U, r8(a0 + 0x94U) - 1U);
    }
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    sound(0x1021U);
    f_005096();
}

// P1 0x0AD04A..0x0AD07D, state
void CampaignActor::f_0AD04A() {
    refresh();
    if (!tick()) {
        strike(0xAE508U);
        offscreen(0xAD07EU, false);
        return;
    }
    byte(0x5FU) = 0xFFU;
    leave();
}

// P1 0x0AD086..0x0AD13D, routine
void CampaignActor::f_0AD086() {
    byte(0x5FU) = 0xFFU;
    emitter(0xAE464U);
    const auto a0 = u32(spawn(0xAD13EU, 0x2CU).a0);
    place(a0, 0U, 0U);
    const auto a0_2 = u32(spawn(0xAD162U, 0x2CU).a0);
    place(a0_2, 0U, 0U);
    const auto a0_3 = u32(spawn(0xAD18AU, 0x2CU).a0);
    place(a0_3, 0U, 0U);
    const auto a0_4 = u32(spawn(0xAD1B2U, 0x2CU).a0);
    place(a0_4, 0U, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    release_palettes();
    if (byte(0x5EU) != 0U) {
        const auto a0_5 = r32(lng(0xCU) + 0xCU);
        w8(a0_5 + 0x94U, r8(a0_5 + 0x94U) - 1U);
    }
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    sound(0x1021U);
    f_005096();
}

// P1 0x0AD13E..0x0AD161, state
void CampaignActor::f_0AD13E() {
    const auto d0 = u8(rng());
    const auto got = polar(0x180000U, u8(d0 & 0x3FU));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    word(0x92U, 4U);
    word(0x8CU, 6U);
    word(0x8AU, 4U);
    set(0xAD1F0U);
}

// P1 0x0AD162..0x0AD189, state
void CampaignActor::f_0AD162() {
    const auto d0 = u8(rng());
    const auto got = polar(0x180000U, u8((d0 & 0x3FU) + 0x40U));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    word(0x92U, 4U);
    word(0x8CU, 6U);
    word(0x8AU, 4U);
    set(0xAD1F0U);
}

// P1 0x0AD18A..0x0AD1B1, state
void CampaignActor::f_0AD18A() {
    const auto d0 = u8(rng());
    const auto got = polar(0x180000U, u8((d0 & 0x3FU) - 0x80U));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    word(0x92U, 4U);
    word(0x8CU, 6U);
    word(0x8AU, 4U);
    set(0xAD1F0U);
}

// P1 0x0AD1B2..0x0AD1EF, state
void CampaignActor::f_0AD1B2() {
    const auto d0 = u8(rng());
    const auto got = polar(0x180000U, u8((d0 & 0x3FU) - 0x40U));
    const auto d0_2 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_2);
    lng(0x34U, d1);
    word(0x92U, 4U);
    word(0x8CU, 6U);
    word(0x8AU, 4U);
    set(0xAD1F0U);
}

// P1 0x0AD1F0..0x0AD269, state
void CampaignActor::f_0AD1F0() {
    refresh();
    const auto v = u32(word(0x92U));
    word(0x92U, v - 1U);
    if (u16(v) != 1U) return;
    word(0x92U, word(0x8CU));
    lng(0x28U, lng(0x28U) + lng(0x30U));
    lng(0x2CU, lng(0x2CU) + lng(0x34U));
    if (f_003652()) {
        leave();
        return;
    }
    const auto a0 = u32(spawn(0x5066U, 0x2CU).a0);
    place(a0, 0U, 0U);
    w16(a0 + 0x64U, 0x1001U);
    w16(a0 + 0x1EU, 0x1001U);
    const auto v_2 = u16(word(0x8AU) - 1U);
    w8(a0 + 0x1CU, r8(s16(v_2) + 0xAD26AU));
    w8(a0 + 0x1DU, r8(s16(v_2) + 0xAD26AU));
    const auto v_3 = u32(word(0x8AU));
    word(0x8AU, v_3 - 1U);
    if (u16(v_3) != 1U) return;
    leave();
}

// P1 0x0AD294..0x0AD311, routine
void CampaignActor::f_0AD294() {
    if (hurt()) byte(0x58U) = 0U;
    if (bit(0x14U, 7U)) {
        const auto a1 = lng(0xCU);
        const auto a0 = r32(a1 + 0xCU);
        if (r8(a0 + 0x94U) != r16(a0 + 0x70U)) {
            set(0xACDE2U);
        } else {
            if (r8(a1 + 0x5FU) != 0U) {
                set(0xACDE2U);
            } else {
                w8(a0 + 0x98U, r8(a0 + 0x98U) | 1U);
                w8(a0 + 0x5BU, byte(0x5BU));
                set(0xACDA2U);
            }
        }
    }
    const auto a1_2 = lng(0xCU);
    if ((shr(r8(r32(a1_2 + 0xCU) + 0x98U), r8(a1_2 + 0x5FU) & 7U) & 1U) == 0U) {
        f_0AD360();
        if (gone) return;
        return;
    }
    set(0xACDA2U);
    f_0AD360();
    if (gone) return;
}

// P1 0x0AD312..0x0AD32F, routine
void CampaignActor::f_0AD312() {
    if (r8(lng(0xCU) + 0x5FU) != 0U) {
        leave();
        return;
    }
    if (f_0022C2().carry) return;
    fail("trap");
}

// P1 0x0AD360..0x0AD389, routine
void CampaignActor::f_0AD360() {
    if (!offscreen(0xAE4C8U)) return;
    const auto a0 = r32(lng(0xCU) + 0xCU);
    w8(a0 + 0x94U, r8(a0 + 0x94U) - 1U);
    byte(0x5FU) = 0xFFU;
    leave();
}

// P1 0x0AD38A..0x0AD3A1, routine
void CampaignActor::f_0AD38A() {
    if (!offscreen(0xAE4D0U)) return;
    leave();
}

// P1 0x0AD8F6..0x0AD907, routine
void CampaignActor::f_0AD8F6() {
    const auto v = u32(r16(lng(0xCU) + 0x6CU));
    if (u16(v) > 0x13U) {
        fail("trap");
        return;
    }
    word(0x78U, v * 0x10U + 0x100U);
    word(0x76U, 0xA0U);
}

// P1 0x0ADA70..0x0ADAE9, routine
void CampaignActor::f_0ADA70() {
    const auto d0 = u8(heading(u16(s16(word(0x76U) - word(0x3CU)) >> 1), u16(s16(word(0x78U) - word(0x40U)) >> 1)));
    const auto v = u8(word(0x72U) & 0x1FU);
    word(0x80U, u8(d0 + (!bit(0x13U, 0U) ? v : 0U - v)));
    const u16 d0_2 = f_00371C(word(0x3CU), word(0x40U), word(0x76U), word(0x78U));
    const u32 d0_3 = (u32(d0_2) << 16) >> 5;
    const auto got = polar(d0_3 + (d0_3 >> 1), u8(word(0x80U)));
    const auto d0_4 = u32(got.x);
    const auto d1 = u32(got.y);
    const auto v_2 = lng(0x34U);
    lng(0x30U, lng(0x30U) + (s32(d0_4 - lng(0x30U)) >> 3));
    lng(0x34U, lng(0x34U) + (s32(d1 - v_2) >> 4));
}

// P1 0x0ADB5E..0x0ADBEB, routine
void CampaignActor::f_0ADB5E() {
    const auto d0 = lng(0x30U);
    const auto v = u32(byte(0x94U));
    const u32 v_2 = bit(0x13U, 0U) ? (s32(d0) >= 0x4000 ? (s32(d0) >= 0x8000 ? (s32(d0) >= 0xC000 ? 3U : 2U) : 1U) : 0U) : (s32(d0) >= -0xC000 ? (s32(d0) >= -0x8000 ? (s32(d0) >= -0x4000 ? 0U : 1U) : 2U) : 3U);
    if ((bit(0x13U, 0U) ? (s32(d0) >= 0x4000 ? (s32(d0) >= 0x8000 ? (s32(d0) >= 0xC000 ? 3U : 2U) : 1U) : 0U) : (s32(d0) >= -0xC000 ? (s32(d0) >= -0x8000 ? (s32(d0) >= -0x4000 ? 0U : 1U) : 2U) : 3U)) > u8(v)) {
        byte(0x94U) = u8(byte(0x94U) + 1U);
        return;
    }
    if ((bit(0x13U, 0U) ? (s32(d0) >= 0x4000 ? (s32(d0) >= 0x8000 ? (s32(d0) >= 0xC000 ? 3U : 2U) : 1U) : 0U) : (s32(d0) >= -0xC000 ? (s32(d0) >= -0x8000 ? (s32(d0) >= -0x4000 ? 0U : 1U) : 2U) : 3U)) >= u8(v)) {
        return;
    }
    byte(0x94U) = u8(byte(0x94U) - 1U);
}

// P1 0x0ADD1E..0x0ADD2F, routine
bool CampaignActor::f_0ADD1E(u8 d0) {
    byte(0x94U) = u8(byte(0x94U) - 3U);
    if (d0 == byte(0x94U)) return true;
    if (s8(d0) >= s8(byte(0x94U))) {
        byte(0x94U) = u8(byte(0x94U) + 1U);
        return false;
    }
    byte(0x94U) = u8(byte(0x94U) - 1U);
    return false;
}

// P1 0x0ADD4E..0x0ADD7D, routine
void CampaignActor::f_0ADD4E() {
    byte(0x94U) = u8(byte(0x94U) - 3U);
    const auto d0 = u32(u8(r8((byte(0xA2U) >> 4) + 0xAE41AU) - 3U));
    const auto v = u32(byte(0x94U));
    bool carry{};
    if (u8(r8((byte(0xA2U) >> 4) + 0xAE41AU) - 3U) <= u8(v)) {
        carry = u8(r8((byte(0xA2U) >> 4) + 0xAE41AU) - 3U) < u8(v);
    } else {
        const auto v_2 = byte(0x94U);
        byte(0x94U) = u8(v_2 + 1U);
        carry = carries<8>(v_2, 1U);
    }
    if (!carry) return;
    byte(0x94U) = u8(byte(0x94U) - 1U);
}

// P1 0x0ADF12..0x0ADF3F, routine
bool CampaignActor::f_0ADF12(u16 d0) {
    return s16(f_00371C(word(0x3CU), word(0x40U), word(0x76U), word(0x78U))) > s16(d0) ? false : true;
}

// P1 0x0ADF8A..0x0ADF99, routine
void CampaignActor::f_0ADF8A() {
    word(0x84U, (word(0x70U) << 5) & 0x7FFFU);
}

// P1 0x0ADFC6..0x0AE069, routine
void CampaignActor::f_0ADFC6() {
    const auto a0 = r32(lng(0xCU) + 0xCU);
    const auto d0 = u16(r8(a0 + 0x93U));
    const u32 a0_2 = a0 + s16((d0 << 2) + 0x74U);
    const u16 d0_2 = f_00371C(r16(a0_2), r16(a0_2 + 2U), word(0x3CU), word(0x40U));
    const auto d0_3 = u32(d0_2) << 16;
    if (s32(d0_3) <= 0x40000) {
        const auto v = r16(a0_2 + 2U);
        const auto v_2 = lng(0x40U);
        lng(0x30U, (u32(r16(a0_2)) << 16) - lng(0x3CU));
        lng(0x34U, (u32(v) << 16) - v_2);
        byte(0xA2U) = r8(a0 + s16(d0 + 0x8EU));
        return;
    }
    const auto d0_4 = u8(heading(u16(r16(a0_2) - word(0x3CU)), u16(r16(a0_2 + 2U) - word(0x40U))));
    byte(0xA2U) = d0_4;
    const auto got = polar(0x40000U, d0_4);
    const auto d0_5 = u32(got.x);
    const auto d1 = u32(got.y);
    lng(0x30U, d0_5);
    lng(0x34U, d1);
}

// P1 0x0AE130..0x0AE1A1, routine
bool CampaignActor::f_0AE130() {
    const auto a0 = r32(lng(0xCU) + 0xCU);
    if (r8(a0 + 0x93U) != 0U) {
        if (s8(r8(a0 + 0x93U)) < s8(r8(a0 + 0x97U))) return false;
        if (s16(u32(r8(a0 + 0x93U)) * r16(a0 + 0x8AU)) > s16(r16(a0 + 0x88U))) return false;
        w8(a0 + 0x97U, r8(a0 + 0x97U) + 1U);
        return false;
    }
    if (r8(a0 + 0x97U) != 0U) return false;
    const auto got = f_003360();
    const u16 d0 = got.d0;
    const auto carry = got.carry;
    if (carry) return false;
    if (d0 == 3U) {
        if (!f_0AE226(0x101494U)) {
            if (!f_0AE226(0x10153CU)) return false;
        }
        const auto a0_3 = r32(lng(0xCU) + 0xCU);
        w8(a0_3 + 0x97U, r8(a0_3 + 0x97U) + 1U);
        w8(a0_3 + 0x96U, word(0x7EU));
        return true;
    }
    if (d0 != 1U) {
        if (!f_0AE226(0x10153CU)) return false;
    } else if (!f_0AE226(0x101494U)) return false;
    const auto a0_2 = r32(lng(0xCU) + 0xCU);
    w8(a0_2 + 0x97U, r8(a0_2 + 0x97U) + 1U);
    w8(a0_2 + 0x96U, word(0x7EU));
    return true;
}

// P1 0x0AE226..0x0AE279, routine
bool CampaignActor::f_0AE226(u32 a0) {
    const auto v = u16(r16(a0 + 0x3CU) - word(0x3CU));
    if (s16(v) >= 0) {
        if (s8(byte(0x94U)) < 4 || s16(v) > 0x20) return false;
        word(0x7EU, 0xC0U);
        return true;
    }
    if (s8(byte(0x94U)) > 4 || s16(0U - v) > 0x20) return false;
    word(0x7EU, 0xC0U);
    return true;
}

// P1 0x0AE27A..0x0AE2D3, animation callback
void CampaignActor::f_0AE27A() {
    if (byte(0x5EU) != 0U) return;
    const auto a0 = u32(spawn(0xAC008U, 0x1DU).a0);
    place(a0, 0U, 0U);
    const auto a0_2 = u32(spawn(0xAC1DCU, 0x2CU, 0x1013ECU).a0);
    place(a0_2, 0U, 0xFFF8U);
    w8(a0_2 + 0x94U, byte(0x94U));
    if (!bit(0x13U, 0U)) return;
    w8(a0_2 + 0x13U, r8(a0_2 + 0x13U) | 1U);
}

// P1 0x0AE2D4..0x0AE32D, animation callback
void CampaignActor::f_0AE2D4() {
    if (byte(0x5EU) != 0U) return;
    const auto a0 = u32(spawn(0xAC01CU, 0x1DU).a0);
    place(a0, 0U, 0U);
    const auto a0_2 = u32(spawn(0xAC1DCU, 0x2CU, 0x1013ECU).a0);
    place(a0_2, 0U, 0xFFF8U);
    w8(a0_2 + 0x94U, byte(0x94U));
    if (!bit(0x13U, 0U)) return;
    w8(a0_2 + 0x13U, r8(a0_2 + 0x13U) | 1U);
}

// P1 0x0AE32E..0x0AE387, animation callback
void CampaignActor::f_0AE32E() {
    if (byte(0x5EU) != 0U) return;
    const auto a0 = u32(spawn(0xAC030U, 0x1DU).a0);
    place(a0, 0U, 0U);
    const auto a0_2 = u32(spawn(0xAC1DCU, 0x2CU, 0x1013ECU).a0);
    place(a0_2, 0U, 0xFFF8U);
    w8(a0_2 + 0x94U, byte(0x94U));
    if (!bit(0x13U, 0U)) return;
    w8(a0_2 + 0x13U, r8(a0_2 + 0x13U) | 1U);
}

// P1 0x0B8FB0..0x0B8FD3, state
void CampaignActor::f_0B8FB0() {
    palette(0x204U, 0U);
    anim(0xB8F68U, 0x100U);
    set(0xB8FD4U);
    f_0B8FD4();
}

// P1 0x0B8FD4..0x0B8FEB, state
void CampaignActor::f_0B8FD4() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x0B8FEC..0x0B900B, animation callback
void CampaignActor::f_0B8FEC() {
    const auto a0 = u32(spawn(0xB8FB0U, 0x2CU, 0x1013ECU).a0);
    place(a0, 0U, 0U);
}

// P1 0x0B971C..0x0B974F, routine
auto CampaignActor::f_0B971C(u16 d0) -> R0B971C {
    u16 d0_2{};
    bool carry{};
    if (byte(0x93U) != 0U) {
        d0_2 = d0;
        carry = false;
    } else {
        const auto got = f_0D4070(u8(word(0x82U)), u16(word(0x6EU) == 0U ? 0U : 0x47U), u16(0U));
        const u16 d0_3 = got.d0;
        const auto carry_2 = got.carry;
        if (carry_2) {
            d0_2 = d0_3;
            carry = carry_2;
        } else {
            byte(0x92U) = 0U;
            d0_2 = d0_3;
            carry = false;
        }
    }
    return {d0_2, carry};
}

// P1 0x0B9750..0x0B97EF, routine
void CampaignActor::f_0B9750() {
    const auto v = u32(byte(0x90U));
    byte(0x90U) = u8(v - 1U);
    if (u8(v) != 1U) return;
    const auto v_2 = u16((byte(0x8FU) + byte(0x91U)) & 0xFU);
    byte(0x8FU) = u8(v_2);
    const auto v_3 = u16(v_2 + v_2);
    anim(r32(s16(v_3 + v_3) + 0xB964CU), 0x100U);
    if (byte(0x8FU) == 4U && s8(byte(0x91U)) >= 0) {
        byte(0x94U) = 0xFFU;
        sound(0x108BU);
    }
    if (byte(0x95U) == 0U) {
        byte(0x90U) = 2U;
        return;
    }
    const auto v_4 = u32(s8(byte(0x8FU)));
    const auto flag = word(0x84U) >= 2U;
    byte(0x90U) = u8(u16((v_4 & 0xFF00U) | r8((sword(0x86U) < 0x28 ? (flag ? 0xB96ECU : 0xB96DCU) : (flag ? 0xB96DCU : 0xB96CCU)) + v_4)) >> 1);
}

// P1 0x0B97F0..0x0B982D, routine
void CampaignActor::f_0B97F0() {
    if (byte(0x96U) != 0U) return;
    byte(0x96U) = 0xFFU;
    const auto got = spawn(0x507EU, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0x28U, 8U);
    sound(0x106AU);
}

// P1 0x0B982E..0x0B984F, routine
bool CampaignActor::f_0B982E() {
    f_0D410C(u8(word(0x82U)), u8(word(0x6EU) == 0U ? 3U : 5U));
    set(0xB98D8U);
    return false;
}

// P1 0x0B9850..0x0B98D7, state
void CampaignActor::f_0B9850() {
    palette(0x4FU, 0U);
    const auto v = u8(word(0x6CU));
    byte(0x8DU) = u8(v + v + word(0x6EU));
    word(0x64U, 0x8810U);
    word(0x1EU, 0x8810U);
    snap_to_floor();
    const auto a0 = u32(spawn(0xB9B36U, 0x1DU).a0);
    w16(a0 + 0x6CU, word(0x6CU));
    w16(a0 + 0x70U, word(0x70U));
    w16(a0 + 0x72U, word(0x72U));
    w16(a0 + 0x74U, word(0x74U));
    word(0x76U, word(0x76U) << 3);
    w16(a0 + 0x76U, word(0x76U));
    w16(a0 + 0x78U, word(0x78U));
    w16(a0 + 0x7AU, word(0x7AU));
    w16(a0 + 0x7CU, word(0x7CU));
    w16(a0 + 0x7EU, word(0x7EU));
    w16(a0 + 0x80U, word(0x80U));
    byte(0x93U) = 0U;
    f_0B98D8();
}

// P1 0x0B98D8..0x0B9917, state
void CampaignActor::f_0B98D8() {
    byte(0x58U) = 0U;
    byte(0x92U) = 0U;
    byte(0x94U) = 0U;
    byte(0x95U) = 0U;
    word(0x82U, 0xFFFFU);
    word(0x84U, 0xFFFFU);
    word(0x4EU, 0U);
    byte(0x14U) &= 0x7FU;
    lng(0x50U, 0U);
    anim(0xB900CU, 0x100U);
    set(0xB9918U);
    f_0B9918();
}

// P1 0x0B9918..0x0B99B1, state
void CampaignActor::f_0B9918() {
    hurt();
    byte(0x58U) = 0U;
    lng(0x30U, 0U);
    stand();
    f_003094();
    tick();
    if (offscreen(0xB8F00U)) {
        leave();
        return;
    }
    if (byte(0x93U) != 0U) {
        f_0B97F0();
        return;
    }
    const auto zero = word(0x6EU) == 0U;
    const auto got = f_0D3F16(u8(zero ? 0U : u32(u8(~0U))), zero ? 0xB8EF0U : 0xB8EF8U);
    const u16 d0 = got.d0;
    const auto carry = got.carry;
    if (!carry) return;
    word(0x82U, d0);
    const auto got_2 = f_0B971C(d0);
    const u16 d0_2 = got_2.d0;
    const auto carry_2 = got_2.carry;
    if (!carry_2) return;
    word(0x84U, d0_2);
    f_0D414A(u8(word(0x82U)), u8(5U), u8(0U), u8(0U), u16(0U));
    const u32 a0 = f_09F192(u8(word(0x82U)));
    w16(a0, r16(a0) & 0xFFEFU);
    set(0xB99B2U);
}

// P1 0x0B99B2..0x0B9A01, state
void CampaignActor::f_0B99B2() {
    const auto a0 = u32(spawn(0xB9C68U, 0x1DU).a0);
    w16(a0 + 0x6EU, word(0x6EU));
    byte(0x8FU) = 0U;
    byte(0x90U) = 0U;
    word(0x86U, 0U);
    byte(0x92U) = 0xFFU;
    anim(0xB90B2U, 0x100U);
    lng(0x50U, word(0x6EU) == 0U ? 0xB8F08U : 0xB8F14U);
    set(0xB9A02U);
    f_0B9A02();
}

// P1 0x0B9A02..0x0B9B35, state
void CampaignActor::f_0B9A02() {
    if (byte(0x93U) != 0U) {
        if (!f_0B982E()) {
            f_0B98D8();
            return;
        }
    }
    if ((r8(0x10F000U) & 0x80U) == 0U) {
        if (f_0921F2(u8(word(0x82U))).d1 != 0U) {
            byte(0x14U) &= 0x7FU;
            byte(0x58U) = 0U;
        } else if (hurt()) {
            f_0D410C(u8(word(0x82U)), u8(0U));
            f_0B98D8();
            return;
        }
    }
    const u32 a0 = f_09F192(u8(word(0x82U)));
    if ((r16(a0) & 0x10U) != 0U) {
        byte(0x95U) = 0xFU;
        byte(0x91U) = 1U;
        if (byte(0x90U) == 0U) {
            byte(0x90U) = 1U;
            word(0x86U, 0U);
        }
        word(0x86U, word(0x86U) + 9U);
    }
    if (word(0x86U) != 0U) word(0x86U, word(0x86U) - 1U);
    if (byte(0x95U) != 0U) {
        const auto v = u32(byte(0x95U));
        byte(0x95U) = u8(v - 1U);
        if (u8(v) == 1U) {
            word(0x86U, 0U);
            if (byte(0x8FU) <= 7U) byte(0x91U) = 0xFFU;
        }
    }
    if (byte(0x90U) != 0U) f_0B9750();
    if (word(0x86U) == 0U && byte(0x8FU) == 0U && byte(0x90U) != 0U) {
        anim(0xB90B2U, 0x100U);
        byte(0x90U) = 0U;
    }
    const u32 a0_2 = f_09F192(u8(word(0x82U)));
    if ((r16(a0_2) & 0xFFEFU) != 0U) f_0B982E();
    lng(0x30U, 0U);
    stand();
    f_003094();
    tick();
    if (f_0B971C(0U).carry) return;
    set(0xB98D8U);
}

// P1 0x0B9B36..0x0B9B4D, state
void CampaignActor::f_0B9B36() {
    f_003076(word(0x72U), word(0x74U));
    set(0xB9B4EU);
    f_0B9C32();
}

// P1 0x0B9B4E..0x0B9B9B, state
void CampaignActor::f_0B9B4E() {
    refresh();
    auto zero = false;
    u32 a0 = a + 0x7AU;
    auto d7 = u16(0xCU);
    auto d6 = u16(4U);
    while (ok) {
        if (zero) break;
        f_05E4DE(d7, u16(0x10U), r16(a0), u16(0xFFFFU), u8(1U), u16(0U));
        zero = d6 == 1U;
        a0 = a0 + 2U;
        d7 = u16(d7 + 0x18U);
        d6 = u16(d6 - 1U);
    }
    word(0x88U, 0U);
    word(0x8AU, 0U);
    set(0xB9B9CU);
    f_0B9B9C();
}

// P1 0x0B9B9C..0x0B9C31, state
void CampaignActor::f_0B9B9C() {
    if (!f_0022C2().carry) {
        leave_with_children();
        return;
    }
    if (!f_0022B4()) {
        f_0B9C4E();
        return;
    }
    const auto a0 = lng(0xCU);
    if (r8(a0 + 0x94U) != 0U) {
        w8(a0 + 0x94U, 0U);
        word(0x88U, word(0x88U) + 0xCU);
        word(0x88U, word(0x88U) & 0xF8U);
    }
    const auto v = u16(word(0x6CU) << 2);
    const auto v_2 = r16(s16(v) + 0xB96FEU);
    const auto v_3 = r16(s16(v) + 0xB96FCU);
    const auto v_4 = u32(word(0x88U));
    const auto v_5 = u32(word(0x8AU));
    if (u16(v_4) != u16(v_5)) {
        if (s16(v_4) <= s16(v_5)) {
            word(0x8AU, word(0x8AU) - 1U);
        } else {
            word(0x8AU, word(0x8AU) + 2U);
            if (u16(v_4) < word(0x8AU)) word(0x8AU, v_4);
        }
    }
    const auto v_6 = u32(word(0x8AU));
    if (u16(v_6) >= word(0x76U)) set(0xB9C4EU);
    const auto v_7 = word(0x74U);
    word(0x28U, u32(s16(v_3) * s16(v_6)) + word(0x72U));
    word(0x2CU, u32(s16(v_2) * s16(v_6)) + v_7);
    f_0B9C32();
}

// P1 0x0B9C32..0x0B9C4D, routine
void CampaignActor::f_0B9C32() {
    refresh();
    terrain_slot(r32(s16(word(0x70U) << 2) + 0xB970CU));
}

// P1 0x0B9C4E..0x0B9C61, state
void CampaignActor::f_0B9C4E() {
    w8(lng(0xCU) + 0x93U, 0xFFU);
    lng(0x30U, 0U);
    set(0xB9C62U);
}

// P1 0x0B9C62..0x0B9C67, state
void CampaignActor::f_0B9C62() {
    leave();
}

// P1 0x0B9C68..0x0B9CF5, state
void CampaignActor::f_0B9C68() {
    u16 d0{};
    if (word(0x6EU) == 0U) {
        d0 = u16(0U);
    } else {
        byte(0x13U) |= 1U;
        d0 = u16(0x47U);
    }
    f_003076(d0, u16(0U));
    const auto v = r16(lng(0xCU) + 0x84U);
    word(0x84U, v);
    byte(0x8EU) = u8(v);
    const auto v_2 = word(0x84U);
    palette(r16(s16(v_2 + v_2) + 0x69BC4U), 1U);
    const auto v_3 = word(0x84U);
    palette(r16(s16(v_3 + v_3) + 0x69BC4U), 1U);
    fade_palette_slot(byte(0x18U), 0U, 8U);
    word(0x82U, r16(lng(0xCU) + 0x82U));
    byte(0x8FU) = 0x63U;
    set(0xB9CF6U);
    f_0B9CF6();
}

// P1 0x0B9CF6..0x0B9D6B, state
void CampaignActor::f_0B9CF6() {
    if (r8(lng(0xCU) + 0x92U) == 0U) {
        leave();
        return;
    }
    byte(0x12U) = byte(0x17U);
    const auto got = f_0921F2(u8(word(0x82U)));
    const u8 d1 = got.d1;
    const u8 d2 = got.d2;
    const u8 d3 = got.d3;
    if (d1 != 0U && d2 != 0U && d3 != 0U) byte(0x12U) = byte(0x18U);
    const auto v = u32(r8(lng(0xCU) + 0x8FU));
    if (u8(v) != byte(0x8FU)) {
        const auto v_2 = u16(v & 0xFU);
        byte(0x8FU) = u8(v_2);
        const auto v_3 = u16(v_2 + v_2);
        anim(r32(s16(v_3 + v_3) + 0xB968CU), 0x100U);
    }
    stand();
    tick();
}

// P1 0x0BE184..0x0BE1E5, state
void CampaignActor::f_0BE184() {
    w8(0x10E7F2U, 0U);
    f_002EA6(u16(0x108U), u16(0xA0U), 0x10E76AU);
    refresh();
    palette(0x125U, 0U);
    word(0x64U, 0xFFFFU);
    word(0x1EU, 0xFFFFU);
    anim(0xBDC60U, 0x100U);
    word(0x6EU, 0U);
    word(0x70U, 0U);
    byte(0x72U) = 0U;
    byte(0x73U) = 0U;
    set(0xBE1E6U);
    f_0BE1E6();
}

// P1 0x0BE1E6..0x0BE2C7, state
void CampaignActor::f_0BE1E6() {
    u32 v{};
    u16 d0{};
    bool carry{};
    u16 v_2{};
    u16 v_3{};
    word(0x6EU, word(0x6EU) + 1U);
    v = u32(r16(0x10E7A0U));
    if (u16(v) != word(0x70U)) word(0x6EU, 0U);
    word(0x70U, v);
    const auto got = f_09AC9C();
    d0 = got.d0;
    carry = got.carry;
    if (!carry) {
        if (f_090658(d0) == 0U) {
            if (!f_08F13E()) {
                if (!f_08F14C()) {
                    if (!f_0032A8(u8(0U)).carry) {
                        if (!f_0032A8(u8(1U)).carry) goto at_0BE2A4;
                    }
                    if (word(0x6EU) >= 0xD2U) {
                        if (byte(0x72U) == 0U) {
                            v_2 = u16(r8(0x10E7F2U) & 7U);
                            v_3 = u16(v_2 + v_2);
                            anim(r32(s16(v_3 + v_3) + 0xBE164U), 0x100U);
                            byte(0x72U) = 0xFFU;
                        }
                        if (!tick()) return;
                        byte(0x72U) = 0U;
                        byte(0x73U) = u8(byte(0x73U) + 1U);
                        if (byte(0x73U) < 2U) return;
                        word(0x6EU, 0x96U);
                        byte(0x73U) = 0U;
                        return;
                    }
                }
            }
        }
    }
at_0BE2A4:
    if (tick()) anim(0xBDC60U, 0x100U);
    byte(0x72U) = 0U;
    byte(0x73U) = 0U;
}

// P1 0x0BE2C8..0x0BE2DB, state
void CampaignActor::f_0BE2C8() {
    w8(0x10E7F2U, word(0x6CU) & 7U);
    leave();
}

// P1 0x0BE4C0..0x0BE4D5, routine
void CampaignActor::f_0BE4C0() {
    if (!offscreen(0xBE30CU)) return;
    leave();
}

// P1 0x0BE4D6..0x0BE4EB, routine
void CampaignActor::f_0BE4D6() {
    if (!bit(0x13U, 6U)) {
        fall_surface();
        return;
    }
    stand();
}

// P1 0x0BE4EC..0x0BE51D, routine
bool CampaignActor::f_0BE4EC() {
    const auto got = f_003400();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) return false;
    const auto v = u32(u16(r16(a0 + 0x40U) - word(0x40U)));
    return u16(r16(a0 + 0x40U) - word(0x40U)) >= 0x40U ? u16(r16(a0 + 0x40U) - word(0x40U)) < 0x40U : u16(r16(a0 + 0x3CU) - word(0x3CU) + 0x20U) < 0x40U;
}

// P1 0x0BE51E..0x0BE52F, routine
void CampaignActor::f_0BE51E() {
    if (!hurt()) return;
    react();
    if (gone) return;
}

// P1 0x0BE530..0x0BE59D, routine
void CampaignActor::f_0BE530() {
    if ((r16(0x10000EU) & 0x1FU) == 0U) {
        const auto got = f_0BE59E();
        const u32 a0 = got.a0;
        const auto carry = got.carry;
        if (carry) byte(0x13U) = u8(byte(0x13U) ^ 1U);
        lng(0x7CU, a0);
        if (a0 != 0U) {
            if (s16(word(0x40U) - r16(a0 + 0x40U)) >= 0x40) {
                byte(0x8FU) = 0x10U;
            } else {
                byte(0x8FU) = 6U;
            }
        }
    }
    if (f_0BE4EC()) set(0xBE7DAU);
    if (f_078678(word(0x3CU), word(0x40U)) == 0U) return;
    set(0x8E1F2U);
}

// P1 0x0BE59E..0x0BE5AF, routine
auto CampaignActor::f_0BE59E() -> R0BE59E {
    const auto got = f_003524();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    return {!carry ? a0 : 0U, carry};
}

// P1 0x0BE5B0..0x0BE5DD, routine
void CampaignActor::f_0BE5B0() {
    const auto got = f_0BE59E();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) {
        lng(0x78U, 0x74FD8U);
        byte(0x8FU) = 8U;
        lng(0x7CU, a0);
        return;
    }
    lng(0x78U, 0xBE35CU);
    byte(0x8FU) = 7U;
    lng(0x7CU, a0);
}

// P1 0x0BE5DE..0x0BE5EB, routine
void CampaignActor::f_0BE5DE() {
    if (word(0x8AU) != 0U) return;
    lng(0U, lng(0x80U));
}

// P1 0x0BE5EC..0x0BE613, state
void CampaignActor::f_0BE5EC() {
    byte(0x90U) = 0U;
    lng(0x74U, 0x73E0EU);
    lng(0x78U, 0x74120U);
    byte(0x8DU) = 1U;
    lng(0x80U, 0x8E1F2U);
    f_0BE63C();
}

// P1 0x0BE614..0x0BE63B, state
void CampaignActor::f_0BE614() {
    byte(0x90U) = 1U;
    lng(0x74U, 0xBE314U);
    lng(0x78U, 0xBE35CU);
    byte(0x8DU) = 0U;
    lng(0x80U, 0x8E21AU);
    f_0BE63C();
}

// P1 0x0BE63C..0x0BE6BB, routine
void CampaignActor::f_0BE63C() {
    palette(0x20EU, 0U);
    water_wake(2U);
    byte(0x8EU) = 0U;
    byte(0x8FU) = 6U;
    const auto d0 = u32(word(0x6EU));
    u16 d0_3{};
    if (u16(d0) != 0U) {
        const auto d0_2 = u32(difficulty(0xF9866U));
        d0_3 = u16((d0_2 * d0) >> 8);
    } else {
        d0_3 = u16(0xFFFFU);
    }
    word(0x88U, d0_3);
    const auto d0_4 = u32(difficulty(0xF97E4U));
    const auto d0_5 = u16((d0_4 * word(0x70U)) >> 8);
    u16 d0_6{};
    if (d0_5 < 0x100U) {
        d0_6 = d0_5;
    } else {
        d0_6 = u16(0xFFU);
    }
    word(0x70U, d0_6);
    const auto v = u32(word(0x72U));
    word(0x8AU, u16(v) != 0U ? v : 0xFFFFU);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    f_0BE6BC();
}

// P1 0x0BE6BC..0x0BE6CF, state
void CampaignActor::f_0BE6BC() {
    anim(lng(0x74U), 0x100U);
    set(0xBE6D0U);
    f_0BE6D0();
}

// P1 0x0BE6D0..0x0BE715, state
void CampaignActor::f_0BE6D0() {
    f_0BE812();
    f_0BE4D6();
    tick();
    if (byte(0x90U) != 0U) {
        f_0BE5B0();
    } else {
        f_0BE530();
        if (!bit(0x13U, 6U)) set(0xBE716U);
    }
    f_0BE856();
    f_0BE5DE();
    f_0BE51E();
    if (gone) return;
    f_0BE4C0();
}

// P1 0x0BE716..0x0BE72B, state
void CampaignActor::f_0BE716() {
    anim(0xBE3DEU, 0x100U);
    set(0xBE72CU);
    f_0BE72C();
}

// P1 0x0BE72C..0x0BE751, state
void CampaignActor::f_0BE72C() {
    f_0BE4D6();
    const auto carry = tick();
    if (!carry || !bit(0x13U, 6U)) {
        f_0BE51E();
        if (gone) return;
        f_0BE4C0();
        return;
    }
    set(0xBE752U);
    f_0BE51E();
    if (gone) return;
    f_0BE4C0();
}

// P1 0x0BE752..0x0BE767, state
void CampaignActor::f_0BE752() {
    anim(0xBE456U, 0x100U);
    set(0xBE768U);
    f_0BE768();
}

// P1 0x0BE768..0x0BE783, state
void CampaignActor::f_0BE768() {
    f_0BE4D6();
    if (!tick()) {
        f_0BE51E();
        if (gone) return;
        f_0BE4C0();
        return;
    }
    set(0xBE6BCU);
    f_0BE51E();
    if (gone) return;
    f_0BE4C0();
}

// P1 0x0BE784..0x0BE79D, state
void CampaignActor::f_0BE784() {
    byte(0x84U) = byte(0x8FU);
    anim(lng(0x78U), 0x100U);
    set(0xBE79EU);
    enter(0xBE79EU);
}

// P1 0x0BE7DA..0x0BE7EF, state
void CampaignActor::f_0BE7DA() {
    anim(0xBE4A0U, 0x100U);
    set(0xBE7F0U);
    f_0BE7F0();
}

// P1 0x0BE7F0..0x0BE811, state
void CampaignActor::f_0BE7F0() {
    f_0BE4D6();
    tick();
    if (!f_0BE4EC()) set(0xBE6BCU);
    f_0BE51E();
    if (gone) return;
    f_0BE4C0();
    if (gone) return;
}

// P1 0x0BE812..0x0BE855, routine
void CampaignActor::f_0BE812() {
    if (byte(0x8EU) == 0U) {
        if (s16(0U - (word(0x6CU) << 3) + 0x140U - word(0x3CU)) >= 0) byte(0x8EU) = 1U;
        return;
    }
    const auto v = u32(word(0x88U));
    if (u16(v) != 0U) word(0x88U, v - 1U);
    const auto v_2 = u32(word(0x8AU));
    if (u16(v_2) == 0U) return;
    word(0x8AU, v_2 - 1U);
}

// P1 0x0BE856..0x0BE883, routine
void CampaignActor::f_0BE856() {
    if (word(0x88U) != 0U || u16(word(0x3CU) - 0x30U) >= 0xF0U || lng(0x7CU) == 0U) return;
    word(0x88U, word(0x70U));
    set(0xBE784U);
}

// P1 0x0C3330..0x0C334F, routine
void CampaignActor::f_0C3330() {
    if (!offscreen(0xC23E2U)) return;
    byte(0x14U) |= 0x80U;
    word(0x4EU, 0U);
    leave();
}

// P1 0x0C3350..0x0C3369, routine
void CampaignActor::f_0C3350() {
    if (word(0x72U) < 3U) return;
    word(0x72U, u8(rng()) & 1U);
}

// P1 0x0C336A..0x0C337F, routine
void CampaignActor::f_0C336A() {
    lng(0x7EU, u32(s16(u16(difficulty(0xF7906U)))) << 8);
}

// P1 0x0C3380..0x0C33BB, routine
auto CampaignActor::f_0C3380(u32 d2, u32 d3) -> R0C3380 {
    byte(0x93U) = 0U;
    byte(0x92U) = 0U;
    const auto got = f_003462(d2, d3, 0xC23FAU);
    const u32 d2_2 = got.d2;
    const u32 d3_2 = got.d3;
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    lng(0x82U, !carry ? (s16(r16(a0 + 0x40U) - word(0x40U)) <= 0x30 ? a0 : 0xFFFFFFFFU) : 0xFFFFFFFFU);
    return {d2_2, d3_2};
}

// P1 0x0C33BC..0x0C33F9, routine
void CampaignActor::f_0C33BC() {
    word(0x86U, u16(difficulty(0xF79A2U)));
    word(0x8AU, u16(difficulty(0xF793CU)));
    word(0x8CU, u16(difficulty(0xF792AU)));
    if (word(0x86U) <= word(0x8AU)) {
        fail("trap");
        return;
    }
    if (word(0x86U) > word(0x8CU)) return;
    fail("trap");
}

// P1 0x0C342C..0x0C3455, routine
u8 CampaignActor::f_0C342C() {
    u8 d0{};
    if (word(0x72U) != 2U) {
        d0 = u8(word(0x72U));
    } else {
        const auto carry = f_003238(lng(0x82U));
        d0 = u8(!carry ? 0U : 1U);
    }
    return d0;
}

// P1 0x0C3456..0x0C34A1, routine
void CampaignActor::f_0C3456() {
    const u8 d0 = f_0C342C();
    if (d0 == byte(0x90U)) {
        anim(0xC2D2CU, 0x100U);
        return;
    }
    if (d0 != 0U) {
        anim(0xC2E90U, 0x100U);
        return;
    }
    anim(0xC2E4EU, 0x100U);
}

// P1 0x0C34A2..0x0C34C5, routine
auto CampaignActor::f_0C34A2() -> R0C34A2 {
    const auto d0 = lng(0x82U);
    if (s32(d0) < 0) return {0, false};
    if (!f_0032BC(d0).carry) return {0, false};
    return {lng(0x82U), true};
}

// P1 0x0C34C6..0x0C34E5, routine
void CampaignActor::f_0C34C6() {
    lng(0x30U, 0x3C000U);
    lng(0x34U, 0x40000U);
    if (bit(0x13U, 0U)) return;
    lng(0x30U, 0U - lng(0x30U));
}

// P1 0x0C34E6..0x0C3511, routine
auto CampaignActor::f_0C34E6() -> R0C34E6 {
    const auto got = f_0C34A2();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    const auto v = u16(peek16(a0 + 0x3CU) - word(0x3CU));
    if (!carry || s16(bit(0x13U, 0U) ? v : 0U - v) >= 0) return {a0, true};
    return {a0, false};
}

// P1 0x0C3512..0x0C355F, routine
auto CampaignActor::f_0C3512(u32 d2) -> R0C3512 {
    const auto got = f_0C34A2();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    u32 d2_2{};
    if (!carry) {
        d2_2 = d2;
    } else {
        const auto v = u16(r16(a0 + 0x3CU) - word(0x3CU));
        const u32 d2_3 = s16(v) >= 0 ? (d2 & 0xFFFF0000U) | v : (d2 & 0xFFFF0000U) | u16(0U - v);
        if (u16(d2_3) <= word(0x8AU)) {
            if (byte(0x92U) != 0U) return {u8(2U), d2_3};
            const auto v_2 = byte(0x13U);
            byte(0x93U) = 0xFFU;
            return {u8(s16((v_2 & 1U) == 0U ? v : 0U - v) < 0 ? 1U : 2U), d2_3};
        }
        d2_2 = d2_3;
    }
    byte(0x92U) = 0U;
    return {u8(0U), d2_2};
}

// P1 0x0C3560..0x0C3575, routine
bool CampaignActor::f_0C3560() {
    const auto d0 = u16(difficulty(0xF794EU));
    return u8(random(d0)) == 0U;
}

// P1 0x0C3576..0x0C35B9, routine
bool CampaignActor::f_0C3576(u32 d2, u32 d3) {
    if ((word(0x3CU) <= 0x30U && !bit(0x13U, 0U)) || (word(0x3CU) >= 0x110U && bit(0x13U, 0U))) {
        byte(0x92U) = 0xFFU;
        return true;
    }
    if (f_0C368C(d2, d3) != 2U) return false;
    byte(0x92U) = 0xFFU;
    return true;
}

// P1 0x0C35BA..0x0C35EB, routine
bool CampaignActor::f_0C35BA() {
    if (byte(0x93U) == 0U) return false;
    const auto got = f_0C34A2();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    const auto v = u16(peek16(a0 + 0x3CU) - word(0x3CU));
    if (!carry || (s16(v) >= 0 ? v : u16(0U - v)) < word(0x8CU)) return false;
    return true;
}

// P1 0x0C35EC..0x0C3627, routine
bool CampaignActor::f_0C35EC() {
    if (byte(0x91U) != 0U) return false;
    const auto got = f_0C34A2();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    const auto v = u16(peek16(a0 + 0x3CU) - word(0x3CU));
    const u16 d0 = s16(v) >= 0 ? v : u16(0U - v);
    if (!carry || d0 > word(0x86U) || d0 <= word(0x8AU)) return false;
    return true;
}

// P1 0x0C3628..0x0C3631, routine
auto CampaignActor::f_0C3628(u32 d2, u32 d3) -> R0C3628 {
    const auto got = f_003462(d2, d3, 0xC2402U);
    const u32 d2_2 = got.d2;
    const u32 d3_2 = got.d3;
    const auto carry = got.carry;
    return {d2_2, d3_2, carry};
}

// P1 0x0C3632..0x0C365D, routine
bool CampaignActor::f_0C3632() {
    const auto v = word(0x88U);
    word(0x88U, v - 1U);
    if (s16(v - 1U) >= 0) return false;
    word(0x88U, 0U);
    if (sword(0x3CU) <= 0x10 || sword(0x3CU) >= 0x130) return false;
    return true;
}

// P1 0x0C365E..0x0C368B, routine
void CampaignActor::f_0C365E() {
    word(0x28U, word(0x28U) + (!bit(0x13U, 0U) ? 8U : 0xFFF8U));
    if (bit(0x13U, 0U)) {
        word(0x28U, word(0x28U) | 7U);
        return;
    }
    word(0x28U, word(0x28U) & 0xFFF8U);
}

// P1 0x0C368C..0x0C36CB, routine
u8 CampaignActor::f_0C368C(u32 d2, u32 d3) {
    if (!surface_at(u16(bit(0x13U, 0U) ? 0x10U : 0xFFF0U), 8U, d2, d3)) return u8(0U);
    if (surface_at(u16(bit(0x13U, 0U) ? 0x10U : 0xFFF0U), 0x20U, d2, d3)) return u8(2U);
    return u8(1U);
}

// P1 0x0C36CC..0x0C36E9, routine
bool CampaignActor::f_0C36CC() {
    if (byte(0x90U) != 0U || byte(0x98U) == 0U) return false;
    return true;
}

// P1 0x0C3704..0x0C3727, state
void CampaignActor::f_0C3704() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    refresh();
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC39F4U);
    f_0C3330();
}

// P1 0x0C373E..0x0C3761, state
void CampaignActor::f_0C373E() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    stand();
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC39F4U);
    f_0C3330();
}

// P1 0x0C3778..0x0C379B, state
void CampaignActor::f_0C3778() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    stand();
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC37D6U);
    f_0C3330();
}

// P1 0x0C37B2..0x0C37D5, state
void CampaignActor::f_0C37B2() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    stand();
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC37D6U);
    f_0C3330();
}

// P1 0x0C37D6..0x0C3803, state
void CampaignActor::f_0C37D6(u32 d3) {
    if (!f_0C34E6().carry) {
        anim(0xC2F86U, 0x100U);
        set(0xC373EU);
        f_0C373E();
        return;
    }
    const auto got = difficulty(0xF7960U);
    const auto d0 = u16(got);
    const auto d2 = u32(difficulty_mask());
    word(0x88U, d0);
    anim(0xC2630U, 0x100U);
    set(0xC3804U);
    f_0C3804(d2, d3);
}

// P1 0x0C3804..0x0C384F, state
void CampaignActor::f_0C3804(u32 d2, u32 d3) {
    if (!f_0C34A2().carry) {
        f_0C38E0(d2, d3);
        return;
    }
    const auto got = f_0C3628(d2, d3);
    const u32 d2_2 = got.d2;
    const u32 d3_2 = got.d3;
    const auto carry = got.carry;
    if (!carry) {
        anim(0xC31BCU, 0x100U);
        set(0xC37B2U);
        f_0C37B2();
        return;
    }
    const auto got_2 = f_0C3512(d2_2);
    const u8 d0 = got_2.d0;
    const u32 d2_3 = got_2.d2;
    if (d0 == 1U) {
        anim(0xC2F86U, 0x100U);
        set(0xC373EU);
        f_0C373E();
        return;
    }
    if (d0 == 2U) {
        f_0C39F4(d2_3, d3_2);
        return;
    }
    if (f_0C3632()) {
        f_0C3456();
        set(0xC38BCU);
        f_0C38BC();
        return;
    }
    if (f_0C36CC()) {
        anim(0xC2ED2U, 0x100U);
        set(0xC3778U);
        f_0C3778();
        return;
    }
    if (hurt()) {
        f_0C41EC();
        return;
    }
    stand();
    tick();
    f_0C3330();
}

// P1 0x0C3850..0x0C3885, state
void CampaignActor::f_0C3850() {
    if (!f_0C3560()) {
        anim(0xC26F8U, 0x100U);
    } else {
        anim(0xC27D8U, 0x100U);
    }
    f_0C3380(0U, 0U);
    set(0xC3886U);
    f_0C3886();
}

// P1 0x0C3886..0x0C38B1, state
void CampaignActor::f_0C3886() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    if (!f_0C3628(0U, 0U).carry) {
        anim(0xC31BCU, 0x100U);
        set(0xC37B2U);
        f_0C37B2();
        return;
    }
    stand();
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC37D6U);
    f_0C3330();
}

// P1 0x0C38BC..0x0C38DF, state
void CampaignActor::f_0C38BC() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    stand();
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC3850U);
    f_0C3330();
}

// P1 0x0C38E0..0x0C38FD, routine
void CampaignActor::f_0C38E0(u32 d2, u32 d3) {
    byte(0x93U) = 0U;
    byte(0x92U) = 0U;
    anim(0xC2630U, 0x100U);
    set(0xC38FEU);
    f_0C38FE(d2, d3);
}

// P1 0x0C38FE..0x0C392F, state
void CampaignActor::f_0C38FE(u32 d2, u32 d3) {
    const auto got = f_0C3380(d2, d3);
    const u32 d2_2 = got.d2;
    const u32 d3_2 = got.d3;
    if (s32(lng(0x82U)) < 0) {
        if (hurt()) {
            f_0C41EC();
            return;
        }
        stand();
        tick();
        f_0C3330();
        return;
    }
    if (f_0C34E6().carry) {
        f_0C39F4(d2_2, d3_2);
        return;
    }
    anim(0xC2F86U, 0x100U);
    set(0xC373EU);
    f_0C373E();
}

// P1 0x0C3930..0x0C3949, state
void CampaignActor::f_0C3930() {
    anim(0xC26A0U, 0x100U);
    f_0C34C6();
    set(0xC394AU);
    f_0C394A();
}

// P1 0x0C394A..0x0C3975, state
void CampaignActor::f_0C394A() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    collide_surface();
    lng(0x34U, lng(0x34U) - 0x8000U);
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC39F4U);
    f_0C3330();
}

// P1 0x0C3994..0x0C39B7, state
void CampaignActor::f_0C3994() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    stand();
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC39B8U);
    f_0C3330();
}

// P1 0x0C39B8..0x0C39CD, state
void CampaignActor::f_0C39B8(u32 d3) {
    anim(0xC2630U, 0x100U);
    set(0xC39CEU);
    f_0C39CE(d3);
}

// P1 0x0C39CE..0x0C39F3, state
void CampaignActor::f_0C39CE(u32 d3) {
    const u32 d3_2 = f_0C3380(0U, d3).d3;
    if (f_0C34A2().carry) {
        f_0C37D6(d3_2);
        return;
    }
    if (hurt()) {
        f_0C41EC();
        return;
    }
    stand();
    tick();
    f_0C3330();
}

// P1 0x0C39F4..0x0C3A09, state
void CampaignActor::f_0C39F4(u32 d2, u32 d3) {
    anim(0xC255CU, 0x100U);
    set(0xC3A0AU);
    f_0C3A0A(d2, d3);
}

// P1 0x0C3A0A..0x0C3A9B, state
void CampaignActor::f_0C3A0A(u32 d2, u32 d3) {
    u8 d0{};
    u32 d2_2{};
    u32 d2_3{};
    u32 d3_2{};
    u8 d0_2{};
    if (!f_0C34A2().carry) {
        f_0C38E0(d2, d3);
        return;
    }
    if (byte(0x93U) == 0U) {
        if (f_0C35EC()) {
            f_0C37D6(d3);
            return;
        }
    }
    const auto got = f_0C3512(d2);
    d0 = got.d0;
    d2_2 = got.d2;
    if (d0 != 1U) {
        if (d0 == 2U) {
            if (f_0C3576(d2_2, d3)) goto at_0C3728;
        }
        if (f_0C35BA()) {
            byte(0x93U) = 0U;
            byte(0x92U) = 0U;
            if (!f_0C34E6().carry) goto at_0C3728;
        }
        if (hurt()) {
            f_0C41EC();
            return;
        }
        if (f_0C36CC()) {
            anim(0xC2ED2U, 0x100U);
            set(0xC3778U);
            f_0C3778();
            return;
        }
        slide_surface();
        d2_3 = u32(was_x);
        d3_2 = u32(was_y);
        if (!bit(0x13U, 6U)) set(0xC3930U);
        d0_2 = f_0C368C(d2_3, d3_2);
        if (d0_2 == 1U) {
            f_0C365E();
            anim(0xC3116U, 0x100U);
            set(0xC3704U);
            f_0C3704();
            return;
        }
        if (d0_2 != 2U) {
            tick();
            f_0C3330();
            return;
        }
        byte(0x93U) = 0U;
        byte(0x92U) = 0U;
        anim(0xC2F86U, 0x100U);
        set(0xC3994U);
        f_0C3994();
        return;
    }
at_0C3728:
    anim(0xC2F86U, 0x100U);
    set(0xC373EU);
    f_0C373E();
}

// P1 0x0C3E54..0x0C3E89, state
void CampaignActor::f_0C3E54() {
    if (!f_0C3560()) {
        anim(0xC26F8U, 0x100U);
    } else {
        anim(0xC27D8U, 0x100U);
    }
    f_0C3380(0U, 0U);
    set(0xC3E8AU);
    f_0C3E8A();
}

// P1 0x0C3E8A..0x0C3EB5, state
void CampaignActor::f_0C3E8A() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    if (!f_0C3628(0U, 0U).carry) {
        anim(0xC31BCU, 0x100U);
        set(0xC3F34U);
        f_0C3F34();
        return;
    }
    stand();
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC3F92U);
    f_0C3330();
}

// P1 0x0C3EC0..0x0C3EE3, state
void CampaignActor::f_0C3EC0() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    stand();
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC3E54U);
    f_0C3330();
}

// P1 0x0C3EFA..0x0C3F1D, state
void CampaignActor::f_0C3EFA() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    stand();
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC3F92U);
    f_0C3330();
}

// P1 0x0C3F34..0x0C3F57, state
void CampaignActor::f_0C3F34() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    stand();
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC3F92U);
    f_0C3330();
}

// P1 0x0C3F6E..0x0C3F91, state
void CampaignActor::f_0C3F6E() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    stand();
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC3F92U);
    f_0C3330();
}

// P1 0x0C3F92..0x0C3FBF, state
void CampaignActor::f_0C3F92() {
    if (!f_0C34E6().carry) {
        anim(0xC2F86U, 0x100U);
        set(0xC3EFAU);
        f_0C3EFA();
        return;
    }
    word(0x88U, u16(difficulty(0xF7960U)));
    anim(0xC2630U, 0x100U);
    set(0xC3FC0U);
    f_0C3FC0();
}

// P1 0x0C3FC0..0x0C3FF1, state
void CampaignActor::f_0C3FC0() {
    if (f_0C3632()) {
        f_0C3456();
        set(0xC3EC0U);
        f_0C3EC0();
        return;
    }
    if (!f_0C3628(0U, 0U).carry) {
        anim(0xC31BCU, 0x100U);
        set(0xC3F34U);
        f_0C3F34();
        return;
    }
    if (hurt()) {
        f_0C41EC();
        return;
    }
    if (f_0C36CC()) {
        anim(0xC2ED2U, 0x100U);
        set(0xC3F6EU);
        f_0C3F6E();
        return;
    }
    stand();
    tick();
    f_0C3330();
}

// P1 0x0C400C..0x0C402F, state
void CampaignActor::f_0C400C() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    refresh();
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC4076U);
    f_0C3330();
}

// P1 0x0C4030..0x0C4049, state
void CampaignActor::f_0C4030() {
    anim(0xC26A0U, 0x100U);
    f_0C34C6();
    set(0xC404AU);
    f_0C404A();
}

// P1 0x0C404A..0x0C4075, state
void CampaignActor::f_0C404A() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    collide_surface();
    lng(0x34U, lng(0x34U) - 0x8000U);
    if (!tick()) {
        f_0C3330();
        return;
    }
    set(0xC4076U);
    f_0C3330();
}

// P1 0x0C4076..0x0C408B, state
void CampaignActor::f_0C4076() {
    anim(0xC255CU, 0x100U);
    set(0xC408CU);
    f_0C408C();
}

// P1 0x0C408C..0x0C40E5, state
void CampaignActor::f_0C408C() {
    if (hurt()) {
        f_0C41EC();
        return;
    }
    slide_surface();
    const auto d2 = u32(was_x);
    const auto d3 = u32(was_y);
    if (!bit(0x13U, 6U)) set(0xC4030U);
    const u8 d0 = f_0C368C(d2, d3);
    if (d0 == 1U) {
        f_0C365E();
        anim(0xC3116U, 0x100U);
        set(0xC400CU);
        f_0C400C();
        return;
    }
    if (d0 == 2U) {
        f_0C3F92();
        return;
    }
    tick();
    const auto v = u16(word(0x28U) - word(0x8EU));
    if ((s16(v) >= 0 ? v : u16(0U - v)) < word(0x74U)) {
        f_0C3330();
        return;
    }
    set(0xC3F92U);
    f_0C3330();
}

// P1 0x0C40E6..0x0C4177, routine
void CampaignActor::f_0C40E6(u8 d0) {
    byte(0x91U) = d0;
    spawn(0xC450EU, 0x1DU);
    f_0C3350();
    f_0C336A();
    f_0C33BC();
    f_0C3380(0U, 0U);
    palette(0x9FU, 0U);
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    word(0x4EU, 1U);
    snap_to_floor();
    byte(0x90U) = 0U;
    lng(0x50U, 0xC240AU);
    byte(0x92U) = 0U;
    byte(0x97U) = 0U;
    byte(0x98U) = 0U;
    anim(0xC2552U, 0x100U);
    stand();
    tick();
    if (sword(0x3CU) >= 0xA0) return;
    byte(0x13U) |= 1U;
}

// P1 0x0C4178..0x0C4193, state
void CampaignActor::f_0C4178() {
    f_0C40E6(u8(0U));
    word(0x72U, word(0x6CU));
    f_0C41D2(word(0x6EU));
    set(0xC39F4U);
}

// P1 0x0C41AA..0x0C41D1, state
void CampaignActor::f_0C41AA() {
    f_0C40E6(u8(2U));
    word(0x8EU, word(0x28U));
    word(0x72U, word(0x6CU));
    word(0x74U, word(0x6EU));
    f_0C41D2(word(0x70U));
    set(0xC4076U);
}

// P1 0x0C41D2..0x0C41DB, routine
void CampaignActor::f_0C41D2(u16 d0) {
    lng(0x76U, r32(s16(d0 << 2) + 0xC41DCU));
}

// P1 0x0C41EC..0x0C422D, routine
void CampaignActor::f_0C41EC() {
    stand();
    tick();
    const auto got = spawn(0xC422EU, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0xFFF7U, 0x1DU);
    byte(0x14U) |= 0x80U;
    word(0x4EU, 0U);
    react();
}

// P1 0x0C422E..0x0C426F, state
void CampaignActor::f_0C422E() {
    palette(0x9FU, 0U);
    anim(0xC32BEU, 0x100U);
    lng(0x30U, !bit(0x13U, 0U) ? 0x8000U : 0xFFFF8000U);
    lng(0x34U, 0x48000U);
    set(0xC4270U);
    f_0C4270();
}

// P1 0x0C4270..0x0C42C3, state
void CampaignActor::f_0C4270() {
    collide_surface();
    if (offscreen(0xC23F2U)) {
        leave();
        return;
    }
    if (!bit(0x13U, 6U)) {
        lng(0x34U, lng(0x34U) - 0xA000U);
        tick();
        return;
    }
    byte(0x14U) |= 8U;
    const auto d0 = u32(s32(0U - lng(0x34U)) >> 1);
    if (d0 < 0x14000U) {
        leave();
        return;
    }
    lng(0x34U, d0);
    tick();
}

// P1 0x0C42C4..0x0C4351, state
void CampaignActor::f_0C42C4(u32 d3) {
    palette(0x22U, 0U);
    palette(0x178U, 0U);
    palette(0x179U, 0U);
    byte(0x13U) |= 0x20U;
    anim(0xC3320U, 0x100U);
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    sound(0x10FFU);
    lng(0x50U, 0xC246AU);
    const auto got = difficulty(0xF7918U);
    const auto d0 = u16(got);
    const auto d2 = u32(difficulty_mask());
    lng(0x30U, u32(s16(d0)) << 8);
    if (!bit(0x13U, 0U)) lng(0x30U, 0U - lng(0x30U));
    lng(0x7AU, 0xC24A6U);
    set(0xC4352U);
    f_0C4352(d2, d3);
}

// P1 0x0C4352..0x0C43CF, state
void CampaignActor::f_0C4352(u32 d2, u32 d3) {
    if (!surface_at(0U, 3U, d2, d3)) {
        collide_surface();
        if (offscreen(0xC23EAU)) {
            leave();
            return;
        }
        if (!bit(0x14U, 0U) && !bit(0x13U, 6U)) {
            if (u16(u32(strike(lng(0x7AU)).hit_class)) == 0U) {
                lng(0x7AU, 0xC24B6U);
                tick();
                return;
            }
        }
    }
    const auto got = spawn(0x52C8U, 0x2CU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        leave();
        return;
    }
    inherit(a0, 0U, 0U);
    leave();
}

// P1 0x0C450E..0x0C4531, state
void CampaignActor::f_0C450E() {
    f_003076(u16(0U), u16(0U));
    const auto v = r32(lng(0xCU) + 0x76U);
    lng(0x50U, v);
    if (v == 0U) {
        leave();
        return;
    }
    word(0x4EU, 1U);
    set(0xC4532U);
    f_0C4532();
}

// P1 0x0C4532..0x0C45A1, state
void CampaignActor::f_0C4532() {
    if (r16(lng(0xCU) + 0x4EU) == 0U) {
        leave();
        return;
    }
    f_002FAA();
    refresh();
    const auto a0 = lng(0xCU);
    w8(a0 + 0x98U, 0U);
    if (r8(a0 + 0x90U) != 0U) {
        byte(0x58U) = 0U;
        return;
    }
    if (!hurt()) {
        byte(0x58U) = 0U;
        return;
    }
    word(0x4EU, 1U);
    byte(0x14U) &= 0x7FU;
    const auto v = u8(byte(0x59U) + 1U);
    if (((!bit(0x13U, 0U) ? v : v + 8U) & 0xFU) > 2U) {
        byte(0x58U) = 0U;
        return;
    }
    w8(lng(0xCU) + 0x98U, 0xFFU);
    byte(0x58U) = 0U;
}

// P1 0x0C51FC..0x0C5223, routine
void CampaignActor::f_0C51FC() {
    const auto a0 = u32(spawn(0x87BE8U, 0U).a0);
    w16(a0 + 0x6CU, 0xFFFFU);
    w32(a0 + 0x28U, 0xA00000U);
    w32(a0 + 0x2CU, 0x1FF0000U);
}

// P1 0x0C5224..0x0C527F, routine
bool CampaignActor::f_0C5224() {
    w8(0x10E7F7U, 0U);
    if (byte(0x70U) == 0xFFU) return true;
    const auto v = u32(byte(0x70U));
    byte(0x70U) = u8(v - 1U);
    if (u8(v) != 1U) return false;
    const auto a1 = lng(0x6CU);
    byte(0x70U) = r8(a1);
    if (byte(0x70U) == 0xFFU) {
        byte(0x71U) = 0U;
        w8(0x10E7F6U, 0U);
        w8(0x10E7F7U, 0U);
        return false;
    }
    byte(0x71U) = r8(a1 + 1U);
    w8(0x10E7F6U, r8(a1 + 2U));
    w8(0x10E7F7U, r8(a1 + 3U));
    lng(0x6CU, lng(0x6CU) + 4U);
    return false;
}

// P1 0x0C528C..0x0C5379, routine
void CampaignActor::f_0C528C() {
    restart(0x101494U, 0x92C12U);
    w16(0x101500U, 0U);
    w16(0x101502U, 0U);
    w8(0x10C312U, 0xFFU);
    w8(0x10C35DU, 0U);
    w8(0x10C35EU, 0U);
    free_children();
    f_09283E();
    f_09F1B6(u8(0U));
    f_09F1B6(u8(1U));
    f_000DAE();
    f_00171A();
    f_085EC8();
    f_07905C();
    f_085E56(0x7902EU);
    scene_sprites(0xC4732U);
    scene_camera(0xC47B4U);
    w32(0x10C360U, 0U);
    f_08FEE4(0xC4724U);
    f_09F0B4();
    f_077B46();
    f_05D8FA();
    f_0873C8();
    w8(0x10C35DU, 0U);
    w8(0x10C35EU, 0U);
    w32(0x10C314U, 0x8ED2CU);
    w32(0x10C318U, 0x8ED2CU);
    f_092980();
    f_085F4E(u16(0U), u16(0U), u16(0U), u8(1U));
    f_0C51FC();
    f_09F1A4(u8(0U), 0xC5280U);
    w8(0x10C312U, 0U);
}

// P1 0x0C537A..0x0C5381, state
void CampaignActor::f_0C537A() {
    set(0xC5382U);
}

// P1 0x0C5382..0x0C5417, state
void CampaignActor::f_0C5382() {
    f_0C528C();
    f_002750();
    sound(0x2EU);
    byte(0x70U) = 1U;
    byte(0x71U) = 0U;
    lng(0x6CU, 0xC4866U);
    w8(0x10E7F6U, 0U);
    w8(0x10E7F7U, 0U);
    spawn(0xC56EEU, 0U);
    spawn(0xC554CU, 0U);
    spawn(0xC558CU, 0U);
    spawn(0xC55CCU, 0U);
    spawn(0xC560CU, 0U);
    spawn(0xC5774U, 0U);
    set(0xC5418U);
    f_0C5418();
}

// P1 0x0CBA62..0x0CBA87, routine
void CampaignActor::f_0CBA62(u8 d0, u32 a0) {
    u32 a0_2{};
    if ((d0 & 1U) == 0U) {
        a0_2 = a0;
    } else {
        bcd_add(a0, 0x10E872U);
        const auto a0_3 = u32(a0);
        a0_2 = a0_3;
    }
    if ((d0 & 2U) == 0U) return;
    bcd_add(a0_2, 0x10E87CU);
}

// P1 0x0CBAA6..0x0CBAC3, routine
void CampaignActor::f_0CBAA6(u8 d0) {
    w32(d0 != 0U ? 0x10E878U : 0x10E86EU, 0U);
}

// P1 0x0CBBE0..0x0CBBED, routine
u16 CampaignActor::f_0CBBE0(u16 d0, u32 a0, u32 a1) {
    u16 d0_2{};
    if (d0 < 1U) {
        d0_2 = u16(d0 - 1U);
    } else {
        u32 a0_2 = a0;
        u32 a1_2 = a1;
        auto d0_3 = u16(d0 - 1U);
        while (ok) {
            w8(a1_2, r8(a0_2));
            if (u16(d0_3 - 1U) == 0xFFFFU) {
                d0_2 = u16(d0_3 - 1U);
                break;
            }
            a0_2 = a0_2 + 1U;
            a1_2 = a1_2 + 1U;
            d0_3 = u16(d0_3 - 1U);
        }
    }
    return d0_2;
}

// P1 0x0CBBEE..0x0CBC0B, routine
bool CampaignActor::f_0CBBEE(u16 d0, u32 a0, u32 a1) {
    if (d0 < 1U) return true;
    u32 a0_2 = a0;
    u32 a1_2 = a1;
    auto d0_2 = u16(d0 - 1U);
    while (ok) {
        if (r8(a0_2) != r8(a1_2)) return false;
        if (u16(d0_2 - 1U) == 0xFFFFU) break;
        a0_2 = a0_2 + 1U;
        a1_2 = a1_2 + 1U;
        d0_2 = u16(d0_2 - 1U);
    }
    return true;
}

// P1 0x0CBC5A..0x0CBC65, routine
auto CampaignActor::f_0CBC5A(u32 a0) -> R0CBC5A {
    if (s8(r8(a0 + 7U)) > 3) {
        fail("trap");
        return {};
    }
    const auto d3 = r32(a0);
    u32 a1 = 0x10F00AU;
    auto d1 = u16(1U);
    auto d0 = u16(1U);
    u16 d0_2{};
    while (ok) {
        const auto d4 = r32(a1);
        d0_2 = d3 >= d4 ? d0 : u16(d1 + 1U);
        if (d3 > d4) break;
        if ((d3 >= d4 && d1 == 0xAU) || s16(d1 + 1U) > 0xA) return {u16(0xFFFFU), u16(0xFFFFU)};
        a1 = a1 + 0xAU;
        d1 = u16(d1 + 1U);
        d0 = d0_2;
    }
    if (s8(r8(a0 + 7U)) > 3) {
        fail("trap");
        return {};
    }
    u16 d0_3{};
    u16 d1_2{};
    if (a0 != 0x10E86EU || r8(0x10E86DU) == 0U) {
        d0_3 = d0_2;
        d1_2 = u16(d1 - 1U);
    } else if (r32(a0) >= r32(0x10E878U)) {
        d0_3 = d0_2;
        d1_2 = u16(d1 - 1U);
    } else {
        d0_3 = u16(d0_2 + 1U);
        d1_2 = u16(d1 - 1U + 1U);
    }
    const auto flag = a0 != 0x10E878U || r8(0x10E86CU) == 0U || peek32(a0) >= r32(0x10E86EU);
    return {flag ? d0_3 : u16(d0_3 + 1U), flag ? d1_2 : u16(d1_2 + 1U)};
}

// P1 0x0CBD2E..0x0CBD39, routine
u16 CampaignActor::f_0CBD2E(u32 a0) {
    if (s8(r8(a0 + 7U)) > 3) {
        fail("trap");
        return {};
    }
    const auto d3 = r32(a0);
    u32 a1 = 0x10F00AU;
    auto d1 = u16(1U);
    auto d0 = u16(1U);
    u16 d0_2{};
    while (ok) {
        const auto d4 = r32(a1);
        d0_2 = d3 >= d4 ? d0 : u16(d1 + 1U);
        if (d3 > d4) break;
        if ((d3 >= d4 && d1 == 0xAU) || s16(d1 + 1U) > 0xA) return u16(0xFFFFU);
        a1 = a1 + 0xAU;
        d1 = u16(d1 + 1U);
        d0 = d0_2;
    }
    return d0_2;
}

// P1 0x0CBD98..0x0CBDA3, routine
u16 CampaignActor::f_0CBD98(u32 a0) {
    if (s8(r8(a0 + 7U)) > 3) {
        fail("trap");
        return {};
    }
    const u16 d0 = f_0CBD2E(a0);
    if (d0 > 0xAU) return d0;
    if (s16(d0) > 0xA) {
        fail("trap");
        return {};
    }
    auto d1 = u16(0xAU);
    while (ok) {
        f_0CBE1C(d1);
        if (d1 == d0) break;
        d1 = u16(d1 - 1U);
    }
    return f_0CBBE0(u16(0xAU), a0, s16(u16(d0 - 1U) * 0xAU) + 0x10F00AU);
}

// P1 0x0CBE1C..0x0CBE47, routine
void CampaignActor::f_0CBE1C(u16 d1) {
    if (s16(d1) > 0xA) return;
    if (s16(d1 - 1U) < 0) return;
    const auto v = u32(s16(u16(d1 - 1U) * 0xAU));
    f_0CBBE0(u16(0xAU), v + 0x10F000U, v + 0x10F00AU);
}

// P1 0x0CBF16..0x0CBF59, state
void CampaignActor::f_0CBF16() {
    f_0CBFC2();
    const auto a0 = u32(spawn(0xCC18AU, 0x1DU).a0);
    place(a0, 0xA0U, 0xFF80U);
    word(0x6CU, 0x5AU);
    word(0x74U, 0U);
    word(0x6EU, 0U);
    word(0x70U, 0U);
    byte(0x76U) = 0U;
    word(0x72U, 1U);
    set(0xCBF5AU);
    f_0CBF5A();
}

// P1 0x0CBF5A..0x0CBFA9, state
void CampaignActor::f_0CBF5A() {
    if (byte(0x76U) == 0U) return;
    f_0CC15C();
    const auto v = u32(word(0x72U));
    word(0x72U, v - 1U);
    if (u16(v) >= 1U) return;
    word(0x72U, 0U);
    word(0x70U, word(0x70U) + 1U);
    if (word(0x70U) > 1U) {
        if (word(0x6EU) != 9U) word(0x6EU, word(0x6EU) + 1U);
        word(0x70U, 0U);
    }
    f_0CC046(word(0x6EU));
    if (word(0x6EU) != 9U) {
        f_0CBFAA();
        return;
    }
    set(0xCBFAAU);
    f_0CBFAA();
}

// P1 0x0CBFAA..0x0CBFC1, state
void CampaignActor::f_0CBFAA() {
    const auto v = u32(word(0x6CU));
    word(0x6CU, v - 1U);
    if (u16(v) != 1U) return;
    w8(lng(0xCU) + 0x5EU, 0xFFU);
    leave();
}

// P1 0x0CBFC2..0x0CC045, routine
void CampaignActor::f_0CBFC2() {
    f_085EC8();
    f_000DAE();
    f_00171A();
    f_085EC8();
    f_07905C();
    f_085E56(0x7902EU);
    scene_sprites(0xCBAC4U);
    scene_camera(0xCBAD4U);
    f_09F0B4();
    f_077B46();
    f_05D8FA();
    f_0873C8();
    w8(0x10C35DU, 0U);
    w8(0x10C35EU, 0U);
    w32(0x10C314U, 0x8ED2CU);
    w32(0x10C318U, 0x8ED2CU);
    f_092980();
    f_085F4E(u16(0U), u16(0U), u16(0U), u8(8U));
}

// P1 0x0CC046..0x0CC0EF, routine
void CampaignActor::f_0CC046(u16 d0) {
    const u16 d0_2 = f_0CC0F0(d0);
    const auto v = u16(d0_2 - 1U + (d0_2 - 1U));
    const auto a0 = r32(s16(v + v) + 0xCBB56U);
    const auto got = f_0798FE(u16(d0 * 2U + 0x70A8U), u16(0x441U), r8(a0), a0 + 1U);
    const u16 d0_3 = got.d0;
    const u32 a0_2 = got.a0;
    const auto got_2 = f_0798FE(u16(d0_3 + 1U), u16(3U), r8(a0_2), a0_2 + 1U);
    const u16 d0_4 = got_2.d0;
    const u32 a0_3 = got_2.a0;
    const auto got_3 = f_0798FE(d0_4, u16(3U), r8(a0_3), a0_3 + 1U);
    const u16 d0_5 = got_3.d0;
    const u32 a0_4 = got_3.a0;
    f_0798FE(d0_5, u16(3U), r8(a0_4), a0_4 + 1U);
    f_078BF2(u16(d0 * 2U + 0x7168U), u16(0x441U), u8(0U), u16(8U), s16(d0 * 0xAU) + 0x10F00AU, 0x798FEU);
    u32 a0_5 = s16(d0 * 0xAU) + 0x10F00EU;
    auto d0_6 = u16(d0 * 2U + 0x73A8U);
    auto d7 = u16(2U);
    while (ok) {
        const auto got_4 = f_0798FE(d0_6, u16(0x441U), r8(a0_5), a0_5 + 1U);
        const u16 d0_7 = got_4.d0;
        const u32 a0_6 = got_4.a0;
        if (u16(d7 - 1U) == 0xFFFFU) break;
        a0_5 = a0_6;
        d0_6 = d0_7;
        d7 = u16(d7 - 1U);
    }
}

// P1 0x0CC0F0..0x0CC0F9, routine
u16 CampaignActor::f_0CC0F0(u16 d7) {
    if (s16(d7) >= 0xA) {
        fail("trap");
        return {};
    }
    const auto d3 = r32(s16(d7 * 0xAU) + 0x10F00AU);
    u32 a1 = 0x10F00AU;
    auto d1 = u16(1U);
    auto d0 = u16(1U);
    while (ok) {
        const u16 d0_2 = d3 >= r32(a1) ? d0 : u16(d1 + 1U);
        if (d1 == u16(d7 + 1U)) return d0_2;
        if (s16(d1 + 1U) > 0xA) break;
        a1 = a1 + 0xAU;
        d1 = u16(d1 + 1U);
        d0 = d0_2;
    }
    w16(1U, 1U);
    fail("trap");
    return {};
}

// P1 0x0CC15C..0x0CC189, routine
void CampaignActor::f_0CC15C() {
    const u16 d1 = f_079E10(u16(0x7085U), u16(0x441U), 0xCBBAEU);
    const u16 d1_2 = f_079E10(u16(0x71A5U), d1, 0xCBBB3U);
    f_079E10(u16(0x72C5U), d1_2, 0xCBBB8U);
}

// P1 0x0CC18A..0x0CC1D3, state
void CampaignActor::f_0CC18A() {
    const auto d0 = u8(rng());
    const auto v = u16(d0 & 1U);
    const auto v_2 = u16(v + v);
    anim(r32(s16(v_2 + v_2) + 0xCBBC0U), 0x100U);
    palette(0x35FU, 0U);
    word(0x64U, 0U);
    word(0x1EU, 0U);
    byte(0x1CU) = 0U;
    refresh();
    set(0xCC1D4U);
    f_0CC1D4();
}

// P1 0x0CC1D4..0x0CC1EF, state
void CampaignActor::f_0CC1D4() {
    const auto v = byte(0x1CU);
    byte(0x1CU) = u8(v + 0x10U);
    if (!carries<8>(v, 0x10U)) {
        f_0CC1F0();
        return;
    }
    byte(0x1CU) = 0xFFU;
    w8(lng(0xCU) + 0x76U, 0xFFU);
    set(0xCC1F0U);
    f_0CC1F0();
}

// P1 0x0CC1F0..0x0CC1F7, state
void CampaignActor::f_0CC1F0() {
    tick();
}

// P1 0x0CC1F8..0x0CC20F, routine
u32 CampaignActor::f_0CC1F8(u16 d0) {
    const auto a0 = u32(spawn(0xCC210U, 0x1DU).a0);
    w16(a0 + 0x74U, d0);
    return a0;
}

// P1 0x0CC210..0x0CC217, state
void CampaignActor::f_0CC210() {
    byte(0x82U) = 0xFFU;
    f_0CC21C();
}

// P1 0x0CC218..0x0CC21B, state
void CampaignActor::f_0CC218() {
    byte(0x82U) = 0U;
    f_0CC21C();
}

// P1 0x0CC21C..0x0CC279, routine
void CampaignActor::f_0CC21C() {
    const auto a0 = lng(0x70U);
    if (a0 - 4U == 0x10E86EU) w8(0x10E86CU, 0xFFU);
    if (a0 - 4U == 0x10E878U) w8(0x10E86DU, 0xFFU);
    word(0x76U, 0U);
    f_0CBBE0(u16(3U), 0xCC6B4U, lng(0x70U));
    f_0CC5F2();
    word(0x7AU, 0xFU);
    f_0786EC(u16(0x2004U));
    word(0x7EU, 0x258U);
    word(0x80U, 0x12CU);
    set(0xCC27AU);
    f_0CC27A();
}

// P1 0x0CC27A..0x0CC2F7, state
void CampaignActor::f_0CC27A() {
    u32 a0{};
    u8 v{};
    u8 d0{};
    u32 v_2{};
    u32 v_3{};
    u32 v_4{};
    u16 d7{};
    u32 a0_2{};
    if (r8(0x10C313U) == 0U) return;
    a0 = f_0CC654(word(0x6CU));
    v = r8(a0 + 3U);
    if ((v & 0x10U) == 0U) {
        if ((v & 0x20U) == 0U) {
            d0 = f_0CC616(word(0x6CU));
            if ((d0 & 8U) == 0U) {
                if ((d0 & 4U) != 0U) f_0CC5B4();
            } else {
                f_0CC570();
            }
        } else {
            f_0CC528();
        }
    } else if (f_0CC4B8()) goto at_0CC3D0;
    v_2 = u32(word(0x7AU));
    word(0x7AU, v_2 - 1U);
    if (u16(v_2) == 1U) word(0x7AU, 0xFU);
    v_3 = u32(word(0x7EU));
    word(0x7EU, v_3 - 1U);
    if (u16(v_3) != 1U) {
        v_4 = u32(word(0x80U));
        word(0x80U, v_4 - 1U);
        if (u16(v_4) != 1U) {
            f_0CC2F8();
            return;
        }
    }
at_0CC3D0:
    word(0x76U, 0xFFFFU);
    word(0x7AU, 0U);
    word(0x7CU, 0x3CU);
    d7 = u16(0U);
    while (ok) {
        a0_2 = r32(0xCC6BEU + s16(d7));
        if (a0_2 == 0U) break;
        if (f_0CBBEE(u16(3U), a0_2, lng(0x70U))) f_0CBBE0(u16(3U), 0xCC6B8U, lng(0x70U));
        d7 = u16(d7 + 4U);
    }
    f_078B4A(u16(word(0x6EU) + 0xA2U), u16(0xFFU), u16(8U), u16(2U), 0U);
    set(0xCC432U);
    f_0CC432();
}

// P1 0x0CC2F8..0x0CC3CF, routine
void CampaignActor::f_0CC2F8() {
    u16 d0{};
    if (byte(0x82U) != 0U) {
        d0 = word(0x74U);
    } else {
        const u16 d0_2 = f_0CBC5A(lng(0x70U) - 4U).d0;
        d0 = u16(d0_2 - 1U);
    }
    const auto v = u16(d0 + d0);
    const auto a0 = r32(s16(v + v) + 0xCBB56U);
    const auto got = f_0798FE(word(0x6EU), u16(0x441U), r8(a0), a0 + 1U);
    const u16 d0_3 = got.d0;
    const u32 a0_2 = got.a0;
    const auto got_2 = f_0798FE(u16(d0_3 + 1U), u16(3U), r8(a0_2), a0_2 + 1U);
    const u16 d0_4 = got_2.d0;
    const u32 a0_3 = got_2.a0;
    const auto got_3 = f_0798FE(d0_4, u16(3U), r8(a0_3), a0_3 + 1U);
    const u16 d0_5 = got_3.d0;
    const u32 a0_4 = got_3.a0;
    f_0798FE(d0_5, u16(3U), r8(a0_4), a0_4 + 1U);
    auto a0_5 = lng(0x70U);
    auto d7 = u16(0U);
    auto d1 = u16(0x441U);
    auto d0_6 = u16(word(0x6EU) + 0xA0U);
    while (ok) {
        u16 d7_4{};
        u32 a0_7{};
        u16 d1_3{};
        u16 d0_10{};
        if (d7 != word(0x76U) || sword(0x7AU) > 7) {
            u16 d1_2{};
            u16 d0_7{};
            u8 d2{};
            u16 d7_2{};
            if (d7 != 3U) {
                d1_2 = d1;
                d0_7 = d0_6;
                d2 = r8(a0_5);
                d7_2 = d7;
            } else {
                if (word(0x76U) == 3U) {
                    f_0798FE(d0_6, d1, r8(0xCC6B1U), 0xCC6B2U);
                    return;
                }
                const auto got_4 = f_078B4A(d0_6, u16(0xFFU), u16(2U), u16(2U), d7);
                const u16 d0_8 = got_4.d0;
                const auto d2_2 = u8(got_4.d2);
                const u16 d7_3 = got_4.d7;
                d1_2 = u16(0xFFU);
                d0_7 = d0_8;
                d2 = d2_2;
                d7_2 = d7_3;
            }
            const auto got_5 = f_0798FE(d0_7, d1_2, d2, a0_5 + 1U);
            const u16 d0_9 = got_5.d0;
            const u32 a0_6 = got_5.a0;
            d7_4 = d7_2;
            a0_7 = a0_6;
            d1_3 = d1_2;
            d0_10 = d0_9;
        } else {
            f_0798FE(d0_6, d1, r8(0xCC6BCU), 0xCC6BDU);
            d7_4 = d7;
            a0_7 = a0_5 + 1U;
            d1_3 = d1;
            d0_10 = u16(d0_6 + 0x40U);
        }
        if (s16(d7_4 + 1U) > 3) break;
        a0_5 = a0_7;
        d7 = u16(d7_4 + 1U);
        d1 = d1_3;
        d0_6 = d0_10;
    }
}

// P1 0x0CC432..0x0CC47B, state
void CampaignActor::f_0CC432() {
    word(0x7CU, word(0x7CU) - 1U);
    if (sword(0x7CU) <= 0x24) {
        f_0CC2F8();
        set(0xCC47CU);
        f_0CC47C();
        return;
    }
    word(0x7AU, word(0x7AU) + 1U);
    if (sword(0x7AU) >= 6) word(0x7AU, 0U);
    if (sword(0x7AU) >= 4) {
        f_078B4A(word(0x6EU), u16(0xFFU), u16(0xBU), u16(2U), 0U);
        return;
    }
    f_0CC2F8();
}

// P1 0x0CC47C..0x0CC4B7, state
void CampaignActor::f_0CC47C() {
    const auto v = u32(word(0x7CU));
    word(0x7CU, v - 1U);
    if (u16(v) >= 1U) return;
    w8(lng(0xCU) + 0x5EU, 0xFFU);
    const auto a0 = lng(0x70U);
    if (a0 - 4U == 0x10E86EU) w8(0x10E86CU, 0U);
    if (a0 - 4U != 0x10E878U) {
        leave();
        return;
    }
    w8(0x10E86DU, 0U);
    leave();
}

// P1 0x0CC4B8..0x0CC527, routine
bool CampaignActor::f_0CC4B8() {
    word(0x7AU, 0xFU);
    word(0x80U, 0x12CU);
    if (r8(sword(0x78U) + 0xCC692U) == 0x7FU) {
        word(0x78U, 0U);
        w8(lng(0x70U) + sword(0x76U), r8(0xCC692U));
        return true;
    }
    word(0x76U, word(0x76U) + 1U);
    if (sword(0x76U) > 3) return true;
    if (word(0x76U) == 3U) return false;
    const auto v = u32(word(0x76U));
    if (u16(v) != 0U) {
        const auto a3 = lng(0x70U);
        const auto v_2 = u16(v - 1U);
        w8(a3 + 1U + s16(v_2), r8(a3 + s16(v_2)));
    }
    f_0CC5F2();
    return false;
}

// P1 0x0CC528..0x0CC56F, routine
void CampaignActor::f_0CC528() {
    word(0x7AU, 0xFU);
    word(0x80U, 0x12CU);
    if (word(0x76U) != 3U) w8(lng(0x70U) + sword(0x76U), r8(0xCC692U));
    const auto v = u32(word(0x76U));
    word(0x76U, v - 1U);
    if (u16(v) >= 1U) {
        f_0CC5F2();
        return;
    }
    word(0x76U, 0U);
    w8(lng(0x70U) + sword(0x76U), r8(0xCC693U));
    f_0CC5F2();
}

// P1 0x0CC570..0x0CC5B3, routine
void CampaignActor::f_0CC570() {
    if (word(0x76U) == 3U) return;
    word(0x7AU, 0xFU);
    word(0x80U, 0x12CU);
    word(0x78U, word(0x78U) + 1U);
    const auto v = word(0x78U);
    u16 d7{};
    if (r8(s16(v) + 0xCC692U) != 0U) {
        d7 = v;
    } else {
        word(0x78U, 0U);
        d7 = u16(0U);
    }
    w8(lng(0x70U) + sword(0x76U), r8(s16(d7) + 0xCC692U));
}

// P1 0x0CC5B4..0x0CC5F1, routine
void CampaignActor::f_0CC5B4() {
    if (word(0x76U) == 3U) return;
    word(0x7AU, 0xFU);
    word(0x80U, 0x12CU);
    const auto v = u32(word(0x78U));
    word(0x78U, v - 1U);
    if (u16(v) >= 1U) {
        w8(lng(0x70U) + sword(0x76U), r8(sword(0x78U) + 0xCC692U));
        return;
    }
    word(0x78U, 0x1FU);
    w8(lng(0x70U) + sword(0x76U), r8(sword(0x78U) + 0xCC692U));
}

// P1 0x0CC5F2..0x0CC615, routine
void CampaignActor::f_0CC5F2() {
    const auto v = r8(lng(0x70U) + sword(0x76U));
    auto d6 = u16(0U);
    while (ok) {
        if (v == r8(0xCC692U + s16(d6))) break;
        d6 = u16(d6 + 1U);
    }
    word(0x78U, d6);
}

// P1 0x0CC616..0x0CC61F, routine
u8 CampaignActor::f_0CC616(u16 d0) {
    if (s16(d0) > 1) {
        fail("trap");
        return {};
    }
    if (d0 != 0U) return r8(0x106526U);
    return r8(0x106520U);
}

// P1 0x0CC654..0x0CC65D, routine
u32 CampaignActor::f_0CC654(u16 d0) {
    if (s16(d0) > 1) {
        fail("trap");
        return {};
    }
    if (d0 != 0U) return 0x106522U;
    return 0x10651CU;
}

// P1 0x0CE446..0x0CE471, state
void CampaignActor::f_0CE446() {
    byte(0x76U) = 0xFFU;
    byte(0x77U) = 0xFFU;
    anim(0xB8E44U, 0x100U);
    palette(0x37CU, 0U);
    word(0x74U, 0x1EU);
    f_0CE472();
}

// P1 0x0CE472..0x0CE49D, routine
void CampaignActor::f_0CE472() {
    refresh();
    if ((r8(lng(0xCU) + 0x13U) & 1U) != 0U) byte(0x13U) |= 1U;
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    set(0xCE49EU);
    f_0CE49E();
}

// P1 0x0CE49E..0x0CE4AD, state
void CampaignActor::f_0CE49E() {
    if (byte(0x77U) != 0U) {
        f_0CE4C0();
        return;
    }
    const auto v = u32(word(0x74U));
    word(0x74U, v - 1U);
    if (u16(v) != 1U) {
        f_0CE4C0();
        return;
    }
    f_0CE4AE();
}

// P1 0x0CE4AE..0x0CE4BF, routine
void CampaignActor::f_0CE4AE() {
    byte(0x14U) |= 8U;
    word(0x74U, 4U);
    set(0xCE4C4U);
    f_0CE4C0();
}

// P1 0x0CE4C0..0x0CE4C3, routine
void CampaignActor::f_0CE4C0() {
    f_0CE4D2();
}

// P1 0x0CE4C4..0x0CE4D1, state
void CampaignActor::f_0CE4C4() {
    const auto v = u32(word(0x74U));
    word(0x74U, v - 1U);
    if (u16(v) != 1U) {
        f_0CE4D2();
        return;
    }
    leave();
}

// P1 0x0CE4D2..0x0CE56B, routine
void CampaignActor::f_0CE4D2() {
    const auto d7 = lng(0x6CU);
    if (s32(d7) < 0) {
        const auto v = lng(0x30U) + d7;
        lng(0x30U, v);
        if (s32(v) < 0) {
            lng(0x6CU, 0U);
            lng(0x30U, 0U);
        }
    } else {
        const auto v_2 = lng(0x30U) + d7;
        lng(0x30U, v_2);
        if (s32(v_2) >= 0) {
            lng(0x6CU, 0U);
            lng(0x30U, 0U);
        }
    }
    const auto d7_2 = lng(0x70U);
    if (s32(d7_2) < 0) {
        const auto v_3 = lng(0x34U) + d7_2;
        lng(0x34U, v_3);
        if (s32(v_3) < 0) {
            lng(0x70U, 0U);
            lng(0x34U, 0U);
        }
    } else {
        const auto v_4 = lng(0x34U) + d7_2;
        lng(0x34U, v_4);
        if (s32(v_4) >= 0) {
            lng(0x70U, 0U);
            lng(0x34U, 0U);
        }
    }
    if (byte(0x77U) == 0U && !bit(0x14U, 3U) && lng(0x30U) == 0U && lng(0x34U) == 0U) {
        f_0CE4AE();
        return;
    }
    advance();
    const auto carry = tick();
    if (!carry || byte(0x76U) == 0U) return;
    leave();
}

// P1 0x0CE56C..0x0CE5D3, state
void CampaignActor::f_0CE56C() {
    byte(0x76U) = 0xFFU;
    byte(0x77U) = 0xFFU;
    anim(0xCD284U, 0x100U);
    if (f_05E6BA()) {
        palette(0xF1U, 0U);
        word(0x74U, 0x12CU);
        f_0CE472();
        return;
    }
    if (!f_05E6D0()) {
        palette(0xF1U, 0U);
        word(0x74U, 0x12CU);
        f_0CE472();
        return;
    }
    palette(0x170U, 0U);
    word(0x74U, 0x12CU);
    f_0CE472();
}

// P1 0x0CE5D4..0x0CE61B, routine
void CampaignActor::f_0CE5D4(u16 d0, u16 d1) {
    const auto a0 = u32(spawn(0xCE446U, 0x2CU, 0x1013ECU).a0);
    const auto d0_2 = lng(0x30U);
    w32(a0 + 0x6CU, u32(s32(d0_2) >> 5));
    w32(a0 + 0x30U, 0U - d0_2);
    const auto d0_3 = lng(0x34U);
    w32(a0 + 0x70U, u32(s32(d0_3) >> 5));
    w32(a0 + 0x34U, 0U - d0_3);
    place(a0, d0, d1);
}

// P1 0x0CF166..0x0CF173, state
void CampaignActor::f_0CF166() {
    if (word(0x70U) < word(0x6EU)) {
        fail("trap");
        return;
    }
    word(0x4EU, u16(difficulty(0xF79B4U)));
    word(0x92U, u16(difficulty(0xF79F6U)));
    word(0x94U, u16(difficulty(0xF7A38U)));
    word(0x96U, u16(difficulty(0xF7A7AU)));
    lng(0x50U, 0xCE684U);
    registry(0xCE690U);
    palette(0x24U, 0U);
    flash_palette(0x30BU);
    word(0x78U, 0U);
    byte(0x9DU) = 0U;
    byte(0x9EU) = 0U;
    byte(0xA1U) = 0U;
    word(0x64U, 0x8800U);
    word(0x1EU, 0x8800U);
    snap_to_floor();
    refresh();
    if (sword(0x3CU) >= 0xA0) {
        water_wake(3U);
        f_0CF23E();
        return;
    }
    byte(0x13U) |= 1U;
    water_wake(3U);
    f_0CF23E();
}

// P1 0x0CF23E..0x0CF2BF, routine
void CampaignActor::f_0CF23E() {
    lng(0x60U, 0U);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    collide_surface();
    if (f_003704()) {
        lng(0x60U, 0U);
        lng(0x30U, 0U);
        lng(0x34U, 0U);
        byte(0x9DU) = 0xFFU;
        anim(0xCE978U, 0x100U);
        set(0xCF2C0U);
        f_0CF2C0();
        return;
    }
    lng(0x60U, 0U);
    f_0CFFDE();
    if (!f_0CFF94()) {
        sound(0x1072U);
        set(0xCF39CU);
        f_08755E(u16(0x18U), u16(0xFFF8U), u16(0x5CU));
        return;
    }
    byte(0x9FU) = 0U;
    set(0xCF5F2U);
    f_08755E(u16(0x18U), u16(0xFFF8U), u16(0x5CU));
}

// P1 0x0CF2C0..0x0CF39B, state
void CampaignActor::f_0CF2C0() {
    if (byte(0x9EU) != 0U) {
        hurt();
    } else {
        if (hurt()) {
            lng(0x80U, lng(0x20U));
            if (f_003658()) {
                byte(0x9EU) = 0xFFU;
                anim(0xCEC4EU, 0x100U);
            }
        }
    }
    byte(0x58U) = 0U;
    if (byte(0x9EU) != 0U) {
        const auto kept = lng(0x60U);
        lng(0x60U, 0U);
        collide_surface();
        lng(0x60U, kept);
        if (!f_003704()) {
            f_0CF23E();
            return;
        }
    } else {
        collide_surface();
        if (!f_003704()) {
            f_0CF23E();
            return;
        }
    }
    f_0CFFDE();
    if (!tick()) {
        byte(0xA0U) = 0U;
    } else {
        byte(0xA0U) = 0xFFU;
        if (byte(0x9EU) != 0U) {
            anim(lng(0x80U), 0x100U);
            byte(0x9EU) = 0U;
        }
    }
    f_0D00F6();
    terrain_slot(0xCE7E2U);
    f_0CFFB4();
    if (!offscreen(0xCE6BEU)) return;
    leave();
}

// P1 0x0CF39C..0x0CF4A5, state
void CampaignActor::f_0CF39C() {
    byte(0x9CU) = 0U;
    lng(0x60U, 0U);
    f_099FDC();
    f_0CFFDE();
    const auto carry = f_0CFF94();
    if (carry && word(0x76U) == word(0x74U)) {
        f_0CF5E6();
        return;
    }
    f_0D005A();
    if (sword(0x3CU) < s16(word(0x74U) + word(0x8CU))) {
        u32 d7{};
        if (byte(0x9DU) == 0U) {
            const auto d0 = u32(difficulty(0xF7ABCU));
            d7 = d0;
        } else {
            const auto d0_2 = u32(difficulty(0xF7ADEU));
            d7 = d0_2;
        }
        lng(0x60U, d7 << 8);
        if (bit(0x13U, 0U)) {
            anim(0xCEA22U, 0x100U);
        } else {
            anim(0xCEAD2U, 0x100U);
        }
    } else {
        u32 d7_2{};
        if (byte(0x9DU) == 0U) {
            const auto d0_3 = u32(difficulty(0xF7ABCU));
            d7_2 = d0_3;
        } else {
            const auto d0_4 = u32(difficulty(0xF7ADEU));
            d7_2 = d0_4;
        }
        lng(0x60U, 0U - (d7_2 << 8));
        if (bit(0x13U, 0U)) {
            anim(0xCEAD2U, 0x100U);
        } else {
            anim(0xCEA22U, 0x100U);
        }
    }
    lng(0x98U, lng(0x60U));
    set(0xCF4A6U);
    f_0CF4A6();
}

// P1 0x0CF4A6..0x0CF547, state
void CampaignActor::f_0CF4A6() {
    u32 v{};
    u16 v_2{};
    lng(0x60U, lng(0x98U));
    byte(0x9CU) = u8(byte(0x9CU) + 1U);
    v = byte(0x9CU) & 7U;
    byte(0x9CU) = u8(v);
    if (u8(v) == 0U) f_0D058A();
    f_0D0138();
    v_2 = u16(word(0x8CU) + word(0x74U));
    if (s32(lng(0x60U)) >= 0) {
        if (s16(v_2) > sword(0x3CU)) goto at_0CF4EC;
    } else if (s16(v_2) < sword(0x3CU)) goto at_0CF4EC;
    set(0xCF558U);
at_0CF4EC:
    if (s32(lng(0x60U)) >= 0) {
        if (bit(0x13U, 0U)) strike(0xCE69EU);
    } else {
        if (!bit(0x13U, 0U)) strike(0xCE69EU);
    }
    f_0D00F6();
    terrain_slot(0xCE7E2U);
    f_0CFFB4();
    if (!offscreen(0xCE6BEU)) return;
    leave();
}

// P1 0x0CF558..0x0CF5A3, state
void CampaignActor::f_0CF558() {
    byte(0x9EU) = 0U;
    byte(0x9DU) = 0xFFU;
    const auto v = lng(0x60U);
    if (v == 0U) {
        f_0CF5E6();
        return;
    }
    const auto d7 = u16(s32(v) >= 0 ? 1U : 0U);
    const u16 d7_2 = !bit(0x13U, 0U) ? d7 : u16(d7 | 2U);
    const auto v_2 = u16(d7_2 + d7_2);
    anim(r32(s16(v_2 + v_2) + 0xCF548U), 0x100U);
    lng(0x60U, 0U);
    set(0xCF5A4U);
    f_0CF5A4();
}

// P1 0x0CF5A4..0x0CF5E5, state
void CampaignActor::f_0CF5A4() {
    f_0D0138();
    if (byte(0xA0U) != 0U && byte(0x9EU) == 0U) set(0xCF5E6U);
    f_0D00F6();
    terrain_slot(0xCE7E2U);
    f_0CFFB4();
    if (!offscreen(0xCE6BEU)) return;
    leave();
}

// P1 0x0CF5E6..0x0CF5F1, state
void CampaignActor::f_0CF5E6() {
    byte(0x9FU) = 1U;
    word(0x7EU, 0x1EU);
    f_0CF5F2();
}

// P1 0x0CF5F2..0x0CF60F, state
void CampaignActor::f_0CF5F2() {
    lng(0x60U, 0U);
    byte(0x9DU) = 0xFFU;
    anim(0xCE978U, 0x100U);
    set(0xCF610U);
    f_0CF610();
}

// P1 0x0CF610..0x0CF6B5, state
void CampaignActor::f_0CF610() {
    u32 v{};
    u16 v_2{};
    f_0D0138();
    if (byte(0x9FU) != 0U) {
        if (byte(0x9FU) != 1U) goto at_0CF648;
        v = u32(word(0x7EU));
        word(0x7EU, v - 1U);
        if (u16(v) != 1U) goto at_0CF648;
    } else {
        v_2 = word(0x3CU);
        if (s16(v_2) < 0x30 || s16(v_2) > 0x120) goto at_0CF648;
    }
    f_0CFFDE();
    if (!f_0D021C()) {
        if (word(0x76U) != word(0x74U)) {
            set(0xCF39CU);
        } else {
            set(0xCF39CU);
        }
    } else {
        set(0xCFB48U);
    }
    f_0D00F6();
    terrain_slot(0xCE7E2U);
    f_0CFFB4();
    if (!offscreen(0xCE6BEU)) return;
    leave();
    return;
at_0CF648:
    f_0D00F6();
    terrain_slot(0xCE7E2U);
    f_0CFFB4();
}

// P1 0x0CF6B6..0x0CF6EF, state
void CampaignActor::f_0CF6B6() {
    lng(0x60U, 0U);
    anim(0xCECF2U, 0x100U);
    word(0x8EU, 0U);
    f_090670();
    byte(0x5AU) = 0xFFU;
    word(0x90U, 0U);
    f_0CF7BC();
    sound(0x1021U);
    set(0xCF6F0U);
    f_0CF6F0();
}

// P1 0x0CF6F0..0x0CF76D, state
void CampaignActor::f_0CF6F0() {
    f_099FDC();
    if (tick()) {
        registry(0U);
        word(0x8EU, word(0x8EU) + 1U);
        if (sword(0x8EU) >= 8) {
            word(0x8EU, 8U);
            if (word(0x72U) == 0U) {
                sound(0x102FU);
                emitter(0xCE850U);
                f_0062AE(u16(8U));
                free_terrain_slot();
                const auto a0 = u32(spawn(0xD04F0U, 0x2CU, 0x1013ECU).a0);
                place(a0, 0U, 0U);
                leave();
                return;
            }
        }
    }
    if (word(0x72U) == 0U) {
        free_terrain_slot();
    } else {
        if (bit(0x13U, 0U)) {
            terrain_slot(0xCE726U);
        } else {
            terrain_slot(0xCE6CEU);
        }
    }
    if (!offscreen(0xCE6BEU)) return;
    leave();
}

// P1 0x0CF7BC..0x0CF7EF, routine
void CampaignActor::f_0CF7BC() {
    word(0x90U, 0U);
    f_0CF824();
    f_0CF824();
    f_0CF824();
    f_0CF824();
    f_0CF824();
    f_0CF824();
    const auto a0 = u32(emitter(0xCE850U));
    w16(a0 + 0x64U, 0xE0ECU);
    w16(a0 + 0x1EU, 0xE0ECU);
}

// P1 0x0CF7F0..0x0CF823, routine
void CampaignActor::f_0CF7F0() {
    word(0x90U, 0U);
    f_0CF824();
    f_0CF824();
    f_0CF824();
    f_0CF824();
    f_0CF824();
    f_0CF824();
    const auto a0 = u32(emitter(0xCE8A2U));
    w16(a0 + 0x64U, 0xE0ECU);
    w16(a0 + 0x1EU, 0xE0ECU);
}

// P1 0x0CF824..0x0CF841, routine
void CampaignActor::f_0CF824() {
    const auto d0 = u8(rng());
    w8(f_0D03EC(s16((d0 & 0xFU) << 4) + 0xD02ECU) + 0x1CU, 0x40U);
}

// P1 0x0CF842..0x0CF87B, state
void CampaignActor::f_0CF842() {
    lng(0x60U, 0U);
    anim(0xCED1CU, 0x100U);
    word(0x8EU, 0U);
    f_090670();
    byte(0x5AU) = 0xFFU;
    word(0x90U, 0U);
    sound(0x1021U);
    f_0CF7F0();
    set(0xCF87CU);
    f_0CF87C();
}

// P1 0x0CF87C..0x0CF8F9, state
void CampaignActor::f_0CF87C() {
    f_099FDC();
    if (tick()) {
        registry(0U);
        word(0x8EU, word(0x8EU) + 1U);
        if (sword(0x8EU) >= 0xF) {
            word(0x8EU, 0xFU);
            if (word(0x72U) == 0U) {
                sound(0x102FU);
                emitter(0xCE850U);
                f_0062AE(u16(8U));
                free_terrain_slot();
                const auto a0 = u32(spawn(0xD04F0U, 0x2CU, 0x1013ECU).a0);
                place(a0, 0U, 0U);
                leave();
                return;
            }
        }
    }
    if (word(0x72U) == 0U) {
        free_terrain_slot();
    } else {
        if (bit(0x13U, 0U)) {
            terrain_slot(0xCE7B0U);
        } else {
            terrain_slot(0xCE77EU);
        }
    }
    if (!offscreen(0xCE6BEU)) return;
    leave();
}

// P1 0x0CF948..0x0CF953, state
void CampaignActor::f_0CF948() {
    lng(0x60U, 0U);
    word(0x7AU, 0U);
    word(0x7CU, 0U);
    f_0CF954();
}

// P1 0x0CF954..0x0CF96F, state
void CampaignActor::f_0CF954() {
    word(0x7EU, 0xAU);
    anim(0xCEB82U, 0x100U);
    set(0xCF970U);
    f_0CF970();
}

// P1 0x0CF970..0x0CF9A7, state
void CampaignActor::f_0CF970() {
    hurt();
    f_099FDC();
    if (tick()) {
        const auto v = u32(word(0x7EU));
        word(0x7EU, v - 1U);
        if (u16(v) == 1U) set(0xCF9A8U);
    }
    terrain_slot(0xCE7E2U);
    f_0CFFB4();
    byte(0x58U) = 0U;
}

// P1 0x0CF9A8..0x0CF9CF, state
void CampaignActor::f_0CF9A8() {
    lng(0x60U, 0U);
    f_099FDC();
    f_0CFA00();
    anim(0xCEBDEU, 0x100U);
    word(0x7AU, word(0x7AU) + 1U);
    set(0xCF9D0U);
    f_0CF9D0();
}

// P1 0x0CF9D0..0x0CF9FF, state
void CampaignActor::f_0CF9D0() {
    hurt();
    f_099FDC();
    if (tick()) set(0xCFAB8U);
    terrain_slot(0xCE7E2U);
    f_0CFFB4();
    byte(0x58U) = 0U;
}

// P1 0x0CFA00..0x0CFAB7, routine
void CampaignActor::f_0CFA00() {
    sound(0x1067U);
    const auto a0 = u32(spawn(0xD0438U, 0x2CU, 0x1013ECU).a0);
    place(a0, u16(!bit(0x13U, 0U) ? 0x20U : 0xFFE0U), 0x50U);
    if (bit(0x13U, 0U)) w8(a0 + 0x13U, r8(a0 + 0x13U) | 1U);
    const auto a0_2 = u32(spawn(0xCFBE6U, 0xEU, 0x1013ECU).a0);
    place(a0_2, u16(!bit(0x13U, 0U) ? 0xFFDEU : 0x22U), 0x45U);
    if (bit(0x13U, 0U)) w8(a0_2 + 0x13U, r8(a0_2 + 0x13U) | 1U);
    const auto a0_3 = u32(spawn(0xCFE50U, 0x2CU, 0x1013ECU).a0);
    place(a0_3, 0U, 0x20U);
    if (bit(0x13U, 0U)) return;
    w8(a0_3 + 0x13U, r8(a0_3 + 0x13U) | 1U);
}

// P1 0x0CFAB8..0x0CFACD, state
void CampaignActor::f_0CFAB8() {
    anim(0xCE978U, 0x100U);
    set(0xCFACEU);
    f_0CFACE();
}

// P1 0x0CFACE..0x0CFB47, state
void CampaignActor::f_0CFACE() {
    hurt();
    f_099FDC();
    tick();
    word(0x7CU, word(0x7CU) + 1U);
    if (word(0x7CU) >= word(0x94U)) {
        word(0x7CU, 0U);
        if (word(0x7AU) < word(0x92U)) {
            set(0xCF954U);
            if (u8((sword(0x3CU) < 0x18 ? 0xFFU : 0U) | (sword(0x3CU) > 0x128 ? 0xFFU : 0U)) != 0U) {
                word(0x78U, 0U);
                set(0xCF5E6U);
            }
        } else {
            word(0x78U, 0U);
            set(0xCF5E6U);
        }
    }
    terrain_slot(0xCE7E2U);
    f_0CFFB4();
    byte(0x58U) = 0U;
}

// P1 0x0CFB48..0x0CFB73, state
void CampaignActor::f_0CFB48() {
    lng(0x60U, 0U);
    f_099FDC();
    f_0CFFDE();
    if (!f_0D021C()) {
        f_0CF39C();
        return;
    }
    anim(0xCED76U, 0x100U);
    set(0xCFB74U);
    f_0CFB74();
}

// P1 0x0CFB74..0x0CFBE5, state
void CampaignActor::f_0CFB74() {
    hurt();
    f_099FDC();
    if (tick()) {
        if (!bit(0x13U, 0U)) {
            byte(0x13U) |= 1U;
        } else {
            byte(0x13U) &= 0xFEU;
        }
        f_0CFFDE();
        if (!f_0D021C()) {
            if (word(0x76U) != word(0x74U)) {
                set(0xCF39CU);
            } else {
                set(0xCF39CU);
            }
        } else {
            set(0xCFB48U);
        }
    }
    terrain_slot(0xCE7E2U);
    byte(0x58U) = 0U;
}

// P1 0x0CFBE6..0x0CFC27, state
void CampaignActor::f_0CFBE6() {
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    anim(0xCF008U, 0x100U);
    palette(0x24U, 0U);
    lng(0x30U, 0U);
    word(0x6CU, 0U);
    byte(0x74U) = 0U;
    water_wake(0U);
    set(0xCFC28U);
    f_0CFC28();
}

// P1 0x0CFC28..0x0CFC75, state
void CampaignActor::f_0CFC28() {
    f_0CFDE4(0U);
    if (gone) return;
    if (offscreen(0xCE6BEU)) {
        leave();
        return;
    }
    if (u32(strike(0xCE6AEU).target) != 0U) {
        f_0CFE0E();
        return;
    }
    if (f_078170()) {
        f_0CFE0E();
        return;
    }
    tick();
    if (!bit(0x13U, 6U)) return;
    set(0xCFC76U);
}

// P1 0x0CFC76..0x0CFC8B, state
void CampaignActor::f_0CFC76() {
    anim(0xCF05AU, 0x100U);
    set(0xCFC8CU);
    f_0CFC8C();
}

// P1 0x0CFC8C..0x0CFCD3, state
void CampaignActor::f_0CFC8C() {
    f_0CFDE4(0U);
    if (gone) return;
    if (offscreen(0xCE6BEU)) {
        leave();
        return;
    }
    if (u32(strike(0xCE6AEU).target) != 0U) {
        f_0CFE0E();
        return;
    }
    if (f_078170()) {
        f_0CFE0E();
        return;
    }
    if (!tick()) return;
    set(0xCFCD4U);
}

// P1 0x0CFCD4..0x0CFD13, state
void CampaignActor::f_0CFCD4() {
    const auto d0 = u32(difficulty(0xF7B00U));
    const u32 d7 = d0 << 8;
    const u32 d7_2 = bit(0x13U, 0U) ? d7 : 0U - d7;
    lng(0x30U, d7_2);
    lng(0x70U, d7_2);
    anim(0xCF08EU, 0x100U);
    lng(0x34U, 0U);
    set(0xCFD14U);
    f_0CFD14(u16(d7_2));
}

// P1 0x0CFD14..0x0CFDE3, state
void CampaignActor::f_0CFD14(u16 d7) {
    lng(0x30U, lng(0x70U));
    const u16 d7_2 = f_0CFDE4(d7);
    if (gone) return;
    if (byte(0x74U) != 0U) {
        word(0x6EU, d7_2);
        lng(0x70U, lng(0x70U) - (s32(d7_2 - 0x4000U) >> 3));
        if (!bit(0x13U, 0U)) {
            if (s32(lng(0x70U)) >= -0x1000) {
                f_0CFE0E();
                return;
            }
        } else if (s32(lng(0x70U)) <= 0x1000) {
            f_0CFE0E();
            return;
        }
    } else {
        if (d7_2 != 0x4000U) {
            byte(0x74U) = 0xFFU;
            const auto d6 = u32(s32(lng(0x70U)) >> 2);
            lng(0x70U, lng(0x70U) - d6);
            lng(0x70U, lng(0x70U) - (s32(d6) >> 1));
        }
    }
    if (u32(strike(0xCE6AEU).target) != 0U) {
        f_0CFE0E();
        return;
    }
    if (f_078170()) {
        f_0CFE0E();
        return;
    }
    const auto d7_3 = lng(0x70U);
    const auto d7_4 = u16((s32(d7_3) >= 0 ? d7_3 : 0U - d7_3) >> 9);
    word(0x26U, d7_4 <= 0x180U ? d7_4 : 0x180U);
    if (bit(0x14U, 0U)) {
        f_0CFE0E();
        return;
    }
    tick();
    if (!offscreen(0xCE6BEU)) return;
    leave();
}

// P1 0x0CFDE4..0x0CFE0D, routine
u16 CampaignActor::f_0CFDE4(u16 d7) {
    if (!bit(0x13U, 6U)) {
        lng(0x34U, lng(0x34U) - 0x5000U);
        return u16(collide_surface());
    }
    word(0x6CU, word(0x6CU) + 1U);
    if (sword(0x6CU) <= 0x140) return u16(collide_surface());
    f_0CFE0E();
    if (gone) return {};
    return d7;
}

// P1 0x0CFE0E..0x0CFE4F, routine
void CampaignActor::f_0CFE0E() {
    sound(0x1022U);
    const auto a0 = u32(spawn(0x507EU, 0x2CU, 0x1013ECU).a0);
    place(a0, 0U, 0U);
    w16(a0 + 0x64U, 0x1001U);
    w16(a0 + 0x1EU, 0x1001U);
    w16(a0 + 0x26U, 0x100U);
    leave();
}

// P1 0x0CFE50..0x0CFE7F, state
void CampaignActor::f_0CFE50() {
    word(0x64U, 0xE0F0U);
    word(0x1EU, 0xE0F0U);
    anim(0x27E34U, 0x100U);
    palette(0x208U, 0U);
    set(0xCFE80U);
    f_0CFE80();
}

// P1 0x0CFE80..0x0CFE97, state
void CampaignActor::f_0CFE80() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x0CFE98..0x0CFF17, state
void CampaignActor::f_0CFE98() {
    lng(0x60U, 0U);
    slide_surface();
    const u32 d7 = word(0x7EU) * 0x18U;
    lng(0x34U, r32(d7 + 0xCEE02U));
    lng(0x88U, r32(d7 + 0xCEE0AU));
    word(0x2CU, word(0x2CU) + r16(d7 + 0xCEE10U));
    const auto v = r16(d7 + 0xCEE0EU);
    const auto d6 = r32(d7 + 0xCEDFEU);
    const auto d5 = r32(d7 + 0xCEE06U);
    u16 d7_2{};
    u32 d6_2{};
    u32 d5_2{};
    if (s8(byte(0x59U)) >= 0) {
        d7_2 = v;
        d6_2 = d6;
        d5_2 = d5;
    } else {
        d7_2 = u16(0U - v);
        d6_2 = 0U - d6;
        d5_2 = 0U - d5;
    }
    word(0x28U, word(0x28U) + d7_2);
    lng(0x30U, d6_2);
    lng(0x84U, d5_2);
    anim(r32(d7 + 0xCEDFAU), 0x100U);
    palette(0x24U, 0U);
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    set(0xCFF18U);
    f_0CFF18();
}

// P1 0x0CFF18..0x0CFF61, state
void CampaignActor::f_0CFF18() {
    lng(0x30U, lng(0x30U) + lng(0x84U));
    lng(0x34U, lng(0x34U) + lng(0x88U));
    collide_surface();
    tick();
    if (bit(0x13U, 6U) && s32(lng(0x34U)) < 0) {
        leave();
        return;
    }
    if (!offscreen(0xCE6BEU)) return;
    leave();
}

// P1 0x0CFF68..0x0CFF93, state
void CampaignActor::f_0CFF68() {
    if (offscreen(0xCE6BEU)) {
        leave();
        return;
    }
    collide_surface();
    if (!tick()) return;
    leave();
}

// P1 0x0CFF94..0x0CFFB3, routine
bool CampaignActor::f_0CFF94() {
    const auto v = word(0x3CU);
    if (s16(v) > sword(0x76U) || s16(v) < sword(0x74U)) return false;
    return true;
}

// P1 0x0CFFB4..0x0CFFDD, routine
void CampaignActor::f_0CFFB4() {
    if (!bit(0x14U, 7U)) {
        byte(0x58U) = 0U;
        return;
    }
    if (byte(0x58U) != 0xDU) {
        set(0xCF6B6U);
        byte(0x58U) = 0U;
        return;
    }
    set(0xCF842U);
    byte(0x58U) = 0U;
}

// P1 0x0CFFDE..0x0D0013, routine
void CampaignActor::f_0CFFDE() {
    if (word(0x6CU) == 0U) {
        word(0x74U, f_003084(word(0x6EU), 0U).d0);
        word(0x76U, f_003084(word(0x70U), 0U).d0);
        return;
    }
    word(0x74U, word(0x6EU));
    word(0x76U, word(0x70U));
}

// P1 0x0D005A..0x0D0071, routine
void CampaignActor::f_0D005A() {
    const auto v = u32(word(0x76U));
    const auto v_2 = u32(word(0x74U));
    const auto v_3 = u16(v - v_2);
    u16 d0{};
    if (u16(v) == u16(v_2)) {
        d0 = v_3;
    } else {
        const auto d0_2 = u16(random(v_3));
        d0 = d0_2;
    }
    word(0x8CU, d0);
}

// P1 0x0D00F6..0x0D0137, routine
void CampaignActor::f_0D00F6() {
    if (sword(0x3CU) < 0x18 || sword(0x3CU) > 0x128 || byte(0x9DU) == 0U) return;
    word(0x78U, word(0x78U) + 1U);
    if (word(0x78U) <= word(0x96U)) return;
    word(0x78U, word(0x96U));
    if (byte(0x9EU) != 0U) return;
    set(0xCF948U);
}

// P1 0x0D0138..0x0D01D5, routine
void CampaignActor::f_0D0138() {
    if (byte(0x9EU) != 0U) {
        hurt();
    } else {
        if (hurt()) {
            lng(0x80U, lng(0x20U));
            if (f_003658()) {
                byte(0x9EU) = 0xFFU;
                anim(0xCEC4EU, 0x100U);
            }
        }
    }
    if (byte(0x9EU) != 0U) {
        const auto kept = lng(0x60U);
        lng(0x60U, 0U);
        f_099FDC();
        lng(0x60U, kept);
    } else {
        f_099FDC();
    }
    f_0CFFDE();
    if (!tick()) {
        byte(0xA0U) = 0U;
        return;
    }
    byte(0xA0U) = 0xFFU;
    if (byte(0x9EU) != 0U) {
        anim(lng(0x80U), 0x100U);
        byte(0x9EU) = 0U;
    }
}

// P1 0x0D01D6..0x0D021B, animation callback
void CampaignActor::f_0D01D6() {
    auto d7 = u16(9U);
    while (ok) {
        const auto a0 = u32(spawn(0xCFE98U, 0x2CU, 0x1013ECU).a0);
        place(a0, 0U, 0U);
        w8(a0 + 0x59U, byte(0x59U));
        w16(a0 + 0x7EU, d7);
        if (bit(0x13U, 0U)) w8(a0 + 0x13U, r8(a0 + 0x13U) | 1U);
        const auto v = u16(d7 - 1U);
        if (v == 0xFFFFU) break;
        d7 = v;
    }
}

// P1 0x0D021C..0x0D025B, routine
bool CampaignActor::f_0D021C() {
    const auto got = f_003462(0U, 0U, 0xCE6C6U);
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    if (carry) return false;
    if (s16(r16(a0 + 0x28U)) > sword(0x28U)) {
        if (bit(0x13U, 0U)) return false;
        return true;
    }
    if (!bit(0x13U, 0U)) return false;
    return true;
}

// P1 0x0D025C..0x0D02BB, state
void CampaignActor::f_0D025C() {
    anim(0xB8E44U, 0x100U);
    palette(0x37CU, 0U);
    word(0x26U, (u8(rng()) & 0x1FU) + 0x40U);
    if ((u8(rng()) & 1U) != 0U) {
        word(0x64U, 0x1001U);
        word(0x1EU, 0x1001U);
        set(0xD02BCU);
        f_0D02BC();
        return;
    }
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    set(0xD02BCU);
    f_0D02BC();
}

// P1 0x0D02BC..0x0D02EB, state
void CampaignActor::f_0D02BC() {
    const auto v = byte(0x1CU);
    byte(0x1CU) = u8(v + 8U);
    if (carries<8>(v, 8U)) byte(0x1CU) = 0xFFU;
    const auto v_2 = byte(0x1DU);
    byte(0x1DU) = u8(v_2 + 8U);
    if (carries<8>(v_2, 8U)) byte(0x1DU) = 0xFFU;
    advance();
    if (!tick()) return;
    leave();
}

// P1 0x0D03EC..0x0D0437, routine
u32 CampaignActor::f_0D03EC(u32 a1) {
    const auto a0 = u32(spawn(0xD025CU, 0x2CU, 0x1013ECU).a0);
    const auto v = r16(a1);
    place(a0, !bit(0x13U, 0U) ? v : u16(0U - v), r16(a1 + 2U));
    w32(a0 + 0x30U, r32(a1 + 4U));
    w32(a0 + 0x34U, r32(a1 + 8U));
    if (!bit(0x13U, 0U)) return a0;
    w32(a0 + 0x30U, 0U - r32(a0 + 0x30U));
    return a0;
}

// P1 0x0D0438..0x0D0491, state
void CampaignActor::f_0D0438() {
    anim(0xCEF62U, 0x100U);
    palette(0xD3U, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    lng(0x30U, 0x18000U);
    lng(0x34U, 0x38000U);
    if (bit(0x13U, 0U)) lng(0x30U, 0U - lng(0x30U));
    word(0x6CU, 0x1EU);
    water_wake(0U);
    set(0xD0492U);
    f_0D0492();
}

// P1 0x0D0492..0x0D04EF, state
void CampaignActor::f_0D0492() {
    lng(0x34U, lng(0x34U) - 0x5000U);
    collide_surface();
    if (bit(0x13U, 6U)) {
        byte(0x14U) |= 8U;
        lng(0x34U, u32(s32(0U - lng(0x34U)) >> 1));
    }
    tick();
    if (offscreen(0xCE6BEU)) {
        leave();
        return;
    }
    if (!bit(0x14U, 3U)) return;
    const auto v = u32(word(0x6CU));
    word(0x6CU, v - 1U);
    if (u16(v) != 1U) return;
    leave();
}

// P1 0x0D04F0..0x0D051F, state
void CampaignActor::f_0D04F0() {
    anim(0xBA578U, 0x100U);
    palette(0x113U, 0U);
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    set(0xD0520U);
    f_0D0520();
}

// P1 0x0D0520..0x0D0537, state
void CampaignActor::f_0D0520() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x0D0538..0x0D0571, state
void CampaignActor::f_0D0538() {
    palette(r16(0x65216U), 0U);
    anim(0x6574AU, 0x100U);
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    set(0xD0572U);
    f_0D0572();
}

// P1 0x0D0572..0x0D0589, state
void CampaignActor::f_0D0572() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x0D058A..0x0D05C7, routine
void CampaignActor::f_0D058A() {
    const auto a0 = u32(spawn(0xD0538U, 0x2CU, 0x1013ECU).a0);
    place(a0, u16(!bit(0x13U, 0U) ? 0xAU : 0xFFF6U), 0U);
    if (!bit(0x13U, 0U)) return;
    w8(a0 + 0x13U, r8(a0 + 0x13U) | 1U);
}

// P1 0x0D2DCE..0x0D2DE5, state
void CampaignActor::f_0D2DCE() {
    refresh();
    if (!tick()) return;
    leave();
}

// P1 0x0D2DE6..0x0D2E11, state
void CampaignActor::f_0D2DE6() {
    word(0x64U, 0xE0EDU);
    word(0x1EU, 0xE0EDU);
    palette(0x204U, 0U);
    anim(0x68B0U, 0x100U);
    set(0xD2DCEU);
    f_0D2DCE();
}

// P1 0x0D2EB0..0x0D2EFB, animation callback
void CampaignActor::f_0D2EB0() {
    if (word(0x4EU) == 0U) return;
    const auto a0 = u32(spawn(0xD2EFCU, 0x2CU, 0x1013ECU).a0);
    place(a0, word(0x30U), word(0x34U));
    w16(a0 + 0x4EU, word(0x4EU));
    w16(a0 + 0x4EU, r16(a0 + 0x4EU) - 1U);
    w32(a0 + 0x30U, lng(0x30U));
    w32(a0 + 0x34U, lng(0x34U));
    w32(a0 + 0x34U, r32(a0 + 0x34U) - 0x40000U);
}

// P1 0x0D2EFC..0x0D2F29, state
void CampaignActor::f_0D2EFC() {
    word(0x64U, 0x1001U);
    word(0x1EU, 0x1001U);
    palette(0x204U, 0U);
    anim(0xD2E12U, 0x100U);
    set(0xD2DCEU);
    f_0D2DCE();
}

// P1 0x0D2F2A..0x0D2F49, routine
u32 CampaignActor::f_0D2F2A() {
    const auto a0 = u32(spawn(0xD2EFCU, 0x2CU, 0x1013ECU).a0);
    place(a0, 0U, 0U);
    return a0;
}

// P1 0x0D360C..0x0D361F, state
void CampaignActor::f_0D360C() {
    f_085E4A(u8(1U));
    byte(0x6FU) = 0xFFU;
    set(0xD3620U);
}

// P1 0x0D3620..0x0D364F, state
void CampaignActor::f_0D3620() {
    const auto v = u32(word(0x6CU));
    word(0x6CU, v - 1U);
    if (u16(v) < 1U) {
        f_085E4A(u8(0U));
        leave();
        return;
    }
    if (byte(0x6EU) == 0U) return;
    const auto zero = byte(0x6FU) == 0U;
    byte(0x6FU) = u8(zero ? 0xFFU : 0U);
    f_085E4A(u8(zero ? 0xFFU : 0U));
}

// P1 0x0D3650..0x0D3673, routine
void CampaignActor::f_0D3650(u16 d0, u8 d1) {
    const auto a0 = u32(spawn(0xD360CU, 0x1DU, 0x1013ECU).a0);
    w8(a0 + 0x6EU, d1);
    w16(a0 + 0x6CU, d0);
}

// P1 0x0D3E30..0x0D3E5F, routine
void CampaignActor::f_0D3E30(u32 a4) {
    w16(a4, 0U);
    w8(a4 + 0x1CU, 0U);
    w8(a4 + 0x21U, 0U);
    w8(a4 + 0x1FU, 0U);
    w8(a4 + 0x20U, 3U);
    w16(a4 + 0x14U, 0U);
    w16(a4 + 0x18U, 0U);
    w16(a4 + 0x16U, 0U);
}

// P1 0x0D3E60..0x0D3EBB, routine
void CampaignActor::f_0D3E60() {
    const u32 a4 = word(0x6EU) != 0U ? 0x10E8A6U : 0x10E882U;
    if (r16(a4) == 0U) return;
    const auto v = r8(a4 + 0x22U);
    byte(0x13U) = u8(byte(0x13U) & u8(~0x40U));
    byte(0x13U) = u8(byte(0x13U) | (v & 0x40U));
    const auto a1 = r32(a4 + 6U);
    const auto d1 = r16(a4 + 4U);
    const auto v_2 = r32(a4 + 0xEU);
    lng(0x28U, (u32(r16(a4 + 2U)) << 16) + r32(a4 + 0xAU));
    lng(0x2CU, (u32(d1) << 16) + v_2);
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    lng(0x38U, a1);
    refresh();
}

// P1 0x0D3EBC..0x0D3F15, routine
auto CampaignActor::f_0D3EBC() -> R0D3EBC {
    const u32 a4 = word(0x6EU) != 0U ? 0x10E8A6U : 0x10E882U;
    lng(0x38U, r32(a4 + 6U));
    lng(0x28U, r32(a4 + 0xAU));
    lng(0x2CU, r32(a4 + 0xEU));
    const auto d1 = r16(a4 + 4U);
    lng(0x30U, u32(r16(a4 + 2U)) << 16);
    lng(0x34U, u32(d1) << 16);
    air_move_surface();
    lng(0x30U, 0U);
    lng(0x34U, 0U);
    return {r8(a4 + 0x1DU), r8(a4 + 0x1EU)};
}

// P1 0x0D3F16..0x0D3F1F, routine
auto CampaignActor::f_0D3F16(u8 d1, u32 a0) -> R0D3F16 {
    if (f_08F13E()) return {u16(0xFFFFU), false};
    const auto got = f_0D3FC6(u8(0U), d1, a0, 0x922A6U);
    const u8 d1_2 = got.d1;
    const auto carry = got.carry;
    const auto carry_2 = f_0D3FC6(u8(1U), d1_2, a0, 0x922A6U).carry;
    const auto d7 = u16((s8(carry ? 0xFFU : 0U) & 0xFF00U) | (carry_2 ? 0xFFU : 0U));
    if (d7 == 0U) return {u16(0xFFFFU), false};
    if (d7 == 0xFFU) return {u16(1U), true};
    if (d7 == 0xFF00U) return {u16(0U), true};
    const auto v = u16(r16(0x1014BCU) - word(0x28U));
    const u16 d0 = s16(v) >= 0 ? v : u16(0U - v);
    const auto v_2 = u16(r16(0x101564U) - word(0x28U));
    const u16 d1_3 = s16(v_2) >= 0 ? v_2 : u16(0U - v_2);
    if (d1_3 == d0) {
        const auto d0_2 = u8(rng());
        return {u16(d0_2 & 1U), true};
    }
    if (d1_3 >= d0) return {u16(0U), true};
    return {u16(1U), true};
}

// P1 0x0D3FC6..0x0D406F, routine
auto CampaignActor::f_0D3FC6(u8 d0, u8 d1, u32 a0, u32 a1) -> R0D3FC6 {
    u32 v{};
    bool flag{};
    u32 a4{};
    u32 a3{};
    u8 d0_2{};
    u8 d1_2{};
    u16 v_2{};
    u16 v_3{};
    bool zero{};
    u16 v_4{};
    u16 v_5{};
    u32 v_6{};
    u16 v_7{};
    u8 d1_3{};
    u16 v_8{};
    u16 v_9{};
    u16 v_10{};
    u32 v_11{};
    u8 d1_4{};
    u16 v_12{};
    v = d0 & 1U;
    flag = u16(v) != 0U;
    a4 = flag ? 0x10E8A6U : 0x10E882U;
    a3 = flag ? 0x10153CU : 0x101494U;
    const auto got = f_FD3FE2(u8(v), d1, a1);
    d0_2 = got.d0;
    d1_2 = got.d1;
    if (s8(d0_2) >= 0 && r16(a4) == 0U && r8(a4 + 0x1CU) == 0U) {
        if (d0_2 != 0U) return {d1_2, true};
        v_2 = u16(r16(a3 + 0x3CU) - word(0x3CU));
        v_3 = u16(r16(a3 + 0x44U) - word(0x44U));
        zero = !bit(0x13U, 0U);
        v_4 = r16(a0);
        v_5 = u16((zero ? v_2 : 0U - v_2) - v_4);
        v_6 = u32(r16(a0 + 4U));
        if (v_5 >= u16(v_6)) {
            v_7 = u16((zero ? v_3 : 0U - v_3) - v_4 - v_6);
            if (s16((v_5 - v_6) ^ v_7) >= 0) {
                d1_3 = u8(v_7);
                goto at_0D406A;
            }
        }
        v_8 = r16(a0 + 2U);
        v_9 = u16(r16(a3 + 0x40U) - word(0x40U) - v_8);
        v_10 = u16(r16(a3 + 0x48U) - word(0x48U) - v_8);
        v_11 = u32(r16(a0 + 6U));
        if (v_9 < u16(v_11)) {
            d1_4 = u8(v_10);
        } else {
            v_12 = u16(v_10 - v_11);
            if (s16((v_9 - v_11) ^ v_12) >= 0) {
                d1_3 = u8(v_12);
                goto at_0D406A;
            }
            d1_4 = u8(v_12);
        }
        return {d1_4, true};
    }
    d1_3 = d1_2;
at_0D406A:
    return {d1_3, false};
}

// P1 0x0D4070..0x0D410B, routine
auto CampaignActor::f_0D4070(u8 d0, u16 d2, u16 d3) -> R0D4070 {
    const auto flag = d0 != 0U;
    const u32 a0 = flag ? 0x10153CU : 0x101494U;
    const u32 a4 = flag ? 0x10E8A6U : 0x10E882U;
    const auto carry = f_0022D4(a0);
    const auto v = u32(peek16(a4));
    if (!carry || (r8(a0 + 0x14U) & 0x80U) != 0U || (u16(v) != 0U && u16(a) != u16(v)) || r8(a4 + 0x1CU) != 0U) {
        return {u16(0U), false};
    }
    w16(a4, a);
    w8(a4 + 0x1CU, 0xFFU);
    w16(a4 + 0x12U, r16(0x10000EU));
    w16(a4 + 2U, d2);
    w16(a4 + 4U, d3);
    w32(a4 + 6U, lng(0x38U));
    w32(a4 + 0xAU, lng(0x28U));
    w32(a4 + 0xEU, lng(0x2CU));
    const auto v_2 = u32(byte(0x58U));
    if (u8(v_2) != 0U) w8(a4 + 0x1EU, v_2);
    byte(0x5BU) = r8(a0 + 0x5BU);
    w8(a4 + 0x1DU, 1U);
    w8(a4 + 0x22U, byte(0x13U));
    return {r16(a0 + 0x6CU), true};
}

// P1 0x0D410C..0x0D4149, routine
u8 CampaignActor::f_0D410C(u8 d0, u8 d1) {
    const u32 a4 = d0 != 0U ? 0x10E8A6U : 0x10E882U;
    u8 d0_2{};
    if (u16(a) != r16(a4)) {
        d0_2 = d0;
    } else {
        w16(a4, 0U);
        w8(a4 + 0x1CU, 2U);
        w8(a4 + 0x1DU, d1);
        const auto v = u32(byte(0x58U));
        if (u8(v) == 0U) {
            d0_2 = u8(v);
        } else {
            w8(a4 + 0x1EU, v);
            d0_2 = u8(v);
        }
    }
    return d0_2;
}

// P1 0x0D414A..0x0D41A7, routine
void CampaignActor::f_0D414A(u8 d0, u8 d1, u8 d2, u8 d3, u16 d4) {
    const auto flag = d0 != 0U;
    const u32 a4 = flag ? 0x10E8A6U : 0x10E882U;
    const u32 a3 = flag ? 0x10C318U : 0x10C314U;
    w16(a4 + 0x18U, word(0x4EU));
    w16(a4 + 0x16U, 0U);
    w8(a4 + 0x21U, d1);
    w8(a4 + 0x1FU, d2 < 0x64U ? d2 : 0x63U);
    w8(a4 + 0x20U, d3);
    w16(a4 + 0x14U, d4);
    if (d1 != 4U) {
        w32(a3, 0x8ED2CU);
        return;
    }
    w32(a3, 0x8ED34U);
}

// P1 0x0D41A8..0x0D4255, routine
auto CampaignActor::f_0D41A8(u8 d0, u8 d1, u8 d2) -> R0D41A8 {
    const u32 a4 = d0 != 0U ? 0x10E8A6U : 0x10E882U;
    const auto v = u32(peek8(a4 + 0x21U));
    if (r16(a4) == 0U || u8(v) == 2U || u8(v) == 5U) return {u16(0U), false};
    u8 d2_2{};
    u8 d1_2{};
    if (u8(v) != 4U) {
        d2_2 = d2;
        d1_2 = d1;
    } else {
        const u16 d1_3 = f_09234C(d0).d1;
        if (d1_3 == 1U || d1_3 == 0U) return {u16(0U), false};
        d2_2 = d2;
        d1_2 = d1;
    }
    if (d2_2 == 1U || d2_2 == 2U || r8(a4 + 0x1FU) == 0x63U) return {u16(0U), false};
    if (d2_2 != 0U) w8(a4 + 0x20U, d2_2);
    const auto v_2 = r8(a4 + 0x1FU);
    const auto d1_4 = u8(!carries<8>(d1_2, v_2) ? u32(u8(d1_2 + v_2)) : 0x63U);
    w8(a4 + 0x1FU, d1_4 < 0x64U ? d1_4 : 0x63U);
    return {u16(r8(a4 + 0x20U)), true};
}

// P1 0x0D4256..0x0D4293, routine
auto CampaignActor::f_0D4256(u8 d0) -> R0D4256 {
    if ((r8(0x10F001U) & 4U) != 0U) return {d0, true};
    const u32 a4 = d0 != 0U ? 0x10E8A6U : 0x10E882U;
    const auto v = u32(r8(a4 + 0x1FU));
    if (u8(v) == 0U) return {u8(v), false};
    const auto v_2 = u8(v - 1U);
    w8(a4 + 0x1FU, v_2);
    return {v_2, true};
}

// P1 0x0D4294..0x0D431F, routine
bool CampaignActor::f_0D4294(u8 d0) {
    const u32 a4 = d0 != 0U ? 0x10E8A6U : 0x10E882U;
    if (hurt()) {
        if (byte(0x58U) != 0xDU) {
            byte(0x14U) &= 0x7FU;
            if (!bit(0x14U, 6U)) {
                const auto v = u32(r16(a4 + 0x18U));
                u16 d0_2{};
                if (u16(v) > 0x10U) {
                    d0_2 = u16(v - 0x10U);
                } else {
                    byte(0x14U) |= 0x80U;
                    d0_2 = u16(0U);
                }
                w16(a4 + 0x18U, d0_2);
            }
        } else {
            w16(a4 + 0x18U, word(0x4EU));
        }
    }
    if (bit(0x14U, 7U)) {
        word(0x4EU, r16(a4 + 0x18U));
        return byte(0x58U) == 0U ? false : true;
    }
    const auto v_2 = r16(a4 + 0x18U);
    const auto v_3 = r16(a4 + 0x16U);
    w16(a4 + 0x16U, 0U);
    w16(a4 + 0x18U, v_2 + v_3);
    word(0x4EU, r16(a4 + 0x18U));
    return byte(0x58U) == 0U ? false : true;
}

// P1 0x0D4320..0x0D4377, routine
auto CampaignActor::f_0D4320(u8 d0) -> R0D4320 {
    const auto flag = d0 != 0U;
    const u32 a4 = flag ? 0x10E8A6U : 0x10E882U;
    const auto carry = f_0022D4(flag ? 0x10153CU : 0x101494U);
    if (!carry || r16(a4) == 0U) return {u8(0U), u8(0U), u8(0U)};
    const auto v = u32(r8(a4 + 0x21U));
    if (u8(v) != 0U) return {u8(v), r8(a4 + 0x1FU), r8(a4 + 0x20U)};
    fail("trap");
    return {};
}

// P1 0x0D4378..0x0D43DD, routine
auto CampaignActor::f_0D4378(u8 d0, u16 d1) -> R0D4378 {
    const u32 a4 = d0 != 0U ? 0x10E8A6U : 0x10E882U;
    const auto v = u32(peek8(a4 + 0x21U));
    if (r16(a4) == 0U || (u8(v) != 1U && u8(v) != 4U && u8(v) != 3U)) {
        return {r16(a4 + 0x14U), r16(a4 + 0x18U), false};
    }
    if (d1 == 0U) return {r16(a4 + 0x14U), r16(a4 + 0x18U), true};
    if (r16(a4 + 0x18U) >= r16(a4 + 0x14U)) return {r16(a4 + 0x14U), r16(a4 + 0x18U), false};
    const u32 v_2 = a4 + 0x16U;
    w16(v_2, r16(v_2) + d1);
    return {r16(a4 + 0x14U), r16(a4 + 0x18U), true};
}

// P1 0x0D43FC..0x0D4453, routine
u8 CampaignActor::f_0D43FC() {
    const auto v = u32(word(0xEU));
    const auto carry = f_0022D4(0x101494U);
    if (carry && u16(v) == r16(0x10E882U) && r8(0x10E89EU) != 0U) return u8(0U);
    const auto carry_2 = f_0022D4(0x10153CU);
    if (!carry_2 || u16(v) != r16(0x10E8A6U) || r8(0x10E8C2U) == 0U) return u8(0xFFU);
    return u8(1U);
}

// P1 0x0D4454..0x0D446B, routine
void CampaignActor::f_0D4454(u8 d0, u16 d1) {
    w16((d0 != 0U ? 0x10E8A6U : 0x10E882U) + 0x1AU, d1);
}

// P1 0x0D5B3E..0x0D5B93, state
void CampaignActor::f_0D5B3E() {
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    palette(0xA4U, 0U);
    if (word(0x6CU) == 0U) {
        byte(0x13U) |= 1U;
    } else {
        byte(0x13U) &= 0xFEU;
    }
    snap_to_floor();
    word(0x4EU, 1U);
    lng(0x50U, 0xD64EEU);
    if (word(0x70U) >= 0xAU) {
        f_0D5B94();
        return;
    }
    word(0x70U, 0x28U);
    f_0D5B94();
}

// P1 0x0D5B94..0x0D5BA3, state
void CampaignActor::f_0D5B94() {
    word(0x7CU, u16(difficulty(0xF8726U)));
    f_0D5BA4();
}

// P1 0x0D5BA4..0x0D5BB9, state
void CampaignActor::f_0D5BA4() {
    anim(0xD60E8U, 0x100U);
    set(0xD5BBAU);
    f_0D5BBA();
}

// P1 0x0D5BBA..0x0D5C43, state
void CampaignActor::f_0D5BBA() {
    stand();
    if (!bit(0x13U, 6U)) fall_surface();
    tick();
    if (word(0x7CU) == 0U && sword(0x3CU) <= 0x140 && sword(0x3CU) >= 0 && sword(0x40U) <= 0x200 && sword(0x40U) >= 0x100) {
        set(0xD5C84U);
        f_0D5CC4();
        return;
    }
    if (word(0x6EU) != 0U) {
        f_0D5CC4();
        return;
    }
    const auto got = f_0D5D9C();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    const auto v = u16(peek16(a0 + 0x3CU) - word(0x3CU));
    if (carry || s16(bit(0x13U, 0U) ? v : 0U - v) >= 0) {
        f_0D5CC4();
        return;
    }
    set(0xD5C44U);
    f_0D5CC4();
}

// P1 0x0D5C44..0x0D5C59, state
void CampaignActor::f_0D5C44() {
    anim(0xD612AU, 0x100U);
    set(0xD5C5AU);
    f_0D5C5A();
}

// P1 0x0D5C5A..0x0D5C83, state
void CampaignActor::f_0D5C5A() {
    stand();
    if (!bit(0x13U, 6U)) fall_surface();
    if (!tick()) {
        f_0D5CC4();
        return;
    }
    set(0xD5BA4U);
    f_0D5CC4();
}

// P1 0x0D5C84..0x0D5C99, state
void CampaignActor::f_0D5C84() {
    anim(0xD6182U, 0x100U);
    set(0xD5C9AU);
    f_0D5C9A();
}

// P1 0x0D5C9A..0x0D5CC3, state
void CampaignActor::f_0D5C9A() {
    stand();
    if (!bit(0x13U, 6U)) fall_surface();
    if (!tick()) {
        f_0D5CC4();
        return;
    }
    set(0xD5B94U);
    f_0D5CC4();
}

// P1 0x0D5CC4..0x0D5D29, routine
void CampaignActor::f_0D5CC4() {
    if (word(0x7CU) != 0U) word(0x7CU, word(0x7CU) - 1U);
    if (offscreen(0xD650AU)) {
        leave();
        return;
    }
    hurt();
    if (!bit(0x14U, 7U)) return;
    f_090670();
    const auto got = spawn(0xD5DF6U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) {
        react();
        return;
    }
    inherit(a0, 0xFFF0U, 0x18U);
    react();
}

// P1 0x0D5D2A..0x0D5D9B, animation callback
void CampaignActor::f_0D5D2A() {
    if (offscreen(0xD650AU, false)) return;
    sound(0x10A4U);
    const auto got = spawn(0xD5ED0U, 0x1DU);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (carry) inherit(a0, 0xFFE8U, 0x1AU);
    w16(a0 + 0x70U, word(0x70U));
    w16(a0 + 0x72U, word(0x72U));
    const auto got_2 = spawn(0xD5E72U, 0x1DU);
    const auto a0_2 = u32(got_2.a0);
    const auto carry_2 = got_2.made;
    if (!carry_2) return;
    inherit(a0_2, 0U, 0U);
}

// P1 0x0D5D9C..0x0D5DF5, routine
auto CampaignActor::f_0D5D9C() -> R0D5D9C {
    u32 a0{};
    bool carry{};
    if (word(0x72U) == 0U) {
        const auto got = f_003400();
        a0 = got.a0;
        carry = got.carry;
        return {a0, carry};
    }
    if (f_0D4320(u8(0U)).d0 != 0U) {
        const auto got_2 = f_0032A8(u8(0U));
        const u32 a0_2 = got_2.a0;
        const auto carry_2 = got_2.carry;
        if (carry_2) return {a0_2, false};
    }
    if (f_0D4320(u8(1U)).d0 == 0U) {
        const auto got_3 = f_003400();
        a0 = got_3.a0;
        carry = got_3.carry;
        return {a0, carry};
    }
    const auto got_4 = f_0032A8(u8(1U));
    const u32 a0_3 = got_4.a0;
    const auto carry_3 = got_4.carry;
    if (carry_3) return {a0_3, false};
    const auto got_5 = f_003400();
    a0 = got_5.a0;
    carry = got_5.carry;
    return {a0, carry};
}

// P1 0x0D5DF6..0x0D5E31, state
void CampaignActor::f_0D5DF6() {
    lng(0x34U, 0x22222U);
    lng(0x78U, 0xFFFFDB98U);
    lng(0x30U, 0U);
    palette(0xA4U, 0U);
    anim(0xD6290U, 0x100U);
    set(0xD5E32U);
    f_0D5E32();
}

// P1 0x0D5E32..0x0D5E71, state
void CampaignActor::f_0D5E32() {
    collide_surface();
    if (bit(0x13U, 6U)) {
        leave();
        return;
    }
    lng(0x34U, lng(0x34U) + lng(0x78U));
    tick();
    if (!offscreen(0xD650AU)) return;
    leave();
}

// P1 0x0D5E72..0x0D5EA1, state
void CampaignActor::f_0D5E72() {
    word(0x64U, 0x8820U);
    word(0x1EU, 0x8820U);
    palette(0xA5U, 0U);
    anim(0xD623EU, 0x100U);
    set(0xD5EA2U);
    f_0D5EA2();
}

// P1 0x0D5EA2..0x0D5ECF, state
void CampaignActor::f_0D5EA2() {
    refresh();
    if (tick()) {
        leave();
        return;
    }
    if (!offscreen(0xD650AU, false)) return;
    leave();
}

// P1 0x0D5ED0..0x0D5F93, state
void CampaignActor::f_0D5ED0() {
    word(0x64U, 0xE0EFU);
    word(0x1EU, 0xE0EFU);
    palette(0xA5U, 0U);
    anim(0xD6336U, 0x100U);
    byte(0x13U) |= 0x20U;
    refresh();
    const auto d0 = u16(difficulty(0xF8714U));
    const auto got = f_0D5D9C();
    const u32 a0 = got.a0;
    const auto carry = got.carry;
    const u32 a0_2 = !carry ? a0 : a;
    const auto v = u16(r16(a0_2 + 0x3CU) - word(0x3CU));
    const u16 d0_2 = bit(0x13U, 0U) ? v : u16(0U - v);
    const u16 d0_3 = s16(d0_2) <= s16(d0) ? d0_2 : d0;
    const auto d0_4 = u16(s16(d0_3) >= 0x40 ? u32(d0_3) : 0x40U);
    const auto got_2 = f_073068(bit(0x13U, 0U) ? d0_4 : u16(0U - d0_4), u16(r16(a0_2 + 0x40U) + 0x10U - word(0x40U)), 0xFFFFAC60U, word(0x70U));
    const u32 d0_5 = got_2.d0;
    const u32 d1 = got_2.d1;
    lng(0x30U, d0_5);
    lng(0x34U, d1);
    lng(0x74U, 0U);
    lng(0x78U, 0xFFFFAC60U);
    byte(0x7FU) = 0U;
    byte(0x13U) &= 0xFEU;
    set(0xD5F94U);
}

// P1 0x0D7A80..0x0D7AA7, routine
bool CampaignActor::f_0D7A80(u16 d0) {
    const auto got = spawn(0xD7AA8U, 0U);
    const auto a0 = u32(got.a0);
    const auto carry = got.made;
    if (!carry) return carry;
    w16(a0 + 0x70U, d0);
    return true;
}

// P1 0x0D7AA8..0x0D7AD9, state
void CampaignActor::f_0D7AA8() {
    const u16 d0 = f_0D7AFE();
    word(0x6CU, d0);
    if (d0 >= 5U) {
        leave();
        return;
    }
    const auto d1 = u16(d0 * 4U);
    const auto v = u8(r16(s16(d1) + 0xD7B42U));
    word(0x6EU, r16(s16(d1) + 0xD7B44U));
    f_002790(v);
    set(0xD7ADAU);
    f_0D7ADA();
}

// P1 0x0D7ADA..0x0D7AFD, state
void CampaignActor::f_0D7ADA() {
    const u16 d0 = f_00170E();
    const auto v = u16(word(0x6EU) - d0);
    word(0x6EU, v);
    if (s16(v) >= 0) return;
    sound(word(0x70U));
    leave();
}

// P1 0x0D7AFE..0x0D7B41, routine
u16 CampaignActor::f_0D7AFE() {
    const auto v = u32(r16(0x10C31EU));
    if (u16(v) == 0U) return u16(0U);
    if (u16(v) == 1U) return u16(1U);
    if (u16(v) == 2U) return u16(2U);
    if (u16(v) == 3U) return u16(3U);
    if (u16(v) != 4U) return u16(0U);
    return u16(4U);
}

// P2 0x1E0000..0x1E004F, routine
void CampaignActor::f_2E0000(u16 d0) {
    u16 d0_2{};
    if (d0 == 0U) {
        d0_2 = d0;
    } else {
        const auto v = u16(r16(0x10F006U) + 1U);
        w16(0x10F006U, v);
        d0_2 = v;
    }
    u16 d1 = d0_2;
    u16 d2 = d0_2;
    u16 d0_3 = d0_2;
    u32 a0 = 0x100016U;
    auto d7 = u16(0x36U);
    while (ok) {
        w16(a0, d0_3);
        const auto v_2 = u16(d0_3 + d0_3);
        const u16 d0_4 = !carries<16>(d0_3, d0_3) ? v_2 : u16(~v_2);
        const u16 v_3 = rol16(u16((d1 + 0x22B7U) ^ d0_4), 1U);
        const u16 v_4 = rol16(u16((d2 + 0x4555U) ^ v_3), 1U);
        if (u16(d7 - 1U) == 0xFFFFU) break;
        d1 = v_3;
        d2 = v_4;
        d0_3 = rol16(u16(d0_4 ^ v_4), 1U);
        a0 = a0 + 2U;
        d7 = u16(d7 - 1U);
    }
    w32(0x100084U, a0);
}

// P2 0x1E05A0..0x1E05C1, routine
u16 CampaignActor::f_2E05A0(u16 d0, u16 d1) {
    const u16 d1_2 = s16(d1) >= 0 ? d1 : u16(0U - d1);
    const u16 d0_2 = s16(d0) >= 0 ? d0 : u16(0U - d0);
    if (d1_2 <= d0_2) return u16(d0_2 + (d1_2 >> 1));
    return u16((d0_2 >> 1) + d1_2);
}

// P2 0x1E7A56..0x1E7A5D, animation callback
void CampaignActor::f_2E7A56() {
    byte(0x13U) &= 0xBFU;
}

// P2 0x1F22A8..0x1F22BD, animation callback
void CampaignActor::f_2F22A8() {
    const auto a0 = u32(spawn(0x2F22BEU, 0x2CU).a0);
    f_002F9C(a0);
}

// P2 0x1F22BE..0x1F22EB, state
void CampaignActor::f_2F22BE() {
    f_003076(u16(0U), u16(0U));
    palette(0x204U, 0U);
    anim(0x2F2242U, 0x100U);
    set(0x2F22ECU);
    f_2F22EC();
}

// P2 0x1F22EC..0x1F2303, state
void CampaignActor::f_2F22EC() {
    refresh();
    if (!tick()) return;
    leave();
}

// P2 0x1F23A6..0x1F23D7, animation callback
void CampaignActor::f_2F23A6(u32 a0) {
    if (u8(f_08FD3E()) != 2U) return;
    const auto a0_2 = u32(spawn(0x2F23D8U, 0x2CU).a0);
    w16(a0_2 + 0x28U, r16(a0));
    w16(a0_2 + 0x2CU, r16(a0 + 2U));
    w16(a0_2 + 0x64U, r16(a0 + 4U));
}

// P2 0x1F23D8..0x1F2449, state
void CampaignActor::f_2F23D8() {
    palette(0x3BDU, 0U);
    anim(0x2F2304U, 0x100U);
    f_002FAA();
    if (bit(0x13U, 0U)) word(0x28U, 0U - word(0x28U));
    lng(0x38U, lng(0xCU) + 0x28U);
    f_00305A();
    const auto v = u16(r16(lng(0xCU) + 0x1EU) + word(0x64U));
    if (v < 0xE0EFU) {
        word(0x1EU, v);
        set(0x2F244AU);
        f_2F244A();
        return;
    }
    word(0x64U, 0x8834U);
    word(0x1EU, 0x8834U);
    set(0x2F244AU);
    f_2F244A();
}

// P2 0x1F244A..0x1F2461, state
void CampaignActor::f_2F244A() {
    refresh();
    if (!tick()) return;
    leave();
}

// The computed jump at P1 0x010E7E, routine
void CampaignActor::f_F10E7E(u32 a1) {
    switch (a1) {
    case 0x124FEU: {
        if (s32(u8(rng()) & 0xFU) >= 6) return;
        set(0x12192U);
        return;
    }
    case 0x12A26U: {
        word(0xA0U, word(0xA0U) << 1);
        return;
    }
    case 0x12A2CU: {
        word(0x82U, 0x4000U);
        return;
    }
    case 0x12A34U: {
        byte(0x85U) = 0xFFU;
        word(0x70U, 0xFFFFU);
        anim(0x1312CU, 0x100U);
        return;
    }
    case 0x12A52U: {
        byte(0x85U) = 0xFFU;
        word(0x70U, 0xFFFFU);
        anim(0x13138U, 0x100U);
        return;
    }
    case 0x12A70U: {
        byte(0x85U) = 0xFFU;
        word(0x70U, 0xFFFFU);
        anim(0x13162U, 0x100U);
        return;
    }
    case 0x12A8EU: {
        byte(0x85U) = 0xFFU;
        word(0x70U, 0xFFFFU);
        anim(0x1318CU, 0x100U);
        return;
    }
    case 0x12ACAU: {
        byte(0x85U) = 0xFFU;
        word(0x70U, 0U);
        anim(0x131E0U, 0x100U);
        return;
    }
    case 0x12AE8U: {
        byte(0x85U) = 0xFFU;
        word(0x70U, 0U);
        anim(0x131ECU, 0x100U);
        return;
    }
    case 0x12B60U: {
        byte(0x85U) = 0U;
        word(0x70U, 0U);
        anim(0x13294U, 0x100U);
        return;
    }
    case 0x12B7CU: {
        byte(0x85U) = 0U;
        word(0x70U, 0U);
        anim(0x133A0U, 0x100U);
        return;
    }
    case 0x12B98U: {
        byte(0x13U) |= 1U;
        return;
    }
    case 0x12BA0U: {
        byte(0x13U) &= 0xFEU;
        return;
    }
    case 0x2CDACU: {
        const auto v = word(0x40U);
        const auto d0 = u16(s16(v) > 0x1A0 ? 2U : (s16(v) > 0x160 ? 1U : 0U));
        const u16 d0_2 = !bit(0x13U, 0U) ? d0 : u16(d0 + 3U);
        sound(r16(s16(d0_2 + d0_2) + 0x2CFD8U));
        return;
    }
    case 0xAA42EU: {
        anim(0xAAC4CU, 0x100U);
        byte(0x90U) = 0U;
        return;
    }
    case 0xAA444U: {
        anim(0xAAC76U, 0x100U);
        return;
    }
    case 0xB83D6U: {
        anim(0xB8B9AU, 0x100U);
        return;
    }
    case 0xB83E8U: {
        anim(0xB8BB4U, 0x100U);
        return;
    }
    case 0xB83FAU: {
        word(0xA0U, 0x500U);
        anim(0xB8C46U, 0x100U);
        return;
    }
    case 0xB8412U: {
        word(0xA0U, 0x500U);
        anim(0xB8CECU, 0x100U);
        return;
    }
    default: fail();
    }
}

// The computed jump at P1 0x05729C, routine
u16 CampaignActor::f_F5729C(u32 a0) {
    switch (a0) {
    case 0x56E6EU: {
        const auto a0_2 = u32(spawn(0x56D78U, 0x1DU).a0);
        const u32 d3 = ((r16(0x10D5F2U) + 0x1FU) << 4) << 16;
        w32(a0_2 + 0x28U, d3);
        w32(a0_2 + 0x2CU, 0x580000U);
        w32(a0_2 + 0x38U, 0x10D5BEU);
        const auto a0_3 = u32(spawn(0x56D98U, 0x1DU).a0);
        const u32 d3_2 = ((r16(0x10D5F2U) + 0x1FU) << 4) << 16;
        w32(a0_3 + 0x28U, d3_2);
        w32(a0_3 + 0x2CU, 0x580000U);
        w32(a0_3 + 0x38U, 0x10D5BEU);
        return u16(d3_2);
    }
    case 0x56EE8U: {
        const auto a0_4 = u32(spawn(0x56DB8U, 0x1DU).a0);
        const u32 d3_3 = ((r16(0x10D5F2U) + 0x1FU) << 4) << 16;
        w32(a0_4 + 0x28U, d3_3);
        w32(a0_4 + 0x2CU, 0x580000U);
        w32(a0_4 + 0x38U, 0x10D5BEU);
        const auto a0_5 = u32(spawn(0x56DD8U, 0x1DU).a0);
        const u32 d3_4 = ((r16(0x10D5F2U) + 0x1FU) << 4) << 16;
        w32(a0_5 + 0x28U, d3_4);
        w32(a0_5 + 0x2CU, 0x580000U);
        w32(a0_5 + 0x38U, 0x10D5BEU);
        return u16(d3_4);
    }
    default: fail();
    }
    return {};
}

// The computed jump at P1 0x058722, routine
void CampaignActor::f_F58722(u32 a1) {
    switch (a1) {
    case 0x58858U: {
        f_058858();
        return;
    }
    case 0x5885AU: {
        f_05885A();
        return;
    }
    case 0x5888CU: {
        f_05888C();
        return;
    }
    default: fail();
    }
}

// The computed jump at P1 0x05875A, routine
void CampaignActor::f_F5875A(u32 a1) {
    switch (a1) {
    case 0x57E8EU: {
        f_057E8E();
        return;
    }
    case 0x57EC4U: {
        f_057EC4();
        return;
    }
    case 0x57EFAU: {
        f_057EFA();
        return;
    }
    case 0x57F48U: {
        f_057F48();
        return;
    }
    case 0x57F7EU: {
        f_057F7E();
        return;
    }
    case 0x57FCEU: {
        f_057FCE();
        return;
    }
    default: fail();
    }
}

// The computed jump at P1 0x05A356, routine
void CampaignActor::f_F5A356(u32 a4) {
    switch (a4) {
    case 0x5A3E8U: {
        f_05A3E8();
        return;
    }
    case 0x5A458U: {
        f_05A458();
        return;
    }
    case 0x5A492U: {
        f_05A492();
        return;
    }
    case 0x5A4D6U: {
        f_05A4D6();
        return;
    }
    case 0x5A4F6U: {
        f_05A4F6();
        return;
    }
    case 0x5A4FCU: {
        f_05A4FC();
        return;
    }
    case 0x5A532U: {
        f_05A532();
        return;
    }
    case 0x5A556U: {
        f_05A556();
        return;
    }
    case 0x5A560U: {
        f_05A560();
        return;
    }
    case 0x5A580U: {
        f_05A580();
        return;
    }
    case 0x5A586U: {
        f_05A586();
        return;
    }
    case 0x5A5A6U: {
        f_05A5A6();
        return;
    }
    default: fail();
    }
}

// The computed jump at P1 0x05DDF8, routine
void CampaignActor::f_F5DDF8(u32 a1) {
    switch (a1) {
    case 0x5D51EU: {
        f_05D51E();
        return;
    }
    case 0x5D712U: {
        f_05D712();
        return;
    }
    case 0x5D57CU: {
        f_05D57C();
        return;
    }
    case 0x5D5A4U: {
        f_05D5A4();
        return;
    }
    case 0x5D7B2U: {
        f_05D7B2();
        return;
    }
    case 0x5D61EU: {
        f_05D61E();
        return;
    }
    case 0x5D690U: {
        f_05D690();
        return;
    }
    case 0x5D616U: {
        f_05D616();
        return;
    }
    default: fail();
    }
}

// The computed jump at P1 0x05DE22, routine
void CampaignActor::f_F5DE22(u16 d0, u32 a0, u32 a1) {
    switch (a1) {
    case 0x5D182U: {
        f_05D182(d0, a0);
        return;
    }
    case 0x5D188U: {
        f_05D188(d0, a0);
        return;
    }
    case 0x5D194U: {
        f_05D194(d0, a0);
        return;
    }
    case 0x5D18EU: {
        f_05D18E(d0, a0);
        return;
    }
    case 0x5D19AU: {
        f_05D19A(d0, a0);
        return;
    }
    case 0x5D20AU: {
        f_05D20A(d0, a0);
        return;
    }
    case 0x5D260U: {
        f_05D260(d0, a0);
        return;
    }
    case 0x5D28EU: {
        f_05D28E(d0, a0);
        return;
    }
    case 0x5D1C6U: {
        f_05D1C6(d0, a0);
        return;
    }
    case 0x5D1CCU: {
        f_05D1CC(d0, a0);
        return;
    }
    case 0x5D1D2U: {
        f_05D1D2(d0, a0);
        return;
    }
    case 0x5D1D8U: {
        f_05D1D8(d0, a0);
        return;
    }
    case 0x5D338U: {
        f_05D338(d0, a0);
        return;
    }
    case 0x5D368U: {
        f_05D368(d0, a0);
        return;
    }
    case 0x5D2BCU: {
        f_05D2BC(d0, a0);
        return;
    }
    case 0x5D2FAU: {
        f_05D2FA(d0, a0);
        return;
    }
    default: fail();
    }
}

// The computed jump at P1 0x05DEF0, routine
void CampaignActor::f_F5DEF0(u32 a1) {
    switch (a1) {
    case 0x5D51EU: {
        f_05D51E();
        return;
    }
    case 0x5D712U: {
        f_05D712();
        return;
    }
    case 0x5D57CU: {
        f_05D57C();
        return;
    }
    case 0x5D5A4U: {
        f_05D5A4();
        return;
    }
    case 0x5D7B2U: {
        f_05D7B2();
        return;
    }
    case 0x5D61EU: {
        f_05D61E();
        return;
    }
    case 0x5D690U: {
        f_05D690();
        return;
    }
    case 0x5D616U: {
        f_05D616();
        return;
    }
    default: fail();
    }
}

// The computed jump at P1 0x078C32, routine
u16 CampaignActor::f_F78C32(u16 d0, u16 d1, u8 d2, u32 a0, u32 a1) {
    switch (a1) {
    case 0x78BD2U: {
        return f_078BD2(d0, d1, d2);
    }
    case 0x798FEU: {
        return f_0798FE(d0, d1, d2, a0).d0;
    }
    default: fail();
    }
    return {};
}

// The computed jump at P1 0x078CF4, routine
u16 CampaignActor::f_F78CF4(u16 d0, u16 d1, u8 d2, u32 a1) {
    switch (a1) {
    case 0x78BD2U: {
        return f_078BD2(d0, d1, d2);
    }
    default: fail();
    }
    return {};
}

// The computed jump at P1 0x078D5A, routine
u16 CampaignActor::f_F78D5A(u16 d0, u16 d1, u8 d2, u32 a1) {
    switch (a1) {
    case 0x78BD2U: {
        return f_078BD2(d0, d1, d2);
    }
    default: fail();
    }
    return {};
}

// The computed jump at P1 0x078EA2, routine
auto CampaignActor::f_F78EA2(u16 d0, u16 d1, u8 d2, u32 a0, u32 a1) -> RF78EA2 {
    switch (a1) {
    case 0x19E4U: {   // the writer of the developers' menu: 0x0798FE with other colors for the window in front
        const auto got = f_0798FE(d0, u8(d1) == 3U ? u16((d1 & 0xFF00U) | 0x6BU) : d1, d2, a0);
        return {got.d0, got.a0};
    }
    case 0x7A220U:    // the menu's writer, but for letters that another window covers; the next one takes their place
        return f_07A230(d0) ? RF78EA2{d0, a0} : f_F78EA2(d0, d1, d2, a0, r32(0x10664CU));
    case 0x78BD2U: {
        const u16 d0_2 = f_078BD2(d0, d1, d2);
        return {d0_2, a0};
    }
    case 0x798FEU: {
        const auto got = f_0798FE(d0, d1, d2, a0);
        const u16 d0_3 = got.d0;
        const u32 a0_2 = got.a0;
        return {d0_3, a0_2};
    }
    default: fail();
    }
    return {};
}

// The computed jump at P1 0x078F8A, routine
auto CampaignActor::f_F78F8A(u16 d0, u16 d1, u16 d2, u32 a0, u32 a1) -> RF78F8A {
    switch (a1) {
    case 0x78BD2U: {
        const u16 d0_2 = f_078BD2(d0, d1, u8(d2));
        return {d0_2, d1, d2, a0};
    }
    case 0x798FEU: {
        const auto got = f_0798FE(d0, d1, u8(d2), a0);
        const u16 d0_3 = got.d0;
        const u32 a0_2 = got.a0;
        return {d0_3, d1, d2, a0_2};
    }
    case 0xC57CAU: {
        const auto got_2 = f_0C57CA(d0, d1, d2, a0);
        const u16 d0_4 = got_2.d0;
        const u16 d1_2 = got_2.d1;
        const u16 d2_2 = got_2.d2;
        const u32 a0_3 = got_2.a0;
        return {d0_4, d1_2, d2_2, a0_3};
    }
    default: fail();
    }
    return {};
}

// The computed jump at P1 0x078FB0, routine
auto CampaignActor::f_F78FB0(u16 d0, u16 d1, u16 d2, u32 a0, u32 a1) -> RF78FB0 {
    switch (a1) {
    case 0x78BD2U: {
        const u16 d0_2 = f_078BD2(d0, d1, u8(d2));
        return {d0_2, d1, d2, a0};
    }
    case 0x798FEU: {
        const auto got = f_0798FE(d0, d1, u8(d2), a0);
        const u16 d0_3 = got.d0;
        const u32 a0_2 = got.a0;
        return {d0_3, d1, d2, a0_2};
    }
    case 0xC57CAU: {
        const auto got_2 = f_0C57CA(d0, d1, d2, a0);
        const u16 d0_4 = got_2.d0;
        const u16 d1_2 = got_2.d1;
        const u16 d2_2 = got_2.d2;
        const u32 a0_3 = got_2.a0;
        return {d0_4, d1_2, d2_2, a0_3};
    }
    default: fail();
    }
    return {};
}

// The computed jump at P1 0x078FE0, routine
auto CampaignActor::f_F78FE0(u16 d0, u16 d1, u16 d2, u32 a0, u32 a1) -> RF78FE0 {
    switch (a1) {
    case 0x78BD2U: {
        const u16 d0_2 = f_078BD2(d0, d1, u8(d2));
        return {d0_2, d1, d2};
    }
    case 0x798FEU: {
        const u16 d0_3 = f_0798FE(d0, d1, u8(d2), a0).d0;
        return {d0_3, d1, d2};
    }
    case 0xC57CAU: {
        const auto got = f_0C57CA(d0, d1, d2, a0);
        const u16 d0_4 = got.d0;
        const u16 d1_2 = got.d1;
        const u16 d2_2 = got.d2;
        return {d0_4, d1_2, d2_2};
    }
    default: fail();
    }
    return {};
}

// The computed jump at P1 0x0C57E4, routine
u16 CampaignActor::f_FC57E4(u16 d2, u32 a0) {
    switch (a0) {
    case 0xC5800U: {
        return f_0C5800();
    }
    case 0xC5816U: {
        f_0C5816();
        return d2;
    }
    case 0xC51FCU: {
        f_0C51FC();
        return d2;
    }
    default: fail();
    }
    return {};
}

// The computed jump at P1 0x0C8AF2, routine
void CampaignActor::f_FC8AF2(u32 a0) {
    switch (a0) {
    case 0xC8B24U: {
        f_0C8B24();
        return;
    }
    case 0xC8B58U: {
        f_0C8B58();
        return;
    }
    case 0xC8A40U: {
        f_0C8A40();
        return;
    }
    case 0xC8A58U: {
        f_0C8A58();
        return;
    }
    case 0xC8B68U: {
        f_0C8B68();
        return;
    }
    case 0xC8B78U: {
        f_0C8B78();
        return;
    }
    default: fail();
    }
}

// The computed jump at P1 0x0C9582, routine
void CampaignActor::f_FC9582(u32 a0) {
    switch (a0) {
    case 0xC974CU: {
        f_0C974C();
        return;
    }
    case 0xC9792U: {
        f_0C9792();
        return;
    }
    case 0xC9806U: {
        f_0C9806();
        return;
    }
    case 0xC987CU: {
        f_0C987C();
        return;
    }
    case 0xC98F2U: {
        f_0C98F2();
        return;
    }
    case 0xC9968U: {
        f_0C9968();
        return;
    }
    case 0xC99B6U: {
        f_0C99B6();
        return;
    }
    case 0xC99CEU: {
        f_0C99CE();
        return;
    }
    case 0xC99E6U: {
        f_0C99E6();
        return;
    }
    case 0xC99FEU: {
        f_0C99FE();
        return;
    }
    case 0xC9A16U: {
        f_0C9A16();
        return;
    }
    case 0xC9A2EU: {
        f_0C9A2E();
        return;
    }
    case 0xC9A46U: {
        f_0C9A46();
        return;
    }
    case 0xC9A5EU: {
        f_0C9A5E();
        return;
    }
    case 0xC9A76U: {
        f_0C9A76();
        return;
    }
    case 0xC9A8EU: {
        f_0C9A8E();
        return;
    }
    case 0xC9AA6U: {
        f_0C9AA6();
        return;
    }
    case 0xC9ABEU: {
        f_0C9ABE();
        return;
    }
    case 0xC9AD6U: {
        f_0C9AD6();
        return;
    }
    case 0xC9AEEU: {
        f_0C9AEE();
        return;
    }
    case 0xC9B06U: {
        f_0C9B06();
        return;
    }
    case 0xC9B1EU: {
        f_0C9B1E();
        return;
    }
    case 0xC9B36U: {
        f_0C9B36();
        return;
    }
    case 0xC9B4EU: {
        f_0C9B4E();
        return;
    }
    case 0xC9B66U: {
        f_0C9B66();
        return;
    }
    case 0xC9B7EU: {
        f_0C9B7E();
        return;
    }
    case 0xC9B96U: {
        f_0C9B96();
        return;
    }
    case 0xC9BAEU: {
        f_0C9BAE();
        return;
    }
    case 0xC9C02U: {
        f_0C9C02();
        return;
    }
    case 0xC9C1AU: {
        f_0C9C1A();
        return;
    }
    case 0xC9C6EU: {
        f_0C9C6E();
        return;
    }
    case 0xC9CA2U: {
        f_0C9CA2();
        return;
    }
    default: fail();
    }
}

// The computed jump at P1 0x0C95B0, routine
void CampaignActor::f_FC95B0(u32 a0) {
    switch (a0) {
    case 0xC96EAU: {
        f_0C96EA();
        return;
    }
    default: fail();
    }
}

// The computed jump at P1 0x0C9626, routine
void CampaignActor::f_FC9626(u32 a0) {
    switch (a0) {
    case 0xC9704U: {
        f_0C9704();
        return;
    }
    case 0xC9728U: {
        f_0C9728();
        return;
    }
    case 0xC9734U: {
        f_0C9734();
        return;
    }
    case 0xC9740U: {
        f_0C9740();
        return;
    }
    default: fail();
    }
}

// The computed jump at P1 0x0D3FE2, routine
auto CampaignActor::f_FD3FE2(u8 d0, u8 d1, u32 a1) -> RFD3FE2 {
    switch (a1) {
    case 0x92174U: {
        const u8 d0_2 = f_092174(d0);
        return {d0_2, d1};
    }
    case 0x922A6U: {
        const auto got = f_0922A6(d0, d1);
        const u8 d0_3 = got.d0;
        const u8 d1_2 = got.d1;
        return {d0_3, d1_2};
    }
    default: fail();
    }
    return {};
}

}  // namespace mslug2::recomp
