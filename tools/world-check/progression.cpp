#include "progression.hpp"

#include <g2t/core/random.hpp>

#include "parallel.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <format>
#include <optional>
#include <print>
#include <string>

namespace g2t::tools {

namespace {

// One seed's game, block by block.
struct SeedProgression {
    std::vector<MinuteTotals>                                 minutes;
    std::array<std::optional<f64>, world::kObstacleTypeCount> first{};
    std::array<bool, world::kObstacleTypeCount>               presented{};
    std::map<std::string, f64>                                plateau;
    std::map<std::string, std::map<std::string, f64>>         presenters;
    f64                                                       calm_gap    = 0.0;
    u64                                                       fingerprint = 0;
};

// A row where no lane is free: something to jump, duck or dodge in all three.
[[nodiscard]] bool full_width(const world::Cells& cells) noexcept {
    return std::ranges::all_of(cells, [](const world::Cell& cell) {
        return cell.thing != world::Thing::None || cell.surface == world::Surface::Tower;
    });
}

void hash_block(u64& hash, const world::Block& block) {
    const auto add  = [&](u64 value) { hash = mix64(hash, value); };
    const auto bits = [](f64 value) { return std::bit_cast<u64>(value); };
    add(block.rank);
    add(static_cast<u64>(static_cast<i64>(block.segment)));
    add(bits(block.start));
    add(bits(block.end));
    for (usize row = 0; row < block.row_count; ++row) {
        add(std::bit_cast<u32>(block.row_z.at(row)));
        for (const world::Cell& cell : block.rows.at(row)) {
            add((static_cast<u64>(cell.surface) << 8u) | static_cast<u64>(cell.thing));
        }
    }
    for (const world::Piece& piece : block.placed()) {
        add(piece.model.value);
        add(piece.variant);
        add(bits(piece.position.x));
        add(bits(piece.position.y));
        add(bits(piece.position.z));
        add(std::bit_cast<u32>(piece.stretch));
    }
}

// What one segment adds to its seed's measures.
class Counter {
public:
    Counter(SeedProgression& run, const ProgressionOptions& options)
        : run_(&run), options_(&options), families_(run.minutes.size()) {}

    void lead_in(const world::Block& block) noexcept { last_calm_ = block.last_row_time; }

    void segment(const world::Block& block, const world::Segment& segment, Seconds time,
                 usize minute) {
        MinuteTotals& totals = run_->minutes[minute];
        totals.segments += 1.0;
        totals.difficulty.at(std::clamp<usize>(segment.difficulty, 1, 5) - 1) += 1.0;
        totals.intensity.at(static_cast<usize>(segment.intensity)) += 1.0;
        totals.hardest_sum += block.hardest;
        totals.tempo_sum += block.tempo;
        for (usize t = 0; t < world::kObstacleTypeCount; ++t) {
            const auto type = static_cast<world::ObstacleType>(t);
            if ((segment.types & world::type_bit(type)) != 0) {
                totals.types.at(t) += 1.0;
                if (!run_->first.at(t)) {
                    run_->first.at(t)     = time;
                    run_->presented.at(t) = block.presents == type;
                }
            }
        }
        if (block.presents) {
            totals.presentations += 1.0;
            run_->presenters[std::string(world::name(*block.presents))][segment.id] += 1.0;
        }
        for (usize row = block.junction_rows; row < block.row_count; ++row) {
            totals.full_width_rows += full_width(block.rows.at(row)) ? 1.0 : 0.0;
        }
        if (last_row_) {
            const f64 breath = block.first_row_time - *last_row_;
            totals.breath_sum += breath;
            totals.breath_count += 1.0;
            totals.breath_least = std::min(totals.breath_least, breath);
        }
        last_row_ = block.last_row_time;
        if (segment.intensity == world::Intensity::Calm) {
            run_->calm_gap = std::max(run_->calm_gap, block.first_row_time - last_calm_);
            last_calm_     = block.last_row_time;
        }
        families_[minute][segment.family] += 1;
        if (time >= options_->plateau_from) {
            run_->plateau[segment.family] += 1.0;
        }
    }

    // The families seen in each minute: how many, the most repeated.
    void finish() {
        for (usize m = 0; m < run_->minutes.size(); ++m) {
            MinuteTotals& totals = run_->minutes[m];
            totals.distinct      = static_cast<f64>(families_[m].size());
            for (const auto& [family, count] : families_[m]) {
                totals.most_repeated = std::max(totals.most_repeated, static_cast<f64>(count));
            }
        }
    }

private:
    SeedProgression*                        run_;
    const ProgressionOptions*               options_;
    std::vector<std::map<std::string, u32>> families_;
    std::optional<Seconds>                  last_row_; // the previous segment's
    Seconds                                 last_calm_ = 0.0;
};

[[nodiscard]] SeedProgression follow(world::World& world, u64 seed,
                                     const ProgressionOptions& options) {
    SeedProgression run;
    run.minutes.resize(static_cast<usize>(std::ceil(options.seconds / 60.0)));
    Counter counter(run, options);

    world.reset(seed, 0.0);
    const world::SegmentLibrary& library = world.library();
    const f64                    until   = world.planned_distance(options.seconds);
    u64                          next    = 0;
    const auto                   visit   = [&](const world::Block& block) {
        if (block.rank != next || block.start > until) {
            return;
        }
        next += 1;
        hash_block(run.fingerprint, block);
        const Seconds time   = world.start_time() + block.first_row_time;
        const auto    minute = static_cast<usize>(time / 60.0);
        if (block.rank == 0) {
            counter.lead_in(block);
        } else if (minute < run.minutes.size() && block.segment == world::kNoSegment) {
            run.minutes[minute].rests += 1.0;
        } else if (minute < run.minutes.size()) {
            counter.segment(block, library[static_cast<world::SegmentIndex>(block.segment)], time,
                            minute);
        }
    };
    const f64 start = world.start_distance();
    for (u64 step = 0; start + (400.0 * static_cast<f64>(step)) < until + 400.0; ++step) {
        world.advance(start + (400.0 * static_cast<f64>(step)));
        world.for_each_block(visit);
    }
    counter.finish();
    return run;
}

void add(MinuteTotals& to, const MinuteTotals& from) {
    to.segments += from.segments;
    to.rests += from.rests;
    for (usize i = 0; i < to.difficulty.size(); ++i) {
        to.difficulty.at(i) += from.difficulty.at(i);
    }
    for (usize i = 0; i < to.intensity.size(); ++i) {
        to.intensity.at(i) += from.intensity.at(i);
    }
    for (usize i = 0; i < to.types.size(); ++i) {
        to.types.at(i) += from.types.at(i);
    }
    to.presentations += from.presentations;
    to.full_width_rows += from.full_width_rows;
    to.breath_sum += from.breath_sum;
    to.breath_count += from.breath_count;
    to.breath_least = std::min(to.breath_least, from.breath_least);
    to.hardest_sum += from.hardest_sum;
    to.tempo_sum += from.tempo_sum;
    to.distinct += from.distinct;
    to.most_repeated += from.most_repeated;
}

[[nodiscard]] f64 share(f64 part, f64 whole) noexcept {
    return whole > 0.0 ? 100.0 * part / whole : 0.0;
}

// Which segments presented each type.
void print_presenters(const Progression& progression) {
    std::println("  presented by (share of the type's presentations):");
    for (const auto& [type, segments] : progression.presenters) {
        f64 total = 0.0;
        for (const auto& [id, count] : segments) {
            total += count;
        }
        std::string line;
        for (const auto& [id, count] : segments) {
            line += std::format("{}{} {:.0f} %", line.empty() ? "" : ", ", id, share(count, total));
        }
        std::println("    {:<17} {}", type, line);
    }
}

// Each type's first appearance, and those met without a presentation.
void print_first_appearances(const Progression& progression, f64 seeds) {
    std::println("  first appearance (unlocked at s; s: mean, earliest, latest; seeds where it "
                 "appears; first in a presentation{}):",
                 progression.presentations ? "" : ", presentations off");
    std::string unpresented;
    for (usize i = 0; i < world::kObstacleTypeCount; ++i) {
        const TypeAppearance& first = progression.first.at(i);
        const auto            name  = world::name(static_cast<world::ObstacleType>(i));
        if (first.seeds == 0.0) {
            std::println("    {:<17} {:>5.1f}  never", name, progression.unlock_at.at(i));
            continue;
        }
        std::println("    {:<17} {:>5.1f}  {:>5.1f} {:>5.1f} {:>5.1f}  {:>3.0f} %  {:>3.0f} %{}",
                     name, progression.unlock_at.at(i), first.time_sum / first.seeds,
                     first.earliest, first.latest, share(first.seeds, seeds),
                     share(first.presented, first.seeds),
                     progression.known.at(i) ? "  (known)" : "");
        if (progression.presentations && !progression.known.at(i) &&
            first.presented < first.seeds) {
            unpresented += std::format("{}{} ({:.0f} %)", unpresented.empty() ? "" : ", ", name,
                                       100.0 - share(first.presented, first.seeds));
        }
    }
    if (progression.presentations) {
        std::println("  met without a presentation (share of seeds): {}",
                     unpresented.empty() ? "none" : unpresented);
        print_presenters(progression);
    }
}

} // namespace

Progression measure_progression(const world::SegmentLibrary& library, const sim::ShapeTable& shapes,
                                const sim::FlightSettings&  flight,
                                const world::WorldSettings& settings,
                                const ProgressionOptions&   options) {
    Progression measured;
    measured.options = options;
    measured.minutes.resize(static_cast<usize>(std::ceil(options.seconds / 60.0)));
    for (usize m = 0; m < measured.minutes.size(); ++m) {
        measured.speeds.push_back(flight.speed_at(60.0 * static_cast<f64>(m)));
    }
    measured.plateau_minutes = std::max(0.0, (options.seconds - options.plateau_from) / 60.0);
    for (usize t = 0; t < world::kObstacleTypeCount; ++t) {
        const auto bit  = world::type_bit(static_cast<world::ObstacleType>(t));
        const auto tier = std::ranges::find_if(
            settings.tiers, [&](const world::Tier& at) { return (at.unlocks & bit) != 0; });
        measured.unlock_at.at(t) = tier != settings.tiers.end() ? tier->at : 0.0;
        measured.known.at(t)     = (settings.presentations.known & bit) != 0;
    }
    measured.presentations = settings.presentations.enabled;
    std::vector<SeedProgression> runs(options.seeds);
    in_parallel(options.seeds, options.threads, [&](usize i) {
        world::World world(library, shapes, flight, settings);
        runs[i] = follow(world, options.first + i, options);
    });
    // In the seeds' order: the fingerprint does not depend on the threads.
    for (const SeedProgression& run : runs) {
        for (usize m = 0; m < measured.minutes.size(); ++m) {
            add(measured.minutes[m], run.minutes[m]);
        }
        for (usize t = 0; t < world::kObstacleTypeCount; ++t) {
            const std::optional<f64> appeared = run.first.at(t);
            if (!appeared) {
                continue;
            }
            TypeAppearance& first = measured.first.at(t);
            const f64       time  = *appeared;
            first.seeds += 1.0;
            first.time_sum += time;
            first.earliest = std::min(first.earliest, time);
            first.latest   = std::max(first.latest, time);
            first.presented += run.presented.at(t) ? 1.0 : 0.0;
        }
        for (const auto& [family, count] : run.plateau) {
            measured.plateau[family] += count;
        }
        for (const auto& [type, segments] : run.presenters) {
            for (const auto& [id, count] : segments) {
                measured.presenters[type][id] += count;
            }
        }
        measured.calm_gap_sum += run.calm_gap;
        measured.calm_gap_worst = std::max(measured.calm_gap_worst, run.calm_gap);
        measured.fingerprint    = mix64(measured.fingerprint, run.fingerprint);
    }
    return measured;
}

void print_progression(const Progression& progression) {
    const auto seeds = static_cast<f64>(std::max<u64>(progression.options.seeds, 1));
    std::println("progression: {} seeds x {:.0f} s (means per seed and minute; worlds fingerprint "
                 "{:#018x})",
                 progression.options.seeds, progression.options.seconds, progression.fingerprint);
    std::println("  min  m/s  tempo  hardest  segs  d1  d2  d3  d4  d5 %  calm stdy ints %  breath "
                 "(least) s  full-width  families  repeat  shown");
    for (usize m = 0; m < progression.minutes.size(); ++m) {
        const MinuteTotals& t = progression.minutes[m];
        std::println(
            "  {:>3}  {:>3.0f}  {:>5.2f}  {:>7.1f}  {:>4.1f} {:>3.0f} {:>3.0f} {:>3.0f} {:>3.0f} "
            "{:>3.0f}    {:>4.0f} {:>4.0f} {:>4.0f}    {:>5.2f} ({:>4.2f})  {:>10.1f}  "
            "{:>8.1f}  {:>6.2f}  {:>5.2f}",
            m, progression.speeds[m], t.segments > 0 ? t.tempo_sum / t.segments : 0.0,
            t.segments > 0 ? t.hardest_sum / t.segments : 0.0, t.segments / seeds,
            share(t.difficulty[0], t.segments), share(t.difficulty[1], t.segments),
            share(t.difficulty[2], t.segments), share(t.difficulty[3], t.segments),
            share(t.difficulty[4], t.segments), share(t.intensity[0], t.segments),
            share(t.intensity[1], t.segments), share(t.intensity[2], t.segments),
            t.breath_count > 0 ? t.breath_sum / t.breath_count : 0.0,
            t.breath_least < 1e8 ? t.breath_least : 0.0, t.full_width_rows / seeds,
            t.distinct / seeds, t.most_repeated / seeds, t.presentations / seeds);
    }
    std::println("  segments holding each type, per minute:");
    std::string header = "  min";
    for (usize i = 0; i < world::kObstacleTypeCount; ++i) {
        header += std::format(" {:>6.6}", world::name(static_cast<world::ObstacleType>(i)));
    }
    std::println("{}", header);
    for (usize m = 0; m < progression.minutes.size(); ++m) {
        std::string line = std::format("  {:>3}", m);
        for (const f64 count : progression.minutes[m].types) {
            line += std::format(" {:>6.2f}", count / seeds);
        }
        std::println("{}", line);
    }
    print_first_appearances(progression, seeds);
    std::println("  longest without a calm segment: {:.1f} s on average, {:.1f} s at worst",
                 progression.calm_gap_sum / seeds, progression.calm_gap_worst);
    if (progression.plateau_minutes > 0.0) {
        std::vector<std::pair<f64, std::string>> often;
        often.reserve(progression.plateau.size());
        for (const auto& [family, count] : progression.plateau) {
            often.emplace_back(count / (seeds * progression.plateau_minutes), family);
        }
        std::ranges::sort(often, std::greater{});
        std::string line;
        for (usize i = 0; i < std::min<usize>(often.size(), 8); ++i) {
            line += std::format("{}{} {:.2f}", i == 0 ? "" : ", ", often[i].second, often[i].first);
        }
        std::println("  plateau (from {:.0f} s): {} families, most often per minute: {}",
                     progression.options.plateau_from, often.size(), line);
    }
}

void write_progression(JsonWriter& json, const Progression& progression) {
    const auto seeds = static_cast<f64>(std::max<u64>(progression.options.seeds, 1));
    json.key("progression").open('{');
    json.key("seeds").integer(static_cast<i64>(progression.options.seeds));
    json.key("first").integer(static_cast<i64>(progression.options.first));
    json.key("seconds").number(progression.options.seconds, 1);
    json.key("fingerprint").text(std::format("{:#018x}", progression.fingerprint));
    json.key("minutes").open('[');
    for (usize m = 0; m < progression.minutes.size(); ++m) {
        const MinuteTotals& t = progression.minutes[m];
        json.open('{').key("minute").integer(static_cast<i64>(m));
        json.key("speed").number(progression.speeds[m], 1);
        json.key("segments").number(t.segments / seeds, 2);
        json.key("rests").number(t.rests / seeds, 2);
        json.key("hardest").number(t.segments > 0 ? t.hardest_sum / t.segments : 0.0, 2);
        json.key("tempo").number(t.segments > 0 ? t.tempo_sum / t.segments : 0.0, 3);
        json.key("difficulties").open('{');
        for (usize d = 0; d < t.difficulty.size(); ++d) {
            json.key(std::to_string(d + 1)).number(t.difficulty.at(d) / seeds, 2);
        }
        json.close();
        json.key("intensities").open('{');
        for (usize i = 0; i < t.intensity.size(); ++i) {
            json.key(world::name(static_cast<world::Intensity>(i)))
                .number(t.intensity.at(i) / seeds, 2);
        }
        json.close();
        json.key("types").open('{');
        for (usize i = 0; i < t.types.size(); ++i) {
            json.key(world::name(static_cast<world::ObstacleType>(i)))
                .number(t.types.at(i) / seeds, 2);
        }
        json.close();
        json.key("presentations").number(t.presentations / seeds, 2);
        json.key("fullWidthRows").number(t.full_width_rows / seeds, 2);
        json.key("breath").number(t.breath_count > 0 ? t.breath_sum / t.breath_count : 0.0, 2);
        json.key("leastBreath").number(t.breath_least < 1e8 ? t.breath_least : 0.0, 2);
        json.key("families").number(t.distinct / seeds, 2);
        json.key("mostRepeated").number(t.most_repeated / seeds, 2);
        json.close();
    }
    json.close();
    json.key("firstAppearance").open('{');
    for (usize i = 0; i < world::kObstacleTypeCount; ++i) {
        const TypeAppearance& first = progression.first.at(i);
        json.key(world::name(static_cast<world::ObstacleType>(i))).open('{');
        json.key("seeds").number(first.seeds / seeds, 3);
        if (first.seeds > 0.0) {
            json.key("mean").number(first.time_sum / first.seeds, 1);
            json.key("earliest").number(first.earliest, 1);
            json.key("latest").number(first.latest, 1);
            json.key("presented").number(first.presented / first.seeds, 3);
        }
        json.key("unlockedAt").number(progression.unlock_at.at(i), 1);
        json.key("known").boolean(progression.known.at(i));
        json.close();
    }
    json.close();
    json.key("presenters").open('{');
    for (const auto& [type, segments] : progression.presenters) {
        json.key(type).open('{');
        for (const auto& [id, count] : segments) {
            json.key(id).number(count / seeds, 3);
        }
        json.close();
    }
    json.close();
    json.key("calmGap").open('{');
    json.key("mean").number(progression.calm_gap_sum / seeds, 1);
    json.key("worst").number(progression.calm_gap_worst, 1);
    json.close();
    json.key("plateau").open('{');
    json.key("from").number(progression.options.plateau_from, 1);
    json.key("perMinute").open('{');
    for (const auto& [family, count] : progression.plateau) {
        json.key(family).number(
            progression.plateau_minutes > 0.0 ? count / (seeds * progression.plateau_minutes) : 0.0,
            3);
    }
    json.close().close();
    json.close();
}

} // namespace g2t::tools
