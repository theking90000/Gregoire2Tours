#pragma once

#include <g2t/core/math/box.hpp>
#include <g2t/core/types.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/world/segment.hpp>
#include <g2t/world/world.hpp>

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace g2t::world {

// The validator (C07, B4): proves that a way through the world exists, with
// time to react, in two stages.
//
// 1. A search over the player's decisions: every fixed step, each kept
//    state of the plane (the real sim::Flight, moved by Flight::advance)
//    may do nothing or decide (a lane or two, a jump, a duck, a jump or a
//    duck with a lane), but at most once per reaction time of the segment it
//    is in. A state that touches an obstacle's box (grown by a margin) or a
//    roof's front or flank is dropped; states alike are merged. What is
//    left at the end is a way through: the timed decisions of a path.
// 2. The path replayed in the real sim::Simulation over the world's ground
//    and obstacles: no contact but a landing may happen. If the replay
//    fails where the search succeeded, the search is wrong (a test fails).
//
//     world.reset(seed, 0.0);
//     const auto result = world::check(world, world.planned_distance(180.0), collision);
//     if (!result.feasible) log::error("{}", result.reason);

// A player's decision: one or two commands given at once.
enum class Move : u8 {
    Left,
    Right,
    TwoLeft,
    TwoRight,
    Jump,
    Duck,
    JumpLeft,
    JumpRight,
    DuckLeft,
    DuckRight,
};

inline constexpr usize kMoveCount = 10;

// A decision of a path, at the start of fixed step `step` (counted from the
// world's start: the plane's first step is 0).
struct Decision {
    u32  step = 0;
    Move move = Move::Left;
};

struct CheckSettings {
    // The plane's collision box and the step tolerance of the simulation.
    sim::CollisionSettings collision{};
    // Obstacle boxes are grown by this much (B4): a way through is never a
    // shave.
    f32 margin = 1.0f; // metres
    // The player decides on these steps only (a 20 Hz finger is plenty).
    u32 decision_steps = 3;
    // The reaction time to use everywhere, instead of each segment's own
    // class (to measure how tight a segment really is).
    std::optional<Reaction> reaction;
    // A real notice (C07 T7b): the player answers a row only once the one
    // before it is passed, a reaction time later; off, the search lets the
    // player act as early as it likes (feasibility: is there a way).
    bool notice = false;
    // States kept at most per step (the closest to being free to act
    // first); a search that needs more is reported.
    usize max_states = 3000;
    // The tempo the segments are laid out at (C09, decision 3): world-check
    // checks each one at the curve's tightest and loosest.
    f32 tempo = 1.0f;
    // The space between two segments (C09): the breaths' scale, the
    // spacing, and whether the breath's seeded jitter is added (none: the
    // tightest junctions).
    f32  breath_scale = 1.0f;
    f32  spacing      = 1.0f;
    bool jitter       = true;
    // The rules' capture volume of the coins (rules::CoinRules): when
    // given, check_segments flies the coins too (check_coins).
    std::optional<Box> coins;
    // Scripted checks build their own world. Use the same obstacle and
    // surface variants as the biome in which the script can be played.
    PieceModels pieces{};
};

// Why the search stopped, where it did.
struct Blocked {
    i32         segment = kNoSegment; // in the library; none in a junction or a rest
    i32         row     = 0;          // the segment's row, from 1 (0: its junction)
    f64         z       = 0.0;
    std::string reason; // readable: the segment, the row, what each lane ran into
};

struct Feasibility {
    bool                   feasible = false;
    std::optional<Blocked> blocked;   // when not feasible
    std::vector<Decision>  path;      // when feasible: a way through
    u32                    steps = 0; // flown
    // Measures of the path (B7): what it asks of the player.
    u32 lane_changes = 0;
    u32 jumps        = 0;
    u32 ducks        = 0;
    f32 roof_time    = 0.0f; // seconds on a roof
    // Distinct routes still alive at the end: states told apart by the
    // lane they were in at each row (a lower bound).
    u32   routes      = 0;
    usize most_states = 0;     // the search's widest step
    bool  capped      = false; // more than max_states at some step
};

// Searches a way through `world` (already reset: its start is the plane's)
// up to `until` (z).
[[nodiscard]] Feasibility check(World& world, f64 until, const CheckSettings& settings = {});

// Replays `path` in a sim::Simulation over `world` (reset again from its
// start) up to `until`: nullopt when the plane touches nothing but what it
// lands on, else what it ran into. `trail`, if given, gets the plane's
// position after each step (x, y, z).
[[nodiscard]] std::optional<std::string> replay(World& world, std::span<const Decision> path,
                                                f64 until, const sim::CollisionSettings& collision,
                                                std::vector<Vec3d>* trail = nullptr);

// A coin the plane cannot take on its way (C11, decision 2).
struct CoinProblem {
    i32         segment = kNoSegment; // in the library
    i32         row     = 0;          // the segment's row of the coins' cell, from 1
    i32         lane    = 0;
    f64         z       = 0.0;
    std::string reason; // readable: the segment, the row, the lane, what went wrong
};

struct CoinCheck {
    usize coins  = 0; // checked
    usize routes = 0;
    usize runs   = 0; // routes that follow on in a lane, flown at once
    // The power-up places (C25), lit or not, each flown like a line's coin,
    // and the planned times of the lit ones (since the world's reset).
    usize                    power_ups = 0;
    std::vector<Seconds>     lit;
    std::vector<CoinProblem> problems;
};

// One segment alone at a constant `speed`: the lead-in, the segment's
// junction (from the floor), the segment, then a rest; searched, then the
// path replayed; its coins flown when the settings give their capture
// volume.
struct SegmentCheck {
    Feasibility                result;
    std::optional<std::string> replay_problem; // when the replay failed
    std::vector<Vec3d>         trail;          // the replayed plane, step by step
    f64                        until = 0.0;    // where the check ends (z)
    CoinCheck                  coins;
};
[[nodiscard]] SegmentCheck check_segments(const SegmentLibrary&         library,
                                          const sim::ShapeTable&        shapes,
                                          std::span<const SegmentIndex> script, f32 speed,
                                          const CheckSettings& settings = {});

// A lane change the grid forces (C07 T7): the plane passes row `row` in
// lane `from` (open there) and must leave it before the next row, where
// something stands in it, for lane `to` (open there, on the same surface).
// Its window is what the player really has: from the first moment the
// change can start without touching either row's obstacles (the plane's
// rear past the first row's) to the last one (its nose still short of the
// next row's), with the real lane change and the real boxes, no margin.
struct LaneWindow {
    i32 row  = 0; // the segment's row passed, from 1
    i32 from = 0; // lanes
    i32 to   = 0;
    f32 time = 0.0f; // seconds; 0 when no start works
    // The plane had to change lanes for `row` too (from a lane open in the
    // row before and closed in `row`): a change right after another, like
    // a left-right-left between masts.
    bool follows = false;
};

// The coins of `world` (reset: from its start) up to `until` (z), each run
// of them (the routes that follow on in a lane) flown by the real flight
// alone in its lane, as their routes say: riding, jumping at an arc's
// take-off, ducking for a low line. A coin is on a way through when the
// plane, so flown, touches nothing (the search's margin and rules) up to
// `clearance` after the run's last coin when the run ends with a line (past
// its last coin after an arc or a low line: they end with their
// manoeuvre), and takes every coin of it with
// the rules' capture volume `capture` (around its centre: rules::CoinRules).
// Each power-up place (C25), lit or not, is flown the same way (ridden over
// in its lane, from a little before it). Blocks that dropped coins or
// power-up places are problems too.
[[nodiscard]] CoinCheck check_coins(World& world, f64 until, const Box& capture,
                                    const CheckSettings& settings = {});

// The forced lane changes of segment `index` alone at a constant `speed`
// (its lead-in and junction first, as check_segments).
[[nodiscard]] std::vector<LaneWindow>
lane_windows(const SegmentLibrary& library, const sim::ShapeTable& shapes, SegmentIndex index,
             f32 speed, const sim::CollisionSettings& collision = {}, f32 tempo = 1.0f,
             const PieceModels& pieces = {});

// The least window a forced lane change must leave (A5, rule 2): a tight
// reaction time, a normal one when it follows another (C07 T7).
[[nodiscard]] Reaction least_window(const LaneWindow& window) noexcept;

// English names, for reports.
[[nodiscard]] std::string_view name(Move move) noexcept;

} // namespace g2t::world
