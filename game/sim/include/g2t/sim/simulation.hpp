#pragma once

#include <g2t/core/fixed_queue.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/animation_lab.hpp>
#include <g2t/sim/command.hpp>
#include <g2t/sim/demo_flight.hpp>
#include <g2t/sim/grid_demo.hpp>

namespace g2t::sim {

// Everything the view needs to draw one moment of the game. Kept small and
// trivially copyable: the simulation holds the previous and the current one
// so the view can interpolate between them.
struct State {
    u64     tick = 0;   // fixed steps simulated so far, paused or not
    Seconds time = 0.0; // simulated time, tick * step; keeps running during a pause

    // Pause: the game stands still (play_time, lab, grid) while commands
    // keep being timed and applied. Pause pauses, whatever the state (a focus
    // loss must never resume); any direction command resumes, without moving.
    bool    paused    = false;
    Seconds play_time = 0.0; // time spent playing: what the animations follow

    LabState   lab;    // provisional, until the real game state arrives
    GridDemo   grid;   // provisional too (C03, T7)
    DemoFlight flight; // provisional (C01): the demo scene's plane

    // Commands applied so far, for tests and debugging.
    u32     command_count     = 0;
    Command last_command      = Command::Pause; // meaningful once command_count > 0
    u64     last_command_tick = 0;
};

// Pure game logic: deterministic, no rendering, no platform.
//
// Bootstrap version: it advances the clock, the animation lab and the grid
// demo, which the player's commands move and pause. Planes, obstacles and
// collisions land here next.
class Simulation {
public:
    explicit Simulation(u64 seed);

    // Queues a command for the first step that ends at or after its time.
    // Commands are expected in time order; an earlier one is treated as
    // arriving with the previous. Returns false, dropping it, when
    // kMaxPendingCommands are already waiting.
    [[nodiscard]] bool push(TimedCommand command) noexcept;

    // Advances by one fixed step, applying the commands due by its end.
    void step(Seconds dt) noexcept;

    [[nodiscard]] const State& previous() const noexcept { return previous_; }
    [[nodiscard]] const State& current() const noexcept { return current_; }
    [[nodiscard]] u64          seed() const noexcept { return seed_; }
    [[nodiscard]] usize        pending_commands() const noexcept { return commands_.size(); }

private:
    void apply(Command command) noexcept;

    u64                                           seed_;
    State                                         previous_;
    State                                         current_;
    AnimationLab                                  lab_;
    FixedQueue<TimedCommand, kMaxPendingCommands> commands_;
};

} // namespace g2t::sim
