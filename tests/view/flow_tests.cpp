#include <g2t/view/flow.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>

using namespace g2t;
using input::Key;
using view::Flow;
using view::FlowIntent;
using view::FlowOrder;
using view::GameScreen;
using view::GameStage;
using view::GameStatus;

namespace {

constexpr f32 kFrame = 1.0f / 60.0f;

constexpr GameStatus kWaiting{.stage = GameStage::Waiting};
constexpr GameStatus kFlying{.stage = GameStage::Flying};
constexpr GameStatus kEnding{.stage = GameStage::Ending};
constexpr GameStatus kOverTooSoon{.stage = GameStage::Over};
constexpr GameStatus kOver{.stage = GameStage::Over, .restartable = true};

// A flow whose game has started and flies.
[[nodiscard]] Flow flying(const view::FlowSettings& settings = {}) {
    Flow flow(settings);
    REQUIRE(flow.update(kFrame, kWaiting) == FlowOrder::None);
    REQUIRE(flow.feed(FlowIntent::Primary) == FlowOrder::Start);
    REQUIRE(flow.update(kFrame, kFlying) == FlowOrder::None);
    REQUIRE(flow.screen() == GameScreen::Flying);
    return flow;
}

// A key pressed on the flow's current screen.
[[nodiscard]] FlowOrder press(Flow& flow, Key key) {
    const std::optional<FlowIntent> intent = flow.key(key);
    REQUIRE(intent.has_value());
    return intent ? flow.feed(*intent) : FlowOrder::None;
}

} // namespace

TEST_CASE("flow: the title, then a tap starts the game; its screen follows the game") {
    Flow flow;
    CHECK(flow.screen() == GameScreen::Title);
    CHECK_FALSE(flow.moves());
    CHECK(flow.update(kFrame, kWaiting) == FlowOrder::None);
    CHECK(flow.feed(FlowIntent::Primary) == FlowOrder::Start);
    CHECK(flow.screen() == GameScreen::Departure);
    CHECK(flow.previous() == GameScreen::Title);
    CHECK(flow.moves());
    // A frame without a simulation step: the game still waits, the order is
    // on its way.
    CHECK(flow.update(kFrame, kWaiting) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Departure);
    // The take-off (C13 T3), then the flight.
    CHECK(flow.update(kFrame, {.stage = GameStage::TakingOff}) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Departure);
    CHECK(flow.update(kFrame, kFlying) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Flying);
    CHECK(flow.time() == 0.0f);
    CHECK(flow.update(0.5f, kFlying) == FlowOrder::None);
    CHECK(flow.time() == doctest::Approx(0.5f));
}

TEST_CASE("flow: the news come from the title and go back to it") {
    Flow flow;
    CHECK(flow.feed(FlowIntent::News) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::News);
    CHECK(flow.feed(FlowIntent::Pause) == FlowOrder::None); // a focus loss: nothing to pause
    CHECK(flow.feed(FlowIntent::Back) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Title);
    CHECK(flow.feed(FlowIntent::News) == FlowOrder::None);
    CHECK(flow.feed(FlowIntent::Primary) == FlowOrder::None); // « Retour », its main button
    CHECK(flow.screen() == GameScreen::Title);
    // Escape on the title does nothing; neither does a pause.
    CHECK(flow.feed(FlowIntent::Back) == FlowOrder::None);
    CHECK(flow.feed(FlowIntent::Pause) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Title);
}

TEST_CASE("flow: the settings come from the title's round button and go back to it") {
    Flow flow;
    CHECK(flow.feed(FlowIntent::Settings) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Settings);
    CHECK_FALSE(flow.intent(sim::Command::Action).has_value()); // a tap does not start a game
    CHECK(flow.feed(FlowIntent::Pause) == FlowOrder::None);     // a focus loss: nothing to pause
    CHECK(flow.feed(FlowIntent::News) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Settings);
    CHECK(flow.feed(FlowIntent::Back) == FlowOrder::None); // Escape, « Retour »
    CHECK(flow.screen() == GameScreen::Title);
    CHECK(flow.feed(FlowIntent::Settings) == FlowOrder::None);
    CHECK(flow.feed(FlowIntent::Primary) == FlowOrder::None); // Space, Enter: « Retour »
    CHECK(flow.screen() == GameScreen::Title);
    CHECK(flow.previous() == GameScreen::Settings);
    // Only from the title.
    Flow flight = flying();
    CHECK(flight.feed(FlowIntent::Settings) == FlowOrder::None);
    CHECK(flight.screen() == GameScreen::Flying);
}

TEST_CASE("flow: the shop comes from the title's « Hangar » and goes back to it (C15)") {
    Flow flow;
    CHECK(flow.feed(FlowIntent::Shop) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Shop);
    CHECK(view::name(GameScreen::Shop) == "shop");
    CHECK_FALSE(flow.intent(sim::Command::Action).has_value()); // a tap does not start a game
    CHECK(flow.feed(FlowIntent::Pause) == FlowOrder::None);
    CHECK(flow.feed(FlowIntent::News) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Shop);
    CHECK(flow.feed(FlowIntent::Back) == FlowOrder::None); // Escape, « Retour »
    CHECK(flow.screen() == GameScreen::Title);
    CHECK(flow.previous() == GameScreen::Shop);
    // No game starts while the camera glides back from the hangar.
    CHECK(flow.feed(FlowIntent::Primary) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Title);
    static_cast<void>(flow.update(view::FlowSettings{}.shop_glide, kWaiting));
    CHECK(flow.feed(FlowIntent::Primary) == FlowOrder::Start);
    CHECK(flow.screen() == GameScreen::Departure);
    // Only from the title.
    Flow flight = flying();
    CHECK(flight.feed(FlowIntent::Shop) == FlowOrder::None);
    CHECK(flight.screen() == GameScreen::Flying);
}

TEST_CASE("flow: the missions come from the title's « Missions »; « Jouer le défi » starts the "
          "day's world (C31)") {
    Flow flow;
    CHECK(flow.feed(FlowIntent::Missions) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Missions);
    CHECK(view::name(GameScreen::Missions) == "missions");
    CHECK_FALSE(flow.intent(sim::Command::Action).has_value()); // a tap does not start a game
    CHECK(flow.feed(FlowIntent::Pause) == FlowOrder::None);
    CHECK(flow.feed(FlowIntent::News) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Missions);
    CHECK(flow.feed(FlowIntent::Back) == FlowOrder::None); // Escape, « Retour »
    CHECK(flow.screen() == GameScreen::Title);
    CHECK(flow.previous() == GameScreen::Missions);

    // « Jouer le défi » (or Space, Enter: its main button): the waiting game
    // takes off, as from the title.
    for (const FlowIntent intent : {FlowIntent::Challenge, FlowIntent::Primary}) {
        Flow missions;
        CHECK(missions.update(kFrame, kWaiting) == FlowOrder::None);
        CHECK(missions.feed(FlowIntent::Missions) == FlowOrder::None);
        CHECK(missions.feed(intent) == FlowOrder::Challenge);
        CHECK(view::name(FlowOrder::Challenge) == "challenge");
        CHECK(missions.screen() == GameScreen::Departure);
        CHECK(missions.previous() == GameScreen::Missions);
        CHECK(missions.update(kFrame, kWaiting) == FlowOrder::None); // on its way
        CHECK(missions.screen() == GameScreen::Departure);
        CHECK(missions.update(kFrame, kFlying) == FlowOrder::None);
        CHECK(missions.screen() == GameScreen::Flying);
    }
    // Only from the title; the challenge only from the missions.
    Flow title;
    CHECK(title.feed(FlowIntent::Challenge) == FlowOrder::None);
    CHECK(title.screen() == GameScreen::Title);
    Flow flight = flying();
    CHECK(flight.feed(FlowIntent::Missions) == FlowOrder::None);
    CHECK(flight.feed(FlowIntent::Challenge) == FlowOrder::None);
    CHECK(flight.screen() == GameScreen::Flying);
}

TEST_CASE("flow: the credits open from the settings and go back to them (C32)") {
    Flow flow;
    CHECK(flow.feed(FlowIntent::Credits) == FlowOrder::None); // not from the title
    CHECK(flow.screen() == GameScreen::Title);
    REQUIRE(flow.feed(FlowIntent::Settings) == FlowOrder::None);
    CHECK(flow.feed(FlowIntent::Credits) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Credits);
    CHECK(flow.previous() == GameScreen::Settings);
    CHECK_FALSE(flow.intent(sim::Command::Action).has_value());
    CHECK(flow.feed(FlowIntent::Back) == FlowOrder::None); // Escape, « Retour »
    CHECK(flow.screen() == GameScreen::Settings);
    CHECK(flow.previous() == GameScreen::Credits);
    CHECK(flow.feed(FlowIntent::Credits) == FlowOrder::None);
    CHECK(flow.feed(FlowIntent::Primary) == FlowOrder::None); // Space, Enter: « Retour »
    CHECK(flow.screen() == GameScreen::Settings);
    CHECK(flow.feed(FlowIntent::Back) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Title);
    CHECK(view::name(GameScreen::Credits) == "credits");
}

TEST_CASE("flow: in flight, the main button does nothing; a pause stops the game") {
    Flow flow = flying();
    CHECK(flow.feed(FlowIntent::Primary) == FlowOrder::None); // Space, a tap
    CHECK(flow.screen() == GameScreen::Flying);
    CHECK(flow.feed(FlowIntent::Pause) == FlowOrder::Pause);
    CHECK(flow.screen() == GameScreen::Pause);
    CHECK_FALSE(flow.moves());
    // A focus loss while paused keeps the pause.
    CHECK(flow.feed(FlowIntent::Pause) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Pause);

    Flow escaped = flying();
    CHECK(escaped.feed(FlowIntent::Back) == FlowOrder::Pause); // Escape in flight
    CHECK(escaped.screen() == GameScreen::Pause);
}

TEST_CASE("flow: resuming counts down 1.5 s, the game still, then moves again") {
    // The menu leaves, then 3, 2, 1, « Go ! » (decision 18).
    const f32 countdown = view::FlowSettings{}.countdown;
    CHECK(countdown == doctest::Approx(view::kMenuStyle.transition.leave.duration + 1.5f));
    Flow flow = flying();
    REQUIRE(flow.feed(FlowIntent::Pause) == FlowOrder::Pause);
    CHECK(flow.feed(FlowIntent::Primary) == FlowOrder::None); // « Reprendre »
    CHECK(flow.screen() == GameScreen::Countdown);
    CHECK_FALSE(flow.moves());
    // Taps and Space do nothing during the countdown.
    CHECK(flow.feed(FlowIntent::Primary) == FlowOrder::None);
    CHECK(flow.update(countdown - 0.1f, kFlying) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Countdown);
    CHECK(flow.update(0.2f, kFlying) == FlowOrder::Resume);
    CHECK(flow.screen() == GameScreen::Flying);
    CHECK(flow.moves());
}

TEST_CASE("flow: a pause during the countdown pauses again") {
    Flow flow = flying();
    REQUIRE(flow.feed(FlowIntent::Pause) == FlowOrder::Pause);
    REQUIRE(flow.feed(FlowIntent::Resume) == FlowOrder::None);
    CHECK(flow.update(0.5f, kFlying) == FlowOrder::None);
    CHECK(flow.feed(FlowIntent::Back) == FlowOrder::None); // the game never moved
    CHECK(flow.screen() == GameScreen::Pause);
    // The countdown starts over.
    REQUIRE(flow.feed(FlowIntent::Back) == FlowOrder::None);
    CHECK(flow.update(view::FlowSettings{}.countdown - 0.1f, kFlying) == FlowOrder::None);
    CHECK(flow.update(0.2f, kFlying) == FlowOrder::Resume);
}

TEST_CASE("flow: without a countdown, the game resumes at once") {
    Flow flow = flying({.countdown = 0.0f});
    REQUIRE(flow.feed(FlowIntent::Pause) == FlowOrder::Pause);
    CHECK(flow.feed(FlowIntent::Resume) == FlowOrder::Resume);
    CHECK(flow.screen() == GameScreen::Flying);
}

TEST_CASE("flow: a pause during the take-off goes back to it") {
    Flow flow({.countdown = 0.0f});
    REQUIRE(flow.feed(FlowIntent::Primary) == FlowOrder::Start);
    CHECK(flow.update(kFrame, {.stage = GameStage::TakingOff}) == FlowOrder::None);
    CHECK(flow.feed(FlowIntent::Pause) == FlowOrder::Pause);
    CHECK(flow.feed(FlowIntent::Primary) == FlowOrder::Resume);
    CHECK(flow.screen() == GameScreen::Departure);
}

TEST_CASE("flow: the end of the game, after the crash, then « Rejouer » or « Menu »") {
    Flow flow = flying();
    CHECK(flow.update(kFrame, kEnding) == FlowOrder::None); // the crash plays out
    CHECK(flow.screen() == GameScreen::Flying);
    CHECK(flow.update(kFrame, kOverTooSoon) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Over);
    CHECK_FALSE(flow.moves());
    // Not before the rules would take a new game.
    CHECK(flow.feed(FlowIntent::Primary) == FlowOrder::None);
    CHECK(flow.feed(FlowIntent::Back) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Over);
    CHECK(flow.update(kFrame, kOver) == FlowOrder::None);

    SUBCASE("Rejouer: a new game, straight to its take-off") {
        CHECK(flow.feed(FlowIntent::Primary) == FlowOrder::Replay);
        CHECK(flow.screen() == GameScreen::Departure);
        CHECK(flow.update(kFrame, kOver) == FlowOrder::None); // not stepped yet
        CHECK(flow.screen() == GameScreen::Departure);
        CHECK(flow.update(kFrame, kFlying) == FlowOrder::None);
        CHECK(flow.screen() == GameScreen::Flying);
    }
    SUBCASE("Menu (or Escape): a new game waits under the title") {
        CHECK(flow.feed(FlowIntent::Back) == FlowOrder::ToTitle);
        CHECK(flow.screen() == GameScreen::Title);
        CHECK(flow.update(kFrame, kOver) == FlowOrder::None);
        CHECK(flow.update(kFrame, kWaiting) == FlowOrder::None);
        CHECK(flow.screen() == GameScreen::Title);
        CHECK(flow.feed(FlowIntent::Primary) == FlowOrder::Start);
    }
    SUBCASE("the button « Rejouer »") {
        CHECK(flow.feed(FlowIntent::Replay) == FlowOrder::Replay);
    }
    SUBCASE("the button « Menu »") {
        CHECK(flow.feed(FlowIntent::Menu) == FlowOrder::ToTitle);
    }
}

TEST_CASE("flow: the pause menu's « Rejouer » and « Menu » (decision 17)") {
    Flow replay = flying();
    REQUIRE(replay.feed(FlowIntent::Pause) == FlowOrder::Pause);
    CHECK(replay.feed(FlowIntent::Replay) == FlowOrder::Replay);
    CHECK(replay.screen() == GameScreen::Departure);

    Flow menu = flying();
    REQUIRE(menu.feed(FlowIntent::Pause) == FlowOrder::Pause);
    CHECK(menu.feed(FlowIntent::Menu) == FlowOrder::ToTitle);
    CHECK(menu.screen() == GameScreen::Title);
}

TEST_CASE("flow: a game ending while paused shows its end") {
    Flow flow = flying();
    REQUIRE(flow.feed(FlowIntent::Pause) == FlowOrder::Pause);
    CHECK(flow.update(kFrame, kOver) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Over);
}

TEST_CASE("flow: a game started without the screens (--screenshot) is followed") {
    Flow flow;
    CHECK(flow.update(kFrame, kFlying) == FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Flying);
    Flow taking_off;
    CHECK(taking_off.update(kFrame, {.stage = GameStage::TakingOff}) == FlowOrder::None);
    CHECK(taking_off.screen() == GameScreen::Departure);
}

TEST_CASE("flow: the keys of each screen (C13, decision 10)") {
    Flow flow({.countdown = 0.0f});
    // On the title: Space and Enter play, Escape is back (nothing here).
    CHECK(flow.key(Key::Space) == FlowIntent::Primary);
    CHECK(flow.key(Key::Enter) == FlowIntent::Primary);
    CHECK(flow.key(Key::Escape) == FlowIntent::Back);
    CHECK(flow.key(Key::P) == FlowIntent::Pause);
    // Moves and other keys are the game's.
    CHECK_FALSE(flow.key(Key::Left));
    CHECK_FALSE(flow.key(Key::W));
    CHECK_FALSE(flow.key(Key::Q));

    REQUIRE(press(flow, Key::Enter) == FlowOrder::Start);
    REQUIRE(flow.update(kFrame, kFlying) == FlowOrder::None);
    // In flight, Space does nothing; P and Escape pause.
    CHECK(press(flow, Key::Space) == FlowOrder::None);
    CHECK(press(flow, Key::P) == FlowOrder::Pause);
    // Paused, P resumes (as in C12), and so do Space, Enter and Escape.
    CHECK(flow.key(Key::P) == FlowIntent::Resume);
    CHECK(press(flow, Key::P) == FlowOrder::Resume);
    for (const Key key : {Key::Space, Key::Enter, Key::Escape}) {
        REQUIRE(flow.feed(FlowIntent::Pause) == FlowOrder::Pause);
        CHECK(press(flow, key) == FlowOrder::Resume);
    }
}

TEST_CASE("flow: the controls' commands carry the screens' intents, not the moves") {
    Flow flow = flying();
    CHECK(flow.intent(sim::Command::Pause) == FlowIntent::Pause); // a focus loss
    CHECK(flow.intent(sim::Command::Resume) == FlowIntent::Resume);
    CHECK_FALSE(flow.intent(sim::Command::Left)); // the game's
    CHECK_FALSE(flow.intent(sim::Command::Up));
    CHECK_FALSE(flow.intent(sim::Command::Action)); // a tap in flight: nothing
    CHECK_FALSE(flow.intent(sim::Command::Abandon));
    // On the title, any touch starts the game, a swipe too (decision 20).
    const Flow title;
    CHECK(title.intent(sim::Command::Action) == FlowIntent::Primary);
    CHECK(title.intent(sim::Command::Left) == FlowIntent::Primary);
    CHECK(title.intent(sim::Command::Down) == FlowIntent::Primary);
    // The pause menu takes touches on its buttons only (decision 7): a tap
    // elsewhere neither resumes nor plays again.
    REQUIRE(flow.feed(FlowIntent::Pause) == FlowOrder::Pause);
    CHECK_FALSE(flow.intent(sim::Command::Action));
    CHECK_FALSE(flow.intent(sim::Command::Right));
}

TEST_CASE("flow: never allocates") {
    const usize before = testing::allocation_count();
    Flow        flow;
    static_cast<void>(flow.feed(FlowIntent::Primary));
    static_cast<void>(flow.update(kFrame, kFlying));
    static_cast<void>(flow.feed(FlowIntent::Pause));
    static_cast<void>(flow.feed(FlowIntent::Resume));
    static_cast<void>(flow.update(2.0f, kFlying));
    static_cast<void>(flow.update(kFrame, kOver));
    static_cast<void>(flow.feed(FlowIntent::Primary));
    CHECK(testing::allocation_count() == before);
    CHECK(view::name(flow.screen()) == "departure");
    CHECK(view::name(FlowOrder::ToTitle) == "to title");
}
