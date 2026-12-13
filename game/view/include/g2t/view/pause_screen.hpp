#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/buttons.hpp>
#include <g2t/ui/font.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/ui_bricks.hpp>

#include <array>

namespace g2t::view {

// The pause menu's layout as the gallery's mock-up draws it (drawPause,
// drawCountdown in tools/gallery/menus.js): the numbers that are not
// charter values.
struct PauseTuning {
    // The title's and the row's centres, shares of the safe height from its
    // top (upright; on a wide screen the title sits a margin under the top,
    // the row lower, the plane under it).
    f32 portrait_title = 0.2f;
    f32 portrait_row   = 0.4f;
    f32 landscape_row  = 0.48f;
    // A countdown's number fades in over this long as it strikes (s).
    f32 count_fade_in = 0.04f;
    // Points around a button that still press it (HudTuning::touch_slop).
    f32 touch_slop = 6.0f;
};

// Where the pause menu's parts are on a screen, in points, at rest.
struct PauseLayout {
    static constexpr usize kButtons = 3; // « Reprendre », « Rejouer », « Menu »

    f32                        scale = 1.0f;
    Vec2                       title{}; // the centre of « Pause »'s capitals
    f32                        title_size = 0.0f;
    std::array<Rect, kButtons> buttons{};
    std::array<Rect, kButtons> touches{}; // their touchable zones
    Vec2                       count{};   // the countdown's centre
};

// The pause menu and its countdown (C13 T5, decisions 7, 18, 19): a veil
// over the game, the title « Pause » in its gradient, a row of square
// buttons — « Reprendre » (big, green), « Rejouer », « Menu » — above the
// plane, which stays in sight; then, after « Reprendre », the menu leaves
// (the veil stays) and 3, 2, 1, « Go ! » strike one after the other while
// the veil lifts. It follows view::Flow: it arrives on Pause, leaves for
// the countdown, for a new game (« Rejouer ») or for the title (« Menu »),
// fading with its veil. Built into its own ui::Batch each frame; never
// allocates once built.
//
//     const view::ScreenInput touch = pause.feed(event); // before the HUD
//     if (touch.intent) { obey(flow.feed(*touch.intent)); }
//     ...
//     pause.update(flow.screen(), flow.previous(), dt);
//     pause.build(screen);
class PauseScreen {
public:
    explicit PauseScreen(ui::Font font, const PauseTuning& tuning = {});

    // An input event, through the buttons of the last frame built.
    [[nodiscard]] ScreenInput feed(const input::Event& event) noexcept;

    // The screens this frame; `dt` (s, real time) moves the transitions.
    void update(GameScreen screen, GameScreen previous, f32 dt) noexcept;

    // Lays the screen out and fills the batch (empty when neither the menu
    // nor the countdown is up or leaving).
    void build(const ui::Screen& screen) noexcept;

    [[nodiscard]] const ui::Batch&   batch() const noexcept { return batch_; }
    [[nodiscard]] const PauseLayout& layout() const noexcept { return layout_; }

private:
    [[nodiscard]] PauseLayout layout_on(const ui::Screen& screen) const noexcept;
    void                      draw_menu(const Presence& look, f32 veil, bool touchable) noexcept;
    void                      draw_count(f32 time) noexcept; // `time` s into 3, 2, 1, « Go ! »

    ui::Font    font_;
    PauseTuning tuning_;
    ScreenClock clock_;
    Vec2        size_{}; // the screen's, for the veil

    PauseLayout layout_;
    ui::Batch   batch_;
    ui::Buttons buttons_;
};

} // namespace g2t::view
