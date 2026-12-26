#include <g2t/anim/curve.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/sim/flight.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::sim {

namespace {

// How much the riding height may change in one step and still be a ramp
// to follow: more is a step up (lifted smoothly) or a drop (fallen down).
// Faster climbs need a sample inside the step to tell a slope from a stair.
constexpr f32 kRampStep = 2.0f;

// A landing this far below the surface is lifted onto it smoothly; nearer
// (a step of overshoot at landing speed), it snaps.
constexpr f32 kLandingSnap = 3.0f;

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

// The afterburner (C25): up to its height, there, or down to the surface
// (`ride`, followed as it changes), eased.
void advance_soar(Flight& flight, f32 step, const FlightSettings& settings, f32 ride) noexcept {
    flight.soar_progress.update(step);
    const f32 t = anim::ease(settings.soar_ease, flight.soar_progress.value());
    switch (flight.soar) {
    case Soar::Rise:
        flight.y = lerp(flight.soar_from, settings.soar_height, t);
        if (flight.soar_progress.finished()) {
            flight.soar = Soar::Cruise;
        }
        break;
    case Soar::Cruise: flight.y = settings.soar_height; break;
    case Soar::Fall:
        flight.y = lerp(flight.soar_from, ride, t);
        if (flight.soar_progress.finished()) {
            flight.soar = Soar::None; // riding again
            flight.y    = ride;
        }
        break;
    case Soar::None: break;
    }
}

// Where the plane's centre rides over lane `lane` at `z`.
[[nodiscard]] f32 riding_height(const FlightSettings& settings, const Ground& ground, i32 lane,
                                f64 z) noexcept {
    return ground.surface(lane, z) + settings.lanes.ground_height;
}

// A fast climb can cover more than kRampStep per tick. Probe just inside
// either end (the tick may cross the foot or crest). A stair has no
// intermediate height. Keep a lateral step onto a higher lane separate.
[[nodiscard]] bool is_rising_ramp(const Flight& flight, const FlightSettings& settings,
                                  const Ground& ground, f64 before, f32 behind, f32 ride) noexcept {
    if (flight.floor_y != behind) {
        return false;
    }
    const auto rising = [&](f64 z) {
        const f32 middle = riding_height(settings, ground, flight.lane_under(settings), z);
        return behind < middle && middle < ride;
    };
    const f64 inset = std::min(1.0, 0.5 * (flight.distance - before));
    return rising(before + inset) || rising(flight.distance - inset);
}

// Update the riding height and its vertical speed. Only a discrete
// step needs the lift animation.
[[nodiscard]] bool follow_ground(Flight& flight, const FlightSettings& settings,
                                 const Ground& ground, f64 before, f32 step) noexcept {
    const i32  under   = flight.lane_under(settings);
    const f32  perched = flight.perch.active ? flight.perch.ride : -1e9f;
    const f32  ride    = std::max(riding_height(settings, ground, under, flight.distance), perched);
    const f32  behind  = std::max(riding_height(settings, ground, under, before), perched);
    const bool ramp =
        ride > behind + kRampStep && is_rising_ramp(flight, settings, ground, before, behind, ride);
    const bool stepped_up = !ramp && ride > flight.floor_y + kRampStep;
    flight.surface_speed =
        (ramp || std::fabs(ride - behind) <= kRampStep) ? (ride - behind) / step : 0.0f;
    flight.floor_y = ride;
    return stepped_up;
}

// A step in the air, exact over the step. The rise's gravity until the top
// (where the speed, relative to the ramp left, reaches zero: decision 33,
// the same shape over a slope), the fall's after it; a step that crosses
// the top is split there, so the arc has no break.
void advance_air(Flight& flight, f32 step, const FlightSettings& settings) noexcept {
    const auto fly = [&](f32 time, f32 gravity) {
        flight.y += (flight.vertical_speed * time) - (0.5f * gravity * time * time);
        flight.vertical_speed -= gravity * time;
    };
    if (flight.air_phase == AirPhase::Rise) {
        const f32 rising = flight.vertical_speed - flight.carry_speed;
        const f32 to_top = rising / settings.rise_gravity();
        if (to_top >= step) {
            fly(step, settings.rise_gravity());
            return;
        }
        fly(std::max(to_top, 0.0f), settings.rise_gravity());
        flight.air_phase = AirPhase::Fall;
        step -= std::max(to_top, 0.0f);
    }
    fly(step, settings.fall_gravity());
}

// The duck's phases: down, hold (longer while something is over the plane,
// up to where its rise would take it), up. `ride`: the riding height.
void advance_duck(Flight& flight, Seconds dt, const FlightSettings& settings, f32 ride,
                  const Ceiling& ceiling) noexcept {
    flight.duck.update(static_cast<f32>(dt));
    if (!flight.duck.finished()) {
        return;
    }
    switch (flight.hop) {
    case Hop::Duck: flight.hop = Hop::DuckHold; break;
    case Hop::DuckHold:
        flight.duck_left = std::max(flight.duck_left - dt, 0.0);
        if (flight.duck_left <= 0.0) {
            const Vec3d ducked{
                flight.sideways.value() + flight.impact.value(),
                ride + flight.step_up.value() + flight.duck.value(),
                flight.distance,
            };
            if (ceiling.over(ducked, flight.speed * settings.duck_up_time)) {
                break; // stays under, and looks again next step
            }
            flight.hop  = Hop::DuckUp;
            flight.duck = move(flight.duck.value(), 0.0f, settings.lanes.duck_depth,
                               settings.duck_up_time, settings.duck_up_ease);
        }
        break;
    case Hop::DuckUp: flight.hop = Hop::None; break;
    case Hop::None:
    case Hop::Air: break;
    }
}

// The top the plane rides on moves with its obstacle, until the plane
// leaves it (C06, decision 21).
void follow_perch(Flight& flight, Seconds dt) noexcept {
    Perch& perch = flight.perch;
    if (!perch.active) {
        return;
    }
    const auto step = static_cast<f32>(dt);
    perch.until += static_cast<f64>(perch.velocity.z) * dt;
    perch.min_x += perch.velocity.x * step;
    perch.max_x += perch.velocity.x * step;
    const f32 across = flight.sideways.value() + flight.impact.value();
    if (flight.distance >= perch.until || across < perch.min_x || across > perch.max_x) {
        perch = {};
    }
}

} // namespace

f32 FlightSettings::speed_at(Seconds flying_time) const noexcept {
    // Trial curve for the standard flight profile. Keep custom ramps and
    // constant speeds used by the segment checker on their own settings.
    if (start_speed == 150.0f && top_speed == 275.0f && speed_ramp_time == 120.0f &&
        speed_ease == anim::Ease::SineOut) {
        // Seconds, m/s and matching incoming/outgoing accelerations in m/s².
        static constexpr anim::Curve kSpeed{
            {0.0f, 200.0f, 1.8f, 1.8f},   {30.0f, 250.0f, 1.1f, 1.1f},
            {60.0f, 275.0f, 1.0f, 1.0f},  {120.0f, 350.0f, 1.7f, 1.7f},
            {180.0f, 500.0f, 2.6f, 2.6f}, {240.0f, 660.0f, 2.7f, 2.7f},
            {300.0f, 825.0f, 1.0f, 1.0f},
        };
        const f32 time = static_cast<f32>(flying_time);
        if (time <= kSpeed.end_time()) {
            return kSpeed(time);
        }
        // Start at the last key's acceleration, then ease off without a cap.
        const auto&   last       = kSpeed.keys().back();
        constexpr f32 kDecayTime = 30.0f;
        const f32     elapsed    = time - last.time;
        return last.value + last.out_slope * kDecayTime * std::log1p(elapsed / kDecayTime);
    }

    const f32 ramp =
        speed_ramp_time > 0.0f ? saturate(static_cast<f32>(flying_time) / speed_ramp_time) : 1.0f;
    return lerp(start_speed, top_speed, anim::ease(speed_ease, ramp));
}

Flight Flight::start(const FlightSettings& settings, f64 distance, const Ground& ground,
                     Seconds flying_time, i32 lane) noexcept {
    Flight flight;
    flight.lane        = std::clamp(lane, 0, kLaneCount - 1);
    flight.from_lane   = flight.lane;
    flight.distance    = distance;
    flight.flying_time = flying_time;
    flight.speed       = settings.speed_at(flying_time);
    flight.x           = lane_x(flight.lane, settings.lanes);
    flight.floor_y     = riding_height(settings, ground, flight.lane, distance);
    flight.y           = flight.floor_y;
    flight.sideways    = at(flight.x);
    flight.duck        = at(0.0f);
    flight.step_up     = at(0.0f);
    flight.impact      = at(0.0f);
    return flight;
}

i32 Flight::lane_under(const FlightSettings& settings) const noexcept {
    const f32 lanes = sideways.value() / settings.lanes.lane_spacing; // +1 left, -1 right
    return std::clamp(1 - static_cast<i32>(std::lround(lanes)), 0, kLaneCount - 1);
}

bool Flight::apply(Command command, const FlightSettings& settings) noexcept {
    const Lanes& lanes = settings.lanes;

    const auto change_lane = [&](i32 step) {
        const i32 next = lane + step;
        if (next < 0 || next >= kLaneCount) {
            // Into the wall: out of the lane, then back (decision 30).
            edge_bumps += 1;
            last_bump           = command;
            const f32 wall_side = static_cast<f32>(-step); // left is +x
            impact              = {
                .from     = impact.value(),
                .to       = wall_side * settings.impact_depth * lanes.lane_spacing,
                .duration = settings.impact_out_time,
                .ease     = settings.impact_out_ease,
            };
            impact_returning = false;
            return false;
        }
        from_lane = lane_under(settings);
        lane      = next;
        sideways  = move(sideways.value(), lane_x(lane, lanes), lanes.lane_spacing,
                         settings.lane_change_time, settings.lane_change_ease);
        return true;
    };

    const auto jump = [&] {
        if (hop == Hop::Air) {
            return false; // no jumping in mid-air
        }
        // From the surface, or at once from a duck (decision 18); on a ramp
        // the plane keeps the ramp's climb, so the arc is the same over it.
        hop             = Hop::Air;
        air_phase       = AirPhase::Rise;
        carry_speed     = surface_speed;
        vertical_speed  = settings.jump_speed() + surface_speed;
        duck_on_landing = false;
        duck            = at(0.0f);
        return true;
    };

    const auto dip = [&] {
        if (perch.active && hop != Hop::Air) {
            return false; // no ducking into the top it rides on
        }
        duck_left = settings.duck_hold_time;
        switch (hop) {
        case Hop::Air:
            // Thrown down, then ducks on landing.
            vertical_speed  = std::min(vertical_speed, -settings.slam_speed);
            air_phase       = AirPhase::Fall;
            duck_on_landing = true;
            return true;
        case Hop::Duck:
        case Hop::DuckHold: return true; // asked again: stays under a little longer
        case Hop::None:
        case Hop::DuckUp: break;
        }
        hop  = Hop::Duck;
        duck = {
            .from     = duck.value(),
            .to       = -settings.lanes.duck_depth,
            .duration = settings.duck_down_time,
            .ease     = settings.duck_down_ease,
        };
        return true;
    };

    if (soar != Soar::None && (command == Command::Up || command == Command::Down)) {
        return false; // up there, the gestures only change lanes (C25)
    }
    switch (command) {
    case Command::Left: return change_lane(-1);
    case Command::Right: return change_lane(1);
    case Command::Up: return jump();
    case Command::Down: return dip();
    case Command::Pause:
    case Command::Action:
    case Command::Resume:
    case Command::Carpet:
    case Command::Abandon: return false;
    }
    return false;
}

void Flight::advance(Seconds dt, const FlightSettings& settings, const Ground& ground,
                     f32 speed_scale, const Ceiling& ceiling) noexcept {
    const auto step = static_cast<f32>(dt);

    flying_time += dt;
    speed                     = speed_scale * settings.speed_at(flying_time);
    const f64 before_distance = distance;
    if (!held) {
        distance += static_cast<f64>(speed) * dt;
    }

    // Across: the lane change and the impact with the wall.
    sideways.update(step);
    impact.update(step);
    if (!impact_returning && impact.finished()) {
        impact_returning = true;
        impact           = {
            .from     = impact.value(),
            .to       = 0.0f,
            .duration = settings.impact_back_time,
            .ease     = settings.impact_back_ease,
        };
    }

    follow_perch(*this, dt);

    const f32  last_ride  = floor_y;
    const bool stepped_up = follow_ground(*this, settings, ground, before_distance, step);
    const f32  ride       = floor_y;

    const Vec2 before{x, y};
    if (soar != Soar::None) {
        advance_soar(*this, step, settings, ride);
        x        = sideways.value() + impact.value();
        velocity = (Vec2{x, y} - before) * (1.0f / step);
        return;
    }
    if (hop != Hop::Air && ride < last_ride - kRampStep) {
        // The surface fell away (the end of a roof): falling from there.
        hop             = Hop::Air;
        air_phase       = AirPhase::Fall;
        vertical_speed  = 0.0f;
        duck_on_landing = false;
        duck            = at(0.0f);
        step_up         = at(0.0f);
    }

    if (hop == Hop::Air) {
        advance_air(*this, step, settings);
        if (vertical_speed <= 0.0f && y <= ride) {
            // Landed: lifted onto a surface well above (a roof met on the
            // way down), or simply on it.
            const f32 under_by = ride - y;
            step_up        = under_by > kLandingSnap
                                 ? move(-under_by, 0.0f,
                                        settings.lanes.upper_height - settings.lanes.ground_height,
                                        settings.step_up_time, settings.step_up_ease)
                                 : at(0.0f);
            vertical_speed = 0.0f;
            hop            = Hop::None;
            if (duck_on_landing && perch.active) {
                duck_on_landing = false; // nowhere to duck on a top
            }
            if (duck_on_landing) {
                duck_on_landing = false;
                duck_left       = settings.duck_hold_time;
                hop             = Hop::Duck;
                duck            = {
                    .from     = 0.0f,
                    .to       = -settings.lanes.duck_depth,
                    .duration = settings.duck_down_time,
                    .ease     = settings.duck_down_ease,
                };
            }
        }
    } else if (stepped_up) {
        // The surface stepped up (onto a roof from the side, a step):
        // lifted smoothly from where the plane was.
        const f32 under_by = ride - (last_ride + step_up.value());
        step_up = move(-under_by, 0.0f, settings.lanes.upper_height - settings.lanes.ground_height,
                       settings.step_up_time, settings.step_up_ease);
    }

    if (hop != Hop::Air) {
        step_up.update(step);
        advance_duck(*this, dt, settings, ride, ceiling);
        y = ride + step_up.value() + duck.value();
    }

    x        = sideways.value() + impact.value();
    velocity = (Vec2{x, y} - before) * (1.0f / step);
}

void Flight::bump_side(f32 touch_x, f32 away, const FlightSettings& settings) noexcept {
    side_bumps += 1;
    last_side_bump = away;
    const f32 base = touch_x - impact.value(); // x without the impact
    if (lane != from_lane && std::fabs(lane_x(lane, settings.lanes) - base) > 0.5f) {
        // Changing lanes: back where it came from, with the wall's bounce.
        lane     = from_lane;
        sideways = {
            .from     = base,
            .to       = lane_x(lane, settings.lanes),
            .duration = settings.impact_back_time,
            .ease     = settings.impact_back_ease,
        };
    } else {
        // Hit while staying in its lane (something drifting into it): away
        // and back, like against the wall.
        sideways = at(base);
        impact   = {
            .from     = impact.value(),
            .to       = impact.value() +
                        (away * settings.impact_depth * 0.5f * settings.lanes.lane_spacing),
            .duration = settings.impact_out_time,
            .ease     = settings.impact_out_ease,
        };
        impact_returning = false;
    }
    x = sideways.value() + impact.value();
}

void Flight::soar_up(const FlightSettings& settings) noexcept {
    if (soar == Soar::Rise || soar == Soar::Cruise) {
        return;
    }
    soar            = Soar::Rise;
    soar_from       = y;
    soar_progress   = {.from = 0.0f, .to = 1.0f, .duration = settings.soar_rise_time};
    hop             = Hop::None;
    vertical_speed  = 0.0f;
    duck_on_landing = false;
    duck            = at(0.0f);
    step_up         = at(0.0f);
    perch           = {};
    held            = false;
}

f32 Flight::soar_share(const FlightSettings& settings) const noexcept {
    const f32 t = anim::ease(settings.soar_ease, soar_progress.value());
    switch (soar) {
    case Soar::Rise: return t;
    case Soar::Cruise: return 1.0f;
    case Soar::Fall: return 1.0f - t;
    case Soar::None: break;
    }
    return 0.0f;
}

void Flight::soar_down(const FlightSettings& settings) noexcept {
    if (soar != Soar::Rise && soar != Soar::Cruise) {
        return;
    }
    soar          = Soar::Fall;
    soar_from     = y;
    soar_progress = {.from = 0.0f, .to = 1.0f, .duration = settings.soar_fall_time};
}

void Flight::land_on(const Perch& top) noexcept {
    perch           = top;
    perch.active    = true;
    hop             = Hop::None;
    vertical_speed  = 0.0f;
    duck_on_landing = false;
    duck            = at(0.0f);
    step_up         = at(0.0f);
    floor_y         = std::max(floor_y, top.ride);
    y               = floor_y;
}

void Flight::bounce(f32 touch_y, bool up, const FlightSettings& settings) noexcept {
    hop             = Hop::Air;
    air_phase       = up ? AirPhase::Rise : AirPhase::Fall;
    carry_speed     = 0.0f;
    vertical_speed  = up ? settings.bounce_speed : -settings.bounce_speed;
    duck_on_landing = false;
    duck            = at(0.0f);
    step_up         = at(0.0f);
    y               = touch_y;
}

f32 Flight::speed_factor(const FlightSettings& settings) const noexcept {
    const f32 range = settings.top_speed - settings.start_speed;
    return range > 0.0f ? saturate((speed - settings.start_speed) / range) : 0.0f;
}

} // namespace g2t::sim
