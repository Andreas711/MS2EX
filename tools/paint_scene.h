#pragma once

// Paints a video::Scene the slow and simple way: what a graphics card has to do with it. For tests.

#include "mslug2/video/scene.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

inline std::vector<std::uint32_t> paint_scene(const mslug2::video::Scene& scene) {
    using mslug2::video::Scene;
    const int height = mslug2::video::kScreenHeight * scene.scale;
    std::vector<std::uint32_t> out(static_cast<std::size_t>(scene.width * height), 0x12345678U);
    const auto box = [&](int x, int y, int width, int lines, std::uint32_t color) {
        if (color == 0U) return;
        for (int row = std::max(y, 0); row < std::min(y + lines, height); ++row)
            for (int at = std::max(x, 0); at < std::min(x + width, scene.width); ++at) out[static_cast<std::size_t>(row * scene.width + at)] = color;
    };
    for (const auto& strip : scene.strips) {
        if (strip.kind == Scene::plain) box(strip.x, strip.y, strip.width, strip.lines * scene.scale, strip.pixels[0]);
        else for (int i = 0; i < 16; ++i) box(strip.x + i * scene.scale, strip.y, scene.scale, scene.scale, strip.pixels[static_cast<std::size_t>(i)]);
    }
    for (int y = 0; y < mslug2::video::kScreenHeight; ++y)
        for (int x = 0; x < scene.front_columns; ++x)
            box(scene.front_left + x * scene.scale, y * scene.scale, scene.scale, scene.scale, scene.front[static_cast<std::size_t>(y * scene.front_columns + x)]);
    return out;
}
