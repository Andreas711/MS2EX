// The controls on a touch screen (include/mslug2/runtime/touch_controls.h) and the menu for machines without a keyboard.

#include "mslug2/runtime/touch_controls.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {

using namespace mslug2;
using runtime::TouchControls;
using runtime::TouchPoint;

int failures = 0;
#define CHECK(condition) \
    do { if (!(condition)) { ++failures; std::cerr << "touch_tests.cpp:" << __LINE__ << ": " << #condition << '\n'; } } while (false)

constexpr float kWidth = 2400.0F, kHeight = 1080.0F, kUnit = 108.0F;

TouchControls phone() {
    TouchControls controls;
    controls.set_screen({0.0F, 0.0F, kWidth, kHeight}, 420.0F);
    return controls;
}
TouchPoint place(const TouchControls& controls, std::string_view name) {
    for (const auto& shape : controls.shapes()) if (shape.label == name) return shape.middle;
    ++failures;
    std::cerr << "no " << name << '\n';
    return {};
}
TouchPoint stick(const TouchControls& controls) { return controls.shapes().begin()->middle; }

void test_buttons() {
    auto controls = phone();
    const auto shoot = place(controls, "SHOOT"), jump = place(controls, "JUMP"), bomb = place(controls, "BOMB");
    controls.down(1U, shoot);
    CHECK(controls.read().pads[0] == hal::kPadA && controls.read().pads[0] == hal::kPadA);
    controls.down(2U, jump);
    CHECK(controls.read().pads[0] == (hal::kPadA | hal::kPadB));
    controls.up(1U, shoot);
    CHECK(controls.read().pads[0] == hal::kPadB);
    controls.up(2U, jump);
    CHECK(controls.read().pads[0] == 0U);
    // One thumb between two of them, as for the Slug's own attack.
    controls.down(3U, {(shoot.x + jump.x) / 2.0F, (shoot.y + jump.y) / 2.0F});
    CHECK(controls.read().pads[0] == (hal::kPadA | hal::kPadB));
    // Sliding from one to another, and beside them.
    controls.move(3U, bomb);
    CHECK((controls.read().pads[0] & hal::kPadC) != 0U && controls.read().pads[0] == hal::kPadC);
    controls.move(3U, {bomb.x, bomb.y - 2.0F * kUnit});
    CHECK(controls.read().pads[0] == hal::kPadC);
    controls.move(3U, {bomb.x, bomb.y - 4.0F * kUnit});
    CHECK(controls.read().pads[0] == 0U);
    controls.up(3U, bomb);
    // A tap that is shorter than a display period, and one for each of the others.
    controls.down(4U, bomb);
    controls.up(4U, bomb);
    CHECK(controls.read().pads[0] == hal::kPadC && controls.read().pads[0] == 0U);
    const auto coin = place(controls, "COIN"), start = place(controls, "START"), menu = place(controls, "MENU");
    controls.down(5U, coin);
    controls.up(5U, coin);
    CHECK(controls.read().start_select == hal::kCoin1 && controls.read().start_select == 0U);
    controls.down(6U, start);
    CHECK(controls.read().start_select == hal::kStart1 && controls.read().start_select == hal::kStart1);
    controls.up(6U, start);
    CHECK(controls.read().start_select == 0U && !controls.take_button());
    controls.down(7U, menu);
    CHECK(!controls.take_button());
    controls.up(7U, menu);
    CHECK(controls.take_button() && !controls.take_button() && controls.read().pads[0] == 0U);
    // Whoever slides away from it did not mean it.
    controls.down(8U, menu);
    controls.up(8U, {menu.x + 500.0F, menu.y + 500.0F});
    CHECK(!controls.take_button());
}

void test_stick() {
    auto controls = phone();
    const auto home = stick(controls);
    constexpr std::uint8_t right = hal::kPadRight, down = hal::kPadDown, left = hal::kPadLeft, up = hal::kPadUp;
    controls.down(1U, home);
    CHECK(controls.read().pads[0] == 0U);
    const auto at = [&](double degrees, float far) {
        const double angle = degrees * 3.14159265358979 / 180.0;
        controls.move(1U, {home.x + far * static_cast<float>(std::cos(angle)), home.y + far * static_cast<float>(std::sin(angle))});
        return controls.read().pads[0];
    };
    CHECK(at(0.0, 0.4F * kUnit) == 0U);
    for (const auto& [middle, pads] : {std::pair{0.0, right}, std::pair{90.0, down}, std::pair{180.0, left}, std::pair{270.0, up}})
        CHECK(at(middle, 1.5F * kUnit) == pads && at(middle - 24.0, 1.5F * kUnit) == pads && at(middle + 24.0, 1.5F * kUnit) == pads);
    for (const auto& [middle, pads] : {std::pair{45.0, right | down}, std::pair{135.0, down | left}, std::pair{225.0, left | up}, std::pair{315.0, up | right}})
        CHECK(at(middle, 1.5F * kUnit) == pads && at(middle - 19.0, 1.5F * kUnit) == pads && at(middle + 19.0, 1.5F * kUnit) == pads);
    // A thumb that goes too far takes the stick along: a short way back turns round.
    CHECK(at(0.0, 5.0F * kUnit) == right && std::abs(stick(controls).x - (home.x + 2.8F * kUnit)) < 1.0F);
    CHECK(at(0.0, 2.2F * kUnit) == left);
    controls.up(1U, home);
    CHECK(controls.read().pads[0] == 0U && stick(controls).x == home.x);
    // Away from its place it begins under the thumb, but never where the buttons are.
    controls.down(2U, {home.x + 3.0F * kUnit, home.y - 3.0F * kUnit});
    CHECK(controls.read().pads[0] == 0U && stick(controls).x == home.x + 3.0F * kUnit);
    controls.down(3U, home);            // a second finger there does nothing
    CHECK(controls.read().pads[0] == 0U);
    controls.move(2U, {home.x + 2.0F * kUnit, home.y - 3.0F * kUnit});
    CHECK(controls.read().pads[0] == left);
    controls.down(4U, place(controls, "SHOOT"));
    CHECK(controls.read().pads[0] == (left | hal::kPadA));
    // Through the middle to the other side: never both at once, although both came since the last period.
    controls.move(2U, {home.x + 4.0F * kUnit, home.y - 3.0F * kUnit});
    CHECK(controls.read().pads[0] == (right | hal::kPadA));
    controls.release();
    CHECK(controls.read().pads[0] == 0U && stick(controls).x == home.x);
    // A flick.
    controls.down(5U, {home.x + 1.0F * kUnit, home.y});
    controls.up(5U, {home.x + 1.0F * kUnit, home.y});
    CHECK(controls.read().pads[0] == right && controls.read().pads[0] == 0U);
}

void test_menu_fingers() {
    auto controls = phone();
    const auto shoot = place(controls, "SHOOT");
    controls.down(1U, shoot);
    controls.set_menu(true);
    CHECK(controls.read().pads[0] == 0U);
    controls.up(1U, shoot);             // it was down before the menu
    CHECK(!controls.take_tap() && place(controls, "BACK").x > 0.0F);
    controls.down(2U, shoot);
    CHECK(controls.read().pads[0] == 0U && !controls.take_tap());
    controls.up(2U, {shoot.x + 3.0F, shoot.y});
    const auto tap = controls.take_tap();
    CHECK(tap && tap->x == shoot.x + 3.0F && !controls.take_tap() && controls.take_swipe() == 0);
    controls.down(3U, {1000.0F, 800.0F});
    controls.move(3U, {1000.0F, 800.0F - 3.0F * kUnit});
    controls.up(3U, {1000.0F, 800.0F - 3.0F * kUnit});
    CHECK(!controls.take_tap() && controls.take_swipe() == 3 && controls.take_swipe() == 0);
    controls.down(4U, {1000.0F, 400.0F});
    controls.move(4U, {1000.0F, 400.0F + 1.0F * kUnit});
    CHECK(controls.take_swipe() == -1);
    controls.down(5U, place(controls, "BACK"));
    controls.up(5U, place(controls, "BACK"));
    CHECK(controls.take_button());
    controls.set_menu(false);
    CHECK(place(controls, "SHOOT").x == shoot.x);
}

void test_screens() {
    // Everything is on the screen, whatever its shape, and nothing covers anything else.
    for (const auto& [width, height, inch] : {std::array{2400.0F, 1080.0F, 420.0F}, std::array{3120.0F, 1440.0F, 560.0F}, std::array{1280.0F, 720.0F, 320.0F}, std::array{2560.0F, 1600.0F, 320.0F},
                                             std::array{2048.0F, 1536.0F, 320.0F}, std::array{960.0F, 672.0F, 96.0F}, std::array{1080.0F, 2400.0F, 420.0F}}) {
        TouchControls controls;
        const TouchControls::Area area{100.0F, 20.0F, width - 100.0F, height - 20.0F};
        controls.set_screen(area, inch);
        const auto shapes = controls.shapes();
        for (const auto* one = shapes.begin(); one != shapes.end(); ++one) {
            CHECK(one->middle.x - one->half_width >= area.x && one->middle.x + one->half_width <= area.x + area.width);
            CHECK(one->middle.y - one->half_height >= area.y && one->middle.y + one->half_height <= area.y + area.height);
            for (const auto* other = one + 1; other != shapes.end(); ++other)
                if (!one->label.empty() || !other->label.empty())
                    CHECK(std::abs(one->middle.x - other->middle.x) >= one->half_width + other->half_width || std::abs(one->middle.y - other->middle.y) >= one->half_height + other->half_height ||
                          std::hypot(one->middle.x - other->middle.x, one->middle.y - other->middle.y) >= one->half_width + other->half_width);
        }
    }
}

}  // namespace

int main() {
    test_buttons();
    test_stick();
    test_menu_fingers();
    test_screens();
    if (failures == 0) std::cout << "touch_tests: all passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
