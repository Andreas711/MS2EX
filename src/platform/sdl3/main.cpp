// MSlug2: plays the game natively from cartridge power-on, with sound. Runs that end by themselves are silent.
//
// Keyboard: arrows move, Z shoots (A), X jumps (B), C throws a grenade (C), V is D, Enter is start, 5 inserts a coin.
// Backspace is select. F4 shows the mods, F5 restarts, F7 turns the smooth display on and off, F8 is for a game over the network,
// F9 turns the wide picture on and off, F11 toggles full screen, M turns the sound off and on, Escape quits. Gamepads: first
// player 1, then player 2; Back inserts a coin.

#include "mslug2/runtime/file_storage.h"
#include "mslug2/runtime/game_session.h"
#include "mslug2/runtime/host_text.h"
#include "mslug2/runtime/memory_card.h"
#include "mslug2/runtime/mod_menu.h"
#include "mslug2/runtime/mods.h"
#include "mslug2/runtime/online_game.h"
#include "mslug2/runtime/online_menu.h"
#include "mslug2/runtime/operator_settings.h"
#include "mslug2/runtime/session_machine.h"
#include "mslug2/runtime/smooth_screen.h"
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
    int scale = 3;
    int periods = 0;               // exit after this many display periods; 0 = run until closed
    int capture_at = 0;            // automated diagnostic capture at this display period
    bool unpaced = false;          // automated diagnostics only
    mslug2::runtime::PowerOn start = mslug2::runtime::PowerOn::machine;
    bool start_explicit = false;
    bool host = false;             // a game over the network, as player 1
    std::string host_at, join, friend_at;
    int delay = 0;                 // periods until a press counts online; 0: by itself
    std::string record;            // the controls, written as they are used: for a fault that leaves no capture
    int random_pads = 0;           // seed of a player that presses anything, for automated tests
    bool silent = false;           // no sound device
    bool slowdown = true;          // take as long as the original over busy frames
    bool smooth = false, smooth_explicit = false;   // pictures between the game's own
    bool wide = false, wide_explicit = false;       // more to see on both sides
    int rate = 0;                  // pictures per second with the smooth display; 0: the screen's
    int volume = 100;              // percent
    std::filesystem::path save;    // the high scores' file
    bool save_explicit = false, no_save = false;
    std::filesystem::path card;    // the memory card in the slot; empty: none
    mslug2::runtime::OperatorSettings settings;    // the arcade operator's
    std::filesystem::path mods_dir;
    std::vector<std::string> mods;                 // --mods; otherwise the ones chosen in the menu last time
    bool mods_explicit = false;
    // Automated runs never open a sound device.
    bool automated() const { return unpaced || periods != 0 || capture_at != 0; }
    bool audible() const { return !silent && !automated(); }
    // Nor do they touch the player's high scores, unless --save names a file.
    bool saves() const { return !no_save && (save_explicit || !automated()); }
};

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
    bool begun = false, told_left = false, told_drifted = false;
};

std::vector<std::string> refusal_text(mslug2::runtime::OnlineGame::Refusal refusal) {
    using Refusal = mslug2::runtime::OnlineGame::Refusal;
    if (refusal == Refusal::other_version) return {"THE OTHER MACHINE HAS ANOTHER", "VERSION OF THIS PROGRAM."};
    if (refusal == Refusal::other_game) return {"THE OTHER MACHINE HAS OTHER", "MODS OR ANOTHER ROM SET.", "", "BOTH NEED THE SAME (KEY F4)."};
    return {"NOBODY ANSWERS THERE.", "", "IS THE ADDRESS RIGHT, AND DOES", "THE HOST WAIT FOR A PLAYER?", "", "A FIREWALL MAY BE IN THE WAY.", "TRY IT WITH YOU AS THE HOST."};
}

// Diagnostics record inputs from power-on under build/.
void write_input(std::ostream& out, const InputEvent& event) {
    out << std::dec << event.period << ':' << std::hex << static_cast<unsigned>(event.input.pads[0]) << ':'
        << static_cast<unsigned>(event.input.start_select) << ':' << static_cast<unsigned>(event.input.pads[1]) << std::dec;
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
    report.flush();
    const bool ok = data_ok && static_cast<bool>(report);
    if (!ok) std::cerr << "MSlug2: could not write diagnostics in " << directory << '\n';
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
    std::error_code error;
    if (path.has_parent_path()) std::filesystem::create_directories(path.parent_path(), error);
    std::ofstream file(path, std::ios::trunc);
    for (const auto& id : ids) file << id << '\n';
    if (!file.flush()) std::cerr << "MSlug2: could not keep the choice of mods in " << path << '\n';
}

// Presses anything, and Start and a coin now and then.
class RandomPlayer {
public:
    explicit RandomPlayer(int seed) : random_(static_cast<unsigned>(seed)) {}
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
    std::mt19937 random_;
    mslug2::hal::PadState pads_{};
    unsigned left_ = 0U;
};

// The host's address that was typed last time.
std::string read_line(const std::filesystem::path& path) {
    std::ifstream file(path);
    std::string line;
    std::getline(file, line);
    return line.size() <= 60U ? line : "";
}
void write_line(const std::filesystem::path& path, const std::string& line) {
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    std::ofstream(path, std::ios::trunc) << line << '\n';
}

// What of the display was on last time: "smooth", "wide", both, or "original".
bool read_display(const std::filesystem::path& path, std::string_view what) {
    std::ifstream file(path);
    for (std::string word; file >> word;) if (word == what) return true;
    return false;
}
void write_display(const std::filesystem::path& path, bool smooth, bool wide) {
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    std::ofstream file(path, std::ios::trunc);
    file << (smooth && wide ? "smooth wide" : smooth ? "smooth" : wide ? "wide" : "original") << '\n';
}

constexpr const char* kUsage =
    "usage: MSlug2 [--roms PLACE] [--scale N] [--periods N] [--screenshot FILE.bmp] [--missions] [--attract] [--unpaced]\n"
    "              [--volume N] [--silent] [--no-slowdown] [--smooth | --no-smooth] [--rate N] [--wide | --no-wide]\n"
    "              [--save FILE] [--no-save] [--card FILE] [--host [PORT] | --join ADDRESS] [--friend ADDRESS] [--delay N]\n"
    "              [--mods NAME,NAME | --no-mods] [--mods-dir DIR]\n"
    "              [--lives N] [--difficulty N] [--continues on|off] [--play-time N] [--blood on|off] [--demo-sound on|off]\n"
    "              [--how-to-play on|off] [--show none|level|credits|both] [--language NAME]\n"
    "  --roms PLACE      the ROM set: mslug2.zip, or a folder with it or with the files of tools/extract_rom.py\n"
    "                    (default ROM/extracted or ROM/mslug2.zip, here, beside the program or above it)\n"
    "  --volume N        sound volume in percent, 0 to 100 (default 100; M turns the sound off and on)\n"
    "  --silent          open no sound device\n"
    "  --no-slowdown     steady speed even where the original slowed down (key F3 switches during play)\n"
    "  --smooth          show movement at the screen's rate, 240 Hz for example, instead of the game's 30 pictures per second\n"
    "                    (key F7 switches during play; the game itself stays the same, see docs/smooth-display.md)\n"
    "  --no-smooth       every picture exactly as the original shows it (the default until F7 is pressed)\n"
    "  --rate N          pictures per second with --smooth, 30 to 1000 (default: the screen's)\n"
    "  --wide            fill the window, with up to 448 pixels on a line instead of 320 (key F9 switches during play; the game\n"
    "                    itself stays the same, see docs/widescreen.md)\n"
    "  --no-wide         the original's width (the default until F9 is pressed)\n"
    "  --save FILE       where the high scores are kept (default save/mslug2.sav beside the ROM directory)\n"
    "  --no-save         begin with the default high scores and keep none\n"
    "  --card FILE       a memory card in the machine's slot: 2048 bytes, as MAME keeps them; a new file is a new card\n"
    "  --mods A,B        play with these mods, whatever the menu says (key F4 shows the menu; see docs/modding.md)\n"
    "  --no-mods         play the original game\n"
    "  --mods-dir DIR    where the mods are (default mods beside the ROM directory)\n"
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
    for (int i = 1; i < argc; ++i) {
        const std::string_view name = argv[i];
        if (name == "--unpaced") { options.unpaced = true; continue; }
        if (name == "--missions") { options.start = mslug2::runtime::PowerOn::mission_menu; options.start_explicit = true; continue; }
        if (name == "--attract") { options.start = mslug2::runtime::PowerOn::attract; options.start_explicit = true; continue; }
        if (name == "--silent") { options.silent = true; continue; }
        if (name == "--no-slowdown") { options.slowdown = false; continue; }
        if (name == "--smooth" || name == "--no-smooth") { options.smooth = name == "--smooth"; options.smooth_explicit = true; continue; }
        if (name == "--wide" || name == "--no-wide") { options.wide = name == "--wide"; options.wide_explicit = true; continue; }
        if (name == "--no-save") { options.no_save = true; continue; }
        if (name == "--no-mods") { options.mods.clear(); options.mods_explicit = true; continue; }
        const bool last = i + 1 >= argc || std::string_view(argv[i + 1]).starts_with("--");
        if (const auto setting = name.substr(std::min<std::size_t>(name.size(), 2U));
            name.starts_with("--") && mslug2::runtime::OperatorSettings::knows(setting)) {
            // "--blood" alone means on.
            if (last && !mslug2::runtime::OperatorSettings::is_switch(setting)) return false;
            if (!options.settings.set(setting, last ? "on" : argv[++i])) {
                std::cerr << "MSlug2: " << name << " does not take \"" << argv[i] << "\"\n";
                return false;
            }
            continue;
        }
        if (name == "--host") {
            options.host = true;
            if (!last) options.host_at = argv[++i];
            continue;
        }
        if (i + 1 >= argc) return false;
        const std::string value = argv[++i];
        const auto number = [&](int& out, int low, int high) {
            const auto [end, code] = std::from_chars(value.data(), value.data() + value.size(), out);
            return code == std::errc{} && end == value.data() + value.size() && out >= low && out <= high;
        };
        if (name == "--roms") { options.roms = value; options.roms_explicit = true; }
        else if (name == "--diagnostics-dir") options.diagnostics = value;
        else if (name == "--save") { options.save = value; options.save_explicit = true; }
        else if (name == "--card") options.card = value;
        else if (name == "--mods") { options.mods = mslug2::runtime::split_mod_list(value); options.mods_explicit = true; }
        else if (name == "--mods-dir") options.mods_dir = value;
        else if (name == "--screenshot") options.screenshot = value;
        else if (name == "--scale") { if (!number(options.scale, 1, 16)) return false; }
        else if (name == "--join") options.join = value;
        else if (name == "--friend") options.friend_at = value;
        else if (name == "--delay") { if (!number(options.delay, 1, 10)) return false; }
        else if (name == "--record") options.record = value;
        else if (name == "--random-pads") { if (!number(options.random_pads, 1, 1000000)) return false; }
        else if (name == "--rate") { if (!number(options.rate, 30, 1000)) return false; }
        else if (name == "--volume") { if (!number(options.volume, 0, 100)) return false; }
        else if (name == "--periods") { if (!number(options.periods, 1, 1 << 30)) return false; }
        else if (name == "--capture-at") { if (!number(options.capture_at, 1, 1 << 30)) return false; }
        else return false;
    }
    return !options.host || options.join.empty();
}

// The game, and the folder with it that also holds mods, save and build: the current one, the program's, or one above that, so
// that a build can be started from anywhere. Explicit paths stay as they are.
void locate_game(Options& options) {
    if (options.roms_explicit) return;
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
    options.program = std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(base)));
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

}  // namespace

int main(int argc, char** argv) {
    using namespace mslug2;
    Options options;
    if (!parse_options(argc, argv, options)) {
        std::cerr << kUsage;
        return EXIT_FAILURE;
    }
    leave_own_console();
    locate_game(options);
    if (options.roms.empty()) {
        report_failure(options, "Metal Slug 2 was not found. MS2EX needs your own copy of the game.\n\nPut mslug2.zip (NGM-2410) into this folder:\n" +
                                    runtime::shown((options.program / "ROM").make_preferred()));
        return EXIT_FAILURE;
    }
    const auto build_dir = options.home / "build";
    const auto save_dir = build_dir.parent_path() / "save";
    if (options.mods_dir.empty()) {
        std::error_code error;
        options.mods_dir = build_dir.parent_path() / "mods";
        const auto beside_roms = std::filesystem::absolute(options.roms, error).lexically_normal().parent_path().parent_path() / "mods";
        if (!std::filesystem::is_directory(options.mods_dir, error) && std::filesystem::is_directory(beside_roms, error)) options.mods_dir = beside_roms;
    }
    const bool default_diagnostics = options.diagnostics.empty();
    if (default_diagnostics) options.diagnostics = build_dir;
    std::error_code path_error;
    const auto allowed = std::filesystem::weakly_canonical(build_dir, path_error);
    if (path_error) { std::cerr << "MSlug2: cannot resolve build directory\n"; return EXIT_FAILURE; }
    const auto diagnostic_dir = std::filesystem::weakly_canonical(options.diagnostics, path_error);
    const auto relative = diagnostic_dir.lexically_relative(allowed);
    if (path_error || relative.empty() || *relative.begin() == ".." ||
        (!default_diagnostics && !std::filesystem::is_directory(diagnostic_dir))) {
        std::cerr << "MSlug2: diagnostics directory must exist inside build/\n"; return EXIT_FAILURE;
    }
    runtime::FileStorage storage;
    runtime::ModSet mods;
    std::string title, mod_problem;
    // Loads the ROM set afresh and changes it as these mods want. A mod with a mistake is left out and reported.
    const auto load_game = [&](const std::vector<std::string>& ids) {
        std::string error;
        if (!storage.load(options.roms, error)) {
            report_failure(options, "Metal Slug 2 could not be loaded: " + error + '.');
            return false;
        }
        const bool good = runtime::load_mods(storage.data(), options.mods_dir, ids, mods);
        for (const auto& message : mods.messages) std::cerr << "MSlug2: " << message << '\n';
        mod_problem = good ? "" : mods.messages.front();
        storage.set_replacement_sounds(mods.sounds);
        title = "MS2EX - 5: coin, Enter: start, F2: mission menu, F3: slowdown, F4: mods, F7: smooth, F8: online, F9: wide";
        if (!mods.active.empty()) title += " - with " + mods.names();
        return good || !options.automated();
    };
    // The menu's choice counts for play only, never for automated runs.
    if (!options.mods_explicit && !options.automated()) options.mods = read_choice(save_dir / "mods.txt");
    if (!options.smooth_explicit && !options.automated()) options.smooth = read_display(save_dir / "display.txt", "smooth");
    if (!options.wide_explicit && !options.automated()) options.wide = read_display(save_dir / "display.txt", "wide");
    if (!load_game(options.mods)) return EXIT_FAILURE;
    platform::SdlPlatform platform;
    if (!platform.open(title, options.scale)) {
        report_failure(options, "No window could be opened: " + platform.error());
        return EXIT_FAILURE;
    }

    const float volume = static_cast<float>(options.volume) / 100.0F;
    if (options.audible() && !platform.open_audio(volume))
        std::cerr << "MSlug2: no sound device, playing silently: " << platform.error() << '\n';
    bool muted = false;

    std::optional<RecordedBackup> backup;
    RecordedBackup card_file(options.card, RecordedBackup::Format::plain, "memory card");
    const auto session = std::make_unique<runtime::GameSession>(storage);
    // Scores made with mods stay apart from the others.
    const auto use_mods = [&] {
        session->set_rules(&mods.rules);
        if (!options.saves()) return;
        const auto file = options.save_explicit ? options.save : save_dir / (mods.active.empty() ? "mslug2.sav" : "mslug2_mods.sav");
        session->set_backup(&backup.emplace(file, RecordedBackup::Format::checked, "high scores"));
    };
    use_mods();
    std::optional<runtime::MemoryCard> card;
    if (!options.card.empty()) {
        std::error_code no_file;
        const auto size = std::filesystem::file_size(options.card, no_file);
        if (!no_file && size != runtime::MemoryCard::kBytes) {
            std::cerr << "MSlug2: " << runtime::shown(options.card) << " is not a memory card of 2048 bytes\n";
            return EXIT_FAILURE;
        }
        session->set_card(&card.emplace(card_file));
    }
    session->set_settings(options.settings);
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
        if (card) entries += (entries.empty() ? "" : ",") + card_file.script_entry("card");
        if (const auto made = options.settings.script_entries(); !made.empty()) entries += (entries.empty() ? "" : ",") + made;
        if (!mods.active.empty()) entries += (entries.empty() ? "" : ",") + ("0:mods=" + mods.names());
        return entries;
    };
    const auto frame = std::make_unique<hal::FrameBuffer>();
    bool slowdown = options.slowdown, slowdown_at_start = slowdown;
    std::vector<SlowdownEvent> switches;
    session->set_pacing(slowdown ? runtime::Pacing::original : runtime::Pacing::fixed);
    auto start = options.start;
    if (!session->power_on(start)) { std::cerr << "MSlug2: cartridge boot failed\n"; return EXIT_FAILURE; }
    hal::FramePacer pacer;
    // The smooth or wide display, made anew for each choice of mods.
    std::optional<platform::Workers> workers;
    std::optional<runtime::SmoothScreen> screen;
    std::unique_ptr<runtime::SmoothDisplay> smooth;     // too large for the stack
    const auto use_display = [&] {
        smooth.reset();
        screen.reset();
        platform.fill_window(options.wide);
        if (!options.smooth && !options.wide) return;
        if (!workers) workers.emplace(4U);
        smooth = std::make_unique<runtime::SmoothDisplay>(*session, storage, &mods.rules, runtime::SmoothDisplay::Options{options.smooth, options.wide});
        screen.emplace(platform, platform, options.rate, [&workers](int parts, const std::function<void(int)>& part) { workers->run(parts, part); }, options.smooth);
    };
    use_display();
    if (options.wide) platform.fit_window(smooth->width());
    // `frame` is the exact picture that the last period showed.
    const auto update_frame = [&] { if (smooth && smooth->available()) smooth->exact_picture(*frame); };
    std::string message;
    std::string notice = mod_problem;
    unsigned notice_frames = notice.empty() ? 0U : 480U;
    runtime::ModMenu menu;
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
            record = std::ofstream(options.record, std::ios::trunc);
            if (const auto found = found_at_start(); !found.empty()) record << found << ',';
        } else {
            record << ',';
        }
        write_input(record, event);
        record.flush();
    };

    // --- A game over the network ---
    runtime::OnlineMenu online_menu;
    std::uint64_t leave_asked_ns = 0U, stalled = 0U;
    const auto show_period = [&](const hal::PadState& input) {
        if (smooth) smooth->run_period(input, *frame);
        else session->run_period(input, *frame);
    };
    const auto connect = [&](bool as_host) {
        std::random_device device;
        const auto secret = static_cast<std::uint64_t>(device()) << 32U | device();
        online = std::make_unique<OnlinePlay>(*session, show_period, runtime::game_fingerprint(storage, mods));
        if (!(as_host ? online->link.host(options.host_at) : online->link.join(online_menu.address()))) {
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
        terms.start = static_cast<std::uint8_t>(options.start_explicit ? options.start : runtime::PowerOn::mission_menu);
        terms.slowdown = slowdown;
        terms.settings = options.settings.write();
        online->game.host(terms, secret, static_cast<unsigned>(options.delay));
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
            if (have_input && input.pads == previous_input.pads && input.start_select == previous_input.start_select) return;
            add_input({period, input});
            previous_input = input;
            have_input = true;
        };
        const auto player = online->game.player() + 1U;
        platform.set_title(title + " - online, player " + std::to_string(player));
        notice = player == 1U ? "You are player 1. The other one is here." : "You are player 2. 5 inserts a coin, Enter joins the game.";
        notice_frames = 480U;
        if (smooth) smooth->cut();
        return session->power_on(start);
    };
    // Back to this machine's own game, which begins anew.
    const auto end_online = [&] {
        online->game.leave();
        online.reset();
        platform.set_speed(1.0);
        slowdown = options.slowdown;
        session->set_pacing(slowdown ? runtime::Pacing::original : runtime::Pacing::fixed);
        session->set_settings(options.settings);
        if (backup) session->set_backup(&*backup);
        if (card) session->set_card(&*card);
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
        const auto result = online_menu.step(platform.read(), {events.text, events.erase, events.enter, events.escape});
        if (result == runtime::OnlineMenu::Result::host) connect(true);
        if (result == runtime::OnlineMenu::Result::join) {
            if (!options.automated()) write_line(save_dir / "online.txt", online_menu.address());
            connect(false);
        }
        if (result == runtime::OnlineMenu::Result::cancel) online.reset();
        if (online) {
            const auto now = platform.now_ns();
            if (!options.friend_at.empty() && options.host && now - online->knocked_ns > 1000000000U) {
                online->knocked_ns = now;
                online->link.knock(options.friend_at);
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
        if (!options.diagnostics.empty() && diagnostic_dir != allowed) {
            // Monitored play sessions keep every manual capture, including across F5 restarts.
            do {
                ++capture_number;
                std::ostringstream name;
                name << "capture_" << std::setfill('0') << std::setw(4) << capture_number;
                directory = diagnostic_dir / name.str();
            } while (std::filesystem::exists(directory));
            std::error_code capture_error;
            if (!std::filesystem::create_directory(directory, capture_error)) {
                notice = "Could not create capture directory.";
                notice_frames = 120U;
                return;
            }
        }
        const auto description = session->stopped() ? message : "Manual capture while game is running.";
        update_frame();
        const bool saved = save_diagnostics(directory, "native_capture", description, *session, inputs, switches, start, slowdown_at_start,
                                            found_at_start(), mods.names());
        const bool image_saved = platform::save_bmp(frame->pixels, video::kScreenWidth, (directory / "native_capture.bmp").string());
        notice = saved && image_saved ? "Capture saved in build/." : "Could not save capture.";
        notice_frames = 120U;
    };
    for (int shown = 0; options.periods == 0 || shown < options.periods; ++shown) {
        auto events = platform.poll_events();
        if (events.quit || (events.escape && !menu.is_open() && !online_menu.is_open())) break;
        if (events.online && !menu.is_open() && !online_menu.is_open()) {
            if (!playing_online()) {
                update_frame();
                online_menu.open(read_line(save_dir / "online.txt"));
            } else if (platform.now_ns() - leave_asked_ns < 4000000000U) {
                end_online();
                events.restart = true;
            } else {
                leave_asked_ns = platform.now_ns();
                notice = "F8 once more leaves the online game.";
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
                notice = "Not in an online game. F8 leaves it.";
                notice_frames = 180U;
            }
        }
        bool new_mods = false;
        if (events.mods && !menu.is_open()) {
            std::vector<std::string> active;
            for (const auto& mod : mods.active) active.push_back(mod.id);
            update_frame();
            menu.open(runtime::find_mods(options.mods_dir), active);
        } else if (menu.is_open()) {
            auto pads = platform.read();
            if (events.escape || events.mods) pads.pads[0] = hal::kPadB;
            const auto result = menu.step(pads);
            if (result == runtime::ModMenu::Result::open) {
                if (!show_over_picture(menu)) break;
                pacer.wait_next_frame(platform);
                continue;
            }
            keys_from_menu = true;
            if (result == runtime::ModMenu::Result::apply) {
                write_choice(save_dir / "mods.txt", menu.chosen());
                if (!load_game(menu.chosen())) return EXIT_FAILURE;
                use_mods();
                use_display();
                new_mods = true;
                notice = !mod_problem.empty() ? mod_problem : mods.active.empty() ? "The original game." : "Playing with " + mods.names() + ".";
                notice_frames = mod_problem.empty() ? 180U : 480U;
            }
        }
        if (events.restart || events.missions || new_mods) {
            start = events.missions ? runtime::PowerOn::mission_menu : options.start;
            card_file.begin();
            if (!session->power_on(start)) { std::cerr << "MSlug2: cartridge boot failed\n"; return EXIT_FAILURE; }
            message.clear();
            inputs.clear();
            switches.clear();
            slowdown_at_start = slowdown;
            have_input = false;
            platform.set_title(title);
            if (smooth) smooth->cut();
        }
        if (events.smooth || events.wide) {
            update_frame();
            if (events.smooth) options.smooth = !options.smooth;
            if (events.wide) options.wide = !options.wide;
            use_display();
            if (events.wide) platform.fit_window(smooth ? smooth->width() : video::kScreenWidth);
            if (!options.automated()) write_display(save_dir / "display.txt", options.smooth, options.wide);
            notice = options.wide ? "Wide picture" : "";
            if (options.smooth) notice += (notice.empty() ? "Smooth display, " : ", smooth, ") + std::to_string(static_cast<int>(screen->rate() + 0.5)) + " pictures per second";
            notice = notice.empty() ? "The original's picture." : notice + ".";
            notice_frames = 120U;
        }
        if (events.slowdown) {
            slowdown = !slowdown;
            session->set_pacing(slowdown ? runtime::Pacing::original : runtime::Pacing::fixed);
            if (!session->stopped()) switches.push_back({session->periods(), slowdown});
            notice = slowdown ? "Slowdown on, like the original." : "Slowdown off.";
            notice_frames = 120U;
        }
        if (events.mute) {
            muted = !muted;
            platform.set_volume(muted ? 0.0F : volume);
        }
        // Capture the frame the player saw when pressing F6, before advancing to the next display period.
        const bool capture_after_first_frame = events.capture && session->periods() == 0U;
        if (events.capture && !capture_after_first_frame) capture_current_frame();
        const bool was_running = !session->stopped();
        auto input = options.random_pads == 0 ? platform.read() : random_player.read();
        keys_from_menu = keys_from_menu && (input.pads[0] | input.pads[1] | input.start_select) != 0U;
        if (keys_from_menu) input = {};
        if (was_running && !playing_online() && (!have_input || input.pads != previous_input.pads || input.start_select != previous_input.start_select)) {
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
                notice = "The other player is gone. You can go on alone, or restart with F5.";
                notice_frames = 480U;
            } else if (game.drifted() && !online->told_drifted) {
                online->told_drifted = true;
                notice = "The two games are not the same any more. Please report this; F6 saves what happened.";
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
            platform.play(session->sound());
        } else {
            ++stalled;
            --shown;
            if (options.unpaced) platform.sleep_until_ns(platform.now_ns() + 1000000U);
        }
        if (was_running && session->stopped()) {
            message = "Stopped after " + std::to_string(session->logic_frames()) + " game frames: " +
                runtime::describe(session->stop()) + ". F5 restarts.";
            platform.set_title(title + " - " + runtime::describe(session->stop()));
            (void)save_diagnostics(diagnostic_dir, "native_stop", message, *session, inputs, switches, start, slowdown_at_start,
                                   found_at_start(), mods.names());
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
            std::cerr << "MSlug2: " << platform.error() << '\n';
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
    if (screen) std::cout << (options.smooth ? "Smooth display: " : "Wide display: ") << screen->pictures() << " pictures at " << screen->rate() << " per second" << std::endl;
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
    if (smooth && options.wide && (smooth->available() || online_menu.is_open())) {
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
