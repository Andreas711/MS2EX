// The player's options (runtime/player_options.h) and the menu that changes them (runtime/game_menu.h), without a window or a ROM set.

#include "mslug2/runtime/game_menu.h"
#include "mslug2/runtime/operator_settings.h"
#include "mslug2/runtime/player_options.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

namespace {

using namespace mslug2;
using runtime::GameMenu;
using runtime::OperatorSettings;
using runtime::PlayerOptions;
using Action = PlayerOptions::Action;
using Choice = GameMenu::Choice;

int failures = 0;
#define CHECK(condition) \
    do { if (!(condition)) { ++failures; std::cerr << "options_tests.cpp:" << __LINE__ << ": " << #condition << '\n'; } } while (false)

std::string written(const PlayerOptions& options) {
    std::ostringstream out;
    options.write(out);
    return out.str();
}

void test_values() {
    PlayerOptions options;
    CHECK(written(options).empty() && !options.has("lives") && options.number("lives") == 3 && options.is_on("slowdown") && options.get("no-such") == "");
    CHECK(options.set("lives", "99") && !options.set("lives", "0") && !options.set("lives", "100") && !options.set("lives", "3x") && !options.set("lives", "") && options.number("lives") == 99);
    CHECK(options.set("rate", "50") && options.number("rate") == 50 && !options.set("rate", "29") && !options.set("rate", "1001") && options.set("rate", "screen") && options.number("rate") == 0);
    CHECK(!options.set("show", "all") && !options.set("no-such", "on") && !options.set("friend", std::string(61U, 'a')) && !options.set("save", "a\nlives = 5"));
    CHECK(!options.set("port", "0") && !options.set("port", "65536") && options.set("port", "8000"));
    // What is as usual is not written, but counts more than another choice from before.
    CHECK(options.set("lives", "3") && options.has("lives") && written(options) == "port = 8000\n");
    PlayerOptions before;
    (void)before.set("lives", "9");
    (void)before.set("blood", "on");
    before.add(options);
    CHECK(before.number("lives") == 3 && before.is_on("blood") && before.number("port") == 8000);
    // Every one of the operator's settings and its choices is one that OperatorSettings knows, with the same default.
    int known = 0;
    for (const auto& entry : PlayerOptions::entries()) {
        if (!OperatorSettings::knows(entry.name)) continue;
        ++known;
        for (const auto choice : entry.choices) CHECK(OperatorSettings{}.set(entry.name, choice));
        for (int number = entry.low; number <= entry.high; ++number) CHECK(entry.choices.size() > 0U || OperatorSettings{}.set(entry.name, std::to_string(number)));
    }
    CHECK(known == 9);
}

void test_steps() {
    PlayerOptions options;
    const auto steps = [&](std::string_view name, bool forward) {
        options.step(*PlayerOptions::find(name), forward);
        return std::string(options.get(name));
    };
    CHECK(steps("smooth", true) == "on" && steps("smooth", true) == "off" && steps("smooth", false) == "on");
    CHECK(steps("lives", true) == "4" && steps("lives", false) == "3" && steps("lives", false) == "2" && steps("lives", false) == "1" && steps("lives", false) == "1");
    CHECK(steps("volume", true) == "100" && steps("volume", false) == "95" && options.set("volume", "33") && steps("volume", true) == "35");
    CHECK(options.set("volume", "33") && steps("volume", false) == "30" && options.set("volume", "0") && steps("volume", false) == "0");
    // From a number that the menu does not offer to its neighbours.
    CHECK(options.set("rate", "130") && steps("rate", true) == "144" && options.set("rate", "130") && steps("rate", false) == "120");
    CHECK(options.set("rate", "500") && steps("rate", false) == "360" && options.set("rate", "500") && steps("rate", true) == "screen" && steps("rate", false) == "360");
}

void test_file() {
    PlayerOptions options;
    CHECK(options.set("save", "C:\\Spiele\\Größe = 1.sav") && options.set("wide", "on"));
    options.bind(Action::shoot, 4);
    options.bind(Action::shoot_2, 7);
    PlayerOptions same;
    std::istringstream in(written(options));
    same.read(in);
    CHECK(same.get("save") == "C:\\Spiele\\Größe = 1.sav" && same.is_on("wide") && same.code(Action::shoot) == 4 && same.code(Action::shoot_2) == 7 && written(same) == written(options));
    // From another version, or by hand.
    std::istringstream strange("\n=\n= 3\nlives\nlives=\n  lives =  5 \r\nnew-option = 7\nkey.shoot = Z\nkey.jump = 9999\nkey.no-such = 4\nblood = yes\nkey.coin = 35\n");
    PlayerOptions read;
    read.read(strange);
    CHECK(written(read) == "lives = 5\nkey.coin = 35\n");
}

void test_keys() {
    PlayerOptions options;
    CHECK(options.code(Action::shoot) == 29 && options.code(Action::pad_shoot) == 2 && options.code(Action::shoot_2) == PlayerOptions::kNone);
    // The two change places.
    options.bind(Action::shoot, 27);
    CHECK(options.code(Action::shoot) == 27 && options.code(Action::jump) == 29);
    options.bind(Action::shoot_2, 27);
    CHECK(options.code(Action::shoot_2) == 27 && options.code(Action::shoot) == PlayerOptions::kNone);
    // Key 2 and button 2 are not the same, and two without a key are no quarrel.
    options.bind(Action::grenade_2, 2);
    CHECK(options.code(Action::pad_shoot) == 2);
    options.bind_as_usual(PlayerOptions::Group::player_1);
    CHECK(options.code(Action::shoot) == 29 && options.code(Action::jump) == 27 && options.code(Action::shoot_2) != 27 && options.code(Action::grenade_2) == 2);
    options.bind_as_usual(PlayerOptions::Group::player_2);
    CHECK(written(options).empty());
}

// Presses and lets go.
class Player {
public:
    GameMenu menu;
    PlayerOptions options;
    Player() { menu.open(options); }
    Choice press(std::uint8_t button) {
        (void)menu.step({});
        return menu.step({.pads = {button}});
    }
    // To the line `count` below.
    Choice down(int count) {
        auto last = Choice::nothing;
        for (int i = 0; i < count; ++i) last = press(hal::kPadDown);
        return last;
    }
    Choice take() { return press(hal::kPadA); }
    void to_page(int page) {        // of the options
        CHECK(down(5) == Choice::nothing && take() == Choice::nothing && down(page) == Choice::nothing && take() == Choice::nothing);
    }
    [[nodiscard]] bool changed(std::string_view name) const { return menu.changed().size() == 1U && menu.changed()[0] == name; }
};

void test_main_page() {
    {
        Player player;
        CHECK(player.menu.step({.pads = {hal::kPadA}}) == Choice::nothing);     // still held from before
        CHECK(player.take() == Choice::go_on && !player.menu.is_open());
    }
    constexpr std::array kAll{Choice::go_on, Choice::missions, Choice::restart, Choice::mods, Choice::online, Choice::nothing, Choice::quit};
    for (std::size_t i = 0U; i < kAll.size(); ++i) {
        Player player, finger;
        CHECK(player.down(static_cast<int>(i)) == Choice::nothing && player.take() == kAll[i] && player.menu.is_open() == (i == 5U));
        finger.menu.tap(150, 42 + static_cast<int>(i) * 15);
        CHECK(finger.menu.step({}) == kAll[i] && finger.menu.is_open() == (i == 5U));
    }
    for (const auto& [x, y] : {std::pair{150, 20}, std::pair{150, 160}, std::pair{150, 206}, std::pair{5, 50}, std::pair{310, 50}, std::pair{150, -90}}) {
        Player player;
        player.menu.tap(x, y);
        CHECK(player.menu.step({}) == Choice::nothing && player.menu.is_open());
    }
    Player player;
    CHECK(player.press(hal::kPadUp) == Choice::nothing && player.take() == Choice::quit);
    // Escape and the jump button go back, a page at a time.
    Player back;
    back.to_page(0);
    CHECK(back.menu.step({}, {.back = true}) == Choice::nothing && back.press(hal::kPadB) == Choice::nothing && back.menu.is_open());
    CHECK(back.menu.step({}, {.back = true}) == Choice::go_on && !back.menu.is_open());
}

void test_changes() {
    Player player;
    player.to_page(0);
    CHECK(player.take() == Choice::changed && player.changed("smooth") && player.options.is_on("smooth"));
    CHECK(player.down(1) == Choice::nothing && player.menu.changed().empty() && player.press(hal::kPadLeft) == Choice::changed && player.changed("rate") && player.options.number("rate") == 360);
    player.menu.tap(200, 36);       // on the arrow before the first choice, then on the choice
    CHECK(player.menu.step({}) == Choice::changed && !player.options.is_on("smooth"));
    // A direction that is held goes on; a number ends at its limit.
    Player lives;
    lives.to_page(2);
    CHECK(lives.down(3) == Choice::nothing);
    int changes = 0;
    for (int i = 0; i < 600; ++i) changes += lives.menu.step({.pads = {hal::kPadRight}}) == Choice::changed ? 1 : 0;
    CHECK(changes == 96 && lives.options.number("lives") == 99);
    // The last line makes everything of the page as usual, and nothing else.
    (void)lives.options.set("wide", "on");
    CHECK(lives.press(hal::kPadUp) == Choice::nothing && lives.press(hal::kPadUp) == Choice::nothing && lives.press(hal::kPadUp) == Choice::nothing && lives.press(hal::kPadUp) == Choice::nothing && lives.take() == Choice::changed);
    CHECK(lives.menu.changed().size() == 12U && written(lives.options) == "wide = on\n");
}

void test_files_and_text() {
    Player player;
    player.to_page(7);
    CHECK(player.down(1) == Choice::nothing && player.press(hal::kPadLeft) == Choice::nothing && player.take() == Choice::file && player.menu.wanted_file() == "save" && player.menu.is_open());
    (void)player.options.set("save", "somewhere");
    CHECK(player.press(hal::kPadLeft) == Choice::changed && player.changed("save") && player.options.get("save").empty());
    Player port;
    port.to_page(8);
    CHECK(port.take() == Choice::nothing && port.menu.wants_text());
    // Letters are letters here: the X key does not go back.
    CHECK(port.menu.step({.pads = {hal::kPadB}}, {.text = "x"}) == Choice::nothing && port.menu.wants_text());
    CHECK(port.menu.step({}, {.enter = true}) == Choice::nothing && !port.menu.wants_text() && port.options.number("port") == 7845);
    CHECK(port.take() == Choice::nothing);
    for (int i = 0; i < 9; ++i) CHECK(port.menu.step({}, {.erase = true}) == Choice::nothing);
    CHECK(port.menu.step({}, {.text = "80 00"}) == Choice::nothing && port.menu.step({}, {.enter = true}) == Choice::changed && port.changed("port") && port.options.number("port") == 8000);
    CHECK(port.take() == Choice::nothing && port.menu.step({}, {.text = "1"}) == Choice::nothing && port.menu.step({}, {.back = true}) == Choice::nothing && port.options.number("port") == 8000);
}

void test_capture() {
    Player player;
    player.to_page(3);
    CHECK(player.down(4) == Choice::nothing && !player.menu.wants_code() && player.take() == Choice::nothing && player.menu.wants_code());
    CHECK(player.menu.step({.pads = {hal::kPadA}}) == Choice::nothing && player.menu.step({}, {.button = 3}) == Choice::nothing && player.menu.wants_code());
    CHECK(player.menu.step({.pads = {hal::kPadB}}, {.key = 27}) == Choice::changed && !player.menu.wants_code() && player.menu.changed().empty());
    CHECK(player.options.code(Action::shoot) == 27 && player.options.code(Action::jump) == 29);
    // The key is still down and does nothing in the menu.
    CHECK(player.menu.step({.pads = {hal::kPadB}}) == Choice::nothing && player.take() == Choice::nothing && player.menu.wants_code());
    CHECK(player.menu.step({}, {.back = true}) == Choice::nothing && !player.menu.wants_code() && player.options.code(Action::shoot) == 27);
    Player pad;
    pad.to_page(6);
    // Above the buttons: whose the first gamepad is.
    CHECK(pad.options.number("first-gamepad") == 1 && pad.take() == Choice::changed && pad.changed("first-gamepad") && pad.options.number("first-gamepad") == 2);
    CHECK(pad.take() == Choice::changed && pad.options.number("first-gamepad") == 1 && pad.down(1) == Choice::nothing);
    CHECK(pad.take() == Choice::nothing && pad.menu.step({}, {.key = 5}) == Choice::nothing && pad.menu.step({}, {.button = PlayerOptions::kRightTrigger}) == Choice::changed);
    CHECK(pad.options.code(Action::pad_shoot) == PlayerOptions::kRightTrigger && pad.press(hal::kPadUp) == Choice::nothing && pad.press(hal::kPadUp) == Choice::nothing &&
          pad.take() == Choice::changed && written(pad.options).empty());
}

// The keys of players 3 and 4 have a page only with the mod that lets them play, and none is usual.
void test_four_players() {
    using Group = PlayerOptions::Group;
    int more = 0;
    for (const auto& binding : PlayerOptions::bindings()) {
        const bool new_one = binding.group == Group::player_3 || binding.group == Group::player_4;
        more += new_one ? 1 : 0;
        CHECK(!new_one || PlayerOptions{}.code(binding.action) == PlayerOptions::kNone);
    }
    CHECK(more == 18);
    const auto fifth = [](Player& player) {     // the page after player 2's, and its first line gets the key 9
        player.to_page(5);
        CHECK(player.take() == Choice::nothing && player.menu.step({}, {.key = 9}) == Choice::changed);
        return written(player.options);
    };
    Player two, four;
    const auto program = fifth(two);
    CHECK(program.find("-3 = ") == std::string::npos);
    CHECK(four.options.set("four-players", "on") && fifth(four) == "four-players = on\nkey.up-3 = 9\n");
    // The page after it is player 4's. A key is only ever one player's.
    CHECK(four.menu.step({}, {.back = true}) == Choice::nothing && four.down(1) == Choice::nothing && four.take() == Choice::nothing);
    CHECK(four.take() == Choice::nothing && four.menu.step({}, {.key = 9}) == Choice::changed);
    CHECK(four.options.code(Action::up_4) == 9 && four.options.code(Action::up_3) == PlayerOptions::kNone);
    // The last line of the page: none of its keys.
    CHECK(four.press(hal::kPadUp) == Choice::nothing && four.take() == Choice::changed && written(four.options) == "four-players = on\n");
}

// Everything has a place: the label, the longest choice with its arrows, and what is said below.
void test_words() {
    for (const auto& entry : PlayerOptions::entries()) {
        std::size_t longest = entry.kind == PlayerOptions::Kind::number || entry.kind == PlayerOptions::Kind::choice ? 0U : 12U;
        for (const auto choice : entry.choices) longest = std::max(longest, choice.size());
        CHECK(longest <= 12U && 36U + entry.label.size() * 8U < 276U - longest * 8U - 11U);
        if (entry.page == PlayerOptions::Page::hidden) continue;
        const std::string_view counts = entry.counts == PlayerOptions::Counts::next_game ? " Counts in the next game." : entry.counts == PlayerOptions::Counts::next_program ? " Counts when you restart MS2EX." : "";
        std::string about = std::string(entry.about) + std::string(counts);
        for (int line = 0; line < 2; ++line) {      // of 31 letters, broken between words
            const auto space = about.size() <= 31U ? about.size() : about.rfind(' ', 31U);
            about.erase(0U, space + 1U);
        }
        CHECK(about.empty());
        if (!about.empty()) std::cerr << "  " << entry.name << ": " << about << '\n';
    }
    for (const auto& binding : PlayerOptions::bindings()) CHECK(binding.label.size() <= 16U);
}

}  // namespace

// The new sound by itself is the chip's: whatever changes it has to be asked for.
void test_new_sound() {
    const runtime::PlayerOptions options;
    CHECK(!options.is_on("new-sound") && !options.is_on("soft-samples"));
    CHECK(options.number("music") == 100 && options.number("effects") == 100 && options.number("room") == 0);
}

int main() {
    test_values();
    test_new_sound();
    test_steps();
    test_file();
    test_keys();
    test_main_page();
    test_changes();
    test_files_and_text();
    test_capture();
    test_four_players();
    test_words();
    if (failures == 0) std::cout << "options_tests: all passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
