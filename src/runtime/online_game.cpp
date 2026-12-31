#include "mslug2/runtime/online_game.h"

#include "mslug2/video/lspc.h"

#include <algorithm>
#include <cmath>

namespace mslug2::runtime {

namespace {

constexpr std::uint32_t kMagic = 0x4E4F324DU;       // "M2ON"
constexpr std::uint8_t kVersion = 2U;               // of the packets and of everything that both machines must do alike; 1: up to 0.3.0
enum Type : std::uint8_t { kHello = 1U, kWelcome, kRefused, kReady, kInput, kBye };

constexpr std::uint64_t kSecond = 1000000000U;
constexpr std::uint64_t kAskAgain = kSecond / 5U, kNoAnswer = 20U * kSecond, kGone = 10U * kSecond;
constexpr double kPeriodNs = 1e9 / video::kFrameRateHz;
constexpr std::uint32_t kMostInputs = 64U;          // in a packet
// How a machine that is ahead waits for the other one, as shares of a period: at once for each period that it is ahead, and what it
// learns in every period, for one that is slower all the time, because it has too much to do or shows its pictures late. It forgets
// that again, or two equal ones would teach each other to be slow.
constexpr double kWaitAtOnce = 0.02, kLearn = 0.00005, kForget = 0.0005, kMostLearned = 0.15, kMostAhead = 4.0;

class Writer {
public:
    explicit Writer(Type type, std::uint64_t session) {
        put(kMagic, 4U);
        put(kVersion, 1U);
        put(type, 1U);
        put(session, 8U);
    }
    void put(std::uint64_t value, std::size_t bytes) {
        for (std::size_t i = 0U; i < bytes && size_ < data_.size(); ++i) data_[size_++] = static_cast<std::uint8_t>(value >> (8U * i));
    }
    [[nodiscard]] std::span<const std::uint8_t> packet() const { return std::span(data_).first(size_); }

private:
    std::array<std::uint8_t, hal::Datagrams::kLargest> data_{};
    std::size_t size_ = 0U;
};

// Reads zeros behind the end, and remembers that it did.
class Reader {
public:
    explicit Reader(std::span<const std::uint8_t> data) : data_(data) {}
    std::uint64_t get(std::size_t bytes) {
        std::uint64_t value = 0U;
        for (std::size_t i = 0U; i < bytes; ++i) {
            if (at_ == data_.size()) { good_ = false; return 0U; }
            value |= static_cast<std::uint64_t>(data_[at_++]) << (8U * i);
        }
        return value;
    }
    [[nodiscard]] bool complete() const { return good_ && at_ == data_.size(); }
    [[nodiscard]] bool good() const { return good_; }

private:
    std::span<const std::uint8_t> data_;
    std::size_t at_ = 0U;
    bool good_ = true;
};

}  // namespace

void OnlineGame::host(const OnlineTerms& terms, std::uint64_t secret, unsigned delay) {
    terms_ = terms;
    their_time_ = 0U;
    session_ = secret;
    wanted_delay_ = delay;
    state_ = State::waiting;
    refusal_ = Refusal::none;
}

void OnlineGame::join(std::uint64_t secret) {
    nonce_ = secret;
    session_ = 0U;
    welcomed_ = false;
    state_ = State::joining;
    refusal_ = Refusal::none;
    began_ns_ = sent_ns_ = 0U;
}

void OnlineGame::begin(unsigned player, unsigned delay, std::uint64_t now_ns) {
    player_ = player;
    delay_ = delay;
    state_ = State::playing;
    heard_ns_ = now_ns;
    acknowledged_ = 0U;
    ahead_ = their_ahead_ = learned_ = 0.0;
    drifted_ = false;
    rollback_.begin(player, delay);
}

bool OnlineGame::exchange(std::uint64_t now_ns) {
    std::array<std::uint8_t, hal::Datagrams::kLargest> packet;
    bool begins = false;
    // Whoever floods this machine does not stop it.
    for (int i = 0; i < 64; ++i) {
        const auto size = link_.receive(packet);
        if (size == 0U) break;
        take(std::span(packet).first(size), now_ns, begins);
    }
    if (state_ == State::joining) {
        if (began_ns_ == 0U) began_ns_ = now_ns;
        if (now_ns - began_ns_ > kNoAnswer) {
            state_ = State::refused;
            refusal_ = Refusal::no_answer;
        } else if (sent_ns_ == 0U || now_ns - sent_ns_ >= kAskAgain) {
            sent_ns_ = now_ns;
            Writer out(welcomed_ ? kReady : kHello, session_);
            out.put(welcomed_ ? their_time_ + (now_ns - their_time_came_ns_) : nonce_, 8U);
            if (!welcomed_) out.put(fingerprint_, 8U);
            link_.send(out.packet());
        }
    }
    if (state_ == State::playing && now_ns > heard_ns_ && now_ns - heard_ns_ > kGone) {
        state_ = State::left;
        rollback_.other_left();
    }
    return begins;
}

void OnlineGame::take(std::span<const std::uint8_t> packet, std::uint64_t now_ns, bool& begins) {
    Reader in(packet);
    if (in.get(4U) != kMagic) return;
    const auto version = in.get(1U);
    const auto type = in.get(1U);
    const auto session = in.get(8U);
    if (!in.good()) return;

    if (type == kHello && state_ == State::waiting) {
        const auto nonce = in.get(8U), fingerprint = in.get(8U);
        if (!in.good()) return;
        const auto problem = version != kVersion ? Refusal::other_version : fingerprint != fingerprint_ ? Refusal::other_game : Refusal::none;
        Writer out(problem == Refusal::none ? kWelcome : kRefused, session_);
        out.put(nonce, 8U);
        if (problem != Refusal::none) {
            out.put(static_cast<std::uint8_t>(problem), 1U);
        } else {
            out.put(terms_.start, 1U);
            out.put(terms_.slowdown ? 1U : 0U, 1U);
            for (const auto byte : terms_.settings) out.put(byte, 1U);
            out.put(now_ns, 8U);
        }
        link_.send(out.packet());
        return;
    }
    if (type == kRefused && state_ == State::joining && !welcomed_) {
        const auto nonce = in.get(8U), reason = in.get(1U);
        if (!in.complete() || nonce != nonce_) return;
        state_ = State::refused;
        refusal_ = reason == static_cast<std::uint8_t>(Refusal::other_version) ? Refusal::other_version : Refusal::other_game;
        return;
    }
    if (version != kVersion) return;
    if (type == kWelcome && state_ == State::joining && !welcomed_) {
        OnlineTerms terms;
        const auto nonce = in.get(8U);
        terms.start = static_cast<std::uint8_t>(in.get(1U));
        terms.slowdown = in.get(1U) != 0U;
        for (auto& byte : terms.settings) byte = static_cast<std::uint8_t>(in.get(1U));
        const auto their_time = in.get(8U);
        if (!in.complete() || nonce != nonce_) return;
        terms_ = terms;
        session_ = session;
        their_time_ = their_time;
        their_time_came_ns_ = now_ns;
        welcomed_ = true;
        sent_ns_ = 0U;      // answer at once
        return;
    }
    if (session != session_) return;
    if (type == kReady && state_ == State::waiting) {
        const auto own_time = in.get(8U);
        if (!in.complete() || own_time > now_ns) return;
        link_.accept();
        ping_ns_ = static_cast<double>(now_ns - own_time);
        // Three periods of the way are guessed and corrected; what it takes beyond that is waited for, up to 70 ms.
        const auto way = static_cast<int>(ping_ns_ / 2.0 / kPeriodNs + 0.5);
        begin(0U, wanted_delay_ != 0U ? wanted_delay_ : static_cast<unsigned>(std::clamp(way - 3, 1, 4)), now_ns);
        begins = true;
        return;
    }
    if (type == kBye && state_ == State::playing) {
        state_ = State::left;
        rollback_.other_left();
        return;
    }
    if (type != kInput) return;

    const auto delay = static_cast<unsigned>(in.get(1U));
    const auto their_now = static_cast<std::uint32_t>(in.get(4U));
    const auto their_ahead = static_cast<std::int16_t>(in.get(2U));
    const auto known = static_cast<std::uint32_t>(in.get(4U));
    Rollback::Check check;
    check.period = static_cast<std::uint32_t>(in.get(4U));
    check.sum = static_cast<std::uint32_t>(in.get(4U));
    const auto their_time = in.get(8U), own_time = in.get(8U);
    const auto first = static_cast<std::uint32_t>(in.get(4U));
    const auto count = static_cast<std::uint32_t>(in.get(1U));
    if (!in.good() || count > kMostInputs || packet.size() != 54U + 2U * count) return;
    if (state_ == State::joining && welcomed_) {
        begin(1U, std::min<unsigned>(delay, Rollback::kGuesses), now_ns);
        begins = true;
    }
    if (state_ != State::playing) return;
    heard_ns_ = now_ns;
    for (std::uint32_t i = 0U; i < count; ++i) {
        PlayerInput input;
        input.pad = static_cast<std::uint8_t>(in.get(1U));
        input.buttons = static_cast<std::uint8_t>(in.get(1U));
        if (!rollback_.other_pressed(first + i, input)) break;
    }
    if (known > acknowledged_ && known <= rollback_.own_end()) acknowledged_ = known;
    drifted_ = drifted_ || !rollback_.agrees(check);
    their_time_ = their_time;
    their_time_came_ns_ = now_ns;
    their_ahead_ = static_cast<double>(their_ahead) / 256.0;
    ahead_ += (static_cast<double>(static_cast<std::int32_t>(rollback_.now() - their_now)) - ahead_) / 16.0;
    if (own_time != 0U && own_time <= now_ns) ping_ns_ += (static_cast<double>(now_ns - own_time) - ping_ns_) / 16.0;
}

void OnlineGame::send_input(std::uint64_t now_ns) {
    Writer out(kInput, session_);
    const auto count = std::min(rollback_.own_end() - acknowledged_, kMostInputs);
    out.put(delay_, 1U);
    out.put(rollback_.now(), 4U);
    out.put(static_cast<std::uint16_t>(static_cast<std::int16_t>(std::clamp(ahead_, -100.0, 100.0) * 256.0)), 2U);
    out.put(rollback_.other_end(), 4U);
    out.put(rollback_.check().period, 4U);
    out.put(rollback_.check().sum, 4U);
    out.put(now_ns, 8U);
    out.put(player_ == 0U && their_time_ == 0U ? 0U : their_time_ + (now_ns - their_time_came_ns_), 8U);     // without the time it lay here
    out.put(acknowledged_, 4U);
    out.put(count, 1U);
    for (std::uint32_t i = 0U; i < count; ++i) {
        const auto& input = rollback_.own(acknowledged_ + i);
        out.put(input.pad, 1U);
        out.put(input.buttons, 1U);
    }
    link_.send(out.packet());
}

bool OnlineGame::run_period(std::uint64_t now_ns, const hal::PadState& local) {
    if (state_ != State::playing && state_ != State::left) return false;
    rollback_.press(one_player(local));
    if (state_ == State::playing) {
        send_input(now_ns);
        learned_ = std::clamp(learned_ * (1.0 - kForget) + kLearn * lead(), 0.0, kMostLearned);
    }
    if (!rollback_.can_run()) return false;
    rollback_.run();
    return true;
}

double OnlineGame::lead() const {
    // Both hear each other with the same lag, which cancels out.
    return std::clamp((ahead_ - their_ahead_) / 2.0, -kMostAhead, kMostAhead);
}

std::uint64_t OnlineGame::slow_down_ns() const {
    if (state_ != State::playing) return 0U;
    const double ahead = lead(), share = learned_ + (ahead < 0.25 ? 0.0 : ahead * kWaitAtOnce);
    return static_cast<std::uint64_t>(share * kPeriodNs);
}

void OnlineGame::leave() {
    if (state_ == State::playing) {
        for (int i = 0; i < 3; ++i) link_.send(Writer(kBye, session_).packet());
        rollback_.other_left();
    }
    state_ = State::idle;
}

}  // namespace mslug2::runtime
