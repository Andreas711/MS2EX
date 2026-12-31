#include "support.h"

int stage_video() {
    // Slice AD: Menu Cursor Arrow Erase/Draw, Menu Frame Tick Animator/Input, Fade Ramp LUT & U32 Quicksort
    {
        CartridgeRam ram{};
        const auto get16 = [&](std::uint32_t addr) -> std::uint16_t {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            return static_cast<std::uint16_t>((static_cast<std::uint16_t>(ram.bytes[off]) << 8U) | ram.bytes[off + 1U]);
        };
        const auto get32 = [&](std::uint32_t addr) -> std::uint32_t {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            return (static_cast<std::uint32_t>(ram.bytes[off]) << 24U) |
                   (static_cast<std::uint32_t>(ram.bytes[off + 1U]) << 16U) |
                   (static_cast<std::uint32_t>(ram.bytes[off + 2U]) << 8U) |
                   static_cast<std::uint32_t>(ram.bytes[off + 3U]);
        };
        const auto put32 = [&](std::uint32_t addr, std::uint32_t val) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            ram.bytes[off] = static_cast<std::uint8_t>(val >> 24U);
            ram.bytes[off + 1U] = static_cast<std::uint8_t>(val >> 16U);
            ram.bytes[off + 2U] = static_cast<std::uint8_t>(val >> 8U);
            ram.bytes[off + 3U] = static_cast<std::uint8_t>(val);
        };

        // 1. Empty stack tick_menu_frame_in_work_ram returns 0xFFFF.
        put32(kMenuTopWindowPtrAddress, kMenuStackBaseAddress);
        const auto empty_tick = tick_menu_frame_in_work_ram(ram, {});
        if (empty_tick.active || empty_tick.return_d0 != 0xFFFFU || empty_tick.cursor_erase.erased) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Build synthetic ROM with tick callback, leading separator, two active items, and Fade Ramp LUT.
        std::vector<std::uint8_t> ad_p1(kLspcPaletteFadeRampLutOffset + kLspcPaletteFadeRampLutSize, 0U);
        const auto write_str = [&](std::uint32_t addr, const char* s) {
            std::size_t p = addr;
            for (; *s != '\0'; ++s, ++p) ad_p1[p] = static_cast<std::uint8_t>(*s);
            ad_p1[p] = 0U;
        };
        const auto write_be32 = [&](std::uint32_t addr, std::uint32_t v) {
            ad_p1[addr + 0U] = static_cast<std::uint8_t>(v >> 24U);
            ad_p1[addr + 1U] = static_cast<std::uint8_t>(v >> 16U);
            ad_p1[addr + 2U] = static_cast<std::uint8_t>(v >> 8U);
            ad_p1[addr + 3U] = static_cast<std::uint8_t>(v);
        };
        write_str(0x002000U, "DBG");
        write_str(0x002010U, "FIRST");
        write_str(0x002020U, "SECOND");
        constexpr std::uint32_t kMenuTbl = 0x002100U;
        write_be32(kMenuTbl + 0x00U, 0x00002000U); // title
        ad_p1[kMenuTbl + 0x04U] = 0x08U;           // min_width
        ad_p1[kMenuTbl + 0x05U] = 0x04U;           // min_height
        write_be32(kMenuTbl + 0x06U, 0x00083333U); // per-frame tick callback
        // item 0: leading separator (null handler -> skipped when open animation completes!)
        write_be32(kMenuTbl + 0x0CU, 0xFFFFFFFEU);
        write_be32(kMenuTbl + 0x10U, 0x00000000U);
        // item 1: active handler 0x00084444
        write_be32(kMenuTbl + 0x14U, 0x00002010U);
        write_be32(kMenuTbl + 0x18U, 0x00084444U);
        // item 2: active handler 0x00085555
        write_be32(kMenuTbl + 0x1CU, 0x00002020U);
        write_be32(kMenuTbl + 0x20U, 0x00085555U);
        // terminator
        write_be32(kMenuTbl + 0x24U, 0xFFFFFFFFU);

        // Push root window + nested child window (height = max(4, 3+2) = 5, cnt starts at 2).
        const auto root_push = reset_and_push_menu_window_in_work_ram(ram, ad_p1, kMenuTbl, 4U, 4U);
        const auto child_push = push_menu_window_in_work_ram(ram, ad_p1, kMenuTbl, 6U, 8U);
        if (!root_push.pushed || !child_push.pushed || child_push.height != 5U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // State 1 opening frames: cnt 2 -> 3 -> 4 -> 5, then full open skips item 0 separator -> selects item 1 & dispatches event 6.
        const auto o1 = tick_menu_frame_in_work_ram(ram, ad_p1);
        const auto o2 = tick_menu_frame_in_work_ram(ram, ad_p1);
        const auto o3 = tick_menu_frame_in_work_ram(ram, ad_p1);
        const auto o4 = tick_menu_frame_in_work_ram(ram, ad_p1);
        if (!o1.anim_box_draw_planned || o1.anim_box_height_d7 != 2U ||
            o2.anim_box_height_d7 != 3U || o3.anim_box_height_d7 != 4U ||
            !o4.full_open_redraw_planned || o4.trapped ||
            !o4.item_event_dispatched || o4.item_event_d0 != 6U || o4.item_event_handler != 0x00084444U ||
            ram.bytes[(child_push.window_address - kWorkRamBaseAddress) + 5U] != 1U ||
            ram.bytes[kMenuAnimStateAddress - kWorkRamBaseAddress] != 0U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // State 0 interactive tick with synthetic pending event (0x02) + P1 Down (0x02) input edge:
        // erases no previous arrow (0x106650 was 0), dispatches tick cb + pending event 2 on item 1, steps 1->2, draws cursor arrow.
        ram.bytes[(child_push.window_address - kWorkRamBaseAddress) + 0x0CU] = 0x02U;
        ram.bytes[kMenuP1InputEdgeAddress - kWorkRamBaseAddress] = 0x02U;
        const auto it1 = tick_menu_frame_in_work_ram(ram, ad_p1);
        const std::uint16_t expected_arrow_vram = static_cast<std::uint16_t>(0x7000U + (7U << 5U) + 11U);
        if (it1.handled_state != 0U || it1.cursor_erase.erased ||
            !it1.tick_callback_planned || it1.tick_callback_address != 0x00083333U ||
            !it1.pending_event_dispatched || it1.pending_event_d0 != 2U || it1.pending_event_handler != 0x00084444U ||
            !it1.cursor_stepped || !it1.item_event_dispatched || it1.item_event_d0 != 0U || it1.item_event_handler != 0x00085555U ||
            !it1.cursor_draw.valid || it1.cursor_draw.vram_d0 != expected_arrow_vram ||
            get16(kMenuCursorSavedVramAddress) != expected_arrow_vram ||
            ram.bytes[kMenuSystemFlagAddress - kWorkRamBaseAddress] != 0xFFU) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Next interactive tick with P1 A button (0x10): must erase previous arrow, keep cursor at 2, dispatch event 3 -> 0x00085555.
        ram.bytes[kMenuP1InputEdgeAddress - kWorkRamBaseAddress] = 0x10U;
        const auto it2 = tick_menu_frame_in_work_ram(ram, ad_p1);
        if (!it2.cursor_erase.erased || it2.cursor_erase.saved_vram_d0 != expected_arrow_vram ||
            it2.cursor_erase.draw_calls != 2U || it2.cursor_stepped ||
            !it2.item_event_dispatched || it2.item_event_d0 != 3U || it2.item_event_handler != 0x00085555U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // State 2 close animation: close top window (cnt=5 -> decrements 4,3,2 drawing partial box, then 1 pops to root_push and redraws 1 window).
        if (!close_top_menu_window_in_work_ram(ram)) return stage_failure(__FILE__, __LINE__);
        const auto c1 = tick_menu_frame_in_work_ram(ram, ad_p1);
        const auto c2 = tick_menu_frame_in_work_ram(ram, ad_p1);
        const auto c3 = tick_menu_frame_in_work_ram(ram, ad_p1);
        const auto c4 = tick_menu_frame_in_work_ram(ram, ad_p1);
        if (c1.handled_state != 2U || !c1.cursor_erase.erased || c1.anim_box_height_d7 != 4U ||
            c1.close_blank_width != child_push.width ||
            c2.anim_box_height_d7 != 3U || c3.anim_box_height_d7 != 2U ||
            !c4.closed_and_popped || c4.remaining_windows_redrawn != 1U ||
            get32(kMenuTopWindowPtrAddress) != root_push.window_address ||
            get32(kMenuActiveWindowPtrAddress) != root_push.window_address ||
            ram.bytes[kMenuAnimStateAddress - kWorkRamBaseAddress] != 0U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 2. P1 0x07A652..0x07A751: lookup_lspc_palette_fade_ramp_lut
        ad_p1[kLspcPaletteFadeRampLutOffset + (8U << 4U) + 12U] = 0x07U;
        const auto lut_hit = lookup_lspc_palette_fade_ramp_lut(ad_p1, 8U, 12U);
        if (!lut_hit || *lut_hit != 0x07U ||
            lookup_lspc_palette_fade_ramp_lut(ad_p1, 16U, 0U).has_value() ||
            lookup_lspc_palette_fade_ramp_lut(std::span<const std::uint8_t>{ad_p1}.first(kLspcPaletteFadeRampLutOffset + 255U), 0U, 0U).has_value()) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 3. P1 0x07A752..0x07A801: sort_u32_range_quicksort (empty, 1-elem, duplicates, equal, 33-bit extremes)
        std::array<std::uint32_t, 7> arr{
            0xFFFFFFFFU, 0x00000005U, 0x80000000U, 0x00000000U, 0x00000005U, 0x7FFFFFFFU, 0x00000001U};
        sort_u32_range_quicksort(arr);
        if (arr != std::array<std::uint32_t, 7>{
                0x00000000U, 0x00000001U, 0x00000005U, 0x00000005U, 0x7FFFFFFFU, 0x80000000U, 0xFFFFFFFFU}) {
            return stage_failure(__FILE__, __LINE__);
        }
        std::array<std::uint32_t, 4> same{0x12345678U, 0x12345678U, 0x12345678U, 0x12345678U};
        sort_u32_range_quicksort(same);
        // D2 = the last pivot, D5 = the smallest value of the last upper part, not the largest value.
        std::array<std::uint32_t, 4> split{0x10U, 0x20U, 0xA0U, 0x90U};
        const auto left = sort_u32_range_quicksort(split);
        if (left.d2 != 0x58U || left.d5 != 0x90U || split != std::array<std::uint32_t, 4>{0x10U, 0x20U, 0x90U, 0xA0U})
            return stage_failure(__FILE__, __LINE__);
        sort_u32_range_quicksort(std::span<std::uint32_t>{});
        constexpr std::uint32_t kSortAddr = 0x00104000U;
        put32(kSortAddr + 0U, 0x00000030U);
        put32(kSortAddr + 4U, 0x00000010U);
        put32(kSortAddr + 8U, 0x00000020U);
        if (!sort_u32_range_quicksort_in_work_ram(ram, kSortAddr, kSortAddr + 12U) ||
            sort_u32_range_quicksort_in_work_ram(ram, kSortAddr + 1U, kSortAddr + 5U) ||
            get32(kSortAddr + 0U) != 0x00000010U || get32(kSortAddr + 4U) != 0x00000020U ||
            get32(kSortAddr + 8U) != 0x00000030U) {
            return stage_failure(__FILE__, __LINE__);
        }
    }

    // Slice AE: Fix-Layer Tile Block, ASCII Char, Hex Formatters & Menu Window Border/Box/Item Renderers
    {
        // 1. P1 0x078B98..0x078BD1: plan_fix_draw_tile_block (2x2 + low-byte wrap + >= 0x7500 trap)
        const auto blk = plan_fix_draw_tile_block(0x7021U, 0x03F3U, 2U, 2U);
        if (blk.trapped || blk.writes.size() != 4U ||
            blk.writes[0].vram_address != 0x7021U || blk.writes[0].tile_word != 0x03F3U ||
            blk.writes[1].vram_address != 0x7022U || blk.writes[1].tile_word != 0x0303U ||
            blk.writes[2].vram_address != 0x7041U || blk.writes[2].tile_word != 0x03F4U ||
            blk.writes[3].vram_address != 0x7042U || blk.writes[3].tile_word != 0x0304U ||
            blk.final_vram_d0 != 0x7061U || blk.final_tile_d1 != 0x03F5U) {
            return stage_failure(__FILE__, __LINE__);
        }
        const auto blk_trap = plan_fix_draw_tile_block(0x74FFU, 0x0300U, 1U, 2U);
        if (!blk_trap.trapped || blk_trap.writes.size() != 1U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 2. P1 0x078BD2..0x078C9F: char draw + hex formatters (space-padded & compact) + LUT reader
        const auto ch_a = plan_fix_draw_char_ascii(0x7040U, 0x0103U, 'A');
        const auto ch_sp = plan_fix_draw_char_ascii(0x7040U, 0x0F03U, ' ');
        if (ch_a.tile_word != 0x1341U || ch_a.next_vram_d0 != 0x7060U || ch_sp.tile_word != 0xF320U) {
            return stage_failure(__FILE__, __LINE__);
        }
        std::vector<std::uint8_t> ae_p1(kFixHexDigitsAsciiTableOffset + kFixHexDigitsAsciiTableSize, 0U);
        static constexpr char kHexLut[17] = {
            '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F', ' '};
        for (std::size_t i = 0U; i < 17U; ++i) {
            ae_p1[kFixHexDigitsAsciiTableOffset + i] = static_cast<std::uint8_t>(kHexLut[i]);
        }
        const auto lut = read_fix_hex_digits_ascii_table(ae_p1);
        if (!lut || (*lut)[16] != ' ' ||
            read_fix_hex_digits_ascii_table(std::span<const std::uint8_t>{ae_p1}.first(kFixHexDigitsAsciiTableOffset + 17U)).has_value()) {
            return stage_failure(__FILE__, __LINE__);
        }
        const std::array<std::uint8_t, 2> val4a{0x00U, 0x4AU};
        const std::array<std::uint8_t, 2> val00{0x00U, 0x00U};
        const auto pad4 = plan_fix_draw_hex_digits_space_padded_default(ae_p1, val4a, 0x7040U, 0x0003U, 0U, 4U);
        const auto pad4_nz = plan_fix_draw_hex_digits_space_padded(ae_p1, val4a, 0x7040U, 0x0003U, 1U, 4U);
        const auto pad4_zero = plan_fix_draw_hex_digits_space_padded_default(ae_p1, val00, 0x7040U, 0x0003U, 0U, 4U);
        const auto cmp4 = plan_fix_draw_hex_digits_compact_default(ae_p1, val4a, 0x7040U, 0x0003U, 4U);
        const auto cmp4_zero = plan_fix_draw_hex_digits_compact(ae_p1, val00, 0x7040U, 0x0003U, 4U);
        if (!pad4 || pad4->text != "  4A" || pad4->writes.size() != 4U || pad4->next_vram_d0 != 0x70C0U ||
            !pad4_nz || pad4_nz->text != "004A" ||
            !pad4_zero || pad4_zero->text != "   0" ||
            !cmp4 || cmp4->text != "4A" || cmp4->writes.size() != 2U || cmp4->next_vram_d0 != 0x7080U ||
            !cmp4_zero || cmp4_zero->text != "0" || cmp4_zero->writes.size() != 1U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 3. P1 0x079E9E..0x07A14F: menu border/partial box + centered title + divider + items
        CartridgeRam ram{};
        const auto write_str = [&](std::uint32_t addr, const char* s) {
            std::size_t p = addr;
            for (; *s != '\0'; ++s, ++p) ae_p1[p] = static_cast<std::uint8_t>(*s);
            ae_p1[p] = 0U;
        };
        const auto write_be32 = [&](std::uint32_t addr, std::uint32_t v) {
            ae_p1[addr + 0U] = static_cast<std::uint8_t>(v >> 24U);
            ae_p1[addr + 1U] = static_cast<std::uint8_t>(v >> 16U);
            ae_p1[addr + 2U] = static_cast<std::uint8_t>(v >> 8U);
            ae_p1[addr + 3U] = static_cast<std::uint8_t>(v);
        };
        write_str(0x002000U, "TITLE"); // len 5 -> width=8 -> delta=3 -> shift_cols=1
        write_str(0x002010U, "GO");
        constexpr std::uint32_t kDrawTbl = 0x002100U;
        write_be32(kDrawTbl + 0x00U, 0x00002000U);
        ae_p1[kDrawTbl + 0x04U] = 8U; // min_width=8
        ae_p1[kDrawTbl + 0x05U] = 5U; // min_height=5
        // item 0: string "GO" + handler 0x00081111
        write_be32(kDrawTbl + 0x0CU, 0x00002010U);
        write_be32(kDrawTbl + 0x10U, 0x00081111U);
        // item 1: divider (0xFFFFFFFE, null handler)
        write_be32(kDrawTbl + 0x14U, 0xFFFFFFFEU);
        write_be32(kDrawTbl + 0x18U, 0x00000000U);
        // item 2: blank label (0x00000000) WITH active handler 0x00082222
        write_be32(kDrawTbl + 0x1CU, 0x00000000U);
        write_be32(kDrawTbl + 0x20U, 0x00082222U);
        write_be32(kDrawTbl + 0x24U, 0xFFFFFFFFU);

        const auto w0 = reset_and_push_menu_window_in_work_ram(ram, ae_p1, kDrawTbl, 4U, 4U);
        if (!w0.pushed || w0.width != 8U || w0.height != 5U) {
            return stage_failure(__FILE__, __LINE__);
        }
        const auto brd = plan_menu_draw_window_border_in_work_ram(ram);
        const auto part2 = plan_menu_draw_partial_box_in_work_ram(ram, 2U);
        const auto items = plan_menu_draw_window_items_in_work_ram(ram, ae_p1);
        // 8x5 full border = 40 tiles (0x0BF4..0x0BF7), partial height 2 = 16 tiles (top+bottom rows only)
        if (!brd.valid || brd.palette_high != 0x0B00U || brd.writes.size() != 40U ||
            brd.writes[0].tile_word != 0x0BF4U || brd.writes[1].tile_word != 0x0BF0U ||
            brd.writes[7].tile_word != 0x0BF5U || brd.writes[8].tile_word != 0x0BF2U ||
            brd.writes[9].tile_word != 0x0B60U || brd.writes[15].tile_word != 0x0BF3U ||
            brd.writes[32].tile_word != 0x0BF6U || brd.writes[39].tile_word != 0x0BF7U ||
            !part2.valid || part2.writes.size() != 16U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Items: centered title at start(0x7084) + (1<<5) = 0x70A4 (0x0103), item0 draw (0x70E5, 0x0003),
        // divider width=8 -> F8 + 4*F9 + FA (6 writes), blank item2 still emits event 5 (2 item_events total)!
        if (!items.valid || !items.title_draw ||
            items.title_draw->vram_d0 != 0x70A4U || items.title_draw->attr_d1 != 0x0103U ||
            items.item_draws.size() != 1U || items.item_draws[0].vram_d0 != 0x70E5U || items.item_draws[0].attr_d1 != 0x0003U ||
            items.divider_writes.size() != 6U || items.divider_writes[0].tile_word != 0x0BF8U ||
            items.divider_writes[1].tile_word != 0x0BF9U || items.divider_writes[5].tile_word != 0x0BFAU ||
            items.item_events.size() != 2U || items.item_events[1].item_index != 2U || items.item_events[1].event_d0 != 5U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Nested window dims lower window (0xFB00) and clips overlapping cells completely out of writes.
        const auto w1 = push_menu_window_in_work_ram(ram, ae_p1, kDrawTbl, 4U, 4U);
        if (!w1.pushed) return stage_failure(__FILE__, __LINE__);
        const std::size_t active_off = static_cast<std::size_t>(kMenuActiveWindowPtrAddress - kWorkRamBaseAddress);
        ram.bytes[active_off + 0U] = static_cast<std::uint8_t>(w0.window_address >> 24U);
        ram.bytes[active_off + 1U] = static_cast<std::uint8_t>(w0.window_address >> 16U);
        ram.bytes[active_off + 2U] = static_cast<std::uint8_t>(w0.window_address >> 8U);
        ram.bytes[active_off + 3U] = static_cast<std::uint8_t>(w0.window_address);
        const auto brd_occ = plan_menu_draw_window_border_in_work_ram(ram);
        if (!brd_occ.valid || brd_occ.palette_high != 0xFB00U || !brd_occ.writes.empty()) {
            return stage_failure(__FILE__, __LINE__);
        }
    }

    // Slice AF: Fix-Layer Decimal Formatters, Escape-Sequence String Engine & Streaming Printf
    {
        std::vector<std::uint8_t> af_p1(kFixPrintfHexDigitsTableOffset + kFixPrintfHexDigitsTableSize, 0U);
        static constexpr std::array<std::uint16_t, 6> kPow10{0U, 1U, 10U, 100U, 1000U, 10000U};
        for (std::size_t i = 0U; i < 6U; ++i) {
            af_p1[kFixDecPowersOf10TableOffset + i * 2U + 0U] = static_cast<std::uint8_t>(kPow10[i] >> 8U);
            af_p1[kFixDecPowersOf10TableOffset + i * 2U + 1U] = static_cast<std::uint8_t>(kPow10[i]);
        }
        static constexpr char kHexLut[17] = {
            '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'A', 'B', 'C', 'D', 'E', 'F', ' '};
        for (std::size_t i = 0U; i < 17U; ++i) {
            af_p1[kFixHexDigitsAsciiTableOffset + i] = static_cast<std::uint8_t>(kHexLut[i]);
            af_p1[kFixPrintfHexDigitsTableOffset + i] = static_cast<std::uint8_t>(kHexLut[i]);
        }

        // 1. P1 0x078CFC..0x078D07 & 0x078CA0..0x078D63: decimal space-padded & compact
        const auto pows = read_fix_dec_u16_powers_of_10_table(af_p1);
        const auto ph_lut = read_fix_printf_hex_digits_ascii_table(af_p1);
        if (!pows || *pows != kPow10 || !ph_lut || (*ph_lut)[16] != ' ') {
            return stage_failure(__FILE__, __LINE__);
        }
        const auto d_sp = plan_fix_draw_u16_dec_space_padded(af_p1, 42U, 0x7040U, 0x0003U, 0U, 5U);
        const auto d_nz = plan_fix_draw_u16_dec_space_padded(af_p1, 42U, 0x7040U, 0x0003U, 1U, 5U);
        const auto d_z = plan_fix_draw_u16_dec_space_padded(af_p1, 0U, 0x7040U, 0x0003U, 0U, 5U);
        const auto d_max = plan_fix_draw_u16_dec_space_padded(af_p1, 65535U, 0x7040U, 0x0003U, 0U, 5U);
        const auto d_cmp = plan_fix_draw_u16_dec_compact(af_p1, 42U, 0x7040U, 0x0003U, 0U, 5U);
        const auto d_cmp0 = plan_fix_draw_u16_dec_compact(af_p1, 0U, 0x7040U, 0x0003U, 0U, 5U);
        if (!d_sp || d_sp->text != "   42" || d_sp->writes.size() != 5U ||
            !d_nz || d_nz->text != "00042" ||
            !d_z || d_z->text != "    0" ||
            !d_max || d_max->text != "65535" ||
            !d_cmp || d_cmp->text != "42" || d_cmp->writes.size() != 2U || d_cmp->next_vram_d0 != 0x7080U ||
            !d_cmp0 || d_cmp0->text != "0" || d_cmp0->writes.size() != 1U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 2. P1 0x078D64..0x078DAD & 0x078DC0..0x078DEF: hex digit extractor & decimal parser
        const std::array<std::uint8_t, 2> hex4a{0x00U, 0x4AU};
        const std::array<std::uint8_t, 2> hex00{0x00U, 0x00U};
        if (extract_fix_hex_digit_char(af_p1, hex4a, 4U, 1U, 0U) != ' ' ||
            extract_fix_hex_digit_char(af_p1, hex4a, 4U, 2U, 0U) != ' ' ||
            extract_fix_hex_digit_char(af_p1, hex4a, 4U, 3U, 0U) != '4' ||
            extract_fix_hex_digit_char(af_p1, hex4a, 4U, 4U, 0U) != 'A' ||
            extract_fix_hex_digit_char(af_p1, hex4a, 4U, 1U, 0xFFU) != '0' ||
            extract_fix_hex_digit_char(af_p1, hex00, 4U, 4U, 0U) != '0' ||
            extract_fix_hex_digit_char(af_p1, hex4a, 4U, 5U, 0U).has_value()) {
            return stage_failure(__FILE__, __LINE__);
        }
        const std::array<std::uint8_t, 5> dec_ok{'1', '2', '3', 'x', 0U};
        const std::array<std::uint8_t, 4> dec_bad{'x', '1', '2', 0U};
        const auto p_ok = parse_fix_unsigned_decimal_u16(dec_ok, 0U);
        const auto p_bad = parse_fix_unsigned_decimal_u16(dec_bad, 0U);
        if (!p_ok.valid || p_ok.value_d7 != 123U || p_ok.next_offset != 3U ||
            p_bad.valid || p_bad.value_d7 != 0xFFFFU) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 3. P1 0x078DF0..0x078EC9: escaped strings (\p, \c, \n, \l, \\) + strlen + padded draw
        const std::vector<std::uint8_t> esc_bytes{
            'A', '\\', 'p', 0x05U, '\\', 'c', 0x02U, '\\', 'n', 'B', '\\', 'l', 0x04U, 0x08U, 'C', '\\', '\\', 'D', 0U};
        const auto esc_len = compute_fix_escaped_strlen(esc_bytes, 0U);
        const auto esc_draw = plan_fix_draw_escaped_string_default(esc_bytes, 0U, 0x7021U, 0x0103U);
        const auto esc_cb = plan_fix_draw_escaped_string_with_callback(esc_bytes, 0U, 0x7021U, 0x0103U);
        if (!esc_len || *esc_len != 5U || !esc_draw.valid || esc_draw.trapped ||
            esc_draw.text != "ABC\\D" || esc_draw.writes.size() != 5U ||
            esc_draw.writes[0].vram_address != 0x7021U || esc_draw.writes[1].vram_address != 0x7022U ||
            esc_draw.writes[2].vram_address != 0x7088U || esc_draw.final_attr_d1 != 0x0502U ||
            esc_cb.text != esc_draw.text || esc_cb.writes.size() != esc_draw.writes.size() ||
            !std::equal(esc_cb.writes.begin(), esc_cb.writes.end(), esc_draw.writes.begin(),
                        [](const FixLayerClearWrite& a, const FixLayerClearWrite& b) {
                            return a.vram_address == b.vram_address && a.tile_word == b.tile_word;
                        })) {
            return stage_failure(__FILE__, __LINE__);
        }
        const std::vector<std::uint8_t> hi_bytes{'H', 'I', 0U};
        const auto esc_pad = plan_fix_draw_escaped_string_padded(hi_bytes, 0U, 0x7040U, 0x0003U, 5U);
        if (!esc_pad.valid || esc_pad.text != FrameText("HI\0\0\0", 5) || esc_pad.writes.size() != 5U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 4. P1 0x078ECA..0x078FF9: streaming printf (%02x, %2x, %3s, %%, short string, invalid specifier trap)
        CartridgeRam ram{};
        const auto put32 = [&](std::uint32_t addr, std::uint32_t val) {
            const std::size_t off = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            ram.bytes[off] = static_cast<std::uint8_t>(val >> 24U);
            ram.bytes[off + 1U] = static_cast<std::uint8_t>(val >> 16U);
            ram.bytes[off + 2U] = static_cast<std::uint8_t>(val >> 8U);
            ram.bytes[off + 3U] = static_cast<std::uint8_t>(val);
        };
        const char* fmt = "%% %02x:%2x %3s";
        for (std::size_t i = 0U; fmt[i] != '\0'; ++i) ram.bytes[0x4000U + i] = static_cast<std::uint8_t>(fmt[i]);
        ram.bytes[0x4040U] = 0x05U;
        ram.bytes[0x4050U] = 0x09U;
        ram.bytes[0x4060U] = 'A'; ram.bytes[0x4061U] = 'B'; ram.bytes[0x4062U] = 0U;
        put32(0x00104100U, 0x00104040U);
        put32(0x00104104U, 0x00104050U);
        put32(0x00104108U, 0x00104060U);
        const auto pf = run_fix_printf_default_in_work_ram(
            ram, af_p1, 0x7040U, 0x0103U, 0x00104000U, 0x00078BD2U, 0x00104100U);
        if (!pf.valid || pf.trapped || pf.text != "% 05: 9 AB" || pf.writes.size() != 10U) {
            return stage_failure(__FILE__, __LINE__);
        }
        const char* bad_fmt = "%2q";
        for (std::size_t i = 0U; i < 4U; ++i) ram.bytes[0x4080U + i] = static_cast<std::uint8_t>(bad_fmt[i]);
        const auto pf_bad = run_fix_printf_default_in_work_ram(
            ram, af_p1, 0x7040U, 0x0103U, 0x00104080U, 0x00078BD2U, 0x00104100U);
        if (!pf_bad.trapped) {
            return stage_failure(__FILE__, __LINE__);
        }
    }

    // Slice AG: Palette System Init, 4 LUT Converters, Frame Fade Updater & VBlank Flush
    {
        std::vector<std::uint8_t> ag_p2(0x11C000U, 0U);
        const auto write_p2_u16 = [&](std::size_t off, std::uint16_t v) {
            ag_p2[off + 0U] = static_cast<std::uint8_t>(v >> 8U);
            ag_p2[off + 1U] = static_cast<std::uint8_t>(v);
        };
        for (std::uint32_t raw = 0U; raw < 0x8000U; ++raw) {
            const auto doubled = static_cast<std::uint16_t>(raw << 1U);
            const int disp = (doubled >= 0x8000U) ? (static_cast<int>(doubled) - 0x10000) : static_cast<int>(doubled);
            write_p2_u16(static_cast<std::size_t>(0x114000 + disp), static_cast<std::uint16_t>(raw ^ 0x5A5AU));
        }
        auto write_p2_pal = [&](std::uint16_t pal_id, const std::array<std::uint16_t, 16>& words) {
            const std::size_t base = static_cast<std::size_t>(0x100000U + (static_cast<std::size_t>(pal_id) << 5U));
            for (std::size_t i = 0U; i < 16U; ++i) {
                write_p2_u16(base + i * 2U, words[i]);
            }
        };

        std::array<std::uint16_t, 16> base_pal{};
        std::array<std::uint16_t, 16> tint_pal{};
        base_pal[0] = 0x7777U;
        tint_pal[0] = 0x8888U;
        for (std::size_t i = 1U; i < 16U; ++i) {
            // Word 1 has bit 14 set (>= 0x4000) to exercise negative signed displacement into 0x10C000..0x113FFE.
            base_pal[i] = static_cast<std::uint16_t>((i == 1U) ? 0x4412U : ((28U << 10U) | (2U << 5U) | 10U));
            tint_pal[i] = static_cast<std::uint16_t>((i == 1U) ? 0x7E04U : ((10U << 10U) | (22U << 5U) | 10U));
        }
        write_p2_pal(1U, base_pal);
        write_p2_pal(2U, tint_pal);

        // 1. Direct LUT converter preserves index 0 and maps indices 1..15 (both <0x4000 and >=0x4000).
        std::array<std::uint16_t, 16> dst{};
        dst[0] = 0x1234U;
        if (!convert_palette_slot_lut(ag_p2, base_pal, dst) ||
            dst[0] != 0x1234U ||
            dst[1] != static_cast<std::uint16_t>(0x4412U ^ 0x5A5AU) ||
            dst[2] != static_cast<std::uint16_t>(base_pal[2] ^ 0x5A5AU)) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 2. Fade LUT converter clamps R/G/B cleanly in [0, 31] with negative/positive byte offsets.
        // Word 2 in base_pal is (R=28, G=2, B=10). With fade=(+10, -5, +3) -> R=31, G=0, B=13.
        dst[0] = 0x2222U;
        if (!convert_palette_slot_fade_lut(
                ag_p2, base_pal, 10U, static_cast<std::uint8_t>(-5), 3U, dst) ||
            dst[0] != 0x2222U) {
            return stage_failure(__FILE__, __LINE__);
        }
        const std::uint16_t expected_fade_w2 = static_cast<std::uint16_t>(((31U << 10U) | (0U << 5U) | 13U) ^ 0x5A5AU);
        if (dst[2] != expected_fade_w2) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 3. Blend LUT converter short-circuits 0 and >=0x20 and steps toward tint symmetrically.
        std::array<std::uint16_t, 16> dst_zero{}, dst_full{}, dst_mid{};
        if (!convert_palette_slot_blend_lut(ag_p2, base_pal, tint_pal, 0U, dst_zero) ||
            !convert_palette_slot_blend_lut(ag_p2, base_pal, tint_pal, 0x20U, dst_full) ||
            !convert_palette_slot_blend_lut(ag_p2, base_pal, tint_pal, 8U, dst_mid)) {
            return stage_failure(__FILE__, __LINE__);
        }
        if (dst_zero[2] != static_cast<std::uint16_t>(base_pal[2] ^ 0x5A5AU) ||
            dst_full[2] != static_cast<std::uint16_t>(tint_pal[2] ^ 0x5A5AU)) {
            return stage_failure(__FILE__, __LINE__);
        }
        // base=(28,2,10), tint=(10,22,10), weight=8 -> R=28-8=20, G=2+8=10, B=10.
        const std::uint16_t expected_blend_w2 = static_cast<std::uint16_t>(((20U << 10U) | (10U << 5U) | 10U) ^ 0x5A5AU);
        if (dst_mid[2] != expected_blend_w2) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 4. Blend+Fade LUT converter blends first then applies clamped fade.
        // weight=8 -> (20,10,10); fade=(-5, +25, -2) -> R=15, G=31, B=8.
        std::array<std::uint16_t, 16> dst_bf{};
        if (!convert_palette_slot_blend_fade_lut(
                ag_p2, base_pal, tint_pal, 8U, static_cast<std::uint8_t>(-5), 25U, static_cast<std::uint8_t>(-2), dst_bf)) {
            return stage_failure(__FILE__, __LINE__);
        }
        const std::uint16_t expected_bf_w2 = static_cast<std::uint16_t>(((15U << 10U) | (31U << 5U) | 8U) ^ 0x5A5AU);
        if (dst_bf[2] != expected_bf_w2) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 5. init_palette_system_in_work_ram resets slots, shadow headers, and fade globals while preserving words 1..15.
        CartridgeRam ram{};
        ram.bytes[0xC21AU] = 0xAAU;
        ram.bytes[0xA21EU] = 0x55U;  // shadow slot 0 word 2 (must remain untouched by init)
        ram.bytes[0xC243U] = 0x99U;  // backdrop color low byte (must remain untouched by init)
        init_palette_system_in_work_ram(ram);
        if (ram.bytes[0x921AU + 0x0BU] != 2U ||
            ram.bytes[0x921AU + 255U * 16U + 0x0BU] != 2U ||
            ram.bytes[0xC21AU] != 0U ||
            ram.bytes[0xA21EU] != 0x55U ||
            ram.bytes[0xC243U] != 0x99U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 6. update_palette_frame_in_work_ram: fade progression, auto-exempt on refcount==0, all 4 converter paths, VBlank flush & backdrop fill.
        set_palette_slot_base_in_work_ram(ram, 0U, 1U);
        ram.bytes[0x921AU + 0x0BU] = 0U;
        ram.bytes[0x921AU + 0x00U] = 0U; ram.bytes[0x921AU + 0x01U] = 1U;  // refcount = 1 (active non-exempt)

        set_palette_slot_base_in_work_ram(ram, 1U, 1U);
        set_palette_slot_tint_in_work_ram(ram, 1U, 2U, 8U);
        ram.bytes[0x922AU + 0x0BU] = 0U;
        ram.bytes[0x922AU + 0x00U] = 0U; ram.bytes[0x922AU + 0x01U] = 1U;  // blend+fade target

        set_palette_slot_base_in_work_ram(ram, 2U, 1U);
        set_palette_slot_tint_in_work_ram(ram, 2U, 2U, 8U);
        ram.bytes[0x923AU + 0x0BU] = 2U;  // exempt blend-only

        set_palette_slot_base_in_work_ram(ram, 3U, 1U);
        ram.bytes[0x924AU + 0x0BU] = 0U;  // refcount == 0 -> auto-marked exempt (+0x0B |= 2) on fade change!

        // Start 2-step fade to (-5, +25, -2) -> step 1 moves toward target, step 2 snaps.
        start_palette_rgb_fade_in_work_ram(ram, -5, 25, -2, 2U);
        const auto u1 = update_palette_frame_in_work_ram(ram, ag_p2);
        if (!u1 || !u1->fade_stepped || u1->fade_snapped || !u1->fade_channels_changed ||
            u1->skipped_pending_flush || u1->remaining_steps != 1U ||
            u1->converted_slots != 4U ||
            (ram.bytes[0x924AU + 0x0BU] & 0x02U) == 0U ||
            ram.bytes[0xC247U] != 0xFFU ||
            ram.bytes[0xA21AU] != 0x80U || ram.bytes[0xA21BU] != 0x00U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Calling again before VBlank flush must step fade timer but skip Phase 2!
        const auto u2 = update_palette_frame_in_work_ram(ram, ag_p2);
        if (!u2 || !u2->fade_stepped || !u2->fade_snapped || !u2->skipped_pending_flush ||
            u2->converted_slots != 0U || u2->remaining_steps != 0U) {
            return stage_failure(__FILE__, __LINE__);
        }

        auto banks = std::make_unique<NeoGeoPaletteBanks>();
        banks->bank0[0] = 0xDEADU;
        banks->bank0[5 * 16] = 0xBEEFU;
        // Write nonzero low byte in slot 0 shadow header to verify andi.w #$8000 before flush.
        ram.bytes[0xA21BU] = 0x37U;
        const auto v1 = flush_palette_vblank_in_work_ram(ram, *banks);
        if (v1.backdrop_fill_executed || !v1.dirty_flush_executed || v1.flushed_slots != 4U ||
            v1.active_bank != 0U || ram.bytes[0xC247U] != 0U ||
            banks->bank0[0] != 0x0000U || banks->bank0[5 * 16] != 0xBEEFU) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Next frame after VBlank cleared 0x10C247: mark slots 0..3 dirty -> verify exact counts for direct/fade/blend/blend_fade!
        ram.bytes[0x921AU + 0x0CU] |= 0x01U;
        ram.bytes[0x922AU + 0x0CU] |= 0x01U;
        ram.bytes[0x923AU + 0x0CU] |= 0x01U;
        ram.bytes[0x924AU + 0x0CU] |= 0x01U;
        const auto u3 = update_palette_frame_in_work_ram(ram, ag_p2);
        if (!u3 || u3->fade_stepped || !u3->fade_nonzero || u3->converted_slots != 4U ||
            u3->direct_lut_calls != 1U || u3->fade_lut_calls != 1U ||
            u3->blend_lut_calls != 1U || u3->blend_fade_lut_calls != 1U) {
            return stage_failure(__FILE__, __LINE__);
        }
        const std::uint16_t shadow1_w2 = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(ram.bytes[0xA23EU]) << 8U) | ram.bytes[0xA23FU]);
        if (shadow1_w2 != expected_bf_w2) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Backdrop fill into Bank 1 + active_bank switch via 0x10C246.
        const auto bd = set_palette_backdrop_fill_color_in_work_ram(ram, ag_p2, 0x4412U);
        if (!bd || *bd != static_cast<std::uint16_t>(0x4412U ^ 0x5A5AU)) {
            return stage_failure(__FILE__, __LINE__);
        }
        write_palette_control_flag_in_work_ram(ram, 1U);
        const auto v2 = flush_palette_vblank_in_work_ram(ram, *banks);
        if (!v2.backdrop_fill_executed || v2.dirty_flush_executed ||
            v2.backdrop_pending_after != 0U || v2.active_bank != 1U ||
            banks->bank1[0] != 0x0000U || banks->bank1[1] != *bd ||
            banks->bank1[4080] != 0x0000U || banks->bank1[4095] != *bd) {
            return stage_failure(__FILE__, __LINE__);
        }
    }

    // The palette update's 68000 cycles: an idle pass (in MAME 24,098 from its first watchdog write, which comes after 108)
    // and 598 more for a slot converted directly.
    {
        std::vector<std::uint8_t> p2(0x200000U, 0U);
        auto ram = std::make_unique<CartridgeRam>();
        const auto idle = update_palette_frame_in_work_ram(*ram, p2);
        ram->bytes[0xC247U] = 0U;
        set_palette_slot_base_in_work_ram(*ram, 0U, 1U);
        const auto one = update_palette_frame_in_work_ram(*ram, p2);
        const auto waiting = update_palette_frame_in_work_ram(*ram, p2);   // not copied yet: no second pass
        if (!idle || !one || !waiting || idle->cycles != 24206U || one->converted_slots != 1U || one->cycles != 24206U + 598U ||
            !waiting->skipped_pending_flush || waiting->cycles != 62U) {
            std::cerr << "palette cycles " << (idle ? idle->cycles : 0U) << ' ' << (one ? one->cycles : 0U) << ' '
                      << (waiting ? waiting->cycles : 0U) << '\n';
            return stage_failure(__FILE__, __LINE__);
        }
    }

    // Slice AH: 8-Way LSPC MetaSprite Submitter (P1 0x07A87E..0x07EC2B)
    {
        // Build synthetic P1 (0x07A752 B) containing the 256-byte V-shrink LUT at 0x07A652.
        std::vector<std::uint8_t> ah_p1(kLspcPaletteFadeRampLutOffset + kLspcPaletteFadeRampLutSize, 0U);
        for (std::size_t r = 0U; r < 16U; ++r) {
            for (std::size_t c = 0U; c < 16U; ++c) {
                ah_p1[kLspcPaletteFadeRampLutOffset + r * 16U + c] =
                    static_cast<std::uint8_t>((r + c + 1U) & 0x0FU);
            }
        }
        // Build synthetic 2MB+16B P2 buffer (to test bank 1 selection at 0x00200000 as well as bank 0 at 0x00100000).
        std::vector<std::uint8_t> ah_p2(0x200100U, 0U);
        const auto write_ms = [&](std::size_t base_off, std::int16_t rx, std::int16_t ry, std::uint8_t w, std::uint8_t h) {
            ah_p2[base_off + 0U] = 1U;     // rect_count = 1
            ah_p2[base_off + 1U] = 0x10U;  // attr_byte = 0x10
            ah_p2[base_off + 2U] = static_cast<std::uint8_t>(static_cast<std::uint16_t>(rx) >> 8U);
            ah_p2[base_off + 3U] = static_cast<std::uint8_t>(static_cast<std::uint16_t>(rx));
            ah_p2[base_off + 4U] = static_cast<std::uint8_t>(static_cast<std::uint16_t>(ry) >> 8U);
            ah_p2[base_off + 5U] = static_cast<std::uint8_t>(static_cast<std::uint16_t>(ry));
            ah_p2[base_off + 6U] = w;
            ah_p2[base_off + 7U] = h;
            for (std::size_t i = 0U; i < static_cast<std::size_t>(w) * h * 2U; ++i) {
                ah_p2[base_off + 8U + i] = static_cast<std::uint8_t>(0x30U + i);
            }
        };
        write_ms(0x000020U, -10, 20, 2U, 2U);   // mapped from P2 bank 0 (0x00100020)
        write_ms(0x100040U, 0, 0, 2U, 2U);      // mapped from P2 bank 1 (0x00200040)

        auto ram_ptr = std::make_unique<CartridgeRam>();
        CartridgeRam& ram = *ram_ptr;

        // 1. Null pointer is a valid no-op.
        const auto null_res = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0U, 100, 120, 0x0300U, 0xFFU, 0xFFU, 0x0080U);
        if (!null_res.valid || !null_res.null_pointer || null_res.committed) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 2. Variant 0 (unscaled, no flip, Layer 1 flag bit 2 -> 0x1000, back buffer bit 7 -> 0x107C2E).
        reset_lspc_sprite_buffers_in_work_ram(ram);
        ram.bytes[kLspcActiveRenderBufferFlagAddress - kWorkRamBaseAddress] = 0x80U;
        const auto v0 = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0x00100020U, 100, 120, 0x0504U, 0x00FFU, 0x00FFU, 0x0042U);
        const auto rd32 = [&](std::uint32_t addr) -> std::uint32_t {
            const std::size_t o = static_cast<std::size_t>(addr - kWorkRamBaseAddress);
            return (static_cast<std::uint32_t>(ram.bytes[o]) << 24U) |
                   (static_cast<std::uint32_t>(ram.bytes[o + 1U]) << 16U) |
                   (static_cast<std::uint32_t>(ram.bytes[o + 2U]) << 8U) |
                   ram.bytes[o + 3U];
        };
        // origin_x=100, rel_x=-10 -> col0 X=90, col1 X=106; origin_y=120, rel_y=20 -> Y=140.
        // long0 = 0x05101FFF (pal=05, attr=10, scb2 = 0x1FFF = layer1|0xFF|0x0F00)
        // long1(col1) = ((140 & 0x1FF) << 23) | (2 << 16) | ((106 & 0x1FF) << 7) | 4
        if (!v0.valid || !v0.committed || v0.variant != 0U || v0.bank_selected != 0U ||
            v0.render_buffer_address != kLspcRenderBuffer1BaseAddress ||
            v0.columns_emitted != 2U || v0.buffer_bytes_after != 24U || v0.sort_bytes_after != 4U ||
            v0.sort_key_entry != 0x00420000U ||
            rd32(kLspcRenderBuffer1BaseAddress + 0U) != 0x05101FFFU ||
            rd32(kLspcRenderBuffer1BaseAddress + 8U) != 0x00200028U ||
            rd32(kLspcRenderBuffer1BaseAddress + 12U) != 0x05109FFFU ||
            rd32(kLspcRenderBuffer1BaseAddress + 16U) !=
                ((140U << 23U) | (2U << 16U) | (106U << 7U) | 4U) ||
            rd32(kLspcRenderBuffer1BaseAddress + 20U) != 0x0020002CU ||
            ((static_cast<std::uint16_t>(ram.bytes[0x0014U]) << 8U) | ram.bytes[0x0015U]) != 0x0001U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 3. Variant 1 (unscaled, X-flip) & Bank 1 test (0x00200040 -> bank 1 -> mapped 0x00200040).
        // P2[0x100040]: rel=(0,0) -> (~0)=-1, origin_x=100 -> col0 X = 99-16 = 83, col1 X = 83-16 = 67.
        reset_lspc_sprite_buffers_in_work_ram(ram);
        ram.bytes[kLspcActiveRenderBufferFlagAddress - kWorkRamBaseAddress] = 0x00U;
        const auto v1 = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0x00200040U, 100, 120, 0x0301U, 0x00FFU, 0x00FFU, 0x0010U);
        if (!v1.valid || !v1.committed || v1.variant != 1U || v1.bank_selected != 1U ||
            v1.columns_emitted != 2U ||
            rd32(kLspcRenderBuffer0BaseAddress + 0U) != 0x03110FFFU ||
            rd32(kLspcRenderBuffer0BaseAddress + 4U) != ((120U << 23U) | (2U << 16U) | (83U << 7U) | 4U) ||
            rd32(kLspcRenderBuffer0BaseAddress + 12U) != 0x03118FFFU ||
            rd32(kLspcRenderBuffer0BaseAddress + 16U) != ((120U << 23U) | (2U << 16U) | (67U << 7U) | 4U)) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 4. Variant 2 (unscaled, Y-flip) & Variant 3 (unscaled, XY-flip).
        // rel=(0,0), h=2 -> (~0)+32 = 31 -> Y = 120 + 31 = 151, attr_low = 0x2FFF, attr_hi = 0x0312 / 0x0313.
        const auto v2 = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0x00100020U, 100, 120, 0x0302U, 0x00FFU, 0x00FFU, 0x0020U);
        const auto v3 = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0x00100020U, 100, 120, 0x0303U, 0x00FFU, 0x00FFU, 0x0030U);
        if (!v2.valid || v2.variant != 2U || !v3.valid || v3.variant != 3U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // rel_y=20, h=2 -> (~20)+32 = 11 -> Y=131.
        if (rd32(kLspcRenderBuffer0BaseAddress + 24U) != 0x03122FFFU ||
            rd32(kLspcRenderBuffer0BaseAddress + 28U) != ((131U << 23U) | (2U << 16U) | (90U << 7U) | 4U)) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 5. Scaled Variants 4..7 + zero-width fractional skip + V-shrink LUT substitution.
        // h_shrink = 0x00 (col_w=1, h_step=0xF0 -> almost all columns carry/drop!), v_shrink = 0x80.
        reset_lspc_sprite_buffers_in_work_ram(ram);
        const auto v4_drop = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0x00100020U, 100, 120, 0x0300U, 0x0000U, 0x0080U, 0x0050U);
        // With rel_x=-10, h_scale=1 -> x_prod=-10 -> frac = 0xF6, h_step = 0xF0:
        // col0: 0xF6 >= 0xF0 -> no carry -> emits X=99 (w=1); col1: 0x06 < 0xF0 -> carry -> col_w becomes 0 -> skipped!
        if (!v4_drop.valid || !v4_drop.committed || v4_drop.variant != 4U ||
            v4_drop.columns_emitted != 1U || v4_drop.sort_bytes_after != 4U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Check Variants 5, 6, 7 dispatch cleanly with 0x80 / 0x80 half scale and V-shrink LUT index.
        const auto v5 = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0x00100020U, 100, 120, 0x0301U, 0x0080U, 0x0080U, 0x0051U);
        const auto v6 = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0x00100020U, 100, 120, 0x0302U, 0x0080U, 0x0080U, 0x0052U);
        const auto v7 = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0x00100020U, 100, 120, 0x0303U, 0x0080U, 0x0080U, 0x0053U);
        if (!v5.valid || v5.variant != 5U || v5.columns_emitted != 2U ||
            !v6.valid || v6.variant != 6U || v6.columns_emitted != 2U ||
            !v7.valid || v7.variant != 7U || v7.columns_emitted != 2U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Check V-shrink LUT in v7: lut_row = 0, h_tiles = 2 -> col_idx = 1 -> ah_p1[lut + 1] = 2 -> low nibble 2,
        // y_flip 0x2000, h_shrink 8->7 (carry fires on both columns): col0 at +60 is 0x2782, final col1 at +72 has 0x8000 -> 0xA782!
        if ((rd32(kLspcRenderBuffer0BaseAddress + 60U) & 0xFFFFU) != 0x2782U ||
            (rd32(kLspcRenderBuffer0BaseAddress + 72U) & 0xFFFFU) != 0xA782U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 6. All-clipped zero columns do not commit sort count, while X=-8 (right edge clipped boundary) is visible and X=-9 is clipped.
        reset_lspc_sprite_buffers_in_work_ram(ram);
        const auto all_clipped = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0x00100020U, -100, 120, 0x0300U, 0x00FFU, 0x00FFU, 0x0060U);
        if (!all_clipped.valid || all_clipped.committed || all_clipped.columns_emitted != 0U ||
            all_clipped.sort_bytes_after != 0U || all_clipped.buffer_bytes_after != 0U) {
            return stage_failure(__FILE__, __LINE__);
        }
        const auto edge_clip = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0x00100020U, 1, 120, 0x0300U, 0x00FFU, 0x00FFU, 0x0061U);
        // rel_x = -10, origin_x = 1 -> col0 X = -9 (clipped!), col1 X = +7 (visible!)
        if (!edge_clip.valid || !edge_clip.committed || edge_clip.columns_emitted != 1U ||
            edge_clip.buffer_bytes_after != 12U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 7. Early buffer full & early sort-list full checks (do NOT commit and leave bank word as bank_selected).
        ram.bytes[kLspcRenderBuffer0BaseAddress - kWorkRamBaseAddress + kLspcRenderBufferCursorOffset + 0U] = 0x11U;
        ram.bytes[kLspcRenderBuffer0BaseAddress - kWorkRamBaseAddress + kLspcRenderBufferCursorOffset + 1U] = 0xD0U;
        const auto buf_full = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0x00200040U, 100, 120, 0x0300U, 0x00FFU, 0x00FFU, 0x0070U);
        if (!buf_full.valid || !buf_full.buffer_full_early || buf_full.committed ||
            ((static_cast<std::uint16_t>(ram.bytes[0x0014U]) << 8U) | ram.bytes[0x0015U]) != 0x0001U) {
            // Note: bank_selected = 1, so low byte of 0x100014.w equals 0x01! Check bank 0 too:
            return stage_failure(__FILE__, __LINE__);
        }
        const auto buf_full_b0 = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0x00100020U, 100, 120, 0x0300U, 0x00FFU, 0x00FFU, 0x0070U);
        if (!buf_full_b0.valid || !buf_full_b0.buffer_full_early ||
            ((static_cast<std::uint16_t>(ram.bytes[0x0014U]) << 8U) | ram.bytes[0x0015U]) != 0x0000U) {
            return stage_failure(__FILE__, __LINE__);
        }

        reset_lspc_sprite_buffers_in_work_ram(ram);
        ram.bytes[kLspcRenderBuffer0BaseAddress - kWorkRamBaseAddress + kLspcRenderBufferSortCountOffset + 0U] = 0x04U;
        ram.bytes[kLspcRenderBuffer0BaseAddress - kWorkRamBaseAddress + kLspcRenderBufferSortCountOffset + 1U] = 0x00U;
        const auto sort_full = submit_lspc_metasprite_in_work_ram(
            ram, ah_p1, ah_p2, 0x00100020U, 100, 120, 0x0300U, 0x00FFU, 0x00FFU, 0x0071U);
        if (!sort_full.valid || !sort_full.sort_list_full_early || sort_full.committed) {
            return stage_failure(__FILE__, __LINE__);
        }
    }

    // Slice AI: LSPC Sprite Sort, SCB1 Staging, VBlank Upload & Actor Layer Wrappers (P1 0x07EC2C..0x08095F)
    {
        std::vector<std::uint8_t> ai_p1(kLspcPaletteFadeRampLutOffset + kLspcPaletteFadeRampLutSize, 0U);
        std::vector<std::uint8_t> ai_p2(0x1000U, 0U);
        const auto put_p2_u16 = [&](std::size_t off, std::uint16_t v) {
            ai_p2[off + 0U] = static_cast<std::uint8_t>(v >> 8U);
            ai_p2[off + 1U] = static_cast<std::uint8_t>(v);
        };
        // 1-rect, 2x2 metasprite at 0x00100040 with distinct tile LSBs 0x1010..0x1013
        ai_p2[0x0040U] = 1U;
        ai_p2[0x0041U] = 0x10U;
        put_p2_u16(0x0042U, 0U);
        put_p2_u16(0x0044U, 0U);
        ai_p2[0x0046U] = 2U;
        ai_p2[0x0047U] = 2U;
        put_p2_u16(0x0048U, 0x1010U);
        put_p2_u16(0x004AU, 0x1011U);
        put_p2_u16(0x004CU, 0x1012U);
        put_p2_u16(0x004EU, 0x1013U);

        auto ram_ptr = std::make_unique<CartridgeRam>();
        CartridgeRam& ram = *ram_ptr;
        reset_lspc_sprite_buffers_in_work_ram(ram);
        set_lspc_sprite_layer_range_in_work_ram(ram, 0U, 0U, 6U);
        set_lspc_sprite_layer_range_in_work_ram(ram, 1U, 6U, 10U);

        // 1. Actor front/back LSPC layer selection based on signed L0 < L1.
        constexpr std::uint32_t kActor = 0x00102000U;
        const std::size_t ao = static_cast<std::size_t>(kActor - kWorkRamBaseAddress);
        ram.bytes[ao + 0x13U] = 0x00U;
        if (!select_actor_front_lspc_layer_in_work_ram(ram, kActor) ||
            (ram.bytes[ao + 0x13U] & 0x04U) == 0U ||
            !select_actor_back_lspc_layer_in_work_ram(ram, kActor) ||
            (ram.bytes[ao + 0x13U] & 0x04U) != 0U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Reverse ranges (L0=20 > L1=6): front clears bit 2, back sets bit 2.
        set_lspc_sprite_layer_range_in_work_ram(ram, 0U, 20U, 26U);
        set_lspc_sprite_layer_range_in_work_ram(ram, 1U, 6U, 10U);
        if (!select_actor_front_lspc_layer_in_work_ram(ram, kActor) ||
            (ram.bytes[ao + 0x13U] & 0x04U) != 0U ||
            !select_actor_back_lspc_layer_in_work_ram(ram, kActor) ||
            (ram.bytes[ao + 0x13U] & 0x04U) == 0U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Reset clean layer ranges for 2-frame ping-pong test.
        set_lspc_sprite_layer_range_in_work_ram(ram, 0U, 0U, 6U);
        set_lspc_sprite_layer_range_in_work_ram(ram, 1U, 6U, 10U);

        // 2. Idle VBlank call with ready == 0 returns carry_flushed == false.
        const auto idle_vblank = flush_lspc_sprites_vblank_in_work_ram(ram, ai_p2, 0U);
        if (!idle_vblank.valid || idle_vblank.carry_flushed) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 3. Frame 1 (Forward): submit 2 sprites out-of-order (sort key 0x0200 normal on L0, then 0x0100 Y-flip on L1),
        // also testing actor_submit_metasprite subx borrow from +0x4D = 0x03.
        ram.bytes[ao + 0x12U] = 0x03U; ram.bytes[ao + 0x13U] = 0x00U;  // L0, normal flip=0
        ram.bytes[ao + 0x1CU] = 0xFFU; ram.bytes[ao + 0x1DU] = 0xFFU;
        ram.bytes[ao + 0x1EU] = 0x02U; ram.bytes[ao + 0x1FU] = 0x00U;  // sort key = 0x0200
        ram.bytes[ao + 0x3CU] = 0x00U; ram.bytes[ao + 0x3DU] = 100U;
        ram.bytes[ao + 0x40U] = 0x00U; ram.bytes[ao + 0x41U] = 120U;
        ram.bytes[ao + 0x4DU] = 0x03U;  // subx X-1, Y-1 -> effective (99, 119)
        const auto as0 = submit_actor_metasprite_in_work_ram(ram, ai_p1, ai_p2, kActor, 0x00100040U, 0, 0);
        if (!as0.valid || !as0.committed || as0.columns_emitted != 2U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Sprite 1: Y-flip on L1 (0x0306 -> layer 1 bit2 + y-flip bit1), sort key = 0x0100 (sorts first!).
        ram.bytes[ao + 0x13U] = 0x06U;
        ram.bytes[ao + 0x1EU] = 0x01U; ram.bytes[ao + 0x1FU] = 0x00U;
        const auto as1 = submit_actor_metasprite_in_work_ram(ram, ai_p1, ai_p2, kActor, 0x00100040U, 10, 5);
        if (!as1.valid || !as1.committed || as1.columns_emitted != 2U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Quicksort leaves the smallest value of its last upper part in D5: here rel_off 0x00 of as0, so 4 columns make 4.
        const auto stage1 = sort_and_stage_lspc_sprites_in_work_ram(ram, ai_p2, 0xFEU);
        if (!stage1.valid || !stage1.sorted || stage1.reverse_order ||
            !stage1.flipped_buffer || stage1.waiting_on_other_buffer ||
            stage1.staged_buffer_address != kLspcRenderBuffer0BaseAddress ||
            stage1.next_buffer_address != kLspcRenderBuffer1BaseAddress ||
            stage1.columns_staged != 4U || stage1.d5_low_byte_out != 4U || stage1.returned_d0!=0x107834U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // First staged write comes from sorted entry #0 (sort key 0x0100 -> L1 sprite index 6, Y-flip -> col0 reversed tiles: 0x1011, 0x1010!).
        // L1[0] sprite index 6 -> SCB1 VRAM addr = (6 << 6) + 0x40 = 0x01C0!
        if (stage1.vram_writes.size() < 129U ||
            stage1.vram_writes[0].address != 0x01C0U ||
            stage1.vram_writes[0].value != 0x1011U ||
            stage1.vram_writes[2].address != 0x01C2U ||
            stage1.vram_writes[2].value != 0x1010U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Col 0 and Col 1 (Y-flip, 2 tiles each) emitted 4 + 60 = 64 writes each (128 total).
        // Therefore Col 2 (L0 sprite 0 -> 0x0040) starts at index 128!
        if (stage1.vram_writes[128].address != 0x0040U || stage1.vram_writes[128].value != 0x1010U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Verify waiting_on_other_buffer when staged buffer's ready flag isn't cleared yet:
        // If we call sort_and_stage again right now on buf1 while buf0 still has +0x15D4 = 0xFF, it marks buf1 ready and waits without flipping.
        const auto waiting_res = sort_and_stage_lspc_sprites_in_work_ram(ram, ai_p2, 0U);
        if (!waiting_res.valid || waiting_res.flipped_buffer || !waiting_res.waiting_on_other_buffer || waiting_res.returned_d0) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Clear buf1 ready flag manually back so flush1 tests cleanly on buf0.
        ram.bytes[kLspcRenderBuffer1BaseAddress - kWorkRamBaseAddress + kLspcRenderBufferReadyFlagOffset] = 0U;

        // VBlank Flush Frame 1 (Forward): all 4 columns were already pre-staged -> scb1_uploaded_columns == 0!
        // Since rev_flag started 0, prev_cursor was initialized to end (L0=6, L1=10), so [max(cur,prev)..end) clears 0 slots!
        const auto flush1 = flush_lspc_sprites_vblank_in_work_ram(ram, ai_p2, 0U);
        if (!flush1.valid || !flush1.carry_flushed || flush1.reverse_order ||
            flush1.flushed_buffer_address != kLspcRenderBuffer0BaseAddress ||
            flush1.columns_uploaded != 4U || flush1.scb1_uploaded_columns != 0U ||
            flush1.trailing_scb3_cleared != 0U ||
            flush1.vram_writes.size() != (4U * 3U) ||
            (ram.bytes[kLspcSpriteReverseOrderFlagAddress - kWorkRamBaseAddress] & 0x80U) == 0U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 4. Frame 2 (Reverse): submit 1 L0 sprite (2 cols) into buf1 (now active because 0x106656 == 0xFF).
        // First clear 0x107C2E ready=0/cursor=0/sort=0 happened in stage1 before flip; submit 2 cols into buf1:
        ram.bytes[ao + 0x13U] = 0x00U;
        const auto as2 = submit_actor_metasprite_in_work_ram(ram, ai_p1, ai_p2, kActor, 0x00100040U, 0, 0);
        if (!as2.valid || !as2.committed || as2.render_buffer_address != kLspcRenderBuffer1BaseAddress) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Notice prev_cursor for L0 was updated to 2 at end of flush1! In Reverse mode, L0 counts down from end(6) -> prev_cursor(2):
        // 2 columns take slots 5 and 4 (both > 2 -> both pre-staged in stage2!).
        const auto stage2 = sort_and_stage_lspc_sprites_in_work_ram(ram, ai_p2, 0U);
        if (!stage2.valid || !stage2.reverse_order || !stage2.flipped_buffer ||
            stage2.staged_buffer_address != kLspcRenderBuffer1BaseAddress ||
            stage2.columns_staged != 2U || stage2.returned_d0!=0x108e02U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Slot 5 VRAM address = (5 << 6) + 0x40 = 0x0180!
        if (stage2.vram_writes.empty() || stage2.vram_writes[0].address != 0x0180U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // VBlank Flush Frame 2 (Reverse): uploads 2 cols at slots 5 and 4, clears Frame 1's exact 4 stale slots:
        // L0 cur=4, prev=2 -> clears [0..2) (slots 1, 0); L1 cur=10, prev=8 -> clears [6..8) (slots 7, 6) -> total 4!
        const auto flush2 = flush_lspc_sprites_vblank_in_work_ram(ram, ai_p2, 0U);
        if (!flush2.valid || !flush2.carry_flushed || !flush2.reverse_order ||
            flush2.flushed_buffer_address != kLspcRenderBuffer1BaseAddress ||
            flush2.columns_uploaded != 2U || flush2.scb1_uploaded_columns != 0U ||
            flush2.trailing_scb3_cleared != 4U ||
            (ram.bytes[kLspcSpriteReverseOrderFlagAddress - kWorkRamBaseAddress] & 0x80U) != 0U) {
            return stage_failure(__FILE__, __LINE__);
        }
    }

    // Slice AJ: Multi-Bank Fix Font Renderer, Static Palette Init & Tables (P1 0x078FFA..0x079E19)
    {
        std::vector<std::uint8_t> aj_p1(0x079E10U, 0U);
        const auto put_u16 = [&](std::size_t off, std::uint16_t v) {
            aj_p1[off + 0U] = static_cast<std::uint8_t>(v >> 8U);
            aj_p1[off + 1U] = static_cast<std::uint8_t>(v);
        };
        // 1. Static palette table at 0x078FFC (2 entries + 0xFFFF sentinel) + slot 15 tint check.
        put_u16(kFixStaticPaletteTableOffset + 0U, 0U);
        put_u16(kFixStaticPaletteTableOffset + 2U, 0x0002U);
        aj_p1[kFixStaticPaletteTableOffset + 4U] = 0x03U;
        put_u16(kFixStaticPaletteTableOffset + 6U, 15U);
        put_u16(kFixStaticPaletteTableOffset + 8U, 0x0005U);
        aj_p1[kFixStaticPaletteTableOffset + 10U] = 0x01U;
        put_u16(kFixStaticPaletteTableOffset + 12U, 0xFFFFU);

        auto ram_ptr = std::make_unique<CartridgeRam>();
        CartridgeRam& ram = *ram_ptr;
        const auto pal_init = init_fix_static_palettes_in_work_ram(ram, aj_p1);
        if (!pal_init.valid || pal_init.entries_loaded != 2U || !pal_init.tint_slot15.dirty_set ||
            pal_init.tint_slot15.rom_address != 0x00200020U) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 2. Shift-JIS Kanji table at 0x07907A (one match + terminal fallback 0x082A).
        put_u16(kFixSjisKanjiTileTableOffset + 0U, 0x0C84U);
        put_u16(kFixSjisKanjiTileTableOffset + 2U, 0x9180U);
        put_u16(kFixSjisKanjiTileTableOffset + 4U, 0x082AU);
        put_u16(kFixSjisKanjiTileTableOffset + 6U, 0x0000U);
        const auto sj_hit = lookup_fix_sjis_kanji_tile(aj_p1, 0x9180U);
        const auto sj_miss = lookup_fix_sjis_kanji_tile(aj_p1, 0x9999U);
        if (!sj_hit || *sj_hit != 0x0C84U || !sj_miss || *sj_miss != 0x082AU) {
            return stage_failure(__FILE__, __LINE__);
        }

        // 3. Populate Bank 'H', 'K', 'h', 'k', and accent digraph subtables ('a' at 0x079CFC).
        put_u16(kFixBankKatakanaLutOffset + 0xB6U * 2U, 0x0410U);
        put_u16(kFixBankKanjiLutOffset + 0x0041U * 2U, 0x0520U);
        put_u16(kFixBankHiraganaLowerLutOffset + 0x0080U * 2U, 0x0630U);
        put_u16(kFixBankKatakanaLowerLutOffset + 0x00E1U * 2U, 0x0640U);  // 'カ'(0xB6)+dakuten(0xDE) -> 0xE1!
        put_u16(kFixBankKatakanaLowerLutOffset + 0x00F1U * 2U, 0x0642U);  // 'ハ'(0xCA)+handakuten(0xDF) -> 0xF1!
        put_u16(kFixAccentVowelDigraphTablesOffset + 0U, 0x2E61U);        // ".a"
        put_u16(kFixAccentVowelDigraphTablesOffset + 2U, 0x0A10U);
        put_u16(kFixAccentVowelDigraphTablesOffset + 4U, 0x0A00U);
        put_u16(kFixAccentVowelDigraphTablesOffset + 6U, 0x0A00U);
        put_u16(kFixAccentVowelDigraphTablesOffset + 8U, 0x0000U);

        // Bank < 0x10 -> delegates directly to ASCII 0x078BD2.
        const auto d_asc = plan_fix_draw_extended_char(aj_p1, 0x7040U, 0x0103U, 'Z', {});
        if (!d_asc.valid || !d_asc.delegated_ascii || d_asc.writes.size() != 1U ||
            d_asc.writes[0].tile_word != 0x135AU || d_asc.next_vram_d0 != 0x7060U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Bank '0' -> ASCII forced bank 3 while preserving caller's pal_d1!
        const auto d_b0 = plan_fix_draw_extended_char(aj_p1, 0x7040U, 0x0230U, 'A', {});
        if (!d_b0.valid || !d_b0.delegated_ascii || d_b0.writes[0].tile_word != 0x2341U ||
            d_b0.effective_palette_d1 != 0x0230U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Bank 'a' -> 2x1 stacked tiles.
        const auto d_a = plan_fix_draw_extended_char(aj_p1, 0x7040U, 0x0161U, 0x12U, {});
        if (!d_a.valid || d_a.writes.size() != 2U || d_a.writes[0].vram_address != 0x7040U ||
            d_a.writes[0].tile_word != 0x1A22U || d_a.writes[1].vram_address != 0x7041U ||
            d_a.writes[1].tile_word != 0x1A32U || d_a.next_vram_d0 != 0x7060U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Bank 'K' -> 2x2 quad (+0, +1, +0x21, +0x20), next_vram += 0x40.
        const auto d_K = plan_fix_draw_extended_char(aj_p1, 0x7040U, 0x024BU, 'A', {});
        if (!d_K.valid || d_K.writes.size() != 4U || d_K.writes[0].tile_word != 0x2520U ||
            d_K.writes[1].tile_word != 0x2530U || d_K.writes[2].vram_address != 0x7061U ||
            d_K.writes[2].tile_word != 0x2531U || d_K.writes[3].vram_address != 0x7060U ||
            d_K.writes[3].tile_word != 0x2521U || d_K.next_vram_d0 != 0x7080U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Bank '1' -> 3x1 vertical tiles.
        const auto d_1 = plan_fix_draw_extended_char(aj_p1, 0x7040U, 0x0131U, 0x10U, {});
        if (!d_1.valid || d_1.writes.size() != 3U || d_1.writes[0].tile_word != 0x1490U ||
            d_1.writes[1].tile_word != 0x14A0U || d_1.writes[2].tile_word != 0x14B0U ||
            d_1.next_vram_d0 != 0x7060U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Bank 'h' with dakuten ('カ' 0xB6 + 0xDE -> 0xE1) & handakuten ('ハ' 0xCA + 0xDF -> 0xF1).
        const std::array<std::uint8_t, 2> dak_tail{0xDEU, 0U};
        const std::array<std::uint8_t, 2> han_tail{0xDFU, 0U};
        const auto d_dak = plan_fix_draw_extended_char(aj_p1, 0x7040U, 0x0168U, 0xB6U, dak_tail);
        const auto d_han = plan_fix_draw_extended_char(aj_p1, 0x7040U, 0x0168U, 0xCAU, han_tail);
        if (!d_dak.valid || !d_dak.dakuten_combined || d_dak.resolved_char != 0xE1U ||
            d_dak.next_string_offset != 1U || d_dak.writes[0].tile_word != 0x1640U ||
            !d_han.valid || !d_han.handakuten_combined || d_han.resolved_char != 0xF1U ||
            d_han.writes[0].tile_word != 0x1642U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Bank 'k' with @ diacritic sequence "@.a" -> index 0x80.
        const std::array<std::uint8_t, 3> k_diac{'.', 'a', 0U};
        const auto d_k = plan_fix_draw_extended_char(aj_p1, 0x7040U, 0x016BU, '@', k_diac);
        if (!d_k.valid || d_k.resolved_char != 0x80U || d_k.next_string_offset != 2U ||
            d_k.writes[0].tile_word != 0x1630U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Bank 'X' with Shift-JIS 0x9180 -> 2x2 quad from 0x0C84.
        const std::array<std::uint8_t, 2> sj_tail{0x80U, 0U};
        const auto d_x = plan_fix_draw_extended_char(aj_p1, 0x7040U, 0x0158U, 0x91U, sj_tail);
        if (!d_x.valid || d_x.next_string_offset != 1U || d_x.writes.size() != 4U ||
            d_x.writes[0].tile_word != 0x1C84U || d_x.next_vram_d0 != 0x7080U) {
            return stage_failure(__FILE__, __LINE__);
        }
        // Bank '2' with "@.a" (match writes vram & vram-1), "@c" (0x0BEB quirk on row+1), and "@!" (0x1BEA).
        const std::array<std::uint8_t, 3> a2_dig{'.', 'a', 0U};
        const std::array<std::uint8_t, 2> a2_c{'c', 0U};
        const std::array<std::uint8_t, 2> a2_b{'!', 0U};
        const auto d_2dig = plan_fix_draw_extended_char(aj_p1, 0x7040U, 0x0132U, '@', a2_dig);
        const auto d_2c = plan_fix_draw_extended_char(aj_p1, 0x7040U, 0x0132U, '@', a2_c);
        const auto d_2b = plan_fix_draw_extended_char(aj_p1, 0x7040U, 0x0132U, '@', a2_b);
        if (!d_2dig.valid || d_2dig.writes.size() != 2U || d_2dig.next_string_offset != 2U ||
            d_2dig.writes[0].vram_address != 0x7040U || d_2dig.writes[0].tile_word != 0x1A10U ||
            d_2dig.writes[1].vram_address != 0x703FU || d_2dig.writes[1].tile_word != 0x1A00U ||
            !d_2c.valid || d_2c.writes.size() != 2U || d_2c.writes[0].tile_word != 0x1363U ||
            d_2c.writes[1].vram_address != 0x7041U || d_2c.writes[1].tile_word != 0x0BEBU ||
            !d_2b.valid || d_2b.writes.size() != 1U || d_2b.writes[0].tile_word != 0x1BEAU) {
            return stage_failure(__FILE__, __LINE__);
        }

        // Wrapper plan_fix_draw_japanese_string with "\c0\p2A" + dakuten katakana bank 'h'.
        const std::array<std::uint8_t, 8> jp_str{'\\', 'c', 'h', 0xB6U, 0xDEU, '\\', 'c', '0'};
        // Note: NUL terminator needed for read_fix_escaped_char.
        const std::array<std::uint8_t, 10> jp_z{'\\', 'c', 'h', 0xB6U, 0xDEU, '\\', 'c', '0', 'A', 0U};
        (void)jp_str;
        const auto jp_plan = plan_fix_draw_japanese_string(aj_p1, 0x7040U, 0x0103U, jp_z);
        if (!jp_plan || !jp_plan->valid || jp_plan->trapped ||
            jp_plan->writes.size() != 2U ||
            jp_plan->writes[0].tile_word != 0x1640U ||
            jp_plan->writes[1].tile_word != 0x1341U ||
            jp_plan->next_vram_d0 != 0x7080U) {
            return stage_failure(__FILE__, __LINE__);
        }
    }
    return EXIT_SUCCESS;
}
