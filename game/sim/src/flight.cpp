#include <g2t/core/math/scalar.hpp>
#include <g2t/sim/flight.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::sim {

namespace {

// A move from `from` to `to` that takes `time` per `unit` metres, never
// less than half of it: a change of mind just after a start goes back
// quickly, two lanes at once take longer, but not twice as long.
[[nodiscard]] anim::Tween<f32> move(f32 from, f32 to, f32 unit, f32 time,
                                    anim::Ease ease) noexcept {
    const f32 lanes = std::fabs(to - from) / unit;
    return {
        .from     = from,
        .to       = to,
        .duration = time * std::max(lanes, 0.5f),
        .ease     = ease,
    };
}

} // namespace

Flight Flight::start(const FlightSettings& settings, f64 distance) noexcept {
    Flight flight;
    flight.distance = distance;
    flight.speed    = settings.start_speed;
    flight.x        = lane_x(flight.lane, settings.lanes);
    flight.y        = altitude_y(flight.altitude, settings.lanes);
    // Already there: finished moves.
    flight.sideways = {.from = flight.x, .to = flight.x};
    flight.vertical = {.from = flight.y, .to = flight.y};
    return flight;
}

bool Flight::apply(Command command, const FlightSettings& settings) noexcept {
    const Lanes& lanes = settings.lanes;

    const auto change_lane = [&](i32 step) {
        const i32 next = lane + step;
        if (next < 0 || next >= kLaneCount) {
            edge_bumps += 1;
            last_bump = command;
            return false;
        }
        lane     = next;
        sideways = move(x, lane_x(lane, lanes), lanes.lane_spacing, settings.lane_change_time,
                        settings.lane_change_ease);
        return true;
    };

    // Up always aims one altitude above the cruise, down one below, whatever
    // the plane was doing: down during a climb dives straight away.
    const auto leave_cruise = [&](i32 target) {
        if (altitude == target) {
            // Asked again once there: stay a little longer.
            if (vertical.finished()) {
                hold = settings.hold_time;
            }
            return true;
        }
        altitude = target;
        hold     = settings.hold_time;
        vertical = move(y, altitude_y(altitude, lanes), lanes.altitude_spacing, settings.climb_time,
                        settings.climb_ease);
        return true;
    };

    switch (command) {
    case Command::Left: return change_lane(-1);
    case Command::Right: return change_lane(1);
    case Command::Up: return leave_cruise(kCruiseAltitude + 1);
    case Command::Down: return leave_cruise(kCruiseAltitude - 1);
    case Command::Pause: return false;
    }
    return false;
}

void Flight::advance(Seconds dt, const FlightSettings& settings) noexcept {
    const auto step = static_cast<f32>(dt);

    flying_time += dt;
    const f32 ramp = settings.speed_ramp_time > 0.0f
                         ? saturate(static_cast<f32>(flying_time) / settings.speed_ramp_time)
                         : 1.0f;
    speed = lerp(settings.start_speed, settings.top_speed, anim::ease(settings.speed_ease, ramp));
    distance += static_cast<f64>(speed) * dt;

    // Back to the cruise once the hold is over.
    if (altitude != kCruiseAltitude && vertical.finished()) {
        hold -= dt;
        if (hold <= 0.0) {
            hold     = 0.0;
            altitude = kCruiseAltitude;
            vertical =
                move(y, altitude_y(altitude, settings.lanes), settings.lanes.altitude_spacing,
                     settings.return_time, settings.return_ease);
        }
    }

    sideways.update(step);
    vertical.update(step);
    const Vec2 before{x, y};
    x        = sideways.value();
    y        = vertical.value();
    velocity = (Vec2{x, y} - before) * (1.0f / step);
}

f32 Flight::speed_factor(const FlightSettings& settings) const noexcept {
    const f32 range = settings.top_speed - settings.start_speed;
    return range > 0.0f ? saturate((speed - settings.start_speed) / range) : 0.0f;
}

} // namespace g2t::sim
