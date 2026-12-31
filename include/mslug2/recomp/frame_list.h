#pragma once

// The lists that translated code builds on its way through a frame, mostly writes to the display chip that its caller takes
// over. They are std::vectors whose memory is kept when they end and handed to the next one of about that size. So the frame path
// asks nothing of the heap once the game has been through such a frame.

#include <cstddef>
#include <string>
#include <vector>

namespace mslug2::recomp {

// One store for each thread. Sizes are powers of two.
class FrameStore {
public:
    static void* take(std::size_t bytes);
    static void give(void* block, std::size_t bytes) noexcept;
    // What this thread's store has asked of the heap so far.
    static std::size_t held() noexcept;
};

template <typename T>
struct FrameAllocator {
    using value_type = T;
    static_assert(alignof(T) <= alignof(std::max_align_t));
    FrameAllocator() = default;
    template <typename U>
    FrameAllocator(const FrameAllocator<U>&) noexcept {}
    T* allocate(std::size_t count) { return static_cast<T*>(FrameStore::take(count * sizeof(T))); }
    void deallocate(T* block, std::size_t count) noexcept { FrameStore::give(block, count * sizeof(T)); }
    template <typename U>
    friend bool operator==(const FrameAllocator&, const FrameAllocator<U>&) noexcept { return true; }
};

template <typename T>
using FrameList = std::vector<T, FrameAllocator<T>>;
using FrameText = std::basic_string<char, std::char_traits<char>, FrameAllocator<char>>;

}  // namespace mslug2::recomp
