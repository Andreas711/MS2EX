#include "mslug2/runtime/mod_rules.h"

#include "mslug2/recomp/cartridge.h"

#include <algorithm>
#include <cctype>
#include <optional>

namespace mslug2::runtime {

namespace {

constexpr std::uint32_t kRam = 0x100000U, kRamEnd = 0x110000U;
constexpr std::size_t kUserMode = 0xFDAFU;      // 2: somebody plays
constexpr std::uint32_t kRomEnd = 0x300000U;

// Where the game keeps what mods want to read or change (docs/reconstruction.md). Written like the names a mod makes itself.
constexpr std::array kKnownNames{
    ModRules::KnownName{"playing", "byte(0x10FDAF) == 2", "1 while somebody plays, 0 in the attract sequence"},
    ModRules::KnownName{"mission", "word(0x10C31E)", "0 to 5"},
    ModRules::KnownName{"area", "word(0x10C320)", "the part of the mission, from 0"},
    ModRules::KnownName{"player1", "0x101494", "the address of player 1's actor"},
    ModRules::KnownName{"player2", "0x10153C", "the address of player 2's actor"},
    ModRules::KnownName{"p1_lives", "byte(0x101276)", "lives left"},
    ModRules::KnownName{"p2_lives", "byte(0x10131E)", ""},
    ModRules::KnownName{"p1_weapon", "byte(0x10C346)", "0 shotgun, 1 rocket launcher, 2 flame shot, 3 heavy machine gun, 4 laser, 255 pistol"},
    ModRules::KnownName{"p2_weapon", "byte(0x10C347)", ""},
    ModRules::KnownName{"p1_ammo", "word(0x10C34C)", "65535 with the pistol: endless"},
    ModRules::KnownName{"p2_ammo", "word(0x10C34E)", ""},
    ModRules::KnownName{"p1_grenades", "byte(0x10C348)", ""},
    ModRules::KnownName{"p2_grenades", "byte(0x10C349)", ""},
    ModRules::KnownName{"p1_grenade_type", "byte(0x10C34A)", ""},
    ModRules::KnownName{"p2_grenade_type", "byte(0x10C34B)", ""},
    ModRules::KnownName{"p1_held", "byte(0x10E7D9)", "what is held down, as the game reads it: the sum of UP, DOWN, LEFT, RIGHT, A, B, C"},
    ModRules::KnownName{"p1_pressed", "byte(0x10E7D7) & 0xF0", "the buttons that have just gone down, without directions"},
    ModRules::KnownName{"p2_held", "byte(0x10E7DF)", ""},
    ModRules::KnownName{"p2_pressed", "byte(0x10E7DD) & 0xF0", ""},
    ModRules::KnownName{"UP", "1", ""},
    ModRules::KnownName{"DOWN", "2", ""},
    ModRules::KnownName{"LEFT", "4", ""},
    ModRules::KnownName{"RIGHT", "8", ""},
    ModRules::KnownName{"A", "16", "shoot"},
    ModRules::KnownName{"B", "32", "jump"},
    ModRules::KnownName{"C", "64", "grenade"},
    ModRules::KnownName{"D", "128", "A and B together"},
    ModRules::KnownName{"handler", "long(self)", "the state that an actor runs next"},
    ModRules::KnownName{"hit_points", "word(self + 0x4E)", "of an enemy that has them"},
    ModRules::KnownName{"x", "long(self + 0x28)", "in 1/65536 pixels, like the next three"},
    ModRules::KnownName{"y", "long(self + 0x2C)", "grows upwards"},
    ModRules::KnownName{"speed_x", "long(self + 0x30)", "per game frame"},
    ModRules::KnownName{"speed_y", "long(self + 0x34)", ""},
};

bool starts_name(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_'; }
bool in_name(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; }

}  // namespace

// A line, from left to right. Mistakes are thrown as text and end in ModRules::add.
class ModRuleParser {
public:
    ModRuleParser(ModRules& rules, std::string_view text) : rules_(rules), text_(text) { next(); }

    void line() {
        const auto keyword = name("a rule");
        if (keyword == "let") return let();
        if (keyword == "var") return variable();
        ModRules::Rule rule;
        auto when = keyword;
        if (when == "always") {
            rule.always = true;
            when = name("frame, before, after or skip after always");
        }
        std::vector<std::uint32_t> handlers{0U};
        const bool skips = when == "skip";
        if (when == "frame") rule.when = ModRules::When::frame;
        else if (when == "before" || when == "after" || skips) {
            rule.when = when == "after" ? ModRules::When::after : ModRules::When::before;
            in_actor_ = true;
            handlers.clear();
            if (token_ == "any") {
                next();
                handlers.push_back(0U);
            } else {
                do handlers.push_back(address()); while (accept(","));
            }
        } else throw "unknown word: " + std::string(when);
        if (accept("if")) rule.condition = expression();
        rule.first = static_cast<std::uint32_t>(rules_.statements_.size());
        if (skips) rules_.statements_.push_back({.place = ModRules::Place::skip});
        else {
            expect(":", "a colon before what the rule does");
            do statement(rule.when); while (accept(";") && !token_.empty());
        }
        if (!token_.empty()) throw "do not understand \"" + std::string(token_) + "\"";
        rule.count = static_cast<std::uint32_t>(rules_.statements_.size()) - rule.first;
        if (rule.count == 0U) throw std::string("the rule does nothing");
        for (const auto handler : handlers) {
            rule.handler = handler;
            rules_.rules_.push_back(rule);
        }
    }

private:
    using Do = ModRules::Do;
    using Place = ModRules::Place;

    void next() {
        while (at_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[at_])) != 0) ++at_;
        const auto begin = at_;
        if (at_ < text_.size()) {
            const char c = text_[at_++];
            if (in_name(c)) while (at_ < text_.size() && in_name(text_[at_])) ++at_;
            else if (at_ < text_.size()) {
                constexpr std::array<std::string_view, 12> pairs{"==", "!=", "<=", ">=", "<<", ">>", "&&", "||", "+=", "-=", "*=", "/="};
                if (std::ranges::find(pairs, text_.substr(begin, 2U)) != pairs.end()) ++at_;
            }
        }
        token_ = text_.substr(begin, at_ - begin);
    }
    bool accept(std::string_view token) {
        if (token_ != token) return false;
        next();
        return true;
    }
    void expect(std::string_view token, const char* what) {
        if (!accept(token)) throw std::string("expected ") + what + (token_.empty() ? "" : " instead of \"" + std::string(token_) + "\"");
    }
    std::string_view name(const char* what) {
        if (token_.empty() || !starts_name(token_[0])) throw std::string("expected ") + what;
        const auto found = token_;
        next();
        return found;
    }

    static std::optional<std::int64_t> number(std::string_view text) {
        const bool hex = text.starts_with("0x") || text.starts_with("0X");
        if (hex) text.remove_prefix(2U);
        if (text.empty() || text.size() > 10U) return std::nullopt;
        std::int64_t value = 0;
        for (const char c : text) {
            const int digit = c >= '0' && c <= '9' ? c - '0' : hex && std::isxdigit(static_cast<unsigned char>(c)) != 0
                ? std::tolower(static_cast<unsigned char>(c)) - 'a' + 10 : -1;
            if (digit < 0) return std::nullopt;
            value = value * (hex ? 16 : 10) + digit;
        }
        if (value > 0xFFFFFFFFLL) return std::nullopt;
        return value;
    }
    std::uint32_t address() {
        const auto value = number(token_);
        if (!value || *value <= 0 || *value >= kRomEnd || (*value & 1) != 0 || (*value >= kRam && *value < 0x200000))
            throw "expected the address of an actor's state instead of \"" + std::string(token_) + "\"";
        next();
        return static_cast<std::uint32_t>(*value);
    }

    void let() {
        const std::string made(name("a name"));
        check_new(made);
        if (token_ != "=") throw std::string("expected =");
        const auto meaning = text_.substr(at_);
        next();
        // Compiled once to see whether it is right; every use compiles it again in its place.
        const auto ops = rules_.ops_.size();
        in_actor_ = true;
        (void)expression();
        if (!token_.empty()) throw "do not understand \"" + std::string(token_) + "\"";
        rules_.ops_.resize(ops);
        rules_.names_[made] = {.text = std::string(meaning)};
    }
    void variable() {
        const std::string made(name("a name"));
        check_new(made);
        std::int64_t value = 0;
        if (accept("=")) {
            const bool minus = accept("-");
            const auto given = number(token_);
            if (!given) throw std::string("expected a number");
            value = minus ? -*given : *given;
            next();
        }
        if (!token_.empty()) throw "do not understand \"" + std::string(token_) + "\"";
        rules_.names_[made] = {.variable = static_cast<std::uint32_t>(rules_.first_values_.size()), .is_variable = true};
        rules_.first_values_.push_back(value);
        rules_.state_.values.push_back(value);
    }
    void check_new(const std::string& made) const {
        constexpr std::array<std::string_view, 19> words{"byte", "word", "long", "sbyte", "sword", "min", "max", "abs", "random", "self",
            "and", "or", "not", "if", "sound", "skip", "any", "let", "var"};
        if (std::ranges::find(words, made) != words.end()) throw made + " is a word of the language";
        if (rules_.names_.contains(made)) throw made + " exists already";
    }

    static std::optional<Place> memory(std::string_view word) {
        if (word == "byte" || word == "sbyte") return Place::byte;
        if (word == "word" || word == "sword") return Place::word;
        if (word == "long") return Place::long_word;
        return std::nullopt;
    }

    void statement(ModRules::When when) {
        ModRules::Statement made;
        if (accept("skip")) {
            if (when != ModRules::When::before) throw std::string("skip is only possible before an actor's frame");
            made.place = Place::skip;
        } else if (accept("sound")) {
            made.place = Place::sound;
            made.value = expression();
        } else {
            const std::string target(name("something to change"));
            place(target, made, 0U);
            const auto how = token_;
            if (how != "=" && how != "+=" && how != "-=" && how != "*=" && how != "/=") throw std::string("expected =");
            next();
            const auto first = static_cast<std::uint32_t>(rules_.ops_.size());
            if (how != "=") {
                depth_ = 0U;
                read_back(made);
                binary(0U);
                push(how == "+=" ? Do::add : how == "-=" ? Do::subtract : how == "*=" ? Do::multiply : Do::divide);
                made.value = {first, static_cast<std::uint32_t>(rules_.ops_.size()) - first};
            } else made.value = expression();
        }
        rules_.statements_.push_back(made);
    }
    // What stands left of the equals sign: a variable, a place in memory, or a name for one.
    void place(const std::string& target, ModRules::Statement& made, unsigned nested) {
        if (const auto size = memory(target)) {
            expect("(", "( after the size");
            made.place = *size;
            made.address = expression();
            expect(")", ")");
            check_address(made.address, true);
            return;
        }
        const auto known = rules_.names_.find(target);
        if (known == rules_.names_.end()) throw "unknown name: " + target;
        if (known->second.is_variable) {
            made.place = Place::variable;
            made.variable = known->second.variable;
            return;
        }
        if (nested > 8U) throw "the name " + target + " leads in circles";
        ModRuleParser inner(rules_, known->second.text);
        inner.in_actor_ = in_actor_;
        const std::string first(inner.token_);
        if (first.empty() || !starts_name(first[0])) throw target + " is a value, not something to change";
        inner.next();
        inner.place(first, made, nested + 1U);
        if (!inner.token_.empty()) throw target + " is a value, not something to change";
    }
    void read_back(const ModRules::Statement& made) {
        if (made.place == Place::variable) {
            grow();
            push(Do::variable, made.variable);
            return;
        }
        // The address is calculated a second time.
        for (std::uint32_t i = 0U; i < made.address.count; ++i) {
            const auto op = rules_.ops_[made.address.first + i];
            rules_.ops_.push_back(op);
        }
        grow();
        push(made.place == Place::byte ? Do::byte : made.place == Place::word ? Do::word : Do::long_word);
    }

    ModRules::Code expression() {
        const auto first = static_cast<std::uint32_t>(rules_.ops_.size());
        depth_ = 0U;
        binary(0U);
        return {first, static_cast<std::uint32_t>(rules_.ops_.size()) - first};
    }
    void push(Do what, std::int64_t value = 0) {
        // Names made of names that are made of names can become very long.
        if (rules_.ops_.size() >= ModRules::kMostOps) throw std::string("all rules together are too long");
        rules_.ops_.push_back({what, value});
    }
    void grow() {
        if (++depth_ > ModRules::kDepth) throw std::string("the calculation is too long");
    }
    void pop() { --depth_; }

    struct Operator { std::string_view text; Do what; };
    void binary(unsigned level) {
        static constexpr std::array<std::array<Operator, 6>, 9> kLevels{{
            {{{"or", Do::either}, {"||", Do::either}}},
            {{{"and", Do::both}, {"&&", Do::both}}},
            {{{"==", Do::equal}, {"!=", Do::unequal}, {"<", Do::less}, {"<=", Do::less_equal}, {">", Do::greater}, {">=", Do::greater_equal}}},
            {{{"|", Do::bit_or}}},
            {{{"^", Do::bit_xor}}},
            {{{"&", Do::bit_and}}},
            {{{"<<", Do::shift_left}, {">>", Do::shift_right}}},
            {{{"+", Do::add}, {"-", Do::subtract}}},
            {{{"*", Do::multiply}, {"/", Do::divide}, {"%", Do::remainder}}},
        }};
        if (level == kLevels.size()) return unary();
        binary(level + 1U);
        for (;;) {
            const auto found = std::ranges::find_if(kLevels[level], [this](const Operator& known) { return !known.text.empty() && known.text == token_; });
            if (found == kLevels[level].end()) return;
            next();
            binary(level + 1U);
            push(found->what);
            pop();
        }
    }
    void unary() {
        const auto what = token_ == "-" ? Do::negate : token_ == "~" ? Do::invert : token_ == "!" || token_ == "not" ? Do::no : Do::number;
        if (what == Do::number) return primary();
        if (++nesting_ > 32U) throw std::string("the calculation is too long");
        next();
        unary();
        --nesting_;
        push(what);
    }
    void primary() {
        if (token_.empty()) throw std::string("the line ends too early");
        if (++nesting_ > 32U) throw std::string("the calculation is too long");
        if (accept("(")) {
            binary(0U);
            expect(")", ")");
        } else if (const auto value = number(token_)) {
            next();
            grow();
            push(Do::number, *value);
        } else {
            const std::string word(name("a number or a name"));
            if (word == "self") {
                if (!in_actor_) throw std::string("self exists only in before, after and skip");
                grow();
                push(Do::self);
            } else if (const auto size = memory(word)) {
                expect("(", "( after the size");
                const auto first = static_cast<std::uint32_t>(rules_.ops_.size());
                binary(0U);
                check_address({first, static_cast<std::uint32_t>(rules_.ops_.size()) - first}, false);
                expect(")", ")");
                push(word == "sbyte" ? Do::signed_byte : word == "sword" ? Do::signed_word
                    : *size == Place::byte ? Do::byte : *size == Place::word ? Do::word : Do::long_word);
            } else if (word == "abs" || word == "random") {
                expect("(", "(");
                binary(0U);
                expect(")", ")");
                push(word == "abs" ? Do::absolute : Do::random);
            } else if (word == "min" || word == "max") {
                expect("(", "(");
                binary(0U);
                expect(",", "a comma");
                binary(0U);
                expect(")", ")");
                push(word == "min" ? Do::smaller : Do::larger);
                pop();
            } else {
                const auto known = rules_.names_.find(word);
                if (known == rules_.names_.end()) throw "unknown name: " + word;
                if (known->second.is_variable) {
                    grow();
                    push(Do::variable, known->second.variable);
                } else {
                    ModRuleParser inner(rules_, known->second.text);
                    inner.in_actor_ = in_actor_;
                    inner.nesting_ = nesting_;
                    inner.depth_ = depth_;
                    inner.binary(0U);
                    if (!inner.token_.empty()) throw "do not understand \"" + std::string(inner.token_) + "\" in " + word;
                    depth_ = inner.depth_;
                }
            }
        }
        --nesting_;
    }
    // An address that is a plain number can be checked now.
    void check_address(const ModRules::Code& code, bool written) const {
        if (code.count != 1U || rules_.ops_[code.first].what != Do::number) return;
        const auto at = rules_.ops_[code.first].value;
        const bool ram = at >= kRam && at < kRamEnd, rom = at < kRam || (at >= 0x200000 && at < kRomEnd);
        if (written && !ram) throw std::string("a rule can only change work RAM, 0x100000 to 0x10FFFF");
        if (!ram && !rom) throw std::string("there is nothing at this address");
    }

    ModRules& rules_;
    std::string_view text_, token_{};
    std::size_t at_ = 0U, depth_ = 0U;
    unsigned nesting_ = 0U;
    bool in_actor_ = false;
};

std::span<const ModRules::KnownName> ModRules::known_names() { return kKnownNames; }

void ModRules::begin_mod() {
    names_.clear();
    for (const auto& known : kKnownNames) names_.emplace(known.name, Alias{.text = std::string(known.meaning)});
}

bool ModRules::takes(std::string_view keyword) {
    constexpr std::array<std::string_view, 7> words{"let", "var", "always", "frame", "before", "after", "skip"};
    return std::ranges::find(words, keyword) != words.end();
}

bool ModRules::add(std::string_view line, std::string& error) {
    const auto ops = ops_.size(), statements = statements_.size(), rules = rules_.size();
    try {
        ModRuleParser(*this, line).line();
    } catch (const std::string& why) {
        error = why;
        ops_.resize(ops);
        statements_.resize(statements);
        rules_.resize(rules);
        return false;
    }
    for_actors_ = std::ranges::any_of(rules_, [](const Rule& rule) { return rule.when != When::frame; });
    return true;
}

void ModRules::keep(std::size_t count) {
    rules_.resize(std::min(count, rules_.size()));
    for_actors_ = std::ranges::any_of(rules_, [](const Rule& rule) { return rule.when != When::frame; });
}

void ModRules::reset() {
    state_.values = first_values_;
    state_.random = 1U;
}

std::int64_t ModRules::evaluate(const Code& code, const Context& context) {
    std::array<std::int64_t, kDepth + 2U> stack{};
    std::size_t top = 0U;       // of the values on the stack
    const auto read = [&context](std::int64_t address, unsigned bytes) {
        std::int64_t value = 0;
        for (unsigned i = 0U; i < bytes; ++i) {
            const auto at = static_cast<std::uint64_t>(address + i);
            const unsigned part = at < context.p1.size() ? context.p1[at] : at >= kRam && at < kRamEnd ? context.ram.bytes[at - kRam]
                : at >= 0x200000U && at - kRam < context.p2.size() ? context.p2[at - kRam] : 0U;
            value = value << 8 | part;
        }
        return value;
    };
    for (std::uint32_t i = 0U; i < code.count; ++i) {
        const auto& op = ops_[code.first + i];
        switch (op.what) {
        case Do::number: stack[top++] = op.value; continue;
        case Do::self: stack[top++] = context.self; continue;
        case Do::variable: stack[top++] = state_.values[static_cast<std::size_t>(op.value)]; continue;
        default: break;
        }
        auto& last = stack[top - 1U];
        switch (op.what) {
        case Do::byte: last = read(last, 1U); continue;
        case Do::word: last = read(last, 2U); continue;
        case Do::long_word: last = static_cast<std::int32_t>(read(last, 4U)); continue;
        case Do::signed_byte: last = static_cast<std::int8_t>(read(last, 1U)); continue;
        case Do::signed_word: last = static_cast<std::int16_t>(read(last, 2U)); continue;
        case Do::random:
            state_.random = state_.random * 1664525U + 1013904223U;
            last = last <= 0 ? 0 : static_cast<std::int64_t>((state_.random >> 8U) % static_cast<std::uint64_t>(last));
            continue;
        case Do::negate: last = -last; continue;
        case Do::invert: last = ~last; continue;
        case Do::no: last = last == 0; continue;
        case Do::absolute: last = last < 0 ? -last : last; continue;
        default: break;
        }
        const auto b = stack[--top];
        auto& a = stack[top - 1U];
        switch (op.what) {
        case Do::add: a += b; break;
        case Do::subtract: a -= b; break;
        case Do::multiply: a = static_cast<std::int64_t>(static_cast<std::uint64_t>(a) * static_cast<std::uint64_t>(b)); break;
        case Do::divide: a = b == 0 ? 0 : a / b; break;
        case Do::remainder: a = b == 0 ? 0 : a % b; break;
        case Do::bit_and: a &= b; break;
        case Do::bit_or: a |= b; break;
        case Do::bit_xor: a ^= b; break;
        case Do::shift_left: a = b < 0 || b > 31 ? 0 : static_cast<std::int64_t>(static_cast<std::uint64_t>(a) << b); break;
        case Do::shift_right: a = b < 0 || b > 31 ? 0 : a >> b; break;
        case Do::equal: a = a == b; break;
        case Do::unequal: a = a != b; break;
        case Do::less: a = a < b; break;
        case Do::less_equal: a = a <= b; break;
        case Do::greater: a = a > b; break;
        case Do::greater_equal: a = a >= b; break;
        case Do::both: a = a != 0 && b != 0; break;
        case Do::either: a = a != 0 || b != 0; break;
        case Do::smaller: a = std::min(a, b); break;
        case Do::larger: a = std::max(a, b); break;
        default: break;
        }
        // Every result fits 32 bits, signed or not, so that nothing can overflow.
        a = a > 0xFFFFFFFFLL || a < -0x80000000LL ? static_cast<std::int32_t>(static_cast<std::uint64_t>(a)) : a;
    }
    return top == 0U ? 0 : stack[top - 1U];
}

bool ModRules::run(const Rule& rule, const Context& context) {
    if (!rule.always && context.ram.bytes[kUserMode] != 2U) return true;
    if (rule.condition.count != 0U && evaluate(rule.condition, context) == 0) return true;
    for (std::uint32_t i = 0U; i < rule.count; ++i) {
        const auto& statement = statements_[rule.first + i];
        if (statement.place == Place::skip) return false;
        const auto value = evaluate(statement.value, context);
        if (statement.place == Place::variable) state_.values[statement.variable] = value;
        else if (statement.place == Place::sound)
            (void)recomp::request_sound(context.ram, static_cast<std::uint16_t>(value), context.bios_d00046);
        else {
            const unsigned bytes = statement.place == Place::byte ? 1U : statement.place == Place::word ? 2U : 4U;
            const auto at = evaluate(statement.address, context);
            if (at < static_cast<std::int64_t>(kRam) || at + bytes > static_cast<std::int64_t>(kRamEnd)) continue;
            for (unsigned part = 0U; part < bytes; ++part)
                context.ram.bytes[static_cast<std::size_t>(at) - kRam + part] = static_cast<std::uint8_t>(value >> (8U * (bytes - 1U - part)));
        }
    }
    return true;
}

void ModRules::run_frame(recomp::CartridgeRam& ram, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2, std::uint8_t bios_d00046) {
    const Context context{ram, p1, p2, 0U, bios_d00046};
    for (const auto& rule : rules_)
        if (rule.when == When::frame) (void)run(rule, context);
}

bool ModRules::run_actor(When when, const recomp::NativeActorCall& call) {
    if (!for_actors_) return true;
    const Context context{call.ram, call.p1_rom, call.p2_rom, call.actor_a6, call.bios_d00046};
    bool goes_on = true;
    for (const auto& rule : rules_)
        if (rule.when == when && (rule.handler == call.handler || rule.handler == 0U)) goes_on = run(rule, context) && goes_on;
    return goes_on;
}

bool ModRules::before_actor(const recomp::NativeActorCall& call) { return run_actor(When::before, call); }
void ModRules::after_actor(const recomp::NativeActorCall& call) { (void)run_actor(When::after, call); }

}  // namespace mslug2::runtime
