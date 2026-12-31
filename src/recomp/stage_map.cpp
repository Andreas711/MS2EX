#include "mslug2/recomp/stage_data.h"
#include "rom_words.h"
#include <algorithm>

namespace mslug2::recomp {
using detail::be16;
using detail::be32;

std::optional<StageMapDescriptor> parse_stage_map(std::span<const std::uint8_t> p1,
                                                  std::size_t offset, std::size_t p2_size) noexcept {
    if (offset > p1.size() || p1.size() - offset < 12) return std::nullopt;
    const auto address = be32(p1, offset);
    const auto auxiliary = be32(p1, offset + 4);
    const auto columns = be16(p1, offset + 8);
    const auto rows = be16(p1, offset + 10);
    if (address < 0x200000 || address >= 0x300000 || columns == 0 || rows == 0) return std::nullopt;
    const std::size_t p2_offset = address - 0x100000;
    const std::size_t size = static_cast<std::size_t>(columns) * rows * 4;
    if (p2_offset > p2_size || size > p2_size - p2_offset) return std::nullopt;
    return StageMapDescriptor{address, auxiliary, columns, rows, p2_offset};
}

std::optional<FrameList<StagePaletteEntry>> parse_stage_palettes(std::span<const std::uint8_t> p1,
                                                                   std::size_t offset) {
    FrameList<StagePaletteEntry> entries;
    while (offset <= p1.size() && p1.size() - offset >= 2) {
        const auto slot = be16(p1, offset);
        if (slot == 0xFFFF) return entries;
        if (p1.size() - offset < 6) return std::nullopt;
        entries.push_back({slot, be16(p1, offset + 2), be16(p1, offset + 4)});
        offset += 6;
    }
    return std::nullopt;
}

std::optional<std::array<std::uint16_t, 16>> decode_stage_palette(
    std::span<const std::uint8_t> p2, std::uint16_t palette_id) noexcept {
    if (palette_id >= 0x600 || p2.size() < 0x11C000) return std::nullopt;
    std::array<std::uint16_t, 16> result{};
    const std::size_t base = 0x100000 + static_cast<std::size_t>(palette_id) * 32;
    for (std::size_t i = 0; i < result.size(); ++i) {
        const auto raw = be16(p2, base + i * 2);
        const auto doubled = static_cast<std::uint16_t>(static_cast<unsigned>(raw) * 2U);
        const int displacement = doubled >= 0x8000 ? static_cast<int>(doubled) - 0x10000 : doubled;
        result[i] = be16(p2, static_cast<std::size_t>(0x114000 + displacement));
    }
    return result;
}

std::optional<StageCell> read_stage_cell(std::span<const std::uint8_t> p2, const StageMapDescriptor& map,
                                         std::size_t column, std::size_t row) noexcept {
    if (column >= map.columns || row >= map.rows) return std::nullopt;
    const std::size_t index = (column * map.rows + row) * 4;
    if (map.p2_offset > p2.size() || index > p2.size() - map.p2_offset || p2.size() - map.p2_offset - index < 4)
        return std::nullopt;
    const auto offset = map.p2_offset + index;
    const auto low = be16(p2, offset);
    const auto slot = p2[offset + 2];
    const auto attr = p2[offset + 3];
    return StageCell{low, slot, attr, (static_cast<std::uint32_t>(attr & 0x30) << 12) | low};
}

std::optional<StageClip> clip_stage_rect(std::uint16_t raw_x, std::uint16_t raw_y,
    std::uint16_t width, std::uint16_t height, std::uint16_t ring_x, std::uint16_t ring_y,
    std::uint16_t map_columns, std::uint16_t map_rows) noexcept {
    if (!width || !height || !map_columns || !map_rows || width > 2047 || height > 2047 ||
        map_columns > 2047 || map_rows > 2047) return std::nullopt;
    auto signed12 = [](std::uint16_t v) {
        const int low = v & 0x0FFF;
        return low >= 0x0800 ? low - 0x1000 : low;
    };
    int x = signed12(raw_x), y = signed12(raw_y), w = width, h = height;
    int dx = ring_x, dy = ring_y;
    if (x >= map_columns || y >= map_rows) return std::nullopt;
    if (x < 0) { w += x; if (w <= 0) return std::nullopt; dx -= x; x = 0; }
    if (y < 0) { h += y; if (h <= 0) return std::nullopt; dy += y; y = 0; }
    if (x + w >= map_columns) { w = map_columns - x; if (w <= 0) return std::nullopt; }
    if (y + h >= map_rows) { h = map_rows - y; if (h <= 0) return std::nullopt; }
    return StageClip{static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y),
        static_cast<std::uint16_t>(w), static_cast<std::uint16_t>(h),
        static_cast<std::uint16_t>(dx & 31), static_cast<std::uint16_t>((~dy) & 31)};
}

std::optional<FrameList<StageDrawCell>> plan_stage_cells(std::span<const std::uint8_t> p2,
    const StageMapDescriptor& map, const StageClip& clip, std::uint16_t sprite_base,
    std::span<const std::uint8_t> column_offsets, std::uint8_t row_bias) {
    if (column_offsets.size() < 64 || !clip.width || !clip.height || clip.ring_x >= 32 || clip.ring_y >= 32 ||
        sprite_base >= 0x1E0 || static_cast<std::size_t>(clip.x) + clip.width > map.columns ||
        static_cast<std::size_t>(clip.y) + clip.height > map.rows) return std::nullopt;
    FrameList<StageDrawCell> result;
    result.reserve(static_cast<std::size_t>(clip.width) * clip.height);
    for (std::uint32_t column = 0; column < clip.width; ++column) {
        const auto ring = static_cast<std::uint16_t>((clip.ring_x + column) & 31U);
        const int raw = column_offsets[static_cast<std::size_t>(ring) * 2];
        const int signed_byte = raw >= 128 ? raw - 256 : raw;
        // 68k ASR.B rounds negative values toward minus infinity.
        const int shifted = signed_byte >= 0 ? signed_byte / 8 : -((-signed_byte + 7) / 8);
        const auto start_row = static_cast<unsigned>(shifted + row_bias + clip.ring_y) & 31U;
        for (std::uint32_t row = 0; row < clip.height; ++row) {
            const auto source_col = static_cast<std::uint16_t>(clip.x + column);
            const auto source_row = static_cast<std::uint16_t>(clip.y + row);
            const auto cell = read_stage_cell(p2, map, source_col, source_row);
            if (!cell) return std::nullopt;
            result.push_back({source_col, source_row, static_cast<std::uint16_t>(sprite_base + 1 + ring),
                              static_cast<std::uint16_t>((start_row + row) & 31U), *cell});
        }
    }
    return result;
}

std::optional<FrameList<StageTerrainByte>> plan_stage_terrain(
    std::span<const std::uint8_t> p2, const StageMapDescriptor& map, const StageClip& clip) {
    if (map.auxiliary_address < 0x200000U || map.auxiliary_address >= 0x300000U ||
        !clip.width || !clip.height || clip.width > 32 || clip.height > 32 || clip.ring_x >= 32 || clip.ring_y >= 32 ||
        static_cast<std::size_t>(clip.x) + clip.width > map.columns ||
        static_cast<std::size_t>(clip.y) + clip.height > map.rows) return std::nullopt;
    const auto start = static_cast<std::size_t>(map.auxiliary_address - 0x100000U);
    FrameList<StageTerrainByte> result;
    result.reserve(static_cast<std::size_t>(clip.width) * clip.height * 4U);
    for (std::uint32_t column = 0; column < clip.width; ++column) {
        const auto grid_column = ((clip.ring_x + column) & 31U) * 128U;
        for (std::uint32_t row = 0; row < clip.height; ++row) {
            const auto source = start + ((static_cast<std::size_t>(clip.x + column) * map.rows + clip.y + row) * 4U);
            if (source > p2.size() || p2.size() - source < 4U) return std::nullopt;
            const auto grid_row = ((clip.ring_y + row) & 31U) * 2U;
            constexpr std::array<unsigned, 4> offsets{0, 0x40, 1, 0x41};
            for (std::size_t i = 0; i < 4; ++i)
                result.push_back({source + i, static_cast<std::uint16_t>(0x86U + grid_column + grid_row + offsets[i]), p2[source + i]});
        }
    }
    return result;
}

std::optional<FrameList<std::uint16_t>> plan_stage_terrain_clear(
    const StageMapDescriptor& map, const StageClip& clip) {
    if (map.auxiliary_address != 0xffffffffU || !clip.width || !clip.height ||
        clip.width > 32 || clip.height > 32 || clip.ring_x >= 32 || clip.ring_y >= 32 ||
        static_cast<std::size_t>(clip.x) + clip.width > map.columns ||
        static_cast<std::size_t>(clip.y) + clip.height > map.rows) return std::nullopt;
    FrameList<std::uint16_t> result;
    result.reserve(static_cast<std::size_t>(clip.width) * clip.height * 4U);
    for (std::uint32_t column = 0; column < clip.width; ++column) {
        const auto grid_column = ((clip.ring_x + column) & 31U) * 128U;
        for (std::uint32_t row = 0; row < clip.height; ++row) {
            const auto grid_row = ((clip.ring_y + row) & 31U) * 2U;
            constexpr std::array<unsigned, 4> offsets{0, 1, 0x40, 0x41};
            for (const auto offset : offsets)
                result.push_back(static_cast<std::uint16_t>(0x86U + grid_column + grid_row + offset));
        }
    }
    return result;
}

bool apply_stage_terrain_plan(std::span<std::uint8_t> grid, std::span<const StageTerrainByte> plan) noexcept {
    if (grid.size() != 0x1000U) return false;
    for (const auto& entry : plan)
        if (entry.grid_offset < 0x86U || entry.grid_offset >= 0x1086U) return false;
    for (const auto& entry : plan) grid[entry.grid_offset - 0x86U] = entry.value;
    return true;
}

bool clear_stage_terrain_grid(std::span<std::uint8_t> grid) noexcept {
    if (grid.size() != 0x1000U) return false;
    std::fill(grid.begin(), grid.end(), 0);
    return true;
}

std::optional<std::uint8_t> overlay_terrain_cell(std::uint8_t old_value, std::uint8_t replacement,
                                                  std::uint8_t special, std::uint32_t overwrite_mask) noexcept {
    const auto old_shape = static_cast<unsigned>(old_value & 0x0fU);
    if (replacement >= 16 || (old_shape != 0 && !(overwrite_mask & (1U << old_shape)))) return std::nullopt;
    return static_cast<std::uint8_t>((old_value & 0xe0U) | replacement | (special ? 0x10U : 0));
}

std::uint16_t terrain_overlay_offset(std::uint16_t x, std::uint16_t y) noexcept {
    return static_cast<std::uint16_t>(0x86U + ((x & 0x3fU) << 6) + (y & 0x3fU));
}

std::optional<TerrainOverlayWindow> prepare_terrain_overlay(std::uint16_t actor_x, std::uint16_t actor_y,
    std::uint16_t terrain_x, std::uint16_t terrain_y, std::span<const std::uint8_t> metadata) noexcept {
    if (metadata.size() < 4 || metadata[2] == 0 || metadata[3] == 0) return std::nullopt;
    const auto asr3 = [](std::uint16_t raw) {
        const int value = raw < 0x8000U ? raw : static_cast<int>(raw) - 0x10000;
        return value >= 0 ? value / 8 : -((-value + 7) / 8);
    };
    const auto signed_byte = [](std::uint8_t raw) { return raw < 0x80 ? static_cast<int>(raw) : static_cast<int>(raw) - 0x100; };
    const auto left = static_cast<std::uint16_t>(0xffc0U - terrain_x);
    const auto top = static_cast<std::uint16_t>(0x0080U - terrain_y);
    const auto x = static_cast<std::uint16_t>(asr3(actor_x) + signed_byte(metadata[0]));
    const auto y = static_cast<std::uint16_t>(-(asr3(actor_y) + signed_byte(metadata[1]) + metadata[3]));
    return TerrainOverlayWindow{x, y, static_cast<std::uint16_t>(asr3(left)),
                                static_cast<std::uint16_t>(-(asr3(top) + 63)), metadata[2], metadata[3]};
}

std::optional<FrameList<TerrainOverlayByte>> plan_terrain_overlay(std::span<const std::uint8_t> grid,
    const TerrainOverlayWindow& window, std::span<const std::uint8_t> metadata) {
    if (grid.size() != 0x1000U || metadata.size() < 10 || window.width == 0 || window.height == 0 ||
        window.width > 64 || window.height > 64 || metadata[2] != window.width || metadata[3] != window.height ||
        metadata.size() - 10U < static_cast<std::size_t>(window.width) * window.height) return std::nullopt;
    const auto mask = (static_cast<std::uint32_t>(metadata[6]) << 24) | (static_cast<std::uint32_t>(metadata[7]) << 16) |
                      (static_cast<std::uint32_t>(metadata[8]) << 8) | metadata[9];
    std::array<std::uint8_t, 0x1000> shadow{};
    std::copy(grid.begin(), grid.end(), shadow.begin());
    FrameList<TerrainOverlayByte> result;
    for (unsigned column = 0; column < window.width; ++column) {
        const auto x = static_cast<std::uint16_t>(window.x + column);
        if (static_cast<std::uint16_t>(x - window.left) >= 64U) continue;
        for (unsigned row = 0; row < window.height; ++row) {
            const auto y = static_cast<std::uint16_t>(window.y + row);
            if (static_cast<std::uint16_t>(y - window.top) >= 64U) continue;
            const auto offset = terrain_overlay_offset(x, y);
            const auto old = shadow[offset - 0x86U];
            const auto old_shape = old & 0x0fU;
            if (old_shape != 0 && !(mask & (1U << old_shape))) continue;
            const auto replacement = metadata[10U + column + row * window.width];
            const auto value = overlay_terrain_cell(old, replacement, metadata[4], mask);
            if (!value) return std::nullopt;
            result.push_back({offset, old, *value});
            shadow[offset - 0x86U] = *value;
        }
    }
    return result;
}

bool apply_terrain_overlay_plan(std::span<std::uint8_t> grid, std::span<const TerrainOverlayByte> plan) noexcept {
    if (grid.size() != 0x1000U) return false;
    std::array<std::uint8_t, 0x1000> shadow{};
    std::copy(grid.begin(), grid.end(), shadow.begin());
    for (const auto& cell : plan) {
        if (cell.grid_offset < 0x86U || cell.grid_offset >= 0x1086U) return false;
        auto& value = shadow[cell.grid_offset - 0x86U];
        if (value != cell.before) return false;
        value = cell.after;
    }
    std::copy(shadow.begin(), shadow.end(), grid.begin());
    return true;
}

StageWindowOrigin stage_window_origin(std::uint32_t x_position, std::uint32_t y_position) noexcept {
    auto top_word_shifted = [](std::uint32_t value) {
        const int word = static_cast<int>(value >> 16);
        const int signed_word = word >= 0x8000 ? word - 0x10000 : word;
        const int shifted = signed_word >= 0 ? signed_word / 16 : -((-signed_word + 15) / 16);
        return static_cast<std::int16_t>(shifted);
    };
    return {top_word_shifted(0xFFC00000U - x_position), top_word_shifted(0x00800000U - y_position)};
}

void setup_stage_layer(StageLayerSetup& layer, std::uint32_t descriptor_address,
    std::uint32_t auxiliary_address, std::uint16_t raw_x, std::uint16_t raw_y) noexcept {
    const auto signed12 = [](std::uint16_t raw) {
        const int value = raw & 0x0FFF;
        return static_cast<std::int16_t>(value >= 0x0800 ? value - 0x1000 : value);
    };
    const auto x = signed12(raw_x);
    const auto y = signed12(raw_y);
    layer.row_bias = auxiliary_address == 0xFFFFFFFFU
        ? static_cast<std::uint8_t>(static_cast<int>(layer.y_offset) - static_cast<int>(y)) : 0;
    layer.descriptor_address = descriptor_address;
    layer.auxiliary_address = auxiliary_address;
    layer.x_offset = x;
    layer.y_offset = y;
}
} // namespace mslug2::recomp
