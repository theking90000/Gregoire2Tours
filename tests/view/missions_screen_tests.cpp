#include <g2t/view/mission_bricks.hpp>
#include <g2t/view/missions_screen.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>
#include <view/menu_screens.hpp>

#include <memory>

// The missions' screen (C31 T4): the series' panel, the daily challenge's,
// « Retour » and « Jouer le défi »; the bricks it shares with the pause and
// the end (counts, the day).

using namespace g2t;
using input::EventType;
using testing::landscape;
using testing::portrait;
using view::GameScreen;
using view::MissionLine;

namespace {

constexpr f32 kFrame = 1.0f / 60.0f;

// A mission's line (designated initializers must name every field).
[[nodiscard]] constexpr MissionLine line(u64 value, u64 goal, bool distance = false,
                                         bool done = false, std::string_view text = {}) {
    return {.text = text, .value = value, .goal = goal, .distance = distance, .done = done};
}

// The mock-up's « mid » case: series 4, one mission done.
const view::MissionsFrame mid_frame{
    .ready          = true,
    .series         = 4,
    .multiplier     = 4,
    .cap            = 30,
    .coins_past_cap = 500,
    .missions =
        {
            line(70, 70, false, true, "Ramassez 70 pièces en une partie"),
            line(1800, 3000, true, false, "Volez 3 km sans heurt"),
            line(22'000, 30'000, true, false, "Volez 30 km au total"),
        },
    .challenge =
        {
            .day    = {.year = 2026, .month = 12, .day = 19},
            .text   = "Ramassez 90 pièces en une partie",
            .reward = 250,
            .won    = false,
        },
};

// The missions' screen, `time` seconds into `on`.
[[nodiscard]] std::unique_ptr<view::MissionsScreen>
shown(const ui::Screen& screen, f32 time, GameScreen on = GameScreen::Missions,
      GameScreen previous = GameScreen::Title, const view::MissionsFrame& frame = mid_frame) {
    auto missions = std::make_unique<view::MissionsScreen>(testing::game_font().font);
    missions->update(on, previous, frame, 0.0f);
    missions->build(screen);
    missions->update(on, previous, frame, time);
    missions->build(screen);
    return missions;
}

view::ScreenInput tap(view::MissionsScreen& missions, const ui::Screen& screen, Vec2 at) {
    static_cast<void>(missions.feed(testing::touch(screen, EventType::PointerDown, at)));
    return missions.feed(testing::touch(screen, EventType::PointerUp, at));
}

} // namespace

TEST_CASE("missions: a mission's count, as its bar says it") {
    CHECK(view::count_text(line(45, 70)).view() == "45 / 70");
    CHECK(view::count_text(line(1'200, 1'500)).view() == "1 200 / 1 500");
    CHECK(view::count_text(line(450, 800, true)).view() == "450 / 800 m");
    CHECK(view::count_text(line(1'800, 3'000, true)).view() == "1,8 / 3 km");
    CHECK(view::count_text(line(0, 18'000, true)).view() == "0 / 18 km");
    CHECK(view::count_text(line(12'345, 80'000, true)).view() == "12,3 / 80 km");
    CHECK(view::share_of(line(45, 90)) == doctest::Approx(0.5f));
    CHECK(view::share_of(line(0, 90, false, true)) == 1.0f);
    CHECK(view::share_of(line(200, 90)) == 1.0f);
}

TEST_CASE("missions: the challenge's day, in French") {
    CHECK(view::day_text({.year = 2026, .month = 12, .day = 19}).view() == "Samedi 19 décembre");
    CHECK(view::day_text({.year = 2027, .month = 3, .day = 1}).view() == "Lundi 1er mars");
    CHECK(view::day_text({.year = 2026, .month = 8, .day = 15}).view() == "Samedi 15 août");
    CHECK(view::day_text({.year = 2026, .month = 2, .day = 30}).view().empty());
}

TEST_CASE("missions' screen: the title, both panels and the buttons, in the safe area") {
    for (const ui::Screen& screen : testing::screens) {
        CAPTURE(screen.size.x);
        const auto                  missions = shown(screen, 1.0f);
        const view::MissionsLayout& layout   = missions->layout();
        CHECK(testing::inside(layout.missions, screen.safe));
        CHECK(testing::inside(layout.challenge, screen.safe));
        CHECK(testing::inside(layout.back_touch, screen.safe));
        CHECK(testing::inside(layout.play_touch, screen.safe));
        CHECK(testing::apart(layout.back_touch, layout.play_touch));
        CHECK(layout.title.y < layout.missions.min.y);
        for (const Rect& row : layout.rows) {
            CHECK(testing::inside(row, layout.missions));
        }
        CHECK(layout.rows.at(2).max.y < layout.hint.y);
        CHECK(layout.hint.y < layout.missions.max.y);
        if (layout.wide) {
            // The missions on the left, the challenge and the buttons on the right.
            CHECK(layout.missions.max.x < layout.challenge.min.x);
            CHECK(layout.challenge.max.y < layout.back.min.y);
            CHECK(layout.back.min.x > layout.missions.max.x);
        } else {
            CHECK(layout.missions.max.y < layout.challenge.min.y);
            CHECK(layout.challenge.max.y < layout.back.min.y);
        }
        CHECK(layout.challenge_lines >= 1);
        CHECK(missions->batch().dropped() == 0);
    }
    const auto missions = shown(portrait, 1.0f);
    CHECK(missions->series_text() == "Série 4");
    CHECK(missions->hint_text() == "Les trois finies : ×5");
    CHECK(missions->day_text() == "Samedi 19 décembre");
}

TEST_CASE("missions' screen: at the cap, the series gives coins") {
    view::MissionsFrame capped = mid_frame;
    capped.series              = 31;
    capped.multiplier          = 30;
    CHECK(shown(portrait, 1.0f, GameScreen::Missions, GameScreen::Title, capped)->hint_text() ==
          "Les trois finies : +500 pièces");
}

TEST_CASE("missions' screen: « Retour » and « Jouer le défi »; it leaves for the title, and is "
          "thrown down by the challenge") {
    for (const ui::Screen& screen : {portrait, landscape}) {
        auto missions = shown(screen, 1.0f);
        CHECK(tap(*missions, screen, missions->layout().back.center()).intent ==
              view::FlowIntent::Back);
        CHECK(tap(*missions, screen, missions->layout().play.center()).intent ==
              view::FlowIntent::Challenge);
        // A touch beside its panels and buttons is not the screen's.
        CHECK_FALSE(missions
                        ->feed(testing::touch(screen, EventType::PointerDown,
                                              {screen.safe.min.x + 2.0f, screen.safe.max.y - 2.0f}))
                        .claimed);
    }
    const f32 leave = view::kMenuStyle.transition.leave.duration;
    for (const GameScreen to : {GameScreen::Title, GameScreen::Departure}) {
        CHECK_FALSE(
            shown(portrait, leave * 0.5f, to, GameScreen::Missions)->batch().quads().empty());
        CHECK(shown(portrait, leave, to, GameScreen::Missions)->batch().quads().empty());
    }
    // Not up: nothing drawn, nothing touched.
    auto gone = shown(portrait, 1.0f, GameScreen::Title, GameScreen::Title);
    CHECK(gone->batch().quads().empty());
    CHECK_FALSE(tap(*gone, portrait, gone->layout().back.center()).claimed);
}

TEST_CASE("missions' screen: before the missions are read, its title and « Retour » alone") {
    auto missions = shown(portrait, 1.0f, GameScreen::Missions, GameScreen::Title, {});
    CHECK_FALSE(missions->batch().quads().empty());
    CHECK(tap(*missions, portrait, missions->layout().back.center()).intent ==
          view::FlowIntent::Back);
    CHECK_FALSE(tap(*missions, portrait, missions->layout().play.center()).intent.has_value());
    CHECK(missions->batch().quads().size() < shown(portrait, 1.0f)->batch().quads().size());
}

TEST_CASE("missions' screen: frames and touches never allocate") {
    auto        missions = shown(portrait, 1.0f);
    const usize before   = testing::allocation_count();
    for (int i = 0; i < 60; ++i) {
        const ui::Screen& screen = i < 30 ? portrait : landscape;
        if (i % 10 == 0) {
            static_cast<void>(tap(*missions, screen, missions->layout().back.center()));
        }
        missions->update(GameScreen::Missions, GameScreen::Title, mid_frame, kFrame);
        missions->build(screen);
    }
    CHECK(testing::allocation_count() == before);
}
