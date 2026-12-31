#include "sdl_platform.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace mslug2::platform {

namespace {

using runtime::PlayerOptions;
using Action = PlayerOptions::Action;

// PlayerOptions is free of SDL but has its numbers.
static_assert(SDL_SCANCODE_UP == 82 && SDL_SCANCODE_DOWN == 81 && SDL_SCANCODE_LEFT == 80 && SDL_SCANCODE_RIGHT == 79 && SDL_SCANCODE_Z == 29 &&
              SDL_SCANCODE_X == 27 && SDL_SCANCODE_C == 6 && SDL_SCANCODE_V == 25 && SDL_SCANCODE_RETURN == 40 && SDL_SCANCODE_5 == 34 &&
              SDL_SCANCODE_BACKSPACE == 42 && SDL_SCANCODE_F2 == 59 && SDL_SCANCODE_F9 == 66 && SDL_SCANCODE_F11 == 68 && SDL_SCANCODE_M == 16);
static_assert(SDL_GAMEPAD_BUTTON_SOUTH == 0 && SDL_GAMEPAD_BUTTON_EAST == 1 && SDL_GAMEPAD_BUTTON_WEST == 2 && SDL_GAMEPAD_BUTTON_NORTH == 3 &&
              SDL_GAMEPAD_BUTTON_BACK == 4 && SDL_GAMEPAD_BUTTON_START == 6);
static_assert(SDL_GAMEPAD_BUTTON_COUNT < PlayerOptions::kLeftTrigger);

struct PadBinding {
    Action action;
    std::size_t player;
    std::uint8_t pad, start_select;
};
constexpr std::array<PadBinding, 38> kPadKeys{{
    {Action::up, 0U, hal::kPadUp, 0U}, {Action::down, 0U, hal::kPadDown, 0U}, {Action::left, 0U, hal::kPadLeft, 0U}, {Action::right, 0U, hal::kPadRight, 0U},
    {Action::shoot, 0U, hal::kPadA, 0U}, {Action::jump, 0U, hal::kPadB, 0U}, {Action::grenade, 0U, hal::kPadC, 0U}, {Action::button_d, 0U, hal::kPadD, 0U},
    {Action::start, 0U, 0U, hal::kStart1}, {Action::coin, 0U, 0U, hal::kCoin1}, {Action::select, 0U, 0U, hal::kSelect1},
    {Action::up_2, 1U, hal::kPadUp, 0U}, {Action::down_2, 1U, hal::kPadDown, 0U}, {Action::left_2, 1U, hal::kPadLeft, 0U}, {Action::right_2, 1U, hal::kPadRight, 0U},
    {Action::shoot_2, 1U, hal::kPadA, 0U}, {Action::jump_2, 1U, hal::kPadB, 0U}, {Action::grenade_2, 1U, hal::kPadC, 0U}, {Action::button_d_2, 1U, hal::kPadD, 0U},
    {Action::start_2, 1U, 0U, hal::kStart2},
    {Action::up_3, 2U, hal::kPadUp, 0U}, {Action::down_3, 2U, hal::kPadDown, 0U}, {Action::left_3, 2U, hal::kPadLeft, 0U}, {Action::right_3, 2U, hal::kPadRight, 0U},
    {Action::shoot_3, 2U, hal::kPadA, 0U}, {Action::jump_3, 2U, hal::kPadB, 0U}, {Action::grenade_3, 2U, hal::kPadC, 0U}, {Action::button_d_3, 2U, hal::kPadD, 0U},
    {Action::start_3, 2U, 0U, hal::kStart3},
    {Action::up_4, 3U, hal::kPadUp, 0U}, {Action::down_4, 3U, hal::kPadDown, 0U}, {Action::left_4, 3U, hal::kPadLeft, 0U}, {Action::right_4, 3U, hal::kPadRight, 0U},
    {Action::shoot_4, 3U, hal::kPadA, 0U}, {Action::jump_4, 3U, hal::kPadB, 0U}, {Action::grenade_4, 3U, hal::kPadC, 0U}, {Action::button_d_4, 3U, hal::kPadD, 0U},
    {Action::start_4, 3U, 0U, hal::kStart4},
}};
struct ButtonBinding {
    Action action;
    std::uint8_t pad;
};
constexpr std::array<ButtonBinding, 4> kPadButtons{{
    {Action::pad_shoot, hal::kPadA}, {Action::pad_jump, hal::kPadB}, {Action::pad_grenade, hal::kPadC}, {Action::pad_button_d, hal::kPadD},
}};
struct EventKey {
    Action action;
    bool WindowEvents::* event;
};
constexpr std::array<EventKey, 10> kEventKeys{{
    {Action::missions, &WindowEvents::missions}, {Action::slowdown, &WindowEvents::slowdown}, {Action::mods, &WindowEvents::mods},
    {Action::restart, &WindowEvents::restart}, {Action::capture, &WindowEvents::capture}, {Action::smooth, &WindowEvents::smooth},
    {Action::online, &WindowEvents::online}, {Action::wide, &WindowEvents::wide}, {Action::full_screen, &WindowEvents::full_screen},
    {Action::sound, &WindowEvents::mute},
}};
constexpr Sint16 kStickThreshold = 16384;

// The widest picture there is (SmoothDisplay::kWidest). Phones are longer still: there it does not reach the ends of the screen.
constexpr double kWidestShape = 448.0 / video::kScreenHeight;

// Samples kept ready for the device, measured right after a period was added: three periods, 51 ms. The next period
// comes 17 ms later and the device takes about 10 ms at a time, so a late frame does not interrupt the sound.
constexpr float kAudioWaiting = 2816.0F;
constexpr std::size_t kAudioLead = 1877;        // of silence before the first period: the other two
// The device's clock is not the one that paces the picture. Playing up to this much faster or slower (8 cents, which
// nobody hears) keeps the number of waiting samples steady.
constexpr float kAudioCorrection = 0.005F;

}  // namespace

bool SdlPlatform::open(const std::string& title, int scale, bool touch, bool hidden) {
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | (hidden ? SDL_WINDOW_HIDDEN : 0U);
    touch_ = controls_shown_ = touch;
    if (touch) SDL_SetHint(SDL_HINT_TOUCH_MOUSE_EVENTS, "0");
#ifdef SDL_PLATFORM_ANDROID
    SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
    flags |= SDL_WINDOW_FULLSCREEN;
#else
    if (touch) SDL_SetHint(SDL_HINT_MOUSE_TOUCH_EVENTS, "1");       // to try it without a touch screen
#endif
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return false;
    initialized_ = true;
    SDL_AddEventWatch(watch, this);
    window_.reset(SDL_CreateWindow(title.c_str(), video::kScreenWidth * scale, video::kScreenHeight * scale, flags));
    if (!window_) return false;
    return make_renderer();
}

bool SdlPlatform::make_renderer() {
    texture_.reset();
    renderer_.reset();
    presentation_set_ = false;
    renderer_.reset(SDL_CreateRenderer(window_.get(), nullptr));
    if (renderer_ && waits_) (void)wait_for_screen(true);
    return renderer_ && prepare(video::kScreenWidth, video::kScreenHeight);
}

bool SdlPlatform::use_card(bool on) {
    if (on == (card_ != nullptr)) return true;
    // There can be only one of them for a window.
    texture_.reset();
    renderer_.reset();
    overlay_.reset();
    if (on) {
        card_ = Card::open(window_.get());
        if (card_ && (!waits_ || card_->wait_for_screen(true)) && fit_overlay()) return true;
        card_error_ = SDL_GetError();
    }
    card_.reset();
    renderer_.reset();
    overlay_.reset();
    return make_renderer() && !on;
}

bool SdlPlatform::output_size(int& width, int& height) const {
    return card_ ? SDL_GetWindowSizeInPixels(window_.get(), &width, &height) : SDL_GetRenderOutputSize(renderer_.get(), &width, &height);
}

bool SdlPlatform::fit_overlay() {
    int width = 0, height = 0;
    if (!output_size(width, height)) return false;
    width = std::max(width, 1);
    height = std::max(height, 1);
    if (renderer_ && overlay_ && overlay_->w == width && overlay_->h == height) return true;
    renderer_.reset();
    presentation_set_ = false;
    overlay_shows_.clear();
    overlay_.reset(SDL_CreateSurface(width, height, SDL_PIXELFORMAT_ARGB8888));
    if (overlay_) renderer_.reset(SDL_CreateSoftwareRenderer(overlay_.get()));
    return renderer_ != nullptr;
}

Card::Overlay SdlPlatform::draw_overlay(std::string_view message, int logical_width) {
    if (message.empty() && !controls_shown_) return {};
    // What it is to show. It is drawn, and sent to the card, only when that changes.
    std::string shows = std::to_string(logical_width) + (fill_ ? 'f' : ' ') + std::string(message);
    const auto shapes = controls_.shapes();
    if (controls_shown_)
        for (const auto& shape : shapes) {
            for (const float number : {shape.middle.x, shape.middle.y, shape.half_width, shape.half_height}) shows += ' ' + std::to_string(number);
            shows += ' ' + std::to_string(shape.color) + (shape.pressed ? '+' : '-') + std::string(shape.label);
        }
    if (shows == overlay_shows_) return {overlay_.get(), false};
    overlay_shows_ = std::move(shows);
    SDL_SetRenderDrawBlendMode(renderer_.get(), SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(renderer_.get(), 0, 0, 0, 0);
    SDL_RenderClear(renderer_.get());
    if (!message.empty()) draw_message(message, logical_width);
    if (controls_shown_) draw_controls();
    SDL_FlushRenderer(renderer_.get());
    return {overlay_.get(), true};
}

bool SdlPlatform::present_scene(const video::Scene& scene, std::string_view message) {
    if (!card_) return renderer_ != nullptr;        // it gave up during this display period
    const int logical_width = fill_ ? std::max(static_cast<int>(shape() * video::kScreenHeight), 64) : scene.width / scene.scale;
    SDL_FRect picture{};
    if (fit_overlay() && set_presentation(logical_width) && SDL_GetRenderLogicalPresentationRect(renderer_.get(), &picture) &&
        card_->show(scene, look_, {picture.x, picture.y, picture.w, picture.h, soft()}, draw_overlay(message, logical_width))) return true;
    // The graphics driver was exchanged or gave up. The usual renderer goes on with the next picture.
    card_error_ = SDL_GetError();
    (void)use_card(false);
    return renderer_ != nullptr;
}

bool SdlPlatform::open_audio(float volume) {
    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, "512");
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
    const SDL_AudioSpec spec{SDL_AUDIO_S16, 2, static_cast<int>(hal::kAudioRateHz + 0.5)};
    audio_.reset(SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr));
    if (!audio_) return false;
    set_volume(volume);
    return SDL_ResumeAudioStreamDevice(audio_.get());
}

void SdlPlatform::set_volume(float volume) {
    if (audio_) SDL_SetAudioStreamGain(audio_.get(), volume);
}

void SdlPlatform::play(std::span<const hal::AudioSample> samples) {
    static_assert(sizeof(hal::AudioSample) == 4U);
    if (!audio_ || samples.empty()) return;
    auto* const stream = audio_.get();
    int queued = SDL_GetAudioStreamQueued(stream) / static_cast<int>(sizeof(hal::AudioSample));
    if (queued > static_cast<int>(2.0F * kAudioWaiting)) {      // the device stood still for a while
        SDL_ClearAudioStream(stream);
        queued = 0;
    }
    if (queued == 0) {      // the first period, or the picture stood still
        static constexpr std::array<hal::AudioSample, kAudioLead> silence{};
        SDL_PutAudioStreamData(stream, silence.data(), static_cast<int>(sizeof silence));
        queued = static_cast<int>(kAudioLead);
        waiting_ = kAudioWaiting;
    }
    SDL_PutAudioStreamData(stream, samples.data(), static_cast<int>(samples.size_bytes()));
    waiting_ += (static_cast<float>(queued) + static_cast<float>(samples.size()) - waiting_) / 32.0F;
    const float deviation = std::clamp((waiting_ - kAudioWaiting) / kAudioWaiting, -1.0F, 1.0F);
    SDL_SetAudioStreamFrequencyRatio(stream, speed_ * (1.0F + deviation * kAudioCorrection));
}

// Only a watch hears of it, on whatever thread that is: SDL does not put it into the queue.
bool SDLCALL SdlPlatform::watch(void* platform, SDL_Event* event) {
    if (event->type == SDL_EVENT_DID_ENTER_FOREGROUND) static_cast<SdlPlatform*>(platform)->returned_ = true;
    return true;
}

SdlPlatform::~SdlPlatform() {
    if (initialized_) SDL_RemoveEventWatch(watch, this);
    audio_.reset();
    for (auto& gamepad : gamepads_) gamepad.reset();
    texture_.reset();
    renderer_.reset();
    overlay_.reset();
    card_.reset();
    window_.reset();
    if (initialized_) SDL_Quit();
}

WindowEvents SdlPlatform::poll_events() {
    WindowEvents result{};
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT:
            result.quit = true;
            break;
        case SDL_EVENT_TEXT_INPUT:
            if (entering_text_) result.text += event.text.text;
            break;
        case SDL_EVENT_KEY_DOWN:
            if (entering_text_) {
                if (event.key.scancode == SDL_SCANCODE_BACKSPACE) result.erase = true;
                if (event.key.key == SDLK_V && (event.key.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) != 0U) {
                    if (char* const pasted = SDL_GetClipboardText()) {
                        result.text += pasted;
                        SDL_free(pasted);
                    }
                }
            }
            if (event.key.repeat) break;
            take_key(result, event.key.scancode);
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            controls_shown_ = false;        // until a finger is on the screen again
            take_button(result, event.gbutton.button);
            break;
        case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
            if (event.gaxis.axis != SDL_GAMEPAD_AXIS_LEFT_TRIGGER && event.gaxis.axis != SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) break;
            const bool right = event.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
            const bool down = event.gaxis.value >= kStickThreshold;
            auto& held = triggers_[right ? 1U : 0U];
            if (down && !held) take_button(result, right ? PlayerOptions::kRightTrigger : PlayerOptions::kLeftTrigger);
            held = down;
            break;
        }
        case SDL_EVENT_FINGER_DOWN:
        case SDL_EVENT_FINGER_MOTION:
        case SDL_EVENT_FINGER_UP:
        case SDL_EVENT_FINGER_CANCELED: {
            if (!touch_) break;
            const auto size = window_size();
            const runtime::TouchPoint at{event.tfinger.x * size.x, event.tfinger.y * size.y};
            const auto finger = static_cast<std::uint64_t>(event.tfinger.fingerID);
            controls_shown_ = true;
            if (event.type == SDL_EVENT_FINGER_DOWN) controls_.down(finger, at);
            else if (event.type == SDL_EVENT_FINGER_MOTION) controls_.move(finger, at);
            else if (event.type == SDL_EVENT_FINGER_UP) controls_.up(finger, at);
            else controls_.release();
            break;
        }
        case SDL_EVENT_DISPLAY_CURRENT_MODE_CHANGED:
        case SDL_EVENT_WINDOW_DISPLAY_CHANGED:
            result.other_rate = true;
            break;
        case SDL_EVENT_RENDER_DEVICE_RESET:
            texture_.reset();               // made anew for the next picture
            break;
        case SDL_EVENT_RENDER_DEVICE_LOST:  // the graphics driver was exchanged or gave up
            if (!card_) (void)make_renderer();          // if that does not work, neither will the next picture
            break;
        case SDL_EVENT_GAMEPAD_ADDED: {
            // SDL can announce one twice: connected, and its buttons found out. It stays one player.
            if (SDL_GetGamepadFromID(event.gdevice.which) != nullptr) break;
            const auto free = std::find(gamepads_.begin(), gamepads_.end(), nullptr);
            if (free != gamepads_.end()) free->reset(SDL_OpenGamepad(event.gdevice.which));
            break;
        }
        case SDL_EVENT_GAMEPAD_REMOVED:
            for (auto& gamepad : gamepads_)
                if (gamepad && SDL_GetGamepadID(gamepad.get()) == event.gdevice.which) gamepad.reset();
            break;
        default:
            break;
        }
    }
    {
        const std::scoped_lock guard(answer_->lock);
        result.file = std::exchange(answer_->file, std::nullopt);
    }
    if (returned_.exchange(false)) {
        result.returned = true;
        controls_.release();
    }
    if (touch_) {
        const auto size = window_size();
        SDL_Rect safe{};
        if (!SDL_GetWindowSafeArea(window_.get(), &safe) || safe.w <= 0 || safe.h <= 0) safe = {0, 0, static_cast<int>(size.x), static_cast<int>(size.y)};
        constexpr float inch = 160.0F;      // of a screen with the scale 1
        controls_.set_screen({static_cast<float>(safe.x), static_cast<float>(safe.y), static_cast<float>(safe.w), static_cast<float>(safe.h)},
                             inch * SDL_GetDisplayContentScale(SDL_GetDisplayForWindow(window_.get())));
        if (controls_.take_button()) result.menu = true;
        if (const auto tap = controls_.take_tap()) result.tap = in_menu(*tap);
        swipe_ += controls_.take_swipe();
    }
    return result;
}

void SdlPlatform::take_key(WindowEvents& events, SDL_Scancode key) const {
    if (key == SDL_SCANCODE_AC_BACK) events.menu = true;
    if (key == SDL_SCANCODE_ESCAPE) events.escape = true;
    if (key == SDL_SCANCODE_AC_BACK || key == SDL_SCANCODE_ESCAPE) return;
    if (catching_) {
        events.key = key;
        return;
    }
    if (key == SDL_SCANCODE_RETURN || key == SDL_SCANCODE_KP_ENTER) events.enter = true;
    if (entering_text_) return;         // letters are letters
    for (const auto& binding : kEventKeys)
        if (keys_.code(binding.action) == key) events.*binding.event = true;
}

void SdlPlatform::take_button(WindowEvents& events, int button) const {
    if (button == SDL_GAMEPAD_BUTTON_GUIDE) events.menu = true;
    // The directions stay what they are.
    else if (catching_) events.button = button < SDL_GAMEPAD_BUTTON_DPAD_UP || button > SDL_GAMEPAD_BUTTON_DPAD_RIGHT ? button : events.button;
    else if (button == keys_.code(Action::pad_menu)) events.menu = true;
}

std::string SdlPlatform::code_name(bool button, int code) const {
    std::string name;
    if (button) {
        constexpr std::array<const char*, SDL_GAMEPAD_BUTTON_COUNT> kNames{"A", "B", "X", "Y", "BACK", "GUIDE", "START", "LEFT STICK", "RIGHT STICK", "LEFT TOP", "RIGHT TOP"};
        constexpr std::array<const char*, 9> kLabels{"", "A", "B", "X", "Y", "CROSS", "CIRCLE", "SQUARE", "TRIANGLE"};
        if (code == PlayerOptions::kLeftTrigger) return "LEFT TRIGGER";
        if (code == PlayerOptions::kRightTrigger) return "RIGHT TRIGG.";
        const auto label = gamepads_[0] ? static_cast<std::size_t>(SDL_GetGamepadButtonLabel(gamepads_[0].get(), static_cast<SDL_GamepadButton>(code))) : 0U;
        if (label != 0U && label < kLabels.size()) return kLabels[label];
        if (code >= 0 && code < SDL_GAMEPAD_BUTTON_COUNT && kNames[static_cast<std::size_t>(code)] != nullptr) return kNames[static_cast<std::size_t>(code)];
        return "BUTTON " + std::to_string(code);
    }
    // As it is printed on this keyboard, if the cartridge has these letters.
    const auto key = static_cast<SDL_Scancode>(code);
    const auto drawable = [](std::string_view text) { return !text.empty() && std::ranges::all_of(text, [](char letter) { return (letter >= ' ' && letter <= 'Z' && letter != '@') || (letter >= 'a' && letter <= 'z'); }); };
    if (key == SDL_SCANCODE_RETURN) return "ENTER";
    name = SDL_GetKeyName(SDL_GetKeyFromScancode(key, SDL_KMOD_NONE, false));
    if (!drawable(name)) name = SDL_GetScancodeName(key);
    if (name.starts_with("Keypad ")) name = "NUM " + name.substr(7U);
    return drawable(name) ? name : "KEY " + std::to_string(code);
}

void SdlPlatform::set_window_scale(int scale) {
    int width = 0, height = 0;
    if (!SDL_GetWindowSize(window_.get(), &width, &height) || height <= 0) return;
    const int high = video::kScreenHeight * scale;
    SDL_SetWindowSize(window_.get(), static_cast<int>(std::lround(static_cast<double>(width) * high / height)), high);
}

void SDLCALL SdlPlatform::answered(void* answer, const char* const* files, int) {
    const std::unique_ptr<std::shared_ptr<Answer>> to(static_cast<std::shared_ptr<Answer>*>(answer));
    if (files == nullptr || *files == nullptr) return;
    const std::scoped_lock guard((*to)->lock);
    (*to)->file = *files;
}

void SdlPlatform::ask_for_file(bool folder) {
    auto* const answer = new std::shared_ptr<Answer>(answer_);
    if (folder) SDL_ShowOpenFolderDialog(answered, answer, window_.get(), nullptr, false);
    else SDL_ShowOpenFileDialog(answered, answer, window_.get(), nullptr, 0, nullptr, false);
}

void SdlPlatform::show_menu_controls(bool menu_open) {
    if (menu_open != menu_open_) swipe_ = 0;
    menu_open_ = menu_open;
    controls_.set_menu(menu_open);
}

runtime::TouchPoint SdlPlatform::window_size() const {
    int width = 0, height = 0;
    (void)SDL_GetWindowSizeInPixels(window_.get(), &width, &height);
    return {static_cast<float>(width), static_cast<float>(height)};
}

WindowEvents::Tap SdlPlatform::in_menu(runtime::TouchPoint at) const {
    const auto size = window_size();
    const auto wide = static_cast<float>(std::max(logical_width_, 1)), high = static_cast<float>(video::kScreenHeight);
    const float scale = std::max(0.01F, std::min(size.x / wide, size.y / high));
    return {static_cast<int>(std::floor((at.x - size.x / 2.0F) / scale)) + video::kScreenWidth / 2, static_cast<int>(std::floor((at.y - size.y / 2.0F) / scale)) + video::kScreenHeight / 2};
}

void SdlPlatform::enter_text(bool on) {
    if (on == entering_text_) return;
    entering_text_ = on;
    if (!on) {
        SDL_StopTextInput(window_.get());
        return;
    }
    // An address: no words to be corrected.
    const auto properties = SDL_CreateProperties();
    SDL_SetNumberProperty(properties, SDL_PROP_TEXTINPUT_CAPITALIZATION_NUMBER, SDL_CAPITALIZE_NONE);
    SDL_SetBooleanProperty(properties, SDL_PROP_TEXTINPUT_AUTOCORRECT_BOOLEAN, false);
    SDL_SetBooleanProperty(properties, SDL_PROP_TEXTINPUT_MULTILINE_BOOLEAN, false);
    SDL_StartTextInputWithProperties(window_.get(), properties);
    SDL_DestroyProperties(properties);
}

bool SdlPlatform::pressed(SDL_Gamepad* gamepad, int button) const {
    if (button == PlayerOptions::kLeftTrigger) return SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) >= kStickThreshold;
    if (button == PlayerOptions::kRightTrigger) return SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) >= kStickThreshold;
    return button >= 0 && button < SDL_GAMEPAD_BUTTON_COUNT && SDL_GetGamepadButton(gamepad, static_cast<SDL_GamepadButton>(button));
}

hal::PadState SdlPlatform::read() { return read(false); }

hal::PadState SdlPlatform::read_menu() {
    auto state = read(true);
    state.pads[0] = hal::without_opposites(static_cast<std::uint8_t>(state.pads[0] | state.pads[1] | state.more_pads[0] | state.more_pads[1]));
    if ((state.start_select & (hal::kStart2 | hal::kStart3 | hal::kStart4)) != 0U) state.start_select |= hal::kStart1;
    return state;
}

hal::PadState SdlPlatform::read(bool menu) {
    hal::PadState state{};
    const auto pad_of = [&state](std::size_t player) -> std::uint8_t& { return player < 2U ? state.pads[player] : state.more_pads[player - 2U]; };
    int count = 0;
    const bool* const keys = SDL_GetKeyboardState(&count);
    constexpr std::array kAlways{SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER, SDL_SCANCODE_BACKSPACE};
    for (const auto& binding : kPadKeys) {
        const int key = keys_.code(binding.action);
        if (key < 0 || key >= count || !keys[key] || (menu && std::ranges::find(kAlways, key) != kAlways.end())) continue;
        pad_of(binding.player) |= binding.pad;
        state.start_select |= binding.start_select;
    }
    if (menu) {
        constexpr std::array<std::uint8_t, 4> kDirections{hal::kPadUp, hal::kPadDown, hal::kPadLeft, hal::kPadRight};
        for (std::size_t i = 0U; i < kDirections.size(); ++i)
            if (keys[kAlways[i]]) state.pads[0] |= kDirections[i];
        if (keys[SDL_SCANCODE_RETURN] || keys[SDL_SCANCODE_KP_ENTER]) state.start_select |= hal::kStart1;
        if (keys[SDL_SCANCODE_BACKSPACE]) state.start_select |= hal::kSelect1;
    }
    constexpr std::array<std::uint8_t, 4> kStarts{hal::kStart1, hal::kStart2, hal::kStart3, hal::kStart4};
    const std::size_t first = keys_.number("first-gamepad") == 2 ? 1U : 0U;
    for (std::size_t player = first; player < kStarts.size(); ++player) {
        auto* const gamepad = gamepads_[player - first].get();
        if (gamepad == nullptr) continue;
        auto& pad = pad_of(player);
        for (const auto& binding : kPadButtons)
            if (pressed(gamepad, keys_.code(binding.action))) pad |= binding.pad;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_UP)) pad |= hal::kPadUp;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_DOWN)) pad |= hal::kPadDown;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_LEFT)) pad |= hal::kPadLeft;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT)) pad |= hal::kPadRight;
        const auto x = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY);
        if (x <= -kStickThreshold) pad |= hal::kPadLeft;
        if (x >= kStickThreshold) pad |= hal::kPadRight;
        if (y <= -kStickThreshold) pad |= hal::kPadUp;
        if (y >= kStickThreshold) pad |= hal::kPadDown;
        if (pressed(gamepad, keys_.code(Action::pad_start))) state.start_select |= kStarts[player];
        if (pressed(gamepad, keys_.code(Action::pad_coin))) state.start_select |= hal::kCoin1;
    }
    if (touch_) {
        const auto touched = controls_.read();
        state.pads[0] |= touched.pads[0];
        state.start_select |= touched.start_select;
        // A swipe through a menu is so many presses of up or down.
        if (swipe_pressed_) {
            swipe_pressed_ = false;
        } else if (swipe_ != 0) {
            swipe_pressed_ = true;
            state.pads[0] |= swipe_ > 0 ? hal::kPadDown : hal::kPadUp;
            swipe_ -= swipe_ > 0 ? 1 : -1;
        }
    }
    for (auto& pad : state.pads) pad = hal::without_opposites(pad);
    for (auto& pad : state.more_pads) pad = hal::without_opposites(pad);
    return state;
}

void SdlPlatform::draw_message(std::string_view message, int width) {
    constexpr int cell = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
    const auto columns = static_cast<std::size_t>(width / cell - 2);
    std::array<std::string, 4> lines;
    std::size_t count = 0U;
    while (!message.empty() && count < lines.size()) {
        auto length = std::min(columns, message.size());
        if (length < message.size()) {
            const auto space = message.rfind(' ', length);
            if (space != std::string_view::npos && space != 0U) length = space;
        }
        lines[count++] = message.substr(0U, length);
        message.remove_prefix(length);
        while (message.starts_with(' ')) message.remove_prefix(1U);
    }
    const float top = static_cast<float>(video::kScreenHeight - (static_cast<int>(count) * (cell + 2) + cell));
    const SDL_FRect band{0.0F, top, static_cast<float>(width), static_cast<float>(video::kScreenHeight) - top};
    SDL_SetRenderDrawBlendMode(renderer_.get(), SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer_.get(), 0, 0, 0, 200);
    SDL_RenderFillRect(renderer_.get(), &band);
    SDL_SetRenderDrawColor(renderer_.get(), 255, 255, 255, 255);
    for (std::size_t i = 0; i < count; ++i)
        SDL_RenderDebugText(renderer_.get(), static_cast<float>(cell),
                            top + static_cast<float>(cell / 2 + static_cast<int>(i) * (cell + 2)), lines[i].c_str());
}

void SdlPlatform::draw_shape(const runtime::TouchControls::Shape& shape) {
    constexpr int corners = 16;             // of a quarter
    constexpr int points = 4 * corners;
    const auto channel = [&](unsigned shift) { return static_cast<float>(shape.color >> shift & 0xFFU) / 255.0F; };
    const SDL_FColor edge{channel(16U), channel(8U), channel(0U), shape.pressed ? 0.95F : 0.55F};
    const SDL_FColor inside{edge.r, edge.g, edge.b, shape.pressed ? 0.55F : 0.16F};
    const float round = std::min(shape.half_width, shape.half_height), line = std::max(2.0F, round * 0.07F);
    std::array<SDL_Vertex, static_cast<std::size_t>(points) * 3U + 1U> corner{};       // inside, then the edge's inner and outer side
    std::array<int, static_cast<std::size_t>(points) * 9U> index{};
    corner.back() = {{shape.middle.x, shape.middle.y}, inside, {}};
    for (int i = 0; i < points; ++i) {
        const float angle = (static_cast<float>(i) + 0.5F) * 6.2831853F / static_cast<float>(points), x = std::cos(angle), y = std::sin(angle);
        const auto at = [&](float radius) {
            return SDL_FPoint{shape.middle.x + (x > 0.0F ? 1.0F : -1.0F) * (shape.half_width - round) + x * radius,
                              shape.middle.y + (y > 0.0F ? 1.0F : -1.0F) * (shape.half_height - round) + y * radius};
        };
        corner[static_cast<std::size_t>(i)] = {at(round - line), inside, {}};
        corner[static_cast<std::size_t>(points + i)] = {at(round - line), edge, {}};
        corner[static_cast<std::size_t>(2 * points + i)] = {at(round), edge, {}};
        const int next = (i + 1) % points;
        const std::array<int, 9> three{3 * points, i, next, points + i, 2 * points + i, points + next, points + next, 2 * points + i, 2 * points + next};
        std::copy(three.begin(), three.end(), index.begin() + i * 9);
    }
    SDL_RenderGeometry(renderer_.get(), nullptr, corner.data(), static_cast<int>(corner.size()), index.data(), static_cast<int>(index.size()));
    if (shape.label.empty()) return;
    constexpr float cell = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
    const float letters = static_cast<float>(shape.label.size()) * cell;
    const float scale = std::max(1.0F, std::floor(std::min(shape.half_width * 1.6F / letters, shape.half_height / cell)));
    SDL_SetRenderScale(renderer_.get(), scale, scale);
    SDL_SetRenderDrawColor(renderer_.get(), 255, 255, 255, shape.pressed ? 255 : 190);
    SDL_RenderDebugText(renderer_.get(), std::floor(shape.middle.x - letters * scale / 2.0F) / scale, std::floor(shape.middle.y - cell * scale / 2.0F) / scale, std::string(shape.label).c_str());
    SDL_SetRenderScale(renderer_.get(), 1.0F, 1.0F);
}

void SdlPlatform::draw_controls() {
    // They are drawn in the window's pixels, whatever the picture's units are.
    SDL_SetRenderLogicalPresentation(renderer_.get(), 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
    SDL_SetRenderViewport(renderer_.get(), nullptr);        // SDL 3.2.8 keeps the picture's until this or a new scale
    SDL_SetRenderDrawBlendMode(renderer_.get(), SDL_BLENDMODE_BLEND);
    for (const auto& shape : controls_.shapes()) draw_shape(shape);
    presentation_set_ = false;
}

bool SdlPlatform::present(const hal::FrameBuffer& frame, std::string_view message) {
    if (card_) {        // a picture of text only
        still_.scale = soft() || look_.tube ? 4 : 1;
        still_.width = video::kScreenWidth * still_.scale;
        still_.strips.assign(1U, {0, 0, video::Scene::plain, static_cast<std::uint8_t>(video::kScreenHeight), static_cast<std::uint16_t>(still_.width), {0xFF000000U}});
        still_.front_columns = video::kScreenWidth;
        still_.front.resize(frame.pixels.size());
        std::ranges::transform(frame.pixels, still_.front.begin(), [](std::uint32_t pixel) { return pixel | 0xFF000000U; });
        return present_scene(still_, message);
    }
    const int scale = soft() ? 4 : 1;        // the average is only to be seen at the pixels' edges
    return show(video::kScreenWidth * scale, video::kScreenHeight * scale, message, [&](int y, std::uint32_t* out) {
        const auto* const from = frame.pixels.data() + y / scale * video::kScreenWidth;
        for (int x = 0; x < video::kScreenWidth; ++x) std::fill_n(out + x * scale, scale, from[x]);
    });
}

double SdlPlatform::shape() const {
    int width = 0, height = 0;
    if (!output_size(width, height) || width <= 0 || height <= 0) return 0.0;
    const double shape = static_cast<double>(width) / height;
    return touch_ ? std::min(shape, kWidestShape) : shape;
}

int SdlPlatform::scale(int picture_width) const {
    int width = 0, height = 0;
    if (!output_size(width, height)) return 1;
    return std::max(1, std::min(width / picture_width, height / video::kScreenHeight));
}

double SdlPlatform::refresh_rate() const {
    const auto* const mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window_.get()));
    return mode != nullptr ? static_cast<double>(mode->refresh_rate) : 0.0;
}

bool SdlPlatform::wait_for_screen(bool wait) {
    waits_ = wait;
    return card_ ? card_->wait_for_screen(wait) : SDL_SetRenderVSync(renderer_.get(), wait ? 1 : 0);
}

bool SdlPlatform::present_enlarged(std::span<const std::uint32_t> pixels, int width, int scale, std::string_view message) {
    return show(width, video::kScreenHeight * scale, message, [&](int y, std::uint32_t* out) { std::copy_n(pixels.data() + static_cast<std::ptrdiff_t>(y) * width, width, out); });
}

void SdlPlatform::fit_window(int width) {
    int old_width = 0, height = 0;
    if ((SDL_GetWindowFlags(window_.get()) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED)) != 0U || !SDL_GetWindowSize(window_.get(), &old_width, &height)) return;
    (void)SDL_SetWindowSize(window_.get(), height * width / video::kScreenHeight, height);
}

bool SdlPlatform::prepare(int width, int height) {
    if (texture_ && width <= texture_width_ && height <= texture_height_) return true;
    texture_width_ = std::max(width, texture_width_);
    texture_height_ = std::max(height, texture_height_);
    texture_.reset(SDL_CreateTexture(renderer_.get(), SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, texture_width_ + 1, texture_height_ + 1));
    return texture_ != nullptr;
}

bool SdlPlatform::set_presentation(int logical_width) {
    if (logical_width == logical_width_ && fill_ == filled_ && presentation_set_) return true;
    const auto way = touch_ ? SDL_LOGICAL_PRESENTATION_LETTERBOX : fill_ ? SDL_LOGICAL_PRESENTATION_STRETCH : SDL_LOGICAL_PRESENTATION_INTEGER_SCALE;
    // Without the second call SDL 3.2.8 forgets where the picture begins in the first drawing of a new renderer.
    if (!SDL_SetRenderLogicalPresentation(renderer_.get(), logical_width, video::kScreenHeight, way) || !SDL_SetRenderViewport(renderer_.get(), nullptr)) return false;
    logical_width_ = logical_width;
    filled_ = fill_;
    return presentation_set_ = true;
}

template <typename Line>
bool SdlPlatform::show(int width, int height, std::string_view message, Line&& line) {
    const SDL_Rect used{0, 0, width + 1, height + 1};
    void* pixels = nullptr;
    int pitch = 0;
    if (!prepare(width, height) || !SDL_LockTexture(texture_.get(), &used, &pixels, &pitch)) return false;
    for (int y = 0; y <= height; ++y) {
        auto* const out = reinterpret_cast<std::uint32_t*>(static_cast<std::uint8_t*>(pixels) + static_cast<std::ptrdiff_t>(y) * pitch);
        line(std::min(y, height - 1), out);
        out[width] = out[width - 1];
    }
    SDL_UnlockTexture(texture_.get());
    // The renderer's units are the game's pixels, for the message.
    const int logical_width = fill_ ? std::max(static_cast<int>(shape() * video::kScreenHeight), 64) : width * video::kScreenHeight / height;
    if (!set_presentation(logical_width)) return false;
    const SDL_FRect picture{0.0F, 0.0F, static_cast<float>(width), static_cast<float>(height)};
    SDL_SetRenderDrawColor(renderer_.get(), 0, 0, 0, 255);
    SDL_RenderClear(renderer_.get());
    if (!SDL_SetTextureScaleMode(texture_.get(), soft() ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST) || !SDL_RenderTexture(renderer_.get(), texture_.get(), &picture, nullptr)) return false;
    if (!message.empty()) draw_message(message, logical_width);
    if (controls_shown_) draw_controls();
    return SDL_RenderPresent(renderer_.get());
}

std::uint64_t SdlPlatform::now_ns() { return SDL_GetTicksNS(); }

void SdlPlatform::sleep_until_ns(std::uint64_t deadline) {
    const auto now = SDL_GetTicksNS();
    if (deadline > now) SDL_DelayPrecise(deadline - now);
}

bool save_bmp(std::span<const std::uint32_t> pixels, int width, const std::string& path) {
    // SDL takes a writable pointer but only reads from the surface here.
    SDL_Surface* const surface = SDL_CreateSurfaceFrom(width, static_cast<int>(pixels.size()) / width, SDL_PIXELFORMAT_XRGB8888,
                                                       const_cast<std::uint32_t*>(pixels.data()), width * static_cast<int>(sizeof(std::uint32_t)));
    const bool saved = surface != nullptr && SDL_SaveBMP(surface, path.c_str());
    SDL_DestroySurface(surface);
    return saved;
}

}  // namespace mslug2::platform
