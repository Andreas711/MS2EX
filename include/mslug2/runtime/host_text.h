#pragma once

// Boxes and text of the host's own menus, drawn over the finished picture with the cartridge's letters (fix tiles
// 0x300 + ASCII). Neither VRAM nor the palettes change.

#include "mslug2/hal/storage.h"
#include "mslug2/hal/video.h"
#include "mslug2/video/scene.h"

#include <cstdint>
#include <span>
#include <string_view>

namespace mslug2::runtime {

void draw_box(hal::FrameBuffer& frame, int x, int y, int width, int height, std::uint32_t color);
// Lower case is drawn as capitals; what lies outside the picture is left out. The letters keep their dark edge.
void draw_text(hal::FrameBuffer& frame, hal::TileSource& tiles, int x, int y, std::string_view text, std::uint32_t color, int scale = 1);

// A menu can also be drawn on a layer of its own, for pictures that are enlarged or wider than the original's. Where nothing was
// drawn on it, the picture is seen.
void clear_layer(hal::FrameBuffer& layer);
// Puts the lines [first, last) of the enlarged layer over a picture of this width, beginning at its column `left`. `out` holds only
// these lines, 0xFFRRGGBB.
void draw_layer(const hal::FrameBuffer& layer, int left, int width, int scale, int first, int last, std::span<std::uint32_t> out);
// The same for a picture that is a list: into what is in front, in the middle of it.
void put_layer(const hal::FrameBuffer& layer, video::Scene& scene);

}  // namespace mslug2::runtime
