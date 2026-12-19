#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/buttons.hpp>
#include <g2t/ui/font.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/debug_overlay.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/mission_bricks.hpp>
#include <g2t/view/ui_bricks.hpp>

#include <array>
#include <optional>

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

// The missions the pause shows (C31, decision 15), given by the app: the
// series, its multiplier, the three missions with this game counted, and
// the daily challenge's goal when the game is the challenge (its text
// « Défi du jour : … »). The texts are copied.
struct PauseMissions {
    u32                                    series     = 1;
    u32                                    multiplier = 1;
    std::array<MissionLine, kMissionSlots> missions{};
    // NOLINTNEXTLINE(readability-redundant-member-init): lets designated initializers leave it out
    std::optional<MissionLine> challenge{};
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
    // The missions' panel (C31; empty: none), its spacing squeezed by
    // `squeeze` (MissionPause::least at most) when room is short.
    Rect missions{};
    f32  squeeze = 1.0f;
};

// The pause menu and its countdown (C13 T5, decisions 7, 18, 19): a veil
// over the game, the title « Pause » in its gradient, a row of square
// buttons — « Reprendre » (big, green), « Rejouer », « Menu » — above the
// plane, which stays in sight; then, after « Reprendre », the menu leaves
// (the veil stays) and 3, 2, 1, « Go ! » strike one after the other while
// the veil lifts. It follows view::Flow: it arrives on Pause, leaves for
// the countdown, for a new game (« Rejouer ») or for the title (« Menu »),
// fading with its veil. With the missions (C31, decision 15, the mock-up's
// drawPauseMissions): a compact panel, the title and the row raised under
// the HUD over it (upright: it hides the plane), or on the right with the
// title and the row on the left (wide). Built into its own ui::Batch each
// frame; never allocates once built.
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
    // The same, with the missions to show (none: the menu of before), kept
    // while the menu is up (as it leaves, the next game's are not shown).
    void update(GameScreen screen, GameScreen previous,
                const std::optional<PauseMissions>& missions, f32 dt) noexcept;

    // Lays the screen out and fills the batch (empty when neither the menu
    // nor the countdown is up or leaving).
    void build(const ui::Screen& screen) noexcept;

    [[nodiscard]] const ui::Batch&   batch() const noexcept { return batch_; }
    [[nodiscard]] const PauseLayout& layout() const noexcept { return layout_; }
    // « Série N », « ×M » as the panel shows them (empty: no missions).
    [[nodiscard]] std::string_view series_text() const noexcept { return series_.view(); }
    [[nodiscard]] std::string_view multiplier_text() const noexcept { return multiplier_.view(); }

private:
    [[nodiscard]] PauseLayout layout_on(const ui::Screen& screen) const noexcept;
    void                      draw_menu(const Presence& look, f32 veil, bool touchable) noexcept;
    void                      draw_count(f32 time) noexcept; // `time` s into 3, 2, 1, « Go ! »
    // The panel's height for `rows` missions, its spacing × `k`.
    [[nodiscard]] f32 panel_height(usize rows, f32 k, f32 scale) const noexcept;
    void              place_missions(PauseLayout& layout, const ui::Screen& screen,
                                     const PauseMissions& missions) const noexcept;
    void              draw_missions(const PauseMissions& missions, f32 dy, f32 alpha) noexcept;
    // A mission's line with its kept text (the challenge's after the three).
    [[nodiscard]] MissionLine line(const PauseMissions& missions, usize slot) const noexcept;

    ui::Font    font_;
    PauseTuning tuning_;
    ScreenClock clock_;
    Vec2        size_{}; // the screen's, for the veil

    // The missions (C31), their texts kept: the three, then the challenge.
    std::optional<PauseMissions>               missions_;
    std::array<MissionText, kMissionSlots + 1> texts_{};
    TextLine                                   series_;
    TextLine                                   multiplier_;

    PauseLayout layout_;
    ui::Batch   batch_;
    ui::Buttons buttons_;
};

} // namespace g2t::view
