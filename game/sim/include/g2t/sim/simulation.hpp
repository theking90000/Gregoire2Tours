#pragma once

#include <g2t/core/types.hpp>

namespace g2t::sim {

// Everything the view needs to draw one moment of the game. Kept small and
// trivially copyable: the simulation holds the previous and the current one
// so the view can interpolate between them.
struct State {
    u64     tick = 0;   // fixed steps simulated so far
    Seconds time = 0.0; // simulated time, tick * step
};

// Pure game logic: deterministic, no rendering, no platform.
//
// Bootstrap version: it only advances the clock. Planes, obstacles and
// collisions land here next.
class Simulation {
public:
    explicit Simulation(u64 seed) noexcept;

    void step(Seconds dt) noexcept;

    [[nodiscard]] const State& previous() const noexcept { return previous_; }
    [[nodiscard]] const State& current() const noexcept { return current_; }
    [[nodiscard]] u64          seed() const noexcept { return seed_; }

private:
    u64   seed_;
    State previous_;
    State current_;
};

} // namespace g2t::sim
