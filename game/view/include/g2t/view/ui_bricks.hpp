#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/font.hpp>
#include <g2t/ui/text.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/menu_style.hpp>
#include <g2t/view/ui_style.hpp>

#include <optional>
#include <span>
#include <string_view>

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
// Our coin (kUiStyle.coins.icon: the HUD's, the end's, the title's top bar).
[[nodiscard]] ui::CoinStyle coin_style(f32 scale) noexcept;
// The top bar's trophy (kMenuStyle.top_bar.trophy: the best score, C14).
[[nodiscard]] ui::IconStyle trophy_style(f32 scale) noexcept;
// The veil over the game under a pause or a menu (kUiStyle.resume.dim).
[[nodiscard]] ui::BoxStyle veil() noexcept;
// The white flash of a crash's explosion over the game (C18): a warm white
// veil of this opacity.
[[nodiscard]] ui::BoxStyle flash_veil(f32 opacity) noexcept;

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

// A rectangle moved `dy` points down.
[[nodiscard]] Rect moved(Rect rect, f32 dy) noexcept;
// A rectangle of `size` centred on `center`.
[[nodiscard]] Rect centred(Vec2 center, Vec2 size) noexcept;

// A beat (C13's « Touchez pour jouer », C25's « ×N » under the x2): the
// scale of something that grows and shrinks around 1 by `pulse.amount`,
// once every `pulse.period`, `clock` seconds in (kept within a period by
// its owner: beat_clock).
[[nodiscard]] f32 beat(f32 clock, const MenuStyle::Pulse& pulse) noexcept;
[[nodiscard]] f32 beat_clock(f32 clock, f32 dt, const MenuStyle::Pulse& pulse) noexcept;

// The clock of a screen class (C13 T4, T5): the screens view::Flow shows,
// and how long this one has been up, as the class saw it. Restarts as the
// screen or the one before it changes, so that a transition plays from
// its start even if the class was created late (the font arriving).
struct ScreenClock {
    GameScreen screen   = GameScreen::Title;
    GameScreen previous = GameScreen::Title;
    f32        time     = 0.0f; // s on this screen
    bool       started  = false;

    void update(GameScreen now, GameScreen before, f32 dt) noexcept;
};

// What an input event did to a screen of the menus (C13 T4, T5).
struct ScreenInput {
    // The event belongs to the screen (a button, a list it scrolls): not
    // for sim::Controls.
    bool claimed = false;
    // A button was pressed: what it asks of the screens.
    std::optional<FlowIntent> intent;
};

// A text size, at most `wanted`, at which a text `width` points wide at
// `wanted` fits in `room` points: shrunk, never grown (the mock-up's
// `fit`). `wanted` for an empty text.
[[nodiscard]] f32 fitted_size(f32 wanted, f32 width, f32 room) noexcept;
// The same for `text` in `font`.
[[nodiscard]] f32 fitted_size(const ui::Font& font, std::string_view text, f32 wanted, f32 room,
                              ui::Digits digits = ui::Digits::Proportional) noexcept;

// Text whose capitals are centred on `center` (the mock-up's `line`, align
// "centre").
void centred_text(ui::Batch& batch, const ui::Font& font, std::string_view text, Vec2 center,
                  const ui::TextStyle& style) noexcept;

// Text whose capitals are centred on `at.y`, starting at `at.x` (the
// mock-up's `line`, align "left") or ending there (align "right"; C31).
// Returns its width.
f32 left_text(ui::Batch& batch, const ui::Font& font, std::string_view text, Vec2 at,
              const ui::TextStyle& style) noexcept;
f32 right_text(ui::Batch& batch, const ui::Font& font, std::string_view text, Vec2 at,
               const ui::TextStyle& style) noexcept;

// A title of the menus (kMenuStyle.title): its relief, then its letters in
// their gradient, the capitals centred on `center`, tilted by `tilt`
// degrees (the mock-up's `titleCentred`; 0: its `title`, level).
void centred_title(ui::Batch& batch, const ui::Font& font, std::string_view text, Vec2 center,
                   f32 size, f32 alpha, ui::Digits digits = ui::Digits::Proportional,
                   f32 tilt = kMenuStyle.title.tilt) noexcept;

// A square button of the menus (kMenuStyle.button, decision 19): a colour,
// a dark icon, a yellow label across its bottom edge; « big » for the
// screen's main action.
struct SquareButton {
    MenuStyle::Face  face{};
    ui::Icon         icon = ui::Icon::Play;
    std::string_view label;
    bool             big = false;
};

// A square button's label may overhang it by this share of a row's gap.
inline constexpr f32 kLabelRoom = 0.85f;

// A square button's side, and how far its label hangs under it, in points.
[[nodiscard]] f32 square_size(bool big, f32 scale) noexcept;
[[nodiscard]] f32 label_hang(const ui::Font& font, bool big, f32 scale) noexcept;

// A square button at rest in `rect` (moved by its presence already): held,
// it sinks and loses its shadow; faded by `alpha`.
void square_button(ui::Batch& batch, const ui::Font& font, const Rect& rect,
                   const SquareButton& button, bool held, f32 alpha, f32 scale) noexcept;

// A row of square buttons centred on `center` (their middles on its y),
// kMenuStyle.button.gap apart: their rectangles, in `out` (as many as
// `buttons`). Returns the row's width.
f32 square_row(std::span<const SquareButton> buttons, Vec2 center, f32 scale,
               std::span<Rect> out) noexcept;

} // namespace g2t::view
