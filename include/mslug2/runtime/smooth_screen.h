#pragma once

// Shows the smooth display's pictures in the rhythm of the screen, whatever its refresh rate: 60, 120, 144 or 240 Hz. If they do
// not glide (a wide picture alone), it shows one for each display period, as the original's are shown.

#include "mslug2/hal/clock.h"
#include "mslug2/hal/video.h"
#include "mslug2/runtime/smooth_display.h"

#include <cstdint>
#include <functional>
#include <string_view>
#include <vector>

namespace mslug2::runtime {

// How many times the pictures are enlarged when they are drawn. The rest is left to the screen, so that a large one does not
// need millions of pixels per picture: the factor divides `on_screen` evenly and is between 3 and 5 where that is possible.
int smooth_scale(int on_screen);
// The same for a picture that fills its window, which hardly ever is a whole multiple: enough for sharp pixels.
int filling_scale(int on_screen);

// And for a graphics card that puts the picture together itself: every pixel of the screen that it can have.
int scene_scale(int on_screen, bool fills);

// Takes a picture as a list of its parts (video/scene.h) instead of finished pixels.
class SceneOutput {
public:
    virtual ~SceneOutput() = default;
    // As hal::VideoOutput::present_enlarged.
    virtual bool present_scene(const video::Scene& scene, std::string_view message) = 0;
};

// When a picture is to be seen: what the clock says at regular calls, without its small irregularities.
class SteadyTime {
public:
    void set_rate(double pictures_per_second) { step_ns_ = pictures_per_second > 0.0 ? 1e9 / pictures_per_second : 0.0; }
    double at(std::uint64_t now_ns);

private:
    double step_ns_ = 0.0, last_ns_ = 0.0;
    bool started_ = false;
};

class SmoothScreen {
public:
    // Does the parts 0 .. parts - 1 of a job, at the same time if it can.
    using Parallel = std::function<void(int parts, const std::function<void(int)>& part)>;
    // `rate`: pictures per second at most; 0: as many as the screen shows. `glides`: whether those of the display do.
    SmoothScreen(hal::VideoOutput& video, hal::Clock& clock, double rate, Parallel parallel = {}, bool glides = true);
    ~SmoothScreen();
    SmoothScreen(const SmoothScreen&) = delete;
    SmoothScreen& operator=(const SmoothScreen&) = delete;

    // From now on the pictures go there; nullptr: to the video output.
    void use_scenes(SceneOutput* output) { scenes_ = output; }

    // Shows the display period that lasts until `end_ns`. False when the output is gone.
    bool show(SmoothDisplay& display, std::uint64_t end_ns, std::string_view message);
    // One picture at a given moment of the period, without waiting. For automated runs.
    bool show_at(SmoothDisplay& display, double phase, std::string_view message);
    [[nodiscard]] double rate() const { return rate_; }
    // False if the screen is not as fast any more as the one this was made for.
    [[nodiscard]] bool suits_screen() const { return screen_ < 0.0 || video_.refresh_rate() == screen_; }
    [[nodiscard]] std::uint64_t pictures() const { return pictures_; }

private:
    hal::VideoOutput& video_;
    hal::Clock& clock_;
    Parallel parallel_;
    double rate_ = 0.0, screen_ = -1.0;     // the second: of the screen, if it matters
    bool screen_waits_ = false;
    SteadyTime time_{};
    std::uint64_t next_ns_ = 0U, last_end_ns_ = 0U, pictures_ = 0U;
    std::vector<std::uint32_t> pixels_{};
    SceneOutput* scenes_ = nullptr;
    video::Scene scene_{};
};

}  // namespace mslug2::runtime
