#include "mslug2/runtime/mod_menu.h"

#include "mslug2/runtime/host_text.h"

#include <algorithm>
#include <string_view>
#include <utility>

namespace mslug2::runtime {

namespace {

constexpr std::size_t kShown = 8U;          // rows at once
constexpr std::size_t kColumns = 32U;       // letters in a line
constexpr int kTop = 42, kLine = 14;        // where the first row is, and how far apart they are
constexpr std::uint32_t kGold = 0xFFCB46U, kInk = 0x07122AU, kWhite = 0xFFF9DEU, kDim = 0xA9BDD2U, kEdge = 0x6185A5U, kMark = 0x38567BU;

}  // namespace

void ModMenu::open(std::vector<ModInfo> mods, const std::vector<std::string>& active, std::vector<Switch> switches) {
    switches_ = std::move(switches);
    switched_ = switches_;
    mods_ = std::move(mods);
    chosen_.clear();
    for (const auto& id : active)
        if (std::ranges::find(mods_, id, &ModInfo::id) != mods_.end()) chosen_.push_back(id);
    before_ = active;
    cursor_ = 0U;
    previous_ = 0xFFU;
    tapped_ = false;
    open_ = true;
}

void ModMenu::tap(int x, int y) {
    const int row = y < kTop - 3 ? -1 : (y - kTop + 3) / kLine;
    if (!open_ || x < 28 || x >= 292 || row < 0 || row >= static_cast<int>(kShown) || first_row() + static_cast<std::size_t>(row) >= rows()) return;
    cursor_ = first_row() + static_cast<std::size_t>(row);
    tapped_ = true;
}

ModMenu::Result ModMenu::step(const hal::PadState& input) {
    if (!open_) return Result::closed;
    const auto keys = static_cast<std::uint8_t>(input.pads[0] | ((input.start_select & hal::kStart1) != 0U ? hal::kPadA : 0U) |
                                                ((input.start_select & hal::kSelect1) != 0U ? hal::kPadB : 0U));
    auto pressed = static_cast<std::uint8_t>(keys & ~previous_);
    previous_ = keys;
    if (tapped_) pressed = hal::kPadA;
    tapped_ = false;
    if ((pressed & hal::kPadB) != 0U || (rows() == 0U && (pressed & hal::kPadA) != 0U)) {
        open_ = false;
        return needs_restart() ? Result::apply : Result::closed;
    }
    if (rows() == 0U) return Result::open;
    if ((pressed & hal::kPadUp) != 0U) cursor_ = (cursor_ + rows() - 1U) % rows();
    if ((pressed & hal::kPadDown) != 0U) cursor_ = (cursor_ + 1U) % rows();
    if ((pressed & hal::kPadA) != 0U && cursor_ < switches_.size()) {
        switches_[cursor_].on = !switches_[cursor_].on;
    } else if ((pressed & hal::kPadA) != 0U) {
        const auto& id = mods_[cursor_ - switches_.size()].id;
        const auto found = std::ranges::find(chosen_, id);
        if (found == chosen_.end()) chosen_.push_back(id);
        else chosen_.erase(found);
    }
    return Result::open;
}

bool ModMenu::needs_restart() const {
    for (std::size_t i = 0U; i < switches_.size(); ++i)
        if (switches_[i].restarts && switches_[i].on != switched_[i].on) return true;
    return chosen_ != before_;
}

std::size_t ModMenu::first_row() const { return cursor_ >= kShown ? cursor_ - kShown + 1U : 0U; }

bool ModMenu::is_chosen(const std::string& id) const {
    for (const auto& other : chosen_)
        if (other == id) return true;
    return false;
}

void ModMenu::draw(hal::FrameBuffer& frame, hal::TileSource& tiles) const {
    draw_box(frame, 18, 14, 284, 196, 0x020711U);
    draw_box(frame, 20, 16, 280, 192, kEdge);
    draw_box(frame, 21, 17, 278, 190, kInk);
    draw_text(frame, tiles, 144, 24, "MODS", kGold);
    const bool changed = needs_restart();
    draw_text(frame, tiles, 32, 194, touch_ ? (changed ? "TAP: ON OR OFF. BACK RESTARTS." : "TAP: ON OR OFF") : changed ? "ENTER ON OR OFF   ESC RESTARTS" : "ENTER ON OR OFF   ESC BACK", kWhite);
    if (rows() == 0U) {
        draw_text(frame, tiles, 44, 80, "THERE ARE NO MODS YET.", kWhite);
        draw_text(frame, tiles, 44, 96, "THEY GO INTO THE FOLDER MODS.", kWhite);
        return;
    }
    const std::size_t top = first_row();
    for (std::size_t row = 0U; row < kShown && top + row < rows(); ++row) draw_row(frame, tiles, top + row, kTop + static_cast<int>(row) * kLine);
    // What the chosen one says about itself, broken between words.
    std::string_view text = cursor_ < switches_.size() ? switches_[cursor_].about : std::string_view(mods_[cursor_ - switches_.size()].about);
    for (int line = 0; line < 3 && !text.empty(); ++line) {
        std::size_t length = std::min(kColumns, text.size());
        const std::size_t space = text.rfind(' ', length);
        if (length < text.size() && space != std::string_view::npos && space != 0U) length = space;
        draw_text(frame, tiles, 32, 160 + line * 10, text.substr(0U, length), kGold);
        text.remove_prefix(length);
        while (text.starts_with(' ')) text.remove_prefix(1U);
    }
}

void ModMenu::draw_row(hal::FrameBuffer& frame, hal::TileSource& tiles, std::size_t number, int y) const {
    const bool own = number < switches_.size(), here = number == cursor_;
    const auto mod = number - switches_.size();
    const bool on = own ? switches_[number].on : is_chosen(mods_[mod].id);
    const std::string_view name = own ? switches_[number].name : std::string_view(mods_[mod].name);
    if (here) draw_box(frame, 28, y - 3, 264, 14, kMark);
    draw_text(frame, tiles, 32, y, on ? "ON" : "OFF", on ? kGold : kDim);
    draw_text(frame, tiles, 64, y, name.substr(0U, 27U), on || here ? kWhite : kDim);
}

}  // namespace mslug2::runtime
