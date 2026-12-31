#include "mslug2/runtime/sound_system.h"

#include "mslug2/video/lspc.h"

#include <algorithm>

namespace mslug2::runtime {

namespace {

// A display period is 264 lines of 384 pixels at 6 MHz, a sample 144 clocks of 8 MHz.
constexpr unsigned kThirdsPerPeriod =
    static_cast<unsigned>(video::kPixelsPerLine) * static_cast<unsigned>(video::kLinesPerFrame) * 8U * 3U / (6U * 144U);
static_assert(kThirdsPerPeriod == 2816U);

// The driver's port routine spends 358 clocks of 8 MHz on a write: 2 1/2 samples.
constexpr std::uint32_t kWriteHalfSamples = 5U;

// How many samples after its interrupt the driver gets to a voice: its writes come in the order square waves, FM, ADPCM-A,
// ADPCM-B, and it calculates for some time before each. Typical earliest values of 742,986 writes recorded in MAME; the
// exact ones depend on what every other voice is doing.
constexpr unsigned voice_begins(std::uint8_t pair, std::uint8_t reg) {
    if (reg >= 0x30U) {
        constexpr std::array<std::uint8_t, 4> fm{44, 65, 108, 128};
        return fm[(pair & 1U) * 2U + ((reg & 3U) == 2U ? 1U : 0U)];
    }
    if (pair != 0U) return 135U;                    // ADPCM-A
    if (reg < 0x10U) return 28U;                    // square waves
    if (reg < 0x1CU) return 205U;                   // ADPCM-B
    return 0U;                                      // sample end flags, timers, key on: with the writes around them
}

}  // namespace

void SoundSystem::save(Snapshot& out) const {
    out.sound = *this;
    if (driver_) out.driver = driver_->state();
    else out.driver.reset();
}

void SoundSystem::restore(const Snapshot& from) {
    static_cast<SoundState&>(*this) = from.sound;
    if (!from.driver) return driver_.reset();
    if (!driver_) driver_.emplace(storage_.sound_rom(), static_cast<recomp::SoundDriverPorts&>(*this));
    driver_->state() = *from.driver;
}

bool SoundSystem::power_on() {
    static_cast<SoundState&>(*this) = {};
    driver_.reset();
    const auto program = storage_.sound_rom(), samples = storage_.sample_rom();
    if (program.size() != recomp::kSoundRomSize || samples.empty()) return false;
    chip_.emplace(samples);
    chip_->reset();
    driver_.emplace(program, static_cast<recomp::SoundDriverPorts&>(*this));
    driver_->reset();
    return true;
}

void SoundSystem::command(std::uint8_t value) {
    if (period_done_) {
        period_done_ = false;
        heard_count_ = 0U;
    }
    if (heard_count_ < heard_.size()) heard_[heard_count_++] = value;
    if (!driver_) return;
    if (value == 1U || value == 3U) {
        // These two end the pass in progress: what it had not written yet is never written.
        write_count_ = 0U;
        begin_pass();
    }
    driver_->command(value);
}

void SoundSystem::write_chip(std::uint8_t pair, std::uint8_t reg, std::uint8_t value) {
    if (in_interrupt_) {
        chip_->write(pair, reg, value);
        return;
    }
    if (write_count_ == writes_.size()) {           // the driver's reset, the longest run of writes, is far shorter
        const auto& oldest = writes_[write_head_];
        chip_->write(oldest.pair, oldest.reg, oldest.value);
        write_head_ = (write_head_ + 1U) % writes_.size();
        --write_count_;
    }
    due_ += kWriteHalfSamples;
    const std::uint32_t begins = pass_ + voice_begins(pair, reg) * 2U;
    if (static_cast<std::int32_t>(begins - due_) > 0) due_ = begins;
    writes_[(write_head_ + write_count_++) % writes_.size()] = {due_, pair, reg, value};
}

// The Z80's refresh counter goes up by one per instruction, on average ten times during a sample. Only its use as a
// source of random numbers matters.
std::uint8_t SoundSystem::read_refresh() { return static_cast<std::uint8_t>((now_ * 5U + 7U * ++refreshes_) & 0x7FU); }

void SoundSystem::apply_due_writes() noexcept {
    while (write_count_ != 0U) {
        const auto& write = writes_[write_head_];
        if (static_cast<std::int32_t>(write.due - now_) > 0) return;
        chip_->write(write.pair, write.reg, write.value);
        write_head_ = (write_head_ + 1U) % writes_.size();
        --write_count_;
    }
}

void SoundSystem::run_period() {
    if (period_done_) heard_count_ = 0U;
    period_done_ = true;
    thirds_ += kThirdsPerPeriod;
    sample_count_ = thirds_ / 3U;
    thirds_ %= 3U;
    if (log_ != nullptr) log_->count = driver_ ? sample_count_ : 0U;
    if (!driver_) {
        sample_count_ = 0U;
        return;
    }
    for (std::size_t i = 0; i < sample_count_; ++i) {
        if (chip_->interrupt() && !driver_->stopped()) {
            in_interrupt_ = true;
            driver_->timer_interrupt(chip_->sample_end_flags());
            in_interrupt_ = false;
        }
        if (write_count_ == 0U && !driver_->stopped()) {
            begin_pass();
            driver_->tick();                        // does nothing without an interrupt since the last pass
        }
        apply_due_writes();
        auto* const log = log_ != nullptr ? &log_->samples[i] : nullptr;
        const auto sample = chip_->render(log != nullptr ? &log->chip : nullptr);
        if (log != nullptr) {
            log->songs = driver_->voices_of_songs();
            log->song = log->effects = {};
        }
        samples_[i] = replacing_ ? with_replacements(sample, log) : sample;
        now_ += 2U;
    }
    replacing_ = replacing_ && std::any_of(playing_.begin(), playing_.end(), [](const Playing& other) { return other.sound != nullptr; });
}

bool SoundSystem::replaces(std::uint16_t request) { return storage_.replacement_sound(request) != nullptr; }

void SoundSystem::sound_began(std::uint16_t request) {
    const auto* const sound = storage_.replacement_sound(request);
    replacing_ = replacing_ || sound != nullptr;
    if (request < 0x1000U) {
        playing_[0] = {sound, 0U};
        return;
    }
    if (sound == nullptr) return;
    // The same effect again begins anew. Otherwise a free place, or that of the effect that began longest ago.
    const auto effects = std::span(playing_).subspan(1U);
    auto place = std::find_if(effects.begin(), effects.end(), [sound](const Playing& other) { return other.sound == sound; });
    if (place == effects.end()) place = std::find_if(effects.begin(), effects.end(), [](const Playing& other) { return !other.sound; });
    if (place == effects.end()) {
        place = effects.begin() + static_cast<std::ptrdiff_t>(next_effect_);
        next_effect_ = (next_effect_ + 1U) % effects.size();
    }
    *place = {sound, 0U};
}

void SoundSystem::sound_stopped(std::uint16_t request) {
    for (auto& playing : std::span(playing_).subspan(1U))
        if (playing.sound != nullptr && playing.sound->request == request) playing.sound = nullptr;
}

void SoundSystem::all_stopped(bool songs) {
    if (songs) playing_[0].sound = nullptr;
    else for (auto& playing : std::span(playing_).subspan(1U)) playing.sound = nullptr;
}

hal::AudioSample SoundSystem::with_replacements(hal::AudioSample chip, VoiceLog::Sample* log) noexcept {
    int left = chip.left, right = chip.right;
    for (auto& playing : playing_) {
        if (playing.sound == nullptr) continue;
        const auto& sound = *playing.sound;
        const auto count = sound.samples.size() / 2U;
        auto at = static_cast<std::size_t>(playing.position >> 32U);
        if (at >= count) {
            if (!sound.loops || sound.loop_from >= count) {
                playing.sound = nullptr;
                continue;
            }
            const auto length = count - sound.loop_from;
            at = sound.loop_from + (at - sound.loop_from) % length;
            playing.position = static_cast<std::uint64_t>(at) << 32U | (playing.position & 0xFFFFFFFFU);
        }
        const auto next = at + 1U < count ? at + 1U : sound.loops && sound.loop_from < count ? sound.loop_from : at;
        const auto part = static_cast<int>(playing.position >> 17U & 0x7FFFU);      // 15 bits between two samples
        // A song follows the driver's fades.
        const int song = &playing == playing_.data() ? driver_->song_volume() : 0xFF;
        const int volume = sound.volume * song / 0xFF;
        const auto mixed = [&](std::size_t side) {
            const int here = sound.samples[at * 2U + side], then = sound.samples[next * 2U + side];
            return (here + (then - here) * part / 0x8000) * volume / 0x100;
        };
        const int one = mixed(0U), other = mixed(1U);
        left += one;
        right += other;
        if (log != nullptr) {
            auto& sum = &playing == playing_.data() ? log->song : log->effects;
            sum[0] += one;
            sum[1] += other;
        }
        playing.position += sound.step;
    }
    const auto clipped = [](int value) { return static_cast<std::int16_t>(std::clamp(value, -0x8000, 0x7FFF)); };
    return {clipped(left), clipped(right)};
}

void SoundSystem::skip_period() noexcept {
    if (period_done_) heard_count_ = 0U;
    period_done_ = true;
    sample_count_ = 0U;
    if (log_ != nullptr) log_->count = 0U;
}

}  // namespace mslug2::runtime
