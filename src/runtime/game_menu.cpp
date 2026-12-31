#include "mslug2/runtime/game_menu.h"

#include "mslug2/runtime/host_text.h"

#include <algorithm>
#include <utility>

namespace mslug2::runtime {

namespace {

constexpr std::uint32_t kGold = 0xFFCB46U, kInk = 0x07122AU, kWhite = 0xFFF9DEU, kDim = 0xA9BDD2U, kEdge = 0x6185A5U, kMark = 0x38567BU;
constexpr int kTop = 36, kLine = 15, kLeft = 28, kWidth = 264;
constexpr int kText = 36, kValueEnd = 276;      // where the words begin, and where a choice ends
constexpr std::size_t kShown = 9U;              // lines at once
constexpr std::size_t kColumns = 31U;           // letters in a line of text
constexpr std::size_t kValueColumns = 12U;
constexpr unsigned kRepeatAfter = 24U, kRepeatEvery = 4U;

// What fits, broken between words.
std::string_view take_line(std::string_view& text) {
    std::size_t length = std::min(kColumns, text.size());
    if (const auto space = text.rfind(' ', length); length < text.size() && space != std::string_view::npos && space != 0U) length = space;
    const auto line = text.substr(0U, length);
    text.remove_prefix(length);
    while (text.starts_with(' ')) text.remove_prefix(1U);
    return line;
}

std::string_view file_name(std::string_view path) {
    while (path.size() > 1U && (path.ends_with('/') || path.ends_with('\\'))) path.remove_suffix(1U);
    const auto slash = path.find_last_of("/\\");
    return slash == std::string_view::npos ? path : path.substr(slash + 1U);
}

}  // namespace

void GameMenu::open(PlayerOptions& options) {
    options_ = &options;
    way_.clear();
    text_of_ = nullptr;
    binding_ = nullptr;
    go_to(Page::main);
}

void GameMenu::go_to(Page page) {
    page_ = page;
    cursor_ = 0U;
    previous_ = 0xFFU;
    held_ = 0U;
    tapped_ = 0;
    said_.clear();
}

std::string_view GameMenu::title(Page page) {
    switch (page) {
    case Page::main: return "MS2EX";
    case Page::options: return "OPTIONS";
    case Page::picture: return "PICTURE";
    case Page::sound: return "SOUND";
    case Page::game: return "GAME";
    case Page::player_1: return "KEYS OF PLAYER 1";
    case Page::player_2: return "KEYS OF PLAYER 2";
    case Page::player_3: return "KEYS OF PLAYER 3";
    case Page::player_4: return "KEYS OF PLAYER 4";
    case Page::program: return "OTHER KEYS";
    case Page::gamepad: return "GAMEPAD";
    case Page::files: return "SCORES AND FILES";
    case Page::online: return "ONLINE";
    }
    return {};
}

std::vector<GameMenu::Line> GameMenu::lines() const {
    std::vector<Line> out;
    const auto options = [&](PlayerOptions::Page page) {
        for (const auto& entry : PlayerOptions::entries())
            if (entry.page == page && (entry.on_a_phone || !phone_)) out.push_back({.label = entry.label, .about = entry.about, .entry = &entry});
    };
    const auto bindings = [&](PlayerOptions::Group group) {
        for (const auto& binding : PlayerOptions::bindings())
            if (binding.group == group) out.push_back({.label = binding.label, .binding = &binding});
        out.push_back({.label = "ALL AS USUAL", .as_usual = true});
    };
    switch (page_) {
    case Page::main:
        out.push_back({.label = "CONTINUE", .choice = Choice::go_on});
        out.push_back({.label = "CHOOSE A MISSION", .about = "The game begins anew, with a credit and a menu.", .choice = Choice::missions});
        out.push_back({.label = "START AGAIN", .about = "The game begins anew.", .choice = Choice::restart});
        out.push_back({.label = "MODS", .choice = Choice::mods});
        out.push_back({.label = "PLAY ONLINE", .about = "Two players on two machines.", .choice = Choice::online});
        out.push_back({.label = "OPTIONS", .about = "Picture, sound, lives, keys and more.", .page = Page::options});
        out.push_back({.label = "QUIT", .choice = Choice::quit});
        break;
    case Page::options:
        for (const auto page : {Page::picture, Page::sound, Page::game, Page::player_1, Page::player_2, Page::player_3, Page::player_4, Page::program, Page::gamepad, Page::files, Page::online}) {
            const bool more = page == Page::player_3 || page == Page::player_4;
            const bool keys = more || page == Page::player_1 || page == Page::player_2 || page == Page::program;
            if ((!keys || !phone_) && (!more || options_->is_on("four-players"))) out.push_back({.label = title(page), .page = page});
        }
        break;
    case Page::picture: options(PlayerOptions::Page::picture); break;
    case Page::sound: options(PlayerOptions::Page::sound); break;
    case Page::game:
        options(PlayerOptions::Page::game);
        out.push_back({.label = "ALL AS USUAL", .about = "Like the arcade machine.", .as_usual = true});
        break;
    case Page::player_1: bindings(PlayerOptions::Group::player_1); break;
    case Page::player_2: bindings(PlayerOptions::Group::player_2); break;
    case Page::player_3: bindings(PlayerOptions::Group::player_3); break;
    case Page::player_4: bindings(PlayerOptions::Group::player_4); break;
    case Page::program: bindings(PlayerOptions::Group::program); break;
    case Page::gamepad:
        options(PlayerOptions::Page::gamepad);
        bindings(PlayerOptions::Group::gamepad);
        break;
    case Page::files: options(PlayerOptions::Page::files); break;
    case Page::online: options(PlayerOptions::Page::online); break;
    }
    return out;
}

std::size_t GameMenu::first_line() const { return cursor_ >= kShown ? cursor_ - kShown + 1U : 0U; }

void GameMenu::tap(int x, int y) {
    if (!is_open()) return;
    if (text_of_ != nullptr || binding_ != nullptr) {       // anywhere: out of it
        tapped_ = 1;
        return;
    }
    const int row = y < kTop ? -1 : (y - kTop) / kLine;
    const auto all = lines();
    if (x < kLeft || x >= kLeft + kWidth || row < 0 || row >= static_cast<int>(kShown) || first_line() + static_cast<std::size_t>(row) >= all.size()) return;
    const auto line = first_line() + static_cast<std::size_t>(row);
    if (line != cursor_) said_.clear();
    cursor_ = line;
    // On the arrow before the choice: back. Its place depends on the choice; a finger is not that exact.
    const int middle = kValueEnd - static_cast<int>(value(all[line]).size()) * 4;
    tapped_ = steps(all[line]) && x >= kText + static_cast<int>(all[line].label.size()) * 8 && x < middle ? -1 : 1;
}

GameMenu::Choice GameMenu::step(const hal::PadState& input, const Keys& keys) {
    if (!is_open()) return Choice::go_on;
    ++time_;
    const auto now = static_cast<std::uint8_t>(input.pads[0] | ((input.start_select & hal::kStart1) != 0U ? hal::kPadA : 0U) |
                                               ((input.start_select & hal::kSelect1) != 0U ? hal::kPadB : 0U));
    auto pressed = static_cast<std::uint8_t>(now & ~previous_);
    constexpr std::uint8_t directions = hal::kPadUp | hal::kPadDown | hal::kPadLeft | hal::kPadRight;
    held_ = (now & directions) != 0U && now == previous_ ? held_ + 1U : 0U;
    if (held_ >= kRepeatAfter && (held_ - kRepeatAfter) % kRepeatEvery == 0U) pressed |= now & directions;
    previous_ = now;
    const int tapped = std::exchange(tapped_, 0);
    changed_.clear();
    if (text_of_ != nullptr) return type({keys.text, keys.erase, keys.enter, keys.back || tapped != 0});
    if (binding_ != nullptr) return take_code({.back = keys.back || tapped != 0, .key = keys.key, .button = keys.button});
    if (keys.back || (pressed & hal::kPadB) != 0U) return go_back();
    const auto all = lines();
    if ((pressed & hal::kPadUp) != 0U) cursor_ = (cursor_ + all.size() - 1U) % all.size();
    if ((pressed & hal::kPadDown) != 0U) cursor_ = (cursor_ + 1U) % all.size();
    if ((pressed & (hal::kPadUp | hal::kPadDown)) != 0U) said_.clear();
    const auto& line = all[cursor_];
    if ((pressed & hal::kPadA) != 0U || (tapped != 0 && !steps(line))) return take(line);
    const bool left = (pressed & hal::kPadLeft) != 0U || tapped < 0, right = (pressed & hal::kPadRight) != 0U || tapped > 0;
    if ((!left && !right) || line.entry == nullptr) return Choice::nothing;
    return change(*line.entry, right);
}

GameMenu::Choice GameMenu::go_back() {
    if (page_ == Page::main) {
        close();
        return Choice::go_on;
    }
    const auto cursor = way_.back();
    way_.pop_back();
    go_to(page_ == Page::options ? Page::main : Page::options);
    cursor_ = cursor;
    return Choice::nothing;
}

GameMenu::Choice GameMenu::take(const Line& line) {
    if (line.page) {
        way_.push_back(cursor_);
        go_to(*line.page);
        return Choice::nothing;
    }
    if (line.as_usual) {
        make_as_usual();
        return Choice::changed;
    }
    if (line.binding != nullptr) {
        binding_ = line.binding;
        return Choice::nothing;
    }
    if (line.entry == nullptr) {
        close();
        return line.choice;
    }
    if (line.entry->kind == PlayerOptions::Kind::file || line.entry->kind == PlayerOptions::Kind::folder) {
        wanted_file_ = line.entry->name;
        return Choice::file;
    }
    if (line.entry->kind == PlayerOptions::Kind::text) {
        text_of_ = line.entry;
        typed_ = options_->get(line.entry->name);
        return Choice::nothing;
    }
    return change(*line.entry, true);
}

GameMenu::Choice GameMenu::change(const PlayerOptions::Entry& entry, bool forward) {
    const std::string before(options_->get(entry.name));
    const bool steps = entry.kind == PlayerOptions::Kind::choice || entry.kind == PlayerOptions::Kind::number;
    if (steps) options_->step(entry, forward);
    else if (!forward) (void)options_->set(entry.name, entry.usual);
    if (options_->get(entry.name) == before) return Choice::nothing;
    said_.clear();
    changed_ = {entry.name};
    return Choice::changed;
}

GameMenu::Choice GameMenu::type(const Keys& keys) {
    for (const char letter : keys.text)
        if (letter > ' ' && letter < 0x7F && typed_.size() < 60U) typed_ += letter;
    if (keys.erase && !typed_.empty()) typed_.pop_back();
    if (!keys.enter && !keys.back) return Choice::nothing;
    const auto& entry = *std::exchange(text_of_, nullptr);
    previous_ = 0xFFU;
    if (keys.back || typed_ == options_->get(entry.name)) return Choice::nothing;
    if (!options_->set(entry.name, typed_.empty() ? entry.usual : std::string_view(typed_))) {
        said_ = "That is not possible: " + typed_;
        return Choice::nothing;
    }
    changed_ = {entry.name};
    return Choice::changed;
}

GameMenu::Choice GameMenu::take_code(const Keys& keys) {
    const int code = binding_->group == PlayerOptions::Group::gamepad ? keys.button : keys.key;
    if (!keys.back && code == PlayerOptions::kNone) return Choice::nothing;
    const auto& binding = *std::exchange(binding_, nullptr);
    previous_ = 0xFFU;
    if (keys.back || options_->code(binding.action) == code) return Choice::nothing;
    options_->bind(binding.action, code);
    return Choice::changed;
}

void GameMenu::make_as_usual() {
    using Group = PlayerOptions::Group;
    if (page_ != Page::game) {
        options_->bind_as_usual(page_ == Page::player_1 ? Group::player_1 : page_ == Page::player_2 ? Group::player_2 : page_ == Page::player_3 ? Group::player_3
            : page_ == Page::player_4 ? Group::player_4 : page_ == Page::program ? Group::program : Group::gamepad);
        if (page_ != Page::gamepad) return;
    }
    const auto page = page_ == Page::game ? PlayerOptions::Page::game : PlayerOptions::Page::gamepad;
    for (const auto& entry : PlayerOptions::entries()) {
        if (entry.page != page) continue;
        (void)options_->set(entry.name, entry.usual);
        changed_.push_back(entry.name);
    }
}

bool GameMenu::steps(const Line& line) {
    return line.entry != nullptr && (line.entry->kind == PlayerOptions::Kind::choice || line.entry->kind == PlayerOptions::Kind::number);
}

std::string GameMenu::value(const Line& line) const {
    const auto name = [&](PlayerOptions::Action action) {
        const int code = options_->code(action);
        if (code == PlayerOptions::kNone) return std::string("NONE");
        return names_ ? names_(action >= PlayerOptions::Action::pad_shoot, code) : std::to_string(code);
    };
    std::string text;
    if (line.binding != nullptr) {
        text = binding_ == line.binding ? "?" : name(line.binding->action);
    } else if (line.entry != nullptr) {
        const bool file = line.entry->kind == PlayerOptions::Kind::file || line.entry->kind == PlayerOptions::Kind::folder;
        text = options_->get(line.entry->name);
        if (file) text = text.empty() ? "USUAL" : file_name(text);
        else if (text.empty()) text = "NONE";
    } else if (page_ == Page::main && !touch_) {
        using Action = PlayerOptions::Action;
        if (line.choice == Choice::missions) text = name(Action::missions);
        if (line.choice == Choice::restart) text = name(Action::restart);
        if (line.choice == Choice::mods) text = name(Action::mods);
        if (line.choice == Choice::online) text = name(Action::online);
        if (text == "NONE") text.clear();
    }
    if (text.size() > kValueColumns) text = text.substr(0U, kValueColumns - 2U) + "..";
    return text;
}

void GameMenu::draw_line(hal::FrameBuffer& frame, hal::TileSource& tiles, const Line& line, int y, bool here) const {
    if (here) draw_box(frame, kLeft, y, kWidth, kLine - 1, kMark);
    draw_text(frame, tiles, kText, y + 3, line.label, here ? kWhite : kDim);
    const auto text = value(line);
    const int at = kValueEnd - static_cast<int>(text.size()) * 8;
    const bool off = text == "off" || line.choice != Choice::nothing || text == "NONE" || text == "USUAL";
    draw_text(frame, tiles, at, y + 3, text, off ? (here ? kWhite : kDim) : kGold);
    if (!here || !steps(line)) return;
    draw_text(frame, tiles, at - 11, y + 3, "<", kWhite);
    draw_text(frame, tiles, kValueEnd + 3, y + 3, ">", kWhite);
}

void GameMenu::draw_typing(hal::FrameBuffer& frame, hal::TileSource& tiles) const {
    // Above the keyboard on a phone's screen.
    draw_box(frame, 18, 10, 284, 92, 0x020711U);
    draw_box(frame, 20, 12, 280, 88, kEdge);
    draw_box(frame, 21, 13, 278, 86, kInk);
    draw_text(frame, tiles, 32, 20, text_of_->label, kGold);
    draw_box(frame, 28, 34, 264, 28, kMark);
    const std::string_view text = typed_;
    draw_text(frame, tiles, 32, 38, text.substr(0U, kColumns), kGold);
    if (text.size() > kColumns) draw_text(frame, tiles, 32, 50, text.substr(kColumns), kGold);
    const auto end = static_cast<int>(text.size()), columns = static_cast<int>(kColumns);
    if (time_ / 16U % 2U == 0U) draw_box(frame, 32 + end % columns * 8, 45 + end / columns * 12, 7, 2, kWhite);
    draw_text(frame, tiles, 32, 82, touch_ ? "THE KEYBOARD'S ENTER KEEPS IT" : "ENTER KEEPS IT    ESC BACK", kWhite);
}

void GameMenu::draw(hal::FrameBuffer& frame, hal::TileSource& tiles) const {
    if (!is_open()) return;
    if (text_of_ != nullptr) {
        draw_typing(frame, tiles);
        return;
    }
    draw_box(frame, 18, 10, 284, 204, 0x020711U);
    draw_box(frame, 20, 12, 280, 200, kEdge);
    draw_box(frame, 21, 13, 278, 198, kInk);
    const auto heading = title(page_);
    draw_text(frame, tiles, 160 - static_cast<int>(heading.size()) * 4, 20, heading, kGold);
    const auto all = lines();
    const auto first = first_line(), last = std::min(all.size(), first + kShown);
    for (std::size_t i = first; i < last; ++i) draw_line(frame, tiles, all[i], kTop + static_cast<int>(i - first) * kLine, i == cursor_);
    // How much of a longer list is seen.
    if (all.size() > kShown) {
        const int height = static_cast<int>(kShown) * kLine - 1, count = static_cast<int>(all.size());
        draw_box(frame, 295, kTop, 2, height, kMark);
        draw_box(frame, 295, kTop + height * static_cast<int>(first) / count, 2, height * static_cast<int>(kShown) / count, kDim);
    }
    const auto& line = all[cursor_];
    std::string about = said_;
    if (binding_ != nullptr) {
        about = binding_->group == PlayerOptions::Group::gamepad ? "PRESS THE BUTTON FOR THIS." : "PRESS THE KEY FOR THIS.";
    } else if (about.empty()) {
        about = line.about;
        if (line.entry != nullptr && line.entry->counts != PlayerOptions::Counts::now) {
            if (!about.empty()) about += ' ';
            about += line.entry->counts == PlayerOptions::Counts::next_game ? "Counts in the next game." : "Counts when you restart MS2EX.";
        }
    }
    std::string_view rest = about;
    for (int row = 0; row < 2 && !rest.empty(); ++row) draw_text(frame, tiles, 32, 174 + row * 10, take_line(rest), kGold);
    const std::string_view words = touch_ ? (binding_ != nullptr ? "TAP TO LEAVE IT" : "TAP TO CHOOSE")
        : binding_ != nullptr ? "ESC LEAVES IT AS IT IS"
        : steps(line) ? "ARROWS CHANGE IT   ESC BACK" : page_ == Page::main ? "ENTER CHOOSES   ESC CONTINUES" : "ENTER CHOOSES   ESC BACK";
    draw_text(frame, tiles, 32, 199, words, kWhite);
}

}  // namespace mslug2::runtime
