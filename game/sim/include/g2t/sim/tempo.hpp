#pragma once

#include <g2t/core/types.hpp>
#include <g2t/sim/flight.hpp>

#include <algorithm>

namespace g2t::sim {

// Provisional (C06 T5, decision 24): three complete tunings of the pace to
// compare at the playtest (`--tempo=1|2|3`, `?tempo=` in the browser):
// the speed, the demo's obstacle spacing and the jump. 1 is a little more
// than C05's, 2 the recommendation, 3 clearly livelier. The user picks one;
// the final spacing comes with the world (C07, C09).
//
// The jump goes higher than the grid's reference (lanes.mjs, 24 m) from
// tempo 2 on: more distance without more float means a higher arc on
// stiffer gravities (a quicker rise, a frank fall).
inline constexpr i32 kMinTempo     = 1;
inline constexpr i32 kMaxTempo     = 3;
inline constexpr i32 kDefaultTempo = 2;

[[nodiscard]] constexpr FlightSettings tempo_settings(i32 tempo) noexcept {
    FlightSettings settings;
    switch (std::clamp(tempo, kMinTempo, kMaxTempo)) {
    case 1:
        settings.start_speed            = 150.0f; // +15 %
        settings.top_speed              = 275.0f;
        settings.lanes.obstacle_spacing = 110.0f;
        settings.lanes.jump_height      = 27.0f;
        settings.jump_rise_time         = 0.34f;
        settings.jump_fall_time         = 0.50f;
        break;
    case 2:
        settings.start_speed            = 170.0f; // +30 %
        settings.top_speed              = 312.0f;
        settings.lanes.obstacle_spacing = 75.0f; // twice as close
        settings.lanes.jump_height      = 30.0f;
        settings.jump_rise_time         = 0.34f;
        settings.jump_fall_time         = 0.48f;
        break;
    default:
        settings.start_speed            = 195.0f; // +50 %
        settings.top_speed              = 360.0f;
        settings.lanes.obstacle_spacing = 65.0f;
        settings.lanes.jump_height      = 33.0f;
        settings.jump_rise_time         = 0.32f;
        settings.jump_fall_time         = 0.44f;
        settings.lane_change_time       = 0.18f;
        break;
    }
    return settings;
}

} // namespace g2t::sim
