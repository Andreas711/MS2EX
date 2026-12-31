#pragma once

// The host's menu for a game over the network. The game stands still while it is open.

#include "mslug2/hal/input.h"
#include "mslug2/hal/storage.h"
#include "mslug2/hal/video.h"

#include <cstdint>
#include <string>
#include <vector>

namespace mslug2::runtime {

class OnlineMenu {
public:
    // What was typed since the last period.
    struct Keys {
        std::string text{};
        bool erase = false, enter = false, back = false;
    };
    enum class Result : std::uint8_t { nothing, host, join, cancel, closed };

    void open(std::string address);
    // Shows this instead of the choices: until somebody has come (`busy`: going back cancels), or what went wrong.
    void say(std::vector<std::string> lines, bool busy);
    void close() { open_ = false; }
    [[nodiscard]] bool is_open() const { return open_; }
    [[nodiscard]] bool wants_text() const { return open_ && page_ == Page::address; }
    [[nodiscard]] const std::string& address() const { return address_; }

    // One display period.
    Result step(const hal::PadState& input, const Keys& keys);
    void draw(hal::FrameBuffer& frame, hal::TileSource& tiles) const;
    // A finger on the picture; the next step() takes the line it points at.
    void tap(int x, int y);
    // For fingers instead of keys: other words at the bottom, and the address stands above the keyboard on the screen.
    void set_touch(bool touch) { touch_ = touch; }

private:
    enum class Page : std::uint8_t { choice, address, busy, message };
    std::string address_{};
    std::vector<std::string> lines_{};
    Page page_ = Page::choice;
    std::size_t cursor_ = 0U;
    std::uint8_t previous_ = 0xFFU;
    unsigned time_ = 0U;
    bool open_ = false, tapped_ = false, touch_ = false;
};

}  // namespace mslug2::runtime
