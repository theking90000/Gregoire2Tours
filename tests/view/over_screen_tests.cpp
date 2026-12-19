#include <g2t/view/over_screen.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>
#include <view/menu_screens.hpp>

#include <memory>
#include <string>
#include <vector>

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

// The record's cases (C14): beaten, kept, the very first game, a first
// game of 0 points.
constexpr view::OverFrame kBeaten{
    .score         = 48'210.0,
    .distance      = 9'000.0,
    .coins         = 127,
    .previous_best = 18'250,
    .new_best      = true,
};
constexpr view::OverFrame kKept{
    .score         = 12'480.0,
    .distance      = 3'000.0,
    .coins         = 41,
    .previous_best = 18'250,
};
constexpr view::OverFrame kFirst{
    .score      = 3'120.0,
    .distance   = 800.0,
    .coins      = 14,
    .new_best   = true,
    .first_game = true,
};
constexpr view::OverFrame kNothing{.first_game = true};

// The batch's icons of a kind.
[[nodiscard]] std::vector<ui::Quad> icons(const ui::Batch& batch, ui::Icon icon) {
    std::vector<ui::Quad> found;
    for (const ui::Quad& quad : batch.quads()) {
        if (quad.kind == static_cast<f32>(ui::QuadKind::Icon) &&
            quad.params.x == static_cast<f32>(icon)) {
            found.push_back(quad);
        }
    }
    return found;
}

// When the record's ribbon strikes, s into the screen (C37: in its turn,
// after the score has counted and the coins have left).
[[nodiscard]] f32 strikes() {
    return view::over_plan({.coins = true, .record = true}).record.value_or(0.0f);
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

TEST_CASE("end screen: what the card says of the record (C14)") {
    CHECK(view::record_note(kBeaten) == view::RecordNote::Beaten);
    CHECK(view::record_note(kKept) == view::RecordNote::Previous);
    CHECK(view::record_note(kFirst) == view::RecordNote::First);
    CHECK(view::record_note(kNothing) == view::RecordNote::None);
    CHECK(view::record_note({}) == view::RecordNote::None);
    // 0 points with a record kept: the record is recalled (the mock-up's).
    CHECK(view::record_note({.previous_best = 18'250}) == view::RecordNote::Previous);

    CHECK(shown(portrait, 3.0f, GameScreen::Over, GameScreen::Flying, kBeaten)->record_text() ==
          "Nouveau record !");
    CHECK(shown(portrait, 3.0f, GameScreen::Over, GameScreen::Flying, kFirst)->record_text() ==
          "Premier record !");
    // No thousands separator (choice 12).
    CHECK(shown(portrait, 3.0f, GameScreen::Over, GameScreen::Flying, kKept)->record_text() ==
          "Record : 18250");
    CHECK(shown(portrait, 3.0f, GameScreen::Over, GameScreen::Flying, kNothing)
              ->record_text()
              .empty());
}

TEST_CASE("end screen: the record's line under the score, the card taller, under the title") {
    for (const ui::Screen& screen : testing::screens) {
        const f32 plain = shown(screen, 3.0f, GameScreen::Over, GameScreen::Flying, kNothing)
                              ->layout()
                              .card.size()
                              .y;
        // Nothing to say: the card as before C14.
        CHECK(plain == doctest::Approx(shown(screen, 3.0f)->layout().card.size().y));
        for (const view::OverFrame& frame : {kBeaten, kKept, kFirst}) {
            const auto over = shown(screen, 3.0f, GameScreen::Over, GameScreen::Flying, frame);
            const view::OverLayout& layout = over->layout();
            const f32               slot   = view::kMenuStyle.over.record.slot * layout.scale;
            CHECK(layout.card.size().y == doctest::Approx(plain + slot));
            CHECK(testing::inside(layout.card, screen.safe));
            CHECK(testing::inside(layout.record, layout.card));
            CHECK(layout.record.max.y <= layout.distance.min.y);
            CHECK(testing::inside(layout.distance, layout.card));
            CHECK(testing::inside(layout.coins, layout.card));
            // Never under the title (choice 15).
            CHECK(layout.card.min.y >= layout.title.y + (layout.title_size * 0.5f));
            for (const Rect& button : layout.buttons) {
                CHECK(testing::apart(button, layout.card));
            }
            for (const Rect& touch : layout.touches) {
                CHECK(testing::inside(touch, screen.safe));
            }
            CHECK(over->batch().dropped() == 0);
        }
        CHECK(shown(screen, 3.0f, GameScreen::Over, GameScreen::Flying, kNothing)
                  ->layout()
                  .record.size()
                  .y == 0.0f);
    }
}

TEST_CASE("end screen: a record far too long shrinks to stay on its line (C14)") {
    // The largest record the profile keeps (progress::record: an i64).
    const view::OverFrame huge{.score = 120.0, .previous_best = 9'223'372'036'854'775'807};
    for (const ui::Screen& screen : testing::screens) {
        const auto over = shown(screen, 3.0f, GameScreen::Over, GameScreen::Flying, huge);
        CHECK(over->record_text() == "Record : 9223372036854775807");
        const view::OverLayout& layout = over->layout();
        // The record's text and trophy stay on its line (the glyphs' quads
        // hold their outline and the font's spread: a few points' slack).
        const f32 slack = 6.0f * layout.scale;
        usize     drawn = 0;
        for (const ui::Quad& quad : over->batch().quads()) {
            const f32  y            = quad.rect.center().y;
            const f32  x            = quad.rect.center().x;
            const bool text_or_icon = quad.kind == static_cast<f32>(ui::QuadKind::Glyph) ||
                                      quad.kind == static_cast<f32>(ui::QuadKind::Icon);
            if (text_or_icon && y > layout.record.min.y && y < layout.record.max.y &&
                x > layout.card.min.x && x < layout.card.max.x) {
                CHECK(quad.rect.min.x >= layout.record.min.x - slack);
                CHECK(quad.rect.max.x <= layout.record.max.x + slack);
                ++drawn;
            }
        }
        CHECK(drawn > 20);
    }
}

TEST_CASE("end screen: the ribbon strikes in its turn; the previous record is there at once") {
    const f32 pop = view::kMenuStyle.over.record.badge.pop.duration;
    // Before the score lands: no ribbon.
    CHECK(icons(shown(portrait, strikes() - 0.05f, GameScreen::Over, GameScreen::Flying, kBeaten)
                    ->batch(),
                ui::Icon::Ribbon)
              .empty());
    // Striking: twice its size at first, then landing at its own.
    const auto striking =
        shown(portrait, strikes() + 0.01f, GameScreen::Over, GameScreen::Flying, kBeaten);
    const auto landed =
        shown(portrait, strikes() + (pop * 2.0f), GameScreen::Over, GameScreen::Flying, kBeaten);
    const std::vector<ui::Quad> big  = icons(striking->batch(), ui::Icon::Ribbon);
    const std::vector<ui::Quad> rest = icons(landed->batch(), ui::Icon::Ribbon);
    REQUIRE(big.size() == 1);
    REQUIRE(rest.size() == 1);
    CHECK(big.front().rect.size().y > rest.front().rect.size().y * 1.5f);
    // At rest, its own height (the quad holds its outline too).
    const f32 height = view::kMenuStyle.over.record.badge.height * landed->layout().scale;
    CHECK(rest.front().rect.size().y >= height);
    CHECK(rest.front().rect.size().y < height * 1.3f);
    CHECK(rest.front().angle != 0.0f); // tilted as the titles
    CHECK(rest.front().rect.center().y == doctest::Approx(landed->layout().record.center().y));
    // The first game's, on the same ribbon.
    CHECK(icons(shown(portrait, 3.0f, GameScreen::Over, GameScreen::Flying, kFirst)->batch(),
                ui::Icon::Ribbon)
              .size() == 1);

    // Kept: a trophy and the record, from the card's arrival; no ribbon.
    const auto kept = shown(portrait, 0.1f, GameScreen::Over, GameScreen::Flying, kKept);
    CHECK(icons(kept->batch(), ui::Icon::Trophy).size() == 1);
    CHECK(icons(kept->batch(), ui::Icon::Ribbon).empty());
    // Nothing to say: neither.
    const auto nothing = shown(portrait, 3.0f, GameScreen::Over, GameScreen::Flying, kNothing);
    CHECK(icons(nothing->batch(), ui::Icon::Trophy).empty());
    CHECK(icons(nothing->batch(), ui::Icon::Ribbon).empty());

    // Leaving, the ribbon has landed.
    view::OverScreen over(testing::game_font().font);
    over.update(GameScreen::Over, GameScreen::Flying, kBeaten, 3.0f);
    over.update(GameScreen::Title, GameScreen::Over, {}, 0.05f);
    over.build(portrait);
    const std::vector<ui::Quad> leaving = icons(over.batch(), ui::Icon::Ribbon);
    REQUIRE(leaving.size() == 1);
    CHECK(leaving.front().rect.size().y == doctest::Approx(rest.front().rect.size().y));
}

TEST_CASE("end screen: a frame's update and build never allocate") {
    auto        over   = shown(portrait, 0.0f);
    const usize before = testing::allocation_count();
    for (int i = 0; i < 40; ++i) {
        over->update(GameScreen::Over, GameScreen::Flying, kGame, 0.05f);
        over->build(i % 2 == 0 ? portrait : landscape);
    }
    CHECK(testing::allocation_count() == before);
    // With the record's line too (C14), each case.
    for (const view::OverFrame& frame : {kBeaten, kKept, kFirst, kNothing}) {
        auto        record = shown(portrait, 0.0f, GameScreen::Over, GameScreen::Flying, frame);
        const usize start  = testing::allocation_count();
        for (int i = 0; i < 40; ++i) {
            record->update(GameScreen::Over, GameScreen::Flying, frame, 0.05f);
            record->build(i % 2 == 0 ? portrait : landscape);
        }
        CHECK(testing::allocation_count() == start);
    }
}

namespace {

// Everything at once (C37's worst case): a record, three missions, the
// challenge, the series ended.
const view::OverFrame everything{
    .score         = 48'210.0,
    .distance      = 9'000.0,
    .coins         = 120,
    .previous_best = 18'250,
    .new_best      = true,
    .missions =
        {
            .done =
                {
                    "Volez 1,5 km en une partie",
                    "Prenez un aimant",
                    "Ramassez 70 pièces en une partie",
                },
            .done_count = 3,
            .challenge  = 250,
            .series     = 5,
        },
    .balance = 1'000,
};

} // namespace

TEST_CASE("end of the game: the celebrations one after the other within 3 s, their sounds once "
          "each, the coins joining the balance (C37)") {
    view::OverScreen over(testing::game_font().font);
    const auto       frame = [&](f32 dt) {
        over.update(GameScreen::Over, GameScreen::Flying, everything, dt);
    };
    frame(0.0f);
    const view::OverPlan& plan = over.plan();
    CHECK(plan.end == doctest::Approx(view::kMenuStyle.celebration.over.tally.delay +
                                      view::kMenuStyle.celebration.over.budget));
    CHECK(over.balance_text() == "1000");
    CHECK(over.score_text() == "0");
    std::array<usize, 6> heard{};
    for (int i = 0; i < 4 * 60; ++i) {
        frame(1.0f / 60.0f);
        for (const view::Cue& cue : over.cues()) {
            ++heard.at(static_cast<usize>(cue.cheer));
        }
        over.build(testing::portrait);
        CHECK(over.batch().dropped() == 0);
        CHECK(over.sparks() <= view::kMenuStyle.celebration.sparks.most);
        if (i == 60) {
            // Counting: under way, the chip still at the old number.
            CHECK(over.score_text() != "0");
            CHECK(over.score_text() != "48210");
            CHECK(over.balance_text() == "1000");
        }
    }
    CHECK(heard.at(static_cast<usize>(view::Cheer::Tally)) ==
          view::kMenuStyle.celebration.over.tally.ticks);
    CHECK(heard.at(static_cast<usize>(view::Cheer::Coin)) ==
          view::kMenuStyle.celebration.over.coins.flying);
    CHECK(heard.at(static_cast<usize>(view::Cheer::Record)) == 1);
    CHECK(heard.at(static_cast<usize>(view::Cheer::Mission)) == 3);
    CHECK(heard.at(static_cast<usize>(view::Cheer::Reward)) == 1);
    CHECK(heard.at(static_cast<usize>(view::Cheer::Series)) == 1);
    // All landed: the score, the balance with the game's coins and the
    // challenge's, the chip at ×5.
    CHECK(over.score_text() == "48210");
    CHECK(over.balance_text() == "1370");
}

TEST_CASE("end of the game: a touch off the buttons lands everything at once, silently; the "
          "buttons still work (C37)") {
    view::OverScreen over(testing::game_font().font);
    over.update(GameScreen::Over, GameScreen::Flying, everything, 0.0f);
    over.update(GameScreen::Over, GameScreen::Flying, everything, 0.5f);
    over.build(testing::portrait);
    CHECK(over.score_text() != "48210");
    // Off the buttons: taken, nothing asked of the screens.
    const view::ScreenInput skip =
        over.feed(testing::touch(testing::portrait, EventType::PointerDown, {20.0f, 420.0f}));
    CHECK(skip.claimed);
    CHECK_FALSE(skip.intent);
    over.update(GameScreen::Over, GameScreen::Flying, everything, 1.0f / 60.0f);
    CHECK(over.celebration_time() >= over.plan().end);
    CHECK(over.cues().empty());
    CHECK(over.score_text() == "48210");
    CHECK(over.balance_text() == "1370");
    over.update(GameScreen::Over, GameScreen::Flying, everything, 1.0f / 60.0f);
    CHECK(over.cues().empty());
    // « Rejouer » at once.
    over.build(testing::portrait);
    const Vec2 replay = over.layout().buttons.at(0).center();
    static_cast<void>(over.feed(testing::touch(testing::portrait, EventType::PointerDown, replay)));
    const view::ScreenInput press =
        over.feed(testing::touch(testing::portrait, EventType::PointerUp, replay));
    CHECK(press.intent == FlowIntent::Replay);
    // Back the next time: from the start again.
    over.update(GameScreen::Departure, GameScreen::Over, everything, 1.0f / 60.0f);
    over.update(GameScreen::Over, GameScreen::Flying, everything, 0.1f);
    CHECK(over.celebration_time() == doctest::Approx(0.0f));
}

TEST_CASE("end of the game: the balance at the top right, clear of the card, the panel and the "
          "buttons, in portrait and landscape; never allocating (C37)") {
    for (const ui::Screen& screen : testing::screens) {
        CAPTURE(screen.size.x);
        view::OverScreen over(testing::game_font().font);
        over.update(GameScreen::Over, GameScreen::Flying, everything, 0.0f);
        over.update(GameScreen::Over, GameScreen::Flying, everything, 2.0f);
        over.build(screen);
        const view::OverLayout& layout = over.layout();
        CHECK(testing::inside(layout.balance, screen.safe));
        CHECK(testing::apart(layout.balance, layout.card));
        CHECK(testing::apart(layout.balance, layout.missions));
        for (const Rect& touch : layout.touches) {
            CHECK(testing::apart(layout.balance, touch));
        }
        if (screen.size.x > screen.size.y) {
            // The title keeps clear of it.
            const f32 width =
                ui::measure(testing::game_font().font, "Partie terminée", layout.title_size);
            CHECK(layout.title.x + (width * 0.5f) < layout.balance.min.x);
        }
        CHECK(over.batch().dropped() == 0);
    }
    view::OverScreen over(testing::game_font().font);
    over.update(GameScreen::Over, GameScreen::Flying, everything, 0.0f);
    over.build(testing::portrait);
    const usize before = testing::allocation_count();
    for (int i = 0; i < 4 * 60; ++i) {
        over.update(GameScreen::Over, GameScreen::Flying, everything, 1.0f / 60.0f);
        over.build(testing::portrait);
    }
    CHECK(testing::allocation_count() == before);
}
