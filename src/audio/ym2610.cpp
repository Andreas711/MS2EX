#include "mslug2/audio/ym2610.h"

#include <algorithm>
#include <cmath>

namespace mslug2::audio {
namespace {

constexpr double kPi = 3.14159265358979323846;

// The two ROM tables of the FM operators: a quarter of a sine as an attenuation (4.8, 1.0 = 6 dB) and the way back from
// an attenuation's fraction to a level.
struct Curves {
    std::array<std::uint16_t, 256> sine{}, level{};
    Curves() noexcept {
        for (unsigned i = 0; i < 256U; ++i) {
            sine[i] = static_cast<std::uint16_t>(std::lround(-256.0 * std::log2(std::sin((2.0 * i + 1.0) * kPi / 1024.0))));
            level[i] = static_cast<std::uint16_t>(std::lround(1024.0 * std::exp2((255.0 - i) / 256.0)) << 2U);
        }
    }
};
const Curves kCurves;

// The detune steps for the 32 key codes.
constexpr std::array<std::array<std::uint8_t, 4>, 32> kDetune{{
    {0, 0, 1, 2},   {0, 0, 1, 2},   {0, 0, 1, 2},   {0, 0, 1, 2},   {0, 1, 2, 2},   {0, 1, 2, 3},   {0, 1, 2, 3},   {0, 1, 2, 3},
    {0, 1, 2, 4},   {0, 1, 3, 4},   {0, 1, 3, 4},   {0, 1, 3, 5},   {0, 2, 4, 5},   {0, 2, 4, 6},   {0, 2, 4, 6},   {0, 2, 5, 7},
    {0, 2, 5, 8},   {0, 3, 6, 8},   {0, 3, 6, 9},   {0, 3, 7, 10},  {0, 4, 8, 11},  {0, 4, 8, 12},  {0, 4, 9, 13},  {0, 5, 10, 14},
    {0, 5, 11, 16}, {0, 6, 12, 17}, {0, 6, 13, 19}, {0, 7, 14, 20}, {0, 8, 16, 22}, {0, 8, 16, 22}, {0, 8, 16, 22}, {0, 8, 16, 22},
}};

// How far an envelope moves in each of eight steps, by the two low bits of its rate; faster rates double it.
constexpr std::array<std::array<std::uint8_t, 8>, 4> kSlowSteps{{
    {0, 1, 0, 1, 0, 1, 0, 1}, {0, 1, 0, 1, 1, 1, 0, 1}, {0, 1, 1, 1, 0, 1, 1, 1}, {0, 1, 1, 1, 1, 1, 1, 1}}};
constexpr std::array<std::array<std::uint8_t, 8>, 4> kFastSteps{{
    {1, 1, 1, 1, 1, 1, 1, 1}, {1, 1, 1, 2, 1, 1, 1, 2}, {1, 2, 1, 2, 1, 2, 1, 2}, {1, 2, 2, 2, 1, 2, 2, 2}}};

constexpr unsigned envelope_step(unsigned rate, unsigned phase) {
    if (rate < 2U) return 0U;
    if (rate < 48U) return kSlowSteps[rate < 6U ? 0U : rate < 8U ? 2U : rate & 3U][phase];
    if (rate >= 60U) return 8U;
    return static_cast<unsigned>(kFastSteps[rate & 3U][phase]) << (rate / 4U - 12U);
}

// ADPCM-A: 49 step sizes, each about a tenth larger than the last, and the way a code moves through them.
constexpr std::array<std::uint16_t, 49> kStepSizes{
    16,  17,  19,  21,  23,  25,  28,  31,  34,  37,  41,  45,  50,  55,  60,  66,  73,  80,  88,  97,  107, 118, 130, 143, 157,
    173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552};
constexpr std::array<std::int8_t, 8> kStepMoves{-1, -1, -1, -1, 2, 5, 7, 9};
// ADPCM-B: the factor of the step size after a code, in 64ths.
constexpr std::array<std::uint8_t, 8> kStepFactors{57, 57, 57, 57, 77, 102, 128, 153};

// The levels of a square wave channel, measured from MAME's output.
constexpr std::array<std::uint16_t, 16> kSquareLevels{0, 141, 222, 306, 441, 585, 836, 1112, 1595, 2146, 3081, 4135, 6006, 8155, 11976, 16382};

}  // namespace

Ym2610::Ym2610(std::span<const std::uint8_t> samples) noexcept : samples_(samples) { reset(); }

void Ym2610::reset() noexcept {
    const auto samples = samples_;
    channels_ = {};
    squares_ = {};
    voices_ = {};
    stream_ = {};
    samples_ = samples;
    envelope_clock_ = 0U;
    // Where the noise generator starts is arbitrary: this is where it stands in MAME.
    noise_ = 0x1E952U;
    timer_period_ = timer_left_ = 0U;
    envelope_divider_ = mixer_ = noise_period_ = square_phase_ = 0U;
    noise_count_ = 1U;
    samples_level_ = end_flags_ = 0U;
    end_mask_ = 0xFFU;
    square_level_ = 0;
    timer_running_ = timer_interrupt_ = timer_flag_ = false;
}

std::uint8_t Ym2610::rom(std::uint32_t address) const noexcept { return address < samples_.size() ? samples_[address] : std::uint8_t{0U}; }

// ---- Registers ------------------------------------------------------------------------------------------------------

void Ym2610::write(std::uint8_t pair, std::uint8_t reg, std::uint8_t value) noexcept {
    if (reg >= 0x30U) {
        // The chip has the register layout of six channels; the first one of each set does not exist.
        const unsigned channel = reg & 3U;
        if (channel == 1U || channel == 2U) write_fm(pair * 2U + channel - 1U, reg, value);
        return;
    }
    if (pair != 0U) {
        write_samples(reg, value);
        return;
    }
    if (reg < 0x10U) {
        write_square(reg, value);
        return;
    }
    if (reg <= 0x1CU) {
        write_stream(reg, value);
        return;
    }
    switch (reg) {
    case 0x24U: timer_period_ = static_cast<std::uint16_t>((timer_period_ & 3U) | value << 2U); break;
    case 0x25U: timer_period_ = static_cast<std::uint16_t>((timer_period_ & 0x3FCU) | (value & 3U)); break;
    case 0x27U:
        if ((value & 0x10U) != 0U) timer_flag_ = false;
        timer_interrupt_ = (value & 4U) != 0U;
        if ((value & 1U) != 0U && !timer_running_) timer_left_ = static_cast<std::uint16_t>(1024U - timer_period_);
        timer_running_ = (value & 1U) != 0U;
        break;
    case 0x28U:
        if ((value & 3U) == 1U || (value & 3U) == 2U) {
            auto& channel = channels_[((value & 4U) != 0U ? 2U : 0U) + (value & 3U) - 1U];
            for (unsigned i = 0; i < 4U; ++i) channel.operators[i].key_wanted = (value >> (4U + i) & 1U) != 0U;
        }
        break;
    default: break;
    }
}

void Ym2610::write_fm(unsigned index, std::uint8_t reg, std::uint8_t value) noexcept {
    auto& channel = channels_[index];
    if (reg >= 0xA0U) {
        switch (reg & 0xFCU) {
        case 0xA0U:  // the high part takes effect together with the low part
            channel.frequency = static_cast<std::uint16_t>(channel.frequency_latch << 8U | value);
            channel.changed = true;
            break;
        case 0xA4U: channel.frequency_latch = value & 0x3FU; break;
        case 0xB0U:
            channel.algorithm = value & 7U;
            channel.feedback = value >> 3U & 7U;
            break;
        case 0xB4U: channel.output = value; break;
        default: break;
        }
        return;
    }
    constexpr std::array<std::uint8_t, 4> order{0U, 2U, 1U, 3U};
    auto& op = channel.operators[order[reg >> 2U & 3U]];
    switch (reg >> 4U) {
    case 3U:
        op.detune = value >> 4U & 7U;
        op.multiple = value & 0x0FU;
        break;
    case 4U: op.total_level = static_cast<std::uint16_t>((value & 0x7FU) << 3U); break;
    case 5U:
        op.key_scale = value >> 6U;
        op.attack = value & 0x1FU;
        break;
    case 6U: op.decay = value & 0x1FU; break;  // bit 7 lets the LFO in, which the game never gives any depth
    case 7U: op.sustain = value & 0x1FU; break;
    case 8U: {
        const unsigned level = value >> 4U;
        op.sustain_level = static_cast<std::uint16_t>((level == 15U ? 31U : level) << 5U);
        op.release = value & 0x0FU;
        break;
    }
    case 9U: op.shape = value & 0x0FU; break;
    default: break;
    }
    channel.changed = true;
}

void Ym2610::write_square(std::uint8_t reg, std::uint8_t value) noexcept {
    if (reg < 6U) {
        auto& period = squares_[reg / 2U].period;
        period = static_cast<std::uint16_t>((reg & 1U) != 0U ? (period & 0xFFU) | (value & 0x0FU) << 8U : (period & 0xF00U) | value);
    } else if (reg == 6U) {
        noise_period_ = value & 0x1FU;
    } else if (reg == 7U) {
        mixer_ = value;
    } else if (reg < 0x0BU) {
        squares_[reg - 8U].level = value & 0x0FU;
    }
}

void Ym2610::write_stream(std::uint8_t reg, std::uint8_t value) noexcept {
    const auto low = [&](std::uint16_t& word) { word = static_cast<std::uint16_t>((word & 0xFF00U) | value); };
    const auto high = [&](std::uint16_t& word) { word = static_cast<std::uint16_t>((word & 0x00FFU) | value << 8U); };
    switch (reg) {
    case 0x10U:
        stream_.control = value;
        end_flags_ &= 0x7FU;
        if ((value & 1U) != 0U) {  // reset: silent at once
            stream_.playing = false;
            stream_.value = stream_.previous = 0;
        }
        if ((value & 0x80U) != 0U) {
            stream_.playing = true;
            stream_.address = std::uint32_t{stream_.first} << 8U;
            stream_.second_half = false;
            stream_.position = 0U;
            stream_.value = stream_.previous = 0;
            stream_.step = 127;
        }
        break;
    case 0x11U: stream_.output = value; break;
    case 0x12U: low(stream_.first); break;
    case 0x13U: high(stream_.first); break;
    case 0x14U: low(stream_.last); break;
    case 0x15U: high(stream_.last); break;
    case 0x19U: low(stream_.rate); break;
    case 0x1AU: high(stream_.rate); break;
    case 0x1BU: stream_.level = value; break;
    case 0x1CU:  // a set bit clears a flag and keeps it from being raised
        end_mask_ = static_cast<std::uint8_t>(~value);
        end_flags_ &= end_mask_;
        break;
    default: break;
    }
}

void Ym2610::write_samples(std::uint8_t reg, std::uint8_t value) noexcept {
    if (reg == 0U) {
        for (unsigned i = 0; i < voices_.size(); ++i) {
            if ((value >> i & 1U) == 0U) continue;
            auto& voice = voices_[i];
            voice.playing = (value & 0x80U) == 0U;
            if (!voice.playing) continue;
            voice.address = std::uint32_t{voice.first} << 8U;
            voice.second_half = false;
            voice.value = 0;
            voice.step = 0U;
            set_sample_output(voice);
        }
        return;
    }
    if (reg == 1U) {
        samples_level_ = value & 0x3FU;
        for (auto& voice : voices_) set_sample_output(voice);
        return;
    }
    const unsigned index = reg & 7U;
    if (reg < 8U || index >= voices_.size()) return;
    auto& voice = voices_[index];
    switch (reg >> 3U) {
    case 1U:
        voice.level = value;
        set_sample_output(voice);
        break;
    case 2U: voice.first = static_cast<std::uint16_t>((voice.first & 0xFF00U) | value); break;
    case 3U: voice.first = static_cast<std::uint16_t>((voice.first & 0x00FFU) | value << 8U); break;
    case 4U: voice.last = static_cast<std::uint16_t>((voice.last & 0xFF00U) | value); break;
    case 5U: voice.last = static_cast<std::uint16_t>((voice.last & 0x00FFU) | value << 8U); break;
    default: break;
    }
}

// ---- FM -------------------------------------------------------------------------------------------------------------

// The phase step and envelope rates of a channel's operators, after a change of their registers or of the frequency.
void Ym2610::refresh(Channel& channel) noexcept {
    channel.changed = false;
    const unsigned number = channel.frequency & 0x7FFU, block = channel.frequency >> 11U;
    const unsigned top = number >> 7U;  // the four highest bits
    const unsigned key_code = block << 2U | (top & 8U) >> 2U | ((top & 8U) != 0U ? (top & 7U) != 0U : top == 7U);
    const unsigned base = (number << block) >> 1U;
    for (auto& op : channel.operators) {
        const unsigned detune = kDetune[key_code][op.detune & 3U];
        const unsigned step = ((op.detune & 4U) != 0U ? base - detune : base + detune) & 0x1FFFFU;
        op.step = op.multiple == 0U ? step >> 1U : step * op.multiple;
        const unsigned scaling = key_code >> (3U - op.key_scale);
        const auto rate = [&](unsigned value) { return static_cast<std::uint8_t>(value == 0U ? 0U : std::min(value * 2U + scaling, 63U)); };
        op.rates = {rate(op.attack), rate(op.decay), rate(op.sustain),
                    static_cast<std::uint8_t>(std::min(op.release * 4U + 2U + scaling, 63U))};
    }
}

void Ym2610::start_attack(Operator& op, bool again) noexcept {
    op.stage = Stage::attack;
    if (!again) {
        op.phase = 0U;
        op.inverted = (op.shape & 0x0CU) == 0x0CU;
    }
    if (op.rates[0] >= 62U) op.level = 0U;
}

// The "SSG-type" envelope: when the level has fallen half way (0x200), it repeats, turns round or stops.
void Ym2610::clock_shape(Operator& op) noexcept {
    if ((op.level & 0x200U) == 0U) return;
    if ((op.shape & 1U) != 0U) {
        op.inverted = ((op.shape >> 2U ^ op.shape >> 1U) & 1U) != 0U;
        if (op.stage != Stage::attack) op.level = op.inverted ? 0x200U : 0x3FFU;
    } else {
        if ((op.shape & 2U) != 0U) op.inverted = !op.inverted;
        if (op.stage == Stage::decay || op.stage == Stage::sustain) start_attack(op, true);
        if ((op.shape & 2U) == 0U) op.phase = 0U;
    }
    if (op.stage == Stage::release) op.level = 0x3FFU;
}

void Ym2610::clock_envelope(Operator& op) noexcept {
    if (op.stage == Stage::attack && op.level == 0U) op.stage = Stage::decay;
    if (op.stage == Stage::decay && op.level >= op.sustain_level) op.stage = Stage::sustain;
    const unsigned rate = op.rates[static_cast<unsigned>(op.stage)], shift = rate >> 2U;
    // Slow rates only move on every 2nd, 4th ... 2048th clock of the envelopes.
    const std::uint32_t clock = envelope_clock_ << shift;
    if ((clock & 0x7FFU) != 0U) return;
    const unsigned move = envelope_step(rate, clock >> std::max(shift, 11U) & 7U);
    if (op.stage == Stage::attack) {
        if (rate < 62U) op.level = static_cast<std::uint16_t>(op.level + ((~static_cast<int>(op.level) * static_cast<int>(move)) >> 4));
        return;
    }
    if ((op.shape & 8U) == 0U) op.level = static_cast<std::uint16_t>(op.level + move);
    else if (op.level < 0x200U) op.level = static_cast<std::uint16_t>(op.level + 4U * move);
    op.level = std::min<std::uint16_t>(op.level, 0x3FFU);
}

void Ym2610::clock_operator(Operator& op, bool envelope) noexcept {
    if ((op.shape & 8U) != 0U) clock_shape(op);
    if (op.key_wanted != op.key) {
        op.key = op.key_wanted;
        if (op.key) {
            start_attack(op, false);
        } else if (op.stage != Stage::release) {
            op.stage = Stage::release;
            if (op.inverted) op.level = (0x200U - op.level) & 0x3FFU;
            op.inverted = false;
        }
    }
    if (envelope) clock_envelope(op);
    op.phase += op.step;
}

// A sine of the phase at the envelope's level, in 14 bits: the attenuations are added and turned into a level at the end.
std::int32_t Ym2610::operator_output(const Operator& op, std::int32_t modulation) noexcept {
    const unsigned phase = (op.phase >> 10U) + static_cast<unsigned>(modulation);
    const unsigned level = op.inverted ? (0x200U - op.level) & 0x3FFU : op.level;
    const unsigned attenuation = std::min(level + op.total_level, 0x3FFU) << 2U;
    if (attenuation >= 0x380U << 2U) return 0;
    const unsigned total = kCurves.sine[(phase & 0x100U) != 0U ? ~phase & 0xFFU : phase & 0xFFU] + attenuation;
    const std::int32_t value = kCurves.level[total & 0xFFU] >> (total >> 8U);
    return (phase & 0x200U) != 0U ? -value : value;
}

// The eight ways to connect four operators.
std::int32_t Ym2610::channel_output(Channel& channel) noexcept {
    const auto& op = channel.operators;
    const std::int32_t feedback = channel.feedback == 0U ? 0 : (channel.history[0] + channel.history[1]) >> (10 - channel.feedback);
    const std::int32_t first = operator_output(op[0], feedback);
    channel.history = {channel.history[1], static_cast<std::int16_t>(first)};
    const auto play = [&](unsigned index, std::int32_t modulation) { return operator_output(op[index], modulation >> 1); };
    std::int32_t sum = 0;
    switch (channel.algorithm) {
    case 0U: sum = play(3U, play(2U, play(1U, first))) >> 1; break;
    case 1U: sum = play(3U, play(2U, first + play(1U, 0))) >> 1; break;
    case 2U: sum = play(3U, first + play(2U, play(1U, 0))) >> 1; break;
    case 3U: sum = play(3U, play(1U, first) + play(2U, 0)) >> 1; break;
    case 4U: sum = (play(3U, play(2U, 0)) >> 1) + (play(1U, first) >> 1); break;
    case 5U: sum = (play(3U, first) >> 1) + (play(1U, first) >> 1) + (play(2U, first) >> 1); break;
    case 6U: sum = (play(3U, 0) >> 1) + (play(1U, first) >> 1) + (play(2U, 0) >> 1); break;
    default: sum = (play(3U, 0) >> 1) + (first >> 1) + (play(1U, 0) >> 1) + (play(2U, 0) >> 1); break;
    }
    return sum;
}

// ---- Samples --------------------------------------------------------------------------------------------------------

// The value of an ADPCM-A voice at its volume and the common one, in steps of 0.75 dB.
void Ym2610::set_sample_output(SampleVoice& voice) const noexcept {
    const unsigned volume = (~unsigned{voice.level} & 0x1FU) + (~unsigned{samples_level_} & 0x3FU);
    voice.output = volume >= 63U ? 0 : ((voice.value * 16 * static_cast<int>(15U - (volume & 7U))) >> (5U + (volume >> 3U))) & ~3;
}

// ADPCM-A: 4-bit codes at a third of the sample rate, 18.5 kHz, into 12 bits that wrap round.
void Ym2610::clock_sample(unsigned index) noexcept {
    auto& voice = voices_[index];
    if (!voice.playing) {
        if (voice.value != 0) {
            voice.value = 0;
            set_sample_output(voice);
        }
        return;
    }
    unsigned code = voice.byte & 0x0FU;
    if (!voice.second_half) {
        if (((voice.address ^ (std::uint32_t{voice.last} + 1U) << 8U) & 0xFFFFFU) == 0U) {  // the chip compares 20 bits
            voice.playing = false;
            voice.value = 0;
            set_sample_output(voice);
            end_flags_ |= static_cast<std::uint8_t>(1U << index) & end_mask_;
            return;
        }
        voice.byte = rom(voice.address++);
        code = voice.byte >> 4U;
    }
    voice.second_half = !voice.second_half;
    const int delta = static_cast<int>((2U * (code & 7U) + 1U) * kStepSizes[voice.step] / 8U);
    const auto wrapped = static_cast<std::uint16_t>((voice.value + ((code & 8U) != 0U ? -delta : delta)) << 4);
    voice.value = static_cast<std::int16_t>(static_cast<std::int16_t>(wrapped) >> 4);
    voice.step = static_cast<std::uint8_t>(std::clamp(voice.step + kStepMoves[code & 7U], 0, 48));
    set_sample_output(voice);
}

// ADPCM-B: 4-bit codes at any rate, into 16 bits, with a straight line between two samples.
void Ym2610::clock_stream() noexcept {
    auto& stream = stream_;
    if (!stream.playing) return;
    const unsigned position = stream.position + stream.rate;
    stream.position = static_cast<std::uint16_t>(position);
    if (position < 0x10000U) return;
    if (!stream.second_half) stream.byte = rom(stream.address);
    const unsigned code = stream.second_half ? stream.byte & 0x0FU : stream.byte >> 4U;
    stream.second_half = !stream.second_half;
    if (!stream.second_half) {
        if (stream.address == ((std::uint32_t{stream.last} + 1U) << 8U) - 1U) {
            if ((stream.control & 0x10U) == 0U) {
                stream.playing = false;
                stream.value = stream.previous = 0;
                end_flags_ |= 0x80U & end_mask_;
                return;
            }
            stream.address = std::uint32_t{stream.first} << 8U;
            stream.position = 0U;
            stream.value = stream.previous = 0;
            stream.step = 127;
        } else {
            stream.address = (stream.address + 1U) & 0xFFFFFFU;
        }
    }
    stream.previous = stream.value;
    const int delta = static_cast<int>(2U * (code & 7U) + 1U) * stream.step / 8;
    stream.value = std::clamp<std::int32_t>(stream.value + ((code & 8U) != 0U ? -delta : delta), -32768, 32767);
    stream.step = std::clamp<std::int32_t>(stream.step * kStepFactors[code & 7U] / 64, 127, 24576);
}

// ---- Square waves ---------------------------------------------------------------------------------------------------

// Their counters step every 32 clocks, so a sample holds four and a half steps. Returns the sum over nine half steps.
std::int32_t Ym2610::clock_squares(VoiceParts* voices) noexcept {
    std::int32_t sum = 0;
    for (unsigned half = 0; half < 9U; ++half) {
        if (square_phase_ == 0U) {
            for (auto& square : squares_) {
                if (++square.count >= square.period) {
                    square.count = 0U;
                    square.high = !square.high;
                }
            }
            ++noise_count_;
            if (noise_count_ >> 1U >= noise_period_ && noise_count_ != 1U) {
                noise_count_ = 0U;
                noise_ = (noise_ ^ ((noise_ ^ noise_ >> 3U) & 1U) << 17U) >> 1U;
            }
            square_level_ = 0;
            for (unsigned i = 0; i < 3U; ++i) {
                const bool tone = squares_[i].high || (mixer_ >> i & 1U) != 0U;
                const bool noise = (noise_ & 1U) != 0U || (mixer_ >> (3U + i) & 1U) != 0U;
                square_levels_[i] = tone && noise ? kSquareLevels[squares_[i].level] : 0;
                square_level_ += square_levels_[i];
            }
        }
        square_phase_ ^= 1U;
        sum += square_level_;
        if (voices != nullptr) for (std::size_t i = 0; i < 3U; ++i) voices->squares[i] += square_levels_[i];
    }
    return sum;
}

// ---- A sample -------------------------------------------------------------------------------------------------------

SampleParts Ym2610::render_parts(VoiceParts* voices) noexcept {
    if (timer_running_ && --timer_left_ == 0U) {
        timer_left_ = static_cast<std::uint16_t>(1024U - timer_period_);
        timer_flag_ = true;
    }
    const bool envelope = ++envelope_divider_ == 3U;  // envelopes and ADPCM-A run at a third of the rate
    if (envelope) {
        envelope_divider_ = 0U;
        ++envelope_clock_;
    }
    SampleParts out;
    if (voices != nullptr) *voices = {};
    const auto add = [&](std::size_t voice, std::int32_t value, std::uint8_t output) {
        if ((output & 0x80U) != 0U) out.left += value;
        if ((output & 0x40U) != 0U) out.right += value;
        if (voices == nullptr) return;
        voices->values[voice] = value;
        voices->outputs[voice] = output;
    };
    for (std::size_t i = 0; i < channels_.size(); ++i) {
        auto& channel = channels_[i];
        if (channel.changed) refresh(channel);
        for (auto& op : channel.operators) clock_operator(op, envelope);
        add(i, channel_output(channel), channel.output);
    }
    for (unsigned i = 0; i < voices_.size(); ++i) {
        if (envelope) clock_sample(i);
        add(VoiceParts::kSamples + i, voices_[i].output, voices_[i].level);
    }
    const auto position = stream_.position;
    clock_stream();
    const std::int32_t between = (stream_.previous * (0x10000 - stream_.position) + stream_.value * stream_.position) >> 16;
    add(VoiceParts::kStream, (between * stream_.level) >> 9, stream_.output);
    if (voices != nullptr) {
        voices->third = envelope_divider_;
        voices->stream_value = stream_.value;
        voices->stream_position = stream_.position;
        voices->stream_level = stream_.level;
        voices->stream_moved = stream_.position < position;
        voices->stream_plays = stream_.playing;
    }
    out.left = std::clamp<std::int32_t>(out.left, -32768, 32767);
    out.right = std::clamp<std::int32_t>(out.right, -32768, 32767);
    out.square = clock_squares(voices);
    return out;
}

Sample Ym2610::mix(const SampleParts& parts) noexcept {
    // 0.98 for the DAC, and 0.56 for each square wave, of which the sum counts nine half steps. In 1/65,536, without
    // rounding, as in MAME.
    const auto one = [&](std::int32_t side) {
        const std::int64_t sum = std::int64_t{side} * 64225 + std::int64_t{parts.square} * 4078;
        return static_cast<std::int16_t>(std::clamp<std::int64_t>(sum / 65536, -32768, 32767));
    };
    return {one(parts.left), one(parts.right)};
}

}  // namespace mslug2::audio
