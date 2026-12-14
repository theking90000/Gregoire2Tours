#include <g2t/core/assert.hpp>
#include <g2t/sim/simulation.hpp>

#include "collide.hpp"

#include <algorithm>

namespace g2t::sim {

Simulation::Simulation(u64 seed, const FlightSettings& settings, f64 start_distance,
                       Environment environment, const CollisionSettings& collision,
                       Seconds start_time)
    : seed_(seed), settings_(settings), flying_(settings), environment_(environment),
      collision_(collision) {
    G2T_ASSERT(environment_.ground != nullptr && environment_.obstacles != nullptr,
               "a simulation needs a ground and obstacles (kFlatGround, kNoObstacles)");
    current_.flight = Flight::start(settings_, start_distance, *environment_.ground, start_time);
    previous_       = current_;
}

bool Simulation::push(TimedCommand command) noexcept {
    if (!commands_.empty()) {
        command.time = std::max(command.time, commands_[commands_.size() - 1].time);
    }
    return commands_.push(command);
}

void Simulation::step(Seconds dt, f32 speed_scale) noexcept {
    G2T_ASSERT(dt > 0.0, "the simulation only moves forward");
    previous_ = current_;
    current_.tick += 1;
    current_.time += dt;
    current_.contacts = {};
    current_.moves    = {};

    while (!commands_.empty() && commands_.front().time <= current_.time) {
        apply(commands_.front().command);
        commands_.pop();
    }

    if (current_.paused) {
        return;
    }
    current_.play_time += dt;
    const Flight   before = current_.flight;
    const Overhead overhead(environment_, collision_, current_.time);
    current_.flight.advance(dt, flying_, *environment_.ground, speed_scale, overhead);
    if (before.soar == Soar::None && current_.flight.soar == Soar::None) {
        collide(current_, before, current_.time - dt, dt, environment_, collision_, flying_);
    }
}

void Simulation::release(ObstacleId obstacle) noexcept {
    if (!obstacle.is_valid()) {
        return;
    }
    if (std::ranges::find(current_.ghosts, obstacle) == current_.ghosts.end()) {
        for (ObstacleId& slot : current_.ghosts) {
            if (!slot.is_valid()) {
                slot = obstacle;
                break;
            }
        }
    }
    if (current_.flight.held && current_.blocker.obstacle == obstacle) {
        current_.flight.held = false;
        current_.blocker     = {};
    }
}

void Simulation::boost_jump(JumpBoost boost) noexcept {
    boost_                    = boost;
    flying_                   = settings_;
    flying_.lanes.jump_height = settings_.lanes.jump_height * boost.height;
    flying_.jump_rise_time    = settings_.jump_rise_time * boost.time;
    flying_.jump_fall_time    = settings_.jump_fall_time * boost.time;
}

void Simulation::soar_up() noexcept {
    current_.flight.soar_up(flying_);
    current_.blocker = {};
}

void Simulation::soar_down() noexcept {
    current_.flight.soar_down(flying_);
}

void Simulation::let_go() noexcept {
    current_.flight.held = false;
    current_.blocker     = {};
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
    } else if (command != Command::Resume) {
        const u32 edge_bumps = current_.flight.edge_bumps;
        if (current_.flight.apply(command, flying_)) {
            current_.moves.add(command);
        }
        if (current_.flight.edge_bumps != edge_bumps) {
            const f32 side = current_.flight.last_bump == Command::Left ? -1.0f : 1.0f;
            current_.contacts.add({
                .source   = ContactSource::Wall,
                .face     = Face::Side,
                .obstacle = {},
                .lane     = -1,
                .normal   = {side, 0.0f, 0.0f},
                .distance = current_.flight.distance,
                .landed   = false,
            });
        }
    }
}

} // namespace g2t::sim
