#include <g2t/core/fixed_step.hpp>
#include <g2t/sim/simulation.hpp>

#include <doctest/doctest.h>

#include <span>
#include <vector>

using namespace g2t;

TEST_CASE("Simulation keeps the previous state for interpolation") {
    sim::Simulation simulation(42);
    simulation.step(kStep);
    simulation.step(kStep);

    CHECK(simulation.previous().tick == 1);
    CHECK(simulation.current().tick == 2);
    CHECK(simulation.current().time == doctest::Approx(2 * kStep));
}

TEST_CASE("Simulation is deterministic for a given seed") {
    sim::Simulation a(7);
    sim::Simulation b(7);
    for (int i = 0; i < 600; ++i) {
        a.step(kStep);
        b.step(kStep);
    }
    CHECK(a.current().tick == b.current().tick);
    CHECK(a.current().time == b.current().time);
}

namespace {

// A game's worth of commands, at awkward times (between step boundaries, on
// them, several in one step).
const std::vector<sim::TimedCommand>& scripted_commands() {
    static const std::vector<sim::TimedCommand> commands = [] {
        std::vector<sim::TimedCommand> result;
        constexpr sim::Command         kCycle[] = {
            sim::Command::Left, sim::Command::Up,    sim::Command::Right,
            sim::Command::Down, sim::Command::Pause,
        };
        Seconds time = 0.01;
        for (usize i = 0; i < 40; ++i) {
            result.push_back({.command = kCycle[i % 5], .time = time});
            time += (i % 3 == 0) ? 0.0021 : 0.137 + 0.01 * static_cast<Seconds>(i % 7);
        }
        result.push_back({.command = sim::Command::Left, .time = 10.0 * kStep}); // on a boundary
        return result;
    }();
    return commands;
}

// What the simulation looked like after every step: enough to see a command
// applied one step late.
struct Trace {
    std::vector<u32> command_counts;
    sim::State       final_state;
};

constexpr u64 kTicks = 600;

// Plays the commands the way the game loop does: frames of the given
// durations, each pushing the commands that fall before the end of the frame,
// then stepping.
Trace play(std::span<const Seconds> frame_times) {
    sim::Simulation simulation(7);
    FixedStepClock  clock;
    Trace           trace;
    usize           next     = 0;
    usize           frame    = 0;
    const auto&     commands = scripted_commands();
    while (simulation.current().tick < kTicks) {
        const u32     steps = clock.advance(frame_times[frame++ % frame_times.size()]);
        const Seconds sim_end =
            simulation.current().time + static_cast<Seconds>(steps) * kStep + clock.accumulated();
        while (next < commands.size() && commands[next].time <= sim_end) {
            REQUIRE(simulation.push(commands[next++]));
        }
        for (u32 i = 0; i < steps && simulation.current().tick < kTicks; ++i) {
            simulation.step(kStep);
            trace.command_counts.push_back(simulation.current().command_count);
        }
    }
    trace.final_state = simulation.current();
    return trace;
}

void check_same(const sim::State& a, const sim::State& b) {
    CHECK(a.tick == b.tick);
    CHECK(a.time == b.time);
    CHECK(a.command_count == b.command_count);
    CHECK(a.last_command == b.last_command);
    CHECK(a.last_command_tick == b.last_command_tick);
    CHECK(a.paused == b.paused);
    CHECK(a.play_time == b.play_time);
    CHECK(a.grid.column == b.grid.column);
    CHECK(a.grid.row == b.grid.row);
    CHECK(a.lab.target == b.lab.target);
    CHECK(a.lab.smooth_follower == b.lab.smooth_follower);
    CHECK(a.lab.spring_follower == b.lab.spring_follower);
    CHECK(a.lab.sequence_position == b.lab.sequence_position);
    CHECK(a.lab.sequence_size == b.lab.sequence_size);
}

} // namespace

TEST_CASE("a command is applied in the first step that ends at or after its time") {
    sim::Simulation simulation(1);
    REQUIRE(simulation.push({.command = sim::Command::Left, .time = 0.5 * kStep}));
    REQUIRE(simulation.push({.command = sim::Command::Up, .time = 2.0 * kStep}));
    REQUIRE(simulation.push({.command = sim::Command::Right, .time = 2.5 * kStep}));

    simulation.step(kStep);
    CHECK(simulation.current().command_count == 1);
    CHECK(simulation.current().last_command == sim::Command::Left);
    CHECK(simulation.current().last_command_tick == 1);

    simulation.step(kStep);
    CHECK(simulation.current().command_count == 2);
    CHECK(simulation.current().last_command == sim::Command::Up);
    CHECK(simulation.pending_commands() == 1);

    simulation.step(kStep);
    CHECK(simulation.current().command_count == 3);
    CHECK(simulation.current().last_command == sim::Command::Right);
    CHECK(simulation.current().last_command_tick == 3);
    CHECK(simulation.previous().command_count == 2);
}

TEST_CASE("several commands in one step are all applied, in order") {
    sim::Simulation simulation(1);
    REQUIRE(simulation.push({.command = sim::Command::Up, .time = 0.1 * kStep}));
    REQUIRE(simulation.push({.command = sim::Command::Down, .time = 0.2 * kStep}));
    simulation.step(kStep);
    CHECK(simulation.current().command_count == 2);
    CHECK(simulation.current().last_command == sim::Command::Down);
}

TEST_CASE("a late command is applied in the next step, after the ones before it") {
    sim::Simulation simulation(1);
    simulation.step(kStep);
    simulation.step(kStep);
    REQUIRE(simulation.push({.command = sim::Command::Up, .time = 0.5 * kStep}));
    REQUIRE(simulation.push({.command = sim::Command::Down, .time = 0.1 * kStep})); // out of order
    simulation.step(kStep);
    CHECK(simulation.current().command_count == 2);
    CHECK(simulation.current().last_command == sim::Command::Down);
}

TEST_CASE("pending commands are bounded") {
    sim::Simulation simulation(1);
    for (usize i = 0; i < sim::kMaxPendingCommands; ++i) {
        CHECK(simulation.push({.command = sim::Command::Left, .time = 1.0}));
    }
    CHECK_FALSE(simulation.push({.command = sim::Command::Right, .time = 1.0}));
}

TEST_CASE("same seed and same commands give the same game, however frames are split") {
    constexpr Seconds kSteady[]  = {kStep};
    constexpr Seconds kSlow[]    = {1.0 / 30.0};
    constexpr Seconds kFast[]    = {1.0 / 144.0};
    constexpr Seconds kJittery[] = {0.003, 0.021, 0.0167, 0.04, 0.0001, 0.011, 0.3, 0.008};

    const Trace reference = play(kSteady);
    REQUIRE(reference.final_state.tick == kTicks);
    CHECK(reference.final_state.command_count == scripted_commands().size());

    const std::span<const Seconds> splits[] = {kSlow, kFast, kJittery};
    for (const std::span<const Seconds> frames : splits) {
        const Trace other = play(frames);
        check_same(reference.final_state, other.final_state);
        CHECK(reference.command_counts == other.command_counts);
    }
}

TEST_CASE("CommandClock spreads a frame's events over the simulated span") {
    sim::CommandClock clock;
    clock.begin_frame(10.0, 0.0, 0.0); // first frame: nothing to spread over
    CHECK(clock.to_sim_time(9.0) == 0.0);

    clock.begin_frame(10.1, 1.0, 1.1); // 0.1 s of platform clock, 0.1 s simulated
    CHECK(clock.to_sim_time(10.0) == doctest::Approx(1.0));
    CHECK(clock.to_sim_time(10.05) == doctest::Approx(1.05));
    CHECK(clock.to_sim_time(10.1) == doctest::Approx(1.1));
    CHECK(clock.to_sim_time(9.0) == doctest::Approx(1.0));  // before the frame: clamped
    CHECK(clock.to_sim_time(11.0) == doctest::Approx(1.1)); // after it: clamped

    // A long frame (tab in the background) only advances the simulation by
    // the clamped frame time: its events are squeezed into it, in order.
    clock.begin_frame(15.1, 1.1, 1.35);
    CHECK(clock.to_sim_time(12.6) == doctest::Approx(1.225));
    CHECK(clock.to_sim_time(10.2) < clock.to_sim_time(15.0));
}

TEST_CASE("events stamped by the platform clock give the same game, however frames are split") {
    // Platform times at which the player gave commands.
    const auto& commands = scripted_commands();

    // The game loop: frames end at the given platform times, the platform
    // clock is exact (frame_time = time since the previous frame).
    const auto run = [&](std::span<const Seconds> frame_times) {
        sim::Simulation   simulation(7);
        FixedStepClock    clock;
        sim::CommandClock command_clock;
        Seconds           now   = 0.0;
        usize             next  = 0;
        usize             frame = 0;
        command_clock.begin_frame(now, 0.0, 0.0);
        while (simulation.current().tick < kTicks) {
            const Seconds frame_time = frame_times[frame++ % frame_times.size()];
            now += frame_time;
            const Seconds sim_begin = simulation.current().time + clock.accumulated();
            const u32     steps     = clock.advance(frame_time);
            const Seconds sim_end   = simulation.current().time +
                                      static_cast<Seconds>(steps) * kStep + clock.accumulated();
            command_clock.begin_frame(now, sim_begin, sim_end);
            while (next < commands.size() && commands[next].time <= now) {
                REQUIRE(simulation.push({.command = commands[next].command,
                                         .time = command_clock.to_sim_time(commands[next].time)}));
                ++next;
            }
            for (u32 i = 0; i < steps && simulation.current().tick < kTicks; ++i) {
                simulation.step(kStep);
            }
        }
        return simulation.current();
    };

    constexpr Seconds kSteady[]  = {kStep};
    constexpr Seconds kJittery[] = {0.003, 0.021, 0.0167, 0.04, 0.0001, 0.011, 0.008};
    const sim::State  a          = run(kSteady);
    const sim::State  b          = run(kJittery);
    CHECK(a.command_count == commands.size());
    check_same(a, b);
}
