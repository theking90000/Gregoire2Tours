#pragma once

#include <g2t/core/fixed_queue.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/command.hpp>
#include <g2t/sim/flight.hpp>

namespace g2t::sim {

// Everything the view needs to draw one moment of the game. Kept small and
// trivially copyable: the simulation holds the previous and the current one
// so the view can interpolate between them.
struct State {
    u64     tick = 0;   // fixed steps simulated so far, paused or not
    Seconds time = 0.0; // simulated time, tick * step; keeps running during a pause

    // Pause: the game stands still (play_time, flight) while commands
    // keep being timed and applied. Pause pauses, whatever the state (a focus
    // loss must never resume); any direction command resumes, without moving.
    bool    paused    = false;
    Seconds play_time = 0.0; // time spent playing: what the animations follow

    Flight flight; // the plane

    // Commands applied so far, for tests and debugging.
    u32     command_count     = 0;
    Command last_command      = Command::Pause; // meaningful once command_count > 0
    u64     last_command_tick = 0;
};

// Pure game logic: deterministic, no rendering, no platform.
//
// For now: the clock and the plane's flight (C05), which the player's
// commands steer and pause. Obstacles and collisions land here next (C06).
class Simulation {
public:
    // `start_distance`: where the flight begins along z, in metres. A start
    // far from the world's origin shows the rendering's precision there
    // (C01's `--start-km`). `ground`: the surface the plane rides on (the
    // world's ramps and roofs); it must outlive the simulation.
    explicit Simulation(u64 seed, const FlightSettings& settings = {}, f64 start_distance = 0.0,
                        const Ground& ground = kFlatGround);

    // Queues a command for the first step that ends at or after its time.
    // Commands are expected in time order; an earlier one is treated as
    // arriving with the previous. Returns false, dropping it, when
    // kMaxPendingCommands are already waiting.
    [[nodiscard]] bool push(TimedCommand command) noexcept;

    // Advances by one fixed step, applying the commands due by its end.
    void step(Seconds dt) noexcept;

    [[nodiscard]] const State&          previous() const noexcept { return previous_; }
    [[nodiscard]] const State&          current() const noexcept { return current_; }
    [[nodiscard]] u64                   seed() const noexcept { return seed_; }
    [[nodiscard]] const FlightSettings& settings() const noexcept { return settings_; }
    [[nodiscard]] const Ground&         ground() const noexcept { return *ground_; }
    [[nodiscard]] usize pending_commands() const noexcept { return commands_.size(); }

private:
    void apply(Command command) noexcept;

    u64                                           seed_;
    FlightSettings                                settings_;
    const Ground*                                 ground_; // not owned
    State                                         previous_;
    State                                         current_;
    FixedQueue<TimedCommand, kMaxPendingCommands> commands_;
};

} // namespace g2t::sim
