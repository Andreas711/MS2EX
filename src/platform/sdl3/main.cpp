// MSlug2: plays the game natively from cartridge power-on, with sound. Runs that end by themselves are silent.
//
// The keyboard at first (PlayerOptions, which the menu changes): arrows move, Z shoots (A), X jumps (B), C throws a grenade (C), V is D,
// Enter is start, 5 inserts a coin, Backspace is select. Escape opens the menu, which has everything. F2 is for the missions, F3 for the
// slowdown, F4 for mods, F5 restarts, F6 saves a report, F7 is for the smooth display, F8 for a game over the network, F9 for the wide
// picture, F11 for full screen, M for the sound. Gamepads: first player 1, then player 2; Back inserts a coin. On Android, and with
// --touch, there are controls on the screen.

#include "mslug2/runtime/file_storage.h"
#include "mslug2/runtime/game_menu.h"
#include "mslug2/runtime/game_session.h"
#include "mslug2/runtime/host_text.h"
#include "mslug2/runtime/memory_card.h"
#include "mslug2/runtime/mod_menu.h"
#include "mslug2/runtime/mods.h"
#include "mslug2/runtime/online_game.h"
#include "mslug2/runtime/online_menu.h"
#include "mslug2/runtime/operator_settings.h"
#include "mslug2/runtime/player_options.h"
#include "mslug2/runtime/session_machine.h"
#include "mslug2/runtime/smooth_screen.h"
#include "mslug2/runtime/sound_mixer.h"
#include "phone.h"
#include "sdl_platform.h"
#include "udp_link.h"
#include "workers.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include <SDL3/SDL_main.h>      // on Windows the command line comes in UTF-8 through it
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace {

struct Options {
    std::filesystem::path roms;    // empty: not found
    std::filesystem::path home;    // where mods, save and build are; empty: the current directory
    std::filesystem::path program; // the directory of the program, if it was looked at
    std::filesystem::path diagnostics;
    bool roms_explicit = false;
    std::string screenshot;        // written on exit
    int periods = 0;               // exit after this many display periods; 0 = run until closed
    int capture_at = 0;            // automated diagnostic capture at this display period
    bool unpaced = false;          // automated diagnostics only
    bool host = false;             // a game over the network, as player 1
    std::string host_at, join;
    std::string record;            // the controls, written as they are used: for a fault that leaves no capture
    int random_pads = 0;           // seed of a player that presses anything, for automated tests
    std::vector<std::string> mods;                 // --mods; otherwise the ones chosen in the menu last time
    bool mods_explicit = false;
    mslug2::runtime::PlayerOptions chosen;         // everything that the menu can change as well
    // Automated runs never open a sound device.
    bool automated() const { return unpaced || periods != 0 || capture_at != 0; }
    // Nor do they touch the player's high scores, unless --save names a file.
    bool saves() const { return chosen.is_on("scores") && (!chosen.get("save").empty() || !automated()); }
};

using mslug2::runtime::shown;
using mslug2::runtime::to_path;

mslug2::runtime::OperatorSettings operator_settings(const mslug2::runtime::PlayerOptions& chosen) {
    mslug2::runtime::OperatorSettings settings;
    for (const auto& entry : mslug2::runtime::PlayerOptions::entries())
        if (mslug2::runtime::OperatorSettings::knows(entry.name) && chosen.has(entry.name)) (void)settings.set(entry.name, chosen.get(entry.name));
    return settings;
}

mslug2::runtime::PowerOn first_scene(const mslug2::runtime::PlayerOptions& chosen) {
    using mslug2::runtime::PowerOn;
    const auto start = chosen.get("start");
    return start == "missions" ? PowerOn::mission_menu : start == "attract" ? PowerOn::attract : PowerOn::machine;
}

struct InputEvent {
    std::uint64_t period;
    mslug2::hal::PadState input;
};

struct SlowdownEvent {
    std::uint64_t period;
    bool on;
};

// How the diagnostics and display_probe name the way a session began.
const char* origin(mslug2::runtime::PowerOn start) {
    using mslug2::runtime::PowerOn;
    return start == PowerOn::machine ? "machine" : start == PowerOn::attract ? "attract" : "boot";
}

// hal::BackupMemory for the session: passes on to the file and remembers what a power-on found there, so that a recorded
// session can be replayed from the same scores, random numbers and memory card.
class RecordedBackup final : public mslug2::hal::BackupMemory {
public:
    using Format = mslug2::runtime::FileBackup::Format;
    RecordedBackup(const std::filesystem::path& path, Format format, const char* content) : file_(path, format), content_(content) {}
    bool read(std::span<std::uint8_t> block) override {
        last_.clear();
        if (file_.read(block)) last_.assign(block.begin(), block.end());
        found_ = last_;
        return !last_.empty();
    }
    void write(std::span<const std::uint8_t> block) override {
        file_.write(block);
        last_.assign(block.begin(), block.end());
        if (!file_.good()) std::cerr << "MSlug2: could not write the " << content_ << '\n';
    }
    // A power-on that finds what is there now, without reading it again.
    void begin() { found_ = last_; }
    // As the entry "0:<name>=<hex>" of an input script.
    std::string script_entry(const char* name) const {
        std::ostringstream text;
        text << "0:" << name << '=' << std::hex << std::setfill('0');
        for (const auto byte : found_) text << std::setw(2) << static_cast<unsigned>(byte);
        return text.str();
    }

private:
    mslug2::runtime::FileBackup file_;
    const char* content_;
    std::vector<std::uint8_t> last_, found_;
};

// A game over the network.
struct OnlinePlay {
    OnlinePlay(mslug2::runtime::GameSession& session, std::function<void(const mslug2::hal::PadState&)> show, std::uint64_t fingerprint)
        : machine(session, std::move(show)), game(link, machine, fingerprint) {}
    mslug2::platform::UdpLink link;
    mslug2::runtime::SessionMachine machine;
    mslug2::runtime::OnlineGame game;
    std::uint64_t knocked_ns = 0U;
    bool hosted = false, begun = false, told_left = false, told_drifted = false;
};

std::vector<std::string> refusal_text(mslug2::runtime::OnlineGame::Refusal refusal) {
    using Refusal = mslug2::runtime::OnlineGame::Refusal;
    if (refusal == Refusal::other_version) return {"THE OTHER MACHINE HAS ANOTHER", "VERSION OF THIS PROGRAM."};
    if (refusal == Refusal::other_game) return {"THE OTHER MACHINE HAS OTHER", "MODS OR ANOTHER ROM SET.", "", "BOTH NEED THE SAME."};
    return {"NOBODY ANSWERS THERE.", "", "IS THE ADDRESS RIGHT, AND DOES", "THE HOST WAIT FOR A PLAYER?", "", "A FIREWALL MAY BE IN THE WAY.", "TRY IT WITH YOU AS THE HOST."};
}

// Diagnostics record inputs from power-on under build/.
void write_input(std::ostream& out, const InputEvent& event) {
    out << std::dec << event.period << ':' << std::hex << static_cast<unsigned>(event.input.pads[0]) << ':'
        << static_cast<unsigned>(event.input.start_select) << ':' << static_cast<unsigned>(event.input.pads[1]);
    const auto& more = event.input.more_pads;
    if ((more[0] | more[1]) != 0U) out << ':' << static_cast<unsigned>(more[0]) << ':' << static_cast<unsigned>(more[1]);
    out << std::dec;
}

bool save_diagnostics(const std::filesystem::path& directory, const std::string& stem, const std::string& message,
                      const mslug2::runtime::GameSession& session, const std::vector<InputEvent>& inputs,
                      const std::vector<SlowdownEvent>& switches, mslug2::runtime::PowerOn start, bool slowdown,
                      const std::string& backup, const std::string& mods) {
    std::error_code error;
    std::filesystem::create_directories(directory, error);
    if (error) return false;
    std::ofstream script(directory / (stem + "_inputs.txt"), std::ios::trunc);
    std::ofstream ram(directory / (stem + "_ram.bin"), std::ios::binary | std::ios::trunc);
    std::ofstream vram(directory / (stem + "_vram.bin"), std::ios::binary | std::ios::trunc);
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        if (i != 0U) script << ',';
        write_input(script, inputs[i]);
    }
    if (!backup.empty()) script << (inputs.empty() ? "" : ",") << backup;
    for (const auto& event : switches) script << ',' << std::dec << event.period << ":slowdown=" << (event.on ? 1 : 0);
    const auto& bytes = session.ram().bytes;
    ram.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    for (const auto word : session.display().lspc.vram) {
        const std::array<char, 2> pair{static_cast<char>(word >> 8U), static_cast<char>(word & 0xFFU)};
        vram.write(pair.data(), static_cast<std::streamsize>(pair.size()));
    }
    script.flush(); ram.flush(); vram.flush();
    const bool data_ok = static_cast<bool>(script) && static_cast<bool>(ram) && static_cast<bool>(vram);
    // Publish the report last: the local monitor treats it as the completed-capture marker.
    std::ofstream report(directory / (stem + "_report.txt"), std::ios::trunc);
    report << message << "\nDisplay periods: " << session.periods() << "\nOrigin: " << origin(start)
           << "\nPacing: " << (slowdown ? "original" : "fixed") << '\n';
    if (!mods.empty()) report << "Mods: " << mods << '\n';
    if (session.draws_direct()) report << "Picture: drawn without the video chip, so the file of its memory is out of date\n";
    report.flush();
    const bool ok = data_ok && static_cast<bool>(report);
    if (!ok) std::cerr << "MSlug2: could not write diagnostics in " << shown(directory) << '\n';
    return ok;
}

// The mods that were chosen in the menu, one per line.
std::vector<std::string> read_choice(const std::filesystem::path& path) {
    std::vector<std::string> ids;
    std::ifstream file(path);
    for (std::string line; std::getline(file, line);)
        if (mslug2::runtime::is_mod_id(line)) ids.push_back(line);
    return ids;
}
void write_choice(const std::filesystem::path& path, const std::vector<std::string>& ids) {
    std::string lines;
    for (const auto& id : ids) lines += id + '\n';
    if (!mslug2::runtime::write_file(path, lines)) std::cerr << "MSlug2: could not keep the choice of mods in " << shown(path) << '\n';
}

// Presses anything, and Start and a coin now and then.
class RandomPlayer {
public:
    explicit RandomPlayer(int seed) : random_(static_cast<unsigned>(seed)), more_(static_cast<unsigned>(seed) + 1U) {}
    // Players 3 and 4 as well; the others press the same as without them.
    mslug2::hal::PadState read_four() {
        auto pads = read();
        if (more_left_-- == 0U) {
            more_left_ = 2U + more_() % 14U;
            for (auto& pad : more_pads_) pad = mslug2::hal::without_opposites(static_cast<std::uint8_t>(more_() & more_()));
            const auto other = more_() % 16U;
            more_start_ = other < 3U ? mslug2::hal::kStart3 : other < 6U ? mslug2::hal::kStart4 : std::uint8_t{0U};
        }
        pads.more_pads = more_pads_;
        pads.start_select |= more_start_;
        return pads;
    }
    mslug2::hal::PadState read() {
        if (left_-- == 0U) {
            left_ = 2U + random_() % 14U;
            pads_.pads[0] = mslug2::hal::without_opposites(static_cast<std::uint8_t>(random_() & random_()));
            const auto other = random_() % 16U;
            pads_.start_select = other < 3U ? mslug2::hal::kStart1 : other == 3U ? mslug2::hal::kCoin1 : 0U;
        }
        return pads_;
    }

private:
    std::mt19937 random_, more_;
    mslug2::hal::PadState pads_{};
    std::array<std::uint8_t, 2> more_pads_{};
    std::uint8_t more_start_ = 0U;
    unsigned left_ = 0U, more_left_ = 0U;
};

// The host's address that was typed last time.
std::string read_line(const std::filesystem::path& path) {
    std::ifstream file(path);
    std::string line;
    std::getline(file, line);
    return line.size() <= 60U ? line : "";
}
void write_line(const std::filesystem::path& path, const std::string& line) { (void)mslug2::runtime::write_file(path, line + '\n'); }

// What was chosen before, in the folder `home`.
mslug2::runtime::PlayerOptions read_options(const std::filesystem::path& home) {
    mslug2::runtime::PlayerOptions kept;
    if (std::ifstream file(home / "save/options.txt"); file) {
        kept.read(file);
        return kept;
    }
    // Version 0.2 kept only this: "smooth", "wide", both, or "original".
    std::ifstream file(home / "save/display.txt");
    for (std::string word; file >> word;)
        if (word == "smooth" || word == "wide") kept.set_on(word, true);
    return kept;
}
void write_options(const std::filesystem::path& home, const mslug2::runtime::PlayerOptions& kept) {
    std::ostringstream text;
    kept.write(text);
    if (!mslug2::runtime::write_file(home / "save/options.txt", text.str())) std::cerr << "MSlug2: could not keep the options in " << shown(home / "save") << '\n';
}

constexpr const char* kUsage =
    "usage: MSlug2 [--roms PLACE] [--scale N] [--periods N] [--screenshot FILE.bmp] [--missions] [--attract] [--unpaced]\n"
    "              [--volume N] [--silent] [--slowdown | --no-slowdown] [--smooth | --no-smooth] [--rate N] [--wide | --no-wide]\n"
    "              [--full-screen] [--touch] [--four-players] [--first-gamepad 1|2]\n"
    "              [--new-renderer [--light] [--tube]] [--direct-picture] [--new-sound [--music N] [--effects N] [--room N] [--soft-samples]]\n"
    "              [--save FILE] [--no-save] [--card FILE] [--host [PORT] | --join ADDRESS] [--friend ADDRESS] [--delay N]\n"
    "              [--mods NAME,NAME | --no-mods] [--mods-dir DIR]\n"
    "              [--lives N] [--difficulty N] [--continues on|off] [--play-time N] [--blood on|off] [--demo-sound on|off]\n"
    "              [--how-to-play on|off] [--show none|level|credits|both] [--language NAME]\n"
    "The menu in the game (Escape) has all of these but the tests, and the keys. What it changes is kept; what is given here counts once.\n"
    "  --roms PLACE      the ROM set: mslug2.zip, or a folder with it or with the files of tools/extract_rom.py\n"
    "                    (default ROM/extracted or ROM/mslug2.zip, here, beside the program or above it)\n"
    "  --volume N        sound volume in percent, 0 to 100 (default 100; M turns the sound off and on)\n"
    "  --silent          open no sound device\n"
    "  --no-slowdown     steady speed even where the original slowed down (key F3 switches during play)\n"
    "  --slowdown        slow down where the original did (the default until F3 is pressed)\n"
    "  --smooth          show movement at the screen's rate, 240 Hz for example, instead of the game's 30 pictures per second\n"
    "                    (key F7 switches during play; the game itself stays the same, see docs/smooth-display.md)\n"
    "  --no-smooth       every picture exactly as the original shows it (the default until F7 is pressed)\n"
    "  --touch           controls on the screen for fingers or the mouse, and a menu for what the function keys do\n"
    "  --scale N         the window's size, in times 320x224 (default 3)\n"
    "  --full-screen     fill the screen (key F11)\n"
    "  --rate N          pictures per second with --smooth, 30 to 1000 (default: the screen's)\n"
    "  --wide            fill the window, with up to 448 pixels on a line instead of 320 (key F9 switches during play; the game\n"
    "                    itself stays the same, see docs/widescreen.md)\n"
    "  --no-wide         the original's width (the default until F9 is pressed)\n"
    "  --new-renderer    experimental: the graphics card draws the picture (docs/new-engine.md)\n"
    "  --light           with --new-renderer: fire, flashes and shots shine on what is around them\n"
    "  --tube            with --new-renderer: like the screen of an arcade machine\n"
    "  --direct-picture  experimental: drawn without the original's video chip, so that nothing vanishes where much is going on\n"
    "  --new-sound       experimental: music and effects apart, and no hard clipping (docs/new-engine.md)\n"
    "  --music N, --effects N   with --new-sound: their volumes in percent, 0 to 100 (default 100)\n"
    "  --room N          with --new-sound: echo of the effects in percent, 0 to 100 (default 0)\n"
    "  --soft-samples    with --new-sound: shots and voices with less treble\n"
    "  --save FILE       where the high scores are kept (default save/mslug2.sav beside the ROM directory)\n"
    "  --no-save         begin with the default high scores and keep none\n"
    "  --card FILE       a memory card in the machine's slot: 2048 bytes, as MAME keeps them; a new file is a new card\n"
    "  --mods A,B        play with these mods, whatever the menu says (key F4 shows the menu; see docs/modding.md)\n"
    "  --no-mods         play the original game\n"
    "  --mods-dir DIR    where the mods are (default mods beside the ROM directory)\n"
    "  --four-players    players 3 and 4 can join with their Start button: a mod, see docs/modding.md\n"
    "  --first-gamepad N whose the gamepad is that was connected first: player 1's or 2's (default 1)\n"
    "  --host [PORT]     wait for a second player over the network, on UDP port 7845 or another one (key F8 shows a menu)\n"
    "  --join ADDRESS    be the second player of the machine at this address: 192.168.1.20 or name:7845 (docs/online.md)\n"
    "  --friend ADDRESS  with --host: the second player's address, which can save setting up a router\n"
    "  --delay N         with --host: display periods until a press counts, 1 to 10 (default: what fits the connection)\n"
    "  --missions        start on the title with a credit and a mission menu, which the original does not have (key F2)\n"
    "  --attract         start with the attract sequence, without the hardware test and the NEO-GEO logo\n"
    "the settings an arcade operator could change (the defaults are the European machine's):\n"
    "  --lives N         lives per credit, 1 to 99 (default 3)\n"
    "  --difficulty N    1 to 8 (default 4)\n"
    "  --continues on|off     continue after the last life (default on)\n"
    "  --play-time N     the clock begins with 60, 70, 80 or 90 (default 60)\n"
    "  --blood on|off    red blood instead of white (default off)\n"
    "  --demo-sound on|off    sound in the attract sequence (default on)\n"
    "  --how-to-play on|off   the HOW TO PLAY scene before a game (default on)\n"
    "  --show WHAT       none, level, credits or both in the corners of the screen (default credits)\n"
    "  --language NAME   japanese, english, portuguese or spanish (default english)\n"
    "for tests:\n"
    "  --periods N       exit after N display periods, without sound\n"
    "  --screenshot FILE write the last picture on exit\n"
    "  --capture-at N    capture diagnostics after display period N (automated tests)\n"
    "  --diagnostics-dir DIR  capture directory inside build/ (default: build/)\n"
    "  --record FILE     write every change of the controls to this file at once, in the form of a capture's inputs\n"
    "  --random-pads N   something pressed at random, always the same for the same N (automated tests)\n"
    "  --unpaced         run without frame pacing and sound (for diagnostics)\n";

bool parse_options(int argc, char** argv, Options& options) {
    using mslug2::runtime::PlayerOptions;
    auto& chosen = options.chosen;
    for (int i = 1; i < argc; ++i) {
        const std::string_view name = argv[i];
        if (!name.starts_with("--")) return false;
        const auto bare = name.substr(2U);
        const bool last = i + 1 >= argc || std::string_view(argv[i + 1]).starts_with("--");
        if (name == "--unpaced") { options.unpaced = true; continue; }
        if (name == "--missions" || name == "--attract") { (void)chosen.set("start", bare); continue; }
        if (name == "--silent") { chosen.set_on("sound", false); continue; }
        if (name == "--no-save") { chosen.set_on("scores", false); continue; }
        if (name == "--no-mods") { options.mods.clear(); options.mods_explicit = true; continue; }
        if (name == "--host") {
            options.host = true;
            if (!last) options.host_at = argv[++i];
            continue;
        }
        const auto is_switch = [](const PlayerOptions::Entry* entry) { return entry != nullptr && entry->choices.size() == 2U && entry->choices[0] == "off"; };
        if (bare.starts_with("no-") && is_switch(PlayerOptions::find(bare.substr(3U)))) { chosen.set_on(bare.substr(3U), false); continue; }
        const auto* const entry = PlayerOptions::find(bare);
        if (last && is_switch(entry) && name != "--card") { chosen.set_on(bare, true); continue; }      // "--blood" alone means on
        if (last) return false;
        const std::string value = argv[++i];
        const auto number = [&](int& out, int low, int high) {
            const auto [end, code] = std::from_chars(value.data(), value.data() + value.size(), out);
            return code == std::errc{} && end == value.data() + value.size() && out >= low && out <= high;
        };
        if (name == "--roms") { options.roms = to_path(value); options.roms_explicit = true; (void)chosen.set("roms", value); }
        else if (name == "--diagnostics-dir") options.diagnostics = to_path(value);
        else if (name == "--card") { chosen.set_on("card", true); (void)chosen.set("card-file", value); }
        else if (name == "--mods") { options.mods = mslug2::runtime::split_mod_list(value); options.mods_explicit = true; }
        else if (name == "--screenshot") options.screenshot = value;
        else if (name == "--join") options.join = value;
        else if (name == "--record") options.record = value;
        else if (name == "--random-pads") { if (!number(options.random_pads, 1, 1000000)) return false; }
        else if (name == "--periods") { if (!number(options.periods, 1, 1 << 30)) return false; }
        else if (name == "--capture-at") { if (!number(options.capture_at, 1, 1 << 30)) return false; }
        else if (entry == nullptr) return false;
        else if (!chosen.set(bare, value)) {
            std::cerr << "MSlug2: " << name << " does not take \"" << value << "\"\n";
            return false;
        }
    }
    return !options.host || options.join.empty();
}

// The game, and the folder with it that also holds mods, save and build: the current one, the program's, or one above that, so
// that a build can be started from anywhere. Explicit paths stay as they are.
void locate_game(Options& options) {
    if (options.roms_explicit) return;
#ifdef __ANDROID__
    options.home = mslug2::platform::phone_folder();
    mslug2::platform::unpack_mods(options.home / "mods");
    std::error_code none;
    const auto roms = options.home / "ROM";
    if (std::filesystem::is_regular_file(roms / "mslug2.zip", none) || (!options.automated() && mslug2::platform::choose_game(roms))) options.roms = roms / "mslug2.zip";
    return;
#endif
    const auto found = [&](const std::filesystem::path& home, bool archive_alone) {
        std::error_code error;
        const auto is_file = [&](const char* name) { return std::filesystem::is_regular_file(home / name, error); };
        if (is_file("ROM/extracted/241-p1.be.bin")) options.roms = home / "ROM/extracted";
        else if (is_file("ROM/mslug2.zip")) options.roms = home / "ROM/mslug2.zip";
        else if (archive_alone && is_file("mslug2.zip")) options.roms = home / "mslug2.zip";
        else return false;
        options.home = home;
        return true;
    };
    if (found({}, true)) return;
    const char* base = SDL_GetBasePath();
    if (!base) return;
    options.program = to_path(base);
    if (found(options.program, true)) return;
    for (auto directory = options.program.parent_path(); !found(directory, false); directory = directory.parent_path())
        if (directory == directory.parent_path()) return;
}

// Something that keeps the game from starting. Automated runs have nobody to press the button.
void report_failure(const Options& options, const std::string& text) {
    std::cerr << "MSlug2: " << text << '\n';
    if (!options.automated()) (void)SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "MS2EX", text.c_str(), nullptr);
}

// Started from the Explorer, the program gets a console window of its own, which nobody needs beside the game.
void leave_own_console() {
#ifdef _WIN32
    DWORD process = 0;
    if (GetConsoleProcessList(&process, 1) == 1) (void)FreeConsole();
#endif
}

int play(Options& options) {
    using namespace mslug2;
    locate_game(options);
    // The place that was chosen in the menu, unless it is gone.
    const auto use_chosen_game = [&options](const std::filesystem::path& home) {
        std::error_code error;
        const auto place = to_path(read_options(home).get("roms"));
        if (options.roms_explicit || options.automated() || place.empty() || !std::filesystem::exists(place, error)) return false;
        options.roms = place;
        options.home = home;
        return true;
    };
    if (!options.roms.empty()) (void)use_chosen_game(options.home);
    else if (!use_chosen_game({})) (void)use_chosen_game(options.program);
#ifdef __ANDROID__
    if (options.roms.empty() && !options.automated()) return EXIT_SUCCESS;      // the player did not want to choose one
#endif
    if (options.roms.empty()) {
        report_failure(options, "Metal Slug 2 was not found. MS2EX needs your own copy of the game.\n\nPut mslug2.zip (NGM-2410) into this folder:\n" +
                                    runtime::shown((options.program / "ROM").make_preferred()));
        return EXIT_FAILURE;
    }
    const auto build_dir = options.home / "build";
    const auto save_dir = build_dir.parent_path() / "save";
    // What the menu changed before counts for play only, never for automated runs, and the command line counts more.
    auto& chosen = options.chosen;
    runtime::PlayerOptions kept;
    if (!options.automated()) kept = read_options(options.home);
    {
        const auto given = chosen;
        chosen = kept;
        chosen.add(given);
    }
#ifdef __ANDROID__
    chosen.set_on("touch", true);
#endif
    const bool touch = chosen.is_on("touch");
    const auto mods_dir = [&]() -> std::filesystem::path {
        if (!chosen.get("mods-dir").empty()) return to_path(chosen.get("mods-dir"));
        std::error_code error;
        const auto usual = build_dir.parent_path() / "mods";
        const auto beside_roms = std::filesystem::absolute(options.roms, error).lexically_normal().parent_path().parent_path() / "mods";
        return !std::filesystem::is_directory(usual, error) && std::filesystem::is_directory(beside_roms, error) ? beside_roms : usual;
    };
    auto diagnostic_dir = build_dir;
    bool captures_apart = false;        // each in a folder of its own
    if (!options.diagnostics.empty()) {
        std::error_code error;
        const auto allowed = std::filesystem::weakly_canonical(build_dir, error);
        if (!error) diagnostic_dir = std::filesystem::weakly_canonical(options.diagnostics, error);
        const auto relative = diagnostic_dir.lexically_relative(allowed);
        if (error || relative.empty() || *relative.begin() == ".." || !std::filesystem::is_directory(diagnostic_dir, error)) {
            std::cerr << "MSlug2: diagnostics directory must exist inside build/\n";
            return EXIT_FAILURE;
        }
        captures_apart = diagnostic_dir != allowed;
    }
    runtime::FileStorage storage;
    runtime::ModSet mods;
    std::string mod_problem;
    // Loads the ROM set afresh and changes it as these mods want. A mod with a mistake is left out and reported.
    const auto load_game = [&](const std::vector<std::string>& ids) {
        std::string error;
        if (!storage.load(options.roms, error)) {
            report_failure(options, "Metal Slug 2 could not be loaded: " + error + '.');
            return false;
        }
        const bool good = runtime::load_mods(storage.data(), mods_dir(), ids, mods);
        for (const auto& message : mods.messages) std::cerr << "MSlug2: " << message << '\n';
        mod_problem = good ? "" : mods.messages.front();
        storage.set_replacement_sounds(mods.sounds);
        return good || !options.automated();
    };
    if (!options.mods_explicit && !options.automated()) options.mods = read_choice(save_dir / "mods.txt");
    if (!load_game(options.mods)) return EXIT_FAILURE;
    platform::SdlPlatform platform;
    if (!platform.open("MS2EX", chosen.number("scale"), touch)) {
        report_failure(options, "No window could be opened: " + platform.error());
        return EXIT_FAILURE;
    }

    platform.set_keys(chosen);
    if (chosen.is_on("full-screen")) platform.set_full_screen(true);
    // What a key does now, for the texts on the screen.
    using Action = runtime::PlayerOptions::Action;
    const auto key = [&](Action action) { return chosen.code(action) == runtime::PlayerOptions::kNone ? std::string("(no key)") : platform.code_name(false, chosen.code(action)); };

    bool has_sound = false;
    const auto use_sound = [&] {
        const float volume = chosen.is_on("sound") ? static_cast<float>(chosen.number("volume")) / 100.0F : 0.0F;
        if (!has_sound && chosen.is_on("sound") && !options.automated()) {
            has_sound = platform.open_audio(volume);
            if (!has_sound) std::cerr << "MSlug2: no sound device, playing silently: " << platform.error() << '\n';
        }
        platform.set_volume(volume);
    };
    use_sound();

    const auto four = std::make_unique<runtime::SecondPair>();      // must outlive the session
    const auto session = std::make_unique<runtime::GameSession>(storage);
    // The new sound: the session writes down what each voice does, and this makes a sound of its own from it.
    std::unique_ptr<runtime::SoundMixer> mixer;
    const auto use_mixer = [&] {
        if (!chosen.is_on("new-sound")) {
            session->log_voices(nullptr);
            mixer.reset();
            return;
        }
        if (!mixer) mixer = std::make_unique<runtime::SoundMixer>();
        const auto part = [&](std::string_view name) { return static_cast<float>(chosen.number(name)) / 100.0F; };
        mixer->set({part("music"), part("effects"), part("room"), chosen.is_on("soft-samples")});
        session->log_voices(&mixer->log());
    };
    use_mixer();
    // What the next game begins with: scores, card and the operator's settings. False, with a reason, if the card's file is none.
    std::filesystem::path backup_path, card_path;
    std::optional<RecordedBackup> backup, card_file;
    std::optional<runtime::MemoryCard> card;
    runtime::OperatorSettings settings;
    std::string card_problem;
    const auto use_choices = [&] {
        session->set_rules(&mods.rules);
        session->set_second_pair(chosen.is_on("four-players") ? four.get() : nullptr);
        settings = operator_settings(chosen);
        session->set_settings(settings);
        session->set_backup(nullptr);
        if (options.saves()) {
            // Scores made with mods stay apart from the others.
            const auto file = !chosen.get("save").empty() ? to_path(chosen.get("save")) : save_dir / (mods.active.empty() && session->second_pair() == nullptr ? "mslug2.sav" : "mslug2_mods.sav");
            if (!backup || file != backup_path) backup.emplace(backup_path = file, RecordedBackup::Format::checked, "high scores");
            session->set_backup(&*backup);
        } else {
            backup.reset();
        }
        session->set_card(nullptr);
        card_problem.clear();
        const auto file = !chosen.is_on("card") ? std::filesystem::path{} : !chosen.get("card-file").empty() ? to_path(chosen.get("card-file")) : save_dir / "card.neo";
        std::error_code no_file;
        const auto size = std::filesystem::file_size(file, no_file);
        if (!file.empty() && !no_file && size != runtime::MemoryCard::kBytes) card_problem = runtime::shown(file) + " is not a memory card of 2048 bytes";
        if (file.empty() || !card_problem.empty()) {
            card.reset();
            card_file.reset();
            return;
        }
        if (!card || file != card_path) {
            card.reset();
            card.emplace(card_file.emplace(card_path = file, RecordedBackup::Format::plain, "memory card"));
        } else {
            card_file->begin();
        }
        session->set_card(&*card);
    };
    use_choices();
    if (!card_problem.empty()) {
        std::cerr << "MSlug2: " << card_problem << '\n';
        if (options.automated()) return EXIT_FAILURE;
    }
    const auto use_keys = [&] {
        platform.set_keys(chosen);
        const bool arrows = std::ranges::all_of(std::array{Action::up, Action::down, Action::left, Action::right},
                                                [&](Action action) { return chosen.code(action) == runtime::PlayerOptions::bindings()[static_cast<std::size_t>(action)].usual; });
        auto words = (arrows ? "ARROWS CHOOSE  " : "") + key(Action::shoot) + " START  " + key(Action::jump) + " BACK";
        if (words.size() > 31U) words = "SHOOT STARTS    JUMP GOES BACK";
        session->set_menu_words(touch ? "STICK CHOOSES    SHOOT STARTS" : words);
    };
    use_keys();
    // What a replay of this session needs to begin with.
    std::unique_ptr<OnlinePlay> online;
    const auto playing_online = [&] { return online && online->begun; };
    const auto found_at_start = [&] {
        std::string entries;
        if (playing_online()) {
            entries = runtime::OperatorSettings::read(online->game.terms().settings).script_entries();
            if (!mods.active.empty()) entries += (entries.empty() ? "" : ",") + ("0:mods=" + mods.names());
            return entries;
        }
        if (backup) entries = backup->script_entry("save");
        if (card) entries += (entries.empty() ? "" : ",") + card_file->script_entry("card");
        if (const auto made = settings.script_entries(); !made.empty()) entries += (entries.empty() ? "" : ",") + made;
        if (!mods.active.empty()) entries += (entries.empty() ? "" : ",") + ("0:mods=" + mods.names());
        if (session->second_pair() != nullptr) entries += (entries.empty() ? "" : ",") + std::string("0:four-players=1");
        return entries;
    };
    const auto mod_names = [&] { return mods.names() + (session->second_pair() == nullptr ? "" : mods.active.empty() ? "four players" : " and four players"); };
    const auto frame = std::make_unique<hal::FrameBuffer>();
    bool slowdown = chosen.is_on("slowdown"), slowdown_at_start = slowdown;
    std::vector<SlowdownEvent> switches;
    session->set_pacing(slowdown ? runtime::Pacing::original : runtime::Pacing::fixed);
    session->set_direct_picture(chosen.is_on("direct-picture"));
    auto start = first_scene(chosen);
    const auto cannot_begin = [&options] {
        report_failure(options, "The game could not be started. Please report this.");
        return EXIT_FAILURE;
    };
    if (!session->power_on(start)) return cannot_begin();
    hal::FramePacer pacer;
    // The smooth or wide display, made anew for each choice of mods.
    std::optional<platform::Workers> workers;
    std::optional<runtime::SmoothScreen> screen;
    std::unique_ptr<runtime::SmoothDisplay> smooth;     // too large for the stack
    struct {
        bool smooth = false, wide = false;
        int rate = 0;           // pictures per second at most; 0: the screen's
        bool card = false;      // the new renderer
    } display;
    std::string display_problem;
    const auto use_look = [&] { platform.set_look({chosen.is_on("light"), chosen.is_on("tube")}); };
    const auto use_display = [&] {
        display = {chosen.is_on("smooth"), chosen.is_on("wide"), chosen.number("rate"), chosen.is_on("new-renderer")};
#ifdef __ANDROID__
        platform::want_fast_screen(display.smooth);
#endif
        smooth.reset();
        screen.reset();
        use_look();
        display_problem = platform.use_card(display.card) ? "" : "The new renderer does not work here: " + platform.card_error() + ". The usual one goes on.";
        platform.fill_window(display.wide);
        if (!display.smooth && !display.wide && platform.card() == nullptr) return;
        if (!workers) workers.emplace(4U);
        smooth = std::make_unique<runtime::SmoothDisplay>(*session, storage, &mods.rules, runtime::SmoothDisplay::Options{display.smooth, display.wide});
        screen.emplace(platform, platform, display.rate, [&workers](int parts, const std::function<void(int)>& part) { workers->run(parts, part); }, display.smooth);
        if (platform.card() != nullptr) screen->use_scenes(&platform);
    };
    use_display();
    if (display.wide) platform.fit_window(smooth->width());
    // `frame` is the exact picture that the last period showed.
    const auto update_frame = [&] { if (smooth && smooth->available()) smooth->exact_picture(*frame); };
    std::string message;
    std::string notice = !mod_problem.empty() ? mod_problem : !card_problem.empty() ? card_problem : display_problem;
    if (!display_problem.empty()) std::cerr << "MSlug2: " << display_problem << '\n';
    if (notice.empty() && !options.automated() && !touch && !kept.is_on("seen"))
        notice = "Escape shows the menu with all options and keys. " + key(Action::coin) + " inserts a coin, " + key(Action::start) + " starts.";
    unsigned notice_frames = notice.empty() ? 0U : 600U;
    runtime::ModMenu menu;
    runtime::GameMenu game_menu;
    menu.set_touch(touch);
    game_menu.set_touch(touch);
#ifdef __ANDROID__
    game_menu.set_phone(true);
#endif
    game_menu.set_names([&platform](bool button, int code) { return platform.code_name(button, code); });
    // Keeps an option that the player changed for the next time.
    const auto keep = [&](std::string_view name) {
        (void)kept.set(name, chosen.get(name));
        if (!options.automated()) write_options(options.home, kept);
    };
    const auto choose = [&](std::string_view name, bool on) {
        chosen.set_on(name, on);
        keep(name);
    };
    bool keys_from_menu = false;    // what closed the menu is not for the game
    bool auto_capture_done = false;
    unsigned capture_number = 0U;
    std::vector<InputEvent> inputs;
    hal::PadState previous_input{};
    bool have_input = false;
    RandomPlayer random_player(options.random_pads);
    std::ofstream record;
    const auto add_input = [&](const InputEvent& event) {
        inputs.push_back(event);
        if (options.record.empty()) return;
        if (inputs.size() == 1U) {      // the game has begun anew
            record = std::ofstream(to_path(options.record), std::ios::trunc);
            if (const auto found = found_at_start(); !found.empty()) record << found << ',';
        } else {
            record << ',';
        }
        write_input(record, event);
        record.flush();
    };

    // --- A game over the network ---
    runtime::OnlineMenu online_menu;
    online_menu.set_touch(touch);
    std::uint64_t leave_asked_ns = 0U, stalled = 0U;
    const auto show_period = [&](const hal::PadState& input) {
        if (smooth) smooth->run_period(input, *frame);
        else session->run_period(input, *frame);
    };
    const auto connect = [&](bool as_host) {
        std::random_device device;
        const auto secret = static_cast<std::uint64_t>(device()) << 32U | device();
        online = std::make_unique<OnlinePlay>(*session, show_period, runtime::game_fingerprint(storage, mods));
        online->hosted = as_host;
        const auto host_at = options.host_at.empty() ? std::string(chosen.get("port")) : options.host_at;
        if (!(as_host ? online->link.host(host_at) : online->link.join(online_menu.address()))) {
            std::cerr << "MSlug2: " << online->link.error() << '\n';
            online_menu.say(as_host ? std::vector<std::string>{"THIS PORT CANNOT BE USED.", "", "DOES ANOTHER GAME WAIT HERE?"}
                                    : std::vector<std::string>{"THERE IS NO MACHINE AT", online_menu.address()}, false);
            online.reset();
            return;
        }
        if (!as_host) {
            online->game.join(secret);
            online_menu.say({"CALLING", online_menu.address() + " ..."}, true);
            return;
        }
        runtime::OnlineTerms terms;
        terms.start = static_cast<std::uint8_t>(chosen.has("start") ? first_scene(chosen) : runtime::PowerOn::mission_menu);
        terms.slowdown = slowdown;
        terms.settings = operator_settings(chosen).write();
        online->game.host(terms, secret, static_cast<unsigned>(chosen.number("delay")));
        std::vector<std::string> lines{"WAITING FOR PLAYER 2", "", "PORT " + std::to_string(online->link.port()) + " OF"};
        // An address given with --host is the only one it can be reached at.
        if (const auto colon = options.host_at.rfind(':'); colon != std::string::npos) lines.push_back(options.host_at.substr(0U, colon));
        else for (const auto& address : platform::UdpLink::own_addresses()) lines.push_back(address);
        online_menu.say(std::move(lines), true);
    };
    const auto begin_online = [&] {
        const auto& terms = online->game.terms();
        online->begun = true;
        // Nothing of one machine may matter to the other: no scores, no card. Both have the host's settings.
        session->set_second_pair(nullptr);
        session->set_backup(nullptr);
        session->set_card(nullptr);
        session->set_settings(runtime::OperatorSettings::read(terms.settings));
        slowdown = slowdown_at_start = terms.slowdown;
        session->set_pacing(slowdown ? runtime::Pacing::original : runtime::Pacing::fixed);
        start = terms.start == static_cast<std::uint8_t>(runtime::PowerOn::machine) ? runtime::PowerOn::machine
            : terms.start == static_cast<std::uint8_t>(runtime::PowerOn::attract) ? runtime::PowerOn::attract : runtime::PowerOn::mission_menu;
        message.clear();
        inputs.clear();
        switches.clear();
        have_input = false;
        online->game.rollback().decided = [&](std::uint32_t period, const hal::PadState& input) {
            if (have_input && input == previous_input) return;
            add_input({period, input});
            previous_input = input;
            have_input = true;
        };
        const auto player = online->game.player() + 1U;
        notice = player == 1U ? "You are player 1. The other one is here."
            : touch ? "You are player 2. COIN inserts a coin, START joins the game." : "You are player 2. " + key(Action::coin) + " inserts a coin, " + key(Action::start) + " joins the game.";
        notice_frames = 480U;
        if (smooth) smooth->cut();
        return session->power_on(start);
    };
    // Back to this machine's own game, which begins anew.
    const auto end_online = [&] {
        online->game.leave();
        online.reset();
        platform.set_speed(1.0);
        slowdown = chosen.is_on("slowdown");
        session->set_pacing(slowdown ? runtime::Pacing::original : runtime::Pacing::fixed);
    };
    // Shows a menu over the picture that was last seen, in whatever way that is shown. False when the window is gone.
    const auto menu_layer = std::make_unique<hal::FrameBuffer>();
    const auto show_over_picture = [&](const auto& shown_menu) {
        if (!smooth) {
            *menu_layer = *frame;
            shown_menu.draw(*menu_layer, storage.tiles());
            return platform.present(*menu_layer, "");
        }
        runtime::clear_layer(*menu_layer);
        shown_menu.draw(*menu_layer, storage.tiles());
        smooth->show_menu(menu_layer.get());
        const bool good = screen->show_at(*smooth, 1.0, "");
        smooth->show_menu(nullptr);
        return good;
    };
    // One period of the menu; true while it stays open.
    const auto run_online_menu = [&](const platform::WindowEvents& events) {
        if (events.tap) {
            online_menu.tap(events.tap->x, events.tap->y);
            if (online_menu.wants_text()) platform.enter_text(false);       // the keyboard on the screen may have been closed: it comes again
        }
        const auto result = online_menu.step(platform.read_menu(), {events.text, events.erase, events.enter, events.escape});
        if (result == runtime::OnlineMenu::Result::host) connect(true);
        if (result == runtime::OnlineMenu::Result::join) {
            if (!options.automated()) write_line(save_dir / "online.txt", online_menu.address());
            connect(false);
        }
        if (result == runtime::OnlineMenu::Result::cancel) online.reset();
        if (online) {
            const auto now = platform.now_ns();
            if (!chosen.get("friend").empty() && online->hosted && now - online->knocked_ns > 1000000000U) {
                online->knocked_ns = now;
                online->link.knock(std::string(chosen.get("friend")));
            }
            if (online->game.exchange(now)) {
                online_menu.close();
                if (!begin_online()) return false;
            } else if (online->game.state() == runtime::OnlineGame::State::refused) {
                online_menu.say(refusal_text(online->game.refusal()), false);
                online.reset();
            }
        }
        platform.enter_text(online_menu.wants_text());
        return online_menu.is_open();
    };
    if (options.host || !options.join.empty()) {
        online_menu.open(options.join);
        connect(options.host);
    }

    const auto capture_current_frame = [&] {
        auto directory = diagnostic_dir;
        if (captures_apart) {
            std::error_code capture_error;
            // Monitored play sessions keep every manual capture, including across F5 restarts.
            do {
                ++capture_number;
                std::ostringstream name;
                name << "capture_" << std::setfill('0') << std::setw(4) << capture_number;
                directory = diagnostic_dir / name.str();
            } while (std::filesystem::exists(directory, capture_error));
            if (!std::filesystem::create_directory(directory, capture_error)) {
                notice = "Could not create capture directory.";
                notice_frames = 120U;
                return;
            }
        }
        const auto description = session->stopped() ? message : "Manual capture while game is running.";
        update_frame();
        const bool saved = save_diagnostics(directory, "native_capture", description, *session, inputs, switches, start, slowdown_at_start,
                                            found_at_start(), mod_names());
        const bool image_saved = platform::save_bmp(frame->pixels, video::kScreenWidth, shown(directory / "native_capture.bmp"));
        notice = saved && image_saved ? "Capture saved in build/." : "Could not save capture.";
        notice_frames = 120U;
    };
    for (int shown = 0; options.periods == 0 || shown < options.periods; ++shown) {
        const bool in_menu = menu.is_open() || online_menu.is_open() || game_menu.is_open();
        platform.show_menu_controls(in_menu);
        platform.catch_code(game_menu.wants_code());
        auto events = platform.poll_events();
        if (events.quit) break;
        if (events.full_screen) platform.set_full_screen(!platform.full_screen());
        // Escape, or a phone's way back, opens the menu and goes back in it.
        (in_menu ? events.escape : events.menu) |= events.menu || events.escape;
        if (playing_online()) {
            events.online = events.online || events.menu;       // twice leaves the game
        } else if (!in_menu && (events.menu || (events.returned && touch))) {
            update_frame();
            chosen.set_on("full-screen", platform.full_screen());
            if (!kept.is_on("seen")) choose("seen", true);
            game_menu.open(chosen);
            events = {};            // the Escape that opened it does not close it
        }
        if (game_menu.is_open()) {
            using Choice = runtime::GameMenu::Choice;
            if (events.tap) game_menu.tap(events.tap->x, events.tap->y);
            auto choice = game_menu.step(platform.read_menu(), {events.text, events.erase, events.enter, events.escape, events.key, events.button});
            auto changed = game_menu.changed();
            if (events.file) {
                const auto name = game_menu.wanted_file();
                const auto place = to_path(*events.file);
                std::error_code error;
                std::string problem;
                if (name == "roms" && !runtime::FileStorage{}.load(place, problem)) game_menu.say("That is not the game: " + problem);
                else if (name == "card-file" && std::filesystem::file_size(place, error) != runtime::MemoryCard::kBytes) game_menu.say("That is not a memory card of 2048 bytes.");
                else if (chosen.set(name, *events.file)) {
                    choice = Choice::changed;
                    changed = {name};
                    game_menu.say("");
                    if (name == "card-file") {
                        chosen.set_on("card", true);
                        changed.push_back("card");
                    }
                }
            }
            if (choice == Choice::file) platform.ask_for_file(runtime::PlayerOptions::find(game_menu.wanted_file())->kind == runtime::PlayerOptions::Kind::folder);
            if (choice == Choice::changed) {
                if (changed.empty()) {
                    kept.take_keys(chosen);
                    use_keys();
                    if (!options.automated()) write_options(options.home, kept);
                }
                for (const auto name : changed) {
                    keep(name);
                    // What only the new renderer or the new sound can do switches it on.
                    const bool look = name == "light" || name == "tube", mix = name == "music" || name == "effects" || name == "room" || name == "soft-samples";
                    if ((look && chosen.is_on(name)) || mix) {
                        chosen.set_on(look ? "new-renderer" : "new-sound", true);
                        keep(look ? "new-renderer" : "new-sound");
                    }
                    if (name == "sound" || name == "volume") use_sound();
                    if (name == "new-sound" || mix) use_mixer();
                    if (look) use_look();
                    if (name == "direct-picture") {
                        notice = chosen.is_on(name) ? "Drawn without the video chip." : "Drawn as by the original's video chip.";
                        notice_frames = 120U;
                    }
                    if (name == "full-screen") platform.set_full_screen(chosen.is_on(name));
                    if (name == "first-gamepad") platform.set_keys(chosen);
                    if (name == "scale") platform.set_window_scale(chosen.number(name));
                }
            }
            if (game_menu.is_open()) {
                platform.enter_text(game_menu.wants_text());
                if (!show_over_picture(game_menu)) break;
                pacer.wait_next_frame(platform);
                continue;
            }
            if (choice == Choice::quit) break;
            keys_from_menu = true;
            events = {};
            events.missions = choice == Choice::missions;
            events.restart = choice == Choice::restart;
            events.mods = choice == Choice::mods;
            events.online = choice == Choice::online;
        }
        if (events.other_rate && display.smooth && !screen->suits_screen()) use_display();
        if (events.online && !menu.is_open() && !online_menu.is_open()) {
            if (!playing_online()) {
                update_frame();
                online_menu.open(read_line(save_dir / "online.txt"));
            } else if (platform.now_ns() - leave_asked_ns < 4000000000U) {
                end_online();
                events.restart = true;
                notice_frames = 0U;
            } else {
                leave_asked_ns = platform.now_ns();
                notice = touch ? "MENU once more leaves the online game." : "Escape once more leaves the online game.";
                notice_frames = 240U;
            }
        }
        if (online_menu.is_open()) {
            if (run_online_menu(events)) {
                if (!show_over_picture(online_menu)) break;
                pacer.wait_next_frame(platform);
                continue;
            }
            keys_from_menu = true;
            events = {};
        }
        // What would change the game of one player only.
        if (playing_online() && (events.mods || events.restart || events.missions || events.slowdown)) {
            if (online->game.state() == runtime::OnlineGame::State::left && (events.restart || events.missions)) {
                end_online();
            } else {
                events.mods = events.restart = events.missions = events.slowdown = false;
                notice = touch ? "Not in an online game. MENU leaves it." : "Not in an online game. Escape leaves it.";
                notice_frames = 180U;
            }
        }
        bool new_mods = false;
        if (events.mods && !menu.is_open()) {
            std::vector<std::string> active;
            for (const auto& mod : mods.active) active.push_back(mod.id);
            update_frame();
            const auto about = [](std::string_view name) { return runtime::PlayerOptions::find(name)->about; };
            menu.open(runtime::find_mods(mods_dir()), active,
                      {{"No slowdown", "Steady speed even where the original slowed down.", !chosen.is_on("slowdown")},
                       {"Smooth movement", about("smooth"), chosen.is_on("smooth")},
                       {"Wide picture", about("wide"), chosen.is_on("wide")},
                       {"Four players", about("four-players"), chosen.is_on("four-players"), true}});
        } else if (menu.is_open()) {
            auto pads = platform.read_menu();
            if (events.escape || events.mods) pads.pads[0] = hal::kPadB;
            if (events.tap) menu.tap(events.tap->x, events.tap->y);
            const auto result = menu.step(pads);
            if (result == runtime::ModMenu::Result::open) {
                if (!show_over_picture(menu)) break;
                pacer.wait_next_frame(platform);
                continue;
            }
            keys_from_menu = true;
            if (menu.is_on(0U) == chosen.is_on("slowdown")) choose("slowdown", !menu.is_on(0U));
            if (menu.is_on(1U) != chosen.is_on("smooth")) choose("smooth", menu.is_on(1U));
            if (menu.is_on(2U) != chosen.is_on("wide")) choose("wide", menu.is_on(2U));
            if (menu.is_on(3U) != chosen.is_on("four-players")) choose("four-players", menu.is_on(3U));
            if (result == runtime::ModMenu::Result::apply) {
                write_choice(save_dir / "mods.txt", menu.chosen());
                if (!load_game(menu.chosen())) return EXIT_FAILURE;
                use_display();
                new_mods = true;
                notice = !mod_problem.empty() ? mod_problem : mods.active.empty() ? "The original game." : "Playing with " + mods.names() + ".";
                if (mod_problem.empty() && chosen.is_on("four-players")) notice = (mods.active.empty() ? "" : notice + ' ') + "Players 3 and 4 join with Start.";
                notice_frames = mod_problem.empty() ? 180U : 480U;
            }
        }
        if (events.restart || events.missions || new_mods) {
            start = events.missions ? runtime::PowerOn::mission_menu : first_scene(chosen);
            use_choices();
            if (!card_problem.empty()) {
                notice = card_problem + '.';
                notice_frames = 480U;
            }
            if (!session->power_on(start)) return cannot_begin();
            message.clear();
            inputs.clear();
            switches.clear();
            slowdown_at_start = slowdown;
            have_input = false;
            if (smooth) smooth->cut();
        }
        if (events.smooth) choose("smooth", !chosen.is_on("smooth"));
        if (events.wide) choose("wide", !chosen.is_on("wide"));
        if (events.slowdown) choose("slowdown", !chosen.is_on("slowdown"));
        const bool card_gone = display.card && platform.card() == nullptr && display_problem.empty();
        if (card_gone) chosen.set_on("new-renderer", false);        // for this time only
        if (display.smooth != chosen.is_on("smooth") || display.wide != chosen.is_on("wide") || display.rate != chosen.number("rate") || display.card != chosen.is_on("new-renderer")) {
            update_frame();
            const bool other_shape = display.wide != chosen.is_on("wide"), other_card = display.card != chosen.is_on("new-renderer");
            use_display();
            if (other_shape) platform.fit_window(smooth ? smooth->width() : video::kScreenWidth);
            if (!new_mods) {
                notice = display.wide ? "Wide picture" : "";
                if (display.smooth) notice += (notice.empty() ? "Smooth display, " : ", smooth, ") + std::to_string(static_cast<int>(screen->rate() + 0.5)) + " pictures per second";
                notice = notice.empty() ? "The original's picture." : notice + ".";
                if (other_card) notice += platform.card() != nullptr ? " Drawn by your graphics card." : " Drawn as before.";
                notice_frames = 120U;
            }
            if (card_gone) display_problem = "The graphics card does not answer any more: " + platform.card_error() + ". The usual renderer goes on.";
            if (!display_problem.empty()) {
                std::cerr << "MSlug2: " << display_problem << '\n';
                notice = display_problem;
                notice_frames = 480U;
                if (card_gone) display_problem.clear();
            }
        }
        // Again and again: a game over the network goes back in time, and then to what was chosen at that time.
        session->set_direct_picture(chosen.is_on("direct-picture"));
        // In a game over the network the host's choice counts.
        if (!playing_online() && slowdown != chosen.is_on("slowdown")) {
            slowdown = !slowdown;
            session->set_pacing(slowdown ? runtime::Pacing::original : runtime::Pacing::fixed);
            if (!session->stopped()) switches.push_back({session->periods(), slowdown});
            if (!new_mods) {
                notice = slowdown ? "Slowdown on, like the original." : "Slowdown off.";
                notice_frames = 120U;
            }
        }
        if (events.mute) {
            chosen.set_on("sound", !chosen.is_on("sound"));     // for this time only
            use_sound();
            notice = chosen.is_on("sound") ? "Sound on." : "Sound off.";
            notice_frames = 120U;
        }
        // Capture the frame the player saw when pressing F6, before advancing to the next display period.
        const bool capture_after_first_frame = events.capture && session->periods() == 0U;
        if (events.capture && !capture_after_first_frame) capture_current_frame();
        const bool was_running = !session->stopped();
        const bool for_four = session->second_pair() != nullptr;
        auto input = options.random_pads == 0 ? platform.read() : for_four ? random_player.read_four() : random_player.read();
        if (!for_four) {
            input.more_pads = {};
            input.start_select &= static_cast<std::uint8_t>(~(hal::kStart3 | hal::kStart4));
        }
        keys_from_menu = keys_from_menu && input != hal::PadState{};
        if (keys_from_menu) input = {};
        if (was_running && !playing_online() && (!have_input || input != previous_input)) {
            add_input({session->periods(), input});
            previous_input = input;
            have_input = true;
        }
        bool ran = true;        // false: the picture stays until the other machine's controls have come
        if (playing_online()) {
            auto& game = online->game;
            const auto now = platform.now_ns();
            (void)game.exchange(now);
            ran = game.run_period(now, input);
            const auto later = game.slow_down_ns();
            pacer.delay(later);
            platform.set_speed(1.0 / (1.0 + static_cast<double>(later) * video::kFrameRateHz / 1e9));
            if (game.state() == runtime::OnlineGame::State::left && !online->told_left) {
                online->told_left = true;
                notice = "The other player is gone. You can go on alone. " + std::string(touch ? "MENU" : "Escape") + " twice leaves the online game.";
                notice_frames = 480U;
            } else if (game.drifted() && !online->told_drifted) {
                online->told_drifted = true;
                notice = std::string("The two games are not the same any more. Please report this") + (touch ? "." : "; " + key(Action::capture) + " saves what happened.");
                notice_frames = 900U;
            } else if (!ran && game.silence_s(now) > 1.0) {
                notice = "Waiting for the other player ...";
                notice_frames = 30U;
            }
        } else {
            show_period(input);
        }
        if (playing_online() && !session->stopped()) message.clear();       // a guess that led to a stop was wrong
        if (ran) {
            platform.play(mixer ? mixer->mix() : session->sound());
        } else {
            ++stalled;
            --shown;
            if (options.unpaced) platform.sleep_until_ns(platform.now_ns() + 1000000U);
        }
        if (was_running && session->stopped()) {
            message = "Stopped after " + std::to_string(session->logic_frames()) + " game frames: " +
                runtime::describe(session->stop()) + (touch ? ". MENU has a way to start again." : ". " + key(Action::restart) + " restarts.");
            (void)save_diagnostics(diagnostic_dir, "native_stop", message, *session, inputs, switches, start, slowdown_at_start,
                                   found_at_start(), mod_names());
            std::cout << message << std::endl;
        }
        const bool auto_capture = !auto_capture_done && options.capture_at > 0 &&
            session->periods() == static_cast<std::uint64_t>(options.capture_at);
        if (capture_after_first_frame || auto_capture) {
            if (auto_capture) auto_capture_done = true;
            capture_current_frame();
        }
        const auto& text = notice_frames != 0U ? notice : message;
        const bool pictures = smooth && smooth->available();
        const auto next_begins = options.unpaced ? 0U : pacer.next_frame(platform);
        bool good = true;
        if (!options.unpaced && pacer.leave_out(platform, next_begins)) {}      // too late for it
        else if (!pictures) good = platform.present(*frame, text);
        else if (!ran) good = screen->show_at(*smooth, 1.0, text);
        else if (options.unpaced && !smooth->glides()) good = screen->show_at(*smooth, 1.0, text);
        else if (options.unpaced) for (const double phase : {0.0, 0.25, 0.5, 0.75}) good = good && screen->show_at(*smooth, phase, text);
        else good = screen->show(*smooth, next_begins, text);
        if (!good) {
            report_failure(options, "The picture cannot be shown any more: " + platform.error());
            return EXIT_FAILURE;
        }
        if (notice_frames != 0U) --notice_frames;
        if (!options.unpaced && (!pictures || !ran)) platform.sleep_until_ns(next_begins);
    }
    if (playing_online()) {
        const auto& game = online->game;
        const auto& rollback = game.rollback();
        std::cout << "Online: player " << game.player() + 1U << ", " << rollback.now() << " periods, ping " << game.ping_ms() << " ms, delay " << game.delay() << ", corrected "
                  << rollback.statistics().corrections << " times by up to " << rollback.statistics().farthest << ", waited " << stalled << " periods, " << (game.drifted() ? "DIFFERENT" : "the same") << ", checked:";
        for (const auto& check : rollback.checks())
            if (check.period != 0U) std::cout << ' ' << std::dec << check.period << '=' << std::hex << check.sum;
        std::cout << std::dec << std::endl;
        online->game.leave();
    }
    if (!session->stopped()) std::cout << "Ran " << session->logic_frames() << " game frames without a stop" << std::endl;
    if (screen) std::cout << (display.smooth ? "Smooth display: " : display.wide ? "Wide display: " : "New renderer: ") << screen->pictures() << " pictures at " << screen->rate() << " per second" << std::endl;
    update_frame();
    if (online_menu.is_open()) {
        online_menu.draw(*frame, storage.tiles());
        runtime::clear_layer(*menu_layer);
        online_menu.draw(*menu_layer, storage.tiles());
        if (smooth) smooth->show_menu(menu_layer.get());
    }
    // The last picture: the wide one if it was on the screen.
    std::vector<std::uint32_t> wide;
    int wide_width = 0;
    if (smooth && display.wide && (smooth->available() || online_menu.is_open())) {
        const auto view = smooth->unmoved_view(1);
        wide_width = view.width;
        wide.resize(static_cast<std::size_t>(wide_width * video::kScreenHeight));
        smooth->draw_unmoved(false, view, 1, 0, video::kScreenHeight, wide);
    }
    if (!options.screenshot.empty() && !(wide.empty() ? platform::save_bmp(frame->pixels, video::kScreenWidth, options.screenshot)
                                                      : platform::save_bmp(wide, wide_width, options.screenshot))) {
        std::cerr << "MSlug2: " << platform.error() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

}  // namespace

int main(int argc, char** argv) {
#ifdef __ANDROID__
    mslug2::platform::write_to_log();
#endif
    Options options;
    if (!parse_options(argc, argv, options)) {
        std::cerr << kUsage;
        return EXIT_FAILURE;
    }
    leave_own_console();
    try {
        return play(options);
    } catch (const std::exception& error) {     // the memory, or a name of a file that cannot be used
        report_failure(options, std::string("Something went wrong: ") + error.what());
        return EXIT_FAILURE;
    }
}
