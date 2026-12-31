#include "mslug2/runtime/host_text.h"

#include "mslug2/video/lspc.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace mslug2::runtime {

namespace {

constexpr unsigned kEdgePixel = 7U;             // what the letters have on their right and below
constexpr std::uint32_t kEdgeColor = 0x020711U;
constexpr std::uint32_t kNothing = 0x80000000U; // no colour has this bit

}  // namespace

void draw_box(hal::FrameBuffer& frame, int x, int y, int width, int height, std::uint32_t color) {
    const int left = std::clamp(x, 0, video::kScreenWidth), right = std::clamp(x + width, left, video::kScreenWidth);
    for (int row = std::max(y, 0); row < std::min(y + height, video::kScreenHeight); ++row)
        std::fill_n(frame.pixels.begin() + row * video::kScreenWidth + left, right - left, color);
}

void draw_text(hal::FrameBuffer& frame, hal::TileSource& tiles, int x, int y, std::string_view text, std::uint32_t color, int scale) {
    constexpr std::array<unsigned, 4> offsets{16U, 24U, 0U, 8U};
    for (const char letter : text) {
        const char capital = letter >= 'a' && letter <= 'z' ? static_cast<char>(letter - 'a' + 'A') : letter;
        const auto* const data = capital > ' ' && capital <= 'Z' ? tiles.fix_tile(static_cast<std::uint16_t>(0x300 + capital)) : nullptr;
        if (data != nullptr)
            for (unsigned row = 0U; row < 8U; ++row)
                for (unsigned column = 0U; column < 8U; ++column) {
                    const unsigned pixel = data[offsets[column / 2U] + row] >> (column % 2U * 4U) & 15U;
                    if (pixel != 0U)
                        draw_box(frame, x + static_cast<int>(column) * scale, y + static_cast<int>(row) * scale, scale, scale, pixel == kEdgePixel ? kEdgeColor : color);
                }
        x += scale * 8;
    }
}

void clear_layer(hal::FrameBuffer& layer) { layer.pixels.fill(kNothing); }

void draw_layer(const hal::FrameBuffer& layer, int left, int width, int scale, int first, int last, std::span<std::uint32_t> out) {
    for (int y = first; y < last; ++y) {
        const auto* const row = layer.pixels.data() + y / scale * video::kScreenWidth;
        auto* const line = out.data() + static_cast<std::ptrdiff_t>(y - first) * width;
        for (int x = 0; x < video::kScreenWidth; ++x) {
            if ((row[x] & kNothing) != 0U) continue;
            const int from = std::clamp(left + x * scale, 0, width), to = std::clamp(left + (x + 1) * scale, 0, width);
            std::fill(line + from, line + to, row[x] | 0xFF000000U);
        }
    }
}

void put_layer(const hal::FrameBuffer& layer, video::Scene& scene) {
    for (int y = 0; y < video::kScreenHeight; ++y) {
        const auto* const row = layer.pixels.data() + y * video::kScreenWidth;
        auto* const line = scene.front.data() + static_cast<std::ptrdiff_t>(y) * scene.front_columns;
        for (int x = std::max(0, -scene.front_first); x < std::min(video::kScreenWidth, scene.front_columns - scene.front_first); ++x)
            if ((row[x] & kNothing) == 0U) line[scene.front_first + x] = row[x] | 0xFF000000U;
    }
}

}  // namespace mslug2::runtime
