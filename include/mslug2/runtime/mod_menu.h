#pragma once

// The host's menu for switching mods on and off, and above them what this program itself can do differently from the original.
// The game stands still while it is open.

#include "mslug2/hal/input.h"
#include "mslug2/hal/video.h"
#include "mslug2/runtime/mods.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace mslug2::runtime {

class ModMenu {
public:
    enum class Result : std::uint8_t { open, closed, apply };
    // Something of this program's own, off in the accurate game.
    struct Switch {
        std::string_view name{}, about{};
        bool on = false;
        bool restarts = false;      // counts only when the game begins anew, like a mod
    };

    void open(std::vector<ModInfo> mods, const std::vector<std::string>& active, std::vector<Switch> switches = {});
    [[nodiscard]] bool is_open() const { return open_; }
    // One display period: up and down choose, A or Start switches, B or select closes. `apply` when it closes with a change that
    // needs a restart; the caller looks at the switches itself.
    Result step(const hal::PadState& input);
    void close() { open_ = false; }
    // A finger on the picture; the next step() switches the mod it points at.
    void tap(int x, int y);
    // For fingers instead of keys: only the words at the bottom differ.
    void set_touch(bool touch) { touch_ = touch; }
    void draw(hal::FrameBuffer& frame, hal::TileSource& tiles) const;
    // The chosen ones, in the order in which they are applied: as they were switched on.
    [[nodiscard]] const std::vector<std::string>& chosen() const { return chosen_; }
    [[nodiscard]] bool is_on(std::size_t number) const { return number < switches_.size() && switches_[number].on; }

private:
    [[nodiscard]] std::size_t rows() const { return switches_.size() + mods_.size(); }
    [[nodiscard]] std::size_t first_row() const;
    [[nodiscard]] bool needs_restart() const;
    [[nodiscard]] bool is_chosen(const std::string& id) const;
    void draw_row(hal::FrameBuffer& frame, hal::TileSource& tiles, std::size_t number, int y) const;

    std::vector<Switch> switches_{};    // the first rows
    std::vector<Switch> switched_;      // as they were when the menu opened
    std::vector<ModInfo> mods_{};
    std::vector<std::string> chosen_{}, before_{};
    std::size_t cursor_ = 0U;
    std::uint8_t previous_ = 0xFFU;     // nothing counts as pressed that was down when the menu opened
    bool open_ = false, tapped_ = false, touch_ = false;
};

}  // namespace mslug2::runtime
