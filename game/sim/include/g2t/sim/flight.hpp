#pragma once

#include <g2t/anim/ease.hpp>
#include <g2t/anim/spring.hpp>
#include <g2t/anim/tween.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/command.hpp>
#include <g2t/sim/lanes.hpp>

namespace g2t::sim {

// The floors the plane flies on, like the ground and the train roofs of a
// runner (C05, decision 16): it stays on its floor until the world moves it.
inline constexpr i32 kGroundFloor = 0;
inline constexpr i32 kUpperFloor  = 1;
inline constexpr i32 kFloorCount  = 2;

// Everything that shapes how the plane flies, in one place so it can be
// tuned live later (C19). Starting values: to be tuned by eye (C05 pauses).
struct FlightSettings {
    // The grid the plane moves on. 46 m between lanes, chosen by the user
    // at C05's first pause; written into lanes.hpp (and the heights below
    // into it) in C05 T3.
    Lanes lanes = {.lane_spacing = 46.0f};

    // Heights of the plane's centre above the ground (decision 22), from
    // C22's 18 m step. The model's centre is 7.75 m above its wheels: a
    // ducking plane on the ground floor keeps its wheels about 4 m up.
    f32 ground_height = 18.0f; // the ground floor
    f32 upper_height  = 54.0f; // the upper floor, two steps higher
    f32 jump_height   = 18.0f; // a jump's top, above the floor: over a low obstacle
    f32 duck_depth    = 6.0f;  // a duck's bottom, below the floor

    // Changing lanes is short and crisp: fast at the start, soft on arrival
    // (decision 2). The time is for one lane; a longer or shorter move
    // (a change of mind halfway) scales it, down to half.
    f32        lane_change_time = 0.2f; // seconds
    anim::Ease lane_change_ease = anim::Ease::QuadOut;

    // Up jumps (decision 18): a quick rise that slows like a thrown ball,
    // then a faster, gravity-like fall back onto the floor.
    f32        jump_rise_time = 0.28f;
    anim::Ease jump_rise_ease = anim::Ease::QuadOut;
    f32        jump_fall_time = 0.32f;
    anim::Ease jump_fall_ease = anim::Ease::QuadIn;
    // Down ducks: a dip, a hold under, a rise back onto the floor.
    f32        duck_down_time = 0.12f;
    anim::Ease duck_down_ease = anim::Ease::QuadOut;
    f32        duck_hold_time = 0.36f;
    f32        duck_up_time   = 0.14f;
    anim::Ease duck_up_ease   = anim::Ease::SineInOut;
    // Down during a jump: slammed down, this long from the jump's top.
    f32 slam_time = 0.12f;

    // Moving from one floor to the other (the world's ramps and roofs,
    // decision 17): a smooth climb, a gravity-like drop.
    f32        floor_rise_time = 0.5f;
    anim::Ease floor_rise_ease = anim::Ease::SineInOut;
    f32        floor_fall_time = 0.45f;
    anim::Ease floor_fall_ease = anim::Ease::QuadIn;

    // A move against the grid's edge bounces off the wall (decision 19):
    // a kick towards it, sprung back into the lane.
    f32 bump_speed     = 100.0f; // m/s towards the wall
    f32 bump_frequency = 2.5f;   // Hz
    f32 bump_damping   = 0.35f;

    // The speed rises with the time played, then levels off (decision 20).
    // Provisional curve: the real one is tuned with the obstacles (C09).
    f32        start_speed     = 130.0f; // m/s
    f32        top_speed       = 240.0f; // m/s
    f32        speed_ramp_time = 120.0f; // seconds of play to reach top_speed
    anim::Ease speed_ease      = anim::Ease::SineOut;

    // Height of floor `floor`'s plane centre.
    [[nodiscard]] constexpr f32 floor_height(i32 floor) const noexcept {
        return floor == kUpperFloor ? upper_height : ground_height;
    }
};

// What the plane is doing up and down, on its floor.
enum class Hop : u8 {
    None,     // flying on the floor
    Rise,     // jumping up
    Fall,     // coming back down onto the floor
    Duck,     // dipping under the floor (or slammed down from a jump)
    DuckHold, // staying under
    DuckUp,   // rising back onto the floor
};

// The plane's flight, part of the simulation's state: where it really is,
// even halfway between two lanes (decision 1: collisions will test this
// position, C06). Trivially copyable, so the view can blend two of them.
//
//     Flight flight = Flight::start(settings);
//     flight.apply(Command::Left, settings);
//     flight.advance(kStep, settings);
//     draw_plane_at(flight.position());
struct Flight {
    f64     distance    = 0.0; // flown along +z, metres
    f32     speed       = 0.0f;
    Seconds flying_time = 0.0; // what the speed ramp follows

    // Where the plane is across the grid: x (+x on the left, seen from
    // behind) and y, metres; floor_y is the height of the floor under it
    // (y without the jump or the duck).
    f32  x       = 0.0f;
    f32  y       = 0.0f;
    f32  floor_y = 0.0f;
    Vec2 velocity{}; // of x and y, m/s, over the last step

    // The lane it moves to (0 left, 1 middle, 2 right) and the floor it
    // flies on (kGroundFloor, kUpperFloor): targets, reached by the moves.
    i32 lane  = 1;
    i32 floor = kGroundFloor;

    anim::Tween<f32>  sideways; // x without the bump, towards `lane`
    anim::Tween<f32>  climb;    // floor_y, towards `floor`
    Hop               hop = Hop::None;
    anim::Tween<f32>  hop_move; // y - floor_y during a jump or a duck
    Seconds           duck_left = 0.0;
    anim::Spring<f32> bump; // x off the lane after hitting the wall

    // Commands refused at the grid's edge (decision 19): each bounces the
    // plane off the wall, and C06 will count them.
    u32     edge_bumps = 0;
    Command last_bump  = Command::Left; // meaningful once edge_bumps > 0

    // A plane on the ground floor in the middle lane, `distance` metres along.
    [[nodiscard]] static Flight start(const FlightSettings& settings, f64 distance = 0.0) noexcept;

    // Turns towards a new target at once, even in the middle of a move
    // (decision 3). Returns false for a command it refuses: a move off the
    // grid's edge (counted in edge_bumps), up while already jumping, or
    // Pause (not a move). SwitchFloor is the provisional test command.
    bool apply(Command command, const FlightSettings& settings) noexcept;

    // Moves the plane to floor `next` (what the world's ramps and roofs will
    // do, decision 17): a climb or a drop, whatever it is doing on top.
    void set_floor(i32 next, const FlightSettings& settings) noexcept;

    void advance(Seconds dt, const FlightSettings& settings) noexcept;

    [[nodiscard]] Vec3d position() const noexcept { return {x, y, distance}; }

    // 0 at the start speed, 1 at the top speed: what the view widens the
    // field of view with.
    [[nodiscard]] f32 speed_factor(const FlightSettings& settings) const noexcept;
};

} // namespace g2t::sim
