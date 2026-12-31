#pragma once

// The host's own menu: what the function keys do, and every choice of the player (player_options.h). The game stands still while it
// is open.

#include "mslug2/hal/input.h"
#include "mslug2/hal/storage.h"
#include "mslug2/hal/video.h"
#include "mslug2/runtime/player_options.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mslug2::runtime {

class GameMenu {
public:
    // changed: changed() says what. file: ask for the one of wanted_file(). The others close the menu.
    enum class Choice : std::uint8_t { nothing, changed, file, go_on, missions, restart, mods, online, quit };
    // What happened since the last period, as it is and not as a pad: `back` is Escape, `key` and `button` count while one is wanted.
    struct Keys {
        std::string text{};
        bool erase = false, enter = false, back = false;
        int key = PlayerOptions::kNone, button = PlayerOptions::kNone;
    };
    using CodeName = std::function<std::string(bool button, int code)>;     // what a key or a gamepad's button is called

    void set_names(CodeName names) { names_ = std::move(names); }
    void set_phone(bool phone) { phone_ = phone; }      // without what a phone does not have
    void set_touch(bool touch) { touch_ = touch; }      // for fingers instead of keys: only words differ

    // `options` is changed while the menu is open.
    void open(PlayerOptions& options);
    void close() { options_ = nullptr; }
    [[nodiscard]] bool is_open() const { return options_ != nullptr; }
    // One display period: up and down choose, left and right change, A or Start takes, B or select goes back.
    Choice step(const hal::PadState& input, const Keys& keys);
    Choice step(const hal::PadState& input) { return step(input, Keys{}); }
    // A finger on the picture; the next step() takes the line it points at.
    void tap(int x, int y);
    void draw(hal::FrameBuffer& frame, hal::TileSource& tiles) const;

    // The options that the last step changed; none: keys.
    [[nodiscard]] const std::vector<std::string_view>& changed() const { return changed_; }
    [[nodiscard]] std::string_view wanted_file() const { return wanted_file_; }
    [[nodiscard]] bool wants_text() const { return is_open() && text_of_ != nullptr; }
    [[nodiscard]] bool wants_code() const { return is_open() && binding_ != nullptr; }
    // In the place of what is said about the chosen line, until another one is chosen.
    void say(std::string text) { said_ = std::move(text); }

private:
    enum class Page : std::uint8_t { main, options, picture, sound, game, player_1, player_2, player_3, player_4, program, gamepad, files, online };
    struct Line {
        std::string_view label{}, about{};
        Choice choice = Choice::nothing;
        std::optional<Page> page{};
        const PlayerOptions::Entry* entry = nullptr;
        const PlayerOptions::Binding* binding = nullptr;
        bool as_usual = false;
    };
    [[nodiscard]] std::vector<Line> lines() const;
    [[nodiscard]] static std::string_view title(Page page);
    [[nodiscard]] std::string value(const Line& line) const;
    [[nodiscard]] static bool steps(const Line& line);
    [[nodiscard]] std::size_t first_line() const;
    void go_to(Page page);
    Choice go_back();
    Choice take(const Line& line);
    Choice change(const PlayerOptions::Entry& entry, bool forward);
    Choice type(const Keys& keys);
    Choice take_code(const Keys& keys);
    void make_as_usual();
    void draw_line(hal::FrameBuffer& frame, hal::TileSource& tiles, const Line& line, int y, bool here) const;
    void draw_typing(hal::FrameBuffer& frame, hal::TileSource& tiles) const;

    PlayerOptions* options_ = nullptr;
    CodeName names_{};
    Page page_ = Page::main;
    std::size_t cursor_ = 0U;
    std::vector<std::size_t> way_{};            // the cursors of the pages before this one
    const PlayerOptions::Entry* text_of_ = nullptr;
    const PlayerOptions::Binding* binding_ = nullptr;
    std::string typed_{}, said_{};
    std::vector<std::string_view> changed_{};
    std::string_view wanted_file_{};
    std::uint8_t previous_ = 0xFFU;     // nothing counts as pressed that was down when the menu opened
    unsigned held_ = 0U;                // periods that a direction has been down
    unsigned time_ = 0U;
    int tapped_ = 0;                    // 1: the chosen line, or its next choice; -1: the choice before
    bool phone_ = false, touch_ = false;
};

}  // namespace mslug2::runtime
