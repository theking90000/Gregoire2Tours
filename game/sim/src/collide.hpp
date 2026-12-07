#pragma once

#include <g2t/sim/simulation.hpp>

namespace g2t::sim {

// One step of collisions (C06, « Conception » §1 to §4): the plane's move
// from `before` to state.flight, tested against the world near it; fills
// state.contacts and answers them physically (bump, hold against a face).
// `start_time`: the simulated time at the step's start.
void collide(State& state, const Flight& before, Seconds start_time, Seconds dt,
             const Environment& environment, const CollisionSettings& settings,
             const FlightSettings& flight_settings) noexcept;

} // namespace g2t::sim
