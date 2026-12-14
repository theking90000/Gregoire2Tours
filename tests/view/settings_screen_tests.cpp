#include <g2t/view/settings_screen.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>
#include <view/menu_screens.hpp>

#include <memory>

// The settings screen (C17 T7): two switches that flip at a touch, the
// credits that scroll, « Retour ».

using namespace g2t;
using input::EventType;
using testing::landscape;
using testing::portrait;
using view::GameScreen;
using view::SoundSwitch;

namespace {

constexpr f32 kFrame = 1.0f / 60.0f;

// The settings, `time` seconds into `on`.
[[nodiscard]] std::unique_ptr<view::SettingsScreen> shown(const ui::Screen& screen, f32 time,
                                                          GameScreen on = GameScreen::Settings,
                                                          GameScreen previous = GameScreen::Title) {
    auto settings = std::make_unique<view::SettingsScreen>(testing::game_font().font, "0.16.0");
    settings->update(on, previous, 0.0f);
    settings->build(screen);
    settings->update(on, previous, time);
    settings->build(screen);
    return settings;
}

// A touch and its release at `at` (points).
view::SettingsInput tap(view::SettingsScreen& settings, const ui::Screen& screen, Vec2 at) {
    static_cast<void>(settings.feed(testing::touch(screen, EventType::PointerDown, at)));
    return settings.feed(testing::touch(screen, EventType::PointerUp, at));
}

void wait(view::SettingsScreen& settings, const ui::Screen& screen, f32 seconds) {
    const auto frames = static_cast<int>(seconds / kFrame);
    for (int frame = 0; frame < frames; ++frame) {
        settings.update(GameScreen::Settings, GameScreen::Title, kFrame);
        settings.build(screen);
    }
}

} // namespace

TEST_CASE(
    "settings screen: the title, two switches, the credits and « Retour », in the safe area") {
    for (const ui::Screen& screen : testing::screens) {
        CAPTURE(screen.size.x);
        const auto                  settings = shown(screen, 1.0f);
        const view::SettingsLayout& layout   = settings->layout();
        CHECK(testing::inside(layout.switches, screen.safe));
        CHECK(testing::inside(layout.credits, screen.safe));
        CHECK(testing::inside(layout.back_touch, screen.safe));
        CHECK(layout.title.y < layout.switches.min.y);
        CHECK(layout.switches.max.y < layout.credits.min.y);
        CHECK(testing::apart(layout.back, layout.credits));
        for (usize i = 0; i < view::kSoundSwitches; ++i) {
            CHECK(testing::inside(layout.tracks.at(i), layout.rows.at(i)));
            CHECK(layout.rows.at(i).size().y >= (48.0f * screen.scale) - 0.01f); // a finger's room
        }
        CHECK(layout.credits.size().y > 100.0f);
        CHECK_FALSE(settings->batch().quads().empty());
        CHECK(settings->batch().dropped() == 0);
        if (screen.size.x > screen.size.y) {
            CHECK(layout.credits.max.x <= screen.size.x * 0.6f); // the plane on the right
        }
    }
}

TEST_CASE("settings screen: a touch anywhere on a row flips its switch; its knob slides") {
    auto settings = shown(portrait, 1.0f);
    CHECK(settings->switches() == view::SoundSwitches{.music = true, .effects = true});
    CHECK(settings->knob(SoundSwitch::Music) == 1.0f);

    // The music's row, on its label (not on the switch).
    const Rect music = settings->layout().rows[0];
    const auto flip  = tap(*settings, portrait, {music.min.x + 30.0f, music.center().y});
    CHECK(flip.claimed);
    CHECK(flip.flipped == SoundSwitch::Music);
    CHECK_FALSE(flip.intent.has_value());
    CHECK(settings->switches() == view::SoundSwitches{.music = false, .effects = true});
    CHECK(settings->knob(SoundSwitch::Music) == 1.0f); // it starts sliding
    wait(*settings, portrait, view::kMenuStyle.settings.toggle.slide.duration * 0.5f);
    const f32 halfway = settings->knob(SoundSwitch::Music);
    CHECK(halfway > 0.0f);
    CHECK(halfway < 1.0f);
    // Flipped back mid-slide: it turns back from there, never jumps.
    const Rect effects = settings->layout().rows[1];
    CHECK(tap(*settings, portrait, music.center()).flipped == SoundSwitch::Music);
    CHECK(settings->knob(SoundSwitch::Music) == doctest::Approx(halfway));
    wait(*settings, portrait, 0.5f);
    CHECK(settings->knob(SoundSwitch::Music) == 1.0f);

    // The effects', on its switch.
    CHECK(tap(*settings, portrait, settings->layout().tracks[1].center()).flipped ==
          SoundSwitch::Effects);
    CHECK_FALSE(settings->switches().effects);
    wait(*settings, portrait, 0.5f);
    CHECK(settings->knob(SoundSwitch::Effects) == 0.0f);
    CHECK(testing::inside(settings->layout().tracks[1], effects));
}

TEST_CASE("settings screen: the switches given at start show at once (C14 will keep them)") {
    auto settings = shown(portrait, 1.0f);
    settings->set_switches({.music = false, .effects = true});
    CHECK(settings->knob(SoundSwitch::Music) == 0.0f);
    CHECK(settings->knob(SoundSwitch::Effects) == 1.0f);
}

TEST_CASE("settings screen: « Retour » goes back; it leaves for the title") {
    auto                      settings = shown(landscape, 1.0f);
    const view::SettingsInput back = tap(*settings, landscape, settings->layout().back.center());
    CHECK(back.intent == view::FlowIntent::Back);
    CHECK_FALSE(back.flipped.has_value());
    CHECK(settings->switches() == view::SoundSwitches{});
    // A touch away from its panels and buttons is not the screen's.
    CHECK_FALSE(settings
                    ->feed(testing::touch(landscape, EventType::PointerDown,
                                          {landscape.size.x - 80.0f, 80.0f}))
                    .claimed);
    const f32 leave = view::kMenuStyle.transition.leave.duration;
    CHECK_FALSE(shown(landscape, leave * 0.5f, GameScreen::Title, GameScreen::Settings)
                    ->batch()
                    .quads()
                    .empty());
    CHECK(
        shown(landscape, leave, GameScreen::Title, GameScreen::Settings)->batch().quads().empty());
    CHECK(shown(landscape, 1.0f, GameScreen::Title, GameScreen::Title)->batch().quads().empty());
    // Not up: its rows take nothing.
    auto gone = shown(portrait, 1.0f, GameScreen::Title, GameScreen::Title);
    CHECK_FALSE(tap(*gone, portrait, portrait.safe.center()).flipped.has_value());
}

TEST_CASE("settings screen: the credits scroll where they do not fit, the lines in sight only") {
    auto settings = shown(testing::small_phone, 1.0f);
    CHECK(settings->range() > 0.0f);
    for (int notch = 0; notch < 200; ++notch) {
        input::Event wheel = testing::touch(testing::small_phone, EventType::Scroll,
                                            settings->layout().credits.center());
        wheel.scroll       = {0.0f, -1.0f};
        CHECK(settings->feed(wheel).claimed);
        settings->update(GameScreen::Settings, GameScreen::Title, kFrame);
        settings->build(testing::small_phone);
        CHECK(settings->batch().dropped() == 0);
    }
    wait(*settings, testing::small_phone, 1.0f);
    CHECK(settings->scroll() == doctest::Approx(settings->range()));
    // Each visit starts from the top.
    settings->update(GameScreen::Title, GameScreen::Settings, kFrame);
    settings->update(GameScreen::Settings, GameScreen::Title, 0.0f);
    CHECK(settings->scroll() == 0.0f);
}

TEST_CASE("settings screen: frames, flips, scrolling and rotations never allocate") {
    auto        settings = shown(portrait, 1.0f);
    const usize before   = testing::allocation_count();
    for (int i = 0; i < 60; ++i) {
        const ui::Screen& screen = i < 30 ? portrait : landscape;
        if (i % 10 == 0) {
            static_cast<void>(tap(*settings, screen, settings->layout().rows[0].center()));
        }
        input::Event wheel =
            testing::touch(screen, EventType::Scroll, settings->layout().credits.center());
        wheel.scroll = {0.0f, -2.0f};
        static_cast<void>(settings->feed(wheel));
        settings->update(GameScreen::Settings, GameScreen::Title, kFrame);
        settings->build(screen);
    }
    CHECK(testing::allocation_count() == before);
}
