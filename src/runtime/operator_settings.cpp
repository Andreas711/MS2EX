#include "mslug2/runtime/operator_settings.h"

#include <algorithm>
#include <charconv>

namespace mslug2::runtime {
namespace {

using namespace std::string_view_literals;

constexpr std::array kOffOn{"off"sv, "on"sv};
constexpr std::array kLevels{"1"sv, "2"sv, "3"sv, "4"sv, "5"sv, "6"sv, "7"sv, "8"sv};
constexpr std::array kSeconds{"60"sv, "70"sv, "80"sv, "90"sv};
constexpr std::array kShown{"none"sv, "level"sv, "credits"sv, "both"sv};
constexpr std::array kLanguages{"japanese"sv, "english"sv, "portuguese"sv, "spanish"sv};

struct Setting {
    std::string_view name;
    std::uint8_t index;                             // from 0x10FD84
    std::span<const std::string_view> choices;      // the byte is the place in this list; none: the byte is the number, 1 to 99
};

constexpr std::array kSettings{
    Setting{"lives"sv, 4U, {}},
    Setting{"continues"sv, 6U, kOffOn},
    Setting{"difficulty"sv, 7U, kLevels},
    Setting{"play-time"sv, 8U, kSeconds},
    Setting{"demo-sound"sv, 9U, kOffOn},
    Setting{"how-to-play"sv, 10U, kOffOn},
    Setting{"blood"sv, 11U, kOffOn},
    Setting{"show"sv, 13U, kShown},
    Setting{"language"sv, 14U, kLanguages},
};

const Setting* find(std::string_view name) {
    const auto at = std::ranges::find(kSettings, name, &Setting::name);
    return at == kSettings.end() ? nullptr : &*at;
}

}  // namespace

bool OperatorSettings::knows(std::string_view name) { return find(name) != nullptr; }

bool OperatorSettings::is_switch(std::string_view name) {
    const auto* const setting = find(name);
    return setting != nullptr && setting->choices.size() == kOffOn.size();
}

bool OperatorSettings::set(std::string_view name, std::string_view value) {
    const auto* const setting = find(name);
    if (setting == nullptr) return false;
    if (setting->choices.empty()) {
        unsigned number = 0U;
        const auto [end, code] = std::from_chars(value.data(), value.data() + value.size(), number);
        if (code != std::errc{} || end != value.data() + value.size() || number < 1U || number > 99U) return false;
        bytes_[setting->index] = static_cast<std::uint8_t>(number);
        return true;
    }
    const auto choice = std::ranges::find(setting->choices, value);
    if (choice == setting->choices.end()) return false;
    bytes_[setting->index] = static_cast<std::uint8_t>(choice - setting->choices.begin());
    return true;
}

bool OperatorSettings::set_all(std::string_view list) {
    auto wanted = *this;
    while (!list.empty()) {
        const auto entry = list.substr(0U, list.find(','));
        list.remove_prefix(std::min(list.size(), entry.size() + 1U));
        const auto equals = entry.find('=');
        if (equals == std::string_view::npos || !wanted.set(entry.substr(0U, equals), entry.substr(equals + 1U))) return false;
    }
    *this = wanted;
    return true;
}

void OperatorSettings::apply(std::span<std::uint8_t, kBytes> block) const {
    for (std::size_t i = 0U; i < kBytes; ++i)
        if (bytes_[i]) block[i] = *bytes_[i];
}

std::string OperatorSettings::script_entries() const {
    std::string text;
    for (const auto& setting : kSettings) {
        const auto& byte = bytes_[setting.index];
        if (!byte) continue;
        if (!text.empty()) text += ',';
        text += "0:";
        text += setting.name;
        text += '=';
        if (setting.choices.empty()) text += std::to_string(*byte);
        else text += setting.choices[*byte];
    }
    return text;
}

bool OperatorSettings::parse_script_entry(std::string_view entry) {
    if (!entry.starts_with("0:")) return false;
    entry.remove_prefix(2U);
    const auto equals = entry.find('=');
    return equals != std::string_view::npos && set(entry.substr(0U, equals), entry.substr(equals + 1U));
}

std::array<std::uint8_t, OperatorSettings::kWritten> OperatorSettings::write() const {
    std::array<std::uint8_t, kWritten> out{};
    for (std::size_t i = 0U; i < kBytes; ++i) {
        if (!bytes_[i]) continue;
        out[i / 8U] = static_cast<std::uint8_t>(out[i / 8U] | 1U << (i % 8U));
        out[2U + i] = *bytes_[i];
    }
    return out;
}

OperatorSettings OperatorSettings::read(const std::array<std::uint8_t, kWritten>& written) {
    // They come from another machine: only what set() could have made counts.
    OperatorSettings out;
    for (const auto& setting : kSettings) {
        const auto i = std::size_t{setting.index};
        const auto value = written[2U + i];
        const bool possible = setting.choices.empty() ? value >= 1U && value <= 99U : value < setting.choices.size();
        if (possible && (written[i / 8U] >> (i % 8U) & 1U) != 0U) out.bytes_[i] = value;
    }
    return out;
}

}  // namespace mslug2::runtime
