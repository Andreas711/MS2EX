#pragma once

// What the player chose in the menu (game_menu.h), under the names of the command line's options, and which keys and buttons do
// what. Kept as lines "name = value"; what is as usual is not written.

#include <array>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace mslug2::runtime {

class PlayerOptions {
public:
    enum class Page : std::uint8_t { picture, sound, game, gamepad, files, online, hidden };
    enum class Counts : std::uint8_t { now, next_game, next_program };
    enum class Kind : std::uint8_t { choice, number, text, file, folder };
    struct Entry {
        std::string_view name, label, about, usual;
        Page page = Page::hidden;
        Kind kind = Kind::choice;
        std::span<const std::string_view> choices{};    // of a number: the ones the menu offers; none: every `step`
        int low = 0, high = 0, step = 1;
        Counts counts = Counts::now;
        bool on_a_phone = true;
    };
    static std::span<const Entry> entries();
    static const Entry* find(std::string_view name);

    // False, and nothing changes, for another name or value.
    bool set(std::string_view name, std::string_view value);
    void set_number(std::string_view name, int value) { (void)set(name, std::to_string(value)); }
    void set_on(std::string_view name, bool on) { (void)set(name, on ? "on" : "off"); }
    // The usual one if none was set.
    [[nodiscard]] std::string_view get(std::string_view name) const;
    [[nodiscard]] bool is_on(std::string_view name) const { return get(name) == "on"; }
    [[nodiscard]] int number(std::string_view name) const;      // 0 for a word
    [[nodiscard]] bool has(std::string_view name) const;        // set, and be it to the usual one
    // The next choice or the one before it; the last is followed by the first. A number ends at its limits.
    void step(const Entry& entry, bool forward);
    // Everything that was set there is set here, too, but for the keys.
    void add(const PlayerOptions& others);

    // --- Keys and buttons ---
    // Keys are numbered as USB keyboards do it (and SDL's scancodes), buttons as SDL's gamepad buttons; then the two triggers.
    static constexpr int kNone = -1, kLeftTrigger = 100, kRightTrigger = 101;
    enum class Action : std::uint8_t {
        up, down, left, right, shoot, jump, grenade, button_d, start, coin, select,
        up_2, down_2, left_2, right_2, shoot_2, jump_2, grenade_2, button_d_2, start_2,
        up_3, down_3, left_3, right_3, shoot_3, jump_3, grenade_3, button_d_3, start_3,
        up_4, down_4, left_4, right_4, shoot_4, jump_4, grenade_4, button_d_4, start_4,
        missions, slowdown, mods, restart, capture, smooth, online, wide, full_screen, sound,
        pad_shoot, pad_jump, pad_grenade, pad_button_d, pad_start, pad_coin, pad_menu,
        count
    };
    enum class Group : std::uint8_t { player_1, player_2, player_3, player_4, program, gamepad };
    struct Binding {
        Action action;
        Group group;
        std::string_view name, label;
        int usual;
    };
    static constexpr std::size_t kActions = static_cast<std::size_t>(Action::count);
    static std::span<const Binding, kActions> bindings();       // in the order of Action
    [[nodiscard]] int code(Action action) const { return codes_[static_cast<std::size_t>(action)]; }
    // A key does one thing only: what it did before gets the key that `action` had.
    void bind(Action action, int code);
    void bind_as_usual(Group group);
    void take_keys(const PlayerOptions& from) { codes_ = from.codes_; }

    // Lines it does not know are left out.
    void read(std::istream& in);
    void write(std::ostream& out) const;

    PlayerOptions();

private:
    std::vector<std::optional<std::string>> values_;            // in the order of entries()
    std::array<int, kActions> codes_{};
};

}  // namespace mslug2::runtime
