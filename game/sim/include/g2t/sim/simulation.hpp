#pragma once

#include <g2t/core/fixed_queue.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/sim/command.hpp>
#include <g2t/sim/flight.hpp>

#include <array>
#include <span>

namespace g2t::sim {

// The moves the plane made during one step (C17, decision 6: what the sound
// and later the vibrations hear): the direction commands it took, in
// order; never one it refused (a move into the wall, a jump in mid-air,
// anything while paused). A step brings a few at most; more are dropped.
struct Moves {
    static constexpr usize kMax = 4;

    std::array<Command, kMax> items{};
    u8                        count = 0;

    constexpr void add(Command command) noexcept {
        if (count < items.size()) {
            items.at(count++) = command;
        }
    }
    [[nodiscard]] std::span<const Command> view() const noexcept { return {items.data(), count}; }
};

// Everything the view needs to draw one moment of the game. Kept small and
// trivially copyable: the simulation holds the previous and the current one
// so the view can interpolate between them.
struct State {
    u64     tick = 0;   // fixed steps simulated so far, paused or not
    Seconds time = 0.0; // simulated time, tick * step; keeps running during a pause

    // Pause: the game stands still (play_time, flight) while commands
    // keep being timed and applied. Pause pauses, whatever the state (a focus
    // loss must never resume); Resume or any direction command resumes,
    // without moving.
    bool    paused    = false;
    Seconds play_time = 0.0; // time spent playing: what the animations follow

    Flight flight; // the plane

    // Collisions (C06). What the plane touched during the last step, the
    // wall included; what holds it while flight.held (a front contact);
    // when that began. The rules read these.
    Contacts contacts;
    Contact  blocker;
    // The moves taken during the last step (C17).
    Moves moves;
    u64   held_since = 0; // tick

    // Obstacles the plane passes through (Simulation::release), and the ones
    // it overlaps (reported once, not at every step), until they are left.
    std::array<ObstacleId, 4> ghosts{};
    std::array<ObstacleId, 4> touching{};

    // Commands applied so far, for tests and debugging.
    u32     command_count     = 0;
    Command last_command      = Command::Pause; // meaningful once command_count > 0
    u64     last_command_tick = 0;
};

// What the world provides to the simulation; everything must outlive it.
struct Environment {
    const Ground*     ground    = &kFlatGround;  // the surface: ramps, roofs
    const Obstacles*  obstacles = &kNoObstacles; // what can be run into
    const ShapeTable* shapes    = nullptr;       // their boxes (needed with obstacles)
};

// The world's obstacles over the ducking plane (Ceiling, C07 T7): a box in
// the plane's column (its x range, from its rear to `ahead` past its nose)
// whose bottom is above the plane's belly and whose top is above its back.
// The simulation and the world's validator use it alike. Never allocates.
//
//     const sim::Overhead overhead(environment, collision, time);
//     flight.advance(kStep, settings, *environment.ground, 1.0f, overhead);
class Overhead final : public Ceiling {
public:
    Overhead(const Environment& environment, const CollisionSettings& collision,
             Seconds time) noexcept
        : environment_(&environment), collision_(&collision), time_(time) {}

    [[nodiscard]] bool over(Vec3d at, f32 ahead) const noexcept override;

private:
    const Environment*       environment_; // not owned
    const CollisionSettings* collision_;
    Seconds                  time_ = 0.0;
};

// A boost of the plane's jumps (C25's super-jump): its height and its
// times (rise and fall) scaled. 1 and 1: the plain jump.
struct JumpBoost {
    f32 height = 1.0f;
    f32 time   = 1.0f;

    friend constexpr bool operator==(const JumpBoost&, const JumpBoost&) noexcept = default;
};

// Pure game logic: deterministic, no rendering, no platform.
//
// The clock, the plane's flight (C05), which the player's commands steer
// and pause, and its collisions with the world (C06). What they mean
// (crash, bump, the end of the game) is for the rules (game/rules).
class Simulation {
public:
    // `start_distance`: where the flight begins along z, in metres. A start
    // far from the world's origin shows the rendering's precision there
    // (C01's `--start-km`). `environment`: the ground and the obstacles.
    // `start_time`: the flight begins this far into the game's progression
    // (C09's `--start-time=`: the speed curve and the world's tiers).
    explicit Simulation(u64 seed, const FlightSettings& settings = {}, f64 start_distance = 0.0,
                        Environment environment = {}, const CollisionSettings& collision = {},
                        Seconds start_time = 0.0);

    // Queues a command for the first step that ends at or after its time.
    // Commands are expected in time order; an earlier one is treated as
    // arriving with the previous. Returns false, dropping it, when
    // kMaxPendingCommands are already waiting.
    [[nodiscard]] bool push(TimedCommand command) noexcept;

    // Advances by one fixed step, applying the commands due by its end.
    // `speed_scale`: the rules' slowdown after a bump (1: none).
    void step(Seconds dt, f32 speed_scale = 1.0f) noexcept;

    // The plane passes through `obstacle` until it has left it behind
    // (`--invincible`); lets go of the plane if it held it.
    void release(ObstacleId obstacle) noexcept;
    // Lets go of the plane, whatever holds it (a roof's front has no
    // obstacle to release).
    void let_go() noexcept;

    // The jumps from the next step on (C25: the rules' super-jump). A jump
    // in the air goes on under the new gravity: the rules change it on the
    // ground only.
    void boost_jump(JumpBoost boost) noexcept;
    // The afterburner (C25): up above everything, and back down. Nothing
    // collides while the plane soars (it is above every obstacle, and
    // passes through them on the way: the rules make it untouchable);
    // what it lands in, the rules let it through.
    void                    soar_up() noexcept;
    void                    soar_down() noexcept;
    [[nodiscard]] JumpBoost jump_boost() const noexcept { return boost_; }

    [[nodiscard]] const State&          previous() const noexcept { return previous_; }
    [[nodiscard]] const State&          current() const noexcept { return current_; }
    [[nodiscard]] u64                   seed() const noexcept { return seed_; }
    [[nodiscard]] const FlightSettings& settings() const noexcept { return settings_; }
    // What the plane flies with now: the settings, its jumps boosted.
    [[nodiscard]] const FlightSettings&    flying() const noexcept { return flying_; }
    [[nodiscard]] const Ground&            ground() const noexcept { return *environment_.ground; }
    [[nodiscard]] const Environment&       environment() const noexcept { return environment_; }
    [[nodiscard]] const CollisionSettings& collision() const noexcept { return collision_; }
    [[nodiscard]] usize pending_commands() const noexcept { return commands_.size(); }

private:
    void apply(Command command) noexcept;

    u64                                           seed_;
    FlightSettings                                settings_;
    FlightSettings                                flying_; // settings_, the jumps boosted
    JumpBoost                                     boost_;
    Environment                                   environment_; // not owned
    CollisionSettings                             collision_;
    State                                         previous_;
    State                                         current_;
    FixedQueue<TimedCommand, kMaxPendingCommands> commands_;
};

} // namespace g2t::sim
