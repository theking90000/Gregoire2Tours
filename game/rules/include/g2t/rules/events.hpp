#pragma once

#include <g2t/core/types.hpp>
#include <g2t/world/power_ups.hpp>

#include <array>
#include <span>
#include <string_view>

namespace g2t::rules {

// What just happened in a game (C17, decision 6): the rules fill a short
// list at each step, which the app reads after the step and turns into
// sounds (later vibrations, missions). The list holds the step's events
// only: it is emptied at the start of the next step. Fixed size, no
// allocation; the rules never know who listens.
enum class EventKind : u8 {
    Lane,         // the plane changes lanes (`lane`: the lane it goes to)
    Jump,         // it jumps (`boosted`: a super-jump)
    Duck,         // it ducks, is thrown down in mid-air to duck, or stays under longer
    Coin,         // a coin taken (`rank` in its row, `attracted` by the magnet)
    Bump,         // a bump: slowed down, the jets come (never a merged one, nor a shock absorbed)
    Crash,        // the game ends (`ending`: Crash, or Bumps when the jets capture the plane)
    PowerUp,      // a power-up taken (`power_up`), or given at the start (--bonus=)
    PowerUpEnd,   // a power-up stops acting, its time over (`power_up`; not a shield broken)
    ShieldBroken, // the shield takes a shock and breaks
    CarpetStarted,
    CarpetBroken, // a fatal contact used up the carpet
    CarpetExpired,
    Afterburner, // the afterburner lights (each time it is taken: also a PowerUp)
    JetsArrive,  // the fighter jets come (a first bump)
    JetsLeave,   // they fall back: the bump window is over, a crash, the afterburner
};

enum class Ending : u8; // game.hpp

struct Event {
    EventKind kind = EventKind::Lane;
    // Where it happened across the grid, metres (+x on the left, seen from
    // behind, as sim::Flight::x): the coin's x for a coin, the plane's
    // otherwise. With the plane's own x, the side a sound leans to (C17,
    // decision 5).
    f32 x = 0.0f;
    // A Lane's lane (0 left, 1 middle, 2 right).
    i8 lane = 0;
    // A Coin's place in its row: 0 for the first, then one more for each
    // coin taken less than CoinRules::row_gap after the previous one (the
    // sound climbs a note each: C17, decision 7).
    u16 rank = 0;
    // A Coin taken by the magnet's wider volume only (it flies to the plane).
    bool attracted = false;
    // A Jump boosted by the super-jump (higher, longer: its own sound, C17
    // decision 38).
    bool boosted = false;
    // A PowerUp's or PowerUpEnd's.
    world::PowerUp power_up = world::PowerUp::Afterburner;
    // A Crash's: Ending::Crash, or Ending::Bumps (the jets' capture).
    Ending ending{};
};

// The events of one step, in the order they happened.
class Events {
public:
    // A step brings a few: a lane change, a coin or three with the magnet,
    // a bump... 32 is far more than any step gives; more are dropped and
    // counted.
    static constexpr usize kMax = 32;

    constexpr void add(const Event& event) noexcept {
        if (count_ < items_.size()) {
            items_.at(count_++) = event;
        } else {
            ++dropped_;
        }
    }
    constexpr void clear() noexcept { count_ = 0; }

    [[nodiscard]] std::span<const Event> view() const noexcept { return {items_.data(), count_}; }
    [[nodiscard]] bool                   empty() const noexcept { return count_ == 0; }
    // Events dropped since the game object began (a bug if ever not 0).
    [[nodiscard]] u32 dropped() const noexcept { return dropped_; }

private:
    std::array<Event, kMax> items_{};
    usize                   count_   = 0;
    u32                     dropped_ = 0;
};

// English names, for logs and tests.
[[nodiscard]] std::string_view name(EventKind kind) noexcept;

} // namespace g2t::rules
