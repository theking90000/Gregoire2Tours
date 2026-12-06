#pragma once

#include <g2t/core/fixed_queue.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/animation_lab.hpp>
#include <g2t/sim/command.hpp>

namespace g2t::sim {

// Everything the view needs to draw one moment of the game. Kept small and
// trivially copyable: the simulation holds the previous and the current one
// so the view can interpolate between them.
struct State {
    u64      tick = 0;   // fixed steps simulated so far
    Seconds  time = 0.0; // simulated time, tick * step
    LabState lab;        // provisional, until the real game state arrives

    // Commands applied so far. Provisional too: the plane (C05) and the
    // pause (C13) will act on them; for now they are only recorded.
    u32     command_count     = 0;
    Command last_command      = Command::Pause; // meaningful once command_count > 0
    u64     last_command_tick = 0;
};

// Pure game logic: deterministic, no rendering, no platform.
//
// Bootstrap version: it advances the clock and the animation lab, and records
// the player's commands. Planes, obstacles and collisions land here next.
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
