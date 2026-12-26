#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/buttons.hpp>
#include <g2t/ui/font.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/celebration.hpp>
#include <g2t/view/debug_overlay.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/title_camera.hpp>
#include <g2t/view/ui_bricks.hpp>

#include <optional>
#include <span>
#include <string_view>

namespace g2t::view {

// The ribbon under the logo: a fixed text, asked by the user (decision 19).
inline constexpr std::string_view kRibbonText = "C++ Édition";

// What the title's top bar shows (C14 decision 7), given by the app from
// the save (progress::Standing: the view does not know it): 0 and 0 before
// any game.
struct TitleFrame {
    u64 best  = 0; // the record, in points
    u64 coins = 0; // the balance
    // The score's permanent multiplier (C31), « ×N » on « Missions »'s
    // corner; 0: none (the missions not read).
    u32  multiplier = 0;
    bool online     = false;
};

// The title screen's layout and motion as the gallery's mock-up draws them
// (drawTitle and compose in tools/gallery/menus.js, interface.js): the
// numbers of its layout that are not charter values. Lengths in charter
// points (× the layout scale), times in seconds.
struct TitleTuning {
    // On a wide screen, the menu is a column on the left (its centre and
    // its width, shares of the safe area's width): the plane stands right
    // of it (TitleCameraSettings::landscape_shift). Upright, the column
    // takes the width, less the margins.
    f32 landscape_column_x     = 0.28f;
    f32 landscape_column_width = 0.5f;
    // The logo under the top bar's place, the ribbon under the logo.
    f32 logo_gap   = 18.0f;
    f32 ribbon_gap = 10.0f;
    // The room the logo may take: upright, a share of the safe height; on
    // a wide screen, down to « Touchez pour jouer », less the ribbon and
    // this. The tilt widens it: it fits in this share of the column.
    f32 portrait_logo_room = 0.3f;
    f32 ribbon_room        = 12.0f;
    f32 tilt_room          = 0.94f;
    // « Touchez pour jouer » swells this much under the finger.
    f32 tap_press = 1.12f;
    // Points around a button that still press it (HudTuning::touch_slop).
    f32 touch_slop = 6.0f;
    // « ×N » on « Missions »' top right corner (C31, the mock-up's
    // missionsBadge): a small pill this high, its text this size and this
    // much wider than it; out of the button by these shares of its width
    // and height.
    f32 badge_height  = 26.0f;
    f32 badge_size    = 18.0f;
    f32 badge_padding = 16.0f;
    f32 badge_out     = 0.7f;
    f32 badge_up      = 0.35f;

    // The arrival (decision 11): when each part pops in, and from how far.
    f32 bar_enter   = 0.0f; // the top bar: from above, the charter's slide
    f32 logo_enter  = 0.05f;
    f32 row_enter   = 0.1f;
    f32 tap_enter   = 0.15f;
    f32 enter_slide = 80.0f; // the logo's and the row's (the text: the charter's slide)
    // The « go » (decision 20): everything thrown off the screen at once,
    // the top bar and the logo up, the rest down, without fading.
    f32 bar_throw  = 140.0f;
    f32 logo_throw = 520.0f;
    f32 tap_throw  = 420.0f;
    f32 row_throw  = 260.0f;
    // Back from the shop (C15), it arrives this long after the screen
    // changed: near the end of the camera's glide from the hangar.
    f32 after_shop = 0.7f * static_cast<f32>(HangarCameraSettings{}.glide);
};

// Where the title screen's parts are on a screen, in points, at rest.
struct TitleLayout {
    f32  scale = 1.0f;
    Rect top_bar{};  // the settings' round button (C17), the best score and the coins (C14)
    Rect settings{}; // the round button, at the top bar's left
    Rect settings_touch{};
    Rect best{};          // the best score's pill, right of the settings
    Rect coins{};         // the coins' pill, at the top bar's right
    f32  number_size = 0; // their numbers' (smaller when both do not fit)
    Rect logo{};          // its lines, before the tilt
    Rect ribbon{};        // before the tilt
    Rect tap{};           // « Touchez pour jouer », before the tilt and the pulse
    Rect missions{};      // the « Missions » button (C31), left of « Hangar »
    Rect missions_touch{};
    Rect badge{};        // « ×N » on its corner (empty: none)
    Rect hangar{};       // the « Hangar » button: the shop (C15)
    Rect hangar_touch{}; // its touchable zone
    Rect news{};         // the « Nouveautés » button, right of it
    Rect news_touch{};   // its touchable zone
};

// What an input event did to the title screen.
using TitleInput = ScreenInput;

// The title screen (C13 T4, decisions 19 and 20), over the living scene:
// the logo « Grégoire / 2Tours » in its gradient, tilted, with its relief,
// the ribbon « C++ Édition », « Touchez pour jouer » pulsing, and the row
// of square buttons (« Missions » with the multiplier « ×N » on its corner,
// C31 T4; « Hangar », the shop, C15 T5; « Nouveautés »: decision
// 38 took « Crédits » away, C13 T5), and the top bar: the round button of the settings (a
// gear, C17 T7), the best score after a trophy, the coins at the right
// (C14 T3: the save's, TitleFrame; no « + »: the shop opens from
// « Hangar », C15 decision 6). A touch
// anywhere else starts the game: it is not the screen's, it goes on to the
// controls (a tap is the screens' main intent). It follows
// view::Flow: it arrives on the title, is thrown off on the departure,
// leaves for the news, the settings, the missions and the shop (as the camera glides to
// the hangar, C15), and comes back from the shop as the glide ends. Built into its own ui::Batch
// each frame; never allocates once built.
//
//     const view::TitleInput touch = title.feed(event);   // before the HUD
//     if (touch.intent) { obey(flow.feed(*touch.intent)); }
//     ...
//     title.update(flow.screen(), flow.previous(), {.best = …, .coins = …}, dt);
//     title.build(screen);
class TitleScreen {
public:
    explicit TitleScreen(ui::Font font, const TitleTuning& tuning = {});

    // An input event, through the buttons of the last frame built.
    [[nodiscard]] TitleInput feed(const input::Event& event) noexcept;

    // The screens and the top bar's values this frame; `dt` (s, real time)
    // moves the transitions.
    void update(GameScreen screen, GameScreen previous, const TitleFrame& frame, f32 dt) noexcept;

    // Lays the screen out and fills the batch (empty when the title is
    // neither up nor leaving).
    void build(const ui::Screen& screen) noexcept;

    [[nodiscard]] const ui::Batch&   batch() const noexcept { return batch_; }
    [[nodiscard]] const TitleLayout& layout() const noexcept { return layout_; }
    // The top bar's numbers as shown.
    [[nodiscard]] std::string_view best_text() const noexcept { return best_.view(); }
    [[nodiscard]] std::string_view coins_text() const noexcept { return coins_.view(); }
    [[nodiscard]] std::string_view badge_text() const noexcept { return badge_.view(); }
    // C37: back from a game that ended a series, « ×N » jumps to its new
    // number: the number before (none: no change shown), its sound.
    [[nodiscard]] std::optional<u32>   badge_change() const noexcept { return change_; }
    [[nodiscard]] std::span<const Cue> cues() const noexcept { return cues_.view(); }

private:
    // How present each part is this frame.
    struct Looks {
        Presence bar;
        Presence logo;
        Presence tap;
        Presence row;
    };

    [[nodiscard]] std::optional<Looks> looks(f32 scale) const noexcept;
    [[nodiscard]] TitleLayout          layout_on(const ui::Screen& screen) const noexcept;
    // The logo's size so that it fits `width` × `height`.
    [[nodiscard]] f32 logo_size(f32 size, f32 width, f32 height) const noexcept;
    [[nodiscard]] f32 logo_height(f32 size) const noexcept;
    void              draw_logo(f32 dy, f32 alpha) noexcept;
    void              draw_tap(const Presence& look) noexcept;
    void              draw_row(const Presence& look) noexcept;
    void              draw_badge(const Presence& look) noexcept;
    void              draw_settings(const Presence& look) noexcept;
    void              draw_numbers(const Presence& look) noexcept;
    // A title's parts on one baseline from `x`: the relief, then the
    // letters in their gradient (MenuStyle::Title).
    struct Part {
        std::string_view text;
        f32              size   = 0.0f;
        u32              top    = 0;
        u32              bottom = 0;
    };
    void        title(std::span<const Part> parts, f32 x, f32 baseline, f32 alpha) noexcept;
    ui::Font    font_;
    TitleTuning tuning_;

    ScreenClock clock_;
    f32         pulse_  = 0.0f; // « Touchez pour jouer »'s clock
    bool        online_ = false;
    TextLine    best_; // the top bar's numbers
    TextLine    coins_;
    TextLine    badge_; // « ×N » (empty: none)
    // C37: the multiplier as last seen; a rise seen off the title, waiting
    // for the title to come back from the end; the one shown changing.
    u32                multiplier_ = 0;
    std::optional<u32> pending_;
    std::optional<u32> change_;
    TextLine           before_; // « ×4 » sliding out
    Cues               cues_;
    SparkBudget        sparks_;
    // A finger (or the mouse) down on the title, off its buttons: it will
    // start the game as it lifts.
    std::optional<input::PointerId> tapping_;

    TitleLayout layout_;
    ui::Batch   batch_;
    ui::Buttons buttons_;
};

} // namespace g2t::view
