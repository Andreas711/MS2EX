#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

// The YM2610 (OPNB) of the Neo Geo, as far as Metal Slug 2 uses it: four FM channels, three square waves with noise, six
// ADPCM-A voices, the ADPCM-B stream and timer A. It turns register writes into sound at the chip's own rate, one stereo
// sample per 144 clocks of 8 MHz. Integer arithmetic only, no heap, no OS.
//
// Left out because the game's sound driver never writes them: timer B, the CSM and three-frequency modes of FM channel 2,
// and the hardware envelope of the square waves.
namespace mslug2::audio {

inline constexpr unsigned kChipClock = 8'000'000U;
inline constexpr unsigned kClocksPerSample = 144U;
inline constexpr double kSampleRateHz = static_cast<double>(kChipClock) / kClocksPerSample;  // 55,555.56

struct Sample {
    std::int16_t left = 0, right = 0;
};

// The parts of a sample before the mix.
struct SampleParts {
    std::int32_t left = 0, right = 0;  // FM, ADPCM-A and ADPCM-B, which the chip's DAC gives out in stereo
    std::int32_t square = 0;           // the three square waves together, 0..3 * 9 * 16,382: a separate, analogue output
};

// What each voice adds to a sample, for a mixer of its own (runtime/sound_mixer.h). Writing it down changes nothing.
struct VoiceParts {
    static constexpr std::size_t kSamples = 4U, kStream = 10U, kVoices = 11U;      // the four of FM come first, then six of ADPCM-A
    std::array<std::int32_t, kVoices> values{};
    std::array<std::uint8_t, kVoices> outputs{};    // bit 7 left, bit 6 right
    std::array<std::int32_t, 3> squares{};          // SampleParts::square in its three parts
    std::uint8_t third = 0;                         // 0: ADPCM-A has new values, which now last for three samples
    // The stream before it is put on a line between two samples: the later of the two, how far it is on its way there, and its level.
    std::int32_t stream_value = 0;
    std::uint16_t stream_position = 0;
    std::uint8_t stream_level = 0;
    bool stream_moved = false, stream_plays = false;    // stream_value is a new one; without the second there is nothing to be heard
};

class Ym2610 {
public:
    // samples: the V ROMs (241-v1, then 241-v2), which both ADPCM units read.
    explicit Ym2610(std::span<const std::uint8_t> samples) noexcept;

    void reset() noexcept;
    // pair 0 is the register set of Z80 ports 4 / 5, pair 1 that of ports 6 / 7.
    void write(std::uint8_t pair, std::uint8_t reg, std::uint8_t value) noexcept;
    // Status port 6: which samples have ended, ADPCM-A voices in bits 0..5 and ADPCM-B in bit 7.
    [[nodiscard]] std::uint8_t sample_end_flags() const noexcept { return end_flags_; }
    // The interrupt line, raised by timer A and lowered by register 0x27.
    [[nodiscard]] bool interrupt() const noexcept { return timer_flag_ && timer_interrupt_; }

    // Advance by one sample.
    SampleParts render_parts(VoiceParts* voices = nullptr) noexcept;
    Sample render(VoiceParts* voices = nullptr) noexcept { return mix(render_parts(voices)); }
    // The two outputs together, at the levels of the Neo Geo as MAME mixes them.
    [[nodiscard]] static Sample mix(const SampleParts& parts) noexcept;

private:
    enum class Stage : std::uint8_t { attack, decay, sustain, release };
    struct Operator {
        std::uint8_t detune = 0, multiple = 0, attack = 0, key_scale = 0, decay = 0, sustain = 0, release = 0, shape = 0;
        std::uint16_t total_level = 0, sustain_level = 0;
        // Derived from the registers and the channel's frequency.
        std::uint32_t step = 0;
        std::array<std::uint8_t, 4> rates{};
        // State.
        std::uint32_t phase = 0;       // 10.10
        std::uint16_t level = 0x3FFU;  // attenuation, 0x400 = 96 dB
        Stage stage = Stage::release;
        bool key = false, key_wanted = false, inverted = false;
    };
    struct Channel {
        std::array<Operator, 4> operators;  // in the order of the signal path: registers 0x30, 0x38, 0x34, 0x3C
        std::uint16_t frequency = 0;        // block and number
        std::uint8_t frequency_latch = 0, algorithm = 0, feedback = 0, output = 0;
        std::array<std::int16_t, 2> history{};  // the last two samples of the first operator
        bool changed = true;
    };
    struct Square {
        std::uint16_t period = 0, count = 0;
        std::uint8_t level = 0;
        bool high = true;
    };
    struct SampleVoice {  // ADPCM-A
        std::uint32_t address = 0;
        std::uint16_t first = 0, last = 0;
        std::uint8_t byte = 0, level = 0, step = 0;
        bool playing = false, second_half = false;
        std::int16_t value = 0;
        std::int32_t output = 0;
    };
    struct Stream {  // ADPCM-B
        std::uint32_t address = 0;
        std::uint16_t first = 0, last = 0, rate = 0, position = 0;
        std::uint8_t control = 0, output = 0, level = 0, byte = 0;
        bool playing = false, second_half = false;
        std::int32_t value = 0, previous = 0, step = 0;
    };

    void write_fm(unsigned channel, std::uint8_t reg, std::uint8_t value) noexcept;
    void write_square(std::uint8_t reg, std::uint8_t value) noexcept;
    void write_stream(std::uint8_t reg, std::uint8_t value) noexcept;
    void write_samples(std::uint8_t reg, std::uint8_t value) noexcept;

    void refresh(Channel& channel) noexcept;
    void clock_operator(Operator& op, bool envelope) noexcept;
    void clock_envelope(Operator& op) noexcept;
    void clock_shape(Operator& op) noexcept;
    static void start_attack(Operator& op, bool again) noexcept;
    static std::int32_t operator_output(const Operator& op, std::int32_t modulation) noexcept;
    static std::int32_t channel_output(Channel& channel) noexcept;
    void set_sample_output(SampleVoice& voice) const noexcept;
    void clock_sample(unsigned index) noexcept;
    void clock_stream() noexcept;
    std::int32_t clock_squares(VoiceParts* voices) noexcept;
    [[nodiscard]] std::uint8_t rom(std::uint32_t address) const noexcept;

    std::span<const std::uint8_t> samples_;
    std::array<Channel, 4> channels_{};
    std::array<Square, 3> squares_{};
    std::array<SampleVoice, 6> voices_{};
    Stream stream_{};
    std::uint32_t envelope_clock_ = 0, noise_ = 0;
    std::uint16_t timer_period_ = 0, timer_left_ = 0;
    std::uint8_t envelope_divider_ = 0, mixer_ = 0, noise_period_ = 0, noise_count_ = 0, square_phase_ = 0;
    std::uint8_t samples_level_ = 0, end_flags_ = 0, end_mask_ = 0;
    std::int32_t square_level_ = 0;
    std::array<std::int32_t, 3> square_levels_{};       // its three parts
    bool timer_running_ = false, timer_interrupt_ = false, timer_flag_ = false;
};

}  // namespace mslug2::audio
