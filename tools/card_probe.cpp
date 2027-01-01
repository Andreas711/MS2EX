// The new renderer (src/platform/sdl3/card.h) on real play, for tools/check_engine.py. Needs a graphics card, opens no window.
//
//   card_probe <rom directory> <mission 1..6> <periods> <seed> <display> [driver] [folder]
//
// <display>: plain, wide, smooth or both; with "direct-" before it drawn without the original's video chip. A machine player plays; every picture is drawn by MovingPicture::draw and, from its list
// of parts, by the graphics card, at changing sizes and, if it glides, between two pictures. Prints how many are not the same
// pixel for pixel, whether the game and its sound stay the same as without any of it, and the time it takes. With a folder the
// brightest picture is written there as BMP files: as it is, with light and as a picture tube.
#include "../src/platform/sdl3/card.h"
#include "engine_player.h"
#include "mslug2/runtime/file_storage.h"
#include "mslug2/runtime/game_session.h"
#include "mslug2/runtime/smooth_display.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace {

using namespace mslug2;
using Clock = std::chrono::steady_clock;

double since(Clock::time_point start) { return std::chrono::duration<double, std::milli>(Clock::now() - start).count(); }

bool save(const std::vector<std::uint32_t>& pixels, int width, const std::string& path) {
    auto* const surface = SDL_CreateSurfaceFrom(width, static_cast<int>(pixels.size()) / width, SDL_PIXELFORMAT_XRGB8888, const_cast<std::uint32_t*>(pixels.data()), width * 4);
    const bool good = surface != nullptr && SDL_SaveBMP(surface, path.c_str());
    SDL_DestroySurface(surface);
    return good;
}

int run(int argc, char** argv) {
    if (argc < 6 || argc > 8) {
        std::cerr << "usage: card_probe <rom directory> <mission 1..6> <periods> <seed> plain|wide|smooth|both [driver] [folder]\n";
        return 2;
    }
    const int mission = std::atoi(argv[2]), periods = std::atoi(argv[3]);
    std::string_view kind = argv[5];
    const bool direct = kind.starts_with("direct-");
    if (direct) kind.remove_prefix(7U);
    const std::string driver = argc > 6 ? argv[6] : "", folder = argc > 7 ? argv[7] : "";
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, driver == "vulkan" ? "windows,x11,wayland" : "dummy");       // SDL's dummy has no Vulkan
    runtime::FileStorage storage;
    std::string error;
    if (!storage.load(argv[1], error)) {
        std::cerr << error << '\n';
        return 2;
    }
    const auto card = SDL_Init(SDL_INIT_VIDEO) ? platform::Card::open(nullptr, driver.empty() ? nullptr : driver.c_str()) : nullptr;
    if (!card) {
        std::cout << "no graphics card: " << SDL_GetError() << std::endl;
        return 3;
    }
    const auto begin = [&] {
        auto session = std::make_unique<runtime::GameSession>(storage);
        session->set_pacing(runtime::Pacing::original);
        session->set_direct_picture(direct);
        return session->power_on(runtime::PowerOn::mission_menu) ? std::move(session) : nullptr;
    };
    const auto plain = begin(), session = begin();
    if (!plain || !session) return 2;
    const auto frame = std::make_unique<hal::FrameBuffer>(), exact = std::make_unique<hal::FrameBuffer>();
    const auto display = std::make_unique<runtime::SmoothDisplay>(*session, storage, nullptr,
        runtime::SmoothDisplay::Options{kind == "smooth" || kind == "both", kind == "wide" || kind == "both"});
    EnginePlayer player(mission, static_cast<unsigned>(std::strtoul(argv[4], nullptr, 10)));
    video::Scene scene;
    std::vector<std::uint32_t> expected, drawn, best, window;
    std::uint64_t pictures = 0U, wrong = 0U, pixels = 0U, ram = 0U, sound = 0U, other = 0U, strips = 0U, most = 0U;
    double list = 0.0, painted = 0.0, shine = 0.0;
    int count = 0;
    video::Scene brightest;
    for (int period = 0; period < periods; ++period) {
        const auto input = player.next();
        plain->run_period(input, *exact);
        display->run_period(input, *frame);
        ram += plain->ram_for_log().bytes != session->ram_for_log().bytes ? 1U : 0U;
        const auto one = plain->sound(), same = session->sound();
        sound += one.size() != same.size() || std::memcmp(one.data(), same.data(), one.size_bytes()) != 0 ? 1U : 0U;
        if (!display->available()) {
            std::cerr << "stopped in period " << period << '\n';
            return 1;
        }
        display->exact_picture(*frame);
        other += frame->pixels != exact->pixels ? 1U : 0U;
        // The pictures at all sizes in turn; the odd sizes of a window's shape as well.
        constexpr std::array kScales{1, 2, 3, 4, 1, 2, 3, 5, 1, 2, 4, 6, 1, 7, 2, 3, 1, 2, 3, 4, 1, 2, 3, 8};     // large ones take long
        const int scale = kScales[static_cast<std::size_t>(period) % kScales.size()];
        const double phase = display->glides() ? static_cast<double>(period * 7 % 16) / 16.0 : 1.0;
        if (display->wide()) display->set_shape(1.3 + 0.9 * static_cast<double>(period % 31) / 31.0);
        display->prepare(phase, scale);
        auto started = Clock::now();
        display->read_scene(scene);
        list += since(started);
        started = Clock::now();
        const int height = video::kScreenHeight * scale;
        expected.resize(static_cast<std::size_t>(display->view().width * height));
        display->draw(0, height, expected);
        painted += since(started);
        if (!card->read_scene(scene, drawn) || drawn.size() != expected.size()) {
            std::cout << "the graphics card does not answer: " << SDL_GetError() << std::endl;
            return 1;
        }
        ++pictures;
        strips += scene.strips.size();
        most = std::max<std::uint64_t>(most, scene.strips.size());
        std::uint64_t differ = 0U;
        for (std::size_t i = 0U; i < drawn.size(); ++i) differ += drawn[i] != expected[i] ? 1U : 0U;
        wrong += differ != 0U ? 1U : 0U;
        pixels += differ;
        if (folder.empty() || period < 600 || scale != 4) continue;
        double bright = 0.0;
        for (const auto pixel : frame->pixels) bright += (pixel >> 16U & 255U) > 225U && (pixel >> 8U & 255U) > 90U && static_cast<int>(pixel >> 16U & 255U) - static_cast<int>(pixel & 255U) > 90 ? 1.0 : 0.0;
        if (bright > shine && bright < 16'000.0) {
            shine = bright;
            brightest = scene;
        }
    }
    if (!folder.empty() && !brightest.strips.empty()) {
        const int height = video::kScreenHeight * 4;
        const platform::Card::Area area{0.0F, 0.0F, static_cast<float>(brightest.width), static_cast<float>(height), true};
        for (const auto& [name, look] : {std::pair{"plain", platform::Card::Look{}}, std::pair{"light", platform::Card::Look{true, false}}, std::pair{"tube", platform::Card::Look{false, true}}, std::pair{"both", platform::Card::Look{true, true}}}) {
            if (!card->read_window(brightest, look, area, {}, brightest.width, height, window) || !save(window, brightest.width, folder + "/mission" + argv[2] + "_" + std::string(kind) + "_" + name + ".bmp")) return 1;
            ++count;
        }
    }
    std::cout << "driver " << card->driver() << " pictures " << pictures << " wrong " << wrong << " pixels " << pixels << " ram " << ram << " sound " << sound << " exact " << other
              << " strips " << strips / std::max<std::uint64_t>(pictures, 1U) << " most " << most << " list_ms " << list / periods << " drawn_ms " << painted / periods << " saved " << count << std::endl;
    return wrong == 0U && ram == 0U && sound == 0U && other == 0U ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    const int result = run(argc, argv);
    SDL_Quit();
    return result;
}
