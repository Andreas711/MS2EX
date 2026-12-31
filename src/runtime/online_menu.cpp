#include "mslug2/runtime/online_menu.h"

#include "mslug2/runtime/host_text.h"

#include <algorithm>
#include <array>
#include <string_view>
#include <utility>

namespace mslug2::runtime {

namespace {

constexpr std::array<std::string_view, 3> kChoices{"HOST A GAME: PLAYER 1", "JOIN A GAME: PLAYER 2", "BACK"};
constexpr std::size_t kLongest = 60U, kColumns = 31U;
constexpr int kTop = 76, kLine = 18;        // where the first choice is, and how far apart they are
constexpr std::uint32_t kGold = 0xFFCB46U, kInk = 0x07122AU, kWhite = 0xFFF9DEU, kEdge = 0x6185A5U, kDim = 0xA9BDD2U, kMark = 0x38567BU;

}  // namespace

void OnlineMenu::open(std::string address) {
    address_ = std::move(address);
    page_ = Page::choice;
    cursor_ = 0U;
    previous_ = 0xFFU;
    tapped_ = false;
    open_ = true;
}

void OnlineMenu::tap(int x, int y) {
    if (!open_ || x < 28 || x >= 292) return;
    if (page_ == Page::message) tapped_ = true;
    if (page_ != Page::choice || y < kTop - 4 || y >= kTop - 4 + kLine * static_cast<int>(kChoices.size())) return;
    cursor_ = static_cast<std::size_t>((y - kTop + 4) / kLine);
    tapped_ = true;
}

void OnlineMenu::say(std::vector<std::string> lines, bool busy) {
    lines_ = std::move(lines);
    page_ = busy ? Page::busy : Page::message;
}

OnlineMenu::Result OnlineMenu::step(const hal::PadState& input, const Keys& keys) {
    if (!open_) return Result::closed;
    ++time_;
    const auto pads = static_cast<std::uint8_t>(input.pads[0] | ((input.start_select & hal::kStart1) != 0U ? hal::kPadA : 0U) |
                                                ((input.start_select & hal::kSelect1) != 0U ? hal::kPadB : 0U));
    auto pressed = static_cast<std::uint8_t>(pads & ~previous_);
    previous_ = pads;
    if (tapped_) pressed = hal::kPadA;
    tapped_ = false;
    const bool forward = (pressed & hal::kPadA) != 0U, back = keys.back || (pressed & hal::kPadB) != 0U;
    switch (page_) {
    case Page::choice:
        if ((pressed & hal::kPadUp) != 0U) cursor_ = (cursor_ + kChoices.size() - 1U) % kChoices.size();
        if ((pressed & hal::kPadDown) != 0U) cursor_ = (cursor_ + 1U) % kChoices.size();
        if (back || (forward && cursor_ == 2U)) {
            open_ = false;
            return Result::closed;
        }
        if (forward && cursor_ == 0U) return Result::host;
        if (forward) page_ = Page::address;
        return Result::nothing;
    case Page::address:
        // The letters on the keys that are buttons elsewhere are only letters here.
        for (const char letter : keys.text)
            if (letter > ' ' && letter < 0x7F && address_.size() < kLongest) address_.push_back(letter);
        if (keys.erase && !address_.empty()) address_.pop_back();
        if (keys.back) page_ = Page::choice;
        else if (keys.enter && !address_.empty()) return Result::join;
        return Result::nothing;
    case Page::busy:
        if (!back) return Result::nothing;
        page_ = Page::choice;
        return Result::cancel;
    case Page::message:
        if (back || forward) page_ = Page::choice;
        return Result::nothing;
    }
    return Result::nothing;
}

void OnlineMenu::draw(hal::FrameBuffer& frame, hal::TileSource& tiles) const {
    const int up = touch_ && page_ == Page::address ? 38 : 0;       // the keyboard on the screen covers more than its lower half
    draw_box(frame, 18, 38 - up, 284, 148, 0x020711U);
    draw_box(frame, 20, 40 - up, 280, 144, kEdge);
    draw_box(frame, 21, 41 - up, 278, 142, kInk);
    draw_text(frame, tiles, 136, 48 - up, "ONLINE", kGold);
    if (page_ == Page::choice) {
        for (std::size_t i = 0U; i < kChoices.size(); ++i) {
            const int y = kTop + static_cast<int>(i) * kLine;
            if (i == cursor_) draw_box(frame, 28, y - 4, 264, 16, kMark);
            draw_text(frame, tiles, 40, y, kChoices[i], i == cursor_ ? kWhite : kDim);
        }
        draw_text(frame, tiles, 32, 168, touch_ ? "TAP TO CHOOSE" : "ENTER CHOOSES   ESC BACK", kWhite);
    } else if (page_ == Page::address) {
        draw_text(frame, tiles, 32, 72 - up, "TYPE THE HOST'S ADDRESS:", kWhite);
        draw_box(frame, 28, 88 - up, 264, 28, kMark);
        const std::string_view text = address_;
        draw_text(frame, tiles, 32, 92 - up, text.substr(0U, kColumns), kGold);
        if (text.size() > kColumns) draw_text(frame, tiles, 32, 104 - up, text.substr(kColumns), kGold);
        const auto end = static_cast<int>(text.size()), columns = static_cast<int>(kColumns);
        if (time_ / 16U % 2U == 0U) draw_box(frame, 32 + end % columns * 8, 99 - up + end / columns * 12, 7, 2, kWhite);
        draw_text(frame, tiles, 32, 128 - up, "FOR EXAMPLE 192.168.1.20", kDim);
        draw_text(frame, tiles, 32, 168 - up, touch_ ? "THE KEYBOARD'S ENTER CONNECTS" : "ENTER CONNECTS    ESC BACK", kWhite);
    } else {
        int y = 72;
        for (const std::string_view line : lines_) {
            for (std::size_t at = 0U; at == 0U || at < line.size(); at += kColumns + 1U, y += 12)
                draw_text(frame, tiles, 32, y, line.substr(at, kColumns + 1U), kWhite);
        }
        draw_text(frame, tiles, 32, 168, touch_ ? (page_ == Page::busy ? "BACK CANCELS" : "TAP TO GO BACK") : page_ == Page::busy ? "ESC CANCELS" : "ESC BACK", kWhite);
    }
}

}  // namespace mslug2::runtime
