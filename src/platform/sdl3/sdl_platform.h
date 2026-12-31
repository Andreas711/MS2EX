#pragma once

// SDL3 backend of the HAL: window, keyboard and gamepads, clock, and the sound device, which only open_audio opens.

#include "card.h"

#include "mslug2/hal/audio.h"
#include "mslug2/hal/clock.h"
#include "mslug2/hal/input.h"
#include "mslug2/hal/video.h"
#include "mslug2/runtime/player_options.h"
#include "mslug2/runtime/smooth_screen.h"
#include "mslug2/runtime/touch_controls.h"

#include <SDL3/SDL.h>

#include <array>
#include <atomic>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>

namespace mslug2::platform {

struct WindowEvents {
    bool quit = false;      // window closed
    bool escape = false;    // Escape: opens the menu, or goes back in one
    // The keys that PlayerOptions has for these.
    bool mods = false;      // the menu of mods
    bool slowdown = false;  // the original's slowdown on or off
    bool smooth = false;    // the smooth display on or off
    bool wide = false;      // the wide picture on or off
    bool full_screen = false;
    bool restart = false;
    bool online = false;    // the menu for a game over the network
    bool missions = false;  // the title with a credit and the mission menu
    bool capture = false;   // record the current frame and replay diagnostics
    bool mute = false;      // sound off or on
    // While enter_text is on: what was typed or pasted, and the keys that edit it.
    std::string text{};
    bool erase = false, enter = false;
    // While catch_code is on, only this comes from the keyboard and the gamepads: what was pressed, as PlayerOptions numbers it.
    int key = runtime::PlayerOptions::kNone, button = runtime::PlayerOptions::kNone;
    std::optional<std::string> file{};  // the answer to ask_for_file
    bool menu = false;      // the menu for machines without a keyboard: Android's back, a gamepad's button for it or its guide button, or its place on a touch screen
    bool returned = false;  // the program was in the background and is seen again
    bool other_rate = false;            // the screen may show another number of pictures per second now, or the window is on another one
    struct Tap { int x = 0, y = 0; };   // in the original's 320x224 pixels, where the host's menus are drawn
    std::optional<Tap> tap{};           // a finger on the picture while a menu is open
};

class SdlPlatform final : public hal::VideoOutput, public hal::InputSource, public hal::Clock,
                          public hal::AudioOutput, public runtime::SceneOutput {
public:
    // Opens a window of `scale` times 320x224. `touch`: with controls on the screen, and a picture as high as the window. On Android it is
    // the whole screen. On failure returns false; error() says why. `hidden`: for tests.
    bool open(const std::string& title, int scale, bool touch = false, bool hidden = false);
    // On a touch screen there is only a way back while a menu is open; everything else belongs to the menu.
    void show_menu_controls(bool menu_open);
    // Opens the default sound device at this volume (0..1). Without it play() does nothing.
    bool open_audio(float volume);
    void set_volume(float volume);
    std::string error() const { return SDL_GetError(); }
    ~SdlPlatform() override;

    WindowEvents poll_events();
    void enter_text(bool on);
    void catch_code(bool on) { catching_ = on; }
    void set_keys(const runtime::PlayerOptions& options) { keys_ = options; }
    // What a key or a gamepad's button is called, in letters that the menus have.
    [[nodiscard]] std::string code_name(bool button, int code) const;
    // The controls in one of the host's menus, for player 1: the arrows, Enter and Backspace work there whatever the player has chosen.
    hal::PadState read_menu();
    [[nodiscard]] bool full_screen() const { return (SDL_GetWindowFlags(window_.get()) & SDL_WINDOW_FULLSCREEN) != 0U; }
    void set_full_screen(bool on) { (void)SDL_SetWindowFullscreen(window_.get(), on); }
    void set_window_scale(int scale);
    // Lets the player choose a file, or a folder; poll_events brings the answer.
    void ask_for_file(bool folder);

    // The new renderer (card.h) instead of SDL's, or back to that one. False if it does not work here; then nothing has changed
    // and card_error() says why. While it is used, pictures come through present and present_scene.
    bool use_card(bool on);
    [[nodiscard]] Card* card() const { return card_.get(); }      // nullptr as well once it has given up
    [[nodiscard]] const std::string& card_error() const { return card_error_; }
    void set_look(Card::Look look) { look_ = look; }
    bool present_scene(const video::Scene& scene, std::string_view message) override;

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
    void draw_controls();
    // A round or longish shape, filled or only its edge, in pixels of the window.
    void draw_shape(const runtime::TouchControls::Shape& shape);
    // Where a pixel of the window is in the host's menus.
    [[nodiscard]] WindowEvents::Tap in_menu(runtime::TouchPoint at) const;
    [[nodiscard]] runtime::TouchPoint window_size() const;
    // Whether the picture's pixels are not whole multiples of the screen's, and so are drawn larger and averaged at their edges.
    [[nodiscard]] bool soft() const { return fill_ || touch_; }
    // Has the texture ready for a picture of this size, and one more column beside it: where a filled window takes the average of
    // neighbouring pixels, the last one needs a neighbour as well.
    bool prepare(int width, int height);
    // Also when the one there was is lost.
    bool make_renderer();
    // The renderer's units become the game's pixels.
    bool set_presentation(int logical_width);
    bool output_size(int& width, int& height) const;
    // While the card is used, SDL's renderer draws the message and the controls on a surface as large as the window.
    bool fit_overlay();
    Card::Overlay draw_overlay(std::string_view message, int logical_width);
    // Shows a picture; line(y, out) writes the pixels of its line y.
    template <typename Line> bool show(int width, int height, std::string_view message, Line&& line);

    template <auto Destroy>
    struct Deleter {
        template <typename T>
        void operator()(T* object) const { Destroy(object); }
    };
    using Gamepad = std::unique_ptr<SDL_Gamepad, Deleter<SDL_CloseGamepad>>;

    static bool SDLCALL watch(void* platform, SDL_Event* event);
    // The answer may come late and from another thread.
    struct Answer {
        std::mutex lock;
        std::optional<std::string> file;
    };
    static void SDLCALL answered(void* answer, const char* const* files, int filter);
    [[nodiscard]] bool pressed(SDL_Gamepad* gamepad, int button) const;
    void take_key(WindowEvents& events, SDL_Scancode key) const;
    // A button or a trigger of a gamepad has just been pressed.
    void take_button(WindowEvents& events, int button) const;
    hal::PadState read(bool menu);

    bool initialized_ = false;
    std::atomic<bool> returned_{false};
    std::unique_ptr<SDL_Window, Deleter<SDL_DestroyWindow>> window_;
    std::unique_ptr<SDL_Renderer, Deleter<SDL_DestroyRenderer>> renderer_;
    using Texture = std::unique_ptr<SDL_Texture, Deleter<SDL_DestroyTexture>>;
    Texture texture_;
    std::unique_ptr<Card> card_;
    Card::Look look_{};
    std::string card_error_, overlay_shows_;
    std::unique_ptr<SDL_Surface, Deleter<SDL_DestroySurface>> overlay_;
    video::Scene still_{};
    int texture_width_ = 0, texture_height_ = 0;
    bool fill_ = false, filled_ = false;            // wanted; as the renderer is set
    int logical_width_ = 0;                         // of the picture that the renderer is set for
    bool presentation_set_ = false, waits_ = false;
    bool entering_text_ = false, catching_ = false;
    std::array<bool, 2> triggers_{};    // held down: the left one, the right one
    runtime::PlayerOptions keys_;
    std::shared_ptr<Answer> answer_ = std::make_shared<Answer>();
    bool touch_ = false, controls_shown_ = false, menu_open_ = false;
    runtime::TouchControls controls_;
    int swipe_ = 0;                                 // lines that a menu still has to go
    bool swipe_pressed_ = false;
    std::unique_ptr<SDL_AudioStream, Deleter<SDL_DestroyAudioStream>> audio_;
    float waiting_ = 0.0F;              // smoothed number of samples between play() and the device
    float speed_ = 1.0F;
    std::array<Gamepad, 4> gamepads_;   // in the order they were connected
};

// Writes the picture as a BMP file.
bool save_bmp(std::span<const std::uint32_t> pixels, int width, const std::string& path);

}  // namespace mslug2::platform
