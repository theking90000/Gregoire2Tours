#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/input/event.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/buttons.hpp>
#include <g2t/ui/font.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/changelog.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/ui_bricks.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::view {

// The news screen's layout and scrolling, as the gallery's mock-up of the
// credits draws them (drawCredits in tools/gallery/menus.js): what is not
// a charter value. Lengths in charter points (× the layout scale).
struct NewsTuning {
    // On a wide screen, the column's centre (a share of the safe width):
    // the plane stands on its right.
    f32 landscape_column_x = 0.3f;
    // The title's centre under the top (× its size, after a margin), the
    // version under it, the panel under them (× the title's size).
    f32 title_line   = 0.55f;
    f32 panel_below  = 0.75f;
    f32 button_below = 16.0f; // upright, « Retour » under the panel
    // The list's height at most (points of the charter): on a tall screen
    // the panel stops there, so that the lines in sight fit the batch.
    f32 max_list = 560.0f;
    // Scrolling: points a wheel's notch moves the list; how long a flung
    // list keeps the finger's speed going (s); how fast the shown list
    // catches up (half-life, s).
    f32 wheel            = 24.0f;
    f32 fling            = 0.25f;
    f32 scroll_half_life = 0.05f;
    // The finger's speed is smoothed over its moves (half-life, s).
    f32 speed_half_life = 0.03f;
    // The arrival comes a little after the title has left (the mock-up's).
    f32 enter = 0.1f;
    // Points around a button that still press it (HudTuning::touch_slop).
    f32 touch_slop = 6.0f;
};

// Where the news screen's parts are, in points, at rest.
struct NewsLayout {
    f32  scale = 1.0f;
    Vec2 title{}; // the centre of « Nouveautés »'s capitals
    f32  title_size = 0.0f;
    Vec2 version{}; // the centre of « Version 0.16.0 »
    Rect panel{};
    Rect list{}; // inside the panel's padding: where the lines scroll
    Rect back{}; // « Retour »
    Rect back_touch{};
};

// The « Nouveautés » screen (C13 T5, the user's request): the game's
// changelog (view::Changelog, CHANGELOG.md read as it is) in a panel over
// the waiting game, in the credits' style of the mock-up: the title, the
// game's version under it, the versions as headings with their dates,
// their lines in lists, « À venir » in pale blue; the lines wrap to the
// panel (ui::wrap) and scroll with the wheel or the finger, fading at an
// edge with more beyond; « Retour » (or Escape) goes back to the title.
// Upright, a centred column; on a wide screen a column on the left, the
// plane on the right. Only the lines in sight are drawn. Lines are wrapped
// at load and again when the panel's width changes (a rotation), into
// storage sized at load: a frame never allocates.
//
//     news.set_changelog(view::Changelog::parse(markdown)); // once, at load
//     const view::ScreenInput touch = news.feed(event);
//     news.update(flow.screen(), flow.previous(), dt);
//     news.build(screen);
class NewsScreen {
public:
    // `version`: the game's (« 0.16.0 »), none when empty.
    NewsScreen(ui::Font font, std::string_view version, const NewsTuning& tuning = {});

    // The changelog to show (allocates: at load).
    void set_changelog(Changelog changelog);

    // An input event: « Retour », a drag on the list, the wheel.
    [[nodiscard]] ScreenInput feed(const input::Event& event) noexcept;

    // The screens this frame; `dt` (s, real time) moves the transitions and
    // the scrolling.
    void update(GameScreen screen, GameScreen previous, f32 dt) noexcept;

    // Lays the screen out and fills the batch (empty unless the news are up
    // or leaving).
    void build(const ui::Screen& screen) noexcept;

    [[nodiscard]] const ui::Batch&  batch() const noexcept { return batch_; }
    [[nodiscard]] const NewsLayout& layout() const noexcept { return layout_; }
    // How far the list is scrolled (points), and how far it can be.
    [[nodiscard]] f32 scroll() const noexcept { return shown_; }
    [[nodiscard]] f32 range() const noexcept { return range_; }
    // The changelog's lines once wrapped, for the tests.
    [[nodiscard]] usize rows() const noexcept { return rows_.size(); }

private:
    // A wrapped line of the list.
    struct Row {
        std::string_view text;
        f32              size   = 0.0f; // em, points
        u32              color  = 0;
        f32              indent = 0.0f; // from the list's left
        f32              height = 0.0f; // the room it takes, with a gap above
        bool             bullet = false;
    };
    // A finger (or the mouse) dragging the list.
    struct Drag {
        input::PointerKind kind    = input::PointerKind::Touch;
        input::PointerId   pointer = 0;
        f32                y       = 0.0f; // points, where it last was
        Seconds            time    = 0.0;  // when
        f32                speed   = 0.0f; // points a second, down the list
    };

    [[nodiscard]] NewsLayout layout_on(const ui::Screen& screen) const noexcept;
    void                     wrap(f32 width, f32 scale) noexcept;
    void add_rows(std::string_view text, f32 size, u32 color, f32 indent, f32 gap, bool bullet,
                  f32 width) noexcept;
    void draw(const Presence& look, bool touchable) noexcept;
    void draw_list(f32 dy, f32 alpha) noexcept;
    [[nodiscard]] f32 points_y(const input::Event& event) const noexcept;

    ui::Font    font_;
    std::string version_; // « Version 0.16.0 », empty without one
    NewsTuning  tuning_;
    ScreenClock clock_;

    std::optional<Changelog>      changelog_;
    std::vector<Row>              rows_;    // capacity set at load
    std::vector<std::string_view> scratch_; // ui::wrap's lines, the same
    f32                           wrapped_width_ = -1.0f;
    f32                           wrapped_scale_ = -1.0f;
    f32                           total_         = 0.0f; // the rows' height

    std::optional<Drag> drag_;
    f32                 target_ = 0.0f; // where the list is going (points)
    f32                 shown_  = 0.0f;
    f32                 range_  = 0.0f;
    Vec2                size_{}; // the screen's, in points, for the touches

    NewsLayout  layout_;
    ui::Batch   batch_;
    ui::Buttons buttons_;
};

} // namespace g2t::view
