#pragma once

// Two machine players for the mod with players 3 and 4 (include/mslug2/runtime/second_pair.h), beside the one that leads player 1
// through a mission (tools/play_scripts.cpp). They stay with player 1, shoot, jump, get into every empty vehicle and out again,
// and press Start whenever they do not play. They write work RAM only to stand over a vehicle.
//
// Events act out what seldom happens by itself, "<frame>:<what><player>": join3, kill1 (for good), back1 (may continue again).
// "<frame>:timeup" lets the time run out.

#include "mslug2/hal/input.h"
#include "mslug2/runtime/game_session.h"
#include "mslug2/runtime/second_pair.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace mslug2::tools {

class ExtraPlayers {
public:
    using Poke = std::function<void(std::uint32_t, unsigned)>;
    struct Event {
        std::uint64_t frame = 0U;
        std::string what{};
    };

    // Without events both join soon after the game has begun and come back after every death.
    ExtraPlayers(const runtime::GameSession& session, const runtime::SecondPair& pair, unsigned seed, std::vector<Event> events, Poke poke)
        : session_(session), pair_(pair), events_(std::move(events)), poke_(std::move(poke)), random_(seed + 99U) {}

    // Once per logic frame, after the first two have decided.
    void decide(hal::PadState& pads) {
        const auto now = session_.logic_frames();
        for (const auto& [frame, what] : events_) if (frame == now) begin(what);
        if (!events_.empty() && now > 240U && now % 20U < 3U && session_.credits_bcd() < 5U) pads.start_select |= hal::kCoin1;
        if (now >= until_) {
            until_ = now + 5U + random_() % 4U;
            for (auto& held : held_) held = kMoves[roll(8U)] | kActions[roll(8U)];
        }
        unsigned playing = 0U;
        for (unsigned n = 0U; n < 4U; ++n) {
            const auto actor = soldier(n);
            const bool in = actor != 0U && plays(actor);
            playing |= in ? 1U << n : 0U;
            if (dead_[n] && in && now > kPlayBegins) kill(n, actor);
            if (n >= 2U) third_or_fourth(n - 2U, actor, in, pads);
            else if (!events_.empty()) first_or_second(n, pads);
        }
        if (playing != playing_) std::cout << "PLAY " << now << ' ' << playing << '\n';
        playing_ = playing;
        least_free_ = std::min(least_free_, word(0x105AD0U));
    }

    void report() const {
        std::cout << "FOUR played " << played_[0] << ' ' << played_[1] << " joined " << joined_[0] << ' ' << joined_[1] << " died " << died_[0] << ' ' << died_[1]
                  << " rode " << rode_[0] << ' ' << rode_[1] << " free " << least_free_ << '\n';
    }

private:
    static constexpr std::uint64_t kPlayBegins = 600U;
    static constexpr unsigned kUp = hal::kPadUp, kDown = hal::kPadDown, kLeft = hal::kPadLeft, kRight = hal::kPadRight;
    static constexpr unsigned kShoot = hal::kPadA, kJump = hal::kPadB, kGrenade = hal::kPadC;
    static constexpr std::array<unsigned, 8> kMoves{kRight, kRight, kRight, kLeft, 0U, kRight | kUp, kDown, kUp};
    static constexpr std::array<unsigned, 8> kActions{kShoot, kShoot, kShoot, kShoot, kJump, kGrenade, kShoot | kJump, 0U};
    static constexpr std::uint32_t kActors = 0x1010A4U, kActorBytes = 0xA8U, kActorCount = 112U;
    static constexpr std::array<std::uint32_t, 2> kDirectors{0x1011F4U, 0x10129CU}, kSoldiers{0x101494U, 0x10153CU}, kVehicles{0x10E882U, 0x10E8A6U};
    static constexpr std::uint32_t kX = 0x28U, kY = 0x2CU, kScreenX = 0x3CU, kLives = 0x82U;

    unsigned byte(std::uint32_t address) const { return session_.ram().bytes[address & 0xFFFFU]; }
    unsigned word(std::uint32_t address) const { return byte(address) << 8U | byte(address + 1U); }
    int position(std::uint32_t address) const { return static_cast<std::int16_t>(word(address)); }
    std::uint32_t state(std::uint32_t actor) const { return word(actor) << 16U | word(actor + 2U); }
    bool plays(std::uint32_t actor) const { return state(actor) >= 0x90000U && state(actor) < 0xA0000U; }
    unsigned roll(unsigned sides) { return static_cast<unsigned>(random_() >> 8U) % sides; }
    std::uint32_t soldier(unsigned n) const { return n < 2U ? kSoldiers[n] : pair_.player(n - 2U); }
    void poke_word(std::uint32_t address, unsigned value) {
        poke_(address, value >> 8U & 0xFFU);
        poke_(address + 1U, value & 0xFFU);
    }

    void begin(const std::string& what) {
        const auto n = static_cast<unsigned>(what.back() - '1') & 3U;
        if (what == "timeup") poke_(0x1013B4U, 0U);
        if (what.starts_with("kill")) dead_[n] = true;
        if (what.starts_with("back")) dead_[n] = false;
        if (what.starts_with("back") || what.starts_with("join")) start_[n] = 4U;
    }
    // The last life, and nobody continues.
    void kill(unsigned n, std::uint32_t actor) {
        poke_((n < 2U ? kDirectors[n] : pair_.state().places[n - 2U]) + kLives, 0U);
        poke_word(actor + kLives, 0U);
        poke_(actor + 0x14U, byte(actor + 0x14U) & 0xBFU);
        poke_(actor + 0x58U, 6U);
        poke_(actor + 0x9DU, 0xFFU);
    }
    void first_or_second(unsigned n, hal::PadState& pads) {
        const auto start = static_cast<std::uint8_t>(n == 0U ? hal::kStart1 : hal::kStart2);
        if (dead_[n]) {
            pads.pads[n] = 0U;
            pads.start_select = static_cast<std::uint8_t>(pads.start_select & ~start);
        }
        if (start_[n] != 0U) {
            --start_[n];
            pads.start_select = static_cast<std::uint8_t>(pads.start_select | start);
        }
    }

    void third_or_fourth(unsigned n, std::uint32_t actor, bool in, hal::PadState& pads) {
        const auto now = session_.logic_frames();
        const bool here = pair_.variable(0x10FDB6U + n) == 1U;
        joined_[n] += here && !was_here_[n] ? 1U : 0U;
        died_[n] += !in && was_in_[n] ? 1U : 0U;
        played_[n] += in ? 1U : 0U;
        was_here_[n] = here;
        was_in_[n] = in;
        const auto start = static_cast<std::uint8_t>(n == 0U ? hal::kStart3 : hal::kStart4);
        const bool wanted = events_.empty() ? now >= 520U + n * 40U && !here && now % 30U < 3U : start_[n + 2U] != 0U;
        if (!events_.empty() && wanted) --start_[n + 2U];
        pads.start_select = static_cast<std::uint8_t>(wanted ? pads.start_select | start : pads.start_select & ~start);
        auto pad = now % 40U == 20U + n ? kShoot : 0U;      // takes the soldier that is there
        if (in) pad = move(n, actor);
        pads.more_pads[n] = hal::without_opposites(static_cast<std::uint8_t>(pad));
    }

    unsigned move(unsigned n, std::uint32_t actor) {
        const auto now = session_.logic_frames();
        auto pad = held_[n];
        if (const auto at = soldier(0U); plays(at)) {
            const int apart = position(at + kX) - position(actor + kX);
            if (apart > 50) pad = (pad & ~kLeft) | kRight;
            if (apart < -50) pad = (pad & ~kRight) | kLeft;
            away_[n] = std::abs(apart) > 60 ? away_[n] + 1U : 0U;
            if (away_[n] > 120U) {      // behind something: back, and on again with a jump
                const auto phase = away_[n] / 30U % 4U;
                pad = phase == 0U ? kLeft : phase == 3U ? kRight : kRight | (away_[n] % 30U < 20U ? kJump : 0U);
            }
        }
        if (pair_.variable(kVehicles[n]) != 0U || pair_.variable(kVehicles[n] + 1U) != 0U) {
            // Jump and down together leave it.
            ++rode_[n];
            return rode_[n] % 900U > 890U ? kJump | kDown : pad & ~kDown;
        }
        if (now % 1500U > 300U && now % 30U == n * 15U) {
            for (std::uint32_t slot = 8U; slot < kActorCount; ++slot) {
                const auto vehicle = kActors + slot * kActorBytes;
                if (!is_empty_vehicle(state(vehicle)) || position(vehicle + kScreenX) < 20 || position(vehicle + kScreenX) > 300) continue;
                poke_word(actor + kX, word(vehicle + kX));
                poke_word(actor + kY, word(vehicle + kY) + 56U);
                poke_(actor + 0x13U, byte(actor + 0x13U) & 0xBFU);     // no ground under it any more
                break;
            }
        }
        return until_ - now > 2U ? pad : pad & 15U;
    }
    // Where the original looks for somebody who gets in (P1 0x0D3F20).
    static bool is_empty_vehicle(std::uint32_t state) {
        return state == 0x06ADA2U || state == 0x0D20C2U || state == 0x087CA4U || (state >= 0x09DD68U && state < 0x09DE3AU);
    }

    const runtime::GameSession& session_;
    const runtime::SecondPair& pair_;
    std::vector<Event> events_;
    Poke poke_;
    std::minstd_rand random_;
    std::uint64_t until_ = 0U;
    std::array<unsigned, 2> held_{}, away_{}, played_{}, joined_{}, died_{}, rode_{};
    std::array<bool, 2> was_here_{}, was_in_{};
    std::array<unsigned, 4> start_{};
    std::array<bool, 4> dead_{};
    unsigned playing_ = 0U, least_free_ = kActorCount;
};

}  // namespace mslug2::tools
