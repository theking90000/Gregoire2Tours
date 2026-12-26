#include <g2t/platform/display.hpp>
#include <g2t/view/hud.hpp>
#include <g2t/view/menu_style.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <string_view>

using namespace g2t;
using input::EventType;
using sim::Command;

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

[[nodiscard]] view::Hud built(const ui::Screen& screen, const view::HudFrame& frame) {
    view::Hud hud(testing::game_font().font);
    hud.update(frame, 0.0f);
    hud.build(screen);
    return hud;
}

[[nodiscard]] bool inside(const Rect& inner, const Rect& outer) {
    return inner.min.x >= outer.min.x - 1e-3f && inner.min.y >= outer.min.y - 1e-3f &&
           inner.max.x <= outer.max.x + 1e-3f && inner.max.y <= outer.max.y + 1e-3f;
}

[[nodiscard]] bool apart(const Rect& a, const Rect& b) {
    return a.max.x <= b.min.x || b.max.x <= a.min.x || a.max.y <= b.min.y || b.max.y <= a.min.y;
}

// A touch at `points` on `screen`, as the platform gives it (normalized).
[[nodiscard]] input::Event touch(const ui::Screen& screen, EventType type, Vec2 points) {
    return {
        .type     = type,
        .kind     = input::PointerKind::Touch,
        .pointer  = 1,
        .position = points * Vec2{1.0f / screen.size.x, 1.0f / screen.size.y},
        .screen   = screen.size,
    };
}

// The largest coin icon of the batch, as a diameter.
[[nodiscard]] f32 coin_size(const view::Hud& hud) {
    f32 size = 0.0f;
    for (const ui::Quad& quad : hud.batch().quads()) {
        if (quad.kind == static_cast<f32>(ui::QuadKind::Coin)) {
            size = std::max(size, quad.half.x * 2.0f);
        }
    }
    return size;
}

// The tallest glyph of one side of the score's pill (the multiplier's
// « ×N » on the left, the score on the right), and where its glyphs span.
struct PillGlyphs {
    f32 height = 0.0f;
    f32 left   = 1e9f;
    f32 right  = 0.0f;

    [[nodiscard]] f32 centre() const { return (left + right) * 0.5f; }
};
[[nodiscard]] PillGlyphs pill_glyphs(const view::Hud& hud, bool right_side) {
    const Rect& pill = hud.layout().score;
    PillGlyphs  glyphs;
    for (const ui::Quad& quad : hud.batch().quads()) {
        const Vec2 at = quad.rect.center();
        if (quad.kind == static_cast<f32>(ui::QuadKind::Glyph) &&
            (at.x > pill.center().x) == right_side && at.y > pill.min.y && at.y < pill.max.y) {
            glyphs.height = std::max(glyphs.height, quad.rect.size().y);
            glyphs.left   = std::min(glyphs.left, quad.rect.min.x);
            glyphs.right  = std::max(glyphs.right, quad.rect.max.x);
        }
    }
    return glyphs;
}

void check_hint(std::span<const ui::Quad> quads, const ui::Screen& screen, bool touch,
                std::string_view expected) {
    constexpr auto kLook  = view::kUiStyle.tutorial;
    bool           action = false;
    usize          at     = 0;
    for (const auto& quad : quads) {
        CHECK(inside(quad.rect, screen.safe));
        if (quad.kind == static_cast<f32>(ui::QuadKind::Box)) {
            CHECK(touch);
            CHECK(quad.half.x < kLook.finger * screen.scale);
        } else if (quad.kind == static_cast<f32>(ui::QuadKind::Glyph)) {
            action |= quad.colors.front() == ui::rgba(kLook.ivory);
            if (quad.colors.front() == ui::rgba(kLook.sun)) {
                // Inspect the actual glyphs drawn for the control line.
                while (at < expected.size() && expected[at] == ' ') {
                    ++at;
                }
                REQUIRE(at < expected.size());
                const auto  code  = ui::decode_utf8(expected, at);
                const auto& glyph = testing::game_font().font.glyph(code);
                CHECK(glyph.code == code);
                CHECK(quad.local == glyph.uv);
            }
        }
    }
    CHECK(action);
    CHECK(at == expected.size());
}

} // namespace

TEST_CASE("hud: in portrait, the score top right, the coins under it, the pause top left") {
    const view::Hud        hud    = built(portrait, {.score = 48210.0, .coins = 37});
    const view::HudLayout& layout = hud.layout();
    const f32              margin = view::kUiStyle.margin * portrait.scale;

    CHECK(layout.scale == doctest::Approx(393.0f / 390.0f));
    CHECK(layout.score.max.x == doctest::Approx(portrait.safe.max.x - margin));
    CHECK(layout.score.min.y == doctest::Approx(59.0f + margin)); // under the notch
    CHECK(layout.coins.max.x == doctest::Approx(layout.score.max.x));
    CHECK(layout.coins.min.y == doctest::Approx(layout.score.max.y + (8.0f * portrait.scale)));
    CHECK(layout.pause.min.x == doctest::Approx(margin));
    CHECK(layout.pause.min.y == doctest::Approx(59.0f + margin));
    CHECK(layout.score.size().y == doctest::Approx(52.0f * portrait.scale));
    CHECK(layout.score.size().x > 156.0f * portrait.scale); // grown past its least width
    for (const Rect& element : {layout.score, layout.coins, layout.pause}) {
        CHECK(inside(element, portrait.safe));
    }
    CHECK(apart(layout.pause, layout.score));
    // A short score keeps the pill at its least width.
    CHECK(built(portrait, {}).layout().score.size().x == doctest::Approx(156.0f * portrait.scale));
}

TEST_CASE("hud: the power-ups' place, a column under the pause button, kept free") {
    const view::Hud        hud    = built(portrait, {});
    const view::HudLayout& layout = hud.layout();
    f32                    top    = layout.pause.max.y;
    for (const Rect& slot : layout.power_ups) {
        CHECK(slot.center().x == doctest::Approx(layout.pause.center().x));
        CHECK(slot.min.y > top);
        CHECK(slot.size().x == doctest::Approx(44.0f * portrait.scale));
        CHECK(apart(slot, layout.coins));
        top = slot.max.y;
    }
    // Not drawn: only the two pills, the star, the coin, the button and its bars are shapes.
    usize shapes = 0;
    for (const ui::Quad& quad : hud.batch().quads()) {
        shapes += quad.kind != static_cast<f32>(ui::QuadKind::Glyph) ? 1 : 0;
    }
    CHECK(shapes == 7);
}

TEST_CASE("hud: in landscape, clear of the notch on either side") {
    const view::HudLayout layout = built(landscape, {.score = 1234.0}).layout();
    const f32             margin = view::kUiStyle.margin * landscape.scale;
    CHECK(layout.pause.min.x == doctest::Approx(59.0f + margin));
    CHECK(layout.score.max.x == doctest::Approx(852.0f - 59.0f - margin));
    CHECK(layout.scale == doctest::Approx(portrait.scale)); // the short side, the same
    for (const Rect& element : {layout.score, layout.coins, layout.pause}) {
        CHECK(inside(element, landscape.safe));
    }
}

TEST_CASE("hud: on a small phone, a long score still leaves the pause button free") {
    const view::HudLayout layout = built(small_phone, {.score = 9876543.0, .coins = 1234}).layout();
    CHECK(layout.scale == doctest::Approx(0.85f));
    CHECK(layout.score.size().x > 156.0f * 0.85f); // grown to fit the digits
    CHECK(apart(layout.pause_touch, layout.score));
    CHECK(inside(layout.score, small_phone.safe));
}

TEST_CASE("hud: the pause button pauses; under the pause menu it is not touchable") {
    view::Hud hud = built(portrait, {});

    const Vec2 button = hud.layout().pause.center();
    CHECK(hud.feed(touch(portrait, EventType::PointerDown, button)).claimed);
    const view::HudInput released = hud.feed(touch(portrait, EventType::PointerUp, button));
    CHECK(released.claimed);
    CHECK(released.command == Command::Pause);

    // Paused (the pause menu, C13 T5): the same place is not the HUD's.
    hud.update({.paused = true}, 0.0f);
    hud.build(portrait);
    CHECK_FALSE(hud.feed(touch(portrait, EventType::PointerDown, button)).claimed);
    CHECK_FALSE(hud.feed(touch(portrait, EventType::PointerUp, button)).claimed);
}

TEST_CASE("hud: a slip of the thumb just off the button still presses it") {
    view::Hud   hud    = built(portrait, {});
    const Rect& button = hud.layout().pause;
    const Vec2  near_it{button.max.x + 3.0f, button.center().y};
    CHECK(hud.feed(touch(portrait, EventType::PointerDown, near_it)).claimed);
    CHECK(hud.feed(touch(portrait, EventType::PointerUp, near_it)).command == Command::Pause);
    // Well off it, a touch is the game's.
    const Vec2 off{button.max.x + 30.0f, button.center().y};
    CHECK_FALSE(hud.feed(touch(portrait, EventType::PointerDown, off)).claimed);
}

TEST_CASE("hud: paused, it stays as it is, under the pause menu's veil") {
    const view::Hud playing = built(portrait, {.score = 120.0});
    const view::Hud paused  = built(portrait, {.score = 120.0, .paused = true});
    // C12's simple pause drew a veil and « Touchez pour reprendre »: the
    // pause menu (view::PauseScreen) does now.
    CHECK(paused.batch().quads().size() == playing.batch().quads().size());
}

TEST_CASE("hud: the score rolls up, and drops at once for a new game") {
    view::Hud hud(testing::game_font().font);
    hud.update({.score = 0.0}, 0.0f);
    hud.update({.score = 1000.0}, 1.0f / 60.0f);
    const u64 rolled = std::stoull(std::string(hud.score_text()));
    CHECK(rolled > 0);
    CHECK(rolled < 1000);
    for (int i = 0; i < 120; ++i) {
        hud.update({.score = 1000.0}, 1.0f / 60.0f);
    }
    CHECK(hud.score_text() == "1000");
    hud.update({.score = 3.0}, 1.0f / 60.0f);
    CHECK(hud.score_text() == "3");
}

TEST_CASE("hud: a coin taken makes the counter jump, then settle") {
    view::Hud hud  = built(portrait, {.coins = 4});
    const f32 rest = coin_size(hud);
    CHECK(rest == doctest::Approx(30.0f * portrait.scale));

    hud.update({.coins = 5}, 0.0f);
    hud.update({.coins = 5}, view::kUiStyle.coins.bump.duration * 0.5f); // its height
    hud.build(portrait);
    CHECK(coin_size(hud) == doctest::Approx(rest * (1.0f + view::kUiStyle.coins.bump.amount)));

    hud.update({.coins = 5}, view::kUiStyle.coins.bump.duration);
    hud.build(portrait);
    CHECK(coin_size(hud) == doctest::Approx(rest));
    // A new game's count going down does not jump.
    hud.update({.coins = 0}, 0.01f);
    hud.build(portrait);
    CHECK(coin_size(hud) == doctest::Approx(rest));
}

TEST_CASE("hud: the multiplier shows as « ×N »") {
    const view::Hud hud    = built(portrait, {.multiplier = 2.0f});
    usize           glyphs = 0;
    for (const ui::Quad& quad : hud.batch().quads()) {
        glyphs += quad.kind == static_cast<f32>(ui::QuadKind::Glyph) ? 1 : 0;
    }
    // « ×2 » and « 0 » and « 0 » (coins): four glyphs, each drawn twice (C12, decision 15).
    CHECK(glyphs == 8);
}

TEST_CASE("hud: a frame's update and build never allocate, in one batch") {
    view::Hud   hud    = built(portrait, {.score = 10.0});
    const usize before = testing::allocation_count();
    for (int i = 0; i < 10; ++i) {
        hud.update(
            {
                .score      = 10.0 + i * 37.0,
                .multiplier = 1.0f + static_cast<f32>(i),
                .coins      = static_cast<u32>(i),
                .paused     = i % 2 == 0,
                // The five gauges (C25), blinking their last seconds.
                .power_ups =
                    {
                        6.0f - static_cast<f32>(i),
                        10.0f - static_cast<f32>(i),
                        1.5f,
                        0.2f * static_cast<f32>(i),
                        15.0f,
                    },
                .durations = {6.0f, 10.0f, 10.0f, 10.0f, 15.0f},
            },
            1.0f / 60.0f);
        hud.build(portrait);
    }
    CHECK(testing::allocation_count() == before);
    CHECK(hud.batch().dropped() == 0);
}

TEST_CASE("hud: at the end of the game, it leaves upwards, fading (C13 T5)") {
    using view::GameScreen;
    const view::Presence start = view::hud_presence(GameScreen::Over, 0.0f, std::nullopt, 0.15);
    CHECK(start.alpha == doctest::Approx(1.0f));
    const f32            half  = view::kMenuStyle.transition.leave.duration * 0.5f;
    const view::Presence going = view::hud_presence(GameScreen::Over, half, std::nullopt, 0.15);
    CHECK(going.alpha < 1.0f);
    CHECK(going.alpha > 0.0f);
    CHECK(going.dy < 0.0f);
    CHECK(view::hud_presence(GameScreen::Over, 1.0f, std::nullopt, 0.15).alpha == 0.0f);
}

TEST_CASE("hud: hidden under the title, it drops in from above as the plane lifts off") {
    using view::GameScreen;
    constexpr Seconds    kLiftOff = 0.15;
    const view::Presence title    = view::hud_presence(GameScreen::Title, 0.0f, 0.0, kLiftOff);
    CHECK(title.alpha == 0.0f);
    CHECK(view::hud_presence(GameScreen::Departure, 0.1f, 0.1, kLiftOff).alpha == 0.0f);
    const view::Presence dropping = view::hud_presence(GameScreen::Departure, 0.2f, 0.2, kLiftOff);
    CHECK(dropping.alpha > 0.0f);
    CHECK(dropping.dy < 0.0f);
    const view::Presence landed = view::hud_presence(
        GameScreen::Departure, 1.0f, kLiftOff + view::kMenuStyle.transition.hud.duration, kLiftOff);
    CHECK(landed.alpha == 1.0f);
    CHECK(landed.dy == doctest::Approx(0.0f).epsilon(1e-4));
    CHECK(view::hud_presence(GameScreen::Flying, 0.0f, std::nullopt, kLiftOff).alpha == 1.0f);
    CHECK(view::hud_presence(GameScreen::Pause, 0.0f, std::nullopt, kLiftOff).alpha == 1.0f);
    CHECK(view::hud_presence(GameScreen::News, 0.0f, std::nullopt, kLiftOff).alpha == 0.0f);

    // Hidden: nothing drawn, its pause button not touchable.
    const view::Hud shown  = built(portrait, {});
    const view::Hud hidden = built(portrait, {.presence = title});
    CHECK(hidden.batch().quads().empty());
    view::Hud  touched = hidden;
    const Vec2 button  = shown.layout().pause.center();
    CHECK_FALSE(touched.feed(touch(portrait, EventType::PointerDown, button)).claimed);
    // Dropping: higher than its place.
    const view::Hud high = built(portrait, {.presence = dropping});
    CHECK(high.layout().pause.min.y < shown.layout().pause.min.y);
}

TEST_CASE("hud: under the x2, « ×N » beats as « Touchez pour jouer », then settles; the score "
          "stays still (C25 T7)") {
    using view::kMenuStyle;
    const auto frame = [](f32 doubled) {
        // A short score: the pill's halves part « ×2 » and it.
        view::HudFrame hud_frame{.score = 88.0, .multiplier = 2.0f};
        hud_frame.power_ups.at(static_cast<usize>(world::PowerUp::Double)) = doubled;
        hud_frame.durations.at(static_cast<usize>(world::PowerUp::Double)) = 10.0f;
        return hud_frame;
    };
    view::Hud hud = built(portrait, frame(0.0f));
    for (int i = 0; i < 60; ++i) { // the multiplier's jump over
        hud.update(frame(0.0f), 1.0f / 60.0f);
    }
    hud.build(portrait);
    const PillGlyphs rest  = pill_glyphs(hud, false);
    const PillGlyphs score = pill_glyphs(hud, true);
    REQUIRE(rest.height > 0.0f);
    REQUIRE(score.height > 0.0f);
    const Rect& pill = hud.layout().score;
    // Beating: bigger and smaller in turn, by the title's amount, about its
    // centre, inside its pill; the score as it was.
    const f32   amount = kMenuStyle.tap_to_play.pulse.amount;
    const usize before = testing::allocation_count();
    f32         least  = 1e9f;
    f32         most   = 0.0f;
    f32         last   = rest.height;
    f32         jump   = 0.0f;
    for (int i = 0; i < 60 * 3; ++i) {
        hud.update(frame(9.0f), 1.0f / 60.0f);
        hud.build(portrait);
        const PillGlyphs now = pill_glyphs(hud, false);
        if (i > 60) {
            least = std::min(least, now.height);
            most  = std::max(most, now.height);
        }
        jump = std::max(jump, std::fabs(now.height - last));
        last = now.height;
        CHECK(now.centre() == doctest::Approx(rest.centre()).epsilon(0.002));
        CHECK(now.left >= pill.min.x);
        CHECK(now.right <= score.left);
        const PillGlyphs still = pill_glyphs(hud, true);
        CHECK(still.height == doctest::Approx(score.height));
        CHECK(still.right == doctest::Approx(score.right));
    }
    CHECK(testing::allocation_count() == before);
    CHECK(most > rest.height * (1.0f + (amount * 0.8f)));
    CHECK(least < rest.height * (1.0f - (amount * 0.8f)));
    // The x2 over: back to its size, smoothly.
    for (int i = 0; i < 60; ++i) {
        hud.update(frame(0.0f), 1.0f / 60.0f);
        hud.build(portrait);
        const PillGlyphs now = pill_glyphs(hud, false);
        jump                 = std::max(jump, std::fabs(now.height - last));
        last                 = now.height;
    }
    CHECK(jump < rest.height * 0.03f);
    CHECK(last == doctest::Approx(rest.height).epsilon(0.002));
}

namespace {

constexpr f32 kFrame = 1.0f / 60.0f;

// Does a quad of `batch` reach into the middle of the screen (its central
// third, both ways)? The celebrations in flight never do (C37 decision 2).
[[nodiscard]] bool in_the_middle(const ui::Batch& batch, const ui::Screen& screen) {
    const Rect middle{.min = screen.size / 3.0f, .max = screen.size * (2.0f / 3.0f)};
    return std::ranges::any_of(batch.quads(),
                               [&](const ui::Quad& quad) { return !apart(quad.rect, middle); });
}

[[nodiscard]] usize records_cued(const view::Hud& hud) {
    return static_cast<usize>(std::ranges::count_if(
        hud.cues(), [](const view::Cue& cue) { return cue.cheer == view::Cheer::Record; }));
}

} // namespace

TEST_CASE("hud: the record passed in flight, once a game: the score swells and stays gold, "
          "« Record ! » under the coins, its sound (C37)") {
    for (const ui::Screen& screen : {portrait, landscape, small_phone}) {
        CAPTURE(screen.size.x);
        view::Hud      hud(testing::game_font().font);
        view::HudFrame frame{.score = 1000.0, .coins = 12, .record = 1000, .game = 4};
        hud.update(frame, 0.0f);
        hud.build(screen);
        CHECK_FALSE(hud.record_since());
        const usize plain = hud.batch().quads().size();
        // Passed: once.
        frame.score = 1001.0;
        hud.update(frame, kFrame);
        CHECK(records_cued(hud) == 1);
        REQUIRE(hud.record_since());
        hud.update(frame, 0.2f);
        CHECK(records_cued(hud) == 0);
        hud.build(screen);
        CHECK(hud.batch().quads().size() > plain); // « Record ! » and its sparks
        CHECK(hud.batch().dropped() == 0);
        CHECK(inside(hud.layout().score, screen.safe));
        CHECK_FALSE(in_the_middle(hud.batch(), screen));
        // Over within 1.5 s: « Record ! » gone, the gold stays.
        hud.update(frame, 1.5f);
        hud.build(screen);
        CHECK(hud.batch().quads().size() == plain);
        CHECK(hud.record_since());
        // Held in the pause.
        frame.held           = true;
        const f32 held_since = hud.record_since().value_or(-1.0f);
        hud.update(frame, 5.0f);
        CHECK(hud.record_since().value_or(-1.0f) == doctest::Approx(held_since));
        // The next game: again, if passed again.
        frame = {.score = 0.0, .record = 1001, .game = 5};
        hud.update(frame, kFrame);
        CHECK_FALSE(hud.record_since());
    }
    // Never in the very first game (no record before it).
    view::Hud first(testing::game_font().font);
    first.update({.score = 5000.0, .record = 0}, kFrame);
    CHECK_FALSE(first.record_since());
    CHECK(records_cued(first) == 0);
    // Passed in the pause (the countdown's last frames): heard, then held.
    view::Hud paused(testing::game_font().font);
    paused.update({.score = 10.0, .record = 50, .held = true}, kFrame);
    paused.update({.score = 60.0, .record = 50, .held = true}, kFrame);
    CHECK(paused.record_since().value_or(-1.0f) == 0.0f);
    // No allocation.
    view::Hud      hud(testing::game_font().font);
    view::HudFrame frame{.score = 990.0, .record = 1000};
    hud.update(frame, kFrame);
    const usize before = testing::allocation_count();
    for (int i = 0; i < 120; ++i) {
        frame.score += 1.0;
        hud.update(frame, kFrame);
        hud.build(portrait);
    }
    CHECK(testing::allocation_count() == before);
}

TEST_CASE("hud: both tutorial lines hold still as the outlined arrow sweeps over the scene") {
    constexpr std::array<std::string_view, 3> kKeys{"Flèche gauche", "Flèche du haut",
                                                    "Flèche du bas"};
    constexpr std::array<std::string_view, 3> kSwipes{"Glissez à gauche", "Glissez vers le haut",
                                                      "Glissez vers le bas"};
    constexpr std::array                      kMoves{Command::Left, Command::Up, Command::Down};
    constexpr std::array                      kDirections{Vec2{-1, 0}, Vec2{0, -1}, Vec2{0, 1}};
    constexpr std::array                      kAngles{0.0f, 0.5f * kPi, -0.5f * kPi};
    constexpr auto                            kLook = view::kUiStyle.tutorial;
    const auto narrow = phone({280, 600}, {.top = 30, .right = 8, .left = 8});
    for (const auto& screen : {narrow, portrait, landscape}) {
        const usize regular = built(screen, {}).batch().quads().size();
        for (usize i = 0; i < kMoves.size(); ++i) {
            CAPTURE(i);
            for (const bool touch : {false, true}) {
                view::Hud            hud(testing::game_font().font);
                const view::HudFrame frame{.hint = {.move = kMoves.at(i), .touch = touch}};
                const auto           draw = [&](f32 dt) {
                    hud.update(frame, dt);
                    hud.build(screen);
                    return hud.batch().quads().subspan(regular);
                };
                const auto start = draw(kLook.enter);
                const auto icon =
                    std::ranges::find(start, static_cast<f32>(ui::QuadKind::Icon), &ui::Quad::kind);
                REQUIRE(icon != start.end());
                const usize index = static_cast<usize>(icon - start.begin());
                REQUIRE(index + 1 < start.size());
                const auto& relief = start[index];
                const auto& arrow  = start[index + 1];
                CHECK(arrow.angle == kAngles.at(i));
                CHECK(relief.angle == arrow.angle);
                CHECK(arrow.outline > 0);
                CHECK(arrow.colors.at(2) == ui::rgba(kLook.ink));
                const Vec2 origin = arrow.rect.center();
                CHECK(relief.rect.center().y > origin.y);
                if (arrow.angle != 0.0f) {
                    CHECK(length(relief.rect.center() - relief.pivot) < 0.001f);
                    CHECK(length(origin - arrow.pivot) < 0.001f);
                }
                check_hint(start, screen, touch, (touch ? kSwipes : kKeys).at(i));
                const Rect letter = start.front().rect;
                const auto peak   = draw(kLook.period * 0.55f - kLook.enter);
                CHECK(peak.front().rect == letter);
                CHECK(dot(peak[index + 1].rect.center() - origin, kDirections.at(i)) > 0);
                const auto repeat = draw(kLook.period * 0.45f + kLook.enter);
                CHECK(length(repeat[index + 1].rect.center() - origin) < 0.001f);
                CHECK(hud.batch().dropped() == 0);
            }
        }
    }
}

TEST_CASE("hud: the hoverboard lesson shows a double tap or a double click before activation") {
    for (const auto& screen : {phone({280, 500}, {}), phone({500, 280}, {})}) {
        const auto plain = built(screen, {}).batch().quads().size();
        for (const bool touch : {false, true}) {
            view::Hud  hud(testing::game_font().font);
            const auto draw = [&](f32 dt) {
                hud.update({.hint = {.move = Command::Carpet, .touch = touch}}, dt);
                hud.build(screen);
                const auto shown = hud.batch().quads().subspan(plain);
                const auto disc =
                    std::ranges::find(shown, static_cast<f32>(ui::QuadKind::Pie), &ui::Quad::kind);
                REQUIRE(disc != shown.end());
                CHECK(std::ranges::all_of(
                    shown, [&](const ui::Quad& quad) { return inside(quad.rect, screen.safe); }));
                return disc->half.x;
            };
            const auto resting = draw(0.20f);
            const auto hint    = hud.batch().quads().subspan(plain);
            const auto badge =
                std::ranges::find(hint, static_cast<f32>(ui::QuadKind::Box), &ui::Quad::kind);
            REQUIRE(badge != hint.end());
            CHECK(inside(badge->rect, screen.safe));
            check_hint({hint.begin(), badge}, screen, touch, touch ? "Double tap" : "Double clic");
            CHECK(hud.layout().carpet.size().x == 0);
            // Press, release and press again within the double-tap window.
            const Rect letter = hint.front().rect;
            CHECK(draw(0.12f) < resting);
            CHECK(draw(0.12f) == doctest::Approx(resting));
            CHECK(draw(0.12f) < resting);
            CHECK(hud.batch().quads()[plain].rect == letter);
            CHECK(hud.batch().dropped() == 0);
        }
    }
}

TEST_CASE("hud: the carpet gauge stays clear of the score, bonus column and flight offers") {
    for (const auto& screen : {portrait, landscape, phone({280, 500}, {}), phone({500, 280}, {})}) {
        view::HudFrame frame{.score           = 1234567,
                             .multiplier      = 12,
                             .coins           = 12345,
                             .carpet_left     = 3.75f,
                             .carpet_duration = 15};
        frame.offers.left                = 4;
        frame.offers.slots.front().price = 50;
        frame.offers.slots.back().price  = 150;
        view::Hud   hud                  = built(screen, frame);
        const auto& layout               = hud.layout();
        const auto  badge                = layout.carpet;
        REQUIRE(badge.size().x > 0);
        CHECK(inside(badge, screen.safe));
        CHECK(apart(badge, layout.pause_touch));
        CHECK(apart(badge, layout.score));
        CHECK(apart(badge, layout.coins));
        CHECK(apart(badge, layout.power_ups.front()));
        for (const auto& offer : layout.offers) {
            CHECK(apart(badge, offer));
        }
        const auto label = layout.carpet_label;
        REQUIRE(inside(label, screen.safe));
        CHECK(apart(label, layout.coins));
        CHECK(apart(label, badge));
        const auto shows = [&](u32 digit) {
            const Rect glyph = testing::game_font().font.glyph(digit).uv;
            return std::ranges::any_of(hud.batch().quads(), [&](const ui::Quad& quad) {
                return quad.local == glyph && label.contains(quad.rect.center());
            });
        };
        CHECK(shows('4')); // 3.75 s remaining
        const auto quads = hud.batch().quads();
        const auto gauge =
            std::ranges::find(quads, static_cast<f32>(ui::QuadKind::Pie), &ui::Quad::kind);
        REQUIRE(gauge != quads.end());
        CHECK(gauge->params.x == doctest::Approx(0.25f));
        frame.carpet_left = 0.01f;
        hud.update(frame, 0.0f);
        hud.build(screen);
        CHECK(shows('1'));
        frame.carpet_left = 0;
        hud.update(frame, 0.0f);
        hud.build(screen);
        CHECK(layout.carpet.size().x == 0);
        CHECK(layout.carpet_label.size().x == 0);
        CHECK_FALSE(hud.feed(touch(screen, EventType::PointerDown, badge.center())).on_hud);
    }
}
