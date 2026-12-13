#include <g2t/view/over_screen.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>
#include <view/menu_screens.hpp>

#include <memory>
#include <string>

using namespace g2t;
using input::EventType;
using testing::landscape;
using testing::portrait;
using view::FlowIntent;
using view::GameScreen;

namespace {

constexpr view::OverFrame kGame{.score = 4821.6, .distance = 31'540.0, .coins = 37};

[[nodiscard]] std::unique_ptr<view::OverScreen> shown(const ui::Screen& screen, f32 time,
                                                      GameScreen on       = GameScreen::Over,
                                                      GameScreen previous = GameScreen::Flying,
                                                      const view::OverFrame& frame = kGame) {
    auto over = std::make_unique<view::OverScreen>(testing::game_font().font);
    over->update(on, previous, frame, 0.0f);
    over->update(on, previous, frame, time);
    over->build(screen);
    return over;
}

[[nodiscard]] std::string distance(f64 metres) {
    std::array<char, 24> chars{};
    return {chars.data(), view::format_distance(metres, 10'000.0, chars)};
}

} // namespace

TEST_CASE("end screen: the title, the card, the row, in the safe area") {
    for (const ui::Screen& screen : testing::screens) {
        const auto              over   = shown(screen, 3.0f);
        const view::OverLayout& layout = over->layout();
        CHECK(testing::inside(layout.card, screen.safe));
        CHECK(testing::inside(layout.distance, layout.card));
        CHECK(testing::inside(layout.coins, layout.card));
        CHECK(testing::apart(layout.distance, layout.coins));
        for (const Rect& touch : layout.touches) {
            CHECK(testing::inside(touch, screen.safe));
        }
        for (const Rect& button : layout.buttons) {
            CHECK(testing::apart(button, layout.card));
            CHECK(button.size().x >= 44.0f);
        }
        CHECK(layout.buttons[0].size().x > layout.buttons[1].size().x); // « Rejouer » big
        CHECK(layout.title.y < layout.card.min.y);
        if (screen.size.x > screen.size.y) {
            // Side by side: the row right of the card.
            CHECK(layout.buttons[0].min.x > layout.card.max.x);
        } else {
            CHECK(layout.buttons[0].min.y > layout.card.max.y);
        }
        CHECK(testing::veiled(over->batch(), screen));
        CHECK(over->batch().dropped() == 0);
    }
}

TEST_CASE("end screen: the score, the distance and the coins roll up to their values") {
    const auto start = shown(portrait, 0.0f);
    CHECK(start->score_text() == "0");
    CHECK(start->distance_text() == "0 m");
    CHECK(start->coins_text() == "+0");
    const auto rolling = shown(portrait, 0.8f);
    CHECK(std::stoi(std::string(rolling->score_text())) > 0);
    CHECK(std::stoi(std::string(rolling->score_text())) < 4822);
    const auto done = shown(portrait, 3.0f);
    CHECK(done->score_text() == "4822");
    CHECK(done->distance_text() == "31,5 km");
    CHECK(done->coins_text() == "+37");

    // Leaving for a new game, it keeps the ended game's numbers.
    view::OverScreen over(testing::game_font().font);
    over.update(GameScreen::Over, GameScreen::Flying, kGame, 3.0f);
    over.update(GameScreen::Departure, GameScreen::Over, {}, 0.05f);
    over.build(portrait);
    CHECK(over.score_text() == "4822");
    CHECK_FALSE(over.batch().quads().empty());
}

TEST_CASE("end screen: a distance in metres, then in kilometres with a comma") {
    CHECK(distance(0.0) == "0 m");
    CHECK(distance(812.4) == "812 m");
    CHECK(distance(9'999.4) == "9999 m");
    CHECK(distance(10'000.0) == "10,0 km");
    CHECK(distance(123'456.0) == "123,5 km");
}

TEST_CASE("end screen: « Rejouer » and « Menu »; then it leaves") {
    auto over = shown(landscape, 3.0f);
    for (const auto& [i, intent] : {std::pair{0, FlowIntent::Replay}, {1, FlowIntent::Menu}}) {
        const Vec2 at = over->layout().buttons.at(static_cast<usize>(i)).center();
        CHECK(over->feed(testing::touch(landscape, EventType::PointerDown, at)).claimed);
        CHECK(over->feed(testing::touch(landscape, EventType::PointerUp, at)).intent == intent);
    }
    const f32 leave = view::kMenuStyle.transition.leave.duration;
    for (const GameScreen to : {GameScreen::Departure, GameScreen::Title}) {
        CHECK_FALSE(shown(landscape, leave * 0.5f, to, GameScreen::Over)->batch().quads().empty());
        CHECK(shown(landscape, leave, to, GameScreen::Over)->batch().quads().empty());
    }
    CHECK(
        shown(portrait, 1.0f, GameScreen::Flying, GameScreen::Departure)->batch().quads().empty());
}

TEST_CASE("end screen: a frame's update and build never allocate") {
    auto        over   = shown(portrait, 0.0f);
    const usize before = testing::allocation_count();
    for (int i = 0; i < 40; ++i) {
        over->update(GameScreen::Over, GameScreen::Flying, kGame, 0.05f);
        over->build(i % 2 == 0 ? portrait : landscape);
    }
    CHECK(testing::allocation_count() == before);
}
