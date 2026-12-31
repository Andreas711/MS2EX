#pragma once

// The new sound: the original's voices, put together in another way than its chip does it. The chip and its driver run as ever and
// write down what each voice does (VoiceLog); this makes a sound of its own from that. The game never hears of it.
//
//  * Music and effects have volumes of their own. The driver knows which voice belongs to a song.
//  * A little room around the effects, if wanted.
//  * Softer samples, if wanted. ADPCM-A gives 18,519 values a second and the chip holds each for three samples, which adds tones above
//    9 kHz that nobody recorded. They are also what makes shots and voices crisp: a filter that joins the values takes them away.
//    Those of ADPCM-B are joined by a curve instead of a straight line.
//  * When much is loud at once, only the peaks are rounded where the chip cuts them off. The level of the rest never changes.
// At full volumes, without room and soft samples, everything but those peaks is the chip's sound.
//
// Floating point, no heap after construction, no OS.

#include "mslug2/runtime/sound_system.h"

#include <array>
#include <cstddef>
#include <span>

namespace mslug2::runtime {

class SoundMixer {
public:
    struct Options {
        float music = 1.0F, effects = 1.0F;     // volumes
        float room = 0.0F;                      // 0 to 1
        bool soft = false;                      // the filter and the curve for the samples
    };
    SoundMixer();
    void set(const Options& options) { options_ = options; }
    // For GameSession::log_voices.
    [[nodiscard]] VoiceLog& log() { return log_; }
    // The sound of the period in the log. Once for every period that is played.
    [[nodiscard]] std::span<const hal::AudioSample> mix();

private:
    static constexpr std::size_t kTaps = 48U, kThirds = 3U, kHeld = kTaps / kThirds;
    static constexpr std::size_t kSampleVoices = 6U, kSquares = 3U, kAllVoices = audio::VoiceParts::kVoices + kSquares;
    // Four echoes, whose high tones fade sooner, and two all-pass filters that blur them. One for each ear, a little different.
    class Room {
    public:
        explicit Room(std::size_t ear);
        float next(float dry);
    private:
        struct Delay {
            std::array<float, 2560> values{};
            std::size_t length = 1U, at = 0U;
            float dull = 0.0F;
        };
        std::array<Delay, 4> echoes_{};
        std::array<Delay, 2> blurs_{};
    };

    Options options_{};
    VoiceLog log_{};
    std::array<float, kTaps> filter_{};
    std::array<std::array<float, 2U * kHeld>, kSampleVoices> held_{};      // the last values, twice, so that they always lie in one piece
    std::size_t newest_ = 0U;
    std::array<float, 4> curve_{};
    std::array<float, kAllVoices> songs_{};         // how much of a voice is a song's: 0 to 1, without jumps
    float music_ = 1.0F, effects_ = 1.0F, room_ = 0.0F;
    std::array<Room, 2> rooms_{Room{0U}, Room{1U}};
    std::array<hal::AudioSample, 939> samples_{};
};

}  // namespace mslug2::runtime
