#include <g2t/view/mission_banner.hpp>
#include <g2t/view/mission_bricks.hpp>
#include <g2t/view/missions_screen.hpp>
#include <g2t/view/over_screen.hpp>
#include <g2t/view/pause_screen.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>
#include <view/menu_screens.hpp>

#include <memory>
#include <string>
#include <utility>

// The missions' screen (C31 T4): the series' panel, the daily challenge's,
// « Retour » and « Jouer le défi »; the bricks it shares with the pause and
// the end (counts, the day). In game (T5): the pause's panel, the end's,
// the banner in flight.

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

namespace {

// The pause's missions, the challenge's line or not.
[[nodiscard]] view::PauseMissions pause_missions(bool challenge) {
    view::PauseMissions missions{.series = 4, .multiplier = 4, .missions = mid_frame.missions};
    if (challenge) {
        missions.challenge =
            line(120, 300, true, false, "Défi du jour : Volez 300 m en une partie");
    }
    return missions;
}

[[nodiscard]] std::unique_ptr<view::PauseScreen>
paused(const ui::Screen& screen, const std::optional<view::PauseMissions>& missions) {
    auto pause = std::make_unique<view::PauseScreen>(testing::game_font().font);
    pause->update(GameScreen::Pause, GameScreen::Flying, missions, 0.0f);
    pause->update(GameScreen::Pause, GameScreen::Flying, missions, 1.0f);
    pause->build(screen);
    return pause;
}

[[nodiscard]] std::unique_ptr<view::OverScreen>
ended(const ui::Screen& screen, const view::OverMissions& missions, f32 time = 3.0f) {
    auto                  over = std::make_unique<view::OverScreen>(testing::game_font().font);
    const view::OverFrame frame{
        .score    = 4'200.0,
        .distance = 1'800.0,
        .coins    = 40,
        .missions = missions,
    };
    over->update(GameScreen::Over, GameScreen::Flying, frame, 0.0f);
    over->update(GameScreen::Over, GameScreen::Flying, frame, time);
    over->build(screen);
    return over;
}

} // namespace

TEST_CASE("pause with the missions: the panel under the row (upright), on the right (wide), "
          "in the safe area (decision 15)") {
    for (const bool challenge : {false, true}) {
        for (const ui::Screen& screen : testing::screens) {
            CAPTURE(screen.size.x);
            CAPTURE(challenge);
            const auto               pause  = paused(screen, pause_missions(challenge));
            const view::PauseLayout& layout = pause->layout();
            CHECK(testing::inside(layout.missions, screen.safe));
            CHECK(layout.squeeze >= view::kMenuStyle.missions.pause.least);
            CHECK(layout.squeeze <= 1.0f);
            for (const Rect& touch : layout.touches) {
                CHECK(testing::inside(touch, screen.safe));
                CHECK(testing::apart(touch, layout.missions));
            }
            CHECK(layout.title.y < layout.buttons.at(0).min.y);
            if (screen.size.x > screen.size.y) {
                CHECK(layout.buttons.back().max.x < layout.missions.min.x);
            } else {
                CHECK(layout.buttons.at(0).max.y < layout.missions.min.y);
            }
            CHECK(pause->batch().dropped() == 0);
            CHECK(pause->series_text() == "Série 4");
            CHECK(pause->multiplier_text() == "×4");
        }
    }
    // The challenge's line makes it taller; without missions, the menu of before.
    CHECK(paused(testing::portrait, pause_missions(true))->layout().missions.size().y >
          paused(testing::portrait, pause_missions(false))->layout().missions.size().y);
    const auto before = paused(testing::portrait, std::nullopt);
    CHECK(before->layout().missions.size().y == 0.0f);
    CHECK(before->series_text().empty());
}

TEST_CASE("pause with the missions: their texts kept as it leaves, never allocating") {
    std::string         text     = "Ramassez 70 pièces en une partie";
    view::PauseMissions missions = pause_missions(true);
    missions.missions.at(0).text = text;
    auto        pause            = paused(testing::portrait, missions);
    const usize before           = testing::allocation_count();
    for (int i = 0; i < 30; ++i) {
        pause->update(GameScreen::Pause, GameScreen::Flying, missions, kFrame);
        pause->build(i < 15 ? testing::portrait : testing::landscape);
    }
    CHECK(testing::allocation_count() == before);
    // « Rejouer »: the next series may come as it leaves; it shows the old.
    text.assign(text.size(), '?');
    pause->update(GameScreen::Departure, GameScreen::Pause, std::nullopt, kFrame);
    pause->build(testing::portrait);
    CHECK(pause->series_text() == "Série 4");
    CHECK(pause->layout().missions.size().y > 0.0f);
    CHECK_FALSE(pause->batch().quads().empty());
}

TEST_CASE("end with the missions: the panel under the card (upright), under the row (wide); "
          "« Série terminée : ×5 ! » (decision 7)") {
    const std::string        first  = "Ramassez 70 pièces en une partie";
    const std::string        second = "Volez 3 km sans heurt";
    const std::string        third  = "Volez 30 km au total";
    const view::OverMissions missions{
        .done       = {first, second},
        .done_count = 2,
        .challenge  = 250,
        .series     = 5,
    };
    // The most it may say: the three, the challenge, the series.
    const view::OverMissions most{
        .done       = {first, second, third},
        .done_count = 3,
        .challenge  = 250,
        .series     = 5,
    };
    const std::array cases{
        std::pair{testing::portrait, missions},    std::pair{testing::landscape, missions},
        std::pair{testing::small_phone, missions}, std::pair{testing::desktop, missions},
        std::pair{testing::portrait, most},        std::pair{testing::landscape, most},
        std::pair{testing::small_phone, most},
    };
    for (const auto& [screen, said] : cases) {
        CAPTURE(screen.size.x);
        CAPTURE(said.done_count);
        const auto              over   = ended(screen, said);
        const view::OverLayout& layout = over->layout();
        CHECK(testing::inside(layout.missions, screen.safe));
        CHECK(testing::apart(layout.missions, layout.card));
        for (const Rect& touch : layout.touches) {
            CHECK(testing::inside(touch, screen.safe));
            CHECK(testing::apart(touch, layout.missions));
        }
        if (screen.size.x > screen.size.y) {
            CHECK(layout.missions.min.x > layout.card.max.x);
            CHECK(layout.missions.min.y > layout.buttons.at(0).max.y);
        } else {
            CHECK(layout.missions.min.y > layout.card.max.y);
            CHECK(layout.buttons.at(0).min.y > layout.missions.max.y);
        }
        CHECK(over->batch().dropped() == 0);
    }
    const auto over = ended(testing::portrait, missions);
    CHECK(over->series_text() == "Série terminée : ×5 !");
    CHECK(over->challenge_text() == "Défi du jour réussi : +250");
    // Past the cap, coins.
    CHECK(ended(testing::portrait, {.coins = 500})->series_text() ==
          "Série terminée : +500 pièces !");
    // Nothing to say: the end of before.
    const auto plain = ended(testing::portrait, {});
    CHECK(plain->layout().missions.size().y == 0.0f);
    CHECK(plain->series_text().empty());
    CHECK(plain->layout().buttons.at(0).min.y < over->layout().buttons.at(0).min.y);
    // The ribbon strikes after the score has landed.
    CHECK(ended(testing::portrait, missions, 0.5f)->batch().quads().size() <
          over->batch().quads().size());
}

TEST_CASE("banner: « Mission accomplie ! » in flight, one after the other; held by the pause, "
          "dropped at the end") {
    const f32 lasts = view::kMenuStyle.missions.banner.show +
                      view::kMenuStyle.transition.leave.duration +
                      view::MissionBannerTuning{}.between;
    for (const ui::Screen& screen : testing::screens) {
        CAPTURE(screen.size.x);
        view::MissionBanner banner(testing::game_font().font);
        banner.push("Volez 1,5 km en une partie");
        banner.update(GameScreen::Flying, 0.5f);
        banner.build(screen);
        CHECK(testing::inside(banner.layout().pill, screen.safe));
        CHECK_FALSE(banner.batch().quads().empty());
        CHECK(banner.batch().dropped() == 0);
        if (screen.size.x > screen.size.y) {
            // After the pause button, on the HUD's line.
            CHECK(banner.layout().pill.min.x >
                  screen.safe.min.x + (view::kUiStyle.pause.size * screen.scale));
        } else {
            CHECK(banner.layout().pill.center().x == doctest::Approx(screen.safe.center().x));
        }
    }
    view::MissionBanner banner(testing::game_font().font);
    banner.push("Volez 1,5 km en une partie");
    banner.push("Prenez un aimant");
    banner.update(GameScreen::Flying, kFrame);
    CHECK(banner.text() == "Volez 1,5 km en une partie");
    CHECK(banner.waiting() == 2);
    // Paused: held, not drawn.
    banner.update(GameScreen::Pause, 10.0f);
    banner.build(testing::portrait);
    CHECK(banner.batch().quads().empty());
    CHECK(banner.text() == "Volez 1,5 km en une partie");
    banner.update(GameScreen::Flying, lasts);
    CHECK(banner.text() == "Prenez un aimant");
    // No allocation in flight.
    const usize before = testing::allocation_count();
    for (int i = 0; i < 60; ++i) {
        banner.update(GameScreen::Flying, kFrame);
        banner.build(testing::portrait);
    }
    CHECK(testing::allocation_count() == before);
    // The game over: dropped.
    banner.update(GameScreen::Over, kFrame);
    CHECK(banner.text().empty());
    CHECK(banner.waiting() == 0);
    banner.build(testing::portrait);
    CHECK(banner.batch().quads().empty());
}

TEST_CASE("banner: its star lands with a sound, once; the challenge's goal reached has its own "
          "banner (C37)") {
    const auto missions_cued = [](const view::MissionBanner& banner) {
        return std::ranges::count_if(
            banner.cues(), [](const view::Cue& cue) { return cue.cheer == view::Cheer::Mission; });
    };
    const f32           delay = view::kMenuStyle.celebration.flight.star.delay;
    view::MissionBanner banner(testing::game_font().font);
    banner.push("Volez 1,5 km en une partie");
    banner.push("Volez 300 m en une partie", true);
    CHECK_FALSE(banner.challenge());
    int heard = 0;
    for (int frame = 0; static_cast<f32>(frame) * kFrame < 1.0f; ++frame) {
        banner.update(GameScreen::Flying, kFrame);
        heard += static_cast<int>(missions_cued(banner));
    }
    CHECK(heard == 1);
    // Before its star lands, then sparks around it.
    view::MissionBanner fresh(testing::game_font().font);
    fresh.push("Prenez un aimant");
    fresh.update(GameScreen::Flying, delay * 0.5f);
    fresh.build(testing::portrait);
    const usize dim = fresh.batch().quads().size();
    fresh.update(GameScreen::Flying, delay);
    fresh.build(testing::portrait);
    CHECK(fresh.batch().quads().size() > dim);
    // Paused: no sound, its time held.
    view::MissionBanner held(testing::game_font().font);
    held.push("Prenez un aimant");
    held.update(GameScreen::Pause, 1.0f);
    CHECK(missions_cued(held) == 0);
    // The challenge's turn: « Défi du jour réussi ! » (wider than « Mission accomplie ! »
    // for a short text), its coin, its sound.
    const f32 lasts = view::kMenuStyle.missions.banner.show +
                      view::kMenuStyle.transition.leave.duration +
                      view::MissionBannerTuning{}.between;
    banner.update(GameScreen::Flying, lasts);
    REQUIRE(banner.challenge());
    CHECK(banner.text() == "Volez 300 m en une partie");
    banner.update(GameScreen::Flying, delay + 0.1f);
    CHECK(missions_cued(banner) == 1);
    banner.build(testing::landscape);
    CHECK(testing::inside(banner.layout().pill, testing::landscape.safe));
    CHECK(banner.batch().dropped() == 0);
}
