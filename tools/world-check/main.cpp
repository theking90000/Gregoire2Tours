// world-check: the validator (C07, B4) over every segment of
// assets/world/segments.json, alone at 150 and 275 m/s, then over thousands
// of seeds along the game's speed curve; writes the measures, the paths and
// the layouts to build/world/segments-report.json for the gallery's board.
//
//     world-check [--root DIR] [--segments PATH] [--difficulty PATH] [--seeds N]
//                 [--first-seed K] [--seconds S] [--threads T] [--samples N]
//                 [--report PATH] [--progress-seconds S] [--start-time S] [--pairs 0]
//
// Each segment is checked at the tightest tempo it can meet at each speed
// (C09, decision 3): at 150 m/s, the tightest while the speed ramps up; at
// 275 m/s, the curve's tightest; and again at the loosest tempo. The seeds are played with the
// game's settings: assets/world/difficulty.json (C09), the speed curve, the tiers and their tempo;
// `--start-time` starts them that far into the progression (the plateau's tempo).
//
// Then the progression report (C09): the same seeds assembled over
// `--progress-seconds` (8 min) of play, minute by minute (no search).
//
// Exit code 1 when a segment or a seed has no way through (or the replay
// disagrees with the search), 2 when the inputs cannot be read.

#include <g2t/assets/catalog.hpp>
#include <g2t/core/asset_id.hpp>
#include <g2t/core/fixed_step.hpp>
#include <g2t/rules/game.hpp>
#include <g2t/view/biome_layout.hpp>
#include <g2t/view/collision_shapes.hpp>
#include <g2t/world/biome.hpp>
#include <g2t/world/feasibility.hpp>
#include <g2t/world/segment.hpp>
#include <g2t/world/world.hpp>

#include "json_writer.hpp"
#include "parallel.hpp"
#include "progression.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <limits>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <print>
#include <ranges>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <tuple>
#include <vector>

using namespace g2t;

namespace {

// States kept per step by the seeds' first search.
constexpr usize kNarrowStates = 100;

constexpr std::array<f32, 2>             kSpeeds{150.0f, 275.0f};
constexpr std::array<world::Reaction, 4> kClasses{
    world::Reaction::Wide,
    world::Reaction::Normal,
    world::Reaction::Tight,
    world::Reaction::Reflex,
};

struct Options {
    std::string root       = ".";
    std::string segments   = "assets/world/segments.json";
    std::string difficulty = "assets/world/difficulty.json";
    // Not under assets/: the report is for the gallery, never shipped.
    std::string report           = "build/world/segments-report.json";
    u64         seeds            = 2000;
    u64         first            = 1;
    f64         seconds          = 180.0;
    u32         threads          = 0;     // 0: one per core
    u64         samples          = 3;     // seeds laid out in the report for the gallery
    f64         progress_seconds = 480.0; // the progression report's games (C09)
    f64         start_time       = 0.0;   // the seeds' games start this late (C09)
    bool        pairs            = true;  // `--pairs 0`: not the pairs' check (quicker tries)
};

[[nodiscard]] std::optional<Options> read_options(std::span<char*> args) {
    Options options;
    for (usize i = 1; i < args.size(); ++i) {
        const std::string_view name = args[i];
        if (i + 1 >= args.size()) {
            std::println(stderr, "world-check: {} needs a value", name);
            return std::nullopt;
        }
        const std::string value = args[++i];
        if (name == "--root") {
            options.root = value;
        } else if (name == "--segments") {
            options.segments = value;
        } else if (name == "--difficulty") {
            options.difficulty = value;
        } else if (name == "--report") {
            options.report = value;
        } else if (name == "--seeds") {
            options.seeds = std::strtoull(value.c_str(), nullptr, 10);
        } else if (name == "--first-seed") {
            options.first = std::strtoull(value.c_str(), nullptr, 10);
        } else if (name == "--seconds") {
            options.seconds = std::strtod(value.c_str(), nullptr);
        } else if (name == "--threads") {
            options.threads = static_cast<u32>(std::strtoul(value.c_str(), nullptr, 10));
        } else if (name == "--samples") {
            options.samples = std::strtoull(value.c_str(), nullptr, 10);
        } else if (name == "--progress-seconds") {
            options.progress_seconds = std::strtod(value.c_str(), nullptr);
        } else if (name == "--start-time") {
            options.start_time = std::strtod(value.c_str(), nullptr);
        } else if (name == "--pairs") {
            options.pairs = value != "0";
        } else {
            std::println(stderr, "world-check: unknown option {}", name);
            return std::nullopt;
        }
    }
    if (options.threads == 0) {
        options.threads = std::max(1u, std::thread::hardware_concurrency());
    }
    return options;
}

// A path of the options: as given when absolute, else under the root.
[[nodiscard]] std::string resolve(const Options& options, const std::string& path) {
    return path.starts_with('/') ? path : options.root + "/" + path;
}

[[nodiscard]] std::optional<std::string> read_file(const std::string& path) {
    const std::ifstream file(path, std::ios::binary);
    if (!file.good()) {
        std::println(stderr, "world-check: cannot read {}", path);
        return std::nullopt;
    }
    std::ostringstream text;
    text << file.rdbuf();
    return text.str();
}

using tools::in_parallel;

[[nodiscard]] f64 seconds_since(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<f64>(std::chrono::steady_clock::now() - start).count();
}

// ------------------------------------------------------------ inputs

struct Kit {
    std::string        biome;
    world::PieceModels pieces;
};

struct Inputs {
    view::CollisionShapes shapes;
    world::SegmentLibrary library;
    // The game's (C09): the speed curve, the tiers.
    sim::FlightSettings  flight;
    world::WorldSettings world;
    // The tempos each segment is checked at (C09): the tightest at each of
    // kSpeeds (while the speed ramps up for the first, the curve's for the
    // second: a lane change's window is shorter at a lower speed and a
    // tighter tempo), and the curve's loosest.
    // The space between two segments goes the same way: the breaths' scale
    // and the spacing, tightest at each speed (the pairs' check).
    std::array<world::Tier, kSpeeds.size()> tightest{};
    f32                                     loosest = 1.0f;
    // The models' bounds (C25 T5: what rises highest in the lanes).
    std::shared_ptr<const assets::Catalog> catalog;
    // One entry per segment, including openings and test-only biomes.
    std::vector<std::vector<Kit>> kits;
};

[[nodiscard]] std::optional<Inputs> load(const Options& options) {
    const auto catalog_text    = read_file(options.root + "/assets/catalog.json");
    const auto segments_text   = read_file(resolve(options, options.segments));
    const auto difficulty_text = read_file(resolve(options, options.difficulty));
    if (!catalog_text || !segments_text || !difficulty_text) {
        return std::nullopt;
    }
    sim::FlightSettings  flight;
    world::WorldSettings settings;
    if (const auto read =
            world::read_difficulty(*difficulty_text, "difficulty.json", flight, settings);
        !read) {
        std::println(stderr, "world-check: {}", read.error().message);
        return std::nullopt;
    }
    const auto catalog = assets::Catalog::parse(*catalog_text, "catalog.json");
    if (!catalog) {
        std::println(stderr, "world-check: {}", catalog.error().message);
        return std::nullopt;
    }
    auto shapes = view::collision_shapes(*catalog, asset_id("plane.airliner"));
    if (!shapes) {
        return std::nullopt;
    }
    auto library = world::SegmentLibrary::parse(*segments_text, "segments.json", flight);
    if (!library) {
        std::println(stderr, "world-check: {}", library.error().message);
        return std::nullopt;
    }
    // Tiers go in a straight line: the extremes are at tiers (or at the end
    // of the ramp).
    const auto    tempos  = settings.tiers | std::views::transform(&world::Tier::tempo);
    const f32     loosest = std::ranges::max(tempos);
    const Seconds ramp    = flight.speed_ramp_time;
    const auto    least   = [&](Seconds until) {
        const world::Progress end = world::progress_at(settings.tiers, until);
        world::Tier           tight{
            .tempo        = end.tempo,
            .breath_scale = end.breath_scale,
            .spacing      = end.spacing,
        };
        for (const world::Tier& tier : settings.tiers) {
            if (tier.at <= until) {
                tight.tempo        = std::min(tight.tempo, tier.tempo);
                tight.breath_scale = std::min(tight.breath_scale, tier.breath_scale);
                tight.spacing      = std::min(tight.spacing, tier.spacing);
            }
        }
        return tight;
    };
    const std::array tightest{least(ramp), least(std::numeric_limits<Seconds>::max())};
    return Inputs{
        .shapes   = *shapes,
        .library  = std::move(*library),
        .flight   = flight,
        .world    = std::move(settings),
        .tightest = tightest,
        .loosest  = loosest,
        .catalog  = std::make_shared<const assets::Catalog>(*catalog),
        .kits     = {},
    };
}

// What rises highest over the lanes (C25 T5: the afterburner soars over
// everything): the top of every piece placed up to `until` whose model
// reaches over the lanes (the plane's wings included), its model.
struct Highest {
    f32     top = -1e9f;
    AssetId model;
};

[[nodiscard]] Highest highest_in_lanes(const Inputs& inputs, world::World& world, f64 until) {
    const f32 reach = inputs.flight.lanes.lane_spacing -
                      inputs.shapes.plane_box.min.x; // the outer lanes and a wing
    Highest   highest;
    world.restart();
    const f64 start = world.start_distance();
    for (u32 k = 0; start + (400.0 * k) <= until + 800.0; ++k) {
        const f64 at = start + (400.0 * k);
        world.advance(at);
        world.for_each_piece(at - 400.0, at, [&](const world::Piece& piece) {
            const assets::Entry* entry = inputs.catalog->find(piece.model);
            if (entry == nullptr || piece.variant >= entry->variants.size()) {
                return;
            }
            const Box& box  = entry->variants[piece.variant].bounds;
            const f32  half = std::max({
                std::fabs(box.min.x),
                std::fabs(box.max.x),
                std::fabs(box.min.z),
                std::fabs(box.max.z),
            });
            if (std::fabs(static_cast<f32>(piece.position.x)) - half > reach) {
                return; // beside the lanes: the scenery
            }
            const f32 top = static_cast<f32>(piece.position.y) + box.max.y;
            if (top > highest.top) {
                highest = {.top = top, .model = piece.model};
            }
        });
    }
    return highest;
}

// `speed`: an index in kSpeeds, for a segment's check at its tightest tempo.
[[nodiscard]] world::CheckSettings check_settings(const Inputs& inputs, usize speed = 1,
                                                  const world::PieceModels& pieces = {}) {
    world::CheckSettings settings;
    settings.pieces              = pieces;
    settings.collision.plane_box = inputs.shapes.plane_box;
    const world::Tier& pace      = inputs.tightest.at(speed);
    settings.tempo               = pace.tempo;
    settings.breath_scale        = pace.breath_scale;
    settings.spacing             = pace.spacing;
    settings.jitter              = false;
    settings.coins               = rules::RulesSettings{}.coins.capture; // C11
    return settings;
}

// ------------------------------------------------------------ segments

struct Layout {
    std::vector<world::Piece> pieces;
    std::vector<world::Coin>  coins; // C11
    struct Span {
        i32                      segment       = world::kNoSegment;
        f64                      start         = 0.0;
        f64                      end           = 0.0;
        u8                       junction_rows = 0;
        std::vector<f64>         rows;  // z of each row
        std::vector<std::string> cells; // its cells: "## .. ##"
    };
    std::vector<Span> blocks;
};

// Every block placed by `world` from its start up to `until`, once each,
// once the block after it is placed (its last row's coins wait for it).
[[nodiscard]] Layout lay_out(world::World& world, f64 until) {
    Layout layout;
    u64    next_rank = 0;
    // Far enough ahead to place every block that starts before `until`.
    const auto steps = static_cast<int>(std::ceil((until - world.start_distance()) / 400.0)) + 2;
    for (int k = 0; k <= steps; ++k) {
        world.advance(world.start_distance() + (400.0 * k));
        u64 newest = 0;
        world.for_each_block([&](const world::Block& block) { newest = block.rank; });
        world.for_each_block([&](const world::Block& block) {
            if (block.rank != next_rank || block.rank == newest || block.start > until) {
                return;
            }
            next_rank += 1;
            Layout::Span span{
                .segment       = block.segment,
                .start         = block.start,
                .end           = block.end,
                .junction_rows = block.junction_rows,
                .rows          = {},
                .cells         = {},
            };
            for (usize row = 0; row < block.row_count; ++row) {
                span.rows.push_back(block.z(row));
                const world::Cells& cells = block.rows.at(row);
                span.cells.push_back(std::format("{} {} {}", world::notation(cells[0]),
                                                 world::notation(cells[1]),
                                                 world::notation(cells[2])));
            }
            layout.blocks.push_back(std::move(span));
            for (const world::Piece& piece : block.placed()) {
                layout.pieces.push_back(piece);
            }
            for (const world::Coin& coin : block.placed_coins()) {
                layout.coins.push_back(coin);
            }
        });
    }
    return layout;
}

struct SegmentResult {
    bool                                            blocked = false;
    std::array<world::SegmentCheck, kSpeeds.size()> checks;
    std::optional<world::Reaction> measured; // the widest class with a way through at both speeds
    Layout                         layout;   // alone at 150 m/s
    std::vector<std::string>       alerts;
    // The forced lane changes' windows, at each speed (C07 T7).
    std::array<std::vector<world::LaneWindow>, kSpeeds.size()> windows;
    u32                                                        estimated            = 0;
    f64                                                        obstacles_per_second = 0.0;
};

[[nodiscard]] bool passes(const world::SegmentCheck& check) {
    return check.result.feasible && !check.replay_problem && check.coins.problems.empty();
}

[[nodiscard]] u32 count_obstacles(const world::Segment& segment) {
    u32 count = 0;
    for (const world::Row& row : segment.rows) {
        for (const world::Cell& cell : row.cells) {
            count += cell.thing == world::Thing::None ? 0 : 1;
        }
    }
    return count;
}

// The difficulty the measures suggest (to confirm by the user; the curve
// itself is C09's): 1, plus two per manoeuvre a second that the simplest way
// asks at 150 m/s (a jump to the left is two manoeuvres), plus one per
// reaction class tighter than normal it needs with a real notice (wide and
// normal 0, tight 1, reflex 2).
[[nodiscard]] u32 estimate(const SegmentResult& result, const world::Segment& segment) {
    const auto index = static_cast<u32>(
        std::ranges::find(kClasses, result.measured.value_or(world::Reaction::Reflex)) -
        kClasses.begin());
    const u32                 tighter    = index > 1 ? index - 1 : 0;
    const world::Feasibility& slow       = result.checks[0].result;
    const u32                 manoeuvres = slow.lane_changes + slow.jumps + slow.ducks;
    const f32                 duration   = std::max(segment.duration(), 0.5f);
    const auto busy = static_cast<u32>(std::lround(2.0f * static_cast<f32>(manoeuvres) / duration));
    return std::clamp(1 + tighter + busy, 1u, 5u);
}

// The forced lane changes' windows at each speed (C07 T7), and an alert
// for each under its least reaction class.
void add_window_alerts(const Inputs& inputs, world::SegmentIndex index, const Kit& kit,
                       SegmentResult& result) {
    const world::WorldSettings world_settings;
    for (usize s = 0; s < kSpeeds.size(); ++s) {
        result.windows.at(s) = world::lane_windows(inputs.library, inputs.shapes.table, index,
                                                   kSpeeds.at(s), check_settings(inputs).collision,
                                                   inputs.tightest.at(s).tempo, kit.pieces);
        for (const world::LaneWindow& window : result.windows.at(s)) {
            const world::Reaction least = world::least_window(window);
            if (window.time + 0.005f >= world_settings.reaction_time(least)) {
                continue;
            }
            result.alerts.push_back(std::format(
                "row {} to {}, lane {} to {}: {:.2f} s to change lanes at {:.0f} m/s, under the {} "
                "class{}",
                window.row, window.row + 1, world::lane_letter(window.from),
                world::lane_letter(window.to), window.time, kSpeeds.at(s), world::name(least),
                window.follows ? " (right after another change)" : ""));
        }
    }
}

// At the loosest tempo too: wider gaps can break a way (a jump from roof
// to roof).
void add_loose_alerts(const Inputs& inputs, world::SegmentIndex index, const Kit& kit,
                      SegmentResult& result) {
    if (inputs.loosest <= std::max(inputs.tightest[0].tempo, inputs.tightest[1].tempo)) {
        return;
    }
    const std::array     script{index};
    world::CheckSettings loose = check_settings(inputs, 1, kit.pieces);
    loose.tempo                = inputs.loosest;
    loose.breath_scale         = 1.0f;
    loose.spacing              = 1.0f;
    for (const f32 speed : kSpeeds) {
        const world::SegmentCheck check =
            world::check_segments(inputs.library, inputs.shapes.table, script, speed, loose);
        if (!passes(check)) {
            result.blocked    = true;
            const auto reason = check.result.blocked ? check.result.blocked->reason : "no way";
            const auto failure =
                check.coins.problems.empty() ? reason : check.coins.problems.front().reason;
            result.alerts.push_back(std::format("at tempo {:.2f} and {:.0f} m/s, {}",
                                                inputs.loosest, speed,
                                                check.replay_problem.value_or(failure)));
        }
    }
}

[[nodiscard]] SegmentResult check_segment(const Inputs& inputs, world::SegmentIndex index,
                                          const Kit& kit) {
    SegmentResult    result;
    const std::array script{index};
    for (usize s = 0; s < kSpeeds.size(); ++s) {
        result.checks.at(s) =
            world::check_segments(inputs.library, inputs.shapes.table, script, kSpeeds.at(s),
                                  check_settings(inputs, s, kit.pieces));
    }
    // The measured class: the widest that passes with a real notice.
    for (const world::Reaction reaction : kClasses) {
        bool both = true;
        for (usize s = 0; s < kSpeeds.size() && both; ++s) {
            world::CheckSettings settings = check_settings(inputs, s, kit.pieces);
            settings.notice               = true;
            settings.reaction             = reaction;
            both = world::check_segments(inputs.library, inputs.shapes.table, script, kSpeeds.at(s),
                                         settings)
                       .result.feasible;
        }
        if (both) {
            result.measured = reaction;
            break;
        }
    }
    result.blocked = !std::ranges::all_of(result.checks, passes);
    add_loose_alerts(inputs, index, kit, result);
    sim::FlightSettings flight;
    flight.start_speed = kSpeeds[0];
    flight.top_speed   = kSpeeds[0];
    world::WorldSettings tight;
    tight.tiers                       = {inputs.tightest[0]};
    tight.biomes.front().scene.pieces = kit.pieces;
    tight.breath_jitter               = 0.0f;
    world::World world(inputs.library, inputs.shapes.table, flight, tight);
    world.reset_script(script, 0.0);
    result.layout = lay_out(world, result.checks[0].until);

    const world::Segment& segment = inputs.library[index];
    result.estimated              = estimate(result, segment);
    result.obstacles_per_second =
        static_cast<f64>(count_obstacles(segment)) / std::max(segment.duration(), 0.5f);
    for (usize s = 0; s < kSpeeds.size(); ++s) {
        const world::SegmentCheck& check = result.checks.at(s);
        if (!check.result.feasible) {
            result.alerts.push_back(check.result.blocked ? check.result.blocked->reason : "");
        } else if (check.replay_problem) {
            result.alerts.push_back(
                std::format("at {:.0f} m/s, {}", kSpeeds.at(s), *check.replay_problem));
        }
        if (check.result.capped && !check.result.feasible) {
            result.alerts.push_back(std::format("search capped at {:.0f} m/s", kSpeeds.at(s)));
        }
        for (const world::CoinProblem& problem : check.coins.problems) {
            result.alerts.push_back(
                std::format("at {:.0f} m/s, {}", kSpeeds.at(s), problem.reason));
        }
    }
    if (result.measured && static_cast<u8>(*result.measured) > static_cast<u8>(segment.reaction)) {
        result.alerts.push_back(std::format("needs a reaction class tighter than declared ({})",
                                            world::name(*result.measured)));
    }
    add_window_alerts(inputs, index, kit, result);
    if (std::abs(static_cast<i32>(result.estimated) - static_cast<i32>(segment.difficulty)) > 1) {
        result.alerts.push_back(std::format("estimated difficulty {} far from declared {}",
                                            result.estimated, segment.difficulty));
    }
    return result;
}

[[nodiscard]] SegmentResult check_kits(const Inputs& inputs, world::SegmentIndex index) {
    // The gallery shows one example per grid. Failures and diagnostics
    // from every other applicable kit count just as much.
    const auto& kits   = inputs.kits.at(index);
    auto        result = check_segment(inputs, index, kits.front());
    for (const auto& kit : std::span(kits).subspan(1)) {
        const auto other = check_segment(inputs, index, kit);
        result.blocked |= other.blocked;
        for (const auto& alert : other.alerts) {
            result.alerts.push_back(std::format("[{}] {}", kit.biome, alert));
        }
    }
    return result;
}

// Two segments of different families almost alike: the same cells row by
// row (or mirrored), gaps within a fifth of a second.
[[nodiscard]] bool alike(const world::Segment& a, const world::Segment& b, bool mirrored) {
    if (a.rows.size() != b.rows.size()) {
        return false;
    }
    for (usize r = 0; r < a.rows.size(); ++r) {
        const world::Row& x = a.rows[r];
        const world::Row& y = b.rows[r];
        if (std::abs(x.gap - y.gap) > 0.2f) {
            return false;
        }
        for (usize lane = 0; lane < 3; ++lane) {
            const world::Cell& u = x.cells.at(lane);
            const world::Cell& v = y.cells.at(mirrored ? 2 - lane : lane);
            if (u.surface != v.surface || u.thing != v.thing) {
                return false;
            }
        }
    }
    return true;
}

void add_similarity_alerts(const world::SegmentLibrary& library,
                           std::vector<SegmentResult>&  results) {
    const auto segments = library.segments();
    for (usize i = 0; i < segments.size(); ++i) {
        for (usize j = i + 1; j < segments.size(); ++j) {
            if (segments[i].family == segments[j].family) {
                continue;
            }
            if (alike(segments[i], segments[j], false) || alike(segments[i], segments[j], true)) {
                results[j].alerts.push_back(
                    std::format("almost the same as \"{}\"", segments[i].id));
            }
        }
    }
}

// ------------------------------------------------------------ seeds

struct SeedFailure {
    u64         seed = 0;
    std::string reason;
};

// Every segment followed by every other (C09, the user's request at pause
// 1): the junctions at the tightest pace of each speed (tempo, breaths,
// spacing, no jitter): a way through each (as the seeds: a real notice is
// too strict for some junctions at tempo 0.9, see C09's file).
struct PairFailure {
    std::string first;
    std::string second;
    f32         speed = 0.0f;
    std::string reason;
};

struct PairRun {
    std::vector<PairFailure> failures;
    u64                      checked = 0;
    f64                      seconds = 0.0;
};

[[nodiscard]] std::optional<PairFailure>
check_pair(const Inputs& inputs, const std::array<world::SegmentIndex, 2>& script, usize s,
           const Kit& kit) {
    // Narrow first, as the seeds; wide only when that finds no way.
    world::CheckSettings settings = check_settings(inputs, s, kit.pieces);
    settings.max_states           = kNarrowStates;
    world::SegmentCheck check =
        world::check_segments(inputs.library, inputs.shapes.table, script, kSpeeds.at(s), settings);
    if (!check.result.feasible && check.result.capped) {
        check = world::check_segments(inputs.library, inputs.shapes.table, script, kSpeeds.at(s),
                                      check_settings(inputs, s, kit.pieces));
    }
    if (check.result.feasible && !check.replay_problem) {
        return std::nullopt;
    }
    return PairFailure{
        .first  = std::format("[{}] {}", kit.biome, inputs.library[script[0]].id),
        .second = inputs.library[script[1]].id,
        .speed  = kSpeeds.at(s),
        .reason = check.replay_problem.value_or(check.result.blocked ? check.result.blocked->reason
                                                                     : "no way"),
    };
}

[[nodiscard]] PairRun check_pairs(const Inputs& inputs, const Options& options) {
    PairRun     run;
    std::mutex  lock;
    const auto  started = std::chrono::steady_clock::now();
    const usize count   = inputs.library.size();
    in_parallel(count * count, options.threads, [&](usize i) {
        const std::array script{
            static_cast<world::SegmentIndex>(i / count),
            static_cast<world::SegmentIndex>(i % count),
        };
        const auto check_kit = [&](const Kit& kit) {
            for (usize speed = 0; speed < kSpeeds.size(); ++speed) {
                if (auto failure = check_pair(inputs, script, speed, kit)) {
                    const std::scoped_lock guard(lock);
                    run.failures.push_back(std::move(*failure));
                }
            }
        };
        // Test a shared junction under every kit that can actually produce
        // it. Disjoint segments only meet across a transition in play;
        // retain the synthetic tight-junction stress test in both kits.
        const auto& from   = inputs.kits[script[0]];
        const auto& to     = inputs.kits[script[1]];
        bool        shared = false;
        for (const auto& kit : from) {
            if (std::ranges::find(to, kit.pieces, &Kit::pieces) != to.end()) {
                check_kit(kit);
                shared = true;
            }
        }
        if (!shared) {
            for (const auto& kit : from) {
                check_kit(kit);
            }
            for (const auto& kit : to) {
                check_kit(kit);
            }
        }
    });
    run.checked = count * count;
    std::ranges::sort(run.failures, {}, [](const PairFailure& failure) {
        return std::tie(failure.first, failure.second, failure.speed);
    });
    run.seconds = seconds_since(started);
    return run;
}

struct SeedRun {
    std::vector<SeedFailure> failures;
    u64                      coins     = 0; // checked (C11)
    u64                      coin_runs = 0;
    // The power-ups (C25): places flown, and the lit ones' times of flight:
    // the first of each seed, the gaps between two.
    u64     power_ups = 0;
    u64     lit       = 0;
    Seconds first_sum = 0.0;
    u64     firsts    = 0;
    Seconds gap_sum   = 0.0;
    u64     gaps      = 0;
    Seconds gap_least = 1e9;
    Seconds gap_most  = 0.0;
    // Every gap (C25 T6: the long waits, beyond the mean), and where the
    // longest was: its seed and the time it ended.
    std::vector<Seconds> gap_list;
    u64                  gap_most_seed = 0;
    Seconds              gap_most_at   = 0.0;
    // What rises highest over the lanes (C25 T5), and where.
    Highest highest;
    u64     highest_seed = 0;
    usize   most_states  = 0;
    u64     capped       = 0;
    u64     retried      = 0;   // the narrow search found no way
    f64     seconds      = 0.0; // wall time
};

[[nodiscard]] SeedRun check_seeds(const Inputs& inputs, const Options& options,
                                  const world::WorldSettings& route) {
    SeedRun    run;
    std::mutex lock;
    const auto started  = std::chrono::steady_clock::now();
    const auto settings = check_settings(inputs);
    in_parallel(options.seeds, options.threads, [&](usize i) {
        const u64    seed = options.first + i;
        world::World world(inputs.library, inputs.shapes.table, inputs.flight, route);
        world.reset(seed, 0.0, options.start_time);
        const f64 until = world.planned_distance(options.seconds);
        // A narrow search first: a way it finds is a way (it is replayed);
        // only a narrow search that finds none is redone wide.
        world::CheckSettings narrow = settings;
        narrow.max_states           = kNarrowStates;
        auto       result           = world::check(world, until, narrow);
        const bool retried          = !result.feasible && result.capped;
        if (retried) {
            result = world::check(world, until, settings);
        }
        std::optional<std::string> problem;
        if (!result.feasible) {
            problem = result.blocked->reason;
        } else if (auto replayed = world::replay(world, result.path, until, settings.collision)) {
            problem = std::move(replayed);
        }
        // Every coin on a way through (C11).
        const world::CoinCheck coins = world::check_coins(world, until, *settings.coins, settings);
        if (!problem && !coins.problems.empty()) {
            problem = coins.problems.front().reason;
        }
        const Highest          highest = highest_in_lanes(inputs, world, until);
        const std::scoped_lock guard(lock);
        if (highest.top > run.highest.top) {
            run.highest      = highest;
            run.highest_seed = seed;
        }
        run.coins += coins.coins;
        run.coin_runs += coins.runs;
        run.power_ups += coins.power_ups;
        run.lit += coins.lit.size();
        if (!coins.lit.empty()) {
            run.first_sum += coins.lit.front();
            run.firsts += 1;
        }
        for (usize k = 1; k < coins.lit.size(); ++k) {
            const Seconds gap = coins.lit[k] - coins.lit[k - 1];
            run.gap_sum += gap;
            run.gaps += 1;
            run.gap_least = std::min(run.gap_least, gap);
            run.gap_list.push_back(gap);
            if (gap > run.gap_most) {
                run.gap_most      = gap;
                run.gap_most_seed = seed;
                run.gap_most_at   = coins.lit[k];
            }
        }
        run.most_states = std::max(run.most_states, result.most_states);
        run.capped += result.capped ? 1 : 0;
        run.retried += retried ? 1 : 0;
        if (problem) {
            run.failures.push_back({.seed = seed, .reason = *problem});
        }
    });
    std::ranges::sort(run.failures, {}, &SeedFailure::seed);
    std::ranges::sort(run.gap_list);
    run.seconds = seconds_since(started);
    return run;
}

// The gap that `share` of the gaps do not exceed (the gaps sorted).
[[nodiscard]] Seconds gap_share(const SeedRun& run, f64 share) noexcept {
    if (run.gap_list.empty()) {
        return 0.0;
    }
    const auto at = static_cast<usize>(share * static_cast<f64>(run.gap_list.size() - 1));
    return run.gap_list[at];
}

struct SeedSample {
    u64                world_seed = 0;
    Layout             layout;
    world::Feasibility result;
    std::vector<Vec3d> trail;
};

[[nodiscard]] SeedSample sample_seed(const Inputs& inputs, u64 seed, f64 seconds) {
    SeedSample sample;
    sample.world_seed = seed;
    world::World world(inputs.library, inputs.shapes.table, inputs.flight, inputs.world);
    world.reset(seed, 0.0);
    const f64            until    = world.planned_distance(seconds);
    const auto           settings = check_settings(inputs);
    world::CheckSettings narrow   = settings;
    narrow.max_states             = kNarrowStates;
    sample.result                 = world::check(world, until, narrow);
    if (sample.result.feasible) {
        (void)world::replay(world, sample.result.path, until, settings.collision, &sample.trail);
    }
    world.restart();
    sample.layout = lay_out(world, until);
    return sample;
}

// ------------------------------------------------------------ report

[[nodiscard]] std::string_view path_name(world::CoinPath path) noexcept {
    switch (path) {
    case world::CoinPath::Line: return "line";
    case world::CoinPath::Arc: return "arc";
    case world::CoinPath::Under: return "under";
    }
    return "?";
}

// Each coin: x, y, z of its centre (where the plane takes it), its path.
void write_coins(tools::JsonWriter& json, std::span<const world::Coin> coins) {
    json.key("coins").open('[');
    for (const world::Coin& coin : coins) {
        json.open('[')
            .number(coin.centre.x, 1)
            .number(coin.centre.y, 1)
            .number(coin.centre.z, 1)
            .text(path_name(coin.path))
            .close();
    }
    json.close();
}

void write_pieces(tools::JsonWriter& json, const assets::Catalog& catalog,
                  std::span<const world::Piece> pieces) {
    json.key("pieces").open('[');
    for (const world::Piece& piece : pieces) {
        const auto* entry = catalog.find(piece.model);
        json.open('[')
            .text(entry != nullptr ? std::string_view(entry->name) : "?")
            .integer(piece.variant)
            .number(piece.position.x, 2)
            .number(piece.position.y, 2)
            .number(piece.position.z, 2)
            .integer(static_cast<i64>(piece.turn))
            .number(piece.stretch, 3)
            .close();
    }
    json.close();
}

void write_layout(tools::JsonWriter& json, const Inputs& inputs, const Layout& layout) {
    json.key("blocks").open('[');
    for (const Layout::Span& span : layout.blocks) {
        json.open('{');
        json.key("segment");
        if (span.segment == world::kNoSegment) {
            json.null();
        } else {
            json.text(inputs.library[static_cast<world::SegmentIndex>(span.segment)].id);
        }
        json.key("start").number(span.start, 2).key("end").number(span.end, 2);
        json.key("junctionRows").integer(span.junction_rows);
        json.key("rows").open('[');
        for (const f64 z : span.rows) {
            json.number(z, 2);
        }
        json.close();
        json.key("cells").open('[');
        for (const std::string& cells : span.cells) {
            json.text(cells);
        }
        json.close().close();
    }
    json.close();
    write_pieces(json, *inputs.catalog, layout.pieces);
    write_coins(json, layout.coins);
}

void write_path(tools::JsonWriter& json, const world::Feasibility& result,
                std::span<const Vec3d> trail) {
    json.key("path").open('[');
    for (const world::Decision& decision : result.path) {
        json.open('{')
            .key("step")
            .integer(decision.step)
            .key("move")
            .text(world::name(decision.move));
        if (decision.step < trail.size()) {
            json.key("z").number(trail[decision.step].z, 1);
        }
        json.close();
    }
    json.close();
    // The plane every tenth of a second: x, y, z.
    json.key("trail").open('[');
    for (usize i = 0; i < trail.size(); i += 6) {
        json.open('[').number(trail[i].x, 1).number(trail[i].y, 1).number(trail[i].z, 1).close();
    }
    json.close();
}

void write_check(tools::JsonWriter& json, const world::SegmentCheck& check) {
    const world::Feasibility& r = check.result;
    json.open('{');
    json.key("feasible").boolean(r.feasible && !check.replay_problem);
    if (r.blocked) {
        json.key("reason").text(r.blocked->reason).key("row").integer(r.blocked->row);
    }
    if (check.replay_problem) {
        json.key("reason").text(*check.replay_problem);
    }
    json.key("laneChanges").integer(r.lane_changes).key("jumps").integer(r.jumps);
    json.key("ducks").integer(r.ducks).key("roofTime").number(r.roof_time, 2);
    json.key("routes").integer(r.routes).key("states").integer(static_cast<i64>(r.most_states));
    json.key("until").number(check.until, 1);
    json.key("coins").integer(static_cast<i64>(check.coins.coins));
    json.key("coinRuns").integer(static_cast<i64>(check.coins.runs));
    json.key("powerUps").integer(static_cast<i64>(check.coins.power_ups));
    write_path(json, r, check.trail);
    json.close();
}

void write_rows(tools::JsonWriter& json, const world::Segment& segment) {
    json.key("rows").open('[');
    for (const world::Row& row : segment.rows) {
        json.open('{').key("gap").number(row.gap, 2).key("cells").open('[');
        for (const world::Cell& cell : row.cells) {
            json.text(world::notation(cell));
        }
        json.close().close();
    }
    json.close();
}

void write_strings(tools::JsonWriter& json, std::string_view name,
                   std::span<const std::string> values) {
    json.key(name).open('[');
    for (const std::string& value : values) {
        json.text(value);
    }
    json.close();
}

void write_segment(tools::JsonWriter& json, const Inputs& inputs, const world::Segment& segment,
                   const SegmentResult& result) {
    json.open('{');
    json.key("id").text(segment.id).key("family").text(segment.family);
    json.key("variant").text(segment.variant).key("idea").text(segment.idea);
    write_strings(json, "motifs", segment.motifs);
    write_strings(json, "biomes", segment.biomes);
    json.key("difficulty").integer(segment.difficulty);
    json.key("intensity").text(world::name(segment.intensity));
    json.key("reaction").text(world::name(segment.reaction));
    json.key("duration").number(segment.duration(), 2);
    write_rows(json, segment);
    json.key("measured").open('{');
    json.key("reaction");
    if (result.measured) {
        json.text(world::name(*result.measured));
    } else {
        json.null();
    }
    json.key("difficulty").integer(result.estimated);
    json.key("obstaclesPerSecond").number(result.obstacles_per_second, 2);
    json.close();
    json.key("checks").open('{');
    for (usize s = 0; s < kSpeeds.size(); ++s) {
        json.key(std::format("{:.0f}", kSpeeds.at(s)));
        write_check(json, result.checks.at(s));
    }
    json.close();
    json.key("windows").open('[');
    for (usize w = 0; w < result.windows[0].size(); ++w) {
        const world::LaneWindow& window = result.windows[0].at(w);
        json.open('{').key("row").integer(window.row);
        json.key("from").integer(window.from).key("to").integer(window.to);
        json.key("follows").boolean(window.follows).key("times").open('[');
        for (usize s = 0; s < kSpeeds.size(); ++s) {
            const auto& at = result.windows.at(s);
            json.number(w < at.size() ? at[w].time : 0.0f, 2);
        }
        json.close().close();
    }
    json.close();
    write_strings(json, "alerts", result.alerts);
    json.key("layout").open('{');
    write_layout(json, inputs, result.layout);
    json.close();
    json.close();
}

template <typename Key>
void write_counts(tools::JsonWriter& json, std::string_view name,
                  const std::map<Key, u32>& counts) {
    json.key(name).open('{');
    for (const auto& [key, count] : counts) {
        if constexpr (std::is_integral_v<Key>) {
            json.key(std::to_string(key)).integer(count);
        } else {
            json.key(key).integer(count);
        }
    }
    json.close();
}

void write_lot(tools::JsonWriter& json, const world::SegmentLibrary& library) {
    std::map<std::string, u32> motifs;
    std::map<std::string, u32> families;
    std::map<std::string, u32> intensities;
    std::map<std::string, u32> reactions;
    std::map<u32, u32>         difficulties;
    for (const world::Segment& segment : library.segments()) {
        for (const std::string& motif : segment.motifs) {
            motifs[motif] += 1;
        }
        families[segment.family] += 1;
        intensities[std::string(world::name(segment.intensity))] += 1;
        reactions[std::string(world::name(segment.reaction))] += 1;
        difficulties[segment.difficulty] += 1;
    }
    json.key("lot").open('{');
    json.key("segments").integer(static_cast<i64>(library.size()));
    json.key("families").integer(static_cast<i64>(families.size()));
    write_counts(json, "motifs", motifs);
    write_counts(json, "intensities", intensities);
    write_counts(json, "reactions", reactions);
    write_counts(json, "difficulties", difficulties);
    json.close();
}

void write_seeds(tools::JsonWriter& json, const Inputs& inputs, const Options& options,
                 const SeedRun& run, std::span<const SeedSample> samples) {
    json.key("seeds").open('{');
    json.key("count").integer(static_cast<i64>(options.seeds));
    json.key("first").integer(static_cast<i64>(options.first));
    json.key("seconds").number(options.seconds, 1);
    json.key("wallSeconds").number(run.seconds, 1);
    json.key("mostStates").integer(static_cast<i64>(run.most_states));
    json.key("capped").integer(static_cast<i64>(run.capped));
    json.key("retried").integer(static_cast<i64>(run.retried));
    json.key("coins").integer(static_cast<i64>(run.coins));
    json.key("coinRuns").integer(static_cast<i64>(run.coin_runs));
    json.key("powerUps").open('{');
    json.key("places").integer(static_cast<i64>(run.power_ups));
    json.key("lit").integer(static_cast<i64>(run.lit));
    json.key("meanFirst")
        .number(run.firsts > 0 ? run.first_sum / static_cast<f64>(run.firsts) : 0.0, 1);
    json.key("meanGap").number(run.gaps > 0 ? run.gap_sum / static_cast<f64>(run.gaps) : 0.0, 1);
    json.key("leastGap").number(run.gaps > 0 ? run.gap_least : 0.0, 1);
    json.key("mostGap").number(run.gap_most, 1);
    json.key("gap90").number(gap_share(run, 0.9), 1);
    json.key("gap99").number(gap_share(run, 0.99), 1);
    json.key("mostGapSeed").integer(static_cast<i64>(run.gap_most_seed));
    json.key("mostGapAt").number(run.gap_most_at, 1);
    json.close();
    json.key("failures").open('[');
    for (const SeedFailure& failure : run.failures) {
        json.open('{').key("seed").integer(static_cast<i64>(failure.seed));
        json.key("reason").text(failure.reason).close();
    }
    json.close();
    json.key("samples").open('[');
    for (const SeedSample& sample : samples) {
        json.open('{').key("seed").integer(static_cast<i64>(sample.world_seed));
        json.key("feasible").boolean(sample.result.feasible);
        write_layout(json, inputs, sample.layout);
        write_path(json, sample.result, sample.trail);
        json.close();
    }
    json.close();
    json.close();
}

[[nodiscard]] bool write_report(const std::string& path, const std::string& text) {
    std::error_code ignored;
    std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ignored);
    std::ofstream file(path, std::ios::binary);
    file << text;
    if (!file.good()) {
        std::println(stderr, "world-check: cannot write {}", path);
        return false;
    }
    return true;
}

// Two biomes can share both the grids and the collision models. Check
// each distinct combination once, in manifest order.
[[nodiscard]] bool index_kits(Inputs& inputs, const world::WorldSettings& route,
                              std::span<const std::string> names) {
    inputs.kits.resize(inputs.library.size());
    for (usize i = 0; i < inputs.library.size(); ++i) {
        const auto& segment = inputs.library.segments()[i];
        auto&       kits    = inputs.kits[i];
        for (usize j = 0; j < route.biomes.size(); ++j) {
            const auto& layout = route.biomes[j];
            if ((segment.in_biome(layout.segments) || layout.opening == i) &&
                std::ranges::find(kits, layout.scene.pieces, &Kit::pieces) == kits.end()) {
                kits.push_back({names[j], layout.scene.pieces});
            }
        }
        if (kits.empty()) {
            std::println(stderr, "world-check: no biome uses segment {}", segment.id);
            return false;
        }
    }
    return true;
}

[[nodiscard]] bool has_start(const world::World& probe, usize biome,
                             const world::BiomeLayout& layout) {
    bool has_segment = false;
    probe.for_each_block([&](const world::Block& block) {
        if (block.rank == 1 && block.biome == biome && block.segment != world::kNoSegment) {
            const auto index = static_cast<world::SegmentIndex>(block.segment);
            has_segment      = layout.opening ? *layout.opening == index
                                              : probe.library()[index].in_biome(layout.segments);
        }
    });
    return has_segment;
}

// The full sample below follows normal play. Also start a small sample
// in each biome, including test-only scenery, so no start is left to chance.
[[nodiscard]] bool check_biomes(Inputs& inputs, const Options& options) {
    const auto root = options.root + "/assets/world/";
    const auto data = read_file(root + "biomes.json");
    if (!data) {
        return false;
    }
    const auto list = world::read_biomes(*data, "biomes.json");
    if (!list) {
        std::println(stderr, "world-check: {}", list.error().message);
        return false;
    }
    auto names = list->playable;
    names.insert(names.end(), list->tests.begin(), list->tests.end());
    auto route = inputs.world;
    route.biomes.clear();
    for (const auto& name : names) {
        const auto path = std::format("{}biomes/{}.json", root, name);
        const auto file = read_file(path);
        if (!file) {
            return false;
        }
        const auto biome = world::read_biome(*file, path);
        if (!biome || biome->name != name) {
            std::println(stderr, "world-check: {}",
                         biome ? "wrong biome in " + path : biome.error().message);
            return false;
        }
        auto layout = view::biome_layout(*biome, inputs.library, *inputs.catalog);
        if (!layout) {
            std::println(stderr, "world-check: {}", layout.error().message);
            return false;
        }
        route.biomes.push_back(std::move(*layout));
    }
    if (!index_kits(inputs, route, names)) {
        return false;
    }
    inputs.world.biomes = route.biomes;
    inputs.world.biomes.resize(list->playable.size());
    auto sample  = options;
    sample.seeds = std::min<usize>(20, options.seeds);
    for (usize i = 0; i < names.size(); ++i) {
        route.first_biome = i;
        route.biome_every = 10.0;
        world::World probe(inputs.library, inputs.shapes.table, inputs.flight, route);
        probe.reset(options.first, 0);
        if (!has_start(probe, i, route.biomes[i])) {
            std::println(stderr, "world-check: no starting segment for {}", names.at(i));
            return false;
        }
        const auto run = check_seeds(inputs, sample, route);
        std::println("biome {}: {} seeds, {} blocked", names.at(i), sample.seeds,
                     run.failures.size());
        for (const auto& failure : run.failures) {
            std::println(stderr, "BLOCKED seed {}: {}", failure.seed, failure.reason);
        }
        if (!run.failures.empty()) {
            return false;
        }
    }
    return true;
}

} // namespace

int main(int argc, char** argv) {
    const auto options = read_options(std::span(argv, static_cast<usize>(argc)));
    if (!options) {
        return 2;
    }
    auto inputs = load(*options);
    if (!inputs) {
        return 2;
    }
    if (!check_biomes(*inputs, *options)) {
        return 1;
    }
    const world::SegmentLibrary& library = inputs->library;

    const auto                 started = std::chrono::steady_clock::now();
    std::vector<SegmentResult> results(library.size());
    in_parallel(library.size(), options->threads, [&](usize i) {
        results[i] = check_kits(*inputs, static_cast<world::SegmentIndex>(i));
    });
    add_similarity_alerts(library, results);
    const f64 segment_seconds = seconds_since(started);

    const PairRun           pairs = options->pairs ? check_pairs(*inputs, *options) : PairRun{};
    const SeedRun           run   = check_seeds(*inputs, *options, inputs->world);
    std::vector<SeedSample> samples(std::min(options->samples, options->seeds));
    in_parallel(samples.size(), options->threads,
                [&](usize i) { samples[i] = sample_seed(*inputs, options->first + i, 60.0); });

    const tools::Progression progression = tools::measure_progression(
        library, inputs->shapes.table, inputs->flight, inputs->world,
        {
            .first        = options->first,
            .seeds        = options->seeds,
            .seconds      = options->progress_seconds,
            .threads      = options->threads,
            .plateau_from = std::max(0.0, options->progress_seconds - 120.0),
        });

    tools::JsonWriter json;
    json.open('{').key("version").integer(1);
    json.key("speeds").open('[').number(kSpeeds[0]).number(kSpeeds[1]).close();
    json.key("segments").open('[');
    for (usize i = 0; i < library.size(); ++i) {
        write_segment(json, *inputs, library.segments()[i], results[i]);
    }
    json.close();
    write_lot(json, library);
    write_seeds(json, *inputs, *options, run, samples);
    tools::write_progression(json, progression);
    json.close();
    if (!write_report(resolve(*options, options->report), json.str())) {
        return 2;
    }

    u32 blocked = 0;
    u32 alerts  = 0;
    for (usize i = 0; i < library.size(); ++i) {
        const bool ok = !results[i].blocked;
        blocked += ok ? 0 : 1;
        alerts += static_cast<u32>(results[i].alerts.size());
        for (const std::string& alert : results[i].alerts) {
            std::println("{} {}: {}", ok ? "alert" : "BLOCKED", library.segments()[i].id, alert);
        }
    }
    tools::print_progression(progression);
    for (const PairFailure& failure : pairs.failures) {
        std::println("BLOCKED pair {} then {} at {:.0f} m/s: {}", failure.first, failure.second,
                     failure.speed, failure.reason);
    }
    for (const SeedFailure& failure : run.failures) {
        std::println("BLOCKED seed {}: {}", failure.seed, failure.reason);
    }
    // The afterburner soars over everything (C25 T5): its belly over the
    // highest top in the lanes.
    const f32            belly    = inputs->flight.soar_height + inputs->shapes.plane_box.min.y;
    const bool           too_high = run.highest.top >= belly;
    const assets::Entry* highest  = inputs->catalog->find(run.highest.model);
    std::println("{}afterburner: the highest in the lanes at {:.1f} m ({}, seed {}); its belly "
                 "at {:.1f} m",
                 too_high ? "BLOCKED " : "", run.highest.top,
                 highest != nullptr ? highest->name : "?", run.highest_seed, belly);
    if (run.gaps > 0) {
        std::println("power-ups: {} lit of {} places flown; the first at {:.1f} s on average, then "
                     "one every {:.1f} s on average ({:.1f} to {:.1f} s; 9 in 10 within {:.1f} s, "
                     "99 in 100 within {:.1f} s; the longest in seed {}, to {:.1f} s) of planned "
                     "flight",
                     run.lit, run.power_ups,
                     run.first_sum / static_cast<f64>(std::max<u64>(run.firsts, 1)),
                     run.gap_sum / static_cast<f64>(run.gaps), run.gap_least, run.gap_most,
                     gap_share(run, 0.9), gap_share(run, 0.99), run.gap_most_seed, run.gap_most_at);
    }
    std::println("world-check: {} segments at 150 and 275 m/s (tempo {:.2f} and {:.2f}, and "
                 "{:.2f}) in {:.1f} s ({} blocked, {} alerts); {} pairs at the tightest junctions "
                 "in {:.1f} s ({} blocked); {} seeds x {:.0f} s of play from {:.0f} s in {:.1f} s "
                 "({} blocked, {} searched again wide, {} states at most; {} coins in {} runs "
                 "flown); report: {}",
                 library.size(), inputs->tightest[0].tempo, inputs->tightest[1].tempo,
                 inputs->loosest, segment_seconds, blocked, alerts, pairs.checked, pairs.seconds,
                 pairs.failures.size(), options->seeds, options->seconds, options->start_time,
                 run.seconds, run.failures.size(), run.retried, run.most_states, run.coins,
                 run.coin_runs, options->report);
    return blocked == 0 && pairs.failures.empty() && run.failures.empty() && !too_high ? 0 : 1;
}
