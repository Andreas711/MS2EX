// The new sound (runtime/sound_mixer.h) in real play, for tools/check_engine.py. Opens no sound device.
//
//   mixer_probe <rom directory> <mission 1..6> <periods> <seed> [name]
//
// Two games with the same random player: one plain, one whose voices are written down and which goes back a few periods now and
// then, as an online game does. Prints how often their work RAM or sound differs, how far the voices added up again are from the
// original's sound, how strong the tones above 9.5 kHz are in both and with soft samples, and the time it takes. With a name the
// original's and the new sound are written to <name>_original.pcm and <name>_new.pcm: 16-bit stereo at 55,555.56 Hz.
#include "engine_player.h"
#include "mslug2/runtime/file_storage.h"
#include "mslug2/runtime/game_session.h"
#include "mslug2/runtime/sound_mixer.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace {

using namespace mslug2;

// The strength of everything above 9.5 kHz.
class HighTones {
public:
    HighTones() {
        double sum = 0.0;
        for (std::size_t i = 0U; i < taps_.size(); ++i) {
            const double x = static_cast<double>(i) - static_cast<double>(taps_.size() / 2U), turn = 6.283185307179586 * x / static_cast<double>(taps_.size());
            const double low = x == 0.0 ? 2.0 * 9'500.0 / hal::kAudioRateHz : std::sin(6.283185307179586 * x * 9'500.0 / hal::kAudioRateHz) / (3.141592653589793 * x);
            taps_[i] = low * (0.42 + 0.5 * std::cos(turn) + 0.08 * std::cos(2.0 * turn));
            sum += taps_[i];
        }
        for (auto& tap : taps_) tap /= -sum;
        taps_[taps_.size() / 2U] += 1.0;
    }
    void add(std::span<const hal::AudioSample> samples) {
        for (const auto& sample : samples) {
            last_[at_] = last_[at_ + taps_.size()] = sample.left;
            at_ = (at_ + 1U) % taps_.size();
            if (++count_ % 3U != 0U) continue;      // enough for an average
            double value = 0.0;
            for (std::size_t i = 0U; i < taps_.size(); ++i) value += taps_[i] * last_[at_ + i];
            power_ += value * value;
        }
    }
    [[nodiscard]] double decibels() const { return 10.0 * std::log10(power_ / static_cast<double>(std::max<std::uint64_t>(count_ / 3U, 1U)) + 1e-9); }

private:
    std::array<double, 151> taps_{};
    std::array<double, 302> last_{};
    std::size_t at_ = 0U;
    std::uint64_t count_ = 0U;
    double power_ = 0.0;
};

// Whether the chip cuts off what its voices add up to, on one side. The square waves come after that.
bool cut_off(const audio::VoiceParts& voices) {
    for (const unsigned side : {0x80U, 0x40U}) {
        std::int32_t sum = 0;
        for (std::size_t voice = 0U; voice < voices.values.size(); ++voice)
            if ((voices.outputs[voice] & side) != 0U) sum += voices.values[voice];
        if (sum != std::clamp(sum, -32768, 32767)) return true;
    }
    return false;
}

int run(int argc, char** argv) {
    if (argc != 5 && argc != 6) {
        std::cerr << "usage: mixer_probe <rom directory> <mission 1..6> <periods> <seed> [name]\n";
        return 2;
    }
    const int mission = std::atoi(argv[2]), periods = std::atoi(argv[3]);
    runtime::FileStorage storage;
    std::string error;
    if (!storage.load(argv[1], error)) {
        std::cerr << error << '\n';
        return 2;
    }
    const auto begin = [&] {
        auto session = std::make_unique<runtime::GameSession>(storage);
        session->set_pacing(runtime::Pacing::original);
        return session->power_on(runtime::PowerOn::mission_menu) ? std::move(session) : nullptr;
    };
    const auto plain = begin(), logged = begin();
    if (!plain || !logged) return 2;
    const auto frame = std::make_unique<hal::FrameBuffer>();
    const auto snapshot = std::make_unique<runtime::SessionSnapshot>();
    const auto sum = std::make_unique<runtime::SoundMixer>(), soft = std::make_unique<runtime::SoundMixer>();
    soft->set({1.0F, 1.0F, 0.0F, true});
    plain->observe_picture(nullptr, true);
    logged->observe_picture(nullptr, true);
    logged->log_voices(&soft->log());
    EnginePlayer player(mission, static_cast<unsigned>(std::strtoul(argv[4], nullptr, 10)));
    std::mt19937 random(7U);
    HighTones before, after, softened;
    std::ofstream original, fresh;
    if (argc == 6) {
        original.open(std::string(argv[5]) + "_original.pcm", std::ios::binary);
        fresh.open(std::string(argv[5]) + "_new.pcm", std::ios::binary);
    }
    std::uint64_t ram = 0U, sound = 0U, samples = 0U, far = 0U, backs = 0U;
    int farthest = 0;
    double milliseconds = 0.0;
    for (int period = 0; period < periods; ++period) {
        const auto input = player.next();
        if (period % 97 == 96) {        // a guess that was wrong: back, and on as it really was
            logged->save(*snapshot);
            for (unsigned i = 0U; i < 1U + random() % 7U; ++i) {
                hal::PadState wrong = input;
                wrong.pads[0] = hal::without_opposites(static_cast<std::uint8_t>(random()));
                logged->run_period(wrong, *frame);
            }
            logged->restore(*snapshot);
            ++backs;
        }
        plain->run_period(input, *frame);
        logged->run_period(input, *frame);
        if (plain->stopped() || logged->stopped()) {
            std::cerr << "stopped in period " << period << '\n';
            return 1;
        }
        const auto heard = plain->sound(), same = logged->sound();
        ram += plain->ram_for_log().bytes != logged->ram_for_log().bytes ? 1U : 0U;
        sound += heard.size() != same.size() || std::memcmp(heard.data(), same.data(), heard.size_bytes()) != 0 ? 1U : 0U;
        sum->log() = soft->log();
        const auto added = sum->mix();
        const auto started = std::chrono::steady_clock::now();
        const auto softer = soft->mix();
        milliseconds += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - started).count();
        for (std::size_t i = 0U; i < heard.size(); ++i) {
            ++samples;
            // Peaks, which the original cuts off, are meant to be others. Nothing after them is.
            if (std::max(std::abs(heard[i].left), std::abs(heard[i].right)) >= 28'000 || cut_off(sum->log().samples[i].chip)) {
                ++far;
                continue;
            }
            farthest = std::max({farthest, std::abs(heard[i].left - added[i].left), std::abs(heard[i].right - added[i].right)});
        }
        before.add(heard);
        after.add(added);
        softened.add(softer);
        if (original.is_open()) original.write(reinterpret_cast<const char*>(heard.data()), static_cast<std::streamsize>(heard.size_bytes()));
        if (fresh.is_open()) fresh.write(reinterpret_cast<const char*>(added.data()), static_cast<std::streamsize>(added.size_bytes()));
    }
    std::cout << "periods " << periods << " samples " << samples << " backs " << backs << " ram " << ram << " sound " << sound << " farthest " << farthest << " loudest " << far
              << " high_before " << before.decibels() << " high_after " << after.decibels() << " high_soft " << softened.decibels() << " ms " << milliseconds / periods << std::endl;
    return ram == 0U && sound == 0U ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) { return run(argc, argv); }
