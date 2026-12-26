#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/buttons.hpp>
#include <g2t/ui/font.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/menu_style.hpp>
#include <g2t/view/quality.hpp>
#include <g2t/view/ui_bricks.hpp>

#include <array>
#include <optional>

namespace g2t::view {

// The settings' rows, top to bottom (C32 decision 11).
enum class SettingRow : u8 {
    Music,   // a slider
    Effects, // a slider
    Quality, // the selector « ‹ Auto › »
};
inline constexpr usize kSettingRows = 3;

// A volume's levels: 0 (off) to kTopLevel (the game's own volume).
inline constexpr u8 kTopLevel = static_cast<u8>(kMenuStyle.settings.slider.steps - 1);

// What the settings hold (C32): the volumes of the music and of the
// effects, 0 to kTopLevel; the graphics' quality.
struct SettingsValues {
    u8            music   = kTopLevel;
    u8            effects = kTopLevel;
    QualityChoice quality = QualityChoice::Auto;

    friend constexpr bool operator==(const SettingsValues&,
                                     const SettingsValues&) noexcept = default;
};

// The settings screen's layout, as the gallery's mock-up draws it
// (drawSettings in tools/gallery/menus.js, SETTINGS_LAYOUT): what is not a
// charter value (kMenuStyle.settings). Lengths in charter points (× the
// layout scale).
struct SettingsTuning {
    // On a wide screen, the column's centre (a share of the safe width):
    // the plane stands on its right.
    f32 landscape_column_x = 0.3f;
    // The panel's width: × the charter's panel width, upright and wide
    // (C32 choice 14: room for the controls beside the labels).
    f32 width      = 1.2f;
    f32 wide_width = 1.15f;
    // The labels' column: at most this share of the panel's inside (they
    // shrink to it).
    f32 label_share = 0.45f;
    // The title's centre under the top (× its size, after a margin), the
    // panel under it (× the title's size), « Crédits » and « Retour » under
    // the panel.
    f32 title_line   = 0.55f;
    f32 panel_below  = 0.75f;
    f32 button_below = 16.0f;
    // The arrival comes a little after the title has left (the mock-up's).
    f32 enter = 0.1f;
    // Points around a button that still press it (HudTuning::touch_slop).
    f32 touch_slop = 6.0f;
};

// Where the settings screen's parts are, in points, at rest.
struct SettingsLayout {
    f32                            scale = 1.0f;
    Vec2                           title{}; // the centre of « Réglages »'s capitals
    f32                            title_size = 0.0f;
    Rect                           panel{};
    f32                            label_width = 0.0f; // the labels' column
    std::array<Rect, kSettingRows> rows{};
    std::array<Rect, kSettingRows> tracks{};  // each control's track
    std::array<Rect, kSettingRows> touches{}; // a slider: its track and around it, never the label
    // A slider's knob centre at its first and last notches (x).
    std::array<Vec2, kSettingRows> notches{};
    Rect                           previous{}; // the selector's arrows
    Rect                           next{};
    Rect                           account{};
    Rect                           account_touch{};
    Rect                           credits{}; // « Crédits »
    Rect                           credits_touch{};
    Rect                           back{}; // « Retour »
    Rect                           back_touch{};
};

// What an input event did to the settings screen.
struct SettingsInput {
    bool                      claimed = false;
    std::optional<FlowIntent> intent;  // « Retour », « Crédits »
    std::optional<SettingRow> changed; // a value changed: values()
    // The effects' slider was let go, or stepped by a key: a short sound
    // at its level lets the player hear it (C32 decision 9).
    bool trial = false;
};

// The settings (C17 T7; C32), opened by the title's round button, over the
// waiting game: the title « Réglages », a panel of rows, a label in a
// column on the left and its control on the right: « Musique » and
// « Effets » are sliders of six notches (0 off to 5; a touch on the track
// picks the nearest notch, a drag holds the knob under the finger and
// changes the level as it passes the notches, let go it slides to its
// notch); « Graphismes » is the selector « ‹ Auto › » (Auto, Haut, Moyen,
// Bas: a touch on the right arrow or anywhere else on the row goes
// forward, on the left arrow back, round; the value slides to its place,
// view::QualityPolicy applies it). Under the panel, « Crédits » (their own
// screen, CreditsScreen), « Compte » when connected builds can sign,
// and « Retour » (or Escape, Space, Enter). The keyboard: up and down pick
// a row (shown in yellow once a key is used), left and right change it.
// Upright, a centred column; on a wide screen a column on the left, the
// plane on the right, tighter rows. The values start as set_values()
// gives them (as the save kept them, C14); the app reads values() and
// hands them to the sound and the save. Never allocates once built.
//
//     settings.set_values(saved);                  // at start
//     const view::SettingsInput touch = settings.feed(event);
//     settings.update(flow.screen(), flow.previous(), dt);
//     settings.build(screen);
//     sound.set_music_level(settings.values().music);
class SettingsScreen {
public:
    explicit SettingsScreen(ui::Font font, const SettingsTuning& tuning = {});

    // The values, at once (their knobs too): as the save kept them.
    void                         set_values(const SettingsValues& values) noexcept;
    [[nodiscard]] SettingsValues values() const noexcept { return values_; }

    // An input event: a slider, a key, « Crédits », « Retour ».
    [[nodiscard]] SettingsInput feed(const input::Event& event) noexcept;

    // The screens this frame; `dt` (s, real time) moves the transitions and
    // the knobs.
    void update(GameScreen screen, GameScreen previous, f32 dt) noexcept;

    // Lays the screen out and fills the batch (empty unless the settings
    // are up or leaving).
    void build(const ui::Screen& screen, bool account = false) noexcept;

    [[nodiscard]] const ui::Batch&      batch() const noexcept { return batch_; }
    [[nodiscard]] const SettingsLayout& layout() const noexcept { return layout_; }
    // A slider's knob, 0 to kTopLevel, between two while it slides or
    // follows a finger.
    [[nodiscard]] f32 knob(SettingRow row) const noexcept;
    // The row the keys change.
    [[nodiscard]] SettingRow chosen() const noexcept { return chosen_; }

private:
    // A finger (or the mouse) on a slider.
    struct Drag {
        SettingRow         row     = SettingRow::Music;
        input::PointerKind kind    = input::PointerKind::Touch;
        input::PointerId   pointer = 0;
        f32                level   = 0.0f; // under the finger, between two notches
        bool               moved   = false;
    };

    [[nodiscard]] SettingsLayout layout_on(const ui::Screen& screen) const noexcept;
    [[nodiscard]] u8&            level(SettingRow row) noexcept;
    [[nodiscard]] u8             level(SettingRow row) const noexcept;
    // The level under `points` on a slider's track, between two notches.
    [[nodiscard]] f32 along(SettingRow row, Vec2 points) const noexcept;
    // Sets a slider's level, its knob sliding on from `from`; true when it changed.
    bool          set_level(SettingRow row, u8 value, f32 from) noexcept;
    SettingsInput feed_slider(const input::Event& event) noexcept;
    SettingsInput feed_key(const input::Event& event) noexcept;
    void          draw(const Presence& look, bool touchable) noexcept;
    void          draw_slider(const Rect& track, f32 knob, bool held, f32 alpha) noexcept;
    void          draw_selector(const Rect& track, i32 held, f32 alpha) noexcept;
    void          draw_knob(Vec2 center, f32 size, f32 alpha) noexcept;
    // The quality one step forward (1) or back (-1), round; its value slides.
    void step_quality(i32 step) noexcept;

    ui::Font       font_;
    SettingsTuning tuning_;
    ScreenClock    clock_;

    SettingsValues                values_;
    std::array<f32, kSettingRows> from_{}; // each knob's place when its level changed
    std::array<f32, kSettingRows> slid_{}; // s since then
    std::optional<Drag>           drag_;
    SettingRow                    chosen_       = SettingRow::Music;
    bool                          keyed_        = false; // a key was used on this visit
    QualityChoice                 quality_from_ = QualityChoice::Auto; // the value leaving
    i32                           quality_dir_  = 1;
    f32                           quality_time_ = 1e9f; // s since it changed
    Vec2                          size_{};              // the screen's, in points, for the touches

    bool           account_ = false;
    SettingsLayout layout_;
    ui::Batch      batch_;
    ui::Buttons    buttons_;
};

} // namespace g2t::view
