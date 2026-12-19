#pragma once

#include <g2t/core/calendar.hpp>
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
#include <string_view>

namespace g2t::view {

// The daily challenge as the missions' screen shows it (C31). Its text must
// outlive the frame.
struct MissionsChallenge {
    Day              day{};
    std::string_view text;           // its goal: « Volez 10 km en une partie »
    u64              reward = 0;     // coins
    bool             won    = false; // today's is won: « Réussi ! Revenez demain »
};

// What the missions' screen shows, given by the app from the save
// (progress::current_missions, challenge_of: the view does not know them).
struct MissionsFrame {
    // The missions' book is read (assets/progress/missions.json): before,
    // or should it be missing, the screen shows its title and « Retour »
    // alone.
    bool                                   ready          = false;
    u32                                    series         = 1;
    u32                                    multiplier     = 1;  // now
    u32                                    cap            = 30; // the multiplier's
    u64                                    coins_past_cap = 0;  // a series done at the cap
    std::array<MissionLine, kMissionSlots> missions{};
    MissionsChallenge                      challenge{};
};

// The screen's layout and motion as the gallery's mock-up draws them
// (drawMissions in tools/gallery/menus.js, compose in interface.js): what is
// not a charter value. Lengths in charter points (× the layout scale).
struct MissionsTuning {
    // On a wide screen, the missions' column on the left, the challenge's
    // and the buttons on the right: their centres, shares of the safe width.
    f32 landscape_left  = 0.27f;
    f32 landscape_right = 0.73f;
    // The title's centre under the top (× its size, after a margin), the
    // panels under it (× the title's size).
    f32 title_line  = 0.55f;
    f32 panel_below = 0.75f;
    // Upright, the panels squeezed to fit above the buttons: this far above
    // them, the challenge's panel taken as this high; the rows squeezed to
    // this share at most. On a wide screen, the missions' panel leaves this
    // much under it.
    f32 button_gap     = 12.0f;
    f32 challenge_room = 175.0f;
    f32 least          = 0.7f;
    f32 wide_room      = 80.0f;
    // Squeezed, the rows' text shrinks with them, to this share at most;
    // the header with them (× this).
    f32 least_text    = 0.8f;
    f32 header_shrink = 1.1f;
    // The header's line and the challenge's: raised this much from their
    // middles; the challenge's gaps (date to goal, goal to reward), the
    // space between the reward's coin and its number, around them.
    f32 header_raise   = 4.0f;
    f32 date_gap       = 6.0f;
    f32 reward_gap     = 10.0f;
    f32 coin_gap       = 6.0f;
    f32 reward_room    = 20.0f;
    f32 action_padding = 20.0f; // « Jouer le défi »'s text inside its button
    // It arrives a little after the title has left; « Jouer le défi » throws
    // it down this far without fading (the title's « Touchez pour jouer »).
    f32 enter      = 0.1f;
    f32 throw_away = 420.0f;
    // Points around a button that still press it (HudTuning::touch_slop).
    f32 touch_slop = 6.0f;
};

// Where the missions' screen's parts are, in points, at rest.
struct MissionsLayout {
    f32                             scale = 1.0f;
    bool                            wide  = false;
    Vec2                            title{}; // the centre of « Missions »'s capitals
    f32                             title_size = 0.0f;
    Rect                            missions{};         // the series' panel
    f32                             header_y    = 0.0f; // « Série N », « ★ ×M »
    f32                             header_size = 0.0f;
    std::array<Rect, kMissionSlots> rows{};
    f32                             row_text = 0.0f;     // their text's size
    f32                             count_w  = 0.0f;     // their counts' column
    Vec2                            hint{};              // « Les trois finies : ×5 »'s centre
    Rect                            challenge{};         // the daily challenge's panel
    usize                           challenge_lines = 0; // its goal's, two at most
    Rect                            back{};              // « Retour »
    Rect                            back_touch{};
    Rect                            play{}; // « Jouer le défi »
    Rect                            play_touch{};
};

// The missions' screen (C31 T4; the gallery's validated mock-up,
// drawMissions), opened by the title's « Missions » over the waiting game:
// the title, the series' panel (« Série N », « ★ ×M », the three missions,
// each a star lit once done, its text, its bar and count, then what the
// series gives: « Les trois finies : ×5 », or coins at the cap), the daily
// challenge's (« Défi du jour », the day, its goal, its coins, « Une fois
// par jour » or « Réussi ! Revenez demain »), then « Retour » and « Jouer
// le défi ». Upright, a column, the rows squeezed on a small screen; on a
// wide screen, the missions on the left, the challenge and the buttons on
// the right. It follows view::Flow: it arrives on Missions, leaves for the
// title, and is thrown down by « Jouer le défi » (Departure). Built into its
// own ui::Batch each frame; never allocates.
//
//     const view::ScreenInput touch = missions.feed(event);   // Back, Challenge
//     missions.update(flow.screen(), flow.previous(), frame, dt);
//     missions.build(screen);
class MissionsScreen {
public:
    explicit MissionsScreen(ui::Font font, const MissionsTuning& tuning = {});

    // An input event, through the buttons of the last frame built.
    [[nodiscard]] ScreenInput feed(const input::Event& event) noexcept;

    // The screens and what it shows this frame (its texts kept until the
    // next update); `dt` (s, real time) moves the transitions.
    void update(GameScreen screen, GameScreen previous, const MissionsFrame& frame,
                f32 dt) noexcept;

    // Lays the screen out and fills the batch (empty unless it is up or
    // leaving).
    void build(const ui::Screen& screen) noexcept;

    [[nodiscard]] const ui::Batch&      batch() const noexcept { return batch_; }
    [[nodiscard]] const MissionsLayout& layout() const noexcept { return layout_; }
    // Texts as shown.
    [[nodiscard]] std::string_view series_text() const noexcept { return series_.view(); }
    [[nodiscard]] std::string_view hint_text() const noexcept { return hint_.view(); }
    [[nodiscard]] std::string_view day_text() const noexcept { return day_.view(); }

private:
    [[nodiscard]] MissionsLayout layout_on(const ui::Screen& screen) const noexcept;
    // The series' panel, its top's centre at `top_centre`, its rows
    // squeezed by `k`; the challenge's; the buttons, their row's centre.
    void place_missions(MissionsLayout& layout, Vec2 top_centre, f32 width, f32 k) const noexcept;
    void place_challenge(MissionsLayout& layout, Vec2 top_centre, f32 width) const noexcept;
    void place_buttons(MissionsLayout& layout, Vec2 center) const noexcept;
    void draw(const Presence& look, bool touchable) noexcept;
    void draw_missions(f32 dy, f32 alpha) noexcept;
    void draw_challenge(f32 dy, f32 alpha) noexcept;
    void draw_buttons(f32 dy, f32 alpha, bool touchable) noexcept;

    ui::Font       font_;
    MissionsTuning tuning_;
    ScreenClock    clock_;
    MissionsFrame  frame_;

    TextLine series_;     // « Série 4 »
    TextLine multiplier_; // « ×4 »
    TextLine hint_;       // « Les trois finies : ×5 »
    TextLine day_;        // « Samedi 19 décembre »
    TextLine reward_;     // « 250 »

    MissionsLayout layout_;
    ui::Batch      batch_;
    ui::Buttons    buttons_;
};

} // namespace g2t::view
