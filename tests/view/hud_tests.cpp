#include <g2t/core/fixed_step.hpp>
#include <g2t/platform/display.hpp>
#include <g2t/sim/controls.hpp>
#include <g2t/sim/simulation.hpp>
#include <g2t/view/hud.hpp>

#include <doctest/doctest.h>
#include <support/allocations.hpp>
#include <support/ui_data.hpp>

#include <algorithm>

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

TEST_CASE("hud: the pause button pauses; while paused, a touch anywhere resumes") {
    view::Hud       hud(testing::game_font().font);
    sim::Controls   controls;
    sim::Simulation simulation(3);
    hud.update({}, 0.0f);
    hud.build(portrait);

    // The app's routing: the HUD first, the controls with what it leaves.
    const auto route = [&](const input::Event& event) {
        const view::HudInput   input   = hud.feed(event);
        std::optional<Command> command = input.command;
        if (!input.claimed) {
            command = controls.feed(event, simulation.current().paused);
        }
        if (command) {
            REQUIRE(simulation.push({.command = *command, .time = simulation.current().time}));
        }
        simulation.step(kStep);
        hud.update({.paused = simulation.current().paused}, static_cast<f32>(kStep));
        hud.build(portrait);
    };

    const Vec2 button = hud.layout().pause.center();
    route(touch(portrait, EventType::PointerDown, button));
    route(touch(portrait, EventType::PointerUp, button));
    CHECK(simulation.current().paused);
    CHECK(simulation.current().flight.lane == 1); // no tap, no swipe

    // The same place, paused: the button is not touchable, the tap resumes.
    route(touch(portrait, EventType::PointerDown, button));
    CHECK_FALSE(hud.feed(touch(portrait, EventType::PointerMove, button)).claimed);
    route(touch(portrait, EventType::PointerUp, button));
    CHECK_FALSE(simulation.current().paused);
    CHECK(simulation.current().flight.lane == 1);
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

TEST_CASE("hud: paused, the screen dims under « Touchez pour reprendre »") {
    const view::Hud playing = built(portrait, {});
    const view::Hud paused  = built(portrait, {.paused = true});
    CHECK(paused.batch().quads().size() > playing.batch().quads().size() + 10);
    const Rect screen{.min = {}, .max = portrait.size};
    CHECK(std::ranges::any_of(paused.batch().quads(), [&](const ui::Quad& quad) {
        return quad.rect.contains(screen.min) && quad.rect.contains(screen.max);
    }));
    // The text fits the safe area of a narrow screen.
    const view::Hud small = built(small_phone, {.paused = true});
    for (const ui::Quad& quad : small.batch().quads()) {
        if (quad.kind == static_cast<f32>(ui::QuadKind::Glyph)) {
            CHECK(quad.rect.min.x >= 0.0f);
            CHECK(quad.rect.max.x <= small_phone.size.x);
        }
    }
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
            },
            1.0f / 60.0f);
        hud.build(portrait);
    }
    CHECK(testing::allocation_count() == before);
    CHECK(hud.batch().dropped() == 0);
}

TEST_CASE("hud: hidden under the title, it drops in from above as the plane lifts off") {
    using view::GameScreen;
    constexpr Seconds    kLiftOff = 0.15;
    const view::Presence title    = view::hud_presence(GameScreen::Title, 0.0, kLiftOff);
    CHECK(title.alpha == 0.0f);
    CHECK(view::hud_presence(GameScreen::Departure, 0.1, kLiftOff).alpha == 0.0f);
    const view::Presence dropping = view::hud_presence(GameScreen::Departure, 0.2, kLiftOff);
    CHECK(dropping.alpha > 0.0f);
    CHECK(dropping.dy < 0.0f);
    const view::Presence landed = view::hud_presence(
        GameScreen::Departure, kLiftOff + view::kMenuStyle.transition.hud.duration, kLiftOff);
    CHECK(landed.alpha == 1.0f);
    CHECK(landed.dy == doctest::Approx(0.0f).epsilon(1e-4));
    CHECK(view::hud_presence(GameScreen::Flying, std::nullopt, kLiftOff).alpha == 1.0f);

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
