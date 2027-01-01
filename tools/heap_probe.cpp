// Counts what a game in play asks of the heap. The frame path must not ask for anything (docs/runtime-plan.md).
//
//   heap_probe <rom directory> [mission 1..6 | 0: all] [periods] [seed] [game | smooth | wide | direct | direct-wide]
//
// Plays each mission at random, goes back to its beginning and plays the same again. By then every list has had its size once: the
// second time nothing may be asked for. The first time's numbers are printed as well, and what the store of the lists
// (recomp/frame_list.h) keeps. Opens no window and no sound device. Exit code 1 if the second time asks for anything.
// "smooth" and "wide" play with that display (runtime/smooth_display.h) and count its two pictures of each period as well: prepared,
// drawn, and as the scene that the graphics card gets. "direct" and "direct-wide" draw without the original's video chip.
#include "engine_player.h"
#include "mslug2/recomp/frame_list.h"
#include "mslug2/runtime/file_storage.h"
#include "mslug2/runtime/game_session.h"
#include "mslug2/runtime/smooth_display.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct Asked {
    std::uint64_t times = 0U, bytes = 0U;
};
Asked asked;
std::array<std::size_t, 24> sizes{};        // of the first requests since `asked` was 0 or `listed` was set
std::uint64_t listed = 0U;

void* take(std::size_t bytes) {
    if (const auto at = asked.times - listed; at < sizes.size()) sizes[static_cast<std::size_t>(at)] = bytes;
    ++asked.times;
    asked.bytes += bytes;
    if (void* const block = std::malloc(std::max<std::size_t>(bytes, 1U)); block != nullptr) return block;
    throw std::bad_alloc();
}

}  // namespace

void* operator new(std::size_t bytes) { return take(bytes); }
void* operator new[](std::size_t bytes) { return take(bytes); }
void operator delete(void* block) noexcept { std::free(block); }
void operator delete[](void* block) noexcept { std::free(block); }
void operator delete(void* block, std::size_t) noexcept { std::free(block); }
void operator delete[](void* block, std::size_t) noexcept { std::free(block); }

namespace {

using namespace mslug2;

// False if the second time asked for anything, or the game stopped.
bool play(runtime::FileStorage& storage, int mission, int periods, unsigned seed, std::string_view kind) {
    const auto session = std::make_unique<runtime::GameSession>(storage);
    const auto frame = std::make_unique<hal::FrameBuffer>();
    const auto beginning = std::make_unique<runtime::SessionSnapshot>();
    session->set_pacing(runtime::Pacing::original);
    if (!session->power_on(runtime::PowerOn::mission_menu)) return false;
    session->set_direct_picture(kind.starts_with("direct"));
    constexpr int kScale = 2;
    std::unique_ptr<runtime::SmoothDisplay> display;
    std::vector<std::uint32_t> pixels;
    const auto scene = std::make_unique<video::Scene>();
    if (kind != "game" && kind != "direct") {
        display = std::make_unique<runtime::SmoothDisplay>(*session, storage, nullptr, runtime::SmoothDisplay::Options{true, kind.ends_with("wide")});
        pixels.resize(static_cast<std::size_t>(runtime::SmoothDisplay::kWidest * kScale) * static_cast<std::size_t>(video::kScreenHeight * kScale));
        display->run_period({}, *frame);        // from here on the session keeps its log of the sprites, which belongs to the snapshot
    }
    session->save(*beginning);
    Asked first, second;
    int busy = 0, frame_with = -1;
    std::size_t in_that = 0U;
    for (auto* const pass : {&first, &second}) {
        session->restore(*beginning);
        if (display) display->cut();
        EnginePlayer player(mission, seed);
        for (int period = 0; period < periods; ++period) {
            const auto input = player.next();
            const auto before = asked;
            if (frame_with < 0) listed = before.times;
            if (display) {
                display->run_period(input, *frame);
                for (const double phase : {0.25, 0.75}) {
                    display->prepare(phase, kScale);
                    display->read_scene(*scene);
                    const auto width = static_cast<std::size_t>(display->view().width);
                    display->draw(0, video::kScreenHeight * kScale, std::span(pixels).first(width * static_cast<std::size_t>(video::kScreenHeight * kScale)));
                }
            } else {
                session->run_period(input, *frame);
            }
            pass->times += asked.times - before.times;
            pass->bytes += asked.bytes - before.bytes;
            if (asked.times == before.times) continue;
            if (pass == &first) ++busy;
            else if (frame_with < 0) frame_with = period, in_that = std::min<std::size_t>(static_cast<std::size_t>(asked.times - before.times), sizes.size());
        }
    }
    const bool good = second.times == 0U && !session->stopped();
    std::cout << (good ? "ok   " : "FAIL ") << kind << ", mission " << mission << ": first time " << first.times << " requests in " << busy << " of " << periods << " periods, " << first.bytes
              << " bytes; again " << second.times;
    if (frame_with >= 0) {
        std::cout << " (" << second.bytes << " bytes; first in period " << frame_with << ':';
        for (std::size_t i = 0U; i < in_that; ++i) std::cout << ' ' << sizes[i];
        std::cout << ')';
    }
    std::cout << "; the lists keep " << recomp::FrameStore::held() << " bytes" << (session->stopped() ? "; the game stopped" : "") << std::endl;
    return good;
}

int run(int argc, char** argv) {
    const std::string_view kind = argc > 5 ? argv[5] : "game";
    constexpr std::array<std::string_view, 5> kKinds{"game", "smooth", "wide", "direct", "direct-wide"};
    if (argc < 2 || argc > 6 || std::ranges::find(kKinds, kind) == kKinds.end()) {
        std::cerr << "usage: heap_probe <rom directory> [mission 1..6 | 0: all] [periods] [seed] [game | smooth | wide | direct | direct-wide]\n";
        return 2;
    }
    const int mission = argc > 2 ? std::atoi(argv[2]) : 0, periods = argc > 3 ? std::atoi(argv[3]) : 3'000;
    const auto seed = static_cast<unsigned>(argc > 4 ? std::strtoul(argv[4], nullptr, 10) : 5U);
    runtime::FileStorage storage;
    if (std::string error; !storage.load(argv[1], error)) {
        std::cerr << error << '\n';
        return 2;
    }
    bool good = true;
    for (int one = 1; one <= 6; ++one)
        if (mission == 0 || mission == one) good &= play(storage, one, periods, seed, kind);
    std::cout << (good ? "PASS" : "FAIL") << '\n';
    return good ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) { return run(argc, argv); }
