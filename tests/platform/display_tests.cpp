#include <g2t/platform/display.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

using namespace g2t;
using g2t::platform::normalized_safe_rect;
using g2t::platform::SafeArea;
using g2t::testing::near;

static_assert(normalized_safe_rect({}, {800.0f, 600.0f}) == kUnitRect);
static_assert(normalized_safe_rect({.top = 10.0f}, {}) == kUnitRect, "no framebuffer yet");

TEST_CASE("safe rect: margins become a normalized rectangle, origin top-left") {
    // An iPhone in portrait: 59 pt status bar, 34 pt home indicator, at 3x.
    const SafeArea margins{.top = 177.0f, .right = 0.0f, .bottom = 102.0f, .left = 0.0f};
    const Rect     rect = normalized_safe_rect(margins, {1179.0f, 2556.0f});
    CHECK(near(rect.min, Vec2{0.0f, 177.0f / 2556.0f}));
    CHECK(near(rect.max, Vec2{1.0f, 1.0f - (102.0f / 2556.0f)}));
}

TEST_CASE("safe rect: left and right margins in landscape") {
    const SafeArea margins{.top = 0.0f, .right = 100.0f, .bottom = 50.0f, .left = 200.0f};
    const Rect     rect = normalized_safe_rect(margins, {1000.0f, 500.0f});
    CHECK(near(rect.min, Vec2{0.2f, 0.0f}));
    CHECK(near(rect.max, Vec2{0.9f, 0.9f}));
    CHECK(near(rect.size(), Vec2{0.7f, 0.9f}));
    CHECK(rect.contains({0.5f, 0.5f}));
    CHECK_FALSE(rect.contains({0.1f, 0.5f}));
}

TEST_CASE("safe rect: overlapping margins collapse instead of inverting") {
    const SafeArea margins{.top = 400.0f, .right = 0.0f, .bottom = 400.0f, .left = 0.0f};
    const Rect     rect = normalized_safe_rect(margins, {100.0f, 600.0f});
    CHECK(rect.min.y == doctest::Approx(0.5f));
    CHECK(rect.max.y == doctest::Approx(0.5f));
    CHECK(rect.size().y == doctest::Approx(0.0f));
}
