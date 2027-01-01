// Buttons per logic frame for tools/check_full_play.py, in the format of tools/reference_full_play.lua.
//
//   play_scripts mission <rom_dir> <mission 1..6> <players 1|2> <frames> <seed> <script>
//       Plays from power-on with a machine player that leads player 1 along the camera's own script. It only has to get
//       everywhere, not to play fairly: it writes work RAM too (health, position, the mission to start with), and every such
//       write goes into the script, so that the original receives it in the same frame.
//   play_scripts session <rom_dir> <report> <out_prefix>
//       Turns what MSlug2 recorded (F6, or a stop: *_report.txt and *_inputs.txt) into <out_prefix>.state, a start state soon
//       after play began, and <out_prefix>.txt, the buttons of every logic frame from there.
//   play_scripts smooth <rom_dir> <mission 1..6> <players 1|2> <frames> <seed> <script>
//       The same play, once with the smooth display and once without it, for tools/check_smooth_display.py.
//   play_scripts wide <rom_dir> <mission 1..6> <players 1|2> <frames> <seed> <script> [<settings> [<pictures_dir> <every>]]
//       With the smooth and the wide display together. Writes the picture of every so many periods as in a 400x224 window, RGB.
//   play_scripts direct|displays <rom_dir> <mission 1..6> <players 1|2> <frames> <seed> <script> [<settings> [<pictures_dir>]]
//       Drawn without the video chip beside a session that is drawn with it, for tools/check_direct_picture.py; with "displays"
//       the smooth and the wide display of both as well. Writes the first pictures that differ, and the one where the chip left out most, RGB, the chip's below the other.
//   play_scripts online <rom_dir> <mission 1..6> <players 1|2> <frames> <seed> <script> <delay_ms> <jitter_ms> <loss> <drift>
//       The same play by two machines over a simulated network, compared with one machine, for tools/check_online_game.py.
//   play_scripts four <rom_dir> <mission 1..6> <players 1|2> <frames> <seed> <script> [<way>,...]
//       With players 3 and 4 beside the first one or two, for tools/check_four_players.py. Ways:
//       tour=N       on to the next area after N frames; mortal: without the debug menu's invincibility; mods=DIR:ID+ID: with mods;
//       direct, displays: drawn without the video chip beside sessions that are drawn with it, as above;
//       smooth, wide beside a session without that display; copies: beside a session that begins as a copy of this one every second;
//       <frame>:<event> what tools/extra_players.h knows; pictures=FILE:FROM:EVERY: 320x224 RGB, one after the other,
//       from a logic frame on; with wide a folder instead of a file, and periods: 400x224 as above.
//
// Development tooling: nothing here belongs to the game.

#include "direct_check.h"
#include "extra_players.h"
#include "memory_backup.h"
#include "mslug2/runtime/file_storage.h"
#include "mslug2/runtime/game_session.h"
#include "mslug2/runtime/mods.h"
#include "online_check.h"
#include "smooth_check.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace {

using namespace mslug2;
using u8 = std::uint8_t;
using u32 = std::uint32_t;

// "<entry>.<frame>:..." of the script: the entry counts how often the cartridge got control, the frame its logic frames.
class Place {
public:
    // True once per logic frame, and once when the cartridge has reached its first frame root wait.
    bool advance(const runtime::GameSession& session) {
        if (session.in_system_rom()) {
            in_system_ = true;
            return false;
        }
        const bool entered = in_system_;
        if (entered) {
            in_system_ = false;
            ++entry;
            base_ = session.logic_frames();
        }
        const auto now = session.logic_frames() - base_;
        if (!entered && now == frame) return false;
        frame = now;
        return true;
    }
    std::uint64_t entry = 0U, frame = 0U;

private:
    std::uint64_t base_ = 0U;
    bool in_system_ = true;
};

class Script {
public:
    explicit Script(const std::string& path) : file_(path, std::ios::binary) {}
    std::vector<std::pair<u32, u8>> written{};      // since somebody cleared it
    void write(const Place& place, u32 address, u8 value) {
        written.emplace_back(address, value);
        begin(place);
        file_ << std::hex << address << '=' << unsigned{value} << std::dec;
    }
    void buttons(const Place& place, const hal::PadState& pads) {
        const std::array<u8, 3> now{pads.pads[0], pads.start_select, pads.pads[1]};
        if (!first_ && now == last_) return;
        last_ = now;
        begin(place);
        file_ << std::hex << unsigned{now[0]} << ':' << unsigned{now[1]} << ':' << unsigned{now[2]} << std::dec;
    }
    // The comparison ends at the script's last place.
    void end(const Place& place) {
        begin(place);
        file_ << "0:0:0\n";
    }

private:
    void begin(const Place& place) {
        if (!first_) file_ << ',';
        first_ = false;
        file_ << place.entry << '.' << place.frame << ':';
    }
    std::ofstream file_;
    std::array<u8, 3> last_{};
    bool first_ = true;
};

constexpr unsigned kUp = hal::kPadUp, kDown = hal::kPadDown, kLeft = hal::kPadLeft, kRight = hal::kPadRight;
constexpr unsigned kShoot = hal::kPadA, kJump = hal::kPadB, kGrenade = hal::kPadC;

// Actors: slots of 0xA8 bytes that begin with the address of their state.
constexpr u32 kActors = 0x1010A4U, kActorBytes = 0xA8U, kActorCount = 110U;
constexpr u32 kPlayer1 = 0x101494U, kPlayer2 = 0x10153CU;
constexpr u32 kFreeSlot = 0x00214AU;
constexpr u32 kHitFlags = 0x14U, kX = 0x28U, kY = 0x2CU, kVelocityY = 0x34U, kScreenX = 0x3CU, kScreenY = 0x40U, kHealth = 0x4EU,
              kDamage = 0x58U;
// The camera's script in the program ROM: opcode, length in bytes, arguments. 0x34 waits for a player in a rectangle.
constexpr u32 kCameraScript = 0x10E766U, kCameraProgress = 0x10E7A0U, kCameraMode = 0x10E7B8U, kCameraLimit = 0x10E7BEU;
constexpr u32 kEnterRectangle = 0x34U, kWaitForScroll = 0x24U;
constexpr u32 kAreaLeft = 0x10C31DU, kMission = 0x10C31EU, kArea = 0x10C320U, kVehicle = 0x10E882U;

class MachinePlayer {
public:
    MachinePlayer(runtime::GameSession& session, std::span<const u8> rom, Script& script, unsigned mission, unsigned players, unsigned seed)
        : session_(session), rom_(rom), script_(script), mission_(mission), players_(players), random_(seed * 7919U + 1U) {}

    // Called after every logic frame: the buttons for the next one.
    hal::PadState decide(const Place& place) {
        place_ = place;
        if (place.entry == 1U) return attract();
        if (place.entry == 2U && place.frame == 0U) began_ = session_.logic_frames();
        time_ = 2U * (session_.logic_frames() - began_);
        return time_ < kPlayBegins ? menus() : play();
    }

private:
    static constexpr std::uint64_t kPlayBegins = 1000U;     // times are display periods at full speed: two per frame

    unsigned byte(u32 address) const { return session_.ram().bytes[address & 0xFFFFU]; }
    unsigned word(u32 address) const { return byte(address) << 8U | byte(address + 1U); }
    int signed_word(u32 address) const { return static_cast<std::int16_t>(word(address)); }
    u32 state(u32 actor) const { return word(actor) << 16U | word(actor + 2U); }
    unsigned rom(u32 address) const { return address + 1U < rom_.size() ? rom_[address] << 8U | rom_[address + 1U] : 0U; }
    int signed_rom(u32 address) const { return static_cast<std::int16_t>(rom(address)); }
    unsigned roll(unsigned sides) { return static_cast<unsigned>(random_() >> 8U) % sides; }

    void set_byte(u32 address, unsigned value) {
        if (byte(address) == (value & 0xFFU)) return;
        session_.poke(address, static_cast<u8>(value));
        script_.write(place_, address, static_cast<u8>(value));
    }
    void set_word(u32 address, unsigned value) {
        set_byte(address, value >> 8U);
        set_byte(address + 1U, value);
    }
    static bool player_state(u32 handler) { return handler >= 0x90000U && handler < 0xA0000U; }
    bool alive(u32 player) const {
        const auto handler = state(player);
        return player_state(handler) && !(handler >= 0x9462EU && handler < 0x94820U) && byte(kAreaLeft) != 0xFFU;
    }

    // Coins while the original is not busy: one that arrives in a slow frame makes it give that frame up half-way.
    hal::PadState attract() const {
        hal::PadState pads{};
        if (place_.frame >= 120U && place_.frame < 126U) pads.start_select = hal::kCoin1;
        return pads;
    }

    // The title, HOW TO PLAY and Soldier Select; then another mission out of the first one's opening.
    hal::PadState menus() {
        hal::PadState pads{};
        if (players_ == 2U && time_ >= 6U && time_ < 14U) pads.start_select = hal::kCoin1;
        const auto step = time_ % 80U;
        const auto choice = roll(4U) != 0U ? kRight : 0U;
        if (step == 20U || step == 22U) pads.start_select = players_ == 2U ? hal::kStart2 : hal::kStart1;
        if (step == 40U) pads.pads[0] = static_cast<u8>(choice);
        if (step == 60U || step == 62U) pads.pads = {static_cast<u8>(kShoot), static_cast<u8>(players_ == 2U ? kShoot : 0U)};
        if (time_ == 700U && mission_ > 1U) {   // the director's own state 0x08F54E starts the mission after this one
            set_word(kMission, mission_ - 2U);
            set_word(0x1013BAU, 0U);
            set_word(0x101344U, 0x0008U);
            set_word(0x101346U, 0xF54EU);
        }
        return pads;
    }

    void look_at_camera() {
        const auto script = state(kCameraScript) & 0xFFFFFFU;
        const auto progress = word(kCameraProgress), area = word(kMission) << 8U | (word(kArea) & 0xFFU);
        if (area != area_) {
            std::cout << "AREA " << session_.logic_frames() << ' ' << (area >> 8U) + 1U << '.' << (area & 0xFFU) << '\n';
            area_ = area;
        }
        if (script != camera_ || progress != progress_) moved_ = time_;
        camera_ = script;
        progress_ = progress;
        stuck_ = time_ - moved_;

        const auto opcode = rom(camera_), length = rom(camera_ + 2U);
        const bool script_is_over = length < 4U || length > 64U || (opcode & 3U) != 0U || opcode > 0x40U ||
            (opcode == kWaitForScroll && rom(camera_ + 4U) >= 0x7000U);
        way_out_ = false;
        for (u32 slot = 0U; slot < kActorCount; ++slot) way_out_ |= state(kActors + slot * kActorBytes) == 0x54850U;
        const auto limit = state(kCameraLimit);
        arena_ = !way_out_ && ((limit != 0xFFFFFFFFU && (limit >> 16U) <= progress_) || script_is_over);
        if (!arena_) arena_since_ = time_;

        const auto mode = word(kCameraMode);
        heading_x_ = mode == 1U ? -1 : mode == 2U || mode == 3U ? 0 : 1;
        heading_y_ = mode == 2U || mode == 5U ? 1 : mode == 3U || mode == 7U ? -1 : 0;
        rectangle_ = camera_;
        for (int n = 0; rom(rectangle_) != kEnterRectangle && n < 60; ++n) {
            const auto bytes = rom(rectangle_ + 2U);
            if (bytes < 4U || bytes > 64U || rectangle_ + 80U > rom_.size()) break;
            rectangle_ += bytes;
        }
        wants_rectangle_ = rom(rectangle_) == kEnterRectangle &&
            (opcode == kEnterRectangle || (stuck_ > 200U && (stuck_ / 300U) % 2U == 0U && !arena_));
        waits_in_rectangle_ = opcode == kEnterRectangle;
    }

    // Something on the screen that is not a player.
    u32 pick_target(u32 self) {
        std::vector<u32> seen;
        for (u32 slot = 0U; slot < kActorCount; ++slot) {
            const auto actor = kActors + slot * kActorBytes;
            const auto handler = state(actor);
            const int x = signed_word(actor + kScreenX), y = signed_word(actor + kScreenY);
            if (actor != kPlayer1 && actor != kPlayer2 && actor != self && handler > 0x5000U && handler != kFreeSlot && handler < 0x300000U &&
                !player_state(handler) && x > 0x20 && x < 0x130 && y > 0xF0 && y < 0x200) seen.push_back(actor);
        }
        return seen.empty() ? kActors : seen[roll(static_cast<unsigned>(seen.size()))];
    }

    // A new intention every nine to fourteen periods: mostly on along the camera's way, at a boss towards something.
    void choose(u32 self) {
        until_ = time_ + 9U + roll(6U);
        const auto way = roll(20U);
        move_ = way < 2U ? kLeft : way < 5U ? 0U : kRight;
        if (heading_x_ < 0) move_ = move_ == kRight ? kLeft : move_ == kLeft ? kRight : 0U;
        if (heading_x_ == 0) move_ = roll(3U) == 0U ? 0U : roll(2U) != 0U ? kRight : kLeft;
        if (arena_) {
            if (time_ >= aim_until_ || state(target_) == kFreeSlot) {
                target_ = pick_target(self);
                aim_until_ = time_ + 60U + roll(120U);
            }
            const int at = signed_word(self + kScreenX);
            const int x = signed_word(target_ + kScreenX) - at, y = signed_word(target_ + kScreenY) - signed_word(self + kScreenY);
            if (std::abs(x) < 0x18 && y > 0x20) move_ = kUp;
            else move_ = (x > 0 ? kRight : kLeft) | (y > 0x30 && std::abs(x) < 0x40 ? kUp : 0U);
            if (std::abs(x) < 0x40 && y <= 0x20 && roll(3U) == 0U) move_ = 0U;
            if (at < 0x30) move_ = kRight;
            else if (at > 0x118) move_ = kLeft;
        }
        move_ |= std::array<unsigned, 8>{0U, 0U, 0U, kUp, kUp, 0U, kDown, 0U}[roll(8U)];
        action_ = std::array<unsigned, 12>{kShoot, kShoot, kShoot, kShoot, kShoot, kShoot, kJump, kJump, kGrenade, kShoot | kJump, kShoot, 0U}[roll(12U)];
        sweep_ = static_cast<int>(roll(200U));
    }

    // Moves the player, or the vehicle, towards the rectangle the camera waits for, or onwards when play is stuck.
    unsigned nudge(u32 self) {
        const int x = signed_word(self + kX), y = signed_word(self + kY);
        const int screen_x = signed_word(self + kScreenX), screen_y = signed_word(self + kScreenY);
        int to_x = x + heading_x_ * 64;
        int to_y = y + (heading_y_ != 0 ? heading_y_ * 64 : way_out_ || (stuck_ / 400U) % 2U != 0U ? 0 : 24);
        if (wants_rectangle_) {
            const int width = static_cast<int>(rom(rectangle_ + 12U)), height = static_cast<int>(rom(rectangle_ + 14U));
            const bool centre = stuck_ < 150U;
            to_x = signed_rom(rectangle_ + 8U) + 8 + (centre ? width / 2 : sweep_ * std::max(1, width - 16) / 200);
            to_y = signed_rom(rectangle_ + 10U) + height / 2 + (centre ? 0 : sweep_ * (height / 2) / 200);
        }
        if ((time_ / 60U) % 3U == 2U) return 0U;
        const int step = 6 + 2 * static_cast<int>(std::min<std::uint64_t>(stuck_ / 300U, 13U));
        int dx = std::clamp(to_x - x, -step, step), dy = std::clamp(to_y - y, -6, 6);
        if ((screen_x < 0x28 && dx < 0) || (screen_x > 0x118 && dx > 0)) dx = 0;
        if ((screen_y < 0x120 && dy < 0) || (screen_y > 0x1C0 && dy > 0)) dy = 0;
        if (dx != 0) set_word(self + kX, static_cast<unsigned>(x + dx));
        if (dy != 0) {
            set_word(self + kY, static_cast<unsigned>(y + dy));
            if ((byte(self + 0x13U) & 0x40U) == 0U) stop_falling(self);
        }
        return dy > 0 && time_ % 50U < 5U ? kJump : 0U;
    }
    void stop_falling(u32 self) {
        set_word(self + kVelocityY, 0U);
        set_word(self + kVelocityY + 2U, 0U);
    }

    void stay_alive(u32 self, bool living, bool riding) {
        if (const int y = signed_word(self + kScreenY); living && y < 0x108 && y > -0x200) {    // out of the picture's bottom
            set_word(self + kY, static_cast<unsigned>(signed_word(self + kY) + 12));
            stop_falling(self);
        }
        if (time_ % 128U == 0U) {
            set_byte(0x10F000U, 0x80U);     // the debug menu's invincibility
            for (const auto lives : {kPlayer1 + 0x5FU, kPlayer2 + 0x5FU})
                if ((lives < kPlayer2 || players_ == 2U) && (byte(lives) == 0U || byte(lives) == 0xFFU)) set_byte(lives, 3U);
        }
        if (const auto seconds = byte(0x1013B4U); seconds > 0U && seconds < 20U) set_byte(0x1013B4U, 58U);
        if (living && !riding && time_ % 512U == 0U) {
            if (const auto weapon = roll(8U); weapon < 5U) {
                set_byte(0x10C346U, weapon);
                set_word(0x10C34CU, 200U);
            }
        }
    }

    // Bosses: weaken and hit what the player aims at, later everything on the stage.
    void win() {
        if (!arena_) return;
        const auto fought = time_ - arena_since_;
        if (fought > 700U && time_ % 48U == 0U && target_ != kActors && state(target_) != kFreeSlot) {
            if (word(target_ + kHealth) > 1U && word(target_ + kHealth) < 0x1000U) set_word(target_ + kHealth, 1U);
            set_byte(target_ + kHitFlags, byte(target_ + kHitFlags) | 0x80U);
            set_byte(target_ + kDamage, 1U + roll(16U));
        }
        if (fought <= 1500U || time_ % 64U != 0U) return;
        for (u32 slot = 0U; slot < kActorCount; ++slot) {
            const auto actor = kActors + slot * kActorBytes;
            const auto handler = state(actor);
            const auto health = word(actor + kHealth);
            if (handler == 0x5602EU) set_word(actor + kHealth, 0U);     // the exit's door
            if (handler == 0x72342U) set_byte(0x105CD6U, 1U);           // the statue
            if (fought > 3000U && handler > 0x5000U && handler != kFreeSlot && !player_state(handler) && health > 1U && health < 0x7000U)
                set_word(actor + kHealth, 1U);
        }
    }

    // Player 2 plays at random and is kept near player 1, whom the camera waits for.
    unsigned second_player() {
        if (time_ >= until2_) {
            until2_ = time_ + 9U + roll(6U);
            move2_ = std::array<unsigned, 8>{kRight, kRight, kRight, kLeft, 0U, kRight | kUp, kDown, kUp}[roll(8U)];
            action2_ = std::array<unsigned, 8>{kShoot, kShoot, kShoot, kShoot, kJump, kGrenade, kShoot | kJump, 0U}[roll(8U)];
        }
        if (alive(kPlayer2) && alive(kPlayer1) && word(kVehicle) == 0U) {
            const int apart = signed_word(kPlayer1 + kX) - signed_word(kPlayer2 + kX);
            if (std::abs(apart) > 48) set_word(kPlayer2 + kX, static_cast<unsigned>(signed_word(kPlayer2 + kX) + std::clamp(apart, -8, 8)));
            if (const int y = signed_word(kPlayer2 + kScreenY); y < 0x108 && y > -0x200) {
                set_word(kPlayer2 + kY, static_cast<unsigned>(signed_word(kPlayer1 + kY) + 8));
                stop_falling(kPlayer2);
            }
        }
        return move2_ | (until2_ - time_ > 5U ? action2_ : 0U);
    }

    hal::PadState play() {
        look_at_camera();
        const bool riding = word(kVehicle) != 0U, living = alive(kPlayer1);
        const auto self = riding ? 0x100000U | word(kVehicle) : kPlayer1;
        if (time_ >= until_) choose(self);
        auto pad = move_ | (until_ - time_ > 5U ? action_ : 0U);
        if (riding && (pad & (kJump | kDown)) == (kJump | kDown)) pad &= ~kDown;    // together they leave the vehicle
        if (living && (wants_rectangle_ || stuck_ > 100U) && !(arena_ && (!waits_in_rectangle_ || time_ - arena_since_ < 1200U)))
            pad |= nudge(self);
        stay_alive(self, living, riding);
        win();

        hal::PadState pads{};
        pads.pads[0] = static_cast<u8>(pad);
        if (players_ == 2U) pads.pads[1] = static_cast<u8>(second_player());
        const auto step = time_ % 64U;
        if (step < 4U) pads.start_select = static_cast<u8>(hal::kStart1 | (players_ == 2U ? hal::kStart2 : 0U));
        if (session_.credits_bcd() < 5U && step >= 20U && step < 26U) pads.start_select |= hal::kCoin1;
        return pads;
    }

    runtime::GameSession& session_;
    std::span<const u8> rom_;
    Script& script_;
    Place place_{};
    unsigned mission_, players_;
    std::minstd_rand random_;
    std::uint64_t began_ = 0U, time_ = 0U, moved_ = 0U, stuck_ = 0U, arena_since_ = 0U, until_ = 0U, until2_ = 0U, aim_until_ = 0U;
    u32 camera_ = 0U, rectangle_ = 0U, target_ = kActors;
    unsigned progress_ = 0U, area_ = ~0U, move_ = 0U, action_ = 0U, move2_ = 0U, action2_ = 0U;
    int heading_x_ = 1, heading_y_ = 0, sweep_ = 0;
    bool way_out_ = false, arena_ = false, wants_rectangle_ = false, waits_in_rectangle_ = false;
};

int play_online(runtime::FileStorage& storage, char** argv) {
    const auto mission = std::stoul(argv[3]), players = std::stoul(argv[4]), frames = std::stoul(argv[5]), seed = std::stoul(argv[6]);
    if (mission < 1U || mission > 6U || players < 1U || players > 2U) return EXIT_FAILURE;
    const auto make = [&] {
        auto session = std::make_unique<runtime::GameSession>(storage);
        session->set_pacing(runtime::Pacing::original);
        return session->power_on(runtime::PowerOn::machine) ? std::move(session) : nullptr;
    };
    auto session = make();
    if (!session) return EXIT_FAILURE;
    auto picture = std::make_unique<hal::FrameBuffer>();
    Script script(argv[7]);
    MachinePlayer player(*session, storage.p1_rom(), script, static_cast<unsigned>(mission), static_cast<unsigned>(players), static_cast<unsigned>(seed));
    Place place;
    hal::PadState pads{};
    tools::PlayedAlone alone;
    while (session->logic_frames() < frames && !session->stopped()) {
        const auto period = static_cast<std::uint32_t>(session->periods());
        if (period % runtime::Rollback::kCheckEvery == 0U) alone.sums[period] = tools::OnlineCheck::sum(*session);
        script.written.clear();
        if (place.advance(*session)) {
            pads = player.decide(place);
            script.buttons(place, pads);
        }
        // Nothing can be pressed before the longest delay is over; the machine tests itself then anyway.
        if (period < runtime::Rollback::kGuesses) pads = {};
        // Nor can left and right be at once.
        for (auto& pad : pads.pads) pad = hal::without_opposites(pad);
        alone.periods.push_back({pads, script.written});
        session->run_period(pads, *picture);
    }
    if (session->stopped()) return EXIT_FAILURE;
    tools::OnlineCheck check(storage, alone, make);
    return check.play({std::stod(argv[8]), std::stod(argv[9]), std::stod(argv[10]), 0.01, std::stod(argv[11]), 0.002}, static_cast<unsigned>(seed), *session) ? EXIT_SUCCESS : EXIT_FAILURE;
}

int play_mission(runtime::FileStorage& storage, int argc, char** argv) {
    const auto mission = std::stoul(argv[3]), players = std::stoul(argv[4]), frames = std::stoul(argv[5]), seed = std::stoul(argv[6]);
    if (mission < 1U || mission > 6U || players < 1U || players > 2U) return EXIT_FAILURE;
    auto session = std::make_unique<runtime::GameSession>(storage);
    auto picture = std::make_unique<hal::FrameBuffer>();
    session->set_pacing(runtime::Pacing::original);
    runtime::OperatorSettings settings;
    if (argc > 8 && !settings.set_all(argv[8])) { std::cerr << "unknown setting in " << argv[8] << '\n'; return EXIT_FAILURE; }
    session->set_settings(settings);
    const std::string_view command = argv[1];
    const bool direct = command == "direct" || command == "displays";
    session->set_direct_picture(direct);
    if (!session->power_on(runtime::PowerOn::machine)) return EXIT_FAILURE;
    Script script(argv[7]);
    MachinePlayer player(*session, storage.p1_rom(), script, static_cast<unsigned>(mission), static_cast<unsigned>(players), static_cast<unsigned>(seed));
    Place place;
    hal::PadState pads{};
    std::unique_ptr<runtime::GameSession> plain;
    std::unique_ptr<tools::SmoothCheck> check;
    if (std::string_view(argv[1]) == "smooth" || std::string_view(argv[1]) == "wide") {
        plain = std::make_unique<runtime::GameSession>(storage);
        plain->set_pacing(runtime::Pacing::original);
        plain->set_settings(settings);
        if (!plain->power_on(runtime::PowerOn::machine)) return EXIT_FAILURE;
        check = std::make_unique<tools::SmoothCheck>(*session, *plain, storage, nullptr, argc > 9 ? argv[9] : "", 0U, argc > 9 ? ~std::uint64_t{0U} : 0U, 1U,
                                                     argc > 9 ? 1 : 3, runtime::SmoothDisplay::Options{true, std::string_view(argv[1]) == "wide"});
        if (argc > 10) check->write_every(std::stoull(argv[10]));
    }
    std::unique_ptr<tools::DirectCheck> beside;
    if (direct) {
        beside = std::make_unique<tools::DirectCheck>(*session, storage, [&] {
            auto other = std::make_unique<runtime::GameSession>(storage);
            other->set_pacing(runtime::Pacing::original);
            other->set_settings(settings);
            (void)other->power_on(runtime::PowerOn::machine);
            return other;
        }, command == "displays", argc > 9 ? argv[9] : "");
    }
    while (session->logic_frames() < frames && !session->stopped()) {
        script.written.clear();
        if (place.advance(*session)) {
            pads = player.decide(place);
            script.buttons(place, pads);
        }
        if (beside) {
            for (const auto& [address, value] : script.written) beside->poke(address, value);
            beside->run_period(pads, *picture);
            continue;
        }
        if (!check) {
            session->run_period(pads, *picture);
            continue;
        }
        for (const auto& [address, value] : script.written) plain->poke(address, value);
        check->run_period(pads, *picture);
    }
    if (check && !check->report()) return EXIT_FAILURE;
    if (beside) beside->print();
    if (beside && !beside->good()) return EXIT_FAILURE;
    if (session->stopped()) {
        std::cout << "STOP " << runtime::describe(session->stop()) << '\n';
        return EXIT_FAILURE;
    }
    (void)place.advance(*session);
    script.end(place);
    std::cout << "FRAMES " << session->logic_frames() << " PERIODS " << session->periods() << '\n';
    return EXIT_SUCCESS;
}

// A game with players 3 and 4, and the session it is compared with, if any.
struct FourPlayers {
    explicit FourPlayers(hal::Storage& storage) : session(std::make_unique<runtime::GameSession>(storage)) {}
    std::unique_ptr<runtime::GameSession> session;
    std::unique_ptr<runtime::SecondPair> pair = std::make_unique<runtime::SecondPair>();
    runtime::ModRules rules{};
    bool start(const runtime::ModRules& with) {
        rules = with;
        session->set_pacing(runtime::Pacing::original);
        session->set_rules(&rules);
        session->set_second_pair(pair.get());
        return session->power_on(runtime::PowerOn::machine);
    }
};

int play_four(runtime::FileStorage& storage, int argc, char** argv) {
    const auto mission = std::stoul(argv[3]), players = std::stoul(argv[4]), frames = std::stoul(argv[5]), seed = std::stoul(argv[6]);
    if (mission < 1U || mission > 6U || players < 1U || players > 2U) return EXIT_FAILURE;
    std::uint64_t tour = 0U, next_picture = 0U, every = 1U;
    bool mortal = false, smooth = false, wide = false, copies = false, direct = false, displays = false;
    std::vector<tools::ExtraPlayers::Event> events;
    std::string picture_place;
    runtime::ModSet mods;
    std::istringstream ways(argc > 8 ? argv[8] : "");
    for (std::string way; std::getline(ways, way, ',');) {
        const auto colon = way.rfind(':');
        if (way == "mortal") mortal = true;
        else if (way == "smooth") smooth = true;
        else if (way == "wide") wide = true;
        else if (way == "copies") copies = true;
        else if (way == "direct" || way == "displays") direct = true, displays = way == "displays";
        else if (way.starts_with("tour=")) tour = std::stoull(way.substr(5U));
        else if (way.starts_with("mods=") && colon != std::string::npos) {
            const auto ids = runtime::split_mod_list(way.substr(colon + 1U));
            if (!runtime::load_mods(storage.data(), way.substr(5U, colon - 5U), ids, mods)) { std::cerr << "the mods in " << way << " do not load\n"; return EXIT_FAILURE; }
        } else if (way.starts_with("pictures=") && colon != std::string::npos) {
            const auto before = way.rfind(':', colon - 1U);
            picture_place = way.substr(9U, before - 9U);
            next_picture = std::stoull(way.substr(before + 1U));
            every = std::stoull(way.substr(colon + 1U));
        } else if (colon != std::string::npos) events.push_back({std::stoull(way), way.substr(colon + 1U)});
        else { std::cerr << "unknown way " << way << '\n'; return EXIT_FAILURE; }
    }
    FourPlayers game(storage), other(storage);
    if (!game.start(mods.rules)) return EXIT_FAILURE;
    const bool compared = smooth || wide || copies;
    if (compared && !other.start(mods.rules)) return EXIT_FAILURE;
    auto& session = *game.session;
    std::vector<std::unique_ptr<FourPlayers>> all;      // their sessions belong to the check, the second pairs and the rules stay here
    std::unique_ptr<tools::DirectCheck> beside;
    if (direct) {
        session.set_direct_picture(true);
        beside = std::make_unique<tools::DirectCheck>(session, storage, [&] {
            auto& one = *all.emplace_back(std::make_unique<FourPlayers>(storage));
            (void)one.start(mods.rules);
            return std::move(one.session);
        }, displays, "", &mods.rules);
    }
    std::unique_ptr<tools::SmoothCheck> check;
    std::ofstream pictures;
    if (!picture_place.empty() && !wide) pictures.open(picture_place, std::ios::binary);
    if (smooth || wide) {
        const bool shown = wide && !picture_place.empty();
        check = std::make_unique<tools::SmoothCheck>(session, *other.session, storage, &mods.rules, shown ? picture_place : "", shown ? next_picture : 0U,
            shown ? ~std::uint64_t{0U} - next_picture : 0U, 1U, shown ? 1 : 3, runtime::SmoothDisplay::Options{true, wide});
        if (shown) check->write_every(every);
    }
    auto picture = std::make_unique<hal::FrameBuffer>(), second = std::make_unique<hal::FrameBuffer>();
    Script script(argv[7]);
    MachinePlayer player(session, storage.p1_rom(), script, static_cast<unsigned>(mission), static_cast<unsigned>(players), static_cast<unsigned>(seed));
    Place place;
    const auto poke = [&](u32 address, unsigned value) {
        if (session.ram().bytes[address & 0xFFFFU] == value) return;
        session.poke(address, static_cast<u8>(value));
        script.write(place, address, static_cast<u8>(value));
    };
    tools::ExtraPlayers extra(session, *game.pair, static_cast<unsigned>(seed), events, poke);
    hal::PadState pads{};
    runtime::SessionSnapshot snapshot;
    std::uint64_t entered = 0U, different = 0U;
    u32 area = ~0U;
    std::chrono::duration<double, std::milli> cost{};
    const auto word = [&](u32 address) { return u32{session.ram().bytes[address & 0xFFFFU]} << 8U | session.ram().bytes[(address + 1U) & 0xFFFFU]; };
    while (session.logic_frames() < frames && !session.stopped()) {
        const auto now = session.logic_frames();
        script.written.clear();
        if (place.advance(session)) {
            pads = player.decide(place);
            if (mortal && now > 700U) poke(0x10F000U, 0U);
            extra.decide(pads);
            if (const auto here = word(kMission) << 16U | word(kArea); here != area) {
                std::cout << "STAGE " << now << ' ' << std::hex << here << std::dec << '\n';
                area = here;
                entered = now;
            }
            if (tour != 0U && now - entered > tour && now > 900U && session.ram().bytes[kAreaLeft & 0xFFFFU] == 0U) {
                poke(kAreaLeft, 0xFFU);
                entered = now;
            }
            script.buttons(place, pads);
        }
        if (compared) for (const auto& [address, value] : script.written) other.session->poke(address, value);
        if (beside) for (const auto& [address, value] : script.written) beside->poke(address, value);
        const auto begin = std::chrono::steady_clock::now();
        if (check) {
            check->run_period(pads, *picture);
        } else if (beside) {
            beside->run_period(pads, *picture);
        } else {
            if (copies && session.periods() % 60U == 0U) {
                session.save(snapshot);
                other.session->restore(snapshot);
            }
            session.run_period(pads, *picture);
            cost += std::chrono::steady_clock::now() - begin;
            if (compared) {
                other.session->run_period(pads, *second);
                const auto a = session.sound(), b = other.session->sound();
                const bool same = picture->pixels == second->pixels && session.ram().bytes == other.session->ram().bytes &&
                    game.pair->state().variables == other.pair->state().variables &&
                    std::equal(a.begin(), a.end(), b.begin(), b.end(), [](const auto& x, const auto& y) { return x.left == y.left && x.right == y.right; });
                if (!same && ++different <= 5U) std::cout << "  differs in period " << session.periods() - 1U << '\n';
            }
        }
        if (pictures.is_open() && session.logic_frames() >= next_picture) {
            next_picture += every;
            for (const auto colour : picture->pixels) for (const int shift : {16, 8, 0}) pictures.put(static_cast<char>(colour >> shift));
        }
    }
    if (session.stopped()) std::cout << "STOP " << runtime::describe(session.stop()) << " in frame " << session.logic_frames() << '\n';
    extra.report();
    if (compared && !check) std::cout << "COMPARED " << session.periods() << " periods, different " << different << '\n';
    if (beside) beside->print();
    if (!check && !beside) std::cout << "COST " << cost.count() / static_cast<double>(session.periods()) << " ms\n";
    const bool good = !check || check->report();
    (void)place.advance(session);
    script.end(place);
    std::cout << "FRAMES " << session.logic_frames() << " PERIODS " << session.periods() << '\n';
    return good && (!beside || beside->good()) && different == 0U && !session.stopped() ? EXIT_SUCCESS : EXIT_FAILURE;
}

struct RecordedInput {
    std::uint64_t period = 0U;
    hal::PadState pads{};
    int slowdown = -1;      // 0 or 1: the player switched it
};

std::vector<RecordedInput> read_inputs(const std::string& path, tools::MemoryBackup& backup, tools::MemoryBackup& card,
                                       runtime::OperatorSettings& settings) {
    std::vector<RecordedInput> inputs;
    std::ifstream file(path);
    std::string text;
    while (std::getline(file, text, ',')) {
        if (backup.parse(text) || card.parse(text, "0:card=") || settings.parse_script_entry(text)) continue;
        RecordedInput input;
        unsigned long long period = 0U;
        unsigned pad = 0U, start = 0U, pad2 = 0U;
        if (std::sscanf(text.c_str(), "%llu:slowdown=%d", &period, &input.slowdown) != 2) {
            input.slowdown = -1;
            if (std::sscanf(text.c_str(), "%llu:%x:%x:%x", &period, &pad, &start, &pad2) < 2) continue;
        }
        input.period = period;
        input.pads.pads = {static_cast<u8>(pad), static_cast<u8>(pad2)};
        input.pads.start_select = static_cast<u8>(start);
        inputs.push_back(input);
    }
    std::stable_sort(inputs.begin(), inputs.end(), [](const auto& a, const auto& b) { return a.period < b.period; });
    return inputs;
}

bool write_state(const std::string& path, const runtime::GameSession& session) {
    std::ofstream file(path, std::ios::binary);
    const auto word = [&file](std::uint32_t value) {
        file.put(static_cast<char>(value >> 8U));
        file.put(static_cast<char>(value));
    };
    const auto& display = session.display();
    const auto& lspc = display.lspc;
    file.write(reinterpret_cast<const char*>(session.ram().bytes.data()), 0x10000);
    for (const unsigned value : {0U, unsigned{session.credits_bcd()}, 0U, 0U}) file.put(static_cast<char>(value));
    file.write("MSDS", 4);
    for (const std::uint32_t value : {std::uint32_t{1U}, std::uint32_t{lspc.address}, std::uint32_t{lspc.modulo}, std::uint32_t{lspc.mode},
             lspc.timer_reload >> 16U, lspc.timer_reload & 0xFFFFU, std::uint32_t{display.palettes.active_bank}, std::uint32_t{lspc.shadow},
             std::uint32_t{1U}, std::uint32_t{lspc.animation_counter}, std::uint32_t{lspc.animation_delay}, std::uint32_t{lspc.mode} >> 8U,
             std::uint32_t{(lspc.mode >> 3U) & 1U}, std::uint32_t{0U}, std::uint32_t{0U}, std::uint32_t{0U}}) word(value);
    for (const auto value : lspc.vram) word(value);
    for (const auto* bank : {&display.palettes.bank0, &display.palettes.bank1})
        for (const auto value : *bank) word(value);
    return file.good();
}

int convert_session(runtime::FileStorage& storage, char** argv) {
    const std::string report = argv[3], prefix = argv[4];
    constexpr std::string_view kSuffix = "_report.txt";
    if (!report.ends_with(kSuffix)) { std::cerr << "not a *_report.txt\n"; return EXIT_FAILURE; }
    std::map<std::string, std::string> fields;
    std::ifstream file(report);
    for (std::string line; std::getline(file, line);)
        if (const auto colon = line.find(": "); colon != std::string::npos) fields[line.substr(0U, colon)] = line.substr(colon + 2U);
    if (!fields.contains("Display periods") || !fields.contains("Origin")) { std::cerr << "incomplete report\n"; return EXIT_FAILURE; }
    const auto periods = std::stoull(fields["Display periods"]);
    const auto origin = fields["Origin"].starts_with("machine") ? runtime::PowerOn::machine
        : fields["Origin"].starts_with("attract") ? runtime::PowerOn::attract : runtime::PowerOn::mission_menu;
    const auto pacing = fields["Pacing"].starts_with("original") ? runtime::Pacing::original : runtime::Pacing::fixed;
    tools::MemoryBackup found, card;
    runtime::OperatorSettings settings;
    const auto inputs = read_inputs(report.substr(0U, report.size() - kSuffix.size()) + "_inputs.txt", found, card, settings);
    if (fields.contains("Mods")) { std::cerr << "a session with mods cannot be compared: MAME plays the original\n"; return EXIT_FAILURE; }
    if (card.found) { std::cerr << "a session with a memory card cannot be compared: MAME would play it without one\n"; return EXIT_FAILURE; }

    // Plays the session up to `end`; `each` runs before every period.
    const auto replay = [&](std::uint64_t end, const auto& each) {
        auto session = std::make_unique<runtime::GameSession>(storage);
        auto picture = std::make_unique<hal::FrameBuffer>();
        auto backup = found;
        session->set_pacing(pacing);
        session->set_backup(&backup);
        session->set_settings(settings);
        const bool started = session->power_on(origin);
        session->set_backup(nullptr);       // the session outlives it; what a game saves is read only at the next power-on
        if (!started) return session;
        hal::PadState pads{};
        std::size_t next = 0U;
        while (session->periods() < end && !session->stopped()) {
            for (; next < inputs.size() && inputs[next].period <= session->periods(); ++next) {
                if (inputs[next].slowdown < 0) pads = inputs[next].pads;
                else session->set_pacing(inputs[next].slowdown == 0 ? runtime::Pacing::fixed : runtime::Pacing::original);
            }
            each(*session, pads);
            session->run_period(pads, *picture);
        }
        return session;
    };
    const auto in_play = [](const runtime::GameSession& session) {
        const auto& ram = session.ram().bytes;
        const auto player = [&ram](std::size_t at) { return ram[at] == 0U && ram[at + 1U] == 0x09U; };
        return !session.in_system_rom() && ram[0xFDAFU] == 2U && ((ram[0xFDB6U] == 1U && player(kPlayer1 & 0xFFFFU)) ||
            (ram[0xFDB7U] == 1U && player(kPlayer2 & 0xFFFFU)));
    };

    Script script(prefix + ".txt");
    Place place;
    std::uint64_t first = 0U, state_period = 0U;    // the logic frame of the start state, and the period that computes the next one
    std::uint64_t entry_offset = 0U, frame_offset = 0U;
    Place written;
    hal::PadState used{};       // the buttons of the period that has just run
    std::uint64_t computed = 0U;
    const auto end = replay(periods, [&](const runtime::GameSession& session, const hal::PadState& pads) {
        const bool new_frame = session.logic_frames() != computed;
        computed = session.logic_frames();
        (void)place.advance(session);
        if (first != 0U && new_frame && computed > first) {
            // The period before this one computed the frame: it follows the wait before it.
            if (state_period == 0U) state_period = session.periods() - 1U;
            written.entry = place.entry - entry_offset;
            written.frame = place.frame - 1U - (place.entry == entry_offset + 1U ? frame_offset : 0U);
            script.buttons(written, used);
        }
        if (first == 0U && new_frame && in_play(session)) {
            first = computed;
            entry_offset = place.entry - 1U;
            frame_offset = place.frame;
        }
        used = pads;
    });
    if (state_period == 0U) { std::cerr << "nobody plays in this session\n"; return EXIT_FAILURE; }
    ++written.frame;
    script.end(written);
    const auto start = replay(state_period, [](const runtime::GameSession&, const hal::PadState&) {});
    if (!write_state(prefix + ".state", *start)) return EXIT_FAILURE;
    std::cout << "SESSION " << end->logic_frames() << " FRAMES FROM " << first << " STATE AT PERIOD " << state_period << '\n';
    return EXIT_SUCCESS;
}

}  // namespace

int main(int argc, char** argv) {
    const std::string_view command = argc > 1 ? argv[1] : "";
    const bool mission = (command == "mission" || command == "smooth" || command == "wide" || command == "direct" || command == "displays") && argc >= 8 && argc <= (command == "mission" ? 9 : 11), session = command == "session" && argc == 5;
    const bool online = command == "online" && argc == 12, four = command == "four" && (argc == 8 || argc == 9);
    if (!mission && !session && !online && !four) {
        std::cerr << "usage: play_scripts mission|smooth|wide|direct|displays <rom_dir> <mission 1..6> <players 1|2> <frames> <seed> <script> [difficulty=8,...]\n"
                     "       play_scripts four <rom_dir> <mission 1..6> <players 1|2> <frames> <seed> <script> [tour=N,mortal,direct,displays,smooth,wide,copies,...]\n"
                     "       play_scripts session <rom_dir> <report> <out_prefix>\n";
        return EXIT_FAILURE;
    }
    runtime::FileStorage storage;
    if (std::string error; !storage.load(argv[2], error)) {
        std::cerr << error << '\n';
        return EXIT_FAILURE;
    }
    if (online) return play_online(storage, argv);
    if (four) return play_four(storage, argc, argv);
    return mission ? play_mission(storage, argc, argv) : convert_session(storage, argv);
}
