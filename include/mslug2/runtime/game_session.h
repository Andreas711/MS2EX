#pragma once

// Plays the game natively: one call of run_period is one display period at 59.1856 Hz, from the VBlank interrupt to the
// next one, and yields one picture and the sound that goes with it. The game itself produces a new logic frame every second VBlank.
//
// The session supplies what the hardware and the system ROM supplied: the VBlank and raster interrupts, SYSTEM_IO's
// input block, coins and credits, the picture, the sound CPU and its chip, and the way back into the cartridge when a game or the attract sequence
// ends (docs/runtime-plan.md, "System ROM"). A logic frame is computed at once within the VBlank that started it. With
// Pacing::original its picture is held back for as long as the 68000 would have been busy, so that play slows down where
// the original did (original_pacing.h); with Pacing::fixed every logic frame takes two periods.

#include "mslug2/hal/audio.h"
#include "mslug2/hal/backup.h"
#include "mslug2/hal/input.h"
#include "mslug2/hal/storage.h"
#include "mslug2/hal/video.h"
#include "mslug2/recomp/frame_runner.h"
#include "mslug2/recomp/game_picture.h"
#include "mslug2/runtime/bios_system_io.h"
#include "mslug2/runtime/memory_card.h"
#include "mslug2/runtime/mod_rules.h"
#include "mslug2/runtime/operator_settings.h"
#include "mslug2/runtime/original_pacing.h"
#include "mslug2/runtime/second_pair.h"
#include "mslug2/runtime/sound_system.h"
#include "mslug2/runtime/start_state.h"
#include "mslug2/video/direct_picture.h"
#include "mslug2/video/reference_renderer.h"

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace mslug2::runtime {

// Why native play cannot continue: normally an actor whose handler has no native translation yet.
struct SessionStop {
    recomp::NativeFrameStage stage = recomp::NativeFrameStage::none;
    recomp::NativeActorSegmentStop actor_stop = recomp::NativeActorSegmentStop::boundary;
    std::uint32_t handler = 0U;
    std::uint32_t actor = 0U;
};
std::string describe(const SessionStop& stop);

// Where power_on begins.
enum class PowerOn : std::uint8_t {
    machine,        // as the cabinet does: hardware test, NEO-GEO logo, attract sequence, no credit
    attract,        // the attract sequence at once
    mission_menu,   // not the original's: the title with one credit, whose Start opens a mission menu
};

// Everything of a session that changes from period to period, but for the sound.
struct SessionState {
    struct TimedWrite {
        int pixel = 0;
        std::uint32_t address = 0U;
        std::uint16_t value = 0U;
    };
    // The system ROM's turn. `period` counts display periods since the cartridge lost control; USER runs again at
    // `user_at`, and the game's first frame root wait follows 12 periods later.
    struct SystemRom {
        bool active = false;
        bool returned = false;      // through SYSTEM_RETURN; otherwise a credit ended the attract sequence
        bool logo = false;
        bool testing = false;       // the hardware test at power-on, whose periods `period` counts; the logo follows
        bool powered_on = false;    // the logo follows the hardware test
        bool coin_sound = false;    // COIN_SOUND is owed to the cartridge
        bool reminder = false;      // of the card in the slot, after a game
        unsigned period = 0U;
        unsigned user_at = 0U;
    } system_;
    struct MissionMenu {
        bool enabled = false;
        bool open = false;
        bool wait_for_a_release = false;
        std::uint8_t stage = 0U;
        std::uint8_t previous = 0U;
    } menu_;
    Pacing pacing_ = Pacing::fixed, wanted_pacing_ = Pacing::fixed;
    OriginalPacing load_;
    StartState state_{};
    BiosCoins coins_{};
    SessionStop stop_{};
    std::uint32_t wait_d2_ = 0U;        // registers of the waiting root, which the VBlank handler reads
    std::uint8_t wait_d5_low_ = 0U;
    std::optional<std::uint8_t> list_wait_{};   // the frame ended in the wait at P1 0x07F994, with this D0
    bool overlaps_ = false;                     // the frame began before the last one was shown or its wait was over
    bool frame_due_ = false;                    // the next one does: the root's wait was over as it began
    std::uint64_t periods_ = 0U;
    std::uint64_t logic_frames_ = 0U;
    // Raster timer, in pixels from the start of the current period; negative when it is not running.
    int test_pixel_ = -1;       // pixels from power-on to the start of this period during the hardware test
    int card_test_pixels_ = 0;  // how much longer the hardware test takes with the card in the slot
    bool logo_due_ = false;     // the system ROM places its logo during this period
    int timer_due_ = -1;
    // Register writes of raster interrupts that the beam has not reached yet.
    std::array<TimedWrite, 128> timed_writes_{};
    std::size_t timed_head_ = 0U, timed_count_ = 0U;
    // What the picture is drawn from: the contents of the video chip, or the game's own description of it (GameSession::
    // set_direct_picture). Changing over takes until a whole new picture has come: both are kept up to date for so long.
    enum class PictureFrom : std::uint8_t { chip, chip_for_now, game, game_for_now } picture_from_ = PictureFrom::chip;
    bool system_screen_ = false;    // the picture is the system ROM's, which only the chip has
};

// A session at the end of a period, with everything that decides how it goes on.
struct SessionSnapshot {
    SessionState session{};
    SoundSystem::Snapshot sound{};
    ModRules::State rules{};
    SecondPair::State second_pair{};
    std::vector<recomp::SpriteLog> sprites{};       // one if the session keeps such a log
    std::vector<recomp::GamePicture> picture{};     // one if the session draws from it, or is about to
};

// Sees every visible line of a picture just before it is drawn.
class PictureObserver {
public:
    virtual ~PictureObserver() = default;
    virtual void begin_picture() = 0;
    // `renderer` has chosen the line's sprites.
    virtual void line(int line, const DisplayState& display, hal::TileSource& tiles, video::ReferenceRenderer& renderer) = 0;
    // Instead of that in a session that draws without the video chip.
    virtual void line(int line, const DisplayState& display, hal::TileSource& tiles, const recomp::GamePicture& picture) = 0;
    virtual void end_picture() = 0;
};

class GameSession : private SessionState {
public:
    explicit GameSession(hal::Storage& storage) : storage_(storage), sound_(storage) {}

    // Draws the picture from the game's own description of it (recomp/game_picture.h), without the video chip: then nothing is
    // left out where the chip has no room, and its memory is not kept up to date. The system ROM's own screens are still drawn by
    // the chip. Can be changed at any time; until the game has given a whole new picture, the other way goes on.
    void set_direct_picture(bool direct);
    [[nodiscard]] bool draws_direct() const { return (picture_from_ == PictureFrom::game || picture_from_ == PictureFrom::game_for_now) && !system_screen_; }

    // Can be changed at any time during play; the next period begins with it.
    void set_pacing(Pacing pacing) { wanted_pacing_ = pacing; }
    // Where the high scores stay while the machine is off; without it every power-on brings the default ones. It must outlive
    // the session. The next power_on reads it.
    void set_backup(hal::BackupMemory* backup) { backup_ = backup; }
    // The card in the machine's slot; none without it. It must outlive the session.
    void set_card(MemoryCard* card) { card_ = card; }
    // The operator's settings that differ from the cartridge's own. The next power_on uses them.
    void set_settings(const OperatorSettings& settings) { settings_ = settings; }
    // The rules of the mods that are on; none in the accurate game. They must outlive the session or the next call.
    void set_rules(ModRules* rules) { rules_ = rules != nullptr && !rules->empty() ? rules : nullptr; }
    // Players 3 and 4; none in the accurate game. It must outlive the session or the next call. To be set before power_on.
    void set_second_pair(SecondPair* pair) { second_pair_ = pair; }
    [[nodiscard]] const SecondPair* second_pair() const { return second_pair_; }
    bool power_on(PowerOn start = PowerOn::machine);
    // Reference tooling only. Interactive play always uses power_on.
    void start(const StartState& state);
    void observe_actors(recomp::NativeActorObserver* observer) { observer_ = observer; }
    void poke(std::uint32_t work_ram_address, std::uint8_t value) { state_.ram.bytes[work_ram_address & 0xFFFFU] = value; }

    // Reference tooling only, with Pacing::original: how long the frame that starts next takes (OriginalPacing::prescribe).
    void prescribe_frame(int vblanks, bool palettes_first) { load_.prescribe(vblanks, palettes_first); }
    void trace_pacing(OriginalPacing::Trace* trace) { load_.trace(trace); }

    // Copies of the state, for looking ahead and for going back. A session that takes over a snapshot needs the same ROMs,
    // rules, card and settings. Without `with_sound` the sound is left out, but for the byte the 68000 reads.
    void save(SessionSnapshot& out, bool with_sound = true) const;
    void restore(const SessionSnapshot& from, bool with_sound = true);
    // `instead_of_drawing`: only the observer sees the lines, without the menu, and run_period leaves `frame` alone.
    void observe_picture(PictureObserver* observer, bool instead_of_drawing = false) { picture_ = observer; draws_ = !instead_of_drawing; }
    // The menus of this program are drawn over the picture.
    [[nodiscard]] bool menu_open() const { return menu_.open; }
    // What that menu says about the controls, up to 31 letters.
    void set_menu_words(std::string words) { menu_words_ = std::move(words); }
    void draw_menu(hal::FrameBuffer& frame) const { if (menu_.open) draw_mission_menu(frame); }
    [[nodiscard]] recomp::CartridgeRam& ram_for_log() { return state_.ram; }

    // Runs one display period with these controls and draws it. After a stop the game is frozen: the call that stopped
    // still draws its period, later ones leave `frame` unchanged.
    // Reference tooling only: `at_vblank` is what the VBlank interrupt sees (coins, Start) if the controls change between it
    // and the logic frame that begins after it.
    void run_period(const hal::PadState& input, hal::FrameBuffer& frame, const hal::PadState* at_vblank = nullptr);
    // The sound of the last period; empty after a stop and without the sound ROMs.
    std::span<const hal::AudioSample> sound() const { return sound_.samples(); }
    // The bytes that the game and the system ROM wrote to the sound port in that period.
    std::span<const std::uint8_t> sound_commands() const { return sound_.commands(); }
    // SoundSystem::log_voices. The log must outlive the session or be taken away.
    void log_voices(VoiceLog* log) { sound_.log_voices(log); }

    bool stopped() const { return stop_.stage != recomp::NativeFrameStage::none; }
    const SessionStop& stop() const { return stop_; }
    std::uint64_t periods() const { return periods_; }
    std::uint64_t logic_frames() const { return logic_frames_; }
    const recomp::CartridgeRam& ram() const { return state_.ram; }
    const DisplayState& display() const { return state_.display; }
    // True between the cartridge's return to the system ROM and its next frame root wait.
    bool in_system_rom() const { return system_.active; }
    // False while the original would still be busy with the logic frame that has been computed.
    bool at_frame_wait() const { return !list_wait_ && !(pacing_ == Pacing::original && load_.holding()); }
    std::uint8_t credits_bcd() const { return coins_.credits[0]; }

private:
    void play_period(const hal::PadState& input, hal::FrameBuffer& frame, const hal::PadState* at_vblank);
    void leave_cartridge(bool returned);
    void run_system_period(const hal::PadState& input);
    bool run_vblank(const hal::PadState& input);
    bool start_cartridge();
    std::span<std::uint8_t> backup_block();
    bool reach_first_wait();
    bool finish_list_wait();
    void run_frame(const hal::PadState& input, bool in_last_period);
    void finish_frame(const recomp::NativeFrameResult& result);
    void render_rest();
    void write_display(std::uint32_t address, std::uint32_t data, std::uint8_t width);

    void apply(const std::vector<recomp::NativeFrameVideoWrite>& writes);
    void run_timer_interrupt(int due_pixel);
    void draw_period(hal::FrameBuffer& frame);
    void draw_line(int line, hal::TileSource& tiles, std::uint32_t*& out);
    [[nodiscard]] bool keeps_chip() const { return picture_from_ != PictureFrom::game; }
    void change_over();
    void show_system_screen();
    recomp::GamePicture& begin_description();

    recomp::NativeActorObserver* observer_ = nullptr;
    hal::BackupMemory* backup_ = nullptr;
    MemoryCard* card_ = nullptr;
    ModRules* rules_ = nullptr;
    SecondPair* second_pair_ = nullptr;
    std::string menu_words_ = "ARROWS CHOOSE  Z START  X BACK";
    PictureObserver* picture_ = nullptr;
    bool draws_ = true;
    OperatorSettings settings_{};
    void draw_mission_menu(hal::FrameBuffer& frame) const;
    bool on_title() const;

    hal::Storage& storage_;
    SoundSystem sound_;
    video::ReferenceRenderer renderer_;
    std::unique_ptr<recomp::GamePicture> description_{};    // if anything is drawn from it; state_.ram.picture is it or nothing
    std::unique_ptr<video::DirectPicture> direct_{};
    video::LineIndices indices_{};
    std::vector<recomp::NativeFrameVideoWrite> writes_{};   // reused; stops growing after the first periods
};

}  // namespace mslug2::runtime
