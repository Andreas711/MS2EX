#include "sdl_platform.h"

#include <algorithm>

namespace mslug2::platform {

namespace {

struct KeyBinding {
    SDL_Scancode key;
    std::uint8_t bit;
};
constexpr std::array<KeyBinding, 8> kPlayerOneKeys{{
    {SDL_SCANCODE_UP, hal::kPadUp}, {SDL_SCANCODE_DOWN, hal::kPadDown},
    {SDL_SCANCODE_LEFT, hal::kPadLeft}, {SDL_SCANCODE_RIGHT, hal::kPadRight},
    {SDL_SCANCODE_Z, hal::kPadA}, {SDL_SCANCODE_X, hal::kPadB}, {SDL_SCANCODE_C, hal::kPadC}, {SDL_SCANCODE_V, hal::kPadD},
}};

struct ButtonBinding {
    SDL_GamepadButton button;
    std::uint8_t bit;
};
// The face buttons follow Metal Slug's use of A, B and C: west shoots, south jumps, east throws.
constexpr std::array<ButtonBinding, 8> kGamepadButtons{{
    {SDL_GAMEPAD_BUTTON_DPAD_UP, hal::kPadUp}, {SDL_GAMEPAD_BUTTON_DPAD_DOWN, hal::kPadDown},
    {SDL_GAMEPAD_BUTTON_DPAD_LEFT, hal::kPadLeft}, {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, hal::kPadRight},
    {SDL_GAMEPAD_BUTTON_WEST, hal::kPadA}, {SDL_GAMEPAD_BUTTON_SOUTH, hal::kPadB},
    {SDL_GAMEPAD_BUTTON_EAST, hal::kPadC}, {SDL_GAMEPAD_BUTTON_NORTH, hal::kPadD},
}};
constexpr Sint16 kStickThreshold = 16384;

// Samples kept ready for the device, measured right after a period was added: three periods, 51 ms. The next period
// comes 17 ms later and the device takes about 10 ms at a time, so a late frame does not interrupt the sound.
constexpr float kAudioWaiting = 2816.0F;
constexpr std::size_t kAudioLead = 1877;        // of silence before the first period: the other two
// The device's clock is not the one that paces the picture. Playing up to this much faster or slower (8 cents, which
// nobody hears) keeps the number of waiting samples steady.
constexpr float kAudioCorrection = 0.005F;

}  // namespace

bool SdlPlatform::open(const std::string& title, int scale) {
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) return false;
    initialized_ = true;
    window_.reset(SDL_CreateWindow(title.c_str(), video::kScreenWidth * scale, video::kScreenHeight * scale, SDL_WINDOW_RESIZABLE));
    if (!window_) return false;
    renderer_.reset(SDL_CreateRenderer(window_.get(), nullptr));
    return renderer_ && prepare(video::kScreenWidth, video::kScreenHeight);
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

SdlPlatform::~SdlPlatform() {
    audio_.reset();
    for (auto& gamepad : gamepads_) gamepad.reset();
    texture_.reset();
    renderer_.reset();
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
            if (event.key.scancode == SDL_SCANCODE_RETURN || event.key.scancode == SDL_SCANCODE_KP_ENTER) result.enter = true;
            if (event.key.scancode == SDL_SCANCODE_F8) result.online = true;
            if (event.key.scancode == SDL_SCANCODE_ESCAPE) result.escape = true;
            if (event.key.scancode == SDL_SCANCODE_F4) result.mods = true;
            if (event.key.scancode == SDL_SCANCODE_F2) result.missions = true;
            if (event.key.scancode == SDL_SCANCODE_F3) result.slowdown = true;
            if (event.key.scancode == SDL_SCANCODE_F5) result.restart = true;
            if (event.key.scancode == SDL_SCANCODE_F6) result.capture = true;
            if (event.key.scancode == SDL_SCANCODE_F7) result.smooth = true;
            if (event.key.scancode == SDL_SCANCODE_F9) result.wide = true;
            if (event.key.scancode == SDL_SCANCODE_M) result.mute = true;
            if (event.key.scancode == SDL_SCANCODE_F11)
                SDL_SetWindowFullscreen(window_.get(), (SDL_GetWindowFlags(window_.get()) & SDL_WINDOW_FULLSCREEN) == 0U);
            break;
        case SDL_EVENT_GAMEPAD_ADDED: {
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
    return result;
}

void SdlPlatform::enter_text(bool on) {
    if (on == entering_text_) return;
    entering_text_ = on;
    if (on) SDL_StartTextInput(window_.get());
    else SDL_StopTextInput(window_.get());
}

void SdlPlatform::set_title(const std::string& title) { SDL_SetWindowTitle(window_.get(), title.c_str()); }

hal::PadState SdlPlatform::read() {
    hal::PadState state{};
    const bool* const keys = SDL_GetKeyboardState(nullptr);
    for (const auto& binding : kPlayerOneKeys)
        if (keys[binding.key]) state.pads[0] = static_cast<std::uint8_t>(state.pads[0] | binding.bit);
    if (keys[SDL_SCANCODE_RETURN]) state.start_select |= hal::kStart1;
    if (keys[SDL_SCANCODE_BACKSPACE]) state.start_select |= hal::kSelect1;
    if (keys[SDL_SCANCODE_5]) state.start_select |= hal::kCoin1;
    for (std::size_t player = 0; player < gamepads_.size(); ++player) {
        auto* const gamepad = gamepads_[player].get();
        if (gamepad == nullptr) continue;
        auto pad = state.pads[player];
        for (const auto& binding : kGamepadButtons)
            if (SDL_GetGamepadButton(gamepad, binding.button)) pad = static_cast<std::uint8_t>(pad | binding.bit);
        const auto x = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(gamepad, SDL_GAMEPAD_AXIS_LEFTY);
        if (x <= -kStickThreshold) pad |= hal::kPadLeft;
        if (x >= kStickThreshold) pad |= hal::kPadRight;
        if (y <= -kStickThreshold) pad |= hal::kPadUp;
        if (y >= kStickThreshold) pad |= hal::kPadDown;
        state.pads[player] = pad;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_START)) state.start_select |= player == 0U ? hal::kStart1 : hal::kStart2;
        if (SDL_GetGamepadButton(gamepad, SDL_GAMEPAD_BUTTON_BACK)) state.start_select |= hal::kCoin1;
    }
    for (auto& pad : state.pads) pad = hal::without_opposites(pad);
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

bool SdlPlatform::present(const hal::FrameBuffer& frame, std::string_view message) {
    const int scale = fill_ ? 4 : 1;        // the average is only to be seen at the pixels' edges
    return show(video::kScreenWidth * scale, video::kScreenHeight * scale, message, [&](int y, std::uint32_t* out) {
        const auto* const from = frame.pixels.data() + y / scale * video::kScreenWidth;
        for (int x = 0; x < video::kScreenWidth; ++x) std::fill_n(out + x * scale, scale, from[x]);
    });
}

double SdlPlatform::shape() const {
    int width = 0, height = 0;
    return SDL_GetRenderOutputSize(renderer_.get(), &width, &height) && width > 0 && height > 0 ? static_cast<double>(width) / height : 0.0;
}

int SdlPlatform::scale(int picture_width) const {
    int width = 0, height = 0;
    if (!SDL_GetRenderOutputSize(renderer_.get(), &width, &height)) return 1;
    return std::max(1, std::min(width / picture_width, height / video::kScreenHeight));
}

double SdlPlatform::refresh_rate() const {
    const auto* const mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window_.get()));
    return mode != nullptr ? static_cast<double>(mode->refresh_rate) : 0.0;
}

bool SdlPlatform::wait_for_screen(bool wait) { return SDL_SetRenderVSync(renderer_.get(), wait ? 1 : 0); }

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
    if (logical_width != logical_width_ || fill_ != filled_) {
        if (!SDL_SetRenderLogicalPresentation(renderer_.get(), logical_width, video::kScreenHeight, fill_ ? SDL_LOGICAL_PRESENTATION_STRETCH : SDL_LOGICAL_PRESENTATION_INTEGER_SCALE)) return false;
        logical_width_ = logical_width;
        filled_ = fill_;
    }
    const SDL_FRect picture{0.0F, 0.0F, static_cast<float>(width), static_cast<float>(height)};
    SDL_SetRenderDrawColor(renderer_.get(), 0, 0, 0, 255);
    SDL_RenderClear(renderer_.get());
    if (!SDL_SetTextureScaleMode(texture_.get(), fill_ ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST) || !SDL_RenderTexture(renderer_.get(), texture_.get(), &picture, nullptr)) return false;
    if (!message.empty()) draw_message(message, logical_width);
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
