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
// give (C25 T6: the first at about 8 s, then one every 22 to 23 s on
// average, 9 in 10 within 32 s: the wait for the next place adds about 7 s
// to the gap drawn).
struct PowerUpSettings {
    Seconds first   = 5.0;
    Seconds gap_min = 12.0;
    Seconds gap_max = 18.0;
    // The power-ups drawn (the game's: difficulty.json's `kinds`).
    PowerUps kinds = kAllPowerUps;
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
// 12 s or more, and the world's ring covers a few seconds: a handful is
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

// The coins the afterburner lays up there (C25, decision 9): lines along
// the lanes at the plane's soaring height, from `from` along z, one every
// `spacing` metres; `run` coins in a lane, then `gap` empty places while
// the plane moves to the next lane (drawn from the seed, the one beside).
// A value, computed coin by coin (no list, no allocation), with the coins
// taken: part of the rules' state; the view draws it.
class SkyCoins {
public:
    // 42 s at 3 x 825 m/s, one slot every 120 m even without gaps.
    // Only the taken bits are stored (128 bytes).
    static constexpr u32   kMax  = 1024;
    static constexpr usize kKept = 8;

    struct Taking {
        u32     index = 0;
        Seconds time  = 0.0; // the simulation's play time
        // Taken by the magnet's wider volume only (C25 T7): it flies to the
        // plane, as a coin of the ground would.
        bool attracted = false;
    };

    SkyCoins() = default;
    // `count` coins from `from`, the first run in `lane` (lanes
    // `lane_spacing` apart, as sim::Lanes').
    SkyCoins(u64 seed, f64 from, f32 height, f32 spacing, u32 count, i32 lane,
             f32 lane_spacing) noexcept;

    // Coins up to `to` (z): the afterburner taken again while it acts.
    void extend_to(f64 to) noexcept;

    [[nodiscard]] u32   count() const noexcept { return count_; }
    [[nodiscard]] i32   lane(u32 index) const noexcept;
    [[nodiscard]] f64   z(u32 index) const noexcept;
    [[nodiscard]] Vec3d centre(u32 index) const noexcept;
    [[nodiscard]] bool  taken(u32 index) const noexcept;
    void                take(u32 index, Seconds time, bool attracted = false) noexcept;

    // The coins not taken between `from` and `to` along z, in order:
    // `visit(u32 index, Vec3d centre)`. Their lanes followed run by run
    // (centre() draws every run before its coin's): what the rules and the
    // view look at each step and each frame.
    template <typename Visit>
    void for_each_between(f64 from, f64 to, const Visit& visit) const {
        if (count_ == 0 || from > z(count_ - 1)) {
            return;
        }
        // Jump directly to the run containing the start of the window.
        const u32 run =
            from <= from_
                ? 0
                : static_cast<u32>((from - from_) / (static_cast<f64>(spacing_) * (kRun + kGap)));
        i32 at = lane(run * kRun);
        for (u32 i = run * kRun; i < count_; ++i) {
            if (i > run * kRun && i % kRun == 0) {
                at = next_lane(at, i / kRun);
            }
            const f64 along = z(i);
            if (along > to) {
                return;
            }
            if (along >= from && !taken(i)) {
                visit(i, Vec3d{x_of(at), static_cast<f64>(height_), along});
            }
        }
    }

    // The last ones taken, oldest first (`visit(const Taking&)`).
    template <typename Visit>
    void for_each_recent(const Visit& visit) const {
        const u32 count = taken_count_ < kKept ? taken_count_ : static_cast<u32>(kKept);
        for (u32 i = taken_count_ - count; i < taken_count_; ++i) {
            visit(recent_.at(i % kKept));
        }
    }

    // A run, then the places left empty before the next.
    static constexpr u32 kRun = 6;
    static constexpr u32 kGap = 2;

private:
    // The lane of run `run` after `lane`, the one before it.
    [[nodiscard]] i32 next_lane(i32 lane, u32 run) const noexcept;
    [[nodiscard]] f64 x_of(i32 lane) const noexcept {
        return static_cast<f64>(static_cast<f32>(1 - lane) * lane_spacing_);
    }

    u64                        seed_         = 0;
    f64                        from_         = 0.0;
    f32                        height_       = 0.0f;
    f32                        spacing_      = 40.0f;
    f32                        lane_spacing_ = 46.0f;
    u32                        count_        = 0;
    i32                        first_        = 1;
    std::array<u64, kMax / 64> taken_{};
    std::array<Taking, kKept>  recent_{};
    u32                        taken_count_ = 0;
};

} // namespace g2t::world
