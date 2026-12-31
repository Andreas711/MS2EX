#include "mslug2/recomp/frame_list.h"

#include <array>
#include <bit>
#include <new>

namespace mslug2::recomp {

namespace {

constexpr std::size_t kSmallest = 64U, kSizes = 14U;     // 64 bytes to 512 KiB

struct Free {
    Free* next;
};

struct Store {
    std::array<Free*, kSizes> free{};
    std::size_t held = 0U;
    ~Store() {
        for (auto* block : free)
            while (block != nullptr) {
                auto* const next = block->next;
                ::operator delete(block);
                block = next;
            }
    }
};

thread_local Store store;

// 0 for up to 64 bytes, 1 for up to 128 and so on.
constexpr std::size_t size_of(std::size_t bytes) { return bytes <= kSmallest ? 0U : static_cast<std::size_t>(std::bit_width((bytes - 1U) / kSmallest)); }

static_assert(size_of(64U) == 0U && size_of(65U) == 1U && size_of(128U) == 1U && size_of(129U) == 2U && size_of(kSmallest << (kSizes - 1U)) == kSizes - 1U);

}  // namespace

void* FrameStore::take(std::size_t bytes) {
    const auto size = size_of(bytes);
    if (size >= kSizes) return ::operator new(bytes);
    if (auto* const block = store.free[size]; block != nullptr) {
        store.free[size] = block->next;
        return block;
    }
    void* const block = ::operator new(kSmallest << size);
    store.held += kSmallest << size;
    return block;
}

void FrameStore::give(void* block, std::size_t bytes) noexcept {
    const auto size = size_of(bytes);
    if (size >= kSizes) {
        ::operator delete(block);
        return;
    }
    store.free[size] = ::new (block) Free{store.free[size]};
}

std::size_t FrameStore::held() noexcept { return store.held; }

}  // namespace mslug2::recomp
