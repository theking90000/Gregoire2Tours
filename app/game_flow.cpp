#include "game_flow.hpp"

#include <g2t/core/fixed_step.hpp>
#include <g2t/core/log.hpp>
#include <g2t/progress/shop.hpp>

#include "game_shop.hpp"

#include <algorithm>
#include <array>
#include <optional>

namespace g2t::app {
namespace {

bool push(rules::Game& game, sim::Command command, Seconds time) noexcept {
    if (!game.push({.command = command, .time = time})) {
        log::warning("input: too many pending commands, {} dropped", sim::name(command));
        return false;
    }
    return true;
}

} // namespace

GameFlow::Tutorial::Tutorial() noexcept = default;

void GameFlow::start_tutorial(world::World& world, bool touch_primary) noexcept {
    mode_       = FlightMode::Tutorial;
    hint_.touch = touch_primary || hint_.touch;
    world.start_tutorial();
    tutorial_.emplace();
}

Seconds GameFlow::flight_frame(world::World& world, const rules::Game& game, Seconds frame,
                               Seconds now) noexcept {
    if (!tutorial_ || game.state().phase != rules::Phase::Flying) {
        return frame;
    }
    Tutorial& lesson = *tutorial_;
    if (!lesson.deadline) {
        lesson.deadline = now + 30.0;
    }
    if (now >= *lesson.deadline) {
        world.clear_tutorial();
        tutorial_.reset();
        hint_.move.reset();
        return frame;
    }
    // A real pause must keep processing the pause/resume commands, even
    // when the lesson had stopped the clock. The deadline is wall time.
    if (flow_.screen() != view::GameScreen::Flying || game.paused()) {
        return frame;
    }
    const Seconds  flown = game.simulation().current().play_time;
    constexpr auto kRows = world::World::kTutorialRows;
    if (lesson.stage == kRows.size()) {
        // Wait until clear of the bridge, then hold for the double tap.
        if (game.state().carpet.left > 0) {
            tutorial_.reset();
        } else if (flown > kRows.back() + 0.4 && !lesson.trial) {
            hint_.move = sim::Command::Carpet;
            return 0.0;
        }
        return frame;
    }

    // Times before the obstacle's front when the requested move works,
    // from the first hint to the hold. The normal fixed step never changes.
    struct Prompt {
        sim::Command move;
        Seconds      show;
        Seconds      hold;
    };
    constexpr std::array kPrompts{
        Prompt{sim::Command::Left, 1.15, 0.65},
        Prompt{sim::Command::Up, 0.48, 0.35},
        Prompt{sim::Command::Down, 0.52, 0.32},
    };
    const Prompt  prompt = kPrompts.at(lesson.stage);
    const Seconds left   = kRows.at(lesson.stage) - flown;
    if (left > prompt.show) {
        return std::min(frame * 0.7, std::max(kStep, left - prompt.show));
    }
    hint_.move         = prompt.move;
    const Seconds slow = (prompt.show - prompt.hold) / 1.4;
    return left <= prompt.hold ? 0.0 : std::min(frame * slow, std::max(kStep, left - prompt.hold));
}

bool GameFlow::route(const input::Event& event, Seconds time, Interface* interface,
                     rules::Game& game) noexcept {
    // A real finger, including the tap on the title, takes precedence for
    // the whole lesson. Browsers can follow a tap with a synthetic click.
    if (event.type == input::EventType::PointerDown && event.kind == input::PointerKind::Touch) {
        hint_.touch = true;
    }
    std::optional<world::PowerUp> offer;
    bool                          on_hud = false;
    if (interface != nullptr) {
        const InterfaceInput touch = interface->feed(event);
        offer                      = touch.offer;
        on_hud                     = touch.on_hud;
        if (touch.claimed) {
            first_tap_.reset();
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
    const auto command = control(event, game, on_hud);
    if (command == sim::Command::Action && offer &&
        offer_time(game, time - game.state().time) > 0) {
        // A browser can follow a tap with a synthetic click in the same frame.
        if (std::ranges::none_of(taps_,
                                 [&](const OfferTap& tap) { return tap.power_up == *offer; })) {
            static_cast<void>(taps_.push({*offer, time}));
        }
    } else if (command) {
        steer(*command, time, game, event.type != input::EventType::FocusLost);
    }
    return command.has_value();
}

rules::CarpetSupply* GameFlow::carpet_supply(GameShop& shop) noexcept {
    if (mode_ == FlightMode::Ordinary) {
        return &shop;
    }
    return tutorial_ ? &*tutorial_ : nullptr;
}

bool GameFlow::can_deploy_carpet(const rules::Game& game) const noexcept {
    return (mode_ == FlightMode::Ordinary || hint_.move == sim::Command::Carpet) &&
           flow_.screen() == view::GameScreen::Flying && game.can_deploy_carpet();
}

std::optional<sim::Command> GameFlow::control(const input::Event& event, const rules::Game& game,
                                              bool on_hud) noexcept {
    const auto command = controls_.feed(event);
    if (!can_deploy_carpet(game)) {
        first_tap_.reset();
        return command == sim::Command::Carpet ? std::nullopt : command;
    }
    if (on_hud || event.type == input::EventType::PointerCancel ||
        (command && command != sim::Command::Action)) {
        first_tap_.reset();
        return command;
    }
    const auto& tap = controls_.last_gesture();
    if (command != sim::Command::Action || !tap) {
        return command;
    }
    constexpr Seconds kInterval = 0.30;
    constexpr f32     kRadius   = 0.06f; // fraction of the screen's short side
    const f32         radius    = kRadius * std::min(event.screen.x, event.screen.y);
    if (first_tap_ && tap->time - first_tap_->time <= kInterval && radius > 0.0f &&
        length((tap->position - first_tap_->position) * event.screen) <= radius) {
        if (first_tap_->kind == tap->kind) {
            first_tap_.reset();
            return sim::Command::Carpet;
        }
        if (tap->kind == input::PointerKind::Mouse) {
            return command; // a browser's synthetic click after the first touch
        }
    }
    first_tap_ = tap;
    return command;
}

Seconds GameFlow::offer_time(const rules::Game& game, Seconds delay) const noexcept {
    if (mode_ != FlightMode::Ordinary || flow_.screen() != view::GameScreen::Flying ||
        game.state().phase != rules::Phase::Flying || game.paused()) {
        return 0;
    }
    // Discard roundoff from summing 480 fixed steps.
    const Seconds left = 8.0 - game.simulation().current().play_time - std::max(0.0, delay);
    return left > 1e-9 ? left : 0;
}

view::FlightOffers GameFlow::offers(const rules::Game& game, const GameShop& shop) const noexcept {
    view::FlightOffers result{.left = static_cast<f32>(offer_time(game))};
    if (result.left > 0) {
        const u64  balance = shop.flight_balance();
        const auto slot    = [&](world::PowerUp power_up) {
            const u32 price = (bought_ & world::power_up_bit(power_up)) != 0
                                  ? 0
                                  : progress::flight_price(power_up);
            return view::FlightOffer{power_up, price, price > 0 && balance >= price};
        };
        result.slots = {slot(world::PowerUp::Double), slot(world::PowerUp::Afterburner)};
    }
    return result;
}

void GameFlow::buy_offers(rules::Game& game, GameShop& shop) {
    // The release time determined eligibility, even on the last step. A
    // crash or pause on that step still cancels the sale.
    while (!taps_.empty() && taps_.front().time <= game.state().time) {
        const auto power_up = taps_.front().power_up;
        taps_.pop();
        const auto bit = world::power_up_bit(power_up);
        if (game.state().phase == rules::Phase::Flying && !game.paused() && (bought_ & bit) == 0 &&
            shop.buy_for_flight(power_up)) {
            bought_ |= bit;
            game.activate(power_up);
        }
    }
}

void GameFlow::keep_shop(const InterfaceInput& touch) noexcept {
    if (!touch.wear && !touch.buy && !touch.craft && !touch.upgrade && !touch.buy_carpet) {
        return;
    }
    ++presses_;
    if (touch.buy_carpet) {
        shop_.buy_carpet = true;
    }
    if (touch.craft) {
        shop_.craft = touch.craft;
    }
    if (touch.wear) {
        shop_.wear = touch.wear;
    }
    if (touch.buy) {
        shop_.buy = touch.buy;
    }
    if (touch.upgrade) {
        shop_.upgrade = touch.upgrade;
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
        if (tutorial_ && hint_.move != command) {
            return;
        }
        if (push(game, command, time) && tutorial_) {
            hint_.move.reset();
            if (command == sim::Command::Carpet) {
                tutorial_->trial = true;
            } else {
                ++tutorial_->stage;
            }
        }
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
    if (order != view::FlowOrder::None) {
        // A gesture cannot straddle a launch, a pause or the countdown.
        controls_ = {};
        first_tap_.reset();
    }
    if (flow_.screen() != logged_) {
        logged_ = flow_.screen();
        log::info("screens: {}", view::name(logged_));
    }
    switch (order) {
    case view::FlowOrder::None: return;
    case view::FlowOrder::Start:
    case view::FlowOrder::Challenge:
        // Only the title (and the missions' challenge, C31) start a waiting game.
        mode_ = order == view::FlowOrder::Challenge ? FlightMode::Challenge : FlightMode::Ordinary;
        from_title_ = true;
        launch_     = order == view::FlowOrder::Challenge ? Launch::Challenge : Launch::Start;
        push(game, sim::Command::Action, time);
        return;
    case view::FlowOrder::Pause:
        if (tutorial_) {
            tutorial_->trial = false;
        }
        taps_.clear();
        push(game, sim::Command::Pause, time);
        return;
    case view::FlowOrder::Resume: push(game, sim::Command::Resume, time); return;
    case view::FlowOrder::Replay:
    case view::FlowOrder::ToTitle:
        taps_.clear();
        bought_ = 0;
        if (mode_ == FlightMode::Tutorial) {
            mode_ = FlightMode::Ordinary;
        }
        tutorial_.reset();
        hint_.move.reset();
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
        screen == view::GameScreen::Missions || screen == view::GameScreen::Account ||
        screen == view::GameScreen::Ranking) {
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
