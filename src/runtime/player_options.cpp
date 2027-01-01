#include "mslug2/runtime/player_options.h"

#include <algorithm>
#include <charconv>
#include <istream>
#include <ostream>

namespace mslug2::runtime {

namespace {

using namespace std::string_view_literals;
using Entry = PlayerOptions::Entry;
using Page = PlayerOptions::Page;
using Kind = PlayerOptions::Kind;
using Counts = PlayerOptions::Counts;
using Action = PlayerOptions::Action;
using Group = PlayerOptions::Group;
using Binding = PlayerOptions::Binding;

constexpr std::array kOffOn{"off"sv, "on"sv};
constexpr std::array kRates{"screen"sv, "30"sv, "60"sv, "75"sv, "90"sv, "100"sv, "120"sv, "144"sv, "165"sv, "240"sv, "360"sv};
constexpr std::array kScales{"1"sv, "2"sv, "3"sv, "4"sv, "5"sv, "6"sv, "7"sv, "8"sv};
constexpr std::array kStarts{"machine"sv, "attract"sv, "missions"sv};
constexpr std::array kLevels{"1"sv, "2"sv, "3"sv, "4"sv, "5"sv, "6"sv, "7"sv, "8"sv};
constexpr std::array kFirstPad{"1"sv, "2"sv};
constexpr std::array kSeconds{"60"sv, "70"sv, "80"sv, "90"sv};
constexpr std::array kShown{"none"sv, "level"sv, "credits"sv, "both"sv};
constexpr std::array kLanguages{"english"sv, "japanese"sv, "portuguese"sv, "spanish"sv};
constexpr std::array kDelays{"auto"sv, "1"sv, "2"sv, "3"sv, "4"sv, "5"sv, "6"sv, "7"sv, "8"sv, "9"sv, "10"sv};

constexpr std::array kEntries{
    Entry{"smooth", "SMOOTH MOVEMENT", "Movement at your screen's rate. The game itself stays the same.", "off", Page::picture, Kind::choice, kOffOn},
    Entry{"rate", "PICTURES A SECOND", "With smooth movement, at most.", "screen", Page::picture, Kind::number, kRates, 30, 1000},
    Entry{"wide", "WIDE PICTURE", "More of the stage on both sides, as wide as the window.", "off", Page::picture, Kind::choice, kOffOn},
    Entry{"new-renderer", "NEW RENDERER", "Experimental: your graphics card draws the picture.", "off", Page::picture, Kind::choice, kOffOn, 0, 0, 1, Counts::now, false},
    Entry{"light", "LIGHT", "Fire and shots shine. With the new renderer.", "off", Page::picture, Kind::choice, kOffOn, 0, 0, 1, Counts::now, false},
    Entry{"tube", "PICTURE TUBE", "As an arcade screen shows it. With the new renderer.", "off", Page::picture, Kind::choice, kOffOn, 0, 0, 1, Counts::now, false},
    Entry{"direct-picture", "DIRECT PICTURE", "Experimental: without the video chip and its limits.", "off", Page::picture, Kind::choice, kOffOn},
    Entry{"full-screen", "FULL SCREEN", "", "off", Page::picture, Kind::choice, kOffOn, 0, 0, 1, Counts::now, false},
    Entry{"scale", "WINDOW SIZE", "Times the original's 320 x 224 pixels.", "3", Page::picture, Kind::number, kScales, 1, 16, 1, Counts::now, false},
    Entry{"touch", "TOUCH CONTROLS", "On the screen, for fingers.", "off", Page::picture, Kind::choice, kOffOn, 0, 0, 1, Counts::next_program, false},
    Entry{"sound", "SOUND", "", "on", Page::sound, Kind::choice, kOffOn},
    Entry{"volume", "VOLUME", "In percent.", "100", Page::sound, Kind::number, {}, 0, 100, 5},
    Entry{"new-sound", "NEW SOUND", "Experimental: what the next four options need.", "off", Page::sound, Kind::choice, kOffOn},
    Entry{"music", "MUSIC", "In percent. With the new sound.", "100", Page::sound, Kind::number, {}, 0, 100, 5},
    Entry{"effects", "EFFECTS", "In percent. With the new sound.", "100", Page::sound, Kind::number, {}, 0, 100, 5},
    Entry{"room", "ROOM ECHO", "Echo of the effects, in percent. With the new sound.", "0", Page::sound, Kind::number, {}, 0, 100, 5},
    Entry{"soft-samples", "SOFT SAMPLES", "Shots and voices with less treble. With the new sound.", "off", Page::sound, Kind::choice, kOffOn},
    Entry{"slowdown", "SLOWDOWN", "The game slows down where the original did.", "on", Page::game, Kind::choice, kOffOn},
    Entry{"four-players", "FOUR PLAYERS", "A mod: two more join by Start.", "off", Page::game, Kind::choice, kOffOn, 0, 0, 1, Counts::next_game},
    Entry{"start", "START WITH", "What comes first.", "machine", Page::game, Kind::choice, kStarts, 0, 0, 1, Counts::next_game},
    Entry{"lives", "LIVES", "Per credit.", "3", Page::game, Kind::number, {}, 1, 99, 1, Counts::next_game},
    Entry{"difficulty", "DIFFICULTY", "1 is easy, 8 is hard.", "4", Page::game, Kind::choice, kLevels, 0, 0, 1, Counts::next_game},
    Entry{"continues", "CONTINUES", "Go on after the last life.", "on", Page::game, Kind::choice, kOffOn, 0, 0, 1, Counts::next_game},
    Entry{"play-time", "PLAY TIME", "Where the clock begins.", "60", Page::game, Kind::choice, kSeconds, 0, 0, 1, Counts::next_game},
    Entry{"blood", "RED BLOOD", "Instead of white.", "off", Page::game, Kind::choice, kOffOn, 0, 0, 1, Counts::next_game},
    Entry{"demo-sound", "DEMO SOUND", "In the attract scenes.", "on", Page::game, Kind::choice, kOffOn, 0, 0, 1, Counts::next_game},
    Entry{"how-to-play", "HOW TO PLAY", "The scene before a game.", "on", Page::game, Kind::choice, kOffOn, 0, 0, 1, Counts::next_game},
    Entry{"show", "IN THE CORNERS", "What stands at the bottom.", "credits", Page::game, Kind::choice, kShown, 0, 0, 1, Counts::next_game},
    Entry{"language", "LANGUAGE", "Of the game's own texts.", "english", Page::game, Kind::choice, kLanguages, 0, 0, 1, Counts::next_game},
    Entry{"first-gamepad", "FIRST GAMEPAD OF", "With 2 the keyboard is player 1's alone.", "1", Page::gamepad, Kind::choice, kFirstPad},
    Entry{"scores", "KEEP HIGH SCORES", "Off: the default ones, for now.", "on", Page::files, Kind::choice, kOffOn, 0, 0, 1, Counts::next_game},
    Entry{"save", "HIGH SCORES FILE", "Left arrow: the usual one.", "", Page::files, Kind::file, {}, 0, 0, 1, Counts::next_game, false},
    Entry{"card", "MEMORY CARD", "In the machine's slot.", "off", Page::files, Kind::choice, kOffOn, 0, 0, 1, Counts::next_game},
    Entry{"card-file", "MEMORY CARD FILE", "Left arrow: the usual one.", "", Page::files, Kind::file, {}, 0, 0, 1, Counts::next_game, false},
    Entry{"mods-dir", "MODS FOLDER", "Where your mods are. Left arrow: the usual one.", "", Page::files, Kind::folder, {}, 0, 0, 1, Counts::now, false},
    Entry{"roms", "GAME FILE", "mslug2.zip. Left arrow: usual.", "", Page::files, Kind::file, {}, 0, 0, 1, Counts::next_program, false},
    Entry{"port", "HOST'S PORT", "The UDP port of a game that you host.", "7845", Page::online, Kind::text, {}, 1, 65535},
    Entry{"friend", "FRIEND'S ADDRESS", "Of the one who joins your game. Can save setting up a router.", "", Page::online, Kind::text},
    Entry{"delay", "DELAY", "Pictures until a press counts in a game that you host.", "auto", Page::online, Kind::choice, kDelays},
    Entry{"seen", "", "", "off", Page::hidden, Kind::choice, kOffOn},      // the menu; it need not be pointed out again
};

constexpr std::array<Binding, PlayerOptions::kActions> kBindings{{
    {Action::up, Group::player_1, "up", "UP", 82},
    {Action::down, Group::player_1, "down", "DOWN", 81},
    {Action::left, Group::player_1, "left", "LEFT", 80},
    {Action::right, Group::player_1, "right", "RIGHT", 79},
    {Action::shoot, Group::player_1, "shoot", "SHOOT", 29},
    {Action::jump, Group::player_1, "jump", "JUMP", 27},
    {Action::grenade, Group::player_1, "grenade", "GRENADE", 6},
    {Action::button_d, Group::player_1, "d", "BUTTON D", 25},
    {Action::start, Group::player_1, "start", "START", 40},
    {Action::coin, Group::player_1, "coin", "INSERT A COIN", 34},
    {Action::select, Group::player_1, "select", "SELECT", 42},
    {Action::up_2, Group::player_2, "up-2", "UP", PlayerOptions::kNone},
    {Action::down_2, Group::player_2, "down-2", "DOWN", PlayerOptions::kNone},
    {Action::left_2, Group::player_2, "left-2", "LEFT", PlayerOptions::kNone},
    {Action::right_2, Group::player_2, "right-2", "RIGHT", PlayerOptions::kNone},
    {Action::shoot_2, Group::player_2, "shoot-2", "SHOOT", PlayerOptions::kNone},
    {Action::jump_2, Group::player_2, "jump-2", "JUMP", PlayerOptions::kNone},
    {Action::grenade_2, Group::player_2, "grenade-2", "GRENADE", PlayerOptions::kNone},
    {Action::button_d_2, Group::player_2, "d-2", "BUTTON D", PlayerOptions::kNone},
    {Action::start_2, Group::player_2, "start-2", "START", PlayerOptions::kNone},
    {Action::up_3, Group::player_3, "up-3", "UP", PlayerOptions::kNone},
    {Action::down_3, Group::player_3, "down-3", "DOWN", PlayerOptions::kNone},
    {Action::left_3, Group::player_3, "left-3", "LEFT", PlayerOptions::kNone},
    {Action::right_3, Group::player_3, "right-3", "RIGHT", PlayerOptions::kNone},
    {Action::shoot_3, Group::player_3, "shoot-3", "SHOOT", PlayerOptions::kNone},
    {Action::jump_3, Group::player_3, "jump-3", "JUMP", PlayerOptions::kNone},
    {Action::grenade_3, Group::player_3, "grenade-3", "GRENADE", PlayerOptions::kNone},
    {Action::button_d_3, Group::player_3, "d-3", "BUTTON D", PlayerOptions::kNone},
    {Action::start_3, Group::player_3, "start-3", "START", PlayerOptions::kNone},
    {Action::up_4, Group::player_4, "up-4", "UP", PlayerOptions::kNone},
    {Action::down_4, Group::player_4, "down-4", "DOWN", PlayerOptions::kNone},
    {Action::left_4, Group::player_4, "left-4", "LEFT", PlayerOptions::kNone},
    {Action::right_4, Group::player_4, "right-4", "RIGHT", PlayerOptions::kNone},
    {Action::shoot_4, Group::player_4, "shoot-4", "SHOOT", PlayerOptions::kNone},
    {Action::jump_4, Group::player_4, "jump-4", "JUMP", PlayerOptions::kNone},
    {Action::grenade_4, Group::player_4, "grenade-4", "GRENADE", PlayerOptions::kNone},
    {Action::button_d_4, Group::player_4, "d-4", "BUTTON D", PlayerOptions::kNone},
    {Action::start_4, Group::player_4, "start-4", "START", PlayerOptions::kNone},
    {Action::missions, Group::program, "missions", "CHOOSE A MISSION", 59},
    {Action::slowdown, Group::program, "slowdown", "SLOWDOWN", 60},
    {Action::mods, Group::program, "mods", "MODS", 61},
    {Action::restart, Group::program, "restart", "START AGAIN", 62},
    {Action::capture, Group::program, "capture", "SAVE A REPORT", 63},
    {Action::smooth, Group::program, "smooth", "SMOOTH MOVEMENT", 64},
    {Action::online, Group::program, "online", "PLAY ONLINE", 65},
    {Action::wide, Group::program, "wide", "WIDE PICTURE", 66},
    {Action::full_screen, Group::program, "full-screen", "FULL SCREEN", 68},
    {Action::sound, Group::program, "sound", "SOUND", 16},
    // The face buttons follow Metal Slug's use of A, B and C: west shoots, south jumps, east throws.
    {Action::pad_shoot, Group::gamepad, "pad-shoot", "SHOOT", 2},
    {Action::pad_jump, Group::gamepad, "pad-jump", "JUMP", 0},
    {Action::pad_grenade, Group::gamepad, "pad-grenade", "GRENADE", 1},
    {Action::pad_button_d, Group::gamepad, "pad-d", "BUTTON D", 3},
    {Action::pad_start, Group::gamepad, "pad-start", "START", 6},
    {Action::pad_coin, Group::gamepad, "pad-coin", "INSERT A COIN", 4},
    {Action::pad_menu, Group::gamepad, "pad-menu", "MENU", 9},
}};

consteval bool in_order() {
    for (std::size_t i = 0U; i < kBindings.size(); ++i)
        if (kBindings[i].action != static_cast<Action>(i)) return false;
    return true;
}
static_assert(in_order());

std::optional<int> to_number(std::string_view text) {
    int number = 0;
    const auto [end, code] = std::from_chars(text.data(), text.data() + text.size(), number);
    if (code != std::errc{} || end != text.data() + text.size()) return std::nullopt;
    return number;
}

std::size_t place(const Entry& entry) { return static_cast<std::size_t>(&entry - kEntries.data()); }

bool allows(const Entry& entry, std::string_view value) {
    if (value == entry.usual || std::ranges::find(entry.choices, value) != entry.choices.end()) return true;
    if (entry.kind == Kind::choice) return false;
    if (entry.high > entry.low) {
        const auto number = to_number(value);
        return number && *number >= entry.low && *number <= entry.high;
    }
    const std::size_t longest = entry.kind == Kind::text ? 60U : 1000U;
    return value.size() <= longest && std::ranges::none_of(value, [](char letter) { return static_cast<unsigned char>(letter) < 0x20U; });
}

std::string_view trimmed(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r"), last = text.find_last_not_of(" \t\r");
    return first == std::string_view::npos ? std::string_view{} : text.substr(first, last - first + 1U);
}

}  // namespace

std::span<const Entry> PlayerOptions::entries() { return kEntries; }
std::span<const Binding, PlayerOptions::kActions> PlayerOptions::bindings() { return kBindings; }

const Entry* PlayerOptions::find(std::string_view name) {
    const auto at = std::ranges::find(kEntries, name, &Entry::name);
    return at == kEntries.end() ? nullptr : &*at;
}

PlayerOptions::PlayerOptions() : values_(kEntries.size()) {
    std::ranges::transform(kBindings, codes_.begin(), &Binding::usual);
}

bool PlayerOptions::set(std::string_view name, std::string_view value) {
    const auto* const entry = find(name);
    if (entry == nullptr || !allows(*entry, value)) return false;
    values_[place(*entry)] = std::string(value);
    return true;
}

std::string_view PlayerOptions::get(std::string_view name) const {
    const auto* const entry = find(name);
    if (entry == nullptr) return {};
    const auto& value = values_[place(*entry)];
    return value ? std::string_view(*value) : entry->usual;
}

int PlayerOptions::number(std::string_view name) const { return to_number(get(name)).value_or(0); }

bool PlayerOptions::has(std::string_view name) const {
    const auto* const entry = find(name);
    return entry != nullptr && values_[place(*entry)].has_value();
}

void PlayerOptions::step(const Entry& entry, bool forward) {
    const auto now = get(entry.name);
    if (entry.choices.empty()) {
        if (entry.high <= entry.low) return;
        const int number = to_number(now).value_or(entry.low);
        const int next = forward ? (number / entry.step + 1) * entry.step : (number + entry.step - 1) / entry.step * entry.step - entry.step;
        set_number(entry.name, std::clamp(next, entry.low, entry.high));
        return;
    }
    const auto count = entry.choices.size();
    auto at = static_cast<std::size_t>(std::ranges::find(entry.choices, now) - entry.choices.begin());
    if (at == count) {      // a number from the command line that the menu does not offer: to its neighbour
        const int number = to_number(now).value_or(0);
        at = 0U;
        while (at < count && to_number(entry.choices[at]).value_or(0) < number) ++at;
        if (forward) at = (at + count - 1U) % count;
        else at %= count;
    }
    (void)set(entry.name, entry.choices[(at + (forward ? 1U : count - 1U)) % count]);
}

void PlayerOptions::add(const PlayerOptions& others) {
    for (std::size_t i = 0U; i < values_.size(); ++i)
        if (others.values_[i]) values_[i] = others.values_[i];
}

void PlayerOptions::bind(Action action, int code) {
    const auto wanted = static_cast<std::size_t>(action);
    const bool button = kBindings[wanted].group == Group::gamepad;
    for (std::size_t i = 0U; i < kActions; ++i)
        if (i != wanted && code != kNone && codes_[i] == code && (kBindings[i].group == Group::gamepad) == button) codes_[i] = codes_[wanted];
    codes_[wanted] = code;
}

void PlayerOptions::bind_as_usual(Group group) {
    for (const auto& binding : kBindings)
        if (binding.group == group && binding.usual == kNone) codes_[static_cast<std::size_t>(binding.action)] = kNone;
    for (const auto& binding : kBindings)
        if (binding.group == group && binding.usual != kNone) bind(binding.action, binding.usual);
}

void PlayerOptions::read(std::istream& in) {
    for (std::string line; std::getline(in, line);) {
        const std::string_view text = line;
        const auto equals = text.find('=');
        if (equals == std::string_view::npos) continue;
        const auto name = trimmed(text.substr(0U, equals)), value = trimmed(text.substr(equals + 1U));
        if (!name.starts_with("key.")) {
            (void)set(name, value);
            continue;
        }
        const auto at = std::ranges::find(kBindings, name.substr(4U), &Binding::name);
        const auto code = to_number(value);
        if (at != kBindings.end() && code && *code >= kNone && *code < 512) codes_[static_cast<std::size_t>(at->action)] = *code;
    }
}

void PlayerOptions::write(std::ostream& out) const {
    for (std::size_t i = 0U; i < values_.size(); ++i)
        if (values_[i] && *values_[i] != kEntries[i].usual) out << kEntries[i].name << " = " << *values_[i] << '\n';
    for (std::size_t i = 0U; i < kActions; ++i)
        if (codes_[i] != kBindings[i].usual) out << "key." << kBindings[i].name << " = " << codes_[i] << '\n';
}

}  // namespace mslug2::runtime
