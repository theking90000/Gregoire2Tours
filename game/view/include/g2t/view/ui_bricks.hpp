#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/menu_style.hpp>
#include <g2t/view/ui_style.hpp>

namespace g2t::view {

// The charter's bricks (C13, decision 12): the values of kUiStyle and
// kMenuStyle turned into the styles ui::Batch draws, shared by the HUD and
// the menus, so that every screen looks the same without copying a colour.
// Lengths are charter lengths × `scale` (ui::Screen::scale); text sizes are
// already scaled. Fade a style for a transition with ui::faded.
//
//     batch.box(rect, pill(rect, screen.scale));
//     batch.text(font, "Rejouer", pen, text_style(28.0f * screen.scale));

// Tabular digits or not (UiStyle::Score::tabular_digits).
[[nodiscard]] ui::Digits digits_of(bool tabular) noexcept;

// The charter's text (kUiStyle.text): `color`, a dark outline and a soft
// shadow; `outline` replaces the charter's (the menus' labels take the
// titles' thick one).
[[nodiscard]] ui::TextStyle
text_style(f32 size, u32 color = kUiStyle.text.color, ui::Digits digits = ui::Digits::Proportional,
           const UiStyle::Outline& outline = kUiStyle.text.outline) noexcept;

// A title of the menus (kMenuStyle.title): the yellow-to-orange gradient
// down the capitals, the thick dark outline, no shadow; its relief is the
// same text in the outline's colour, `relief` em lower, drawn first.
[[nodiscard]] ui::TextStyle title_style(f32 size, ui::Digits digits = ui::Digits::Proportional,
                                        u32 top    = kMenuStyle.title.top,
                                        u32 bottom = kMenuStyle.title.bottom) noexcept;
[[nodiscard]] ui::TextStyle relief_style(f32        size,
                                         ui::Digits digits = ui::Digits::Proportional) noexcept;

[[nodiscard]] ui::Outline    outline(const UiStyle::Outline& style, f32 scale) noexcept;
[[nodiscard]] ui::Outline    outline(const UiStyle::FadedOutline& style, f32 scale) noexcept;
[[nodiscard]] ui::DropShadow shadow(const UiStyle::DropShadow& style, f32 scale) noexcept;

// The HUD's pill (kUiStyle.pill): its radius half its height.
[[nodiscard]] ui::BoxStyle pill(const Rect& rect, f32 scale) noexcept;
// A panel of the menus: the pill's look, a fixed radius, more opaque
// (kMenuStyle.panel).
[[nodiscard]] ui::BoxStyle panel(f32 scale) noexcept;
// The veil over the game under a pause or a menu (kUiStyle.resume.dim).
[[nodiscard]] ui::BoxStyle veil() noexcept;

// A button's colours: its gradient and its light edge.
struct ButtonFace {
    u32              top    = 0;
    u32              bottom = 0;
    UiStyle::Outline border{};
};
// kUiStyle.pause's face, and one of kMenuStyle.button.colors with the
// square buttons' edge.
[[nodiscard]] ButtonFace pause_face() noexcept;
[[nodiscard]] ButtonFace menu_face(const MenuStyle::Face& face) noexcept;

// A button lit like the pause button (kUiStyle.pause: gradient, light edge,
// sheen, dark outline, shadow) in `face`, corners of `radius` points.
// Held, it loses its shadow; draw it button_sink() lower.
[[nodiscard]] ui::BoxStyle button(const ButtonFace& face, f32 radius, bool held,
                                  f32 scale) noexcept;
// How far a held button sinks: `share` of the pause button's shadow offset
// (the HUD's: a half; the menus': kMenuStyle.button.held.sink).
[[nodiscard]] f32 button_sink(bool held, f32 share, f32 scale) noexcept;

// How present an element of a screen is (C13, decision 11; the mock-up's
// `presence`, tools/gallery/menus.js): its opacity, and how far it is
// moved down (points; negative: up).
struct Presence {
    f32 alpha = 1.0f;
    f32 dy    = 0.0f;
};
// Where it comes from and goes to: `slide` points away (already scaled)
// towards `side` (1 below, -1 above); thrown off without fading unless
// `fade`.
struct Slide {
    f32  side  = 1.0f;
    f32  slide = kMenuStyle.transition.slide;
    bool fade  = true;
};

// The presence `time` seconds into a screen of an element arriving at
// `enter` and leaving at `leave` (or never): it pops in from `slide` away
// (kMenuStyle.transition.enter), fading in over its first third; it is
// thrown away (transition.leave), fading only if `fade`.
[[nodiscard]] Presence presence(f32 time, f32 enter, f32 leave, const Slide& slide) noexcept;

} // namespace g2t::view
