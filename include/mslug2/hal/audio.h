#pragma once

// HAL: sound output. The game produces its sound in step with the picture: every display period yields the samples of its
// own 16.9 ms, at the rate of the original's sound chip.

#include "mslug2/audio/ym2610.h"

#include <span>

namespace mslug2::hal {

using AudioSample = audio::Sample;                              // signed 16 bits, left and right
inline constexpr double kAudioRateHz = audio::kSampleRateHz;    // 8 MHz / 144 = 55,555.56

class AudioOutput {
public:
    virtual ~AudioOutput() = default;
    // The sound of one display period, 938 or 939 samples. The backend converts the rate and evens out the difference
    // between the clock of its sound device and the one that paces the picture.
    virtual void play(std::span<const AudioSample> samples) = 0;
    // How fast the periods come, 1.0 being the usual speed. An online game goes at the pace of the slower machine; the sound is
    // then to be played as much slower, and does not break off.
    virtual void set_speed(double speed) { (void)speed; }
};

}  // namespace mslug2::hal
