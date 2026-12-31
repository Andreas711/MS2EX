#pragma once

// A picture as a list of its parts instead of finished pixels, for an output that puts it together itself: a graphics card
// (src/platform/sdl3/card.h). MovingPicture::read_scene makes it. Painted one after the other the parts give exactly what
// MovingPicture::draw does.

#include "mslug2/video/lspc.h"

#include <array>
#include <cstdint>
#include <vector>

namespace mslug2::video {

struct Scene {
    enum Kind : std::uint8_t {
        actor,          // something that the game draws as a sprite of its own
        scenery,        // of a scroll plane
        plain,          // one colour, pixels[0], from `x` on over `width` enlarged pixels
    };
    // One line of one sprite. A graphics card reads it as 18 words.
    struct Strip {
        std::int16_t x = 0, y = 0;                  // the upper left corner, in enlarged pixels
        std::uint8_t kind = actor, lines = 1U;      // of the game; each is `scale` high
        std::uint16_t width = 0U;                   // only for `plain`; the others have 16 pixels, each `scale` wide
        std::array<std::uint32_t, 16> pixels{};     // 0xFFRRGGBB; 0: transparent
    };
    static_assert(sizeof(Strip) == 72U);

    int width = 0, scale = 1;                       // enlarged; it is kScreenHeight * scale high
    std::vector<Strip> strips{};                    // back to front

    // In front of all of them: the text and the menus, in the game's own pixels, 0xFFRRGGBB or 0. The first column begins at
    // `front_left`, in enlarged pixels; the original's picture begins with the column `front_first`.
    int front_left = 0, front_first = 0, front_columns = 0;
    std::vector<std::uint32_t> front{};
};

}  // namespace mslug2::video
