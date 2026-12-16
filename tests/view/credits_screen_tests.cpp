#include <g2t/view/credits_screen.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>
#include <view/menu_screens.hpp>

#include <memory>

// The credits (C32 choice 15 b): their own screen, opened from the
// settings, scrolled like the news, « Retour » back to the settings.

using namespace g2t;
using input::EventType;
using testing::landscape;
using testing::portrait;
using view::GameScreen;

namespace {

constexpr f32 kFrame = 1.0f / 60.0f;

[[nodiscard]] std::unique_ptr<view::CreditsScreen>
shown(const ui::Screen& screen, f32 time, GameScreen on = GameScreen::Credits,
      GameScreen previous = GameScreen::Settings) {
    auto credits = std::make_unique<view::CreditsScreen>(testing::game_font().font, "0.16.0");
    credits->update(on, previous, 0.0f);
    credits->build(screen);
    credits->update(on, previous, time);
    credits->build(screen);
    return credits;
}

view::ScreenInput tap(view::CreditsScreen& credits, const ui::Screen& screen, Vec2 at) {
    static_cast<void>(credits.feed(testing::touch(screen, EventType::PointerDown, at)));
    return credits.feed(testing::touch(screen, EventType::PointerUp, at));
}

} // namespace

TEST_CASE("credits screen: the title, the list and « Retour », in the safe area") {
    for (const ui::Screen& screen : testing::screens) {
        CAPTURE(screen.size.x);
        const auto                 credits = shown(screen, 1.0f);
        const view::CreditsLayout& layout  = credits->layout();
        CHECK(testing::inside(layout.panel, screen.safe));
        CHECK(testing::inside(layout.back_touch, screen.safe));
        CHECK(layout.title.y < layout.panel.min.y);
        CHECK(testing::apart(layout.back, layout.panel));
        CHECK(layout.panel.size().y > 100.0f);
        CHECK_FALSE(credits->batch().quads().empty());
        CHECK(credits->batch().dropped() == 0);
        if (screen.size.x > screen.size.y) {
            CHECK(layout.panel.max.x <= screen.size.x * 0.6f); // the plane on the right
        }
    }
}

TEST_CASE("credits screen: « Retour » goes back; it leaves for the settings") {
    auto credits = shown(landscape, 1.0f);
    CHECK(tap(*credits, landscape, credits->layout().back.center()).intent ==
          view::FlowIntent::Back);
    const f32 leave = view::kMenuStyle.transition.leave.duration;
    CHECK_FALSE(shown(landscape, leave * 0.5f, GameScreen::Settings, GameScreen::Credits)
                    ->batch()
                    .quads()
                    .empty());
    CHECK(shown(landscape, leave, GameScreen::Settings, GameScreen::Credits)
              ->batch()
              .quads()
              .empty());
    // The settings from the title: no credits leaving.
    CHECK(
        shown(landscape, 0.05f, GameScreen::Settings, GameScreen::Title)->batch().quads().empty());
}

TEST_CASE("credits screen: the list scrolls where it does not fit, the lines in sight only") {
    auto credits = shown(testing::small_phone, 1.0f);
    CHECK(credits->range() > 0.0f);
    for (int notch = 0; notch < 200; ++notch) {
        input::Event wheel = testing::touch(testing::small_phone, EventType::Scroll,
                                            credits->layout().panel.center());
        wheel.scroll       = {0.0f, -1.0f};
        CHECK(credits->feed(wheel).claimed);
        credits->update(GameScreen::Credits, GameScreen::Settings, kFrame);
        credits->build(testing::small_phone);
        CHECK(credits->batch().dropped() == 0);
    }
    for (int frame = 0; frame < 60; ++frame) {
        credits->update(GameScreen::Credits, GameScreen::Settings, kFrame);
        credits->build(testing::small_phone);
    }
    CHECK(credits->scroll() == doctest::Approx(credits->range()));
    // Each visit starts from the top.
    credits->update(GameScreen::Settings, GameScreen::Credits, kFrame);
    credits->update(GameScreen::Credits, GameScreen::Settings, 0.0f);
    CHECK(credits->scroll() == 0.0f);
}

TEST_CASE("credits screen: frames, scrolling and rotations never allocate") {
    auto        credits = shown(portrait, 1.0f);
    const usize before  = testing::allocation_count();
    for (int i = 0; i < 60; ++i) {
        const ui::Screen& screen = i < 30 ? portrait : landscape;
        input::Event      wheel =
            testing::touch(screen, EventType::Scroll, credits->layout().panel.center());
        wheel.scroll = {0.0f, -2.0f};
        static_cast<void>(credits->feed(wheel));
        credits->update(GameScreen::Credits, GameScreen::Settings, kFrame);
        credits->build(screen);
    }
    CHECK(testing::allocation_count() == before);
}
