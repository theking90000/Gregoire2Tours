#pragma once

#include <g2t/core/math/rect.hpp>
#include <g2t/core/types.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/ui/font.hpp>
#include <g2t/ui/layout.hpp>
#include <g2t/view/celebration.hpp>
#include <g2t/view/flow.hpp>
#include <g2t/view/mission_bricks.hpp>

#include <array>
#include <span>
#include <string_view>

namespace g2t::view {

// The banner's numbers that are not charter values (the mock-up's
// drawMissionBanner, interface.js's timing).
struct MissionBannerTuning {
    // Between two banners, once the first has left (s).
    f32 between = 0.15f;
    // The text after the star (× the padding).
    f32 star_gap = 0.7f;
    // The two lines' centres (shares of the pill's height).
    f32 title_line = 0.3f;
    f32 text_line  = 0.66f;
    // Under the HUD's pills (upright: × the HUD's gap).
    f32 below_gap = 1.5f;
};

// A banner to show (C37): a mission done, or the daily challenge's goal
// reached (`challenge`: its own heading in green, our coin for the star).
struct BannerItem {
    MissionText text;
    bool        challenge = false;
};

// Where the banner is on a screen, in points, at rest (empty: none).
struct MissionBannerLayout {
    f32  scale = 1.0f;
    Rect pill{};
    f32  text_size = 0.0f;
};

// « Mission accomplie ! » in flight (C31, decision 7): a discreet pill at
// the top, under the HUD's pills (upright) or after the pause button
// (wide), a lit star, the mission's text; it drops in, stays
// kMenuStyle.missions.banner.show s and leaves; the game goes on. Several
// missions done together come one after the other. Its time runs while the
// game flies, holds during the pause and its countdown; the game over (or
// any other screen), the ones left are dropped (the end recalls them).
// Built into its own ui::Batch each frame; never allocates. C37: its star
// lands from small once the banner is down, with a few sparks, and asks
// for its sound (cues()); the daily challenge's goal reached has the same
// banner, « Défi du jour réussi ! » in green and our coin.
//
//     banner.push(text);                  // a mission done (the text is copied)
//     banner.update(flow.screen(), dt);
//     banner.build(screen);
class MissionBanner {
public:
    static constexpr usize kQueue = 4;

    explicit MissionBanner(ui::Font font, const MissionBannerTuning& tuning = {});

    // A mission done (or the challenge's goal reached): shown after those
    // waiting (dropped past kQueue).
    void push(std::string_view text, bool challenge = false) noexcept;
    void update(GameScreen screen, f32 dt) noexcept;
    // In portrait, stay right of the gauges (x) and below the timer (y).
    void build(const ui::Screen& screen, Vec2 clear = {}) noexcept;

    [[nodiscard]] const ui::Batch&           batch() const noexcept { return batch_; }
    [[nodiscard]] const MissionBannerLayout& layout() const noexcept { return layout_; }
    // The text shown now (empty: none) and those waiting after it.
    [[nodiscard]] std::string_view text() const noexcept;
    [[nodiscard]] usize            waiting() const noexcept { return count_; }
    [[nodiscard]] bool             challenge() const noexcept;
    // The sounds asked for by the last update (C37: the star landing).
    [[nodiscard]] std::span<const Cue> cues() const noexcept { return cues_.view(); }

private:
    [[nodiscard]] f32 lasts() const noexcept; // a banner's whole time (s)

    ui::Font                       font_;
    MissionBannerTuning            tuning_;
    std::array<BannerItem, kQueue> queue_{};
    usize                          first_  = 0;
    usize                          count_  = 0;
    f32                            time_   = 0.0f; // into the first
    GameScreen                     screen_ = GameScreen::Title;
    MissionBannerLayout            layout_;
    Cues                           cues_;
    SparkBudget                    sparks_;
    ui::Batch                      batch_;
};

} // namespace g2t::view
