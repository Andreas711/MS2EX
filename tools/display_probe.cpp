// Command-line access to the native display path for tools/check_display_renderer.py and tools/check_native_display.py.
//
//   display_probe render <rom_dir> <capture_dir> <frame>...
//       Renders captured display periods: state_<n>.bin with the register, palette and latch writes of events_<n>.txt
//       applied on their beam lines. Writes native_<n>.bin (320x224 RGB888) next to them.
//   display_probe frames <rom_dir> <capture_dir> <boundary> <first_period>
//       Runs native game frames from start_<boundary>.bin with the interrupts and pad states of the capture's LOCKSTEP
//       records, but the native BIOS input model. Prints one line per frame with the work-RAM addresses that differ
//       from MAME, and writes chain_<n>.bin (RGB888) and chainvram_<n>.bin (words, big-endian) for every display period.
//   display_probe play <rom_dir> <boot|start_state> <periods> <script> <out.bin> [ram.bin [vram.bin]]
//       Runs the game session without a window. <script> is "-" or "period:pad[:start[:pad2]],..." (bits in hex, held until
//       the next entry specifying that field) or "period:address=byte", a work RAM write before that period; @FILE reads
//       the script from a file. Prints how far it got and writes
//       the last picture and optional RAM.
//   display_probe playtrace <rom_dir> <machine|attract|boot|start_state> <periods> <script> <directory>
//   display_probe playlogic <rom_dir> <machine|attract|boot|start_state> <periods> <script> <file>
//   display_probe follow <rom_dir> <machine|start_state> <recording> <script> <ignored> [model] [<entry>.<frame>=<file>]...
//       Plays with the buttons of a recording of tools/reference_full_play.lua and compares work RAM and VRAM at every root
//       wait, without ever setting native play back. Every frame takes as long as in the recording, or with
//       "model" as long as the pacing model says; WRONG_LENGTHS then lists <entry>.<frame>:<the original's periods>/<the model's>. <ignored> lists what tools/check_full_play.py leaves out.
//       costs=<file> writes the cycles counted natively, "C <entry>.<frame> <the last frame's staging> <VBlank interrupts since it,...>
//       <state>:<cycles>/<sprites>[x] ..." for every frame and its actors.
//   display_probe playboth <rom_dir> <boot|start_state> <periods> <script> <directory>
//       Plays, and runs every actor frame whose state has two translations by either on copies of the work RAM. report.txt
//       counts the differences; the first inputs that differ are kept as <state>_<n>_<actor>.ram.
//   display_probe playstates <rom_dir> <boot|start_state> <periods> <script> <directory> <per_state>
//       Plays, and keeps work RAM right before actor frames as <state>_<kind>_<actor>.ram, for the MAME comparison.
//   display_probe crawl <rom_dir> <list> <directory> <chains> <frames> <per_state> <seed>
//       Varies the actors of the listed work RAM images and follows them into further states (StateCrawler).
//   display_probe playsystem <rom_dir> <boot|attract|start_state> <periods> <script>
//     prints the system ROM's variables after every period, in the columns of reference_system_return.lua's trace.csv
//       Writes each live-runtime picture and end-of-period VRAM, numbered from zero, to a diagnostic directory.

#include "mslug2/runtime/bios_system_io.h"
#include "mslug2/runtime/file_storage.h"
#include "mslug2/runtime/game_session.h"
#include "mslug2/runtime/memory_card.h"
#include "mslug2/runtime/mod_menu.h"
#include "mslug2/runtime/online_menu.h"
#include "mslug2/runtime/mods.h"
#include "mslug2/runtime/start_state.h"
#include "mslug2/video/reference_renderer.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <random>
#include <set>
#include <span>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>
#include "memory_backup.h"
#include "probe_diagnostics.h"
#include "smooth_check.h"

namespace {

using namespace mslug2;

runtime::Pacing pacing = runtime::Pacing::fixed;

constexpr std::uint32_t kFirstActor = 0x1010A4U, kEndOfActors = 0x105A00U, kActorSize = 0xA8U;

struct BusEvent {
    int line = 0;
    std::uint32_t address = 0U;
    std::uint16_t data = 0U;
    std::uint16_t mask = 0U;
};

std::vector<BusEvent> read_events(const std::filesystem::path& path) {
    std::vector<BusEvent> events;
    std::ifstream in(path);
    int line = 0, pixel = 0;
    std::string address, data, mask;
    while (in >> line >> pixel >> address >> data >> mask) {
        events.push_back({line, static_cast<std::uint32_t>(std::stoul(address, nullptr, 16)),
                          static_cast<std::uint16_t>(std::stoul(data, nullptr, 16)),
                          static_cast<std::uint16_t>(std::stoul(mask, nullptr, 16))});
    }
    return events;
}

void apply_event(runtime::DisplayState& state, const BusEvent& event) {
    auto& banks = state.palettes;
    if (event.address >= 0x400000U && event.address < 0x402000U) {
        auto& word = (banks.active_bank == 0U ? banks.bank0 : banks.bank1)[(event.address - 0x400000U) / 2U];
        word = static_cast<std::uint16_t>((word & ~event.mask) | (event.data & event.mask));
    } else if (event.address == 0x3A000EU || event.address == 0x3A001EU) {
        banks.active_bank = event.address == 0x3A001EU ? 1U : 0U;
    } else if (event.mask == 0xFF00U) {
        video::write_register(state.lspc, event.address, event.data >> 8U, 1U);
    } else if (event.mask == 0x00FFU) {
        video::write_register(state.lspc, event.address + 1U, event.data & 0xFFU, 1U);
    } else {
        video::write_register(state.lspc, event.address, event.data, 2U);
    }
}

bool write_bytes(const std::filesystem::path& path, std::span<const std::uint8_t> bytes) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}

void append_rgb(std::vector<std::uint8_t>& rgb, std::uint32_t color) {
    rgb.insert(rgb.end(), {static_cast<std::uint8_t>(color >> 16U), static_cast<std::uint8_t>(color >> 8U),
                           static_cast<std::uint8_t>(color)});
}

bool load_roms(runtime::FileStorage& storage, const char* directory) {
    std::string error;
    if (storage.load(directory, error)) return true;
    std::cerr << error << '\n';
    return false;
}

int render_captures(int argc, char** argv) {
    runtime::FileStorage storage;
    if (!load_roms(storage, argv[2])) return EXIT_FAILURE;
    const std::filesystem::path directory = argv[3];
    auto state = std::make_unique<runtime::DisplayState>();
    video::ReferenceRenderer renderer;
    video::LineIndices indices{};
    for (int arg = 4; arg < argc; ++arg) {
        const std::string frame = argv[arg];
        if (!runtime::read_display_state(runtime::read_file(directory / ("state_" + frame + ".bin")), *state)) {
            std::cerr << "bad display state for frame " << frame << '\n';
            return EXIT_FAILURE;
        }
        const auto events = read_events(directory / ("events_" + frame + ".txt"));
        std::vector<std::uint8_t> rgb;
        std::size_t next = 0U;
        for (int step = 0; step < video::kLinesPerFrame; ++step) {
            const int line = (video::kVblankLine + step) % video::kLinesPerFrame;
            if (line == 0) video::step_auto_animation(state->lspc);
            renderer.select_sprites(state->lspc, line);
            while (next < events.size() && events[next].line == line) apply_event(*state, events[next++]);
            if (line < video::kFirstVisibleLine || line >= video::kVblankLine) continue;
            renderer.draw_line(state->lspc, storage.tiles(), line, indices);
            const auto& palette = state->palettes.active_bank == 0U ? state->palettes.bank0 : state->palettes.bank1;
            for (const auto index : indices)
                append_rgb(rgb, video::palette_word_to_rgb(palette[index], state->lspc.shadow));
        }
        if (next != events.size()) std::cerr << "frame " << frame << ": events out of beam order\n";
        if (!write_bytes(directory / ("native_" + frame + ".bin"), rgb)) return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

// One LOCKSTEP record (tools/reference_frame_lockstep.lua): what happened during the frame that ends at a boundary.
struct LockstepRecord {
    std::vector<std::string> irqs;
    std::string ports, late, ram;
};

std::vector<std::string> split(const std::string& text, char separator) {
    std::vector<std::string> parts;
    std::istringstream in(text);
    for (std::string part; std::getline(in, part, separator);) parts.push_back(part);
    return parts;
}

std::uint32_t hex(const std::string& text) { return static_cast<std::uint32_t>(std::stoul(text, nullptr, 16)); }

// The interrupted program counter places render-time interrupts in runners that have the field.
template <typename Irq>
void set_interrupted_pc(Irq& irq, std::uint32_t pc) {
    if constexpr (requires { irq.interrupted_pc; }) irq.interrupted_pc = pc;
}

int run_captured_frames(char** argv) {
    runtime::FileStorage storage;
    if (!load_roms(storage, argv[2])) return EXIT_FAILURE;
    const std::filesystem::path directory = argv[3];
    const int boundary = std::stoi(argv[4]);
    int period = std::stoi(argv[5]);
    auto state = std::make_unique<runtime::StartState>();
    if (!runtime::read_start_state(runtime::read_file(directory / ("start_" + std::to_string(boundary) + ".bin")), *state)) {
        std::cerr << "bad start state\n";
        return EXIT_FAILURE;
    }
    std::vector<LockstepRecord> records;
    std::ifstream log(directory / "mame.log");
    for (std::string line; std::getline(log, line);) {
        if (!line.starts_with("LOCKSTEP ")) continue;
        const auto fields = split(line, ' ');
        if (fields.size() >= 7U && std::stoi(fields[1]) > boundary)
            records.push_back({split(fields[2], '/'), fields[3], fields[4], fields[6]});
    }
    auto& lspc = state->display.lspc;
    auto& banks = state->display.palettes;
    runtime::BiosCoins coins{.credits = state->bios_credits_d00034};
    video::ReferenceRenderer renderer;
    video::LineIndices indices{};
    int frame = boundary;
    for (const auto& record : records) {
        recomp::NativeFrameInputs inputs{};
        std::vector<recomp::NeoGeoPaletteBanks> palettes;   // as each VBlank interrupt left them
        for (const auto& text : record.irqs) {
            const auto f = split(text, '|');
            if (f.size() < 11U) continue;
            recomp::NativeVblankIrqInputs irq{};
            const auto pc = hex(f[10]);
            irq.during_wait = f[0] == "w";
            irq.before_actor = !irq.during_wait && (pc == 0x2468U || pc == 0x246EU || pc == 0x2470U || pc == 0x2476U);
            irq.d2 = hex(f[1]);
            irq.d5_low = static_cast<std::uint8_t>(hex(f[2]));
            irq.interrupted_a6 = hex(f[9]);
            set_interrupted_pc(irq, pc);
            irq.lspc_mode = static_cast<std::uint16_t>(f[5] == "-" ? 0U : hex(f[5]));
            const auto timers = split(f[6], '.');
            for (std::size_t i = 0; i < 3U; ++i) irq.nested_timers[i] = static_cast<std::uint8_t>(hex(timers[i]));
            irq.sound_status = static_cast<std::uint8_t>(f[7] == "-" ? 0U : hex(split(f[7], ';')[0]));
            hal::PadState pads{};   // what the BIOS read: its own "current" bytes
            for (const auto& write : split(f[8], ';')) {
                if (write.starts_with("10fd96=")) pads.pads[0] = static_cast<std::uint8_t>(hex(write.substr(7)));
                if (write.starts_with("10fd9c=")) pads.pads[1] = static_cast<std::uint8_t>(hex(write.substr(7)));
                if (write.starts_with("10fdac=")) pads.start_select = static_cast<std::uint8_t>(hex(write.substr(7)));
            }
            irq.system_io = [pads, &coins, &banks, &palettes](recomp::CartridgeRam& ram) {
                runtime::run_bios_system_io_in_work_ram(ram, coins, pads);
                palettes.push_back(banks);
                return true;
            };
            inputs.irqs.push_back(std::move(irq));
        }
        const auto ports = split(record.ports, '.');
        const auto port = [&](std::size_t i) { return static_cast<std::uint8_t>(ports[i] == "-" ? 0xFFU : hex(ports[i])); };
        inputs.ports = {port(0), port(1), port(2)};
        inputs.actor_host = {state->bios_d00046, coins.credits};
        inputs.late_timers = static_cast<std::uint16_t>(hex(record.late));
        const auto result = recomp::run_native_frame_in_work_ram(state->ram, storage.p1_rom(), storage.p2_rom(), banks, inputs);
        if (!result.ok) {
            std::cout << "STOP " << frame << ' '
                      << runtime::describe({result.failed_stage, result.actor_stop, result.stop_handler, result.stop_actor_a6}) << '\n';
            return EXIT_SUCCESS;
        }
        ++frame;
        std::ostringstream differences;
        for (std::size_t at = 0; at < state->ram.bytes.size(); ++at) {
            if (at >= 0xEE00U && at < 0xF400U) continue;   // stack band, as in check_frame_lockstep.py
            if (state->ram.bytes[at] != hex(record.ram.substr(at * 2U, 2U))) differences << ' ' << std::hex << 0x100000U + at;
        }
        std::cout << "FRAME " << frame << " periods " << palettes.size() << " differs" << differences.str() << '\n';

        // A VBlank acknowledge (4 to 0x3C000C) starts the next display period.
        std::size_t next = 0U;
        for (const auto& palette_banks : palettes) {
            do {
                const auto& write = result.video_writes[next++];
                video::write_register(lspc, write.address, write.value, write.width);
            } while (next < result.video_writes.size() &&
                     !(result.video_writes[next].address == 0x3C000CU && result.video_writes[next].value == 4U));
            std::vector<std::uint8_t> rgb, vram;
            video::step_auto_animation(lspc);
            const auto& palette = palette_banks.active_bank == 0U ? palette_banks.bank0 : palette_banks.bank1;
            for (int line = video::kFirstVisibleLine; line < video::kVblankLine; ++line) {
                renderer.select_sprites(lspc, line);
                renderer.draw_line(lspc, storage.tiles(), line, indices);
                for (const auto index : indices) append_rgb(rgb, video::palette_word_to_rgb(palette[index], lspc.shadow));
            }
            for (const auto word : lspc.vram)
                vram.insert(vram.end(), {static_cast<std::uint8_t>(word >> 8U), static_cast<std::uint8_t>(word)});
            if (!write_bytes(directory / ("chain_" + std::to_string(period) + ".bin"), rgb) ||
                !write_bytes(directory / ("chainvram_" + std::to_string(period) + ".bin"), vram)) return EXIT_FAILURE;
            ++period;
        }
    }
    std::cout << "END " << frame << '\n';
    return EXIT_SUCCESS;
}

void print_system_variables(const runtime::GameSession& session) {
    const auto& b = session.ram().bytes;
    const auto field = [&](std::size_t at, std::size_t count) {
        std::cout << ',';
        for (std::size_t i = 0U; i < count; ++i) std::cout << std::setw(2) << static_cast<unsigned>(b[at + i]);
    };
    std::cout << std::dec << session.periods() - 1U << std::hex << std::setfill('0');
    field(0xFDAEU, 1U);
    field(0xFDAFU, 1U);
    field(0xFD80U, 1U);
    field(0xFDDAU, 2U);
    std::cout << ',' << std::setw(2) << static_cast<unsigned>(session.credits_bcd());
    field(0xFDB6U, 4U);
    field(0xFDB0U, 4U);
    field(0xFDB4U, 1U);
    field(0xFDACU, 2U);
    field(0xFEC5U, 1U);
    std::cout << std::dec << '\n';
}

std::uint32_t read32(const recomp::CartridgeRam& ram, std::uint32_t at) {
    const auto* b = ram.bytes.data() + (at & 0xFFFFU);
    return static_cast<std::uint32_t>(b[0]) << 24U | static_cast<std::uint32_t>(b[1]) << 16U |
        static_cast<std::uint32_t>(b[2]) << 8U | b[3];
}

// Watches every actor frame of a session and tries it on copies of the work RAM. The session itself is not touched.
class ActorWatcher : public recomp::NativeActorObserver {
public:
    ActorWatcher(const runtime::FileStorage& storage, std::filesystem::path directory)
        : p1_(storage.p1_rom()), p2_(storage.p2_rom()), directory_(std::move(directory)) {}
    virtual void report(std::ostream& out) const = 0;
    std::uint64_t period = 0U;

protected:
    void keep(const recomp::CartridgeRam& ram, const char* name) const { write_bytes(directory_ / name, ram.bytes); }
    std::span<const std::uint8_t> p1_, p2_;
    std::filesystem::path directory_;
};

// Runs the actors whose state has two translations (dispatch_second_translation_in_work_ram) by either and counts where
// they differ or decline, but for the terrain query's flags word, which nothing reads after the query.
class TranslationComparison final : public ActorWatcher {
public:
    using ActorWatcher::ActorWatcher;
    void before_actor_frame(const recomp::CartridgeRam& ram, std::uint32_t actor) override {
        const auto handler = read32(ram, actor);
        const recomp::NativeActorHost host{};
        *second_ram_ = ram;
        const auto second = recomp::dispatch_second_translation_in_work_ram(*second_ram_, p1_, p2_, actor, host);
        if (!second.known) {   // a single translation: only whether it declines
            const auto only = recomp::dispatch_first_translation_in_work_ram(*second_ram_, p1_, p2_, actor, host);
            auto& count = counts_[handler];
            ++count.frames;
            if (only.ok || !only.known) return;
            ++count.first_declined;
            note(ram, handler, actor, "declined", count);
            return;
        }
        auto& count = counts_[handler];
        ++count.frames;
        *first_ram_ = ram;
        const auto first = recomp::dispatch_first_translation_in_work_ram(*first_ram_, p1_, p2_, actor, host);
        if (!first.ok || !second.ok) {
            if (!first.ok) ++count.first_declined;
            if (!second.ok) ++count.second_declined;
            note(ram, handler, actor, first.ok ? "second declined" : second.ok ? "first declined" : "both declined", count);
            return;
        }
        for (const auto k : {0xC366U, 0xC367U}) first_ram_->bytes[k] = second_ram_->bytes[k];
        const auto same_writes = std::equal(first.lspc_writes.begin(), first.lspc_writes.end(), second.lspc_writes.begin(),
            second.lspc_writes.end(), [](const auto& x, const auto& y) { return x.address == y.address && x.data == y.data; });
        if (first_ram_->bytes == second_ram_->bytes && same_writes && first.resume_actor_a6 == second.resume_actor_a6) return;
        ++count.different;
        if (count.kept >= 3U) return;
        std::string where = same_writes ? "" : " display-writes";
        if (first.resume_actor_a6 != second.resume_actor_a6) where += " resume";
        unsigned listed = 0U;
        for (std::uint32_t k = 0U; k < 0x10000U; ++k) {
            if (first_ram_->bytes[k] == second_ram_->bytes[k] || ++listed > 12U) continue;
            char text[48];
            std::snprintf(text, sizeof text, " %06X:%02X/%02X", 0x100000U + k, first_ram_->bytes[k], second_ram_->bytes[k]);
            where += text;
        }
        note(ram, handler, actor, "different" + where + " (" + std::to_string(listed) + " bytes)", count);
    }
    void report(std::ostream& out) const override {
        for (const auto& [handler, c] : counts_) {
            out << "STATE " << std::hex << handler << std::dec << " frames " << c.frames << " different " << c.different
                << " first_declined " << c.first_declined << " second_declined " << c.second_declined << '\n' << c.notes;
        }
    }

private:
    struct Count { std::uint64_t frames{}, different{}, first_declined{}, second_declined{}; unsigned kept{}; std::string notes{}; };
    void note(const recomp::CartridgeRam& ram, std::uint32_t handler, std::uint32_t actor, const std::string& what, Count& count) {
        if (++count.kept > 3U) return;
        char name[64], head[96];
        std::snprintf(name, sizeof name, "%06x_%u_%06x.ram", handler, count.kept, actor);
        keep(ram, name);
        std::snprintf(head, sizeof head, "  %s period %llu ", name, static_cast<unsigned long long>(period));
        count.notes += head + what + '\n';
    }
    std::unique_ptr<recomp::CartridgeRam> first_ram_ = std::make_unique<recomp::CartridgeRam>(),
                                          second_ram_ = std::make_unique<recomp::CartridgeRam>();
    std::map<std::uint32_t, Count> counts_;
};

// Tells frames of a state apart by what they did: the next state, spawns, random numbers, flags, drawing.
std::uint32_t kind_of_frame(const recomp::CartridgeRam& before, const recomp::CartridgeRam& after, std::uint32_t actor,
                            const recomp::NativeActorDispatchResult& result) {
    std::uint32_t kind = 2166136261U;
    const auto add = [&](std::uint32_t value) { for (int k = 0; k < 4; ++k, value >>= 8U) kind = (kind ^ (value & 0xFFU)) * 16777619U; };
    add(result.ok ? read32(after, actor) : 1U);
    add(result.resume_actor_a6 == actor);
    add(result.lspc_writes.empty());
    unsigned others = 0U;
    for (std::uint32_t slot = kFirstActor; slot < kEndOfActors; slot += kActorSize)
        if (slot != actor && read32(before, slot) != read32(after, slot)) add(read32(after, slot)), ++others;
    add(others);
    const auto changed = [&](std::uint32_t at) { return read32(before, at) != read32(after, at); };
    add(changed(0x100084U)); add(changed(actor + 0x20U)); add(changed(actor + 0x30U)); add(changed(actor + 0x34U));
    add(read32(after, actor + 0x12U) & 0x00FF80FFU);
    return kind;
}

// Keeps work RAM images of actor frames for comparing them with MAME (check_actor_states_reference.py --images): the first
// frame of every kind of each state.
class StateSampler final : public ActorWatcher {
public:
    StateSampler(const runtime::FileStorage& storage, std::filesystem::path directory, unsigned per_state)
        : ActorWatcher(storage, std::move(directory)), per_state_(per_state) {}
    void before_actor_frame(const recomp::CartridgeRam& ram, std::uint32_t actor) override {
        const auto handler = read32(ram, actor);
        auto& kinds = kinds_[handler];
        ++frames_[handler];
        if (kinds.size() >= per_state_) return;
        *after_ = ram;
        const auto result = recomp::dispatch_native_actor_in_work_ram(*after_, p1_, p2_, actor, recomp::NativeActorHost{});
        const auto kind = kind_of_frame(ram, *after_, actor, result);
        if (!kinds.insert(kind).second) return;
        char name[64];
        std::snprintf(name, sizeof name, "%06x_%08x_%06x.ram", handler, kind, actor);
        keep(ram, name);
    }
    void report(std::ostream& out) const override {
        for (const auto& [handler, frames] : frames_)
            out << "STATE " << std::hex << handler << std::dec << " frames " << frames << " kinds " << kinds_.at(handler).size() << '\n';
    }

private:
    unsigned per_state_;
    std::unique_ptr<recomp::CartridgeRam> after_ = std::make_unique<recomp::CartridgeRam>();
    std::map<std::uint32_t, std::set<std::uint32_t>> kinds_;
    std::map<std::uint32_t, std::uint64_t> frames_;
};

// Finds states that random play does not reach. Starts from images (<state>_<kind>_<actor>.ram), changes fields of the actor
// and what is around it, runs the actor alone for some frames and follows the states it enters and the actors it spawns.
// Keeps the first frame of every kind like StateSampler. Any input is fair, because MAME gets the same one.
class StateCrawler {
public:
    StateCrawler(const runtime::FileStorage& storage, std::filesystem::path out, unsigned per_state, unsigned seed)
        : p1_(storage.p1_rom()), p2_(storage.p2_rom()), out_(std::move(out)), per_state_(per_state), random_(seed) {}
    void add(std::shared_ptr<const recomp::CartridgeRam> ram, std::uint32_t actor) {
        const auto handler = read32(*ram, actor);
        if (starts_[handler]++ < 4U) queue_.push_back({std::move(ram), actor});
    }
    void know(std::uint32_t handler, std::uint32_t kind) { kinds_[handler].insert(kind); }
    void run(unsigned chains, unsigned frames) {
        recomp::NativeActorHost host{};
        host.bios_credits_d00034 = std::array<std::uint8_t, 2>{3U, 5U};   // as in check_actor_states_reference.py
        auto ram = std::make_unique<recomp::CartridgeRam>(), after = std::make_unique<recomp::CartridgeRam>();
        while (!queue_.empty()) {
            const auto [image, actor] = queue_.front();
            queue_.pop_front();
            for (unsigned chain = 0U; chain < chains; ++chain) {
                *ram = *image;
                for (unsigned frame = 0U; frame < frames; ++frame) {
                    if (chain != 0U && (frame == 0U || roll(8U) == 0U)) vary(*ram, actor);
                    const auto handler = read32(*ram, actor);
                    *after = *ram;
                    const auto result = recomp::dispatch_native_actor_in_work_ram(*after, p1_, p2_, actor, host);
                    if (!result.ok) { keep(result.known ? declined_ : unknown_, handler, *ram, actor, result.known ? "declined" : "unknown"); break; }
                    auto& kinds = kinds_[handler];
                    if (kinds.size() < per_state_) {
                        const auto kind = kind_of_frame(*ram, *after, actor, result);
                        if (kinds.insert(kind).second) write(*ram, handler, kind, actor, out_);
                    }
                    follow(*ram, *after, actor, result.resume_actor_a6 == actor);
                    if (result.resume_actor_a6 != actor) break;
                    std::swap(ram, after);
                    ++ram->bytes[0x5B0AU];
                    ram->bytes[0x000FU] ^= 1U;
                }
            }
        }
    }
    void report(std::ostream& out) const {
        for (const auto& [handler, kinds] : kinds_) out << "STATE " << std::hex << handler << std::dec << " kinds " << kinds.size() << '\n';
        for (const auto& [handler, count] : declined_) out << "DECLINED " << std::hex << handler << std::dec << ' ' << count << '\n';
        for (const auto& [handler, count] : unknown_) out << "UNKNOWN " << std::hex << handler << std::dec << ' ' << count << '\n';
    }

private:
    std::uint32_t roll(std::uint32_t sides) { return static_cast<std::uint32_t>(random_()) % sides; }
    static std::uint16_t get(const recomp::CartridgeRam& ram, std::uint32_t at) {
        return static_cast<std::uint16_t>(ram.bytes[at & 0xFFFFU] << 8U | ram.bytes[(at + 1U) & 0xFFFFU]);
    }
    static void put(recomp::CartridgeRam& ram, std::uint32_t at, std::uint32_t value) {
        ram.bytes[at & 0xFFFFU] = static_cast<std::uint8_t>(value >> 8U);
        ram.bytes[(at + 1U) & 0xFFFFU] = static_cast<std::uint8_t>(value);
    }
    static bool address(std::uint32_t value) { return value >= 0x1000U && value < 0x300000U && (value & 1U) == 0U; }
    void vary(recomp::CartridgeRam& ram, std::uint32_t a) {
        for (std::uint32_t at = 0x100016U; at < 0x100084U; ++at) ram.bytes[at & 0xFFFFU] = static_cast<std::uint8_t>(random_());
        const auto byte = [&](std::uint32_t offset) -> std::uint8_t& { return ram.bytes[(a + offset) & 0xFFFFU]; };
        if (roll(3U) == 0U) {   // hit by something
            byte(0x14U) |= 0x80U;
            byte(0x58U) = static_cast<std::uint8_t>(1U + roll(16U));
            if (roll(2U) == 0U) put(ram, a + 0x4EU, roll(2U));
        }
        if (roll(3U) == 0U) byte(0x13U) ^= static_cast<std::uint8_t>(roll(2U) == 0U ? 0x40U : 0x01U);
        if (roll(2U) == 0U) {   // a player close by
            const std::uint32_t player = roll(4U) == 0U ? 0x10153CU : 0x101494U;
            const auto reach = roll(2U) == 0U ? 24U : 200U;
            if (player != a) {
                put(ram, player + 0x3CU, get(ram, a + 0x3CU) + roll(2U * reach) - reach);
                put(ram, player + 0x40U, get(ram, a + 0x40U) + roll(2U * reach) - reach);
            }
        }
        if (roll(3U) == 0U) for (const auto offset : {0x30U, 0x34U}) {
            const auto speed = static_cast<std::uint32_t>(roll(0xC0000U)) - 0x60000U;
            put(ram, a + offset, speed >> 16U);
            put(ram, a + offset + 2U, speed);
        }
        for (unsigned n = roll(7U); n != 0U; --n) {   // some of its own fields, but seldom one that looks like a pointer
            const auto offset = 0x5EU + 2U * roll((kActorSize - 0x5EU) / 2U);
            if (roll(20U) != 0U && (address(read32(ram, a + offset)) || address(read32(ram, a + offset - 2U)))) continue;
            const auto now = get(ram, a + offset);
            switch (roll(8U)) {
            case 0U: put(ram, a + offset, 0U); break;
            case 1U: put(ram, a + offset, roll(9U)); break;
            case 2U: put(ram, a + offset, roll(2U) == 0U ? now + 1U : now - 1U); break;
            case 3U: byte(offset) = static_cast<std::uint8_t>(roll(2U) == 0U ? 0xFFU : roll(5U)); break;
            case 4U: byte(offset + 1U) = static_cast<std::uint8_t>(roll(2U) == 0U ? 0xFFU : roll(5U)); break;
            case 5U: put(ram, a + offset, 0U - roll(9U)); break;
            case 6U: put(ram, a + offset, get(ram, a + (roll(2U) == 0U ? 0x3CU : 0x40U)) + roll(65U) - 32U); break;
            default: put(ram, a + offset, roll(0x10000U)); break;
            }
        }
        if (roll(12U) == 0U) put(ram, 0x10C31EU, roll(6U));   // another mission
    }
    void follow(const recomp::CartridgeRam& before, const recomp::CartridgeRam& after, std::uint32_t actor, bool alive) {
        std::shared_ptr<const recomp::CartridgeRam> image;
        for (std::uint32_t slot = kFirstActor; slot < kEndOfActors; slot += kActorSize) {
            const auto handler = read32(after, slot);
            if (handler == read32(before, slot) || (slot == actor && !alive) || handler == 0x214AU) continue;
            const auto known = starts_.find(handler);
            if (known != starts_.end() && known->second >= 4U) continue;
            if (!image) image = std::make_shared<const recomp::CartridgeRam>(after);
            add(image, slot);
        }
    }
    void write(const recomp::CartridgeRam& ram, std::uint32_t handler, std::uint32_t kind, std::uint32_t actor, const std::filesystem::path& where) {
        char name[64];
        std::snprintf(name, sizeof name, "%06x_%08x_%06x.ram", handler, kind, actor);
        write_bytes(where / name, ram.bytes);
    }
    void keep(std::map<std::uint32_t, unsigned>& counts, std::uint32_t handler, const recomp::CartridgeRam& ram, std::uint32_t actor, const char* folder) {
        if (counts[handler]++ < 3U) write(ram, handler, counts[handler], actor, out_ / folder);
    }
    std::span<const std::uint8_t> p1_, p2_;
    std::filesystem::path out_;
    unsigned per_state_;
    std::minstd_rand random_;
    std::deque<std::pair<std::shared_ptr<const recomp::CartridgeRam>, std::uint32_t>> queue_;
    std::map<std::uint32_t, unsigned> starts_, declined_, unknown_;
    std::map<std::uint32_t, std::set<std::uint32_t>> kinds_;
};

int crawl(char** argv) {
    runtime::FileStorage storage;
    if (!load_roms(storage, argv[2])) return EXIT_FAILURE;
    const std::filesystem::path out = argv[4];
    std::error_code error;
    for (const auto* folder : {"declined", "unknown"}) std::filesystem::create_directories(out / folder, error);
    StateCrawler crawler(storage, out, static_cast<unsigned>(std::stoul(argv[7])), static_cast<unsigned>(std::stoul(argv[8])));
    std::ifstream list(argv[3]);
    std::string path;
    while (std::getline(list, path)) {   // "path" starts from the image, "- state kind" only tells that this kind is known
        if (path.starts_with("- ")) {
            const auto parts = split(path, ' ');
            crawler.know(static_cast<std::uint32_t>(std::stoul(parts.at(1), nullptr, 16)), static_cast<std::uint32_t>(std::stoul(parts.at(2), nullptr, 16)));
            continue;
        }
        const auto bytes = runtime::read_file(path);
        const auto parts = split(std::filesystem::path(path).stem().string(), '_');
        auto ram = std::make_shared<recomp::CartridgeRam>();
        if (bytes.size() != ram->bytes.size() || parts.size() < 3U) { std::cerr << "bad image " << path << '\n'; return EXIT_FAILURE; }
        std::copy(bytes.begin(), bytes.end(), ram->bytes.begin());
        crawler.add(ram, static_cast<std::uint32_t>(std::stoul(parts.back(), nullptr, 16)));
    }
    crawler.run(static_cast<unsigned>(std::stoul(argv[5])), static_cast<unsigned>(std::stoul(argv[6])));
    std::ofstream report(out / "report.txt");
    crawler.report(report);
    return EXIT_SUCCESS;
}

// The mods folder lies beside the ROM folder, or where MSLUG_MODS says.
bool use_mods(runtime::FileStorage& storage, const std::filesystem::path& roms, const std::vector<std::string>& ids, runtime::ModSet& mods) {
#pragma warning(suppress : 4996)
    const char* const elsewhere = std::getenv("MSLUG_MODS");
    const auto directory = elsewhere != nullptr ? std::filesystem::path(elsewhere) : roms.parent_path().parent_path() / "mods";
    const bool good = runtime::load_mods(storage.data(), directory, ids, mods);
    for (const auto& message : mods.messages) std::cerr << message << '\n';
    storage.set_replacement_sounds(mods.sounds);
    return good;
}

int play(int argc, char** argv) {
    const bool trace = std::string_view(argv[1]) == "playtrace", variables = std::string_view(argv[1]) == "playsystem";
    const bool logic = std::string_view(argv[1]) == "playlogic";
    const bool wide = std::string_view(argv[1]) == "playwide", smooth = wide || std::string_view(argv[1]) == "playsmooth";
    const bool both = std::string_view(argv[1]) == "playboth", states = std::string_view(argv[1]) == "playstates";
    runtime::FileStorage storage;
    if (!load_roms(storage, argv[2])) return EXIT_FAILURE;
    auto start = std::make_unique<runtime::StartState>();
    const std::string_view start_arg = argv[3];
    // "machine" is the cabinet's power-on, "attract" and "boot" (the title with a credit and the mission menu) begin later.
    const auto power_on = start_arg == "machine" ? runtime::PowerOn::machine
        : start_arg == "attract" ? runtime::PowerOn::attract : runtime::PowerOn::mission_menu;
    const bool boot = start_arg == "boot" || power_on != runtime::PowerOn::mission_menu;
    if (!boot && !runtime::read_start_state(runtime::read_file(argv[3]), *start)) {
        std::cerr << "bad start state\n";
        return EXIT_FAILURE;
    }
    const auto limit = std::stoull(argv[4]);
    struct ScriptEntry { std::uint64_t period; std::uint8_t pad; bool has_start; std::uint8_t start; bool has_pad2; std::uint8_t pad2; std::array<std::uint8_t, 2> more; };
    std::vector<ScriptEntry> script;
    struct Poke { std::uint64_t period; std::uint32_t address; std::uint8_t value; };
    std::vector<Poke> pokes;
    std::vector<std::pair<std::uint64_t, runtime::Pacing>> switches;    // "<period>:slowdown=0" or 1
    tools::MemoryBackup backup, card_image;
    runtime::OperatorSettings settings;                                 // "0:difficulty=8" and so on
    std::vector<std::string> mod_ids;                                   // "0:mods=red+hard"
    bool four_players = false;                                          // "0:four-players=1"
    std::string script_text = argv[5];
    if (script_text.starts_with('@')) {
        std::ifstream script_file(script_text.substr(1));
        if (!script_file || !std::getline(script_file, script_text)) {
            std::cerr << "cannot read input script file\n";
            return EXIT_FAILURE;
        }
    }
    if (script_text != "-") {
        for (const auto& entry : split(script_text, ',')) {
            if (backup.parse(entry) || card_image.parse(entry, "0:card=") || settings.parse_script_entry(entry)) continue;
            if (entry.starts_with("0:mods=")) {
                mod_ids = runtime::split_mod_list(std::string_view(entry).substr(7U));
                continue;
            }
            const auto parts = split(entry, ':');
            if (parts.size() == 2U && parts[1].find('=') != std::string::npos) {
                const auto write = split(parts[1], '=');
                if (write.at(0) == "four-players") {
                    four_players = true;
                    continue;
                }
                if (write.at(0) == "slowdown") {
                    switches.emplace_back(std::stoull(parts[0]), write.at(1) == "0" ? runtime::Pacing::fixed : runtime::Pacing::original);
                    continue;
                }
                pokes.push_back({std::stoull(parts[0]), static_cast<std::uint32_t>(std::stoul(write.at(0), nullptr, 16)),
                                 static_cast<std::uint8_t>(hex(write.at(1)))});
                continue;
            }
            if (parts.size() < 2U || parts.size() == 5U || parts.size() > 6U) {
                std::cerr << "invalid input script entry: " << entry << '\n';
                return EXIT_FAILURE;
            }
            script.push_back({std::stoull(parts[0]), static_cast<std::uint8_t>(hex(parts[1])), parts.size() >= 3U,
                              parts.size() >= 3U ? static_cast<std::uint8_t>(hex(parts[2])) : std::uint8_t{0},
                              parts.size() >= 4U, parts.size() >= 4U ? static_cast<std::uint8_t>(hex(parts[3])) : std::uint8_t{0},
                              parts.size() == 6U ? std::array{static_cast<std::uint8_t>(hex(parts[4])), static_cast<std::uint8_t>(hex(parts[5]))} : std::array<std::uint8_t, 2>{}});
        }
    }
    runtime::ModSet mods;
    if (!use_mods(storage, argv[2], mod_ids, mods)) return EXIT_FAILURE;
    auto session = std::make_unique<runtime::GameSession>(storage);
    session->set_pacing(pacing);
    session->set_backup(&backup);
    session->set_settings(settings);
    session->set_rules(&mods.rules);
    auto pair = std::make_unique<runtime::SecondPair>(), plain_pair = std::make_unique<runtime::SecondPair>();
    if (four_players) session->set_second_pair(pair.get());
    runtime::MemoryCard card(card_image);
    if (card_image.found) session->set_card(&card);
    auto frame = std::make_unique<hal::FrameBuffer>();
    if (trace || both || states || smooth) {
        std::error_code error;
        std::filesystem::create_directories(argv[6], error);
        if (error) { std::cerr << "cannot create trace directory\n"; return EXIT_FAILURE; }
    }
    if (boot) {
        if (!session->power_on(power_on)) { std::cerr << "power-on failed\n"; return EXIT_FAILURE; }
    } else session->start(*start);
    std::unique_ptr<ActorWatcher> watcher;
    if (both) watcher = std::make_unique<TranslationComparison>(storage, argv[6]);
    if (states) watcher = std::make_unique<StateSampler>(storage, argv[6], static_cast<unsigned>(std::stoul(argv[7])));
    session->observe_actors(watcher.get());
    // "playsmooth", "playwide": the smooth or the wide display beside a session without it.
    std::unique_ptr<runtime::GameSession> plain;
    auto plain_rules = std::make_unique<runtime::ModRules>(mods.rules);
    tools::MemoryBackup plain_backup = backup, plain_image = card_image;
    runtime::MemoryCard plain_card(plain_image);
    std::unique_ptr<tools::SmoothCheck> check;
    if (smooth) {
        plain = std::make_unique<runtime::GameSession>(storage);
        plain->set_pacing(pacing);
        plain->set_backup(&plain_backup);
        plain->set_settings(settings);
        plain->set_rules(plain_rules.get());
        if (four_players) plain->set_second_pair(plain_pair.get());
        if (card_image.found) plain->set_card(&plain_card);
        if (boot) (void)plain->power_on(power_on);
        else plain->start(*start);
        const auto option = [&](int index, unsigned otherwise) { return argc > index ? static_cast<unsigned>(std::stoul(argv[index])) : otherwise; };
        check = std::make_unique<tools::SmoothCheck>(*session, *plain, storage, &mods.rules, argv[6], option(7, 0U), option(8, 0U), option(9, 4U),
                                                     static_cast<int>(option(10, 3U)), runtime::SmoothDisplay::Options{!wide, wide});
        check->write_every(option(11, 1U));
    }
    // "playlogic": only the work RAM, twice per logic frame: right after it and in the last period before the next one.
    // Each record ends in the display period (four bytes).
    std::ofstream logic_log;
    if (logic) logic_log.open(argv[6], std::ios::binary | std::ios::trunc);
    std::uint64_t logged = 0U;
    auto last_ram = std::make_unique<recomp::CartridgeRam>();
    const auto log_ram = [&logic_log](const recomp::CartridgeRam& ram, std::uint64_t period) {
        logic_log.write(reinterpret_cast<const char*>(ram.bytes.data()), static_cast<std::streamsize>(ram.bytes.size()));
        for (int shift = 24; shift >= 0; shift -= 8) logic_log.put(static_cast<char>(period >> shift));
    };
    hal::PadState pads{};
    const auto begin = std::chrono::steady_clock::now();
#if defined(MSLUG_DEV_DIAGNOSTICS)
    probe::reset_allocations();
#endif
    while (session->periods() < limit && !session->stopped()) {
        for (const auto& event : script) {
            if (event.period != session->periods()) continue;
            pads.pads[0] = event.pad;
            if (event.has_start) pads.start_select = event.start;
            if (event.has_pad2) pads.pads[1] = event.pad2;
            pads.more_pads = event.more;
        }
        for (const auto& [period, wanted] : switches)
            if (period == session->periods()) {
                session->set_pacing(wanted);
                if (plain) plain->set_pacing(wanted);
            }
        for (const auto& poke : pokes)
            if (poke.period == session->periods()) {
                session->poke(poke.address, poke.value);
                if (plain) plain->poke(poke.address, poke.value);
            }
        MSLUG_RESET_TRAIL();
        if (watcher) watcher->period = session->periods();
        if (check) check->run_period(pads, *frame);
        else session->run_period(pads, *frame);
        if (variables) print_system_variables(*session);
        if (logic) {
            if (session->logic_frames() != logged) {
                if (logged != 0U) log_ram(*last_ram, session->periods() - 2U);
                log_ram(session->ram(), session->periods() - 1U);
                logged = session->logic_frames();
            }
            *last_ram = session->ram();
        }
        if (trace) {
            const auto index = std::to_string(session->periods() - 1U);
            std::vector<std::uint8_t> rgb, vram;
            rgb.reserve(frame->pixels.size() * 3U);
            vram.reserve(session->display().lspc.vram.size() * 2U);
            for (const auto color : frame->pixels) append_rgb(rgb, color);
            for (const auto word : session->display().lspc.vram) {
                vram.push_back(static_cast<std::uint8_t>(word >> 8U));
                vram.push_back(static_cast<std::uint8_t>(word));
            }
            const auto directory = std::filesystem::path(argv[6]);
            const auto& palettes = session->display().palettes;
            std::vector<std::uint8_t> state(session->ram().bytes.begin(), session->ram().bytes.end());
            for (const auto& bank : {palettes.bank0, palettes.bank1})
                for (const auto word : bank) {
                    state.push_back(static_cast<std::uint8_t>(word >> 8U));
                    state.push_back(static_cast<std::uint8_t>(word));
                }
            state.push_back(palettes.active_bank);
            state.push_back(session->credits_bcd());
            state.push_back(static_cast<std::uint8_t>(session->logic_frames()));
            state.push_back(session->in_system_rom() ? 1U : 0U);
            if (!write_bytes(directory / ("pixels_" + index + ".bin"), rgb) ||
                !write_bytes(directory / ("vram_" + index + ".bin"), vram) ||
                !write_bytes(directory / ("ram_" + index + ".bin"), state)) return EXIT_FAILURE;
        }
    }
    const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
#if defined(MSLUG_DEV_DIAGNOSTICS)
    probe::print_allocations();
    if (session->stopped()) probe::report(argc, argv, session->stop(), session->periods());
#endif
    std::cout << "PERIODS " << session->periods() << " LOGIC_FRAMES " << session->logic_frames() << ' '
              << (session->stopped() ? "STOP " + runtime::describe(session->stop()) : std::string("RUNNING")) << '\n'
              << "MS_PER_PERIOD " << elapsed / static_cast<double>(session->periods()) << '\n';
    if (watcher) {
        std::ofstream report(std::filesystem::path(argv[6]) / "report.txt");
        watcher->report(report);
    }
    if (check) return check->report() ? EXIT_SUCCESS : EXIT_FAILURE;
    if (trace || variables || watcher || logic) return EXIT_SUCCESS;
    std::vector<std::uint8_t> rgb;
    for (const auto color : frame->pixels) append_rgb(rgb, color);
    if (!write_bytes(argv[6], rgb)) return EXIT_FAILURE;
    if (argc >= 8 && !write_bytes(argv[7], session->ram().bytes)) return EXIT_FAILURE;
    if (argc == 9) {
        std::vector<std::uint8_t> vram;
        vram.reserve(session->display().lspc.vram.size() * 2U);
        for (const auto word : session->display().lspc.vram) {
            vram.push_back(static_cast<std::uint8_t>(word >> 8U));
            vram.push_back(static_cast<std::uint8_t>(word));
        }
        if (!write_bytes(argv[8], vram)) return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

// Compares the length of the frames that tools/measure_frame_cost.py recorded with the pacing model's.
// Work RAM and the VRAM below the sprite lists' scratch, as reference_full_play.lua records them.
struct FollowedState {
    static constexpr std::size_t kVramWords = 0x8600U;
    std::array<std::uint8_t, 0x10000> ram{};
    std::array<std::uint16_t, kVramWords> vram{};
    std::uint64_t period = 0U;

    void take(const runtime::GameSession& session) {
        std::copy(session.ram().bytes.begin(), session.ram().bytes.begin() + ram.size(), ram.begin());
        std::copy(session.display().lspc.vram.begin(), session.display().lspc.vram.begin() + kVramWords, vram.begin());
        period = session.periods();
    }
};

// Keeps the state at the first actor of a frame: the VBlank interrupt that started it has shown the frame before. During the
// actors 0x10008A tells how many VBlanks the original has had by the time the boss tune's delay (P1 0x00170E) reads it.
class FrameStart final : public recomp::NativeActorObserver {
public:
    static constexpr std::uint32_t kVblankCounter = 0x0010008AU;
    explicit FrameStart(runtime::GameSession& session) : session_(session) {}
    void before_actor_frame(const recomp::CartridgeRam&, std::uint32_t) override {
        if (!waiting) return;
        waiting = false;
        state->take(session_);
        session_.poke(kVblankCounter, static_cast<std::uint8_t>(state->ram[0x8AU] + counted_vblanks));
    }
    void end_period() {
        if (waiting || restored_ == state->period) return;
        restored_ = state->period;
        // A VBlank may have counted since, when the frame began before it.
        const auto now = session_.ram().bytes[0x8AU];
        session_.poke(kVblankCounter, static_cast<std::uint8_t>(now >= counted_vblanks ? now - counted_vblanks : 0U));
    }
    std::unique_ptr<FollowedState> state = std::make_unique<FollowedState>();
    bool waiting = true;
    std::uint8_t counted_vblanks = 0U;

private:
    runtime::GameSession& session_;
    std::uint64_t restored_ = ~std::uint64_t{0};
};

class Recording {
public:
    explicit Recording(const char* path) : file_(path, std::ios::binary) {}
    // Brings `state` up to the next root wait.
    bool next() {
        std::array<unsigned char, 13> head{};
        if (!file_.read(reinterpret_cast<char*>(head.data()), head.size())) return false;
        const auto value = [&head](std::size_t at, int bytes) {
            std::uint32_t result = 0U;
            for (int i = bytes - 1; i >= 0; --i) result = result << 8U | head[at + static_cast<std::size_t>(i)];
            return result;
        };
        key = {value(0U, 2), value(2U, 4)};
        state.period = value(6U, 4);
        counted_vblanks = head[12];
        for (auto blocks = value(10U, 2); blocks != 0U; --blocks) {
            std::array<unsigned char, 66> block{};
            if (!file_.read(reinterpret_cast<char*>(block.data()), block.size())) return false;
            const std::size_t number = block[0] | block[1] << 8U;
            if (number < 1024U) std::copy(block.begin() + 2, block.end(), state.ram.begin() + static_cast<std::ptrdiff_t>(number * 64U));
            else for (std::size_t i = 0U; i < 32U; ++i)
                state.vram.at((number - 1024U) * 32U + i) = static_cast<std::uint16_t>(block[2U + 2U * i] | block[3U + 2U * i] << 8U);
        }
        return true;
    }
    std::pair<std::uint32_t, std::uint32_t> key{};      // entry into the cartridge, root waits since its first
    std::uint8_t counted_vblanks = 0U;                  // what P1 0x00170E saw of 0x10008A in that frame
    FollowedState state{};

private:
    std::ifstream file_;
};

// The 16 bytes that an operator's settings leave in 0x10FD84..0x10FD93, and in the backup RAM of the original.
int print_settings(char** argv) {
    runtime::FileStorage storage;
    if (!load_roms(storage, argv[2])) return EXIT_FAILURE;
    runtime::OperatorSettings settings;
    if (!settings.set_all(argv[3])) { std::cerr << "unknown setting in " << argv[3] << '\n'; return EXIT_FAILURE; }
    const auto session = std::make_unique<runtime::GameSession>(storage);
    session->set_settings(settings);
    if (!session->power_on(runtime::PowerOn::machine)) return EXIT_FAILURE;
    for (std::size_t i = 0U; i < runtime::OperatorSettings::kBytes; ++i) std::printf("%02x", unsigned{session->ram().bytes[0xFD84U + i]});
    std::printf("\n");
    return EXIT_SUCCESS;
}

int follow_recording(int argc, char** argv) {
    // "model": the frames take as long as the pacing model says, to measure it.
    // "<entry>.<frame>=<file>": saves the native work RAM right after that frame.
    // "settings:difficulty=8,blood=on": what the operator has set (runtime/operator_settings.h).
    bool follow_lengths = true;
    std::ostringstream wrong_lengths;
    std::map<std::string, std::string> saved;
    std::ofstream costs;
    runtime::OperatorSettings settings;
    for (int i = 7; i < argc; ++i) {
        if (const std::string_view option = argv[i]; option.starts_with("settings:")) {
            if (!settings.set_all(option.substr(9U))) { std::cerr << "unknown " << option << '\n'; return EXIT_FAILURE; }
            continue;
        }
        if (const auto wanted = split(argv[i], '='); wanted.size() == 2U && wanted[0] == "costs") costs.open(wanted[1]);
        else if (wanted.size() == 2U) saved[wanted[0]] = wanted[1];
        else follow_lengths = follow_lengths && std::string_view(argv[i]) != "model";
    }
    using Key = std::pair<std::uint32_t, std::uint32_t>;
    runtime::FileStorage storage;
    if (!load_roms(storage, argv[2])) return EXIT_FAILURE;
    auto session = std::make_unique<runtime::GameSession>(storage);
    session->set_pacing(pacing);
    session->set_settings(settings);
    const bool machine = std::string_view(argv[3]) == "machine";
    if (machine) {
        if (!session->power_on(runtime::PowerOn::machine)) return EXIT_FAILURE;
    } else {
        auto start = std::make_unique<runtime::StartState>();
        if (!runtime::read_start_state(runtime::read_file(argv[3]), *start)) { std::cerr << "bad start state\n"; return EXIT_FAILURE; }
        session->start(*start);
    }
    auto recording = std::make_unique<Recording>(argv[4]);
    // 0x10008A counts the VBlanks since the frame started, and 0x10008D bit 7 tells that the last one has shown it.
    // The palettes of a frame may be copied one VBlank before its sprites are shown: 0x10C247 is clear again by the wait.
    // `shown`: the VBlank that shows the frame came just before its wait began.
    struct Timing { int vblanks = 0; bool palettes_first = false; std::uint8_t counted = 0U; bool shown = false; };
    std::map<Key, Timing> timing;
    for (Recording scan(argv[4]); scan.next();) {
        const auto& ram = scan.state.ram;
        // Bit 7 is set as well when the frame ended in the wait for the list before (P1 0x07F994): its own is still to be shown.
        const bool list_waits = ram[(ram[0x6656U] & 0x80U) != 0U ? 0x7C2CU : 0x9202U] != 0U;
        timing[scan.key] = {ram[0x8AU] - (list_waits ? 0 : ram[0x8DU] >> 7U), ram[0xC247U] == 0U, scan.counted_vblanks, !list_waits && (ram[0x8DU] & 0x80U) != 0U};
    }
    FrameStart frame_start(*session);
    session->observe_actors(&frame_start);
    runtime::OriginalPacing::Trace trace;
    if (costs.is_open()) session->trace_pacing(&trace);
    std::uint32_t last_staging = 0U;

    std::multimap<Key, std::vector<std::string>> script;
    {
        std::ifstream file(argv[5]);
        std::string text;
        while (std::getline(file, text, ',')) {
            auto parts = split(text, ':');
            const auto key = split(parts.at(0), '.');
            const Key at{std::stoul(key.at(0)), std::stoul(key.at(1))};
            parts.erase(parts.begin());
            script.emplace(at, parts);
        }
    }
    std::vector<bool> ignored(0x10000U), shimmer(0x10000U);
    {
        std::ifstream file(argv[6]);
        std::string kind;
        std::size_t address = 0U;
        while (file >> kind >> std::hex >> address) (kind == "shimmer" ? shimmer : ignored).at(address) = true;
    }
    constexpr std::size_t kVblanks = 0x8AU, kFrameReady = 0x8DU, kActors = 0x10A4U, kActorBytes = 0xA8U, kTuneDelay = 0x6EU;
    // A map upload that is put off to the next VBlank (0x001428) keeps all registers below 0x101092. Its continuation 0x096C62
    // loads D6, D7 and A2-A4 before it uses them, and native play does not know the caller's.
    const auto unread_register = [](const FollowedState& state, std::size_t at) {
        constexpr std::size_t kTop = 0x1092U, kEntry = 0x40U;
        if (at < kTop - 8U * kEntry || at >= kTop) return false;
        const auto offset = (at - (kTop - 8U * kEntry)) % kEntry;
        const auto pc = state.ram.begin() + static_cast<std::ptrdiff_t>(at - offset + 0x3CU);
        constexpr std::array<std::uint8_t, 4> upload{0x00U, 0x09U, 0x6CU, 0x62U};
        return std::equal(upload.begin(), upload.end(), pc) && ((offset >= 0x18U && offset < 0x20U) || (offset >= 0x28U && offset < 0x34U));
    };
    // The boss tune's delay counts display periods, not frames (tools/check_system_return.py, TUNE_WAITS).
    const auto counts_periods = [](const FollowedState& state, std::size_t at) {
        constexpr std::array<std::uint8_t, 4> tune{0x00U, 0x0DU, 0x7AU, 0xDAU};
        if (at < kActors || at >= 0x8000U || ((at - kActors) % kActorBytes) / 2U != kTuneDelay / 2U) return false;
        const auto slot = state.ram.begin() + static_cast<std::ptrdiff_t>(at - (at - kActors) % kActorBytes);
        return std::equal(tune.begin(), tune.end(), slot);
    };
    constexpr std::size_t kWobbleMode = 0x13U, kColumns = 0x5BEAU, kPalettesReady = 0xC247U, kPaletteBuffer = 0xA21AU;
    const auto shimmers = [](const FollowedState& state) {
        constexpr std::array<std::uint8_t, 4> callback{0x00U, 0x05U, 0x37U, 0xECU};
        return state.ram[kWobbleMode] != 0U || std::equal(callback.begin(), callback.end(), state.ram.begin() + 6);
    };

    // The shimmer's state stays behind when the effect is over: still left out as long as neither side has written it again.
    std::vector<std::int32_t> shimmer_left(0x10000U, -1);
    const auto pair_of = [](std::uint8_t want, std::uint8_t native) { return static_cast<std::int32_t>(want << 8U | native); };

    auto now = std::make_unique<FollowedState>(), after = std::make_unique<FollowedState>(), before_next = std::make_unique<FollowedState>();
    auto frame = std::make_unique<hal::FrameBuffer>();
    hal::PadState pads{};
    std::optional<hal::PadState> at_vblank;     // what that VBlank's interrupt saw, if the script changed the controls after it
    std::map<std::string, unsigned> places;     // where it differed, and in how many frames
    unsigned compared = 0U, exact = 0U, printed = 0U, same_length = 0U, lengths = 0U;
    std::uint64_t should_last = 0U, did_last = 0U;      // periods
    std::uint64_t base = 0U, reference_start = 0U, native_start = 0U;
    Key key{machine ? 0U : 1U, 0U}, pending{};
    bool in_system = machine, first = true, more = recording->next(), have_pending = false;
    bool input_due = false;
    unsigned beyond = 0U;       // periods since the original handed the machine back to the system ROM and native play did not

    const auto compare = [&] {
        while (more && recording->key < pending) {
            std::cout << "NATIVE_SKIPPED " << recording->key.first << '.' << recording->key.second << '\n';
            more = recording->next();
        }
        if (!more || recording->key != pending) return;     // the system ROM interrupted this frame before its wait
        if (costs.is_open()) {      // the recording need not have more than the frames' lengths
            more = recording->next();
            return;
        }
        const auto& reference = recording->state;
        const bool wobble = shimmers(reference) || shimmers(*after) || shimmers(*before_next);
        std::set<std::size_t> columns;
        if (wobble) for (std::size_t k = 0U; k < 21U; ++k)
            for (const auto* state : {&reference, static_cast<const FollowedState*>(after.get())})
                columns.insert(static_cast<std::size_t>(state->ram[kColumns + 4U * k] << 8U | state->ram[kColumns + 4U * k + 1U]));
        // The original's wait was over when it began: a VBlank has already shown this frame.
        const bool shown = (reference.ram[kFrameReady] & 0x80U) != 0U && !frame_start.waiting;
        const auto& last = shown ? *frame_start.state : *before_next;
        // A VBlank came before the wait: it may already have copied the palettes, which clears their changed bits.
        const bool longer = !follow_lengths && reference.ram[kVblanks] != 0U;
        std::ostringstream bad;
        unsigned count = 0U;
        const auto differs = [&](const char* space, std::size_t at, unsigned want, unsigned one, unsigned two) {
            std::ostringstream name;
            name << space << std::hex << std::setfill('0') << std::setw(4) << at;
            ++places[name.str()];
            if (++count <= 8U) bad << ' ' << name.str() << '=' << std::hex << want << '/' << one << '/' << two;
        };
        for (std::size_t i = 0U; i < reference.ram.size(); ++i) {
            const auto want = reference.ram[i], one = after->ram[i], two = last.ram[i];
            if (wobble && shimmer[i]) shimmer_left[i] = pair_of(want, one);
            if (want == one || want == two || ignored[i] || (shimmer[i] && shimmer_left[i] == pair_of(want, one))) continue;
            if ((shown && i == kFrameReady) || (!follow_lengths && counts_periods(reference, i)) || unread_register(reference, i)) continue;
            // With the model's own frame lengths: the rules of tools/check_power_on.py for a frame of three periods or more.
            if (!follow_lengths && i == kPalettesReady && want == 0xFFU && before_next->period > after->period) continue;
            if (i == kPalettesReady && pending.second == 0U) continue;     // the first wait may lie on either side of a VBlank
            if (longer && i >= kPaletteBuffer && i < kPaletteBuffer + 256U * 32U && (i - kPaletteBuffer) % 32U == 0U && want == (one & 0x7FU)) continue;
            differs("10", i, want, one, two);
        }
        for (std::size_t i = 0U; i < reference.vram.size(); ++i) {
            const auto want = reference.vram[i], one = after->vram[i], two = last.vram[i];
            if (want != one && want != two && !columns.contains(i)) differs("v", i, want, one, two);
        }
        ++compared;
        if (count == 0U) ++exact;
        else if (++printed <= 60U)
            std::cout << "DIFF " << pending.first << '.' << pending.second << " period " << after->period << " mame " << reference.period << ' ' << count << " bytes:"
                      << bad.str() << '\n';
        // A frame begins two periods after the last one, or in the VBlank that ends a later wait.
        const auto next_start = std::max(reference_start + 2U, reference.period + 1U);
        // With the model's own lengths the game may take another course (the boss tune's delay counts periods): then the lengths belong to different frames.
        if (pending.second > 1U && (follow_lengths || count == 0U)) {
            ++lengths;
            const auto should = next_start - reference_start, is = before_next->period + 1U - native_start;
            should_last += should;
            did_last += is;
            if (should == is) ++same_length;
            else if (!follow_lengths) wrong_lengths << ' ' << pending.first << '.' << pending.second << ':' << should << '/' << is;
        }
        reference_start = next_start;
        native_start = before_next->period + 1U;
        more = recording->next();
    };

    while (!session->stopped()) {
        const bool system = session->in_system_rom();
        if (system && !in_system && have_pending) { compare(); have_pending = false; }
        if (!system) {
            if (in_system) { ++key.first; base = session->logic_frames(); }
            const Key current{key.first, static_cast<std::uint32_t>(session->logic_frames() - base)};
            if (first || in_system || current != key) {
                if (have_pending) compare();
                key = pending = current;
                if (costs.is_open()) {
                    costs << "C " << key.first << '.' << key.second << ' ' << last_staging << ' ';
                    for (std::size_t i = 0U; i < trace.vblanks.size(); ++i) costs << (i == 0U ? "" : ",") << trace.vblanks[i];
                    costs << (trace.vblanks.empty() ? "-" : "") << std::hex;
                    for (const auto& one : trace.actors)
                        costs << ' ' << one.handler << ':' << std::dec << one.counted << '/' << one.sprites << (one.leaves ? "x" : "") << std::hex;
                    costs << std::dec << '\n';
                    last_staging = trace.staging;
                    trace = {};
                }
                first = false;
                have_pending = true;
                frame_start.waiting = true;
                after->take(*session);
                if (const auto file = saved.find(std::to_string(key.first) + '.' + std::to_string(key.second)); file != saved.end())
                    write_bytes(file->second, std::vector<std::uint8_t>(after->ram.begin(), after->ram.end()));
                input_due = true;
            }
            if (input_due && session->at_frame_wait()) {    // the original gets them at its wait, not while it works
                input_due = false;
                if (const auto wait = timing.find(key); wait != timing.end() && wait->second.shown) at_vblank = pads;
                const auto [begin, end] = script.equal_range(key);
                for (auto entry = begin; entry != end; ++entry) {
                    const auto& parts = entry->second;
                    if (const auto write = split(parts.at(0), '='); write.size() == 2U) {
                        session->poke(static_cast<std::uint32_t>(std::stoul(write[0], nullptr, 16)), static_cast<std::uint8_t>(hex(write[1])));
                        continue;
                    }
                    pads.pads[0] = static_cast<std::uint8_t>(hex(parts[0]));
                    if (parts.size() > 1U) pads.start_select = static_cast<std::uint8_t>(hex(parts[1]));
                    if (parts.size() > 2U) pads.pads[1] = static_cast<std::uint8_t>(hex(parts[2]));
                }
            }
            before_next->take(*session);
        }
        in_system = system;
        if (!more) break;
        if (!system && recording->key.first > key.first && ++beyond > 2000U) break;     // the original left this entry long ago
        if (system || recording->key.first <= key.first) beyond = 0U;
        if (const auto next = timing.find({key.first, key.second + 1U}); next != timing.end()) {
            if (follow_lengths) session->prescribe_frame(next->second.vblanks, next->second.palettes_first);
            frame_start.counted_vblanks = next->second.counted;
        }
        session->run_period(pads, *frame, at_vblank ? &*at_vblank : nullptr);
        at_vblank.reset();
        frame_start.end_period();
    }
    if (!follow_lengths) std::cout << "WRONG_LENGTHS" << wrong_lengths.str() << '\n';      // place:original's periods/the model's
    std::cout << "FOLLOWED " << compared << " EXACT " << exact << " SAME_LENGTH " << same_length << " OF " << lengths
              << " PERIODS " << should_last << ' ' << did_last << " LAST " << key.first << '.' << key.second
              << ' ' << (session->stopped() ? "STOP " + runtime::describe(session->stop()) : std::string(more ? "RUNNING" : "END")) << '\n';
    std::vector<std::pair<unsigned, std::string>> order;
    for (const auto& [place, frames] : places) order.emplace_back(frames, place);
    std::sort(order.rbegin(), order.rend());
    for (std::size_t i = 0U; i < order.size() && i < 24U; ++i) std::cout << (i == 0U ? "PLACES " : " ") << order[i].second << 'x' << order[i].first;
    if (!order.empty()) std::cout << '\n';
    return EXIT_SUCCESS;
}

int check_pacing(int argc, char** argv) {
    using runtime::OriginalPacing;
    std::map<std::pair<int, int>, unsigned> lengths;
    unsigned all = 0U, all_equal = 0U, without_counts = 0U;
    for (int file = 2; file < argc; ++file) {
        std::ifstream in(argv[file]);
        std::vector<int> vblanks;       // what native play counted of each; -1: not known
        std::optional<int> begun_by;
        int start = -1, body[7]{}, actors = 0;
        bool complete = false, joined = false;
        unsigned frames = 0U, equal = 0U, actual = 0U, modelled = 0U;
        for (std::string line; std::getline(in, line);) {
            std::istringstream fields(line);
            std::string kind;
            fields >> kind;
            if (kind == "A") {
                actors = OriginalPacing::kRootCycles;
                joined = true;
                for (std::string item; fields >> item;) {
                    const auto handler = static_cast<std::uint32_t>(std::stoul(item, nullptr, 16));
                    const auto drawn = item.find('/'), by_itself = item.rfind('/');
                    if (by_itself == drawn) {
                        joined = false;
                        break;
                    }
                    actors += OriginalPacing::actor_cycles(handler, item.back() == 'x', std::max(0, std::stoi(item.substr(drawn + 1U))),
                        std::stoi(item.substr(by_itself + 1U)));
                }
            } else if (kind == "F") {
                for (auto& value : body) fields >> value;
                complete = body[6] > 0;     // the staging that native play counted
            } else if (kind == "I") {
                int skipped = 0, counted = -1;
                for (int i = 0; i < 5; ++i) fields >> skipped;
                vblanks.push_back(fields >> counted ? counted : -1);
            } else if (kind == "N") {
                int at = 0, timers = 0, cycles = 0;
                std::uint32_t callback = 0U;
                fields >> at >> timers >> cycles >> std::hex >> callback;
                if (start >= 900 && complete && joined && begun_by && *begun_by >= 0 && at > start && at - start <= 60) {
                    constexpr int kNothingToShow = 400;
                    const int length = at - start;
                    const auto period = OriginalPacing::kCyclesPerPeriod - OriginalPacing::kVblankCycles -
                        timers * OriginalPacing::timer_cycles(callback) / length;
                    auto left = actors + body[2] + body[6] - (period - *begun_by);
                    int model = 1;
                    for (; left > 0; ++model) {     // the last interrupt that the recording has shows the frame
                        const auto next = static_cast<std::size_t>(model) < vblanks.size() ? vblanks[static_cast<std::size_t>(model) - 1U] : -1;
                        left -= period - (next >= 0 ? next : kNothingToShow);
                    }
                    model = std::max(model, 2);
                    ++frames;
                    equal += model == length;
                    actual += static_cast<unsigned>(length);
                    modelled += static_cast<unsigned>(model);
                    ++lengths[{length, model}];
                }
                start = at;
                complete = false;
                begun_by = vblanks.empty() ? std::nullopt : std::optional(vblanks.back());
                vblanks.clear();
            }
        }
        // A recording that native play has not followed: its costs count in the table's averages, but cannot be checked.
        without_counts += frames == 0U;
        if (frames == 0U) continue;
        all += frames;
        all_equal += equal;
        std::printf("%s FRAMES %u EQUAL %.1f%% PERIODS %u MODEL %u (%+.2f%%) FIXED %+.1f%%\n", argv[file], frames, 100.0 * equal / frames,
                    actual, modelled, 100.0 * modelled / actual - 100.0, 200.0 * frames / actual - 100.0);
    }
    if (all == 0U) return EXIT_FAILURE;
    std::printf("ALL FRAMES %u EQUAL %.2f%%, %u recordings that native play has not followed left out\n", all, 100.0 * all_equal / all, without_counts);
    for (const auto& [length, count] : lengths)
        if (length.first <= 6) std::printf("  %d periods, model %d: %u\n", length.first, length.second, count);
    return EXIT_SUCCESS;
}

// The pages of the menu for a game over the network: choice, address, waiting.
int draw_online_menu(char** argv) {
    runtime::FileStorage storage;
    if (!load_roms(storage, argv[2])) return EXIT_FAILURE;
    const std::string_view page = argv[3];
    runtime::OnlineMenu menu;
    menu.open("");
    (void)menu.step({}, {});
    if (page == "address") {
        (void)menu.step({.pads = {hal::kPadDown}}, {});
        (void)menu.step({}, {});
        (void)menu.step({.pads = {hal::kPadA}}, {});
        (void)menu.step({}, {.text = "a-computer.example.org:7845"});
    } else if (page == "waiting") {
        menu.say({"WAITING FOR PLAYER 2", "", "PORT 7845 OF", "192.0.2.100", "2001:db8:1234:5678:9abc:def0:1234:5678"}, true);
    }
    const auto frame = std::make_unique<hal::FrameBuffer>();
    frame->pixels.fill(0x808080U);
    menu.draw(*frame, storage.tiles());
    std::vector<std::uint8_t> rgb;
    for (const auto color : frame->pixels) append_rgb(rgb, color);
    return write_bytes(argv[4], rgb) ? EXIT_SUCCESS : EXIT_FAILURE;
}

// Loads mods like the game does and prints what the player would read. Without names: the mods there and what rules know.
int check_mods(int argc, char** argv) {
    if (argc == 4) {
        for (const auto& mod : runtime::find_mods(argv[3])) std::cout << "mod " << mod.id << ": " << mod.name << '\n';
        for (const auto& name : runtime::ModRules::known_names())
            std::cout << name.name << " = " << name.meaning << (!name.about.empty() ? "   // " : "") << name.about << '\n';
        return EXIT_SUCCESS;
    }
    runtime::FileStorage storage;
    if (!load_roms(storage, argv[2])) return EXIT_FAILURE;
    if (std::string_view(argv[1]) == "modmenu") {   // the menu with its second entry chosen and the first one on
        runtime::ModMenu menu;
        const auto found = runtime::find_mods(argv[3]);
        menu.open(found, {found.empty() ? "" : found.front().id});
        (void)menu.step({});
        (void)menu.step({.pads = {hal::kPadDown}});
        const auto frame = std::make_unique<hal::FrameBuffer>();
        frame->pixels.fill(0x808080U);
        menu.draw(*frame, storage.tiles());
        std::vector<std::uint8_t> rgb;
        for (const auto color : frame->pixels) append_rgb(rgb, color);
        return write_bytes(argv[4], rgb) ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    runtime::ModSet mods;
    const bool good = runtime::load_mods(storage.data(), argv[3], runtime::split_mod_list(argv[4]), mods);
    for (const auto& message : mods.messages) std::cout << message << '\n';
    for (const auto& mod : mods.active) std::cout << "OK " << mod.id << ": " << mod.name << '\n';
    std::cout << "RULES " << mods.rules.size() << " SOUNDS " << mods.sounds.size() << '\n';
    return good ? EXIT_SUCCESS : EXIT_FAILURE;
}

}  // namespace

int main(int argc, char** argv) {
    // "--original-pacing" before the command: play slows down where the original did.
    if (argc > 1 && std::string_view(argv[1]) == "--original-pacing") {
        pacing = runtime::Pacing::original;
        --argc;
        ++argv;
    }
    const std::string_view command = argc > 1 ? argv[1] : "";
    if (command == "pacing" && argc >= 3) return check_pacing(argc, argv);
    if (command == "render" && argc >= 5) return render_captures(argc, argv);
    if (command == "frames" && argc == 6) return run_captured_frames(argv);
    if (command == "play" && (argc == 7 || argc == 8 || argc == 9)) return play(argc, argv);
    if ((command == "playtrace" || command == "playboth" || command == "playlogic") && argc == 7) return play(argc, argv);
    if ((command == "playsmooth" || command == "playwide") && argc >= 7 && argc <= 12) return play(argc, argv);
    if (command == "playstates" && argc == 8) return play(argc, argv);
    if (command == "follow" && argc >= 7) return follow_recording(argc, argv);
    if (command == "modmenu" && argc == 5) return check_mods(argc, argv);
    if (command == "onlinemenu" && argc == 5) return draw_online_menu(argv);
    if (command == "mods" && (argc == 4 || argc == 5)) return check_mods(argc, argv);
    if (command == "settings" && argc == 4) return print_settings(argv);
    if (command == "crawl" && argc == 9) return crawl(argv);
    if (command == "playsystem" && argc == 6) return play(argc, argv);
    std::cerr << "usage: display_probe render <rom_dir> <capture_dir> <frame>...\n"
                 "       display_probe frames <rom_dir> <capture_dir> <boundary> <first_period>\n"
                 "       display_probe play <rom_dir> <boot|attract|start_state> <periods> <script> <out.bin> [ram.bin [vram.bin]]\n"
                 "       display_probe playtrace <rom_dir> <machine|attract|boot|start_state> <periods> <script> <directory>\n"
                 "       display_probe playlogic <rom_dir> <machine|attract|boot|start_state> <periods> <script> <file>\n"
                 "       display_probe follow <rom_dir> <machine|start_state> <recording> <script> <ignored> [model] [<entry>.<frame>=<file>]...\n"
                 "       display_probe playboth <rom_dir> <boot|attract|start_state> <periods> <script> <directory>\n"
                 "       display_probe playstates <rom_dir> <boot|attract|start_state> <periods> <script> <directory> <per_state>\n"
                 "       display_probe crawl <rom_dir> <list> <directory> <chains> <frames> <per_state> <seed>\n"
                 "       display_probe pacing <recording>...\n"
                 "       display_probe mods <rom_dir> <mods_dir> [<name>+<name>...]\n"
                 "       display_probe modmenu <rom_dir> <mods_dir> <out.rgb>\n"
                 "       display_probe onlinemenu <rom_dir> <choice|address|waiting> <out.rgb>\n"
                 "       display_probe playsystem <rom_dir> <boot|attract|start_state> <periods> <script>\n";
    return EXIT_FAILURE;
}
