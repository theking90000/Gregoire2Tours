#include <g2t/core/log.hpp>
#include <g2t/view/render_stats.hpp>

#include <algorithm>

namespace g2t::view {

std::optional<RenderSummary> RenderStatsLog::record(const gfx::DrawStats&      draw,
                                                    const gfx::RenderCounters& render,
                                                    Seconds frame_time, Seconds now) noexcept {
    if (!started_) {
        started_ = now;
    }
    RenderSummary& s = sums_;
    ++s.frames;
    frame_time_sum_ += frame_time;
    s.frame_ms_max = std::max(s.frame_ms_max, frame_time * 1000.0);
    s.draw_calls += render.draw_calls;
    s.draw_calls_max = std::max(s.draw_calls_max, render.draw_calls);
    s.objects += render.instances;
    s.objects_max = std::max(s.objects_max, render.instances);
    s.culled += draw.culled;
    s.dropped_max = std::max(s.dropped_max, draw.dropped);
    s.triangles += static_cast<f64>(render.triangles);
    s.triangles_max = std::max(s.triangles_max, render.triangles);

    const Seconds elapsed = now - *started_;
    if (elapsed < period_) {
        return std::nullopt;
    }

    RenderSummary summary = s;
    const auto    frames  = static_cast<f64>(s.frames);
    summary.fps           = frames / elapsed;
    summary.frame_ms      = frame_time_sum_ / frames * 1000.0;
    summary.draw_calls /= frames;
    summary.objects /= frames;
    summary.culled /= frames;
    summary.triangles /= frames;

    log::info("render: {:.0f} fps, frame {:.1f} ms (max {:.1f}), {:.1f} draw calls (max {}), "
              "{:.0f} objects (max {}), {:.0f} culled, {:.0f}k triangles (max {}k)",
              summary.fps, summary.frame_ms, summary.frame_ms_max, summary.draw_calls,
              summary.draw_calls_max, summary.objects, summary.objects_max, summary.culled,
              summary.triangles / 1000.0, summary.triangles_max / 1000);
    if (summary.draw_calls_max > kDrawCallBudget) {
        log::warning("render: {} draw calls in a frame, over the budget of {}",
                     summary.draw_calls_max, kDrawCallBudget);
    }
    if (summary.dropped_max > 0) {
        log::warning("render: up to {} visible objects not drawn (draw list full)",
                     summary.dropped_max);
    }

    started_        = now;
    sums_           = {};
    frame_time_sum_ = 0.0;
    return summary;
}

} // namespace g2t::view
