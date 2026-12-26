#include <g2t/core/assert.hpp>
#include <g2t/core/log.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/math/vec3d.hpp>
#include <g2t/core/random.hpp>
#include <g2t/rules/game.hpp>

#include <algorithm>
#include <bit>
#include <cmath>

namespace g2t::rules {

namespace {

void log_contact(const sim::Contact& contact, std::string_view what) noexcept {
    if (contact.source == sim::ContactSource::Obstacle) {
        log::info("rules: {} ({} of obstacle {}) at {:.1f} m", what, sim::name(contact.face),
                  contact.obstacle.value, contact.distance);
    } else {
        log::info("rules: {} ({} of the {}) at {:.1f} m", what, sim::name(contact.face),
                  sim::name(contact.source), contact.distance);
    }
}

// `volume`, reaching no further than the afterburner lets it under the
// plane while it soars.
[[nodiscard]] Box soaring(Box volume, const RulesSettings& settings, sim::Soar soar) noexcept {
    if (soar != sim::Soar::None) {
        volume.min.y = std::max(volume.min.y, -settings.power_ups.soar_reach);
    }
    return volume;
}

} // namespace

Game::Game(u64 seed, const sim::FlightSettings& flight, sim::Environment environment,
           const sim::CollisionSettings& collision, const RulesSettings& settings,
           f64 start_distance, Seconds start_time)
    : first_seed_(seed), flight_(flight), environment_(environment), collision_(collision),
      settings_(settings), start_distance_(start_distance), start_time_(start_time),
      simulation_(seed, flight, start_distance, environment, collision, start_time) {
    start_game(0);
    previous_ = current_;
}

Game::Game(u64 seed, const sim::FlightSettings& flight, world::World& world,
           const sim::CollisionSettings& collision, const RulesSettings& settings,
           f64 start_distance, Seconds start_time)
    : first_seed_(seed), flight_(flight), environment_(world.environment()), world_(&world),
      collision_(collision), settings_(settings), start_distance_(start_distance),
      start_time_(start_time),
      simulation_(seed, flight, start_distance, environment_, collision, start_time) {
    start_game(0);
    previous_ = current_;
}

void Game::start_game(u32 game) noexcept {
    const u64     tick = current_.tick;
    const Seconds time = current_.time;
    // What the game that ends met is known to the next (C14, decision 5).
    if (world_ != nullptr) {
        world_->set_known_types(world_->known_types() | current_.met);
    }
    current_      = {};
    current_.tick = tick;
    current_.time = time;
    current_.game = game;
    current_.seed = next_seed_.value_or(game == 0 ? first_seed_ : mix64(first_seed_ + game));
    next_seed_.reset();
    current_.score.base             = score_base_;
    current_.score.multiplier       = score_base_;
    current_.start_time             = time;
    current_.score.points_per_metre = settings_.points_per_metre;
    bump_pending_                   = false;
    crash_pending_                  = false;
    if (world_ != nullptr) {
        world_->reset(current_.seed, start_distance_, start_time_); // this game's world
    }
    simulation_ = sim::Simulation(current_.seed, flight_, start_distance_, environment_, collision_,
                                  start_time_);
    if (game > 0) {
        log::info("rules: game {} ready (seed {:#x})", game + 1, current_.seed);
    }
}

bool Game::push(sim::TimedCommand command) noexcept {
    if (!commands_.empty()) {
        command.time = std::max(command.time, commands_[commands_.size() - 1].time);
    }
    return commands_.push(command);
}

void Game::step(Seconds dt, CarpetSupply* supply) noexcept {
    G2T_ASSERT(dt > 0.0, "the game only moves forward");
    previous_ = current_;
    events_.clear();
    current_.tick += 1;
    current_.time += dt;

    bool deploy_carpet = false;
    while (!commands_.empty() && commands_.front().time <= current_.time) {
        const auto command = commands_.front().command;
        if (command == sim::Command::Carpet) {
            deploy_carpet = can_deploy_carpet();
        } else {
            apply(command);
        }
        commands_.pop();
    }

    switch (current_.phase) {
    case Phase::Ready: break; // the plane waits
    case Phase::TakingOff:
        if (!current_.paused) {
            current_.phase_time += dt;
            // Half a step's margin: the sums of steps never fall exactly on
            // the time.
            if (current_.phase_time + (0.5 * dt) >= settings_.takeoff_time) {
                start_flight(sim::Command::Action);
            }
        }
        break;
    case Phase::Flying:
        fly(dt, deploy_carpet && current_.game == previous_.game ? supply : nullptr);
        break;
    case Phase::Crashing:
        if (!current_.paused) {
            current_.phase_time += dt;
            after_end_chase(dt);
            if (current_.phase_time >= settings_.crash_time) {
                current_.phase      = Phase::Over;
                current_.phase_time = 0.0;
            }
        }
        break;
    case Phase::Over:
        current_.phase_time += dt;
        after_end_chase(dt);
        break;
    }
}

void Game::after_end_chase(Seconds dt) noexcept {
    if (current_.chase == Chase::Absent) {
        return;
    }
    current_.chase_time += dt;
    // Jets that saw a crash fall back as after a clean flight.
    if (current_.chase == Chase::Leaving && current_.chase_time >= settings_.chase_leave) {
        current_.chase      = Chase::Absent;
        current_.chase_time = 0.0;
        log::info("rules: chase {}", name(current_.chase));
    }
}

void Game::bump_now() noexcept {
    if (current_.phase == Phase::Flying) {
        bump_pending_ = true;
    }
}

void Game::set_score_base(f32 base) noexcept {
    score_base_ = base;
    if (current_.phase == Phase::Ready || current_.phase == Phase::TakingOff) {
        current_.score.base       = base;
        current_.score.multiplier = base; // nothing acts before the flight
    }
}

void Game::play_seed(u64 seed) noexcept {
    next_seed_ = seed;
    log::info("rules: game {} on the world {:#x}",
              current_.phase == Phase::Ready ? current_.game + 1 : current_.game + 2, seed);
    if (current_.phase == Phase::Ready) {
        start_game(current_.game); // the waiting game, on that world
    }
}

void Game::crash_now() noexcept {
    if (current_.phase == Phase::Flying) {
        crash_pending_ = true;
    }
}

void Game::apply(sim::Command command) noexcept {
    using sim::Command;
    if (command == Command::Abandon) {
        // Given up from any phase, paused or not (C13: the pause menu); a
        // game still waiting has nothing to give up.
        if (current_.phase != Phase::Ready) {
            log::info("rules: game {} abandoned in {}", current_.game + 1, name(current_.phase));
            start_game(current_.game + 1);
        }
        return;
    }
    switch (current_.phase) {
    case Phase::Ready:
        if (command == Command::Pause || command == Command::Resume) {
            return; // nothing to pause yet (a focus loss, say)
        }
        if (settings_.takeoff_time > 0.0) {
            current_.phase      = Phase::TakingOff;
            current_.phase_time = 0.0;
            log::info("rules: game {} takes off", current_.game + 1);
            return; // the command only starts it, a move does not move
        }
        start_flight(command);
        return;
    case Phase::TakingOff:
        // Orders are ignored until the plane is in the air (decision 2); a
        // pause stops the take-off where it is.
        if (command == Command::Pause) {
            current_.paused = true;
        } else if (command == Command::Resume) {
            current_.paused = false;
        }
        return;
    case Phase::Flying:
        // The action does nothing in flight (C07, decision 12).
        if (command != Command::Action) {
            forward(command);
        }
        return;
    case Phase::Crashing:
        if (command == Command::Pause) {
            current_.paused = true;
        } else if (current_.paused) {
            current_.paused = false; // any other command resumes
        }
        return;
    case Phase::Over:
        if (command == Command::Action && current_.phase_time >= settings_.restart_guard) {
            start_game(current_.game + 1);
        }
        return;
    }
}

// The flight begins: at once from Ready (no take-off), or once the take-off
// is over (`command`: Action, nothing to forward).
void Game::start_flight(sim::Command command) noexcept {
    current_.phase      = Phase::Flying;
    current_.phase_time = 0.0;
    current_.paused     = false;
    log::info("rules: game {} starts", current_.game + 1);
    for (usize i = 0; i < world::kPowerUpCount; ++i) { // --bonus= (C25, decision 11)
        const auto power_up = static_cast<world::PowerUp>(i);
        if ((settings_.power_ups.start & world::power_up_bit(power_up)) != 0) {
            activate(power_up);
        }
    }
    if (command != sim::Command::Action) {
        forward(command); // a move starts the game and moves at once
    }
}

void Game::forward(sim::Command command) noexcept {
    // Applied in the simulation's next step: this one.
    if (!simulation_.push({.command = command, .time = simulation_.current().time})) {
        log::warning("rules: too many commands for the simulation, {} dropped", sim::name(command));
    }
}

void Game::fly(Seconds dt, CarpetSupply* request) noexcept {
    if (world_ != nullptr) {
        world_->advance(simulation_.current().flight.distance);
        current_.met = world_->met_types();
    }
    // The afterburner's boost (C25), eased in and out with its climb and
    // its descent.
    const f32 boost = lerp(1.0f, settings_.power_ups.soar_speed,
                           simulation_.current().flight.soar_share(simulation_.flying()));
    simulation_.step(dt, current_.speed_scale * boost);
    const sim::State& state = simulation_.current();
    emit_moves(state);
    if (state.paused) {
        return;
    }
    // A pause on this very step cancels the request. Otherwise the carpet
    // already protects the plane against this step's contacts.
    if (request != nullptr && request->take_carpet()) {
        current_.carpet.left = settings_.carpet_duration;
        emit({.kind = EventKind::CarpetStarted});
    }
    current_.score.fly_to(state.flight.distance - start_distance_);

    for (const sim::Contact& contact : state.contacts.view()) {
        judge(contact);
        if (current_.phase != Phase::Flying) {
            return;
        }
    }
    if (bump_pending_) {
        bump_pending_ = false;
        bump(nullptr);
        if (current_.phase != Phase::Flying) {
            return;
        }
    }
    if (crash_pending_) {
        crash_pending_ = false;
        end(Ending::Crash, nullptr);
        return;
    }
    follow_chase(state.play_time);

    // A front contact holds the plane: a crash once the grace time is over,
    // forgiven if it gets clear before (§8).
    if (state.flight.held) {
        current_.held_steps += 1;
        const auto grace_steps =
            std::max<u32>(1, static_cast<u32>(std::lround(settings_.grace_time / dt)));
        if (current_.held_steps >= grace_steps) {
            if (!absorbed(&state.blocker) && !rescued(&state.blocker)) {
                end(Ending::Crash, &state.blocker);
                return;
            }
            current_.held_steps = 0;
        }
    } else if (current_.held_steps > 0) {
        // Forgiven, as a light bump (C25, decision 22): slowed down, the
        // jets, two in the window end the game; the shield takes it.
        current_.held_steps = 0;
        current_.forgiven += 1;
        bump(nullptr, true);
        if (current_.phase != Phase::Flying) {
            return;
        }
    }

    // A bump's slowdown fades out.
    if (current_.bumps > 0) {
        const auto since = static_cast<f32>(state.play_time - current_.last_bump_time);
        current_.speed_scale =
            lerp(1.0f - settings_.bump_slowdown, 1.0f,
                 smoothstep(0.0f, static_cast<f32>(settings_.slowdown_recovery), since));
    }

    run_power_ups(dt);
    collect();
}

void Game::collect() noexcept {
    if (world_ == nullptr) {
        return;
    }
    // The capture volume swept along the plane's step (world::captures);
    // the magnet's, wider, while it acts: a coin only it takes is attracted.
    const sim::Flight& was    = simulation_.previous().flight;
    const sim::Flight& now    = simulation_.current().flight;
    const CoinPickup   pickup = coin_pickup(current_, settings_, now.soar);
    const Box&         reach  = pickup.attract ? *pickup.attract : pickup.capture;
    const Vec3d        from   = was.position();
    const Vec3         motion = to_vec3(now.position() - from);
    const f64          near   = from.z + static_cast<f64>(reach.min.z);
    const f64          far    = now.distance + static_cast<f64>(reach.max.z);
    const Seconds      time   = simulation_.current().play_time;
    world_->for_each_coin(near, far, [&](world::CoinRef ref, const world::Coin& coin) {
        if (coin.centre.z < near || coin.centre.z > far || current_.taken.contains(ref)) {
            return;
        }
        if (world::captures(reach, from, motion, coin.centre)) {
            const bool attracted =
                pickup.attract && !world::captures(pickup.capture, from, motion, coin.centre);
            current_.taken.take(ref, time, attracted);
            current_.coins += pickup.value;
            take_coin(static_cast<f32>(coin.centre.x), time, attracted);
        }
    });
    collect_sky_coins(pickup, from, motion, time);
    collect_power_ups(time);
}

void Game::collect_sky_coins(const CoinPickup& pickup, Vec3d from, Vec3 motion,
                             Seconds time) noexcept {
    // The magnet's volume while it acts, as on the ground (C25 T7: the
    // user's wish of 2026-12-14): a coin only it takes flies to the plane.
    // Only those the swept volume may reach along z (a metre to spare,
    // world::captures decides): a step looks at a handful, never the
    // whole lines.
    world::SkyCoins& sky   = current_.sky_coins;
    const Box&       reach = pickup.attract ? *pickup.attract : pickup.capture;
    const f64        near = from.z + static_cast<f64>(reach.min.z + std::min(motion.z, 0.0f)) - 1.0;
    const f64        far  = from.z + static_cast<f64>(reach.max.z + std::max(motion.z, 0.0f)) + 1.0;
    sky.for_each_between(near, far, [&](u32 index, Vec3d centre) {
        if (world::captures(reach, from, motion, centre)) {
            const bool attracted =
                pickup.attract && !world::captures(pickup.capture, from, motion, centre);
            sky.take(index, time, attracted);
            current_.coins += pickup.value;
            take_coin(static_cast<f32>(centre.x), time, attracted);
        }
    });
}

void Game::collect_power_ups(Seconds time) noexcept {
    const sim::Flight& was     = simulation_.previous().flight;
    const sim::Flight& now     = simulation_.current().flight;
    const Box          capture = power_up_capture(settings_, now.soar);
    const Vec3d        from    = was.position();
    const Vec3         motion  = to_vec3(now.position() - from);
    const f64          near    = from.z + static_cast<f64>(capture.min.z);
    const f64          far     = now.distance + static_cast<f64>(capture.max.z);
    world_->for_each_power_up(near, far,
                              [&](world::PowerUpRef ref, const world::PowerUpSpot& spot) {
                                  if (spot.centre.z < near || spot.centre.z > far ||
                                      current_.taken_power_ups.contains(ref) ||
                                      !world::captures(capture, from, motion, spot.centre)) {
                                      return;
                                  }
                                  current_.taken_power_ups.take(ref, spot.kind, time);
                                  activate(spot.kind);
                              });
}

void Game::activate(world::PowerUp power_up) noexcept {
    // Its full duration again if it already acts (decision 4).
    current_.power_ups.at(static_cast<usize>(power_up)) = settings_.power_ups.duration(power_up);
    log::info("rules: power-up {} for {:.1f} s at {:.1f} m", world::name(power_up),
              settings_.power_ups.duration(power_up), simulation_.current().flight.distance);
    emit({.kind = EventKind::PowerUp, .power_up = power_up});
    if (power_up == world::PowerUp::Afterburner) {
        soar(simulation_.current().play_time);
    }
    apply_power_ups();
}

void Game::soar(Seconds now) noexcept {
    const PowerUpRules&        rules  = settings_.power_ups;
    const sim::FlightSettings& flight = simulation_.flying();
    const sim::Flight&         plane  = simulation_.current().flight;
    const Seconds              left   = rules.duration(world::PowerUp::Afterburner);
    // Untouchable up there, on the way down, and a moment after.
    current_.untouchable_until =
        std::max(current_.untouchable_until,
                 now + left + static_cast<Seconds>(flight.soar_fall_time) + rules.landing_grace);
    // The coins wait from where it is up to where it starts down: at its
    // speed without the boost, faster on average by half the boost in the
    // climb (eased), by all of it up there.
    const f64  boost = static_cast<f64>(rules.soar_speed);
    const f64  base  = static_cast<f64>(plane.speed) / lerp(1.0, boost, plane.soar_share(flight));
    const auto rise  = static_cast<f64>(flight.soar_rise_time);
    const f64  up    = plane.distance + (base * rise * lerp(1.0, boost, 0.5f));
    const f64  down  = up + (base * boost * std::max(left - rise, 0.0));
    if (plane.soar == sim::Soar::Rise || plane.soar == sim::Soar::Cruise) {
        // Taken again while it acts: its full time from here.
        current_.sky_coins.extend_to(plane.distance + (base * boost * left));
    } else {
        // The speed curve has no ceiling. Keep the usual spacing unless
        // even a full flight at the final speed would fill the bitset.
        const f64 end_speed = flight.speed_at(plane.flying_time + left);
        const f32 spacing =
            std::max(rules.sky_coin_spacing,
                     static_cast<f32>((end_speed * boost * left) / (world::SkyCoins::kMax - 1)));
        current_.sky_coins =
            world::SkyCoins(mix64(simulation_.seed(), std::bit_cast<u64>(plane.distance)), up,
                            flight.soar_height, spacing, 0, plane.lane, flight.lanes.lane_spacing);
        current_.sky_coins.extend_to(down);
    }
    simulation_.soar_up();
    emit({.kind = EventKind::Afterburner});
    // The jets fall back: the bump window is wiped (decision 9).
    if (current_.bumps > 0 &&
        (current_.chase == Chase::Arriving || current_.chase == Chase::Present)) {
        current_.last_bump_time = now - settings_.bump_window;
        log::info("rules: the jets fall back (afterburner)");
    }
}

void Game::run_power_ups(Seconds dt) noexcept {
    // The descent is part of the afterburner flight too, through touchdown.
    Seconds& carpet_time = current_.carpet.left;
    if (carpet_time > 0.0 && simulation_.previous().flight.soar == sim::Soar::None) {
        carpet_time -= dt;
        if (carpet_time < 1e-9) { // discard roundoff from summing fixed steps
            carpet_time = 0.0;
            emit({.kind = EventKind::CarpetExpired});
        }
    }
    const bool soaring = current_.acts(world::PowerUp::Afterburner);
    for (usize i = 0; i < world::kPowerUpCount; ++i) {
        Seconds&      left   = current_.power_ups.at(i);
        const Seconds before = left;
        left                 = std::max(left - dt, 0.0);
        if (before > 0.0 && left == 0.0) {
            emit({.kind = EventKind::PowerUpEnd, .power_up = static_cast<world::PowerUp>(i)});
        }
    }
    // A long burn outgrows the estimate at pickup as the plane
    // accelerates. Append ahead of it without moving any visible coin.
    const sim::Flight& plane = simulation_.current().flight;
    if (soaring && plane.soar == sim::Soar::Cruise) {
        const Seconds left = current_.power_ups.at(static_cast<usize>(world::PowerUp::Afterburner));
        current_.sky_coins.extend_to(plane.distance + plane.speed * left);
    }
    if (soaring && !current_.acts(world::PowerUp::Afterburner)) {
        simulation_.soar_down(); // back down to the surface (decision 9)
        log::info("rules: afterburner over, down at {:.1f} m",
                  simulation_.current().flight.distance);
    }
    apply_power_ups();
}

void Game::apply_power_ups() noexcept {
    current_.score.multiplier =
        current_.score.base *
        (current_.acts(world::PowerUp::Double) ? settings_.power_ups.multiplier : 1.0f);
    // A jump keeps the gravity it took off with: the boost changes on the
    // ground only.
    const bool boosted = current_.acts(world::PowerUp::SuperJump);
    if (boosted != current_.jump_boosted && simulation_.current().flight.hop != sim::Hop::Air) {
        current_.jump_boosted = boosted;
        simulation_.boost_jump(boosted ? settings_.power_ups.super_jump : sim::JumpBoost{});
    }
}

bool Game::absorbed(const sim::Contact* contact) noexcept {
    const Seconds now = simulation_.current().play_time;
    if (now >= current_.untouchable_until) {
        if (!current_.acts(world::PowerUp::Shield)) {
            return false;
        }
        // The shield takes the shock and breaks (decision 8).
        current_.power_ups.at(static_cast<usize>(world::PowerUp::Shield)) = 0.0;
        current_.untouchable_until = now + settings_.power_ups.shield_grace;
        current_.shield_broke      = now;
        emit({.kind = EventKind::ShieldBroken});
        if (contact != nullptr) {
            log_contact(*contact, "shield");
        } else {
            log::info("rules: shield (a bump without contact) at {:.1f} m",
                      simulation_.current().flight.distance);
        }
    }
    pass_through(contact);
    return true;
}

bool Game::rescued(const sim::Contact* contact) noexcept {
    if (current_.carpet.left <= 0.0) {
        return false;
    }
    const Seconds now          = simulation_.current().play_time;
    current_.carpet.left       = 0.0;
    current_.carpet.broke      = now;
    current_.untouchable_until = now + settings_.power_ups.shield_grace;
    emit({.kind = EventKind::CarpetBroken});
    pass_through(contact);
    if (current_.bumps > 0 && now - current_.last_bump_time < settings_.bump_window) {
        current_.last_bump_time = now - settings_.bump_window;
        current_.merge_until    = 0.0;
        follow_chase(now);
    }
    return true;
}

void Game::pass_through(const sim::Contact* contact) noexcept {
    if (contact == nullptr) {
        return;
    }
    if (contact->obstacle.is_valid()) {
        simulation_.release(contact->obstacle);
    } else if (contact->face == sim::Face::Front) {
        simulation_.let_go();
    }
}

Seconds PowerUpRules::duration(world::PowerUp power_up, u32 level) const noexcept {
    const usize at = std::clamp<usize>(level, 1, kPowerUpLevels) - 1;
    return durations.at(static_cast<usize>(power_up)).at(at);
}

CoinPickup coin_pickup(const GameState& state, const RulesSettings& settings,
                       sim::Soar soar) noexcept {
    return {
        .capture = soaring(settings.coins.capture, settings, soar),
        .value   = settings.coins.value,
        .attract = state.acts(world::PowerUp::Magnet)
                       ? std::optional(soaring(settings.power_ups.magnet, settings, soar))
                       : std::nullopt,
    };
}

Box power_up_capture(const RulesSettings& settings, sim::Soar soar) noexcept {
    return soaring(settings.power_ups.capture, settings, soar);
}

void Game::judge(const sim::Contact& contact) noexcept {
    current_.contacts += 1;
    if (settings_.invincible) {
        log_contact(contact, "contact, invincible");
        if (contact.face == sim::Face::Front) {
            pass_through(&contact);
        }
        return;
    }
    // Only a front is a crash (C06, decisions 21 and 22): a top stood on is
    // landed on, any other contact is a bump.
    if (contact.face == sim::Face::Front) {
        if (!absorbed(&contact)) {
            log_contact(contact, "front contact, held");
        }
    } else if (contact.landed) {
        log_contact(contact, "landed");
    } else {
        bump(&contact);
    }
}

void Game::bump(const sim::Contact* contact, bool forgiven) noexcept {
    if (absorbed(contact)) {
        return; // no slowdown, no jets (decision 8)
    }
    const Seconds now = simulation_.current().play_time;
    if (current_.bumps > 0 && now < current_.merge_until) {
        current_.merge_until = now + settings_.bump_merge; // still knocking about
        if (contact != nullptr) {
            log_contact(*contact, "bump, the same as the last one");
        }
        return;
    }
    current_.merge_until = now + settings_.bump_merge;
    if (current_.bumps > 0 && now - current_.last_bump_time < settings_.bump_window &&
        !settings_.invincible) {
        if (!rescued(contact)) {
            current_.bumps += 1;
            end(Ending::Bumps, contact);
        }
        return;
    }
    current_.bumps += 1;
    current_.last_bump_time = now;
    emit({.kind = EventKind::Bump});
    if (contact != nullptr) {
        log_contact(*contact, "bump");
    } else {
        log::info("rules: bump ({}) at {:.1f} m", forgiven ? "late input forgiven" : "debug",
                  simulation_.current().flight.distance);
    }
}

void Game::follow_chase(Seconds now) noexcept {
    const ChaseAt chase = chase_at(current_.bumps, current_.last_bump_time, now, settings_);
    if (chase.chase != current_.chase) {
        log::info("rules: chase {}", name(chase.chase));
        if (chase.chase == Chase::Arriving) {
            emit({.kind = EventKind::JetsArrive});
        } else if (chase.chase == Chase::Leaving) {
            emit({.kind = EventKind::JetsLeave});
        }
    }
    current_.chase      = chase.chase;
    current_.chase_time = chase.time;
}

ChaseAt chase_at(u32 bumps, Seconds last_bump_time, Seconds now,
                 const RulesSettings& settings) noexcept {
    if (bumps == 0) {
        return {};
    }
    const Seconds since   = now - last_bump_time;
    const Seconds arrival = std::min(settings.chase_arrival, settings.bump_window);
    if (since < arrival) {
        return {.chase = Chase::Arriving, .time = since};
    }
    if (since < settings.bump_window) {
        return {.chase = Chase::Present, .time = since - arrival};
    }
    if (since < settings.bump_window + settings.chase_leave) {
        return {.chase = Chase::Leaving, .time = since - settings.bump_window};
    }
    return {.chase = Chase::Absent, .time = since - settings.bump_window - settings.chase_leave};
}

void Game::end(Ending ending, const sim::Contact* contact) noexcept {
    current_.phase      = Phase::Crashing;
    current_.ending     = ending;
    current_.phase_time = 0.0;
    current_.paused     = false;
    emit({.kind = EventKind::Crash, .ending = ending});
    if (ending == Ending::Bumps) {
        // The jets catch the plane (C10, decision 3).
        current_.chase      = Chase::Capture;
        current_.chase_time = 0.0;
    } else if (current_.chase == Chase::Arriving || current_.chase == Chase::Present) {
        // A crash while they are there: they fall back (from where they are).
        current_.chase      = Chase::Leaving;
        current_.chase_time = 0.0;
        emit({.kind = EventKind::JetsLeave});
        log::info("rules: chase {}", name(current_.chase));
    }
    if (contact != nullptr) {
        log_contact(*contact, ending == Ending::Bumps ? "second bump" : "crash");
    } else {
        // Without a contact: a debug bump or crash, or a late input
        // forgiven (C25, decision 22).
        log::info("rules: {} (without contact)", ending == Ending::Bumps ? "second bump" : "crash");
    }
    const Score& score = current_.score;
    log::info("rules: game {} over ({}): {:.0f} m, score {:.0f} ({:g} per metre, x{:g}), {} coins",
              current_.game + 1, name(ending), score.distance, score.points(),
              score.points_per_metre, score.multiplier, current_.coins);
}

void Game::emit(Event event) noexcept {
    if (event.kind != EventKind::Coin) {
        event.x = simulation_.current().flight.x;
    }
    events_.add(event);
}

void Game::emit_moves(const sim::State& state) noexcept {
    for (const sim::Command move : state.moves.view()) {
        switch (move) {
        case sim::Command::Left:
        case sim::Command::Right:
            emit({.kind = EventKind::Lane, .lane = static_cast<i8>(state.flight.lane)});
            break;
        case sim::Command::Up:
            // The boost the jump took off with (it changes on the ground only).
            emit({.kind = EventKind::Jump, .boosted = current_.jump_boosted});
            break;
        case sim::Command::Down: emit({.kind = EventKind::Duck}); break;
        case sim::Command::Pause:
        case sim::Command::Carpet:
        case sim::Command::Action:
        case sim::Command::Resume:
        case sim::Command::Abandon: break; // never a move
        }
    }
}

void Game::take_coin(f32 x, Seconds time, bool attracted) noexcept {
    const bool same_row =
        current_.last_coin_time >= 0.0 && time - current_.last_coin_time <= settings_.coins.row_gap;
    current_.coin_rank      = same_row ? static_cast<u16>(current_.coin_rank + 1) : u16{0};
    current_.last_coin_time = time;
    emit({.kind = EventKind::Coin, .x = x, .rank = current_.coin_rank, .attracted = attracted});
}

std::string_view name(EventKind kind) noexcept {
    switch (kind) {
    case EventKind::Lane: return "lane";
    case EventKind::Jump: return "jump";
    case EventKind::Duck: return "duck";
    case EventKind::Coin: return "coin";
    case EventKind::Bump: return "bump";
    case EventKind::Crash: return "crash";
    case EventKind::PowerUp: return "power-up";
    case EventKind::PowerUpEnd: return "power-up end";
    case EventKind::ShieldBroken: return "shield broken";
    case EventKind::CarpetStarted: return "carpet started";
    case EventKind::CarpetBroken: return "carpet broken";
    case EventKind::CarpetExpired: return "carpet expired";
    case EventKind::Afterburner: return "afterburner";
    case EventKind::JetsArrive: return "jets arrive";
    case EventKind::JetsLeave: return "jets leave";
    }
    return "?";
}

std::string_view name(Phase phase) noexcept {
    switch (phase) {
    case Phase::Ready: return "ready";
    case Phase::TakingOff: return "taking off";
    case Phase::Flying: return "flying";
    case Phase::Crashing: return "crashing";
    case Phase::Over: return "over";
    }
    return "?";
}

std::string_view name(Ending ending) noexcept {
    switch (ending) {
    case Ending::None: return "none";
    case Ending::Crash: return "crash";
    case Ending::Bumps: return "two bumps";
    }
    return "?";
}

std::string_view name(Chase chase) noexcept {
    switch (chase) {
    case Chase::Absent: return "absent";
    case Chase::Arriving: return "arriving";
    case Chase::Present: return "present";
    case Chase::Leaving: return "leaving";
    case Chase::Capture: return "capture";
    }
    return "?";
}

} // namespace g2t::rules
