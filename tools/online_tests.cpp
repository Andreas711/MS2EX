// Unit tests of the online game that need no ROM: a small made-up game in which every press counts for ever, played by two
// machines over a bad network. tools/check_online_game.py does the same with the real game.

#include "mslug2/runtime/online_game.h"
#include "mslug2/runtime/online_menu.h"
#include "mslug2/runtime/operator_settings.h"
#include "simulated_network.h"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <map>
#include <random>
#include <utility>
#include <vector>

namespace {

using namespace mslug2;
using runtime::OnlineGame;

int failures = 0;
void check(bool condition, const char* what, int line) {
    if (condition) return;
    ++failures;
    std::cerr << "online_tests.cpp:" << line << ": " << what << '\n';
}
#define CHECK(condition) check((condition), #condition, __LINE__)

std::uint64_t mix(std::uint64_t value, const hal::PadState& input) {
    value ^= input.pads[0] | static_cast<std::uint64_t>(input.pads[1]) << 8U | static_cast<std::uint64_t>(input.start_select) << 16U;
    value *= 0x9E3779B97F4A7C15U;
    return value ^ value >> 29U;
}

class TinyGame final : public runtime::RollbackMachine {
public:
    void save(std::size_t slot) override { slots_[slot] = state; }
    void load(std::size_t slot) override { state = slots_[slot]; }
    void run(const hal::PadState& input, bool shown) override {
        state = {mix(state.value, input) + (broken_at != 0U && state.period == broken_at ? 1U : 0U), state.period + 1U};
        ++(shown ? seen : unseen);
    }
    std::uint32_t checksum(std::size_t slot) const override { return static_cast<std::uint32_t>(slots_[slot].value ^ slots_[slot].value >> 32U); }

    struct State { std::uint64_t value = 1U, period = 0U; } state{};
    std::uint64_t seen = 0U, unseen = 0U, broken_at = 0U;

private:
    std::array<State, runtime::Rollback::kSlots> slots_{};
};

// What both press, with everything held for a while as people do.
std::vector<hal::PadState> presses(unsigned seed, std::size_t periods) {
    std::mt19937 random(seed);
    std::vector<hal::PadState> out(periods);
    hal::PadState now{};
    for (std::size_t i = 12U; i < periods; ++i) {
        if (random() % 9U == 0U) now.pads[0] = hal::without_opposites(static_cast<std::uint8_t>(random()));
        if (random() % 7U == 0U) now.pads[1] = hal::without_opposites(static_cast<std::uint8_t>(random()));
        if (random() % 40U == 0U) now.start_select = static_cast<std::uint8_t>(random() & 0x0FU);
        out[i] = now;
    }
    return out;
}

// Each machine's player may use whatever is on it: the online game sorts out whose it is.
hal::PadState share(const hal::PadState& both, unsigned player) {
    hal::PadState out;
    out.pads[0] = both.pads[player];
    const auto own = static_cast<std::uint8_t>(player == 0U ? hal::kStart1 | hal::kSelect1 : hal::kStart2 | hal::kSelect2);
    const auto pressed = static_cast<std::uint8_t>(both.start_select & own);
    out.start_select = player == 0U ? pressed : static_cast<std::uint8_t>(pressed >> 2U);
    return out;
}

void play(const char* name, const tools::Conditions& conditions, unsigned seed, double most_waited, std::uint32_t periods = 6000U) {
    const auto wanted = presses(seed, periods + 64U);
    std::array<TinyGame, 2> machines;
    tools::Match match(conditions, seed, machines[0], machines[1], 42U, 42U,
                       [&](unsigned player, std::uint32_t period) { return share(period < wanted.size() ? wanted[period] : hal::PadState{}, player); });
    runtime::OnlineTerms terms;
    terms.start = 2U;
    terms.slowdown = false;
    terms.settings[3] = 9U;
    std::array<std::vector<hal::PadState>, 2> decided;
    std::array<int, 2> began{};
    match.begins = [&](unsigned player) { ++began[player]; };
    for (std::size_t i = 0U; i < 2U; ++i)
        match.games[i].rollback().decided = [&, i](std::uint32_t period, const hal::PadState& input) {
            CHECK(period == decided[i].size());
            decided[i].push_back(input);
        };
    match.games[0].host(terms, 0x123456789ABCDEFU);
    match.games[1].join(77U);
    std::array<std::map<std::uint32_t, std::uint32_t>, 2> sums;
    double apart = 0.0;
    std::uint64_t steps = 0U;
    while ((decided[0].size() < periods || decided[1].size() < periods) && ++steps < 20U * periods) {
        match.step();
        for (std::size_t i = 0U; i < 2U; ++i)
            if (const auto& last = match.games[i].rollback().check(); last.period != 0U) sums[i][last.period] = last.sum;
        const auto a = match.games[0].rollback().now(), b = match.games[1].rollback().now();
        if (std::min(a, b) > 1500U) apart = std::max(apart, std::abs(static_cast<double>(a) - static_cast<double>(b)));
    }
    CHECK(match.games[0].state() == OnlineGame::State::playing && match.games[1].state() == OnlineGame::State::playing);
    CHECK(began[0] == 1 && began[1] == 1 && match.games[0].player() == 0U && match.games[1].player() == 1U);
    CHECK(match.games[1].terms() == terms && match.games[0].delay() == match.games[1].delay());
    CHECK(!match.games[0].drifted() && !match.games[1].drifted());
    CHECK(match.games[0].rollback().check().period + 200U > periods && match.games[1].rollback().check().period + 200U > periods);
    // Both have played what was pressed, and their checksums are those of a machine that knew it all along.
    std::uint64_t wrong = 0U, state = 1U, compared = 0U;
    for (std::size_t period = 0U; period < periods; ++period) {
        for (const auto& mine : decided) wrong += period >= mine.size() || mine[period].pads != wanted[period].pads || mine[period].start_select != wanted[period].start_select ? 1U : 0U;
        state = mix(state, wanted[period]);
        for (const auto& mine : sums)
            if (const auto at = mine.find(static_cast<std::uint32_t>(period + 1U)); at != mine.end()) {
                CHECK(at->second == static_cast<std::uint32_t>(state ^ state >> 32U));
                ++compared;
            }
    }
    CHECK(wrong == 0U && compared >= 2U * periods / runtime::Rollback::kCheckEvery * 9U / 10U);
    for (std::size_t i = 0U; i < 2U; ++i) {
        // Only a few guesses more have been played.
        const auto& rollback = match.games[i].rollback();
        CHECK(machines[i].seen == rollback.now() && rollback.now() >= periods);
        CHECK(machines[i].unseen == rollback.statistics().repeated && rollback.statistics().farthest <= runtime::Rollback::kGuesses);
        CHECK(static_cast<double>(match.waited[i]) <= most_waited * periods);
        CHECK(std::abs(match.games[i].ping_ms() - 2.0 * conditions.delay_ms - conditions.jitter_ms) < 40.0);      // it lies up to a period on each side
    }
    CHECK(apart < 4.0 + conditions.delay_ms / 16.0);
    std::cout << name << ": delay " << match.games[0].delay() << ", ping " << match.games[0].ping_ms() << " ms, waited " << match.waited[0] << '/' << match.waited[1]
              << ", corrected " << match.games[0].rollback().statistics().corrections << '/' << match.games[1].rollback().statistics().corrections << " times by up to "
              << match.games[0].rollback().statistics().farthest << '/' << match.games[1].rollback().statistics().farthest << ", at most " << apart << " periods apart, "
              << match.network.bytes / 1000U * 8U / (periods / 59U) << " kbit/s\n";
}

// A machine that cannot keep the game's speed. The other one goes at its pace; it does not run ahead of it and guess all the time.
void test_slow_machine() {
    constexpr std::uint32_t kPeriods = 6000U;
    const auto wanted = presses(12U, kPeriods + 64U);
    for (const double slower : {0.0, 0.027, 0.1}) {
        std::array<TinyGame, 2> machines;
        tools::Conditions conditions{3.0, 8.0, 0.002};
        conditions.drift = -slower;
        tools::Match match(conditions, 12U, machines[0], machines[1], 42U, 42U,
                           [&](unsigned player, std::uint32_t period) { return share(period < wanted.size() ? wanted[period] : hal::PadState{}, player); });
        match.games[0].host({}, 5U);
        match.games[1].join(6U);
        double begins = 0.0;
        std::uint64_t repeated = 0U;
        while (match.games[0].rollback().now() < kPeriods) {
            match.step();
            if (begins != 0.0 || match.games[0].rollback().now() < 1000U) continue;
            begins = match.network.now_ms;
            repeated = match.games[0].rollback().statistics().repeated;
        }
        repeated = match.games[0].rollback().statistics().repeated - repeated;
        const double speed = (kPeriods - 1000.0) / (match.network.now_ms - begins) * 1000.0 / video::kFrameRateHz;
        CHECK(std::abs(speed - (1.0 - slower)) < 0.004);
        CHECK(match.waited[0] == 0U && static_cast<double>(repeated) < (slower < 0.05 ? 0.05 : 0.3) * kPeriods);
        std::cout << "a machine " << slower * 100.0 << "% slower: " << speed * 100.0 << "% speed, " << repeated << " of 5000 periods repeated\n";
    }
}

void test_refusals() {
    {
        std::array<TinyGame, 2> machines;
        tools::Match match({20.0}, 1U, machines[0], machines[1], 42U, 43U, [](unsigned, std::uint32_t) { return hal::PadState{}; });
        match.games[0].host({}, 5U);
        match.games[1].join(6U);
        for (int i = 0; i < 200; ++i) match.step();
        CHECK(match.games[1].state() == OnlineGame::State::refused && match.games[1].refusal() == OnlineGame::Refusal::other_game);
        CHECK(match.games[0].state() == OnlineGame::State::waiting && !match.network.end(0U).accepted);
    }
    {   // Version 1 is 0.2.0 to 0.3.0, whose slowdown differs: the two games would not stay the same.
        std::array<TinyGame, 2> machines;
        tools::Match match({20.0}, 1U, machines[0], machines[1], 42U, 42U, [](unsigned, std::uint32_t) { return hal::PadState{}; });
        match.network.joiner_version = std::uint8_t{1U};
        match.games[0].host({}, 5U);
        match.games[1].join(6U);
        for (int i = 0; i < 200; ++i) match.step();
        CHECK(match.games[1].state() == OnlineGame::State::refused && match.games[1].refusal() == OnlineGame::Refusal::other_version);
        CHECK(match.games[0].state() == OnlineGame::State::waiting && !match.network.end(0U).accepted);
    }
    {
        std::array<TinyGame, 2> machines;
        tools::Match match({20.0}, 1U, machines[0], machines[1], 42U, 42U, [](unsigned, std::uint32_t) { return hal::PadState{}; });
        match.games[1].join(6U);        // nobody hosts
        for (int i = 0; i < 2600; ++i) match.step();
        CHECK(match.games[1].state() == OnlineGame::State::refused && match.games[1].refusal() == OnlineGame::Refusal::no_answer);
    }
}

void test_leaving() {
    for (const bool politely : {true, false}) {
        std::array<TinyGame, 2> machines;
        const auto wanted = presses(3U, 4000U);
        tools::Match match({40.0, 20.0, 0.05}, 1U, machines[0], machines[1], 42U, 42U,
                           [&](unsigned player, std::uint32_t period) { return share(period < wanted.size() ? wanted[period] : hal::PadState{}, player); });
        match.games[0].host({}, 5U);
        match.games[1].join(6U);
        for (int i = 0; i < 2000; ++i) match.step();
        CHECK(match.games[0].state() == OnlineGame::State::playing);
        if (politely) match.games[1].leave();
        else match.network.cut = true;
        const auto before = match.games[0].rollback().now();
        for (int i = 0; i < 1000; ++i) match.step();
        // Ten seconds of silence, then it goes on alone.
        CHECK(match.games[0].state() == (politely ? OnlineGame::State::left : OnlineGame::State::playing));
        if (!politely) CHECK(match.games[0].silence_s(5000000000U + static_cast<std::uint64_t>(match.network.now_ms * 1e6)) > 5.0);
        for (int i = 0; i < 1200; ++i) match.step();
        CHECK(match.games[0].state() == OnlineGame::State::left);
        CHECK(match.games[0].rollback().now() > before + 400U);
        CHECK(match.games[1].state() == (politely ? OnlineGame::State::idle : OnlineGame::State::left));
    }
}

void test_drifting_apart() {
    std::array<TinyGame, 2> machines;
    machines[1].broken_at = 700U;
    const auto wanted = presses(3U, 4000U);
    tools::Match match({30.0}, 1U, machines[0], machines[1], 42U, 42U,
                       [&](unsigned player, std::uint32_t period) { return share(period < wanted.size() ? wanted[period] : hal::PadState{}, player); });
    match.games[0].host({}, 5U);
    match.games[1].join(6U);
    while (match.games[0].rollback().now() < 700U) match.step();
    CHECK(!match.games[0].drifted() && !match.games[1].drifted());
    while (match.games[0].rollback().now() < 850U) match.step();
    CHECK(match.games[0].drifted() && match.games[1].drifted());
}

// Whatever comes from the network, nothing breaks, and nobody without the secret can disturb a game.
void test_nonsense() {
    std::array<TinyGame, 2> machines;
    const auto wanted = presses(8U, 4000U);
    tools::Match match({10.0, 10.0}, 9U, machines[0], machines[1], 42U, 42U,
                       [&](unsigned player, std::uint32_t period) { return share(period < wanted.size() ? wanted[period] : hal::PadState{}, player); });
    match.games[0].host({}, 0xABCDEFU);
    match.games[1].join(6U);
    std::mt19937 random(5U);
    std::vector<std::uint8_t> packet;
    for (int i = 0; i < 6000; ++i) {
        packet.assign(random() % 200U, 0U);
        for (auto& byte : packet) byte = static_cast<std::uint8_t>(random() % 3U ? 0U : random());
        constexpr std::array<std::uint8_t, 5> kStart{'M', '2', 'O', 'N', 1U};
        std::copy_n(kStart.begin(), std::min(packet.size(), kStart.size()), packet.begin());
        if (packet.size() > 5U) packet[5] = static_cast<std::uint8_t>(random() % 8U);
        match.network.end(random() % 2U).send(packet);
        match.step();
    }
    CHECK(match.games[0].state() == OnlineGame::State::playing && match.games[1].state() == OnlineGame::State::playing);
    CHECK(!match.games[0].drifted() && !match.games[1].drifted() && match.games[0].rollback().now() > 2500U);
}

// The other player's machine may send anything. The games may differ then, but nothing breaks.
void test_damage() {
    for (unsigned seed = 1U; seed <= 20U; ++seed) {
        std::array<TinyGame, 2> machines;
        const auto wanted = presses(seed, 4000U);
        tools::Conditions conditions{10.0, 10.0};
        conditions.damage = 0.3;
        tools::Match match(conditions, seed, machines[0], machines[1], 42U, 42U,
                           [&](unsigned player, std::uint32_t period) { return share(period < wanted.size() ? wanted[period] : hal::PadState{}, player); });
        match.games[0].host({}, 5U);
        match.games[1].join(6U);
        for (int i = 0; i < 4000; ++i) match.step();
        for (std::size_t i = 0U; i < 2U; ++i) {
            const auto& rollback = match.games[i].rollback();
            CHECK(rollback.statistics().farthest <= runtime::Rollback::kGuesses && rollback.now() <= rollback.other_end() + runtime::Rollback::kGuesses);
            CHECK(match.games[i].delay() <= runtime::Rollback::kGuesses);
        }
    }
}

void test_opposites() {
    // The walk of a player who is a mummy never ends with left and right at once.
    CHECK(runtime::two_players({runtime::PlayerInput{0xFFU, 0U}, runtime::PlayerInput{0x1DU, 0U}}).pads == (std::array<std::uint8_t, 2>{0xF0U, 0x11U}));
}

void test_menu() {
    using runtime::OnlineMenu;
    using Result = OnlineMenu::Result;
    OnlineMenu menu;
    const auto press = [&](std::uint8_t pad) {
        const auto result = menu.step({.pads = {pad}}, {});
        (void)menu.step({}, {});
        return result;
    };
    CHECK(menu.step({}, {}) == Result::closed);
    menu.open("old");
    CHECK(menu.step({.pads = {hal::kPadA}}, {}) == Result::nothing);     // still held from before
    CHECK(menu.step({}, {}) == Result::nothing && press(hal::kPadA) == Result::host);
    menu.say({"WAITING"}, true);
    CHECK(press(hal::kPadA) == Result::nothing && press(hal::kPadB) == Result::cancel && menu.is_open());
    CHECK(press(hal::kPadDown) == Result::nothing && !menu.wants_text() && press(hal::kPadA) == Result::nothing && menu.wants_text());
    // Letters that are buttons elsewhere are letters here, and nothing else gets in.
    CHECK(menu.step({.pads = {hal::kPadB}}, {.text = " x\n\xC3\xA4 ", .erase = false}) == Result::nothing && menu.address() == "oldx" && menu.wants_text());
    CHECK(menu.step({}, {.text = "", .erase = true}) == Result::nothing && menu.address() == "old");
    CHECK(menu.step({}, {.text = std::string(200U, 'a')}) == Result::nothing && menu.address().size() == 60U);
    CHECK(menu.step({}, {.enter = true}) == Result::join);
    menu.say({"NOBODY"}, false);
    CHECK(press(hal::kPadB) == Result::nothing && menu.is_open() && press(hal::kPadB) == Result::closed && !menu.is_open());
    // With a finger: join, go back, read a message, host.
    menu.open("");
    menu.tap(100, 98);
    CHECK(menu.step({}, {}) == Result::nothing && menu.wants_text() && menu.step({}, {.back = true}) == Result::nothing && !menu.wants_text());
    menu.say({"NOBODY"}, false);
    menu.tap(100, 100);
    CHECK(menu.step({}, {}) == Result::nothing && menu.is_open());
    menu.tap(100, 60);
    CHECK(menu.step({}, {}) == Result::nothing);
    menu.tap(100, 80);
    CHECK(menu.step({}, {}) == Result::host);
    menu.say({"WAITING"}, true);
    menu.tap(100, 80);
    CHECK(menu.step({}, {}) == Result::nothing && menu.is_open());
}

void test_settings() {
    runtime::OperatorSettings settings;
    CHECK(settings.set_all("lives=7,blood=on,language=spanish"));
    const auto back = runtime::OperatorSettings::read(settings.write());
    CHECK(back.script_entries() == settings.script_entries() && !back.script_entries().empty());
    CHECK(runtime::OperatorSettings::read({}).script_entries().empty());
    // Whatever another machine sends, the game gets only settings that its menu has.
    std::mt19937 random(9U);
    for (int i = 0; i < 2000; ++i) {
        std::array<std::uint8_t, runtime::OperatorSettings::kWritten> sent{};
        for (auto& byte : sent) byte = static_cast<std::uint8_t>(random());
        const auto taken = runtime::OperatorSettings::read(sent);
        auto entries = taken.script_entries();
        runtime::OperatorSettings again;
        for (std::string_view left = entries; !left.empty();) {
            const auto entry = left.substr(0U, left.find(','));
            CHECK(again.parse_script_entry(entry));
            left.remove_prefix(std::min(left.size(), entry.size() + 1U));
        }
        CHECK(again.write() == taken.write());
    }
    std::array<std::uint8_t, runtime::OperatorSettings::kWritten> all{};
    all.fill(0xFFU);
    CHECK(runtime::OperatorSettings::read(all).script_entries().empty());
}

}  // namespace

int main() {
    play("same room", {0.5, 0.5}, 1U, 0.02);
    play("cable", {15.0, 4.0, 0.001}, 2U, 0.02);
    play("wireless", {25.0, 30.0, 0.03, 0.01, 0.0001}, 3U, 0.02);
    play("far away", {75.0, 20.0, 0.02, 0.0, -0.0001}, 4U, 0.05);
    play("other side of the world", {140.0, 30.0, 0.02}, 5U, 0.2);
    play("terrible", {60.0, 90.0, 0.2, 0.05, 0.0002, 0.01}, 6U, 0.3);
    test_slow_machine();
    test_refusals();
    test_leaving();
    test_drifting_apart();
    test_nonsense();
    test_damage();
    test_opposites();
    test_menu();
    test_settings();
    if (failures == 0) std::cout << "online_tests: all passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
