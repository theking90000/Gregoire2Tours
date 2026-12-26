#include <g2t/core/assert.hpp>
#include <g2t/core/fixed_step.hpp>
#include <g2t/core/math/box.hpp>
#include <g2t/core/math/scalar.hpp>
#include <g2t/core/random.hpp>
#include <g2t/world/world.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <numeric>
#include <optional>
#include <utility>

namespace g2t::world {

namespace {

// Obstacle ids: a block's rank, then its obstacle's index, so that they grow
// along z (gather gives them in increasing order).
constexpr u32 kIdsPerBlock = 256;

// Salts of the seeded choices of a block.
constexpr u64 kChoiceSalt   = 1;
constexpr u64 kModelSalt    = 2;
constexpr u64 kBreathSalt   = 3;
constexpr u64 kSaltsPerRank = 4;
constexpr u64 kTierSalt     = 0; // the chances of a tier (C09)
// The power-ups' draws (C25), apart from the blocks': mixed with the seed,
// then with the count lit so far.
constexpr u64 kPowerUpSalt = 0xC25;

// A crane's mast stands this far beside the grid's outer edge.
constexpr f64 kCraneMargin = 10.0;

// A section of a long building may stretch (or shrink) this much rather
// than leave a short gap.
constexpr f64 kMaxStretch = 1.25;

[[nodiscard]] u32 variant_count(const sim::ShapeTable& shapes, AssetId model) noexcept {
    const auto first = shapes.find(model, 0);
    if (!first) {
        return 0;
    }
    u32 count = 1;
    while (count < 32 && shapes.find(model, count) != first) {
        ++count;
    }
    return count;
}

[[nodiscard]] bool is_climb(Surface surface) noexcept {
    return surface == Surface::Ramp || surface == Surface::LowStep ||
           surface == Surface::HighStep || surface == Surface::TopStep;
}

[[nodiscard]] bool is_raised(Surface surface) noexcept {
    return surface == Surface::Roof || is_climb(surface);
}

// An opening can also introduce a type. Apply the same rules as for a
// drawn presentation, including unlocks and what the player already knows.
[[nodiscard]] std::optional<ObstacleType> introduction(const Segment&       segment,
                                                       const Presentations& rules,
                                                       ObstacleTypes        seen,
                                                       ObstacleTypes        unlocked) noexcept {
    const auto fresh = static_cast<ObstacleTypes>(segment.types & ~seen);
    if (!rules.enabled || std::popcount(fresh) != 1 || (segment.types & ~unlocked) != 0 ||
        segment.difficulty > rules.most_difficult || segment.intensity == Intensity::Intense) {
        return std::nullopt;
    }
    return static_cast<ObstacleType>(std::countr_zero(fresh));
}

// How many lanes apart the nearest open lanes of two portals are.
[[nodiscard]] i32 lane_shift(u8 from, u8 to) noexcept {
    i32 best = sim::kLaneCount;
    for (i32 a = 0; a < sim::kLaneCount; ++a) {
        for (i32 b = 0; b < sim::kLaneCount; ++b) {
            if ((from & (1u << static_cast<u32>(a))) != 0 &&
                (to & (1u << static_cast<u32>(b))) != 0) {
                best = std::min(best, std::abs(a - b));
            }
        }
    }
    return best == sim::kLaneCount ? 0 : best;
}

// A row with a free lane on the floor: nothing to jump or duck there,
// only a lane to reach (also in the air, falling off a roof).
[[nodiscard]] bool has_free_floor(const Row& row) noexcept {
    return std::ranges::any_of(row.cells, [](const Cell& cell) {
        return cell.surface == Surface::Floor && cell.thing == Thing::None;
    });
}

[[nodiscard]] bool shares_motif(const Segment& a, const Segment& b) noexcept {
    return std::ranges::any_of(a.motifs, [&](const std::string& motif) {
        return std::ranges::find(b.motifs, motif) != b.motifs.end();
    });
}

// An index into `weights`, with a chance proportional to its weight.
[[nodiscard]] usize weighted_pick(Random& random, std::span<const u32> weights) noexcept {
    u32 pick = random.below(std::accumulate(weights.begin(), weights.end(), 0u));
    for (usize i = 0; i < weights.size(); ++i) {
        if (pick < weights[i]) {
            return i;
        }
        pick -= weights[i];
    }
    return weights.size() - 1;
}

// The surface's height under lane `lane` at `z` in `block` (the floor, a
// roof, a step, along a ramp).
[[nodiscard]] f32 surface_in(const Block& block, i32 lane, f64 z, const Heights& heights) noexcept {
    const usize row  = block.row_at(z);
    const Cell& cell = block.rows.at(row).at(static_cast<usize>(lane));
    if (cell.surface == Surface::Ramp) {
        const auto along = static_cast<f32>(z - block.z(row));
        return heights.roof * saturate(along / heights.ramp_length);
    }
    return heights.height(cell.surface);
}

// What a cell asks of a plane riding its lane (C11: the coins' shapes).
enum class Need : u8 {
    Free, // nothing: ride on
    Jump, // A W h s
    Duck, // H G P S
    Wall, // a tower, or a long building's front met from below
};

[[nodiscard]] Need need_of(const Cell& cell, const Cell& before) noexcept {
    switch (cell.thing) {
    case Thing::Mast:
    case Thing::WaterTank:
    case Thing::LoadedHelicopter:
    case Thing::LowScaffold: return Need::Jump;
    case Thing::Helicopter:
    case Thing::CraneJib:
    case Thing::Skybridge:
    case Thing::HighScaffold: return Need::Duck;
    case Thing::Tower: return Need::Wall;
    case Thing::None: break;
    }
    const bool climbed = before.surface == Surface::Roof || before.surface == Surface::Ramp ||
                         before.surface == Surface::TopStep;
    return cell.surface == Surface::Roof && !climbed ? Need::Wall : Need::Free;
}

// The top of a cell's surface (a ramp's: the roof it leads to).
[[nodiscard]] f32 top_of(Surface surface, const Heights& heights) noexcept {
    return surface == Surface::Ramp ? heights.roof : heights.height(surface);
}

// Where a plane falling off a higher surface at row `row` of `lane`, at
// `speed`, is down again; -infinity when the surface does not fall away.
[[nodiscard]] f64 landing(const Block& block, usize row, i32 lane, const Heights& heights,
                          f32 gravity, f32 speed) noexcept {
    const auto l    = static_cast<usize>(lane);
    const f32  from = top_of(block.rows.at(row - 1).at(l).surface, heights);
    const f32  drop = from - heights.height(block.rows.at(row).at(l).surface);
    if (drop <= 1.0f) {
        return -std::numeric_limits<f64>::infinity();
    }
    return block.z(row) + static_cast<f64>(speed * std::sqrt(2.0f * drop / gravity));
}

} // namespace

usize Block::row_at(f64 z) const noexcept {
    const f64 along = z - start;
    for (usize row = row_count; row > 0; --row) {
        if (static_cast<f64>(row_z.at(row - 1)) <= along) {
            return row - 1;
        }
    }
    return 0;
}

World::Kit::Kit(const PieceModels& models, const sim::ShapeTable& shapes) : models(models) {
    // The models' variants and sizes, from their collision boxes (the
    // catalog's): nothing about them is copied here.
    const u32 roofs = variant_count(shapes, models.roof);
    for (u32 variant = 0; variant < roofs; ++variant) {
        roof_variants.push_back(variant);
    }
    const auto depth = [&](AssetId model, u32 variant) {
        const auto shape = shapes.find(model, variant);
        return shape ? shapes.bounds(*shape).size().z : 0.0f;
    };
    std::ranges::sort(roof_variants,
                      [&](u32 a, u32 b) { return depth(models.roof, a) > depth(models.roof, b); });
    for (const u32 variant : roof_variants) {
        roof_depths.push_back(depth(models.roof, variant));
    }
    if (const auto step = shapes.find(models.step, 0)) {
        step_depth = shapes.bounds(*step).size().z;
    }
    tower_variants      = std::max(1u, variant_count(shapes, models.tower));
    helicopter_variants = std::max(1u, variant_count(shapes, models.helicopter));
    mast_variants       = std::max(1u, variant_count(shapes, models.mast));
    for (u32 variant = 0; variant < crane_mast_x.size(); ++variant) {
        // The mast is the box that goes down to the model's base.
        if (const auto crane = shapes.find(models.crane, variant)) {
            const auto boxes = shapes.boxes(*crane);
            const auto mast  = std::ranges::min_element(
                boxes, [](const Box& a, const Box& b) { return a.min.y < b.min.y; });
            crane_mast_x.at(variant) = mast->center().x;
        }
    }
    // A skybridge's one box is its span over the lanes; its +x face is the
    // grid's edge on the core's side.
    const auto edge_x = [&](AssetId model, u32 variant) {
        const auto shape = shapes.find(model, variant);
        return shape ? shapes.bounds(*shape).max.x : 0.0f;
    };
    for (u32 variant = 0; variant < skybridge_edge_x.size(); ++variant) {
        skybridge_edge_x.at(variant) = edge_x(models.skybridge, variant);
    }
    sign_edge_x    = edge_x(models.skybridge_sign, 0);
    gondola_edge_x = edge_x(models.skybridge_gondola, 0);
    // So is a scaffold's (C08): its one box, its +x face on the tower's side.
    for (u32 variant = 0; variant < 3; ++variant) {
        scaffold_edge_x.at(0).at(variant) = edge_x(models.low_scaffold, variant);
        scaffold_edge_x.at(1).at(variant) = edge_x(models.high_scaffold, variant);
    }
}

World::World(const SegmentLibrary& library, const sim::ShapeTable& shapes,
             const sim::FlightSettings& flight, const WorldSettings& settings)
    : library_(&library), shapes_(&shapes), flight_(flight), settings_(settings),
      heights_(library.heights()) {
    G2T_ASSERT(std::fabs(heights_.roof - (flight.lanes.upper_height - flight.lanes.ground_height)) <
                   0.01f,
               "the segments' roof is the flight grid's upper floor");
    G2T_ASSERT(!settings.forced_segment || *settings.forced_segment < library.size(),
               "a forced segment of the library");

    kits_.reserve(settings_.biomes.size());
    for (const auto& biome : settings_.biomes) {
        kits_.emplace_back(biome.scene.pieces, shapes);
    }

    // Families: variants of a segment share their base's.
    const std::span<const Segment> segments = library.segments();
    eligible_.resize(settings_.biomes.size());
    family_of_.resize(segments.size());
    for (usize i = 0; i < segments.size(); ++i) {
        family_of_[i] = static_cast<u16>(i);
        for (usize j = 0; j < i; ++j) {
            if (segments[j].family == segments[i].family) {
                family_of_[i] = family_of_[j];
                break;
            }
        }
        for (usize biome = 0; biome < eligible_.size(); ++biome) {
            if (segments[i].in_biome(settings_.biomes.at(biome).segments)) {
                eligible_.at(biome).push_back(static_cast<SegmentIndex>(i));
            }
        }
    }
    candidates_.reserve(segments.size());
    weights_.reserve(segments.size());
    blocks_.resize(kRingSize);
}

f64 World::planned_distance(Seconds time) noexcept {
    if (time <= 0.0) {
        return start_distance_ + (static_cast<f64>(flight_.speed_at(start_time_)) * time);
    }
    const auto ticks = static_cast<u64>(std::floor(time / kStep));
    if (ticks < plan_ticks_) { // back in time: plan again from the start
        plan_ticks_    = 0;
        plan_distance_ = start_distance_;
    }
    // As Flight::advance does: the speed after each step, times the step.
    while (plan_ticks_ < ticks) {
        ++plan_ticks_;
        plan_distance_ += static_cast<f64>(flight_.speed_at(
                              start_time_ + (static_cast<Seconds>(plan_ticks_) * kStep))) *
                          kStep;
    }
    const Seconds within = time - (static_cast<Seconds>(ticks) * kStep);
    return plan_distance_ + (static_cast<f64>(flight_.speed_at(
                                 start_time_ + (static_cast<Seconds>(ticks + 1) * kStep))) *
                             within);
}

void World::clear(f64 start_distance, u64 seed, Seconds start_time) noexcept {
    seed_ = seed;
    // Separate stream: prior presentations and the number of segments
    // between transitions must not change the daily challenge's route.
    route_            = Random(mix64(seed, 0xC24F));
    biome_            = settings_.starting_biome(seed);
    const auto& start = settings_.biomes.at(biome_);
    auto        deck  = settings_.runway;
    if (start.runway.is_valid()) {
        deck.model = start.runway;
    }
    // Move the entire installation, including the hangar and the camera's
    // take-off reference. Keep the flight grid at its usual height.
    deck.top += start.runway_lift;
    runway_          = runway_at(start_distance, start.runway_lift - heights_.cut, deck);
    next_transition_ = settings_.biome_every;
    start_distance_  = start_distance;
    start_time_      = start_time;
    first_rank_      = 0;
    count_           = 0;
    plan_ticks_      = 0;
    plan_distance_   = start_distance;
    last_row_time_   = 0.0;
    next_time_       = 0.0;
    exit_            = {};
    last_intensity_  = Intensity::Calm;
    intense_run_     = 0;
    last_calm_time_  = 0.0;
    recent_families_.fill(kNoSegment);
    // A game started late (--start-time) has met what was unlocked before.
    seen_ =
        settings_.presentations.known |
        (start_time > 0.0 ? progress_at(settings_.tiers, start_time).unlocked : ObstacleTypes{0});
    seen_ |= known_;
    met_           = 0;
    next_met_rank_ = 1; // after the lead-in
    last_segment_  = kNoSegment;
    next_power_up_ = settings_.power_ups.first;
    last_power_up_ = kPowerUpCount;
    power_ups_lit_ = 0;
    script_size_   = 0;
    scripted_      = false;
}

void World::reset(u64 seed, f64 start_distance, Seconds start_time) noexcept {
    clear(start_distance, seed, start_time);
    place_lead_in();
    advance(start_distance);
}

void World::start_tutorial() noexcept {
    // Replace only the waiting flight's lead-in. These rows use the starting
    // biome's regular models and collision boxes, never the segment draw.
    clear(start_distance_, seed_, start_time_);
    place_lead_in();
    Block&         block = blocks_.front();
    constexpr Cell kTower{.surface = Surface::Tower, .thing = Thing::Tower};
    constexpr Cell kLow{.thing = Thing::LowScaffold};
    constexpr Cell kHigh{.thing = Thing::Skybridge};
    add_row(block, kTutorialRows[0], {Cell{}, kTower, kTower});
    add_row(block, kTutorialRows[1], {kLow, kLow, kLow});
    add_row(block, kTutorialRows[2], {kHigh, kHigh, kHigh});
    add_row(block, kTutorialRows.back() + 1.0, {});
    last_row_time_ += kTutorialRows.back() + 1.0;
    next_time_          = last_row_time_ + settings_.junction_start;
    block.last_row_time = last_row_time_;
    block.end           = planned_distance(next_time_);
    lay_out(block);
    advance(start_distance_);
}

void World::clear_tutorial() noexcept {
    // On timeout remove the training rows, both their drawings and their
    // collision volumes. Keep the ground and the route ahead in place.
    Block& block = blocks_.front();
    if (block.rank == 0) {
        block.row_count      = 1;
        block.piece_count    = 0;
        block.obstacle_count = 0;
    }
}

void World::reset_script(std::span<const SegmentIndex> script, f64 start_distance,
                         u64 seed) noexcept {
    clear(start_distance, seed, 0.0);
    G2T_ASSERT(script.size() <= script_.size(), "a script of 64 segments at most");
    script_size_ = std::min(script.size(), script_.size());
    std::copy_n(script.begin(), script_size_, script_.begin());
    scripted_ = true;
    place_lead_in();
    advance(start_distance);
}

void World::restart() noexcept {
    if (scripted_) {
        const std::array<SegmentIndex, 64> script = script_;
        reset_script(std::span(script).first(script_size_), start_distance_, seed_);
    } else {
        reset(seed_, start_distance_, start_time_);
    }
}

// Finish half a second before crossing. Even the shorter slide lasts
// twice the widest reaction class (1 s).
f32 Approach::elapsed(f64 plane_z) const noexcept {
    if (offset == 0.0f) {
        return 0.0f;
    }
    return duration + 0.5f - static_cast<f32>(front - plane_z) / speed;
}

f32 Approach::shift(f64 plane_z) const noexcept {
    if (offset == 0.0f) {
        return 0.0f;
    }
    return offset * (1.0f - smoothstep(0.0f, duration, elapsed(plane_z)));
}

void World::advance(f64 plane_distance) noexcept {
    plane_distance_ = plane_distance;
    // The segments the plane has reached (C14): their types are met. Before
    // the recycling, which never drops a block the plane has not passed.
    next_met_rank_ = std::max(next_met_rank_, first_rank_);
    while (next_met_rank_ < first_rank_ + count_) {
        const Block& block = blocks_.at(next_met_rank_ % kRingSize);
        if (block.segment != kNoSegment) {
            if (block.z(block.junction_rows) > plane_distance) {
                break;
            }
            met_ |= library_->segments()[static_cast<usize>(block.segment)].types;
        }
        ++next_met_rank_;
    }
    while (count_ > 1 &&
           blocks_.at(first_rank_ % kRingSize).end < plane_distance - settings_.behind) {
        ++first_rank_;
        --count_;
    }
    while (count_ < kRingSize && blocks_.at((first_rank_ + count_ - 1) % kRingSize).end <
                                     plane_distance + settings_.ahead) {
        place_next();
    }
}

void World::place_lead_in() noexcept {
    Block& block            = blocks_.at(0);
    block.biome             = biome_;
    block.next_biome        = biome_;
    block.rank              = 0;
    block.segment           = kNoSegment;
    block.start             = start_distance_ - settings_.behind;
    block.time              = 0.0;
    block.reaction          = Reaction::Normal;
    block.intensity         = Intensity::Calm;
    block.row_count         = 1;
    block.junction_rows     = 1;
    block.row_z.at(0)       = 0.0f;
    block.row_time.at(0)    = 0.0f;
    block.rows.at(0)        = {};
    block.obstacle_count    = 0;
    block.piece_count       = 0;
    block.coin_count        = 0;
    block.route_count       = 0;
    block.dropped_coins     = 0;
    block.power_up_count    = 0;
    block.dropped_power_ups = 0;
    // The next block's first row comes when the lead-in is over.
    last_row_time_       = static_cast<Seconds>(settings_.lead_in - settings_.junction_start);
    next_time_           = last_row_time_ + settings_.junction_start;
    block.first_row_time = 0.0;
    block.last_row_time  = last_row_time_;
    block.tier           = 0;
    block.hardest        = 0;
    block.end            = planned_distance(next_time_);
    count_               = 1;
}

i32 World::choose(Block& block, Seconds time) noexcept {
    const u64                      rank     = block.rank;
    const std::span<const Segment> segments = library_->segments();

    // The tier's ranges, their fractions drawn (C09, decision 4).
    const Progress progress = progress_at(settings_.tiers, start_time_ + time);
    Random         chances(mix64(seed_, (rank * kSaltsPerRank) + kTierSalt));
    const auto     draw = [&](f32 value) {
        const f32 whole = std::floor(value);
        return static_cast<u8>(static_cast<u8>(whole) +
                               (chances.unit() < static_cast<f64>(value - whole) ? 1 : 0));
    };
    const u8   hardest    = draw(progress.hardest);
    const u8   easiest    = draw(progress.easiest);
    const bool intense_ok = chances.unit() < static_cast<f64>(progress.intense);
    block.tier            = static_cast<u8>(progress.tier);
    block.hardest         = hardest;
    // A calm segment at the start, after two intense ones, and before the
    // last one ends `calm_every` seconds ago: a segment that is not calm
    // must end before that (decision 6).
    const bool    must_calm  = rank == 1 || intense_run_ >= 2;
    const Seconds calm_until = last_calm_time_ + static_cast<Seconds>(progress.calm_every) - time;
    const auto    need_calm  = [&](const Segment& segment) {
        return must_calm || static_cast<Seconds>(segment.duration()) > calm_until;
    };
    const auto recent = std::span(recent_families_)
                            .first(std::min<usize>(settings_.recent, recent_families_.size()));

    // A type newly unlocked is presented first (C09, decision 5); one that
    // no presentation fits is met as it comes.
    const ObstacleTypes unlocked = progress.unlocked;
    if (settings_.presentations.enabled) {
        const ObstacleTypes pending = unlocked & static_cast<ObstacleTypes>(~seen_);
        if (pending != 0) {
            const i32 found = present(block, unlocked, must_calm, calm_until);
            if (found != kNoSegment) {
                return found;
            }
            seen_ |= pending;
        }
    }

    // The strictest choice first, loosened until something fits (a small
    // library cannot keep every rule): repeats, then the calm, then the
    // difficulty.
    const auto allowed = [&](SegmentIndex index, u32 loosen) {
        const Segment& segment = segments[index];
        const bool     repeated =
            std::ranges::find(recent, static_cast<i32>(family_of_.at(index))) != recent.end();
        return (loosen >= 1 || !repeated) &&
               (loosen >= 2 || !need_calm(segment) || segment.intensity == Intensity::Calm) &&
               (loosen >= 2 || intense_ok || segment.intensity != Intensity::Intense) &&
               (segment.types & static_cast<ObstacleTypes>(~unlocked)) == 0 &&
               (loosen >= 3 || (segment.difficulty <= hardest && segment.difficulty >= easiest &&
                                std::cmp_not_equal(index, last_segment_)));
    };
    for (u32 loosen = 0; loosen < 4 && candidates_.empty(); ++loosen) {
        for (const SegmentIndex index : eligible_.at(biome_)) {
            if (allowed(index, loosen)) {
                candidates_.push_back(index);
            }
        }
    }
    if (candidates_.empty()) {
        return kNoSegment;
    }
    const i32 found = pick(rank);
    seen_ |= segments[static_cast<usize>(found)].types;
    return found;
}

i32 World::present(Block& block, ObstacleTypes unlocked, bool must_calm,
                   Seconds calm_until) noexcept {
    const std::span<const Segment> segments = library_->segments();
    const auto recent = std::span(recent_families_)
                            .first(std::min<usize>(settings_.recent, recent_families_.size()));
    // A presentation: one type not met yet, a pending one; simple (not
    // intense, not too difficult). Repeats, then the calm, are loosened.
    const auto need_calm = [&](const Segment& segment) {
        return must_calm || static_cast<Seconds>(segment.duration()) > calm_until;
    };
    const auto fits = [&](SegmentIndex index, u32 loosen) {
        const Segment& segment = segments[index];
        const bool     repeated =
            std::ranges::find(recent, static_cast<i32>(family_of_.at(index))) != recent.end();
        return introduction(segment, settings_.presentations, seen_, unlocked) &&
               (loosen >= 1 || !repeated) &&
               (loosen >= 2 || !need_calm(segment) || segment.intensity == Intensity::Calm);
    };
    for (u32 loosen = 0; loosen < 3 && candidates_.empty(); ++loosen) {
        for (const SegmentIndex index : eligible_.at(biome_)) {
            if (fits(index, loosen)) {
                candidates_.push_back(index);
            }
        }
    }
    if (candidates_.empty()) {
        return kNoSegment;
    }
    const i32      found   = pick(block.rank);
    const Segment& segment = segments[static_cast<usize>(found)];
    block.presents         = introduction(segment, settings_.presentations, seen_, unlocked);
    seen_ |= segment.types;
    return found;
}

i32 World::pick(u64 rank) noexcept {
    const std::span<const Segment> segments = library_->segments();
    // Weighted: a change of intensity, and new motifs, are preferred.
    weights_.clear();
    for (const SegmentIndex index : candidates_) {
        u32 weight = segments[index].intensity == last_intensity_ ? 2 : 4;
        if (last_segment_ != kNoSegment &&
            shares_motif(segments[index], segments[static_cast<usize>(last_segment_)])) {
            weight = std::max(1u, weight / 2);
        }
        weights_.push_back(weight);
    }
    Random    random(mix64(seed_, (rank * kSaltsPerRank) + kChoiceSalt));
    const i32 found = candidates_.at(weighted_pick(random, weights_));
    candidates_.clear();
    return found;
}

void World::add_row(Block& block, Seconds time, const Cells& cells) noexcept {
    const usize row        = block.row_count++;
    block.row_z.at(row)    = static_cast<f32>(planned_distance(time) - block.start);
    block.row_time.at(row) = static_cast<f32>(time - block.time);
    block.rows.at(row)     = cells;
}

Seconds World::paced_gap(const Segment& segment, const Row& row, const Progress& pace,
                         bool closer) const noexcept {
    // Never under the segment's reaction time (a shorter gap stays as it
    // is); brought closer, never under its lead either.
    f32 least = settings_.reaction_time(segment.reaction);
    f32 scale = pace.tempo;
    if (closer) {
        least = std::max(least, segment.lead);
        scale *= pace.spacing;
    }
    // Sample at the block start so junction planning and row placement agree.
    // Let only 10% of the speed increase stretch the gap in metres, then
    // convert back to seconds before applying the reaction and lead limits.
    constexpr f32 kCompensation = 0.1f;
    const f32     initial       = flight_.speed_at(0.0);
    const f32     speed         = flight_.speed_at(start_time_ + next_time_);
    if (speed > initial) {
        scale *= lerp(initial, speed, kCompensation) / speed;
    }
    return static_cast<Seconds>(std::max(row.gap * scale, std::min(row.gap, least)));
}

Seconds World::junction(Block& block, const Segment* segment, const Progress& pace,
                        bool closer) noexcept {
    const Seconds   t0        = block.time;
    const Portal    entry     = segment != nullptr ? segment->entry : Portal{};
    const Intensity intensity = block.intensity;

    // The roofs of the last segment go on; those the next one does not
    // continue end, and the plane falls (under the fall's gravity).
    Cells cells{};
    for (usize lane = 0; lane < cells.size(); ++lane) {
        cells.at(lane).surface = exit_.roof.at(lane) ? Surface::Roof : Surface::Floor;
    }
    add_row(block, t0, cells);
    Seconds ready   = t0;
    bool    dropped = false;
    for (usize lane = 0; lane < cells.size(); ++lane) {
        if (exit_.roof.at(lane) && !entry.roof.at(lane)) {
            cells.at(lane).surface = Surface::Floor;
            dropped                = true;
        }
    }
    const Seconds drop = t0 + settings_.roof_end;
    if (dropped) {
        add_row(block, drop, cells);
        ready = drop + std::sqrt(2.0 * static_cast<f64>(heights_.roof) /
                                 static_cast<f64>(flight_.fall_gravity()));
    }

    // Breathing, and time to move to the next one's open lanes.
    const Seconds shift =
        static_cast<Seconds>(flight_.lane_change_time) * lane_shift(exit_.open, entry.open);
    Random  random(mix64(seed_, (block.rank * kSaltsPerRank) + kBreathSalt));
    Seconds breath = settings_.breath.at(static_cast<usize>(std::max(last_intensity_, intensity)));
    if (last_intensity_ == Intensity::Intense && intensity == Intensity::Intense) {
        breath = settings_.breath_after_intense;
    }
    breath += static_cast<Seconds>(settings_.breath_jitter * random.unit());
    breath *= static_cast<Seconds>(pace.breath_scale * pace.tempo);
    Seconds start = std::max(t0 + breath, ready + shift);
    // Off a roof, a first row with a free lane is answered from the roof's
    // end (a row passed, as the validator's notice): the plane falls and
    // moves across meanwhile, and is on the floor by then. A row that asks
    // for a jump or a duck waits for the landing: a jump is refused in the
    // air, and a duck there throws the plane down (C09 T7).
    if (dropped && segment != nullptr && has_free_floor(segment->rows.front())) {
        const Seconds first = paced_gap(*segment, segment->rows.front(), pace, closer);
        start               = std::max({t0 + breath, drop + shift, ready + shift - first});
    }

    // Ramps up to the roofs the next one starts on: time to reach the ramp's
    // lane, then its whole slope before the segment's first row (its roof).
    bool ramps = false;
    for (usize lane = 0; lane < cells.size(); ++lane) {
        if (entry.roof.at(lane) && !exit_.roof.at(lane)) {
            cells.at(lane).surface = Surface::Ramp;
            ramps                  = true;
        }
    }
    if (ramps) {
        const Seconds foot = std::max(
            t0 + settings_.roof_end,
            ready + shift + static_cast<Seconds>(settings_.reaction_time(Reaction::Normal)));
        add_row(block, foot, cells);
        const Seconds first = paced_gap(*segment, segment->rows.front(), pace, closer);
        start = std::max(start, foot + (heights_.ramp_length / flight_.start_speed) - first);
    }
    if (segment == nullptr) {
        start =
            std::max(ready, t0 + (block.transition() ? 3.0 : static_cast<Seconds>(settings_.rest)));
    }
    block.junction_rows = block.row_count;
    return start;
}

void World::start_transition(Block& block, Seconds t0) noexcept {
    // Uniform among the other biomes. Reuse the roof drop of a rest,
    // with no obstacle or incoming ramp during the three-second fade.
    const usize pick = route_.below(static_cast<u32>(eligible_.size() - 1));
    biome_           = pick >= biome_ ? pick + 1 : pick;
    block.next_biome = biome_;
    next_transition_ += settings_.biome_every;
    if (next_transition_ <= t0 + 3.0) {
        next_transition_ = t0 + settings_.biome_every;
    }
}

void World::place_next() noexcept {
    const u64     rank  = first_rank_ + count_;
    Block&        block = blocks_.at(rank % kRingSize);
    const Seconds t0    = next_time_;
    // The pace (C09, decision 3): the tempo of the block's rows and breath.
    const Progress pace = progress_at(settings_.tiers, start_time_ + t0);

    block.rank         = rank;
    block.tier         = 0;
    block.hardest      = 5;
    block.presents     = std::nullopt;
    block.tempo        = pace.tempo;
    block.biome        = biome_;
    block.next_biome   = biome_;
    i32        index   = kNoSegment;
    const auto opening = rank == 1 ? settings_.biomes.at(biome_).opening : std::nullopt;
    if (scripted_) {
        index = rank - 1 < script_size_ ? static_cast<i32>(script_.at(static_cast<usize>(rank - 1)))
                                        : kNoSegment;
    } else if (settings_.forced_segment) {
        index = *settings_.forced_segment;
    } else if (opening) {
        index                = *opening;
        const Segment& first = (*library_)[*opening];
        block.presents       = introduction(first, settings_.presentations, seen_, pace.unlocked);
        seen_ |= first.types;
    } else if (eligible_.size() > 1 && t0 >= next_transition_) {
        start_transition(block, t0);
    } else {
        index = choose(block, t0);
    }
    const Segment* segment =
        index != kNoSegment ? &(*library_)[static_cast<SegmentIndex>(index)] : nullptr;

    block.rank              = rank;
    block.segment           = index;
    block.time              = t0;
    block.start             = planned_distance(t0);
    block.reaction          = segment != nullptr ? segment->reaction : Reaction::Normal;
    block.intensity         = segment != nullptr ? segment->intensity : Intensity::Calm;
    block.row_count         = 0;
    block.obstacle_count    = 0;
    block.piece_count       = 0;
    block.coin_count        = 0;
    block.route_count       = 0;
    block.dropped_coins     = 0;
    block.power_up_count    = 0;
    block.dropped_power_ups = 0;

    // The junction (B2), then the segment's rows. The spacing brings the
    // first row closer (C09 T7), but not when the last segment ends on a
    // jump or a duck and the first row asks for one too: the time between
    // two such manoeuvres stays as written (GUIDE-TRONCONS §4, rule 2).
    const bool closer    = segment != nullptr && (exit_.free || segment->entry.free);
    Seconds    time      = junction(block, segment, pace, closer);
    block.first_row_time = time;
    if (segment != nullptr) {
        bool first = true;
        for (const Row& row : segment->rows) {
            time += paced_gap(*segment, row, pace, first && closer);
            add_row(block, time, row.cells);
            block.first_row_time = first ? time : block.first_row_time;
            first                = false;
        }
    }
    block.last_row_time = time;
    last_row_time_      = time;
    // The next junction's start, at the pace there.
    const Progress next = progress_at(settings_.tiers, start_time_ + last_row_time_);
    next_time_ =
        last_row_time_ + static_cast<Seconds>(settings_.junction_start * next.tempo * next.spacing);
    block.end = planned_distance(next_time_);

    // What the next one follows.
    exit_        = segment != nullptr ? segment->exit : Portal{};
    intense_run_ = block.intensity == Intensity::Intense ? intense_run_ + 1 : 0;
    if (block.intensity == Intensity::Calm) {
        last_calm_time_ = last_row_time_;
    }
    last_intensity_ = block.intensity;
    if (index != kNoSegment) {
        // Shifted right by one (std::ranges::shift_right is not in every
        // standard library yet).
        const auto kept = std::span(recent_families_).first(recent_families_.size() - 1);
        std::ranges::copy_backward(kept, recent_families_.end());
        recent_families_.front() = family_of_.at(static_cast<usize>(index));
    }
    last_segment_ = index;

    lay_out(block);
    // The last row's coins of the block before, now that what follows them
    // is known; then this block's others. In this order, the power-up
    // places are lit in the order the plane reaches them.
    Block&      before = blocks_.at((rank - 1) % kRingSize);
    const usize lit    = before.power_up_count;
    lay_out_coins(before, &block);
    light_power_ups(before, lit);
    lay_out_coins(block, nullptr);
    light_power_ups(block, 0);
    count_ += 1;
}

void World::add_obstacle(Block& block, PieceKind kind, AssetId model, u32 variant, Vec3d front,
                         sim::QuarterTurn turn, Approach approach) noexcept {
    if (block.piece_count >= kMaxBlockPieces || block.obstacle_count >= kMaxBlockObstacles) {
        return;
    }
    Piece piece{
        .approach = approach,
        .kind     = kind,
        .model    = model,
        .variant  = variant,
        .position = front,
        .turn     = turn,
        .stretch  = 1.0f,
        .obstacle = {},
    };
    if (const auto shape = shapes_->find(model, variant)) {
        // Its front (the boxes' nearest face) on the row.
        const Box bounds = quarter_turned(shapes_->bounds(*shape), static_cast<u32>(turn));
        piece.position.z -= static_cast<f64>(bounds.min.z);
        const auto x                = static_cast<f32>(piece.position.x);
        const u16  i                = block.obstacle_count++;
        block.obstacle_pieces.at(i) = block.piece_count;
        piece.obstacle              = {static_cast<u32>(block.rank * kIdsPerBlock) + i + 1};
        block.obstacles.at(i)       = {
            .id       = piece.obstacle,
            .shape    = *shape,
            .position = piece.position,
            .turn     = turn,
            .velocity = {},
            .epoch    = 0.0,
            .lanes    = sim::lane_mask(x + bounds.min.x, x + bounds.max.x, flight_.lanes),
        };
        block.fronts.at(i) = piece.position.z + static_cast<f64>(bounds.min.z);
        block.backs.at(i)  = piece.position.z + static_cast<f64>(bounds.max.z);
    }
    block.pieces.at(block.piece_count++) = piece;
}

void World::add_surface(Block& block, i32 lane, usize first, usize last) noexcept {
    const Kit&    kit     = kits_.at(block.biome);
    const Surface surface = block.rows.at(first).at(static_cast<usize>(lane)).surface;
    const f64     x       = static_cast<f64>(sim::lane_x(lane, flight_.lanes));
    const f64     base    = -static_cast<f64>(heights_.cut);
    f64           z       = block.z(first);
    const f64     end     = last + 1 < block.row_count ? block.z(last + 1) : block.end;
    Random        random(mix64(seed_, (block.rank * kSaltsPerRank) + kModelSalt + first * 8 +
                                          static_cast<u64>(lane)));
    const auto    put = [&](PieceKind kind, AssetId model, u32 variant, f64 depth, f64 stretch) {
        if (block.piece_count >= kMaxBlockPieces) {
            return;
        }
        block.pieces.at(block.piece_count++) = {
            .kind     = kind,
            .model    = model,
            .variant  = variant,
            .position = {x, base, z + (0.5 * depth * stretch)},
            .turn     = sim::QuarterTurn::None,
            .stretch  = static_cast<f32>(stretch),
            .obstacle = {},
        };
        z += depth * stretch;
    };

    if (surface == Surface::LowStep || surface == Surface::HighStep ||
        surface == Surface::TopStep) {
        // A step's model, as many times as it takes, stretched to fit.
        u32 variant = 2; // the third step
        if (surface == Surface::LowStep) {
            variant = 0;
        } else if (surface == Surface::HighStep) {
            variant = 1;
        }
        const f64  depth   = kit.step_depth;
        const auto count   = std::max(1.0, std::round((end - z) / depth));
        const f64  stretch = (end - z) / (count * depth);
        for (i32 i = 0; i < static_cast<i32>(count); ++i) {
            put(PieceKind::Step, kit.models.step, variant, depth, stretch);
        }
        return;
    }
    if (surface == Surface::Ramp) {
        put(PieceKind::Ramp, kit.models.ramp, random.below(2), heights_.ramp_length, 1.0);
    }
    // Sections of a long building, the longest that fit, the last one
    // stretched a little to end where the roof does.
    while (!kit.roof_depths.empty() && end - z > 0.5 && block.piece_count < kMaxBlockPieces) {
        const f64 left = end - z;
        usize     pick = kit.roof_depths.size() - 1;
        for (usize i = 0; i < kit.roof_depths.size(); ++i) {
            if (static_cast<f64>(kit.roof_depths[i]) <= left) {
                pick = i;
                break;
            }
        }
        const auto depth   = static_cast<f64>(kit.roof_depths[pick]);
        const f64  stretch = left <= depth * kMaxStretch ? left / depth : 1.0;
        put(PieceKind::Roof, kit.models.roof, kit.roof_variants[pick], depth, stretch);
    }
}

void World::lay_out(Block& block) noexcept {
    const auto rows = static_cast<usize>(block.row_count);

    // The long buildings and the stairs, lane by lane.
    for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
        const auto at = [&](usize row) { return block.rows.at(row).at(static_cast<usize>(lane)); };
        for (usize row = 0; row < rows; ++row) {
            const Surface surface = at(row).surface;
            if (!is_raised(surface)) {
                continue;
            }
            usize last = row;
            while ((surface == Surface::Roof || surface == Surface::Ramp) && last + 1 < rows &&
                   at(last + 1).surface == Surface::Roof) {
                ++last;
            }
            add_surface(block, lane, row, last);
            row = last;
        }
    }

    // The obstacles, row by row (ids along z).
    Random random(mix64(seed_, (block.rank * kSaltsPerRank) + kModelSalt));
    for (usize row = 0; row < rows; ++row) {
        lay_out_row(block, row, random);
    }
}

void World::lay_out_coins(Block& block, const Block* next) noexcept {
    for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
        lay_out_lane_coins(block, lane, next);
    }
}

namespace {

// What the cell of a row asks, along z: where the plane must act (its
// take-off, where it starts ducking, where it must have left the lane),
// where its own coins start (the take-off, the plane down) and where it
// rides again.
struct Manoeuvre {
    Need need  = Need::Free;
    f64  cue   = 0.0;
    f64  coins = 0.0;
    f64  done  = 0.0;
};

// The manoeuvres of a lane, from a block's rows on into the next block's
// (`next`, when placed): what shapes its coins.
class LaneMoves {
public:
    LaneMoves(const Block& block, const Block* next, i32 lane, const sim::FlightSettings& flight,
              const CoinSettings& coins, Seconds start_time) noexcept
        : block_(&block), next_(next), lane_(lane), flight_(&flight), coins_(&coins),
          start_time_(start_time) {}

    [[nodiscard]] f32 speed(const Block& in, usize row) const noexcept {
        return flight_->speed_at(start_time_ + in.time + static_cast<Seconds>(in.row_time.at(row)));
    }

    [[nodiscard]] Manoeuvre at(const Block& in, usize row) const noexcept {
        const auto  l    = static_cast<usize>(lane_);
        const f64   z    = in.z(row);
        const auto  v    = static_cast<f64>(speed(in, row));
        const Cell& cell = in.rows.at(row).at(l);
        const Need  need = need_of(cell, in.rows.at(row > 0 ? row - 1 : row).at(l));
        // The z extent of what stands in the cell (its front is on the row).
        const f64 front = z;
        f64       back  = z;
        for (usize i = 0; i < in.obstacle_count; ++i) {
            if ((in.obstacles.at(i).lanes & (1u << static_cast<u32>(lane_))) != 0 &&
                std::fabs(in.fronts.at(i) - z) < 0.5) {
                back = std::max(back, in.backs.at(i));
            }
        }
        const auto reach = static_cast<f64>(coins_->under_reach);
        switch (need) {
        case Need::Jump: {
            // The middle of the jump over the obstacle's: its top comes a
            // little before (the rise is quicker than the fall), the plane
            // clears the obstacle by as long on the way up as on the way down.
            const f64 take_off = ((front + back) / 2.0) - (v * 0.5 * flight_->jump_time());
            return Manoeuvre{
                need,
                take_off,
                take_off,
                take_off + (v * flight_->jump_time()),
            };
        }
        case Need::Duck:
            return Manoeuvre{
                need,
                front - reach - (v * flight_->duck_down_time),
                front - reach,
                back + reach + (v * flight_->duck_up_time),
            };
        case Need::Wall: return Manoeuvre{need, z - reach, z - reach, back + reach};
        case Need::Free: break;
        }
        return Manoeuvre{need, z, z, z};
    }

    // Where the line of a cell's coins ends: its stretch, but `clearance`
    // before the next manoeuvre in the lane, unless coins lead on into it
    // (cells of coins all the way, and something to jump or duck under)
    // and they may `join` it (a power-up's stretch never does).
    [[nodiscard]] f64 line_end(usize row, bool join = true) const noexcept {
        const f64  end   = row + 1 < block_->row_count ? block_->z(row + 1) : block_->end;
        bool       chain = true;
        const auto then  = ahead(row, [&](const Block& in, usize r) {
            chain = chain && &in == block_ &&
                    in.rows.at(r).at(static_cast<usize>(lane_)).extra == Extra::Coins;
        });
        if (!then) {
            return end;
        }
        // A marked cell can lose its arc when the next jump comes too
        // soon. Only lead into a manoeuvre the plane can finish.
        const bool joined = join && chain && then->move.need != Need::Wall &&
                            fits(then->row, then->move, then->speed);
        // Flight advances by whole ticks, including the end of the clearance.
        const auto clear = static_cast<f64>(coins_->clearance * then->speed) +
                           (then->move.need == Need::Wall ? kStep * then->speed : 0.0);
        return std::min(end, joined ? then->move.coins : then->move.cue - clear);
    }

    struct Stretch {
        usize row;
        f64   from;
        f64   to;
    };

    // A power-up never joins a manoeuvre. Normally it sits inside the
    // marked cell. At speed the gap can shrink past the clearance, so
    // use the end of the approach in the same lane when it is free.
    [[nodiscard]] Stretch power_up_stretch(usize row, const Manoeuvre& move,
                                           f64 busy) const noexcept {
        const f64     z    = block_->z(row);
        const f64     to   = move.need == Need::Free ? line_end(row, false) : z;
        const auto    lane = static_cast<usize>(lane_);
        const Stretch original{row, std::max(z, busy), to};
        const f32     v = speed(*block_, row);
        if (to > z || move.need != Need::Free || v <= flight_->speed_at(0.0)) {
            return original;
        }
        const Surface before = block_->rows.at(row - 1).at(lane).surface;
        const Surface here   = block_->rows.at(row).at(lane).surface;
        if (before == Surface::Tower && here == Surface::Floor) {
            // Enter this lane only after clearing the back of the tower.
            const f64 ready = at(*block_, row - 1).done + (flight_->lane_change_time * v);
            return {row - 1, std::max(ready, busy), to};
        }
        if (before != here) {
            return original;
        }
        const f64 from = std::max(block_->z(row - 1), busy);
        // If still falling from the previous roof, use its clear end
        // before the drop instead of putting the pickup in mid-air.
        if (row == block_->junction_rows && to <= from && row > 1 &&
            block_->rows[0].at(lane).surface == Surface::Roof) {
            return {0, block_->start, block_->z(1)};
        }
        return {row - 1, from, to};
    }

    // An arc or low line must finish before the next manoeuvre.
    [[nodiscard]] bool fits(usize row, const Manoeuvre& move, f32 speed) const noexcept {
        const auto then = ahead(row, [](const Block&, usize) {});
        // The plane lands on a whole tick. Leave one for rounding each
        // take-off before a second jump can be accepted.
        return !then || move.done + (2.0 * kStep * speed) <= then->move.cue;
    }

private:
    struct Ahead {
        usize     row;
        Manoeuvre move;
        f32       speed = 0.0f;
    };

    // The first manoeuvre after `row`, the next block's first rows counted;
    // `visit` sees each cell on the way, that one included.
    template <typename Visit>
    [[nodiscard]] std::optional<Ahead> ahead(usize row, const Visit& visit) const noexcept {
        const auto in_block = [&](const Block& in, usize from) -> std::optional<Ahead> {
            for (usize r = from; r < in.row_count; ++r) {
                visit(in, r);
                if (const Manoeuvre then = at(in, r); then.need != Need::Free) {
                    return Ahead{.row = r, .move = then, .speed = speed(in, r)};
                }
            }
            return std::nullopt;
        };
        if (auto found = in_block(*block_, row + 1)) {
            return found;
        }
        return next_ != nullptr ? in_block(*next_, 0) : std::nullopt;
    }

    const Block*               block_;
    const Block*               next_;
    i32                        lane_;
    const sim::FlightSettings* flight_;
    const CoinSettings*        coins_;
    Seconds                    start_time_;
};

} // namespace

void World::lay_out_lane_coins(Block& block, i32 lane, const Block* next) noexcept {
    const auto      l    = static_cast<usize>(lane);
    const usize     last = block.row_count - 1u;
    const LaneMoves moves(block, next, lane, flight_, settings_.coins, start_time_);

    // Where the plane rides again after the cells so far: past what it
    // jumped or ducked under, down from a roof it fell off. The last row's
    // coins wait for the next block (`next`): what comes after them.
    // Row 0 is the junction's: no coins, the one before the first row.
    f64 busy = block.start;
    for (usize row = 1; row <= last; ++row) {
        const f64       z    = block.z(row);
        const f32       v    = moves.speed(block, row);
        const Cell&     cell = block.rows.at(row).at(l);
        const Manoeuvre move = moves.at(block, row);
        busy = std::max(busy, landing(block, row, lane, heights_, flight_.fall_gravity(), v));
        const bool now = next == nullptr ? row < last : row == last;
        if (now && cell.extra == Extra::Coins && move.need != Need::Wall) {
            const auto route = [&](CoinPath path, f64 from, f64 to) {
                if (from >= to) {
                    return;
                }
                const Seconds time = block.time + static_cast<Seconds>(block.row_time.at(row)) +
                                     ((from - z) / static_cast<f64>(v));
                add_coin_route(block,
                               {
                                   .path = path,
                                   .lane = static_cast<u8>(lane),
                                   .row  = static_cast<u16>(row),
                                   .from = from,
                                   .to   = to,
                                   .time = time,
                               },
                               v);
            };
            // No arc nor low line for a plane still in the air there (off a
            // roof in the junction, say): it cannot take off nor duck yet;
            // nor for one still at it when it must act again. Once the plane
            // is down, a low line runs until it is up again past the
            // obstacle (its rise: the capture volume is taller).
            if (move.need != Need::Free && move.coins >= busy && moves.fits(row, move, v)) {
                route(move.need == Need::Jump ? CoinPath::Arc : CoinPath::Under, move.coins,
                      move.done);
            }
            route(CoinPath::Line, std::max({z, move.done, busy}), moves.line_end(row));
        }
        if (now && cell.extra == Extra::PowerUp) {
            const auto spot = moves.power_up_stretch(row, move, busy);
            add_power_up(block, lane, spot.row, spot.from, spot.to);
        }
        if (move.need == Need::Jump || move.need == Need::Duck) {
            busy = std::max(busy, move.done);
        }
    }
}

void World::add_coin_route(Block& block, const CoinRoute& route, f32 speed) noexcept {
    if (block.route_count >= kMaxBlockCoinRoutes) {
        block.dropped_coins += 1;
        return;
    }
    block.routes.at(block.route_count++) = route;

    const auto x    = static_cast<f64>(sim::lane_x(route.lane, flight_.lanes));
    const f32  ride = flight_.lanes.ground_height;
    const f32  base = surface_in(block, route.lane, route.from, heights_) + ride;
    const auto put  = [&](f64 z) {
        f32 y = surface_in(block, route.lane, z, heights_) + ride;
        if (route.path == CoinPath::Arc) {
            y = base +
                flight_.jump_lift(static_cast<f32>((z - route.from) / static_cast<f64>(speed)));
        } else if (route.path == CoinPath::Under) {
            y -= flight_.lanes.duck_depth;
        }
        if (block.coin_count >= kMaxBlockCoins) {
            block.dropped_coins += 1;
            return;
        }
        block.coins.at(block.coin_count++) = {
            .centre = {x, static_cast<f64>(y), z},
            .path   = route.path,
            .lane   = route.lane,
        };
    };

    // On a grid along z from the block's start: a run of coins over several
    // routes keeps one spacing.
    const auto spacing = static_cast<f64>(settings_.coins.spacing);
    const auto first   = static_cast<i64>(std::ceil((route.from - block.start) / spacing));
    const auto last = static_cast<i64>(std::ceil((route.to - block.start) / spacing)); // excluded
    const u32  minimum = settings_.coins.min_shape_coins;
    if (route.path != CoinPath::Line && last - first < static_cast<i64>(minimum)) {
        // Too few for an arc or a low line to read: `minimum`, evenly
        // spread over it, each at the middle of its share.
        const f64 share = (route.to - route.from) / static_cast<f64>(minimum);
        for (u32 i = 0; i < minimum; ++i) {
            put(route.from + ((static_cast<f64>(i) + 0.5) * share));
        }
        return;
    }
    for (i64 k = first; k < last; ++k) {
        put(block.start + (static_cast<f64>(k) * spacing));
    }
}

void World::add_power_up(Block& block, i32 lane, usize row, f64 from, f64 to) noexcept {
    if (to <= from || block.power_up_count >= kMaxBlockPowerUps) {
        block.dropped_power_ups += 1;
        return;
    }
    // Halfway along its stretch: as far as it can be from what comes before
    // and after it in its lane.
    const f64     z  = 0.5 * (from + to);
    const Seconds at = block.time + static_cast<Seconds>(block.row_time.at(row));
    const f32     v  = flight_.speed_at(start_time_ + at);
    const f32     y  = surface_in(block, lane, z, heights_) + flight_.lanes.ground_height;
    block.power_ups.at(block.power_up_count++) = {
        .centre = {static_cast<f64>(sim::lane_x(lane, flight_.lanes)), static_cast<f64>(y), z},
        .kind   = PowerUp::Magnet,
        .lit    = false,
        .lane   = static_cast<u8>(lane),
        .row    = static_cast<u16>(row),
        .time   = at + ((z - block.z(row)) / static_cast<f64>(v)),
    };
}

void World::light_power_ups(Block& block, usize first) noexcept {
    const auto spots = std::span(block.power_ups).subspan(first, block.power_up_count - first);
    std::ranges::sort(spots, {}, &PowerUpSpot::time);
    const PowerUps kinds = settings_.power_ups.kinds;
    for (PowerUpSpot& spot : spots) {
        if (spot.time < next_power_up_ || kinds == 0) {
            continue;
        }
        // Any of the kinds but the last one (unless it is the only one).
        Random random(mix64(mix64(seed_, kPowerUpSalt), power_ups_lit_));
        std::array<PowerUp, kPowerUpCount> choices{};
        u32                                count = 0;
        for (usize k = 0; k < kPowerUpCount; ++k) {
            const auto kind = static_cast<PowerUp>(k);
            if ((kinds & power_up_bit(kind)) != 0 &&
                (k != last_power_up_ || std::popcount(kinds) == 1)) {
                choices.at(count++) = kind;
            }
        }
        spot.kind      = choices.at(random.below(count));
        spot.lit       = true;
        last_power_up_ = static_cast<u8>(spot.kind);
        power_ups_lit_ += 1;
        const PowerUpSettings& every = settings_.power_ups;
        next_power_up_ = spot.time + every.gap_min +
                         (static_cast<Seconds>(random.unit()) * (every.gap_max - every.gap_min));
    }
}

const PowerUpSpot* World::power_up(PowerUpRef power_up) const noexcept {
    if (power_up.block < first_rank_ || power_up.block >= first_rank_ + count_) {
        return nullptr;
    }
    const Block& block = blocks_.at(power_up.block % kRingSize);
    return power_up.index < block.power_up_count ? &block.power_ups.at(power_up.index) : nullptr;
}

void World::lay_out_row(Block& block, usize row, Random& random) noexcept {
    const Kit&         kit    = kits_.at(block.biome);
    const f64          base   = -static_cast<f64>(heights_.cut);
    const f64          z      = block.z(row);
    const Cells&       cells  = block.rows.at(row);
    u32                jib    = 0; // the crane's lanes
    f64                jib_y  = 0.0;
    u32                span   = 0; // the skybridge's lanes
    f64                span_y = 0.0;
    std::array<u32, 2> scaffold{}; // the low and the high scaffold's lanes
    std::array<f64, 2> scaffold_y{};
    for (i32 lane = 0; lane < sim::kLaneCount; ++lane) {
        const Cell& cell = cells.at(static_cast<usize>(lane));
        const f64   x    = static_cast<f64>(sim::lane_x(lane, flight_.lanes));
        const auto  y    = static_cast<f64>(heights_.height(cell.surface));
        switch (cell.thing) {
        case Thing::None: break;
        case Thing::Tower:
            add_obstacle(block, PieceKind::Tower, kit.models.tower,
                         random.below(kit.tower_variants), {x, base, z}, sim::QuarterTurn::None);
            break;
        case Thing::Mast:
            if (cell.surface == Surface::Roof) {
                add_obstacle(block, PieceKind::RoofMast, kit.models.roof_mast, 0, {x, y, z},
                             sim::QuarterTurn::None);
            } else {
                // From a low tower in the fog: its box starts at the floor,
                // so falling onto it is landing on it (C06).
                add_obstacle(block, PieceKind::Mast, kit.models.mast,
                             random.below(kit.mast_variants), {x, base, z}, sim::QuarterTurn::None);
            }
            break;
        case Thing::WaterTank:
            add_obstacle(block, PieceKind::WaterTank, kit.models.water_tank, 0, {x, y, z},
                         sim::QuarterTurn::None);
            break;
        case Thing::Helicopter: { // nose towards the plane
            const auto planned =
                start_time_ + block.time + static_cast<Seconds>(block.row_time.at(row));
            add_obstacle(
                block, PieceKind::Helicopter, kit.models.helicopter,
                random.below(kit.helicopter_variants),
                {x, y + static_cast<f64>(heights_.duck_bottom), z}, sim::QuarterTurn::Half,
                {.front    = z,
                 .duration = cell.slide == Slide::DriftLeft || cell.slide == Slide::DriftRight
                                 ? 3.2f
                                 : 2.0f,
                 .speed    = flight_.speed_at(planned),
                 .offset = static_cast<f32>(lane_change(cell.slide)) * flight_.lanes.lane_spacing});
            break;
        }
        case Thing::LoadedHelicopter:
            add_obstacle(block, PieceKind::LoadedHelicopter, kit.models.loaded_helicopter, 0,
                         {x, y + static_cast<f64>(heights_.load_bottom), z},
                         sim::QuarterTurn::Half);
            break;
        case Thing::CraneJib:
            jib |= 1u << static_cast<u32>(lane);
            jib_y = y;
            break;
        case Thing::Skybridge:
            span |= 1u << static_cast<u32>(lane);
            span_y = y;
            break;
        case Thing::LowScaffold:
        case Thing::HighScaffold: {
            const usize high = cell.thing == Thing::HighScaffold ? 1 : 0;
            scaffold.at(high) |= 1u << static_cast<u32>(lane);
            scaffold_y.at(high) = y;
            break;
        }
        }
    }
    if (span != 0) {
        add_skybridge(block, span, span_y + base, z, random);
    }
    for (const usize high : {0uz, 1uz}) {
        if (scaffold.at(high) != 0) {
            add_scaffold(block, high == 1, scaffold.at(high), scaffold_y.at(high) + base, z);
        }
    }
    if (jib == 0) {
        return;
    }
    // One crane: its mast beside the grid, on the side of the jib's lanes;
    // the model's jib points towards +x (the left), turned for the right.
    const u32  variant = std::popcount(jib) > 1 ? 1 : 0;
    const bool left    = (jib & 1u) != 0;
    const f64  edge    = (1.5 * static_cast<f64>(flight_.lanes.lane_spacing)) + kCraneMargin;
    const auto mast    = static_cast<f64>(kit.crane_mast_x.at(variant));
    add_obstacle(block, PieceKind::Crane, kit.models.crane, variant,
                 {left ? edge + mast : -edge - mast, jib_y + base, z},
                 left ? sim::QuarterTurn::Half : sim::QuarterTurn::None);
}

void World::add_skybridge(Block& block, u32 lanes, f64 y, f64 z, Random& random) noexcept {
    const Kit& kit = kits_.at(block.biome);
    // From its core beside the grid, on the side of an outer lane: the
    // model's core is on its +x side (the left), turned for the right. Over
    // the three lanes, it has a core on each side.
    const auto count   = std::popcount(lanes);
    AssetId    model   = kit.models.skybridge;
    u32        variant = static_cast<u32>(count - 1);
    f32        edge_x  = kit.skybridge_edge_x.at(variant);
    if (count == 1) {
        // Over one lane, the sign or the gondola as often as the bridge.
        switch (random.below(3)) {
        case 1:
            model   = kit.models.skybridge_sign;
            variant = 0;
            edge_x  = kit.sign_edge_x;
            break;
        case 2:
            model   = kit.models.skybridge_gondola;
            variant = 0;
            edge_x  = kit.gondola_edge_x;
            break;
        default: break;
        }
    }
    const bool left = (lanes & 1u) != 0;
    const f64  edge = 1.5 * static_cast<f64>(flight_.lanes.lane_spacing) - static_cast<f64>(edge_x);
    add_obstacle(block, PieceKind::Skybridge, model, variant, {left ? edge : -edge, y, z},
                 left ? sim::QuarterTurn::None : sim::QuarterTurn::Half);
}

void World::add_scaffold(Block& block, bool high, u32 lanes, f64 y, f64 z) noexcept {
    const Kit& kit = kits_.at(block.biome);
    // Like a skybridge: from its tower beside the grid on the side of an
    // outer lane, the model's tower on its +x side (the left), turned for
    // the right; over the three lanes, a tower on each side.
    const auto variant = static_cast<u32>(std::popcount(lanes) - 1);
    const bool left    = (lanes & 1u) != 0;
    const f64  edge    = (1.5 * static_cast<f64>(flight_.lanes.lane_spacing)) -
                         static_cast<f64>(kit.scaffold_edge_x.at(high ? 1 : 0).at(variant));
    add_obstacle(block, high ? PieceKind::HighScaffold : PieceKind::LowScaffold,
                 high ? kit.models.high_scaffold : kit.models.low_scaffold, variant,
                 {left ? edge : -edge, y, z},
                 left ? sim::QuarterTurn::None : sim::QuarterTurn::Half);
}

const Block* World::block_at(f64 z) const noexcept {
    for (u64 i = count_; i > 0; --i) {
        const Block& block = blocks_.at((first_rank_ + i - 1) % kRingSize);
        if (z >= block.start) {
            return &block;
        }
    }
    return nullptr;
}

const Coin* World::coin(CoinRef coin) const noexcept {
    if (coin.block < first_rank_ || coin.block >= first_rank_ + count_) {
        return nullptr;
    }
    const Block& block = blocks_.at(coin.block % kRingSize);
    return coin.index < block.coin_count ? &block.coins.at(coin.index) : nullptr;
}

bool TakenCoins::contains(CoinRef coin) const noexcept {
    const Slot& slot = slots_.at(coin.block % kRingSize);
    return slot.block == coin.block && coin.index < kMaxBlockCoins &&
           (slot.bits.at(coin.index / 64u) & (u64{1} << (coin.index % 64u))) != 0;
}

void TakenCoins::take(CoinRef coin, Seconds time, bool attracted) noexcept {
    G2T_ASSERT(coin.index < kMaxBlockCoins, "a coin of a block");
    Slot& slot = slots_.at(coin.block % kRingSize);
    if (slot.block != coin.block) {
        slot = {.block = coin.block, .bits = {}};
    }
    slot.bits.at(coin.index / 64u) |= u64{1} << (coin.index % 64u);
    recent_.at(recent_count_ % kRecent) = {.coin = coin, .time = time, .attracted = attracted};
    recent_count_ += 1;
}

const Piece* World::piece_of(sim::ObstacleId obstacle) const noexcept {
    const Piece* found = nullptr;
    for_each_block([&](const Block& block) {
        for (const Piece& piece : block.placed()) {
            if (piece.obstacle == obstacle) {
                found = &piece;
            }
        }
    });
    return found;
}

f32 World::surface(i32 lane, f64 z) const noexcept {
    const Block* block = block_at(z);
    if (block == nullptr || lane < 0 || lane >= sim::kLaneCount) {
        return 0.0f;
    }
    return surface_in(*block, lane, z, heights_);
}

f32 World::flank(i32 lane, f64 z) const noexcept {
    const Block* block = block_at(z);
    if (block == nullptr || lane < 0 || lane >= sim::kLaneCount) {
        return 0.0f;
    }
    const Surface kind = block->rows.at(block->row_at(z)).at(static_cast<usize>(lane)).surface;
    return is_climb(kind) ? heights_.roof : heights_.height(kind);
}

bool World::climbable(i32 lane, f64 z) const noexcept {
    const Block* block = block_at(z);
    if (block == nullptr || lane < 0 || lane >= sim::kLaneCount) {
        return false;
    }
    const usize   row  = block->row_at(z);
    const auto    at   = static_cast<usize>(lane);
    const Surface kind = block->rows.at(row).at(at).surface;
    if (kind != Surface::Roof || row == 0) {
        return is_climb(kind);
    }
    // The last rise of a stair is the leading edge of the roof itself.
    const Surface previous = block->rows.at(row - 1).at(at).surface;
    return previous == Surface::TopStep || previous == Surface::Ramp;
}

usize World::gather(f64 from, f64 to, Seconds /*time*/,
                    std::span<sim::Obstacle> out) const noexcept {
    usize count = 0;
    for_each_block([&](const Block& block) {
        if (block.start > to) {
            return;
        }
        for (usize i = 0; i < block.obstacle_count && count < out.size(); ++i) {
            if (block.backs.at(i) >= from && block.fronts.at(i) <= to) {
                auto& obstacle       = out[count++];
                obstacle             = block.obstacles.at(i);
                const auto& approach = block.pieces.at(block.obstacle_pieces.at(i)).approach;
                if (approach.offset != 0.0f) {
                    obstacle.position.x += approach.shift(plane_distance_);
                    const auto bounds = quarter_turned(shapes_->bounds(obstacle.shape),
                                                       static_cast<u32>(obstacle.turn));
                    const auto x      = static_cast<f32>(obstacle.position.x);
                    obstacle.lanes =
                        sim::lane_mask(x + bounds.min.x, x + bounds.max.x, flight_.lanes);
                }
            }
        }
    });
    return count;
}

} // namespace g2t::world
