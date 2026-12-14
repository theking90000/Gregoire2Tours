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

#include <array>
#include <optional>
#include <string>
#include <string_view>

namespace g2t::view {

// The settings' two switches (C17 decision 3).
enum class SoundSwitch : u8 {
    Music,
    Effects,
};
inline constexpr usize kSoundSwitches = 2;

// Both switches: on, off.
struct SoundSwitches {
    bool music   = true;
    bool effects = true;

    friend constexpr bool operator==(const SoundSwitches&, const SoundSwitches&) noexcept = default;
};

// The settings screen's layout, as the gallery's mock-up draws it
// (drawSettings in tools/gallery/menus.js): what is not a charter value
// (kMenuStyle.settings). Lengths in charter points (× the layout scale).
struct SettingsTuning {
    // On a wide screen, the column's centre (a share of the safe width):
    // the plane stands on its right.
    f32 landscape_column_x = 0.3f;
    // The panels' width: × the charter's panel width, upright and wide.
    f32 width      = 1.1f;
    f32 wide_width = 1.05f;
    // The title's centre under the top (× its size, after a margin), the
    // switches' panel under it (× the title's size).
    f32 title_line   = 0.55f;
    f32 panel_below  = 0.75f;
    f32 button_below = 16.0f; // upright, « Retour » under the credits
    // The credits' height at most (points): on a tall screen the panel
    // stops there.
    f32          max_list = 560.0f;
    ScrollTuning scroll{};
    // The arrival comes a little after the title has left (the mock-up's).
    f32 enter = 0.1f;
    // Points around a button that still press it (HudTuning::touch_slop).
    f32 touch_slop = 6.0f;
};

// Where the settings screen's parts are, in points, at rest.
struct SettingsLayout {
    f32                              scale = 1.0f;
    Vec2                             title{}; // the centre of « Réglages »'s capitals
    f32                              title_size = 0.0f;
    Rect                             switches{}; // their panel
    std::array<Rect, kSoundSwitches> rows{};     // a row each, all of it touchable
    std::array<Rect, kSoundSwitches> tracks{};
    Rect                             credits{}; // their panel
    Rect                             list{};    // inside its padding: where the lines scroll
    Rect                             back{};    // « Retour »
    Rect                             back_touch{};
};

// What an input event did to the settings screen.
struct SettingsInput {
    bool                       claimed = false;
    std::optional<FlowIntent>  intent;  // « Retour »
    std::optional<SoundSwitch> flipped; // a switch touched: its new state is switches()
};

// The settings (C17 T7, the mock-up of T6), opened by the title's round
// button, over the waiting game: the title « Réglages », a panel with two
// rows, « Musique » and « Effets », each with its switch (touched anywhere
// on the row, the knob slides over kMenuStyle.settings.toggle.slide, the
// track's colour blends from night blue to green), the credits in their own
// panel under them (the font, the models, the music and where it comes
// from, the sound effects, the libraries; scrolled like the news), and
// « Retour » (or Escape, Space, Enter). Upright, a centred column; on a
// wide screen a column on the left, the plane on the right, tighter. The
// switches start as set_switches() gives them (all on until C14 keeps
// them); the app reads switches() and hands them to the sound. Never
// allocates once built.
//
//     settings.set_switches(saved);                 // at start (C14)
//     const view::SettingsInput touch = settings.feed(event);
//     settings.update(flow.screen(), flow.previous(), dt);
//     settings.build(screen);
//     sound.set_music_on(settings.switches().music);
class SettingsScreen {
public:
    // `version`: the game's (« 0.16.0 »), none when empty.
    SettingsScreen(ui::Font font, std::string_view version, const SettingsTuning& tuning = {});

    // The switches, at once (their knobs too): the values kept by C14.
    void                        set_switches(const SoundSwitches& switches) noexcept;
    [[nodiscard]] SoundSwitches switches() const noexcept { return switches_; }

    // An input event: a row, « Retour », a drag on the credits, the wheel.
    [[nodiscard]] SettingsInput feed(const input::Event& event) noexcept;

    // The screens this frame; `dt` (s, real time) moves the transitions,
    // the knobs and the scrolling.
    void update(GameScreen screen, GameScreen previous, f32 dt) noexcept;

    // Lays the screen out and fills the batch (empty unless the settings
    // are up or leaving).
    void build(const ui::Screen& screen) noexcept;

    [[nodiscard]] const ui::Batch&      batch() const noexcept { return batch_; }
    [[nodiscard]] const SettingsLayout& layout() const noexcept { return layout_; }
    // A switch's knob, 0 (off) to 1 (on), sliding.
    [[nodiscard]] f32 knob(SoundSwitch which) const noexcept;
    // How far the credits are scrolled (points), and how far they can be.
    [[nodiscard]] f32 scroll() const noexcept { return scroll_.shown(); }
    [[nodiscard]] f32 range() const noexcept { return scroll_.range(); }

private:
    [[nodiscard]] SettingsLayout layout_on(const ui::Screen& screen) const noexcept;
    void                         draw(const Presence& look, bool touchable) noexcept;
    void draw_switch(const Rect& track, f32 knob, bool held, f32 alpha) noexcept;
    void draw_credits(f32 dy, f32 alpha) noexcept;

    ui::Font       font_;
    std::string    version_; // « Version 0.16.0 », empty without one
    SettingsTuning tuning_;
    ScreenClock    clock_;

    SoundSwitches                   switches_;
    std::array<f32, kSoundSwitches> from_{};       // each knob's place when its switch flipped
    std::array<f32, kSoundSwitches> slid_{};       // s since then
    f32                             total_ = 0.0f; // the credits' height at scale 1
    ListScroll                      scroll_;
    Vec2                            size_{}; // the screen's, in points, for the touches

    SettingsLayout layout_;
    ui::Batch      batch_;
    ui::Buttons    buttons_;
};

} // namespace g2t::view
