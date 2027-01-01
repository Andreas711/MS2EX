#include "mslug2/runtime/game_session.h"

#include "mslug2/runtime/host_text.h"
#include "mslug2/runtime/system_rom_display.h"

#include <cstdio>
#include <algorithm>

namespace mslug2::runtime {

namespace {

constexpr int kPixelsPerPeriod = video::kPixelsPerLine * video::kLinesPerFrame;

// Beam positions measured in MAME on the raster shimmer of the attract sequence (336 timer interrupts, spread of +-8
// pixels): the VBlank handler loads the timer 254 pixels after VBlank starts; a timer interrupt's first VRAM write lands
// 191 pixels after the timer ran out and its further ones follow 14 pixels apart.
constexpr int kTimerLoadPixel = 254;
constexpr int kTimerFirstWritePixels = 191;
constexpr int kTimerWriteSpacingPixels = 14;

constexpr std::size_t kVblankCounter = 0x008AU, kPeriodsBefore = 0x008BU;  // VBlanks since the frame began, and of the one before
constexpr std::size_t kFrameReadyFlag = 0x008DU;   // 0x10008D bit 7: the VBlank tick flushed the staged frame

// The system ROM's timing between two runs of the cartridge, in display periods, recorded by
// tools/capture_system_return.py: USER is called two periods after the return (after the logo, 469), the set-up it
// starts ends 11 periods later, and the frame root first waits in the next period.
constexpr unsigned kUserDelay = 2U, kCoinSoundDelay = 10U, kSetUpPeriods = 11U;

// The sound commands of the system ROM, recorded by tools/capture_sound_reference.py: 1 (stop the driver), 3 (reset it)
// twice, then the logo's jingle, seven periods later. A 3 precedes every start of the cartridge by a period.
constexpr unsigned kLogoSoundPeriod = 1U, kLogoJinglePeriod = 8U;
// After a game with a card in the slot: the reminder's first sound command, and the period behind the reminder.
constexpr unsigned kReminderSoundPeriod = 2U, kReminderEnd = 259U;
constexpr std::uint8_t kSoundStop = 1U, kSoundJingle = 2U, kSoundReset = 3U;

constexpr std::uint8_t kEurope = 2U;      // 0x10FD83
constexpr std::uint32_t kStackTop = 0x0010F300U;
constexpr std::size_t kSettings = 0xFD84U;

// The operator's settings 0x10FD84..0x10FD93, as the system ROM fills them in from the cartridge: P1 0x116, 0x11A and 0x11E
// point to the game's name for Japan, the USA and Europe. Six bytes follow the name (two times, two counts), then one byte
// per option, whose high digit is the default.
void load_default_settings(recomp::CartridgeRam& ram, std::span<const std::uint8_t> p1, std::uint8_t country) {
    constexpr std::size_t kName = 16U, kPlain = 6U, kOptions = 10U;
    const auto* const pointer = p1.data() + 0x116U + country * 4U;
    const std::size_t at = (std::size_t{pointer[1]} << 16U | std::size_t{pointer[2]} << 8U | pointer[3]) + kName;
    if (at + kPlain + kOptions > p1.size()) return;
    for (std::size_t i = 0U; i < kPlain; ++i) ram.bytes[kSettings + i] = p1[at + i];
    for (std::size_t i = 0U; i < kOptions; ++i) ram.bytes[kSettings + kPlain + i] = p1[at + kPlain + i] >> 4U;
}

constexpr std::uint8_t kTitleRequest = 3U, kAttractRequest = 2U;           // 0x10FDAE

// The fix layer while the hardware test runs.
class SystemFixTiles final : public hal::TileSource {
public:
    explicit SystemFixTiles(hal::TileSource& tiles) : tiles_(tiles) {}
    hal::SpriteTile sprite_tile(std::uint32_t code) override { return tiles_.sprite_tile(code); }
    const std::uint8_t* fix_tile(std::uint16_t code) override { return tiles_.system_fix_tile(code); }

private:
    hal::TileSource& tiles_;
};

}  // namespace

std::string describe(const SessionStop& stop) {
    using recomp::NativeFrameStage;
    const char* step = "render";
    switch (stop.stage) {
    case NativeFrameStage::none: return "running";
    case NativeFrameStage::actors: {
        const bool unknown = stop.actor_stop == recomp::NativeActorSegmentStop::unknown_handler;
        std::array<char, 96> text{};
        std::snprintf(text.data(), text.size(), "handler $%06X (actor $%06X) %s", static_cast<unsigned>(stop.handler),
                      static_cast<unsigned>(stop.actor), unknown ? "has no native translation" : "declined its state");
        return text.data();
    }
    case NativeFrameStage::precondition: step = "start"; break;
    case NativeFrameStage::irq: step = "VBlank interrupt"; break;
    case NativeFrameStage::wait: step = "VBlank wait"; break;
    case NativeFrameStage::root: step = "root actor"; break;
    case NativeFrameStage::timers: step = "raster interrupt"; break;
    default: break;
    }
    return std::string("the frame's ") + step + " step declined its state";
}

bool GameSession::power_on(PowerOn start) {
    const auto p1 = storage_.p1_rom(), p2 = storage_.p2_rom();
    if (p1.size() != 0x100000U || p2.size() != 0x200000U) return false;
    state_ = {};
    coins_ = {};
    system_ = {};
    menu_ = {.enabled = start == PowerOn::mission_menu};
    stop_ = {};
    periods_ = logic_frames_ = 0U;
    load_.reset();
    list_wait_.reset();
    if (rules_ != nullptr) rules_->reset();
    if (second_pair_ != nullptr) second_pair_->reset(rules_);
    overlaps_ = frame_due_ = false;
    timer_due_ = -1;
    timed_head_ = timed_count_ = 0U;
    test_pixel_ = -1;
    logo_due_ = false;
    system_screen_ = start == PowerOn::machine;
    auto& ram = state_.ram;
    if (picture_from_ != PictureFrom::chip) begin_description();
    auto& b = ram.bytes;
    // An MVS sold in Europe.
    b[0xFD82] = 0x80;
    b[0xFD83] = kEurope;
    load_default_settings(ram, p1, kEurope);
    settings_.apply(std::span(b).subspan<kSettings, OperatorSettings::kBytes>());
    b[0xFDC6] = card_ == nullptr ? 0x80 : 0;
    card_test_pixels_ = card_ == nullptr ? 0 : card_->test_at_power_on() ? kFormattedCardTestPixels : kUnformattedCardTestPixels;
    // USER with request 0, which the system ROM only calls on a machine that has never run the game: the default scores.
    if (recomp::run_cartridge_user_entry_in_work_ram(ram, 0).exit_kind !=
        recomp::CartridgeUserExitKind::SystemReturnColdBoot) return false;
    if (!recomp::load_default_high_scores_in_work_ram(ram, p1)) return false;
    // The system ROM restores the block a period before it calls USER. Nothing reads it before.
    if (backup_ != nullptr) (void)backup_->read(backup_block());
    (void)sound_.power_on();    // without its ROMs the game plays silently
    if (start == PowerOn::machine) {
        system_ = {.active = true, .testing = true};
        return true;
    }
    if (start == PowerOn::mission_menu) {
        // The host pays the first credit. First frame-root wait at reference frame 1215, before the first native period.
        coins_.credits[0] = 1U;
        b[0xFDDA] = 0x30;
        b[0xFDDB] = 0x3A;
    }
    b[0xFDAE] = start == PowerOn::attract ? kAttractRequest : kTitleRequest;
    if (!start_cartridge()) return false;
    // The VBlank before the first wait sends the first byte of the sound queue, 3.
    if (const auto sound = recomp::dispatch_sound(ram, sound_.reply()); sound.command) sound_.command(*sound.command);
    return reach_first_wait();
}

// The part of work RAM that the system ROM keeps in the backup RAM (0xD00320): the cartridge's header names its address and size.
std::span<std::uint8_t> GameSession::backup_block() {
    const auto p1 = storage_.p1_rom();
    const std::size_t address = std::size_t{p1[0x110]} << 8U | p1[0x111], size = std::size_t{p1[0x112]} << 8U | p1[0x113];
    auto& b = state_.ram.bytes;
    return address + size <= b.size() ? std::span(b).subspan(address, size) : std::span<std::uint8_t>{};
}

// USER (0x000122) for the title or the attract sequence, up to the frame root's first display work.
bool GameSession::start_cartridge() {
    const auto p1 = storage_.p1_rom();
    auto& ram = state_.ram;
    if (recomp::run_cartridge_user_entry_in_work_ram(ram, 0).exit_kind !=
        recomp::CartridgeUserExitKind::EnterFrameLoop) return false;
    if (!recomp::init_input_system_in_work_ram(ram, p1)) return false;
    const auto reset = recomp::clear_lspc_vram_and_reset_sprite_pool_in_work_ram(ram);
    if (!reset.config_run.valid || reset.config_run.trapped) return false;
    std::fill_n(state_.display.lspc.vram.begin(), reset.scb1_word_count, reset.scb1_fill_value);
    if (ram.picture != nullptr) {       // the same: nothing is there yet, and that is all there is to know about it
        begin_description();
        for (auto& list : ram.picture->lists) list.whole = true;
        change_over();
    }
    system_screen_ = false;
    recomp::FrameList<recomp::LspcRegisterWrite> writes;
    if (!recomp::emit_scene_sprite_reset(ram, reset.config_run, writes)) return false;
    for (const auto& write : writes) write_display(write.address, write.data, 2U);
    recomp::init_palette_system_in_work_ram(ram);
    if (!recomp::init_all_object_pools_in_work_ram(ram, p1).valid) return false;
    recomp::initialize_sound_queue(ram);
    recomp::initialize_frame_scheduler(ram);
    for (std::size_t i = 0U; i < 4U; ++i)       // 0x002462: the frame loop keeps its stack pointer
        ram.bytes[0x5AD4U + i] = static_cast<std::uint8_t>(kStackTop >> (24U - 8U * i));
    return recomp::init_frame_root_actor_in_work_ram(ram, recomp::kFrameRootActorAddress);
}

bool GameSession::reach_first_wait() {
    const auto p2 = storage_.p2_rom();
    auto& ram = state_.ram;
    const auto write = [this](std::uint32_t address, std::uint32_t data, std::uint8_t width) { write_display(address, data, width); };
    if (!recomp::begin_frame_root_display_in_work_ram(ram, p2, write).completed) return false;
    const auto scene = recomp::stage_frame_root_scene_direct_in_work_ram(ram, p2, 0, 0, write);
    if (scene.staged.sprites.waiting_on_other_buffer) {
        list_wait_ = static_cast<std::uint8_t>(scene.staged.sprites.d0_after_wait);
        return true;
    }
    if (!scene.handoff_written) return false;
    const auto wait = recomp::begin_frame_root_wait_in_work_ram(ram);
    if (!wait.accepted) return false;
    write(wait.video_address, wait.video_word, 2);
    return true;
}

// The end of the wait for the previous sprite list (P1 0x07F994), once a VBlank interrupt has shown it. That interrupt has
// also set 0x10008D, so the root's own wait is over as it begins: the next frame joins on. From then on the game stays in
// this phase, a frame ahead of its picture, until the cartridge starts again. It gets into it when a credit arrives in the
// first VBlank after a frame that was done early: the cartridge then starts with a list that was never shown.
bool GameSession::finish_list_wait() {
    writes_.clear();
    if (!recomp::finish_native_list_wait_in_work_ram(state_.ram, *list_wait_, writes_)) return false;
    apply(writes_);
    list_wait_.reset();
    overlaps_ = frame_due_ = (state_.ram.bytes[kFrameReadyFlag] & 0x80U) != 0U;
    return true;
}

void GameSession::write_display(std::uint32_t address, std::uint32_t data, std::uint8_t width) {
    // The chip's memory is behind three of its registers. The letters come that way, too.
    if (const auto port = address - 0x003C0000U; state_.ram.picture != nullptr && port < 6U) {
        if (width == 4U) {
            state_.ram.picture->write_letters(port, static_cast<std::uint16_t>(data >> 16U));
            state_.ram.picture->write_letters(port + 2U, static_cast<std::uint16_t>(data));
        } else {
            state_.ram.picture->write_letters(port, static_cast<std::uint16_t>(data));
        }
        if (!keeps_chip()) return;
    }
    video::write_register(state_.display.lspc, address, data, width);
}

void GameSession::set_direct_picture(bool direct) {
    switch (picture_from_) {
    case PictureFrom::chip:
        if (!direct) return;
        video::picture_from_chip(state_.display.lspc, state_.ram, begin_description());
        picture_from_ = PictureFrom::chip_for_now;
        break;
    case PictureFrom::game:
        if (direct) return;
        video::chip_from_picture(*description_, state_.display.lspc);
        picture_from_ = PictureFrom::game_for_now;
        break;
    case PictureFrom::chip_for_now:     // the chip still has everything
        if (direct) return;
        picture_from_ = PictureFrom::chip;
        state_.ram.picture = nullptr;
        return;
    case PictureFrom::game_for_now:
        if (!direct) return;
        picture_from_ = PictureFrom::game;
        description_->alone = true;
        return;
    }
    for (auto& list : description_->lists) list.whole = false;
    description_->alone = false;
}

recomp::GamePicture& GameSession::begin_description() {
    if (!description_) {
        description_ = std::make_unique<recomp::GamePicture>();
        direct_ = std::make_unique<video::DirectPicture>();
    }
    const auto actor = description_->actor;
    *description_ = {};
    description_->actor = actor;
    description_->alone = picture_from_ == PictureFrom::game;
    state_.ram.picture = description_.get();
    return *description_;
}

// Once a list of figures is shown that was begun after the change, both descriptions of the picture are complete.
void GameSession::change_over() {
    if ((picture_from_ != PictureFrom::chip_for_now && picture_from_ != PictureFrom::game_for_now) || !description_->shown().whole) return;
    picture_from_ = picture_from_ == PictureFrom::chip_for_now ? PictureFrom::game : PictureFrom::chip;
    description_->alone = picture_from_ == PictureFrom::game;
    if (picture_from_ == PictureFrom::chip) state_.ram.picture = nullptr;
}

void GameSession::show_system_screen() {
    system_screen_ = true;
    clear_system_display(state_.display);
}

void GameSession::start(const StartState& state) {
    menu_ = {};
    system_ = {};
    state_ = state;
    coins_ = {.credits = state.bios_credits_d00034};
    stop_ = {};
    periods_ = logic_frames_ = 0U;
    load_.reset();
    list_wait_.reset();
    overlaps_ = frame_due_ = false;
    timed_head_ = timed_count_ = 0U;
    system_screen_ = false;
    if (picture_from_ != PictureFrom::chip) {
        picture_from_ = PictureFrom::chip;
        set_direct_picture(true);
    }
    (void)sound_.power_on();    // what was playing is not part of the recorded state
    // The recorded state does not say how far a running timer had counted. The game reloads the timer in every VBlank
    // that uses it for a raster effect, so only interrupts without a visible effect start at an arbitrary position.
    timer_due_ = (state_.display.lspc.mode & video::kModeTimerRepeat) != 0U ? kTimerLoadPixel : -1;
}

void GameSession::apply(const std::vector<recomp::NativeFrameVideoWrite>& writes) {
    auto& lspc = state_.display.lspc;
    for (const auto& write : writes) {
        write_display(write.address, write.value, write.width);
        const bool loads_timer = write.address == 0x003C000AU || (write.address == 0x003C0008U && write.width == 4U);
        if (loads_timer && (lspc.mode & video::kModeTimerLoadOnWrite) != 0U)
            timer_due_ = kTimerLoadPixel + static_cast<int>(lspc.timer_reload) + 1;
    }
}

void GameSession::run_timer_interrupt(int due_pixel) {
    writes_.clear();
    auto* const picture = state_.ram.picture;
    const auto shaken = picture != nullptr ? picture->shake_count : 0U;
    if (!recomp::run_native_timer_irq_in_work_ram(state_.ram, storage_.p1_rom(), writes_)) {
        if (!stopped()) stop_.stage = recomp::NativeFrameStage::timers;
        return;
    }
    load_.timer_interrupt(state_.ram);
    // The interrupt's VRAM writes reach the chip while the beam moves on; everything else waits for the write before it.
    int pixel = due_pixel + kTimerFirstWritePixels - kTimerWriteSpacingPixels;
    for (const auto& write : writes_) {
        if (write.address == 0x003C0002U) pixel += kTimerWriteSpacingPixels;
        if (timed_head_ + timed_count_ == timed_writes_.size()) break;   // cannot happen: 48 writes per interrupt
        timed_writes_[timed_head_ + timed_count_++] = {pixel, write.address, static_cast<std::uint16_t>(write.value)};
    }
    for (std::size_t i = shaken; picture != nullptr && i < picture->shake_count; ++i)
        picture->shakes[i].pixel = due_pixel + kTimerFirstWritePixels + static_cast<int>(i - shaken) * kTimerWriteSpacingPixels;
}

// A visible line of the picture, from whatever it is drawn from; `out` goes on to the next one.
void GameSession::draw_line(int line, hal::TileSource& tiles, std::uint32_t*& out) {
    const auto& banks = state_.display.palettes;
    const auto& lspc = state_.display.lspc;
    const bool direct = draws_direct();
    if (picture_ != nullptr && direct) picture_->line(line, state_.display, tiles, *description_);
    else if (picture_ != nullptr) picture_->line(line, state_.display, tiles, renderer_);
    if (!draws_) return;
    if (direct) {
        if (line == video::kFirstVisibleLine) direct_->read(*description_, storage_.p1_rom(), storage_.p2_rom());
        direct_->draw_line(tiles, lspc, line, indices_);
    } else {
        renderer_.draw_line(lspc, tiles, line, indices_);
    }
    video::palette_to_rgb(banks.active_bank == 0U ? banks.bank0 : banks.bank1, lspc.shadow, indices_, out);
    out += video::kScreenWidth;
}

void GameSession::draw_period(hal::FrameBuffer& frame) {
    auto& lspc = state_.display.lspc;
    auto* out = frame.pixels.data();
    change_over();
    const bool direct = draws_direct();
    if (picture_ != nullptr) picture_->begin_picture();
    for (int step = 0; step < video::kLinesPerFrame; ++step) {
        const int line = (video::kVblankLine + step) % video::kLinesPerFrame;
        const int line_end = (step + 1) * video::kPixelsPerLine;
        if (line == 0) video::step_auto_animation(lspc);
        if (logo_due_ && line == kLogoPlacedLine) {
            place_system_logo(state_.display);
            logo_due_ = false;
        }
        const bool visible = line >= video::kFirstVisibleLine && line < video::kVblankLine;
        if (visible && !direct && (draws_ || picture_ != nullptr)) renderer_.select_sprites(lspc, line);
        if (test_pixel_ >= 0) {
            const auto from = test_pixel_ + step * video::kPixelsPerLine;
            run_hardware_test(state_.display, hardware_test_time(from, card_test_pixels_),
                              hardware_test_time(from + video::kPixelsPerLine, card_test_pixels_));
        }
        while (timer_due_ >= 0 && timer_due_ < line_end) {
            const int due = timer_due_;
            timer_due_ = (lspc.mode & video::kModeTimerRepeat) != 0U ? due + static_cast<int>(lspc.timer_reload) + 1 : -1;
            if ((lspc.mode & video::kModeTimerEnable) != 0U) run_timer_interrupt(due);
            if (timer_due_ == due + 1) break;   // a reload of 0 would never let the beam advance
        }
        for (; timed_count_ != 0U && timed_writes_[timed_head_].pixel < line_end; ++timed_head_, --timed_count_) {
            const auto& write = timed_writes_[timed_head_];
            write_display(write.address, write.value, 2U);
        }
        if (timed_count_ == 0U) timed_head_ = 0U;
        if (state_.ram.picture != nullptr) state_.ram.picture->run_shakes(line_end);
        if (!visible) continue;
        SystemFixTiles system_tiles(storage_.tiles());
        const bool system_fix = test_pixel_ >= 0 ? !hardware_test_shows_cartridge_fix(hardware_test_time(test_pixel_ + line_end, card_test_pixels_))
            : system_.reminder && system_.period >= kReminderSoundPeriod && system_.period < kReminderEnd;
        hal::TileSource& tiles = system_fix ? static_cast<hal::TileSource&>(system_tiles) : storage_.tiles();
        draw_line(line, tiles, out);
    }
    if (picture_ != nullptr) picture_->end_picture();
    if (timer_due_ >= 0) timer_due_ -= kPixelsPerPeriod;
    for (std::size_t i = 0; i < timed_count_; ++i) timed_writes_[timed_head_ + i].pixel -= kPixelsPerPeriod;
    if (state_.ram.picture != nullptr) state_.ram.picture->run_shakes(0, kPixelsPerPeriod);
}

void GameSession::save(SessionSnapshot& out, bool with_sound) const {
    out.session = *this;
    if (with_sound) sound_.save(out.sound);
    else out.sound.sound.reply_ = sound_.reply();
    if (rules_ != nullptr) out.rules = rules_->state();
    if (second_pair_ != nullptr) out.second_pair = second_pair_->state();
    if (state_.ram.sprites != nullptr) out.sprites.assign(1U, *state_.ram.sprites);
    else out.sprites.clear();
    if (state_.ram.picture != nullptr) out.picture.assign(1U, *state_.ram.picture);
    else out.picture.clear();
}

void GameSession::restore(const SessionSnapshot& from, bool with_sound) {
    auto* const log = state_.ram.sprites;
    static_cast<SessionState&>(*this) = from.session;
    state_.ram.sprites = log;
    state_.ram.picture = nullptr;
    if (!from.picture.empty()) {
        begin_description() = from.picture.front();
    }
    if (with_sound) sound_.restore(from.sound);
    else sound_.set_reply(from.sound.sound.reply_);
    if (rules_ != nullptr) rules_->restore(from.rules);
    if (second_pair_ != nullptr) second_pair_->restore(from.second_pair);
    if (log != nullptr && !from.sprites.empty()) *log = from.sprites.front();
}

bool GameSession::on_title() const {
    const auto& b = state_.ram.bytes;
    return menu_.enabled && !system_.active && b[0x114C] == 0 && b[0x114D] == 8 && b[0x114E] == 0xE9 && b[0x114F] == 0x72;
}

// Host UI only. Read the cartridge's ASCII fix tiles without changing FIX VRAM or the palette banks.
void GameSession::draw_mission_menu(hal::FrameBuffer& frame) const {
    const auto box = [&frame](int x, int y, int w, int h, std::uint32_t color) { draw_box(frame, x, y, w, h, color); };
    const auto label = [&](int x, int y, std::string_view text, std::uint32_t color, int scale = 1) {
        draw_text(frame, storage_.tiles(), x, y, text, color, scale);
    };
    constexpr auto gold = 0xFFCB46U, ink = 0x07122AU, white = 0xFFF9DEU;
    box(32, 134, 256, 84, 0x020711);
    box(34, 136, 252, 80, 0x6185A5);
    box(35, 137, 250, 78, ink);
    label(104, 143, "MISSION SELECT", gold);
    for (int i = 0; i < 6; ++i) {
        const int x = 47 + i * 38;
        const bool current = menu_.stage == i;
        box(x, 158, 36, 32, current ? gold : 0x38567B);
        box(x + 1, 159, 34, 30, current ? 0xE88621 : 0x122544);
        const char digit = static_cast<char>('1' + i);
        label(x + 10, 166, std::string_view(&digit, 1), white, 2);
    }
    label(160 - static_cast<int>(menu_words_.size()) * 4, 199, menu_words_, white);
}

// The cartridge gives the machine back: through SYSTEM_RETURN (0xC00444), or because a credit interrupted the attract
// sequence and the system ROM's SYSTEM_IO did not return.
void GameSession::leave_cartridge(bool returned) {
    auto& b = state_.ram.bytes;
    const bool logo = returned && b[0xFDAF] == 1U;   // a finished attract sequence; a finished game skips the logo
    const bool reminder = returned && !logo && card_ != nullptr;
    system_ = {.active = true, .returned = returned, .logo = logo, .reminder = reminder,
               .user_at = logo ? kLogoPeriods : reminder ? kReminderEnd + 1U : kUserDelay};
    load_.abandon(state_.ram);
    list_wait_.reset();
    overlaps_ = frame_due_ = false;
    b[0xFD80] = 2U;
    write_display(0x003C0006U, 0x4000U, 2U);
    timer_due_ = -1;
    timed_head_ = timed_count_ = 0U;
}

// One display period of the system ROM and of the set-up behind it.
void GameSession::run_system_period(const hal::PadState& input) {
    auto& ram = state_.ram;
    auto& b = ram.bytes;
    if (system_.testing) {
        test_pixel_ = static_cast<int>(system_.period) * kPixelsPerPeriod;
        const bool unformatted = card_test_pixels_ == kUnformattedCardTestPixels;
        if (system_.period == kHardwareTestSoundPeriod + (unformatted ? 2U : 0U)) sound_.command(kSoundStop);
        if (++system_.period < kHardwareTestPeriods + (unformatted ? kUnformattedCardTestPeriods : 0U)) return;
        system_ = {.active = true, .returned = true, .logo = true, .powered_on = true, .user_at = kLogoPeriods};
        return;
    }
    test_pixel_ = -1;
    const auto period = ++system_.period;
    if (period >= system_.user_at + kSetUpPeriods + 1U) {
        // The game's own interrupt runs again, just before its frame root reaches the first wait.
        if (!run_vblank(input)) return;
        if (!list_wait_ && !reach_first_wait()) stop_.stage = recomp::NativeFrameStage::precondition;
        else if (!list_wait_ || finish_list_wait()) system_ = {};
        return;
    }
    if (period == 1U && system_.returned) {
        if (backup_ != nullptr && !system_.powered_on) backup_->write(backup_block());
        b[0xFDAF] = system_.logo ? 0U : 1U;
        if (system_.logo) b[0xFD80] = 1U;
        for (std::size_t player = 0U; player < 4U; ++player) b[0xFDB6 + player] = 0U;
        b[0xFEC5] = 0U;
        if (coins_.credits[0] != 0U) start_title_clock_in_work_ram(ram);
    }
    const bool coin = run_bios_vblank_in_work_ram(ram, coins_, input);
    if (coin) {
        if (period <= system_.user_at + kCoinSoundDelay) system_.coin_sound = true;
        else recomp::coin_sound_entry(ram);
        if (system_.logo) system_.user_at = std::min(system_.user_at, period + kUserDelay);
    }
    if (system_.reminder) {
        if (period == 1U || period + 1U == kReminderEnd) sound_.command(kSoundStop);
        if (period == kReminderSoundPeriod || period == kReminderEnd) sound_.command(kSoundReset);
        if (period == 1U) show_system_screen();
        else if (period > kReminderSoundPeriod && period < kReminderEnd) step_card_reminder(state_.display, period);
    } else if (period == 1U || period + 1U == system_.user_at) show_system_screen();
    else if (system_.logo && period < system_.user_at) {
        step_system_logo(state_.display, period, coin);
        logo_due_ = period == kLogoStartPeriod;
    }
    if (system_.logo && period == kLogoSoundPeriod) {
        if (!system_.powered_on) sound_.command(kSoundStop);    // the hardware test has sent it
        sound_.command(kSoundReset);
        sound_.command(kSoundReset);
    }
    if (system_.logo && period == kLogoJinglePeriod && period < system_.user_at) sound_.command(kSoundJingle);
    if (period + 1U == system_.user_at) {
        b[0xFDAF] = 1U;
        sound_.command(kSoundReset);
    }
    if (period == system_.user_at) {
        b[0xFDAE] = coins_.credits[0] != 0U ? kTitleRequest : kAttractRequest;
        b[0xFD80] = 2U;
        write_display(0x003C0006U, 0U, 2U);
    }
    if (period == system_.user_at + kCoinSoundDelay && system_.coin_sound) {
        recomp::coin_sound_entry(ram);
        system_.coin_sound = false;
    }
    if (period == system_.user_at + kSetUpPeriods && !start_cartridge()) stop_.stage = recomp::NativeFrameStage::precondition;
}

// The game's VBlank interrupt. False when the game does not continue after it.
bool GameSession::run_vblank(const hal::PadState& input) {
    // One reference to capture, so that no std::function needs the heap.
    struct Context {
        BiosCoins& coins;
        const hal::PadState& input;
        BiosSystemIoResult result{};
    } context{coins_, input};
    recomp::NativeVblankIrqInputs irq{};
    irq.lspc_mode = static_cast<std::uint16_t>(state_.display.lspc.animation_counter & 7U);   // bit 3 clear: 60 Hz
    irq.d2 = wait_d2_;
    irq.d5_low = wait_d5_low_;
    irq.system_io = [&context](recomp::CartridgeRam& target) {
        context.result = run_bios_system_io_in_work_ram(target, context.coins, context.input);
        return true;
    };
    irq.sound_status = sound_.reply();
    std::optional<std::uint8_t> sound_command;
    writes_.clear();
    if (!recomp::run_native_vblank_irq_in_work_ram(state_.ram, storage_.p1_rom(), storage_.p2_rom(), state_.display.palettes,
                                                   irq, writes_, &sound_command)) {
        stop_.stage = recomp::NativeFrameStage::irq;
        return false;
    }
    apply(writes_);
    if (second_pair_ != nullptr) second_pair_->press_start(state_.ram, coins_, input);
    if (sound_command) sound_.command(*sound_command);
    if (context.result.title_expired) menu_.stage = 0U;
    if (context.result.leaves_cartridge) leave_cartridge(false);
    return !context.result.leaves_cartridge;
}

void GameSession::run_period(const hal::PadState& input, hal::FrameBuffer& frame, const hal::PadState* at_vblank) {
    if (stopped()) {
        sound_.skip_period();
        return;
    }
    play_period(input, frame, at_vblank);
    sound_.run_period();
}

void GameSession::play_period(const hal::PadState& raw, hal::FrameBuffer& frame, const hal::PadState* at_vblank) {
    if (system_.active) {
        run_system_period(raw);
        draw_period(frame);
        ++periods_;
        return;
    }
    auto input = raw;
    if (on_title()) {
        const auto keys = static_cast<std::uint8_t>(raw.pads[0] |
            ((raw.start_select & hal::kStart1) ? hal::kPadA : 0) |
            ((raw.start_select & hal::kSelect1) ? hal::kPadB : 0));
        const auto pressed = keys & ~menu_.previous;
        menu_.previous = keys;
        input = {};
        if (!menu_.open) {
            // The host menu stands in for 1P Start only. Coins and 2P Start (two credits, both players) reach the game.
            input.start_select = raw.start_select & (hal::kCoin1 | hal::kStart2);
            if (input.start_select & hal::kStart2) menu_.stage = 0;
            if (pressed & hal::kPadA) menu_.open = true;
        } else if (pressed & hal::kPadB) {
            menu_.open = false;
        } else if (pressed & hal::kPadA) {
            menu_.open = false;
            menu_.wait_for_a_release = (raw.pads[0] & hal::kPadA) != 0;
            input.start_select = hal::kStart1;
        } else if (pressed & (hal::kPadLeft | hal::kPadUp)) {
            menu_.stage = static_cast<std::uint8_t>((menu_.stage + 5) % 6);
        } else if (pressed & (hal::kPadRight | hal::kPadDown)) {
            menu_.stage = static_cast<std::uint8_t>((menu_.stage + 1) % 6);
        }
    } else if (menu_.enabled && logic_frames_ == 0) {
        input = {};
    }
    auto& ram = state_.ram;

    if (menu_.open) {
        // The caller may rotate framebuffers. Redraw the paused title without
        // advancing the beam, animation counters, or cartridge time.
        auto* out = frame.pixels.data();
        if (picture_ != nullptr) picture_->begin_picture();
        for (int line = video::kFirstVisibleLine; line < video::kVblankLine && (draws_ || picture_ != nullptr); ++line) {
            if (!draws_direct()) renderer_.select_sprites(state_.display.lspc, line);
            draw_line(line, storage_.tiles(), out);
        }
        if (picture_ != nullptr) picture_->end_picture();
        if (draws_) draw_mission_menu(frame);
        ++periods_;
        return;
    }
    // A menu confirmation is a Start edge, not a second press to skip HOW TO PLAY.
    if (menu_.wait_for_a_release) {
        menu_.wait_for_a_release = (raw.pads[0] & hal::kPadA) != 0;
        input.pads[0] &= ~hal::kPadA;
    }
    // A frame that is still held back is shown now. One that starts late does so first, as the period counters expect.
    if (pacing_ != wanted_pacing_ && !load_.late()) {
        if (load_.render_left()) render_rest();
        load_.release(ram);
        pacing_ = wanted_pacing_;
    }
    const bool original = pacing_ == Pacing::original;
    const auto busy = [this, original] { return original && load_.holding(); };
    // What the original would have finished by now.
    const auto catch_up = [&] {
        if (original && load_.render_due()) render_rest();
        if (original) load_.settle(ram);
        if (list_wait_ && !busy()) (void)finish_list_wait();
    };
    if (frame_due_ && !busy()) {    // the root's wait was over as it began, so this frame started in the last period
        frame_due_ = false;
        run_frame(input, true);
        catch_up();
    }
    if (!stopped() && !system_.active) {
        if (original) load_.before_vblank(ram);
        const auto shown = [&ram] { return (ram.bytes[kFrameReadyFlag] & 0x80U) != 0U; };
        const bool running = run_vblank(at_vblank != nullptr ? *at_vblank : input);
        const bool was_late = original && load_.late();     // the frame was shown a period ago
        if (original) load_.after_vblank(ram);
        if (list_wait_) {
            if (running && !busy()) (void)finish_list_wait();
        } else if (running && !overlaps_ && shown() && !(original && load_.starts_late())) {
            run_frame(input, false);
            if (was_late && !stopped() && !system_.active) {
                // The root had cleared its VBlank counter before the VBlank it was late for.
                ++ram.bytes[kVblankCounter];
                --ram.bytes[kPeriodsBefore];
            }
        }
    }
    draw_period(frame);
    if (original) load_.end_period();
    catch_up();
    ++periods_;
}

// The second part of a frame that ran without its render.
void GameSession::render_rest() {
    writes_.clear();
    finish_frame(recomp::render_native_frame_in_work_ram(state_.ram, storage_.p1_rom(), storage_.p2_rom(), state_.display.palettes, writes_));
}

// The render of the logic frame is done: the frame root waits, for its list or for the one before.
void GameSession::finish_frame(const recomp::NativeFrameResult& result) {
    if (!result.ok) {
        stop_ = {result.failed_stage, result.actor_stop, result.stop_handler, result.stop_actor_a6};
        return;
    }
    apply(writes_);
    wait_d2_ = result.wait_d2.value_or(wait_d2_);
    wait_d5_low_ = result.wait_d5_low;
    list_wait_ = result.list_wait_d0;
    if (!list_wait_) overlaps_ = frame_due_ = overlaps_ && (state_.ram.bytes[kFrameReadyFlag] & 0x80U) != 0U;
    if (pacing_ == Pacing::original) load_.end_frame(state_.ram, result);
}

// The logic frame whose turn it is, computed at once. `in_last_period`: it began before the coming VBlank.
void GameSession::run_frame(const hal::PadState& input, bool in_last_period) {
    const bool original = pacing_ == Pacing::original;
    recomp::NativeFrameInputs inputs{};
    inputs.ports = input_ports(input);
    inputs.actor_host = {state_.bios_d00046, coins_.credits, menu_.stage, observer_, card_};
    if (rules_ != nullptr) {
        inputs.actor_host.hook = rules_;
        rules_->run_frame(state_.ram, storage_.p1_rom(), storage_.p2_rom(), state_.bios_d00046);
    }
    if (second_pair_ != nullptr) {
        second_pair_->begin_frame(state_.ram, storage_.p1_rom(), storage_.p2_rom(), input, rules_, state_.bios_d00046);
        inputs.actor_host.runner = second_pair_;
    }
    if (original) {
        load_.begin_frame(observer_, in_last_period);
        inputs.actor_host.observer = &load_;
    }
    // The VBlank interrupt that shows the last frame comes while the original works on this one: the render waits for it.
    // The render is a step of its own in any case, as its cycles are not the last actor's.
    overlaps_ = in_last_period || OriginalPacing::last_list_waits(state_.ram);
    inputs.stop_before_render = original;
    writes_.clear();
    const auto result = recomp::run_native_frame_in_work_ram(state_.ram, storage_.p1_rom(), storage_.p2_rom(),
                                                             state_.display.palettes, inputs, writes_);
    if (result.ok) {
        ++logic_frames_;
        if (!original) return finish_frame(result);
        apply(writes_);
        load_.end_actors(state_.ram);
        if (!overlaps_) render_rest();
    } else if (result.failed_stage == recomp::NativeFrameStage::actors &&
               result.actor_stop == recomp::NativeActorSegmentStop::system_return) {
        apply(writes_);
        leave_cartridge(true);
    } else {
        // Keep the last complete picture: the writes of a partial frame are dropped.
        stop_ = {result.failed_stage, result.actor_stop, result.stop_handler, result.stop_actor_a6};
    }
}

}  // namespace mslug2::runtime
