#pragma once

#include <g2t/core/asset_id.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>

#include <array>
#include <optional>
#include <string_view>

namespace g2t::world {

// The power-ups (C25): written `*` in a segment's cell, a place where the
// author knows the way is safe (decision 2). The world lights some of those
// places as the game goes, to keep a frequency in seconds of flight
// (decision 3, PowerUpSettings), and draws which power-up each lit one
// holds from the seed, never the same twice in a row. A place not lit holds
// nothing: a power-up never shows anywhere else. The rules take them and
// time their effects (rules::PowerUpRules), the view draws them.

// The five power-ups (decision 4). Their order is the HUD's and the
// tables' (durations, colours).
enum class PowerUp : u8 {
    Afterburner, // the plane climbs over everything, flies by itself (T5)
    Magnet,      // the three lanes' coins fly to the plane
    Double,      // the score's multiplier doubled
    SuperJump,   // higher, longer jumps: the roofs in reach
    Shield,      // one shock absorbed
};

inline constexpr usize kPowerUpCount = 5;

// A set of power-ups: a bit each.
using PowerUps = u8;

[[nodiscard]] constexpr PowerUps power_up_bit(PowerUp power_up) noexcept {
    return static_cast<PowerUps>(1u << static_cast<u32>(power_up));
}

inline constexpr PowerUps kAllPowerUps = (1u << kPowerUpCount) - 1;

// Their names in data and options: "afterburner", "magnet", "double",
// "super-jump", "shield".
[[nodiscard]] std::string_view       name(PowerUp power_up) noexcept;
[[nodiscard]] std::optional<PowerUp> parse_power_up(std::string_view name) noexcept;

// Their models (T1, tools/assets/models.mjs), standing on y = 0: drawn by
// their centre. The ring around each is one model for all.
[[nodiscard]] AssetId    power_up_model(PowerUp power_up) noexcept;
inline constexpr AssetId kPowerUpHalo = asset_id("pickup.halo");

// How the world lights its power-up places (decision 3): measured in
// seconds of planned flight since the world's reset (the speed goes from
// 150 to 275 m/s: metres would not keep a pace). The first place reached
// after `first`, then the first after a gap drawn in [gap_min, gap_max]
// (seeded), each: the gap between two is that, plus the wait for the next
// place written in the segments. The game's values are in
// assets/world/difficulty.json (`powerUps`); world-check reports what they
// give (C25 T2: the first at about 20 s, then one every 39 s on average).
struct PowerUpSettings {
    Seconds first   = 8.0;
    Seconds gap_min = 22.0;
    Seconds gap_max = 34.0;
    // The power-ups drawn. The afterburner comes with its own task (C25
    // T5): until then, the world never lights one.
    PowerUps kinds = kAllPowerUps & static_cast<PowerUps>(~power_up_bit(PowerUp::Afterburner));
};

// A place for a power-up in a placed block: where the plane's centre passes
// to take it (its lane, at the riding height over the surface), lit or not.
struct PowerUpSpot {
    Vec3d   centre;
    PowerUp kind = PowerUp::Magnet; // meaningful when lit
    bool    lit  = false;
    u8      lane = 0;
    u16     row  = 0;   // the block's row of the cell
    Seconds time = 0.0; // planned, since the world's reset
};

// A power-up of a placed block: the block's rank, its index in the block.
struct PowerUpRef {
    u64 block = 0;
    u16 index = 0;

    friend constexpr bool operator==(const PowerUpRef&, const PowerUpRef&) noexcept = default;
};

// The power-ups taken in a game: the last ones, with the time they were
// taken (the view pops them) and what they were. A lit place comes every
// 20 s or more, and the world's ring covers a few seconds: a handful is
// plenty to tell a taken one from one to draw. Trivially copyable: part of
// the rules' state.
class TakenPowerUps {
public:
    static constexpr usize kKept = 8;

    struct Taking {
        PowerUpRef power_up;
        PowerUp    kind = PowerUp::Magnet;
        Seconds    time = 0.0; // the simulation's play time
    };

    [[nodiscard]] bool contains(PowerUpRef power_up) const noexcept;
    void               take(PowerUpRef power_up, PowerUp kind, Seconds time) noexcept;
    void               clear() noexcept { *this = {}; }

    // The last ones taken, oldest first (`visit(const Taking&)`).
    template <typename Visit>
    void for_each_recent(const Visit& visit) const {
        const u32 count = count_ < kKept ? count_ : static_cast<u32>(kKept);
        for (u32 i = count_ - count; i < count_; ++i) {
            visit(takings_.at(i % kKept));
        }
    }

private:
    std::array<Taking, kKept> takings_{};
    u32                       count_ = 0; // ever, this game
};

} // namespace g2t::world
