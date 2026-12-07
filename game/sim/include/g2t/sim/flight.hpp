#pragma once

#include <g2t/anim/ease.hpp>
#include <g2t/anim/tween.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/command.hpp>
#include <g2t/sim/ground.hpp>
#include <g2t/sim/lanes.hpp>

namespace g2t::sim {

// The test floors (decision 23): F or a tap lifts the plane onto an
// invisible upper floor, until the world's ramps and roofs do it for real.
inline constexpr i32 kGroundFloor = 0;
inline constexpr i32 kUpperFloor  = 1;

// Everything that shapes how the plane flies, in one place so it can be
// tuned live later (C19). Starting values: to be tuned by eye (C05 pauses).
struct FlightSettings {
    // The grid the plane moves on. 46 m between lanes, chosen by the user
    // at C05's first pause; written into lanes.hpp (and the heights below
    // into it) in C05 T3.
    Lanes lanes = {.lane_spacing = 46.0f};

    // Heights of the plane's centre (decision 22), from C22's 18 m step.
    // The plane rides ground_height above the surface under it (the street,
    // a ramp, a roof: Ground); the model's centre is 7.75 m above its
    // wheels, so a ducking plane keeps its wheels about 4 m up.
    f32 ground_height = 18.0f; // above the surface under it
    f32 upper_height  = 54.0f; // the test upper floor, above the street
    f32 jump_height   = 24.0f; // a jump's top, above the surface it left
    f32 duck_depth    = 6.0f;  // a duck's bottom, below the riding height

    // Changing lanes is short and crisp: fast at the start, soft on arrival
    // (decision 2). The time is for one lane; a longer or shorter move
    // (a change of mind halfway) scales it, down to half.
    f32        lane_change_time = 0.2f; // seconds
    anim::Ease lane_change_ease = anim::Ease::QuadOut;

    // Up jumps along a real parabola (decision 28): a constant gravity,
    // jump_time seconds from take-off to landing on a flat surface. The
    // same gravity drops the plane off the end of a roof.
    f32 jump_time = 0.9f;
    // Down during a jump: thrown down at this speed, then ducks on landing.
    f32 slam_speed = 150.0f; // m/s

    // Down ducks: a dip, a hold under, a rise back.
    f32        duck_down_time = 0.12f;
    anim::Ease duck_down_ease = anim::Ease::QuadOut;
    f32        duck_hold_time = 0.36f;
    f32        duck_up_time   = 0.14f;
    anim::Ease duck_up_ease   = anim::Ease::SineInOut;

    // A surface that steps up under the plane (a lane change onto a roof,
    // the test upper floor) lifts it smoothly: this long per
    // (upper_height - ground_height) metres. Continuous ramps are followed
    // exactly; a surface that falls away is left by gravity.
    f32        step_up_time = 0.5f;
    anim::Ease step_up_ease = anim::Ease::SineInOut;

    // A move into the grid's wall (decision 30): the plane leaves its lane
    // towards the wall, hits it, and comes back with a damped rebound.
    f32        impact_depth     = 0.33f; // of a lane spacing
    f32        impact_out_time  = 0.1f;
    anim::Ease impact_out_ease  = anim::Ease::QuadOut;
    f32        impact_back_time = 0.7f;
    anim::Ease impact_back_ease = anim::Ease::ElasticOut;

    // The speed rises with the time played, then levels off (decision 20).
    // Provisional curve: the real one is tuned with the obstacles (C09).
    f32        start_speed     = 130.0f; // m/s
    f32        top_speed       = 240.0f; // m/s
    f32        speed_ramp_time = 120.0f; // seconds of play to reach top_speed
    anim::Ease speed_ease      = anim::Ease::SineOut;

    // The parabola's constants: up at jump_speed(), down by gravity().
    [[nodiscard]] constexpr f32 gravity() const noexcept {
        return 8.0f * jump_height / (jump_time * jump_time);
    }
    [[nodiscard]] constexpr f32 jump_speed() const noexcept {
        return 4.0f * jump_height / jump_time;
    }
};

// What the plane is doing up and down.
enum class Hop : u8 {
    None,     // riding the surface
    Air,      // jumping, or falling off a roof: under gravity
    Duck,     // dipping under the riding height
    DuckHold, // staying under
    DuckUp,   // rising back
};

// The plane's flight, part of the simulation's state: where it really is,
// even halfway between two lanes (decision 1: collisions will test this
// position, C06). Trivially copyable, so the view can blend two of them.
//
//     Flight flight = Flight::start(settings);
//     flight.apply(Command::Left, settings);
//     flight.advance(kStep, settings, ground);
//     draw_plane_at(flight.position());
struct Flight {
    f64     distance    = 0.0; // flown along +z, metres
    f32     speed       = 0.0f;
    Seconds flying_time = 0.0; // what the speed ramp follows

    // Where the plane is across the grid: x (+x on the left, seen from
    // behind) and y, metres, the impact with the wall included.
    f32  x = 0.0f;
    f32  y = 0.0f;
    Vec2 velocity{}; // of x and y, m/s, over the last step

    // The riding height over the surface under the plane (what it would be
    // at without jumping or ducking), and how fast that surface rises.
    f32 floor_y       = 0.0f;
    f32 surface_speed = 0.0f; // m/s, along a ramp

    // The lane it moves to (0 left, 1 middle, 2 right); the test floor.
    i32 lane  = 1;
    i32 floor = kGroundFloor;

    anim::Tween<f32> sideways; // x without the impact, towards `lane`
    Hop              hop             = Hop::None;
    f32              vertical_speed  = 0.0f; // m/s, in the air
    bool             duck_on_landing = false;
    anim::Tween<f32> duck; // y below the riding height, while ducking
    Seconds          duck_left = 0.0;
    anim::Tween<f32> step_up; // y below a surface that just stepped up (<= 0)

    // A move into the grid's wall (decision 30): out towards the wall, then
    // back. C06 will count edge_bumps.
    anim::Tween<f32> impact; // x off the lane
    bool             impact_returning = true;
    u32              edge_bumps       = 0;
    Command          last_bump        = Command::Left; // meaningful once edge_bumps > 0

    // A plane on the street in the middle lane, `distance` metres along.
    [[nodiscard]] static Flight start(const FlightSettings& settings, f64 distance = 0.0,
                                      const Ground& ground = kFlatGround) noexcept;

    // Turns towards a new target at once, even in the middle of a move
    // (decision 3). Returns false for a command it refuses: a move into the
    // grid's wall (counted in edge_bumps), up in the air, or Pause.
    // SwitchFloor is the provisional test control (decision 23).
    bool apply(Command command, const FlightSettings& settings) noexcept;

    // The test floor: on the upper one the plane rides at least at
    // upper_height. Provisional (decision 23), until the world does it.
    void set_floor(i32 next) noexcept { floor = next; }

    // `ground`: the surface under the lanes (the world's ramps and roofs).
    void advance(Seconds dt, const FlightSettings& settings,
                 const Ground& ground = kFlatGround) noexcept;

    [[nodiscard]] Vec3d position() const noexcept { return {x, y, distance}; }

    // The lane under the plane: the nearest to its centre (between 0 and 2).
    [[nodiscard]] i32 lane_under(const FlightSettings& settings) const noexcept;

    // 0 at the start speed, 1 at the top speed: what the view widens the
    // field of view with.
    [[nodiscard]] f32 speed_factor(const FlightSettings& settings) const noexcept;
};

} // namespace g2t::sim
