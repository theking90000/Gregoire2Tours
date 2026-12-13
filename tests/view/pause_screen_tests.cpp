#include <g2t/view/pause_screen.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>
#include <view/menu_screens.hpp>

#include <memory>

using namespace g2t;
using input::EventType;
using testing::landscape;
using testing::portrait;
using view::FlowIntent;
using view::GameScreen;

namespace {

// The pause screen on `screen`, `time` seconds into `on` (after `previous`).
[[nodiscard]] std::unique_ptr<view::PauseScreen> shown(const ui::Screen& screen, f32 time,
                                                       GameScreen on       = GameScreen::Pause,
                                                       GameScreen previous = GameScreen::Flying) {
    auto pause = std::make_unique<view::PauseScreen>(testing::game_font().font);
    pause->update(on, previous, 0.0f);
    pause->update(on, previous, time);
    pause->build(screen);
    return pause;
}

const f32 leave_time = view::kMenuStyle.transition.leave.duration;
const f32 count_step = view::kMenuStyle.countdown.step;

} // namespace

TEST_CASE("pause screen: the title above a row of three buttons, in the safe area") {
    for (const ui::Screen& screen : testing::screens) {
        const auto               pause  = shown(screen, 1.0f);
        const view::PauseLayout& layout = pause->layout();
        for (usize i = 0; i < layout.buttons.size(); ++i) {
            CHECK(testing::inside(layout.touches.at(i), screen.safe));
            CHECK(layout.buttons.at(i).size().x >= 44.0f);
            CHECK(layout.title.y < layout.buttons.at(i).min.y - (layout.title_size * 0.5f));
            if (i > 0) {
                CHECK(testing::apart(layout.buttons.at(i - 1), layout.buttons.at(i)));
            }
        }
        // « Reprendre » is the big one.
        CHECK(layout.buttons[0].size().x > layout.buttons[1].size().x);
        CHECK(testing::veiled(pause->batch(), screen));
        CHECK(pause->batch().dropped() == 0);
    }
}

TEST_CASE("pause screen: its buttons give « Reprendre », « Rejouer », « Menu »") {
    auto pause = shown(portrait, 1.0f);
    for (const auto& [i, intent] :
         {std::pair{0, FlowIntent::Resume}, {1, FlowIntent::Replay}, {2, FlowIntent::Menu}}) {
        const Vec2 at = pause->layout().buttons.at(static_cast<usize>(i)).center();
        CHECK(pause->feed(testing::touch(portrait, EventType::PointerDown, at)).claimed);
        const view::ScreenInput up =
            pause->feed(testing::touch(portrait, EventType::PointerUp, at));
        CHECK(up.claimed);
        CHECK(up.intent == intent);
    }
    // Elsewhere, a touch is not the menu's: nothing resumes (decision 7).
    const Vec2 elsewhere{portrait.safe.center().x, portrait.safe.max.y - 40.0f};
    CHECK_FALSE(pause->feed(testing::touch(portrait, EventType::PointerDown, elsewhere)).claimed);
}

TEST_CASE("pause screen: « Reprendre », the menu leaves under the veil, then 3, 2, 1, « Go ! »") {
    // The menu leaving, the veil whole.
    const auto leaving =
        shown(portrait, leave_time * 0.5f, GameScreen::Countdown, GameScreen::Pause);
    CHECK(testing::veiled(leaving->batch(), portrait));
    // Not touchable any more.
    auto counting = shown(portrait, leave_time + 0.1f, GameScreen::Countdown, GameScreen::Pause);
    const Vec2 resume = counting->layout().buttons[0].center();
    CHECK_FALSE(counting->feed(testing::touch(portrait, EventType::PointerDown, resume)).claimed);
    // Each number in its step: a veil and a few glyphs, fewer than the menu.
    const usize menu = shown(portrait, 1.0f)->batch().quads().size();
    for (int step = 0; step < 4; ++step) {
        const auto count =
            shown(portrait, leave_time + (count_step * (static_cast<f32>(step) + 0.5f)),
                  GameScreen::Countdown, GameScreen::Pause);
        CHECK(testing::veiled(count->batch(), portrait));
        CHECK(count->batch().quads().size() > 1);
        CHECK(count->batch().quads().size() < menu);
    }
    // It strikes: bigger as it lands than once landed.
    const auto landing =
        shown(portrait, leave_time + 0.02f, GameScreen::Countdown, GameScreen::Pause);
    const auto landed =
        shown(portrait, leave_time + 0.2f, GameScreen::Countdown, GameScreen::Pause);
    CHECK(landing->batch().quads().back().rect.size().y >
          landed->batch().quads().back().rect.size().y);
    // Over: nothing.
    CHECK(
        shown(portrait, leave_time + (4.0f * count_step), GameScreen::Countdown, GameScreen::Pause)
            ->batch()
            .quads()
            .empty());
    CHECK(
        shown(portrait, 0.0f, GameScreen::Flying, GameScreen::Countdown)->batch().quads().empty());
}

TEST_CASE("pause screen: « Rejouer » and « Menu », the menu leaves with its veil") {
    for (const GameScreen to : {GameScreen::Departure, GameScreen::Title}) {
        const auto going = shown(landscape, leave_time * 0.5f, to, GameScreen::Pause);
        CHECK_FALSE(going->batch().quads().empty());
        CHECK(shown(landscape, leave_time, to, GameScreen::Pause)->batch().quads().empty());
    }
    // Nothing when the game simply flies, or under the title.
    CHECK(
        shown(portrait, 1.0f, GameScreen::Flying, GameScreen::Departure)->batch().quads().empty());
    CHECK(shown(portrait, 1.0f, GameScreen::Title, GameScreen::Title)->batch().quads().empty());
}

TEST_CASE("pause screen: a frame's update and build never allocate") {
    auto        pause  = shown(portrait, 0.0f);
    const usize before = testing::allocation_count();
    for (int i = 0; i < 40; ++i) {
        pause->update(i < 10 ? GameScreen::Pause : GameScreen::Countdown, GameScreen::Pause, 0.05f);
        pause->build(i % 2 == 0 ? portrait : landscape);
    }
    CHECK(testing::allocation_count() == before);
}
