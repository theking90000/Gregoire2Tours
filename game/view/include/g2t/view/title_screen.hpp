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

#include <optional>
#include <span>
#include <string_view>

namespace g2t::view {

// The ribbon under the logo: a fixed text, asked by the user (decision 19).
inline constexpr std::string_view kRibbonText = "C++ Édition";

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
    // A square button's label may overhang it by this share of the gap.
    f32 label_room = 0.85f;
    // « Touchez pour jouer » swells this much under the finger.
    f32 tap_press = 1.12f;
    // Points around a button that still press it (HudTuning::touch_slop).
    f32 touch_slop = 6.0f;

    // The arrival (decision 11): when each part pops in, and from how far.
    f32 logo_enter  = 0.05f;
    f32 row_enter   = 0.1f;
    f32 tap_enter   = 0.15f;
    f32 enter_slide = 80.0f; // the logo's and the row's (the text: the charter's slide)
    // The « go » (decision 20): everything thrown off the screen at once,
    // the logo up, the rest down, without fading.
    f32 logo_throw = 520.0f;
    f32 tap_throw  = 420.0f;
    f32 row_throw  = 260.0f;
};

// Where the title screen's parts are on a screen, in points, at rest.
struct TitleLayout {
    f32  scale = 1.0f;
    Rect top_bar{};       // kept free: the settings, best score and coins of C14, C17
    Rect logo{};          // its lines, before the tilt
    Rect ribbon{};        // before the tilt
    Rect tap{};           // « Touchez pour jouer », before the tilt and the pulse
    Rect credits{};       // the « Crédits » button
    Rect credits_touch{}; // its touchable zone
};

// What an input event did to the title screen.
struct TitleInput {
    // The event belongs to a button: not for sim::Controls.
    bool claimed = false;
    // A button was pressed: what it asks of the screens.
    std::optional<FlowIntent> intent;
};

// The title screen (C13 T4, decisions 19 and 20), over the living scene:
// the logo « Grégoire / 2Tours » in its gradient, tilted, with its relief,
// the ribbon « C++ Édition », « Touchez pour jouer » pulsing, and the row
// of square buttons (« Crédits » today). A touch anywhere else starts the
// game: it is not the screen's, it goes on to the controls (a tap is the
// screens' main intent). The top bar's place is kept (its values come with
// C14, C17, C20: nothing is shown rather than samples). It follows
// view::Flow: it arrives on the title, is thrown off on the departure,
// leaves for the credits. Built into its own ui::Batch each frame; never
// allocates once built.
//
//     const view::TitleInput touch = title.feed(event);   // before the HUD
//     if (touch.intent) { obey(flow.feed(*touch.intent)); }
//     ...
//     title.update(flow.screen(), flow.previous(), dt);
//     title.build(screen);
class TitleScreen {
public:
    explicit TitleScreen(ui::Font font, const TitleTuning& tuning = {});

    // An input event, through the buttons of the last frame built.
    [[nodiscard]] TitleInput feed(const input::Event& event) noexcept;

    // The screens this frame; `dt` (s, real time) moves the transitions.
    void update(GameScreen screen, GameScreen previous, f32 dt) noexcept;

    // Lays the screen out and fills the batch (empty when the title is
    // neither up nor leaving).
    void build(const ui::Screen& screen) noexcept;

    [[nodiscard]] const ui::Batch&   batch() const noexcept { return batch_; }
    [[nodiscard]] const TitleLayout& layout() const noexcept { return layout_; }

private:
    // How present each part is this frame.
    struct Looks {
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
    void              draw_credits(const Presence& look) noexcept;
    // A title's parts on one baseline from `x`: the relief, then the
    // letters in their gradient (MenuStyle::Title).
    struct Part {
        std::string_view text;
        f32              size   = 0.0f;
        u32              top    = 0;
        u32              bottom = 0;
    };
    void title(std::span<const Part> parts, f32 x, f32 baseline, f32 alpha) noexcept;
    // Text whose capitals are centred on `center`.
    void line(std::string_view text, Vec2 center, const ui::TextStyle& style, f32 alpha) noexcept;

    ui::Font    font_;
    TitleTuning tuning_;

    GameScreen screen_   = GameScreen::Title;
    GameScreen previous_ = GameScreen::Title;
    bool       updated_  = false;
    f32        time_     = 0.0f; // s on this screen, as this one has seen it
    f32        pulse_    = 0.0f; // « Touchez pour jouer »'s clock
    // A finger (or the mouse) down on the title, off its buttons: it will
    // start the game as it lifts.
    std::optional<input::PointerId> tapping_;

    TitleLayout layout_;
    ui::Batch   batch_;
    ui::Buttons buttons_;
};

} // namespace g2t::view
