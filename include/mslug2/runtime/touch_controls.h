#pragma once

// Controls on a touch screen: a stick on the left, shoot, jump and grenade on the right, coin, start and menu at the top. The
// platform says where the fingers are and draws what shapes() describes. All places are in pixels of the screen.

#include "mslug2/hal/input.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace mslug2::runtime {

struct TouchPoint {
    float x = 0.0F, y = 0.0F;
};

class TouchControls {
public:
    struct Area {
        float x = 0.0F, y = 0.0F, width = 0.0F, height = 0.0F;
    };
    // A round one if both halves are the same.
    struct Shape {
        TouchPoint middle{};
        float half_width = 0.0F, half_height = 0.0F;
        std::string_view label{};
        std::uint32_t color = 0U;       // 0x00RRGGBB
        bool pressed = false;
    };

    // At most two for the stick, the buttons and what is at the top.
    class Shapes {
    public:
        void push_back(const Shape& shape) { all_[count_++] = shape; }
        [[nodiscard]] const Shape* begin() const { return all_.data(); }
        [[nodiscard]] const Shape* end() const { return all_.data() + count_; }

    private:
        std::array<Shape, 8> all_{};
        std::size_t count_ = 0U;
    };

    // `area`: the part of the screen without a camera or a rounded corner in it.
    void set_screen(Area area, float pixels_per_inch);
    // While a menu is open there is only a button to go back. A finger elsewhere taps or swipes.
    void set_menu(bool open);

    void down(std::uint64_t finger, TouchPoint at);
    void move(std::uint64_t finger, TouchPoint at);
    void up(std::uint64_t finger, TouchPoint at);
    // All fingers are gone, whatever they did.
    void release();

    // Once per display period. What was pressed and let go since the last call counts as pressed, too.
    hal::PadState read();
    // Whether the menu button was tapped, where the menu was, and how many lines it was swiped (positive: down the list). Each once.
    bool take_button();
    std::optional<TouchPoint> take_tap();
    int take_swipe();

    [[nodiscard]] Shapes shapes() const;

private:
    static constexpr std::size_t kButtons = 3U, kPills = 3U;     // shoot, jump, grenade; menu, coin, start
    enum class Part : std::uint8_t { none, stick, buttons, pill, menu };
    struct Finger {
        std::uint64_t id = 0U;
        Part part = Part::none;
        TouchPoint at{}, from{};
        std::size_t pill = 0U;
        bool swiped = false;
        std::uint8_t pads = 0U;             // what it presses now
    };

    [[nodiscard]] std::uint8_t stick(TouchPoint at);
    [[nodiscard]] std::uint8_t buttons(TouchPoint at) const;
    [[nodiscard]] bool in_pill(std::size_t pill, TouchPoint at) const;
    void press(Finger& finger);
    [[nodiscard]] Finger* find(std::uint64_t id);

    Area area_{};
    float unit_ = 1.0F;                     // a button's radius; everything else follows from it
    TouchPoint stick_home_{}, stick_{};
    std::array<TouchPoint, kButtons> buttons_{};
    std::array<TouchPoint, kPills> pills_{};
    std::vector<Finger> fingers_{};
    hal::PadState since_{};                 // pressed since the last read()
    bool menu_open_ = false, button_ = false;
    std::optional<TouchPoint> tap_{};
    int swipe_ = 0;
};

}  // namespace mslug2::runtime
