#pragma once

// SDL3 backend of the HAL: window, keyboard and gamepads, clock, and the sound device, which only open_audio opens.

#include "mslug2/hal/audio.h"
#include "mslug2/hal/clock.h"
#include "mslug2/hal/input.h"
#include "mslug2/hal/video.h"

#include <SDL3/SDL.h>

#include <array>
#include <memory>
#include <span>
#include <string>

namespace mslug2::platform {

struct WindowEvents {
    bool quit = false;      // window closed
    bool escape = false;    // Escape: leaves a menu, else the game
    bool mods = false;      // F4: the menu of mods
    bool slowdown = false;  // F3: the original's slowdown on or off
    bool smooth = false;    // F7: the smooth display on or off
    bool wide = false;      // F9: the wide picture on or off
    bool restart = false;   // F5
    bool online = false;    // F8: the menu for a game over the network
    // While enter_text is on: what was typed or pasted, and the keys that edit it.
    std::string text{};
    bool erase = false, enter = false;
    bool missions = false;  // F2: the title with a credit and the mission menu
    bool capture = false;   // F6: record the current frame and replay diagnostics
    bool mute = false;      // M: sound off or on
};

class SdlPlatform final : public hal::VideoOutput, public hal::InputSource, public hal::Clock,
                          public hal::AudioOutput {
public:
    // Opens a window of `scale` times 320x224. On failure returns false; error() says why.
    bool open(const std::string& title, int scale);
    // Opens the default sound device at this volume (0..1). Without it play() does nothing.
    bool open_audio(float volume);
    void set_volume(float volume);
    std::string error() const { return SDL_GetError(); }
    ~SdlPlatform() override;

    WindowEvents poll_events();
    void set_title(const std::string& title);
    void enter_text(bool on);

    bool present(const hal::FrameBuffer& frame, std::string_view message) override;
    void fill_window(bool fill) override { fill_ = fill; }
    double shape() const override;
    int scale(int width) const override;
    double refresh_rate() const override;
    bool wait_for_screen(bool wait) override;
    bool present_enlarged(std::span<const std::uint32_t> pixels, int width, int scale, std::string_view message) override;
    // The window takes the shape for pictures this wide and keeps its height, unless it fills the screen.
    void fit_window(int width);
    hal::PadState read() override;
    std::uint64_t now_ns() override;
    void sleep_until_ns(std::uint64_t deadline) override;
    void play(std::span<const hal::AudioSample> samples) override;
    void set_speed(double speed) override { speed_ = static_cast<float>(speed); }

private:
    void draw_message(std::string_view message, int width);
    // Has the texture ready for a picture of this size, and one more column beside it: where a filled window takes the average of
    // neighbouring pixels, the last one needs a neighbour as well.
    bool prepare(int width, int height);
    // Shows a picture; line(y, out) writes the pixels of its line y.
    template <typename Line> bool show(int width, int height, std::string_view message, Line&& line);

    template <auto Destroy>
    struct Deleter {
        template <typename T>
        void operator()(T* object) const { Destroy(object); }
    };
    using Gamepad = std::unique_ptr<SDL_Gamepad, Deleter<SDL_CloseGamepad>>;

    bool initialized_ = false;
    std::unique_ptr<SDL_Window, Deleter<SDL_DestroyWindow>> window_;
    std::unique_ptr<SDL_Renderer, Deleter<SDL_DestroyRenderer>> renderer_;
    using Texture = std::unique_ptr<SDL_Texture, Deleter<SDL_DestroyTexture>>;
    Texture texture_;
    int texture_width_ = 0, texture_height_ = 0;
    bool fill_ = false, filled_ = false;            // wanted; as the renderer is set
    int logical_width_ = 0;                         // of the picture that the renderer is set for
    bool entering_text_ = false;
    std::unique_ptr<SDL_AudioStream, Deleter<SDL_DestroyAudioStream>> audio_;
    float waiting_ = 0.0F;              // smoothed number of samples between play() and the device
    float speed_ = 1.0F;
    std::array<Gamepad, 2> gamepads_;   // players 1 and 2, in the order they were connected
};

// Writes the picture as a BMP file.
bool save_bmp(std::span<const std::uint32_t> pixels, int width, const std::string& path);

}  // namespace mslug2::platform
