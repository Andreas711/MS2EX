#pragma once

// The rules of mods: short statements about work RAM that run before a game frame or around the frame of an actor.
// docs/modding.md describes the language. They are compiled while a mod loads; running them needs no heap.

#include "mslug2/recomp/stage_data.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mslug2::runtime {

class ModRules final : public recomp::NativeActorHook {
public:
    // Every mod has names of its own on top of the ones that every mod knows (kKnownNames).
    void begin_mod();
    // Whether a line of a mod file belongs to the rules.
    static bool takes(std::string_view keyword);
    // Adds the rule, name or variable of one line. False, with the reason, if there is a mistake in it.
    bool add(std::string_view line, std::string& error);
    // Back to `count` rules, after a mod that could not be loaded.
    void keep(std::size_t count);

    [[nodiscard]] std::size_t size() const { return rules_.size(); }
    [[nodiscard]] bool empty() const { return rules_.empty(); }

    // At power-on: every variable has its first value again.
    void reset();
    // What the rules have made of their variables, for snapshots.
    struct State {
        std::vector<std::int64_t> values{};
        std::uint32_t random = 1U;
    };
    [[nodiscard]] const State& state() const { return state_; }
    void restore(const State& from) { state_ = from; }
    // Other variables for a while: with four players the second pair has its own.
    void exchange(State& with) { std::swap(state_, with); }
    // Before a game frame.
    void run_frame(recomp::CartridgeRam& ram, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint8_t bios_d00046);
    bool before_actor(const recomp::NativeActorCall& call) override;
    void after_actor(const recomp::NativeActorCall& call) override;

    struct KnownName { std::string_view name, meaning, about; };
    static std::span<const KnownName> known_names();

private:
    friend class ModRuleParser;
    enum class Do : std::uint8_t {
        number, self, variable, byte, word, long_word, signed_byte, signed_word, random,
        negate, invert, no, absolute, add, subtract, multiply, divide, remainder, bit_and, bit_or, bit_xor, shift_left, shift_right,
        equal, unequal, less, less_equal, greater, greater_equal, both, either, smaller, larger,
    };
    struct Op {
        Do what = Do::number;
        std::int64_t value = 0;
    };
    struct Code {           // part of ops_, in postfix order
        std::uint32_t first = 0U, count = 0U;
    };
    enum class Place : std::uint8_t { variable, byte, word, long_word, sound, skip };
    struct Statement {
        Place place = Place::skip;
        std::uint32_t variable = 0U;
        Code address{}, value{};
    };
    enum class When : std::uint8_t { frame, before, after };
    struct Rule {
        When when = When::frame;
        bool always = false;            // in the attract sequence, too
        std::uint32_t handler = 0U;     // 0: every actor
        Code condition{};               // empty: always
        std::uint32_t first = 0U, count = 0U;   // statements_
    };
    struct Alias {          // what a name stands for
        std::string text{};
        std::uint32_t variable = 0U;
        bool is_variable = false;
    };

    static constexpr std::size_t kDepth = 24U;      // of an expression
    static constexpr std::size_t kMostOps = 100000U;

    struct Context {
        recomp::CartridgeRam& ram;
        std::span<const std::uint8_t> p1, p2;
        std::uint32_t self = 0U;
        std::uint8_t bios_d00046 = 0U;
    };
    std::int64_t evaluate(const Code& code, const Context& context);
    // False if one of the rules says skip.
    bool run(const Rule& rule, const Context& context);
    bool run_actor(When when, const recomp::NativeActorCall& call);

    std::vector<Op> ops_{};
    std::vector<Statement> statements_{};
    std::vector<Rule> rules_{};
    std::vector<std::int64_t> first_values_{};
    State state_{};
    std::map<std::string, Alias, std::less<>> names_{};
    bool for_actors_ = false;
};

}  // namespace mslug2::runtime
