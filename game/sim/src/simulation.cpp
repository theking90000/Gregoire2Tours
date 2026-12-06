#include <g2t/core/assert.hpp>
#include <g2t/sim/simulation.hpp>

#include <algorithm>

namespace g2t::sim {

Simulation::Simulation(u64 seed) : seed_(seed) {
    current_.lab = lab_.state();
    previous_    = current_;
}

bool Simulation::push(TimedCommand command) noexcept {
    if (!commands_.empty()) {
        command.time = std::max(command.time, commands_[commands_.size() - 1].time);
    }
    return commands_.push(command);
}

void Simulation::step(Seconds dt) noexcept {
    G2T_ASSERT(dt > 0.0, "the simulation only moves forward");
    previous_ = current_;
    current_.tick += 1;
    current_.time += dt;

    while (!commands_.empty() && commands_.front().time <= current_.time) {
        apply(commands_.front().command);
        commands_.pop();
    }

    if (current_.paused) {
        return;
    }
    current_.play_time += dt;
    current_.flight.advance(dt);
    lab_.step(static_cast<f32>(dt));
    current_.lab = lab_.state();
}

void Simulation::apply(Command command) noexcept {
    current_.command_count += 1;
    current_.last_command      = command;
    current_.last_command_tick = current_.tick;

    if (command == Command::Pause) {
        current_.paused = true;
    } else if (current_.paused) {
        current_.paused = false; // the resuming command does not move: the player
                                 // first needs to see the game again
    } else {
        current_.grid.apply(command);
        current_.flight.apply(command);
    }
}

} // namespace g2t::sim
