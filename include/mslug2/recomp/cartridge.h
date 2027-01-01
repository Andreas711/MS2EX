#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace mslug2::recomp {

// The machine's 64 KiB of work RAM. The 68000 sees them again and again in 0x100000..0x1FFFFF, so an index past the end wraps
// round. A list position or a pointer that is out of order therefore never touches memory outside.
struct WorkRam : std::array<std::uint8_t, 0x10000> {
    constexpr std::uint8_t& operator[](std::size_t at) noexcept { return data()[at & 0xFFFFU]; }
    constexpr const std::uint8_t& operator[](std::size_t at) const noexcept { return data()[at & 0xFFFFU]; }
};

// Native representation of the cartridge work RAM bytes used by translated
// routines. Addresses are documented as offsets from 0x100000, not CPU state.
// Which sprites of the game's own list stand in which places of the video chip, and what each of them belongs to. Only for
// renderers that show more pictures than the game draws (runtime/smooth_display.h); no game code reads it.
struct SpriteLog {
    struct Sprite {
        std::uint32_t actor = 0U;       // whose frame drew it; 0: not from the list
        std::uint32_t record = 0U;      // the metasprite's address
        std::int16_t x = 0, y = 0;      // its origin on the screen; y grows upwards
        std::uint16_t number = 0U;      // counts through the list as it was drawn
    };
    // A strip that the game leaves out because it lies beside the picture, for renderers that show more than 320 pixels.
    struct Strip {
        Sprite sprite{};
        std::uint32_t order = 0U;       // what its sprite is sorted by, as in the game's list
        std::uint16_t column = 0U;      // the list's next column when it was left out
        std::uint16_t attribute = 0U, control = 0U, height = 0U, position = 0U;     // as the game's list has them for the others
        std::int16_t x = 0;             // its left edge; `position` has only 9 bits of it
        std::uint32_t tiles = 0U;       // where its tile numbers are
        std::uint16_t behind = 0U;      // the place in the chip that it would be just behind of; kPlaces: in front of all
    };
    static constexpr std::size_t kColumns = 380U, kPlaces = 382U, kStrips = 256U;
    struct Strips {
        std::array<Strip, kStrips> strips{};
        std::size_t count = 0U;
        std::uint16_t sprites = 0U;     // drawn into this list so far, those beside the picture included
    };

    // A column of a scroll plane. Beside the picture the game keeps its tiles and its position up to date but writes no height,
    // which switches it off.
    struct PlaneColumn {
        std::uint16_t full = 0U;        // beside the picture: the chip's word for height and position with the height, else 0
        std::uint16_t written = 0U;     // what the game wrote
        bool used = false;              // by a scroll plane
        std::uint32_t map = 0U;         // the plane's map, and the column of it that belongs here. One that the map does not have
        std::int16_t column = 0;        // is never drawn: the place keeps what it had, 32 columns earlier or of the map before
    };

    void submitted(bool second_list, std::uint32_t first_column, std::uint16_t number, std::uint32_t record, std::int16_t x, std::int16_t y) noexcept {
        if (first_column < kColumns) lists[second_list ? 1U : 0U][first_column] = {actor, record, x, y, number};
    }
    // Whether a strip with this left edge is to be kept although the game leaves it out.
    [[nodiscard]] bool wants(std::int16_t x) const noexcept { return wide() && x > -beside_left - kSpare - 16 && x < 320 + beside_right + kSpare; }
    [[nodiscard]] bool wide() const noexcept { return (beside_left | beside_right) != 0; }
    void left_out(bool second_list, const Strip& strip) noexcept {
        auto& to = left[second_list ? 1U : 0U];
        if (to.count < kStrips) to.strips[to.count++] = strip;
    }
    // The list is empty again.
    void begin_list(bool second_list) noexcept {
        left[second_list ? 1U : 0U].count = 0U;
        left[second_list ? 1U : 0U].sprites = 0U;
    }
    void placed(bool second_list, std::uint32_t first_column, std::uint32_t place) noexcept {
        if (first_column < kColumns && place < kPlaces) places[place] = lists[second_list ? 1U : 0U][first_column];
    }

    std::uint32_t actor = 0U;           // the one whose frame runs
    std::array<std::array<Sprite, kColumns>, 2> lists{};    // by the sprite's first column in either of the two lists
    std::array<Sprite, kPlaces> places{};                   // what the last VBlank placed

    static constexpr int kSpare = 32;   // pixels farther out, for sprites that glide in
    int beside_left = 0, beside_right = 0;      // pixels that can be shown beside the picture; 0: nothing is left out for anybody
    std::array<Strips, 2> left{};       // for either list
    Strips shown{};                     // those that belong to `places`, from back to front
    std::array<PlaneColumn, kPlaces> planes{};      // by their places
};

struct GamePicture;

struct CartridgeRam {
    WorkRam bytes{};
    // 68000 cycles that the routines which count them have taken, along the path that they took. For the original's pace only:
    // no game code reads it, and it wraps.
    std::uint32_t cycles = 0U;
    SpriteLog* sprites = nullptr;       // filled in if somebody wants it
    GamePicture* picture = nullptr;     // the same
};

struct ObjectAllocationInput {
    std::uint32_t d0, d7, handler, parent, free_head, free_next, parent_next;
    std::uint16_t available, parent_priority;
    std::uint8_t parent_field_66;
};
struct ObjectAllocationWrite {
    std::uint32_t address, value;
    std::uint8_t width;
};
struct ObjectAllocationPlan {
    std::uint32_t d0, d7, a0, a1, a5;
    bool carry;
    std::array<ObjectAllocationWrite,10> writes;
    std::uint8_t write_count;
};

// P1 0x0022E4..0x002343. Plans, but does not apply, the bounded allocator
// writes. The caller supplies stable, normalized snapshots of all inputs.
std::optional<ObjectAllocationPlan> plan_object_allocation(ObjectAllocationInput input) noexcept;

// Reads the allocator snapshot and applies the supported plan to work RAM.
// Invalid or overlapping successful-path records leave RAM unchanged.
std::optional<ObjectAllocationPlan> allocate_object_in_work_ram(CartridgeRam& ram,
    std::uint32_t d0, std::uint32_t d7, std::uint32_t handler, std::uint32_t parent) noexcept;

// P1 0x000B96: write 0xFF to cartridge RAM address 0x10F002 and return.
// The 68k condition codes and caller's return address are intentionally not
// represented; callers must not depend on them until they have been traced.
void coin_sound_entry(CartridgeRam& ram) noexcept;

// P1 0x000BA0: return immediately.
void demo_end_entry(CartridgeRam& ram) noexcept;

struct SoundDispatch {
    bool valid;
    std::optional<std::uint8_t> command;
};

// P1 0x002704..0x00274B. The caller supplies the sound-port read and sends
// any returned command to its native audio backend. A pending queue read with
// an index outside 0..31 is rejected without modifying RAM.
SoundDispatch dispatch_sound(CartridgeRam& ram, std::uint8_t sound_status) noexcept;

enum class QueueResult { queued, duplicate, full, invalid_index };

// P1 0x0025DA..0x002623. A queue write index outside 0..31 is rejected
// before any RAM changes. On a full queue, the original still writes the slot.
QueueResult enqueue_sound(CartridgeRam& ram, std::uint8_t command) noexcept;

// P1 0x00259C..0x0025D9, including its calls to enqueue_sound.
void initialize_sound_queue(CartridgeRam& ram) noexcept;

enum class SoundRequestResult { processed, filtered, invalid_index };

// P1 0x002624..0x0026B5. Translate the original request gate and enqueue
// its high and low bytes. The host supplies the byte read at 0xD00046.
// A write index outside 0..31 is rejected before enqueueing either byte.
SoundRequestResult request_sound(CartridgeRam& ram, std::uint16_t request,
                                 std::uint8_t bios_d00046) noexcept;

// P1 0x0026DC..0x002703. Returns the low byte of D0; upper register bits and
// condition codes are deliberately outside this native interface.
std::uint8_t poll_sound_status(CartridgeRam& ram) noexcept;

// P1 0x000A3C..0x000AC9 and helper 0x000A14..0x000A3B.
// Returns false without modifying RAM if a credit selected for debit is not
// valid packed BCD. CPU flags and register effects are not represented.
bool player_start_entry(CartridgeRam& ram) noexcept;

// P1 0x000ACA..0x000AF9. Returns the pending-player byte read into D0.
std::uint8_t commit_pending_players(CartridgeRam& ram) noexcept;

// P1 0x000AFA..0x000B53. Returns the original routine's carry condition.
bool players_active_or_pending(CartridgeRam& ram) noexcept;

// P1 0x000B86..0x000B95. Queue player bits and set the original mode byte.
void request_players(CartridgeRam& ram, std::uint8_t player_mask) noexcept;

// P1 0x0013FA..0x001403 and 0x001404..0x001427, respectively.
void initialize_user_flag(CartridgeRam& ram) noexcept;
void initialize_frame_scheduler(CartridgeRam& ram) noexcept;

} // namespace mslug2::recomp
