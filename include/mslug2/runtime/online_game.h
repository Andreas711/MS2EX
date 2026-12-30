#pragma once

// A game for two over a network: how the two machines find together, what they tell each other in every period, and how they
// keep the same pace. Rollback (runtime/rollback.h) turns that into one game. No server and no account: the machines talk to
// each other directly.

#include "mslug2/hal/network.h"
#include "mslug2/runtime/rollback.h"

#include <array>
#include <cstdint>
#include <span>
#include <string_view>

namespace mslug2::runtime {

// How the game is played. The host decides.
struct OnlineTerms {
    std::uint8_t start = 0U;            // PowerOn
    bool slowdown = true;
    std::array<std::uint8_t, 18> settings{};    // OperatorSettings::write
    friend bool operator==(const OnlineTerms&, const OnlineTerms&) = default;
};

class OnlineGame {
public:
    enum class State : std::uint8_t {
        idle,
        waiting,        // the host, for somebody who joins
        joining,
        playing,
        left,           // the other player has gone; the game goes on alone
        refused,        // refusal() says why
    };
    enum class Refusal : std::uint8_t { none, other_version, other_game, no_answer };

    // `fingerprint`: of everything that decides how the game goes. Both must have the same.
    OnlineGame(hal::Datagrams& link, RollbackMachine& machine, std::uint64_t fingerprint) : link_(link), rollback_(machine), fingerprint_(fingerprint) {}

    // `secret`: a random number that no other game has. `delay`: periods until a press counts; 0: what fits the connection.
    void host(const OnlineTerms& terms, std::uint64_t secret, unsigned delay = 0U);
    void join(std::uint64_t secret);
    // Takes what has arrived and answers. To be called once per period while waiting, joining or playing. True when the
    // game begins: the machine has to be set up by terms() before the next run_period.
    bool exchange(std::uint64_t now_ns);
    // One display period, with the controls of this machine's player. False if the game has to wait for the other machine.
    bool run_period(std::uint64_t now_ns, const hal::PadState& local);
    // How much later than usual the next period should begin, so that the other machine can keep up. The faster one goes at the
    // pace of the slower one: running ahead of it would mean guessing its player's controls, and correcting that, all the time.
    [[nodiscard]] std::uint64_t slow_down_ns() const;
    void leave();

    [[nodiscard]] State state() const { return state_; }
    [[nodiscard]] Refusal refusal() const { return refusal_; }
    [[nodiscard]] const OnlineTerms& terms() const { return terms_; }
    [[nodiscard]] unsigned player() const { return player_; }           // 0: the host
    [[nodiscard]] unsigned delay() const { return delay_; }
    [[nodiscard]] double ping_ms() const { return ping_ns_ / 1e6; }     // there and back
    [[nodiscard]] bool drifted() const { return drifted_; }             // the two games are not the same any more
    // How long nothing has been heard of the other machine.
    [[nodiscard]] double silence_s(std::uint64_t now_ns) const { return state_ == State::playing && now_ns > heard_ns_ ? static_cast<double>(now_ns - heard_ns_) / 1e9 : 0.0; }
    [[nodiscard]] Rollback& rollback() { return rollback_; }
    [[nodiscard]] const Rollback& rollback() const { return rollback_; }

private:
    void take(std::span<const std::uint8_t> packet, std::uint64_t now_ns, bool& begins);
    void begin(unsigned player, unsigned delay, std::uint64_t now_ns);
    void send_input(std::uint64_t now_ns);
    [[nodiscard]] double lead() const;      // periods that this machine is ahead of the other one

    hal::Datagrams& link_;
    Rollback rollback_;
    std::uint64_t fingerprint_, session_ = 0U, nonce_ = 0U;
    State state_ = State::idle;
    Refusal refusal_ = Refusal::none;
    OnlineTerms terms_{};
    unsigned player_ = 0U, delay_ = 0U, wanted_delay_ = 0U;
    bool welcomed_ = false, drifted_ = false;
    std::uint64_t began_ns_ = 0U, sent_ns_ = 0U, heard_ns_ = 0U;
    std::uint32_t acknowledged_ = 0U;       // the other machine knows this player's controls up to here
    std::uint64_t their_time_ = 0U, their_time_came_ns_ = 0U;      // to be sent back, for the ping
    double ping_ns_ = 0.0, ahead_ = 0.0;    // periods that this machine is ahead of what it hears; smoothed
    double their_ahead_ = 0.0;
    double learned_ = 0.0;                  // how much slower the other machine is, as a share
};

}  // namespace mslug2::runtime
