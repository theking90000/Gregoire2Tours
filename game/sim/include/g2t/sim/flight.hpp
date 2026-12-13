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

// Everything that shapes how the plane flies, in one place so it can be
// tuned live later (C19). Starting values: to be tuned by eye (C05 pauses).
struct FlightSettings {
    // The grid the plane moves on, and its heights (C05 T3: lanes.hpp,
    // from tools/assets/lanes.mjs): ground_height above the surface under
    // the plane (Ground), upper_height, jump_height, duck_depth.
    Lanes lanes = kLanes;

    // Changing lanes is short and crisp: fast at the start, soft on arrival
    // (decision 2). The time is for one lane; a longer or shorter move
    // (a change of mind halfway) scales it, down to half.
    f32        lane_change_time = 0.2f; // seconds
    anim::Ease lane_change_ease = anim::Ease::QuadOut;

    // Up jumps along an uneven parabola (decisions 28, 38): an abrupt
    // take-off and a quick rise to the top in jump_rise_time, then a
    // softer fall back to the surface in jump_fall_time. Each half under
    // its own constant gravity (derived below), joined at the top without
    // a break: the vertical speed goes through zero there, never stays
    // near it. The fall's gravity also drops the plane off a roof's end.
    f32 jump_rise_time = 0.34f; // C06 T5 (tempo 1): a quicker rise,
    f32 jump_fall_time = 0.50f; // a franker fall, a higher top
    // Down during a jump: thrown down at this speed, then ducks on landing.
    f32 slam_speed = 150.0f; // m/s

    // Down ducks: a dip, a hold under, a rise back.
    f32        duck_down_time = 0.12f;
    anim::Ease duck_down_ease = anim::Ease::QuadOut;
    f32        duck_hold_time = 0.36f;
    f32        duck_up_time   = 0.14f;
    anim::Ease duck_up_ease   = anim::Ease::SineInOut;

    // A surface that steps up under the plane (a lane change onto a roof,
    // a step of a stair) lifts it smoothly: this long per
    // (lanes.upper_height - lanes.ground_height) metres. Continuous ramps are followed
    // exactly; a surface that falls away is left by gravity.
    f32        step_up_time = 0.5f;
    anim::Ease step_up_ease = anim::Ease::SineInOut;

    // A move into the grid's wall (decisions 30, 39): the plane leaves its
    // lane towards the wall and comes straight back, with a slight
    // overshoot.
    f32        impact_depth     = 0.45f; // of a lane spacing
    f32        impact_out_time  = 0.12f;
    anim::Ease impact_out_ease  = anim::Ease::QuadOut;
    f32        impact_back_time = 0.32f;
    anim::Ease impact_back_ease = anim::Ease::BackOut;

    // Hitting the top or the bottom of something floating (a balloon, a
    // crane's jib: C06, decision 22) throws the plane up or down at this
    // speed.
    f32 bounce_speed = 30.0f; // m/s

    // The afterburner (C25, decision 9): the plane climbs to soar_height
    // (its centre, above the floor: over every tower, capped at +220 m by
    // C07), flies there, then comes back down to the surface under it.
    // Neither jumps nor ducks up there; lane changes only.
    f32        soar_height    = 260.0f; // m
    f32        soar_rise_time = 1.3f;   // s, from wherever it was
    f32        soar_fall_time = 1.1f;   // s, down to the surface (which may change)
    anim::Ease soar_ease      = anim::Ease::SineInOut;
    // The speed rises with the time played, then levels off (decision 20).
    // Tuned with C06's playtest obstacles (tempo 1, +15 %
    // over C05); the final curve comes with the world's obstacles (C09).
    f32        start_speed     = 150.0f; // m/s
    f32        top_speed       = 275.0f; // m/s
    f32        speed_ramp_time = 120.0f; // seconds of play to reach top_speed
    anim::Ease speed_ease      = anim::Ease::SineOut;

    // The jump's constants: up at jump_speed(), slowed by rise_gravity()
    // to the top, then down by fall_gravity().
    [[nodiscard]] constexpr f32 jump_speed() const noexcept {
        return 2.0f * lanes.jump_height / jump_rise_time;
    }
    [[nodiscard]] constexpr f32 rise_gravity() const noexcept {
        return jump_speed() / jump_rise_time;
    }
    [[nodiscard]] constexpr f32 fall_gravity() const noexcept {
        return 2.0f * lanes.jump_height / (jump_fall_time * jump_fall_time);
    }
    // From take-off to landing, on a flat surface.
    [[nodiscard]] constexpr f32 jump_time() const noexcept {
        return jump_rise_time + jump_fall_time;
    }
    // How high a jump from a flat surface has taken the plane `time`
    // seconds after its take-off: the arc Flight::advance flies (0 before
    // and after it). What the world lays its arcs of coins along (C11).
    [[nodiscard]] constexpr f32 jump_lift(f32 time) const noexcept {
        if (time <= 0.0f || time >= jump_time()) {
            return 0.0f;
        }
        if (time <= jump_rise_time) {
            return (jump_speed() * time) - (0.5f * rise_gravity() * time * time);
        }
        const f32 falling = time - jump_rise_time;
        return lanes.jump_height - (0.5f * fall_gravity() * falling * falling);
    }

    // The speed after `flying_time` seconds of play, without any slowdown:
    // what the plane flies at, and what the world plans its rows with (C07).
    [[nodiscard]] f32 speed_at(Seconds flying_time) const noexcept;
};

// What hangs over the ducking plane (C07 T7): a duck does not end under
// something, so that ducking a little early under a helicopter or a jib is
// no crash; the plane rises once out from under it. The world's obstacles
// answer (sim::Overhead, simulation.hpp), for the simulation and the
// world's validator alike.
class Ceiling {
public:
    // Whether something stands over the plane's box centred at `at` (its
    // ducked position), from its rear to `ahead` metres past its nose: in
    // its column, its bottom above the plane's belly.
    [[nodiscard]] virtual bool over(Vec3d at, f32 ahead) const noexcept = 0;

protected:
    Ceiling()                          = default;
    Ceiling(const Ceiling&)            = default;
    Ceiling(Ceiling&&)                 = default;
    Ceiling& operator=(const Ceiling&) = default;
    Ceiling& operator=(Ceiling&&)      = default;
    ~Ceiling()                         = default; // never owned through a Ceiling
};

// Nothing overhead: a duck lasts its set time.
class NoCeiling final : public Ceiling {
public:
    [[nodiscard]] bool over(Vec3d /*at*/, f32 /*ahead*/) const noexcept override { return false; }
};

inline constexpr NoCeiling kNoCeiling{};

// The top of an obstacle the plane landed on (C06, decision 21): it rides
// there, its box resting on the top, until it leaves it (past its end, or
// off its side), then falls. Moves with the obstacle.
struct Perch {
    bool active = false;
    f32  ride   = 0.0f; // the plane's centre y while on it
    f64  until  = 0.0;  // along z: the plane's rear leaves the top there
    f32  min_x  = 0.0f; // the plane's centre x over the top
    f32  max_x  = 0.0f;
    Vec3 velocity{}; // the obstacle's (x and z followed)
};

// What the plane is doing up and down.
enum class Hop : u8 {
    None,     // riding the surface
    Air,      // jumping, or falling off a roof: under gravity (AirPhase)
    Duck,     // dipping under the riding height
    DuckHold, // staying under (longer while something is over it: Ceiling)
    DuckUp,   // rising back
};

// The afterburner's flight (C25, decision 9): above everything.
enum class Soar : u8 {
    None,   // the plane's usual flight
    Rise,   // climbing to FlightSettings::soar_height
    Cruise, // flying there
    Fall,   // coming back down to the surface
};

// The halves of a jump (decision 38), each under its own gravity.
enum class AirPhase : u8 {
    Rise, // fast up
    Fall, // back down (also off a roof's end, or thrown down)
};

// The plane's flight, part of the simulation's state: where it really is,
// even halfway between two lanes (decision 1: the collisions of C06 test
// this position). Trivially copyable, so the view can blend two of them.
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

    // The lane it moves to (0 left, 1 middle, 2 right).
    i32 lane = 1;
    // The lane it was in when it last changed lanes: where a bump against
    // the side of an obstacle sends it back (C06).
    i32 from_lane = 1;

    anim::Tween<f32> sideways; // x without the impact, towards `lane`
    Hop              hop             = Hop::None;
    f32              vertical_speed  = 0.0f; // m/s, in the air
    AirPhase         air_phase       = AirPhase::Fall;
    f32              carry_speed     = 0.0f; // the ramp's climb at take-off, m/s
    bool             duck_on_landing = false;
    anim::Tween<f32> duck;            // y below the riding height, while ducking
    Seconds          duck_left = 0.0; // of the hold; 0 while held longer (Ceiling)
    anim::Tween<f32> step_up;         // y below a surface that just stepped up (<= 0)

    // A move into the grid's wall (decision 30): out towards the wall, then
    // back. The rules count edge_bumps as bumps (C06).
    anim::Tween<f32> impact; // x off the lane
    bool             impact_returning = true;
    u32              edge_bumps       = 0;
    Command          last_bump        = Command::Left; // meaningful once edge_bumps > 0

    // Bumps against the side of an obstacle or a roof (C06), and the way the
    // last one threw the plane (+1 towards +x, the left; -1 the right).
    u32 side_bumps     = 0;
    f32 last_side_bump = 0.0f;

    // Held against the front of what it ran into (C06): it stops moving
    // along z, still moves across and up and down, until it gets clear or
    // the rules call it a crash.
    bool held = false;

    // On the top of an obstacle (C06, decision 21).
    Perch perch;
    // The afterburner (C25): up there, its climb or its descent (`soar_from`
    // the height it left, `soar_progress` 0 to 1 over the move).
    Soar             soar      = Soar::None;
    f32              soar_from = 0.0f;
    anim::Tween<f32> soar_progress;

    // A plane riding the surface of lane `lane` (the middle one at the
    // start of a game), `distance` metres along, `flying_time` seconds into
    // the game's progression (C09's `--start-time=`: the speed curve starts
    // there).
    [[nodiscard]] static Flight start(const FlightSettings& settings, f64 distance = 0.0,
                                      const Ground& ground = kFlatGround, Seconds flying_time = 0.0,
                                      i32 lane = 1) noexcept;

    // Turns towards a new target at once, even in the middle of a move
    // (decision 3). Returns false for a command it refuses: a move into the
    // grid's wall (counted in edge_bumps), up in the air, or Pause.
    bool apply(Command command, const FlightSettings& settings) noexcept;

    // `ground`: the surface under the lanes (the world's ramps and roofs).
    // `speed_scale`: the rules' slowdown after a bump (C06), 1 otherwise.
    // `ceiling`: what a duck must not rise into (C07 T7): at the end of its
    // hold, the plane stays under while something is over it, its rise
    // included (duck_up_time ahead), then rises.
    void advance(Seconds dt, const FlightSettings& settings, const Ground& ground = kFlatGround,
                 f32 speed_scale = 1.0f, const Ceiling& ceiling = kNoCeiling) noexcept;

    // Thrown back by the side of something it ran into (C06), from `touch_x`
    // (the plane's x when it touched): back to the lane it came from, or,
    // if it was not changing lanes, away (`away`: +1 towards +x, -1
    // towards -x) and back, like against the wall.
    void bump_side(f32 touch_x, f32 away, const FlightSettings& settings) noexcept;

    // The afterburner (C25): climbs from where it is (a jump, a duck, a
    // top or a descent are left at once) and stays up there; asked while
    // already up, nothing changes.
    void soar_up(const FlightSettings& settings) noexcept;
    // Comes back down to the surface under it (riding again once there).
    void soar_down(const FlightSettings& settings) noexcept;
    // How far into the afterburner's flight it is, eased (C25): 0 riding,
    // rising to 1 as it climbs, 1 up there, back to 0 as it comes down.
    // The rules' speed boost follows it, the view's sense of speed too.
    [[nodiscard]] f32 soar_share(const FlightSettings& settings) const noexcept;

    // Landed on the top of an obstacle (C06, decision 21): rides on `top`
    // from now on, at once (no bounce, no lift).
    void land_on(const Perch& top) noexcept;

    // Thrown up (`up`) or down by the top or bottom of something floating
    // (C06, decision 22), from height `touch_y`: in the air from there.
    void bounce(f32 touch_y, bool up, const FlightSettings& settings) noexcept;

    [[nodiscard]] Vec3d position() const noexcept { return {x, y, distance}; }

    // The lane under the plane: the nearest to its centre (between 0 and 2).
    [[nodiscard]] i32 lane_under(const FlightSettings& settings) const noexcept;

    // 0 at the start speed, 1 at the top speed: what the view widens the
    // field of view with.
    [[nodiscard]] f32 speed_factor(const FlightSettings& settings) const noexcept;
};

} // namespace g2t::sim
