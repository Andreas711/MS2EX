#include "mslug2/runtime/smooth_screen.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace mslug2::runtime {

namespace {

constexpr int kParts = 4, kLargest = 8;
constexpr double kPeriodNs = 1e9 / video::kFrameRateHz;
constexpr double kUsualRate = 240.0;            // when the screen does not say

}  // namespace

int smooth_scale(int on_screen) {
    if (on_screen <= 5) return std::max(on_screen, 1);
    for (const int factor : {5, 4, 3})
        if (on_screen % factor == 0) return factor;
    return std::min(on_screen, kLargest);
}

int filling_scale(int on_screen) { return std::clamp(on_screen, 3, 5); }

int scene_scale(int on_screen, bool fills) { return fills ? std::clamp(on_screen, 3, kLargest) : on_screen <= kLargest ? std::max(on_screen, 1) : smooth_scale(on_screen); }

double SteadyTime::at(std::uint64_t now_ns) {
    const auto now = static_cast<double>(now_ns);
    const double expected = last_ns_ + step_ns_;
    // A little late or early: that was the operating system. Follow slowly. Otherwise pictures have been left out.
    if (started_ && step_ns_ > 0.0 && std::abs(now - expected) < 0.75 * step_ns_) last_ns_ = expected + (now - expected) / 16.0;
    else last_ns_ = now;
    started_ = true;
    return last_ns_;
}

SmoothScreen::SmoothScreen(hal::VideoOutput& video, hal::Clock& clock, double rate, Parallel parallel, bool glides)
    : video_(video), clock_(clock), parallel_(std::move(parallel)) {
    if (!glides) {
        rate_ = video::kFrameRateHz;
        return;
    }
    const double screen = screen_ = video.refresh_rate();
    // A slower rate than the screen's needs its own rhythm.
    screen_waits_ = screen > 0.0 && (rate <= 0.0 || rate > screen - 1.0) && video.wait_for_screen(true);
    rate_ = screen_waits_ ? screen : rate > 0.0 ? rate : screen > 0.0 ? screen : kUsualRate;
    time_.set_rate(rate_);
}

SmoothScreen::~SmoothScreen() {
    if (screen_waits_) (void)video_.wait_for_screen(false);
}

bool SmoothScreen::show(SmoothDisplay& display, std::uint64_t end_ns, std::string_view message) {
    if (!display.glides()) {
        const bool shown = show_at(display, 1.0, message);
        clock_.sleep_until_ns(end_ns);
        return shown;
    }
    const auto step = static_cast<std::uint64_t>(1e9 / rate_);
    // An online game that waits for a slower machine has longer periods: things then glide more slowly.
    const double since = static_cast<double>(end_ns) - static_cast<double>(last_end_ns_);
    const double length = since > kPeriodNs && since < 1.3 * kPeriodNs ? since : kPeriodNs;
    last_end_ns_ = end_ns;
    do {
        if (!screen_waits_) {
            const auto now = clock_.now_ns();
            if (next_ns_ + 4U * step < now || next_ns_ > now + 4U * step) next_ns_ = now;
            if (next_ns_ >= end_ns) break;      // it belongs to the next period
            clock_.sleep_until_ns(next_ns_);
            next_ns_ += step;
        }
        const double at = time_.at(clock_.now_ns());
        if (!show_at(display, 1.0 - (static_cast<double>(end_ns) - at) / length, message)) return false;
    } while (clock_.now_ns() < end_ns);
    if (!screen_waits_) clock_.sleep_until_ns(end_ns);
    return true;
}

bool SmoothScreen::show_at(SmoothDisplay& display, double phase, std::string_view message) {
    if (const double shape = video_.shape(); shape > 0.0) display.set_shape(shape);
    if (scenes_ != nullptr) {
        display.prepare(phase, scene_scale(video_.scale(display.width()), display.wide()));
        display.read_scene(scene_);
        ++pictures_;
        return scenes_->present_scene(scene_, message);
    }
    const int on_screen = video_.scale(display.width()), scale = display.wide() ? filling_scale(on_screen) : smooth_scale(on_screen), height = video::kScreenHeight * scale;
    display.prepare(phase, scale);
    const auto width = static_cast<std::size_t>(display.view().width);
    pixels_.resize(width * static_cast<std::size_t>(height));
    const std::function<void(int)> part = [&](int index) {
        const int first = height * index / kParts, last = height * (index + 1) / kParts;
        display.draw(first, last, std::span(pixels_).subspan(static_cast<std::size_t>(first) * width, static_cast<std::size_t>(last - first) * width));
    };
    if (parallel_) parallel_(kParts, part);
    else for (int index = 0; index < kParts; ++index) part(index);
    ++pictures_;
    return video_.present_enlarged(pixels_, display.view().width, scale, message);
}

}  // namespace mslug2::runtime
