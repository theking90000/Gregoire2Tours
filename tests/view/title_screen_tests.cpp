#include <g2t/platform/display.hpp>
#include <g2t/view/title_screen.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/approx.hpp>
#include <support/ui_data.hpp>

#include <memory>

using namespace g2t;
using input::EventType;
using view::GameScreen;

namespace {

// A phone of `points` at three pixels a point, its safe area the margins
// in points (those G2T_SAFE_AREA simulates).
[[nodiscard]] ui::Screen phone(Vec2 points, platform::SafeArea margins) {
    constexpr f32            kPixels     = 3.0f;
    const Vec2               framebuffer = points * kPixels;
    const platform::SafeArea pixels{
        .top    = margins.top * kPixels,
        .right  = margins.right * kPixels,
        .bottom = margins.bottom * kPixels,
        .left   = margins.left * kPixels,
    };
    return ui::Screen::of(framebuffer, kPixels, platform::normalized_safe_rect(pixels, framebuffer),
                          view::kUiStyle.scale);
}

const ui::Screen portrait = phone({393.0f, 852.0f}, {.top = 59.0f, .bottom = 34.0f});
const ui::Screen landscape =
    phone({852.0f, 393.0f}, {.right = 59.0f, .bottom = 21.0f, .left = 59.0f});
const ui::Screen small_phone = phone({320.0f, 568.0f}, {.top = 20.0f});
const ui::Screen mini        = phone({280.0f, 500.0f}, {});
const ui::Screen mini_wide   = phone({500.0f, 280.0f}, {});
const ui::Screen small_wide  = phone({568.0f, 320.0f}, {.bottom = 20.0f});
const ui::Screen desktop     = phone({1280.0f, 720.0f}, {});

[[nodiscard]] bool inside(const Rect& inner, const Rect& outer) {
    return inner.min.x >= outer.min.x - 1e-3f && inner.min.y >= outer.min.y - 1e-3f &&
           inner.max.x <= outer.max.x + 1e-3f && inner.max.y <= outer.max.y + 1e-3f;
}

[[nodiscard]] bool apart(const Rect& a, const Rect& b) {
    return a.max.x <= b.min.x || b.max.x <= a.min.x || a.max.y <= b.min.y || b.max.y <= a.min.y;
}

// A record and a balance as a player has them (C14).
constexpr view::TitleFrame kPlayer{.best = 18'250, .coins = 2'350};

// The title screen on `screen`, `time` seconds into `screen_on` (after
// `previous`), its top bar showing `frame`.
[[nodiscard]] std::unique_ptr<view::TitleScreen> shown(const ui::Screen& screen, f32 time,
                                                       GameScreen on       = GameScreen::Title,
                                                       GameScreen previous = GameScreen::Title,
                                                       const view::TitleFrame& frame = kPlayer) {
    auto title = std::make_unique<view::TitleScreen>(testing::game_font().font);
    title->update(on, previous, frame, 0.0f);
    title->update(on, previous, frame, time);
    title->build(screen);
    return title;
}

[[nodiscard]] input::Event touch(const ui::Screen& screen, EventType type, Vec2 points) {
    return {
        .type     = type,
        .kind     = input::PointerKind::Touch,
        .pointer  = 1,
        .position = points * Vec2{1.0f / screen.size.x, 1.0f / screen.size.y},
        .screen   = screen.size,
    };
}

} // namespace

TEST_CASE("title screen: the four buttons share a size and fit below the logo and play prompt") {
    for (const ui::Screen& screen :
         {portrait, landscape, small_phone, small_wide, mini, mini_wide, desktop}) {
        const auto               title  = shown(screen, 2.0f);
        const view::TitleLayout& layout = title->layout();
        CHECK(inside(layout.top_bar, screen.safe));
        CHECK(inside(layout.logo, screen.safe));
        CHECK(inside(layout.ribbon, screen.safe));
        CHECK(inside(layout.tap, screen.safe));
        CHECK(inside(layout.news_touch, screen.safe));
        CHECK(inside(layout.hangar_touch, screen.safe));
        CHECK(inside(layout.missions_touch, screen.safe));
        CHECK(inside(layout.upgrades_touch, screen.safe));
        CHECK(layout.missions.max.x < layout.news.min.x);
        CHECK(layout.missions.max.y < layout.hangar.min.y);
        CHECK(layout.missions.min.x == layout.hangar.min.x);
        CHECK(layout.news.min.x == layout.upgrades.min.x);
        CHECK(layout.missions.min.y == layout.news.min.y);
        CHECK(layout.hangar.min.y == layout.upgrades.min.y);
        const auto size = layout.upgrades.size();
        CHECK(size.y >= 44.0f);
        for (const Rect cell : {layout.missions, layout.news, layout.hangar}) {
            CHECK(testing::near(cell.size(), size, 1e-3f));
        }
        const f32 room = size.x - size.y * view::kMenuStyle.button.icon.size -
                         3.0f * view::TitleTuning{}.button_padding * screen.scale;
        CHECK(layout.label_size > 0.0f);
        CHECK(ui::measure(testing::game_font().font, "Améliorations", layout.label_size) <=
              room + 1e-3f);
        CHECK(layout.logo_size > 0.0f);
        CHECK(layout.top_bar.max.y <= layout.logo.min.y);
        CHECK(layout.logo.max.y <= layout.ribbon.min.y);
        CHECK(layout.ribbon.max.y <= layout.tap.min.y);
        CHECK(layout.tap.max.y <= layout.news.min.y);
        if (screen.size.x > screen.size.y) {
            // A column on the left: the plane stands on the right.
            const f32 middle = screen.size.x * 0.55f;
            CHECK(layout.logo.max.x <= middle);
            CHECK(layout.tap.max.x <= middle);
            CHECK(layout.news.max.x <= middle);
            CHECK(layout.hangar.min.x >= screen.safe.min.x);
        }
        CHECK_FALSE(title->batch().quads().empty());
        CHECK(title->batch().dropped() == 0);
        CHECK(title->batch().quads().size() < 300); // about 190 in the mock-up
    }
}

TEST_CASE("title screen: the trophy opens the leaderboard only with online support") {
    auto       title = shown(small_phone, 2.0f);
    const auto at    = title->layout().best.center();
    CHECK_FALSE(title->feed(touch(small_phone, EventType::PointerDown, at)).claimed);
    title = shown(small_phone, 2.0f, GameScreen::Title, GameScreen::Title, {.online = true});
    CHECK(title->feed(touch(small_phone, EventType::PointerDown, at)).claimed);
    const auto intent = title->feed(touch(small_phone, EventType::PointerUp, at)).intent;
    REQUIRE(intent == view::FlowIntent::Ranking);
    view::Flow flow;
    CHECK(flow.feed(view::FlowIntent::Ranking) == view::FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Ranking);
    CHECK(flow.feed(view::FlowIntent::Back) == view::FlowOrder::None);
    CHECK(flow.screen() == GameScreen::Title);
}

TEST_CASE("title screen: « Nouveautés » pressed, a touch elsewhere left to the game") {
    auto       title  = shown(portrait, 2.0f);
    const Vec2 button = title->layout().news.center();
    CHECK(title->feed(touch(portrait, EventType::PointerDown, button)).claimed);
    const view::TitleInput released = title->feed(touch(portrait, EventType::PointerUp, button));
    CHECK(released.claimed);
    CHECK(released.intent == view::FlowIntent::News);

    const Vec2 elsewhere = portrait.safe.center();
    CHECK_FALSE(title->feed(touch(portrait, EventType::PointerDown, elsewhere)).claimed);
    const view::TitleInput tap = title->feed(touch(portrait, EventType::PointerUp, elsewhere));
    CHECK_FALSE(tap.claimed);
    CHECK_FALSE(tap.intent);
}

TEST_CASE("title screen: « Hangar » opens the shop; the title leaves as the camera glides there, "
          "and comes back as it glides back (C15)") {
    for (const ui::Screen& screen : {portrait, landscape, small_phone}) {
        auto       title  = shown(screen, 2.0f);
        const Vec2 button = title->layout().hangar.center();
        CHECK(title->feed(touch(screen, EventType::PointerDown, button)).claimed);
        const view::TitleInput released = title->feed(touch(screen, EventType::PointerUp, button));
        CHECK(released.intent == view::FlowIntent::Shop);
    }
    // It leaves as the glide starts, as for the news; then it is gone.
    const f32 leaving = view::kMenuStyle.transition.leave.duration;
    CHECK_FALSE(shown(portrait, leaving * 0.5f, GameScreen::Shop, GameScreen::Title)
                    ->batch()
                    .quads()
                    .empty());
    CHECK(shown(portrait, leaving, GameScreen::Shop, GameScreen::Title)->batch().quads().empty());
    // Back from the shop, nothing until the glide nears its end, and no
    // button to press; then it arrives as usual.
    const view::TitleTuning tuning{};
    CHECK(tuning.after_shop < static_cast<f32>(view::HangarCameraSettings{}.glide));
    auto back = shown(portrait, tuning.after_shop * 0.5f, GameScreen::Title, GameScreen::Shop);
    CHECK(back->batch().quads().empty());
    CHECK_FALSE(back->feed(touch(portrait, EventType::PointerDown, back->layout().hangar.center()))
                    .claimed);
    CHECK_FALSE(
        shown(portrait, 2.0f, GameScreen::Title, GameScreen::Shop)->batch().quads().empty());
}

TEST_CASE("title screen: « Missions » opens the missions, « ×N » on its corner (C31)") {
    for (const ui::Screen& screen : {portrait, landscape, small_phone, mini, mini_wide}) {
        auto                     title  = shown(screen, 2.0f, GameScreen::Title, GameScreen::Title,
                                                {.best = 18'250, .coins = 2'350, .multiplier = 30});
        const view::TitleLayout& layout = title->layout();
        CHECK(title->badge_text() == "×30");
        // Over the button's top right corner, sticking out of it.
        CHECK(layout.badge.min.x > layout.missions.center().x);
        CHECK(layout.badge.max.x == doctest::Approx(layout.missions.max.x));
        CHECK(apart(layout.badge, layout.tap));
        CHECK(layout.badge.min.y < layout.missions.min.y);
        CHECK(layout.badge.max.y > layout.missions.min.y);
        CHECK(inside(layout.badge, screen.safe));
        // The part above the usual touch margin also opens missions.
        const Vec2 chip{layout.badge.center().x, layout.badge.min.y + 1.0f};
        CHECK_FALSE(layout.missions_touch.contains(chip));
        CHECK(title->feed(touch(screen, EventType::PointerDown, chip)).claimed);
        CHECK(title->feed(touch(screen, EventType::PointerUp, chip)).intent ==
              view::FlowIntent::Missions);
        const Vec2 button = layout.missions.center();
        CHECK(title->feed(touch(screen, EventType::PointerDown, button)).claimed);
        const view::TitleInput released = title->feed(touch(screen, EventType::PointerUp, button));
        CHECK(released.intent == view::FlowIntent::Missions);
    }
    // The missions not read: no badge.
    const auto none = shown(portrait, 2.0f);
    CHECK(none->badge_text().empty());
    CHECK(none->layout().badge.size().x == 0.0f);
    // It leaves for the missions as for the news.
    const f32 leaving = view::kMenuStyle.transition.leave.duration;
    CHECK_FALSE(shown(portrait, leaving * 0.5f, GameScreen::Missions, GameScreen::Title)
                    ->batch()
                    .quads()
                    .empty());
    CHECK(
        shown(portrait, leaving, GameScreen::Missions, GameScreen::Title)->batch().quads().empty());
}

TEST_CASE("title screen: the round button at the top left opens the settings") {
    for (const ui::Screen& screen : {portrait, landscape}) {
        auto                    title  = shown(screen, 2.0f);
        const view::TitleLayout layout = title->layout();
        CHECK(inside(layout.settings, layout.top_bar));
        CHECK(layout.settings.max.y < layout.logo.min.y);
        const Vec2 button = layout.settings.center();
        CHECK(title->feed(touch(screen, EventType::PointerDown, button)).claimed);
        const view::TitleInput released = title->feed(touch(screen, EventType::PointerUp, button));
        CHECK(released.intent == view::FlowIntent::Settings);
    }
}

TEST_CASE("title screen: the top bar, the best score and the coins in their pills (C14)") {
    // A player's, a new player's (0 and 0), and numbers far too long that
    // shrink to fit beside the button.
    for (const view::TitleFrame& frame : {
             kPlayer,
             view::TitleFrame{},
             view::TitleFrame{
                 .best  = 987'654'321,
                 .coins = 123'456'789,
             },
         }) {
        for (const ui::Screen& screen : {portrait, landscape, small_phone, desktop}) {
            const auto title = shown(screen, 2.0f, GameScreen::Title, GameScreen::Title, frame);
            const view::TitleLayout& layout = title->layout();
            CHECK(inside(layout.best, layout.top_bar));
            CHECK(inside(layout.coins, layout.top_bar));
            CHECK(layout.best.min.x > layout.settings.max.x);
            CHECK(apart(layout.best, layout.settings_touch));
            CHECK(layout.best.max.x < layout.coins.min.x);
            CHECK(layout.number_size > 0.0f);
            CHECK(layout.number_size <= view::kMenuStyle.top_bar.size * layout.scale);
            CHECK(title->batch().dropped() == 0);
        }
    }
    // No thousands separator (choice 12); 0 before any game.
    const auto player = shown(portrait, 2.0f);
    CHECK(player->best_text() == "18250");
    CHECK(player->coins_text() == "2350");
    CHECK(player->layout().number_size == view::kMenuStyle.top_bar.size * player->layout().scale);
    const auto newcomer = shown(portrait, 2.0f, GameScreen::Title, GameScreen::Title, {});
    CHECK(newcomer->best_text() == "0");
    CHECK(newcomer->coins_text() == "0");
    // A longer number widens its pill, at the coins' cost on the left.
    CHECK(player->layout().best.size().x > newcomer->layout().best.size().x);
    CHECK(player->layout().coins.min.x < newcomer->layout().coins.min.x);
    CHECK(player->layout().coins.max.x == newcomer->layout().coins.max.x);
    const auto crowded = shown(small_phone, 2.0f, GameScreen::Title, GameScreen::Title,
                               {.best = 987'654'321'987, .coins = 123'456'789'123});
    CHECK(crowded->layout().number_size < view::kMenuStyle.top_bar.size * crowded->layout().scale);
}

TEST_CASE("title screen: thrown off the screen at the departure, then gone; nothing in flight") {
    const auto  rest    = shown(portrait, 2.0f);
    const usize quads   = rest->batch().quads().size();
    const f32   leaving = view::kMenuStyle.transition.leave.duration;
    // Half-way: whole, out of place.
    const auto going = shown(portrait, leaving * 0.5f, GameScreen::Departure, GameScreen::Title);
    CHECK(going->batch().quads().size() == quads);
    CHECK(going->batch().quads().front().rect.min.y < rest->batch().quads().front().rect.min.y);
    // Its button no longer takes touches.
    auto gone = shown(portrait, leaving, GameScreen::Departure, GameScreen::Title);
    CHECK(gone->batch().quads().empty());
    CHECK_FALSE(
        gone->feed(touch(portrait, EventType::PointerDown, rest->layout().news.center())).claimed);
    // « Rejouer » takes off without the title.
    CHECK(shown(portrait, 0.0f, GameScreen::Departure, GameScreen::Over)->batch().quads().empty());
    CHECK(
        shown(portrait, 1.0f, GameScreen::Flying, GameScreen::Departure)->batch().quads().empty());
}

TEST_CASE("title screen: a frame's update and build never allocate") {
    auto        title  = shown(landscape, 0.0f);
    const usize before = testing::allocation_count();
    for (int i = 0; i < 20; ++i) {
        title->update(i < 10 ? GameScreen::Title : GameScreen::Departure, GameScreen::Title,
                      {.best = static_cast<u64>(i) * 1'000, .coins = 2'350}, 0.03f);
        title->build(landscape);
    }
    CHECK(testing::allocation_count() == before);
}

TEST_CASE("title screen: back from a game that ended a series, « ×N » jumps to its new number "
          "with its sound, once (C37)") {
    view::TitleScreen title(testing::game_font().font);
    const auto        mission_cues = [&] {
        return std::ranges::count_if(
            title.cues(), [](const view::Cue& cue) { return cue.cheer == view::Cheer::Mission; });
    };
    constexpr f32 kStep = 1.0f / 60.0f;
    title.update(GameScreen::Title, GameScreen::Title, {.multiplier = 4}, kStep);
    // The game: the series ends as it is recorded, at the crash.
    title.update(GameScreen::Flying, GameScreen::Departure, {.multiplier = 4}, kStep);
    title.update(GameScreen::Flying, GameScreen::Departure, {.multiplier = 5}, kStep);
    title.update(GameScreen::Over, GameScreen::Flying, {.multiplier = 5}, kStep);
    CHECK_FALSE(title.badge_change());
    // « Menu »: the title, « ×4 » then « ×5 ».
    title.update(GameScreen::Title, GameScreen::Over, {.multiplier = 5}, kStep);
    CHECK(title.badge_change() == 4u);
    i64 heard = 0;
    for (int i = 0; i < 90; ++i) {
        title.update(GameScreen::Title, GameScreen::Over, {.multiplier = 5}, kStep);
        heard += mission_cues();
        title.build(portrait);
        CHECK(title.batch().dropped() == 0);
    }
    CHECK(heard == 1);
    CHECK(title.badge_text() == "×5");
    // Elsewhere and back: no change any more.
    title.update(GameScreen::Settings, GameScreen::Title, {.multiplier = 5}, kStep);
    title.update(GameScreen::Title, GameScreen::Settings, {.multiplier = 5}, kStep);
    CHECK_FALSE(title.badge_change());

    // « Rejouer » after the end: dropped, not shown at the next title.
    view::TitleScreen replayed(testing::game_font().font);
    replayed.update(GameScreen::Title, GameScreen::Title, {.multiplier = 2}, kStep);
    replayed.update(GameScreen::Over, GameScreen::Flying, {.multiplier = 3}, kStep);
    replayed.update(GameScreen::Departure, GameScreen::Over, {.multiplier = 3}, kStep);
    replayed.update(GameScreen::Flying, GameScreen::Departure, {.multiplier = 3}, kStep);
    replayed.update(GameScreen::Over, GameScreen::Flying, {.multiplier = 3}, kStep);
    replayed.update(GameScreen::Title, GameScreen::Over, {.multiplier = 3}, kStep);
    CHECK_FALSE(replayed.badge_change());
    // The book arriving (0 to N) is no series ended.
    view::TitleScreen arriving(testing::game_font().font);
    arriving.update(GameScreen::Over, GameScreen::Flying, {.multiplier = 0}, kStep);
    arriving.update(GameScreen::Over, GameScreen::Flying, {.multiplier = 1}, kStep);
    arriving.update(GameScreen::Title, GameScreen::Over, {.multiplier = 1}, kStep);
    CHECK_FALSE(arriving.badge_change());
}
