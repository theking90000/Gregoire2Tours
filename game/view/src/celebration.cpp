#include <g2t/anim/ease.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/ui/color.hpp>
#include <g2t/view/celebration.hpp>

#include <algorithm>
#include <cmath>

namespace g2t::view {
namespace {

constexpr const MenuStyle::Celebration& kStyle = kMenuStyle.celebration;

// The time (0 to 1) at which `curve` reaches `share`, by halves: the
// curves the charter counts with only rise.
[[nodiscard]] f32 reaching(anim::Ease curve, f32 share) noexcept {
    f32 low  = 0.0f;
    f32 high = 1.0f;
    for (int i = 0; i < 30; ++i) {
        const f32 middle = (low + high) * 0.5f;
        if (anim::ease(curve, middle) < share) {
            low = middle;
        } else {
            high = middle;
        }
    }
    return high;
}

[[nodiscard]] f32 semitones(f32 count) noexcept {
    return std::exp2(count / 12.0f);
}

// A moment of the end, in the order they come.
struct Step {
    f32  gap    = 0.0f; // after the previous one has held the stage
    f32  hold   = 0.0f; // how long it holds it (its animation may go on)
    f32  length = 0.0f; // until its animation ends
    f32* at     = nullptr;
};

} // namespace

f32 swell_of(const MenuStyle::Swell& swell, f32 since) noexcept {
    if (!(since >= 0.0f) || since >= swell.duration || swell.duration <= 0.0f) {
        return 0.0f;
    }
    const f32 u = since / swell.duration;
    if (u < swell.rise) {
        return swell.amount * anim::ease(anim::Ease::QuadOut, u / swell.rise);
    }
    return swell.amount *
           (1.0f - anim::ease(anim::Ease::BackOut, (u - swell.rise) / (1.0f - swell.rise)));
}

f32 pop_of(const MenuStyle::Pop& pop, f32 since) noexcept {
    if (since < 0.0f) {
        return 0.0f;
    }
    return pop.from + ((1.0f - pop.from) * anim::ease(pop.ease, since / pop.duration));
}

Vec2 arc_point(Vec2 from, Vec2 to, f32 u, f32 arc) noexcept {
    const Vec2 middle{(from.x + to.x) * 0.5f, std::min(from.y, to.y) - arc};
    const f32  v = 1.0f - u;
    return (from * (v * v)) + (middle * (2.0f * v * u)) + (to * (u * u));
}

u32 mix_rgb(u32 a, u32 b, f32 t) noexcept {
    const f32 share = saturate(t);
    u32       mixed = 0;
    for (u32 shift = 0; shift < 24; shift += 8) {
        const auto from = static_cast<f32>((a >> shift) & 0xFFu);
        const auto to   = static_cast<f32>((b >> shift) & 0xFFu);
        mixed |= static_cast<u32>(std::lround(lerp(from, to, share))) << shift;
    }
    return mixed;
}

anim::BurstSettings spark_burst(const MenuStyle::SparkBurst& sparks) noexcept {
    return {
        .count       = sparks.count,
        .speed       = sparks.speed,
        .drag        = sparks.drag,
        .lifetime    = sparks.lifetime,
        .size        = sparks.size,
        .jitter      = sparks.jitter,
        .normal      = {0.0f, 0.0f, 1.0f},
        .gravity     = {0.0f, sparks.gravity, 0.0f},
        .life_jitter = sparks.life_jitter,
    };
}

void SparkBudget::draw(ui::Batch& batch, f32 scale, const MenuStyle::SparkBurst& sparks, u64 seed,
                       Vec2 centre, f32 since, f32 alpha) noexcept {
    const anim::BurstSettings burst = spark_burst(sparks);
    if (!(since >= 0.0f) || since >= anim::burst_duration(burst) || alpha <= 0.0f) {
        return;
    }
    const MenuStyle::Sparks& look = kStyle.sparks;
    for (u32 i = 0; i < burst.count && drawn_ < look.most; ++i) {
        const std::optional<anim::Spark> spark = anim::burst_spark(burst, seed, i, since);
        if (!spark) {
            continue;
        }
        ++drawn_;
        const f32 shown = alpha * (1.0f - (spark->life * spark->life));
        batch.star({centre.x + (spark->offset.x * scale), centre.y + (spark->offset.y * scale)},
                   spark->size * scale,
                   {
                       .top    = ui::rgba(look.top, shown),
                       .bottom = ui::rgba(look.bottom, shown),
                       .inner  = look.inner,
                   });
    }
}

void Cues::add(Cheer cheer, f32 pitch) noexcept {
    if (size_ < cues_.size()) {
        cues_.at(size_++) = {.cheer = cheer, .pitch = pitch};
    }
}

void Cues::append(std::span<const Cue> cues) noexcept {
    for (const Cue& cue : cues) {
        add(cue.cheer, cue.pitch);
    }
}

std::optional<f32> OverPlan::coin_lands(usize index) const noexcept {
    const MenuStyle::CoinsFlight& flight = kStyle.over.coins;
    if (!coins || index >= flight.flying) {
        return std::nullopt;
    }
    return *coins + (static_cast<f32>(index) * flight.stagger) + flight.flight;
}

std::optional<f32> OverPlan::reward_lands() const noexcept {
    const MenuStyle::Fly& fly = kStyle.over.reward.fly;
    return reward ? std::optional(*reward + fly.delay + fly.duration) : std::nullopt;
}

std::optional<f32> OverPlan::series_lands() const noexcept {
    const MenuStyle::SeriesFly& fly = kStyle.over.series.fly;
    return series ? std::optional(*series + fly.delay + fly.duration) : std::nullopt;
}

void OverPlan::cues(f32 from, f32 to, Cues& out) const noexcept {
    const auto due = [&](std::optional<f32> time) { return time && *time > from && *time <= to; };
    const MenuStyle::CelebrationOver& over = kStyle.over;
    for (usize k = 0; k < tick_count; ++k) {
        if (due(ticks.at(k))) {
            const f32 step = over.tally.ticks > 1 ? over.tally.rise * static_cast<f32>(k) /
                                                        static_cast<f32>(over.tally.ticks - 1)
                                                  : 0.0f;
            out.add(Cheer::Tally, semitones(step));
        }
    }
    for (usize i = 0; i < over.coins.flying; ++i) {
        if (due(coin_lands(i))) {
            out.add(Cheer::Coin);
        }
    }
    if (due(record)) {
        out.add(Cheer::Record);
    }
    for (usize i = 0; i < star_count; ++i) {
        if (due(stars.at(i))) {
            out.add(Cheer::Mission, semitones(over.stars.rise * static_cast<f32>(i)));
        }
    }
    if (due(reward)) {
        out.add(Cheer::Reward);
    }
    if (due(series)) {
        out.add(Cheer::Series);
    }
}

OverPlan over_plan(const OverMoments& moments) noexcept {
    const MenuStyle::CelebrationOver& over  = kStyle.over;
    const MenuStyle::Pop&             badge = kMenuStyle.over.record.badge.pop;
    OverPlan                          plan;
    plan.tally = over.tally.delay;
    plan.land  = plan.tally + over.tally.duration;

    // The moments in their order (the mock-up's steps), then each one's start.
    std::array<f32, 1 + 1 + kMissionSlots + 1 + 1> starts{};
    std::array<Step, starts.size()>                steps{};
    usize                                          count = 0;
    const auto                                     add   = [&](f32 gap, f32 hold, f32 length) {
        steps.at(count) = {.gap = gap, .hold = hold, .length = length, .at = &starts.at(count)};
        return count++;
    };
    std::optional<usize>             coins;
    std::optional<usize>             record;
    std::optional<usize>             reward;
    std::optional<usize>             series;
    std::array<usize, kMissionSlots> stars{};
    if (moments.coins) {
        const MenuStyle::CoinsFlight& c = over.coins;
        coins = add(c.gap, c.hold,
                    (static_cast<f32>(c.flying - 1) * c.stagger) + c.flight + c.arrive.duration);
    }
    if (moments.record) {
        record = add(over.record.gap, over.record.hold, std::max(over.record.hold, badge.duration));
    }
    plan.star_count = std::min(moments.stars, kMissionSlots);
    for (usize i = 0; i < plan.star_count; ++i) {
        stars.at(i) = add(i > 0 ? 0.0f : over.stars.gap, over.stars.step, over.stars.pop.duration);
    }
    if (moments.reward) {
        const MenuStyle::Reward& r = over.reward;
        reward = add(r.gap, r.hold, r.fly.delay + r.fly.duration + over.coins.arrive.duration);
    }
    if (moments.series) {
        const MenuStyle::Series& s      = over.series;
        const f32                length = s.fly.delay + s.fly.duration + s.land.duration;
        series                          = add(s.gap, length, length);
    }

    // One after the other from the score's landing; squeezed to end within
    // the budget.
    f32 clock = 0.0f;
    for (usize i = 0; i < count; ++i) {
        clock += steps.at(i).gap;
        *steps.at(i).at = clock;
        clock += steps.at(i).hold;
    }
    f32 squeeze = 1.0f;
    if (count > 0) {
        const f32 last   = starts.at(count - 1);
        const f32 length = steps.at(count - 1).length;
        const f32 limit  = over.tally.delay + over.budget;
        if (last > 0.0f && plan.land + last + length > limit) {
            squeeze = std::max(0.0f, (limit - plan.land - length) / last);
        }
    }
    plan.end = plan.land + over.land.duration;
    for (usize i = 0; i < count; ++i) {
        starts.at(i) = plan.land + (starts.at(i) * squeeze);
        plan.end     = std::max(plan.end, starts.at(i) + steps.at(i).length);
    }
    const auto at = [&](std::optional<usize> step) {
        return step ? std::optional(starts.at(*step)) : std::nullopt;
    };
    plan.coins  = at(coins);
    plan.record = at(record);
    plan.reward = at(reward);
    plan.series = at(series);
    for (usize i = 0; i < plan.star_count; ++i) {
        plan.stars.at(i) = starts.at(stars.at(i));
    }

    // The tally's « tics », a `ticks`-th of the way each.
    plan.tick_count = std::min<usize>(over.tally.ticks, OverPlan::kTicks);
    for (usize k = 0; k < plan.tick_count; ++k) {
        const f32 share =
            static_cast<f32>(k + 1) / static_cast<f32>(std::max<u32>(over.tally.ticks, 1));
        plan.ticks.at(k) = plan.tally + (over.tally.duration * reaching(over.tally.ease, share));
    }
    return plan;
}

} // namespace g2t::view
