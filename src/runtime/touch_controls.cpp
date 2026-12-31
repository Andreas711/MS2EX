#include "mslug2/runtime/touch_controls.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace mslug2::runtime {

namespace {

// All lengths in units of a button's radius, which is a tenth of the screen's height, but no more than what a thumb needs.
constexpr float kLargestInch = 0.32F;
constexpr float kStickRadius = 1.9F, kStickDead = 0.45F, kStickReach = 2.2F;
constexpr float kButtonReach = 1.28F;       // a thumb between two buttons presses both
constexpr float kButtonMiss = 2.4F;         // beside them it presses the nearest one
constexpr float kPillWidth = 1.05F, kPillHeight = 0.42F, kPillReach = 0.35F;
constexpr float kSwipe = 0.8F;
// tan of half the angle of up, down, left and right: 50 degrees each. The diagonals share the rest.
constexpr float kStraight = 0.4663F;

constexpr std::array<std::uint8_t, 3> kBits{hal::kPadA, hal::kPadB, hal::kPadC};
constexpr std::array<std::string_view, 3> kNames{"SHOOT", "JUMP", "BOMB"};
constexpr std::array<std::uint32_t, 3> kColors{0xE8443AU, 0xF2C230U, 0x46B450U};     // of the arcade machine's A, B and C
constexpr std::array<std::string_view, 3> kPillNames{"MENU", "COIN", "START"};
constexpr std::uint32_t kPlain = 0xDCE6F0U;

float distance(TouchPoint a, TouchPoint b) { return std::hypot(a.x - b.x, a.y - b.y); }

}  // namespace

void TouchControls::set_screen(Area area, float pixels_per_inch) {
    if (area.width == area_.width && area.height == area_.height && area.x == area_.x && area.y == area_.y) return;
    area_ = area;
    unit_ = std::max(1.0F, std::min(area.width, area.height) * 0.1F);
    if (pixels_per_inch > 0.0F) unit_ = std::min(unit_, pixels_per_inch * kLargestInch);
    const float right = area.x + area.width, bottom = area.y + area.height;
    stick_home_ = stick_ = {area.x + 2.3F * unit_, bottom - 2.5F * unit_};
    buttons_ = {{{right - 3.75F * unit_, bottom - 1.5F * unit_}, {right - 1.4F * unit_, bottom - 2.0F * unit_}, {right - 2.9F * unit_, bottom - 3.8F * unit_}}};
    const float top = area.y + 0.75F * unit_;
    pills_ = {{{area.x + 1.3F * unit_, top}, {right - 3.7F * unit_, top}, {right - 1.3F * unit_, top}}};
    release();
}

void TouchControls::set_menu(bool open) {
    if (open == menu_open_) return;
    menu_open_ = open;
    // A finger that is still down has to be lifted first: it opened or closed the menu.
    release();
    tap_.reset();
    swipe_ = 0;
}

TouchControls::Finger* TouchControls::find(std::uint64_t id) {
    const auto found = std::ranges::find(fingers_, id, &Finger::id);
    return found != fingers_.end() ? &*found : nullptr;
}

std::uint8_t TouchControls::stick(TouchPoint at) {
    float x = at.x - stick_.x, y = at.y - stick_.y;
    const float length = std::hypot(x, y), reach = kStickReach * unit_;
    // The stick comes along with a thumb that goes farther, so that turning round is never far.
    if (length > reach) {
        stick_ = {at.x - x * reach / length, at.y - y * reach / length};
        x = at.x - stick_.x;
        y = at.y - stick_.y;
    }
    if (length < kStickDead * unit_) return 0U;
    std::uint8_t pads = 0U;
    if (std::abs(x) > std::abs(y) * kStraight) pads |= x < 0.0F ? hal::kPadLeft : hal::kPadRight;
    if (std::abs(y) > std::abs(x) * kStraight) pads |= y < 0.0F ? hal::kPadUp : hal::kPadDown;
    return pads;
}

std::uint8_t TouchControls::buttons(TouchPoint at) const {
    std::uint8_t pads = 0U;
    std::size_t nearest = 0U;
    for (std::size_t i = 0U; i < kButtons; ++i) {
        if (distance(at, buttons_[i]) <= kButtonReach * unit_) pads |= kBits[i];
        if (distance(at, buttons_[i]) < distance(at, buttons_[nearest])) nearest = i;
    }
    if (pads == 0U && distance(at, buttons_[nearest]) <= kButtonMiss * unit_) pads = kBits[nearest];
    return pads;
}

bool TouchControls::in_pill(std::size_t pill, TouchPoint at) const {
    return std::abs(at.x - pills_[pill].x) <= (kPillWidth + kPillReach / 2.0F) * unit_ && std::abs(at.y - pills_[pill].y) <= (kPillHeight + kPillReach) * unit_;
}

void TouchControls::press(Finger& finger) {
    finger.pads = finger.part == Part::stick ? stick(finger.at) : finger.part == Part::buttons ? buttons(finger.at) : std::uint8_t{0U};
    // Of a stick only where it is counts: on its way from left to right it was never both. A button counts however short it was.
    if (finger.part == Part::buttons) since_.pads[0] |= finger.pads;
}

void TouchControls::down(std::uint64_t id, TouchPoint at) {
    if (find(id) != nullptr) return;
    Finger finger{.id = id, .part = menu_open_ ? Part::menu : Part::none, .at = at, .from = at};
    for (std::size_t pill = 0U; pill < (menu_open_ ? 1U : kPills); ++pill)
        if (in_pill(pill, at)) {
            finger.part = Part::pill;
            finger.pill = pill;
        }
    if (finger.part == Part::none) {
        const bool steered = std::ranges::any_of(fingers_, [](const Finger& other) { return other.part == Part::stick; });
        if (buttons(at) != 0U) {
            finger.part = Part::buttons;
        } else if (!steered && at.x < area_.x + area_.width * 0.45F) {
            finger.part = Part::stick;
            // It begins where the thumb comes down, if that is away from its place.
            stick_ = distance(at, stick_home_) <= kStickRadius * unit_ ? stick_home_ : at;
        } else if (at.x > area_.x + area_.width * 0.55F) {
            finger.part = Part::buttons;        // it may slide onto one
        }
    }
    if (finger.part == Part::pill && finger.pill == 1U) since_.start_select |= hal::kCoin1;
    if (finger.part == Part::pill && finger.pill == 2U) since_.start_select |= hal::kStart1;
    press(finger);
    // A flick of the stick counts as well.
    if (finger.part == Part::stick) since_.pads[0] |= finger.pads;
    fingers_.push_back(finger);
}

void TouchControls::move(std::uint64_t id, TouchPoint at) {
    auto* const finger = find(id);
    if (finger == nullptr) return;
    finger->at = at;
    if (finger->part == Part::menu) {
        // The list follows the finger: going up shows what is farther down.
        for (const float step = kSwipe * unit_; std::abs(at.y - finger->from.y) >= step; finger->swiped = true) {
            swipe_ += at.y < finger->from.y ? 1 : -1;
            finger->from.y += at.y < finger->from.y ? -step : step;
        }
        return;
    }
    press(*finger);
}

void TouchControls::up(std::uint64_t id, TouchPoint at) {
    auto* const finger = find(id);
    if (finger == nullptr) return;
    if (finger->part == Part::menu && !finger->swiped) tap_ = at;
    if (finger->part == Part::pill && finger->pill == 0U && in_pill(0U, at)) button_ = true;
    if (finger->part == Part::stick) stick_ = stick_home_;
    fingers_.erase(fingers_.begin() + (finger - fingers_.data()));
}

void TouchControls::release() {
    fingers_.clear();
    stick_ = stick_home_;
    since_ = {};
}

hal::PadState TouchControls::read() {
    auto pads = since_;
    since_ = {};
    bool steered = false;
    for (const auto& finger : fingers_) {
        // The flick was a moment ago: where the stick is now counts more.
        if (finger.part == Part::stick) steered = true;
        if (finger.part == Part::pill && finger.pill == 1U) pads.start_select |= hal::kCoin1;
        if (finger.part == Part::pill && finger.pill == 2U) pads.start_select |= hal::kStart1;
    }
    constexpr std::uint8_t directions = hal::kPadUp | hal::kPadDown | hal::kPadLeft | hal::kPadRight;
    if (steered) pads.pads[0] = static_cast<std::uint8_t>(pads.pads[0] & ~directions);
    for (const auto& finger : fingers_) pads.pads[0] |= finger.pads;
    pads.pads[0] = hal::without_opposites(pads.pads[0]);
    return pads;
}

bool TouchControls::take_button() { return std::exchange(button_, false); }
std::optional<TouchPoint> TouchControls::take_tap() { return std::exchange(tap_, std::nullopt); }
int TouchControls::take_swipe() { return std::exchange(swipe_, 0); }

TouchControls::Shapes TouchControls::shapes() const {
    Shapes shapes;
    std::uint8_t pressed = 0U;
    std::array<bool, kPills> pills{};
    for (const auto& finger : fingers_) {
        pressed |= finger.pads;
        if (finger.part == Part::pill) pills[finger.pill] = true;
    }
    const auto pill = [&](std::size_t number, std::string_view name) {
        shapes.push_back({pills_[number], kPillWidth * unit_, kPillHeight * unit_, name, kPlain, pills[number]});
    };
    if (menu_open_) {
        pill(0U, "BACK");
        return shapes;
    }
    // The stick: the ground it moves on, and its knob in one of nine places.
    const float radius = kStickRadius * unit_, knob = 0.85F * unit_;
    const auto way = [&](std::uint8_t less, std::uint8_t more) { return (pressed & less) != 0U ? -1.0F : (pressed & more) != 0U ? 1.0F : 0.0F; };
    const float x = way(hal::kPadLeft, hal::kPadRight), y = way(hal::kPadUp, hal::kPadDown), far = (radius - knob) * (x != 0.0F && y != 0.0F ? 0.7071F : 1.0F);
    shapes.push_back({stick_, radius, radius, "", kPlain, false});
    shapes.push_back({{stick_.x + x * far, stick_.y + y * far}, knob, knob, "", kPlain, x != 0.0F || y != 0.0F});
    for (std::size_t i = 0U; i < kButtons; ++i) shapes.push_back({buttons_[i], unit_, unit_, kNames[i], kColors[i], (pressed & kBits[i]) != 0U});
    for (std::size_t i = 0U; i < kPills; ++i) pill(i, kPillNames[i]);
    return shapes;
}

}  // namespace mslug2::runtime
