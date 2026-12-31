#pragma once

// Plays a mission at random, for the tools that compare the new sound and the new renderer with the original's.

#include "mslug2/hal/input.h"

#include <cstdint>
#include <random>

class EnginePlayer {
public:
    EnginePlayer(int mission, unsigned seed) : mission_(mission), random_(seed) {}
    // The controls of the next period of a game that began with PowerOn::mission_menu.
    mslug2::hal::PadState next() {
        using namespace mslug2;
        const int period = period_++;
        if (period < 120) {     // through the menu
            pads_ = {};
            const int press = (period - 20) / 6;
            if (period < 20 || (period - 20) % 6 >= 3) return pads_;
            if (press == 0 || press == mission_) pads_.pads[0] = hal::kPadA;
            else if (press < mission_) pads_.pads[0] = hal::kPadRight;
            return pads_;
        }
        if (left_-- != 0U) return pads_;
        left_ = 2U + random_() % 14U;
        const auto some = static_cast<std::uint8_t>(random_() & random_());
        const auto right = random_() % 3U != 0U ? hal::kPadRight : std::uint8_t{0U}, shoot = random_() % 2U != 0U ? hal::kPadA : std::uint8_t{0U};
        pads_.pads[0] = hal::without_opposites(static_cast<std::uint8_t>(some | right | shoot));
        pads_.start_select = random_() % 20U == 0U ? static_cast<std::uint8_t>(hal::kStart1 | hal::kCoin1) : std::uint8_t{0U};
        return pads_;
    }

private:
    int mission_, period_ = 0;
    std::mt19937 random_;
    mslug2::hal::PadState pads_{};
    unsigned left_ = 0U;
};
