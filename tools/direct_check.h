#pragma once

// Plays beside other sessions and compares, in every period, the picture that is drawn without the video chip
// (GameSession::set_direct_picture) with the one that the chip draws:
//
//   * with as many strips as the original has room for, against the chip without its limit of 96 on a line: the same, always;
//   * as it is shown, against the chip's: the same unless the chip had to leave something out, or showed leftovers: below a
//     figure's tiles the game clears the rest of a strip, but not in every 256th one (P1 0x07EEAE and its like: a byte counts the strips and is
//     tested for 0), and a figure that is drawn smaller can show a little of what was left there;
//   * a session that changes from one to the other again and again shows one of the two;
//   * the smooth and the wide display show the same with both.
//
// Work RAM and sound must be the same in all of them.

#include "mslug2/runtime/smooth_display.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace mslug2::tools {

using Indices = std::array<video::LineIndices, static_cast<std::size_t>(video::kScreenHeight)>;

// The chip's picture with everything that its memory has, however many sprites meet on a line.
struct EverySprite final : runtime::PictureObserver {
    std::unique_ptr<Indices> lines = std::make_unique<Indices>();
    std::uint64_t crowded = 0U;         // lines of this picture that had more than the chip shows
    bool seen = false, leftovers = false;
    void begin_picture() override { seen = false; crowded = 0U; }
    void end_picture() override {}
    void line(int, const runtime::DisplayState&, hal::TileSource&, const recomp::GamePicture&) override {}
    void line(int line, const runtime::DisplayState& display, hal::TileSource& tiles, video::ReferenceRenderer& renderer) override {
        seen = true;
        auto& out = (*lines)[static_cast<std::size_t>(line - video::kFirstVisibleLine)];
        if (line == video::kFirstVisibleLine) {
            leftovers = false;
            cleared_->vram = display.lspc.vram;
            for (std::size_t sprite = kFirstOfFigures; sprite < static_cast<std::size_t>(video::kSpritesPerScreen); ++sprite) {
                // The game leaves the number of a strip's tiles in the chip, twice, below its position.
                const auto words = std::size_t{display.lspc.vram[0x8400U + sprite]} & 0x3FU;
                for (std::size_t at = words; words != 0U && at < 64U; ++at) {
                    auto& word = cleared_->vram[sprite * 64U + at];
                    leftovers = leftovers || word != 0U;
                    word = 0U;
                }
            }
        }
        // All else is as it is on this line.
        if (line == video::kFirstVisibleLine) *rest_ = *cleared_;
        constexpr auto kRest = std::ptrdiff_t{0x7000};
        std::copy(display.lspc.vram.begin() + kRest, display.lspc.vram.end(), rest_->vram.begin() + kRest);
        rest_->mode = display.lspc.mode;
        rest_->animation_counter = display.lspc.animation_counter;
        const auto covers = [&](const video::LspcState& state, std::size_t sprite) {
            const auto word = state.vram[0x8200U + sprite];
            return ((line - (0x200 - (word >> 7U))) & 0x1FF) < (word & 0x3F) * 16;
        };
        std::size_t count = 0U;
        for (std::size_t sprite = 0U; sprite < static_cast<std::size_t>(video::kSpritesPerScreen); ++sprite) count += covers(display.lspc, sprite) ? 1U : 0U;
        renderer.draw_line(*rest_, tiles, line, out);
        if (count <= static_cast<std::size_t>(video::kSpritesPerLine)) return;
        ++crowded;
        // Again and again without those that have been drawn; the letters come last.
        video::LineSpans spans;
        video::LineIndices letters;
        out.fill(video::kBackdropColor);
        for (;;) {
            video::ReferenceRenderer pass;
            pass.select_sprites(*rest_, line);
            const auto found = pass.read_line(*rest_, tiles, line, spans, letters);
            for (const auto& span : std::span(spans).first(found))
                for (unsigned pixel = 0U; pixel < 16U && span.sprite != video::kSpritesPerScreen; ++pixel)
                    if (const int x = span.x + static_cast<int>(pixel); (span.opaque >> pixel & 1U) != 0U && x >= 0 && x < video::kScreenWidth)
                        out[static_cast<std::size_t>(x)] = span.colors[pixel];
            std::size_t taken = 0U;
            for (std::size_t sprite = 0U; sprite < static_cast<std::size_t>(video::kSpritesPerScreen) && taken < static_cast<std::size_t>(video::kSpritesPerLine); ++sprite)
                if (covers(*rest_, sprite)) {
                    rest_->vram[0x8200U + sprite] = 0U;
                    ++taken;
                }
            if (taken < static_cast<std::size_t>(video::kSpritesPerLine)) break;
        }
        for (std::size_t x = 0U; x < letters.size(); ++x)
            if (letters[x] != 0U) out[x] = letters[x];
    }

private:
    static constexpr std::size_t kFirstOfFigures = 1U;
    std::unique_ptr<video::LspcState> rest_ = std::make_unique<video::LspcState>(), cleared_ = std::make_unique<video::LspcState>();
};

// The direct picture with as many strips as the original has room for.
struct OriginalRoom final : runtime::PictureObserver {
    explicit OriginalRoom(hal::Storage& storage) : storage_(storage) {}
    std::unique_ptr<Indices> lines = std::make_unique<Indices>();
    std::size_t strips = 0U, more = 0U;     // of this picture, and those that the original has no room for
    bool seen = false;
    void begin_picture() override { seen = false; }
    void end_picture() override {}
    void line(int, const runtime::DisplayState&, hal::TileSource&, video::ReferenceRenderer&) override {}
    void line(int line, const runtime::DisplayState& display, hal::TileSource& tiles, const recomp::GamePicture& game) override {
        if (line == video::kFirstVisibleLine) {
            picture_->read(game, storage_.p1_rom(), storage_.p2_rom());
            strips = picture_->order().size();
            picture_->read(game, storage_.p1_rom(), storage_.p2_rom(), {false, true});
            more = strips - picture_->order().size();
        }
        seen = true;
        picture_->draw_line(tiles, display.lspc, line, (*lines)[static_cast<std::size_t>(line - video::kFirstVisibleLine)]);
    }

private:
    hal::Storage& storage_;
    std::unique_ptr<video::DirectPicture> picture_ = std::make_unique<video::DirectPicture>();
};

class DirectCheck {
public:
    using Start = std::function<std::unique_ptr<runtime::GameSession>()>;
    // `start` gives sessions that begin like `direct`. `displays`: the smooth and the wide one, too. `pictures`: where to write the
    // first ones that differ.
    DirectCheck(runtime::GameSession& direct, hal::Storage& storage, const Start& start, bool displays, std::filesystem::path pictures, const runtime::ModRules* rules = nullptr)
        : direct_(direct), room_(storage), chip_(start()), changing_(start()), pictures_(std::move(pictures)) {
        direct_.observe_picture(&room_);
        chip_->observe_picture(&every_);
        for (const bool wide : {false, true}) {
            if (!displays) break;
            auto& pair = displays_[wide ? 1U : 0U];
            for (const bool without_chip : {false, true}) {
                auto& one = pair[without_chip ? 1U : 0U];
                one.session = start();
                if (without_chip) one.session->set_direct_picture(true);
                one.display = std::make_unique<runtime::SmoothDisplay>(*one.session, storage, rules, runtime::SmoothDisplay::Options{true, wide});
            }
        }
    }
    [[nodiscard]] bool good() const { return ram_ == 0U && sounds_ == 0U && room_wrong_ == 0U && unexplained_ == 0U && neither_ == 0U && moved_wrong_ == 0U; }
    void poke(std::uint32_t address, std::uint8_t value) {
        chip_->poke(address, value);
        pokes_.emplace_back(address, value);
        for (auto& pair : displays_)
            for (auto& one : pair)
                if (one.session) one.session->poke(address, value);
    }

    void run_period(const hal::PadState& pads, hal::FrameBuffer& frame) {
        const auto period = chip_->periods();
        const auto a = Clock::now();
        chip_->run_period(pads, *exact_);
        const auto b = Clock::now();
        direct_.run_period(pads, frame);
        chip_time_ += b - a;
        direct_time_ += Clock::now() - b;
        if (random_() % 40U == 0U) changing_->set_direct_picture(!wanted_), wanted_ = !wanted_;
        // Going back in time takes the description of the picture along.
        if (period % 211U == 50U) changing_->save(*snapshot_);
        else if (period % 211U == 55U) changing_->restore(*snapshot_), behind_ = 5U;
        last_[period % last_.size()] = {pads, pokes_};
        pokes_.clear();
        for (;; --behind_) {
            const auto& then = last_[(period - behind_) % last_.size()];
            for (const auto& [address, value] : then.pokes) changing_->poke(address, value);
            changing_->run_period(then.pads, *changed_);
            if (behind_ == 0U) break;
        }
        ++periods_;
        compare(*chip_, direct_);
        compare(*chip_, *changing_);
        const bool same = exact_->pixels == frame.pixels;
        different_ += same ? 0U : 1U;
        crowded_ += every_.crowded != 0U ? 1U : 0U;
        full_ += room_.seen && room_.more != 0U ? 1U : 0U;
        drawn_directly_ += room_.seen ? 1U : 0U;
        most_ = std::max(most_, room_.seen ? room_.strips : 0U);
        bool limited = every_.crowded != 0U || (room_.seen && room_.more != 0U);
        if (!same && !limited && every_.leftovers && room_.seen && *room_.lines == *every_.lines) ++leftovers_, limited = true;
        if (!same && limited && !pictures_.empty()) {
            std::size_t count = 0U;
            for (std::size_t i = 0U; i < frame.pixels.size(); ++i) count += frame.pixels[i] != exact_->pixels[i] ? 1U : 0U;
            if (count > largest_) largest_ = count, largest_at_ = period, with_all_ = {frame.pixels.begin(), frame.pixels.end()}, with_limits_ = {exact_->pixels.begin(), exact_->pixels.end()};
        }
        if (!same && !limited && ++unexplained_ <= 3U) show("unexplained", period, frame);
        if (room_.seen && every_.seen && *room_.lines != *every_.lines && ++room_wrong_ <= 3U) report(period);
        if (changed_->pixels != exact_->pixels && changed_->pixels != frame.pixels && ++neither_ <= 3U) show("changing", period, *changed_);
        limited_before_ = limited ? 8U : limited_before_ - (limited_before_ != 0U ? 1U : 0U);
        run_displays(pads, period);
    }

    void print() const {
        if (largest_ != 0U) write("more", largest_at_, with_all_, with_limits_, 320);      // where the chip left out most
        const auto ms = [this](Clock::duration time) { return std::chrono::duration<double, std::milli>(time).count() / static_cast<double>(std::max<std::uint64_t>(periods_, 1U)); };
        std::cout << "DIRECT periods " << periods_ << " directly " << drawn_directly_ << ", different work RAM " << ram_ << " sound " << sounds_
                  << ", with the original's room " << room_wrong_ << ", unexplained " << unexplained_ << ", while changing " << neither_ << '\n'
                  << "MORE in " << different_ << " pictures; more than 96 on a line in " << crowded_ << ", no room in the list in " << full_
                  << ", leftovers of other figures in " << leftovers_ << "; strips at most " << most_ << '\n'
                  << "DISPLAYS pictures " << moved_ << " different " << moved_wrong_ << " pixels " << moved_pixels_ << ", with more than the original " << moved_more_ << '\n'
                  << "COST ms per period: chip " << ms(chip_time_) << " direct " << ms(direct_time_) << '\n';
    }

private:
    using Clock = std::chrono::steady_clock;
    void compare(const runtime::GameSession& one, const runtime::GameSession& other) {
        ram_ += one.ram().bytes != other.ram().bytes ? 1U : 0U;
        const auto a = one.sound(), b = other.sound();
        sounds_ += !std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const auto& x, const auto& y) { return x.left == y.left && x.right == y.right; }) ? 1U : 0U;
    }
    void report(std::uint64_t period) const {
        std::size_t count = 0U;
        for (std::size_t y = 0U; y < room_.lines->size(); ++y)
            for (std::size_t x = 0U; x < (*room_.lines)[y].size(); ++x)
                if ((*room_.lines)[y][x] != (*every_.lines)[y][x] && count++ == 0U)
                    std::cout << "  period " << period << ": first different pixel " << x << ',' << y << " chip " << std::hex << (*every_.lines)[y][x] << " direct "
                              << (*room_.lines)[y][x] << std::dec;
        std::cout << ", " << count << " of them\n";
    }
    void show(const char* what, std::uint64_t period, const hal::FrameBuffer& frame) const {
        std::size_t count = 0U, first = 0U;
        for (std::size_t i = frame.pixels.size(); i-- > 0U;)
            if (frame.pixels[i] != exact_->pixels[i]) ++count, first = i;
        std::cout << "  " << what << " in period " << period << ": " << count << " pixels, the first at " << first % 320U << ',' << first / 320U << '\n';
        write(what, period, frame.pixels, exact_->pixels, 320);
    }
    template <typename Pixels>
    void write(const std::string& what, std::uint64_t period, const Pixels& direct, const Pixels& chip, int width) const {
        if (pictures_.empty()) return;
        std::filesystem::create_directories(pictures_);
        std::ofstream file(pictures_ / (what + "_" + std::to_string(period) + "_" + std::to_string(width) + ".rgb"), std::ios::binary);
        for (const auto* pixels : {&direct, &chip})
            for (const auto pixel : *pixels) {
                const std::array<char, 3> rgb{static_cast<char>(pixel >> 16U), static_cast<char>(pixel >> 8U), static_cast<char>(pixel)};
                file.write(rgb.data(), 3);
            }
    }
    void run_displays(const hal::PadState& pads, std::uint64_t period) {
        for (auto& pair : displays_) {
            const bool wide = &pair == &displays_[1];
            if (!pair[0].display) return;
            for (auto& one : pair) {
                one.display->run_period(pads, *unused_);
                if (!one.display->available()) return;
            }
            const double phase = static_cast<double>(period * 5U % 16U) / 16.0;
            constexpr int kScale = 2;
            for (auto& one : pair) {
                one.display->set_shape(1.43 + 0.5 * static_cast<double>(period % 37U) / 37.0);
                one.display->prepare(phase, kScale);
                one.pixels.resize(static_cast<std::size_t>(one.display->view().width * video::kScreenHeight * kScale));
                one.display->draw(0, video::kScreenHeight * kScale, one.pixels);
            }
            ++moved_;
            if (pair[0].pixels == pair[1].pixels) continue;
            if (limited_before_ != 0U) {
                ++moved_more_;
                continue;
            }
            std::size_t count = pair[0].pixels.size() == pair[1].pixels.size() ? 0U : pair[1].pixels.size();
            for (std::size_t i = 0U; i < pair[0].pixels.size() && pair[0].pixels.size() == pair[1].pixels.size(); ++i) count += pair[0].pixels[i] != pair[1].pixels[i] ? 1U : 0U;
            moved_pixels_ += count;
            if (++moved_wrong_ <= 4U) {
                std::cout << "  " << (wide ? "wide" : "smooth") << " in period " << period << ": " << count << " pixels, widths "
                          << pair[0].display->view().width << ' ' << pair[1].display->view().width << '\n';
                if (pair[0].pixels.size() == pair[1].pixels.size()) write(wide ? "wide" : "smooth", period, pair[1].pixels, pair[0].pixels, pair[0].display->view().width);
            }
        }
    }

    runtime::GameSession& direct_;
    EverySprite every_{};
    OriginalRoom room_;
    std::unique_ptr<runtime::GameSession> chip_, changing_;
    std::unique_ptr<runtime::SessionSnapshot> snapshot_ = std::make_unique<runtime::SessionSnapshot>();
    struct Display {
        std::unique_ptr<runtime::GameSession> session;
        std::unique_ptr<runtime::SmoothDisplay> display;
        std::vector<std::uint32_t> pixels;
    };
    std::array<std::array<Display, 2>, 2> displays_{};      // smooth and both; through the chip and directly
    std::filesystem::path pictures_;
    std::unique_ptr<hal::FrameBuffer> exact_ = std::make_unique<hal::FrameBuffer>(), changed_ = std::make_unique<hal::FrameBuffer>(), unused_ = std::make_unique<hal::FrameBuffer>();
    using Pokes = std::vector<std::pair<std::uint32_t, std::uint8_t>>;
    struct Then { hal::PadState pads{}; Pokes pokes{}; };
    std::array<Then, 8> last_{};
    Pokes pokes_{};
    std::mt19937 random_{7};
    bool wanted_ = false;
    unsigned behind_ = 0U, limited_before_ = 0U;
    std::uint64_t periods_ = 0U, drawn_directly_ = 0U, ram_ = 0U, sounds_ = 0U, room_wrong_ = 0U, unexplained_ = 0U, neither_ = 0U, different_ = 0U, crowded_ = 0U, full_ = 0U, leftovers_ = 0U;
    std::uint64_t moved_ = 0U, moved_wrong_ = 0U, moved_pixels_ = 0U, moved_more_ = 0U;
    std::size_t most_ = 0U, largest_ = 0U;
    std::uint64_t largest_at_ = 0U;
    std::vector<std::uint32_t> with_all_{}, with_limits_{};
    Clock::duration chip_time_{}, direct_time_{};
};

}  // namespace mslug2::tools
