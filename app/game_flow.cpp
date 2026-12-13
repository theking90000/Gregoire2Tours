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

bool GameFlow::route(const input::Event& event, Seconds time, view::TitleScreen* title,
                     view::Hud* hud, rules::Game& game) noexcept {
    if (title != nullptr) {
        const view::TitleInput touch = title->feed(event);
        if (touch.claimed) {
            if (touch.intent) {
                obey(flow_.feed(*touch.intent), time, game);
                if (flow_.screen() == view::GameScreen::Credits) {
                    // The credits screen comes with C13 T5: until then, back
                    // to the title at once (its menu pops in again).
                    obey(flow_.feed(view::FlowIntent::Back), time, game);
                }
            }
            return touch.intent.has_value();
        }
    }
    if (hud != nullptr) {
        const view::HudInput touch = hud->feed(event);
        if (touch.claimed) {
            if (touch.command) {
                steer(*touch.command, time, game);
            }
            return touch.command.has_value();
        }
    }
    if (event.type == input::EventType::KeyDown) {
        if (const std::optional<view::FlowIntent> intent = flow_.key(event.key)) {
            if (!event.repeat) {
                obey(flow_.feed(*intent), time, game);
            }
            return !event.repeat;
        }
    }
    const std::optional<sim::Command> command =
        controls_.feed(event, flow_.screen() == view::GameScreen::Pause);
    if (command) {
        steer(*command, time, game);
    }
    return command.has_value();
}

void GameFlow::update(f32 dt, Seconds time, rules::Game& game) noexcept {
    obey(flow_.update(dt, game_status(game)), time, game);
}

// A command of the controls or the HUD: a move goes to the game while it
// is under way, the others are the screens' (a tap, a pause).
void GameFlow::steer(sim::Command command, Seconds time, rules::Game& game) noexcept {
    if (const std::optional<view::FlowIntent> intent = flow_.intent(command)) {
        obey(flow_.feed(*intent), time, game);
    } else if (flow_.moves()) {
        push(game, command, time);
    }
}

void GameFlow::obey(view::FlowOrder order, Seconds time, rules::Game& game) noexcept {
    if (flow_.screen() != logged_) {
        logged_ = flow_.screen();
        log::info("screens: {}", view::name(logged_));
    }
    switch (order) {
    case view::FlowOrder::None: return;
    case view::FlowOrder::Start:
        from_title_ = true; // only the title starts a waiting game
        push(game, sim::Command::Action, time);
        return;
    case view::FlowOrder::Pause: push(game, sim::Command::Pause, time); return;
    case view::FlowOrder::Resume: push(game, sim::Command::Resume, time); return;
    case view::FlowOrder::Replay:
    case view::FlowOrder::ToTitle:
        from_title_ = false;
        // The rules start a new game from their end only: the pause menu's
        // « Rejouer » and « Menu » come with C13 T5.
        if (game.state().phase != rules::Phase::Over) {
            log::warning("screens: {} during a game is not there yet", view::name(order));
            return;
        }
        push(game, sim::Command::Action, time); // a new game waits
        if (order == view::FlowOrder::Replay) {
            push(game, sim::Command::Action, time); // and starts at once (decision 8)
        }
        return;
    }
}

view::CameraShot GameFlow::shot(const rules::Game& game) const noexcept {
    const view::GameScreen screen = flow_.screen();
    if (screen == view::GameScreen::Title || screen == view::GameScreen::Credits) {
        return view::CameraShot::Title;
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
