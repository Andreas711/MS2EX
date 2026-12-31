#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

// The Z80 sound driver of 241-m1, translated routine by routine. It turns the 68000's sound commands into YM2610
// register writes. All of its state is the original's 2 KiB of work RAM, at the original addresses, so it can be compared
// with MAME byte for byte (tools/check_sound_driver.py).
//
// The driver is platform-free, allocates nothing and knows no time: the caller passes in every timer interrupt.
namespace mslug2::recomp {

inline constexpr std::size_t kSoundRomSize = 0x20000U;  // 241-m1.m1
inline constexpr std::uint16_t kSoundRamBase = 0xF800U;
inline constexpr std::size_t kSoundRamSize = 0x800U;

struct SoundRam {
    std::array<std::uint8_t, kSoundRamSize> bytes{};  // Z80 0xF800..0xFFFF
};

// What the driver reaches outside its memory.
class SoundDriverPorts {
public:
    virtual ~SoundDriverPorts() = default;
    // Ports 4..7: a YM2610 register write. pair is 0 for ports 4 / 5 and 1 for ports 6 / 7.
    virtual void write_chip(std::uint8_t pair, std::uint8_t reg, std::uint8_t value) = 0;
    // Port 0x0C: the byte that the 68000 reads at 0x320000.
    virtual void write_reply(std::uint8_t value) = 0;
    // LD A,R: the Z80's memory refresh counter. The driver uses it as a source of random numbers.
    virtual std::uint8_t read_refresh() = 0;

    // Mods: whether something else is to be heard instead of the song or effect with this request, whose high byte is 0 for
    // songs. The driver then plays the original without a sound, so that everything the game can tell from it stays as it is.
    virtual bool replaces(std::uint16_t /*request*/) { return false; }
    // One of them has begun or has been stopped; for a request that is not replaced, too.
    virtual void sound_began(std::uint16_t /*request*/) {}
    virtual void sound_stopped(std::uint16_t /*request*/) {}
    virtual void all_stopped(bool /*songs*/) {}     // all songs or all effects
};

// Everything of the driver that changes: its work RAM and what mods need.
struct SoundDriverState {
    static constexpr std::size_t kTracks = 14U + 8U;
    SoundRam ram_{};
    bool stopped_ = true;
    std::array<bool, kTracks + 1U> silent_{};       // tracks whose sound a mod replaces
    bool starts_silent_ = false, track_started_ = false;
};

class SoundDriver : private SoundDriverState {
public:
    // rom is the complete 241-m1 (kSoundRomSize bytes) and must outlive the driver, as must ports.
    SoundDriver(std::span<const std::uint8_t> rom, SoundDriverPorts& ports) noexcept : rom_(rom), ports_(ports) {}

    // 0x0000 / 0x1E00..0x1E3E: reset, then the first pass of the main loop. Work RAM is not cleared, as in the original.
    void reset();
    // 0x1EDC..0x1F59, the NMI: a command from the 68000. 1 silences the chip and stops the driver, 3 resets it, everything
    // else waits in a queue of 16 for the next ticks, one command per tick.
    void command(std::uint8_t value);
    // 0x1E80..0x1EB8, the timer A interrupt. sample_end_flags is the YM2610's status port 6.
    void timer_interrupt(std::uint8_t sample_end_flags);
    // 0x1E57..0x1E66 and one pass of the main loop 0x1E3F..0x1E56, if an interrupt has come since the last one.
    bool tick();

    // For snapshots: to be copied as a whole.
    [[nodiscard]] SoundDriverState& state() noexcept { return *this; }
    [[nodiscard]] const SoundDriverState& state() const noexcept { return *this; }

    [[nodiscard]] bool stopped() const noexcept { return stopped_; }
    // How far the song is faded in, up to 0xFF.
    [[nodiscard]] std::uint8_t song_volume() const noexcept;
    // Whose voices they are, for a mixer that treats music and effects apart: bits 0..3 FM, 4..9 ADPCM-A, 10 ADPCM-B, 11..13 the
    // square waves; 1 for a voice that a song has or had last, 0 for an effect.
    [[nodiscard]] std::uint16_t voices_of_songs() const noexcept;
    [[nodiscard]] SoundRam& ram() noexcept { return ram_; }
    [[nodiscard]] const SoundRam& ram() const noexcept { return ram_; }

private:
    struct Modulation { std::uint8_t level, depth; };  // registers A and C after 0x22BC

    // Memory. The four bank windows 0x8000..0xF7FF always show one straight piece of the ROM (0x57B9..0x57D9).
    [[nodiscard]] std::uint8_t r8(unsigned address) const noexcept;
    void w8(unsigned address, unsigned value) noexcept;
    [[nodiscard]] std::uint16_t r16(unsigned address) const noexcept;
    void w16(unsigned address, unsigned value) noexcept;
    void select_bank(std::uint8_t bank) noexcept;
    std::uint16_t open_pointer(unsigned address) noexcept;
    void chip(std::uint8_t port, std::uint8_t reg, unsigned value);

    // Tables and arithmetic.
    [[nodiscard]] std::uint8_t scale(std::uint8_t a, std::uint8_t b) const noexcept;
    [[nodiscard]] std::uint16_t note_pitch(std::uint8_t note) const noexcept;
    [[nodiscard]] std::uint8_t tempo_scale(std::uint8_t a, std::uint8_t factor) const noexcept;
    [[nodiscard]] std::uint16_t interpolate(std::uint16_t value, std::uint8_t fraction) const noexcept;
    std::uint8_t random();

    // Building blocks of a voice.
    void clear_voice(unsigned voice) noexcept;
    void release_voice(unsigned voice) noexcept;
    void envelope_load(unsigned envelope, unsigned data) noexcept;
    void envelope_start(unsigned envelope) noexcept;
    void envelope_release(unsigned envelope) noexcept;
    std::uint8_t envelope_tick(unsigned envelope) noexcept;
    void lfo_load(unsigned lfo, unsigned data) noexcept;
    void lfo_start(unsigned lfo);
    Modulation lfo_tick(unsigned lfo, std::uint8_t depth);
    void slide_set_interval(unsigned slide, std::uint8_t semitones) noexcept;
    void slide_set_time(unsigned slide, std::uint8_t time) noexcept;
    void slide_load(unsigned slide, unsigned data) noexcept;
    void slide_start(unsigned slide, std::uint8_t depth) noexcept;
    std::uint16_t slide_tick(unsigned slide) noexcept;
    std::uint16_t voice_pitch(unsigned voice, unsigned track, std::uint16_t offset, unsigned lfo, unsigned slide);
    std::uint8_t output_volume(unsigned track, std::uint8_t volume) const noexcept;
    [[nodiscard]] bool voice_timer(unsigned voice, unsigned track) noexcept;

    // The voices: three square waves, four FM voices, six ADPCM-A samples and one ADPCM-B sample.
    void square_init();
    void square_tick();
    void square_voice(unsigned index);
    void square_instrument(unsigned voice, unsigned data) noexcept;
    void square_start(unsigned voice, unsigned track);
    void fm_init();
    void fm_tick();
    void fm_voice(unsigned index);
    void fm_operator(std::uint8_t port, std::uint8_t reg, unsigned block, unsigned flags);
    void fm_instrument(unsigned voice, unsigned data) noexcept;
    void fm_start(unsigned voice, unsigned track);
    void fm_set_note(unsigned voice, unsigned track) noexcept;
    void fm_adjust(unsigned voice, std::uint8_t operators, bool level, int step) noexcept;
    void sample_init();
    void sample_tick();
    void sample_voice(unsigned index);
    void sample_instrument(unsigned voice, unsigned data, std::uint8_t bank) noexcept;
    void sample_set_note(unsigned voice, unsigned track) noexcept;
    void stream_init();
    void stream_tick();
    bool stream_segment();
    void stream_play(std::uint16_t first, std::uint16_t length, std::uint8_t state);
    void stream_stop();
    void stream_instrument(unsigned data, std::uint8_t bank) noexcept;
    void stream_set_note() noexcept;
    void stream_start(unsigned track);

    // Tracks: 14 of the song and eight of sound effects.
    void track_init(unsigned track, unsigned header) noexcept;
    void track_end(unsigned track) noexcept;
    void track_glide(unsigned track) noexcept;
    void track_step(unsigned track);
    void track_wait(unsigned track) noexcept;
    bool track_event(unsigned track);
    bool track_opcode(unsigned track, unsigned at, std::uint8_t opcode);
    bool track_note(unsigned track, unsigned cursor, std::uint8_t first);
    void track_phrase_defaults(unsigned track) noexcept;
    [[nodiscard]] bool track_owns_voice(unsigned track, unsigned& voice) const noexcept;
    bool track_adjust(unsigned track, std::uint8_t operators, bool level, int step) noexcept;
    bool start_note(unsigned track);
    bool find_voice(unsigned track, unsigned& voice) noexcept;

    // Songs, sound effects and commands.
    void song_clear() noexcept;
    void song_start(unsigned header);
    void song_tick();
    void tempo_glide(unsigned value) noexcept;
    void tempo_retarget() noexcept;
    void set_fade_speed(std::uint8_t speed) noexcept;
    void effects_clear() noexcept;
    void effect_start(unsigned header);
    void effect_stop(std::uint16_t request) noexcept;
    std::uint8_t effect_track(std::uint8_t priority, std::uint8_t group, unsigned& track) noexcept;
    void effects_tick();
    void next_command();

    void main_loop_pass();

    [[nodiscard]] static std::size_t track_index(unsigned track) noexcept;     // kTracks for anything else

    std::span<const std::uint8_t> rom_;
    SoundDriverPorts& ports_;
};

}  // namespace mslug2::recomp
