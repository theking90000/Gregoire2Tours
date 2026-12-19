#pragma once

#include <g2t/anim/burst.hpp>
#include <g2t/core/math/vec.hpp>
#include <g2t/core/types.hpp>
#include <g2t/ui/batch.hpp>
#include <g2t/view/menu_style.hpp>
#include <g2t/view/mission_bricks.hpp>

#include <array>
#include <optional>
#include <span>

namespace g2t::view {

// The celebrations' bricks (C37): the gallery's mock-up (swellOf, popOf,
// arcPoint, mixHex, drawSparks, overPlan in tools/gallery/menus.js) in the
// charter's kMenuStyle.celebration. Everything follows from the time since
// a moment began: nothing is simulated, the same at any frame rate, paused
// or skipped.

// The extra scale of a swell `since` seconds after it began: up by
// `amount` (quad-out) over its `rise`, back with a small rebound under 0
// (back-out); 0 outside it.
[[nodiscard]] f32 swell_of(const MenuStyle::Swell& swell, f32 since) noexcept;

// The scale of a pop `since` seconds after it began: 0 before, landing
// from `from` to 1 along its curve.
[[nodiscard]] f32 pop_of(const MenuStyle::Pop& pop, f32 since) noexcept;

// A point along an arc from `from` to `to` at `u` (0 to 1): a quadratic
// curve whose middle is `arc` above the higher end (y down).
[[nodiscard]] Vec2 arc_point(Vec2 from, Vec2 to, f32 u, f32 arc) noexcept;

// A colour 0xRRGGBB between `a` and `b` (sRGB, as the mock-up mixes).
[[nodiscard]] u32 mix_rgb(u32 a, u32 b, f32 t) noexcept;

// The burst a charter's sparks are (anim::burst_spark): a flat ring facing
// the screen, x and y as the screen's (y down), `gravity` along y.
[[nodiscard]] anim::BurstSettings spark_burst(const MenuStyle::SparkBurst& sparks) noexcept;

// The sparks of a screen's frame (decision 9): small pointed stars, white
// to the star's yellow, fading as they die, drawn into the screen's batch
// (no batch of their own), at most kMenuStyle.celebration.sparks.most a
// frame. Never allocates.
//
//     sparks.begin();                                   // each frame
//     sparks.draw(batch, scale, kSparks.land, 37, centre, now - landed, alpha);
class SparkBudget {
public:
    void begin() noexcept { drawn_ = 0; }
    // A burst `since` seconds old around `centre` (points), its lengths ×
    // `scale`; nothing before it or after it.
    void draw(ui::Batch& batch, f32 scale, const MenuStyle::SparkBurst& sparks, u64 seed,
              Vec2 centre, f32 since, f32 alpha) noexcept;
    // Drawn since begin().
    [[nodiscard]] u32 drawn() const noexcept { return drawn_; }

private:
    u32 drawn_ = 0;
};

// A celebration's sound, as the view asks for it (the view never plays a
// sound: app::GameSound knows which sound goes with which, C37 decision 8).
enum class Cheer : u8 {
    Tally,   // the score counting: a « tic », higher and higher
    Coin,    // a coin landing on the balance
    Mission, // a mission's star, the challenge's goal, the title's « ×N »
    Record,  // the record passed, its ribbon
    Series,  // a series ended: the fanfare (the music dips under it)
    Reward,  // the challenge's coins
};
struct Cue {
    Cheer cheer = Cheer::Tally;
    f32   pitch = 1.0f;
};

// The cues of a frame, in fixed memory: past its capacity they are
// dropped (more at once would only be louder).
class Cues {
public:
    static constexpr usize kCapacity = 32;

    void                               add(Cheer cheer, f32 pitch = 1.0f) noexcept;
    void                               append(std::span<const Cue> cues) noexcept;
    void                               clear() noexcept { size_ = 0; }
    [[nodiscard]] std::span<const Cue> view() const noexcept {
        return std::span(cues_).first(size_);
    }

private:
    std::array<Cue, kCapacity> cues_{};
    usize                      size_ = 0;
};

// What the end of a game has to celebrate (C37 decision 1), besides its
// score: its coins, a record (beaten, or the first one), missions done in
// it, the daily challenge paid, a series ended.
struct OverMoments {
    bool  coins  = false;
    bool  record = false;
    usize stars  = 0; // missions done (kMissionSlots at most)
    bool  reward = false;
    bool  series = false; // ended: its « ×N » or its coins past the cap
};

// The end of the game's celebrations, planned (decision 3, the mock-up's
// overPlan): when each moment starts, in seconds of the screen. The score
// counts from `tally` and lands at `land`; then each moment `gap` after the
// previous one has held the stage, all of it within the budget of the
// score's first count (the waits shrink if they must). Absent: none.
struct OverPlan {
    static constexpr usize kTicks = 32;

    f32                            tally = 0.0f;
    f32                            land  = 0.0f;
    std::optional<f32>             coins;
    std::optional<f32>             record;
    std::array<f32, kMissionSlots> stars{};
    usize                          star_count = 0;
    std::optional<f32>             reward;
    std::optional<f32>             series;
    f32                            end = 0.0f; // everything has landed
    std::array<f32, kTicks>        ticks{};    // the tally's « tics »
    usize                          tick_count = 0;

    // When the coin `index` of the game lands on the balance, the
    // challenge's coins, the series' « ×N » (or its coins).
    [[nodiscard]] std::optional<f32> coin_lands(usize index) const noexcept;
    [[nodiscard]] std::optional<f32> reward_lands() const noexcept;
    [[nodiscard]] std::optional<f32> series_lands() const noexcept;
    // The sounds whose time comes in (from, to].
    void cues(f32 from, f32 to, Cues& out) const noexcept;
};

[[nodiscard]] OverPlan over_plan(const OverMoments& moments) noexcept;

} // namespace g2t::view
