#pragma once

#include <g2t/core/types.hpp>
#include <g2t/gfx/draw_list.hpp>
#include <g2t/gfx/scene_renderer.hpp>

#include <optional>

namespace g2t::view {

// A few seconds of rendering, summed up: averages and peaks.
struct RenderSummary {
    u32 frames         = 0;
    f64 fps            = 0.0;
    f64 frame_ms       = 0.0; // average
    f64 frame_ms_max   = 0.0;
    f64 draw_calls     = 0.0; // average per frame
    u32 draw_calls_max = 0;
    f64 objects        = 0.0; // copies drawn, average per frame
    u32 objects_max    = 0;
    f64 culled         = 0.0; // copies outside the view, average per frame
    u32 dropped_max    = 0;   // copies over capacity, worst frame
    f64 triangles      = 0.0; // average per frame
    u64 triangles_max  = 0;
};

// Counts what every frame draws and writes a summary to the log every
// `period` seconds (C01: draw calls, objects, triangles, frame time), with
// a warning when a frame went over the draw call budget. No allocation.
class RenderStatsLog {
public:
    static constexpr Seconds kDefaultPeriod  = 5.0;
    static constexpr u32     kDrawCallBudget = 64; // AGENT.md §6: a few dozen

    explicit RenderStatsLog(Seconds period = kDefaultPeriod) noexcept : period_(period) {}

    // Adds a frame; returns the summary (also logged) when a period ends.
    std::optional<RenderSummary> record(const gfx::DrawStats&      draw,
                                        const gfx::RenderCounters& render, Seconds frame_time,
                                        Seconds now) noexcept;

private:
    Seconds                period_;
    std::optional<Seconds> started_;
    RenderSummary          sums_;
    f64                    frame_time_sum_ = 0.0;
};

} // namespace g2t::view
