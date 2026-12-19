#pragma once

#include <g2t/core/calendar.hpp>
#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/font.hpp>
#include <g2t/view/debug_overlay.hpp>
#include <g2t/view/menu_style.hpp>

#include <array>
#include <span>
#include <string_view>

namespace g2t::view {

// The missions' bricks (C31), shared by their screen, the pause's panel,
// the end's lines and the banner in flight: the gallery's mock-up's
// missionStar, progressBar, missionRow (tools/gallery/menus.js), in the
// charter's kMenuStyle.missions. The view never reads the progression: the
// app gives each mission as a MissionLine.

// A mission as the screens show it, made by the app from the progression
// (progress::Task, MissionRun). Its text must outlive the frame.
struct MissionLine {
    std::string_view text;             // « Ramassez 30 pièces en une partie »
    u64              value    = 0;     // where it is, at most `goal`
    u64              goal     = 1;     // never 0
    bool             distance = false; // metres: « 1,8 / 3 km »
    bool             done     = false;
};

inline constexpr usize kMissionSlots = 3; // a series' missions (progress::kSeriesSize)

// A mission's text kept by a screen (the banner, the pause, the end): the
// app's may change as a game is recorded (the next series). Cut, on a
// character, past its room. Never allocates.
struct MissionText {
    static constexpr usize kSize = 120;

    std::array<char, kSize> chars{};
    usize                   size = 0;

    [[nodiscard]] static MissionText of(std::string_view text) noexcept;
    [[nodiscard]] std::string_view   view() const noexcept { return {chars.data(), size}; }
};

// The share of its bar: 1 once done.
[[nodiscard]] f32 share_of(const MissionLine& line) noexcept;

// Where a mission is, as its bar's count says it (the mock-up's
// countText): « 45 / 70 », « 1 500 / 2 000 », « 450 / 800 m », « 1,8 / 3 km »
// (kilometres from a goal of 1 km, one decimal, « ,0 » dropped).
[[nodiscard]] TextLine count_text(const MissionLine& line) noexcept;

// « Samedi 19 décembre », « Lundi 1er mars » (the mock-up's dayText).
[[nodiscard]] TextLine day_text(const Day& day) noexcept;

// The score's star (kUiStyle.score.star), lit, or dim in the settings'
// track's colours (a mission not done yet).
void mission_star(ui::Batch& batch, Vec2 center, f32 size, bool lit, f32 alpha, f32 scale) noexcept;

// A bar `share` full (0 to 1): the settings' track, lit with the buttons'
// green up to its share (at least a round end once begun).
void progress_bar(ui::Batch& batch, const Rect& bar, f32 share, f32 alpha, f32 scale) noexcept;

// How a mission's row is drawn (the mock-up's missionRow's options).
struct MissionRowLook {
    f32  text_size = 0.0f;  // its text's, scaled
    f32  count_w   = 0.0f;  // the counts' column, the same for the rows of a panel
    bool one_line  = false; // the text on one line, shrunk to fit (the pause)
    bool coin      = false; // our coin instead of the star (the daily challenge)
    f32  bar_gap   = kMenuStyle.missions.bar.gap; // between the text and the bar (× the scale)
};

// A mission's row in `rect`: its star, its text (on two lines at most,
// shrunk if it still does not fit), its bar and its count (or « Fait ! »
// in the buttons' green).
void mission_row(ui::Batch& batch, const ui::Font& font, const Rect& rect, const MissionLine& line,
                 const MissionRowLook& look, f32 alpha, f32 scale) noexcept;

// The width of the counts' column for `lines` (« Fait ! » for one done).
[[nodiscard]] f32 count_width(const ui::Font& font, std::span<const MissionLine> lines,
                              f32 scale) noexcept;

// A panel's header: « Série N » on the left in the headings' yellow,
// « ★ ×M » on the right, their capitals centred on `y`, between `left` and
// `right`. `size`: « Série N »'s; « ×M » is `multiplier`, the star `star`.
struct MissionsHeaderLook {
    f32 size       = 0.0f;
    f32 multiplier = 0.0f;
    f32 star       = 0.0f;
};
void missions_header(ui::Batch& batch, const ui::Font& font, f32 left, f32 right, f32 y,
                     std::string_view series, std::string_view multiplier,
                     const MissionsHeaderLook& look, f32 alpha, f32 scale) noexcept;

} // namespace g2t::view
