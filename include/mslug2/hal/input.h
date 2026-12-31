#pragma once

// HAL: controls, as Neo Geo pad bits. A set bit is a pressed button (the hardware ports are active-low).

#include <array>
#include <cstdint>

namespace mslug2::hal {

inline constexpr std::uint8_t kPadUp = 0x01U;
inline constexpr std::uint8_t kPadDown = 0x02U;
inline constexpr std::uint8_t kPadLeft = 0x04U;
inline constexpr std::uint8_t kPadRight = 0x08U;
inline constexpr std::uint8_t kPadA = 0x10U;   // Metal Slug 2: shoot
inline constexpr std::uint8_t kPadB = 0x20U;   // jump
inline constexpr std::uint8_t kPadC = 0x40U;   // grenade
inline constexpr std::uint8_t kPadD = 0x80U;

inline constexpr std::uint8_t kStart1 = 0x01U;
inline constexpr std::uint8_t kSelect1 = 0x02U;
inline constexpr std::uint8_t kStart2 = 0x04U;
inline constexpr std::uint8_t kSelect2 = 0x08U;
inline constexpr std::uint8_t kCoin1 = 0x10U;   // the coin slot, not a pad button
inline constexpr std::uint8_t kStart3 = 0x20U;  // the game never sees these two: a mod for four players reads them
inline constexpr std::uint8_t kStart4 = 0x40U;

struct PadState {
    std::array<std::uint8_t, 2> pads{};   // players 1 and 2
    std::uint8_t start_select = 0U;
    std::array<std::uint8_t, 2> more_pads{};    // players 3 and 4, of that mod
    friend bool operator==(const PadState&, const PadState&) = default;
};

// A stick is never left and right at once, but keys are. Metal Slug 2 does not expect it: the walk of a player who is a mummy (P1 0x09334A)
// would turn round for ever. Opposite directions cancel each other, as in MAME.
constexpr std::uint8_t without_opposites(std::uint8_t pad) noexcept {
    constexpr std::uint8_t vertical = kPadUp | kPadDown, horizontal = kPadLeft | kPadRight;
    if ((pad & vertical) == vertical) pad = static_cast<std::uint8_t>(pad & ~vertical);
    if ((pad & horizontal) == horizontal) pad = static_cast<std::uint8_t>(pad & ~horizontal);
    return pad;
}

class InputSource {
public:
    virtual ~InputSource() = default;
    // The state of the controls now. Called once per VBlank.
    virtual PadState read() = 0;
};

}  // namespace mslug2::hal
