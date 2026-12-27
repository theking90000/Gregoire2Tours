#pragma once

#include <g2t/anim/tween.hpp>
#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/sim/command.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/buttons.hpp>
#include <g2t/ui/font.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/celebration.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/ui_bricks.hpp>
#include <g2t/view/ui_style.hpp>
#include <g2t/world/power_ups.hpp>

#include <array>
#include <optional>
#include <span>
#include <string_view>

namespace g2t::view {

// The countdown in flight and the same badge, full, in the hangar (C43).
// Only the disc pulses in the last seconds. The symbol follows the HUD.
void power_up_badge(ui::Batch& batch, const ui::Font& font, world::PowerUp power_up,
                    const Rect& rect, f32 share, f32 alpha, f32 pulse = 1.0f) noexcept;
void carpet_badge(ui::Batch& batch, const Rect& rect, f32 share, f32 alpha) noexcept;

// A single first-flight gesture, animated even while the world waits.
struct FlightHint {
    std::optional<sim::Command> move;
    bool                        touch = false;
};

// The two slots keep their positions after either purchase (C47).
struct FlightOffer {
    world::PowerUp power_up = world::PowerUp::Double;
    u32            price    = 0; // zero hides the slot
    bool           enabled  = false;
};

struct FlightOffers {
    f32                        left = 0.0f;
    std::array<FlightOffer, 2> slots{};
};

// What the HUD shows of the game, given by the app each frame (the view
// does not know the rules).
struct HudFrame {
    f64 score      = 0.0;
    f32 multiplier = 1.0f;
    u32 coins      = 0;
    // Under the pause menu (C13 T5): the HUD stays under its veil, its
    // pause button not touchable.
    bool paused = false;
    // How present the HUD is (C13 T4, hud_presence): its opacity, and how
    // far it is moved down, in charter points (× the layout scale).
    Presence presence{};
    // The power-ups (C25): the seconds each has left (0: it does not act),
    // and its full duration, in world::PowerUp's order.
    std::array<f32, world::kPowerUpCount> power_ups{};
    std::array<f32, world::kPowerUpCount> durations{};
    // The record passed in flight (C37): the best score before this game
    // (0: none, the very first game, nothing announced), which game it is,
    // and whether it is frozen (pause, countdown: the celebration waits).
    u64          record = 0;
    u32          game   = 0;
    bool         held   = false;
    FlightHint   hint{};
    FlightOffers offers{};
    // The active board alone. Hidden while soaring.
    f32 carpet_left     = 0.0f;
    f32 carpet_duration = 0.0f;
};

// The HUD's behaviour that is not the charter's look (T5 tunes them).
struct HudTuning {
    // How fast the shown score catches up with the game's (s): it rolls
    // instead of jumping (decision 8); a drop (a new game) is shown at once.
    f32 score_half_life = 0.06f;
    // Points around the pause button that still press it: a thumb aims
    // roughly, and the corner beyond it is the game's.
    f32 touch_slop = 6.0f;
    // How far above its place the HUD starts its drop at the lift-off (C13
    // T4, the gallery's), in charter points.
    f32 drop = 70.0f;
    // The multiplier (« ×N ») beats while the x2 acts (C25 T7, the user's wish of
    // 2026-12-14: as « Touchez pour jouer »), the beat brought in and out
    // with this half-life (s): it settles back to its size, never a jump.
    f32 double_half_life = 0.1f;
};

// Where the HUD's elements are on a screen, in points.
struct HudLayout {
    static constexpr usize kPowerUpSlots = kUiStyle.power_ups.slots;

    f32  scale = 1.0f;
    Rect score{};       // the pill, top right
    Rect coins{};       // the pill under it
    Rect pause{};       // the button, top left
    Rect pause_touch{}; // its touchable zone
    Rect carpet{};      // beside the first power-up, clear of the score
    Rect carpet_label{};
    // The power-ups' gauges under the pause button (C25): those acting,
    // from the first slot, in world::PowerUp's order.
    std::array<Rect, kPowerUpSlots> power_ups{};
    std::array<Rect, 2>             offers{};
};

// What an input event did to the HUD.
struct HudInput {
    // The event belongs to the HUD's buttons: not for sim::Controls.
    bool claimed = false;
    // The pause button was pressed.
    std::optional<sim::Command> command;
    // Never claims a contact: a release still needs a tap from Controls.
    std::optional<world::PowerUp> offer;
    // A contact begun on the HUD (including disabled offers) may still swipe.
    bool on_hud = false;
};

// The game's HUD (C12): the score with its multiplier, the coins, the pause
// button (decisions 2, 8, 9; C12's simple pause gave way to the pause menu
// of C13, view::PauseScreen), laid out on the safe
// area at the interface's scale, built into one ui::Batch a frame. It owns
// the font it lays text out with (ui::Renderer holds its atlas). Never
// allocates once built.
//
//     const view::HudInput touch = hud.feed(event);       // before the controls
//     if (!touch.claimed) { command = controls.feed(event, game.paused()); }
//     ...
//     hud.update(frame, dt);
//     hud.build(screen);
//     renderer.draw(hud.batch(), screen.size);
class Hud {
public:
    explicit Hud(ui::Font font, const HudTuning& tuning = {});

    // An input event, through the buttons of the last frame built.
    [[nodiscard]] HudInput feed(const input::Event& event) noexcept;

    // The game's state this frame; `dt` (s) moves the animations.
    void update(const HudFrame& frame, f32 dt) noexcept;

    // Lays the HUD out on `screen` and fills the batch.
    void build(const ui::Screen& screen) noexcept;

    [[nodiscard]] const ui::Batch& batch() const noexcept { return batch_; }
    [[nodiscard]] const HudLayout& layout() const noexcept { return layout_; }
    // The score as shown, rolling towards the game's.
    [[nodiscard]] std::string_view score_text() const noexcept { return score_.view(); }
    // The record passed this game (C37): seconds since (none: not passed).
    [[nodiscard]] std::optional<f32> record_since() const noexcept { return record_since_; }
    // The sounds asked for by the last update (C37: the record passed).
    [[nodiscard]] std::span<const Cue> cues() const noexcept { return cues_.view(); }

private:
    // A brief swelling (UiStyle::Bump), restarted by kick().
    struct Bump {
        anim::Tween<f32> time;

        void              kick() noexcept { time.elapsed = 0.0f; }
        [[nodiscard]] f32 scale(f32 amount) const noexcept;
    };
    // A text formatted without allocating. Holds its length, not a view of
    // itself, so that the HUD stays copyable.
    template <usize N>
    struct ShortText {
        std::array<char, N> chars{};
        usize               size = 0;

        [[nodiscard]] std::string_view view() const noexcept { return {chars.data(), size}; }
    };

    [[nodiscard]] HudLayout layout_on(const ui::Screen& screen) const noexcept;
    void                    draw_hint(const ui::Screen& screen, const FlightHint& hint) noexcept;
    f32                     hint_time_ = 0.0f;
    void                    draw_score(const ui::Screen& screen) noexcept;
    void                    draw_coins(const ui::Screen& screen) noexcept;
    void                    draw_record(const ui::Screen& screen) noexcept;
    [[nodiscard]] f32       score_swell() const noexcept; // its scale (C37)
    void                    draw_pause_button(const ui::Screen& screen) noexcept;
    void draw_power_ups(const ui::Screen& screen, const HudFrame& frame) noexcept;
    void draw_carpet(const HudFrame& frame) noexcept;
    void draw_offers(const ui::Screen& screen, const FlightOffers& offers) noexcept;
    void draw_power_up(world::PowerUp power_up, const Rect& rect, f32 left, f32 full) noexcept;
    // Text whose capitals are centred on `center_y`, from `x` (or ending at
    // `x` when `end`).
    void line(std::string_view text, f32 x, f32 center_y, const ui::TextStyle& style,
              bool end) noexcept;

    ui::Font  font_;
    HudTuning tuning_;

    std::optional<HudFrame> frame_; // none before the first update
    f64                     shown_score_ = 0.0;
    Bump                    multiplier_bump_;
    Bump                    coin_bump_;
    // The multiplier's beat under the x2 (C25 T7): its clock, how much of it
    // shows (0 to 1).
    f32 double_clock_ = 0.0f;
    f32 double_beat_  = 0.0f;
    f32 alpha_        = 1.0f; // its presence's opacity, this frame
    // The record passed (C37): once a game, the score swells and stays gold.
    std::optional<f32> record_since_;
    Cues               cues_;
    SparkBudget        sparks_;

    ShortText<24> score_;
    ShortText<16> multiplier_;
    ShortText<16> coins_;

    HudLayout   layout_;
    ui::Batch   batch_;
    ui::Buttons buttons_;
    ui::Buttons tap_zones_;
};

// The HUD's presence on `screen`, `time` seconds into it (C13 T4, T5,
// decision 11): hidden under the title and the news; on the departure, it
// drops in from above as the wheels leave the runway (`lift_off` seconds
// into the take-off, `takeoff` so far; kMenuStyle.transition.hud); at the
// end of the game it leaves upwards, fading (kMenuStyle.transition.leave);
// there on the other screens (under the pause menu's veil).
[[nodiscard]] Presence hud_presence(GameScreen screen, f32 time, std::optional<Seconds> takeoff,
                                    Seconds lift_off, const HudTuning& tuning = {}) noexcept;

} // namespace g2t::view
