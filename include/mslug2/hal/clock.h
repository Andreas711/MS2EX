#pragma once

// HAL: time. A backend supplies a monotonic clock; FramePacer turns it into the 59.1856 Hz display cadence.

#include "mslug2/video/lspc.h"

#include <cstdint>

namespace mslug2::hal {

class Clock {
public:
    virtual ~Clock() = default;
    virtual std::uint64_t now_ns() = 0;
    virtual void sleep_until_ns(std::uint64_t deadline) = 0;
};

class FramePacer {
public:
    // Waits for the next display period. The deadlines lie on one fixed grid, so rounding does not add up. A host that
    // fell more than `kMaxLagFrames` behind restarts the grid instead of running fast to catch up.
    void wait_next_frame(Clock& clock) { clock.sleep_until_ns(next_frame(clock)); }
    // Goes on to the next display period without waiting, and returns when it begins.
    std::uint64_t next_frame(Clock& clock) {
        const auto now = clock.now_ns();
        if (!started_ || now > deadline(frame_ + kMaxLagFrames)) {
            started_ = true;
            origin_ns_ = now;
            frame_ = 0U;
        }
        ++frame_;
        return deadline(frame_);
    }

    // All following periods begin this much later.
    void delay(std::uint64_t ns) { origin_ns_ += ns; }

    // Whether the picture of the period that ends at `end_ns` should not be shown, because the next one is due already. A machine
    // whose pictures take too long, or that waits for a slow screen, then loses pictures and not time: the game keeps its speed.
    bool leave_out(Clock& clock, std::uint64_t end_ns) {
        left_out_ = clock.now_ns() >= end_ns && left_out_ < kMostLeftOut ? left_out_ + 1U : 0U;
        return left_out_ != 0U;
    }

private:
    static constexpr std::uint64_t kMaxLagFrames = 4U;
    static constexpr unsigned kMostLeftOut = 3U;        // one after another
    std::uint64_t deadline(std::uint64_t frame) const {
        return origin_ns_ + static_cast<std::uint64_t>(static_cast<double>(frame) * 1e9 / video::kFrameRateHz);
    }
    bool started_ = false;
    std::uint64_t origin_ns_ = 0U;
    std::uint64_t frame_ = 0U;
    unsigned left_out_ = 0U;
};

}  // namespace mslug2::hal
