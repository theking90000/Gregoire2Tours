#include <g2t/view/settings_screen.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>
#include <view/menu_screens.hpp>

#include <memory>

// The settings screen (C17 T7, C32): sliders of six notches that a touch,
// a drag or the arrow keys set, « Crédits » and « Retour ».

using namespace g2t;
using input::EventType;
using testing::landscape;
using testing::portrait;
using view::GameScreen;
using view::SettingRow;

namespace {

constexpr f32 kFrame = 1.0f / 60.0f;

// The settings, `time` seconds into `on`.
[[nodiscard]] std::unique_ptr<view::SettingsScreen> shown(const ui::Screen& screen, f32 time,
                                                          GameScreen on = GameScreen::Settings,
                                                          GameScreen previous = GameScreen::Title) {
    auto settings = std::make_unique<view::SettingsScreen>(testing::game_font().font);
    settings->update(on, previous, 0.0f);
    settings->build(screen);
    settings->update(on, previous, time);
    settings->build(screen);
    return settings;
}

// A touch and its release at `at` (points): what the release did, and
// the value the touch changed.
view::SettingsInput tap(view::SettingsScreen& settings, const ui::Screen& screen, Vec2 at) {
    const view::SettingsInput down =
        settings.feed(testing::touch(screen, EventType::PointerDown, at));
    view::SettingsInput up = settings.feed(testing::touch(screen, EventType::PointerUp, at));
    up.changed             = up.changed ? up.changed : down.changed;
    return up;
}

view::SettingsInput key(view::SettingsScreen& settings, input::Key which) {
    return settings.feed({.type = EventType::KeyDown, .key = which});
}

void wait(view::SettingsScreen& settings, const ui::Screen& screen, f32 seconds) {
    const auto frames = static_cast<int>(seconds / kFrame);
    for (int frame = 0; frame < frames; ++frame) {
        settings.update(GameScreen::Settings, GameScreen::Title, kFrame);
        settings.build(screen);
    }
}

// The centre of a slider's notch `level`.
[[nodiscard]] Vec2 notch(const view::SettingsScreen& settings, SettingRow row, f32 level) {
    const auto at   = static_cast<usize>(row);
    const Vec2 span = settings.layout().notches.at(at);
    const f32  x    = span.x + ((span.y - span.x) * level / static_cast<f32>(view::kTopLevel));
    return {x, settings.layout().tracks.at(at).center().y};
}

} // namespace

TEST_CASE("settings screen: the title, the rows, « Crédits » and « Retour », in the safe area") {
    for (const ui::Screen& screen : testing::screens) {
        CAPTURE(screen.size.x);
        const auto                  settings = shown(screen, 1.0f);
        const view::SettingsLayout& layout   = settings->layout();
        CHECK(testing::inside(layout.panel, screen.safe));
        CHECK(testing::inside(layout.credits_touch, screen.safe));
        CHECK(testing::inside(layout.back_touch, screen.safe));
        CHECK(layout.title.y < layout.panel.min.y);
        CHECK(layout.panel.max.y < layout.credits.min.y);
        CHECK(testing::apart(layout.credits_touch, layout.back_touch));
        for (usize i = 0; i < view::kSettingRows; ++i) {
            CHECK(testing::inside(layout.tracks.at(i), layout.rows.at(i)));
            CHECK(testing::inside(layout.touches.at(i), layout.rows.at(i)));
            // The label is not part of the slider's touch.
            CHECK(layout.touches.at(i).min.x > layout.panel.min.x + layout.label_width);
            CHECK(layout.rows.at(i).size().y >= (44.0f * screen.scale) - 0.01f); // a finger's room
            CHECK(layout.notches.at(i).y - layout.notches.at(i).x > 100.0f);
        }
        CHECK_FALSE(settings->batch().quads().empty());
        CHECK(settings->batch().dropped() == 0);
        if (screen.size.x > screen.size.y) {
            CHECK(layout.panel.max.x <= screen.size.x * 0.6f); // the plane on the right
        }
    }
    // The smallest phone in landscape (C32 choice 15).
    const ui::Screen small = testing::phone({568.0f, 320.0f}, {});
    const auto       tight = shown(small, 1.0f);
    CHECK(testing::inside(tight->layout().back_touch, small.safe));
    CHECK(testing::inside(tight->layout().panel, small.safe));
}

TEST_CASE("settings screen: a touch on a track picks the nearest notch; the knob slides there") {
    auto settings = shown(portrait, 1.0f);
    CHECK(settings->values() == view::SettingsValues{});
    CHECK(settings->knob(SettingRow::Music) == static_cast<f32>(view::kTopLevel));

    const view::SettingsInput two =
        tap(*settings, portrait, notch(*settings, SettingRow::Music, 2.2f));
    CHECK(two.claimed);
    CHECK(two.changed == SettingRow::Music);
    CHECK_FALSE(two.trial); // the music: no trial
    CHECK_FALSE(two.intent.has_value());
    CHECK(settings->values().music == 2);
    wait(*settings, portrait, view::kMenuStyle.settings.track.slide.duration * 0.5f);
    const f32 halfway = settings->knob(SettingRow::Music);
    CHECK(halfway > 2.0f);
    CHECK(halfway < 5.0f);
    wait(*settings, portrait, 0.5f);
    CHECK(settings->knob(SettingRow::Music) == 2.0f);

    // Past the track's ends: the first or last notch; on the label: nothing.
    const Rect effects = settings->layout().tracks[1];
    CHECK(tap(*settings, portrait, {effects.min.x + 1.0f, effects.center().y}).trial);
    CHECK(settings->values().effects == 0);
    CHECK(tap(*settings, portrait, {effects.max.x - 1.0f, effects.center().y}).changed ==
          SettingRow::Effects);
    CHECK(settings->values().effects == view::kTopLevel);
    const Rect row = settings->layout().rows[1];
    CHECK_FALSE(tap(*settings, portrait, {row.min.x + 20.0f, row.center().y}).changed);
    CHECK(settings->values().effects == view::kTopLevel);
}

TEST_CASE(
    "settings screen: a drag holds the knob under the finger, the level follows the notches") {
    auto              settings = shown(portrait, 1.0f);
    const ui::Screen& screen   = portrait;
    CHECK_FALSE(settings
                    ->feed(testing::touch(screen, EventType::PointerDown,
                                          notch(*settings, SettingRow::Effects, 5.0f)))
                    .changed);
    const view::SettingsInput moved = settings->feed(testing::touch(
        screen, EventType::PointerMove, notch(*settings, SettingRow::Effects, 3.4f)));
    CHECK(moved.claimed);
    CHECK(moved.changed == SettingRow::Effects);
    CHECK_FALSE(moved.trial); // only when let go
    CHECK(settings->values().effects == 3);
    CHECK(settings->knob(SettingRow::Effects) == doctest::Approx(3.4f).epsilon(0.01));
    // Off the track, still the same finger's: to the first notch.
    static_cast<void>(settings->feed(
        testing::touch(screen, EventType::PointerMove, {0.0f, screen.size.y * 0.9f})));
    CHECK(settings->values().effects == 0);
    const view::SettingsInput up =
        settings->feed(testing::touch(screen, EventType::PointerUp, {0.0f, screen.size.y * 0.9f}));
    CHECK(up.claimed);
    CHECK(up.trial);
    wait(*settings, screen, 0.5f);
    CHECK(settings->knob(SettingRow::Effects) == 0.0f);
}

TEST_CASE("settings screen: up and down pick a row, left and right step it") {
    auto settings = shown(landscape, 1.0f);
    CHECK(settings->chosen() == SettingRow::Music);
    CHECK(key(*settings, input::Key::Down).claimed); // the first shows the row
    CHECK(settings->chosen() == SettingRow::Music);
    const view::SettingsInput left = key(*settings, input::Key::Left);
    CHECK(left.changed == SettingRow::Music);
    CHECK_FALSE(left.trial);
    CHECK(settings->values().music == view::kTopLevel - 1);
    CHECK(key(*settings, input::Key::Down).claimed);
    CHECK(settings->chosen() == SettingRow::Effects);
    // At the top: claimed, nothing changes, no trial.
    const view::SettingsInput top = key(*settings, input::Key::Right);
    CHECK(top.claimed);
    CHECK_FALSE(top.changed.has_value());
    CHECK_FALSE(top.trial);
    const view::SettingsInput step = key(*settings, input::Key::Left);
    CHECK(step.changed == SettingRow::Effects);
    CHECK(step.trial); // each step heard
    CHECK(settings->values() == view::SettingsValues{.music = 4, .effects = 4});
    // The quality: left and right go round its four values.
    CHECK(key(*settings, input::Key::Down).claimed);
    CHECK(settings->chosen() == SettingRow::Quality);
    CHECK(key(*settings, input::Key::Down).claimed); // the last row stays
    CHECK(settings->chosen() == SettingRow::Quality);
    const view::SettingsInput back = key(*settings, input::Key::Left);
    CHECK(back.changed == SettingRow::Quality);
    CHECK_FALSE(back.trial);
    CHECK(settings->values().quality == view::QualityChoice::Low);
    CHECK(key(*settings, input::Key::Right).changed == SettingRow::Quality);
    CHECK(settings->values().quality == view::QualityChoice::Auto);
    // A key held on the quality: one step only, its repeats taken, nothing changed.
    const view::SettingsInput held =
        settings->feed({.type = EventType::KeyDown, .key = input::Key::Right, .repeat = true});
    CHECK(held.claimed);
    CHECK_FALSE(held.changed.has_value());
    CHECK(settings->values().quality == view::QualityChoice::Auto);
    // On a slider, a held key goes on stepping.
    CHECK(key(*settings, input::Key::Up).claimed);
    CHECK(settings->feed({.type = EventType::KeyDown, .key = input::Key::Left, .repeat = true})
              .changed == SettingRow::Effects);
    CHECK(settings->values().effects == 3);
    // Space, Enter, Escape are the flow's (« Retour »).
    CHECK_FALSE(key(*settings, input::Key::Escape).claimed);
}

TEST_CASE("settings screen: the quality's selector: the arrows and the row step it, round") {
    auto                        settings = shown(portrait, 1.0f);
    const view::SettingsLayout& layout   = settings->layout();
    const Rect                  row      = layout.rows[static_cast<usize>(SettingRow::Quality)];
    CHECK(testing::inside(layout.previous, row));
    CHECK(testing::inside(layout.next, row));
    CHECK(testing::apart(layout.previous, layout.next));
    const view::SettingsInput next = tap(*settings, portrait, layout.next.center());
    CHECK(next.claimed);
    CHECK(next.changed == SettingRow::Quality);
    CHECK(settings->values().quality == view::QualityChoice::High);
    // Anywhere else on the row, its label too: forward.
    CHECK(tap(*settings, portrait, {row.min.x + 20.0f, row.center().y}).changed ==
          SettingRow::Quality);
    CHECK(settings->values().quality == view::QualityChoice::Medium);
    CHECK(tap(*settings, portrait, layout.tracks[2].center()).changed == SettingRow::Quality);
    CHECK(settings->values().quality == view::QualityChoice::Low);
    CHECK(tap(*settings, portrait, layout.next.center()).changed == SettingRow::Quality);
    CHECK(settings->values().quality == view::QualityChoice::Auto); // round
    CHECK(tap(*settings, portrait, layout.previous.center()).changed == SettingRow::Quality);
    CHECK(settings->values().quality == view::QualityChoice::Low);
    // The volumes did not move; the value slides in without dropping quads.
    CHECK(settings->values().music == view::kTopLevel);
    settings->update(GameScreen::Settings, GameScreen::Title, 0.05f);
    settings->build(portrait);
    CHECK(settings->batch().dropped() == 0);
}

TEST_CASE("settings screen: the values given at start show at once (the save's)") {
    auto settings = shown(portrait, 1.0f);
    settings->set_values({.music = 0, .effects = 3, .quality = view::QualityChoice::Medium});
    CHECK(settings->values().quality == view::QualityChoice::Medium);
    CHECK(settings->knob(SettingRow::Music) == 0.0f);
    CHECK(settings->knob(SettingRow::Effects) == 3.0f);
}

TEST_CASE("settings screen: « Crédits » and « Retour »; it leaves for the title or the credits") {
    auto                      settings = shown(landscape, 1.0f);
    const view::SettingsInput back = tap(*settings, landscape, settings->layout().back.center());
    CHECK(back.intent == view::FlowIntent::Back);
    CHECK_FALSE(back.changed.has_value());
    CHECK(tap(*settings, landscape, settings->layout().credits.center()).intent ==
          view::FlowIntent::Credits);
    CHECK(settings->values() == view::SettingsValues{});
    // A touch away from its panel and buttons is not the screen's.
    CHECK_FALSE(settings
                    ->feed(testing::touch(landscape, EventType::PointerDown,
                                          {landscape.size.x - 80.0f, 80.0f}))
                    .claimed);
    const f32 leave = view::kMenuStyle.transition.leave.duration;
    for (const GameScreen to : {GameScreen::Title, GameScreen::Credits}) {
        CHECK_FALSE(
            shown(landscape, leave * 0.5f, to, GameScreen::Settings)->batch().quads().empty());
        CHECK(shown(landscape, leave, to, GameScreen::Settings)->batch().quads().empty());
    }
    CHECK(shown(landscape, 1.0f, GameScreen::Title, GameScreen::Title)->batch().quads().empty());
    // Not up: its sliders and keys take nothing.
    auto gone = shown(portrait, 1.0f, GameScreen::Title, GameScreen::Title);
    CHECK_FALSE(tap(*gone, portrait, portrait.safe.center()).changed.has_value());
    CHECK_FALSE(key(*gone, input::Key::Left).claimed);
}

TEST_CASE("settings screen: frames, touches, drags, keys and rotations never allocate") {
    auto        settings = shown(portrait, 1.0f);
    const usize before   = testing::allocation_count();
    for (int i = 0; i < 60; ++i) {
        const ui::Screen& screen = i < 30 ? portrait : landscape;
        if (i % 10 == 0) {
            static_cast<void>(tap(*settings, screen, notch(*settings, SettingRow::Music, 1.0f)));
            static_cast<void>(settings->feed(testing::touch(
                screen, EventType::PointerDown, notch(*settings, SettingRow::Effects, 1.0f))));
        }
        static_cast<void>(settings->feed(
            testing::touch(screen, EventType::PointerMove,
                           notch(*settings, SettingRow::Effects, static_cast<f32>(i % 6)))));
        static_cast<void>(key(*settings, i % 2 == 0 ? input::Key::Left : input::Key::Right));
        settings->update(GameScreen::Settings, GameScreen::Title, kFrame);
        settings->build(screen);
    }
    CHECK(testing::allocation_count() == before);
}

TEST_CASE("settings screen: account opens only here and returns to settings") {
    for (const auto& screen : testing::screens) {
        auto settings = shown(screen, 1);
        CHECK(settings->layout().account.size().x == 0);
        settings->build(screen, true);
        const auto& layout = settings->layout();
        CHECK(testing::inside(layout.account_touch, screen.safe));
        CHECK(testing::apart(layout.account_touch, layout.credits_touch));
        CHECK(testing::apart(layout.account_touch, layout.back_touch));
        CHECK(settings->batch().dropped() == 0);
        const auto intent = tap(*settings, screen, layout.account.center()).intent;
        REQUIRE(intent == view::FlowIntent::Account);
        view::Flow flow;
        CHECK(flow.feed(view::FlowIntent::Account) == view::FlowOrder::None);
        CHECK(flow.screen() == GameScreen::Title);
        CHECK(flow.feed(view::FlowIntent::Settings) == view::FlowOrder::None);
        CHECK(flow.feed(view::FlowIntent::Account) == view::FlowOrder::None);
        CHECK(flow.screen() == GameScreen::Account);
        CHECK(flow.feed(view::FlowIntent::Back) == view::FlowOrder::None);
        CHECK(flow.screen() == GameScreen::Settings);
    }
}
