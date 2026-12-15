#include <g2t/view/ui_bricks.hpp>

#include <doctest/doctest.h>

using namespace g2t;
using view::kMenuStyle;
using view::kUiStyle;

TEST_CASE("ui bricks: the pill is the charter's, its radius half its height") {
    const ui::BoxStyle style = view::pill({.min = {0.0f, 0.0f}, .max = {150.0f, 52.0f}}, 2.0f);
    CHECK(style.radius == 26.0f);
    CHECK(style.top == ui::rgba(kUiStyle.pill.top, kUiStyle.pill.opacity));
    CHECK(style.border.width == kUiStyle.pill.border.width * 2.0f);
    CHECK(style.shadow.offset == kUiStyle.pill.shadow.offset * 2.0f);
    // A panel: the same look, a fixed radius, more opaque.
    const ui::BoxStyle panel = view::panel(2.0f);
    CHECK(panel.radius == kMenuStyle.panel.radius * 2.0f);
    CHECK(panel.top == ui::rgba(kUiStyle.pill.top, kMenuStyle.panel.opacity));
    CHECK(panel.border.color == style.border.color);
}

TEST_CASE("ui bricks: text has the charter's outline and shadow, or the titles' outline") {
    const ui::TextStyle text = view::text_style(30.0f);
    CHECK(text.color == ui::rgba(kUiStyle.text.color));
    CHECK(text.outline.width == kUiStyle.text.outline.width);
    CHECK(text.shadow.color == ui::rgba(kUiStyle.text.shadow.color, kUiStyle.text.shadow.opacity));
    CHECK(text.bottom == ui::kClear); // flat
    const ui::TextStyle label = view::text_style(
        22.0f, kMenuStyle.button.label.color, ui::Digits::Proportional, kMenuStyle.title.outline);
    CHECK(label.outline.width == kMenuStyle.title.outline.width);
    CHECK(label.shadow.color == text.shadow.color);
}

TEST_CASE("ui bricks: a title in its gradient, its relief in the outline's colour") {
    const ui::TextStyle title = view::title_style(56.0f, ui::Digits::Tabular);
    CHECK(title.color == ui::rgba(kMenuStyle.title.top));
    CHECK(title.bottom == ui::rgba(kMenuStyle.title.bottom));
    CHECK(title.outline.color == ui::rgba(kMenuStyle.title.outline.color));
    CHECK(title.shadow.color == ui::kClear);
    CHECK(title.digits == ui::Digits::Tabular);
    const ui::TextStyle relief = view::relief_style(56.0f);
    CHECK(relief.color == ui::rgba(kMenuStyle.title.outline.color));
    CHECK(relief.bottom == ui::kClear);
}

TEST_CASE("ui bricks: a held button loses its shadow and sinks") {
    const view::ButtonFace green = view::menu_face(kMenuStyle.button.colors.green);
    const ui::BoxStyle     up    = view::button(green, 22.0f, false, 1.0f);
    const ui::BoxStyle     down  = view::button(green, 22.0f, true, 1.0f);
    CHECK(up.top == ui::rgba(kMenuStyle.button.colors.green.top));
    CHECK(up.border.width == kMenuStyle.button.border);
    CHECK(up.outline.width == kUiStyle.pause.outline.width);
    CHECK(up.sheen == kUiStyle.pause.sheen.opacity);
    CHECK(up.shadow.color.a > 0);
    CHECK(down.shadow.color.a == 0);
    CHECK(view::button_sink(false, 0.6f, 1.0f) == 0.0f);
    CHECK(view::button_sink(true, 0.6f, 2.0f) ==
          doctest::Approx(kUiStyle.pause.shadow.offset * 2.0f * 0.6f));
    // The pause button's face is the HUD's.
    const view::ButtonFace pause = view::pause_face();
    CHECK(pause.top == kUiStyle.pause.top);
    CHECK(pause.border.width == kUiStyle.pause.border.width);
}

TEST_CASE("ui bricks: a faded style keeps its colours at a share of their opacity") {
    const ui::BoxStyle faded = ui::faded(view::veil(), 0.5f);
    CHECK(faded.top.r == view::veil().top.r);
    CHECK(faded.top.a == doctest::Approx(view::veil().top.a * 0.5f).epsilon(0.01));
    const ui::TextStyle gone = ui::faded(view::title_style(56.0f), 0.0f);
    CHECK(gone.color.a == 0);
    CHECK(gone.bottom.a == 0);
    CHECK(gone.outline.color.a == 0);
    CHECK(ui::faded(ui::rgba(0xFFFFFF), 2.0f).a == 255); // clamped
    // Stars and coins too (the HUD's, as it drops in).
    const ui::StarStyle star = ui::faded(ui::StarStyle{.top = ui::rgba(0xFFE45C)}, 0.0f);
    CHECK(star.top.a == 0);
    const ui::CoinStyle coin =
        ui::faded(ui::CoinStyle{.rim = ui::rgba(0xF5A40E), .star = ui::rgba(0xFFFFFF)}, 0.5f);
    CHECK(coin.rim.a == doctest::Approx(127).epsilon(0.02));
    CHECK(coin.star.r == 0xFF);
}

TEST_CASE("ui bricks: an element pops in from its slide and is thrown off, faded or not") {
    const view::Slide below{.side = 1.0f, .slide = 40.0f};
    const f32         enter = kMenuStyle.transition.enter.duration;
    const f32         leave = kMenuStyle.transition.leave.duration;
    const f32         never = 1e9f;

    const view::Presence before = view::presence(0.0f, 0.1f, never, below);
    CHECK(before.alpha == 0.0f);
    CHECK(before.dy == 40.0f);
    const view::Presence arrived = view::presence(0.1f + enter, 0.1f, never, below);
    CHECK(arrived.alpha == 1.0f);
    CHECK(arrived.dy == doctest::Approx(0.0f).epsilon(1e-4));

    // Thrown up without fading: whole until it has gone, then nothing.
    const view::Slide    thrown{.side = -1.0f, .slide = 500.0f, .fade = false};
    const view::Presence going = view::presence(1.0f + (leave * 0.5f), -10.0f, 1.0f, thrown);
    CHECK(going.alpha == 1.0f);
    CHECK(going.dy < 0.0f);
    CHECK(going.dy > -500.0f);
    const view::Presence gone = view::presence(1.0f + leave, -10.0f, 1.0f, thrown);
    CHECK(gone.alpha == 0.0f);
    CHECK(gone.dy == doctest::Approx(-500.0f));
    // Faded: it fades as it goes.
    CHECK(view::presence(1.0f + (leave * 0.5f), -10.0f, 1.0f, below).alpha < 1.0f);
}

TEST_CASE("ui bricks: a text too wide is shrunk to fit, never grown") {
    CHECK(view::fitted_size(20.0f, 100.0f, 200.0f) == 20.0f); // it fits
    CHECK(view::fitted_size(20.0f, 100.0f, 50.0f) == doctest::Approx(10.0f));
    CHECK(view::fitted_size(20.0f, 0.0f, 50.0f) == 20.0f); // empty: nothing to fit
}
