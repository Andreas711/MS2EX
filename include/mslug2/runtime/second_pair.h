#pragma once

// Players 3 and 4, a mod (docs/modding.md, "Four players"). The game knows two players: their actors and directors lie at fixed
// addresses, and what belongs to a player (weapon, score, controls, vehicle) lies in pairs of fixed variables. The second pair has
// the same set of its own. While one of its actors runs, the two sets have changed places, so that the original code plays for
// players 3 and 4 as it does for 1 and 2: joining, the choice of a soldier, lives, continuing and the display of all that included.
//
// Actors that belong to nobody (enemies, items, scenery) run for the pair that is nearer. What the game does to all of its players
// at once (the controls, the end of a mission, scenes in which they walk by themselves) runs once more on a copy of work RAM with the
// other pair in place, and only that pair's part of the outcome is kept.
//
// Without this class nothing of it happens: the core only asks NativeActorHost::runner, which is null.

#include "mslug2/hal/input.h"
#include "mslug2/recomp/stage_data.h"
#include "mslug2/runtime/bios_system_io.h"
#include "mslug2/runtime/mod_rules.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace mslug2::runtime {

class SecondPair final : public recomp::NativeActorRunner {
public:
    static constexpr std::size_t kActors = 112U;        // slots of the object pool, the eight fixed ones included
    static constexpr std::size_t kVariableBytes = 232U; // what belongs to a pair besides its four actors
    static constexpr std::size_t kDisplayRows = 7U, kDisplayCells = 40U * kDisplayRows;
    enum class Owner : std::uint8_t { nobody, first, second };

    // Everything that changes during play, for snapshots.
    struct State {
        bool here = false;                              // its directors and players have places in the object list
        std::uint8_t waiting = 0U;                      // bit n: player 3 + n has paid and joins as soon as it is
        std::uint8_t start_held = 0U;
        std::uint32_t frames = 0U;
        std::array<std::uint32_t, 4> places{};          // the directors and the players
        std::array<Owner, kActors> owners{};            // of every actor
        std::array<Owner, kActors> leanings{};          // the pair for which an actor of nobody ran last
        std::array<std::uint8_t, kVariableBytes> variables{};
        std::array<std::uint16_t, 2> labels{};          // where "3UP" and "4UP" stand over a soldier who has just come, in VRAM
        std::array<std::uint32_t, 2> labelled{};        // and the frame that put them there last
        Owner tally = Owner::nobody;                    // whose prisoners are being counted after a mission
        std::array<std::uint16_t, kDisplayCells> display{};     // this pair's lines of the display; 0: not written yet
        ModRules::State rules{};                        // the variables of rule mods for this pair
    };
    [[nodiscard]] const State& state() const { return state_; }
    void restore(const State& from) { state_ = from; }
    // At power-on.
    void reset(const ModRules* rules);

    // The Start buttons of players 3 and 4, once per display period after SYSTEM_IO.
    void press_start(recomp::CartridgeRam& ram, BiosCoins& coins, const hal::PadState& input);
    // Before a game frame, after the rules of the first pair.
    void begin_frame(recomp::CartridgeRam& ram, std::span<const std::uint8_t> p1, std::span<const std::uint8_t> p2,
                     const hal::PadState& input, ModRules* rules, std::uint8_t bios_d00046);
    recomp::NativeActorDispatchResult run_actor(recomp::CartridgeRam& ram, std::span<const std::uint8_t> p1_rom,
        std::span<const std::uint8_t> p2_rom, std::uint32_t actor_a6, const recomp::NativeActorHost& host) override;

    // The actor of player 3 (0) or 4 (1); 0 while there is none.
    [[nodiscard]] std::uint32_t player(unsigned which) const { return state_.here ? state_.places[2U + (which & 1U)] : 0U; }
    // One of this pair's variables, by the address that the game knows it by.
    [[nodiscard]] std::uint8_t variable(std::uint32_t address) const;

private:
    struct Watch;       // what tells that something was done to all players at once
    void change_places(recomp::CartridgeRam& ram, std::span<std::uint8_t, kVariableBytes> variables) const;
    [[nodiscard]] std::uint32_t partner(std::uint32_t address) const;
    [[nodiscard]] Watch watch(const recomp::CartridgeRam& ram, Owner pair) const;
    [[nodiscard]] bool still_here(const recomp::CartridgeRam& ram) const;
    bool settle(recomp::CartridgeRam& ram);
    [[nodiscard]] Owner vehicle_of(const recomp::CartridgeRam& ram, std::uint32_t actor) const;
    [[nodiscard]] Owner nearer(const recomp::CartridgeRam& ram, std::uint32_t actor, std::size_t slot);
    [[nodiscard]] Owner leading(const recomp::CartridgeRam& ram) const;
    [[nodiscard]] bool plays(const recomp::CartridgeRam& ram, Owner pair) const;
    [[nodiscard]] bool see_players(const recomp::CartridgeRam& ram, recomp::StageCameraPlayers& out) const;
    void repeat_for(recomp::CartridgeRam& ram, Owner other, std::span<const std::uint8_t> p1_rom, std::span<const std::uint8_t> p2_rom,
                    std::uint32_t actor, const recomp::NativeActorHost& host);
    void move_display(recomp::NativeActorDispatchResult& result);
    void show_display(recomp::NativeActorDispatchResult& result, bool shown) const;
    void label(recomp::NativeActorDispatchResult& result, unsigned which, int x, int y);

    State state_{};
    ModRules* rules_ = nullptr;
    recomp::CartridgeRam before_{}, copy_{};
};

}  // namespace mslug2::runtime
