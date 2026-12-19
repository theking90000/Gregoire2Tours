#include "game_flow.hpp"

#include <g2t/core/log.hpp>

#include <optional>

namespace g2t::app {
namespace {

void push(rules::Game& game, sim::Command command, Seconds time) noexcept {
    if (!game.push({.command = command, .time = time})) {
        log::warning("input: too many pending commands, {} dropped", sim::name(command));
    }
}

} // namespace

bool GameFlow::route(const input::Event& event, Seconds time, Interface* interface,
                     rules::Game& game) noexcept {
    if (interface != nullptr) {
        const InterfaceInput touch = interface->feed(event);
        if (touch.claimed) {
            // A button of the interface: always heard, even when the
            // screens do nothing with it.
            // (A slider's level is heard by itself: the music, the effects'
            // trial; no click over it. The quality's selector clicks.)
            if (touch.intent || touch.command || touch.changed == view::SettingRow::Quality) {
                ++presses_;
            }
            keep_shop(touch);
            if (touch.intent) {
                obey(flow_.feed(*touch.intent), time, game);
            } else if (touch.command) {
                steer(*touch.command, time, game, false);
            }
            return touch.intent.has_value() || touch.command.has_value();
        }
    }
    if (event.type == input::EventType::KeyDown) {
        if (const std::optional<view::FlowIntent> intent = flow_.key(event.key)) {
            if (!event.repeat) {
                press(*intent, time, game);
            }
            return !event.repeat;
        }
    }
    // Paused, the pause menu's buttons and keys resume (decision 7): not
    // any touch, as C12's simple pause did.
    const std::optional<sim::Command> command = controls_.feed(event, false);
    if (command) {
        steer(*command, time, game, event.type != input::EventType::FocusLost);
    }
    return command.has_value();
}

void GameFlow::keep_shop(const InterfaceInput& touch) noexcept {
    if (!touch.wear && !touch.buy && !touch.craft) {
        return;
    }
    ++presses_;
    if (touch.craft) {
        shop_.craft = touch.craft;
    }
    if (touch.wear) {
        shop_.wear = touch.wear;
    }
    if (touch.buy) {
        shop_.buy = touch.buy;
    }
}

void GameFlow::update(f32 dt, Seconds time, rules::Game& game) noexcept {
    obey(flow_.update(dt, game_status(game)), time, game);
}

// A command of the controls or the HUD: a move goes to the game while it
// is under way, the others are the screens' (a tap, a pause).
void GameFlow::steer(sim::Command command, Seconds time, rules::Game& game, bool pressed) noexcept {
    if (const std::optional<view::FlowIntent> intent = flow_.intent(command)) {
        if (pressed) {
            press(*intent, time, game);
        } else {
            obey(flow_.feed(*intent), time, game);
        }
    } else if (flow_.moves() && command != sim::Command::Action) {
        push(game, command, time);
    }
}

void GameFlow::press(view::FlowIntent intent, Seconds time, rules::Game& game) noexcept {
    const view::GameScreen before = flow_.screen();
    const view::FlowOrder  order  = flow_.feed(intent);
    if (order != view::FlowOrder::None || flow_.screen() != before) {
        ++presses_;
    }
    obey(order, time, game);
}

void GameFlow::obey(view::FlowOrder order, Seconds time, rules::Game& game) noexcept {
    if (flow_.screen() != logged_) {
        logged_ = flow_.screen();
        log::info("screens: {}", view::name(logged_));
    }
    switch (order) {
    case view::FlowOrder::None: return;
    case view::FlowOrder::Start:
    case view::FlowOrder::Challenge:
        // Only the title (and the missions' challenge, C31) start a waiting game.
        from_title_ = true;
        if (order == view::FlowOrder::Challenge) {
            launch_ = Launch::Challenge; // the app makes it the day's world first
        }
        push(game, sim::Command::Action, time);
        return;
    case view::FlowOrder::Pause: push(game, sim::Command::Pause, time); return;
    case view::FlowOrder::Resume: push(game, sim::Command::Resume, time); return;
    case view::FlowOrder::Replay:
    case view::FlowOrder::ToTitle:
        from_title_ = false;
        // The game under way or ended is given up: a new one waits (the
        // pause menu, the end, C13 T5)...
        push(game, sim::Command::Abandon, time);
        if (order == view::FlowOrder::Replay) {
            launch_ = Launch::Replay;
            push(game, sim::Command::Action, time); // and takes off at once (decision 8)
        }
        return;
    }
}

view::CameraShot GameFlow::shot(const rules::Game& game) const noexcept {
    const view::GameScreen screen = flow_.screen();
    // The menus over the waiting game, the credits too (C32), the missions
    // (C31): the title's shot.
    if (screen == view::GameScreen::Title || screen == view::GameScreen::News ||
        screen == view::GameScreen::Settings || screen == view::GameScreen::Credits ||
        screen == view::GameScreen::Missions) {
        return view::CameraShot::Title;
    }
    // The shop (C15): the camera glides to the hangar.
    if (screen == view::GameScreen::Shop) {
        return view::CameraShot::Hangar;
    }
    const rules::Phase phase = game.state().phase;
    if (from_title_ && (phase == rules::Phase::Ready || phase == rules::Phase::TakingOff)) {
        return view::CameraShot::Departure;
    }
    return view::CameraShot::Race;
}

view::GameStatus game_status(const rules::Game& game) noexcept {
    const rules::GameState& state = game.state();
    view::GameStage         stage = view::GameStage::Waiting;
    switch (state.phase) {
    case rules::Phase::Ready: stage = view::GameStage::Waiting; break;
    case rules::Phase::TakingOff: stage = view::GameStage::TakingOff; break;
    case rules::Phase::Flying: stage = view::GameStage::Flying; break;
    case rules::Phase::Crashing: stage = view::GameStage::Ending; break;
    case rules::Phase::Over: stage = view::GameStage::Over; break;
    }
    return {
        .stage = stage,
        .restartable =
            state.phase == rules::Phase::Over && state.phase_time >= game.settings().restart_guard,
    };
}

} // namespace g2t::app
