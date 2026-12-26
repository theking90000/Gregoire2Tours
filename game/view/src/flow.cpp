#include <g2t/view/flow.hpp>

namespace g2t::view {

FlowOrder Flow::feed(FlowIntent intent) noexcept {
    using enum FlowIntent;
    switch (screen_) {
    case GameScreen::Title:
        if (intent == Primary && previous_ == GameScreen::Shop && time_ < settings_.shop_glide) {
            return FlowOrder::None; // the camera glides back from the hangar (C15)
        }
        if (intent == Primary) {
            return restart(GameScreen::Departure, FlowOrder::Start);
        }
        open(intent);
        return FlowOrder::None;
    case GameScreen::Missions:
        // Its main button is « Jouer le défi » (the mock-up's).
        if (intent == Challenge || intent == Primary) {
            return restart(GameScreen::Departure, FlowOrder::Challenge);
        }
        browse(intent);
        return FlowOrder::None;
    case GameScreen::Shop:
    case GameScreen::Account:
    case GameScreen::Ranking:
    case GameScreen::News:
    case GameScreen::Settings:
    case GameScreen::Credits: browse(intent); return FlowOrder::None;
    case GameScreen::Departure:
    case GameScreen::Flying:
        // Space and Enter do nothing in flight (C07, decision 12).
        if (intent == Pause || intent == Back) {
            paused_ = screen_;
            go(GameScreen::Pause);
            return FlowOrder::Pause;
        }
        return FlowOrder::None;
    case GameScreen::Pause:
        if (intent == Primary || intent == Resume || intent == Back) {
            return resume();
        }
        return leave(intent); // a focus loss keeps the pause
    case GameScreen::Countdown:
        if (intent == Pause || intent == Back) {
            go(GameScreen::Pause); // the game has not moved yet: still paused
        }
        return FlowOrder::None;
    case GameScreen::Over:
        if (!game_.restartable) {
            return FlowOrder::None; // the rules would not take it yet
        }
        // Its main button is « Rejouer », Escape goes back to the title.
        if (intent == Primary) {
            return leave(Replay);
        }
        return leave(intent == Back ? Menu : intent);
    }
    return FlowOrder::None;
}

FlowOrder Flow::update(f32 dt, const GameStatus& game) noexcept {
    time_ += dt;
    game_ = game;
    if (ordered_from_) {
        if (game.stage == *ordered_from_) {
            return FlowOrder::None; // the order is on its way to the game
        }
        ordered_from_.reset();
    }
    const GameStage stage = game.stage;
    switch (screen_) {
    case GameScreen::Countdown:
        if (stage == GameStage::Over) {
            go(GameScreen::Over);
        } else if (time_ >= settings_.countdown) {
            go(paused_);
            return FlowOrder::Resume;
        }
        return FlowOrder::None;
    case GameScreen::Pause:
        if (stage == GameStage::Over) {
            go(GameScreen::Over);
        }
        return FlowOrder::None;
    case GameScreen::Title:
    case GameScreen::Account:
    case GameScreen::Ranking:
    case GameScreen::News:
    case GameScreen::Settings:
    case GameScreen::Credits:
    case GameScreen::Shop:
    case GameScreen::Missions:
    case GameScreen::Departure:
        // A game started without the screens (`--screenshot`), or the
        // take-off done.
        if (stage == GameStage::TakingOff && screen_ != GameScreen::Departure) {
            go(GameScreen::Departure);
        } else if (stage == GameStage::Flying || stage == GameStage::Ending) {
            go(GameScreen::Flying);
        } else if (stage == GameStage::Over) {
            go(GameScreen::Over);
        }
        return FlowOrder::None;
    case GameScreen::Flying:
        if (stage == GameStage::Over) {
            go(GameScreen::Over); // after the crash's animation (decision 8)
        }
        return FlowOrder::None;
    case GameScreen::Over: return FlowOrder::None;
    }
    return FlowOrder::None;
}

std::optional<FlowIntent> Flow::key(input::Key key) const noexcept {
    switch (key) {
    case input::Key::Space:
    case input::Key::Enter: return FlowIntent::Primary;
    case input::Key::Escape: return FlowIntent::Back;
    case input::Key::P:
        // P toggles the pause, as in C12.
        return screen_ == GameScreen::Pause ? FlowIntent::Resume : FlowIntent::Pause;
    default: return std::nullopt;
    }
}

void Flow::open(FlowIntent intent) noexcept {
    switch (intent) {
    case FlowIntent::Ranking: go(GameScreen::Ranking); return;
    case FlowIntent::News: go(GameScreen::News); return;
    case FlowIntent::Settings: go(GameScreen::Settings); return;
    case FlowIntent::Shop:
    case FlowIntent::Upgrades:
        shop_entry_ = intent == FlowIntent::Upgrades ? ShopTab::Bonuses : ShopTab::Craft;
        go(GameScreen::Shop);
        return;
    case FlowIntent::Missions: go(GameScreen::Missions); return;
    default: return;
    }
}

void Flow::browse(FlowIntent intent) noexcept {
    // « Retour » is the main button of the news, the settings, the credits
    // (the shop's main button is its own: it takes Enter first).
    if (intent == FlowIntent::Primary || intent == FlowIntent::Back) {
        go(screen_ == GameScreen::Credits || screen_ == GameScreen::Account ? GameScreen::Settings
                                                                            : GameScreen::Title);
    } else if (intent == FlowIntent::Account && screen_ == GameScreen::Settings) {
        go(GameScreen::Account);
    } else if (intent == FlowIntent::Credits && screen_ == GameScreen::Settings) {
        go(GameScreen::Credits);
    }
}

void Flow::go(GameScreen screen) noexcept {
    previous_ = screen_;
    screen_   = screen;
    time_     = 0.0f;
}

FlowOrder Flow::resume() noexcept {
    if (settings_.countdown > 0.0f) {
        go(GameScreen::Countdown); // the game moves again at its end
        return FlowOrder::None;
    }
    go(paused_);
    return FlowOrder::Resume;
}

FlowOrder Flow::leave(FlowIntent intent) noexcept {
    if (intent == FlowIntent::Replay) {
        return restart(GameScreen::Departure, FlowOrder::Replay);
    }
    if (intent == FlowIntent::Menu) {
        return restart(GameScreen::Title, FlowOrder::ToTitle);
    }
    return FlowOrder::None;
}

FlowOrder Flow::restart(GameScreen screen, FlowOrder order) noexcept {
    ordered_from_ = game_.stage;
    go(screen);
    return order;
}

std::optional<FlowIntent> Flow::intent(sim::Command command) const noexcept {
    switch (command) {
    case sim::Command::Pause: return FlowIntent::Pause;
    case sim::Command::Resume: return FlowIntent::Resume;
    case sim::Command::Carpet:
    case sim::Command::Abandon: return std::nullopt; // no menu action
    case sim::Command::Action:
    case sim::Command::Left:
    case sim::Command::Right:
    case sim::Command::Up:
    case sim::Command::Down:
        if (screen_ == GameScreen::Title) {
            return FlowIntent::Primary;
        }
        return std::nullopt;
    }
    return std::nullopt;
}

std::string_view name(GameScreen screen) noexcept {
    switch (screen) {
    case GameScreen::Title: return "title";
    case GameScreen::Account: return "account";
    case GameScreen::Ranking: return "ranking";
    case GameScreen::News: return "news";
    case GameScreen::Settings: return "settings";
    case GameScreen::Credits: return "credits";
    case GameScreen::Shop: return "shop";
    case GameScreen::Missions: return "missions";
    case GameScreen::Departure: return "departure";
    case GameScreen::Flying: return "flying";
    case GameScreen::Pause: return "pause";
    case GameScreen::Countdown: return "countdown";
    case GameScreen::Over: return "over";
    }
    return "?";
}

std::string_view name(FlowOrder order) noexcept {
    switch (order) {
    case FlowOrder::None: return "none";
    case FlowOrder::Start: return "start";
    case FlowOrder::Challenge: return "challenge";
    case FlowOrder::Replay: return "replay";
    case FlowOrder::ToTitle: return "to title";
    case FlowOrder::Pause: return "pause";
    case FlowOrder::Resume: return "resume";
    }
    return "?";
}

} // namespace g2t::view
