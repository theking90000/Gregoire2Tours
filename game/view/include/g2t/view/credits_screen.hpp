#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/buttons.hpp>
#include <g2t/ui/font.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/list_scroll.hpp>
#include <g2t/view/ui_bricks.hpp>

#include <string>
#include <string_view>

namespace g2t::view {

// The credits screen's layout, as the gallery's mock-up draws it
// (drawCredits in tools/gallery/menus.js): what is not a charter value.
// Lengths in charter points (× the layout scale).
struct CreditsTuning {
    // On a wide screen, the column's centre (a share of the safe width):
    // the plane stands on its right.
    f32 landscape_column_x = 0.3f;
    // The panel's width: × the charter's panel width, upright and wide.
    f32 width      = 1.1f;
    f32 wide_width = 1.05f;
    // The title's centre under the top (× its size, after a margin), the
    // panel under it (× the title's size).
    f32 title_line   = 0.55f;
    f32 panel_below  = 0.75f;
    f32 button_below = 16.0f; // upright, « Retour » under the panel
    // The list's height at most (points): on a tall screen the panel stops
    // there.
    f32          max_list = 560.0f;
    ScrollTuning scroll{};
    // The arrival comes a little after the settings have left (the mock-up's).
    f32 enter = 0.1f;
    // Points around a button that still press it (HudTuning::touch_slop).
    f32 touch_slop = 6.0f;
};

// Where the credits screen's parts are, in points, at rest.
struct CreditsLayout {
    f32  scale = 1.0f;
    Vec2 title{}; // the centre of « Crédits »'s capitals
    f32  title_size = 0.0f;
    Rect panel{};
    Rect list{}; // inside its padding: where the lines scroll
    Rect back{}; // « Retour »
    Rect back_touch{};
};

// The credits (C17 T7's list; their own screen since C32, choice 15 b),
// opened by the settings' « Crédits » over the waiting game: the title
// « Crédits », a panel of the game's name and version, the font, the
// models, the music and where it comes from, the sound effects, the
// libraries, scrolled like the news (the wheel, a drag, fading at an edge
// with more beyond), and « Retour » (or Escape, Space, Enter) back to the
// settings. Upright, a centred column; on a wide screen a column on the
// left, the plane on the right. Only the lines in sight are drawn. Never
// allocates once built.
//
//     const view::ScreenInput touch = credits.feed(event);
//     credits.update(flow.screen(), flow.previous(), dt);
//     credits.build(screen);
class CreditsScreen {
public:
    // `version`: the game's (« 0.16.0 »), none when empty.
    CreditsScreen(ui::Font font, std::string_view version, const CreditsTuning& tuning = {});

    // An input event: « Retour », a drag on the list, the wheel.
    [[nodiscard]] ScreenInput feed(const input::Event& event) noexcept;

    // The screens this frame; `dt` (s, real time) moves the transitions and
    // the scrolling.
    void update(GameScreen screen, GameScreen previous, f32 dt) noexcept;

    // Lays the screen out and fills the batch (empty unless the credits are
    // up or leaving).
    void build(const ui::Screen& screen) noexcept;

    [[nodiscard]] const ui::Batch&     batch() const noexcept { return batch_; }
    [[nodiscard]] const CreditsLayout& layout() const noexcept { return layout_; }
    // How far the list is scrolled (points), and how far it can be.
    [[nodiscard]] f32 scroll() const noexcept { return scroll_.shown(); }
    [[nodiscard]] f32 range() const noexcept { return scroll_.range(); }

private:
    [[nodiscard]] CreditsLayout layout_on(const ui::Screen& screen) const noexcept;
    void                        draw(const Presence& look, bool touchable) noexcept;
    void                        draw_list(f32 dy, f32 alpha) noexcept;

    ui::Font      font_;
    std::string   version_; // « Version 0.16.0 », empty without one
    CreditsTuning tuning_;
    ScreenClock   clock_;
    f32           total_ = 0.0f; // the list's height at scale 1
    ListScroll    scroll_;
    Vec2          size_{}; // the screen's, in points, for the touches

    CreditsLayout layout_;
    ui::Batch     batch_;
    ui::Buttons   buttons_;
};

} // namespace g2t::view
