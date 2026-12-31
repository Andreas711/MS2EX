// The SDL3 window (src/platform/sdl3/sdl_platform.h) in several shapes, read back pixel by pixel. SDL's dummy driver, and for the
// graphics card (card.h) hidden windows: nothing is to be seen on the screen, and no sound device is opened.

#include "../src/platform/sdl3/sdl_platform.h"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string_view>
#include <vector>

namespace {

using namespace mslug2;

int failures = 0;
#define CHECK(condition) \
    do { if (!(condition)) { ++failures; std::cerr << "window_tests.cpp:" << __LINE__ << ": " << #condition << '\n'; } } while (false)

constexpr std::uint32_t kRed = 0xFFFF0000U, kGreen = 0xFF00FF00U, kBlue = 0xFF0000FFU;

struct Shown {
    int width = 0, height = 0;
    std::vector<std::uint32_t> pixels{};
    [[nodiscard]] std::uint32_t at(int x, int y) const { return pixels[static_cast<std::size_t>(y * width + x)] & 0xFFFFFFU; }
    [[nodiscard]] int black() const {
        int count = 0;
        for (const auto pixel : pixels) count += (pixel & 0xFFFFFFU) == 0U ? 1 : 0;
        return count;
    }
};

Shown read_back() {
    int count = 0;
    SDL_Window** const windows = SDL_GetWindows(&count);
    Shown shown;
    if (windows != nullptr && count == 1) {
        auto* const renderer = SDL_GetRenderer(windows[0]);
        SDL_SetRenderLogicalPresentation(renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
        SDL_Surface* const raw = SDL_RenderReadPixels(renderer, nullptr);
        SDL_Surface* const surface = raw != nullptr ? SDL_ConvertSurface(raw, SDL_PIXELFORMAT_XRGB8888) : nullptr;
        if (surface != nullptr) {
            shown.width = surface->w;
            shown.height = surface->h;
            for (int y = 0; y < surface->h; ++y) {
                const auto* const line = reinterpret_cast<const std::uint32_t*>(static_cast<const std::uint8_t*>(surface->pixels) + y * surface->pitch);
                shown.pixels.insert(shown.pixels.end(), line, line + surface->w);
            }
        }
        SDL_DestroySurface(surface);
        SDL_DestroySurface(raw);
    }
    SDL_free(windows);
    return shown;
}

// A window of this size. read_back() changes how the renderer is set, so that each picture has a window of its own.
std::unique_ptr<platform::SdlPlatform> open(int width, int height, bool touch = false) {
    // SDL_Quit forgets them, so before each window.
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
    auto window = std::make_unique<platform::SdlPlatform>();
    CHECK(window->open("window_tests", 1, touch));
    if (SDL_GetCurrentVideoDriver() == nullptr || std::string_view(SDL_GetCurrentVideoDriver()) != "dummy") std::exit(EXIT_FAILURE);
    int count = 0;
    SDL_Window** const windows = SDL_GetWindows(&count);
    if (windows != nullptr && count == 1) CHECK(SDL_SetWindowSize(windows[0], width, height) && SDL_SyncWindow(windows[0]));
    SDL_free(windows);
    (void)window->poll_events();
    return window;
}

// The same with the graphics card, and what it has shown last. nullptr if this computer has none.
struct CardWindow {
    platform::Card::Kept kept{};
    std::unique_ptr<platform::SdlPlatform> window = std::make_unique<platform::SdlPlatform>();
    bool open(int width, int height, bool touch = false) {
        SDL_ResetHint(SDL_HINT_VIDEO_DRIVER);
        SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
        if (!window->open("window_tests", 1, touch, true)) return false;
        resize(width, height);
        if (!window->use_card(true)) {
            CHECK(!window->card_error().empty() && window->card() == nullptr);
            return false;
        }
        window->card()->keep_pictures(&kept);
        return true;
    }
    void resize(int width, int height) {
        int count = 0;
        SDL_Window** const windows = SDL_GetWindows(&count);
        if (windows != nullptr && count == 1) CHECK(SDL_SetWindowSize(windows[0], width, height) && SDL_SyncWindow(windows[0]));
        SDL_free(windows);
        (void)window->poll_events();
    }
    [[nodiscard]] Shown shown() const { return {kept.width, kept.height, kept.pixels}; }
};

// picture() as a list of parts.
video::Scene scene(int width, int scale, int edge) {
    video::Scene made;
    made.width = width;
    made.scale = scale;
    const auto box = [&](int x, int across, std::uint32_t color) { made.strips.push_back({static_cast<std::int16_t>(x), 0, video::Scene::plain, static_cast<std::uint8_t>(video::kScreenHeight), static_cast<std::uint16_t>(across), {color}}); };
    box(0, width, kGreen);
    box(0, edge, kRed);
    box(width - edge, edge, kBlue);
    made.front_columns = video::kScreenWidth;
    made.front.assign(static_cast<std::size_t>(video::kScreenWidth * video::kScreenHeight), 0U);
    return made;
}

// Green with a red line at the left and a blue one at the right edge.
std::vector<std::uint32_t> picture(int width, int height, int edge) {
    std::vector<std::uint32_t> pixels(static_cast<std::size_t>(width * height), kGreen);
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < edge; ++x) {
            pixels[static_cast<std::size_t>(y * width + x)] = kRed;
            pixels[static_cast<std::size_t>(y * width + width - 1 - x)] = kBlue;
        }
    return pixels;
}

void test_original(int width, int height, int scale) {
    const auto window = open(width, height);
    CHECK(window->scale(video::kScreenWidth) == scale);
    const auto frame = std::make_unique<hal::FrameBuffer>();
    const auto pixels = picture(video::kScreenWidth, video::kScreenHeight, 1);
    std::copy(pixels.begin(), pixels.end(), frame->pixels.begin());
    CHECK(window->present(*frame, "") && window->present(*frame, ""));      // SDL draws the first one in the window's old size
    const auto shown = read_back();
    CHECK(shown.width == width && shown.height == height);
    if (shown.width != width || shown.height != height) return;
    // Square pixels of one size in the middle, black around them.
    const int across = video::kScreenWidth * scale, down = video::kScreenHeight * scale, left = (width - across) / 2, top = (height - down) / 2;
    CHECK(shown.black() == width * height - across * down);
    CHECK(shown.at(left, top) == (kRed & 0xFFFFFFU) && shown.at(left + scale, top) == (kGreen & 0xFFFFFFU) && shown.at(left + across - 1, top + down - 1) == (kBlue & 0xFFFFFFU));
}

void test_filled(int width, int height, int picture_width, int scale) {
    const auto window = open(width, height);
    window->fill_window(true);
    CHECK(std::abs(window->shape() - static_cast<double>(width) / height) < 1e-9);
    // First a larger one, so that the texture has room for something that must not be seen.
    CHECK(window->present_enlarged(std::vector<std::uint32_t>(static_cast<std::size_t>((picture_width + 40) * video::kScreenHeight * scale), 0xFF000000U), picture_width + 40, scale, ""));
    CHECK(window->present_enlarged(picture(picture_width, video::kScreenHeight * scale, 2 * scale), picture_width, scale, ""));
    const auto shown = read_back();
    CHECK(shown.width == width && shown.height == height && shown.black() == 0);
    if (shown.pixels.empty()) return;
    bool edges = true;
    for (int y = 0; y < shown.height; ++y) edges = edges && shown.at(0, y) == (kRed & 0xFFFFFFU) && shown.at(shown.width - 1, y) == (kBlue & 0xFFFFFFU);
    CHECK(edges);
}

void test_filled_menu(int width, int height) {
    const auto window = open(width, height);
    window->fill_window(true);
    const auto frame = std::make_unique<hal::FrameBuffer>();
    frame->pixels.fill(kGreen);
    CHECK(window->present(*frame, "") && window->present(*frame, ""));      // SDL draws the first one in the window's old size
    CHECK(read_back().black() == 0);
}

// The whole height is used, the controls are drawn over it, and fingers find what is seen.
void test_touch(int width, int height, bool wide) {
    const auto window = open(width, height, true);
    window->fill_window(wide);
    const int picture_width = wide ? 448 : video::kScreenWidth;
    if (wide) CHECK(std::abs(window->shape() - std::min(static_cast<double>(width) / height, 2.0)) < 1e-9);
    const auto show = [&] { return window->present_enlarged(picture(picture_width * 4, video::kScreenHeight * 4, 8), picture_width * 4, 4, ""); };
    CHECK(show() && show());
    const auto finger = [&](Uint32 type, float x, float y) {
        SDL_Event event{};
        event.type = type;
        event.tfinger.fingerID = 7U;
        event.tfinger.x = x / static_cast<float>(width);
        event.tfinger.y = y / static_cast<float>(height);
        CHECK(SDL_PushEvent(&event));
    };
    // JUMP, where TouchControls puts it on a screen with the scale 1.
    const float unit = std::min(static_cast<float>(std::min(width, height)) * 0.1F, 160.0F * 0.32F);
    const float jump_x = static_cast<float>(width) - 1.4F * unit, jump_y = static_cast<float>(height) - 2.0F * unit;
    finger(SDL_EVENT_FINGER_DOWN, jump_x, jump_y);
    (void)window->poll_events();
    CHECK(window->read().pads[0] == hal::kPadB);
    finger(SDL_EVENT_FINGER_UP, jump_x, jump_y);
    (void)window->poll_events();
    CHECK(window->read().pads[0] == 0U);
    window->show_menu_controls(true);
    // The middle of the screen is the middle of a menu, and a quarter of the picture's height below that is 56 lines farther down.
    const float scale = std::min(static_cast<float>(width) / static_cast<float>(wide ? 448 : 320), static_cast<float>(height) / 224.0F);
    for (const auto type : {SDL_EVENT_FINGER_DOWN, SDL_EVENT_FINGER_UP}) finger(type, static_cast<float>(width) / 2.0F + 100.4F * scale, static_cast<float>(height) / 2.0F + 56.4F * scale);
    const auto events = window->poll_events();
    CHECK(events.tap && events.tap->x == 260 && events.tap->y == 168 && !window->poll_events().tap);
    CHECK(show());
    const auto shown = read_back();
    CHECK(shown.width == width && shown.height == height);
    if (shown.width != width || shown.height != height) return;
    // Away from the controls: the picture's first and last line at its middle, and its left and right edge.
    const int across = static_cast<int>(static_cast<float>(wide ? 448 : 320) * scale), left = (width - across) / 2;
    CHECK(shown.at(width / 2, height / 2) == (kGreen & 0xFFFFFFU) && shown.at(left + 2, height / 2) == (kRed & 0xFFFFFFU) && shown.at(left + across - 3, height / 2) == (kBlue & 0xFFFFFFU));
    const int down = static_cast<int>(224.0F * scale), top = (height - down) / 2;
    CHECK(shown.at(width / 2, top + 1) == (kGreen & 0xFFFFFFU) && shown.at(width / 2, top + down - 2) == (kGreen & 0xFFFFFFU));
    if (left > 3) CHECK(shown.at(left - 3, height / 2) == 0U && shown.at(left + across + 2, height / 2) == 0U);
}

// Changed keys, a caught key, and the arrows and Enter in a menu whatever was chosen. The dummy driver takes no keys itself: only events.
void test_keys() {
    using runtime::PlayerOptions;
    using Action = PlayerOptions::Action;
    const auto window = open(640, 448);
    const auto key = [&](SDL_Scancode code) {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.scancode = code;
        event.key.down = true;
        CHECK(SDL_PushEvent(&event));
        return window->poll_events();
    };
    CHECK(key(SDL_SCANCODE_F4).mods && key(SDL_SCANCODE_F11).full_screen && key(SDL_SCANCODE_M).mute && key(SDL_SCANCODE_ESCAPE).escape && !key(SDL_SCANCODE_A).mods);
    PlayerOptions options;
    options.bind(Action::mods, SDL_SCANCODE_A);
    window->set_keys(options);
    CHECK(key(SDL_SCANCODE_A).mods && !key(SDL_SCANCODE_F4).mods && key(SDL_SCANCODE_RETURN).enter);
    window->catch_code(true);
    const auto caught = key(SDL_SCANCODE_A);
    CHECK(caught.key == SDL_SCANCODE_A && !caught.mods && caught.button == PlayerOptions::kNone && !key(SDL_SCANCODE_RETURN).enter);
    CHECK(key(SDL_SCANCODE_ESCAPE).escape && key(SDL_SCANCODE_ESCAPE).key == PlayerOptions::kNone);
    window->catch_code(false);
    CHECK(key(SDL_SCANCODE_A).key == PlayerOptions::kNone);
    window->enter_text(true);
    CHECK(!key(SDL_SCANCODE_A).mods && key(SDL_SCANCODE_RETURN).enter);
    window->enter_text(false);
    CHECK(window->code_name(false, SDL_SCANCODE_Z) == "Z" && window->code_name(false, SDL_SCANCODE_RETURN) == "ENTER" && window->code_name(false, SDL_SCANCODE_KP_0) == "NUM 0");
    for (int code = 0; code < 300; ++code) CHECK(!window->code_name(false, code).empty() && !window->code_name(true, code).empty());
    CHECK(window->code_name(true, SDL_GAMEPAD_BUTTON_SOUTH) == "A" && window->code_name(true, PlayerOptions::kLeftTrigger) == "LEFT TRIGGER");
    CHECK(!window->full_screen());
    window->set_window_scale(3);
    int count = 0, width = 0, height = 0;
    SDL_Window** const windows = SDL_GetWindows(&count);
    CHECK(windows != nullptr && count == 1 && SDL_GetWindowSize(windows[0], &width, &height) && width == 960 && height == 672);
    SDL_free(windows);
}

// SDL's virtual gamepad: the button that opens the menu, and the triggers, which are no buttons to SDL.
void test_gamepad() {
    using runtime::PlayerOptions;
    using Action = PlayerOptions::Action;
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    const auto window = open(640, 448);
    SDL_VirtualJoystickDesc about;
    SDL_INIT_INTERFACE(&about);
    about.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    about.naxes = SDL_GAMEPAD_AXIS_COUNT;
    about.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    const auto id = SDL_AttachVirtualJoystick(&about);
    SDL_Joystick* const stick = SDL_OpenJoystick(id);
    CHECK(id != 0U && stick != nullptr);
    if (stick == nullptr) return;
    SDL_SetJoystickVirtualAxis(stick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_JOYSTICK_AXIS_MIN);
    SDL_SetJoystickVirtualAxis(stick, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, SDL_JOYSTICK_AXIS_MIN);
    (void)window->poll_events();
    const auto set = [&](int button, bool down) {
        if (button == PlayerOptions::kLeftTrigger) CHECK(SDL_SetJoystickVirtualAxis(stick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, down ? SDL_JOYSTICK_AXIS_MAX : SDL_JOYSTICK_AXIS_MIN));
        else CHECK(SDL_SetJoystickVirtualButton(stick, button, down));
        return window->poll_events();
    };
    const auto press = [&](int button) {
        const auto events = set(button, true);
        const auto still = window->poll_events(), after = set(button, false);
        CHECK(!still.menu && !after.menu && still.button == PlayerOptions::kNone && after.button == PlayerOptions::kNone);
        return events;
    };
    CHECK(press(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER).menu);
    CHECK(!press(SDL_GAMEPAD_BUTTON_SOUTH).menu && !press(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER).menu && !press(PlayerOptions::kLeftTrigger).menu);
    // In a menu the directions move, the button for shooting chooses, the one for jumping goes back.
    (void)set(SDL_GAMEPAD_BUTTON_DPAD_DOWN, true);
    CHECK(window->read_menu().pads[0] == hal::kPadDown && !set(SDL_GAMEPAD_BUTTON_DPAD_DOWN, false).menu);
    (void)set(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true);
    CHECK(window->read_menu().pads[0] == 0U && window->read().start_select == 0U && !set(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false).menu);
    // Another button for it. The press that chooses it does not open or close anything, neither does holding it.
    PlayerOptions options;
    for (const int button : {static_cast<int>(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER), PlayerOptions::kLeftTrigger}) {
        window->catch_code(true);
        const auto caught = set(button, true);
        CHECK(caught.button == button && !caught.menu);
        options.bind(Action::pad_menu, caught.button);
        window->set_keys(options);
        window->catch_code(false);
        CHECK(!window->poll_events().menu && !set(button, false).menu);
        CHECK(press(button).menu && !press(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER).menu);
    }
    window->catch_code(true);
    // The guide button always means the menu. Only once in this test: SDL holds its release back for a quarter of a second.
    CHECK(press(SDL_GAMEPAD_BUTTON_DPAD_UP).button == PlayerOptions::kNone && press(SDL_GAMEPAD_BUTTON_GUIDE).menu);
    window->catch_code(false);
    SDL_CloseJoystick(stick);
    CHECK(SDL_DetachVirtualJoystick(id));
}

// Gamepads that come and go while the program runs. SDL can announce the same one twice: once when it is connected and once
// when it has found out what its buttons are. Each is one player.
void test_connecting() {
    // Without the gamepads of the computer that runs this.
    constexpr std::array kDrivers{SDL_HINT_XINPUT_ENABLED, SDL_HINT_JOYSTICK_HIDAPI, SDL_HINT_JOYSTICK_RAWINPUT, SDL_HINT_JOYSTICK_WGI,
                                  SDL_HINT_JOYSTICK_DIRECTINPUT, SDL_HINT_JOYSTICK_GAMEINPUT};
    for (const char* const driver : kDrivers) SDL_SetHint(driver, "0");
    {
        const auto window = open(640, 448);
        struct Stick { SDL_JoystickID id; SDL_Joystick* open; };
        const auto connect = [&](std::uint16_t product) {
            SDL_VirtualJoystickDesc about;
            SDL_INIT_INTERFACE(&about);
            about.type = SDL_JOYSTICK_TYPE_GAMEPAD;
            about.vendor_id = 0x1234U;
            about.product_id = product;         // another model, whose buttons SDL does not know yet
            about.naxes = SDL_GAMEPAD_AXIS_COUNT;
            about.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
            const auto id = SDL_AttachVirtualJoystick(&about);
            const Stick stick{id, SDL_OpenJoystick(id)};
            CHECK(id != 0U && stick.open != nullptr);
            (void)window->poll_events();
            return stick;
        };
        const auto disconnect = [&](const Stick& stick) {
            SDL_CloseJoystick(stick.open);
            CHECK(SDL_DetachVirtualJoystick(stick.id));
            (void)window->poll_events();
        };
        // Start and the button for shooting at once: what the game gets.
        const auto pressed = [&](const Stick& stick) {
            for (const auto button : {SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_WEST}) CHECK(SDL_SetJoystickVirtualButton(stick.open, button, true));
            (void)window->poll_events();
            const auto state = window->read();
            for (const auto button : {SDL_GAMEPAD_BUTTON_START, SDL_GAMEPAD_BUTTON_WEST}) CHECK(SDL_SetJoystickVirtualButton(stick.open, button, false));
            (void)window->poll_events();
            CHECK(window->read() == hal::PadState{});
            return state;
        };
        hal::PadState first{}, second{};
        first.pads[0] = second.pads[1] = hal::kPadA;
        first.start_select = hal::kStart1;
        second.start_select = hal::kStart2;
        const auto one = connect(1U);
        CHECK(pressed(one) == first);
        const auto two = connect(2U);
        CHECK(pressed(one) == first && pressed(two) == second);
        // The place of one that goes is free for the next.
        disconnect(one);
        CHECK(pressed(two) == second);
        const auto three = connect(3U);
        CHECK(pressed(three) == first && pressed(two) == second);
        disconnect(two);
        disconnect(three);
    }
    for (const char* const driver : kDrivers) SDL_ResetHint(driver);
}

// The graphics driver was exchanged while the game runs: the picture comes back, and as before.
void test_lost_device() {
    const auto window = open(1000, 700);
    const auto frame = std::make_unique<hal::FrameBuffer>();
    frame->pixels.fill(kGreen);
    CHECK(window->present(*frame, "") && window->present(*frame, ""));
    SDL_Event event{};
    event.type = SDL_EVENT_RENDER_DEVICE_LOST;
    CHECK(SDL_PushEvent(&event));
    (void)window->poll_events();
    CHECK(window->present(*frame, "a message") && window->present(*frame, ""));
    const auto shown = read_back();
    CHECK(shown.width == 1000 && shown.height == 700 && shown.black() == 1000 * 700 - 960 * 672 && shown.at(500, 350) == (kGreen & 0xFFFFFFU));
    event = {};
    event.type = SDL_EVENT_WINDOW_DISPLAY_CHANGED;
    CHECK(SDL_PushEvent(&event) && window->poll_events().other_rate && !window->poll_events().other_rate);
}

int count_different(const Shown& one, const Shown& other, int tolerance) {
    if (one.width != other.width || one.height != other.height || one.pixels.empty()) return -1;
    int count = 0;
    for (std::size_t i = 0U; i < one.pixels.size(); ++i)
        for (const unsigned shift : {0U, 8U, 16U})
            if (std::abs(static_cast<int>(one.pixels[i] >> shift & 0xFFU) - static_cast<int>(other.pixels[i] >> shift & 0xFFU)) > tolerance) {
                ++count;
                break;
            }
    return count;
}

// The graphics card shows in a window what SDL's renderer shows there: the same place and size, the message, the controls.
void test_card(int width, int height, int picture_width, int scale, bool fill, bool touch, std::string_view message) {
    Shown expected;
    {
        const auto window = open(width, height, touch);
        window->fill_window(fill);
        const auto pixels = picture(picture_width, video::kScreenHeight * scale, 2 * scale);
        CHECK(window->present_enlarged(pixels, picture_width, scale, message) && window->present_enlarged(pixels, picture_width, scale, message));
        expected = read_back();
    }
    CardWindow card;
    if (!card.open(width, height, touch)) {
        CHECK(!"no graphics card");
        return;
    }
    card.window->fill_window(fill);
    const auto made = scene(picture_width, scale, 2 * scale);
    for (int i = 0; i < 2; ++i) CHECK(card.window->present_scene(made, message));
    // Where the picture is stretched the two round differently, but nowhere by more than a pixel at an edge.
    const int different = count_different(card.shown(), expected, 2), allowed = fill || touch ? 10 * (width + height) : 0;
    if (different < 0 || different > allowed) {
        ++failures;
        std::cerr << "window_tests.cpp: card " << width << 'x' << height << " picture " << picture_width << " scale " << scale << ": " << different << " different pixels, window " << card.kept.width << 'x' << card.kept.height << '\n';
    }
}

// Back and forth between the two in one window, other sizes, a message that comes and goes, a menu alone, light and tube.
void test_card_changes() {
    CardWindow card;
    if (!card.open(1000, 700)) {
        CHECK(!"no graphics card");
        return;
    }
    auto& window = *card.window;
    const auto frame = std::make_unique<hal::FrameBuffer>();
    frame->pixels.fill(kGreen & 0xFFFFFFU);
    const auto green = [&](int width, int height, int scale) {
        const auto shown = card.shown();
        CHECK(shown.width == width && shown.height == height && !shown.pixels.empty());
        if (!shown.pixels.empty()) CHECK(shown.black() == width * height - 320 * 224 * scale * scale && shown.at(width / 2, height / 2) == (kGreen & 0xFFFFFFU));
    };
    for (int round = 0; round < 3; ++round) {
        CHECK(window.present(*frame, ""));
        green(1000, 700, 3);
        CHECK(window.present(*frame, "a message") && card.shown().at(30, 680) == 0x003700U && card.shown().at(500, 350) == (kGreen & 0xFFFFFFU));
        CHECK(window.present(*frame, ""));
        green(1000, 700, 3);
        card.resize(660, 460);
        CHECK(window.scale(video::kScreenWidth) == 2 && window.present(*frame, "") && window.present(*frame, ""));
        green(660, 460, 2);
        window.set_look({true, true});
        CHECK(window.present(*frame, "") && window.wait_for_screen(true) && window.present(*frame, "") && window.wait_for_screen(false));
        window.set_look({});
        CHECK(window.use_card(false) && window.card() == nullptr && window.present(*frame, "") && window.present(*frame, "back"));
        CHECK(window.scale(video::kScreenWidth) == 2);
        card.resize(1000, 700);
        CHECK(window.present(*frame, "") && window.use_card(true) && window.card() != nullptr);
        if (window.card() == nullptr) return;
        window.card()->keep_pictures(&card.kept);
    }
}

// It gives up during play, here because of a picture that is too large for any card: the usual renderer goes on in the same window,
// and what is still sent as parts before the program notices is no fault.
void test_card_gives_up() {
    CardWindow card;
    if (!card.open(1000, 700)) {
        CHECK(!"no graphics card");
        return;
    }
    auto& window = *card.window;
    const auto small = scene(960, 3, 6), large = scene(30'000, 1, 1);
    CHECK(window.present_scene(small, "") && window.card() != nullptr);
    CHECK(window.present_scene(large, "") && window.card() == nullptr && !window.card_error().empty());
    CHECK(window.present_scene(small, ""));
    const auto frame = std::make_unique<hal::FrameBuffer>();
    frame->pixels.fill(kGreen);
    CHECK(window.present(*frame, "") && window.present(*frame, "") && window.present(*frame, ""));
    const auto shown = read_back();
    CHECK(shown.width == 1000 && shown.height == 700 && shown.black() == 1000 * 700 - 960 * 672);
    CHECK(window.use_card(true) && window.present_scene(small, ""));       // and again, if the player wants it
}

// SDL's dummy windows are none for a graphics card: the usual renderer goes on.
void test_no_card() {
    const auto window = open(1000, 700);
    CHECK(!window->use_card(true) && window->card() == nullptr && !window->card_error().empty());
    const auto frame = std::make_unique<hal::FrameBuffer>();
    frame->pixels.fill(kGreen);
    CHECK(window->present(*frame, "") && window->present(*frame, ""));
    CHECK(read_back().black() == 1000 * 700 - 960 * 672);
}

bool has_card() {
    CardWindow card;
    if (card.open(320, 224)) return true;
    std::cout << "window_tests: no graphics card for the new renderer (" << card.window->card_error() << ")\n";
    return false;
}

}  // namespace

int main() {
    test_no_card();
    if (has_card()) {
        test_card_changes();
        test_card_gives_up();
        test_card(1000, 700, 960, 3, false, false, "");
        test_card(1000, 700, 960, 3, false, false, "A message that is so long that it needs more than one line of the picture to be told");
        test_card(1920, 1080, 1280, 4, false, false, "short");
        test_card(1920, 1080, 1593, 4, true, false, "");
        test_card(700, 900, 960, 3, true, false, "stretched");
        test_card(2400, 1080, 1792, 4, true, true, "");
        test_card(2048, 1536, 1280, 4, false, true, "with controls");
    }
    test_keys();
    test_lost_device();
    test_gamepad();
    test_connecting();
    test_original(320, 224, 1);
    test_original(1000, 700, 3);
    test_original(1920, 1080, 4);
    test_filled(1920, 1080, 1593, 4);       // full screen
    test_filled(1920, 1009, 1705, 4);       // the same window with its title bar
    test_filled(1920, 1080, 1280, 4);       // a picture that has to be stretched
    test_filled(640, 480, 960, 3);
    test_filled(700, 900, 960, 3);
    test_filled(2560, 1080, 1792, 4);
    test_filled_menu(1920, 1080);
    test_filled_menu(500, 700);
    test_touch(2400, 1080, false);
    test_touch(2400, 1080, true);
    test_touch(2048, 1536, false);
    if (failures == 0) std::cout << "window_tests: all passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
