#include <g2t/platform/display.hpp>
#include <g2t/ui/layout.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

using namespace g2t;
using testing::near;
using ui::Anchor;

namespace {

// The charter's rule (tools/ui/style.mjs, UI_STYLE.scale; decision 13).
constexpr ui::ScaleRule kRule{.reference = 390.0f, .min = 0.85f, .max = 1.6f};

// A screen of `points` at `pixel_scale`, its safe area the margins in
// points (those G2T_SAFE_AREA simulates for an iPhone).
[[nodiscard]] ui::Screen screen(Vec2 points, f32 pixel_scale, platform::SafeArea margins) {
    const Vec2               framebuffer = points * pixel_scale;
    const platform::SafeArea pixels{
        .top    = margins.top * pixel_scale,
        .right  = margins.right * pixel_scale,
        .bottom = margins.bottom * pixel_scale,
        .left   = margins.left * pixel_scale,
    };
    return ui::Screen::of(framebuffer, pixel_scale,
                          platform::normalized_safe_rect(pixels, framebuffer), kRule);
}

constexpr platform::SafeArea kNotchPortrait{
    .top    = 59.0f,
    .right  = 0.0f,
    .bottom = 34.0f,
    .left   = 0.0f,
};
constexpr platform::SafeArea kNotchLandscape{
    .top    = 0.0f,
    .right  = 59.0f,
    .bottom = 21.0f,
    .left   = 59.0f,
};

} // namespace

TEST_CASE("layout: the scale follows the short side, the same in portrait and landscape") {
    CHECK(ui::layout_scale({390.0f, 844.0f}, kRule) == doctest::Approx(1.0f));
    CHECK(ui::layout_scale({393.0f, 852.0f}, kRule) == doctest::Approx(393.0f / 390.0f));
    CHECK(ui::layout_scale({852.0f, 393.0f}, kRule) == ui::layout_scale({393.0f, 852.0f}, kRule));
    // A small phone (320 points) stays readable; a large screen stops growing.
    CHECK(ui::layout_scale({320.0f, 568.0f}, kRule) == doctest::Approx(0.85f));
    CHECK(ui::layout_scale({1280.0f, 720.0f}, kRule) == doctest::Approx(1.6f));
    CHECK(ui::layout_scale({1024.0f, 1366.0f}, kRule) == doctest::Approx(1.6f));
}

TEST_CASE("layout: the screen in points, its safe area clear of the notch") {
    // An iPhone in portrait: 1179 × 2556 pixels, three a point.
    const ui::Screen phone = screen({393.0f, 852.0f}, 3.0f, kNotchPortrait);
    CHECK(near(phone.size, Vec2{393.0f, 852.0f}, 1e-3f));
    CHECK(near(phone.safe.min, Vec2{0.0f, 59.0f}, 1e-3f));
    CHECK(near(phone.safe.max, Vec2{393.0f, 818.0f}, 1e-3f));
    CHECK(phone.scale == doctest::Approx(393.0f / 390.0f));

    const ui::Screen sideways = screen({852.0f, 393.0f}, 3.0f, kNotchLandscape);
    CHECK(near(sideways.safe.min, Vec2{59.0f, 0.0f}, 1e-3f));
    CHECK(near(sideways.safe.max, Vec2{793.0f, 372.0f}, 1e-3f));
    CHECK(sideways.scale == doctest::Approx(phone.scale));

    // Back to normalized coordinates, those of input events.
    const Rect normalized = phone.normalized(phone.safe);
    CHECK(near(normalized.min, Vec2{0.0f, 59.0f / 852.0f}));
    CHECK(near(normalized.max, Vec2{1.0f, 818.0f / 852.0f}));
}

TEST_CASE("layout: corners, edges and centre of the safe area, with a margin") {
    const ui::Screen phone  = screen({393.0f, 852.0f}, 3.0f, kNotchPortrait);
    const Vec2       button = Vec2{52.0f, 52.0f} * phone.scale;
    const f32        margin = 12.0f * phone.scale;

    const Rect top_left = ui::anchored(phone.safe, Anchor::TopLeft, button, margin);
    CHECK(near(top_left.min, Vec2{margin, 59.0f + margin}, 1e-3f));
    CHECK(near(top_left.size(), button, 1e-3f));

    const Rect top_right = ui::anchored(phone.safe, Anchor::TopRight, button, margin);
    CHECK(top_right.max.x == doctest::Approx(393.0f - margin));
    CHECK(top_right.min.y == doctest::Approx(59.0f + margin));

    const Rect bottom = ui::anchored(phone.safe, Anchor::Bottom, button, margin);
    CHECK(bottom.center().x == doctest::Approx(393.0f / 2.0f)); // no margin along the centre
    CHECK(bottom.max.y == doctest::Approx(818.0f - margin));

    const Rect center = ui::anchored(phone.safe, Anchor::Center, button, margin);
    CHECK(near(center.center(), phone.safe.center(), 1e-3f));

    const Rect left = ui::anchored(phone.safe, Anchor::Left, button, margin);
    CHECK(left.min.x == doctest::Approx(margin));
    CHECK(left.center().y == doctest::Approx(phone.safe.center().y));

    const Rect bottom_right = ui::anchored(phone.safe, Anchor::BottomRight, button);
    CHECK(near(bottom_right.max, phone.safe.max, 1e-3f));
}

TEST_CASE("layout: in landscape, the corners keep clear of the notch on the side") {
    const ui::Screen sideways = screen({852.0f, 393.0f}, 3.0f, kNotchLandscape);
    const f32        margin   = 12.0f * sideways.scale;
    const Rect top_left = ui::anchored(sideways.safe, Anchor::TopLeft, {52.0f, 52.0f}, margin);
    CHECK(top_left.min.x == doctest::Approx(59.0f + margin));
    CHECK(top_left.min.y == doctest::Approx(margin));
    const Rect top_right = ui::anchored(sideways.safe, Anchor::TopRight, {156.0f, 52.0f}, margin);
    CHECK(top_right.max.x == doctest::Approx(852.0f - 59.0f - margin));
}

TEST_CASE("layout: on a small phone, the interface shrinks only to its floor") {
    const ui::Screen small = screen({320.0f, 568.0f}, 2.0f, {.top = 20.0f});
    CHECK(small.scale == doctest::Approx(0.85f));
    const Rect pill = ui::anchored(small.safe, Anchor::TopRight, Vec2{156.0f, 52.0f} * small.scale,
                                   12.0f * small.scale);
    const Rect button = ui::anchored(small.safe, Anchor::TopLeft, Vec2{52.0f, 52.0f} * small.scale,
                                     12.0f * small.scale);
    // Both fit on the top row without touching.
    CHECK(button.max.x < pill.min.x);
    CHECK(pill.min.y == doctest::Approx(20.0f + (12.0f * 0.85f)));
}

TEST_CASE("layout: boxes stacked under one another, lined up") {
    const Rect score{.min = {200.0f, 70.0f}, .max = {380.0f, 122.0f}};
    const Rect coins = ui::below(score, {104.0f, 42.0f}, 8.0f, ui::Align::End);
    CHECK(near(coins.min, Vec2{276.0f, 130.0f}));
    CHECK(coins.max.x == score.max.x);
    const Rect slot = ui::below(score, {44.0f, 44.0f}, 12.0f, ui::Align::Center);
    CHECK(slot.center().x == doctest::Approx(score.center().x));
    CHECK(ui::below(score, {10.0f, 10.0f}, 0.0f, ui::Align::Start).min == Vec2{200.0f, 122.0f});
}
