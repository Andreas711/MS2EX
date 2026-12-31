#include "mslug2/runtime/zip_file.h"

#include "mslug2/recomp/rom_identity.h"

#include <algorithm>
#include <array>
#include <utility>

namespace mslug2::runtime {

namespace {

using Bytes = std::span<const std::uint8_t>;

std::uint16_t word(Bytes data, std::size_t at) { return static_cast<std::uint16_t>(data[at] | data[at + 1U] << 8U); }
std::uint32_t long_word(Bytes data, std::size_t at) { return word(data, at) | std::uint32_t{word(data, at + 2U)} << 16U; }

// The packed data bit by bit, lowest first. Behind the end there are zeros.
class Bits {
public:
    explicit Bits(Bytes data) : data_(data) {}
    unsigned peek(unsigned count) {
        for (; held_ <= 56U; held_ += 8U, ++at_)
            if (at_ < data_.size()) buffer_ |= std::uint64_t{data_[at_]} << held_;
        return static_cast<unsigned>(buffer_ & ((std::uint64_t{1} << count) - 1U));
    }
    void skip(unsigned count) { buffer_ >>= count; held_ -= count; }
    unsigned take(unsigned count) {
        const auto value = peek(count);
        skip(count);
        return value;
    }
    void to_next_byte() { skip(held_ % 8U); }
    [[nodiscard]] bool past_end() const { return at_ * 8U - held_ > data_.size() * 8U; }

private:
    Bytes data_;
    std::size_t at_ = 0U;
    std::uint64_t buffer_ = 0U;
    unsigned held_ = 0U;
};

// One of deflate's two codes: as many of the next bits as its longest code has give the symbol and the length of its code.
class Code {
public:
    bool build(Bytes lengths) {
        std::array<unsigned, kLongest + 1U> count{}, next{};
        for (const auto length : lengths) ++count[length];
        count[0] = 0U;
        longest_ = 0U;
        int free = 1;
        for (unsigned length = 1U; length <= kLongest; ++length) {
            free = free * 2 - static_cast<int>(count[length]);
            if (free < 0) return false;
            next[length] = (next[length - 1U] + count[length - 1U]) << 1U;
            if (count[length] != 0U) longest_ = length;
        }
        table_.assign(std::size_t{1} << longest_, 0U);      // 0: not a code
        for (std::size_t symbol = 0U; symbol < lengths.size(); ++symbol) {
            const unsigned length = lengths[symbol];
            if (length == 0U) continue;
            const unsigned code = next[length]++;
            std::size_t reversed = 0U;
            for (unsigned bit = 0U; bit < length; ++bit) reversed |= static_cast<std::size_t>(code >> bit & 1U) << (length - 1U - bit);
            for (auto at = reversed; at < table_.size(); at += std::size_t{1} << length) table_[at] = static_cast<std::uint16_t>(symbol << 4U | length);
        }
        return true;
    }
    // The next symbol, or -1.
    int read(Bits& bits) const {
        const auto found = table_[bits.peek(longest_)];
        bits.skip(found & 15U);
        return found != 0U ? found >> 4U : -1;
    }

private:
    static constexpr unsigned kLongest = 15U;
    unsigned longest_ = 0U;
    std::vector<std::uint16_t> table_;
};

// The two codes of a block that brings its own.
bool read_codes(Bits& bits, Code& symbols, Code& distances) {
    constexpr std::array<std::uint8_t, 19> kOrder{16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    const std::size_t symbol_count = bits.take(5U) + 257U, distance_count = bits.take(5U) + 1U, length_count = bits.take(4U) + 4U;
    std::array<std::uint8_t, 19> order{};
    for (std::size_t i = 0U; i < length_count; ++i) order[kOrder[i]] = static_cast<std::uint8_t>(bits.take(3U));
    Code lengths_code;
    if (symbol_count > 286U || distance_count > 30U || !lengths_code.build(order)) return false;
    std::array<std::uint8_t, 320> lengths{};
    const auto all = symbol_count + distance_count;
    for (std::size_t at = 0U; at < all;) {
        const int symbol = lengths_code.read(bits);
        if (symbol < 0 || bits.past_end() || (symbol == 16 && at == 0U)) return false;
        if (symbol < 16) {
            lengths[at++] = static_cast<std::uint8_t>(symbol);
            continue;
        }
        const auto value = symbol == 16 ? lengths[at - 1U] : std::uint8_t{0};
        const std::size_t repeat = symbol == 16 ? 3U + bits.take(2U) : symbol == 17 ? 3U + bits.take(3U) : 11U + bits.take(7U);
        if (repeat > all - at) return false;
        std::fill_n(lengths.begin() + static_cast<std::ptrdiff_t>(at), repeat, value);
        at += repeat;
    }
    return symbols.build(std::span(lengths).first(symbol_count)) && distances.build(std::span(lengths).subspan(symbol_count, distance_count));
}

void usual_codes(Code& symbols, Code& distances) {
    std::array<std::uint8_t, 288> lengths{};
    for (std::size_t i = 0U; i < lengths.size(); ++i) lengths[i] = i < 144U ? 8U : i < 256U ? 9U : i < 280U ? 7U : 8U;
    std::array<std::uint8_t, 30> same{};
    same.fill(5U);
    (void)symbols.build(lengths);
    (void)distances.build(same);
}

// `at`: how much of `out` has been written.
bool read_block(Bits& bits, const Code& symbols, const Code& distances, std::vector<std::uint8_t>& out, std::size_t& at) {
    for (;;) {
        const int symbol = symbols.read(bits);
        if (symbol < 0 || symbol > 285 || bits.past_end()) return false;
        if (symbol == 256) return true;
        if (symbol < 256) {
            if (at == out.size()) return false;
            out[at++] = static_cast<std::uint8_t>(symbol);
            continue;
        }
        // Repeats something: every four lengths, and every two distances, there is one more bit for the exact value.
        const auto l = static_cast<unsigned>(symbol) - 257U;
        std::size_t length = 258U;
        if (l < 8U) length = l + 3U;
        else if (l < 28U) length = ((4U + l % 4U) << (l / 4U - 1U)) + 3U + bits.take(l / 4U - 1U);
        const int code = distances.read(bits);
        if (code < 0 || code > 29) return false;
        const auto d = static_cast<unsigned>(code);
        const std::size_t distance = d < 4U ? d + 1U : ((2U + d % 2U) << (d / 2U - 1U)) + 1U + bits.take(d / 2U - 1U);
        if (distance > at || length > out.size() - at) return false;
        for (const auto end = at + length; at < end; ++at) out[at] = out[at - distance];
    }
}

}  // namespace

std::vector<std::uint8_t> inflate(Bytes packed, std::size_t size) {
    // Two bits give 258 bytes at most. A damaged archive can promise anything.
    if (size / 1032U > packed.size()) return {};
    std::vector<std::uint8_t> out(size);
    std::size_t at = 0U;
    Bits bits(packed);
    Code symbols, distances;
    for (bool last = false; !last;) {
        last = bits.take(1U) != 0U;
        const auto kind = bits.take(2U);
        if (kind == 0U) {
            bits.to_next_byte();
            const auto length = bits.take(16U), check = bits.take(16U);
            if ((length ^ check) != 0xFFFFU || length > size - at) return {};
            for (unsigned i = 0U; i < length; ++i) out[at++] = static_cast<std::uint8_t>(bits.take(8U));
        } else {
            if (kind == 1U) usual_codes(symbols, distances);
            else if (kind != 2U || !read_codes(bits, symbols, distances)) return {};
            if (!read_block(bits, symbols, distances, out, at)) return {};
        }
        if (bits.past_end()) return {};
    }
    if (at != size) out.clear();
    return out;
}

bool ZipFile::open(std::vector<std::uint8_t> data) {
    constexpr std::size_t kEnd = 22U, kLongestComment = 0xFFFFU, kDirectory = 46U;
    data_ = std::move(data);
    entries_.clear();
    const Bytes all(data_);
    if (all.size() < kEnd) return false;
    // The end's record is the last thing in the file, but for a comment.
    std::size_t end = all.size() - kEnd;
    const std::size_t first = end > kLongestComment ? end - kLongestComment : 0U;
    while (long_word(all, end) != 0x06054B50U) {
        if (end == first) return false;
        --end;
    }
    const std::size_t count = word(all, end + 10U);
    std::size_t at = long_word(all, end + 16U);
    for (std::size_t i = 0U; i < count; ++i) {
        if (at > all.size() || all.size() - at < kDirectory || long_word(all, at) != 0x02014B50U) return false;
        const std::size_t name = word(all, at + 28U), rest = std::size_t{word(all, at + 30U)} + word(all, at + 32U);
        if (all.size() - at - kDirectory < name) return false;
        entries_.push_back({std::string(reinterpret_cast<const char*>(all.data() + at + kDirectory), name), long_word(all, at + 16U), long_word(all, at + 20U),
                            long_word(all, at + 24U), long_word(all, at + 42U), word(all, at + 10U), word(all, at + 8U)});
        at += kDirectory + name + rest;
    }
    return true;
}

std::vector<std::uint8_t> ZipFile::read(const Entry& entry) const {
    constexpr std::size_t kHeader = 30U;
    const Bytes all(data_);
    if ((entry.flags & 1U) != 0U || entry.at > all.size() || all.size() - entry.at < kHeader || long_word(all, entry.at) != 0x04034B50U) return {};
    const std::size_t begin = std::size_t{entry.at} + kHeader + word(all, entry.at + 26U) + word(all, entry.at + 28U);
    if (begin > all.size() || all.size() - begin < entry.packed) return {};
    const auto packed = all.subspan(begin, entry.packed);
    std::vector<std::uint8_t> out;
    if (entry.method == 0U && entry.packed == entry.size) out.assign(packed.begin(), packed.end());
    else if (entry.method == 8U) out = inflate(packed, entry.size);
    if (out.size() != entry.size || recomp::crc32(out) != entry.crc) out.clear();
    return out;
}

}  // namespace mslug2::runtime
