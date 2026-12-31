#pragma once

// The sound half of the machine: the translated Z80 driver (recomp/sound_driver.h) and the YM2610 (audio/ym2610.h),
// joined by timer A, whose interrupt every 333 samples is the driver's clock. The 68000 side sends commands and reads one
// reply byte. No heap and no OS.

#include "mslug2/audio/ym2610.h"
#include "mslug2/hal/audio.h"
#include "mslug2/hal/storage.h"
#include "mslug2/recomp/sound_driver.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace mslug2::runtime {

// Everything of the sound system that changes, but for the driver's part.
struct SoundState {
    // The Z80 takes time to reach each register write. The driver's code runs at once here, and its writes wait in this
    // queue until the moment at which the original performs them.
    struct Write {
        std::uint32_t due = 0;  // half samples since power-on
        std::uint8_t pair = 0, reg = 0, value = 0;
    };
    // A mod's sound in the place of one of the game's. The first one is the song.
    struct Playing {
        const hal::ReplacementSound* sound = nullptr;
        std::uint64_t position = 0;         // sample pairs, 32.32
    };
    static constexpr std::size_t kPlayingEffects = 8U;

    std::optional<audio::Ym2610> chip_;
    std::array<Write, 512> writes_{};
    std::size_t write_head_ = 0, write_count_ = 0;
    std::uint32_t now_ = 0, pass_ = 0, due_ = 0;    // half samples
    std::uint32_t refreshes_ = 0;
    std::uint8_t reply_ = 0;
    bool in_interrupt_ = false;

    std::array<Playing, 1U + kPlayingEffects> playing_{};
    std::size_t next_effect_ = 0;
    bool replacing_ = false;            // something in playing_ may still be heard

    std::array<hal::AudioSample, 939> samples_{};
    std::size_t sample_count_ = 0;
    unsigned thirds_ = 0;                           // of a sample, carried into the next period
    std::array<std::uint8_t, 8> heard_{};
    std::size_t heard_count_ = 0;
    bool period_done_ = false;
};

// What a period's sound consists of, voice by voice, for a mixer of its own (sound_mixer.h).
struct VoiceLog {
    struct Sample {
        audio::VoiceParts chip{};
        std::uint16_t songs = 0;                    // recomp::SoundDriver::voices_of_songs
        std::array<std::int32_t, 2> song{}, effects{};      // of mods, left and right
    };
    std::array<Sample, 939> samples{};
    std::size_t count = 0;
};

class SoundSystem final : private recomp::SoundDriverPorts, private SoundState {
public:
    explicit SoundSystem(hal::Storage& storage) noexcept : storage_(storage) {}
    SoundSystem(const SoundSystem&) = delete;
    SoundSystem& operator=(const SoundSystem&) = delete;

    // Both chips as after power-on, with the driver running. False without the sound ROMs: then there is no sound.
    bool power_on();

    // The state at a period's end, and back to it. Only between systems with the same ROMs.
    struct Snapshot {
        SoundState sound{};
        std::optional<recomp::SoundDriverState> driver{};
    };
    void save(Snapshot& out) const;
    void restore(const Snapshot& from);
    // For a session without sound that looks ahead of another one.
    void set_reply(std::uint8_t value) noexcept { reply_ = value; }

    // A byte written to the 68000's sound port (0x320000), at the current moment.
    void command(std::uint8_t value);
    // The byte that the 68000 reads there.
    [[nodiscard]] std::uint8_t reply() const noexcept { return reply_; }

    // Produces the sound of one display period: 938 2/3 samples on average.
    void run_period();
    // Ends the period without any sound.
    void skip_period() noexcept;
    // What the last period sounded like, and the commands that arrived in it or just before it.
    [[nodiscard]] std::span<const hal::AudioSample> samples() const noexcept { return {samples_.data(), sample_count_}; }
    [[nodiscard]] std::span<const std::uint8_t> commands() const noexcept { return {heard_.data(), heard_count_}; }

    // From now on the voices of every period are written there as well; nullptr ends it. The sound stays the same.
    void log_voices(VoiceLog* log) noexcept { log_ = log; }

    [[nodiscard]] const recomp::SoundDriver* driver() const noexcept { return driver_ ? &*driver_ : nullptr; }

private:
    void write_chip(std::uint8_t pair, std::uint8_t reg, std::uint8_t value) override;
    void write_reply(std::uint8_t value) override { reply_ = value; }
    bool replaces(std::uint16_t request) override;
    void sound_began(std::uint16_t request) override;
    void sound_stopped(std::uint16_t request) override;
    void all_stopped(bool songs) override;
    std::uint8_t read_refresh() override;
    [[nodiscard]] hal::AudioSample with_replacements(hal::AudioSample chip, VoiceLog::Sample* log) noexcept;

    void begin_pass() noexcept { pass_ = due_ = now_; }
    void apply_due_writes() noexcept;

    hal::Storage& storage_;
    VoiceLog* log_ = nullptr;
    std::optional<recomp::SoundDriver> driver_;
};

}  // namespace mslug2::runtime
