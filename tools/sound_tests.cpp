// Unit tests of the YM2610 synthesis and the sound system around it. Synthetic data only: no ROM, no MAME, no sound device.
// tools/check_sound_driver.py compares both, and the translated driver, with recordings of the original.

#include "mslug2/audio/ym2610.h"
#include "mslug2/runtime/sound_mixer.h"
#include "mslug2/runtime/sound_system.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>

namespace {

using namespace mslug2;

int failures = 0;

void check(bool condition, const char* what, int line) {
    if (condition) return;
    ++failures;
    std::cerr << "sound_tests.cpp:" << line << ": " << what << '\n';
}
#define CHECK(condition) check((condition), #condition, __LINE__)

void test_timer() {
    audio::Ym2610 chip{{}};
    chip.reset();
    // The driver's setting: 1024 - 691 = 333 samples.
    chip.write(0U, 0x24U, 0xACU);
    chip.write(0U, 0x25U, 0x03U);
    chip.write(0U, 0x27U, 0x35U);
    for (int round = 0; round < 3; ++round) {
        int samples = 0;
        while (!chip.interrupt() && samples < 2000) {
            (void)chip.render();
            ++samples;
        }
        CHECK(samples == 333);
        chip.write(0U, 0x27U, 0x35U);       // lowers the interrupt, does not restart the timer
        CHECK(!chip.interrupt());
    }
}

void test_silence() {
    audio::Ym2610 chip{{}};
    chip.reset();
    bool silent = true;
    for (int i = 0; i < 2000; ++i) {
        const auto parts = chip.render_parts();
        silent = silent && parts.left == 0 && parts.right == 0 && parts.square == 0;
    }
    CHECK(silent);
}

void test_square() {
    audio::Ym2610 chip{{}};
    chip.reset();
    chip.write(0U, 0x00U, 0x00U);
    chip.write(0U, 0x01U, 0x01U);           // period 256: 8 MHz / 64 / 256 = 488.3 Hz
    chip.write(0U, 0x07U, 0x3EU);           // tone on the first channel only, no noise
    chip.write(0U, 0x08U, 0x0FU);
    int edges = 0;
    std::int32_t highest = 0, before = 0;
    for (int i = 0; i < 55'556; ++i) {
        const auto level = chip.render_parts().square;
        highest = std::max(highest, level);
        edges += level != 0 && before == 0 ? 1 : 0;
        before = level;
    }
    CHECK(edges == 488 || edges == 489);
    CHECK(highest == 9 * 16'382);
    chip.write(0U, 0x08U, 0x00U);
    (void)chip.render();
    CHECK(chip.render_parts().square == 0);
}

void test_fm() {
    audio::Ym2610 chip{{}};
    chip.reset();
    for (std::uint8_t op = 0U; op < 4U; ++op) {
        const auto reg = [&](std::uint8_t base) { return static_cast<std::uint8_t>(base + op * 4U + 1U); };
        chip.write(0U, reg(0x30U), 0x01U);                              // multiple 1
        chip.write(0U, reg(0x40U), op == 3U ? 0x00U : 0x7FU);           // only the last operator sounds
        chip.write(0U, reg(0x50U), 0x1FU);                              // fastest attack, no decay
        chip.write(0U, reg(0x80U), 0x0FU);                              // fastest release
    }
    chip.write(0U, 0xB1U, 0x07U);                                       // four operators in parallel
    chip.write(0U, 0xB5U, 0x80U);                                       // left only
    chip.write(0U, 0xA5U, 0x24U);                                       // block 4, number 1083
    chip.write(0U, 0xA1U, 0x3BU);
    chip.write(0U, 0x28U, 0xF1U);
    int rising = 0;
    std::int32_t before = 0, highest = 0;
    bool right = false;
    for (int i = 0; i < 55'556; ++i) {
        const auto parts = chip.render_parts();
        rising += parts.left > 0 && before <= 0 ? 1 : 0;
        before = parts.left;
        highest = std::max(highest, parts.left);
        right = right || parts.right != 0;
    }
    const double expected = 1083.0 * 8.0 * audio::kSampleRateHz / (1 << 20);    // 459 Hz
    CHECK(std::abs(rising - expected) <= 2.0);
    CHECK(highest > 4'000 && !right);
    chip.write(0U, 0x28U, 0x01U);
    for (int i = 0; i < 2'000; ++i) (void)chip.render_parts();
    CHECK(chip.render_parts().left == 0);
}

void test_samples() {
    const std::vector<std::uint8_t> rom(0x400U, 0x77U);                 // rises for as long as it plays
    audio::Ym2610 chip{rom};
    chip.reset();
    chip.write(1U, 0x01U, 0x3FU);                                       // total level
    chip.write(1U, 0x0AU, 0xDFU);                                       // third voice: both sides, loudest
    chip.write(1U, 0x12U, 0x01U);                                       // the 256 bytes of block 1
    chip.write(1U, 0x1AU, 0x00U);
    chip.write(1U, 0x22U, 0x01U);
    chip.write(1U, 0x2AU, 0x00U);
    chip.write(0U, 0x1CU, 0x00U);
    CHECK(chip.sample_end_flags() == 0U);
    chip.write(1U, 0x00U, 0x04U);
    int samples = 0;
    bool heard = false;
    while (chip.sample_end_flags() == 0U && samples < 10'000) {
        const auto parts = chip.render_parts();
        heard = heard || parts.left != 0;
        CHECK(parts.left == parts.right);
        ++samples;
    }
    CHECK(heard && chip.sample_end_flags() == 0x04U);
    CHECK(samples >= 512 * 3 && samples <= 513 * 3 + 3);                // 512 steps at 18.5 kHz
    for (int i = 0; i < 6; ++i) (void)chip.render_parts();
    CHECK(chip.render_parts().left == 0);
    chip.write(0U, 0x1CU, 0x04U);                                       // clears the flag, and holds it down
    CHECK(chip.sample_end_flags() == 0U);
}

void test_mix() {
    CHECK(audio::Ym2610::mix({0, 0, 0}).left == 0);
    const auto loud = audio::Ym2610::mix({100'000, -100'000, 0});
    CHECK(loud.left == 32'767 && loud.right == -32'768);
    const auto square = audio::Ym2610::mix({0, 0, 9 * 16'382});
    CHECK(square.left == square.right && square.left > 9'000 && square.left < 9'300);   // 0.56 of a channel
}

class BlankCartridge final : public hal::Storage {
public:
    explicit BlankCartridge(std::size_t program) : program_(program), samples_(0x100U) {}
    std::span<const std::uint8_t> p1_rom() const override { return {}; }
    std::span<const std::uint8_t> p2_rom() const override { return {}; }
    std::span<const std::uint8_t> sound_rom() const override { return program_; }
    std::span<const std::uint8_t> sample_rom() const override { return samples_; }
    hal::TileSource& tiles() override { std::abort(); }

private:
    std::vector<std::uint8_t> program_, samples_;
};

void test_system() {
    BlankCartridge missing{0U};
    const auto none = std::make_unique<runtime::SoundSystem>(missing);
    CHECK(!none->power_on());
    none->command(3U);
    none->run_period();
    CHECK(none->samples().empty() && none->reply() == 0U && none->commands().size() == 1U);

    BlankCartridge blank{recomp::kSoundRomSize};
    const auto sound = std::make_unique<runtime::SoundSystem>(blank);
    CHECK(sound->power_on());
    std::size_t samples = 0U;
    for (int period = 0; period < 300; ++period) {
        sound->run_period();
        CHECK(sound->samples().size() == 938U || sound->samples().size() == 939U);
        samples += sound->samples().size();
    }
    CHECK(samples == 281'600U);             // 300 periods of 938 2/3 samples
    // Timer A keeps the driver going: a tick every 333 samples, counted in its first byte of work RAM.
    CHECK(sound->driver()->ram().bytes[0] == static_cast<std::uint8_t>(281'600U / 333U + 1U) ||
          sound->driver()->ram().bytes[0] == static_cast<std::uint8_t>(281'600U / 333U));
    // Command 1 stops the driver and 3 starts it again; the reply byte says so.
    sound->command(1U);
    CHECK(sound->reply() == 1U && sound->driver()->stopped());
    sound->run_period();
    CHECK(sound->commands().size() == 1U && sound->commands()[0] == 1U);
    sound->command(3U);
    CHECK(sound->reply() == 0U && !sound->driver()->stopped());
    sound->skip_period();
    CHECK(sound->samples().empty() && sound->commands().size() == 1U && sound->commands()[0] == 3U);
    sound->run_period();
    CHECK(sound->commands().empty());
}

// The voices written down are the sound: added up again they give it, and writing them down does not change it.
void test_voices() {
    std::vector<std::uint8_t> rom(0x400U);
    for (std::size_t i = 0U; i < rom.size(); ++i) rom[i] = static_cast<std::uint8_t>(i * 73U ^ i >> 3U);
    audio::Ym2610 chip{rom}, other{rom};
    const auto write = [&](std::uint8_t pair, std::uint8_t reg, std::uint8_t value) {
        chip.write(pair, reg, value);
        other.write(pair, reg, value);
    };
    chip.reset();
    other.reset();
    write(0U, 0x00U, 0x40U);        // two square waves
    write(0U, 0x02U, 0x55U);
    write(0U, 0x07U, 0x3CU);
    write(0U, 0x08U, 0x0CU);
    write(0U, 0x09U, 0x0AU);
    write(1U, 0x01U, 0x3FU);        // two samples, one on the left only
    for (const std::uint8_t voice : {std::uint8_t{0U}, std::uint8_t{3U}}) {
        write(1U, static_cast<std::uint8_t>(0x08U + voice), voice == 0U ? 0xDFU : 0x9AU);
        write(1U, static_cast<std::uint8_t>(0x10U + voice), 0U);
        write(1U, static_cast<std::uint8_t>(0x20U + voice), 2U);
    }
    write(1U, 0x00U, 0x09U);
    write(0U, 0x11U, 0xC0U);        // the stream
    write(0U, 0x14U, 1U);
    write(0U, 0x19U, 0x00U);
    write(0U, 0x1AU, 0x50U);
    write(0U, 0x1BU, 0x80U);
    write(0U, 0x10U, 0x80U);
    bool same = true, complete = true, heard = false;
    int moves = 0;
    for (int i = 0; i < 4'000; ++i) {
        audio::VoiceParts voices;
        const auto parts = chip.render_parts(&voices), without = other.render_parts();
        same = same && parts.left == without.left && parts.right == without.right && parts.square == without.square;
        std::int32_t left = 0, right = 0;
        for (std::size_t voice = 0U; voice < voices.values.size(); ++voice) {
            if ((voices.outputs[voice] & 0x80U) != 0U) left += voices.values[voice];
            if ((voices.outputs[voice] & 0x40U) != 0U) right += voices.values[voice];
        }
        complete = complete && std::clamp(left, -32768, 32767) == parts.left && std::clamp(right, -32768, 32767) == parts.right &&
            voices.squares[0] + voices.squares[1] + voices.squares[2] == parts.square;
        heard = heard || (voices.values[4] != 0 && voices.values[7] != 0 && voices.values[10] != 0 && voices.squares[0] != 0);
        moves += voices.stream_moved ? 1 : 0;
    }
    CHECK(same);
    CHECK(complete);
    CHECK(heard);
    CHECK(moves > 500);
}

// A period of one voice: a tone as ADPCM-A or as the stream would have it.
void make_tone(runtime::VoiceLog& log, int period, std::size_t voice, double hertz, bool song, bool plays = true) {
    log.count = 939U;
    for (std::size_t i = 0U; i < log.count; ++i) {
        auto& sample = log.samples[i];
        sample = {};
        const auto at = static_cast<std::size_t>(period) * 939U + i;
        const auto value = plays ? static_cast<std::int32_t>(std::lround(8'000.0 * std::sin(6.283185307 * hertz * static_cast<double>(at / 3U * 3U) / audio::kSampleRateHz))) : 0;
        sample.songs = song ? 0xFFFFU : 0U;
        sample.chip.third = static_cast<std::uint8_t>(at % 3U);
        sample.chip.values[voice] = value;
        sample.chip.outputs[voice] = 0xC0U;
        if (voice != audio::VoiceParts::kStream) continue;
        sample.chip.stream_value = value;
        sample.chip.stream_level = 0xFFU;
        sample.chip.stream_position = static_cast<std::uint16_t>(at % 3U * 0x5555U);
        sample.chip.stream_moved = at % 3U == 0U;
        sample.chip.stream_plays = plays;
    }
}

struct Heard {
    double tone = 0.0, edge = 0.0, all = 0.0;       // of the tone itself, of its image around 18.5 kHz, of everything
};
Heard listen(std::span<const hal::AudioSample> samples, double hertz) {
    const auto strength = [&](double at) {
        double a = 0.0, b = 0.0;
        for (std::size_t i = 0U; i < samples.size(); ++i) {
            const double window = 0.5 - 0.5 * std::cos(6.283185307 * static_cast<double>(i) / static_cast<double>(samples.size()));
            a += samples[i].left * window * std::cos(6.283185307 * at * static_cast<double>(i) / audio::kSampleRateHz);
            b += samples[i].left * window * std::sin(6.283185307 * at * static_cast<double>(i) / audio::kSampleRateHz);
        }
        return std::hypot(a, b) * 4.0 / static_cast<double>(samples.size());
    };
    Heard heard{strength(hertz), strength(audio::kSampleRateHz / 3.0 - hertz), 0.0};
    for (const auto& sample : samples) heard.all = std::max(heard.all, std::abs(static_cast<double>(sample.left)));
    return heard;
}

void test_mixer() {
    using runtime::SoundMixer;
    const auto play = [](SoundMixer& mixer, std::size_t voice, bool song, int periods) {
        Heard heard;
        for (int period = 0; period < periods; ++period) {
            make_tone(mixer.log(), period, voice, 3'000.0, song);
            heard = listen(mixer.mix(), 3'000.0);
        }
        return heard;
    };
    for (const std::size_t voice : {audio::VoiceParts::kSamples + 2U, std::size_t{audio::VoiceParts::kStream}}) {
        const auto plain = std::make_unique<SoundMixer>(), soft = std::make_unique<SoundMixer>();
        soft->set({1.0F, 1.0F, 0.0F, true});
        const auto before = play(*plain, voice, false, 8), after = play(*soft, voice, false, 8);
        CHECK(before.tone > 7'000.0 && before.edge > 1'000.0);          // unless asked: steps, as the chip has them
        // The stream's level of 0xFF is just under a half.
        const double level = voice == audio::VoiceParts::kStream ? 0.498 : 1.0;
        CHECK(after.tone > 7'400.0 * level && after.tone < 8'100.0 * level);
        CHECK(after.edge < before.edge * level / (voice == audio::VoiceParts::kStream ? 4.0 : 30.0));
        // It ends with what it had to play.
        for (int period = 0; period < 2; ++period) {
            make_tone(soft->log(), period, voice, 3'000.0, false, false);
            (void)soft->mix();
        }
        CHECK(listen(soft->mix(), 3'000.0).all == 0.0);
    }
    // Volumes: of music and of effects.
    const auto quiet = std::make_unique<SoundMixer>();
    quiet->set({0.5F, 0.0F, 0.0F, true});
    const auto music = play(*quiet, 0U, true, 12);
    CHECK(music.tone > 3'500.0 && music.tone < 4'000.0);
    CHECK(play(*quiet, 0U, false, 12).all < 2.0);
    // The room: something is still heard after an effect, and it goes away.
    const auto room = std::make_unique<SoundMixer>();
    room->set({1.0F, 1.0F, 1.0F, true});
    (void)play(*room, 1U, false, 6);
    double echo = 0.0, later = 1.0;
    for (int period = 0; period < 120; ++period) {
        make_tone(room->log(), period, 1U, 3'000.0, false, false);
        const double loud = listen(room->mix(), 3'000.0).all;
        if (period == 2) echo = loud;
        later = loud;
    }
    CHECK(echo > 50.0 && later == 0.0);
    // Everything at once: the peaks are rounded, and what follows is as loud as ever, at once.
    const auto loud = std::make_unique<SoundMixer>();
    double most = 0.0, usual = 0.0;
    for (int period = 0; period < 22; ++period) {
        make_tone(loud->log(), period, 0U, 500.0, true);
        if (period < 20)
            for (auto& sample : loud->log().samples)
                for (std::size_t voice = 1U; voice < 10U; ++voice) {
                    sample.chip.values[voice] = sample.chip.values[0];
                    sample.chip.outputs[voice] = 0xC0U;
                }
        const double peak = listen(loud->mix(), 500.0).all;
        if (period == 10) most = peak;
        usual = peak;
    }
    CHECK(most > 32'000.0 && most <= 32'767.0);
    CHECK(usual > 7'700.0 && usual < 8'000.0);
    // Nothing without a sound chip.
    loud->log().count = 0U;
    CHECK(loud->mix().empty());
}

}  // namespace

int main() {
    test_timer();
    test_silence();
    test_square();
    test_fm();
    test_samples();
    test_mix();
    test_system();
    test_voices();
    test_mixer();
    if (failures != 0) {
        std::cerr << failures << " checks failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "sound tests passed\n";
    return EXIT_SUCCESS;
}
