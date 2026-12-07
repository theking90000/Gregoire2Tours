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
    const f32 units = unit > 0.0f ? std::fabs(to - from) / unit : 1.0f;
    return {
        .from     = from,
        .to       = to,
        .duration = time * std::max(units, 0.5f),
        .ease     = ease,
    };
}

// A move that already arrived.
[[nodiscard]] anim::Tween<f32> at(f32 value) noexcept {
    return {.from = value, .to = value};
}

} // namespace

Flight Flight::start(const FlightSettings& settings, f64 distance) noexcept {
    Flight flight;
    flight.distance = distance;
    flight.speed    = settings.start_speed;
    flight.x        = lane_x(flight.lane, settings.lanes);
    flight.floor_y  = settings.floor_height(flight.floor);
    flight.y        = flight.floor_y;
    flight.sideways = at(flight.x);
    flight.climb    = at(flight.floor_y);
    flight.hop_move = at(0.0f);
    return flight;
}

bool Flight::apply(Command command, const FlightSettings& settings) noexcept {
    const Lanes& lanes = settings.lanes;
    // Where the jump or the duck is now, relative to the floor.
    const f32 offset = hop_move.value();

    const auto change_lane = [&](i32 step) {
        const i32 next = lane + step;
        if (next < 0 || next >= kLaneCount) {
            // Into the wall: bounced back (decision 19).
            edge_bumps += 1;
            last_bump = command;
            bump.velocity += static_cast<f32>(-step) * settings.bump_speed; // left is +x
            return false;
        }
        lane     = next;
        sideways = move(x - bump.value, lane_x(lane, lanes), lanes.lane_spacing,
                        settings.lane_change_time, settings.lane_change_ease);
        return true;
    };

    const auto jump = [&] {
        if (hop == Hop::Rise || hop == Hop::Fall) {
            return false; // no jumping in mid-air
        }
        // From wherever the duck is: at once (decision 18).
        hop      = Hop::Rise;
        hop_move = move(offset, settings.jump_height, settings.jump_height, settings.jump_rise_time,
                        settings.jump_rise_ease);
        return true;
    };

    const auto duck = [&] {
        duck_left = settings.duck_hold_time;
        if (hop == Hop::Duck || hop == Hop::DuckHold) {
            return true; // asked again: stays under a little longer
        }
        // Slammed down from a jump, faster than a fall; dipped from the floor.
        const bool slam = offset > 0.0f;
        hop             = Hop::Duck;
        hop_move        = {
            .from     = offset,
            .to       = -settings.duck_depth,
            .duration = settings.duck_down_time +
                        (settings.slam_time * std::max(offset, 0.0f) / settings.jump_height),
            .ease     = slam ? anim::Ease::QuadIn : settings.duck_down_ease,
        };
        return true;
    };

    switch (command) {
    case Command::Left: return change_lane(-1);
    case Command::Right: return change_lane(1);
    case Command::Up: return jump();
    case Command::Down: return duck();
    case Command::SwitchFloor: set_floor(kUpperFloor - floor, settings); return true;
    case Command::Pause: return false;
    }
    return false;
}

void Flight::set_floor(i32 next, const FlightSettings& settings) noexcept {
    if (next == floor) {
        return;
    }
    floor           = next;
    const f32  to   = settings.floor_height(floor);
    const bool rise = to > floor_y;
    climb           = move(floor_y, to, std::fabs(settings.upper_height - settings.ground_height),
                           rise ? settings.floor_rise_time : settings.floor_fall_time,
                           rise ? settings.floor_rise_ease : settings.floor_fall_ease);
}

void Flight::advance(Seconds dt, const FlightSettings& settings) noexcept {
    const auto step = static_cast<f32>(dt);

    flying_time += dt;
    const f32 ramp = settings.speed_ramp_time > 0.0f
                         ? saturate(static_cast<f32>(flying_time) / settings.speed_ramp_time)
                         : 1.0f;
    speed = lerp(settings.start_speed, settings.top_speed, anim::ease(settings.speed_ease, ramp));
    distance += static_cast<f64>(speed) * dt;

    // The jump and the duck go from one phase to the next.
    hop_move.update(step);
    if (hop_move.finished()) {
        const f32 offset = hop_move.value();
        switch (hop) {
        case Hop::Rise:
            hop      = Hop::Fall;
            hop_move = move(offset, 0.0f, settings.jump_height, settings.jump_fall_time,
                            settings.jump_fall_ease);
            break;
        case Hop::Duck: hop = Hop::DuckHold; break;
        case Hop::DuckHold:
            duck_left -= dt;
            if (duck_left <= 0.0) {
                duck_left = 0.0;
                hop       = Hop::DuckUp;
                hop_move  = move(offset, 0.0f, settings.duck_depth, settings.duck_up_time,
                                 settings.duck_up_ease);
            }
            break;
        case Hop::Fall:
        case Hop::DuckUp: hop = Hop::None; break;
        case Hop::None: break;
        }
    }

    sideways.update(step);
    climb.update(step);
    bump.frequency     = settings.bump_frequency;
    bump.damping_ratio = settings.bump_damping;
    bump.update(step);

    const Vec2 before{x, y};
    floor_y  = climb.value();
    x        = sideways.value() + bump.value;
    y        = floor_y + hop_move.value();
    velocity = (Vec2{x, y} - before) * (1.0f / step);
}

f32 Flight::speed_factor(const FlightSettings& settings) const noexcept {
    const f32 range = settings.top_speed - settings.start_speed;
    return range > 0.0f ? saturate((speed - settings.start_speed) / range) : 0.0f;
}

} // namespace g2t::sim
