#include <g2t/platform/display.hpp>
#include <g2t/view/lab_layout.hpp>

#include <doctest/doctest.h>
#include <support/approx.hpp>

#include <array>

using namespace g2t;
using g2t::platform::normalized_safe_rect;
using g2t::platform::SafeArea;
using g2t::testing::near;
using g2t::view::lab_layout;
using g2t::view::LabLayout;

namespace {

[[nodiscard]] bool inside(const Rect& inner, const Rect& outer) {
    constexpr f32 kSlack = 1e-5f;
    return inner.min.x >= outer.min.x - kSlack && inner.min.y >= outer.min.y - kSlack &&
           inner.max.x <= outer.max.x + kSlack && inner.max.y <= outer.max.y + kSlack;
}

[[nodiscard]] std::array<Rect, 3> panels(const LabLayout& layout) {
    return {layout.grid, layout.easing, layout.demos};
}

// A panel's size in pixels of a `framebuffer`-sized screen.
[[nodiscard]] Vec2 pixels(const Rect& rect, Vec2 framebuffer) {
    return rect.size() * framebuffer;
}

} // namespace

TEST_CASE("lab layout: iPhone portrait, panels stacked above the toolbar") {
    // Measured on an iPhone in Safari: 282 px hidden by the floating toolbar.
    const Vec2      framebuffer{1170.0f, 2217.0f};
    const SafeArea  margins{.top = 0.0f, .right = 0.0f, .bottom = 282.0f, .left = 0.0f};
    const Rect      safe   = normalized_safe_rect(margins, framebuffer);
    const LabLayout layout = lab_layout(safe, framebuffer.x / framebuffer.y);

    CHECK_FALSE(layout.landscape);
    for (const Rect& panel : panels(layout)) {
        CHECK(inside(panel, safe));
        const Vec2 size = pixels(panel, framebuffer);
        CHECK(size.x == doctest::Approx(size.y)); // square on screen
    }
    // Top to bottom: grid, easing, demos.
    CHECK(layout.grid.max.y <= layout.easing.min.y + 1e-5f);
    CHECK(layout.easing.max.y <= layout.demos.min.y + 1e-5f);
    CHECK(near(layout.easing.center(), safe.center()));
}

TEST_CASE("lab layout: iPhone landscape, panels side by side between the notches") {
    const Vec2      framebuffer{2532.0f, 1170.0f};
    const SafeArea  margins{.top = 0.0f, .right = 141.0f, .bottom = 60.0f, .left = 141.0f};
    const Rect      safe   = normalized_safe_rect(margins, framebuffer);
    const LabLayout layout = lab_layout(safe, framebuffer.x / framebuffer.y);

    CHECK(layout.landscape);
    for (const Rect& panel : panels(layout)) {
        CHECK(inside(panel, safe));
        const Vec2 size = pixels(panel, framebuffer);
        CHECK(size.x == doctest::Approx(size.y));
    }
    // Left to right: grid, easing, demos.
    CHECK(layout.grid.max.x <= layout.easing.min.x + 1e-5f);
    CHECK(layout.easing.max.x <= layout.demos.min.x + 1e-5f);
}

TEST_CASE("lab layout: the whole screen when there is no safe margin") {
    const LabLayout layout = lab_layout(kUnitRect, 16.0f / 9.0f);
    CHECK(layout.landscape);
    for (const Rect& panel : panels(layout)) {
        CHECK(inside(panel, kUnitRect));
    }
    // The panels fill most of the limiting side: three panels across.
    CHECK(layout.grid.min.x == doctest::Approx(0.03f));
    CHECK(layout.demos.max.x == doctest::Approx(0.97f));
}

TEST_CASE("lab layout: a tall safe area on a wide screen stacks the panels") {
    const Rect      safe{.min = {0.4f, 0.0f}, .max = {0.6f, 1.0f}};
    const LabLayout layout = lab_layout(safe, 2.0f);
    CHECK_FALSE(layout.landscape);
    for (const Rect& panel : panels(layout)) {
        CHECK(inside(panel, safe));
    }
}

TEST_CASE("lab layout: an empty safe area gives empty panels") {
    const Rect      safe{.min = {0.5f, 0.5f}, .max = {0.5f, 0.5f}};
    const LabLayout layout = lab_layout(safe, 1.0f);
    for (const Rect& panel : panels(layout)) {
        CHECK(near(panel.size(), Vec2{}));
    }
}
