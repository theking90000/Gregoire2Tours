#pragma once

#include <g2t/core/types.hpp>
#include <g2t/sim/collision.hpp>
#include <g2t/sim/flight.hpp>
#include <g2t/world/segment.hpp>
#include <g2t/world/world.hpp>

#include "json_writer.hpp"

#include <array>
#include <map>
#include <string>
#include <vector>

namespace g2t::tools {

// The progression report (C09 T1): what the world assembles, minute by
// minute, over many seeds, with the game's settings. Only the assembly:
// nothing is searched (the seeds' check does that), so thousands of seeds
// over eight minutes take seconds.
//
//     const auto measured = measure_progression(library, shapes, flight, world, options);
//     print_progression(measured);                  // the table, on stdout
//     write_progression(json, measured);            // "progression" in the report

struct ProgressionOptions {
    u64 first   = 1;
    u64 seeds   = 2000;
    f64 seconds = 480.0;
    u32 threads = 1;
    // The plateau's repeats are counted over the last minutes from here on.
    f64 plateau_from = 360.0;
};

// Sums over the seeds of one minute of play (divided by the seeds when
// written: means per seed).
struct MinuteTotals {
    f64                                        segments = 0.0;
    f64                                        rests    = 0.0; // blocks without a segment
    std::array<f64, 5>                         difficulty{};   // 1 to 5
    std::array<f64, 3>                         intensity{};    // calm, steady, intense
    std::array<f64, world::kObstacleTypeCount> types{};        // segments holding each type
    f64                                        presentations   = 0.0;
    f64                                        full_width_rows = 0.0; // rows with no free lane
    f64                                        breath_sum      = 0.0; // seconds between segments
    f64                                        breath_count    = 0.0;
    f64                                        breath_least    = 1e9;
    f64                                        hardest_sum     = 0.0; // the tier's hardest
    f64                                        tempo_sum       = 0.0;
    f64                                        distinct        = 0.0; // families
    f64                                        most_repeated   = 0.0; // one family's count
};

struct TypeAppearance {
    f64 seeds     = 0.0; // where the type appears at all
    f64 time_sum  = 0.0; // its first appearance, seconds into the game
    f64 earliest  = 1e9;
    f64 latest    = 0.0;
    f64 presented = 0.0; // first in a presentation (C09 T3)
};

struct Progression {
    ProgressionOptions                                    options;
    std::vector<MinuteTotals>                             minutes;
    std::array<TypeAppearance, world::kObstacleTypeCount> first{};
    // The plateau: each family's appearances, all seeds together.
    std::map<std::string, f64> plateau;
    f64                        plateau_minutes = 0.0;
    // The presentations: by type, then by segment (all seeds together).
    std::map<std::string, std::map<std::string, f64>> presenters;
    // The longest stretch without a calm segment, per seed (decision 6).
    f64 calm_gap_sum   = 0.0;
    f64 calm_gap_worst = 0.0;
    // Each type's unlock (seconds), whether players know it already, and
    // whether the presentations are on (the settings, C09 T3).
    std::array<f64, world::kObstacleTypeCount>  unlock_at{};
    std::array<bool, world::kObstacleTypeCount> known{};
    bool                                        presentations = false;
    // The speed at the start of each minute.
    std::vector<f32> speeds;
    // Every block of every seed hashed bit for bit: the same fingerprint,
    // the same worlds (C09 T2).
    u64 fingerprint = 0;
};

[[nodiscard]] Progression measure_progression(const world::SegmentLibrary& library,
                                              const sim::ShapeTable&       shapes,
                                              const sim::FlightSettings&   flight,
                                              const world::WorldSettings&  settings,
                                              const ProgressionOptions&    options);

void print_progression(const Progression& progression);
void write_progression(JsonWriter& json, const Progression& progression);

} // namespace g2t::tools
