#pragma once

// Two machines and a bad network between them, in one program and without waiting: time is counted, not measured.

#include "mslug2/runtime/online_game.h"
#include "mslug2/video/lspc.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <functional>
#include <optional>
#include <random>
#include <vector>

namespace mslug2::tools {

struct Conditions {
    double delay_ms = 0.0, jitter_ms = 0.0;     // one way
    double loss = 0.0, twice = 0.0;             // shares of the packets
    double drift = 0.0;                         // how much faster the second machine's clock runs
    double hiccup = 0.0;                        // share of the periods in which a machine stands still for 30 ms
    double damage = 0.0;                        // share of the packets whose contents, but for the header, are changed
};

class SimulatedNetwork {
public:
    SimulatedNetwork(const Conditions& conditions, unsigned seed) : conditions_(conditions), random_(seed) {}

    class End final : public hal::Datagrams {
    public:
        End(SimulatedNetwork& network, std::size_t number) : network_(network), number_(number) {}
        void send(std::span<const std::uint8_t> packet) override { network_.send(number_ ^ 1U, packet); }
        std::size_t receive(std::span<std::uint8_t, kLargest> packet) override { return network_.receive(number_, packet); }
        void accept() override { accepted = true; }
        bool accepted = false;

    private:
        SimulatedNetwork& network_;
        std::size_t number_;
    };
    End& end(std::size_t number) { return ends_[number]; }

    double now_ms = 0.0;
    bool cut = false;               // nothing arrives any more
    std::optional<std::uint8_t> joiner_version;     // makes the second machine one of another version: the fifth byte of its packets
    std::uint64_t sent = 0U, bytes = 0U;

private:
    struct Packet { double arrives; std::vector<std::uint8_t> data; };
    double chance() { return static_cast<double>(random_()) / 4294967296.0; }
    void send(std::size_t to, std::span<const std::uint8_t> packet) {
        ++sent;
        bytes += packet.size();
        if (cut) return;
        for (int copies = chance() < conditions_.twice ? 2 : 1; copies != 0; --copies)
            if (chance() >= conditions_.loss) {
                on_the_way_[to].push_back({now_ms + conditions_.delay_ms + chance() * conditions_.jitter_ms, {packet.begin(), packet.end()}});
                if (to == 0U && joiner_version) on_the_way_[to].back().data[4] = *joiner_version;
                if (conditions_.damage == 0.0 || chance() >= conditions_.damage) continue;
                auto& data = on_the_way_[to].back().data;
                constexpr std::size_t kHeader = 14U;
                for (int i = 0; i < 4 && data.size() > kHeader; ++i) data[kHeader + random_() % (data.size() - kHeader)] = static_cast<std::uint8_t>(random_());
                if (chance() < 0.2) data.resize(random_() % (data.size() + 1U));
            }
    }
    std::size_t receive(std::size_t at, std::span<std::uint8_t, hal::Datagrams::kLargest> out) {
        auto& packets = on_the_way_[at];
        const auto first = std::min_element(packets.begin(), packets.end(), [](const Packet& a, const Packet& b) { return a.arrives < b.arrives; });
        if (first == packets.end() || first->arrives > now_ms) return 0U;
        const auto size = first->data.size();
        std::copy(first->data.begin(), first->data.end(), out.begin());
        packets.erase(first);
        return size;
    }

    Conditions conditions_;
    std::mt19937 random_;
    std::array<std::vector<Packet>, 2> on_the_way_{};
    std::array<End, 2> ends_{End{*this, 0U}, End{*this, 1U}};
    friend class End;
    friend class Match;
};

// Two online games over such a network, each with its own clock and its own periods.
class Match {
public:
    using Local = std::function<hal::PadState(unsigned player, std::uint32_t period)>;     // what a player presses for a period
    Match(const Conditions& conditions, unsigned seed, runtime::RollbackMachine& first, runtime::RollbackMachine& second, std::uint64_t fingerprint,
          std::uint64_t other_fingerprint, Local local)
        : network(conditions, seed), games{runtime::OnlineGame{network.end(0U), first, fingerprint}, runtime::OnlineGame{network.end(1U), second, other_fingerprint}},
          conditions_(conditions), local_(std::move(local)) {}

    std::function<void(unsigned player)> begins{};

    // Lets one of the machines do what it does once per period: the one whose turn it is.
    void step() {
        const std::size_t i = next_[0] <= next_[1] ? 0U : 1U;
        network.now_ms = next_[i];
        auto& game = games[i];
        const auto now = clock(i);
        if (game.exchange(now) && begins) begins(static_cast<unsigned>(i));
        if (game.state() == runtime::OnlineGame::State::playing || game.state() == runtime::OnlineGame::State::left) {
            const auto period = game.rollback().now();
            if (!game.run_period(now, local_(game.player(), period + game.delay()))) ++waited[i];
        }
        double length = 1000.0 / video::kFrameRateHz + static_cast<double>(game.slow_down_ns()) / 1e6;
        if (i == 1U) length /= 1.0 + conditions_.drift;
        next_[i] += length;
        // A machine that was held up catches up with its own clock, as the pacer does.
        if (network.chance() < conditions_.hiccup) { held_[i] = 30.0; next_[i] += 30.0; }
        else if (held_[i] > 0.0) { const double back = std::min(held_[i], length * 0.9); held_[i] -= back; next_[i] -= back; }
    }

    SimulatedNetwork network;
    std::array<runtime::OnlineGame, 2> games;
    std::array<std::uint64_t, 2> waited{};      // periods in which nothing could run

private:
    // The two clocks have nothing to do with each other.
    [[nodiscard]] std::uint64_t clock(std::size_t i) const {
        return i == 0U ? 5000000000U + static_cast<std::uint64_t>(network.now_ms * 1e6)
                       : 77000000000U + static_cast<std::uint64_t>(network.now_ms * 1e6 * (1.0 + conditions_.drift));
    }
    Conditions conditions_;
    Local local_;
    std::array<double, 2> next_{3.0, 11.0}, held_{};
};

}  // namespace mslug2::tools
