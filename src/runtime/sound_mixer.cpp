#include "mslug2/runtime/sound_mixer.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace mslug2::runtime {

namespace {

constexpr float kDac = 64225.0F / 65536.0F, kSquareLevel = 4078.0F / 65536.0F;     // as in audio::Ym2610::mix
constexpr double kHighest = 8600.0;                 // Hz: just below half the rate of ADPCM-A
constexpr float kKnee = 28000.0F, kLoudest = 32767.0F;
constexpr float kGlide = 1.0F / 128.0F;             // of a volume, per sample: 2 ms
constexpr float kRoomLevel = 0.6F, kMusicInRoom = 0.25F;

// A peak above the knee bends towards the loudest value. Without a memory: what follows it keeps its level.
std::int16_t rounded(float value) {
    const float size = std::abs(value);
    if (size > kKnee) value = std::copysign(kKnee + (kLoudest - kKnee) * std::tanh((size - kKnee) / (kLoudest - kKnee)), value);
    return static_cast<std::int16_t>(std::lrint(value));
}

}  // namespace

SoundMixer::Room::Room(std::size_t ear) {
    constexpr std::array<std::size_t, 4> kEchoes{1557U, 1789U, 2003U, 2341U};       // samples: 28 to 42 ms
    constexpr std::array<std::size_t, 2> kBlurs{613U, 281U};
    for (std::size_t i = 0U; i < echoes_.size(); ++i) echoes_[i].length = kEchoes[i] + ear * 37U;
    for (std::size_t i = 0U; i < blurs_.size(); ++i) blurs_[i].length = kBlurs[i] + ear * 29U;
}

float SoundMixer::Room::next(float dry) {
    // An echo that nobody can hear ends. Numbers next to nothing take a processor very long.
    const auto heard = [](float value) { return std::abs(value) < 1e-3F ? 0.0F : value; };
    float sum = 0.0F;
    for (auto& echo : echoes_) {
        auto& value = echo.values[echo.at];
        echo.dull = heard(value * 0.6F + echo.dull * 0.4F);
        sum += value * 0.25F;
        value = heard(dry + echo.dull * 0.74F);
        echo.at = echo.at + 1U < echo.length ? echo.at + 1U : 0U;
    }
    for (auto& blur : blurs_) {
        auto& value = blur.values[blur.at];
        const float before = value;
        value = heard(sum + before * 0.5F);
        sum = before - value * 0.5F;
        blur.at = blur.at + 1U < blur.length ? blur.at + 1U : 0U;
    }
    return sum;
}

SoundMixer::SoundMixer() {
    double sum = 0.0;
    for (std::size_t i = 0U; i < kTaps; ++i) {
        const double x = static_cast<double>(i) - (kTaps - 1U) / 2.0, turn = 2.0 * std::numbers::pi * x / kTaps;
        const double window = 0.42 + 0.5 * std::cos(turn) + 0.08 * std::cos(2.0 * turn);
        const double value = std::sin(2.0 * std::numbers::pi * x * kHighest / hal::kAudioRateHz) / x * window;
        filter_[i] = static_cast<float>(value);
        sum += value;
    }
    for (auto& tap : filter_) tap = static_cast<float>(tap * static_cast<double>(kThirds) / sum);
}

std::span<const hal::AudioSample> SoundMixer::mix() {
    using audio::VoiceParts;
    for (std::size_t i = 0U; i < log_.count; ++i) {
        const auto& from = log_.samples[i];
        const auto& chip = from.chip;
        if (chip.third == 0U) {
            newest_ = (newest_ + kHeld - 1U) % kHeld;
            for (std::size_t voice = 0U; voice < kSampleVoices; ++voice)
                held_[voice][newest_] = held_[voice][newest_ + kHeld] = static_cast<float>(chip.values[VoiceParts::kSamples + voice]);
        }
        if (chip.stream_moved || !chip.stream_plays) curve_ = {curve_[1], curve_[2], curve_[3], chip.stream_plays ? static_cast<float>(chip.stream_value) : 0.0F};
        music_ += (options_.music - music_) * kGlide;
        effects_ += (options_.effects - effects_) * kGlide;
        room_ += (options_.room - room_) * kGlide;

        std::array<float, 2> music{static_cast<float>(from.song[0]), static_cast<float>(from.song[1])};
        std::array<float, 2> effects{static_cast<float>(from.effects[0]), static_cast<float>(from.effects[1])};
        const auto add = [&](std::size_t voice, float value, unsigned output) {
            auto& song = songs_[voice];
            song += ((from.songs >> voice & 1U) != 0U ? 1.0F - song : -song) * kGlide;
            for (std::size_t side = 0U; side < 2U; ++side) {
                if ((output & (0x80U >> side)) == 0U) continue;
                music[side] += value * song;
                effects[side] += value * (1.0F - song);
            }
        };
        for (std::size_t voice = 0U; voice < VoiceParts::kVoices; ++voice) {
            auto value = static_cast<float>(chip.values[voice]);
            if (options_.soft && voice == VoiceParts::kStream) {
                const float t = static_cast<float>(chip.stream_position) / 65536.0F;
                const auto [a, b, c, d] = curve_;
                value = (b + 0.5F * t * (c - a + t * (2.0F * a - 5.0F * b + 4.0F * c - d + t * (3.0F * (b - c) + d - a)))) * static_cast<float>(chip.stream_level) / 512.0F;
            } else if (options_.soft && voice >= VoiceParts::kSamples) {
                const auto* const held = held_[voice - VoiceParts::kSamples].data() + newest_;
                value = 0.0F;
                for (std::size_t k = 0U; k < kHeld; ++k) value += filter_[k * kThirds + chip.third] * held[k];
            }
            add(voice, value * kDac, chip.outputs[voice]);
        }
        for (std::size_t square = 0U; square < kSquares; ++square)
            add(VoiceParts::kVoices + square, static_cast<float>(chip.squares[square]) * kSquareLevel, 0xC0U);

        std::array<float, 2> out;
        for (std::size_t side = 0U; side < 2U; ++side) {
            const float dry = music[side] * music_ + effects[side] * effects_;
            // Always, so that the echo of what was before has faded when it is wanted.
            const float echo = rooms_[side].next(effects[side] * effects_ + music[side] * music_ * kMusicInRoom);
            out[side] = dry + echo * room_ * kRoomLevel;
        }
        samples_[i] = {rounded(out[0]), rounded(out[1])};
    }
    return {samples_.data(), log_.count};
}

}  // namespace mslug2::runtime
