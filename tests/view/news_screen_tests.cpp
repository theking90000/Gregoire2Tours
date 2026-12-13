#include <g2t/view/news_screen.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>
#include <view/menu_screens.hpp>

#include <algorithm>
#include <memory>

using namespace g2t;
using input::EventType;
using testing::landscape;
using testing::portrait;
using view::GameScreen;

namespace {

constexpr f32 kFrame = 1.0f / 60.0f;

// The news screen with the real changelog, `time` seconds into `on`.
[[nodiscard]] std::unique_ptr<view::NewsScreen> shown(const ui::Screen& screen, f32 time,
                                                      GameScreen on       = GameScreen::News,
                                                      GameScreen previous = GameScreen::Title) {
    auto news = std::make_unique<view::NewsScreen>(testing::game_font().font, "0.16.0");
    news->set_changelog(view::Changelog::parse(testing::changelog_text()));
    news->update(on, previous, 0.0f);
    news->build(screen);
    news->update(on, previous, time);
    news->build(screen);
    return news;
}

// `seconds` of frames on the news screen.
void wait(view::NewsScreen& news, const ui::Screen& screen, f32 seconds) {
    const auto frames = static_cast<int>(seconds / kFrame);
    for (int frame = 0; frame < frames; ++frame) {
        news.update(GameScreen::News, GameScreen::Title, kFrame);
        news.build(screen);
    }
}

} // namespace

TEST_CASE("news screen: the title, the version, the panel and « Retour », in the safe area") {
    for (const ui::Screen& screen : testing::screens) {
        const auto              news   = shown(screen, 1.0f);
        const view::NewsLayout& layout = news->layout();
        CHECK(testing::inside(layout.panel, screen.safe));
        CHECK(testing::inside(layout.back_touch, screen.safe));
        CHECK(testing::apart(layout.back, layout.panel));
        CHECK(layout.title.y < layout.version.y);
        CHECK(layout.version.y < layout.panel.min.y);
        CHECK(news->rows() > 40);    // the whole changelog, wrapped
        CHECK(news->range() > 0.0f); // longer than the panel: it scrolls
        CHECK_FALSE(news->batch().quads().empty());
        CHECK(news->batch().dropped() == 0);
        if (screen.size.x > screen.size.y) {
            // A column on the left: the plane on the right.
            CHECK(layout.panel.max.x <= screen.size.x * 0.6f);
        }
    }
}

TEST_CASE("news screen: only the lines in sight are drawn, wherever it is scrolled") {
    const ui::Screen tablet = testing::phone({1024.0f, 1366.0f}, {.top = 24.0f, .bottom = 20.0f});
    // The biggest scale (1.6), portrait and landscape.
    const ui::Screen big           = testing::phone({1400.0f, 2400.0f}, {});
    const ui::Screen big_landscape = testing::phone({2400.0f, 1400.0f}, {});
    for (const ui::Screen& screen : {
             testing::portrait,
             testing::landscape,
             testing::small_phone,
             testing::desktop,
             tablet,
             big,
             big_landscape,
         }) {
        auto  news = shown(screen, 1.0f);
        usize most = 0;
        // To the end with the wheel, a notch at a time.
        for (int notch = 0; notch < 400; ++notch) {
            input::Event wheel = testing::touch(screen, EventType::Scroll, screen.safe.center());
            wheel.scroll       = {0.0f, -1.0f};
            CHECK(news->feed(wheel).claimed);
            news->update(GameScreen::News, GameScreen::Title, kFrame);
            news->build(screen);
            CHECK(news->batch().dropped() == 0);
            most = std::max(most, news->batch().quads().size());
        }
        // Room left in the frame's batch for the title leaving (≈ 125): at
        // most ≈ 490 quads, on a tall screen at scale 1.6 (the list's cap).
        CHECK(most < 560);
        wait(*news, screen, 1.0f);
        CHECK(news->scroll() == doctest::Approx(news->range()));
        CHECK(news->batch().dropped() == 0);
    }
}

TEST_CASE("news screen: a finger drags the list, and flings it") {
    auto       news  = shown(portrait, 1.0f);
    const Rect panel = news->layout().panel;
    const Vec2 from{panel.center().x, panel.max.y - 30.0f};
    CHECK(news->feed(testing::touch(portrait, EventType::PointerDown, from, 0.0)).claimed);
    for (int i = 1; i <= 10; ++i) {
        const Vec2 at = from - Vec2{0.0f, 10.0f * static_cast<f32>(i)};
        CHECK(news->feed(testing::touch(portrait, EventType::PointerMove, at, 0.016 * i)).claimed);
    }
    news->update(GameScreen::News, GameScreen::Title, kFrame);
    CHECK(news->scroll() == doctest::Approx(100.0f)); // held: the list follows the finger
    CHECK(
        news->feed(testing::touch(portrait, EventType::PointerUp, from - Vec2{0.0f, 100.0f}, 0.17))
            .claimed);
    wait(*news, portrait, 1.0f);
    CHECK(news->scroll() > 150.0f); // flung on
    // It never goes past its ends.
    CHECK(news->feed(testing::touch(portrait, EventType::PointerDown, from, 2.0)).claimed);
    CHECK(
        news->feed(testing::touch(portrait, EventType::PointerMove, from + Vec2{0.0f, 600.0f}, 2.1))
            .claimed);
    news->update(GameScreen::News, GameScreen::Title, kFrame);
    CHECK(news->scroll() == 0.0f);
}

TEST_CASE("news screen: « Retour » goes back; it leaves for the title") {
    auto       news = shown(landscape, 1.0f);
    const Vec2 back = news->layout().back.center();
    CHECK(news->feed(testing::touch(landscape, EventType::PointerDown, back)).claimed);
    const view::ScreenInput up = news->feed(testing::touch(landscape, EventType::PointerUp, back));
    CHECK(up.intent == view::FlowIntent::Back);
    // A touch out of the panel is not the screen's.
    CHECK_FALSE(news->feed(testing::touch(landscape, EventType::PointerDown,
                                          {landscape.size.x - 80.0f, 80.0f}))
                    .claimed);
    const f32 leave = view::kMenuStyle.transition.leave.duration;
    CHECK_FALSE(shown(landscape, leave * 0.5f, GameScreen::Title, GameScreen::News)
                    ->batch()
                    .quads()
                    .empty());
    CHECK(shown(landscape, leave, GameScreen::Title, GameScreen::News)->batch().quads().empty());
    CHECK(shown(landscape, 1.0f, GameScreen::Title, GameScreen::Title)->batch().quads().empty());
}

TEST_CASE("news screen: no version, no line for it; no changelog, an empty panel") {
    view::NewsScreen news(testing::game_font().font, "");
    news.update(GameScreen::News, GameScreen::Title, 0.0f);
    news.update(GameScreen::News, GameScreen::Title, 1.0f);
    news.build(portrait);
    CHECK(news.rows() == 0);
    CHECK(news.range() == 0.0f);
    CHECK_FALSE(news.batch().quads().empty());
}

TEST_CASE("news screen: frames, scrolling and rotations never allocate") {
    auto        news   = shown(portrait, 1.0f);
    const usize before = testing::allocation_count();
    for (int i = 0; i < 60; ++i) {
        input::Event wheel = testing::touch(portrait, EventType::Scroll, portrait.safe.center());
        wheel.scroll       = {0.0f, -3.0f};
        static_cast<void>(news->feed(wheel));
        news->update(GameScreen::News, GameScreen::Title, kFrame);
        news->build(i < 30 ? portrait : landscape); // a rotation wraps the lines again
    }
    CHECK(testing::allocation_count() == before);
}
